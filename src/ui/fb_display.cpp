#include "ui/fb_display.h"

#include "app/app_state.h"
#include "core/network.h"
#include "core/file_manager.h"
#include "core/text_viewer.h"

#include <iostream>
#include <fstream>
#include <cstring>
#include <cstdlib>
#include <unistd.h>
#include <fcntl.h>
#include <algorithm>

#include <linux/fb.h>
#include <sys/ioctl.h>
#include <sys/mman.h>

// ============================================================
//   ГЛОБАЛЬНЫЕ ПЕРЕМЕННЫЕ (только для device-сборки)
// ============================================================

int g_port_scroll = 0;

static int menu_scroll_offset = 0;

static int fb_fd = -1;
static uint16_t* fb_buffer = nullptr;

static uint8_t* fb_mem = nullptr;
static size_t fb_mem_size = 0;

static uint32_t fb_bpp = 16;
static uint32_t fb_line_length = SCREEN_W * sizeof(uint16_t);
static bool fb_mmap_ok = false;

extern const int MENU_ITEMS = 5;
static const int MENU_VISIBLE = 4;


// ============================================================
//   ШРИФТ 5x7 (ASCII 32-127)
//   Каждый символ - 5 байт (столбцы), биты снизу вверх
// ============================================================

static const uint8_t font5x7[][5] = {
    {0x00,0x00,0x00,0x00,0x00}, // 32 space
    {0x00,0x00,0x5F,0x00,0x00}, // 33 !
    {0x00,0x07,0x00,0x07,0x00}, // 34 "
    {0x14,0x7F,0x14,0x7F,0x14}, // 35 #
    {0x24,0x2A,0x7F,0x2A,0x12}, // 36 $
    {0x23,0x13,0x08,0x64,0x62}, // 37 %
    {0x36,0x49,0x55,0x22,0x50}, // 38 &
    {0x00,0x05,0x03,0x00,0x00}, // 39 '
    {0x00,0x1C,0x22,0x41,0x00}, // 40 (
    {0x00,0x41,0x22,0x1C,0x00}, // 41 )
    {0x08,0x2A,0x1C,0x2A,0x08}, // 42 *
    {0x08,0x08,0x3E,0x08,0x08}, // 43 +
    {0x00,0x50,0x30,0x00,0x00}, // 44 ,
    {0x08,0x08,0x08,0x08,0x08}, // 45 -
    {0x00,0x60,0x60,0x00,0x00}, // 46 .
    {0x20,0x10,0x08,0x04,0x02}, // 47 /
    {0x3E,0x51,0x49,0x45,0x3E}, // 48 0
    {0x00,0x42,0x7F,0x40,0x00}, // 49 1
    {0x42,0x61,0x51,0x49,0x46}, // 50 2
    {0x21,0x41,0x45,0x4B,0x31}, // 51 3
    {0x18,0x14,0x12,0x7F,0x10}, // 52 4
    {0x27,0x45,0x45,0x45,0x39}, // 53 5
    {0x3C,0x4A,0x49,0x49,0x30}, // 54 6
    {0x01,0x71,0x09,0x05,0x03}, // 55 7
    {0x36,0x49,0x49,0x49,0x36}, // 56 8
    {0x06,0x49,0x49,0x29,0x1E}, // 57 9
    {0x00,0x36,0x36,0x00,0x00}, // 58 :
    {0x00,0x56,0x36,0x00,0x00}, // 59 ;
    {0x00,0x08,0x14,0x22,0x41}, // 60 <
    {0x14,0x14,0x14,0x14,0x14}, // 61 =
    {0x41,0x22,0x14,0x08,0x00}, // 62 >
    {0x02,0x01,0x51,0x09,0x06}, // 63 ?
    {0x32,0x49,0x79,0x41,0x3E}, // 64 @
    {0x7E,0x11,0x11,0x11,0x7E}, // 65 A
    {0x7F,0x49,0x49,0x49,0x36}, // 66 B
    {0x3E,0x41,0x41,0x41,0x22}, // 67 C
    {0x7F,0x41,0x41,0x22,0x1C}, // 68 D
    {0x7F,0x49,0x49,0x49,0x41}, // 69 E
    {0x7F,0x09,0x09,0x01,0x01}, // 70 F
    {0x3E,0x41,0x41,0x51,0x72}, // 71 G
    {0x7F,0x08,0x08,0x08,0x7F}, // 72 H
    {0x00,0x41,0x7F,0x41,0x00}, // 73 I
    {0x20,0x40,0x41,0x3F,0x01}, // 74 J
    {0x7F,0x08,0x14,0x22,0x41}, // 75 K
    {0x7F,0x40,0x40,0x40,0x40}, // 76 L
    {0x7F,0x02,0x04,0x02,0x7F}, // 77 M
    {0x7F,0x04,0x08,0x10,0x7F}, // 78 N
    {0x3E,0x41,0x41,0x41,0x3E}, // 79 O
    {0x7F,0x09,0x09,0x09,0x06}, // 80 P
    {0x3E,0x41,0x51,0x21,0x5E}, // 81 Q
    {0x7F,0x09,0x19,0x29,0x46}, // 82 R
    {0x46,0x49,0x49,0x49,0x31}, // 83 S
    {0x01,0x01,0x7F,0x01,0x01}, // 84 T
    {0x3F,0x40,0x40,0x40,0x3F}, // 85 U
    {0x1F,0x20,0x40,0x20,0x1F}, // 86 V
    {0x7F,0x20,0x18,0x20,0x7F}, // 87 W
    {0x63,0x14,0x08,0x14,0x63}, // 88 X
    {0x03,0x04,0x78,0x04,0x03}, // 89 Y
    {0x61,0x51,0x49,0x45,0x43}, // 90 Z
    {0x00,0x7F,0x41,0x41,0x00}, // 91 [
    {0x02,0x04,0x08,0x10,0x20}, // 92 \
    {0x00,0x41,0x41,0x7F,0x00}, // 93 ]
    {0x04,0x02,0x01,0x02,0x04}, // 94 ^
    {0x40,0x40,0x40,0x40,0x40}, // 95 _
    {0x00,0x01,0x02,0x04,0x00}, // 96 `
    {0x20,0x54,0x54,0x54,0x78}, // 97 a
    {0x7F,0x48,0x44,0x44,0x38}, // 98 b
    {0x38,0x44,0x44,0x44,0x20}, // 99 c
    {0x38,0x44,0x44,0x48,0x7F}, // 100 d
    {0x38,0x54,0x54,0x54,0x18}, // 101 e
    {0x08,0x7E,0x09,0x01,0x02}, // 102 f
    {0x08,0x14,0x54,0x54,0x3C}, // 103 g
    {0x7F,0x08,0x04,0x04,0x78}, // 104 h
    {0x00,0x44,0x7D,0x40,0x00}, // 105 i
    {0x20,0x40,0x44,0x3D,0x00}, // 106 j
    {0x00,0x7F,0x10,0x28,0x44}, // 107 k
    {0x00,0x41,0x7F,0x40,0x00}, // 108 l
    {0x7C,0x04,0x18,0x04,0x78}, // 109 m
    {0x7C,0x08,0x04,0x04,0x78}, // 110 n
    {0x38,0x44,0x44,0x44,0x38}, // 111 o
    {0x7C,0x14,0x14,0x14,0x08}, // 112 p
    {0x08,0x14,0x14,0x18,0x7C}, // 113 q
    {0x7C,0x08,0x04,0x04,0x08}, // 114 r
    {0x48,0x54,0x54,0x54,0x20}, // 115 s
    {0x04,0x3F,0x44,0x40,0x20}, // 116 t
    {0x3C,0x40,0x40,0x20,0x7C}, // 117 u
    {0x1C,0x20,0x40,0x20,0x1C}, // 118 v
    {0x3C,0x40,0x30,0x40,0x3C}, // 119 w
    {0x44,0x28,0x10,0x28,0x44}, // 120 x
    {0x0C,0x50,0x50,0x50,0x3C}, // 121 y
    {0x44,0x64,0x54,0x4C,0x44}, // 122 z
    {0x00,0x08,0x36,0x41,0x00}, // 123 {
    {0x00,0x00,0x7F,0x00,0x00}, // 124 |
    {0x00,0x41,0x36,0x08,0x00}, // 125 }
    {0x08,0x04,0x08,0x10,0x08}, // 126 ~
    {0x00,0x00,0x00,0x00,0x00}  // 127 del
};

