// src/app/event_handler.cpp

#include "event_handler.h"
#include "app_state.h"
#include "core/capture.h"
#include "core/network.h"
#include "core/wifi.h"
#include "menu.h"
#include "core/file_manager.h"
#include "core/text_viewer.h"
#include "core/wifi_connect.h"

#include <iostream>
#include <thread>
#include <chrono>

extern int g_port_scroll;
extern const std::string MENU_NAMES[];

static std::chrono::steady_clock::time_point g_last_keypress_time; //переменная для определния когда была нажата последня кнопка

// ============================================================
//   OPEN / CLOSE / MENU helpers
// ============================================================

static void open_selected_file() {//функция открытия выбранного файла
    const auto& entries = g_file_manager.get_entries(); //константа что кладёт сылку на блок памяти из функции g_file_manager.get_entries();
    int idx = g_file_manager.get_selected_index(); // числовая переменная что хранит в себе индекс выбранного файла
    if (idx < 0 || idx >= (int)entries.size()) return; // если индекс меньше 0 или индекс меньше enteries возвращаем пустоту

    const auto& entry = entries[idx];//константа что кладёт сылку на блок памяти из массива enteries с позицией индекса файла
    if (entry.is_directory) { // Если это папка, то мы заходим внутрь неё 
        g_file_manager.enter_selected(); // выбираем данный файл
    } else { //выбранный элемент файл
        std::string filepath = g_file_manager.get_current_path() + "/" + entry.name; // собираем путь с путь+/+название файла
        if (g_text_viewer.load_file(filepath)) {//загружаем файл в текстовый просмотр
            g_state = STATE_FILE_VIEWER;//выводим
        }
    }
}

static void open_action(int& selected) {//функция что выбирает опр функцию
    switch (g_state) {// switch что читает g_state
    case STATE_MENU: // case для выбора в меню
        std::cout << "▶ RUN: " << MENU_NAMES[selected] << std::endl; //выводим в консоль что выбрали
        switch (selected) {//Вызываем функцию выбранного в меню
            case 0: action_capture(); break;
            case 1: action_convert(); break;
            case 2: action_decrypt(); break;
            case 3: action_scan();    break;
            case 4: action_files();   break;
            case 5: action_wifi();    break;
        }
        break;

    case STATE_WIFI_SELECT: {//case для выбора wifi сети 
        if (g_wifi_networks.empty()) break; //если g_wifi_networks пуст то брейкаем 
        if (g_wifi_selected < 0 || g_wifi_selected >= (int)g_wifi_networks.size()) break; //если индекс выбранной сети меньше 0 или колво элементов меньше чем номер выбраной сети, брейкаем
        std::string interface = find_wifi_interface(); // запоминаем вайфай интерфейс
        if (interface.empty()) {//если он пуст возвращаем в меню
            g_state = STATE_MENU;
            break;
        }

        const auto& net = g_wifi_networks[g_wifi_selected]; //сыллаемся на g_wifi_networks с индексом выбранной сети
        g_current_essid = net.essid; //принимаем essid
        g_state = STATE_CAPTURING; //принимаем состояние ...
        g_capture_success = false; //принимаем состояние захвата
        g_capture_status = "Starting capture...";
        g_capture_anim_frame = 0;

        std::string iface_copy   = interface;
        std::string bssid_copy   = net.bssid;
        std::string channel_copy = net.channel;
        std::string essid_copy   = net.essid;

        std::thread([iface_copy, bssid_copy, channel_copy, essid_copy]() {
            start_real_capture(iface_copy, bssid_copy, channel_copy, essid_copy);
        }).detach();

        g_capture_status = "Waiting for handshake";
        break;
    }

    case STATE_CAPTURE_SUCCESS:
        g_state = STATE_MENU;
        reset_capture_state();
        break;

    case STATE_FILE_MANAGER:
        open_selected_file();
        break;

    default: break;
    }
}

