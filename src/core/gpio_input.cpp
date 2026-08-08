#include "gpio_input.h"
#ifdef USE_DEVICE_DISPLAY
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <linux/spi/spidev.h>
#endif
#include <iostream>
#include <chrono>
#include <thread>
#include <SDL2/SDL.h>

// ============================================================
//   ИНИЦИАЛИЗАЦИЯ GPIO ЧЕРЕЗ /dev/gpiomem
// ============================================================

#ifdef USE_DEVICE_DISPLAY
static int gpio_fd = -1;
static volatile uint32_t *gpio_map = NULL;

// Смещения регистров GPIO
#define GPIO_BASE    0x200000
#define GPIO_SET     0x1C  // Установить биты (включает pull-up/down)
#define GPIO_CLR     0x28  // Очистить биты
#define GPIO_PULL    0x94  // Регистр управления pull-up/down
#define GPIO_PULLCLK 0x98  // Тактирование pull-up/down

// Макросы для настройки пинов
#define INP_GPIO(g) *(gpio_map+((g)/10)) &= ~(7<<(((g)%10)*3))
#define OUT_GPIO(g) *(gpio_map+((g)/10)) |= (1<<(((g)%10)*3))
#define GET_GPIO(g) (*(gpio_map+((g)/10))>>(((g)%10)*3))&7

// Функция установки pull-up резистора
void gpio_pull_up_dn(int gpio, int pud) {
    *(gpio_map + GPIO_PULL/4) = pud & 0x3;
    usleep(5);
    *(gpio_map + GPIO_PULLCLK/4) = (1 << gpio);
    usleep(5);
    *(gpio_map + GPIO_PULL/4) = 0;
    *(gpio_map + GPIO_PULLCLK/4) = 0;
}

// Чтение состояния GPIO пина
int gpio_read(int gpio) {
    return (GET_GPIO(gpio)) ? 1 : 0;
}
#endif

bool gpio_input_init() {
#ifdef USE_DEVICE_DISPLAY
    // Открываем /dev/gpiomem
    gpio_fd = open("/dev/gpiomem", O_RDWR | O_SYNC);
    if (gpio_fd < 0) {
        std::cerr << "Failed to open /dev/gpiomem! Try running as root." << std::endl;
        return false;
    }

    // Маппинг памяти
    gpio_map = (uint32_t *)mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, gpio_fd, 0);
    if (gpio_map == MAP_FAILED) {
        std::cerr << "Failed to mmap GPIO!" << std::endl;
        close(gpio_fd);
        return false;
    }

    // Настраиваем все пины кнопок как входы с pull-up
    int pins[] = {PIN_KEY1, PIN_KEY2, PIN_KEY3, PIN_JOY_UP, PIN_JOY_DOWN, 
                  PIN_JOY_LEFT, PIN_JOY_RIGHT, PIN_JOY_PRESS};
    
    for (int pin : pins) {
        INP_GPIO(pin);  // Режим входа
        gpio_pull_up_dn(pin, 2);  // Pull-up (pud=2)
    }

    std::cout << "✅ GPIO input initialized successfully via /dev/gpiomem!" << std::endl;
#else
    std::cout << "ℹ️  GPIO input disabled (emulator mode)" << std::endl;
#endif
    return true;
}

void gpio_input_cleanup() {
#ifdef USE_DEVICE_DISPLAY
    if (gpio_map != NULL && gpio_map != MAP_FAILED) {
        munmap((void*)gpio_map, 4096);
    }
    if (gpio_fd >= 0) {
        close(gpio_fd);
    }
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
    if (gpio_read(PIN_KEY1) == 0)      mask |= (1 << 0);  // KEY1
    if (gpio_read(PIN_KEY2) == 0)      mask |= (1 << 1);  // KEY2
    if (gpio_read(PIN_KEY3) == 0)      mask |= (1 << 2);  // KEY3
    if (gpio_read(PIN_JOY_UP) == 0)    mask |= (1 << 3);  // UP
    if (gpio_read(PIN_JOY_DOWN) == 0)  mask |= (1 << 4);  // DOWN
    if (gpio_read(PIN_JOY_LEFT) == 0)  mask |= (1 << 5);  // LEFT
    if (gpio_read(PIN_JOY_RIGHT) == 0) mask |= (1 << 6);  // RIGHT
    if (gpio_read(PIN_JOY_PRESS) == 0) mask |= (1 << 7);  // PRESS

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
