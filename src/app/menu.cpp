#include <iostream>
#include <thread>
#include <chrono>
#include <string>

#include "app/app_state.h"
#include "app/menu.h"
#include "app/event_handler.h"
#include "web_server.h"

// ============================================================
//   ДИСПЛЕЙ И ВВОД
// ============================================================
//
// Возможные режимы сборки:
//
// 1. PC / SDL emulator:
//      без специальных define
//
// 2. Raspberry Pi + framebuffer:
//      -DUSE_FB_DISPLAY
//
// 3. Только web-интерфейс, без локального дисплея:
//      -DWEB_MODE
//
// ============================================================

#if !defined(WEB_MODE)

#if defined(USE_FB_DISPLAY)
#include "ui/display.h"
#include "core/gpio_input.h"
#else
#include <SDL2/SDL.h>
#include "ui/display.h"
#endif

#endif // WEB_MODE

// ============================================================
//   ГЛОБАЛЬНОЕ СОСТОЯНИЕ UI
// ============================================================

int g_selected = 0;

// ============================================================
//   SDL -> InputKey
// ============================================================

#if !defined(WEB_MODE) && !defined(USE_FB_DISPLAY)

static InputKey sdl_key_to_input(SDL_Keycode key) {
    switch (key) {
        case SDLK_UP:
            return InputKey::Up;

        case SDLK_DOWN:
            return InputKey::Down;

        case SDLK_LEFT:
            return InputKey::Left;

        case SDLK_RIGHT:
            return InputKey::Right;

        case SDLK_RETURN:
        case SDLK_SPACE:
        case SDLK_KP_ENTER:
            return InputKey::Enter;

        case SDLK_1:
            return InputKey::Key1;

        case SDLK_2:
            return InputKey::Key2;

        case SDLK_3:
            return InputKey::Key3;

        default:
            return InputKey::None;
    }
}

#endif // SDL mode

// ============================================================
//   WEB-КОМАНДЫ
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

int main(int argc, char* argv[]) {
    std::cout << "Starting Ikaros-Pocket..." << std::endl;

#if !defined(WEB_MODE)

    if (!init_display()) {
        std::cerr << "Failed to initialize display" << std::endl;
        return 1;
    }

#if defined(USE_FB_DISPLAY)
    if (!init_gpio_input()) {
        std::cerr << "[GPIO] Input initialization failed, continuing without GPIO buttons"
                  << std::endl;
    }
#endif

#endif // WEB_MODE

    WebServer web_server(8080);

    if (!web_server.start()) {
        std::cerr << "Failed to start web server on port 8080" << std::endl;
    } else {
        std::cout << "Web interface ready at: http://<device-ip>:8080" << std::endl;
    }

    set_state(STATE_MENU);

    bool running = true;

    while (running) {

#if defined(WEB_MODE)

        // Web-only mode.
        // Web server работает в отдельном потоке.
        std::this_thread::sleep_for(std::chrono::milliseconds(100));

#elif defined(USE_FB_DISPLAY)

        // Raspberry Pi framebuffer mode.
        // Управление идёт через GPIO-кнопки.

        InputKey key = poll_gpio_buttons();

        if (key != InputKey::None) {
            handle_keydown(key, g_selected);
        }

        render_frame(g_selected);

        std::this_thread::sleep_for(std::chrono::milliseconds(10));

#else

        // PC / SDL mode.

        SDL_Event event;

        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            } else if (event.type == SDL_KEYDOWN) {
                InputKey key = sdl_key_to_input(event.key.keysym.sym);

                if (key != InputKey::None) {
                    handle_keydown(key, g_selected);
                }
            }
        }

        render_frame(g_selected);

        std::this_thread::sleep_for(std::chrono::milliseconds(10));

#endif

    }

    web_server.stop();

#if !defined(WEB_MODE)

#if defined(USE_FB_DISPLAY)
    cleanup_gpio_input();
#endif

    cleanup_display();

#endif // WEB_MODE

    std::cout << "Ikaros-Pocket shut down cleanly." << std::endl;

    return 0;
}