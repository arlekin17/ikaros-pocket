#include "ui/spi_display.h"
#include "app/app_state.h"
#include "app/menu.h"
#include "core/file_manager.h"
#include "core/network.h"
#include "core/text_viewer.h"
#include "core/wifi.h"
#include "core/sprite_ikaros.h"

#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/spi/spidev.h>
#include <cstring>
#include <cerrno>
#include <cstdio>
#include <algorithm>
#include <cmath>
#include <iostream>

// ------------------------- Константы дисплея -------------------------
#define DISPLAY_WIDTH  128
#define DISPLAY_HEIGHT 128

// ------------------------- SPI настройки -------------------------
static int spi_fd = -1;
static uint8_t spi_mode = SPI_MODE_0;
static uint8_t spi_bits = 8;
static uint32_t spi_speed = 32000000; // 32 MHz

// Пины (GPIO номера)
#define PIN_CS   24  // Chip Select
#define PIN_DC   25  // Data/Command
#define PIN_RST  27  // Reset

// ------------------------- Управление GPIO через sysfs -------------------------
static void gpio_export(int pin) {
    int fd = open("/sys/class/gpio/export", O_WRONLY);
    if (fd < 0) return;
    char buf[4];
    snprintf(buf, sizeof(buf), "%d", pin);
    write(fd, buf, strlen(buf));
    close(fd);
    usleep(100000);
}

static void gpio_set_direction(int pin, const char* dir) {
    char path[64];
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%d/direction", pin);
    int fd = open(path, O_WRONLY);
    if (fd < 0) return;
    write(fd, dir, strlen(dir));
    close(fd);
}

static void gpio_write(int pin, int value) {
    char path[64];
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%d/value", pin);
    int fd = open(path, O_WRONLY);
    if (fd < 0) return;
    char buf[2] = {value ? '1' : '0', 0};
    write(fd, buf, 1);
    close(fd);
}

static void gpio_unexport(int pin) {
    int fd = open("/sys/class/gpio/unexport", O_WRONLY);
    if (fd < 0) return;
    char buf[4];
    snprintf(buf, sizeof(buf), "%d", pin);
    write(fd, buf, strlen(buf));
    close(fd);
}

static void init_gpio_pins() {
    gpio_export(PIN_CS);
    gpio_export(PIN_DC);
    gpio_export(PIN_RST);
    gpio_set_direction(PIN_CS, "out");
    gpio_set_direction(PIN_DC, "out");
    gpio_set_direction(PIN_RST, "out");
    gpio_write(PIN_CS, 1);
    gpio_write(PIN_DC, 0);
    gpio_write(PIN_RST, 0);
    usleep(100000);
    gpio_write(PIN_RST, 1);
    usleep(100000);
}

static void cleanup_gpio_pins() {
    gpio_unexport(PIN_CS);
    gpio_unexport(PIN_DC);
    gpio_unexport(PIN_RST);
}

// ------------------------- SPI передача -------------------------
static void spi_transfer(uint8_t* tx, uint8_t* rx, size_t len) {
    struct spi_ioc_transfer tr = {
        .tx_buf = (unsigned long)tx,
        .rx_buf = (unsigned long)rx,
        .len = len,
        .speed_hz = spi_speed,
        .delay_usecs = 0,
        .bits_per_word = spi_bits,
        .cs_change = 0,
    };
    ioctl(spi_fd, SPI_IOC_MESSAGE(1), &tr);
}

static void spi_write_cmd(uint8_t cmd) {
    gpio_write(PIN_DC, 0);
    gpio_write(PIN_CS, 0);
    spi_transfer(&cmd, nullptr, 1);
    gpio_write(PIN_CS, 1);
}

static void spi_write_data(uint8_t* data, size_t len) {
    gpio_write(PIN_DC, 1);
    gpio_write(PIN_CS, 0);
    spi_transfer(data, nullptr, len);
    gpio_write(PIN_CS, 1);
}

static void spi_write_data_byte(uint8_t data) {
    spi_write_data(&data, 1);
}

