// src/main.cpp

#include <iostream>
#include <thread>
#include <chrono>
#include <string>
#include <csignal>

#include "app/app_state.h"
#include "app/event_handler.h"
#include "core/input.h"
#include "core/gpio_input.h"
#include "ui/display.h"

// Если web_server.h есть, подключим его опционально.
// Если веб тебе не нужен, это ничего не сломает.
#if __has_include("web_server.h")
#include "web_server.h"
#define HAS_WEB_SERVER 1
#endif

using namespace std::chrono_literals;

// ============================================================
//   ГЛОБАЛЬНОЕ СОСТОЯНИЕ UI
// ============================================================

int g_selected = 0;

static volatile std::sig_atomic_t g_running = 1;

extern "C" void handle_signal(int) {
    g_running = 0;
}

// ============================================================
//   WEB-КОМАНДЫ
// ============================================================
//
// Эта функция нужна, если web_server.cpp умеет вызывать команды.
// Если веб-сервера нет, функция просто останется неиспользуемой.
//
// ============================================================

void handle_web_command(const std::string& command) {
    if (command == "UP") {
        handle_keydown(InputKey::Up, g_selected);
    } else if (command == "DOWN") {
        handle_keydown(InputKey::Down, g_selected);
    } else if (command == "LEFT") {
        handle_keydown(InputKey::Left, g_selected);
    } else if (command == "RIGHT") {
        handle_keydown(InputKey::Right, g_selected);
    } else if (command == "ENTER") {
        handle_keydown(InputKey::Enter, g_selected);
    } else if (command == "KEY1") {
        handle_keydown(InputKey::Key1, g_selected);
    } else if (command == "KEY2") {
        handle_keydown(InputKey::Key2, g_selected);
    } else if (command == "BACK" || command == "KEY3") {
        handle_keydown(InputKey::Key3, g_selected);
    } else if (command == "MENU") {
        set_state(STATE_MENU);
    } else {
        std::cout << "[WEB] Unknown command: " << command << std::endl;
    }
}

// ============================================================
//   MAIN
// ============================================================

int main() {
    std::signal(SIGINT, handle_signal);
    std::signal(SIGTERM, handle_signal);

    std::cout << "Starting Ikaros-Pocket (board mode)..." << std::endl;

    // ------------------------------------------------------------
    //   Инициализация дисплея Waveshare 1.44"
    // ------------------------------------------------------------
    if (!init_display()) {
        std::cerr << "Failed to initialize display" << std::endl;
        return 1;
    }

    // ------------------------------------------------------------
    //   Инициализация GPIO-кнопок
    // ------------------------------------------------------------
    if (!init_gpio_input()) {
        std::cerr << "[GPIO] Input initialization failed, continuing without buttons"
                  << std::endl;
    }

    // ------------------------------------------------------------
    //   Веб-сервер (опционально)
    // ------------------------------------------------------------
#ifdef HAS_WEB_SERVER
    WebServer web_server(8080);

    if (!web_server.start()) {
        std::cerr << "Failed to start web server on port 8080" << std::endl;
    } else {
        std::cout << "Web interface ready at: http://<device-ip>:8080" << std::endl;
    }
#endif

    set_state(STATE_MENU);

    // ------------------------------------------------------------
    //   Главный цикл платы
    // ------------------------------------------------------------
    while (g_running) {
        InputKey key = poll_gpio_buttons();

        if (key != InputKey::None) {
            handle_keydown(key, g_selected);
        }

        render_frame(g_selected);

        std::this_thread::sleep_for(10ms);
    }

    // ------------------------------------------------------------
    //   Очистка
    // ------------------------------------------------------------
#ifdef HAS_WEB_SERVER
    web_server.stop();
#endif

    cleanup_gpio_input();
    cleanup_display();

    std::cout << "Ikaros-Pocket shut down cleanly." << std::endl;

    return 0;
}