#include "st7735_render.h"
#include "app/app_state.h"
#include <string>
#include <vector>

#ifdef USE_DEVICE_DISPLAY

// Внешние переменные из app_state.cpp (общие для обоих режимов)
extern const std::string MENU_NAMES[];
extern const int MENU_ITEMS;
extern int g_port_scroll;
extern std::vector<WiFiNetwork> g_wifi_networks;
extern int g_wifi_selected;
extern int g_wifi_scroll;
extern std::string g_capture_status;
extern int g_capture_anim_frame;

// Прокрутка для меню
static int menu_scroll_offset = 0;
static const int MENU_VISIBLE = 4;

// ============================================================
//   ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ ДЛЯ ОТРИСОВКИ ТЕКСТА
// ============================================================

// Простая функция для рисования текста побуквенно (без шрифтов, только символы)
// Используем простую bitmap-имитацию для каждого символа
static void st7735_draw_char(int x, int y, char c, uint16_t color) {
    // Упрощенная 5x7 bitmap для символов (A-Z, 0-9, базовые символы)
    static const uint8_t font5x7[96][5] = {
        // ' ' (32)
        {0x00, 0x00, 0x00, 0x00, 0x00},
        // '!' (33)
        {0x00, 0x00, 0x5F, 0x00, 0x00},
        // '"' (34)
        {0x00, 0x07, 0x00, 0x07, 0x00},
        // '#' (35)
        {0x14, 0x7F, 0x14, 0x7F, 0x14},
        // '$' (36)
        {0x24, 0x2A, 0x7F, 0x2A, 0x12},
        // '%' (37)
        {0x23, 0x13, 0x08, 0x64, 0x62},
        // '&' (38)
        {0x36, 0x49, 0x55, 0x22, 0x50},
        // ''' (39)
        {0x00, 0x05, 0x03, 0x00, 0x00},
        // '(' (40)
        {0x00, 0x1C, 0x22, 0x41, 0x00},
        // ')' (41)
        {0x00, 0x41, 0x22, 0x1C, 0x00},
        // '*' (42)
        {0x14, 0x08, 0x3E, 0x08, 0x14},
        // '+' (43)
        {0x08, 0x08, 0x3E, 0x08, 0x08},
        // ',' (44)
        {0x00, 0x50, 0x30, 0x00, 0x00},
        // '-' (45)
        {0x08, 0x08, 0x08, 0x08, 0x08},
        // '.' (46)
        {0x00, 0x60, 0x60, 0x00, 0x00},
        // '/' (47)
        {0x20, 0x10, 0x08, 0x04, 0x02},
        // '0' (48)
        {0x3E, 0x51, 0x49, 0x45, 0x3E},
        // '1' (49)
        {0x00, 0x42, 0x7F, 0x40, 0x00},
        // '2' (50)
        {0x42, 0x61, 0x51, 0x49, 0x46},
        // '3' (51)
        {0x21, 0x41, 0x45, 0x4B, 0x31},
        // '4' (52)
        {0x18, 0x14, 0x12, 0x7F, 0x10},
        // '5' (53)
        {0x27, 0x45, 0x45, 0x45, 0x39},
        // '6' (54)
        {0x3C, 0x4A, 0x49, 0x49, 0x30},
        // '7' (55)
        {0x01, 0x71, 0x09, 0x05, 0x03},
        // '8' (56)
        {0x36, 0x49, 0x49, 0x49, 0x36},
        // '9' (57)
        {0x06, 0x49, 0x49, 0x29, 0x1E},
        // ':' (58)
        {0x00, 0x36, 0x36, 0x00, 0x00},
        // ';' (59)
        {0x00, 0x56, 0x36, 0x00, 0x00},
        // '<' (60)
        {0x08, 0x14, 0x22, 0x41, 0x00},
        // '=' (61)
        {0x14, 0x14, 0x14, 0x14, 0x14},
        // '>' (62)
        {0x00, 0x41, 0x22, 0x14, 0x08},
        // '?' (63)
        {0x02, 0x01, 0x51, 0x09, 0x06},
        // '@' (64)
        {0x32, 0x49, 0x79, 0x41, 0x3E},
        // 'A' (65)
        {0x7E, 0x11, 0x11, 0x11, 0x7E},
        // 'B' (66)
        {0x7F, 0x49, 0x49, 0x49, 0x36},
        // 'C' (67)
        {0x3E, 0x41, 0x41, 0x41, 0x22},
        // 'D' (68)
        {0x7F, 0x41, 0x41, 0x22, 0x1C},
        // 'E' (69)
        {0x7F, 0x49, 0x49, 0x49, 0x41},
        // 'F' (70)
        {0x7F, 0x09, 0x09, 0x09, 0x01},
        // 'G' (71)
        {0x3E, 0x41, 0x49, 0x49, 0x7A},
        // 'H' (72)
        {0x7F, 0x08, 0x08, 0x08, 0x7F},
        // 'I' (73)
        {0x00, 0x41, 0x7F, 0x41, 0x00},
        // 'J' (74)
        {0x20, 0x40, 0x41, 0x3F, 0x01},
        // 'K' (75)
        {0x7F, 0x08, 0x14, 0x22, 0x41},
        // 'L' (76)
        {0x7F, 0x40, 0x40, 0x40, 0x40},
        // 'M' (77)
        {0x7F, 0x02, 0x0C, 0x02, 0x7F},
        // 'N' (78)
        {0x7F, 0x04, 0x08, 0x10, 0x7F},
        // 'O' (79)
        {0x3E, 0x41, 0x41, 0x41, 0x3E},
        // 'P' (80)
        {0x7F, 0x09, 0x09, 0x09, 0x06},
        // 'Q' (81)
        {0x3E, 0x41, 0x51, 0x21, 0x5E},
        // 'R' (82)
        {0x7F, 0x09, 0x19, 0x29, 0x46},
        // 'S' (83)
        {0x46, 0x49, 0x49, 0x49, 0x31},
        // 'T' (84)
        {0x01, 0x01, 0x7F, 0x01, 0x01},
        // 'U' (85)
        {0x3F, 0x40, 0x40, 0x20, 0x1F},
        // 'V' (86)
        {0x1F, 0x20, 0x40, 0x20, 0x1F},
        // 'W' (87)
        {0x3F, 0x40, 0x38, 0x40, 0x3F},
        // 'X' (88)
        {0x63, 0x14, 0x08, 0x14, 0x63},
        // 'Y' (89)
        {0x07, 0x18, 0x60, 0x18, 0x07},
        // 'Z' (90)
        {0x21, 0x21, 0x21, 0x21, 0x21},
        // '[' (91)
        {0x00, 0x7F, 0x41, 0x41, 0x00},
        // '\' (92)
        {0x02, 0x04, 0x08, 0x10, 0x20},
        // ']' (93)
        {0x00, 0x41, 0x41, 0x7F, 0x00},
        // '^' (94)
        {0x04, 0x02, 0x01, 0x02, 0x04},
        // '_' (95)
        {0x40, 0x40, 0x40, 0x40, 0x40},
        // '`' (96)
        {0x00, 0x01, 0x02, 0x04, 0x00},
        // 'a' (97)
        {0x20, 0x54, 0x54, 0x54, 0x78},
        // 'b' (98)
        {0x7F, 0x48, 0x44, 0x44, 0x38},
        // 'c' (99)
        {0x38, 0x44, 0x44, 0x44, 0x20},
        // 'd' (100)
        {0x38, 0x44, 0x44, 0x48, 0x7F},
        // 'e' (101)
        {0x38, 0x54, 0x54, 0x54, 0x18},
        // 'f' (102)
        {0x08, 0x7E, 0x09, 0x01, 0x02},
        // 'g' (103)
        {0x08, 0x14, 0x54, 0x54, 0x3C},
        // 'h' (104)
        {0x7F, 0x08, 0x04, 0x04, 0x78},
        // 'i' (105)
        {0x00, 0x44, 0x7D, 0x40, 0x00},
        // 'j' (106)
        {0x20, 0x40, 0x44, 0x3D, 0x00},
        // 'k' (107)
        {0x7F, 0x08, 0x14, 0x22, 0x41},
        // 'l' (108)
        {0x00, 0x42, 0x7F, 0x40, 0x00},
        // 'm' (109)
        {0x7C, 0x08, 0x04, 0x7C, 0x00},
        // 'n' (110)
        {0x78, 0x04, 0x04, 0x78, 0x00},
        // 'o' (111)
        {0x38, 0x44, 0x44, 0x44, 0x38},
        // 'p' (112)
        {0x7C, 0x14, 0x14, 0x14, 0x08},
        // 'q' (113)
        {0x08, 0x14, 0x14, 0x18, 0x7C},
        // 'r' (114)
        {0x7C, 0x08, 0x04, 0x04, 0x00},
        // 's' (115)
        {0x48, 0x54, 0x54, 0x54, 0x20},
        // 't' (116)
        {0x04, 0x3F, 0x44, 0x40, 0x20},
        // 'u' (117)
        {0x3C, 0x40, 0x40, 0x20, 0x7C},
        // 'v' (118)
        {0x1C, 0x20, 0x40, 0x20, 0x1C},
        // 'w' (119)
        {0x3C, 0x40, 0x30, 0x40, 0x3C},
        // 'x' (120)
        {0x44, 0x28, 0x10, 0x28, 0x44},
        // 'y' (121)
        {0x0C, 0x50, 0x50, 0x50, 0x3C},
        // 'z' (122)
        {0x44, 0x64, 0x54, 0x4C, 0x44},
        // '{' (123)
        {0x00, 0x08, 0x36, 0x41, 0x00},
        // '|' (124)
        {0x00, 0x00, 0x7F, 0x00, 0x00},
        // '}' (125)
        {0x00, 0x41, 0x36, 0x08, 0x00},
        // '~' (126)
        {0x10, 0x20, 0x40, 0x20, 0x10},
        // '' (127)
        {0x00, 0x00, 0x00, 0x00, 0x00},
    };

    if (c < 32 || c > 127) return;
    
    uint8_t char_data = c - 32;
    for (int i = 0; i < 5; i++) {
        uint8_t col = font5x7[char_data][i];
        for (int j = 0; j < 7; j++) {
            if (col & (1 << j)) {
                st7735_draw_pixel(x + i, y + j, color);
            }
        }
    }
}

