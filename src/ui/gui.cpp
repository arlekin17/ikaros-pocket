// src/ui/gui.cpp
//
//   Ikaros-Pocket GUI
//   - температура и CPU в заголовке (вместо "MENU/SCAN/FILES")
//   - тонкая полоска выделения
//   - тёплая палитра (персик / беж / апельсин)
//

#include "display.h"
#include "st7735.h"

#include "app/app_state.h"
#include "app/menu.h"
#include "core/network.h"
#include "core/file_manager.h"
#include "core/text_viewer.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <string>

extern int g_port_scroll;
extern bool g_wifi_scan_done;

namespace {

// ============================================================
//   ПАЛИТРА
// ============================================================
constexpr uint16_t C_BG     = 0x0000; // фон
constexpr uint16_t C_PEACH  = 0xFED7; // персик
constexpr uint16_t C_BEIGE  = 0xF7BB; // беж
constexpr uint16_t C_ORANGE = 0xFD20; // апельсин
constexpr uint16_t C_BROWN  = 0x79E2; // тёплый коричневый
constexpr uint16_t C_RED    = 0xF800; // ошибки
constexpr uint16_t C_DIM    = 0x940D; // приглушённый
constexpr uint16_t C_TRACK  = 0x3942; // трек скроллбара

// ============================================================
//   LAYOUT
// ============================================================
constexpr int TITLE_H  = 12;
constexpr int STATUS_H = 9;
constexpr int LIST_TOP = TITLE_H;
constexpr int LIST_AREA = lcd::HEIGHT - STATUS_H - LIST_TOP;
constexpr int ITEM_H   = 10;
constexpr int LIST_VISIBLE = LIST_AREA / ITEM_H;

constexpr int PORT_H = 14;
constexpr int PORT_VISIBLE = 4;

constexpr int LINE_H = 9;
constexpr int LINES_VISIBLE = LIST_AREA / LINE_H;

// ============================================================
//   ТЕМПЕРАТУРА + CPU
// ============================================================
struct SysInfo { int temp_c = 0; int cpu = 0; };

SysInfo read_sys_info() {
    static long prev_idle = 0, prev_total = 0;
    static int cached = 0;
    static bool first = true;
    static auto last = std::chrono::steady_clock::now();

    SysInfo info;

    std::ifstream tf("/sys/class/thermal/thermal_zone0/temp");
    if (tf) { int md = 0; tf >> md; info.temp_c = md / 1000; }

    auto now = std::chrono::steady_clock::now();
    bool do_cpu = first ||
        std::chrono::duration_cast<std::chrono::milliseconds>(now - last).count() >= 500;

    if (do_cpu) {
        std::ifstream sf("/proc/stat");
        if (sf) {
            std::string c;
            long u = 0, n = 0, s = 0, i = 0, w = 0, q = 0, sq = 0, st = 0;
            sf >> c >> u >> n >> s >> i >> w >> q >> sq >> st;
            long total = u + n + s + i + w + q + sq + st;
            long idle = i + w;
            if (!first && total - prev_total > 0) {
                cached = (int)(100 * ((total - prev_total) - (idle - prev_idle))
                               / (total - prev_total));
                cached = std::max(0, std::min(100, cached));
            }
            prev_total = total;
            prev_idle = idle;
        }
        first = false;
        last = now;
    }

    info.cpu = cached;
    return info;
}

// ============================================================
//   HELPERS
// ============================================================
std::string trunc_txt(const std::string& t, int m) {
    if (m <= 0) return "";
    if ((int)t.size() <= m) return t;
    if (m <= 3) return t.substr(0, m);
    return t.substr(0, m - 3) + "...";
}

void update_scroll_offset(int total, int selected, int visible, int& offset) {
    if (total <= visible) {
        offset = 0;
        return;
    }
    if (selected < offset) offset = selected;
    if (selected >= offset + visible) offset = selected - visible + 1;
    offset = std::max(0, offset);
    offset = std::min(offset, total - visible);
}

// ------------------------------------------------------------
//   ЗАГОЛОВОК С ТЕМПЕРАТУРОЙ И CPU (вместо текстового названия)
// ------------------------------------------------------------
void draw_title() {
    SysInfo info = read_sys_info();
    
    lcd::fill_rect(0, 0, lcd::WIDTH, TITLE_H, C_BROWN);
    lcd::fill_rect(0, TITLE_H - 1, lcd::WIDTH, 1, C_ORANGE);
    
    char buf[32];
    std::snprintf(buf, sizeof(buf), "T:%dC CPU:%d%%", info.temp_c, info.cpu);
    lcd::draw_text(2, 2, buf, C_PEACH, C_BROWN);
}

// ------------------------------------------------------------
//   СКРОЛЛБАР
// ------------------------------------------------------------
void draw_scrollbar(int top, int height, int total, int visible, int offset) {
    if (total <= visible || height <= 0) return;

    int x = lcd::WIDTH - 3;
    lcd::fill_rect(x, top, 3, height, C_TRACK);

    int thumb_h = std::max(8, height * visible / total);
    int max_off = total - visible;
    if (max_off <= 0) return;

    int thumb_y = top + (height - thumb_h) * offset / max_off;
    thumb_y = std::max(top, thumb_y);
    thumb_y = std::min(thumb_y, top + height - thumb_h);

    lcd::fill_rect(x, thumb_y, 3, thumb_h, C_ORANGE);
}

// ------------------------------------------------------------
//   ЭЛЕМЕНТ СПИСКА
// ------------------------------------------------------------
void draw_list_item(int y, bool selected, const std::string& text, uint16_t normal_color) {
    lcd::fill_rect(0, y, lcd::WIDTH - 3, ITEM_H, C_BG);

    if (selected) {
        lcd::fill_rect(1, y + 1, lcd::WIDTH - 6, ITEM_H - 2, C_BROWN);
        lcd::fill_rect(1, y + 1, 2, ITEM_H - 2, C_ORANGE);
        lcd::draw_text(5, y + 1, trunc_txt(text, 19), C_PEACH, C_BROWN);
    } else {
        lcd::draw_text(5, y + 1, trunc_txt(text, 19), normal_color, C_BG);
    }
}

// ------------------------------------------------------------
//   СПИННЕР
// ------------------------------------------------------------
char spinner_char() {
    static int frame = 0;
    static auto last = std::chrono::steady_clock::now();

    auto now = std::chrono::steady_clock::now();
    if (std::chrono::duration_cast<std::chrono::milliseconds>(now - last).count() > 200) {
        frame++;
        last = now;
    }
    const char chars[] = {'|', '/', '-', '\\'};
    return chars[frame % 4];
}

// ------------------------------------------------------------
//   СТАТУС-БАР (подсказки управления)
// ------------------------------------------------------------
void draw_status_bar(const std::string& hint) {
    int y = lcd::HEIGHT - STATUS_H;

    lcd::fill_rect(0, y, lcd::WIDTH, STATUS_H, C_BG);
    lcd::fill_rect(0, y, lcd::WIDTH, 1, C_TRACK);

    if (!hint.empty()) {
        lcd::draw_text(2, y + 1, hint, C_DIM, C_BG);
    }
}

// ============================================================
//   ЭКРАНЫ
// ============================================================

void draw_menu(int selected) {
    static int menu_scroll = 0;

    update_scroll_offset(MENU_ITEMS, selected, LIST_VISIBLE, menu_scroll);
    draw_title();

    for (int i = 0; i < LIST_VISIBLE; ++i) {
        int idx = menu_scroll + i;
        if (idx >= MENU_ITEMS) break;

        int y = LIST_TOP + i * ITEM_H;
        draw_list_item(y, idx == selected, MENU_NAMES[idx], C_BEIGE);
    }

    draw_scrollbar(LIST_TOP, LIST_VISIBLE * ITEM_H, MENU_ITEMS, LIST_VISIBLE, menu_scroll);
    draw_status_bar("K1=OK K3=Back");
}

void draw_wifi_select() {
    draw_title();

    if (!g_wifi_scan_done) {
        lcd::draw_text(2, 20, "Scanning...", C_ORANGE, C_BG);
        lcd::draw_text(2, 34, "Please wait", C_DIM, C_BG);
        draw_status_bar("");
        return;
    }

    if (g_wifi_networks.empty()) {
        lcd::draw_text(2, 20, "No networks", C_RED, C_BG);
        lcd::draw_text(2, 34, "K3 back", C_DIM, C_BG);
        draw_status_bar("");
        return;
    }

    int selected = g_wifi_selected;
    selected = std::max(0, selected);
    selected = std::min(selected, (int)g_wifi_networks.size() - 1);

    update_scroll_offset((int)g_wifi_networks.size(), selected, LIST_VISIBLE, g_wifi_scroll);

    for (int i = 0; i < LIST_VISIBLE; ++i) {
        int idx = g_wifi_scroll + i;
        if (idx >= (int)g_wifi_networks.size()) break;

        const auto& net = g_wifi_networks[idx];
        std::string label = net.essid.empty() ? "<hidden>" : net.essid;
        if (!net.channel.empty()) label += " ch" + net.channel;

        int y = LIST_TOP + i * ITEM_H;
        draw_list_item(y, idx == selected, label, C_PEACH);
    }

    draw_scrollbar(LIST_TOP, LIST_VISIBLE * ITEM_H, (int)g_wifi_networks.size(), LIST_VISIBLE, g_wifi_scroll);
    draw_status_bar("K1=start K3=back");
}

void draw_capture() {
    draw_title();

    lcd::draw_text(2, 18, trunc_txt(g_current_essid, 20), C_PEACH, C_BG);
    lcd::draw_text(2, 32, trunc_txt(g_capture_status, 20), C_ORANGE, C_BG);

    std::string spin;
    spin += spinner_char();
    lcd::draw_text(2, 52, spin, C_PEACH, C_BG);

    lcd::draw_text(2, 80, "K3 stop & back", C_DIM, C_BG);
    draw_status_bar("");
}

void draw_capture_success() {
    draw_title();

    lcd::draw_text(2, 24, "Handshake saved", C_ORANGE, C_BG);
    lcd::draw_text(2, 40, trunc_txt(g_current_essid, 20), C_PEACH, C_BG);
    lcd::draw_text(2, 70, "K1/K3 to menu", C_DIM, C_BG);
    draw_status_bar("");
}

void draw_scanning() {
    draw_title();

    lcd::draw_text(2, 24, "Scanning network", C_ORANGE, C_BG);

    std::string spin;
    spin += spinner_char();
    lcd::draw_text(2, 44, spin, C_PEACH, C_BG);

    draw_status_bar("K3=cancel");
}

void draw_scan_results() {
    draw_title();

    const auto& devices = get_scan_results();

    if (devices.empty()) {
        lcd::draw_text(2, 24, "No devices", C_RED, C_BG);
        lcd::draw_text(2, 40, "K3 back", C_DIM, C_BG);
        draw_status_bar("");
        return;
    }

    int current = get_current_device_index();
    current = std::max(0, current);
    current = std::min(current, (int)devices.size() - 1);

    const auto& device = devices[current];

    lcd::draw_text(2, LIST_TOP + 1, trunc_txt(device.ip, 20), C_PEACH, C_BG);

    int total_ports = (int)device.ports.size();

    if (total_ports == 0) {
        lcd::draw_text(2, LIST_TOP + 16, "No open ports", C_ORANGE, C_BG);
    }

    int max_scroll = total_ports > PORT_VISIBLE ? total_ports - PORT_VISIBLE : 0;
    if (g_port_scroll < 0) g_port_scroll = 0;
    if (g_port_scroll > max_scroll) g_port_scroll = max_scroll;

    int y = LIST_TOP + 14;

    for (int i = 0; i < PORT_VISIBLE; ++i) {
        int pi = g_port_scroll + i;
        if (pi >= total_ports) break;

        const auto& port = device.ports[pi];
        std::string line = port.port + "/" + port.state + " " + port.service;

        lcd::fill_rect(0, y, lcd::WIDTH - 3, PORT_H, C_BG);
        lcd::draw_text(2, y + 4, trunc_txt(line, 20), C_BEIGE, C_BG);

        y += PORT_H;
    }

    draw_scrollbar(LIST_TOP + 14, PORT_VISIBLE * PORT_H, total_ports, PORT_VISIBLE, g_port_scroll);

    std::string counter = std::to_string(current + 1) + "/" + std::to_string(devices.size());
    lcd::draw_text(2, lcd::HEIGHT - STATUS_H - 10, counter, C_DIM, C_BG);

    draw_status_bar("LR=dev UD=ports");
}

void draw_file_manager() {
    static int file_scroll = 0;

    g_file_manager.update_scroll_animation();
    draw_title();

    const auto& entries = g_file_manager.get_entries();

    if (entries.empty()) {
        lcd::draw_text(2, 24, "Empty directory", C_ORANGE, C_BG);
        draw_status_bar("");
        return;
    }

    int selected = g_file_manager.get_selected_index();
    selected = std::max(0, selected);
    selected = std::min(selected, (int)entries.size() - 1);

    update_scroll_offset((int)entries.size(), selected, LIST_VISIBLE, file_scroll);

    for (int i = 0; i < LIST_VISIBLE; ++i) {
        int idx = file_scroll + i;
        if (idx >= (int)entries.size()) break;

        const auto& entry = entries[idx];

        std::string label;
        if (idx == selected) {
            label = g_file_manager.get_scrolling_name(idx, 18);
        } else {
            label = trunc_txt(entry.name, 18);
        }

        if (entry.is_directory) label += "/";

        uint16_t color = entry.is_directory ? C_ORANGE : C_BEIGE;

        int y = LIST_TOP + i * ITEM_H;
        draw_list_item(y, idx == selected, label, color);
    }

    draw_scrollbar(LIST_TOP, LIST_VISIBLE * ITEM_H, (int)entries.size(), LIST_VISIBLE, file_scroll);
    draw_status_bar("K3=menu");
}

void draw_file_viewer() {
    draw_title();

    const auto& lines = g_text_viewer.get_lines();

    if (lines.empty()) {
        lcd::draw_text(2, 24, "Empty file", C_ORANGE, C_BG);
        draw_status_bar("K3=back");
        return;
    }

    int start_line = g_text_viewer.get_current_line();
    int offset_x = g_text_viewer.get_current_offset();

    start_line = std::max(0, start_line);
    start_line = std::min(start_line, (int)lines.size() - 1);

    for (int i = 0; i < LINES_VISIBLE; ++i) {
        int li = start_line + i;
        if (li >= (int)lines.size()) break;

        std::string line = lines[li];
        if (offset_x < (int)line.size()) {
            line = line.substr(offset_x, 21);
        } else {
            line = "";
        }

        lcd::draw_text(0, LIST_TOP + i * LINE_H, line, C_BEIGE, C_BG);
    }

    draw_scrollbar(LIST_TOP, LINES_VISIBLE * LINE_H, (int)lines.size(), LINES_VISIBLE, start_line);
    draw_status_bar("K3=back");
}

} // namespace
// ============================================================
//   ЭКРАН ПОДКЛЮЧЕНИЯ К WI-FI (список сетей)
// ============================================================

