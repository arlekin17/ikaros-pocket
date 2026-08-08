#include "app/app_state.h"
#include "core/network.h"
#ifndef USE_DEVICE_DISPLAY
#include <iostream>
#include "ui/sdl_display.h"
#include <SDL2/SDL_image.h>
#endif // USE_DEVICE_DISPLAY

// ============================================================
//   ГЛОБАЛЬНЫЕ ПЕРЕМЕННЫЕ (доступны везде)
// ============================================================
int g_port_scroll = 0;
static int menu_scroll_offset = 0;

#ifndef USE_DEVICE_DISPLAY
// ============================================================
//   ЦВЕТА (только для SDL)
// ============================================================
const SDL_Color COLOR_BG = {0, 0, 0, 255};
const SDL_Color COLOR_TEXT = {0, 255, 0, 255};
const SDL_Color COLOR_HIGHLIGHT = {255, 255, 0, 255};
const SDL_Color COLOR_DIM = {64, 64, 64, 255};
const SDL_Color COLOR_TITLE = {0, 255, 255, 255};
const SDL_Color COLOR_SUCCESS = {0, 255, 0, 255};
const SDL_Color COLOR_WAITING = {255, 255, 0, 255};
// ============================================================
//   РАЗМЕРЫ ЭКРАНА (128x128)
// ============================================================
const int SCREEN_W = 128;
const int SCREEN_H = 128;
#endif // USE_DEVICE_DISPLAY

const int MENU_ITEMS = 5;
const int MENU_VISIBLE = 4;

const std::string MENU_NAMES[] = {
    "Capture",
    "Convert",
    "Decrypt",
    "Scan",
    "Files"
};

// Внешние функции для файлового менеджера
extern void draw_file_manager();
extern void draw_file_viewer();

#ifndef USE_DEVICE_DISPLAY
// ============================================================
//   ГЛОБАЛЬНЫЕ SDL
// ============================================================
SDL_Window* g_window = nullptr;
SDL_Renderer* g_renderer = nullptr;
TTF_Font* g_font = nullptr;

// ============================================================
//   ИНИЦИАЛИЗАЦИЯ
// ============================================================

bool init_display() {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL init failed: " << SDL_GetError() << std::endl;
        return false;
    }

    int imgFlags = IMG_INIT_PNG;
    if (!(IMG_Init(imgFlags) & imgFlags)) {
        std::cerr << "SDL_image init failed: " << IMG_GetError() << std::endl;
        return false;
    }

    if (TTF_Init() < 0) {
        std::cerr << "TTF init failed: " << TTF_GetError() << std::endl;
        return false;
    }

    g_window = SDL_CreateWindow("Cyberdeck Emulator",
                                SDL_WINDOWPOS_CENTERED,
                                SDL_WINDOWPOS_CENTERED,
                                SCREEN_W, SCREEN_H,
                                SDL_WINDOW_SHOWN);
    if (!g_window) {
        std::cerr << "Window creation failed: " << SDL_GetError() << std::endl;
        return false;
    }

    g_renderer = SDL_CreateRenderer(g_window, -1, SDL_RENDERER_SOFTWARE);
    if (!g_renderer) {
        std::cerr << "Renderer creation failed: " << SDL_GetError() << std::endl;
        return false;
    }

    g_font = TTF_OpenFont("/usr/share/fonts/TTF/DejaVuSansMono.ttf", 24);
    if (!g_font) {
        g_font = TTF_OpenFont("/usr/share/fonts/liberation/LiberationMono-Regular.ttf", 24);
    }
    if (!g_font) {
        g_font = TTF_OpenFont("/usr/share/fonts/TTF/DejaVuSans.ttf", 24);
    }
    if (!g_font) {
        std::cerr << "Font load failed: " << TTF_GetError() << std::endl;
        return false;
    }

    return true;
}

void cleanup_display() {
    if (g_font) TTF_CloseFont(g_font);
    if (g_renderer) SDL_DestroyRenderer(g_renderer);
    if (g_window) SDL_DestroyWindow(g_window);
    TTF_Quit();
    IMG_Quit();
    SDL_Quit();
}

// ============================================================
//   РИСОВАНИЕ ТЕКСТА
// ============================================================

