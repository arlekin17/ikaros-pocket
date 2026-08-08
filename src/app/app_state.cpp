#include "app_state.h"
#include "core/file_manager.h"
#include "core/text_viewer.h"

// Определение глобальных переменных (только те, что не определены в других файлах)
AppState g_state = STATE_MENU;

std::vector<WiFiNetwork> g_wifi_networks;
int g_wifi_selected = 0;
int g_wifi_scroll = 0;

// Переменная прокрутки для результатов сканирования портов (объявлена в sdl_display.cpp)
extern int g_port_scroll;

std::string g_current_essid;
bool g_capture_success = false;
std::string g_capture_status = "";
int g_capture_anim_frame = 0;

// Глобальные объекты
FileManager g_file_manager;
TextViewer g_text_viewer;

void set_state(AppState new_state) {
    g_state = new_state;
}

void reset_capture_state() {
    g_capture_success = false;
    g_capture_status = "";
    g_capture_anim_frame = 0;
}

void reset_scan_state() {
    // Используем функции из network.h для очистки
    g_scan_results.clear();
    g_current_device = 0;
    g_scan_complete = false;
}