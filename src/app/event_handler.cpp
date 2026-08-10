#include "event_handler.h"
#include "app_state.h"
#include "core/capture.h"
#include "core/network.h"
#include "core/wifi.h"
#include "menu.h"
#include "core/file_manager.h"
#include "core/text_viewer.h"
#include <iostream>
#include <thread>
#include <chrono>


extern const std::string MENU_NAMES[];

static std::chrono::steady_clock::time_point g_last_keypress_time;

void handle_keydown(InputKey key, int& selected) {
    auto now = std::chrono::steady_clock::now();
    if (std::chrono::duration_cast<std::chrono::milliseconds>(now - g_last_keypress_time).count() < 150) {
        return;
    }
    g_last_keypress_time = now;

    switch (key) {
        case InputKey::Up:
            if (g_state == STATE_MENU) {
                if (selected > 0) selected--;
            } else if (g_state == STATE_WIFI_SELECT) {
    if (g_wifi_networks.empty()) {
        break;
    }

    if (g_wifi_selected < 0 || g_wifi_selected >= (int)g_wifi_networks.size()) {
        break;
    }

    std::string interface = find_wifi_interface();

    if (interface.empty()) {
        std::cout << "Wi-Fi interface not found!" << std::endl;
        g_state = STATE_MENU;
        break;
    }

    const auto& net = g_wifi_networks[g_wifi_selected];

    g_current_essid = net.essid;
    g_state = STATE_CAPTURING;
    g_capture_success = false;
    g_capture_status = "Starting capture...";
    g_capture_anim_frame = 0;

    std::cout << "▶ Starting capture on: " << net.essid << std::endl;

    // Обязательно копируем значения, а не захватываем ссылки!
    std::string iface_copy = interface;
    std::string bssid_copy = net.bssid;
    std::string channel_copy = net.channel;
    std::string essid_copy = net.essid;

    std::thread capture_thread([iface_copy, bssid_copy, channel_copy, essid_copy]() {
        start_real_capture(iface_copy, bssid_copy, channel_copy, essid_copy);
    });

    capture_thread.detach();

    g_capture_status = "Waiting for handshake";
} else if (g_state == STATE_SCAN_RESULTS) {
                if (g_port_scroll > 0) g_port_scroll--;
            } else if (g_state == STATE_FILE_MANAGER) {
                int idx = g_file_manager.get_selected_index() - 1;
                if (idx < 0) idx = 0;
                g_file_manager.set_selected_index(idx);
            } else if (g_state == STATE_FILE_VIEWER) {
                g_text_viewer.scroll_up();
            }
            break;

        case InputKey::Down:
            if (g_state == STATE_MENU) {
                if (selected < MENU_ITEMS - 1) selected++;
            } else if (g_state == STATE_WIFI_SELECT) {
                if (g_wifi_selected < (int)g_wifi_networks.size() - 1) {
                    g_wifi_selected++;
                    if (g_wifi_selected >= g_wifi_scroll + 7) {
                        g_wifi_scroll = g_wifi_selected - 6;
                    }
                }
            } else if (g_state == STATE_SCAN_RESULTS) {
                const auto& devices = get_scan_results();
                int current = get_current_device_index();
                if (current >= 0 && current < (int)devices.size()) {
                    int total_ports = devices[current].ports.size();
                    int max_scroll = total_ports > 4 ? total_ports - 4 : 0;
                    if (g_port_scroll < max_scroll) g_port_scroll++;
                }
            } else if (g_state == STATE_FILE_MANAGER) {
                int idx = g_file_manager.get_selected_index() + 1;
                int max_idx = g_file_manager.get_entries().size() - 1;
                if (idx > max_idx) idx = max_idx;
                g_file_manager.set_selected_index(idx);
            } else if (g_state == STATE_FILE_VIEWER) {
                g_text_viewer.scroll_down();
            }
            break;

        case InputKey::Left:
            if (g_state == STATE_FILE_MANAGER) {
                g_file_manager.go_up();
            } else if (g_state == STATE_FILE_VIEWER) {
                g_text_viewer.scroll_left();
            } else if (g_state == STATE_SCAN_RESULTS) {
                int current = get_current_device_index();
                if (current > 0) {
                    set_current_device_index(current - 1);
                    g_port_scroll = 0;
                }
            }
            break;

        case InputKey::Right:
            if (g_state == STATE_FILE_MANAGER) {
                const auto& entries = g_file_manager.get_entries();
                int idx = g_file_manager.get_selected_index();
                if (idx >= 0 && idx < (int)entries.size()) {
                    const auto& entry = entries[idx];
                    if (entry.is_directory) {
                        g_file_manager.enter_selected();
                    } else {
                        std::string filepath = g_file_manager.get_current_path() + "/" + entry.name;
                        if (g_text_viewer.load_file(filepath)) {
                            g_state = STATE_FILE_VIEWER;
                            std::cout << "▶ Opened file: " << entry.name << std::endl;
                        } else {
                            std::cout << "▶ Failed to open file: " << entry.name << std::endl;
                        }
                    }
                }
            } else if (g_state == STATE_FILE_VIEWER) {
                g_text_viewer.scroll_right();
            } else if (g_state == STATE_SCAN_RESULTS) {
                int current = get_current_device_index();
                if (current < (int)get_scan_results().size() - 1) {
                    set_current_device_index(current + 1);
                    g_port_scroll = 0;
                }
            }
            break;

        case InputKey::Key1:
        case InputKey::Enter:
            if (g_state == STATE_MENU) {
                std::cout << "▶ RUN: " << MENU_NAMES[selected] << std::endl;
                switch (selected) {
                    case 0: action_capture(); break;
                    case 1: action_convert(); break;
                    case 2: action_decrypt(); break;
                    case 3: action_scan(); break;
                    case 4: action_files(); break;
                }
            } 
            else if (g_state == STATE_WIFI_SELECT) {
                std::string interface = find_wifi_interface();
                if (interface.empty()) {
                    std::cout << "Wi-Fi interface not found!" << std::endl;
                    g_state = STATE_MENU;
                    break;
                }
                
                const auto& net = g_wifi_networks[g_wifi_selected];
                g_current_essid = net.essid;
                g_state = STATE_CAPTURING;
                g_capture_success = false;
                g_capture_status = "Starting capture...";
                g_capture_anim_frame = 0;
                
                std::cout << "▶ Starting capture on: " << net.essid << std::endl;
                
                std::thread capture_thread([&]() {
                    start_real_capture(interface, net.bssid, net.channel, net.essid);
                });
                capture_thread.detach();
                
                g_capture_status = "Waiting for handshake";
            } 
            else if (g_state == STATE_CAPTURE_SUCCESS) {
                g_state = STATE_MENU;
                reset_capture_state();
            }
            break;

        case InputKey::Key2:
            if (g_state == STATE_CAPTURING) {
                std::cout << "▶ Capture stopped by user" << std::endl;
                stop_real_capture();
                g_state = STATE_MENU;
                reset_capture_state();
            } 
            else if (g_state == STATE_FILE_VIEWER) {
                g_state = STATE_FILE_MANAGER;
                std::cout << "▶ Exited file viewer" << std::endl;
            }
            break;

        case InputKey::Key3:
            if (g_state == STATE_WIFI_SELECT) {
                g_state = STATE_MENU;
                std::cout << "▶ Returned to menu" << std::endl;
            } 
            else if (g_state == STATE_SCAN_RESULTS) {
                reset_scan_state();
                g_state = STATE_MENU;
            } 
            else if (g_state == STATE_CAPTURE_SUCCESS) {
                g_state = STATE_MENU;
                reset_capture_state();
            } 
            else if (g_state == STATE_FILE_MANAGER) {
                g_file_manager.go_home();
                std::cout << "▶ Go home" << std::endl;
            }
            else if (g_state == STATE_FILE_VIEWER) {
                g_state = STATE_FILE_MANAGER;
                std::cout << "▶ Exited file viewer" << std::endl;
            }
            break;

        default:
            break;
    }
}