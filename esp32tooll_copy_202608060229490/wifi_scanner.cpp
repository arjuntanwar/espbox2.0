#include "wifi_scanner.h"
#include "config.h"
#include "utils.h"
#include "icons.h"
#include "menu.h"
#include <WiFi.h>
#include <U8g2lib.h>
#include "pins.h"
extern U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2;

String wifiSSID[20], wifiBSSID[20];
int wifiCh[20], wifiRSSI[20], wifiCount = 0;
int wifiDetailIndex = 0;
int wifiMenuState = 0;

void wifiScannerSetup() {
    enableWiFi();
    wifiCount = 0;
    wifiMenuState = 0;
    wifiDetailIndex = 0;
    u8g2.clearBuffer();
    u8g2.setFont(u8g2_font_6x10_tr);
    u8g2.drawXBMP(56, 5, 16, 16, icon_wifi);
    CenteredStr(25, "WiFi Scanner");
    CenteredStr(40, "SELECT: Scan");
    u8g2.sendBuffer();
}

void wifiScannerLoop() {
    if(isButtonPressed(BTN_BACK)) { exitModule(); return; }
    
    if(wifiMenuState == 0) {
        u8g2.clearBuffer();
        u8g2.setFont(u8g2_font_6x10_tr);
        u8g2.drawXBMP(56, 5, 16, 16, icon_wifi);
        CenteredStr(25, "WiFi Scanner");
        CenteredStr(40, "SELECT: Scan");
        u8g2.drawStr(0, 63, "BACK:Exit");
        u8g2.sendBuffer();
        
        if(isButtonPressed(BTN_SELECT)) {
            u8g2.clearBuffer();
            CenteredStr(30, "Scanning...");
            u8g2.sendBuffer();
            WiFi.scanDelete();
            int n = WiFi.scanNetworks();
            if(n > 0) {
                wifiCount = min(n, 20);
                for(int i=0; i<wifiCount; i++) {
                    wifiSSID[i] = WiFi.SSID(i);
                    if(wifiSSID[i].length() == 0) wifiSSID[i] = "Hidden";
                    wifiBSSID[i] = WiFi.BSSIDstr(i);
                    wifiCh[i] = WiFi.channel(i);
                    wifiRSSI[i] = WiFi.RSSI(i);
                }
                wifiMenuState = 1;
                wifiDetailIndex = 0;
            } else {
                u8g2.clearBuffer();
                CenteredStr(30, "No Networks!");
                u8g2.sendBuffer();
                delay(1000);
                wifiMenuState = 0;
            }
            WiFi.scanDelete();
        }
        return;
    }
    
    if(wifiMenuState == 1) {
        String* displayItems = new String[wifiCount];
        for(int i=0; i<wifiCount; i++) {
            char item[32];
            sprintf(item, "%s %ddBm", wifiSSID[i].substring(0, 12).c_str(), wifiRSSI[i]);
            displayItems[i] = String(item);
        }
        const char** items = new const char*[wifiCount];
        for(int i=0; i<wifiCount; i++) items[i] = displayItems[i].c_str();
        drawScrollingMenu(items, wifiCount, wifiDetailIndex, 5, "Networks", 2);
        if(isButtonPressed(BTN_UP)) wifiDetailIndex = (wifiDetailIndex - 1 + wifiCount) % wifiCount;
        if(isButtonPressed(BTN_DOWN)) wifiDetailIndex = (wifiDetailIndex + 1) % wifiCount;
        if(isButtonPressed(BTN_SELECT)) wifiMenuState = 2;
        if(isButtonPressed(BTN_BACK)) wifiMenuState = 0;
        delete[] displayItems;
        delete[] items;
        return;
    }
    
    if(wifiMenuState == 2) {
        u8g2.clearBuffer();
        u8g2.setFont(u8g2_font_5x7_tf);
        u8g2.drawXBMP(56, 0, 16, 16, icon_wifi);
        u8g2.drawLine(0, 12, 128, 12);
        u8g2.setCursor(0, 22);
        u8g2.print("SSID: "); u8g2.print(wifiSSID[wifiDetailIndex].c_str());
        u8g2.setCursor(0, 32);
        u8g2.print("BSSID: "); u8g2.print(wifiBSSID[wifiDetailIndex].c_str());
        u8g2.setCursor(0, 42);
        u8g2.print("Ch: "); u8g2.print(wifiCh[wifiDetailIndex]);
        u8g2.setCursor(0, 52);
        u8g2.print("RSSI: "); u8g2.print(wifiRSSI[wifiDetailIndex]); u8g2.print(" dBm");
        u8g2.sendBuffer();
        if(isButtonPressed(BTN_BACK)) wifiMenuState = 1;
    }
    delay(20);
}