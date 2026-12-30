#include "ble_remote.h"
#include "config.h"
#include "utils.h"
#include "icons.h"
#include "menu.h"
#include "pins.h"
#include <U8g2lib.h>
#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <BleCombo.h>

extern U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2;
extern Adafruit_MPU6050 mpu;  // Use the one from main file
extern bool mpuPresent;       // Use the one from main file

// =====================================================
// BLE KEYBOARD + MOUSE
// =====================================================
BleCombo bleCombo("ESP32 Remote", "T-vK", 100);

// =====================================================
// BUTTONS - Use pins from pins.h
// =====================================================
// Note: GPIO 34 and 36 require external physical pull-up 
// resistors (10k) on ESP32 as they lack internal pull-ups.

// Button debouncing
bool lastButtonState[6] = {HIGH, HIGH, HIGH, HIGH, HIGH, HIGH};
bool buttonState[6] = {HIGH, HIGH, HIGH, HIGH, HIGH, HIGH};
unsigned long lastDebounceTime[6] = {0, 0, 0, 0, 0, 0};
const unsigned long debounceDelay = 50;

unsigned long buttonPressStart[6] = {0, 0, 0, 0, 0, 0};
bool buttonHeld[6] = {false, false, false, false, false, false};

// =====================================================
// MODE STATE
// =====================================================
enum SystemMode {
  MODE_MENU,
  MODE_AIR_MOUSE,
  MODE_KEYBOARD
};

SystemMode currentMode = MODE_MENU;

// =====================================================
// MENU
// =====================================================
enum MenuState {
  MAIN_MENU,
  MOUSE_MENU,
  KEYBOARD_MENU,
  MEDIA_MENU,
  APP_MENU,
  CAMERA_MENU,
  SYSTEM_MENU,
  SETTINGS_MENU,
  SENSITIVITY_MENU,
  UNLOCK_MENU
};

MenuState currentMenu = MAIN_MENU;
int currentSelection = 0;
int menuTop = 0;

// =====================================================
// MENU ITEMS
// =====================================================
const char* mainMenuItems[] = {
  "Mouse",
  "Keyboard",
  "Media",
  "Applications",
  "Camera",
  "System",
  "Unlock Laptop",
  "Settings"
};
const int mainMenuLength = sizeof(mainMenuItems) / sizeof(mainMenuItems[0]);

const char* mouseItems[] = {
  "Air Mouse",
  "Move Right",
  "Move Left",
  "Move Up",
  "Move Down",
  "Left Click",
  "Right Click",
  "Middle Click",
  "Scroll Up",
  "Scroll Down",
  "Drag Mode"
};
const int mouseLength = sizeof(mouseItems) / sizeof(mouseItems[0]);

const char* keyboardItems[] = {
  "Keyboard Mode",
  "Copy",
  "Paste",
  "Cut",
  "Undo",
  "Redo",
  "Alt Tab",
  "Win D",
  "Win E",
  "Win R",
  "Screenshot",
  "Task Manager"
};
const int keyboardLength = sizeof(keyboardItems) / sizeof(keyboardItems[0]);

const char* mediaItems[] = {
  "Play/Pause",
  "Next Track",
  "Previous Track",
  "Volume Up",
  "Volume Down",
  "Mute",
  "Stop"
};
const int mediaLength = sizeof(mediaItems) / sizeof(mediaItems[0]);

const char* appItems[] = {
  "Chrome",
  "Brave",
  "VLC",
  "Calculator",
  "File Explorer",
  "Task Manager"
};
const int appLength = sizeof(appItems) / sizeof(appItems[0]);

const char* cameraItems[] = {
  "Windows Camera",
  "OBS",
  "Screenshot",
  "Start/Stop Video"
};
const int cameraLength = sizeof(cameraItems) / sizeof(cameraItems[0]);

const char* systemItems[] = {
  "Lock PC",
  "Sleep",
  "Restart",
  "Shutdown",
  "Desktop",
  "Volume Up",
  "Volume Down",
  "Mute"
};
const int systemLength = sizeof(systemItems) / sizeof(systemItems[0]);

