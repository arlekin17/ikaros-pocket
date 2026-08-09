#include "gpio_input.h"
#include <iostream>
#include <fstream>
#include <string>
#include <unistd.h>

// Распиновка Waveshare 1.44" LCD HAT
#define PIN_JOY_UP    6
#define PIN_JOY_DOWN  19
#define PIN_JOY_LEFT  5
#define PIN_JOY_RIGHT 26
#define PIN_JOY_PRESS 13
#define PIN_KEY1      21
#define PIN_KEY2      20
#define PIN_KEY3      16

static const int PINS[] = {
    PIN_JOY_UP, PIN_JOY_DOWN, PIN_JOY_LEFT, PIN_JOY_RIGHT, 
    PIN_JOY_PRESS, PIN_KEY1, PIN_KEY2, PIN_KEY3
};
static const int NUM_PINS = 8;

// Состояние кнопок для антидребезга (1 = отжата, 0 = нажата, т.к. активный низкий уровень)
static int last_state[NUM_PINS] = {1, 1, 1, 1, 1, 1, 1, 1};
static Uint32 last_time[NUM_PINS] = {0};
static const Uint32 DEBOUNCE_MS = 50; // 50 мс задержка от дребезга контактов

bool init_gpio_input() {
    for (int i = 0; i < NUM_PINS; i++) {
        std::string pin_str = std::to_string(PINS[i]);
        
        // 1. Экспортируем пин в sysfs
        std::ofstream export_file("/sys/class/gpio/export");
        if (export_file.is_open()) {
            export_file << pin_str;
            export_file.close();
            usleep(100000); // Ждем 100мс, пока ядро создаст файлы
        }
        
        // 2. Настраиваем как вход (in)
        std::string dir_path = "/sys/class/gpio/gpio" + pin_str + "/direction";
        std::ofstream dir_file(dir_path);
        if (dir_file.is_open()) {
            dir_file << "in";
            dir_file.close();
        }
    }
    std::cout << "[GPIO] Input initialized successfully" << std::endl;
    return true;
}

void cleanup_gpio_input() {
    for (int i = 0; i < NUM_PINS; i++) {
        std::string pin_str = std::to_string(PINS[i]);
        std::ofstream unexport_file("/sys/class/gpio/unexport");
        if (unexport_file.is_open()) {
            unexport_file << pin_str;
            unexport_file.close();
        }
    }
}

SDL_Keycode poll_gpio_buttons() {
    Uint32 now = SDL_GetTicks();
    
    for (int i = 0; i < NUM_PINS; i++) {
        std::string pin_str = std::to_string(PINS[i]);
        std::string val_path = "/sys/class/gpio/gpio" + pin_str + "/value";
        
        std::ifstream val_file(val_path);
        if (!val_file.is_open()) continue;
        
        int state;
        val_file >> state;
        val_file.close();
        
        // Кнопка нажата (state == 0) И ранее была отжата (last_state == 1) 
        // И прошло достаточно времени с последнего срабатывания (антидребезг)
        if (state == 0 && last_state[i] == 1 && (now - last_time[i] > DEBOUNCE_MS)) {
            last_state[i] = 0;
            last_time[i] = now;
            
            // Возвращаем соответствующий код клавиши SDL!
            switch(PINS[i]) {
                case PIN_JOY_UP:    return SDLK_UP;
                case PIN_JOY_DOWN:  return SDLK_DOWN;
                case PIN_JOY_LEFT:  return SDLK_LEFT;
                case PIN_JOY_RIGHT: return SDLK_RIGHT;
                case PIN_JOY_PRESS: return SDLK_RETURN; // Enter
                case PIN_KEY1:      return SDLK_1;
                case PIN_KEY2:      return SDLK_2;
                case PIN_KEY3:      return SDLK_3; // Back / Escape
            }
        }
        
        // Если кнопку отпустили, сбрасываем состояние, чтобы можно было нажать снова
        if (state == 1) {
            last_state[i] = 1;
        }
    }
    
    return SDLK_UNKNOWN; // Ничего не нажато
}
