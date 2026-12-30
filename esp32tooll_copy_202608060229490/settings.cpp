#include "settings.h"
#include "config.h"
#include "utils.h"
#include "icons.h"
#include "credentials.h"
#include "menu.h"
#include <EEPROM.h>
#include <U8g2lib.h>
#include "pins.h"
#include <WiFi.h>

extern U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2;
extern uint8_t oledBrightness;
extern int credCount;

// =============================================
// SETTINGS MENU ENUMS AND VARIABLES
// =============================================
enum SettingMenu {
    SETTINGS_MAIN,
    SETTINGS_BRIGHTNESS,
    SETTINGS_WIFI,
    SETTINGS_SYSTEM,
    SETTINGS_STORAGE,
    SETTINGS_FACTORY_RESET
};

int settingsState = SETTINGS_MAIN;
int settingsSelection = 0;

const char* settingsItems[] = {
    "Brightness",
    "WiFi Settings",
    "System Info",
    "Storage Info",
    "Factory Reset",
    "< Back"
};
const int settingsCount = 6;

const char* wifiItems[] = {
    "Enable WiFi",
    "Disable WiFi",
    "Scan Networks",
    "< Back"
};
const int wifiCount = 4;

// =============================================
// FORWARD DECLARATIONS
// =============================================
void drawSettingsMenu();
void drawWifiSettings();
void drawSystemInfo();
void drawStorageInfo();
void drawFactoryReset();
void drawBrightnessDisplay();
void handleMainMenu();
void handleBrightness();
void handleWifiMenu();
void handleSystemInfo();
void handleStorageInfo();
void handleFactoryReset();
void scanWiFiNetworks();

// =============================================
// DRAW SETTINGS MENU
// =============================================
void drawSettingsMenu() {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawXBMP(56, 0, 16, 16, icon_settings);
    CenteredStr(18, "Settings");
    u8g2.drawLine(0, 20, 128, 20);
    
    for(int i = 0; i < settingsCount; i++) {
        int y = 26 + i * 8;
        if(i == settingsSelection) {
            u8g2.setDrawColor(0);
            u8g2.drawBox(0, y - 1, 128, 8);
            u8g2.setDrawColor(1);
            u8g2.setCursor(5, y + 1);
            u8g2.print(">");
            u8g2.setCursor(15, y + 1);
        } else {
            u8g2.setCursor(5, y + 1);
            u8g2.print(" ");
            u8g2.setCursor(15, y + 1);
        }
        u8g2.print(settingsItems[i]);
    }
    
    // Show current brightness
    char brightStr[16];
    sprintf(brightStr, "%d%%", map(oledBrightness, 0, 255, 0, 100));
    u8g2.setCursor(100, 34);
    u8g2.print(brightStr);
    
    u8g2.sendBuffer();
}

// =============================================
// DRAW WIFI SETTINGS
// =============================================
void drawWifiSettings() {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x10_tr);
    CenteredStr(10, "WiFi Settings");
    u8g2.drawLine(0, 12, 128, 12);
    
    char wifiStatus[20];
    if(WiFi.getMode() == WIFI_AP) {
        sprintf(wifiStatus, "Mode: AP");
    } else if(WiFi.getMode() == WIFI_STA) {
        sprintf(wifiStatus, "Mode: STA");
    } else {
        sprintf(wifiStatus, "Mode: OFF");
    }
    u8g2.setCursor(5, 24);
    u8g2.print(wifiStatus);
    
    for(int i = 0; i < wifiCount; i++) {
        int y = 36 + i * 8;
        if(i == settingsSelection) {
            u8g2.setDrawColor(0);
            u8g2.drawBox(0, y - 1, 128, 8);
            u8g2.setDrawColor(1);
            u8g2.setCursor(5, y + 1);
            u8g2.print(">");
            u8g2.setCursor(15, y + 1);
        } else {
            u8g2.setCursor(5, y + 1);
            u8g2.print(" ");
            u8g2.setCursor(15, y + 1);
        }
        u8g2.print(wifiItems[i]);
    }
    
    u8g2.sendBuffer();
}

// =============================================
// DRAW SYSTEM INFO
// =============================================
void drawSystemInfo() {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x10_tr);
    CenteredStr(10, "System Info");
    u8g2.drawLine(0, 12, 128, 12);
    
    char buf[30];
    sprintf(buf, "Heap: %d KB", ESP.getFreeHeap() / 1024);
    u8g2.setCursor(5, 24);
    u8g2.print(buf);
    
    sprintf(buf, "Chip: %s", ESP.getChipModel());
    u8g2.setCursor(5, 36);
    u8g2.print(buf);
    
    sprintf(buf, "Core: %d", ESP.getChipCores());
    u8g2.setCursor(5, 48);
    u8g2.print(buf);
    
    sprintf(buf, "Flash: %d MB", ESP.getFlashChipSize() / (1024 * 1024));
    u8g2.setCursor(5, 60);
    u8g2.print(buf);
    
    u8g2.sendBuffer();
}