static void st7735_draw_string(int x, int y, const std::string& text, uint16_t color) {
    int cursor_x = x;
    for (char c : text) {
        if (c == '\n') {
            cursor_x = x;
            y += 8;
        } else {
            st7735_draw_char(cursor_x, y, c, color);
            cursor_x += 6;
        }
        if (cursor_x > SCREEN_WIDTH - 6) break;
    }
}

// ============================================================
//   ОТРИСОВКА МЕНЮ
// ============================================================

static void draw_menu_st7735(int selected) {
    // Очищаем экран
    st7735_clear(COLOR_BLACK);
    
    // Заголовок
    st7735_draw_string(15, 2, "IKAROS", COLOR_CYAN);
    st7735_draw_line(8, 14, 120, 14, COLOR_DARK_GRAY);
    
    // Корректируем scroll
    if (selected < menu_scroll_offset) menu_scroll_offset = selected;
    if (selected >= menu_scroll_offset + MENU_VISIBLE) {
        menu_scroll_offset = selected - MENU_VISIBLE + 1;
    }
    if (menu_scroll_offset < 0) menu_scroll_offset = 0;
    if (menu_scroll_offset > MENU_ITEMS - MENU_VISIBLE) {
        menu_scroll_offset = MENU_ITEMS - MENU_VISIBLE;
    }
    
    // Пункты меню
    int start_y = 18;
    int line_height = 16;
    
    for (int i = 0; i < MENU_VISIBLE; i++) {
        int idx = menu_scroll_offset + i;
        if (idx >= MENU_ITEMS) break;
        
        int y = start_y + i * line_height;
        bool is_selected = (idx == selected);
        
        std::string num = "[" + std::to_string(idx+1) + "]";
        if (is_selected) {
            st7735_draw_string(2, y, ">", COLOR_YELLOW);
            st7735_draw_string(12, y, num, COLOR_YELLOW);
            st7735_draw_string(35, y, MENU_NAMES[idx], COLOR_YELLOW);
        } else {
            st7735_draw_string(12, y, num, COLOR_DARK_GRAY);
            st7735_draw_string(35, y, MENU_NAMES[idx], COLOR_GREEN);
        }
    }
    
    // Полоса прокрутки
    if (MENU_ITEMS > MENU_VISIBLE) {
        int bar_x = SCREEN_WIDTH - 4;
        int bar_y = 18;
        int bar_h = MENU_VISIBLE * line_height;
        int thumb_h = bar_h * MENU_VISIBLE / MENU_ITEMS;
        int thumb_y = bar_y + (bar_h - thumb_h) * menu_scroll_offset / (MENU_ITEMS - MENU_VISIBLE);
        
        st7735_fill_rect(bar_x, bar_y, 2, bar_h, COLOR_DARK_GRAY);
        st7735_fill_rect(bar_x, thumb_y, 3, thumb_h, COLOR_YELLOW);
    }
    
    // Подсказки внизу
    st7735_draw_string(2, SCREEN_HEIGHT - 10, "UP/DN", COLOR_DARK_GRAY);
    st7735_draw_string(45, SCREEN_HEIGHT - 10, "ENT", COLOR_DARK_GRAY);
    st7735_draw_string(80, SCREEN_HEIGHT - 10, "2/3", COLOR_DARK_GRAY);
    
    // Прогресс-бар
    int bar_x = 5;
    int bar_y = SCREEN_HEIGHT - 3;
    int bar_w = SCREEN_WIDTH - 10;
    int bar_h = 2;
    int filled = (selected + 1) * bar_w / MENU_ITEMS;
    
    st7735_fill_rect(bar_x, bar_y, bar_w, bar_h, COLOR_DARK_GRAY);
    st7735_fill_rect(bar_x, bar_y, filled, bar_h, COLOR_YELLOW);
    
    st7735_update_display();
}

