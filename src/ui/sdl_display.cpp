#include "ui/sdl_display.h"

#include "app/app_state.h"
#include "core/network.h"
#include "core/file_manager.h"
#include "core/text_viewer.h"

#include <SDL2/SDL_image.h>

#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <cstdio>

// ============================================================
//   ГЛОБАЛЬНЫЕ ПЕРЕМЕННЫЕ
// ============================================================

int g_port_scroll = 0;

static int menu_scroll_offset = 0;

extern const int MENU_ITEMS = 5;
static const int MENU_VISIBLE = 4;


// ============================================================
//   ГЛОБАЛЬНЫЕ SDL-ОБЪЕКТЫ
// ============================================================

SDL_Window* g_window = nullptr;
SDL_Renderer* g_renderer = nullptr;
TTF_Font* g_font = nullptr;

static bool g_img_initialized = false;

// ============================================================
//   КЭШ ШРИФТОВ
// ============================================================
//
// Оригинальная версия открывала TTF-шрифт почти на каждый
// вызов draw_text(), если размер отличался от базового.
// Для отладки на ПК это терпимо, но лучше кэшировать.
//
// ============================================================

static std::string g_font_path;
static std::unordered_map<int, TTF_Font*> g_font_cache;

static bool file_exists(const std::string& path) {
    FILE* f = fopen(path.c_str(), "rb");

    if (!f) {
        return false;
    }

    fclose(f);
    return true;
}

static std::string find_font_path() {
    static const char* candidates[] = {
        "assets/fonts/DejaVuSansMono.ttf",
        "./DejaVuSansMono.ttf",

        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
        "/usr/share/fonts/TTF/DejaVuSansMono.ttf",
        "/usr/share/fonts/dejavu/DejaVuSansMono.ttf",

        "/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf",
        "/usr/share/fonts/liberation/LiberationMono-Regular.ttf",

        "/usr/share/fonts/TTF/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",

        "/System/Library/Fonts/Menlo.ttc",

        "C:/Windows/Fonts/consola.ttf",
        "C:/Windows/Fonts/lucon.ttf",
        "C:/Windows/Fonts/arial.ttf"
    };

    for (const char* candidate : candidates) {
        if (file_exists(candidate)) {
            return candidate;
        }
    }

    return "";
}

static TTF_Font* open_font(int pt_size) {
    if (pt_size <= 0) {
        pt_size = 12;
    }

    if (!g_font_path.empty()) {
        TTF_Font* font = TTF_OpenFont(g_font_path.c_str(), pt_size);

        if (font) {
            return font;
        }
    }

    static const char* fallbacks[] = {
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
        "/usr/share/fonts/TTF/DejaVuSansMono.ttf",
        "/usr/share/fonts/dejavu/DejaVuSansMono.ttf",

        "/usr/share/fonts/truetype/liberation/LiberationMono-Regular.ttf",
        "/usr/share/fonts/liberation/LiberationMono-Regular.ttf",

        "/usr/share/fonts/TTF/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",

        "/System/Library/Fonts/Menlo.ttc",

        "C:/Windows/Fonts/consola.ttf",
        "C:/Windows/Fonts/lucon.ttf",
        "C:/Windows/Fonts/arial.ttf"
    };

    for (const char* path : fallbacks) {
        TTF_Font* font = TTF_OpenFont(path, pt_size);

        if (font) {
            return font;
        }
    }

    return nullptr;
}

static TTF_Font* get_font(int pt_size) {
    if (pt_size <= 0) {
        pt_size = 12;
    }

    auto it = g_font_cache.find(pt_size);

    if (it != g_font_cache.end()) {
        return it->second;
    }

    TTF_Font* font = open_font(pt_size);
    g_font_cache[pt_size] = font;

    return font;
}

// ============================================================
//   ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ ЦВЕТА
// ============================================================

