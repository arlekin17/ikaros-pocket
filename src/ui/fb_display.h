#ifndef FB_DISPLAY_H
#define FB_DISPLAY_H

#include <string>
#include <vector>
#include <cstdint>
#include "core/wifi.h"
#include "core/network.h"

// ============================================================
//   КОНСТАНТЫ ЭКРАНА
// ============================================================
#define SCREEN_W 128
#define SCREEN_H 128
#define FB_DEVICE "/dev/fb1"

// ============================================================
//   ЦВЕТА RGB565
// ============================================================
#define COLOR_BLACK     0x0000
#define COLOR_WHITE     0xFFFF
#define COLOR_RED       0xF800
#define COLOR_GREEN     0x07E0
#define COLOR_BLUE      0x001F
#define COLOR_YELLOW    0xFFE0
#define COLOR_CYAN      0x07FF
#define COLOR_MAGENTA   0xF81F
#define COLOR_GRAY      0x8410
#define COLOR_DIM_GREEN 0x0240
#define COLOR_DIM_CYAN  0x0184
#define COLOR_DIM_GRAY  0x4208

// ============================================================
//   ГЛОБАЛЬНЫЕ ПЕРЕМЕННЫЕ
// ============================================================
extern const std::string MENU_NAMES[];
extern const int MENU_ITEMS;
extern int g_port_scroll;

// ============================================================
//   ИНИЦИАЛИЗАЦИЯ / ОЧИСТКА
// ============================================================
bool init_display();
void cleanup_display();

// ============================================================
//   БАЗОВЫЕ ФУНКЦИИ РИСОВАНИЯ
// ============================================================
void draw_fill(uint16_t color);
void draw_pixel(int x, int y, uint16_t color);
void draw_line(int x1, int y1, int x2, int y2, uint16_t color);
void draw_rect(int x, int y, int w, int h, uint16_t color);
void draw_rect_filled(int x, int y, int w, int h, uint16_t color);
void draw_text(int x, int y, const std::string& text, uint16_t color);
void draw_text_small(int x, int y, const std::string& text, uint16_t color);

// ============================================================
//   ОТРИСОВКА ЭКРАНОВ
// ============================================================
void draw_menu(int selected);
void draw_wifi_select();
void draw_capturing();
void draw_capture_success();
void draw_scanning();
void draw_scan_results();
void draw_networks_menu(const std::vector<WiFiNetwork>& networks, int selected, int scroll_offset);
void draw_decrypt_menu(int selected);

// ============================================================
//   ФАЙЛОВЫЙ МЕНЕДЖЕР
// ============================================================
void draw_file_manager();
void draw_file_viewer();

// ============================================================
//   ГЛАВНЫЙ РЕНДЕРИНГ
// ============================================================
void render_frame(int selected);

#endif // FB_DISPLAY_H
