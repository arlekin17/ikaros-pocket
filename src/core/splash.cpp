#include "splash.h"
#include "ui/sdl_display.h"
#include <thread>
#include <chrono>

void show_splash_screen() {
    // Очищаем экран
    draw_fill(0x0000);
    
    SDL_Texture* tex = nullptr;
    int w, h;
    
    if (load_texture_from_png("splash.png", &tex, &w, &h)) {
        render_texture(tex, 0, 0, 128, 128);
        SDL_DestroyTexture(tex);
    } else {
        SDL_Color white = {255, 255, 255, 255};
        draw_text(30, 50, "IKAROS", white, 1);
    }
    
    SDL_RenderPresent(g_renderer);
    std::this_thread::sleep_for(std::chrono::seconds(3));
}