void draw_text(int x, int y, const std::string& text, SDL_Color color, int pt_size) {
    if (!g_font || !g_renderer) return;

    TTF_Font* use_font = g_font;
    if (pt_size > 0 && pt_size != 24) {
        use_font = TTF_OpenFont("/usr/share/fonts/TTF/DejaVuSansMono.ttf", pt_size);
        if (!use_font) use_font = g_font;
    }

    SDL_Surface* surf = TTF_RenderUTF8_Blended(use_font, text.c_str(), color);
    if (!surf) {
        if (use_font != g_font && use_font) TTF_CloseFont(use_font);
        return;
    }

    SDL_Texture* tex = SDL_CreateTextureFromSurface(g_renderer, surf);
    if (tex) {
        SDL_Rect dst = {x, y, surf->w, surf->h};
        SDL_RenderCopy(g_renderer, tex, nullptr, &dst);
        SDL_DestroyTexture(tex);
    }
    SDL_FreeSurface(surf);
    if (use_font != g_font && use_font) TTF_CloseFont(use_font);
}

// ============================================================
//   БАЗОВЫЕ ФУНКЦИИ РИСОВАНИЯ
// ============================================================

void draw_fill(uint16_t color) {
    SDL_SetRenderDrawColor(g_renderer,
        ((color >> 11) & 0x1F) * 8,
        ((color >> 5) & 0x3F) * 4,
        (color & 0x1F) * 8, 255);
    SDL_RenderClear(g_renderer);
}

void draw_pixel(int x, int y, uint16_t color) {
    SDL_SetRenderDrawColor(g_renderer,
        ((color >> 11) & 0x1F) * 8,
        ((color >> 5) & 0x3F) * 4,
        (color & 0x1F) * 8, 255);
    SDL_RenderDrawPoint(g_renderer, x, y);
}

// ============================================================
//   ЗАГРУЗКА PNG
// ============================================================

bool load_texture_from_png(const char* filename, SDL_Texture** out_texture, int* w, int* h) {
    SDL_Surface* surf = IMG_Load(filename);
    if (!surf) {
        std::cerr << "IMG_Load: " << IMG_GetError() << std::endl;
        return false;
    }

    SDL_Texture* tex = SDL_CreateTextureFromSurface(g_renderer, surf);
    if (!tex) {
        std::cerr << "SDL_CreateTextureFromSurface: " << SDL_GetError() << std::endl;
        SDL_FreeSurface(surf);
        return false;
    }

    *w = surf->w;
    *h = surf->h;
    *out_texture = tex;
    SDL_FreeSurface(surf);
    return true;
}

void render_texture(SDL_Texture* texture, int x, int y, int w, int h) {
    SDL_Rect dst = {x, y, w, h};
    SDL_RenderCopy(g_renderer, texture, NULL, &dst);
}

// ============================================================
//   ОТРИСОВКА МЕНЮ (4 ПУНКТА + ПРОКРУТКА)
// ============================================================