// ============================================================
//   ОТРИСОВКА ВЫБОРА WI-FI
// ============================================================

static void draw_wifi_select_st7735() {
    st7735_clear(COLOR_BLACK);
    st7735_draw_string(10, 2, "SELECT NET", COLOR_CYAN);
    st7735_draw_line(10, 14, 118, 14, COLOR_DARK_GRAY);
    
    int start_y = 18;
    int line_height = 14;
    int max_visible = 6;
    
    for (int i = 0; i < max_visible && i < (int)g_wifi_networks.size(); i++) {
        int idx = g_wifi_scroll + i;
        if (idx >= (int)g_wifi_networks.size()) break;
        
        int y = start_y + i * line_height;
        bool is_selected = (idx == g_wifi_selected);
        
        std::string display = g_wifi_networks[idx].essid;
        if (display.empty()) display = "<hidden>";
        if (display.length() > 18) display = display.substr(0, 18);
        
        if (is_selected) {
            st7735_draw_string(2, y, ">", COLOR_YELLOW);
            st7735_draw_string(12, y, display, COLOR_YELLOW);
        } else {
            st7735_draw_string(12, y, display, COLOR_GREEN);
        }
    }
    
    std::string page = std::to_string(g_wifi_selected + 1) + "/" + std::to_string(g_wifi_networks.size());
    st7735_draw_string(SCREEN_WIDTH - 40, SCREEN_HEIGHT - 10, page, COLOR_DARK_GRAY);
    
    st7735_update_display();
}

