#include <iostream>
#include <thread>
#include <chrono>
#include <string>

// === 1. Основная логика приложения (всегда нужна) ===
#include "app/app_state.h"
#include "app/menu.h"
#include "app/event_handler.h"
#include "web_server.h"

// === 2. Графика, дисплей и GPIO (нужны ТОЛЬКО для локальной/device сборки) ===
#ifndef WEB_MODE
    #include <SDL2/SDL.h>
    #include "ui/sdl_display.h"
    #include "core/splash.h"
    #include "core/gpio_input.h" // === НОВОЕ: Подключаем управление кнопками ===
#endif

// === Глобальные переменные состояния ===
int g_selected = 0;
// Примечание: g_state лучше оставить в app_state.cpp, чтобы избежать multiple definition, 
// но если у тебя так работает, оставляем. Если будет ошибка линковки, убери отсюда AppState g_state.

// === Обработчик команд от веб-интерфейса ===
void handle_web_command(const std::string& command) {
#ifndef WEB_MODE
    // Если есть SDL, притворяемся нажатием клавиш (это вызовет handle_keydown из event_handler.cpp)
    if (command == "LEFT")  handle_keydown(SDLK_LEFT, g_selected);
    else if (command == "RIGHT") handle_keydown(SDLK_RIGHT, g_selected);
    else if (command == "UP") handle_keydown(SDLK_UP, g_selected);
    else if (command == "DOWN") handle_keydown(SDLK_DOWN, g_selected);
    else if (command == "ENTER") handle_keydown(SDLK_RETURN, g_selected);
    else if (command == "BACK")  handle_keydown(SDLK_3, g_selected);
#else
    // WEB_MODE: Управляем напрямую, так как SDL кодов нет
    const int MAX_MENU_ITEMS = 6; // Жёстко задаём количество пунктов (как в menu.cpp)
    
    if (command == "LEFT" || command == "UP") {
        if (g_selected > 0) g_selected--;
        else g_selected = MAX_MENU_ITEMS - 1; // Зацикливание
    }
    else if (command == "RIGHT" || command == "DOWN") {
        if (g_selected < MAX_MENU_ITEMS - 1) g_selected++;
        else g_selected = 0; // Зацикливание
    }
    else if (command == "ENTER") {
        std::cout << "[WEB] Action triggered for index: " << g_selected << std::endl;
    }
    else if (command == "BACK") {
        g_state = STATE_MENU;
    }
#endif
}

int main(int argc, char* argv[]) {
    std::cout << "🚀 Starting Ikaros-Pocket..." << std::endl;

    // --- Инициализация дисплея и GPIO (только для локальной/device версии) ---
#ifndef WEB_MODE
    if (!init_display()) {
        std::cerr << "❌ Failed to initialize display" << std::endl;
        return 1;
    }
    
    // === НОВОЕ: Инициализация физических кнопок ===
    init_gpio_input();
    
    show_splash_screen();
#endif

    // --- Запуск веб-сервера (работает ВСЕГДА) ---
    WebServer web_server(8080);
    if (!web_server.start()) {
        std::cerr << "⚠️ Failed to start web server on port 8080" << std::endl;
    } else {
        std::cout << "✅ Web interface ready at: http://<raspberry-pi-ip>:8080" << std::endl;
    }

    set_state(STATE_MENU);
    bool running = true;

#ifndef WEB_MODE
    SDL_Event event;
#endif

    // --- Главный цикл ---
    while (running) {
        
#ifndef WEB_MODE
        // 1. Обработка локальных событий (клавиатура/окно для эмулятора)
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            }
            else if (event.type == SDL_KEYDOWN) {
                handle_keydown(event.key.keysym.sym, g_selected);
            }
        }
        
        // === НОВОЕ: Обработка физических кнопок (для Raspberry Pi) ===
        // poll_gpio_buttons() вернёт SDLK_UP, SDLK_RETURN и т.д., или SDLK_UNKNOWN
        SDL_Keycode gpio_key = poll_gpio_buttons();
        if (gpio_key != SDLK_UNKNOWN) {
            handle_keydown(gpio_key, g_selected); // Передаём в тот же обработчик, что и клавиатуру!
        }
        
        // 2. Отрисовка кадра
        render_frame(g_selected);
        
        // Небольшая задержка, чтобы не грузить CPU на 100% при опросе sysfs
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
#else
        // 1. В веб-режиме просто спим, чтобы не грузить CPU на 100%
        // Веб-сервер работает в отдельном потоке и обрабатывает запросы
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
#endif
    }

    // --- Очистка при выходе ---
    web_server.stop();
    
#ifndef WEB_MODE
    // === НОВОЕ: Очистка GPIO перед выходом ===
    cleanup_gpio_input();
    cleanup_display();
#endif

    std::cout << "👋 Ikaros-Pocket shut down cleanly." << std::endl;
    return 0;
}