void draw_menu(int selected) {
    int cx = SCREEN_W / 2;

    // Корректируем scroll
    if (selected < menu_scroll_offset) menu_scroll_offset = selected;
    if (selected >= menu_scroll_offset + MENU_VISIBLE) {
        menu_scroll_offset = selected - MENU_VISIBLE + 1;
    }
    if (menu_scroll_offset < 0) menu_scroll_offset = 0;
    if (menu_scroll_offset > MENU_ITEMS - MENU_VISIBLE) {
        menu_scroll_offset = MENU_ITEMS - MENU_VISIBLE;
    }

    // Заголовок
    draw_text(cx - 45, 2, "IKAROS-POCKET", COLOR_TITLE, 12);
    SDL_SetRenderDrawColor(g_renderer, COLOR_DIM.r, COLOR_DIM.g, COLOR_DIM.b, 255);
    SDL_RenderDrawLine(g_renderer, 8, 18, SCREEN_W - 8, 18);

    // Пункты меню
    int start_y = 24;
    int line_height = 18;

    for (int i = 0; i < MENU_VISIBLE; i++) {
        int idx = menu_scroll_offset + i;
        if (idx >= MENU_ITEMS) break;

        int y = start_y + i * line_height;
        bool is_selected = (idx == selected);

        std::string num = "[" + std::to_string(idx+1) + "]";
        draw_text(8, y, num, is_selected ? COLOR_HIGHLIGHT : COLOR_DIM, 8);
        draw_text(35, y, MENU_NAMES[idx], is_selected ? COLOR_HIGHLIGHT : COLOR_TEXT, 10);

        if (is_selected) {
            draw_text(25, y, ">", COLOR_HIGHLIGHT, 10);
            SDL_SetRenderDrawColor(g_renderer, COLOR_HIGHLIGHT.r, COLOR_HIGHLIGHT.g, COLOR_HIGHLIGHT.b, 80);
            SDL_RenderDrawLine(g_renderer, 30, y + 12, 90, y + 12);
        }
    }

    // Полоса прокрутки
    if (MENU_ITEMS > MENU_VISIBLE) {
        int bar_x = SCREEN_W - 6;
        int bar_y = 22;
        int bar_h = SCREEN_H - 40;
        int thumb_h = bar_h * MENU_VISIBLE / MENU_ITEMS;
        int thumb_y = bar_y + (bar_h - thumb_h) * menu_scroll_offset / (MENU_ITEMS - MENU_VISIBLE);

        SDL_SetRenderDrawColor(g_renderer, COLOR_DIM.r, COLOR_DIM.g, COLOR_DIM.b, 255);
        SDL_Rect bg = {bar_x, bar_y, 3, bar_h};
        SDL_RenderFillRect(g_renderer, &bg);

        SDL_SetRenderDrawColor(g_renderer, COLOR_HIGHLIGHT.r, COLOR_HIGHLIGHT.g, COLOR_HIGHLIGHT.b, 255);
        SDL_Rect thumb = {bar_x - 1, thumb_y, 5, thumb_h};
        SDL_RenderFillRect(g_renderer, &thumb);
    }

    // Подсказки
    int bottom = SCREEN_H - 14;
    draw_text(8, bottom, "UP/DN", COLOR_DIM, 8);
    draw_text(45, bottom, "ENTER", COLOR_DIM, 8);
    draw_text(90, bottom, "2/3", COLOR_DIM, 8);

    // Прогресс-бар
    int bar_x = 10;
    int bar_y = SCREEN_H - 4;
    int bar_w = SCREEN_W - 20;
    int bar_h = 3;
    int filled = (selected + 1) * bar_w / MENU_ITEMS;

    SDL_SetRenderDrawColor(g_renderer, COLOR_DIM.r, COLOR_DIM.g, COLOR_DIM.b, 255);
    SDL_Rect bar_bg = {bar_x, bar_y, bar_w, bar_h};
    SDL_RenderFillRect(g_renderer, &bar_bg);

    SDL_SetRenderDrawColor(g_renderer, COLOR_HIGHLIGHT.r, COLOR_HIGHLIGHT.g, COLOR_HIGHLIGHT.b, 255);
    SDL_Rect bar_fill = {bar_x, bar_y, filled, bar_h};
    SDL_RenderFillRect(g_renderer, &bar_fill);
}

// ============================================================
//   ОТРИСОВКА ВЫБОРА Wi-Fi
// ============================================================

void draw_wifi_select() {
    draw_text(10, 3, "SELECT NETWORK", COLOR_TITLE, 12);
    SDL_SetRenderDrawColor(g_renderer, COLOR_DIM.r, COLOR_DIM.g, COLOR_DIM.b, 255);
    SDL_RenderDrawLine(g_renderer, 10, 20, SCREEN_W - 10, 20);

    int start_y = 25;
    int line_height = 16;
    int max_visible = 6;

    for (int i = 0; i < max_visible && i < (int)g_wifi_networks.size(); i++) {
        int idx = g_wifi_scroll + i;
        if (idx >= (int)g_wifi_networks.size()) break;

        int y = start_y + i * line_height;
        bool is_selected = (idx == g_wifi_selected);

        std::string display = g_wifi_networks[idx].essid;
        if (display.empty()) display = "<hidden>";

        draw_text(15, y, display, is_selected ? COLOR_HIGHLIGHT : COLOR_TEXT, 10);

        if (is_selected) {
            draw_text(10, y, ">", COLOR_HIGHLIGHT, 10);
            SDL_SetRenderDrawColor(g_renderer, COLOR_HIGHLIGHT.r, COLOR_HIGHLIGHT.g, COLOR_HIGHLIGHT.b, 60);
            SDL_RenderDrawLine(g_renderer, 12, y + 10, SCREEN_W - 12, y + 10);
        }
    }

    std::string page = std::to_string(g_wifi_selected + 1) + "/" + std::to_string(g_wifi_networks.size());
    draw_text(SCREEN_W - 50, SCREEN_H - 14, page, COLOR_DIM, 8);

    draw_text(10, SCREEN_H - 14, "↑↓", COLOR_DIM, 8);
    draw_text(35, SCREEN_H - 14, "ENTER", COLOR_DIM, 8);
    draw_text(80, SCREEN_H - 14, "3-back", COLOR_DIM, 8);
}