// ============================================================
//   ОТРИСОВКА ЗАХВАТА
// ============================================================

static void draw_capturing_st7735() {
    st7735_clear(COLOR_BLACK);
    st7735_draw_string(25, 2, "CAPTURE", COLOR_CYAN);
    
    std::string net_name = g_wifi_networks[g_wifi_selected].essid;
    if (net_name.empty()) net_name = "<hidden>";
    if (net_name.length() > 18) net_name = net_name.substr(0, 18);
    st7735_draw_string(15, 18, net_name, COLOR_GREEN);
    
    std::string dots;
    for (int i = 0; i < (g_capture_anim_frame % 5); i++) dots += ".";
    st7735_draw_string(15, 35, g_capture_status + dots, COLOR_YELLOW);
    
    // Прогресс-бар
    int bar_x = 10;
    int bar_y = 55;
    int bar_w = 108;
    int bar_h = 4;
    int progress = (g_capture_anim_frame % 20) * 5;
    int filled = progress * bar_w / 100;
    
    st7735_fill_rect(bar_x, bar_y, bar_w, bar_h, COLOR_DARK_GRAY);
    st7735_fill_rect(bar_x, bar_y, filled, bar_h, COLOR_YELLOW);
    
    st7735_draw_string(25, SCREEN_HEIGHT - 10, "2-stop", COLOR_DARK_GRAY);
    
    st7735_update_display();
}

