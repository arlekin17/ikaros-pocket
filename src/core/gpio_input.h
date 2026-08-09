#ifndef CORE_GPIO_INPUT_H
#define CORE_GPIO_INPUT_H

#include "core/input.h"

// ============================================================
//   GPIO INPUT
// ============================================================
//
// Опрос физических кнопок Waveshare 1.44" LCD HAT.
//
// Возвращаем не SDL_Keycode, а общий InputKey, чтобы ввод
// был независим от SDL.
//
// ============================================================

bool init_gpio_input();
void cleanup_gpio_input();

InputKey poll_gpio_buttons();

#endif // CORE_GPIO_INPUT_H