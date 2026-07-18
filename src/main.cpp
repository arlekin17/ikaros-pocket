#include <SDL2/SDL.h>
#include <iostream>
#include <thread>
#include <chrono>
#include "ui/sdl_display.h"
#include "app/app_state.h"
#include "app/menu.h"
#include "app/event_handler.h"
#include "core/splash.h"

int main(int argc, char* argv[]) {
    if (!init_display()) {
        std::cerr << "Failed to initialize display" << std::endl;
        return 1;
    }
    
    show_splash_screen();
    
    
    // ==========================================
    //   МЕНЮ
    // ==========================================
    set_state(STATE_MENU);
    
    bool running = true;
    SDL_Event event;
    int selected = 0;
    
    while (running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                running = false;
            }
            else if (event.type == SDL_KEYDOWN) {
                handle_keydown(event.key.keysym.sym, selected);
            }
        }
        
        render_frame(selected);
        SDL_Delay(16);
    }
    
    cleanup_display();
    return 0;
}