static SDL_Color rgb565_to_sdl_color(uint16_t color) {
    uint8_t r, g, b;
    rgb565_to_rgb888(color, r, g, b);

    SDL_Color out;
    out.r = r;
    out.g = g;
    out.b = b;
    out.a = 255;

    return out;
}

static void set_render_color(uint16_t color) {
    uint8_t r, g, b;
    rgb565_to_rgb888(color, r, g, b);

    SDL_SetRenderDrawColor(g_renderer, r, g, b, 255);
}

// ============================================================
//   ИНИЦИАЛИЗАЦИЯ / ОЧИСТКА
// ============================================================

bool init_display() {
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        std::cerr << "SDL init failed: " << SDL_GetError() << std::endl;
        return false;
    }

    if (TTF_Init() < 0) {
        std::cerr << "TTF init failed: " << TTF_GetError() << std::endl;
        SDL_Quit();
        return false;
    }

    int img_flags = IMG_INIT_PNG;

    if (IMG_Init(img_flags) & img_flags) {
        g_img_initialized = true;
    } else {
        std::cerr << "SDL_image init failed: " << IMG_GetError() << std::endl;
        std::cerr << "PNG support may be unavailable." << std::endl;
    }

    // Для пиксельной четкости при масштабировании окна.
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");

    // Окно делаем увеличенным, чтобы было удобно дебажить
    // 128x128 интерфейс на обычном мониторе.
    const int window_scale = 3;
    const int window_w = SCREEN_W * window_scale;
    const int window_h = SCREEN_H * window_scale;

    g_window = SDL_CreateWindow(
        "Ikaros UI (SDL)",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        window_w,
        window_h,
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE
    );

    if (!g_window) {
        std::cerr << "Window creation failed: " << SDL_GetError() << std::endl;
        TTF_Quit();
        SDL_Quit();
        return false;
    }

    g_renderer = SDL_CreateRenderer(
        g_window,
        -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );

    if (!g_renderer) {
        std::cerr << "Accelerated renderer failed, falling back to software." << std::endl;

        g_renderer = SDL_CreateRenderer(
            g_window,
            -1,
            SDL_RENDERER_SOFTWARE
        );
    }

    if (!g_renderer) {
        std::cerr << "Renderer creation failed: " << SDL_GetError() << std::endl;
        SDL_DestroyWindow(g_window);
        g_window = nullptr;
        TTF_Quit();
        SDL_Quit();
        return false;
    }

    // Вся логика рисования использует координаты 128x128.
    SDL_RenderSetLogicalSize(g_renderer, SCREEN_W, SCREEN_H);

    g_font_path = find_font_path();

    if (g_font_path.empty()) {
        std::cerr << "[SDL] Warning: no preferred font found, will try fallbacks." << std::endl;
    } else {
        std::cout << "[SDL] Using font: " << g_font_path << std::endl;
    }

    g_font = get_font(12);

    if (!g_font) {
        std::cerr << "Font load failed: " << TTF_GetError() << std::endl;
        cleanup_display();
        return false;
    }

    return true;
}

void cleanup_display() {
    for (auto& entry : g_font_cache) {
        if (entry.second) {
            TTF_CloseFont(entry.second);
        }
    }

    g_font_cache.clear();
    g_font = nullptr;

    if (g_renderer) {
        SDL_DestroyRenderer(g_renderer);
        g_renderer = nullptr;
    }

    if (g_window) {
        SDL_DestroyWindow(g_window);
        g_window = nullptr;
    }

    if (g_img_initialized) {
        IMG_Quit();
        g_img_initialized = false;
    }

    TTF_Quit();
    SDL_Quit();
}

// ============================================================
//   ЗАГРУЗКА PNG
// ============================================================