// ============================================================
//   УМЕНЬШЕННЫЙ ШРИФТ 4x6
// ============================================================

static const uint8_t font4x6[][4] = {
    {0x00,0x00,0x00,0x00}, {0x00,0x5F,0x00,0x00}, {0x07,0x00,0x07,0x00},
    {0x14,0x7F,0x14,0x00}, {0x24,0x2A,0x7F,0x00}, {0x23,0x13,0x08,0x00},
    {0x36,0x49,0x56,0x00}, {0x00,0x05,0x03,0x00}, {0x00,0x1C,0x22,0x00},
    {0x00,0x22,0x1C,0x00}, {0x2A,0x1C,0x2A,0x00}, {0x08,0x3E,0x08,0x00},
    {0x00,0x50,0x30,0x00}, {0x08,0x08,0x08,0x00}, {0x00,0x60,0x60,0x00},
    {0x20,0x10,0x08,0x00}, {0x3E,0x51,0x49,0x00}, {0x00,0x42,0x7F,0x00},
    {0x42,0x61,0x51,0x00}, {0x21,0x41,0x49,0x00}, {0x18,0x14,0x7F,0x00},
    {0x27,0x45,0x45,0x00}, {0x3C,0x4A,0x49,0x00}, {0x01,0x71,0x09,0x00},
    {0x36,0x49,0x49,0x00}, {0x06,0x49,0x31,0x00}, {0x00,0x36,0x36,0x00},
    {0x00,0x56,0x36,0x00}, {0x00,0x08,0x14,0x00}, {0x14,0x14,0x14,0x00},
    {0x00,0x14,0x08,0x00}, {0x02,0x01,0x51,0x00}, {0x32,0x49,0x79,0x00},
    {0x7E,0x11,0x11,0x00}, {0x7F,0x49,0x49,0x00}, {0x3E,0x41,0x41,0x00},
    {0x7F,0x41,0x41,0x00}, {0x7F,0x49,0x49,0x00}, {0x7F,0x09,0x09,0x00},
    {0x3E,0x41,0x41,0x00}, {0x7F,0x08,0x08,0x00}, {0x00,0x41,0x7F,0x00},
    {0x20,0x40,0x41,0x00}, {0x7F,0x08,0x14,0x00}, {0x7F,0x40,0x40,0x00},
    {0x7F,0x02,0x04,0x00}, {0x7F,0x04,0x08,0x00}, {0x3E,0x41,0x41,0x00},
    {0x7F,0x09,0x09,0x00}, {0x3E,0x41,0x51,0x00}, {0x7F,0x09,0x19,0x00},
    {0x46,0x49,0x49,0x00}, {0x01,0x01,0x7F,0x00}, {0x3F,0x40,0x40,0x00},
    {0x1F,0x20,0x40,0x00}, {0x3F,0x40,0x38,0x00}, {0x63,0x14,0x08,0x00},
    {0x07,0x08,0x70,0x00}, {0x61,0x51,0x49,0x00}, {0x00,0x7F,0x41,0x00},
    {0x00,0x02,0x04,0x00}, {0x00,0x41,0x7F,0x00}, {0x04,0x02,0x01,0x00},
    {0x40,0x40,0x40,0x40}, {0x00,0x01,0x02,0x00}, {0x20,0x54,0x54,0x00},
    {0x7F,0x40,0x40,0x00}, {0x38,0x44,0x44,0x00}, {0x38,0x44,0x44,0x00},
    {0x38,0x54,0x54,0x00}, {0x00,0x7E,0x09,0x00}, {0x08,0x54,0x54,0x00},
    {0x7F,0x08,0x04,0x00}, {0x00,0x44,0x7D,0x00}, {0x20,0x40,0x44,0x00},
    {0x7F,0x10,0x28,0x00}, {0x00,0x41,0x7F,0x00}, {0x7C,0x04,0x18,0x00},
    {0x7C,0x08,0x04,0x00}, {0x38,0x44,0x44,0x00}, {0x7C,0x14,0x14,0x00},
    {0x08,0x14,0x14,0x00}, {0x7C,0x08,0x04,0x00}, {0x48,0x54,0x54,0x00},
    {0x04,0x3F,0x44,0x00}, {0x3C,0x40,0x40,0x00}, {0x1C,0x20,0x40,0x00},
    {0x3C,0x40,0x38,0x00}, {0x44,0x28,0x10,0x00}, {0x0C,0x50,0x50,0x00},
    {0x44,0x64,0x54,0x00}, {0x00,0x08,0x36,0x00}, {0x00,0x00,0x7F,0x00},
    {0x00,0x41,0x36,0x00}, {0x08,0x04,0x08,0x00}
};