// Settings items - renamed to avoid conflict with settings.cpp
const char* bleSettingsItems[] = {
  "Sensitivity",
  "MPU6050 Status",
  "Bluetooth Status",
  "OLED Refresh"
};
const int bleSettingsLength = sizeof(bleSettingsItems) / sizeof(bleSettingsItems[0]);

const char* sensitivityItems[] = {
  "Very Slow",
  "Slow",
  "Medium",
  "Fast"
};
const int sensitivityLength = sizeof(sensitivityItems) / sizeof(sensitivityItems[0]);
int sensitivity = 1;

const char* unlockPassword = "7067";

// =====================================================
// AIR MOUSE - BUTTON & MPU CONTROLLED
// =====================================================
bool dragMode = false;
int cursorSpeedValues[] = {4, 8, 14, 20};
float gyroMultipliers[] = {0.8, 1.5, 2.5, 4.0};
bool movingUp = false;
bool movingDown = false;
bool movingLeft = false;
bool movingRight = false;
unsigned long lastMoveUpdate = 0;
const unsigned long moveInterval = 15;

// Gyro improvements
const float gyroDeadZone = 0.08;
float smoothX = 0;
float smoothY = 0;
const float smoothingFactor = 0.7;

// Keyboard mode
unsigned long lastKeyPress = 0;
const unsigned long keyRepeatDelay = 150;
const unsigned long keyRepeatInterval = 50;

// =====================================================
// FUNCTION PROTOTYPES
// =====================================================
void handleButtons();
void handleLongPress(int index);
void handleMenuPress(int index);
void handleAirMousePress(int index);
void handleKeyboardPress(int index);
void handleAirMouseRelease(int index);
void exitAirMouse();
void exitKeyboardMode();
void enterKeyboardMode();
void enterAirMouse();
void selectItem();
void openMenu(MenuState menu);
void moveUp();
void moveDown();
void goBack();
void displayMenu();
void displayAirMouse();
void displayKeyboardMode();
void displayUnlockMenu();
void updateButtonMouse();
void handleKeyboardNavigation();
void triggerMouse(int selection);
void triggerKeyboard(int selection);
void triggerMedia(int selection);
void triggerApplication(int selection);
void triggerSystem(int selection);
void triggerCamera(int selection);
void triggerUnlock();
void runCommand(const char* command);
void showMPUStatus();
void showBluetoothStatus();
int getCurrentMenuLength();
void updateMenuScroll();
void handleSingleButton(int pin, int index);
void handleButtonPress(int index);

// =====================================================
// SETUP
// =====================================================
void bleRemoteSetup() {
  Serial.println("\n================================");
  Serial.println("ESP32 BLE REMOTE");
  Serial.println("================================");

  // Reset state
  currentMode = MODE_MENU;
  currentMenu = MAIN_MENU;
  currentSelection = 0;
  menuTop = 0;
  smoothX = 0;
  smoothY = 0;

  bleCombo.begin();
  Serial.println("BLE COMBO STARTED");

  displayMenu();
}

// =====================================================
// LOOP
// =====================================================
void bleRemoteLoop() {
  handleButtons();

  switch (currentMode) {
    case MODE_AIR_MOUSE:
      updateButtonMouse();
      break;
    case MODE_KEYBOARD:
      handleKeyboardNavigation();
      break;
    case MODE_MENU:
      break;
  }

  delay(1);
}

// =====================================================
// BUTTON HANDLING
// =====================================================
void handleButtons() {
  handleSingleButton(BTN_SELECT, 0);
  handleSingleButton(BTN_UP, 1);
  handleSingleButton(BTN_DOWN, 2);
  handleSingleButton(BTN_RIGHT, 3);
  handleSingleButton(BTN_LEFT, 4);
  handleSingleButton(BTN_BACK, 5);
}

