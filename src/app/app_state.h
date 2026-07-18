#ifndef APP_STATE_H
#define APP_STATE_H

#include <string>
#include <vector>
#include "core/wifi.h"
#include "core/network.h"

// ------------------------------------------------------------
//  СОСТОЯНИЯ ПРОГРАММЫ
// ------------------------------------------------------------
enum AppState {
    STATE_MENU,
    STATE_WIFI_SELECT,
    STATE_CAPTURING,
    STATE_CAPTURE_SUCCESS,
    STATE_SCAN_RESULTS,
    STATE_SCANNING,
    STATE_FILE_MANAGER,
    STATE_FILE_VIEWER
};

// ------------------------------------------------------------
//  ГЛОБАЛЬНЫЕ ПЕРЕМЕННЫЕ (объявление — extern!)
// ------------------------------------------------------------
extern AppState g_state;

// Wi-Fi
extern std::vector<WiFiNetwork> g_wifi_networks;
extern int g_wifi_selected;
extern int g_wifi_scroll;

// Захват
extern std::string g_current_essid;
extern bool g_capture_success;
extern std::string g_capture_status;
extern int g_capture_anim_frame;

// Результаты сканирования
extern std::vector<DeviceInfo> g_scan_results;
extern int g_current_device;
extern bool g_scan_complete;

// FileManager и TextViewer
class FileManager;
class TextViewer;
extern FileManager g_file_manager;
extern TextViewer g_text_viewer;

// ------------------------------------------------------------
//  ФУНКЦИИ
// ------------------------------------------------------------
void set_state(AppState new_state);
void reset_capture_state();
void reset_scan_state();

#endif