// ============================================================
//   ИНИЦИАЛИЗАЦИЯ / ОЧИСТКА
// ============================================================

bool init_display() {
    const char* env_dev = getenv("IKAROS_FB_DEVICE");
    const char* dev = (env_dev && *env_dev) ? env_dev : FB_DEVICE;

    fb_fd = open(dev, O_RDWR);
    if (fb_fd < 0) {
        std::cerr << "[FB] Cannot open " << dev << " as O_RDWR, trying O_WRONLY" << std::endl;
        fb_fd = open(dev, O_WRONLY);
    }

    if (fb_fd < 0) {
        std::cerr << "[FB] Cannot open " << dev << std::endl;
        return false;
    }

    fb_bpp = 16;
    fb_line_length = SCREEN_W * sizeof(uint16_t);
    fb_mem_size = fb_line_length * SCREEN_H;

    struct fb_var_screeninfo vinfo;
    struct fb_fix_screeninfo finfo;

    memset(&vinfo, 0, sizeof(vinfo));
    memset(&finfo, 0, sizeof(finfo));

    bool has_fb_info = false;

    if (ioctl(fb_fd, FBIOGET_VSCREENINFO, &vinfo) == 0) {
        has_fb_info = true;

        if (ioctl(fb_fd, FBIOGET_FSCREENINFO, &finfo) != 0) {
            memset(&finfo, 0, sizeof(finfo));
        }

        if (
            vinfo.xres != SCREEN_W ||
            vinfo.yres != SCREEN_H ||
            vinfo.bits_per_pixel != 16
        ) {
            std::cerr << "[FB] Current mode: "
                      << vinfo.xres << "x" << vinfo.yres
                      << "x" << vinfo.bits_per_pixel
                      << ", trying to set "
                      << SCREEN_W << "x" << SCREEN_H << "x16"
                      << std::endl;

            struct fb_var_screeninfo new_vinfo = vinfo;

            new_vinfo.xres = SCREEN_W;
            new_vinfo.yres = SCREEN_H;
            new_vinfo.bits_per_pixel = 16;

            new_vinfo.xres_virtual = SCREEN_W;
            new_vinfo.yres_virtual = SCREEN_H;

            new_vinfo.activate = FB_ACTIVATE_NOW;

            if (ioctl(fb_fd, FBIOPUT_VSCREENINFO, &new_vinfo) == 0) {
                vinfo = new_vinfo;
                ioctl(fb_fd, FBIOGET_FSCREENINFO, &finfo);
            }
        }

        fb_bpp = vinfo.bits_per_pixel;

        if (finfo.line_length > 0) {
            fb_line_length = finfo.line_length;
        } else {
            fb_line_length = SCREEN_W * ((fb_bpp + 7) / 8);
        }

        if (finfo.smem_len > 0) {
            fb_mem_size = finfo.smem_len;
        }
    } else {
        std::cerr << "[FB] FBIOGET_VSCREENINFO failed, assuming 128x128x16" << std::endl;
    }

    if (fb_mem_size < fb_line_length * SCREEN_H) {
        fb_mem_size = fb_line_length * SCREEN_H;
    }

    fb_mmap_ok = false;
    fb_mem = nullptr;

    if (fb_mem_size > 0) {
        fb_mem = static_cast<uint8_t*>(
            mmap(
                nullptr,
                fb_mem_size,
                PROT_READ | PROT_WRITE,
                MAP_SHARED,
                fb_fd,
                0
            )
        );

        if (fb_mem != MAP_FAILED) {
            fb_mmap_ok = true;
        } else {
            fb_mem = nullptr;
        }
    }

    fb_buffer = new uint16_t[SCREEN_W * SCREEN_H];
    memset(fb_buffer, 0, SCREEN_W * SCREEN_H * sizeof(uint16_t));

    std::cout << "[FB] Display initialized on " << dev << std::endl;

    if (has_fb_info) {
        std::cout << "[FB] Mode: "
                  << vinfo.xres << "x" << vinfo.yres
                  << "x" << vinfo.bits_per_pixel
                  << ", line_length=" << fb_line_length
                  << ", mmap=" << (fb_mmap_ok ? "yes" : "no")
                  << std::endl;
    } else {
        std::cout << "[FB] Mode: assumed 128x128x16" << std::endl;
    }

    return true;
}

