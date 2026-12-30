#ifndef MENU_H
#define MENU_H

#include <Arduino.h>
#include "config.h"
// menu.h
#define MAX_MENU_ITEMS 30  // Was 20, increase for new modules
struct MenuItem {
  char name[MAX_ITEM_LENGTH];
  int iconIndex;
  void (*setupFunc)();
  void (*loopFunc)();
};

void drawMenu();
void drawScrollingMenu(const char** items, int itemCount, int selected, int maxVisible, const char* title, int iconIndex);
void addMenuItem(const char* name, int iconIdx, void (*setup)(), void (*loop)());
void initMenu();
void enterModule(int index);
void exitModule();

extern MenuItem menuItems[MAX_MENU_ITEMS];
extern int itemCount;
extern int selectedItem;
extern int currentScreen;

#endif