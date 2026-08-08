#ifndef ST7735_DISPLAY_H
#define ST7735_DISPLAY_H

#include <cstdint>
#include <cstddef>

// === Пины GPIO (BCM numbering) ===
#define PIN_DC    25   // Data/Command
#define PIN_RST   27   // Reset
#define PIN_CS    8    // Chip Select (CE0)
#define PIN_SCLK  11   // SPI Clock
#define PIN_MOSI  10   // SPI Data
#define PIN_BL    24   // Backlight

// === Размеры экрана ===
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 128

// === Цвета (RGB565) ===
#define COLOR_BLACK       0x0000
#define COLOR_WHITE       0xFFFF
#define COLOR_RED         0xF800
#define COLOR_GREEN       0x07E0
#define COLOR_BLUE        0x001F
#define COLOR_YELLOW      0xFFE0
#define COLOR_CYAN        0x07FF
#define COLOR_MAGENTA     0xF81F
#define COLOR_GRAY        0x8410
#define COLOR_DARK_GRAY   0x4208

// === Инициализация и очистка ===
bool st7735_init();
void st7735_cleanup();
void st7735_clear(uint16_t color);
void st7735_set_backlight(bool on);

// === Рисование пикселей ===
void st7735_draw_pixel(int x, int y, uint16_t color);
void st7735_draw_line(int x0, int y0, int x1, int y1, uint16_t color);
void st7735_draw_rect(int x, int y, int w, int h, uint16_t color);
void st7735_fill_rect(int x, int y, int w, int h, uint16_t color);
void st7735_draw_circle(int x0, int y0, int r, uint16_t color);

// === Работа с буфером кадра ===
void st7735_set_window(int x0, int y0, int x1, int y1);
void st7735_send_buffer(const uint16_t* buffer, size_t len);
uint16_t* st7735_get_framebuffer();
void st7735_update_display();

// === Вспомогательные функции ===
uint16_t rgb_to_rgb565(uint8_t r, uint8_t g, uint8_t b);

#endif // ST7735_DISPLAY_H
