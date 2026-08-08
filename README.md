
---

# Ikaros-Pocket

Портативный инструмент для анализа Wi-Fi и сетевой разведки на базе Raspberry Pi Zero 2W.  
Управление через TFT-экран 128x128 (ST7735S), джойстик и три кнопки.

---

## Возможности

- Захват WPA Handshake (airodump-ng)
- Конвертация .cap в .22000 (hcxpcapngtool)
- Расшифровка хэшей (локально или удалённо через SSH)
- Сканирование локальной сети (nmap)
- Полностью автономный интерфейс на TFT-экране 1.44" (Waveshare, ST7735S)

---

## Аппаратное обеспечение

### Дисплей
- **Модель**: Waveshare 1.44" TFT LCD
- **Контроллер**: ST7735S
- **Разрешение**: 128x128 пикселей
- **Интерфейс**: SPI

### Подключение дисплея (GPIO BCM)

| PIN | Описание       | GPIO (BCM) |
|-----|----------------|------------|
| VCC | Питание 3.3V   | 3.3V       |
| GND | Земля          | GND        |
| SCK | SPI Clock      | GPIO 11    |
| SDA | SPI MOSI       | GPIO 10    |
| CS  | Chip Select    | GPIO 8     |
| DC  | Data/Command   | GPIO 25    |
| RST | Reset          | GPIO 27    |
| BL  | Backlight      | GPIO 24    |

### Кнопки и джойстик (GPIO BCM)

| Элемент        | GPIO (BCM) | Описание              |
|----------------|------------|-----------------------|
| KEY1           | GPIO 21    | Кнопка 1 / Выбор      |
| KEY2           | GPIO 20    | Кнопка 2 / Стоп       |
| KEY3           | GPIO 16    | Кнопка 3 / Назад      |
| Joystick UP    | GPIO 6     | Вверх                 |
| Joystick DOWN  | GPIO 19    | Вниз                  |
| Joystick LEFT  | GPIO 5     | Влево                 |
| Joystick RIGHT | GPIO 26    | Вправо                |
| Joystick PRESS | GPIO 13    | Нажатие джойстика     |

---

## Структура проекта

```
src/
├── main.cpp              # Точка входа
├── ui/
│   ├── sdl_display.cpp/h # Эмуляция дисплея (SDL2)
│   └── st7735_display.*  # Дисплей ST7735S (SPI)
├── core/
│   ├── gpio_input.*      # GPIO кнопки и джойстик
│   ├── input.cpp/h       # Ввод с клавиатуры (эмулятор)
│   ├── wifi.cpp/h        # Wi-Fi сканирование и захват
│   ├── crypto.cpp/h      # Конвертация и расшифровка
│   ├── network.cpp/h     # Nmap сканирование
│   └── utils.cpp/h       # Вспомогательные функции
└── app/
    ├── menu.cpp/h        # Логика меню
    ├── app_state.cpp/h   # Состояния приложения
    └── event_handler.*   # Обработчик событий
```

---

## Установка и запуск

### Зависимости

#### Для эмулятора (ПК)
```bash
# Arch Linux
sudo pacman -S sdl2 sdl2_ttf sdl2_image

# Debian / Ubuntu
sudo apt install libsdl2-dev libsdl2-ttf-dev libsdl2-image-dev
```

#### Для Raspberry Pi (устройство)
```bash
# Установка wiringPi
sudo apt install wiringpi

# Инструменты для Wi-Fi и сети
sudo apt install aircrack-ng hcxtools hashcat nmap curl
```

### Сборка

```bash
make clean

# Эмулятор на ПК
make emulate

# Сборка для Raspberry Pi (с дисплеем и GPIO)
make device

# Веб-версия (без дисплея)
make web
```

### Запуск

```bash
# На устройстве
sudo ./cyberdeck

#或在 эмуляторе
./emulator
```

---

## Эмуляция на ПК

Для разработки без железа доступна эмуляция через SDL2.

```bash
# Установка SDL2 (Arch)
sudo pacman -S sdl2 sdl2_ttf sdl2_image

# Запуск
make emulate
```

Управление в эмуляторе:

| Клавиша | Действие |
|---------|----------|
| ↑ / ↓   | Навигация по меню |
| Enter / 1 | Выбор пункта |
| 2       | Остановка захвата |
| 3       | Назад / выход |
| Esc     | Выход из программы |

---

## Управление на устройстве

### Джойстик

| Элемент | Действие |
|---------|----------|
| Вверх/Вниз | Навигация по меню |
| Влево/Вправо | Переключение между устройствами (nmap) |
| Нажатие | Выбор / запуск |

### Кнопки

| Кнопка | Действие |
|--------|----------|
| KEY1   | Выбор / запуск |
| KEY2   | Остановка захвата |
| KEY3   | Назад / выход |

---

## Лицензия

GNU General Public License v3.0

---

## Автор

ar1ekin

---
