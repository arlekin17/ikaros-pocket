#ifndef ST7735_RENDER_H
#define ST7735_RENDER_H

#include "app/app_state.h"
#include "st7735_display.h"
#include <vector>
#include "core/wifi.h"

// Рендеринг меню на ST7735S дисплее
void render_frame_st7735(int selected);

// Отрисовка специфических экранов
void draw_decrypt_menu_st7735(int selected);
void draw_networks_menu_st7735(const std::vector<WiFiNetwork>& networks, int selected, int scroll_offset);

#endif // ST7735_RENDER_H