// ------------------------- Команды ST7735 -------------------------
#define ST_CMD_NOP     0x00
#define ST_CMD_SWRESET 0x01
#define ST_CMD_SLPOUT  0x11
#define ST_CMD_DISPON  0x29
#define ST_CMD_CASET   0x2A
#define ST_CMD_RASET   0x2B
#define ST_CMD_RAMWR   0x2C
#define ST_CMD_COLMOD  0x3A
#define ST_CMD_MADCTL  0x36
#define ST_CMD_INVON   0x21
#define ST_CMD_INVOFF  0x20

static void st7735_init() {
    usleep(120000);
    spi_write_cmd(ST_CMD_SWRESET);
    usleep(120000);
    spi_write_cmd(ST_CMD_SLPOUT);
    usleep(120000);
    spi_write_cmd(ST_CMD_COLMOD);
    spi_write_data_byte(0x05);
    usleep(10000);
    spi_write_cmd(ST_CMD_MADCTL);
    spi_write_data_byte(0x08);
    spi_write_cmd(ST_CMD_DISPON);
    usleep(100000);
}

static void set_addr_window(uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
    uint16_t x1 = x, x2 = x + w - 1;
    uint16_t y1 = y, y2 = y + h - 1;
    spi_write_cmd(ST_CMD_CASET);
    uint8_t data[] = {
        (x1 >> 8) & 0xFF, x1 & 0xFF,
        (x2 >> 8) & 0xFF, x2 & 0xFF
    };
    spi_write_data(data, 4);
    spi_write_cmd(ST_CMD_RASET);
    data[0] = (y1 >> 8) & 0xFF; data[1] = y1 & 0xFF;
    data[2] = (y2 >> 8) & 0xFF; data[3] = y2 & 0xFF;
    spi_write_data(data, 4);
    spi_write_cmd(ST_CMD_RAMWR);
}

// ------------------------- Буфер экрана -------------------------
static uint16_t framebuffer[DISPLAY_WIDTH * DISPLAY_HEIGHT];

void update_display() {
    set_addr_window(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT);
    gpio_write(PIN_DC, 1);
    gpio_write(PIN_CS, 0);
    uint8_t* buffer8 = (uint8_t*)framebuffer;
    size_t total_bytes = DISPLAY_WIDTH * DISPLAY_HEIGHT * 2;
    const size_t chunk = 4096;
    for (size_t offset = 0; offset < total_bytes; offset += chunk) {
        size_t len = std::min(chunk, total_bytes - offset);
        spi_transfer(buffer8 + offset, nullptr, len);
    }
    gpio_write(PIN_CS, 1);
}

// ------------------------- Примитивы рисования -------------------------
void draw_pixel(int x, int y, uint16_t color) {
    if (x < 0 || x >= DISPLAY_WIDTH || y < 0 || y >= DISPLAY_HEIGHT)
        return;
    framebuffer[y * DISPLAY_WIDTH + x] = color;
}

void draw_fill(uint16_t color) {
    for (int i = 0; i < DISPLAY_WIDTH * DISPLAY_HEIGHT; ++i)
        framebuffer[i] = color;
}

void fill_rect(int x, int y, int w, int h, uint16_t color) {
    for (int row = y; row < y + h && row < DISPLAY_HEIGHT; ++row) {
        for (int col = x; col < x + w && col < DISPLAY_WIDTH; ++col) {
            if (col >= 0 && row >= 0)
                framebuffer[row * DISPLAY_WIDTH + col] = color;
        }
    }
}

void draw_line(int x1, int y1, int x2, int y2, uint16_t color) {
    int dx = abs(x2 - x1), dy = abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    int err = dx - dy;
    while (true) {
        draw_pixel(x1, y1, color);
        if (x1 == x2 && y1 == y2) break;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x1 += sx; }
        if (e2 < dx)  { err += dx; y1 += sy; }
    }
}

