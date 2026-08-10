#include "st7735.h"
#include "font5x7.h"

#include <linux/spi/spidev.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <unistd.h>

#include <cstring>
#include <iostream>
#include <vector>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>
#include <initializer_list>

namespace {

// ------------------------------------------------------------
// Waveshare 1.44" pins
// ------------------------------------------------------------
constexpr int GPIO_BASE = 512;

constexpr int LCD_RST_PIN = GPIO_BASE + 27;
constexpr int LCD_DC_PIN  = GPIO_BASE + 25;
constexpr int LCD_BL_PIN  = GPIO_BASE + 24;
// ST7735S 128x128 offsets
// ------------------------------------------------------------
// Для ориентации MADCTL=0x68 обычно подходит X=1, Y=2.
// Если изображение смещено, попробуй X=2, Y=1.
//
constexpr uint16_t X_OFFSET = 1;
constexpr uint16_t Y_OFFSET = 2;

constexpr uint32_t SPI_SPEED = 9000000;
constexpr size_t SPI_CHUNK_SIZE = 4096;

int spi_fd = -1;

int dc_fd = -1;
int rst_fd = -1;
int bl_fd = -1;

bool owned_dc = false;
bool owned_rst = false;
bool owned_bl = false;

std::vector<uint8_t> framebuffer;

// ------------------------------------------------------------
// sysfs helpers
// ------------------------------------------------------------

bool write_sysfs(const std::string& path, const std::string& value) {
    std::ofstream file(path);

    if (!file.is_open()) {
        std::cerr << "[ST7735] Cannot open " << path << std::endl;
        return false;
    }

    file << value;
    file.close();

    if (file.fail()) {
        std::cerr << "[ST7735] Failed to write to " << path << std::endl;
        return false;
    }

    return true;
}

int export_gpio(int pin, bool& owned) {
    std::string pin_str = std::to_string(pin);
    std::string gpio_dir = "/sys/class/gpio/gpio" + pin_str;

    std::error_code ec;

    if (!std::filesystem::exists(gpio_dir, ec)) {
        if (!write_sysfs("/sys/class/gpio/export", pin_str)) {
            return -1;
        }

        owned = true;
        usleep(50000);
    }

    write_sysfs(gpio_dir + "/direction", "out");

    std::string value_path = gpio_dir + "/value";
    int fd = open(value_path.c_str(), O_RDWR);

    if (fd < 0) {
        std::cerr << "[ST7735] Cannot open " << value_path << std::endl;
        return -1;
    }

    return fd;
}

bool gpio_write(int fd, bool high) {
    if (fd < 0) {
        return false;
    }

    char value = high ? '1' : '0';

    return pwrite(fd, &value, 1, 0) == 1;
}

void unexport_gpio(int pin, int& fd, bool owned) {
    if (fd >= 0) {
        close(fd);
        fd = -1;
    }

    if (owned) {
        write_sysfs("/sys/class/gpio/unexport", std::to_string(pin));
        owned = false;
    }
}

// ------------------------------------------------------------
// SPI helpers
// ------------------------------------------------------------

bool spi_transfer(const uint8_t* data, size_t length) {
    if (spi_fd < 0 || data == nullptr || length == 0) {
        return false;
    }

    struct spi_ioc_transfer transfer;
    memset(&transfer, 0, sizeof(transfer));

    transfer.tx_buf = reinterpret_cast<unsigned long>(data);
    transfer.rx_buf = 0;
    transfer.len = static_cast<uint32_t>(length);
    transfer.speed_hz = SPI_SPEED;
    transfer.delay_usecs = 0;
    transfer.bits_per_word = 8;

    int result = ioctl(spi_fd, SPI_IOC_MESSAGE(1), &transfer);

    return result == static_cast<int>(length);
}

bool spi_write_data(const uint8_t* data, size_t length) {
    size_t offset = 0;

    while (offset < length) {
        size_t chunk = std::min(SPI_CHUNK_SIZE, length - offset);

        if (!spi_transfer(data + offset, chunk)) {
            return false;
        }

        offset += chunk;
    }

    return true;
}

bool spi_init() {
    spi_fd = open("/dev/spidev0.0", O_RDWR);

    if (spi_fd < 0) {
        std::cerr << "[ST7735] Cannot open /dev/spidev0.0" << std::endl;
        return false;
    }

    uint8_t mode = 0;
    uint8_t bits = 8;
    uint32_t speed = SPI_SPEED;

    if (ioctl(spi_fd, SPI_IOC_WR_MODE, &mode) < 0) {
        std::cerr << "[ST7735] Cannot set SPI mode" << std::endl;
        return false;
    }

    if (ioctl(spi_fd, SPI_IOC_WR_BITS_PER_WORD, &bits) < 0) {
        std::cerr << "[ST7735] Cannot set SPI bits per word" << std::endl;
        return false;
    }

    if (ioctl(spi_fd, SPI_IOC_WR_MAX_SPEED_HZ, &speed) < 0) {
        std::cerr << "[ST7735] Cannot set SPI speed" << std::endl;
        return false;
    }

    return true;
}

// ------------------------------------------------------------
// Low-level LCD write
// ------------------------------------------------------------

void write_command(uint8_t cmd) {
    gpio_write(dc_fd, false);
    spi_transfer(&cmd, 1);
}

void write_data8(uint8_t data) {
    gpio_write(dc_fd, true);
    spi_transfer(&data, 1);
}

void write_cmd_data(uint8_t cmd, std::initializer_list<uint8_t> data) {
    write_command(cmd);

    for (uint8_t value : data) {
        write_data8(value);
    }
}

void hardware_reset() {
    gpio_write(rst_fd, true);
    usleep(100000);

    gpio_write(rst_fd, false);
    usleep(100000);

    gpio_write(rst_fd, true);
    usleep(100000);
}

void init_registers_st7735() {
    // Frame rate
    write_cmd_data(0xB1, {0x01, 0x2C, 0x2D});
    write_cmd_data(0xB2, {0x01, 0x2C, 0x2D});
    write_cmd_data(0xB3, {0x01, 0x2C, 0x2D,
                          0x01, 0x2C, 0x2D});

    // Column inversion
    write_cmd_data(0xB4, {0x07});

    // Power sequence
    write_cmd_data(0xC0, {0xA2, 0x02, 0x84});
    write_cmd_data(0xC1, {0xC5});
    write_cmd_data(0xC2, {0x0A, 0x00});
    write_cmd_data(0xC3, {0x8A, 0x2A});
    write_cmd_data(0xC4, {0x8A, 0xEE});
    write_cmd_data(0xC5, {0x0E}); // VCOM

    // Gamma
    write_cmd_data(0xE0, {
        0x0F, 0x1A, 0x0F, 0x18,
        0x2F, 0x28, 0x20, 0x22,
        0x1F, 0x1B, 0x23, 0x37,
        0x00, 0x07, 0x02, 0x10
    });

    write_cmd_data(0xE1, {
        0x0F, 0x1B, 0x0F, 0x17,
        0x33, 0x2C, 0x29, 0x2E,
        0x30, 0x30, 0x39, 0x3F,
        0x00, 0x07, 0x03, 0x10
    });

    // Enable test command
    write_cmd_data(0xF0, {0x01});

    // Disable RAM power save
    write_cmd_data(0xF6, {0x00});

    // 65k color mode
    write_cmd_data(0x3A, {0x05});

    // Memory data access control
    // 0x68 соответствует ориентиру из Waveshare Python-драйвера.
    write_command(0x36);
    write_data8(0x68);
}

void set_window(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1) {
    x0 += X_OFFSET;
    x1 += X_OFFSET;

    y0 += Y_OFFSET;
    y1 += Y_OFFSET;

    // Column address set
    write_command(0x2A);
    write_data8(x0 >> 8);
    write_data8(x0 & 0xFF);
    write_data8(x1 >> 8);
    write_data8(x1 & 0xFF);

    // Row address set
    write_command(0x2B);
    write_data8(y0 >> 8);
    write_data8(y0 & 0xFF);
    write_data8(y1 >> 8);
    write_data8(y1 & 0xFF);

    // Memory write
    write_command(0x2C);
}

// ------------------------------------------------------------
// Framebuffer helpers
// ------------------------------------------------------------

inline void put_pixel_unchecked(int x, int y, uint16_t color) {
    size_t index = (static_cast<size_t>(y) * lcd::WIDTH + x) * 2;

    framebuffer[index + 0] = static_cast<uint8_t>(color >> 8);
    framebuffer[index + 1] = static_cast<uint8_t>(color & 0xFF);
}

char normalize_char(char c) {
    if (c >= 'a' && c <= 'z') {
        c = static_cast<char>(c - 'a' + 'A');
    }

    if (c < FONT_FIRST || c > FONT_LAST) {
        c = '?';
    }

    return c;
}

} // namespace