void handleSingleButton(int pin, int index) {
  bool reading = (digitalRead(pin) == LOW);

  if (reading != lastButtonState[index]) {
    lastDebounceTime[index] = millis();
  }

  if ((millis() - lastDebounceTime[index]) > debounceDelay) {
    if (reading != buttonState[index]) {
      buttonState[index] = reading;

      if (buttonState[index] == LOW) {
        buttonPressStart[index] = millis();
        buttonHeld[index] = true;
        handleButtonPress(index);
      } else {
        unsigned long duration = millis() - buttonPressStart[index];
        buttonHeld[index] = false;

        if (duration >= 800) {
          handleLongPress(index);
        }

        if (currentMode == MODE_AIR_MOUSE) {
          handleAirMouseRelease(index);
        }
      }
    }
  }

  lastButtonState[index] = reading;
}

// =====================================================
// BUTTON PRESS
// =====================================================
void handleButtonPress(int index) {
  switch (currentMode) {
    case MODE_AIR_MOUSE:
      handleAirMousePress(index);
      return;
    case MODE_KEYBOARD:
      handleKeyboardPress(index);
      return;
    case MODE_MENU:
      handleMenuPress(index);
      return;
  }
}

// =====================================================
// LONG PRESS HANDLER
// =====================================================
void handleLongPress(int index) {
  if (index == 5) { // BACK Long Press resets to Main Menu
    if (currentMode == MODE_AIR_MOUSE) {
      exitAirMouse();
      return;
    }
    if (currentMode == MODE_KEYBOARD) {
      exitKeyboardMode();
      return;
    }
    if (currentMode == MODE_MENU) {
      currentMenu = MAIN_MENU;
      currentSelection = 0;
      menuTop = 0;
      displayMenu();
    }
    return;
  }
}

// =====================================================
// MENU MODE BUTTONS
// =====================================================
void handleMenuPress(int index) {
  switch (index) {
    case 0: // SELECT
      selectItem();
      break;
    case 1: // UP
      moveUp();
      break;
    case 2: // DOWN
      moveDown();
      break;
    case 3: // RIGHT
      break;
    case 4: // LEFT
      goBack();
      break;
    case 5: // BACK
      goBack();
      break;
  }
}

// =====================================================
// AIR MOUSE MODE BUTTONS
// =====================================================
void handleAirMousePress(int index) {
  switch (index) {
    case 0: // SELECT = left click
      if (bleCombo.isConnected()) {
        bleCombo.click(MOUSE_LEFT);
        Serial.println("Mouse Click");
      }
      break;
    case 1: movingUp = true; break;
    case 2: movingDown = true; break;
    case 3: movingRight = true; break;
    case 4: movingLeft = true; break;
    case 5: exitAirMouse(); break;
  }
}

void handleAirMouseRelease(int index) {
  switch (index) {
    case 1: movingUp = false; break;
    case 2: movingDown = false; break;
    case 3: movingRight = false; break;
    case 4: movingLeft = false; break;
  }
}

void enterAirMouse() {
  Serial.println("Entering Air Mouse Mode");
  currentMode = MODE_AIR_MOUSE;
  movingUp = false;
  movingDown = false;
  movingLeft = false;
  movingRight = false;
  smoothX = 0;
  smoothY = 0;
  lastMoveUpdate = millis();
  displayAirMouse();
}

void exitAirMouse() {
  Serial.println("Exiting Air Mouse Mode");
  currentMode = MODE_MENU;
  movingUp = false;
  movingDown = false;
  movingLeft = false;
  movingRight = false;

  if (dragMode && bleCombo.isConnected()) {
    bleCombo.release(MOUSE_LEFT);
    dragMode = false;
  }

  currentMenu = MAIN_MENU;
  currentSelection = 0;
  menuTop = 0;
  displayMenu();
}

