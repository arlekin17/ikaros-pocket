#ifndef UI_DISPLAY_H
#define UI_DISPLAY_H

#include <cstdint>
#include <string>
#include <vector>

#include "core/wifi.h"
#include "core/network.h"

// ============================================================
//   КОНСТАНТЫ ЭКРАНА
// ============================================================

#define SCREEN_W 128
#define SCREEN_H 128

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

void draw_line(
    int x1,
    int y1,
    int x2,
    int y2,
    uint16_t color
);

void draw_rect(
    int x,
    int y,
    int w,
    int h,
    uint16_t color
);

void draw_rect_filled(
    int x,
    int y,
    int w,
    int h,
    uint16_t color
);

// pt_size используется только SDL-бэкендом.
// fb-бэкенд может игнорировать или выбирать мелкий шрифт для маленьких значений.
void draw_text(
    int x,
    int y,
    const std::string& text,
    uint16_t color,
    int pt_size = 0
);

void draw_text_small(
    int x,
    int y,
    const std::string& text,
    uint16_t color
);

// ============================================================
//   ОТРИСОВКА ЭКРАНОВ
// ============================================================

void draw_menu(int selected);

void draw_wifi_select();

void draw_capturing();

void draw_capture_success();

void draw_scanning();

void draw_scan_results();

void draw_networks_menu(
    const std::vector<WiFiNetwork>& networks,
    int selected,
    int scroll_offset
);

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

// ============================================================
//   ВСПОМОГАТЕЛЬНОЕ ПРЕОБРАЗОВАНИЕ ЦВЕТА
// ============================================================

inline void rgb565_to_rgb888(
    uint16_t color,
    uint8_t& r,
    uint8_t& g,
    uint8_t& b
) {
    r = static_cast<uint8_t>(((color >> 11) & 0x1F) << 3);
    g = static_cast<uint8_t>(((color >> 5)  & 0x3F) << 2);
    b = static_cast<uint8_t>((color & 0x1F) << 3);

    // Заполняем младшие биты, чтобы цвета были чуть более корректными.
    r |= static_cast<uint8_t>(r >> 5);
    g |= static_cast<uint8_t>(g >> 6);
    b |= static_cast<uint8_t>(b >> 5);
}

#endif // UI_DISPLAY_H