bool load_texture_from_png(
    const char* filename,
    SDL_Texture** out_texture,
    int* w,
    int* h
) {
    if (!filename || !out_texture || !w || !h) {
        return false;
    }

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

void render_texture(
    SDL_Texture* texture,
    int x,
    int y,
    int w,
    int h
) {
    if (!texture || !g_renderer) {
        return;
    }

    SDL_Rect dst;
    dst.x = x;
    dst.y = y;
    dst.w = w;
    dst.h = h;

    SDL_RenderCopy(g_renderer, texture, nullptr, &dst);
}

// ============================================================
//   БАЗОВЫЕ ФУНКЦИИ РИСОВАНИЯ
// ============================================================

void draw_fill(uint16_t color) {
    if (!g_renderer) {
        return;
    }

    set_render_color(color);
    SDL_RenderClear(g_renderer);
}

void draw_pixel(int x, int y, uint16_t color) {
    if (!g_renderer) {
        return;
    }

    if (x < 0 || x >= SCREEN_W || y < 0 || y >= SCREEN_H) {
        return;
    }

    set_render_color(color);
    SDL_RenderDrawPoint(g_renderer, x, y);
}

void draw_line(
    int x1,
    int y1,
    int x2,
    int y2,
    uint16_t color
) {
    if (!g_renderer) {
        return;
    }

    set_render_color(color);
    SDL_RenderDrawLine(g_renderer, x1, y1, x2, y2);
}

void draw_rect(
    int x,
    int y,
    int w,
    int h,
    uint16_t color
) {
    if (!g_renderer || w <= 0 || h <= 0) {
        return;
    }

    SDL_Rect rect;
    rect.x = x;
    rect.y = y;
    rect.w = w;
    rect.h = h;

    set_render_color(color);
    SDL_RenderDrawRect(g_renderer, &rect);
}

void draw_rect_filled(
    int x,
    int y,
    int w,
    int h,
    uint16_t color
) {
    if (!g_renderer || w <= 0 || h <= 0) {
        return;
    }

    SDL_Rect rect;
    rect.x = x;
    rect.y = y;
    rect.w = w;
    rect.h = h;

    set_render_color(color);
    SDL_RenderFillRect(g_renderer, &rect);
}

// ============================================================
//   ТЕКСТ
// ============================================================

void draw_text(
    int x,
    int y,
    const std::string& text,
    SDL_Color color,
    int pt_size
) {
    if (!g_renderer || text.empty()) {
        return;
    }

    TTF_Font* font = get_font(pt_size);

    if (!font) {
        return;
    }

    SDL_Surface* surf = TTF_RenderUTF8_Blended(font, text.c_str(), color);

    if (!surf) {
        return;
    }

    SDL_Texture* tex = SDL_CreateTextureFromSurface(g_renderer, surf);

    if (tex) {
        SDL_Rect dst;
        dst.x = x;
        dst.y = y;
        dst.w = surf->w;
        dst.h = surf->h;

        SDL_RenderCopy(g_renderer, tex, nullptr, &dst);
        SDL_DestroyTexture(tex);
    }

    SDL_FreeSurface(surf);
}

void draw_text(
    int x,
    int y,
    const std::string& text,
    uint16_t color,
    int pt_size
) {
    draw_text(
        x,
        y,
        text,
        rgb565_to_sdl_color(color),
        pt_size
    );
}

void draw_text_small(
    int x,
    int y,
    const std::string& text,
    uint16_t color
) {
    draw_text(
        x,
        y,
        text,
        rgb565_to_sdl_color(color),
        8
    );
}

// ============================================================
//   ОТРИСОВКА МЕНЮ
// ============================================================

void draw_menu(int selected) {
    int cx = SCREEN_W / 2;

    if (selected < menu_scroll_offset) {
        menu_scroll_offset = selected;
    }

    if (selected >= menu_scroll_offset + MENU_VISIBLE) {
        menu_scroll_offset = selected - MENU_VISIBLE + 1;
    }

    if (menu_scroll_offset < 0) {
        menu_scroll_offset = 0;
    }

    if (menu_scroll_offset > MENU_ITEMS - MENU_VISIBLE) {
        menu_scroll_offset = MENU_ITEMS - MENU_VISIBLE;
    }

    draw_text(cx - 45, 2, "IKAROS-POCKET", COLOR_CYAN, 12);
    draw_line(8, 18, SCREEN_W - 8, 18, COLOR_DIM_GRAY);

    int start_y = 24;
    int line_height = 18;

    for (int i = 0; i < MENU_VISIBLE; i++) {
        int idx = menu_scroll_offset + i;

        if (idx >= MENU_ITEMS) {
            break;
        }

        int y = start_y + i * line_height;
        bool is_selected = (idx == selected);

        std::string num = "[" + std::to_string(idx + 1) + "]";

        draw_text(
            8,
            y,
            num,
            is_selected ? COLOR_YELLOW : COLOR_DIM_GRAY,
            8
        );

        draw_text(
            35,
            y,
            MENU_NAMES[idx],
            is_selected ? COLOR_YELLOW : COLOR_GREEN,
            10
        );

        if (is_selected) {
            draw_text(25, y, ">", COLOR_YELLOW, 10);
            draw_line(30, y + 12, 90, y + 12, COLOR_YELLOW);
        }
    }

    if (MENU_ITEMS > MENU_VISIBLE) {
        int bar_x = SCREEN_W - 6;
        int bar_y = 22;
        int bar_h = SCREEN_H - 40;

        int thumb_h = bar_h * MENU_VISIBLE / MENU_ITEMS;
        int thumb_y = bar_y + (bar_h - thumb_h) * menu_scroll_offset / (MENU_ITEMS - MENU_VISIBLE);

        draw_rect_filled(bar_x, bar_y, 3, bar_h, COLOR_DIM_GRAY);
        draw_rect_filled(bar_x - 1, thumb_y, 5, thumb_h, COLOR_YELLOW);
    }

    int bottom = SCREEN_H - 14;

    draw_text_small(8, bottom, "UP/DN", COLOR_DIM_GRAY);
    draw_text_small(45, bottom, "ENTER", COLOR_DIM_GRAY);
    draw_text_small(90, bottom, "2/3", COLOR_DIM_GRAY);

    int bar_x = 10;
    int bar_y = SCREEN_H - 4;
    int bar_w = SCREEN_W - 20;
    int bar_h = 3;

    int filled = (selected + 1) * bar_w / MENU_ITEMS;

    draw_rect_filled(bar_x, bar_y, bar_w, bar_h, COLOR_DIM_GRAY);
    draw_rect_filled(bar_x, bar_y, filled, bar_h, COLOR_YELLOW);
}

// ============================================================
//   ОТРИСОВКА ВЫБОРА Wi-Fi
// ============================================================

void draw_wifi_select() {
    draw_text(10, 3, "SELECT NETWORK", COLOR_CYAN, 12);
    draw_line(10, 20, SCREEN_W - 10, 20, COLOR_DIM_GRAY);

    int start_y = 25;
    int line_height = 16;
    int max_visible = 6;

    for (int i = 0; i < max_visible && i < static_cast<int>(g_wifi_networks.size()); i++) {
        int idx = g_wifi_scroll + i;

        if (idx >= static_cast<int>(g_wifi_networks.size())) {
            break;
        }

        int y = start_y + i * line_height;
        bool is_selected = (idx == g_wifi_selected);

        std::string display = g_wifi_networks[idx].essid;

        if (display.empty()) {
            display = "<hidden>";
        }

        draw_text(
            15,
            y,
            display,
            is_selected ? COLOR_YELLOW : COLOR_GREEN,
            10
        );

        if (is_selected) {
            draw_text(10, y, ">", COLOR_YELLOW, 10);
            draw_line(12, y + 10, SCREEN_W - 12, y + 10, COLOR_YELLOW);
        }
    }

    std::string page =
        std::to_string(g_wifi_selected + 1) + "/" +
        std::to_string(g_wifi_networks.size());

    int bottom = SCREEN_H - 14;

    draw_text_small(SCREEN_W - 50, bottom, page, COLOR_DIM_GRAY);
    draw_text_small(10, bottom, "UP/DN", COLOR_DIM_GRAY);
    draw_text_small(35, bottom, "ENTER", COLOR_DIM_GRAY);
    draw_text_small(80, bottom, "3-back", COLOR_DIM_GRAY);
}

// ============================================================
//   ОТРИСОВКА ЗАХВАТА
// ============================================================

void draw_capturing() {
    int cx = SCREEN_W / 2;

    draw_text(cx - 35, 3, "CAPTURING", COLOR_CYAN, 12);
    draw_text(cx - 25, 16, "HANDSHAKE", COLOR_CYAN, 10);

    std::string net_name = "<hidden>";

    if (
        g_wifi_selected >= 0 &&
        g_wifi_selected < static_cast<int>(g_wifi_networks.size())
    ) {
        net_name = g_wifi_networks[g_wifi_selected].essid;
    }

    if (net_name.empty()) {
        net_name = "<hidden>";
    }

    draw_text(cx - 25, 32, net_name, COLOR_GREEN, 8);

    std::string dots;

    for (int i = 0; i < g_capture_anim_frame; i++) {
        dots += ".";
    }

    draw_text(cx - 30, 48, g_capture_status + dots, COLOR_YELLOW, 8);

    int bar_x = 15;
    int bar_y = 65;
    int bar_w = SCREEN_W - 30;
    int bar_h = 4;

    int progress = (g_capture_anim_frame % 20) * 5;

    draw_rect_filled(bar_x, bar_y, bar_w, bar_h, COLOR_DIM_GRAY);
    draw_rect_filled(bar_x, bar_y, progress * bar_w / 100, bar_h, COLOR_YELLOW);

    draw_text_small(cx - 30, SCREEN_H - 14, "2 to stop", COLOR_DIM_GRAY);
}

// ============================================================
//   ОТРИСОВКА УСПЕХА
// ============================================================

void draw_capture_success() {
    int cx = SCREEN_W / 2;

    draw_text(cx - 35, 10, "HANDSHAKE", COLOR_GREEN, 14);
    draw_text(cx - 20, 28, "CAPTURED!", COLOR_GREEN, 12);

    std::string net_name = "<hidden>";

    if (
        g_wifi_selected >= 0 &&
        g_wifi_selected < static_cast<int>(g_wifi_networks.size())
    ) {
        net_name = g_wifi_networks[g_wifi_selected].essid;
    }

    if (net_name.empty()) {
        net_name = "<hidden>";
    }

    draw_text(cx - 25, 48, net_name, COLOR_GREEN, 8);
    draw_text(cx - 15, 70, "OK", COLOR_GREEN, 20);

    draw_text_small(cx - 30, SCREEN_H - 14, "3 to continue", COLOR_DIM_GRAY);
}

// ============================================================
//   ОТРИСОВКА СКАНИРОВАНИЯ
// ============================================================

void draw_scanning() {
    int cx = SCREEN_W / 2;
    int cy = SCREEN_H / 2;

    draw_text(cx - 30, cy - 15, "SCANNING...", COLOR_CYAN, 14);

    std::string dots;

    for (int i = 0; i < g_capture_anim_frame; i++) {
        dots += ".";
    }

    draw_text(cx - 20, cy + 10, "wait" + dots, COLOR_YELLOW, 10);
}

// ============================================================
//   ОТРИСОВКА РЕЗУЛЬТАТОВ СКАНИРОВАНИЯ
// ============================================================

void draw_scan_results() {
    const auto& devices = get_scan_results();
    int current = get_current_device_index();

    if (devices.empty()) {
        draw_text(20, 40, "No devices", COLOR_GREEN, 12);
        draw_text(20, 60, "found", COLOR_GREEN, 12);
        draw_text_small(10, SCREEN_H - 14, "3 to continue", COLOR_DIM_GRAY);
        return;
    }

    if (current < 0 || current >= static_cast<int>(devices.size())) {
        return;
    }

    const auto& device = devices[current];

    draw_text(10, 3, "SCAN RESULTS", COLOR_CYAN, 12);

    std::string page =
        std::to_string(current + 1) + "/" +
        std::to_string(devices.size());

    draw_text_small(SCREEN_W - 30, 5, page, COLOR_DIM_GRAY);
    draw_text(10, 18, "IP: " + device.ip, COLOR_YELLOW, 10);

    int start_y = 34;
    int line_height = 14;
    int max_ports = 4;
    int total_ports = static_cast<int>(device.ports.size());

    if (g_port_scroll < 0) {
        g_port_scroll = 0;
    }

    int max_scroll = total_ports > max_ports ? total_ports - max_ports : 0;

    if (g_port_scroll > max_scroll) {
        g_port_scroll = max_scroll;
    }

    if (total_ports == 0) {
        draw_text_small(12, 40, "(no open ports)", COLOR_DIM_GRAY);
    } else {
        for (int i = 0; i < max_ports && i < total_ports; i++) {
            int idx = g_port_scroll + i;

            if (idx >= total_ports) {
                break;
            }

            const auto& port = device.ports[idx];

            std::string line = port.port + "/tcp " + port.service;

            draw_text_small(
                12,
                start_y + i * line_height,
                line,
                COLOR_GREEN
            );
        }

        if (total_ports > max_ports) {
            int bar_x = SCREEN_W - 6;
            int bar_y = 34;
            int bar_h = (max_ports * line_height) - 4;

            int thumb_h = bar_h * max_ports / total_ports;
            int thumb_y = bar_y + (bar_h - thumb_h) * g_port_scroll / (total_ports - max_ports);

            draw_rect_filled(bar_x, bar_y, 3, bar_h, COLOR_DIM_GRAY);
            draw_rect_filled(bar_x - 1, thumb_y, 5, thumb_h, COLOR_YELLOW);
        }
    }

    int bottom = SCREEN_H - 14;

    draw_text_small(5, bottom, "L/R", COLOR_DIM_GRAY);
    draw_text_small(30, bottom, "U/D", COLOR_DIM_GRAY);
    draw_text_small(55, bottom, "port", COLOR_DIM_GRAY);
    draw_text_small(85, bottom, "3-back", COLOR_DIM_GRAY);
}

// ============================================================
//   ОТРИСОВКА МЕНЮ СЕТЕЙ
// ============================================================

void draw_networks_menu(
    const std::vector<WiFiNetwork>& networks,
    int selected,
    int scroll_offset
) {
    draw_text(10, 3, "SELECT TARGET", COLOR_CYAN, 12);
    draw_line(10, 20, SCREEN_W - 10, 20, COLOR_DIM_GRAY);

    int start_y = 25;
    int line_height = 16;
    int max_visible = 6;

    for (int i = 0; i < max_visible && i < static_cast<int>(networks.size()); i++) {
        int idx = scroll_offset + i;

        if (idx >= static_cast<int>(networks.size())) {
            break;
        }

        int y = start_y + i * line_height;
        bool is_selected = (idx == selected);

        std::string display = networks[idx].essid;

        if (display.empty()) {
            display = "<hidden>";
        }

        draw_text(
            15,
            y,
            display,
            is_selected ? COLOR_YELLOW : COLOR_GREEN,
            10
        );

        if (is_selected) {
            draw_text(10, y, ">", COLOR_YELLOW, 10);
            draw_line(12, y + 10, SCREEN_W - 12, y + 10, COLOR_YELLOW);
        }
    }

    std::string page =
        std::to_string(selected + 1) + "/" +
        std::to_string(networks.size());

    int bottom = SCREEN_H - 14;

    draw_text_small(SCREEN_W - 50, bottom, page, COLOR_DIM_GRAY);
    draw_text_small(10, bottom, "U/D", COLOR_DIM_GRAY);
    draw_text_small(35, bottom, "ENTER", COLOR_DIM_GRAY);
    draw_text_small(80, bottom, "3-back", COLOR_DIM_GRAY);
}

// ============================================================
//   ОТРИСОВКА МЕНЮ РАСШИФРОВКИ
// ============================================================

void draw_decrypt_menu(int selected) {
    draw_text(10, 3, "DECRYPT", COLOR_CYAN, 14);
    draw_text(20, 18, "OPTIONS", COLOR_CYAN, 12);
    draw_line(10, 28, SCREEN_W - 10, 28, COLOR_DIM_GRAY);

    const char* options[] = {
        "Local",
        "Server"
    };

    int start_y = 35;
    int line_height = 25;

    for (int i = 0; i < 2; i++) {
        int y = start_y + i * line_height;
        bool is_selected = (i == selected);

        std::string prefix = is_selected ? "> " : "  ";
        std::string text = prefix + std::to_string(i + 1) + ". " + options[i];

        draw_text(
            20,
            y,
            text,
            is_selected ? COLOR_YELLOW : COLOR_GREEN,
            12
        );

        if (is_selected) {
            draw_line(18, y + 14, 85, y + 14, COLOR_YELLOW);
        }
    }

    int bottom = SCREEN_H - 14;

    draw_text_small(10, bottom, "U/D", COLOR_DIM_GRAY);
    draw_text_small(35, bottom, "ENTER", COLOR_DIM_GRAY);
    draw_text_small(80, bottom, "3-back", COLOR_DIM_GRAY);
}

// ============================================================
//   ПИКСЕЛЬНЫЕ ИКОНКИ ДЛЯ ФАЙЛОВОГО МЕНЕДЖЕРА
// ============================================================

static const uint8_t ICON_FOLDER[8][8] = {
    {0, 0, 1, 1, 1, 1, 0, 0},
    {0, 1, 1, 1, 1, 1, 1, 0},
    {1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 1, 1, 1, 1}
};

static const uint8_t ICON_FILE[8][8] = {
    {1, 1, 1, 1, 1, 1, 0, 0},
    {1, 0, 0, 0, 0, 1, 0, 0},
    {1, 0, 0, 0, 0, 1, 0, 0},
    {1, 0, 0, 0, 0, 1, 0, 0},
    {1, 0, 0, 0, 0, 1, 0, 0},
    {1, 0, 0, 0, 0, 1, 0, 0},
    {1, 0, 0, 0, 0, 1, 0, 0},
    {1, 1, 1, 1, 1, 1, 0, 0}
};

// ============================================================
//   КОРРЕКТНОЕ ОБРЕЗАНИЕ UTF-8
// ============================================================

static std::string safe_utf8_substr(
    const std::string& str,
    int start,
    int length
) {
    if (start <= 0 && length >= static_cast<int>(str.length())) {
        return str;
    }

    if (start >= static_cast<int>(str.length())) {
        return "";
    }

    int pos = 0;
    int char_count = 0;

    while (pos < static_cast<int>(str.length()) && char_count < start) {
        unsigned char c = static_cast<unsigned char>(str[pos]);

        if (c < 0x80) {
            pos += 1;
        } else if (c < 0xE0) {
            pos += 2;
        } else if (c < 0xF0) {
            pos += 3;
        } else {
            pos += 4;
        }

        char_count++;
    }

    int start_byte = pos;
    int end_byte = start_byte;

    char_count = 0;

    while (end_byte < static_cast<int>(str.length()) && char_count < length) {
        unsigned char c = static_cast<unsigned char>(str[end_byte]);

        if (c < 0x80) {
            end_byte += 1;
        } else if (c < 0xE0) {
            end_byte += 2;
        } else if (c < 0xF0) {
            end_byte += 3;
        } else {
            end_byte += 4;
        }

        char_count++;
    }

    return str.substr(start_byte, end_byte - start_byte);
}

// ============================================================
//   РИСОВАНИЕ ИКОНКИ
// ============================================================

static void draw_pixel_icon(
    int x,
    int y,
    const uint8_t icon[8][8],
    uint16_t color,
    int scale
) {
    if (scale <= 0) {
        scale = 1;
    }

    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            if (!icon[row][col]) {
                continue;
            }

            for (int sy = 0; sy < scale; sy++) {
                for (int sx = 0; sx < scale; sx++) {
                    draw_pixel(
                        x + col * scale + sx,
                        y + row * scale + sy,
                        color
                    );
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

    draw_pixel_icon(5, 5, ICON_FOLDER, COLOR_CYAN, 1);
    draw_text(18, 5, path, COLOR_CYAN, 10);

    int y = 28;
    int max_visible = 5;
    int start = std::max(0, selected - 2);

    for (
        int i = start;
        i < start + max_visible && i < static_cast<int>(entries.size());
        i++
    ) {
        const auto& entry = entries[i];
        bool is_selected = (i == selected);

        uint16_t color = is_selected ? COLOR_YELLOW : COLOR_GREEN;

        if (entry.is_directory) {
            draw_pixel_icon(5, y, ICON_FOLDER, color, 2);
        } else {
            draw_pixel_icon(5, y, ICON_FILE, color, 2);
        }

        std::string display_name = g_file_manager.get_scrolling_name(i, 14);

        if (display_name.empty()) {
            display_name = entry.name;

            if (display_name.length() > 14) {
                display_name = display_name.substr(0, 14);
            }
        }

        if (is_selected) {
            draw_text(25, y, "> " + display_name, color, 10);
            draw_line(30, y + 14, SCREEN_W - 10, y + 14, COLOR_YELLOW);
        } else {
            draw_text(25, y, display_name, color, 10);
        }

        y += 18;
    }

    int bottom = SCREEN_H - 15;

    draw_text_small(5, bottom, "U/D", COLOR_DIM_GRAY);
    draw_text_small(30, bottom, "R-ent", COLOR_DIM_GRAY);
    draw_text_small(70, bottom, "L-back", COLOR_DIM_GRAY);
}

// ============================================================
//   ПРОСМОТРЩИК ТЕКСТА
// ============================================================

void draw_file_viewer() {
    const auto& lines = g_text_viewer.get_lines();
    int current = g_text_viewer.get_current_line();
    int offset = g_text_viewer.get_current_offset();

    draw_text(5, 5, "FILE VIEWER", COLOR_CYAN, 10);
    draw_text_small(SCREEN_W - 50, 5, "3-exit", COLOR_DIM_GRAY);

    int y = 25;
    int max_lines = 5;
    int start = std::max(0, current - 2);

    for (
        int i = start;
        i < start + max_lines && i < static_cast<int>(lines.size());
        i++
    ) {
        std::string line = safe_utf8_substr(
            lines[i],
            offset,
            TextViewer::VIEWER_WIDTH
        );

        draw_text(10, y, line, COLOR_GREEN, 10);
        y += 18;
    }

    std::string pos =
        std::to_string(current + 1) + "/" +
        std::to_string(lines.size());

    int bottom = SCREEN_H - 15;

    draw_text_small(5, bottom, pos, COLOR_DIM_GRAY);
    draw_text_small(60, bottom, "L/R scroll", COLOR_DIM_GRAY);
}

// ============================================================
//   ГЛАВНЫЙ РЕНДЕРИНГ
// ============================================================

void render_frame(int selected) {
    if (!g_renderer) {
        return;
    }

    draw_fill(COLOR_BLACK);
    draw_rect(2, 2, SCREEN_W - 4, SCREEN_H - 4, COLOR_DIM_GRAY);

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