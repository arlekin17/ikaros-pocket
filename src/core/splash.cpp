#include "splash.h"
#ifdef USE_DEVICE_DISPLAY
    #include "ui/st7735_display.h"
#else
    #include "ui/sdl_display.h"
#endif
#include <thread>
#include <chrono>

void show_splash_screen() {
#ifndef USE_DEVICE_DISPLAY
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
#endif
}

#ifdef USE_DEVICE_DISPLAY
void show_splash_screen_st7735() {
    // Очищаем экран в черный
    st7735_clear(COLOR_BLACK);
    
    // Рисуем текст "IKAROS" по центру
    // Простая имитация сплэш-экрана с помощью графических примитивов
    // Белый прямоугольник по центру
    st7735_fill_rect(24, 40, 80, 48, COLOR_WHITE);
    st7735_fill_rect(28, 44, 72, 40, COLOR_BLACK);
    
    // Зеленый текст (имитация)
    st7735_fill_rect(32, 50, 64, 8, COLOR_GREEN);   // Верхняя полоса
    st7735_fill_rect(40, 62, 48, 6, COLOR_GREEN);   // Средняя полоса
    st7735_fill_rect(44, 74, 40, 6, COLOR_GREEN);   // Нижняя полоса
    
    st7735_update_display();
    std::this_thread::sleep_for(std::chrono::seconds(2));
}
#endif