#include "utils.h"
#include "pins.h"
#include "config.h"
#include <U8g2lib.h>
#include <WiFi.h>
#include <SPIFFS.h>
#include <esp_spi_flash.h>
#include <esp_flash.h>

// =================================================
// DEFINED HERE - NOT extern
// =================================================
const int buttonPins[6] = {BTN_SELECT, BTN_UP, BTN_DOWN, BTN_RIGHT, BTN_LEFT, BTN_BACK};
unsigned long lastPress[6] = {0};

// =================================================
// BUTTON FUNCTIONS
// =================================================

bool isButtonPressed(int pin) {
  for(int i=0; i<6; i++) {
    if(buttonPins[i] == pin) {
      if(digitalRead(pin)==LOW && millis()-lastPress[i]>DEBOUNCE) {
        lastPress[i] = millis(); 
        return true;
      }
    }
  }
  return false;
}

// =================================================
// DISPLAY FUNCTIONS
// =================================================

void CenteredStr(uint8_t y, const char* text) {
  extern U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2;
  int16_t w = u8g2.getUTF8Width(text);
  u8g2.setCursor((128-w)/2, y); 
  u8g2.print(text);
}

// =================================================
// TIME FUNCTIONS
// =================================================

String getTimestampStr() {
  unsigned long now = millis() / 1000;
  int hours = (now % 86400) / 3600;
  int minutes = (now % 3600) / 60;
  int seconds = now % 60;
  return String(hours) + "h " + String(minutes) + "m " + String(seconds) + "s";
}

// =================================================
// WIFI FUNCTIONS
// =================================================

void disableWiFi() {
  WiFi.mode(WIFI_OFF);
  WiFi.disconnect(true);
  delay(100);
}

void enableWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);
}

// =================================================
// STORAGE INFO FUNCTIONS
// =================================================

void printStorageInfo() {
    Serial.println("\n========================================");
    Serial.println("📊 ESP32 STORAGE INFO");
    Serial.println("========================================");
    
    // Flash Memory Info
    uint32_t flashSize = ESP.getFlashChipSize();
    uint32_t flashUsed = ESP.getSketchSize();
    uint32_t flashFree = flashSize - flashUsed;
    float flashUsedPercent = ((float)flashUsed / flashSize) * 100;
    float flashFreePercent = 100 - flashUsedPercent;
    
    Serial.println("💾 FLASH MEMORY:");
    Serial.printf("  Total:     %d MB\n", flashSize / (1024 * 1024));
    Serial.printf("  Used:      %d KB (%.1f%%)\n", flashUsed / 1024, flashUsedPercent);
    Serial.printf("  Free:      %d KB (%.1f%%)\n", flashFree / 1024, flashFreePercent);
    
    // RAM Info
    uint32_t heapTotal = ESP.getHeapSize();
    uint32_t heapFree = ESP.getFreeHeap();
    uint32_t heapUsed = heapTotal - heapFree;
    float heapUsedPercent = ((float)heapUsed / heapTotal) * 100;
    float heapFreePercent = 100 - heapUsedPercent;
    
    Serial.println("\n🧠 RAM (Heap):");
    Serial.printf("  Total:     %d KB\n", heapTotal / 1024);
    Serial.printf("  Used:      %d KB (%.1f%%)\n", heapUsed / 1024, heapUsedPercent);
    Serial.printf("  Free:      %d KB (%.1f%%)\n", heapFree / 1024, heapFreePercent);
    
    // PSRAM if available
    if (ESP.getPsramSize() > 0) {
        uint32_t psramTotal = ESP.getPsramSize();
        uint32_t psramFree = ESP.getFreePsram();
        uint32_t psramUsed = psramTotal - psramFree;
        Serial.println("\n💠 PSRAM:");
        Serial.printf("  Total:     %d KB\n", psramTotal / 1024);
        Serial.printf("  Used:      %d KB\n", psramUsed / 1024);
        Serial.printf("  Free:      %d KB\n", psramFree / 1024);
    }
    
    // SPIFFS Info
    if (SPIFFS.begin(true)) {
        size_t spiffsTotal = SPIFFS.totalBytes();
        size_t spiffsUsed = SPIFFS.usedBytes();
        size_t spiffsFree = spiffsTotal - spiffsUsed;
        float spiffsUsedPercent = ((float)spiffsUsed / spiffsTotal) * 100;
        
        Serial.println("\n📁 SPIFFS:");
        Serial.printf("  Total:     %d KB\n", spiffsTotal / 1024);
        Serial.printf("  Used:      %d KB (%.1f%%)\n", spiffsUsed / 1024, spiffsUsedPercent);
        Serial.printf("  Free:      %d KB\n", spiffsFree / 1024);
        SPIFFS.end();
    }
    
    // Board Info
    Serial.println("\n🔧 BOARD INFO:");
    Serial.printf("  Chip Model: %s\n", ESP.getChipModel());
    Serial.printf("  Cores:      %d\n", ESP.getChipCores());
    Serial.printf("  Frequency:  %d MHz\n", ESP.getCpuFreqMHz());
    Serial.printf("  SDK:        %s\n", ESP.getSdkVersion());
    
    Serial.println("========================================\n");
}

String getStorageInfoString() {
    String info = "";
    uint32_t flashSize = ESP.getFlashChipSize();
    uint32_t flashUsed = ESP.getSketchSize();
    float flashPercent = ((float)flashUsed / flashSize) * 100;
    
    info += "Flash: ";
    info += flashUsed / 1024;
    info += "/";
    info += flashSize / (1024 * 1024);
    info += "MB ";
    info += String(flashPercent, 1);
    info += "%\n";
    
    uint32_t heapTotal = ESP.getHeapSize();
    uint32_t heapFree = ESP.getFreeHeap();
    float heapPercent = ((float)(heapTotal - heapFree) / heapTotal) * 100;
    
    info += "RAM: ";
    info += (heapTotal - heapFree) / 1024;
    info += "/";
    info += heapTotal / 1024;
    info += "KB ";
    info += String(heapPercent, 1);
    info += "%\n";
    
    if (SPIFFS.begin(true)) {
        size_t spiffsTotal = SPIFFS.totalBytes();
        size_t spiffsUsed = SPIFFS.usedBytes();
        float spiffsPercent = ((float)spiffsUsed / spiffsTotal) * 100;
        
        info += "SPIFFS: ";
        info += spiffsUsed / 1024;
        info += "/";
        info += spiffsTotal / 1024;
        info += "KB ";
        info += String(spiffsPercent, 1);
        info += "%";
        SPIFFS.end();
    }
    
    return info;
}

void drawStorageInfoOLED() {
    extern U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2;
    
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