// =====================================================
// KEYBOARD MODE BUTTONS
// =====================================================
void handleKeyboardPress(int index) {
  if (!bleCombo.isConnected()) return;

  switch (index) {
    case 0: // SELECT = Enter
      bleCombo.write(KEY_RETURN);
      Serial.println("Keyboard: Enter");
      break;
    case 1: // UP
      bleCombo.write(KEY_UP_ARROW);
      Serial.println("Keyboard: Up");
      break;
    case 2: // DOWN
      bleCombo.write(KEY_DOWN_ARROW);
      Serial.println("Keyboard: Down");
      break;
    case 3: // RIGHT
      bleCombo.write(KEY_RIGHT_ARROW);
      Serial.println("Keyboard: Right");
      break;
    case 4: // LEFT
      bleCombo.write(KEY_LEFT_ARROW);
      Serial.println("Keyboard: Left");
      break;
    case 5: // BACK
      exitKeyboardMode();
      break;
  }
}

void handleKeyboardNavigation() {
  if (currentMode != MODE_KEYBOARD) return;

  unsigned long currentTime = millis();

  for (int i = 0; i < 5; i++) {
    if (buttonHeld[i]) {
      if (currentTime - lastKeyPress >= keyRepeatDelay) {
        if (currentTime - lastKeyPress >= keyRepeatInterval) {
          handleKeyboardPress(i);
          lastKeyPress = currentTime;
        }
      }
    }
  }
}

void enterKeyboardMode() {
  Serial.println("Entering Keyboard Mode");
  currentMode = MODE_KEYBOARD;
  lastKeyPress = millis();
  displayKeyboardMode();
}

void exitKeyboardMode() {
  Serial.println("Exiting Keyboard Mode");
  currentMode = MODE_MENU;
  currentMenu = MAIN_MENU;
  currentSelection = 0;
  menuTop = 0;
  displayMenu();
}

// =====================================================
// AIR MOUSE UPDATE - WITH DEAD ZONE AND SMOOTHING
// =====================================================
void updateButtonMouse() {
  if (currentMode != MODE_AIR_MOUSE) return;

  if (!bleCombo.isConnected()) {
    return;
  }

  if (millis() - lastMoveUpdate < moveInterval) return;
  lastMoveUpdate = millis();

  int moveX = 0;
  int moveY = 0;

  // MPU Gyro control with dead zone and smoothing
  if (mpuPresent) {
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);

    float mult = gyroMultipliers[sensitivity];
    
    // X movement from Z-axis gyro (yaw) - with dead zone
    if (abs(g.gyro.z) > gyroDeadZone) {
      moveX = (int)(-g.gyro.z * 10.0 * mult);
    }
    
    // Y movement from X-axis gyro (pitch) - with dead zone
    if (abs(g.gyro.x) > gyroDeadZone) {
      moveY = (int)(-g.gyro.x * 10.0 * mult);
    }
    
    // Apply exponential smoothing for smoother cursor movement
    smoothX = smoothX * smoothingFactor + moveX * (1 - smoothingFactor);
    smoothY = smoothY * smoothingFactor + moveY * (1 - smoothingFactor);
    
    moveX = (int)smoothX;
    moveY = (int)smoothY;
  }

  // Button movement adds to gyro movement (for fine control)
  int speed = cursorSpeedValues[sensitivity];
  if (movingRight) moveX += speed;
  if (movingLeft) moveX -= speed;
  if (movingDown) moveY += speed;
  if (movingUp) moveY -= speed;

  // Send combined movement
  if (moveX != 0 || moveY != 0) {
    bleCombo.move(moveX, moveY);
  }
}

// =====================================================
// MENU NAVIGATION
// =====================================================
void moveUp() {
  int length = getCurrentMenuLength();
  if (length <= 0) return;

  currentSelection--;
  if (currentSelection < 0) {
    currentSelection = length - 1;
  }

  updateMenuScroll();
  displayMenu();
}

void moveDown() {
  int length = getCurrentMenuLength();
  if (length <= 0) return;

  currentSelection++;
  if (currentSelection >= length) {
    currentSelection = 0;
  }

  updateMenuScroll();
  displayMenu();
}

