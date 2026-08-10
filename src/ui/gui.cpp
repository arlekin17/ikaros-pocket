#include "display.h"
#include "st7735.h"

#include "app/app_state.h"
#include "app/menu.h"
#include "core/network.h"
#include "core/file_manager.h"
#include "core/text_viewer.h"

#include <algorithm>
#include <chrono>
#include <string>

namespace {

// ------------------------------------------------------------
// Цвета RGB565
// ------------------------------------------------------------
constexpr uint16_t COLOR_BLACK = 0x0000;
constexpr uint16_t COLOR_WHITE = 0xFFFF;
constexpr uint16_t COLOR_GREEN = 0x07E0;
constexpr uint16_t COLOR_YELLOW = 0xFFE0;
constexpr uint16_t COLOR_CYAN = 0x07FF;
constexpr uint16_t COLOR_RED = 0xF800;
constexpr uint16_t COLOR_BLUE = 0x001F;
constexpr uint16_t COLOR_GRAY = 0x8410;
constexpr uint16_t COLOR_DARK_GRAY = 0x4208;

// ------------------------------------------------------------
// Layout
// ------------------------------------------------------------
constexpr int TITLE_HEIGHT = 12;
constexpr int ITEM_HEIGHT = 12;
constexpr int LIST_VISIBLE = 9;

constexpr int PORT_ITEM_HEIGHT = 16;
constexpr int PORT_VISIBLE = 4;

constexpr int TEXT_LINE_HEIGHT = 9;
constexpr int TEXT_VISIBLE_LINES = 11;

// ------------------------------------------------------------
// Helpers
// ------------------------------------------------------------

std::string truncate_text(const std::string& text, int max_chars) {
    if (max_chars <= 0) {
        return "";
    }

    if (static_cast<int>(text.size()) <= max_chars) {
        return text;
    }

    if (max_chars <= 3) {
        return text.substr(0, max_chars);
    }

    return text.substr(0, max_chars - 3) + "...";
}

void update_scroll_offset(
    int total,
    int selected,
    int visible,
    int& offset
) {
    if (total <= visible) {
        offset = 0;
        return;
    }

    if (selected < offset) {
        offset = selected;
    }

    if (selected >= offset + visible) {
        offset = selected - visible + 1;
    }

    offset = std::max(0, offset);
    offset = std::min(offset, total - visible);
}

void draw_title(const std::string& title) {
    lcd::fill_rect(0, 0, lcd::WIDTH, TITLE_HEIGHT, COLOR_BLUE);
    lcd::draw_text(2, 2, truncate_text(title, 20), COLOR_WHITE, COLOR_BLUE);
}

void draw_scrollbar(
    int top,
    int height,
    int total,
    int visible,
    int offset
) {
    if (total <= visible || height <= 0) {
        return;
    }

    int x = lcd::WIDTH - 3;

    lcd::fill_rect(x, top, 3, height, COLOR_DARK_GRAY);

    int thumb_height = std::max(8, height * visible / total);

    int max_offset = total - visible;

    if (max_offset <= 0) {
        return;
    }

    int thumb_y = top + (height - thumb_height) * offset / max_offset;

    thumb_y = std::max(top, thumb_y);
    thumb_y = std::min(thumb_y, top + height - thumb_height);

    lcd::fill_rect(x, thumb_y, 3, thumb_height, COLOR_WHITE);
}

void draw_list_item(
    int y,
    bool selected,
    const std::string& text,
    uint16_t normal_color
) {
    uint16_t bg = selected ? COLOR_BLUE : COLOR_BLACK;
    uint16_t fg = selected ? COLOR_WHITE : normal_color;

    lcd::fill_rect(0, y, lcd::WIDTH - 3, ITEM_HEIGHT, bg);
    lcd::draw_text(2, y + 2, truncate_text(text, 20), fg, bg);
}

// ------------------------------------------------------------
// Screens
// ------------------------------------------------------------

void draw_menu(int selected) {
    static int menu_scroll = 0;

    update_scroll_offset(
        MENU_ITEMS,
        selected,
        LIST_VISIBLE,
        menu_scroll
    );

    draw_title("MENU");

    for (int i = 0; i < LIST_VISIBLE; ++i) {
        int index = menu_scroll + i;

        if (index >= MENU_ITEMS) {
            break;
        }

        int y = TITLE_HEIGHT + i * ITEM_HEIGHT;

        draw_list_item(
            y,
            index == selected,
            MENU_NAMES[index],
            COLOR_GREEN
        );
    }

    draw_scrollbar(
        TITLE_HEIGHT,
        LIST_VISIBLE * ITEM_HEIGHT,
        MENU_ITEMS,
        LIST_VISIBLE,
        menu_scroll
    );
}

void draw_wifi_select() {
    draw_title("WI-FI");

    if (!g_wifi_scan_done) {
        lcd::draw_text(2, 20, "Scanning...", COLOR_YELLOW, COLOR_BLACK);
        lcd::draw_text(2, 34, "Please wait", COLOR_GRAY, COLOR_BLACK);
        return;
    }

    if (g_wifi_networks.empty()) {
        lcd::draw_text(2, 20, "No networks", COLOR_RED, COLOR_BLACK);
        lcd::draw_text(2, 34, "KEY3 back", COLOR_GRAY, COLOR_BLACK);
        return;
    }

    int selected = g_wifi_selected;

    selected = std::max(0, selected);
    selected = std::min(selected, static_cast<int>(g_wifi_networks.size()) - 1);

    update_scroll_offset(
        static_cast<int>(g_wifi_networks.size()),
        selected,
        LIST_VISIBLE,
        g_wifi_scroll
    );

    for (int i = 0; i < LIST_VISIBLE; ++i) {
        int index = g_wifi_scroll + i;

        if (index >= static_cast<int>(g_wifi_networks.size())) {
            break;
        }

        const auto& network = g_wifi_networks[index];

        std::string label = network.essid;

        if (label.empty()) {
            label = "<hidden>";
        }

        if (!network.channel.empty()) {
            label += " ch" + network.channel;
        }

        int y = TITLE_HEIGHT + i * ITEM_HEIGHT;

        draw_list_item(
            y,
            index == selected,
            label,
            COLOR_CYAN
        );
    }

    draw_scrollbar(
        TITLE_HEIGHT,
        LIST_VISIBLE * ITEM_HEIGHT,
        static_cast<int>(g_wifi_networks.size()),
        LIST_VISIBLE,
        g_wifi_scroll
    );
}

void draw_capture() {
    draw_title("CAPTURE");

    lcd::draw_text(
        2,
        18,
        truncate_text(g_current_essid, 20),
        COLOR_WHITE,
        COLOR_BLACK
    );

    lcd::draw_text(
        2,
        32,
        truncate_text(g_capture_status, 20),
        COLOR_YELLOW,
        COLOR_BLACK
    );

    static int spinner_frame = 0;
    static auto last_time = std::chrono::steady_clock::now();

    auto now = std::chrono::steady_clock::now();

    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now - last_time
    ).count();