// ------------------------- Шрифт 6x8 (полный набор) -------------------------
static const uint8_t font6x8[95][6] = {
    {0x00,0x00,0x00,0x00,0x00,0x00}, // space
    {0x00,0x00,0x5F,0x00,0x00,0x00}, // !
    {0x00,0x07,0x00,0x07,0x00,0x00}, // "
    {0x14,0x7F,0x14,0x7F,0x14,0x00}, // #
    {0x24,0x2A,0x7F,0x2A,0x12,0x00}, // $
    {0x23,0x13,0x08,0x64,0x62,0x00}, // %
    {0x36,0x49,0x55,0x22,0x50,0x00}, // &
    {0x00,0x05,0x03,0x00,0x00,0x00}, // '
    {0x00,0x1C,0x22,0x41,0x00,0x00}, // (
    {0x00,0x41,0x22,0x1C,0x00,0x00}, // )
    {0x14,0x08,0x3E,0x08,0x14,0x00}, // *
    {0x08,0x08,0x3E,0x08,0x08,0x00}, // +
    {0x00,0x50,0x30,0x00,0x00,0x00}, // ,
    {0x08,0x08,0x08,0x08,0x08,0x00}, // -
    {0x00,0x60,0x60,0x00,0x00,0x00}, // .
    {0x20,0x10,0x08,0x04,0x02,0x00}, // /
    {0x3E,0x51,0x49,0x45,0x3E,0x00}, // 0
    {0x00,0x42,0x7F,0x40,0x00,0x00}, // 1
    {0x42,0x61,0x51,0x49,0x46,0x00}, // 2
    {0x21,0x41,0x45,0x4B,0x31,0x00}, // 3
    {0x18,0x14,0x12,0x7F,0x10,0x00}, // 4
    {0x27,0x45,0x45,0x45,0x39,0x00}, // 5
    {0x3C,0x4A,0x49,0x49,0x30,0x00}, // 6
    {0x01,0x71,0x09,0x05,0x03,0x00}, // 7
    {0x36,0x49,0x49,0x49,0x36,0x00}, // 8
    {0x06,0x49,0x49,0x29,0x1E,0x00}, // 9
    {0x00,0x36,0x36,0x00,0x00,0x00}, // :
    {0x00,0x56,0x36,0x00,0x00,0x00}, // ;
    {0x08,0x14,0x22,0x41,0x00,0x00}, // <
    {0x14,0x14,0x14,0x14,0x14,0x00}, // =
    {0x00,0x41,0x22,0x14,0x08,0x00}, // >
    {0x02,0x01,0x51,0x09,0x06,0x00}, // ?
    {0x32,0x49,0x79,0x41,0x3E,0x00}, // @
    {0x7E,0x11,0x11,0x11,0x7E,0x00}, // A
    {0x7F,0x49,0x49,0x49,0x36,0x00}, // B
    {0x3E,0x41,0x41,0x41,0x22,0x00}, // C
    {0x7F,0x41,0x41,0x22,0x1C,0x00}, // D
    {0x7F,0x49,0x49,0x49,0x41,0x00}, // E
    {0x7F,0x09,0x09,0x09,0x01,0x00}, // F
    {0x3E,0x41,0x49,0x49,0x3A,0x00}, // G
    {0x7F,0x08,0x08,0x08,0x7F,0x00}, // H
    {0x00,0x41,0x7F,0x41,0x00,0x00}, // I
    {0x20,0x40,0x41,0x3F,0x01,0x00}, // J
    {0x7F,0x08,0x14,0x22,0x41,0x00}, // K
    {0x7F,0x40,0x40,0x40,0x40,0x00}, // L
    {0x7F,0x02,0x0C,0x02,0x7F,0x00}, // M
    {0x7F,0x04,0x08,0x10,0x7F,0x00}, // N
    {0x3E,0x41,0x41,0x41,0x3E,0x00}, // O
    {0x7F,0x09,0x09,0x09,0x06,0x00}, // P
    {0x3E,0x41,0x51,0x21,0x5E,0x00}, // Q
    {0x7F,0x09,0x19,0x29,0x46,0x00}, // R
    {0x46,0x49,0x49,0x49,0x31,0x00}, // S
    {0x01,0x01,0x7F,0x01,0x01,0x00}, // T
    {0x3F,0x40,0x40,0x40,0x3F,0x00}, // U
    {0x1F,0x20,0x40,0x20,0x1F,0x00}, // V
    {0x3F,0x40,0x38,0x40,0x3F,0x00}, // W
    {0x63,0x14,0x08,0x14,0x63,0x00}, // X
    {0x07,0x08,0x70,0x08,0x07,0x00}, // Y
    {0x61,0x51,0x49,0x45,0x43,0x00}, // Z
    {0x00,0x7F,0x41,0x41,0x00,0x00}, // [
    {0x02,0x04,0x08,0x10,0x20,0x00}, // backslash
    {0x00,0x41,0x41,0x7F,0x00,0x00}, // ]
    {0x04,0x02,0x01,0x02,0x04,0x00}, // ^
    {0x40,0x40,0x40,0x40,0x40,0x00}, // _
    {0x00,0x01,0x02,0x04,0x00,0x00}, // `
    {0x20,0x54,0x54,0x54,0x78,0x00}, // a
    {0x7F,0x48,0x44,0x44,0x38,0x00}, // b
    {0x38,0x44,0x44,0x44,0x20,0x00}, // c
    {0x38,0x44,0x44,0x48,0x7F,0x00}, // d
    {0x38,0x54,0x54,0x54,0x18,0x00}, // e
    {0x08,0x7E,0x09,0x01,0x02,0x00}, // f
    {0x0C,0x52,0x52,0x52,0x3E,0x00}, // g
    {0x7F,0x08,0x04,0x04,0x78,0x00}, // h
    {0x00,0x44,0x7D,0x40,0x00,0x00}, // i
    {0x20,0x40,0x44,0x3D,0x00,0x00}, // j
    {0x7F,0x10,0x28,0x44,0x00,0x00}, // k
    {0x00,0x41,0x7F,0x40,0x00,0x00}, // l
    {0x7C,0x04,0x18,0x04,0x78,0x00}, // m
    {0x7C,0x08,0x04,0x04,0x78,0x00}, // n
    {0x38,0x44,0x44,0x44,0x38,0x00}, // o
    {0x7C,0x14,0x14,0x14,0x08,0x00}, // p
    {0x08,0x14,0x14,0x18,0x7C,0x00}, // q
    {0x7C,0x08,0x04,0x04,0x08,0x00}, // r
    {0x48,0x54,0x54,0x54,0x20,0x00}, // s
    {0x04,0x3F,0x44,0x40,0x20,0x00}, // t
    {0x3C,0x40,0x40,0x20,0x7C,0x00}, // u
    {0x1C,0x20,0x40,0x20,0x1C,0x00}, // v
    {0x3C,0x40,0x30,0x40,0x3C,0x00}, // w
    {0x44,0x28,0x10,0x28,0x44,0x00}, // x
    {0x0C,0x50,0x50,0x50,0x3C,0x00}, // y
    {0x44,0x64,0x54,0x4C,0x44,0x00}, // z
    {0x00,0x08,0x36,0x41,0x00,0x00}, // {
    {0x00,0x00,0x7F,0x00,0x00,0x00}, // |
    {0x00,0x41,0x36,0x08,0x00,0x00}, // }
    {0x02,0x01,0x02,0x04,0x02,0x00}, // ~
};