// ============================================================
//   ОТРИСОВКА УСПЕХА
// ============================================================

static void draw_capture_success_st7735() {
    st7735_clear(COLOR_BLACK);
    st7735_draw_string(20, 15, "SUCCESS!", COLOR_GREEN);
    
    std::string net_name = g_wifi_networks[g_wifi_selected].essid;
    if (net_name.empty()) net_name = "<hidden>";
    if (net_name.length() > 18) net_name = net_name.substr(0, 18);
    st7735_draw_string(15, 35, net_name, COLOR_GREEN);
    
    // Галочка
    st7735_draw_line(50, 55, 60, 65, COLOR_GREEN);
    st7735_draw_line(60, 65, 75, 50, COLOR_GREEN);
    
    st7735_draw_string(20, SCREEN_HEIGHT - 10, "3-cont", COLOR_DARK_GRAY);
    
    st7735_update_display();
}

// ============================================================
//   ОТРИСОВКА СКАНИРОВАНИЯ
// ============================================================

static void draw_scanning_st7735() {
    st7735_clear(COLOR_BLACK);
    st7735_draw_string(30, 30, "SCAN...", COLOR_YELLOW);
    
    std::string dots;
    for (int i = 0; i < (g_capture_anim_frame % 5); i++) dots += ".";
    st7735_draw_string(35, 50, "wait" + dots, COLOR_DARK_GRAY);
    
    st7735_update_display();
}

// ============================================================
//   ОТРИСОВКА РЕЗУЛЬТАТОВ СКАНИРОВАНИЯ
// ============================================================

extern int get_current_device_index();
extern const std::vector<DeviceInfo>& get_scan_results();

static void draw_scan_results_st7735() {
    const auto& devices = get_scan_results();
    int current = get_current_device_index();
    
    st7735_clear(COLOR_BLACK);
    
    if (devices.empty()) {
        st7735_draw_string(25, 30, "No devs", COLOR_DARK_GRAY);
        st7735_draw_string(30, 50, "found", COLOR_DARK_GRAY);
        st7735_update_display();
        return;
    }
    
    if (current < 0 || current >= (int)devices.size()) return;
    
    const auto& device = devices[current];
    
    // Заголовок с IP
    st7735_draw_string(5, 2, "RESULTS", COLOR_CYAN);
    std::string ip_line = "IP:" + device.ip;
    st7735_draw_string(5, 12, ip_line, COLOR_YELLOW);
    
    // Порты (4 на экран с прокруткой)
    int start_y = 26;
    int line_height = 12;
    int max_ports = 6;
    int total_ports = device.ports.size();
    
    if (g_port_scroll < 0) g_port_scroll = 0;
    int max_scroll = total_ports > max_ports ? total_ports - max_ports : 0;
    if (g_port_scroll > max_scroll) g_port_scroll = max_scroll;
    
    if (total_ports == 0) {
        st7735_draw_string(10, 35, "(no ports)", COLOR_DARK_GRAY);
    } else {
        for (int i = 0; i < max_ports && i < total_ports; i++) {
            int idx = g_port_scroll + i;
            if (idx >= total_ports) break;
            const auto& port = device.ports[idx];
            std::string line = port.port + " " + port.service;
            if (line.length() > 20) line = line.substr(0, 20);
            st7735_draw_string(5, start_y + i * line_height, line, COLOR_GREEN);
        }
    }
    
    // Навигация
    std::string page = std::to_string(current + 1) + "/" + std::to_string(devices.size());
    st7735_draw_string(SCREEN_WIDTH - 40, SCREEN_HEIGHT - 10, page, COLOR_DARK_GRAY);
    
    st7735_update_display();
}

