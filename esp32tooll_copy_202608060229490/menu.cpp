#include "menu.h"
#include "icons.h"
#include "utils.h"
#include "config.h"
#include "pins.h"
#include <U8g2lib.h>
#include "chat.h"
#include "rogue_ap.h"
#include "wifi_scanner.h"
#include "ir_tools.h"
#include "mpu6050.h"
#include "games.h"  // CHANGE: was "games.h"
#include "ble_remote.h"
#include "credentials.h"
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
#include "wifi_attack.h"




extern U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2;
extern bool mpuPresent;

MenuItem menuItems[MAX_MENU_ITEMS];
int itemCount = 0;
int selectedItem = 0;
int currentScreen = 0;

void drawMenu() {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawBox(0, 0, 128, 12);
  u8g2.setDrawColor(0);
  u8g2.drawXBMP(2, 1, 10, 10, icon_wifi);
  u8g2.drawStr(15, 9, "MULTI-TOOL");
  u8g2.setDrawColor(1);
  u8g2.drawLine(0, 12, 128, 12);
  u8g2.setFont(u8g2_font_4x6_tf);
  u8g2.drawStr(0, 63, mpuPresent ? "MPU:OK" : "MPU:NO");

  int totalRows = (itemCount + ICONS_PER_ROW - 1) / ICONS_PER_ROW;
  int currentRow = selectedItem / ICONS_PER_ROW;
  int startRow = currentRow;
  if (startRow > totalRows - ICONS_PER_COL) startRow = totalRows - ICONS_PER_COL;
  if (startRow < 0) startRow = 0;
  int startItem = startRow * ICONS_PER_ROW;
  int endItem = min(itemCount, startItem + (ICONS_PER_ROW * ICONS_PER_COL));

  for (int i = startItem; i < endItem; i++) {
    int idx = i - startItem;
    int row = idx / ICONS_PER_ROW;
    int col = idx % ICONS_PER_ROW;
    int x = 13 + col * 40;
    int y = 17 + row * 24;
    u8g2.drawXBMP(x, y, 16, 16, icon_list[menuItems[i].iconIndex]);
    u8g2.setFont(u8g2_font_4x6_tf);
    const char* name = menuItems[i].name;
    int nameLen = strlen(name);
    if (nameLen > 8) {
      char shortName[10];
      strncpy(shortName, name, 7);
      shortName[7] = '\0';
      strcat(shortName, ".");
      int16_t w = u8g2.getUTF8Width(shortName);
      u8g2.setCursor(x + (16 - w) / 2, y + 20);
      u8g2.print(shortName);
    } else {
      int16_t w = u8g2.getUTF8Width(name);
      u8g2.setCursor(x + (16 - w) / 2, y + 20);
      u8g2.print(name);
    }
  }
  int highlightRow = selectedItem / ICONS_PER_ROW - startRow;
  int highlightCol = selectedItem % ICONS_PER_ROW;
  int hx = 13 + highlightCol * 40;
  int hy = 17 + highlightRow * 24;
  u8g2.setFont(u8g2_font_6x10_tf);
  u8g2.drawRFrame(hx - 3, hy - 3, 22, 22, 3);
  u8g2.setDrawColor(0);
  u8g2.drawRFrame(hx - 2, hy - 2, 22, 22, 3);
  u8g2.setDrawColor(1);
  if (startRow > 0) u8g2.drawStr(124, 15, "^");
  if (startRow + ICONS_PER_COL < totalRows) u8g2.drawStr(124, 60, "v");
  u8g2.sendBuffer();
}

