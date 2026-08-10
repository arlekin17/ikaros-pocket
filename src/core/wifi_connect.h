#ifndef CORE_WIFI_CONNECT_H
#define CORE_WIFI_CONNECT_H

#include <string>
#include <vector>

struct WifiAp {
    std::string ssid;
    std::string security;
    int signal = 0;
};

// nmcli функции
std::vector<WifiAp> wifi_scan_aps();
std::vector<std::string> wifi_known_ssids();
std::string wifi_current_ssid();
bool wifi_is_known(const std::string& ssid);
bool wifi_connect_open_or_known(const std::string& ssid);
bool wifi_connect_with_password(const std::string& ssid, const std::string& password);

// Новая функция раскладки (возвращает массив массивов строк)
const std::vector<std::vector<std::string>>& get_kb_layout();

// Глобальные переменные Wi-Fi
extern std::vector<WifiAp> g_wifi_aps;
extern std::vector<std::string> g_wifi_known;
extern int g_wifi_ap_selected;
extern int g_wifi_ap_scroll;
extern std::string g_wifi_target_ssid;
extern std::string g_wifi_password;
extern std::string g_wifi_status;
extern std::string g_wifi_current;

// Глобальные переменные клавиатуры
extern int g_kb_row;
extern int g_kb_col;
extern int g_kb_shift; // 0 = строчные, 1 = заглавные

#endif // CORE_WIFI_CONNECT_H