namespace lcd {

bool init() {
    framebuffer.assign(WIDTH * HEIGHT * 2, 0x00);

    if (!spi_init()) {
        return false;
    }

    dc_fd = export_gpio(LCD_DC_PIN, owned_dc);
    rst_fd = export_gpio(LCD_RST_PIN, owned_rst);
    bl_fd = export_gpio(LCD_BL_PIN, owned_bl);

    if (dc_fd < 0 || rst_fd < 0 || bl_fd < 0) {
        cleanup();
        return false;
    }

    gpio_write(bl_fd, false);
    gpio_write(dc_fd, false);
    gpio_write(rst_fd, true);

    hardware_reset();
    init_registers_st7735();

    usleep(200000);

    // Sleep out
    write_command(0x11);
    usleep(120000);

    // Display on
    write_command(0x29);
    usleep(100000);

    // Backlight on
    gpio_write(bl_fd, true);

    clear(0x0000);
    flush();

    std::cout << "[ST7735] Display initialized" << std::endl;

    return true;
}

void cleanup() {
    unexport_gpio(LCD_DC_PIN, dc_fd, owned_dc);
    unexport_gpio(LCD_RST_PIN, rst_fd, owned_rst);
    unexport_gpio(LCD_BL_PIN, bl_fd, owned_bl);

    if (spi_fd >= 0) {
        close(spi_fd);
        spi_fd = -1;
    }
}

void clear(uint16_t color) {
    uint8_t hi = static_cast<uint8_t>(color >> 8);
    uint8_t lo = static_cast<uint8_t>(color & 0xFF);

    for (size_t i = 0; i < framebuffer.size(); i += 2) {
        framebuffer[i + 0] = hi;
        framebuffer[i + 1] = lo;
    }
}

void flush() {
    set_window(0, 0, WIDTH - 1, HEIGHT - 1);

    gpio_write(dc_fd, true);
    spi_write_data(framebuffer.data(), framebuffer.size());
}

void draw_pixel(int x, int y, uint16_t color) {
    if (x < 0 || y < 0 || x >= WIDTH || y >= HEIGHT) {
        return;
    }

    put_pixel_unchecked(x, y, color);
}

void fill_rect(int x, int y, int w, int h, uint16_t color) {
    if (w <= 0 || h <= 0) {
        return;
    }

    int x0 = std::max(0, x);
    int y0 = std::max(0, y);

    int x1 = std::min(WIDTH - 1, x + w - 1);
    int y1 = std::min(HEIGHT - 1, y + h - 1);

    if (x0 > x1 || y0 > y1) {
        return;
    }

    for (int yy = y0; yy <= y1; ++yy) {
        for (int xx = x0; xx <= x1; ++xx) {
            put_pixel_unchecked(xx, yy, color);
        }
    }
}

void draw_text(
    int x,
    int y,
    const std::string& text,
    uint16_t fg,
    uint16_t bg
) {
    if (y >= HEIGHT || y + FONT_HEIGHT <= 0) {
        return;
    }

    int cursor_x = x;
    size_t i = 0;

    while (i < text.size() && cursor_x < WIDTH) {
        unsigned char c = static_cast<unsigned char>(text[i]);

        // ASCII символ
        if (c < 0x80) {
            if (cursor_x >= WIDTH) break;

            char ch = static_cast<char>(c);
            if (ch >= 'a' && ch <= 'z') {
                ch = static_cast<char>(ch - 'a' + 'A');
            }

            int font_index = -1;
            const uint8_t* glyph = nullptr;

            if (ch >= FONT_FIRST && ch <= FONT_LAST) {
                font_index = static_cast<int>(ch - FONT_FIRST) * FONT_WIDTH;
                glyph = &FONT5X7[font_index];
            }

            if (glyph) {
                for (int col = 0; col < FONT_WIDTH; ++col) {
                    uint8_t bits = glyph[col];

                    for (int row = 0; row < FONT_HEIGHT; ++row) {
                        int px = cursor_x + col;
                        int py = y + row;

                        if (px < 0 || px >= WIDTH || py < 0 || py >= HEIGHT) {
                            continue;
                        }

                        bool pixel_on = bits & (1 << row);
                        put_pixel_unchecked(px, py, pixel_on ? fg : bg);
                    }
                }

                // Промежуток между символами
                if (cursor_x + FONT_WIDTH < WIDTH) {
                    for (int row = 0; row < FONT_HEIGHT; ++row) {
                        int px = cursor_x + FONT_WIDTH;
                        int py = y + row;

                        if (px >= 0 && px < WIDTH && py >= 0 && py < HEIGHT) {
                            put_pixel_unchecked(px, py, bg);
                        }
                    }
                }

                cursor_x += FONT_ADVANCE;
            }

            i += 1;
            continue;
        }

        // UTF-8: 2 байта (U+0080..U+07FF) - кириллица
        if ((c & 0xE0) == 0xC0 && i + 1 < text.size()) {
            unsigned char c2 = static_cast<unsigned char>(text[i + 1]);

            if ((c2 & 0xC0) == 0x80) {
                uint32_t codepoint = ((c & 0x1F) << 6) | (c2 & 0x3F);

                int font_index = -1;
                const uint8_t* glyph = nullptr;

                // Кириллица А-Я (U+0410..U+042F)
                if (codepoint >= CYRILLIC_UPPER_START && codepoint <= CYRILLIC_UPPER_END) {
                    int offset = codepoint - CYRILLIC_UPPER_START;
                    font_index = (91 + offset) * FONT_WIDTH; // 91 = после 'Z'
                    glyph = &FONT5X7[font_index];
                }
                // Кириллица а-я (U+0430..U+044F)
                else if (codepoint >= CYRILLIC_LOWER_START && codepoint <= CYRILLIC_LOWER_END) {
                    int offset = codepoint - CYRILLIC_LOWER_START;
                    font_index = (91 + 32 + offset) * FONT_WIDTH; // после А-Я
                    glyph = &FONT5X7[font_index];
                }
                // Ё (U+0401)
                else if (codepoint == CYRILLIC_YO_UPPER) {
                    glyph = FONT_YO_UPPER;
                }
                // ё (U+0451)
                else if (codepoint == CYRILLIC_YO_LOWER) {
                    glyph = FONT_YO_LOWER;
                }

                if (glyph) {
                    for (int col = 0; col < FONT_WIDTH; ++col) {
                        uint8_t bits = glyph[col];

                        for (int row = 0; row < FONT_HEIGHT; ++row) {
                            int px = cursor_x + col;
                            int py = y + row;

                            if (px < 0 || px >= WIDTH || py < 0 || py >= HEIGHT) {
                                continue;
                            }

                            bool pixel_on = bits & (1 << row);
                            put_pixel_unchecked(px, py, pixel_on ? fg : bg);
                        }
                    }

                    if (cursor_x + FONT_WIDTH < WIDTH) {
                        for (int row = 0; row < FONT_HEIGHT; ++row) {
                            int px = cursor_x + FONT_WIDTH;
                            int py = y + row;

                            if (px >= 0 && px < WIDTH && py >= 0 && py < HEIGHT) {
                                put_pixel_unchecked(px, py, bg);
                            }
                        }
                    }

                    cursor_x += FONT_ADVANCE;
                }

                i += 2;
                continue;
            }
        }

        // UTF-8: 3 байта (U+0800..U+FFFF) - пропускаем
        if ((c & 0xF0) == 0xE0 && i + 2 < text.size()) {
            i += 3;
            continue;
        }

        // UTF-8: 4 байта (U+10000..U+10FFFF) - пропускаем
        if ((c & 0xF8) == 0xF0 && i + 3 < text.size()) {
            i += 4;
            continue;
        }

        // Неизвестный символ
        i += 1;
    }
}
int text_width(const std::string& text) {
    if (text.empty()) {
        return 0;
    }

    return static_cast<int>(text.size()) * FONT_ADVANCE;
}

} // namespace lcd