// =============================================
// DRAW STORAGE INFO
// =============================================
void drawStorageInfo() {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x10_tr);
    CenteredStr(10, "Storage Info");
    u8g2.drawLine(0, 12, 128, 12);
    
    char buf[30];
    
    // Flash
    uint32_t flashSize = ESP.getFlashChipSize();
    uint32_t flashUsed = ESP.getSketchSize();
    float flashPct = ((float)flashUsed / flashSize) * 100;
    sprintf(buf, "Flash: %d/%dMB", flashUsed / (1024*1024), flashSize / (1024*1024));
    u8g2.setCursor(5, 24);
    u8g2.print(buf);
    sprintf(buf, "Used: %.1f%%", flashPct);
    u8g2.setCursor(5, 34);
    u8g2.print(buf);
    
    // RAM
    uint32_t heapTotal = ESP.getHeapSize();
    uint32_t heapFree = ESP.getFreeHeap();
    float heapPct = ((float)(heapTotal - heapFree) / heapTotal) * 100;
    sprintf(buf, "RAM: %d/%dKB", (heapTotal - heapFree) / 1024, heapTotal / 1024);
    u8g2.setCursor(5, 46);
    u8g2.print(buf);
    sprintf(buf, "Used: %.1f%%", heapPct);
    u8g2.setCursor(5, 56);
    u8g2.print(buf);
    
    // Free space summary
    sprintf(buf, "Free Flash: %dKB", (flashSize - flashUsed) / 1024);
    u8g2.setCursor(5, 63);
    u8g2.print(buf);
    
    u8g2.sendBuffer();
}

// =============================================
// DRAW BRIGHTNESS DISPLAY
// =============================================
void drawBrightnessDisplay() {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x10_tr);
    CenteredStr(20, "Brightness");
    
    int percent = map(oledBrightness, 0, 255, 0, 100);
    char brightStr[16];
    sprintf(brightStr, "%d%%", percent);
    CenteredStr(35, brightStr);
    
    // Draw progress bar
    int barWidth = map(oledBrightness, 0, 255, 0, 100);
    u8g2.drawFrame(14, 45, 100, 8);
    u8g2.drawBox(16, 47, barWidth, 4);
    
    CenteredStr(58, "UP/DN adjust  BACK:Save");
    u8g2.sendBuffer();
}

// =============================================
// DRAW FACTORY RESET
// =============================================
void drawFactoryReset() {
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x10_tr);
    CenteredStr(20, "⚠️ FACTORY RESET");
    CenteredStr(35, "Delete all data?");
    CenteredStr(50, "SEL: Yes  BACK: No");
    u8g2.sendBuffer();
}

// =============================================
// SCAN WIFI NETWORKS
// =============================================
void scanWiFiNetworks() {
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    delay(100);
    int n = WiFi.scanNetworks();
    
    if(n > 0) {
        u8g2.clearBuffer();
        u8g2.setFont(u8g2_font_6x10_tr);
        CenteredStr(10, "Networks Found");
        u8g2.drawLine(0, 12, 128, 12);
        
        int displayCount = min(n, 5);
        for(int i = 0; i < displayCount; i++) {
            char buf[20];
            String ssid = WiFi.SSID(i);
            if(ssid.length() == 0) ssid = "<Hidden>";
            sprintf(buf, "%d. %s", i + 1, ssid.substring(0, 15).c_str());
            u8g2.setCursor(5, 22 + i * 8);
            u8g2.print(buf);
            
            u8g2.setCursor(110, 22 + i * 8);
            u8g2.print(WiFi.RSSI(i));
        }
        u8g2.sendBuffer();
        delay(2000);
    } else {
        u8g2.clearBuffer();
        CenteredStr(30, "No networks found");
        u8g2.sendBuffer();
        delay(1000);
    }
    WiFi.scanDelete();
}

// =============================================
// HANDLE MAIN MENU
// =============================================
void handleMainMenu() {
    if(isButtonPressed(BTN_UP)) {
        settingsSelection = (settingsSelection - 1 + settingsCount) % settingsCount;
        drawSettingsMenu();
    }
    if(isButtonPressed(BTN_DOWN)) {
        settingsSelection = (settingsSelection + 1) % settingsCount;
        drawSettingsMenu();
    }
    if(isButtonPressed(BTN_SELECT)) {
        switch(settingsSelection) {
            case 0:
                settingsState = SETTINGS_BRIGHTNESS;
                drawBrightnessDisplay();
                break;
            case 1:
                settingsState = SETTINGS_WIFI;
                settingsSelection = 0;
                drawWifiSettings();
                break;
            case 2:
                settingsState = SETTINGS_SYSTEM;
                drawSystemInfo();
                break;
            case 3:
                settingsState = SETTINGS_STORAGE;
                drawStorageInfo();
                break;
            case 4:
                settingsState = SETTINGS_FACTORY_RESET;
                drawFactoryReset();
                break;
            case 5:
                exitModule();
                return;
        }
    }
}

