#ifndef UTILS_H
#define UTILS_H

#include <Arduino.h>

// =================================================
// EXTERN - These are defined in utils.cpp
// =================================================
extern const int buttonPins[6];
extern unsigned long lastPress[6];

// =================================================
// BUTTON FUNCTIONS
// =================================================
bool isButtonPressed(int pin);

// =================================================
// DISPLAY FUNCTIONS
// =================================================
void CenteredStr(uint8_t y, const char* text);

// =================================================
// TIME FUNCTIONS
// =================================================
String getTimestampStr();

// =================================================
// WIFI FUNCTIONS
// =================================================
void disableWiFi();
void enableWiFi();

// =================================================
// STORAGE INFO FUNCTIONS
// =================================================
void printStorageInfo();
String getStorageInfoString();
void drawStorageInfoOLED();

#endif