void cleanup_display() {
    if (fb_mmap_ok && fb_mem) {
        munmap(fb_mem, fb_mem_size);
        fb_mem = nullptr;
        fb_mmap_ok = false;
    }

    if (fb_buffer) {
        delete[] fb_buffer;
        fb_buffer = nullptr;
    }

    if (fb_fd >= 0) {
        close(fb_fd);
        fb_fd = -1;
    }
}

// ============================================================
//   БАЗОВЫЕ ФУНКЦИИ РИСОВАНИЯ
// ============================================================

void draw_pixel(int x, int y, uint16_t color) {
    if (x >= 0 && x < SCREEN_W && y >= 0 && y < SCREEN_H) {
        fb_buffer[y * SCREEN_W + x] = color;
    }
}

void draw_fill(uint16_t color) {
    std::fill(
        fb_buffer,
        fb_buffer + SCREEN_W * SCREEN_H,
        color
    );
}

void draw_line(int x1, int y1, int x2, int y2, uint16_t color) {
    int dx = abs(x2 - x1);
    int dy = abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    int err = dx - dy;

    while (true) {
        draw_pixel(x1, y1, color);

        if (x1 == x2 && y1 == y2) break;

        int e2 = 2 * err;

        if (e2 > -dy) {
            err -= dy;
            x1 += sx;
        }

        if (e2 < dx) {
            err += dx;
            y1 += sy;
        }
    }
}

void draw_rect(int x, int y, int w, int h, uint16_t color) {
    draw_line(x, y, x + w - 1, y, color);
    draw_line(x, y + h - 1, x + w - 1, y + h - 1, color);
    draw_line(x, y, x, y + h - 1, color);
    draw_line(x + w - 1, y, x + w - 1, y + h - 1, color);
}

void draw_rect_filled(int x, int y, int w, int h, uint16_t color) {
    for (int row = y; row < y + h; row++) {
        for (int col = x; col < x + w; col++) {
            draw_pixel(col, row, color);
        }
    }
}

// ============================================================
//   ТЕКСТ
// ============================================================

void draw_text(
    int x,
    int y,
    const std::string& text,
    uint16_t color,
    int pt_size
) {
    // Для совместимости с общим display.h.
    // Если просят очень маленький шрифт, используем 4x6.
    if (pt_size > 0 && pt_size <= 8) {
        draw_text_small(x, y, text, color);
        return;
    }

    for (size_t i = 0; i < text.length(); i++) {
        unsigned char c = text[i];

        if (c < 32 || c > 127) continue;

        const uint8_t* glyph = font5x7[c - 32];

        for (int col = 0; col < 5; col++) {
            uint8_t bits = glyph[col];

            for (int row = 0; row < 7; row++) {
                if (bits & (1 << row)) {
                    draw_pixel(x + static_cast<int>(i) * 6 + col, y + row, color);
                }
            }
        }
    }
}

