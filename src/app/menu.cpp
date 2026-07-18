#include "menu.h"
#include "app_state.h"
#include "core/wifi.h"
#include "core/crypto.h"
#include "core/network.h"
#include "core/schedule.h"
#include "core/capture.h"
#include "core/file_manager.h"
#include <iostream>
#include <thread>

const std::string MENU_NAMES[] = {
    "Capture",
    "Convert",
    "Decrypt",
    "Scan",
    "Schedule",
    "Files"
};
const int MENU_ITEMS = 6;

void action_files() {
    std::cout << "\033[0;32m▶ RUN: File Manager\033[0m" << std::endl;
    g_state = STATE_FILE_MANAGER;
}

void action_capture() {
    std::cout << "\033[0;32m▶ RUN: Capture handshake\033[0m" << std::endl;
    std::string interface = find_wifi_interface();
    if (interface.empty()) {
        std::cout << "Wi-Fi interface not found!" << std::endl;
        return;
    }
    g_wifi_networks = check_wifi(interface);
    if (g_wifi_networks.empty()) {
        std::cout << "No networks found!" << std::endl;
        return;
    }
    g_wifi_selected = 0;
    g_wifi_scroll = 0;
    g_state = STATE_WIFI_SELECT;
}

void action_convert() {
    std::cout << "\033[0;32m▶ RUN: Convert .cap → .22000\033[0m" << std::endl;
    convert_to_22000();
}

void action_decrypt() {
    std::cout << "\033[0;32m▶ RUN: Decrypt\033[0m" << std::endl;
    decrypt_wpa();
}

void action_scan() {
    std::cout << "\033[0;32m▶ RUN: Nmap scan\033[0m" << std::endl;
    g_state = STATE_SCANNING;
    std::thread scan_thread([]() {
        show_network_scan();
        g_state = STATE_SCAN_RESULTS;
    });
    scan_thread.detach();
}

void action_schedule() {
    std::cout << "\033[0;32m▶ RUN: Schedule\033[0m" << std::endl;
    if (fetch_schedule("2944", "2026-04-13", "2026-04-14")) {
        show_schedule();
    } else {
        std::cout << "\033[0;31mFailed to load schedule\033[0m" << std::endl;
    }
}

void (*menu_actions[])() = {
    action_capture,
    action_convert,
    action_decrypt,
    action_scan,
    action_schedule,
    action_files
};