    if (ms > 200) {
        spinner_frame++;
        last_time = now;
    }

    const char spinner_chars[] = {'|', '/', '-', '\\'};
    std::string spinner;
    spinner += spinner_chars[spinner_frame % 4];

    lcd::draw_text(2, 52, spinner, COLOR_CYAN, COLOR_BLACK);

    lcd::draw_text(2, 80, "KEY2 stop", COLOR_GRAY, COLOR_BLACK);
}

void draw_capture_success() {
    draw_title("SUCCESS");

    lcd::draw_text(2, 24, "Handshake saved", COLOR_GREEN, COLOR_BLACK);
    lcd::draw_text(2, 40, truncate_text(g_current_essid, 20), COLOR_WHITE, COLOR_BLACK);
    lcd::draw_text(2, 70, "KEY1/KEY3 back", COLOR_GRAY, COLOR_BLACK);
}

void draw_scanning() {
    draw_title("SCAN");

    lcd::draw_text(2, 24, "Scanning network", COLOR_YELLOW, COLOR_BLACK);

    static int spinner_frame = 0;
    static auto last_time = std::chrono::steady_clock::now();

    auto now = std::chrono::steady_clock::now();

    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now - last_time
    ).count();

    if (ms > 200) {
        spinner_frame++;
        last_time = now;
    }

    const char spinner_chars[] = {'|', '/', '-', '\\'};
    std::string spinner;
    spinner += spinner_chars[spinner_frame % 4];

    lcd::draw_text(2, 44, spinner, COLOR_CYAN, COLOR_BLACK);
}

void draw_scan_results() {
    draw_title("SCAN");

    const auto& devices = get_scan_results();

    if (devices.empty()) {
        lcd::draw_text(2, 24, "No devices", COLOR_RED, COLOR_BLACK);
        lcd::draw_text(2, 40, "KEY3 back", COLOR_GRAY, COLOR_BLACK);
        return;
    }

    int current = get_current_device_index();

    current = std::max(0, current);
    current = std::min(current, static_cast<int>(devices.size()) - 1);

    const auto& device = devices[current];

    lcd::draw_text(
        2,
        TITLE_HEIGHT + 1,
        truncate_text(device.ip, 20),
        COLOR_CYAN,
        COLOR_BLACK
    );

    int total_ports = static_cast<int>(device.ports.size());

    if (total_ports == 0) {
        lcd::draw_text(2, TITLE_HEIGHT + 16, "No open ports", COLOR_YELLOW, COLOR_BLACK);
    }

    int max_scroll = total_ports > PORT_VISIBLE ? total_ports - PORT_VISIBLE : 0;

    if (g_port_scroll < 0) {
        g_port_scroll = 0;
    }

    if (g_port_scroll > max_scroll) {
        g_port_scroll = max_scroll;
    }

    int y = TITLE_HEIGHT + 14;

    for (int i = 0; i < PORT_VISIBLE; ++i) {
        int port_index = g_port_scroll + i;

        if (port_index >= total_ports) {
            break;
        }

        const auto& port = device.ports[port_index];

        std::string line =
            port.port + "/" + port.state + " " + port.service;

        lcd::fill_rect(0, y, lcd::WIDTH - 3, PORT_ITEM_HEIGHT, COLOR_BLACK);

        lcd::draw_text(
            2,
            y + 4,
            truncate_text(line, 20),
            COLOR_GREEN,
            COLOR_BLACK
        );

        y += PORT_ITEM_HEIGHT;
    }

    draw_scrollbar(
        TITLE_HEIGHT + 14,
        PORT_VISIBLE * PORT_ITEM_HEIGHT,
        total_ports,
        PORT_VISIBLE,
        g_port_scroll
    );

    std::string counter =
        std::to_string(current + 1) + "/" + std::to_string(devices.size());

    lcd::draw_text(2, lcd::HEIGHT - 9, counter, COLOR_GRAY, COLOR_BLACK);
}