void goBack() {
  if (currentMenu != MAIN_MENU) {
    currentMenu = MAIN_MENU;
    currentSelection = 0;
    menuTop = 0;
    displayMenu();
  }
}

int getCurrentMenuLength() {
  switch (currentMenu) {
    case MAIN_MENU: return mainMenuLength;
    case MOUSE_MENU: return mouseLength;
    case KEYBOARD_MENU: return keyboardLength;
    case MEDIA_MENU: return mediaLength;
    case APP_MENU: return appLength;
    case CAMERA_MENU: return cameraLength;
    case SYSTEM_MENU: return systemLength;
    case SETTINGS_MENU: return bleSettingsLength;
    case SENSITIVITY_MENU: return sensitivityLength;
    case UNLOCK_MENU: return 1;
    default: return 0;
  }
}

void updateMenuScroll() {
  const int visibleItems = 4;
  if (currentSelection < menuTop) {
    menuTop = currentSelection;
  }
  if (currentSelection >= menuTop + visibleItems) {
    menuTop = currentSelection - visibleItems + 1;
  }
}

// =====================================================
// SELECT ITEM
// =====================================================
void selectItem() {
  switch (currentMenu) {
    case MAIN_MENU:
      switch (currentSelection) {
        case 0: openMenu(MOUSE_MENU); break;
        case 1: openMenu(KEYBOARD_MENU); break;
        case 2: openMenu(MEDIA_MENU); break;
        case 3: openMenu(APP_MENU); break;
        case 4: openMenu(CAMERA_MENU); break;
        case 5: openMenu(SYSTEM_MENU); break;
        case 6: openMenu(UNLOCK_MENU); break;
        case 7: openMenu(SETTINGS_MENU); break;
      }
      break;

    case MOUSE_MENU:
      triggerMouse(currentSelection);
      break;

    case KEYBOARD_MENU:
      triggerKeyboard(currentSelection);
      break;

    case MEDIA_MENU:
      triggerMedia(currentSelection);
      break;

    case APP_MENU:
      triggerApplication(currentSelection);
      break;

    case CAMERA_MENU:
      triggerCamera(currentSelection);
      break;

    case SYSTEM_MENU:
      triggerSystem(currentSelection);
      break;

    case SETTINGS_MENU:
      if (currentSelection == 0) {
        openMenu(SENSITIVITY_MENU);
      } else if (currentSelection == 1) {
        showMPUStatus();
      } else if (currentSelection == 2) {
        showBluetoothStatus();
      } else if (currentSelection == 3) {
        displayMenu();
      }
      break;

    case SENSITIVITY_MENU:
      sensitivity = currentSelection;
      currentMenu = SETTINGS_MENU;
      currentSelection = 0;
      menuTop = 0;
      displayMenu();
      break;

    case UNLOCK_MENU:
      triggerUnlock();
      break;
  }
}

void openMenu(MenuState menu) {
  currentMenu = menu;
  currentSelection = 0;
  menuTop = 0;
  displayMenu();
}

