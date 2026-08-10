#ifndef UI_ST7735_H
#define UI_ST7735_H

#include <cstdint>
#include <string>

namespace lcd {

constexpr int WIDTH = 128;
constexpr int HEIGHT = 128;

bool init();
void cleanup();

void clear(uint16_t color);
void flush();

void draw_pixel(int x, int y, uint16_t color);
void fill_rect(int x, int y, int w, int h, uint16_t color);

void draw_text(
    int x,
    int y,
    const std::string& text,
    uint16_t fg,
    uint16_t bg
);

int text_width(const std::string& text);

} // namespace lcd

#endif // UI_ST7735_H