// ============================================================
//   ОТРИСОВКА ЗАХВАТА
// ============================================================

void draw_capturing() {
    int cx = SCREEN_W / 2;

    draw_text(cx - 35, 3, "CAPTURING", COLOR_TITLE, 12);
    draw_text(cx - 25, 16, "HANDSHAKE", COLOR_TITLE, 10);

    std::string net_name = g_wifi_networks[g_wifi_selected].essid;
    if (net_name.empty()) net_name = "<hidden>";
    draw_text(cx - 25, 32, net_name, COLOR_TEXT, 8);

    std::string dots;
    for (int i = 0; i < g_capture_anim_frame; i++) dots += ".";
    draw_text(cx - 30, 48, g_capture_status + dots, COLOR_WAITING, 8);

    int bar_x = 15;
    int bar_y = 65;
    int bar_w = SCREEN_W - 30;
    int bar_h = 4;
    int progress = (g_capture_anim_frame % 20) * 5;

    SDL_SetRenderDrawColor(g_renderer, COLOR_DIM.r, COLOR_DIM.g, COLOR_DIM.b, 255);
    SDL_Rect bar_bg = {bar_x, bar_y, bar_w, bar_h};
    SDL_RenderFillRect(g_renderer, &bar_bg);

    SDL_SetRenderDrawColor(g_renderer, COLOR_WAITING.r, COLOR_WAITING.g, COLOR_WAITING.b, 255);
    SDL_Rect bar_fill = {bar_x, bar_y, progress * bar_w / 100, bar_h};
    SDL_RenderFillRect(g_renderer, &bar_fill);

    draw_text(cx - 30, SCREEN_H - 14, "2 to stop", COLOR_DIM, 8);
}

// ============================================================
//   ОТРИСОВКА УСПЕХА
// ============================================================

void draw_capture_success() {
    int cx = SCREEN_W / 2;

    draw_text(cx - 35, 10, "HANDSHAKE", COLOR_SUCCESS, 14);
    draw_text(cx - 20, 28, "CAPTURED!", COLOR_SUCCESS, 12);

    std::string net_name = g_wifi_networks[g_wifi_selected].essid;
    if (net_name.empty()) net_name = "<hidden>";
    draw_text(cx - 25, 48, net_name, COLOR_TEXT, 8);

    draw_text(cx - 15, 70, "✓", COLOR_SUCCESS, 20);

    draw_text(cx - 30, SCREEN_H - 14, "3 to continue", COLOR_DIM, 8);
}

// ============================================================
//   ОТРИСОВКА СКАНИРОВАНИЯ
// ============================================================

void draw_scanning() {
    int cx = SCREEN_W / 2;
    int cy = SCREEN_H / 2;

    draw_text(cx - 30, cy - 15, "SCANNING...", COLOR_TITLE, 14);

    std::string dots;
    for (int i = 0; i < g_capture_anim_frame; i++) dots += ".";
    draw_text(cx - 20, cy + 10, "wait" + dots, COLOR_WAITING, 10);
}

// ============================================================
//   ОТРИСОВКА РЕЗУЛЬТАТОВ СКАНИРОВАНИЯ (4 ПОРТА + ПРОКРУТКА)
// ============================================================