void draw_char(int x, int y, char ch, uint16_t color) {
    if (ch < 32 || ch > 126) ch = 32;
    const uint8_t* glyph = font6x8[ch - 32];
    for (int row = 0; row < 8; ++row) {
        for (int col = 0; col < 6; ++col) {
            if (glyph[col] & (1 << row)) {
                draw_pixel(x + col, y + row, color);
            }
        }
    }
}

void draw_text(int x, int y, const std::string& text, uint16_t color, bool big) {
    if (big) {
        int scale = 2;
        for (char ch : text) {
            if (ch == '\n') { y += 8 * scale; x = 0; continue; }
            const uint8_t* glyph = font6x8[ch - 32];
            for (int row = 0; row < 8; ++row) {
                for (int col = 0; col < 6; ++col) {
                    if (glyph[col] & (1 << row)) {
                        fill_rect(x + col * scale, y + row * scale, scale, scale, color);
                    }
                }
            }
            x += 6 * scale;
        }
    } else {
        for (char ch : text) {
            if (ch == '\n') { y += 8; x = 0; continue; }
            draw_char(x, y, ch, color);
            x += 6;
        }
    }
}

void draw_text_centered(int y, const std::string& text, uint16_t color, bool big) {
    int width = text.length() * (big ? 12 : 6);
    int x = (DISPLAY_WIDTH - width) / 2;
    if (x < 0) x = 0;
    draw_text(x, y, text, color, big);
}

