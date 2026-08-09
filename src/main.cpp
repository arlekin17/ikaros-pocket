#include <iostream>
#include <thread>
#include <chrono>
#include <string>

#include "app/app_state.h"
#include "app/menu.h"
#include "app/event_handler.h"
#include "ui/spi_display.h"
#include "core/gpio_input.h"
#include "core/splash.h"
#include "web_server.h"

// Глобальная переменная для меню (используется в event_handler)
int g_selected = 0;

// Обработчик веб-команд (использует handle_keydown с InputKey)
void handle_web_command(const std::string& command) {
    InputKey key = InputKey::None;
    if (command == "UP")    key = InputKey::Up;
    else if (command == "DOWN")  key = InputKey::Down;
    else if (command == "LEFT")  key = InputKey::Left;
    else if (command == "RIGHT") key = InputKey::Right;
    else if (command == "ENTER") key = InputKey::Enter;
    else if (command == "KEY1")  key = InputKey::Key1;
    else if (command == "KEY2")  key = InputKey::Key2;
    else if (command == "BACK")  key = InputKey::Key3;
    else {
        std::cout << "[WEB] Unknown command: " << command << std::endl;
        return;
    }
    handle_keydown(key, g_selected);
}

int main(int argc, char* argv[]) {
    std::cout << "🚀 Starting Ikaros-Pocket..." << std::endl;

    // Инициализация дисплея через SPI
    if (!init_display()) {
        std::cerr << "❌ Failed to initialize SPI display" << std::endl;
        return 1;
    }

    // Инициализация GPIO кнопок
    if (!init_gpio_input()) {
        std::cerr << "⚠️ GPIO input initialization failed, continuing without buttons" << std::endl;
    }

    show_splash_screen();

    // Запуск веб-сервера
    WebServer web_server(8080);
    if (!web_server.start()) {
        std::cerr << "⚠️ Failed to start web server on port 8080" << std::endl;
    } else {
        std::cout << "✅ Web interface ready at: http://<raspberry-pi-ip>:8080" << std::endl;
    }

    set_state(STATE_MENU);
    bool running = true;

    // Главный цикл
    while (running) {
        // 1. Обработка физических кнопок (GPIO)
        InputKey key = poll_gpio_buttons();
        if (key != InputKey::None) {
            handle_keydown(key, g_selected);
        }

        // 2. Отрисовка кадра (через SPI)
        render_frame(g_selected);

        // Небольшая задержка для снижения нагрузки на CPU
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }

    web_server.stop();
    cleanup_gpio_input();
    cleanup_display();

    std::cout << "👋 Ikaros-Pocket shut down cleanly." << std::endl;
    return 0;
}