void draw_file_manager() {
    static int file_scroll = 0;

    g_file_manager.update_scroll_animation();

    draw_title("FILES");

    const auto& entries = g_file_manager.get_entries();

    if (entries.empty()) {
        lcd::draw_text(2, 24, "Empty directory", COLOR_YELLOW, COLOR_BLACK);
        return;
    }

    int selected = g_file_manager.get_selected_index();

    selected = std::max(0, selected);
    selected = std::min(selected, static_cast<int>(entries.size()) - 1);

    update_scroll_offset(
        static_cast<int>(entries.size()),
        selected,
        LIST_VISIBLE,
        file_scroll
    );

    for (int i = 0; i < LIST_VISIBLE; ++i) {
        int index = file_scroll + i;

        if (index >= static_cast<int>(entries.size())) {
            break;
        }

        const auto& entry = entries[index];

        std::string label;

        if (index == selected) {
            label = g_file_manager.get_scrolling_name(index, 18);
        } else {
            label = truncate_text(entry.name, 18);
        }

        if (entry.is_directory) {
            label += "/";
        }

        uint16_t color = entry.is_directory ? COLOR_YELLOW : COLOR_GREEN;

        int y = TITLE_HEIGHT + i * ITEM_HEIGHT;

        draw_list_item(
            y,
            index == selected,
            label,
            color
        );
    }

    draw_scrollbar(
        TITLE_HEIGHT,
        LIST_VISIBLE * ITEM_HEIGHT,
        static_cast<int>(entries.size()),
        LIST_VISIBLE,
        file_scroll
    );
}

void draw_file_viewer() {
    draw_title("VIEW");

    const auto& lines = g_text_viewer.get_lines();

    if (lines.empty()) {
        lcd::draw_text(2, 24, "Empty file", COLOR_YELLOW, COLOR_BLACK);
        return;
    }

    int start_line = g_text_viewer.get_current_line();
    int offset_x = g_text_viewer.get_current_offset();

    start_line = std::max(0, start_line);
    start_line = std::min(start_line, static_cast<int>(lines.size()) - 1);

    for (int i = 0; i < TEXT_VISIBLE_LINES; ++i) {
        int line_index = start_line + i;

        if (line_index >= static_cast<int>(lines.size())) {
            break;
        }

        std::string line = lines[line_index];

        if (offset_x < static_cast<int>(line.size())) {
            line = line.substr(offset_x, 21);
        } else {
            line = "";
        }

        lcd::draw_text(
            0,
            TITLE_HEIGHT + i * TEXT_LINE_HEIGHT,
            line,
            COLOR_GREEN,
            COLOR_BLACK
        );
    }

    draw_scrollbar(
        TITLE_HEIGHT,
        TEXT_VISIBLE_LINES * TEXT_LINE_HEIGHT,
        static_cast<int>(lines.size()),
        TEXT_VISIBLE_LINES,
        start_line
    );

    lcd::draw_text(0, lcd::HEIGHT - 8, "KEY2 back", COLOR_GRAY, COLOR_BLACK);
}

} // namespace

// ------------------------------------------------------------
// Public display API expected by menu.cpp
// ------------------------------------------------------------

bool init_display() {
    if (!lcd::init()) {
        return false;
    }

    lcd::clear(COLOR_BLACK);
    lcd::flush();

    return true;
}

void render_frame(int selected) {
    // Если фоновое сканирование сети завершилось,
    // автоматически переключаем экран на результаты.
    if (g_state == STATE_SCANNING && is_scan_complete()) {
        set_state(STATE_SCAN_RESULTS);
    }

    switch (g_state) {
        case STATE_MENU:
            draw_menu(selected);
            break;

        case STATE_WIFI_SELECT:
            draw_wifi_select();
            break;

        case STATE_CAPTURING:
            draw_capture();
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
            lcd::clear(COLOR_BLACK);
            lcd::draw_text(2, 2, "UNKNOWN", COLOR_RED, COLOR_BLACK);
            break;
    }

    lcd::flush();
}

void cleanup_display() {
    lcd::cleanup();
}