// =============================================
// HANDLE BRIGHTNESS
// =============================================
void handleBrightness() {
    if(isButtonPressed(BTN_UP)) {
        oledBrightness = min(255, oledBrightness + 10);
        u8g2.setContrast(oledBrightness);
        EEPROM.write(0, oledBrightness);
        EEPROM.commit();
        drawBrightnessDisplay();
    }
    if(isButtonPressed(BTN_DOWN)) {
        oledBrightness = max(10, oledBrightness - 10);
        u8g2.setContrast(oledBrightness);
        EEPROM.write(0, oledBrightness);
        EEPROM.commit();
        drawBrightnessDisplay();
    }
    if(isButtonPressed(BTN_BACK) || isButtonPressed(BTN_SELECT)) {
        settingsState = SETTINGS_MAIN;
        drawSettingsMenu();
    }
}

// =============================================
// HANDLE WIFI MENU
// =============================================
void handleWifiMenu() {
    if(isButtonPressed(BTN_UP)) {
        settingsSelection = (settingsSelection - 1 + wifiCount) % wifiCount;
        drawWifiSettings();
    }
    if(isButtonPressed(BTN_DOWN)) {
        settingsSelection = (settingsSelection + 1) % wifiCount;
        drawWifiSettings();
    }
    if(isButtonPressed(BTN_SELECT)) {
        switch(settingsSelection) {
            case 0:
                WiFi.mode(WIFI_STA);
                u8g2.clearBuffer();
                CenteredStr(30, "WiFi Enabled");
                u8g2.sendBuffer();
                delay(500);
                drawWifiSettings();
                break;
            case 1:
                WiFi.mode(WIFI_OFF);
                u8g2.clearBuffer();
                CenteredStr(30, "WiFi Disabled");
                u8g2.sendBuffer();
                delay(500);
                drawWifiSettings();
                break;
            case 2:
                scanWiFiNetworks();
                drawWifiSettings();
                break;
            case 3:
                settingsState = SETTINGS_MAIN;
                drawSettingsMenu();
                break;
        }
    }
    if(isButtonPressed(BTN_BACK)) {
        settingsState = SETTINGS_MAIN;
        drawSettingsMenu();
    }
}

// =============================================
// HANDLE SYSTEM INFO
// =============================================
void handleSystemInfo() {
    if(isButtonPressed(BTN_BACK) || isButtonPressed(BTN_SELECT)) {
        settingsState = SETTINGS_MAIN;
        drawSettingsMenu();
    }
    drawSystemInfo();
}

// =============================================
// HANDLE STORAGE INFO
// =============================================
void handleStorageInfo() {
    if(isButtonPressed(BTN_BACK) || isButtonPressed(BTN_SELECT)) {
        settingsState = SETTINGS_MAIN;
        drawSettingsMenu();
    }
    drawStorageInfo();
}

// =============================================
// HANDLE FACTORY RESET
// =============================================
void handleFactoryReset() {
    if(isButtonPressed(BTN_SELECT)) {
        // Perform factory reset
        EEPROM.write(0, 128);  // Reset brightness
        EEPROM.commit();
        
        // Clear credentials
        credCount = 0;
        saveCredentials();
        
        u8g2.clearBuffer();
        CenteredStr(25, "Factory Reset Done!");
        CenteredStr(40, "Brightness reset");
        CenteredStr(55, "Creds cleared");
        u8g2.sendBuffer();
        delay(1500);
        
        settingsState = SETTINGS_MAIN;
        drawSettingsMenu();
    }
    if(isButtonPressed(BTN_BACK)) {
        settingsState = SETTINGS_MAIN;
        drawSettingsMenu();
    }
}

// =============================================
// SETTINGS SETUP
// =============================================
void settingsSetup() {
    loadCredentials();
    settingsState = SETTINGS_MAIN;
    settingsSelection = 0;
    drawSettingsMenu();
}

// =============================================
// SETTINGS LOOP
// =============================================
void settingsLoop() {
    if(isButtonPressed(BTN_BACK)) {
        if(settingsState == SETTINGS_MAIN) {
            exitModule();
            return;
        } else {
            settingsState = SETTINGS_MAIN;
            settingsSelection = 0;
            drawSettingsMenu();
            return;
        }
    }
    
    switch(settingsState) {
        case SETTINGS_MAIN:
            handleMainMenu();
            break;
            
        case SETTINGS_BRIGHTNESS:
            handleBrightness();
            break;
            
        case SETTINGS_WIFI:
            handleWifiMenu();
            break;
            
        case SETTINGS_SYSTEM:
            handleSystemInfo();
            break;
            
        case SETTINGS_STORAGE:
            handleStorageInfo();
            break;
            
        case SETTINGS_FACTORY_RESET:
            handleFactoryReset();
            break;
    }
    
    delay(20);
}