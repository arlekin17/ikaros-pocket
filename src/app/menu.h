#ifndef APP_MENU_H
#define APP_MENU_H

#include <string>

// Если пунктов станет больше, просто увеличь количество пунктов
// и добавь их в menu_data.cpp.
static constexpr int MENU_ITEMS = 6;

extern const std::string MENU_NAMES[MENU_ITEMS];
extern int g_selected;

void action_capture();
void action_convert();
void action_decrypt();
void action_scan();
void action_files();
void action_wifi();
#endif // APP_MENU_H