void draw_scan_results() {
    const auto& devices = get_scan_results();
    int current = get_current_device_index();

    if (devices.empty()) {
        draw_text(20, 40, "No devices", COLOR_TEXT, 12);
        draw_text(20, 60, "found", COLOR_TEXT, 12);
        draw_text(10, SCREEN_H - 14, "3 to continue", COLOR_DIM, 8);
        return;
    }

    if (current < 0 || current >= (int)devices.size()) return;

    const auto& device = devices[current];

    // Заголовок с IP
    draw_text(10, 3, "SCAN RESULTS", COLOR_TITLE, 12);
    draw_text(10, 18, "IP: " + device.ip, COLOR_HIGHLIGHT, 10);

    // Порты (4 на экран с прокруткой)
    int start_y = 34;
    int line_height = 14;
    int max_ports = 4;
    int total_ports = device.ports.size();

    // Используем ГЛОБАЛЬНУЮ переменную
    if (g_port_scroll < 0) g_port_scroll = 0;
    int max_scroll = total_ports > max_ports ? total_ports - max_ports : 0;
    if (g_port_scroll > max_scroll) g_port_scroll = max_scroll;

    if (total_ports == 0) {
        draw_text(12, 40, "(no open ports)", COLOR_DIM, 8);
    } else {
        // Рисуем только видимые порты (4)
        for (int i = 0; i < max_ports && i < total_ports; i++) {
            int idx = g_port_scroll + i;
            if (idx >= total_ports) break;
            const auto& port = device.ports[idx];
            std::string line = port.port + "/tcp " + port.service;
            draw_text(12, start_y + i * line_height, line, COLOR_TEXT, 8);
        }

        // Полоса прокрутки портов
        if (total_ports > max_ports) {
            int bar_x = SCREEN_W - 6;
            int bar_y = 34;
            int bar_h = (max_ports * line_height) - 4;
            int thumb_h = bar_h * max_ports / total_ports;
            int thumb_y = bar_y + (bar_h - thumb_h) * g_port_scroll / (total_ports - max_ports);

            SDL_SetRenderDrawColor(g_renderer, COLOR_DIM.r, COLOR_DIM.g, COLOR_DIM.b, 255);
            SDL_Rect bg = {bar_x, bar_y, 3, bar_h};
            SDL_RenderFillRect(g_renderer, &bg);

            SDL_SetRenderDrawColor(g_renderer, COLOR_HIGHLIGHT.r, COLOR_HIGHLIGHT.g, COLOR_HIGHLIGHT.b, 255);
            SDL_Rect thumb = {bar_x - 1, thumb_y, 5, thumb_h};
            SDL_RenderFillRect(g_renderer, &thumb);
        }
    }

    // Навигация по устройствам и портам
    std::string page = std::to_string(current + 1) + "/" + std::to_string(devices.size());
    draw_text(SCREEN_W - 50, SCREEN_H - 14, page, COLOR_DIM, 8);

    draw_text(10, SCREEN_H - 14, "← →", COLOR_DIM, 8);
    draw_text(35, SCREEN_H - 14, "devices", COLOR_DIM, 8);
    draw_text(75, SCREEN_H - 14, "↑↓", COLOR_DIM, 8);
    draw_text(100, SCREEN_H - 14, "ports", COLOR_DIM, 8);
    draw_text(15, SCREEN_H - 14, "3-back", COLOR_DIM, 8);
}
// ============================================================
//   ОТРИСОВКА ВЫБОРА СЕТИ (HANDSHAKE)
// ============================================================