// =====================================================
// KEYBOARD SHORTCUTS
// =====================================================
void triggerKeyboard(int selection) {
  if (selection == 0) {
    enterKeyboardMode();
    return;
  }

  if (!bleCombo.isConnected()) return;

  switch (selection) {
    case 1:
      bleCombo.press(KEY_LEFT_CTRL);
      bleCombo.press((uint8_t)'c');
      bleCombo.releaseAll();
      break;
    case 2:
      bleCombo.press(KEY_LEFT_CTRL);
      bleCombo.press((uint8_t)'v');
      bleCombo.releaseAll();
      break;
    case 3:
      bleCombo.press(KEY_LEFT_CTRL);
      bleCombo.press((uint8_t)'x');
      bleCombo.releaseAll();
      break;
    case 4:
      bleCombo.press(KEY_LEFT_CTRL);
      bleCombo.press((uint8_t)'z');
      bleCombo.releaseAll();
      break;
    case 5:
      bleCombo.press(KEY_LEFT_CTRL);
      bleCombo.press((uint8_t)'y');
      bleCombo.releaseAll();
      break;
    case 6:
      bleCombo.press(KEY_LEFT_ALT);
      bleCombo.press(KEY_TAB);
      bleCombo.releaseAll();
      break;
    case 7:
      bleCombo.press(KEY_LEFT_GUI);
      bleCombo.press((uint8_t)'d');
      bleCombo.releaseAll();
      break;
    case 8:
      bleCombo.press(KEY_LEFT_GUI);
      bleCombo.press((uint8_t)'e');
      bleCombo.releaseAll();
      break;
    case 9:
      bleCombo.press(KEY_LEFT_GUI);
      bleCombo.press((uint8_t)'r');
      bleCombo.releaseAll();
      break;
    case 10:
      bleCombo.press(KEY_LEFT_GUI);
      bleCombo.press(KEY_PRTSC);
      bleCombo.releaseAll();
      break;
    case 11:
      bleCombo.press(KEY_LEFT_CTRL);
      bleCombo.press(KEY_LEFT_SHIFT);
      bleCombo.press(KEY_ESC);
      bleCombo.releaseAll();
      break;
  }
}

// =====================================================
// MEDIA CONTROLS
// =====================================================
void triggerMedia(int selection) {
  if (!bleCombo.isConnected()) return;

  switch (selection) {
    case 0: bleCombo.write(KEY_MEDIA_PLAY_PAUSE); break;
    case 1: bleCombo.write(KEY_MEDIA_NEXT_TRACK); break;
    case 2: bleCombo.write(KEY_MEDIA_PREVIOUS_TRACK); break;
    case 3: bleCombo.write(KEY_MEDIA_VOLUME_UP); break;
    case 4: bleCombo.write(KEY_MEDIA_VOLUME_DOWN); break;
    case 5: bleCombo.write(KEY_MEDIA_MUTE); break;
    case 6: bleCombo.write(KEY_MEDIA_STOP); break;
  }
}

// =====================================================
// APPLICATION LAUNCHER
// =====================================================
void triggerApplication(int selection) {
  if (!bleCombo.isConnected()) return;

  switch (selection) {
    case 0: runCommand("chrome"); break;
    case 1: runCommand("brave"); break;
    case 2: runCommand("vlc"); break;
    case 3: runCommand("calc"); break;
    case 4: runCommand("explorer"); break;
    case 5:
      bleCombo.press(KEY_LEFT_CTRL);
      bleCombo.press(KEY_LEFT_SHIFT);
      bleCombo.press(KEY_ESC);
      bleCombo.releaseAll();
      break;
  }
}

void runCommand(const char* command) {
  if (!bleCombo.isConnected()) return;

  bleCombo.press(KEY_LEFT_GUI);
  bleCombo.press((uint8_t)'r');
  bleCombo.releaseAll();
  delay(400);
  bleCombo.print(command);
  delay(100);
  bleCombo.write(KEY_RETURN);
}

// =====================================================
// SYSTEM COMMANDS
// =====================================================
void triggerSystem(int selection) {
  if (!bleCombo.isConnected()) return;

  switch (selection) {
    case 0:
      bleCombo.press(KEY_LEFT_GUI);
      bleCombo.press((uint8_t)'l');
      bleCombo.releaseAll();
      break;
    case 1:
      runCommand("rundll32.exe powrprof.dll,SetSuspendState 0,1,0");
      break;
    case 2:
      runCommand("shutdown /r /t 0");
      break;
    case 3:
      runCommand("shutdown /s /t 0");
      break;
    case 4:
      bleCombo.press(KEY_LEFT_GUI);
      bleCombo.press((uint8_t)'d');
      bleCombo.releaseAll();
      break;
    case 5:
      bleCombo.write(KEY_MEDIA_VOLUME_UP);
      break;
    case 6:
      bleCombo.write(KEY_MEDIA_VOLUME_DOWN);
      break;
    case 7:
      bleCombo.write(KEY_MEDIA_MUTE);
      break;
  }
}

