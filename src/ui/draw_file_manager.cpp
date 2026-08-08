#include "ui/sdl_display.h"
#include "app/app_state.h"
#include "core/file_manager.h"
#include "core/text_viewer.h"
#ifndef USE_DEVICE_DISPLAY
#include <SDL2/SDL.h>
#include <string>
#include <algorithm>

extern SDL_Renderer* g_renderer;
extern const int SCREEN_W;
extern const int SCREEN_H;

// ============================================================
//   ПИКСЕЛЬНЫЕ ИКОНКИ 8x8
// ============================================================
const uint8_t ICON_FOLDER[8][8] = {
    {0,0,1,1,1,1,0,0},
    {0,1,1,1,1,1,1,0},
    {1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1},
    {1,1,1,1,1,1,1,1}
};

const uint8_t ICON_FILE[8][8] = {
    {1,1,1,1,1,1,0,0},
    {1,0,0,0,0,1,0,0},
    {1,0,0,0,0,1,0,0},
    {1,0,0,0,0,1,0,0},
    {1,0,0,0,0,1,0,0},
    {1,0,0,0,0,1,0,0},
    {1,0,0,0,0,1,0,0},
    {1,1,1,1,1,1,0,0}
};

// ============================================================
//   КОРРЕКТНОЕ ОБРЕЗАНИЕ UTF-8
// ============================================================
std::string safe_utf8_substr(const std::string& str, int start, int length) {
    if (start <= 0 && length >= (int)str.length()) return str;
    if (start >= (int)str.length()) return "";
    
    int pos = 0;
    int byte_count = 0;
    while (pos < (int)str.length() && byte_count < start) {
        unsigned char c = str[pos];
        if (c < 0x80) { pos += 1; }
        else if (c < 0xE0) { pos += 2; }
        else if (c < 0xF0) { pos += 3; }
        else { pos += 4; }
        byte_count++;
    }
    int start_byte = pos;
    
    int end_byte = start_byte;
    byte_count = 0;
    while (end_byte < (int)str.length() && byte_count < length) {
        unsigned char c = str[end_byte];
        if (c < 0x80) { end_byte += 1; }
        else if (c < 0xE0) { end_byte += 2; }
        else if (c < 0xF0) { end_byte += 3; }
        else { end_byte += 4; }
        byte_count++;
    }
    return str.substr(start_byte, end_byte - start_byte);
}

// ============================================================
//   РИСОВАНИЕ ИКОНКИ
// ============================================================
void draw_pixel_icon(int x, int y, const uint8_t icon[8][8], SDL_Color color, int scale) {
    SDL_SetRenderDrawColor(g_renderer, color.r, color.g, color.b, color.a);
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            if (icon[row][col]) {
                for (int sy = 0; sy < scale; sy++) {
                    for (int sx = 0; sx < scale; sx++) {
                        SDL_RenderDrawPoint(g_renderer, x + col * scale + sx, y + row * scale + sy);
                    }
                }
            }
        }
    }
}

// ============================================================
//   ФАЙЛОВЫЙ МЕНЕДЖЕР
// ============================================================
void draw_file_manager() {
    const auto& entries = g_file_manager.get_entries();
    int selected = g_file_manager.get_selected_index();
    g_file_manager.update_scroll_animation();
    
    std::string path = g_file_manager.get_current_path();
    if (path.length() > 20) {
        path = "..." + path.substr(path.length() - 17);
    }
    
    SDL_Color title = {0, 255, 255, 255};
    draw_pixel_icon(5, 5, ICON_FOLDER, title, 1);
    draw_text(18, 5, path, title, 12);
    
    int y = 28;
    int max_visible = 5;
    int start = std::max(0, selected - 2);
    
    for (int i = start; i < start + max_visible && i < (int)entries.size(); i++) {
        const auto& entry = entries[i];
        bool is_selected = (i == selected);
        
        SDL_Color color = is_selected ? (SDL_Color){255, 255, 0, 255} : (SDL_Color){0, 255, 0, 255};
        
        if (entry.is_directory) {
            draw_pixel_icon(5, y, ICON_FOLDER, color, 2);
        } else {
            draw_pixel_icon(5, y, ICON_FILE, color, 2);
        }
        
        std::string display_name = g_file_manager.get_scrolling_name(i, 14);
        
        if (is_selected) {
            draw_text(25, y, "> " + display_name, color, 14);
            SDL_SetRenderDrawColor(g_renderer, 255, 255, 0, 80);
            SDL_RenderDrawLine(g_renderer, 30, y + 16, 200, y + 16);
        } else {
            draw_text(25, y, display_name, color, 14);
        }
        
        y += 18;
    }
    
    int bottom = SCREEN_H - 15;
    SDL_Color dim = {68, 68, 68, 255};
    draw_text(5, bottom, "↑↓", dim, 10);
    draw_text(30, bottom, "→ enter", dim, 10);
    draw_text(85, bottom, "← back", dim, 10);
    draw_text(140, bottom, "1 send", dim, 10);
    draw_text(190, bottom, "2 cancel", dim, 10);
    draw_text(250, bottom, "3 home", dim, 10);
}

// ============================================================
//   ПРОСМОТРЩИК ТЕКСТА
// ============================================================
void draw_file_viewer() {
    const auto& lines = g_text_viewer.get_lines();
    int current = g_text_viewer.get_current_line();
    int offset = g_text_viewer.get_current_offset();
    
    SDL_Color title = {0, 255, 255, 255};
    SDL_Color text = {0, 255, 0, 255};
    SDL_Color dim = {68, 68, 68, 255};
    
    draw_text(5, 5, "FILE VIEWER", title, 12);
    draw_text(SCREEN_W - 60, 5, "3-exit", dim, 10);
    
    int y = 25;
    int max_lines = 5;
    int start = std::max(0, current - 2);
    
    for (int i = start; i < start + max_lines && i < (int)lines.size(); i++) {
        std::string line = lines[i];
        // ИСПРАВЛЕНО: используем константу VIEWER_WIDTH из класса для идеальной синхронизации
        line = safe_utf8_substr(line, offset, TextViewer::VIEWER_WIDTH);
        draw_text(10, y, line, text, 12);
        y += 18;
    }
    
    std::string pos = std::to_string(current + 1) + "/" + std::to_string(lines.size());
    draw_text(5, SCREEN_H - 15, pos, dim, 10);
    draw_text(60, SCREEN_H - 15, "<- -> scroll", dim, 10);
}
#endif // USE_DEVICE_DISPLAY