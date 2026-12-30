#include "wifi_beacon_flood.h"
#include "utils.h"
#include "icons.h"
#include "menu.h"
#include "pins.h"
#include <U8g2lib.h>
#include <WiFi.h>
#include <esp_wifi.h>

extern U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2;

// =================================================
// STATE
// =================================================
bool beaconFloodRunning = false;
int beaconCount = 0;
int beaconMenuIndex = 0;
unsigned long lastBeacon = 0;
unsigned long lastDebug = 0;

// FIX: Use FIXED BSSIDs
uint8_t fixedBSSIDs[12][6] = {
  {0x12, 0x34, 0x56, 0x78, 0x90, 0x01},
  {0x12, 0x34, 0x56, 0x78, 0x90, 0x02},
  {0x12, 0x34, 0x56, 0x78, 0x90, 0x03},
  {0x12, 0x34, 0x56, 0x78, 0x90, 0x04},
  {0x12, 0x34, 0x56, 0x78, 0x90, 0x05},
  {0x12, 0x34, 0x56, 0x78, 0x90, 0x06},
  {0x12, 0x34, 0x56, 0x78, 0x90, 0x07},
  {0x12, 0x34, 0x56, 0x78, 0x90, 0x08},
  {0x12, 0x34, 0x56, 0x78, 0x90, 0x09},
  {0x12, 0x34, 0x56, 0x78, 0x90, 0x0A},
  {0x12, 0x34, 0x56, 0x78, 0x90, 0x0B},
  {0x12, 0x34, 0x56, 0x78, 0x90, 0x0C}
};

const char* fakeSSIDs[] = {
  "Free_WiFi", "Public_Network", "Starbucks_WiFi",
  "Airport_Free", "Hotel_Guest", "McDonalds_WiFi",
  "Google_Fiber", "Xfinity_WiFi", "Cafe_Internet",
  "Library_WiFi", "Campus_Network", "Guest_Access"
};

// =================================================
// SEND BEACON - FIXED: Use WIFI_IF_STA instead of WIFI_IF_AP
// =================================================
void sendFakeBeacon(String ssid, int channel, int bssidIndex) {
  uint8_t beacon[200];
  int len = 0;
  
  // Frame Control: Beacon
  beacon[len++] = 0x80;
  beacon[len++] = 0x00;
  
  // Duration
  beacon[len++] = 0x00;
  beacon[len++] = 0x00;
  
  // Destination (Broadcast)
  memset(&beacon[len], 0xFF, 6);
  len += 6;
  
  // Source (FIXED BSSID)
  memcpy(&beacon[len], fixedBSSIDs[bssidIndex], 6);
  len += 6;
  
  // BSSID (Same as Source)
  memcpy(&beacon[len], fixedBSSIDs[bssidIndex], 6);
  len += 6;
  
  // Sequence Control
  beacon[len++] = 0x00;
  beacon[len++] = 0x00;
  
  // Timestamp
  uint64_t ts = esp_timer_get_time();
  memcpy(&beacon[len], &ts, 8);
  len += 8;
  
  // Beacon Interval
  beacon[len++] = 0x64;
  beacon[len++] = 0x00;
  
  // Capabilities (ESS + Privacy)
  beacon[len++] = 0x11;
  beacon[len++] = 0x00;
  
  // SSID Tag
  beacon[len++] = 0x00;
  beacon[len++] = ssid.length();
  memcpy(&beacon[len], ssid.c_str(), ssid.length());
  len += ssid.length();
  
  // Supported Rates
  beacon[len++] = 0x01;
  beacon[len++] = 0x08;
  beacon[len++] = 0x82;
  beacon[len++] = 0x84;
  beacon[len++] = 0x8B;
  beacon[len++] = 0x96;
  beacon[len++] = 0x0C;
  beacon[len++] = 0x12;
  beacon[len++] = 0x18;
  beacon[len++] = 0x24;
  
  // DS Parameter (Channel)
  beacon[len++] = 0x03;
  beacon[len++] = 0x01;
  beacon[len++] = channel;
  
  // Country
  beacon[len++] = 0x07;
  beacon[len++] = 0x06;
  beacon[len++] = 'U';
  beacon[len++] = 'S';
  beacon[len++] = ' ';
  beacon[len++] = 1;
  beacon[len++] = 11;
  beacon[len++] = 1;
  
  // ERP
  beacon[len++] = 0x2A;
  beacon[len++] = 0x01;
  beacon[len++] = 0x00;
  
  // Extended Rates
  beacon[len++] = 0x32;
  beacon[len++] = 0x04;
  beacon[len++] = 0x30;
  beacon[len++] = 0x48;
  beacon[len++] = 0x60;
  beacon[len++] = 0x6C;
  
  // RSN (WPA2)
  beacon[len++] = 0x30;
  beacon[len++] = 0x14;
  beacon[len++] = 0x01;
  beacon[len++] = 0x00;
  beacon[len++] = 0x00;
  beacon[len++] = 0x0F;
  beacon[len++] = 0xAC;
  beacon[len++] = 0x04;
  beacon[len++] = 0x01;
  beacon[len++] = 0x00;
  beacon[len++] = 0x00;
  beacon[len++] = 0x0F;
  beacon[len++] = 0xAC;
  beacon[len++] = 0x04;
  beacon[len++] = 0x01;
  beacon[len++] = 0x00;
  beacon[len++] = 0x00;
  beacon[len++] = 0x0F;
  beacon[len++] = 0xAC;
  beacon[len++] = 0x02;
  beacon[len++] = 0x00;
  beacon[len++] = 0x00;
  
  // =================================================
  // CRITICAL FIX: Use WIFI_IF_STA (0) instead of WIFI_IF_AP (1)
  // =================================================
  esp_wifi_80211_tx(WIFI_IF_STA, beacon, len, false);
  
  // Debug
  static int debugCounter = 0;
  debugCounter++;
  if (debugCounter % 20 == 0) {
    Serial.printf("📡 %s on CH%d\n", ssid.c_str(), channel);
  }
}