void draw_wifi_connect() {
    draw_title();

    if (!g_wifi_status.empty()) {
        lcd::draw_text(2, 20, g_wifi_status, C_ORANGE, C_BG);
        draw_status_bar("K3=menu");
        return;
    }

    if (g_wifi_aps.empty()) {
        lcd::draw_text(2, 20, "No networks found", C_RED, C_BG);
        lcd::draw_text(2, 34, "K3=back", C_DIM, C_BG);
        draw_status_bar("");
        return;
    }

    int total = (int)g_wifi_aps.size();
    int visible = 9;

    update_scroll_offset(total, g_wifi_ap_selected, visible, g_wifi_ap_scroll);

    for (int i = 0; i < visible; ++i) {
        int idx = g_wifi_ap_scroll + i;
        if (idx >= total) break;

        const auto& ap = g_wifi_aps[idx];
        int y = LIST_TOP + i * ITEM_H;

        lcd::fill_rect(0, y, lcd::WIDTH - 3, ITEM_H, C_BG);

        if (idx == g_wifi_ap_selected) {
            lcd::fill_rect(1, y + 1, lcd::WIDTH - 6, ITEM_H - 2, C_BROWN);
            lcd::fill_rect(1, y + 1, 2, ITEM_H - 2, C_ORANGE);
        }

        bool known = wifi_is_known(ap.ssid);
        bool open = ap.security.empty() || ap.security == "--";

        uint16_t color = C_BEIGE;
        if (open) color = C_PEACH;
        else if (known) color = C_ORANGE;
        else color = C_RED;

        std::string label = ap.ssid;
        if (idx == g_wifi_ap_selected) {
            label = trunc_txt(label, 16);
        } else {
            label = trunc_txt(label, 18);
        }

        int x = idx == g_wifi_ap_selected ? 5 : 2;
        lcd::draw_text(x, y + 1, label, color, C_BG);
    }

    draw_scrollbar(LIST_TOP, visible * ITEM_H, total, visible, g_wifi_ap_scroll);

    std::string hint = "K1=connect K3=menu";
    if (!g_wifi_current.empty()) {
        hint = "Cur: " + trunc_txt(g_wifi_current, 12);
    }
    draw_status_bar(hint);
}

