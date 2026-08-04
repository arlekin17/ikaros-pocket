#include <iostream>
#include <thread>
#include <chrono>
#include <string>

// === 1. Основная логика приложения (всегда нужна) ===
#include "app/app_state.h"
#include "app/menu.h"
#include "app/event_handler.h"
#include "web_server.h"

// === 2. Графика и дисплей (нужны ТОЛЬКО для локальной сборки) ===
#ifndef WEB_MODE
    #include <SDL2/SDL.h>
    #include "ui/sdl_display.h"
    #include "core/splash.h"
#endif

// === Глобальные переменные состояния ===
int g_selected = 0;
AppState g_state = STATE_MENU;

// === Обработчик команд от веб-интерфейса ===
void handle_web_command(const std::string& command) {
#ifndef WEB_MODE
    // Если есть SDL, притворяемся нажатием клавиш
    if (command == "LEFT")  handle_keydown(SDLK_LEFT, g_selected);
    else if (command == "RIGHT") handle_keydown(SDLK_RIGHT, g_selected);
    else if (command == "ENTER") handle_keydown(SDLK_RETURN, g_selected);
    else if (command == "BACK")  handle_keydown(SDLK_3, g_selected);
#else
    // Если WEB_MODE, управляем состоянием напрямую (без SDL кодов)
    if (command == "LEFT" && g_selected > 0) {
        g_selected--;
    }
    else if (command == "RIGHT" && g_selected < MENU_ITEMS - 1) {
        g_selected++;
    }
    else if (command == "ENTER") {
        // Здесь можно вызвать action_capture() и т.д. напрямую, 
        // или оставить как есть, если event_handler поддерживает это.
        std::cout << "[WEB] Action triggered for index: " << g_selected << std::endl;
    }
    else if (command == "BACK") {
        g_state = STATE_MENU;
    }
#endif
}

int main(int argc, char* argv[]) {
    std::cout << "🚀 Starting Ikaros-Pocket..." << std::endl;

    // --- Инициализация дисплея (только для локальной версии) ---
#ifndef WEB_MODE
    if (!init_display()) {
        std::cerr << "❌ Failed to initialize display" << std::endl;
        return 1;
    }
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
        // 1. Обработка локальных событий (клавиатура/окно)
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            }
            else if (event.type == SDL_KEYDOWN) {
                handle_keydown(event.key.keysym.sym, g_selected);
            }
        }
        
        // 2. Отрисовка кадра
        render_frame(g_selected);
        update_display();
#else
        // 1. В веб-режиме просто спим, чтобы не грузить CPU на 100%
        // Веб-сервер работает в отдельном потоке и обрабатывает запросы
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
#endif
    }

    // --- Очистка при выходе ---
    web_server.stop();
    
#ifndef WEB_MODE
    cleanup_display();
#endif

    std::cout << "👋 Ikaros-Pocket shut down cleanly." << std::endl;
    return 0;
}