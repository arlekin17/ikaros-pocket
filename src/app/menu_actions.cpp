#include "app/menu.h"
#include "app/app_state.h"
#include "core/wifi.h"
#include "core/network.h"
#include "core/wifi_connect.h"
#include <iostream>
#include <thread>
#include <string>
#include <vector>

void action_capture() {
    g_wifi_networks.clear();
    g_wifi_selected = 0;
    g_wifi_scroll = 0;
    g_wifi_scan_done = false;

    set_state(STATE_WIFI_SELECT);

    std::thread([]() {
        std::string interface = find_wifi_interface();

        if (!interface.empty()) {
            std::vector<WiFiNetwork> networks = check_wifi(interface);
            g_wifi_networks = networks;
        }

        g_wifi_scan_done = true;
    }).detach();
}

void action_convert() {
    std::cout << "[ACTION] Convert: TODO" << std::endl;
}

void action_decrypt() {
    std::cout << "[ACTION] Decrypt: TODO" << std::endl;
}

void action_scan() {
    reset_scan_state();
    set_state(STATE_SCANNING);

    std::thread([]() {
        scan_network_and_store();
    }).detach();
}

void action_files() {
    set_state(STATE_FILE_MANAGER);
}
void action_wifi() {
    g_wifi_status = "Scanning...";
    g_wifi_aps.clear();
    g_wifi_ap_selected = 0;
    g_wifi_ap_scroll = 0;
    set_state(STATE_WIFI_CONNECT);

    std::thread([]() {
        g_wifi_aps = wifi_scan_aps();
        g_wifi_known = wifi_known_ssids();
        g_wifi_current = wifi_current_ssid();
        g_wifi_status = "";
    }).detach();
}
