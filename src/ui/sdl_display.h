#ifndef UI_SDL_DISPLAY_H
#define UI_SDL_DISPLAY_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>

#include "ui/display.h"

// ============================================================
//   SDL DISPLAY BACKEND
// ============================================================
//
// Этот заголовок нужен для SDL-бэкенда, который используется
// на ПК для отладки.
//
// Общий API находится в ui/display.h:
//
//     init_display()
//     cleanup_display()
//     render_frame()
//     draw_text(..., uint16_t color, int pt_size)
//     draw_text_small(...)
//     draw_line(...)
//     draw_rect(...)
//     draw_rect_filled(...)
//
// Здесь остаются только SDL-специфичные вещи.
//
// ============================================================

// ============================================================
//   ГЛОБАЛЬНЫЕ SDL-ОБЪЕКТЫ
// ============================================================

extern SDL_Window* g_window;
extern SDL_Renderer* g_renderer;
extern TTF_Font* g_font;

// ============================================================
//   SDL-СПЕЦИФИЧНЫЕ ФУНКЦИИ
// ============================================================

// Загрузка PNG-текстуры.
// Нужно только для SDL-эмуляции.
// В fb-бэкенде этой функции нет.
bool load_texture_from_png(
    const char* filename,
    SDL_Texture** out_texture,
    int* w,
    int* h
);

// Отрисовка текстуры.
void render_texture(
    SDL_Texture* texture,
    int x,
    int y,
    int w,
    int h
);

// ============================================================
//   ДОПОЛНИТЕЛЬНАЯ SDL-ВЕРСИЯ draw_text
// ============================================================
//
// Основной кроссплатформенный API:
//
//     void draw_text(int x, int y, const std::string& text,
//                    uint16_t color, int pt_size = 0);
//
// Он объявлен в ui/display.h.
//
// Эта SDL_Color-версия оставлена для совместимости со старым
// SDL-кодом и для удобной отладки на ПК.
//
// ============================================================

void draw_text(
    int x,
    int y,
    const std::string& text,
    SDL_Color color,
    int pt_size = 0
);

#endif // UI_SDL_DISPLAY_H