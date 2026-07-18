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
#include "ui/sdl_display.h"

// ============================================================
//   ПРОКРУТКА ПОРТОВ В NMAP (ГЛОБАЛЬНАЯ)
// ============================================================
extern int g_port_scroll;   // объявлена в sdl_display.cpp

// Массив названий меню (объявлен в sdl_display.cpp)
extern const std::string MENU_NAMES[];

// Антидребезг
static Uint32 g_last_keypress_time = 0;

void handle_keydown(SDL_Keycode key, int& selected) {
    // Антидребезг — защита от двойного срабатывания
    Uint32 now = SDL_GetTicks();
    if (now - g_last_keypress_time < 150) return;
    g_last_keypress_time = now;

    switch (key) {
        // ==========================================
        //   НАВИГАЦИЯ ВВЕРХ
        // ==========================================
        case SDLK_UP:
            if (g_state == STATE_MENU) {
                if (selected > 0) selected--;
            } else if (g_state == STATE_WIFI_SELECT) {
                if (g_wifi_selected > 0) {
                    g_wifi_selected--;
                    if (g_wifi_selected < g_wifi_scroll) {
                        g_wifi_scroll = g_wifi_selected;
                    }
                }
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

        // ==========================================
        //   НАВИГАЦИЯ ВНИЗ
        // ==========================================
        case SDLK_DOWN:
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

        // ==========================================
        //   НАВИГАЦИЯ ВЛЕВО
        // ==========================================
        case SDLK_LEFT:
            if (g_state == STATE_FILE_MANAGER) {
                g_file_manager.go_up();   // ← на уровень выше
            } else if (g_state == STATE_FILE_VIEWER) {
                g_state = STATE_FILE_MANAGER;   // ← выход из просмотра
            } else if (g_state == STATE_SCAN_RESULTS) {
                int current = get_current_device_index();
                if (current > 0) {
                    set_current_device_index(current - 1);
                    g_port_scroll = 0;
                }
            }
            break;

        // ==========================================
        //   НАВИГАЦИЯ ВПРАВО
        // ==========================================
        case SDLK_RIGHT:
            if (g_state == STATE_FILE_MANAGER) {
                // Попытка войти в папку или открыть файл
                const auto& entries = g_file_manager.get_entries();
                int idx = g_file_manager.get_selected_index();
                if (idx >= 0 && idx < (int)entries.size()) {
                    const auto& entry = entries[idx];
                    if (entry.is_directory) {
                        g_file_manager.enter_selected();
                    } else {
                        // Открываем файл как текст
                        std::string filepath = g_file_manager.get_current_path() + "/" + entry.name;
                        if (g_text_viewer.load_file(filepath)) {
                            g_state = STATE_FILE_VIEWER;
                            std::cout << "▶ Opened file: " << entry.name << std::endl;
                        } else {
                            std::cout << "▶ Failed to open file: " << entry.name << std::endl;
                        }
                    }
                }
            } else if (g_state == STATE_SCAN_RESULTS) {
                int current = get_current_device_index();
                if (current < (int)get_scan_results().size() - 1) {
                    set_current_device_index(current + 1);
                    g_port_scroll = 0;
                }
            }
            break;

        // ==========================================
        //   ВЫБОР / ЗАПУСК (КНОПКА 1, ENTER, SPACE)
        // ==========================================
        case SDLK_1:
        case SDLK_RETURN:
        case SDLK_SPACE:
            if (g_state == STATE_MENU) {
                std::cout << "▶ RUN: " << MENU_NAMES[selected] << std::endl;
                switch (selected) {
                    case 0: action_capture(); break;
                    case 1: action_convert(); break;
                    case 2: action_decrypt(); break;
                    case 3: action_scan(); break;
                    case 4: action_schedule(); break;
                    case 5: action_files(); break;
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
                
                std::thread capture_thread([interface, net]() {
                    start_real_capture(interface, net.bssid, net.channel, net.essid);
                });
                capture_thread.detach();
                
                g_capture_status = "Waiting for handshake";
            } 
            else if (g_state == STATE_CAPTURE_SUCCESS) {
                g_state = STATE_MENU;
                reset_capture_state();
            } 
            else if (g_state == STATE_FILE_MANAGER) {
                // Отправка выбранного файла по SCP
                g_file_manager.send_selected_file("user", "192.168.1.100", 22, "/remote/path");
            }
            break;

        // ==========================================
        //   КНОПКА 2 — ОТМЕНА / ВЫХОД
        // ==========================================
        case SDLK_2:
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

        // ==========================================
        //   КНОПКА 3 — НАЗАД / ДОМОЙ
        // ==========================================
        case SDLK_3:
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

        case SDLK_ESCAPE:
            // Выход из программы (можно добавить позже)
            break;

        default:
            break;
    }
}