void draw_text_small(
    int x,
    int y,
    const std::string& text,
    uint16_t color
) {
    for (size_t i = 0; i < text.length(); i++) {
        unsigned char c = text[i];

        if (c < 32 || c > 127) continue;

        const uint8_t* glyph = font4x6[c - 32];

        for (int col = 0; col < 4; col++) {
            uint8_t bits = glyph[col];

            for (int row = 0; row < 6; row++) {
                if (bits & (1 << row)) {
                    draw_pixel(x + static_cast<int>(i) * 5 + col, y + row, color);
                }
            }
        }
    }
}

// ============================================================
//   ОТРИСОВКА МЕНЮ
// ============================================================

void draw_menu(int selected) {
    int cx = SCREEN_W / 2;

    if (selected < menu_scroll_offset) menu_scroll_offset = selected;

    if (selected >= menu_scroll_offset + MENU_VISIBLE) {
        menu_scroll_offset = selected - MENU_VISIBLE + 1;
    }

    if (menu_scroll_offset < 0) menu_scroll_offset = 0;

    if (menu_scroll_offset > MENU_ITEMS - MENU_VISIBLE) {
        menu_scroll_offset = MENU_ITEMS - MENU_VISIBLE;
    }

    draw_text(cx - 45, 2, "IKAROS-POCKET", COLOR_CYAN);
    draw_line(8, 18, SCREEN_W - 8, 18, COLOR_DIM_GRAY);

    int start_y = 24;
    int line_height = 18;

    for (int i = 0; i < MENU_VISIBLE; i++) {
        int idx = menu_scroll_offset + i;
        if (idx >= MENU_ITEMS) break;

        int y = start_y + i * line_height;
        bool is_selected = (idx == selected);

        std::string num = "[" + std::to_string(idx + 1) + "]";

        draw_text(8, y, num, is_selected ? COLOR_YELLOW : COLOR_DIM_GRAY);
        draw_text(35, y, MENU_NAMES[idx], is_selected ? COLOR_YELLOW : COLOR_GREEN);

        if (is_selected) {
            draw_text(25, y, ">", COLOR_YELLOW);
            draw_line(30, y + 12, 90, y + 12, COLOR_YELLOW);
        }
    }

    if (MENU_ITEMS > MENU_VISIBLE) {
        int bar_x = SCREEN_W - 6;
        int bar_y = 22;
        int bar_h = SCREEN_H - 40;

        int thumb_h = bar_h * MENU_VISIBLE / MENU_ITEMS;
        int thumb_y = bar_y + (bar_h - thumb_h) * menu_scroll_offset / (MENU_ITEMS - MENU_VISIBLE);

        draw_rect_filled(bar_x, bar_y, 3, bar_h, COLOR_DIM_GRAY);
        draw_rect_filled(bar_x - 1, thumb_y, 5, thumb_h, COLOR_YELLOW);
    }

    int bottom = SCREEN_H - 14;

    draw_text_small(8, bottom, "UP/DN", COLOR_DIM_GRAY);
    draw_text_small(45, bottom, "ENTER", COLOR_DIM_GRAY);
    draw_text_small(90, bottom, "2/3", COLOR_DIM_GRAY);

    int bar_x = 10;
    int bar_y = SCREEN_H - 4;
    int bar_w = SCREEN_W - 20;
    int bar_h = 3;

    int filled = (selected + 1) * bar_w / MENU_ITEMS;

    draw_rect_filled(bar_x, bar_y, bar_w, bar_h, COLOR_DIM_GRAY);
    draw_rect_filled(bar_x, bar_y, filled, bar_h, COLOR_YELLOW);
}

// ============================================================
//   ОТРИСОВКА ВЫБОРА Wi-Fi
// ============================================================

void draw_wifi_select() {
    draw_text(10, 3, "SELECT NETWORK", COLOR_CYAN);
    draw_line(10, 20, SCREEN_W - 10, 20, COLOR_DIM_GRAY);

    int start_y = 25;
    int line_height = 16;
    int max_visible = 6;

    for (int i = 0; i < max_visible && i < static_cast<int>(g_wifi_networks.size()); i++) {
        int idx = g_wifi_scroll + i;
        if (idx >= static_cast<int>(g_wifi_networks.size())) break;

        int y = start_y + i * line_height;
        bool is_selected = (idx == g_wifi_selected);

        std::string display = g_wifi_networks[idx].essid;
        if (display.empty()) display = "<hidden>";

        draw_text(15, y, display, is_selected ? COLOR_YELLOW : COLOR_GREEN);

        if (is_selected) {
            draw_text(10, y, ">", COLOR_YELLOW);
            draw_line(12, y + 10, SCREEN_W - 12, y + 10, COLOR_YELLOW);
        }
    }

    std::string page =
        std::to_string(g_wifi_selected + 1) + "/" +
        std::to_string(g_wifi_networks.size());

    draw_text_small(SCREEN_W - 50, SCREEN_H - 14, page, COLOR_DIM_GRAY);
    draw_text_small(10, SCREEN_H - 14, "UP/DN", COLOR_DIM_GRAY);
    draw_text_small(35, SCREEN_H - 14, "ENTER", COLOR_DIM_GRAY);
    draw_text_small(80, SCREEN_H - 14, "3-back", COLOR_DIM_GRAY);
}

