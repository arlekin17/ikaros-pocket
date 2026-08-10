#include "app_state.h" //подключаем файлы
#include "core/file_manager.h"
#include "core/text_viewer.h"

// Определение глобальных переменных (только те, что не определены в других файлах)
AppState g_state = STATE_MENU;

std::vector<WiFiNetwork> g_wifi_networks; //создаём вектор с названием WiFiNetwork который хранит в себе
int g_wifi_selected = 0; // переменную выбранной сети вайфай
int g_wifi_scroll = 0; //позицию прокрутки
bool g_wifi_scan_done = false; //закончен ли скан

std::string g_current_essid; //глобальная переменная текущего essid wifi сети
bool g_capture_success = false; //произошёл ли успешный захват
std::string g_capture_status = ""; //что статус захвата
int g_capture_anim_frame = 0;


int g_port_scroll = 0; //номер экрана при сконировании сети

// Глобальные объекты
FileManager g_file_manager; //объявление глобальныъ переменных
TextViewer g_text_viewer;

void set_state(AppState new_state) { 
    g_state = new_state;
}

void reset_capture_state() { //переменная для сброса захвата
    g_capture_success = false;  //произошёл ли успешный захват
    g_capture_status = "";//что статус захвата
    g_capture_anim_frame = 0;
}

void reset_scan_state() {    // Используем функции из network.h для очистки
    g_scan_results.clear();
    g_current_device = 0;
    g_scan_complete = false;
}