// =====================================================
// CAMERA CONTROLS
// =====================================================
void triggerCamera(int selection) {
  if (!bleCombo.isConnected()) return;

  switch (selection) {
    case 0:
      runCommand("microsoft.windows.camera:");
      break;
    case 1:
      runCommand("C:\\Program Files\\obs-studio\\bin\\64bit\\obs64.exe");
      break;
    case 2:
      bleCombo.press(KEY_LEFT_GUI);
      bleCombo.press(KEY_PRTSC);
      bleCombo.releaseAll();
      break;
    case 3:
      bleCombo.write((uint8_t)' ');
      break;
  }
}

// =====================================================
// UNLOCK
// =====================================================
void triggerUnlock() {
  if (!bleCombo.isConnected()) return;

  bleCombo.print(unlockPassword);
  bleCombo.write(KEY_RETURN);
  delay(500);
  currentMenu = MAIN_MENU;
  currentSelection = 0;
  menuTop = 0;
  displayMenu();
}

// =====================================================
// MOUSE CONTROLS
// =====================================================
void triggerMouse(int selection) {
  switch (selection) {
    case 0:
      enterAirMouse();
      break;
    case 1:
      if (bleCombo.isConnected()) bleCombo.move(30, 0);
      break;
    case 2:
      if (bleCombo.isConnected()) bleCombo.move(-30, 0);
      break;
    case 3:
      if (bleCombo.isConnected()) bleCombo.move(0, -30);
      break;
    case 4:
      if (bleCombo.isConnected()) bleCombo.move(0, 30);
      break;
    case 5:
      if (bleCombo.isConnected()) bleCombo.click(MOUSE_LEFT);
      break;
    case 6:
      if (bleCombo.isConnected()) bleCombo.click(MOUSE_RIGHT);
      break;
    case 7:
      if (bleCombo.isConnected()) bleCombo.click(MOUSE_MIDDLE);
      break;
    case 8:
      if (bleCombo.isConnected()) bleCombo.move(0, 0, 3);
      break;
    case 9:
      if (bleCombo.isConnected()) bleCombo.move(0, 0, -3);
      break;
    case 10:
      dragMode = !dragMode;
      displayMenu();
      break;
  }
}

// =====================================================
// DISPLAY FUNCTIONS
// =====================================================
void displayAirMouse() {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);
  u8g2.drawXBMP(56, 0, 16, 16, icon_ble);
  
  u8g2.setCursor(0, 16);
  u8g2.print("AIR MOUSE");
  
  u8g2.setCursor(0, 28);
  if (mpuPresent) {
    u8g2.print("MPU + Buttons");
  } else {
    u8g2.print("Button Control");
  }
  
  u8g2.setCursor(0, 40);
  u8g2.print("Speed: ");
  switch (sensitivity) {
    case 0: u8g2.print("VERY SLOW"); break;
    case 1: u8g2.print("SLOW"); break;
    case 2: u8g2.print("MEDIUM"); break;
    case 3: u8g2.print("FAST"); break;
  }
  
  u8g2.setCursor(0, 52);
  if (dragMode) u8g2.print("DRAG MODE");
  
  u8g2.setCursor(0, 63);
  u8g2.print("SEL:Click BACK:Exit");
  
  u8g2.sendBuffer();
}

void displayKeyboardMode() {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);
  u8g2.drawXBMP(56, 0, 16, 16, icon_ble);
  
  u8g2.setCursor(0, 16);
  u8g2.print("KEYBOARD MODE");
  
  u8g2.setCursor(0, 28);
  u8g2.print("UP/DN/LF/RT = Arrows");
  u8g2.setCursor(0, 40);
  u8g2.print("SELECT = Enter");
  u8g2.setCursor(0, 52);
  u8g2.print("BACK = Exit");
  
  u8g2.sendBuffer();
}