// ------------------------- Спрайт Ikaros -------------------------
void draw_ikaros(int x, int y) {
    static const uint16_t palette[] = {
        0x0000, 0xFFDF, 0xF9A0, 0x87E0, 0x2945, 0x0000, 0x8410, 0xFFB0,
        0x03E0, 0x6000, 0x4D6C, 0x0210, 0xE8A3, 0xFDB6, 0x07FF
    };
    const int W = IKAROS_W, H = IKAROS_H;
    for (int row = 0; row < H; ++row) {
        for (int col = 0; col < W; ++col) {
            uint8_t idx = ikaros_sprite[row][col];
            if (idx == 0) continue;
            uint16_t color = palette[idx % 15];
            draw_pixel(x + col, y + row, color);
        }
    }
}

// ------------------------- Инициализация и завершение -------------------------
bool init_display() {
    spi_fd = open("/dev/spidev0.0", O_RDWR);
    if (spi_fd < 0) {
        perror("Failed to open /dev/spidev0.0");
        return false;
    }
    if (ioctl(spi_fd, SPI_IOC_WR_MODE, &spi_mode) < 0 ||
        ioctl(spi_fd, SPI_IOC_WR_BITS_PER_WORD, &spi_bits) < 0 ||
        ioctl(spi_fd, SPI_IOC_WR_MAX_SPEED_HZ, &spi_speed) < 0) {
        perror("SPI config failed");
        close(spi_fd);
        spi_fd = -1;
        return false;
    }
    init_gpio_pins();
    st7735_init();
    draw_fill(0x0000);
    update_display();
    return true;
}

void cleanup_display() {
    if (spi_fd >= 0) {
        close(spi_fd);
        spi_fd = -1;
    }
    cleanup_gpio_pins();
}

// ------------------------- Глобальные переменные (extern) -------------------------
extern int g_port_scroll;
extern std::vector<WiFiNetwork> g_wifi_networks;
extern int g_wifi_selected;
extern int g_wifi_scroll;
extern std::string g_current_essid;
extern std::string g_capture_status;
extern int g_capture_anim_frame;

// ------------------------- Основная функция отрисовки -------------------------
#define COLOR_BG       0x0000
#define COLOR_TEXT     0xFFFF
#define COLOR_SELECTED 0x07FF
#define COLOR_HEADER   0xF9A0
#define COLOR_ACCENT   0x87E0

