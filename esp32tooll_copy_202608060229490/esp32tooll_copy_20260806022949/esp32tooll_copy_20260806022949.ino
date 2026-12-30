// ESP32_Multi_Tool.ino
#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <EEPROM.h>
#include <WiFi.h>
#include <SPIFFS.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <DNSServer.h>
#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <IRrecv.h>
#include <IRutils.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <ArduinoJson.h>
#include <BleCombo.h>
#include <NimBLEDevice.h>

// Include all headers
#include "pins.h"
#include "config.h"
#include "icons.h"
#include "utils.h"
#include "menu.h"
#include "chat.h"
#include "rogue_ap.h"
#include "phishing_pages.h"
#include "credentials.h"
#include "wifi_scanner.h"
#include "ir_tools.h"
#include "games.h"
#include "ble_remote.h"
#include "mpu6050.h"
#include "settings.h"
#include "about.h"
#include "deauther.h"
#include "evil_portal.h"
#include "marauder_ble.h"
#include "wifi_brute.h" 
#include "wifi_beacon_flood.h"
#include "file_manager.h"
#include "ble_transfer.h"
#include "packet_monitor.h"
#include "network_mapper.h"
#include "wifi_manager.h"

// =================================================
// GLOBAL OBJECTS
// =================================================
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

WebServer webServer(80);
WebSocketsServer webSocket = WebSocketsServer(WS_PORT);
DNSServer dnsServer;

IRsend irsend(IR_SEND_PIN);
IRrecv irrecv(IR_RECV_PIN);
decode_results irResults;

Adafruit_MPU6050 mpu;
uint8_t oledBrightness = 128;
bool mpuPresent = false;

// Track WiFi mode for different modules
bool wifiAPActive = false;
String currentAPSSID = "";

// =================================================
// BUTTON PINS - defined in utils.cpp
// =================================================

// =================================================
// STARTUP ANIMATION FUNCTIONS
// =================================================

void drawStartupFrame(int progress, const char* text, const char* subtext = nullptr) {
    u8g2.clearBuffer();
    
    // Draw border
    u8g2.drawFrame(2, 2, 124, 60);
    
    // Draw title
    u8g2.setFont(u8g2_font_ncenB14_tr);
    int16_t w = u8g2.getUTF8Width("MULTI-TOOL");
    u8g2.setCursor((128 - w) / 2, 26);
    u8g2.print("MULTI-TOOL");
    
    // Draw version
    u8g2.setFont(u8g2_font_6x10_tr);
    w = u8g2.getUTF8Width("v3.0");
    u8g2.setCursor((128 - w) / 2, 38);
    u8g2.print("v3.0");
    
    // Draw status text
    if (text) {
        u8g2.setFont(u8g2_font_5x7_tf);
        w = u8g2.getUTF8Width(text);
        u8g2.setCursor((128 - w) / 2, 50);
        u8g2.print(text);
    }
    
    // Draw subtext (smaller)
    if (subtext) {
        u8g2.setFont(u8g2_font_4x6_tf);
        w = u8g2.getUTF8Width(subtext);
        u8g2.setCursor((128 - w) / 2, 58);
        u8g2.print(subtext);
    }
    
    // Draw progress bar
    u8g2.drawFrame(10, 60, 108, 3);
    if (progress > 0) {
        int barWidth = map(progress, 0, 100, 0, 104);
        u8g2.drawBox(12, 61, barWidth, 1);
    }
    
    u8g2.sendBuffer();
}

void showCreatorCredit() {
    // Screen 1: Created by
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_ncenB18_tr);
    u8g2.drawFrame(2, 2, 124, 60);
    
    u8g2.drawXBMP(56, 6, 16, 16, icon_settings);
    
    u8g2.setFont(u8g2_font_ncenB10_tr);
    int16_t w = u8g2.getUTF8Width("Created by");
    u8g2.setCursor((128 - w) / 2, 34);
    u8g2.print("Created by");
    
    u8g2.setFont(u8g2_font_ncenB14_tr);
    w = u8g2.getUTF8Width("YOUR NAME");
    u8g2.setCursor((128 - w) / 2, 52);
    u8g2.print("YOUR NAME");
    
    u8g2.sendBuffer();
    delay(1500);
    
    // Screen 2: Credit with icon
    u8g2.clearBuffer();
    u8g2.drawFrame(2, 2, 124, 60);
    
    u8g2.setFont(u8g2_font_ncenB08_tr);
    w = u8g2.getUTF8Width("ESP32 Multi-Tool");
    u8g2.setCursor((128 - w) / 2, 22);
    u8g2.print("ESP32 Multi-Tool");
    
    u8g2.drawXBMP(56, 28, 16, 16, icon_wifi);
    
    u8g2.setFont(u8g2_font_5x7_tf);
    w = u8g2.getUTF8Width("Developed by YOUR NAME");
    u8g2.setCursor((128 - w) / 2, 52);
    u8g2.print("Developed by YOUR NAME");
    
    u8g2.sendBuffer();
    delay(1500);
}