static void close_action() {//завершение действий, просто каждй раз возвращаемся в меню
    switch (g_state) {
    case STATE_WIFI_SELECT:     g_state = STATE_MENU; break;
    case STATE_CAPTURING:       stop_real_capture(); g_state = STATE_MENU; reset_capture_state(); break;
    case STATE_CAPTURE_SUCCESS: g_state = STATE_MENU; reset_capture_state(); break;
    case STATE_SCAN_RESULTS:    reset_scan_state(); g_state = STATE_MENU; break;
    case STATE_FILE_MANAGER:    g_file_manager.go_up(); break;
    case STATE_FILE_VIEWER:     g_state = STATE_FILE_MANAGER; break;
    default: break;
    }
}

static void go_menu_action() {//возвращаем в исходное состояние при переходе в меню
    switch (g_state) {
    case STATE_CAPTURING:       stop_real_capture(); reset_capture_state(); g_state = STATE_MENU; break;
    case STATE_CAPTURE_SUCCESS: reset_capture_state(); g_state = STATE_MENU; break;
    case STATE_SCAN_RESULTS:    reset_scan_state(); g_state = STATE_MENU; break;
    default: g_state = STATE_MENU; break;
    }
}

// ============================================================
//   WI-FI CONNECT (список сетей)
// ============================================================

static void handle_wifi_connect_key(InputKey key) {
    if (key == InputKey::Up) {//если пользователь нажал в верх
        if (g_wifi_ap_selected > 0) {//если индекс сети на которой мы находимся больше 0
            g_wifi_ap_selected--;//поднимаемся
            if (g_wifi_ap_selected < g_wifi_ap_scroll) g_wifi_ap_scroll = g_wifi_ap_selected;//Если выбранная строка ушла выше верхнего края экрана, то мы сдвигаем экран (скроллим) вверх, чтобы выбранная строка снова стала самой верхней видимой
        }
    }
    else if (key == InputKey::Down) {//если нажали вниз, то всё тоже самое но в низ
        if (g_wifi_ap_selected < (int)g_wifi_aps.size() - 1) {
            g_wifi_ap_selected++;
            if (g_wifi_ap_selected >= g_wifi_ap_scroll + 9) g_wifi_ap_scroll = g_wifi_ap_selected - 8;
        }
    }
    else if (key == InputKey::Key1 || key == InputKey::Enter) {//если нажата единица
        if (g_wifi_aps.empty()) return;
        const auto& ap = g_wifi_aps[g_wifi_ap_selected];//сыллаемся на выбранную вайфай сеть
        g_wifi_target_ssid = ap.ssid;//вписываемся в таргет название сети

        bool open = ap.security.empty() || ap.security == "--"; //если нет шифрования или равняется -- то заполняем тру

        if (open || wifi_is_known(ap.ssid)) {// если нет шифрования или вайфай сеть знает ssid
            std::string ssid = ap.ssid;// записываем переменную
            g_wifi_status = "Connecting...";//подключаемся
            std::thread([ssid]() {// Создаем фоновый параллельный поток
                bool ok = wifi_connect_open_or_known(ssid); //пытаемся подключиться
                g_wifi_status = ok ? "Connected!" : "Failed"; //если смогли подключиться то пишет коннект, иначе ошибку
                g_wifi_known = wifi_known_ssids();
                g_wifi_current = wifi_current_ssid();
            }).detach(); //убивваме процесс
        } else {
            g_wifi_password = "";
            g_kb_row = 0;
            g_kb_col = 0;
            g_kb_shift = 0;
	    set_state(STATE_WIFI_KEYBOARD);
        }
    }
    else if (key == InputKey::Key3) {
        set_state(STATE_MENU);
    }
}

// ============================================================
//   WI-FI KEYBOARD (ввод пароля)
// ============================================================