void draw_networks_menu(const std::vector<WiFiNetwork>& networks, int selected, int scroll_offset) {
    draw_text(10, 3, "SELECT TARGET", COLOR_TITLE, 12);
    SDL_SetRenderDrawColor(g_renderer, COLOR_DIM.r, COLOR_DIM.g, COLOR_DIM.b, 255);
    SDL_RenderDrawLine(g_renderer, 10, 20, SCREEN_W - 10, 20);

    int start_y = 25;
    int line_height = 16;
    int max_visible = 6;

    for (int i = 0; i < max_visible && i < (int)networks.size(); i++) {
        int idx = scroll_offset + i;
        if (idx >= (int)networks.size()) break;

        int y = start_y + i * line_height;
        bool is_selected = (idx == selected);

        std::string display = networks[idx].essid;
        if (display.empty()) display = "<hidden>";

        draw_text(15, y, display, is_selected ? COLOR_HIGHLIGHT : COLOR_TEXT, 10);

        if (is_selected) {
            draw_text(10, y, ">", COLOR_HIGHLIGHT, 10);
            SDL_SetRenderDrawColor(g_renderer, COLOR_HIGHLIGHT.r, COLOR_HIGHLIGHT.g, COLOR_HIGHLIGHT.b, 60);
            SDL_RenderDrawLine(g_renderer, 12, y + 10, SCREEN_W - 12, y + 10);
        }
    }

    std::string page = std::to_string(selected + 1) + "/" + std::to_string(networks.size());
    draw_text(SCREEN_W - 50, SCREEN_H - 14, page, COLOR_DIM, 8);

    draw_text(10, SCREEN_H - 14, "↑↓", COLOR_DIM, 8);
    draw_text(35, SCREEN_H - 14, "ENTER", COLOR_DIM, 8);
    draw_text(80, SCREEN_H - 14, "3-back", COLOR_DIM, 8);
}

// ============================================================
//   ОТРИСОВКА МЕНЮ РАСШИФРОВКИ
// ============================================================

void draw_decrypt_menu(int selected) {
    draw_text(10, 3, "DECRYPT", COLOR_TITLE, 14);
    draw_text(20, 18, "OPTIONS", COLOR_TITLE, 12);

    SDL_SetRenderDrawColor(g_renderer, COLOR_DIM.r, COLOR_DIM.g, COLOR_DIM.b, 255);
    SDL_RenderDrawLine(g_renderer, 10, 28, SCREEN_W - 10, 28);

    const char* options[] = {"Local", "Server"};

    int start_y = 35;
    int line_height = 25;

    for (int i = 0; i < 2; i++) {
        int y = start_y + i * line_height;
        bool is_selected = (i == selected);

        std::string prefix = is_selected ? "▶ " : "  ";
        std::string text = prefix + std::to_string(i+1) + ". " + options[i];

        draw_text(20, y, text, is_selected ? COLOR_HIGHLIGHT : COLOR_TEXT, 12);

        if (is_selected) {
            SDL_SetRenderDrawColor(g_renderer, COLOR_HIGHLIGHT.r, COLOR_HIGHLIGHT.g, COLOR_HIGHLIGHT.b, 60);
            SDL_RenderDrawLine(g_renderer, 18, y + 14, 85, y + 14);
        }
    }

    draw_text(10, SCREEN_H - 14, "↑↓", COLOR_DIM, 8);
    draw_text(35, SCREEN_H - 14, "ENTER", COLOR_DIM, 8);
    draw_text(80, SCREEN_H - 14, "3-back", COLOR_DIM, 8);
}

// ============================================================
//   РЕНДЕРИНГ (ГЛАВНЫЙ ЦИКЛ ОТРИСОВКИ)
// ============================================================

void render_frame(int selected) {
    if (!g_renderer) return;

    SDL_SetRenderDrawColor(g_renderer, COLOR_BG.r, COLOR_BG.g, COLOR_BG.b, 255);
    SDL_RenderClear(g_renderer);

    SDL_SetRenderDrawColor(g_renderer, COLOR_TEXT.r, COLOR_TEXT.g, COLOR_TEXT.b, 255);
    SDL_Rect border = {2, 2, SCREEN_W - 4, SCREEN_H - 4};
    SDL_RenderDrawRect(g_renderer, &border);

    switch (g_state) {
        case STATE_MENU:
            draw_menu(selected);
            break;
        case STATE_WIFI_SELECT:
            draw_wifi_select();
            break;
        case STATE_CAPTURING:
            draw_capturing();
            break;
        case STATE_CAPTURE_SUCCESS:
            draw_capture_success();
            break;
        case STATE_SCANNING:
            draw_scanning();
            break;
        case STATE_SCAN_RESULTS:
            draw_scan_results();
            break;
        case STATE_FILE_MANAGER:
            draw_file_manager();
            break;
        case STATE_FILE_VIEWER:
            draw_file_viewer();
            break;
        default:
            break;
    }

    SDL_RenderPresent(g_renderer);
}
#endif // USE_DEVICE_DISPLAY