void showLogoAnimation() {
    // Animated logo effect - flash
    for (int i = 0; i < 3; i++) {
        u8g2.clearBuffer();
        
        // Draw large border
        u8g2.drawFrame(2, 2, 124, 60);
        
        // Draw icon in center
        u8g2.drawXBMP(56, 8, 16, 16, icon_wifi);
        
        // Draw title with glow effect
        u8g2.setFont(u8g2_font_ncenB18_tr);
        u8g2.setDrawColor(i % 2 == 0 ? 1 : 0);
        int16_t w = u8g2.getUTF8Width("ESP32");
        u8g2.setCursor((128 - w) / 2, 42);
        u8g2.print("ESP32");
        
        u8g2.setDrawColor(1);
        u8g2.sendBuffer();
        delay(200);
    }
    
    // Final frame
    u8g2.clearBuffer();
    u8g2.drawFrame(2, 2, 124, 60);
    u8g2.drawXBMP(56, 8, 16, 16, icon_wifi);
    u8g2.setFont(u8g2_font_ncenB18_tr);
    int16_t w = u8g2.getUTF8Width("ESP32");
    u8g2.setCursor((128 - w) / 2, 42);
    u8g2.print("ESP32");
    u8g2.sendBuffer();
    delay(400);
}

void showModuleCount() {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawFrame(2, 2, 124, 60);
    
    u8g2.drawXBMP(56, 6, 16, 16, icon_settings);
    
    u8g2.setCursor(10, 30);
    u8g2.print("Modules Loaded:");
    
    char countStr[20];
    sprintf(countStr, "%d Modules Ready", itemCount);
    int16_t w = u8g2.getUTF8Width(countStr);
    u8g2.setCursor((128 - w) / 2, 44);
    u8g2.print(countStr);
    
    u8g2.sendBuffer();
    delay(600);
}

void drawSystemInfoSummary() {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_4x6_tf);
    u8g2.drawFrame(2, 2, 124, 60);
    
    char buf[30];
    
    // Chip info
    sprintf(buf, "Chip: %s", ESP.getChipModel());
    u8g2.setCursor(6, 14);
    u8g2.print(buf);
    
    // Flash info
    sprintf(buf, "Flash: %dMB", ESP.getFlashChipSize() / (1024 * 1024));
    u8g2.setCursor(6, 24);
    u8g2.print(buf);
    
    // RAM info
    sprintf(buf, "Heap: %dKB", ESP.getFreeHeap() / 1024);
    u8g2.setCursor(6, 34);
    u8g2.print(buf);
    
    // MPU status
    sprintf(buf, "MPU6050: %s", mpuPresent ? "OK" : "NO");
    u8g2.setCursor(6, 44);
    u8g2.print(buf);
    
    // Credentials count
    sprintf(buf, "Creds: %d", credCount);
    u8g2.setCursor(6, 54);
    u8g2.print(buf);
    
    // Creator credit at bottom
    u8g2.setCursor(6, 60);
    u8g2.print("by YOUR NAME");
    
    u8g2.sendBuffer();
    delay(800);
}