// ============================================================
//   ЭКРАН КЛАВИАТУРЫ (ввод пароля)
// ============================================================

void draw_wifi_keyboard() {
    draw_title();

    // SSID
    lcd::draw_text(2, 14, "SSID: " + trunc_txt(g_wifi_target_ssid, 16), C_PEACH, C_BG);

    // Пароль (маскированный)
    std::string masked(g_wifi_password.size(), '*');
    lcd::draw_text(2, 26, "Pass: " + masked, C_ORANGE, C_BG);

    // Клавиатура
    const auto& layout = get_kb_layout();
    int start_y = 38;
    int key_h = 13; // Высота кнопки
    int key_w = 12; // Ширина кнопки (128 / 10 = 12.8)

    for (int row = 0; row < (int)layout.size(); ++row) {
        const auto& line = layout[row];
        int cols = line.size();
        int total_w = cols * key_w;
        int start_x = (lcd::WIDTH - total_w) / 2; // Центрируем клавиатуру

        for (int col = 0; col < cols; ++col) {
            int x = start_x + col * key_w;
            int y = start_y + row * key_h;
            bool selected = (row == g_kb_row && col == g_kb_col);
            const std::string& key_text = line[col];

            if (selected) {
                // Подсветка выбранной кнопки
                lcd::fill_rect(x, y, key_w, key_h, C_BROWN);
                
                // Центрируем текст внутри кнопки
                int text_w = key_text.length() * 5; // 5 - ширина шрифта
                int text_x = x + (key_w - text_w) / 2;
                if (text_x < x) text_x = x + 1;
                
                // Для OK и специальных символов цвет можно сделать ярче
                uint16_t text_color = (key_text == "OK" || key_text == "⌫" || key_text == "⇧") ? C_ORANGE : C_PEACH;
                lcd::draw_text(text_x, y + 3, key_text, text_color, C_BROWN);
            } else {
                // Обычная кнопка
                lcd::fill_rect(x, y, key_w, key_h, C_BG);
                
                int text_w = key_text.length() * 5;
                int text_x = x + (key_w - text_w) / 2;
                if (text_x < x) text_x = x + 1;
                
                uint16_t text_color = (key_text == "OK" || key_text == "⌫" || key_text == "⇧") ? C_ORANGE : C_BEIGE;
                lcd::draw_text(text_x, y + 3, key_text, text_color, C_BG);
            }
        }
    }

    draw_status_bar("K1=select K3=cancel");
}
// ============================================================
//   PUBLIC API
// ============================================================