void showMPUStatus() {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);
  CenteredStr(16, "MPU6050 STATUS");
  
  if (mpuPresent) {
    CenteredStr(32, "✅ Connected");
  } else {
    CenteredStr(32, "❌ Not Found");
  }
  
  CenteredStr(48, "Air Mouse: ");
  if (currentMode == MODE_AIR_MOUSE) {
    u8g2.print("ON");
  } else {
    u8g2.print("OFF");
  }
  
  CenteredStr(63, "BACK to exit");
  u8g2.sendBuffer();
  delay(1500);
  displayMenu();
}

void showBluetoothStatus() {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);
  CenteredStr(16, "BLUETOOTH");
  
  if (bleCombo.isConnected()) {
    CenteredStr(32, "✅ Connected");
  } else {
    CenteredStr(32, "⏳ Waiting...");
  }
  
  CenteredStr(48, "ESP32 Remote");
  CenteredStr(63, "BACK to exit");
  u8g2.sendBuffer();
  delay(1500);
  displayMenu();
}

void displayUnlockMenu() {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);
  u8g2.drawXBMP(56, 0, 16, 16, icon_ble);
  
  CenteredStr(20, "UNLOCK LAPTOP");
  CenteredStr(35, "Press SELECT");
  CenteredStr(50, "BACK = Cancel");
  
  u8g2.sendBuffer();
}

// =====================================================
// DISPLAY MENU
// =====================================================
void displayMenu() {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);
  u8g2.drawXBMP(56, 0, 16, 16, icon_ble);

  const char** items = nullptr;
  int length = 0;
  const char* title = "";

  switch (currentMenu) {
    case MAIN_MENU:
      items = mainMenuItems;
      length = mainMenuLength;
      title = "BLE Remote";
      break;
    case MOUSE_MENU:
      items = mouseItems;
      length = mouseLength;
      title = "Mouse";
      break;
    case KEYBOARD_MENU:
      items = keyboardItems;
      length = keyboardLength;
      title = "Keyboard";
      break;
    case MEDIA_MENU:
      items = mediaItems;
      length = mediaLength;
      title = "Media";
      break;
    case APP_MENU:
      items = appItems;
      length = appLength;
      title = "Apps";
      break;
    case CAMERA_MENU:
      items = cameraItems;
      length = cameraLength;
      title = "Camera";
      break;
    case SYSTEM_MENU:
      items = systemItems;
      length = systemLength;
      title = "System";
      break;
    case SETTINGS_MENU:
      items = bleSettingsItems;
      length = bleSettingsLength;
      title = "Settings";
      break;
    case SENSITIVITY_MENU:
      items = sensitivityItems;
      length = sensitivityLength;
      title = "Sensitivity";
      break;
    case UNLOCK_MENU:
      displayUnlockMenu();
      return;
    default:
      return;
  }

  // Draw title
  u8g2.drawBox(0, 0, 128, 12);
  u8g2.setDrawColor(0);
  u8g2.drawXBMP(2, 1, 10, 10, icon_ble);
  u8g2.setCursor(15, 9);
  u8g2.print(title);
  u8g2.setDrawColor(1);
  u8g2.drawLine(0, 12, 128, 12);

  // Draw menu items
  const int visibleItems = 4;
  int startY = 16;
  int endItem = min(menuTop + visibleItems, length);

  for (int i = menuTop; i < endItem; i++) {
    int y = startY + (i - menuTop) * 10;
    u8g2.setCursor(0, y);
    
    if (i == currentSelection) {
      u8g2.print("> ");
    } else {
      u8g2.print("  ");
    }
    u8g2.print(items[i]);
  }

  // Status bar
  u8g2.setCursor(0, 63);
  if (bleCombo.isConnected())
    u8g2.print("BT:OK");
  else
    u8g2.print("BT:WAIT");

  if (mpuPresent)
    u8g2.print(" MPU:OK");
  else
    u8g2.print(" MPU:--");

  if (currentMode == MODE_AIR_MOUSE)
    u8g2.print(" MOUSE");
  else if (currentMode == MODE_KEYBOARD)
    u8g2.print(" KEYBD");

  u8g2.sendBuffer();
}