void render_frame(int selected) {
    draw_fill(COLOR_BG);
    switch (g_state) {
        case STATE_MENU: {
            draw_text_centered(0, "IKAROS", COLOR_HEADER, true);
            draw_line(0, 20, DISPLAY_WIDTH-1, 20, COLOR_TEXT);
            const int y_start = 28;
            const int item_height = 12;
            for (int i = 0; i < MENU_ITEMS; ++i) {
                int y = y_start + i * item_height;
                uint16_t color = (i == selected) ? COLOR_SELECTED : COLOR_TEXT;
                draw_text(10, y, MENU_NAMES[i], color, false);
            }
            break;
        }
        case STATE_WIFI_SELECT: {
            draw_text_centered(0, "WiFi", COLOR_HEADER, true);
            int y = 25;
            for (int i = g_wifi_scroll; i < (int)g_wifi_networks.size() && y < DISPLAY_HEIGHT-10; ++i) {
                uint16_t color = (i == g_wifi_selected) ? COLOR_SELECTED : COLOR_TEXT;
                std::string name = g_wifi_networks[i].essid.empty() ? "<hidden>" : g_wifi_networks[i].essid;
                draw_text(10, y, name, color, false);
                y += 10;
            }
            break;
        }
        case STATE_CAPTURING: {
            draw_text_centered(0, "Capturing", COLOR_HEADER, true);
            draw_text(10, 30, g_current_essid, COLOR_TEXT, false);
            draw_text(10, 50, g_capture_status, COLOR_TEXT, false);
            static int frame = 0;
            frame = (frame + 1) % 4;
            std::string anim = "|/-\\";
            draw_text(80, 70, std::string(1, anim[frame]), COLOR_ACCENT, false);
            break;
        }
        case STATE_CAPTURE_SUCCESS: {
            draw_text_centered(0, "SUCCESS!", COLOR_ACCENT, true);
            draw_text(10, 40, "Handshake captured", COLOR_TEXT, false);
            draw_text(10, 60, "Press 1 to continue", COLOR_TEXT, false);
            break;
        }
        case STATE_SCAN_RESULTS: {
            draw_text_centered(0, "Scan Results", COLOR_HEADER, true);
            const auto& devices = get_scan_results();
            if (!devices.empty()) {
                int idx = get_current_device_index();
                if (idx >= 0 && idx < (int)devices.size()) {
                    draw_text(10, 30, devices[idx].ip, COLOR_TEXT, false);
                    int y = 40;
                    const auto& ports = devices[idx].ports;
                    for (int i = g_port_scroll; i < (int)ports.size() && y < DISPLAY_HEIGHT-10; ++i) {
                        std::string line = ports[i].port + " " + ports[i].service;
                        draw_text(10, y, line, COLOR_TEXT, false);
                        y += 10;
                    }
                }
            } else {
                draw_text(10, 40, "No devices found", COLOR_TEXT, false);
            }
            break;
        }
        case STATE_FILE_MANAGER: {
            draw_text_centered(0, "File Manager", COLOR_HEADER, true);
            const auto& entries = g_file_manager.get_entries();
            int sel = g_file_manager.get_selected_index();
            int y = 28;
            for (int i = 0; i < (int)entries.size() && y < DISPLAY_HEIGHT-10; ++i) {
                uint16_t color = (i == sel) ? COLOR_SELECTED : COLOR_TEXT;
                std::string name = entries[i].name;
                if (entries[i].is_directory) name = "/" + name;
                draw_text(10, y, name, color, false);
                y += 10;
            }
            break;
        }
        case STATE_FILE_VIEWER: {
            draw_text_centered(0, "Viewer", COLOR_HEADER, true);
            const auto& lines = g_text_viewer.get_lines();
            int cur = g_text_viewer.get_current_line();
            int offset = g_text_viewer.get_current_offset();
            int y = 20;
            for (int i = cur; i < (int)lines.size() && y < DISPLAY_HEIGHT-10; ++i) {
                std::string line = lines[i];
                if ((int)line.length() > offset + TextViewer::VIEWER_WIDTH)
                    line = line.substr(offset, TextViewer::VIEWER_WIDTH);
                draw_text(2, y, line, COLOR_TEXT, false);
                y += 10;
            }
            break;
        }
        default:
            draw_text_centered(0, "Unknown", COLOR_TEXT, false);
            break;
    }
    update_display();
}

// ------------------------- Специализированные меню (для совместимости) -------------------------
void draw_networks_menu(const std::vector<WiFiNetwork>& networks,
                        int selected, int scroll_offset) {
    draw_fill(COLOR_BG);
    draw_text_centered(0, "WiFi Networks", COLOR_HEADER, true);
    int y = 25;
    for (int i = scroll_offset; i < (int)networks.size() && y < DISPLAY_HEIGHT-10; ++i) {
        uint16_t color = (i == selected) ? COLOR_SELECTED : COLOR_TEXT;
        std::string name = networks[i].essid.empty() ? "<hidden>" : networks[i].essid;
        draw_text(10, y, name, color, false);
        y += 10;
    }
    update_display();
}

void draw_decrypt_menu(int local_or_server) {
    draw_fill(COLOR_BG);
    draw_text_centered(0, "Decrypt", COLOR_HEADER, true);
    draw_text(10, 30, "1. Local", (local_or_server == 0) ? COLOR_SELECTED : COLOR_TEXT, false);
    draw_text(10, 45, "2. Server", (local_or_server == 1) ? COLOR_SELECTED : COLOR_TEXT, false);
    draw_text(10, 70, "Select with UP/DOWN", COLOR_TEXT, false);
    draw_text(10, 85, "Press ENTER", COLOR_TEXT, false);
    update_display();
}

void draw_file_manager() {
    // Используется render_frame для STATE_FILE_MANAGER, поэтому эта функция может быть пустой
}