#ifndef GPIO_INPUT_H
#define GPIO_INPUT_H

#include <cstdint>

// === Пины GPIO для кнопок (BCM numbering) ===
#define PIN_KEY1      21   // Кнопка 1
#define PIN_KEY2      20   // Кнопка 2
#define PIN_KEY3      16   // Кнопка 3
#define PIN_JOY_UP     6   // Джойстик вверх
#define PIN_JOY_DOWN  19   // Джойстик вниз
#define PIN_JOY_LEFT   5   // Джойстик влево
#define PIN_JOY_RIGHT 26   // Джойстик вправо
#define PIN_JOY_PRESS 13   // Джойстик нажатие

// === Коды клавиш ===
#define KEY_NONE      0
#define KEY_UP        1
#define KEY_DOWN      2
#define KEY_LEFT      3
#define KEY_RIGHT     4
#define KEY_ENTER     5
#define KEY_BACK      6
#define KEY_STOP      7

// === Инициализация и очистка ===
bool gpio_input_init();
void gpio_input_cleanup();

// === Опрос кнопок ===
uint8_t gpio_read_keys();  // Возвращает битовую маску нажатых кнопок
int gpio_get_keypress();   // Блокирующий опрос одной кнопки

// === Преобразование кода кнопки в действие ===
int gpio_key_to_action(uint8_t key);

#endif // GPIO_INPUT_H