// ============================================================
//   ОТРИСОВКА МЕНЮ ДЕШИФРОВКИ
// ============================================================

void draw_decrypt_menu_st7735(int selected) {
    st7735_clear(COLOR_BLACK);
    st7735_draw_string(20, 2, "DECRYPT", COLOR_CYAN);
    st7735_draw_line(10, 14, 118, 14, COLOR_DARK_GRAY);
    
    st7735_draw_string(15, 25, "Local", selected == 0 ? COLOR_YELLOW : COLOR_GREEN);
    st7735_draw_string(15, 40, "SSH", selected == 1 ? COLOR_YELLOW : COLOR_GREEN);
    
    if (selected == 0) {
        st7735_draw_string(5, 25, ">", COLOR_YELLOW);
    } else {
        st7735_draw_string(5, 40, ">", COLOR_YELLOW);
    }
    
    st7735_draw_string(10, SCREEN_HEIGHT - 10, "ENT-select", COLOR_DARK_GRAY);
    st7735_update_display();
}

// ============================================================
//   ОТРИСОВКА МЕНЮ СЕТЕЙ
// ============================================================

void draw_networks_menu_st7735(const std::vector<WiFiNetwork>& networks, int selected, int scroll_offset) {
    st7735_clear(COLOR_BLACK);
    st7735_draw_string(15, 2, "SELECT NET", COLOR_CYAN);
    st7735_draw_line(10, 14, 118, 14, COLOR_DARK_GRAY);
    
    int start_y = 18;
    int line_height = 14;
    int max_visible = 6;
    
    for (int i = 0; i < max_visible && i < (int)networks.size(); i++) {
        int idx = scroll_offset + i;
        if (idx >= (int)networks.size()) break;
        
        int y = start_y + i * line_height;
        bool is_selected = (idx == selected);
        
        std::string display = networks[idx].essid;
        if (display.empty()) display = "<hidden>";
        if (display.length() > 18) display = display.substr(0, 18);
        
        if (is_selected) {
            st7735_draw_string(2, y, ">", COLOR_YELLOW);
            st7735_draw_string(12, y, display, COLOR_YELLOW);
        } else {
            st7735_draw_string(12, y, display, COLOR_GREEN);
        }
    }
    
    std::string page = std::to_string(selected + 1) + "/" + std::to_string(networks.size());
    st7735_draw_string(SCREEN_WIDTH - 40, SCREEN_HEIGHT - 10, page, COLOR_DARK_GRAY);
    
    st7735_update_display();
}

// ============================================================
//   ГЛАВНЫЙ РЕНДЕРИНГ
// ============================================================

void render_frame_st7735(int selected) {
    switch (g_state) {
        case STATE_MENU:
            draw_menu_st7735(selected);
            break;
        case STATE_WIFI_SELECT:
            draw_wifi_select_st7735();
            break;
        case STATE_CAPTURING:
            draw_capturing_st7735();
            break;
        case STATE_CAPTURE_SUCCESS:
            draw_capture_success_st7735();
            break;
        case STATE_SCANNING:
            draw_scanning_st7735();
            break;
        case STATE_SCAN_RESULTS:
            draw_scan_results_st7735();
            break;
        default:
            // Для остальных состояний пока просто очищаем экран
            st7735_clear(COLOR_BLACK);
            st7735_draw_string(10, 30, "TODO...", COLOR_DARK_GRAY);
            st7735_update_display();
            break;
    }
}

#endif // USE_DEVICE_DISPLAY