// =================================================
// SETUP
// =================================================
void beaconFloodSetup() {
  beaconFloodRunning = false;
  beaconCount = 0;
  beaconMenuIndex = 0;
  
  Serial.println("\n📶 BEACON FLOOD");
  Serial.println("================================");
  
  // CRITICAL: Set WiFi mode to STA
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  delay(100);
  
  // Initialize promiscuous mode
  esp_wifi_set_promiscuous(false);
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_channel(6, WIFI_SECOND_CHAN_NONE);
  
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);
  u8g2.drawXBMP(56, 5, 16, 16, icon_wifi);
  CenteredStr(25, "Beacon Flood");
  CenteredStr(40, "SELECT: Start");
  CenteredStr(55, "BACK: Exit");
  u8g2.sendBuffer();
  
  Serial.println("✅ Ready - Press SELECT to start");
}

// =================================================
// DRAW
// =================================================
void drawBeaconFlood() {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);
  u8g2.drawXBMP(56, 0, 16, 16, icon_wifi);
  
  char buf[30];
  sprintf(buf, "📶 %s", beaconFloodRunning ? "🔴 FLOODING" : "⚪ IDLE");
  CenteredStr(12, buf);
  u8g2.drawLine(0, 14, 128, 14);
  
  sprintf(buf, "Beacons: %d", beaconCount);
  CenteredStr(26, buf);
  
  sprintf(buf, "APs: 12");
  CenteredStr(38, buf);
  
  if (beaconFloodRunning) {
    CenteredStr(50, "SELECT: Stop");
  } else {
    CenteredStr(50, "SELECT: Start");
  }
  
  CenteredStr(62, "BACK: Exit");
  
  u8g2.sendBuffer();
}

// =================================================
// LOOP
// =================================================
void beaconFloodLoop() {
  if (isButtonPressed(BTN_BACK)) {
    if (beaconFloodRunning) {
      beaconFloodRunning = false;
      esp_wifi_set_promiscuous(false);
      Serial.println("⏹️ Beacon Flood stopped");
    }
    exitModule();
    return;
  }
  
  if (isButtonPressed(BTN_SELECT)) {
    if (beaconFloodRunning) {
      beaconFloodRunning = false;
      esp_wifi_set_promiscuous(false);
      Serial.println("⏹️ Beacon Flood stopped");
    } else {
      beaconFloodRunning = true;
      beaconCount = 0;
      
      esp_wifi_set_promiscuous(false);
      esp_wifi_set_promiscuous(true);
      
      Serial.println("🔴 BEACON FLOOD STARTED!");
      Serial.println("   Open WiFi scanner on your phone");
    }
  }
  
  if (beaconFloodRunning) {
    if (millis() - lastBeacon > 30) {
      lastBeacon = millis();
      
      if (millis() - lastDebug > 1000) {
        lastDebug = millis();
        Serial.printf("📊 Beacons sent: %d\n", beaconCount);
      }
      
      // Send each network
      for (int i = 0; i < 12; i++) {
        int channel = (i % 11) + 1;
        sendFakeBeacon(fakeSSIDs[i], channel, i);
      }
      beaconCount += 12;
    }
  }
  
  drawBeaconFlood();
  delay(10);
}