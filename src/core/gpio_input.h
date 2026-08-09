
#ifndef GPIO_INPUT_H
#define GPIO_INPUT_H

#include <SDL2/SDL.h>

// Инициализация GPIO пинов (вызывать один раз при старте)
bool init_gpio_input();

// Очистка и освобождение пинов (вызывать перед выходом из программы)
void cleanup_gpio_input();

// Опрос кнопок. Возвращает код клавиши (например, SDLK_UP) 
// или SDLK_UNKNOWN, если ничего не нажато.
SDL_Keycode poll_gpio_buttons();

#endif 