// =================================================
// SETUP
// =================================================
void setup() {
    Serial.begin(115200);
    delay(100);
    Serial.println("\n=== ESP32 MULTI-TOOL v3.0 ===\n");
    Serial.println("Developed by arjun_tanwar3337\n");
    
    // Initialize hardware first
    EEPROM.begin(EEPROM_SIZE);
    Wire.begin(OLED_SDA, OLED_SCL);
    u8g2.begin();
    oledBrightness = EEPROM.read(0);
    if(oledBrightness < 10 || oledBrightness > 255) oledBrightness = 128;
    u8g2.setContrast(oledBrightness);
    
    // ---- STARTUP ANIMATION ----
    // Show creator credit first
    showCreatorCredit();
    
    // Then logo animation
    showLogoAnimation();
    
    // ---- MOUNT SPIFFS ----
    drawStartupFrame(15, "Mounting SPIFFS...");
    if(!SPIFFS.begin(true)) { 
        Serial.println("SPIFFS Mount Failed"); 
        drawStartupFrame(15, "⚠️ SPIFFS Failed!");
        delay(1000);
    } else { 
        Serial.println("SPIFFS Mounted");
        drawStartupFrame(25, "SPIFFS Mounted ✓");
        delay(300);
    }
    
    // ---- BUTTON PINS ----
    drawStartupFrame(35, "Initializing Pins...");
    for(int i=0; i<6; i++) {
        pinMode(buttonPins[i], INPUT_PULLUP);
    }
    delay(200);
    
    // ---- MPU6050 ----
    drawStartupFrame(50, "Checking MPU6050...");
    Wire.beginTransmission(0x68);
    if(Wire.endTransmission() == 0) { 
        mpuPresent = mpu.begin(0x68, &Wire); 
        Serial.println("MPU6050 found at 0x68");
    } else { 
        Wire.beginTransmission(0x69); 
        if(Wire.endTransmission() == 0) {
            mpuPresent = mpu.begin(0x69, &Wire); 
            Serial.println("MPU6050 found at 0x69");
        } else {
            Serial.println("MPU6050 not found");
        }
    }
    delay(200);
    
    // ---- LOAD CREDENTIALS ----
    drawStartupFrame(70, "Loading Credentials...");
    loadCredentials();
    delay(200);
    
    // ---- DISABLE WIFI ----
    drawStartupFrame(80, "Configuring WiFi...");
    disableWiFi();
    delay(100);
    
    // ---- INIT MENU ----
    drawStartupFrame(90, "Loading Modules...");
    initMenu();
    delay(200);
    
    // ---- FINAL ANIMATION ----
    showModuleCount();
    drawSystemInfoSummary();
    
    // Print storage info to Serial Monitor
    printStorageInfo();
    
    // ---- FINAL DISPLAY ----
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_ncenB14_tr);
    u8g2.drawFrame(2, 2, 124, 60);
    CenteredStr(20, "MULTI-TOOL");
    u8g2.setFont(u8g2_font_ncenB08_tr);
    CenteredStr(36, "v3.0");
    
    char credStr[32];
    sprintf(credStr, "Modules: %d", itemCount);
    CenteredStr(48, credStr);
    
    // Creator credit at bottom
    u8g2.setFont(u8g2_font_4x6_tf);
    u8g2.setCursor(4, 58);
    u8g2.print("by YOUR NAME");
    
    // Small status at bottom right
    u8g2.setCursor(80, 58);
    u8g2.print(mpuPresent ? "MPU:OK" : "MPU:--");
    u8g2.setCursor(110, 58);
    u8g2.print(credCount);
    
    u8g2.sendBuffer();
    delay(800);
    
    // ---- DRAW MAIN MENU ----
    drawMenu();
    Serial.println("✅ ALL MODULES READY!");
    Serial.printf("📊 Credentials: %d\n", credCount);
    Serial.printf("📊 Modules: %d\n", itemCount);
    Serial.printf("📊 Free Heap: %d KB\n", ESP.getFreeHeap() / 1024);
    Serial.println("\n💡 Press buttons to navigate!");
}

// =================================================
// LOOP - ALWAYS HANDLE WEB SERVER
// =================================================
void loop() {
    // =============================================
    // Handle all web servers
    // =============================================
    webServer.handleClient();
    
    // Handle File Manager's web server if active
    // (This is handled inside file_manager.cpp loop)
    
    if(currentScreen == 0) {
        // Main Menu Navigation
        if(isButtonPressed(BTN_UP)) { 
            selectedItem = (selectedItem - 3 + itemCount) % itemCount; 
            drawMenu(); 
        } else if(isButtonPressed(BTN_DOWN)) { 
            selectedItem = (selectedItem + 3) % itemCount; 
            drawMenu(); 
        } else if(isButtonPressed(BTN_RIGHT)) { 
            selectedItem = (selectedItem + 1) % itemCount; 
            drawMenu(); 
        } else if(isButtonPressed(BTN_LEFT)) { 
            selectedItem = (selectedItem - 1 + itemCount) % itemCount; 
            drawMenu(); 
        } else if(isButtonPressed(BTN_SELECT)) {
            enterModule(selectedItem);
        }
    } else {
        // Module is running
        if(menuItems[selectedItem].loopFunc != nullptr) {
            menuItems[selectedItem].loopFunc();
        }
    }
    delay(10);
}