#ifndef MENU_H
#define MENU_H

#include <string>

// Глобальные переменные меню
extern const std::string MENU_NAMES[];
extern const int MENU_ITEMS;

void action_capture();
void action_convert();
void action_decrypt();
void action_scan();
void action_schedule();
void action_files();

#endif