// ============================================================
//   ОТРИСОВКА ЗАХВАТА
// ============================================================

void draw_capturing() {
    int cx = SCREEN_W / 2;

    draw_text(cx - 35, 3, "CAPTURING", COLOR_CYAN);
    draw_text(cx - 25, 16, "HANDSHAKE", COLOR_CYAN);

    std::string net_name;

    if (
        g_wifi_selected >= 0 &&
        g_wifi_selected < static_cast<int>(g_wifi_networks.size())
    ) {
        net_name = g_wifi_networks[g_wifi_selected].essid;
    }

    if (net_name.empty()) net_name = "<hidden>";

    draw_text(cx - 25, 32, net_name, COLOR_GREEN);

    std::string dots;
    for (int i = 0; i < g_capture_anim_frame; i++) dots += ".";

    draw_text(cx - 30, 48, g_capture_status + dots, COLOR_YELLOW);

    int bar_x = 15;
    int bar_y = 65;
    int bar_w = SCREEN_W - 30;
    int bar_h = 4;

    int progress = (g_capture_anim_frame % 20) * 5;

    draw_rect_filled(bar_x, bar_y, bar_w, bar_h, COLOR_DIM_GRAY);
    draw_rect_filled(bar_x, bar_y, progress * bar_w / 100, bar_h, COLOR_YELLOW);

    draw_text_small(cx - 30, SCREEN_H - 14, "2 to stop", COLOR_DIM_GRAY);
}

// ============================================================
//   ОТРИСОВКА УСПЕХА
// ============================================================

void draw_capture_success() {
    int cx = SCREEN_W / 2;

    draw_text(cx - 35, 10, "HANDSHAKE", COLOR_GREEN);
    draw_text(cx - 20, 28, "CAPTURED!", COLOR_GREEN);

    std::string net_name;

    if (
        g_wifi_selected >= 0 &&
        g_wifi_selected < static_cast<int>(g_wifi_networks.size())
    ) {
        net_name = g_wifi_networks[g_wifi_selected].essid;
    }

    if (net_name.empty()) net_name = "<hidden>";

    draw_text(cx - 25, 48, net_name, COLOR_GREEN);
    draw_text(cx - 15, 70, "OK", COLOR_GREEN);

    draw_text_small(cx - 30, SCREEN_H - 14, "3 to continue", COLOR_DIM_GRAY);
}

// ============================================================
//   ОТРИСОВКА СКАНИРОВАНИЯ
// ============================================================

void draw_scanning() {
    int cx = SCREEN_W / 2;
    int cy = SCREEN_H / 2;

    draw_text(cx - 30, cy - 15, "SCANNING...", COLOR_CYAN);

    std::string dots;
    for (int i = 0; i < g_capture_anim_frame; i++) dots += ".";

    draw_text(cx - 20, cy + 10, "wait" + dots, COLOR_YELLOW);
}

// ============================================================
//   ОТРИСОВКА РЕЗУЛЬТАТОВ СКАНИРОВАНИЯ
// ============================================================

void draw_scan_results() {
    const auto& devices = get_scan_results();
    int current = get_current_device_index();

    if (devices.empty()) {
        draw_text(20, 40, "No devices", COLOR_GREEN);
        draw_text(20, 60, "found", COLOR_GREEN);
        draw_text_small(10, SCREEN_H - 14, "3 to continue", COLOR_DIM_GRAY);
        return;
    }

    if (current < 0 || current >= static_cast<int>(devices.size())) return;

    const auto& device = devices[current];

    draw_text(10, 3, "SCAN RESULTS", COLOR_CYAN);

    std::string page =
        std::to_string(current + 1) + "/" +
        std::to_string(devices.size());

    draw_text_small(SCREEN_W - 30, 5, page, COLOR_DIM_GRAY);
    draw_text(10, 18, "IP: " + device.ip, COLOR_YELLOW);

    int start_y = 34;
    int line_height = 14;
    int max_ports = 4;
    int total_ports = static_cast<int>(device.ports.size());

    if (g_port_scroll < 0) g_port_scroll = 0;

    int max_scroll = total_ports > max_ports ? total_ports - max_ports : 0;

    if (g_port_scroll > max_scroll) g_port_scroll = max_scroll;

    if (total_ports == 0) {
        draw_text_small(12, 40, "(no open ports)", COLOR_DIM_GRAY);
    } else {
        for (int i = 0; i < max_ports && i < total_ports; i++) {
            int idx = g_port_scroll + i;
            if (idx >= total_ports) break;

            const auto& port = device.ports[idx];

            std::string line = port.port + "/tcp " + port.service;

            draw_text_small(12, start_y + i * line_height, line, COLOR_GREEN);
        }

        if (total_ports > max_ports) {
            int bar_x = SCREEN_W - 6;
            int bar_y = 34;
            int bar_h = (max_ports * line_height) - 4;

            int thumb_h = bar_h * max_ports / total_ports;
            int thumb_y = bar_y + (bar_h - thumb_h) * g_port_scroll / (total_ports - max_ports);

            draw_rect_filled(bar_x, bar_y, 3, bar_h, COLOR_DIM_GRAY);
            draw_rect_filled(bar_x - 1, thumb_y, 5, thumb_h, COLOR_YELLOW);
        }
    }

    int bottom = SCREEN_H - 14;

    draw_text_small(5, bottom, "L/R", COLOR_DIM_GRAY);
    draw_text_small(30, bottom, "U/D", COLOR_DIM_GRAY);
    draw_text_small(55, bottom, "port", COLOR_DIM_GRAY);
    draw_text_small(85, bottom, "3-back", COLOR_DIM_GRAY);
}