void drawScrollingMenu(const char** items, int itemCount, int selected, int maxVisible, const char* title, int iconIdx) {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);
  u8g2.drawBox(0, 0, 128, 12);
  u8g2.setDrawColor(0);
  if (iconIdx >= 0 && iconIdx < 10) {
    u8g2.drawXBMP(2, 1, 10, 10, icon_list[iconIdx]);
    u8g2.setCursor(15, 9);
  } else {
    u8g2.setCursor(2, 9);
  }
  u8g2.print(title);
  u8g2.setDrawColor(1);
  u8g2.drawLine(0, 12, 128, 12);
  int startIdx = selected - 2;
  if (startIdx < 0) startIdx = 0;
  int endIdx = startIdx + maxVisible;
  if (endIdx > itemCount) {
    endIdx = itemCount;
    startIdx = endIdx - maxVisible;
    if (startIdx < 0) startIdx = 0;
  }
  if (startIdx > 0) u8g2.drawStr(120, 16, "^");
  if (endIdx < itemCount) u8g2.drawStr(120, 60, "v");
  int visibleCount = endIdx - startIdx;
  int yStart = 18, lineHeight = 8;
  int maxDisplay = min(visibleCount, 6);
  for (int i = 0; i < maxDisplay && i < visibleCount; i++) {
    int itemIdx = startIdx + i;
    int y = yStart + i * lineHeight;
    if (itemIdx == selected) {
      u8g2.setDrawColor(0);
      u8g2.drawBox(0, y - 1, 128, lineHeight);
      u8g2.setDrawColor(1);
      u8g2.setCursor(3, y + 1);
      u8g2.print(">");
      u8g2.setCursor(12, y + 1);
    } else {
      u8g2.setCursor(3, y + 1);
      u8g2.print(" ");
      u8g2.setCursor(12, y + 1);
    }
    String displayText = String(items[itemIdx]);
    if (displayText.length() > 18) displayText = displayText.substring(0, 16) + "..";
    u8g2.print(displayText);
    char posStr[8];
    sprintf(posStr, "%d/%d", itemIdx + 1, itemCount);
    u8g2.setCursor(100, y + 1);
    u8g2.print(posStr);
  }
  u8g2.sendBuffer();
}

void addMenuItem(const char* name, int iconIdx, void (*setup)(), void (*loop)()) {
  if (itemCount < MAX_MENU_ITEMS) {
    strncpy(menuItems[itemCount].name, name, MAX_ITEM_LENGTH - 1);
    menuItems[itemCount].name[MAX_ITEM_LENGTH - 1] = '\0';
    menuItems[itemCount].iconIndex = iconIdx;
    menuItems[itemCount].setupFunc = setup;
    menuItems[itemCount].loopFunc = loop;
    itemCount++;
  }
}


 // Add this to initMenu() function:
void initMenu() {
    addMenuItem("Chat", 0, chatSetup, chatLoop);
    addMenuItem("Rogue AP", 1, rogueAPSetup, rogueAPLoop);
    addMenuItem("Evil Portal", 15, evilPortalSetup, evilPortalLoop);
    addMenuItem("WiFi Scan", 2, wifiScannerSetup, wifiScannerLoop);
    addMenuItem("IR Tools", 3, irSetup, irLoop);
    addMenuItem("MPU6050", 4, mpuSetup, mpuLoop);
    addMenuItem("Games", 5, gamesSetup, gamesLoop);
    addMenuItem("BLE Marauder", 6, marauderBleSetup, marauderBleLoop);
    addMenuItem("Beacon Flood", 18, beaconFloodSetup, beaconFloodLoop);
    addMenuItem("BLE Transfer", 16, bleTransferSetup, bleTransferLoop);
    addMenuItem("BLE Remote", 6, bleRemoteSetup, bleRemoteLoop);
    addMenuItem("WiFi Brute", 17, wifiBruteSetup, wifiBruteLoop);
    addMenuItem("WiFi Attack", 2, wifiAttackSetup, wifiAttackLoop);  // <-- NEW
    addMenuItem("Credentials", 9, credentialsSetup, credentialsLoop);
    addMenuItem("Settings", 7, settingsSetup, settingsLoop);
    addMenuItem("About", 8, aboutSetup, aboutLoop);
    addMenuItem("Packet Monitor", 13, packetMonitorSetup, packetMonitorLoop);
    addMenuItem("Deauther", 10, deautherSetup, deautherLoop);
    addMenuItem("Network Map", 12, networkMapperSetup, networkMapperLoop);
    addMenuItem("WiFi Setup", 14, wifiManagerSetup, wifiManagerLoop);
    addMenuItem("File Manager", 11, fileManagerSetup, fileManagerLoop);
}

  void exitModule() {
    currentScreen = 0;
    drawMenu();
  }

  void enterModule(int index) {
    if (index >= 0 && index < itemCount && menuItems[index].setupFunc != nullptr) {
      currentScreen = 1;
      u8g2.clearBuffer();
      u8g2.setFont(u8g2_font_6x10_tr);
      u8g2.drawFrame(10, 15, 108, 30);
      CenteredStr(35, "Loading...");
      CenteredStr(48, menuItems[index].name);
      u8g2.sendBuffer();
      delay(300);
      menuItems[index].setupFunc();
    }
  }