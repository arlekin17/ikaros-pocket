#include <iostream>
#include <thread>
#include <chrono>
#include <string>

// === 1. Основная логика приложения (всегда нужна) ===
#include "app/app_state.h"
#include "app/menu.h"
#include "app/event_handler.h"
#include "web_server.h"

// === 2. Графика и дисплей ===
#ifdef USE_DEVICE_DISPLAY
    // Режим Raspberry Pi: используем только ST7735S + GPIO
    #include "ui/st7735_display.h"
    #include "core/gpio_input.h"
    #include "ui/st7735_render.h"
    #include "core/splash.h"
#else
    // Режим эмулятора: используем SDL2
    #include <SDL2/SDL.h>
    #include "ui/sdl_display.h"
    #include "core/splash.h"
#endif

// === Глобальные переменные состояния ===
int g_selected = 0;
// AppState g_state = STATE_MENU;  // Определено в app_state.cpp

// === Обработчик команд от веб-интерфейса ===
void handle_web_command(const std::string& command) {
#ifdef USE_DEVICE_DISPLAY
    // Режим Raspberry Pi: используем GPIO кнопки
    if (command == "LEFT")  handle_keydown(SDLK_LEFT, g_selected);
    else if (command == "RIGHT") handle_keydown(SDLK_RIGHT, g_selected);
    else if (command == "ENTER") handle_keydown(SDLK_RETURN, g_selected);
    else if (command == "BACK")  handle_keydown(SDLK_3, g_selected);
#else
    // WEB_MODE / Эмулятор: Управляем напрямую, так как SDL кодов нет
    const int MAX_MENU_ITEMS = 6; // Жёстко задаём количество пунктов (как в menu.cpp)
    
    if (command == "LEFT") {
        if (g_selected > 0) g_selected--;
        else g_selected = MAX_MENU_ITEMS - 1; // Зацикливание
    }
    else if (command == "RIGHT") {
        if (g_selected < MAX_MENU_ITEMS - 1) g_selected++;
        else g_selected = 0; // Зацикливание
    }
    else if (command == "ENTER") {
        std::cout << "[WEB] Action triggered for index: " << g_selected << std::endl;
        // Если нужно, здесь можно вызвать функции напрямую:
        // if (g_selected == 0) action_capture();
    }
    else if (command == "BACK") {
        g_state = STATE_MENU;
    }
#endif
}

int main(int argc, char* argv[]) {
    std::cout << "🚀 Starting Ikaros-Pocket..." << std::endl;

    // --- Инициализация дисплея ---
#ifdef USE_DEVICE_DISPLAY
    // Режим Raspberry Pi: инициализируем ST7735S дисплей
    if (!st7735_init()) {
        std::cerr << "❌ Failed to initialize ST7735S display" << std::endl;
        return 1;
    }
    show_splash_screen_st7735();
#else
    // Режим эмулятора: инициализируем SDL2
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

#ifdef USE_DEVICE_DISPLAY
    // Инициализация GPIO кнопок
    gpio_input_init();
#endif

#ifndef WEB_MODE
    SDL_Event event;
#endif

    // --- Главный цикл ---
    while (running) {
        
#ifdef USE_DEVICE_DISPLAY
        // 1. Обработка GPIO кнопок (Raspberry Pi режим)
        uint8_t key_mask = gpio_read_keys();
        if (key_mask != 0) {
            // Определяем нажатую кнопку и преобразуем в SDL код
            int action = gpio_key_to_action(key_mask);
            if (action != KEY_NONE) {
                handle_keydown(action, g_selected);
            }
            // Небольшая задержка для антидребезга
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        
        // 2. Отрисовка кадра на ST7735S
        render_frame_st7735(g_selected);
#elif !defined(WEB_MODE)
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
        SDL_RenderPresent(g_renderer);
#else
        // 1. В веб-режиме просто спим, чтобы не грузить CPU на 100%
        // Веб-сервер работает в отдельном потоке и обрабатывает запросы
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
#endif
    }

    // --- Очистка при выходе ---
    web_server.stop();
    
#ifdef USE_DEVICE_DISPLAY
    gpio_input_cleanup();
    st7735_cleanup();
#elif !defined(WEB_MODE)
    cleanup_display();
#endif

    std::cout << "👋 Ikaros-Pocket shut down cleanly." << std::endl;
    return 0;
}