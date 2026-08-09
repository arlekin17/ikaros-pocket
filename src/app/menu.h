#ifndef MENU_H
#define MENU_H

#include <string>

// ============================================================
//   ДАННЫЕ МЕНЮ
// ============================================================
//
// Определения MENU_NAMES и MENU_ITEMS находятся в app/menu.cpp.
//
// Они используются:
//
//   app/event_handler.cpp
//   ui/fb_display.cpp
//   ui/sdl_display.cpp
//
// Поэтому здесь они объявляются как extern.
//
// ============================================================

extern const std::string MENU_NAMES[];
extern const int MENU_ITEMS;

// ============================================================
//   ДЕЙСТВИЯ МЕНЮ
// ============================================================

void action_capture();
void action_convert();
void action_decrypt();
void action_scan();
void action_files();

#endif // MENU_H