static void handle_wifi_keyboard_key(InputKey key) {//ввод пароля вайфай
    const auto& layout = get_kb_layout();//получаем клавиатуру(массив символов)
    int rows = layout.size();//смотрим размер полученной клавиатры
//далее просто перемещение по клавиатуре
    if (key == InputKey::Up) {
        if (g_kb_row > 0) g_kb_row--;
    }
    else if (key == InputKey::Down) {
        if (g_kb_row < rows - 1) g_kb_row++;
    }
    else if (key == InputKey::Left) {
        int cols = layout[g_kb_row].size();
        if (g_kb_col > 0) g_kb_col--;
        else g_kb_col = cols - 1; // циклический переход
    }
    else if (key == InputKey::Right) {
        int cols = layout[g_kb_row].size();
        if (g_kb_col < cols - 1) g_kb_col++;
        else g_kb_col = 0; // циклический переход
    }
    else if (key == InputKey::Key1 || key == InputKey::Enter) {//выбираем букву, или продолжаем при нажатии на кнопку ок
        std::string key_val = layout[g_kb_row][g_kb_col];

        if (key_val == "OK") {
            if (g_wifi_password.empty()) return;
            
            std::string ssid = g_wifi_target_ssid;
            std::string pass = g_wifi_password;
            g_wifi_status = "Connecting...";
            set_state(STATE_WIFI_CONNECT);
            
            std::thread([ssid, pass]() {//проверка на успешное подключение
                bool ok = wifi_connect_with_password(ssid, pass);
                g_wifi_status = ok ? "Connected!" : "Failed";
                g_wifi_known = wifi_known_ssids();
                g_wifi_current = wifi_current_ssid();
            }).detach();
        }
        else if (key_val == "⌫") {//спец символ для удаление, и соответственно само удаление
            if (!g_wifi_password.empty()) g_wifi_password.pop_back();
        }
        else if (key_val == "⇧") {//для шифта
            g_kb_shift = (g_kb_shift == 0) ? 1 : 0; // Переключение регистра
        }
        else {
            // Обычный символ
            g_wifi_password += key_val;
        }
    }
    else if (key == InputKey::Key3) {
        set_state(STATE_WIFI_CONNECT);
    }
}
// ============================================================
//   ГЛАВНЫЙ ОБРАБОТЧИК
// ============================================================

void handle_keydown(InputKey key, int& selected) {
    auto now = std::chrono::steady_clock::now();//засчита от спама
    if (std::chrono::duration_cast<std::chrono::milliseconds>(//если разница между нажатиями больше 150мс, выполняем нажатие, иначе игнорируем
            now - g_last_keypress_time).count() < 150) return;
    g_last_keypress_time = now;

    // Перехват для новых Wi-Fi экранов
    if (g_state == STATE_WIFI_CONNECT) {
        handle_wifi_connect_key(key);
        return;
    }
    if (g_state == STATE_WIFI_KEYBOARD) {
        handle_wifi_keyboard_key(key);
        return;
    }

    // Обычные экраны
    switch (key) {
    case InputKey::Up:
        if (g_state == STATE_MENU) {
            if (selected > 0) selected--;
        } else if (g_state == STATE_WIFI_SELECT) {
            if (g_wifi_selected > 0) {
                g_wifi_selected--;
                if (g_wifi_selected < g_wifi_scroll) g_wifi_scroll = g_wifi_selected;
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

    case InputKey::Down:
        if (g_state == STATE_MENU) {
            if (selected < MENU_ITEMS - 1) selected++;
        } else if (g_state == STATE_WIFI_SELECT) {
            if (g_wifi_selected < (int)g_wifi_networks.size() - 1) {
                g_wifi_selected++;
                if (g_wifi_selected >= g_wifi_scroll + 7) g_wifi_scroll = g_wifi_selected - 6;
            }
        } else if (g_state == STATE_SCAN_RESULTS) {
            const auto& devices = get_scan_results();
            int current = get_current_device_index();
            if (current >= 0 && current < (int)devices.size()) {
                int total_ports = (int)devices[current].ports.size();
                int max_scroll = total_ports > 4 ? total_ports - 4 : 0;
                if (g_port_scroll < max_scroll) g_port_scroll++;
            }
        } else if (g_state == STATE_FILE_MANAGER) {
            int idx = g_file_manager.get_selected_index() + 1;
            int max_idx = (int)g_file_manager.get_entries().size() - 1;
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
            open_selected_file();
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
        open_action(selected);
        break;

    case InputKey::Key2:
        close_action();
        break;

    case InputKey::Key3:
        go_menu_action();
        break;

    case InputKey::None:
    default:
        break;
    }
}
