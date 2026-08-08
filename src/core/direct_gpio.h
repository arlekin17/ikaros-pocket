#ifndef DIRECT_GPIO_H
#define DIRECT_GPIO_H

#include <cstdint>

#ifdef USE_DEVICE_DISPLAY

// Инициализация прямого доступа к GPIO
bool direct_gpio_init();
void direct_gpio_cleanup();

// Настройка пина как выход
void gpio_set_output(int gpio);

// Настройка пина как вход
void gpio_set_input(int gpio);

// Установка значения пина (HIGH=1, LOW=0)
void gpio_write(int gpio, int value);

// Чтение значения пина
int gpio_read_pin(int gpio);

#endif // USE_DEVICE_DISPLAY

#endif // DIRECT_GPIO_H
