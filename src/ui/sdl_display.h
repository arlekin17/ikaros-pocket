#ifndef SDL_DISPLAY_H
#define SDL_DISPLAY_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <string>
#include <vector>
#include "core/wifi.h"
#include "core/network.h"

// ============================================================
//   ГЛОБАЛЬНЫЕ ПЕРЕМЕННЫЕ
// ============================================================
extern const std::string MENU_NAMES[];
extern const int MENU_ITEMS;
extern SDL_Renderer* g_renderer;
extern SDL_Window* g_window;
extern TTF_Font* g_font;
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
void draw_text(int x, int y, const std::string& text, SDL_Color color, int pt_size = 0);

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
//   ЗАГРУЗКА PNG
// ============================================================
bool load_texture_from_png(const char* filename, SDL_Texture** out_texture, int* w, int* h);
void render_texture(SDL_Texture* texture, int x, int y, int w, int h);

// ============================================================
//   ГЛАВНЫЙ РЕНДЕРИНГ
// ============================================================
void render_frame(int selected);

#endif