// ============================================================
//   ОТРИСОВКА МЕНЮ СЕТЕЙ
// ============================================================

void draw_networks_menu(
    const std::vector<WiFiNetwork>& networks,
    int selected,
    int scroll_offset
) {
    draw_text(10, 3, "SELECT TARGET", COLOR_CYAN);
    draw_line(10, 20, SCREEN_W - 10, 20, COLOR_DIM_GRAY);

    int start_y = 25;
    int line_height = 16;
    int max_visible = 6;

    for (int i = 0; i < max_visible && i < static_cast<int>(networks.size()); i++) {
        int idx = scroll_offset + i;
        if (idx >= static_cast<int>(networks.size())) break;

        int y = start_y + i * line_height;
        bool is_selected = (idx == selected);

        std::string display = networks[idx].essid;
        if (display.empty()) display = "<hidden>";

        draw_text(15, y, display, is_selected ? COLOR_YELLOW : COLOR_GREEN);

        if (is_selected) {
            draw_text(10, y, ">", COLOR_YELLOW);
            draw_line(12, y + 10, SCREEN_W - 12, y + 10, COLOR_YELLOW);
        }
    }

    std::string page =
        std::to_string(selected + 1) + "/" +
        std::to_string(networks.size());

    draw_text_small(SCREEN_W - 50, SCREEN_H - 14, page, COLOR_DIM_GRAY);
    draw_text_small(10, SCREEN_H - 14, "U/D", COLOR_DIM_GRAY);
    draw_text_small(35, SCREEN_H - 14, "ENTER", COLOR_DIM_GRAY);
    draw_text_small(80, SCREEN_H - 14, "3-back", COLOR_DIM_GRAY);
}

// ============================================================
//   ОТРИСОВКА МЕНЮ РАСШИФРОВКИ
// ============================================================

void draw_decrypt_menu(int selected) {
    draw_text(10, 3, "DECRYPT", COLOR_CYAN);
    draw_text(20, 18, "OPTIONS", COLOR_CYAN);
    draw_line(10, 28, SCREEN_W - 10, 28, COLOR_DIM_GRAY);

    const char* options[] = {"Local", "Server"};

    int start_y = 35;
    int line_height = 25;

    for (int i = 0; i < 2; i++) {
        int y = start_y + i * line_height;
        bool is_selected = (i == selected);

        std::string prefix = is_selected ? "> " : "  ";
        std::string text = prefix + std::to_string(i + 1) + ". " + options[i];

        draw_text(20, y, text, is_selected ? COLOR_YELLOW : COLOR_GREEN);

        if (is_selected) {
            draw_line(18, y + 14, 85, y + 14, COLOR_YELLOW);
        }
    }

    draw_text_small(10, SCREEN_H - 14, "U/D", COLOR_DIM_GRAY);
    draw_text_small(35, SCREEN_H - 14, "ENTER", COLOR_DIM_GRAY);
    draw_text_small(80, SCREEN_H - 14, "3-back", COLOR_DIM_GRAY);
}

// ============================================================
//   ФАЙЛОВЫЙ МЕНЕДЖЕР
// ============================================================

void draw_file_manager() {
    const auto& entries = g_file_manager.get_entries();
    int selected = g_file_manager.get_selected_index();

    g_file_manager.update_scroll_animation();

    std::string path = g_file_manager.get_current_path();

    if (path.length() > 20) {
        path = "..." + path.substr(path.length() - 17);
    }

    draw_text(18, 5, path, COLOR_CYAN);

    int y = 28;
    int max_visible = 5;
    int start = std::max(0, selected - 2);

    for (
        int i = start;
        i < start + max_visible && i < static_cast<int>(entries.size());
        i++
    ) {
        const auto& entry = entries[i];
        bool is_selected = (i == selected);

        uint16_t color = is_selected ? COLOR_YELLOW : COLOR_GREEN;

        std::string icon = entry.is_directory ? "[D]" : "[F]";

        draw_text(5, y, icon, color);

        std::string display_name = entry.name;

        if (display_name.length() > 14) {
            display_name = display_name.substr(0, 14);
        }

        if (is_selected) {
            draw_text(25, y, "> " + display_name, color);
            draw_line(30, y + 12, SCREEN_W - 10, y + 12, COLOR_YELLOW);
        } else {
            draw_text(25, y, display_name, color);
        }

        y += 18;
    }

    int bottom = SCREEN_H - 15;

    draw_text_small(5, bottom, "U/D", COLOR_DIM_GRAY);
    draw_text_small(30, bottom, "R-ent", COLOR_DIM_GRAY);
    draw_text_small(85, bottom, "L-back", COLOR_DIM_GRAY);
}

