#ifndef UI_SPI_DISPLAY_H
#define UI_SPI_DISPLAY_H

#include <stdint.h>
#include <string>
#include <vector>

// Размер дисплея
#define DISPLAY_WIDTH  128
#define DISPLAY_HEIGHT 128

// Инициализация и завершение
bool init_display();
void cleanup_display();

// Базовые графические примитивы
void draw_pixel(int x, int y, uint16_t color);
void draw_fill(uint16_t color);
void fill_rect(int x, int y, int w, int h, uint16_t color);
void draw_line(int x1, int y1, int x2, int y2, uint16_t color);

// Вывод текста (шрифт 6x8)
void draw_text(int x, int y, const std::string& text, uint16_t color, bool big = false);
void draw_text_centered(int y, const std::string& text, uint16_t color, bool big = false);

// Спрайт Ikaros (из sprite_ikaros.h)
void draw_ikaros(int x, int y);

// Обновление экрана (отправка буфера на дисплей)
void update_display();

// Специализированные функции для меню и состояний
void render_frame(int selected);

void draw_networks_menu(const std::vector<struct WiFiNetwork>& networks,
                        int selected, int scroll_offset);
void draw_decrypt_menu(int local_or_server);
void draw_file_manager();

#endif