bool init_display() {
    if (!lcd::init()) {
        return false;
    }
    lcd::clear(C_BG);
    lcd::flush();
    return true;
}

void render_frame(int selected) {
    if (g_state == STATE_SCANNING && is_scan_complete()) {
        set_state(STATE_SCAN_RESULTS);
    }

    lcd::clear(C_BG);

    switch (g_state) {
        case STATE_MENU:            draw_menu(selected); break;
        case STATE_WIFI_SELECT:     draw_wifi_select(); break;
        case STATE_CAPTURING:       draw_capture(); break;
        case STATE_CAPTURE_SUCCESS: draw_capture_success(); break;
        case STATE_SCANNING:        draw_scanning(); break;
        case STATE_SCAN_RESULTS:    draw_scan_results(); break;
        case STATE_FILE_MANAGER:    draw_file_manager(); break;
        case STATE_FILE_VIEWER:     draw_file_viewer(); break;
        case STATE_WIFI_CONNECT:    draw_wifi_connect(); break;      // ← ДОБАВИТЬ
        case STATE_WIFI_KEYBOARD:   draw_wifi_keyboard(); break; 
        default:
         lcd::draw_text(2, 2, "UNKNOWN", C_RED, C_BG);
         break;
    }

    lcd::flush();
}

void cleanup_display() {
    lcd::cleanup();
}