// ============================================================
//   ПРОСМОТРЩИК ТЕКСТА
// ============================================================

void draw_file_viewer() {
    const auto& lines = g_text_viewer.get_lines();
    int current = g_text_viewer.get_current_line();
    int offset = g_text_viewer.get_current_offset();

    draw_text(5, 5, "FILE VIEWER", COLOR_CYAN);
    draw_text_small(SCREEN_W - 60, 5, "3-exit", COLOR_DIM_GRAY);

    int y = 25;
    int max_lines = 5;
    int start = std::max(0, current - 2);

    int width = TextViewer::VIEWER_WIDTH;

    for (
        int i = start;
        i < start + max_lines && i < static_cast<int>(lines.size());
        i++
    ) {
        std::string line = lines[i];

        if (static_cast<int>(line.length()) > offset + width) {
            line = line.substr(offset, width);
        } else if (static_cast<int>(line.length()) > offset) {
            line = line.substr(offset);
        } else {
            line = "";
        }

        draw_text(10, y, line, COLOR_GREEN);
        y += 18;
    }

    std::string pos =
        std::to_string(current + 1) + "/" +
        std::to_string(lines.size());

    draw_text_small(5, SCREEN_H - 15, pos, COLOR_DIM_GRAY);
    draw_text_small(60, SCREEN_H - 15, "L/R scroll", COLOR_DIM_GRAY);
}

// ============================================================
//   ОТправка буфера в framebuffer
// ============================================================

static void push_buffer_to_fb() {
    if (!fb_buffer) return;

    // Быстрый путь через mmap.
    if (fb_mmap_ok && fb_mem) {
        if (fb_bpp == 16) {
            for (int y = 0; y < SCREEN_H; y++) {
                memcpy(
                    fb_mem + y * fb_line_length,
                    fb_buffer + y * SCREEN_W,
                    SCREEN_W * sizeof(uint16_t)
                );
            }
        } else if (fb_bpp == 32) {
            for (int y = 0; y < SCREEN_H; y++) {
                uint32_t* dst =
                    reinterpret_cast<uint32_t*>(fb_mem + y * fb_line_length);

                const uint16_t* src = fb_buffer + y * SCREEN_W;

                for (int x = 0; x < SCREEN_W; x++) {
                    uint8_t r, g, b;
                    rgb565_to_rgb888(src[x], r, g, b);

                    dst[x] =
                        0xFF000000u |
                        (static_cast<uint32_t>(r) << 16) |
                        (static_cast<uint32_t>(g) << 8) |
                        static_cast<uint32_t>(b);
                }
            }
        }

        return;
    }

    // Запасной путь через pwrite.
    if (fb_fd >= 0) {
        if (fb_bpp == 16) {
            if (fb_line_length == SCREEN_W * sizeof(uint16_t)) {
                lseek(fb_fd, 0, SEEK_SET);

                ssize_t written = write(
                    fb_fd,
                    fb_buffer,
                    SCREEN_W * SCREEN_H * sizeof(uint16_t)
                );

                (void)written;
            } else {
                for (int y = 0; y < SCREEN_H; y++) {
                    ssize_t written = pwrite(
                        fb_fd,
                        fb_buffer + y * SCREEN_W,
                        SCREEN_W * sizeof(uint16_t),
                        y * fb_line_length
                    );

                    (void)written;
                }
            }
        } else if (fb_bpp == 32) {
            uint32_t line[SCREEN_W];

            for (int y = 0; y < SCREEN_H; y++) {
                const uint16_t* src = fb_buffer + y * SCREEN_W;

                for (int x = 0; x < SCREEN_W; x++) {
                    uint8_t r, g, b;
                    rgb565_to_rgb888(src[x], r, g, b);

                    line[x] =
                        0xFF000000u |
                        (static_cast<uint32_t>(r) << 16) |
                        (static_cast<uint32_t>(g) << 8) |
                        static_cast<uint32_t>(b);
                }

                ssize_t written = pwrite(
                    fb_fd,
                    line,
                    sizeof(line),
                    y * fb_line_length
                );

                (void)written;
            }
        }
    }
}

// ============================================================
//   ГЛАВНЫЙ РЕНДЕРИНГ
// ============================================================

void render_frame(int selected) {
    if (!fb_buffer) return;

    draw_fill(COLOR_BLACK);
    draw_rect(2, 2, SCREEN_W - 4, SCREEN_H - 4, COLOR_DIM_GRAY);

    switch (g_state) {
        case STATE_MENU:
            draw_menu(selected);
            break;

        case STATE_WIFI_SELECT:
            draw_wifi_select();
            break;

        case STATE_CAPTURING:
            draw_capturing();
            break;

        case STATE_CAPTURE_SUCCESS:
            draw_capture_success();
            break;

        case STATE_SCANNING:
            draw_scanning();
            break;

        case STATE_SCAN_RESULTS:
            draw_scan_results();
            break;

        case STATE_FILE_MANAGER:
            draw_file_manager();
            break;

        case STATE_FILE_VIEWER:
            draw_file_viewer();
            break;

        default:
            break;
    }

    push_buffer_to_fb();
}