#include "gpio_input.h"
#ifdef USE_DEVICE_DISPLAY
#include <wiringPi.h>
#endif
#include <iostream>
#include <chrono>
#include <thread>
#include <SDL2/SDL.h>

// ============================================================
//   ИНИЦИАЛИЗАЦИЯ GPIO
// ============================================================

bool gpio_input_init() {
#ifdef USE_DEVICE_DISPLAY
    // Инициализация wiringPi (если ещё не инициализирована)
    static bool initialized = false;
    if (!initialized) {
        if (wiringPiSetupGpio() == -1) {
            std::cerr << "Failed to initialize wiringPi for GPIO input!" << std::endl;
            return false;
        }
        initialized = true;
    }

    // Настраиваем все пины кнопок как входы с pull-up
    pinMode(PIN_KEY1, INPUT);
    pullUpDnControl(PIN_KEY1, PUD_UP);

    pinMode(PIN_KEY2, INPUT);
    pullUpDnControl(PIN_KEY2, PUD_UP);

    pinMode(PIN_KEY3, INPUT);
    pullUpDnControl(PIN_KEY3, PUD_UP);

    pinMode(PIN_JOY_UP, INPUT);
    pullUpDnControl(PIN_JOY_UP, PUD_UP);

    pinMode(PIN_JOY_DOWN, INPUT);
    pullUpDnControl(PIN_JOY_DOWN, PUD_UP);

    pinMode(PIN_JOY_LEFT, INPUT);
    pullUpDnControl(PIN_JOY_LEFT, PUD_UP);

    pinMode(PIN_JOY_RIGHT, INPUT);
    pullUpDnControl(PIN_JOY_RIGHT, PUD_UP);

    pinMode(PIN_JOY_PRESS, INPUT);
    pullUpDnControl(PIN_JOY_PRESS, PUD_UP);

    std::cout << "✅ GPIO input initialized successfully!" << std::endl;
#else
    std::cout << "ℹ️  GPIO input disabled (emulator mode)" << std::endl;
#endif
    return true;
}

void gpio_input_cleanup() {
#ifdef USE_DEVICE_DISPLAY
    // wiringPi не требует явной очистки
#endif
    std::cout << "GPIO input cleanup complete." << std::endl;
}

// ============================================================
//   ЧТЕНИЕ СОСТОЯНИЯ КНОПОК
// ============================================================

uint8_t gpio_read_keys() {
#ifdef USE_DEVICE_DISPLAY
    uint8_t mask = 0;

    // Кнопки активны при низком уровне (pull-up резисторы)
    if (digitalRead(PIN_KEY1) == LOW)      mask |= (1 << 0);  // KEY1
    if (digitalRead(PIN_KEY2) == LOW)      mask |= (1 << 1);  // KEY2
    if (digitalRead(PIN_KEY3) == LOW)      mask |= (1 << 2);  // KEY3
    if (digitalRead(PIN_JOY_UP) == LOW)    mask |= (1 << 3);  // UP
    if (digitalRead(PIN_JOY_DOWN) == LOW)  mask |= (1 << 4);  // DOWN
    if (digitalRead(PIN_JOY_LEFT) == LOW)  mask |= (1 << 5);  // LEFT
    if (digitalRead(PIN_JOY_RIGHT) == LOW) mask |= (1 << 6);  // RIGHT
    if (digitalRead(PIN_JOY_PRESS) == LOW) mask |= (1 << 7);  // PRESS

    return mask;
#else
    return 0;  // В режиме эмулятора всегда 0
#endif
}

// ============================================================
//   ПРЕОБРАЗОВАНИЕ КОДА КНОПКИ В ДЕЙСТВИЕ
// ============================================================

int gpio_key_to_action(uint8_t key) {
    switch (key) {
        case (1 << 3):  // JOY UP
            return 1000;  // Код вверх (совместим с get_keypress)
        case (1 << 4):  // JOY DOWN
            return 1001;  // Код вниз
        case (1 << 5):  // JOY LEFT
            return 2000;  // Код влево
        case (1 << 6):  // JOY RIGHT
            return 2001;  // Код вправо
        case (1 << 7):  // JOY PRESS или KEY1
            return SDLK_RETURN;  // Enter
        case (1 << 0):  // KEY1
            return SDLK_1;
        case (1 << 1):  // KEY2
            return SDLK_2;  // Стоп
        case (1 << 2):  // KEY3
            return SDLK_3;  // Назад
        default:
            return KEY_NONE;
    }
}

// ============================================================
//   БЛОКИРУЮЩИЙ ОПРОС ОДНОЙ КНОПКИ
// ============================================================

int gpio_get_keypress() {
#ifdef USE_DEVICE_DISPLAY
    static uint8_t last_mask = 0;
    const int DEBOUNCE_DELAY = 50;  // мс для антидребезга

    while (true) {
        uint8_t mask = gpio_read_keys();

        // Ищем нажатия (переход из 1 в 0)
        if (mask != last_mask && mask != 0) {
            // Антидребезг: ждём немного и проверяем снова
            std::this_thread::sleep_for(std::chrono::milliseconds(DEBOUNCE_DELAY));
            uint8_t mask2 = gpio_read_keys();
            if (mask2 == mask && mask2 != 0) {
                last_mask = mask;

                // Определяем, какая кнопка нажата (приоритет джойстику)
                if (mask & (1 << 3)) return gpio_key_to_action(1 << 3);  // UP
                if (mask & (1 << 4)) return gpio_key_to_action(1 << 4);  // DOWN
                if (mask & (1 << 5)) return gpio_key_to_action(1 << 5);  // LEFT
                if (mask & (1 << 6)) return gpio_key_to_action(1 << 6);  // RIGHT
                if (mask & (1 << 7)) return gpio_key_to_action(1 << 7);  // PRESS
                if (mask & (1 << 0)) return gpio_key_to_action(1 << 0);  // KEY1
                if (mask & (1 << 1)) return gpio_key_to_action(1 << 1);  // KEY2
                if (mask & (1 << 2)) return gpio_key_to_action(1 << 2);  // KEY3
            }
        } else if (mask == 0) {
            last_mask = 0;  // Все кнопки отпущены
        }

        // Небольшая задержка чтобы не грузить CPU
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
#else
    // В режиме эмулятора эта функция не используется
    return KEY_NONE;
#endif
}
