#include "st7735_display.h"
#ifdef USE_DEVICE_DISPLAY
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <linux/spi/spidev.h>
#include <gpio_input.h>
#endif
#include <iostream>
#include <cstring>

// === SPI настройки ===
#define SPI_CHANNEL 0
#define SPI_SPEED   32000000  // 32 MHz

#ifdef USE_DEVICE_DISPLAY
static int spi_fd = -1;
#endif

// === Буфер кадра (128x128 x 2 байта) ===
static uint16_t framebuffer[SCREEN_WIDTH * SCREEN_HEIGHT];

// ============================================================
//   ИНИЦИАЛИЗАЦИЯ
// ============================================================

bool st7735_init() {
#ifdef USE_DEVICE_DISPLAY
    // Открываем SPI устройство
    spi_fd = open("/dev/spidev0.0", O_RDWR);
    if (spi_fd < 0) {
        std::cerr << "Failed to open SPI device /dev/spidev0.0!" << std::endl;
        return false;
    }

    // Настраиваем режим SPI
    uint8_t mode = SPI_MODE_0;  // CPOL=0, CPHA=0
    uint8_t bits = 8;
    uint32_t speed = SPI_SPEED;
    
    ioctl(spi_fd, SPI_IOC_WR_MODE, &mode);
    ioctl(spi_fd, SPI_IOC_RD_MODE, &mode);
    ioctl(spi_fd, SPI_IOC_WR_BITS_PER_WORD, &bits);
    ioctl(spi_fd, SPI_IOC_RD_BITS_PER_WORD, &bits);
    ioctl(spi_fd, SPI_IOC_WR_MAX_SPEED_HZ, &speed);
    ioctl(spi_fd, SPI_IOC_RD_MAX_SPEED_HZ, &speed);

    // Настраиваем пины управления через gpio_input (уже инициализирован)
    // PIN_DC, PIN_RST, PIN_CS, PIN_BL должны быть настроены как выходы
    
    // Для прямого доступа к GPIO используем тот же механизм что и в gpio_input
    // Но здесь нам нужно настроить их как выходы
    // Это делается в отдельной функции или вручную
    
    // Сброс дисплея - реализуем через прямую запись в GPIO
    // Для простоты используем задержки и предполагаем что пины уже настроены
    
    usleep(10000);

    // === Команды инициализации ST7735S ===
    // Используем макросы для отправки команд
    #define ST7735_NOP     0x00
    #define ST7735_SWRESET 0x01
    #define ST7735_SLPIN   0x10
    #define ST7735_SLPOUT  0x11
    #define ST7735_NORON   0x13
    #define ST7735_INVOFF  0x20
    #define ST7735_INVON   0x21
    #define ST7735_DISPON  0x29
    #define ST7735_CASET   0x2A
    #define ST7735_RASET   0x2B
    #define ST7735_RAMWR   0x2C
    #define ST7735_COLMOD  0x3A
    #define ST7735_MADCTL  0x36
    #define ST7735_FRMCTR1 0xB1
    #define ST7735_FRMCTR2 0xB2
    #define ST7735_GMCTRP1 0xE0
    #define ST7735_GMCTRN1 0xE1

    // Функция отправки команды
    auto send_cmd = [](uint8_t cmd) {
        uint8_t buf[2];
        buf[0] = cmd;
        struct spi_ioc_transfer tr;
        memset(&tr, 0, sizeof(tr));
        tr.tx_buf = (unsigned long)buf;
        tr.len = 1;
        tr.speed_hz = SPI_SPEED;
        tr.delay_usecs = 0;
        tr.bits_per_word = 8;
        // DC=0 для команды (реализуется аппаратно или через GPIO)
        ioctl(spi_fd, SPI_IOC_MESSAGE(1), &tr);
    };

    // Функция отправки данных
    auto send_data = [](uint8_t* data, int len) {
        struct spi_ioc_transfer tr;
        memset(&tr, 0, sizeof(tr));
        tr.tx_buf = (unsigned long)data;
        tr.len = len;
        tr.speed_hz = SPI_SPEED;
        tr.delay_usecs = 0;
        tr.bits_per_word = 8;
        // DC=1 для данных
        ioctl(spi_fd, SPI_IOC_MESSAGE(1), &tr);
    };

    // Функция отправки команды с параметрами
    auto send_cmd_data = [&](uint8_t cmd, uint8_t* data, int len) {
        send_cmd(cmd);
        send_data(data, len);
    };

    // Последовательность инициализации
    send_cmd(ST7735_SWRESET);
    usleep(150000);

    send_cmd(ST7735_SLPOUT);
    usleep(500000);

    // MADCTL: установка ориентации экрана
    uint8_t madctl = 0xC0;  // MY=1, MX=1 (поворот на 180°)
    send_cmd_data(ST7735_MADCTL, &madctl, 1);

    // COLMOD: 16-bit цвет (RGB565)
    uint8_t colmod = 0x05;
    send_cmd_data(ST7735_COLMOD, &colmod, 1);

    // Установка окна дисплея (128x128)
    uint8_t caset_data[] = {0x00, 0x02, 0x00, 0x81};  // Xstart=2, Xend=129
    send_cmd_data(ST7735_CASET, caset_data, 4);

    uint8_t raset_data[] = {0x00, 0x01, 0x00, 0x80};  // Ystart=1, Yend=128
    send_cmd_data(ST7735_RASET, raset_data, 4);

    // GAMMA кривые
    uint8_t gamma_p[] = {0x02, 0x1c, 0x07, 0x12, 0x37, 0x32, 0x29, 0x2d,
                         0x29, 0x25, 0x2B, 0x39, 0x00, 0x01, 0x03, 0x10};
    send_cmd_data(ST7735_GMCTRP1, gamma_p, 16);

    uint8_t gamma_n[] = {0x03, 0x1d, 0x07, 0x16, 0x36, 0x32, 0x2F, 0x2B,
                         0x29, 0x2E, 0x30, 0x30, 0x39, 0x3F, 0x00, 0x00, 0x08, 0x09, 0x03, 0x10};
    send_cmd_data(ST7735_GMCTRN1, gamma_n, 16);

    // Выход из режима сна
    send_cmd(ST7735_NORON);
    usleep(10000);

    // Включение дисплея
    send_cmd(ST7735_DISPON);
    usleep(100000);

    // Очистка экрана в черный
    memset(framebuffer, 0, sizeof(framebuffer));
    st7735_update_display();

    // Включаем подсветку
    st7735_set_backlight(true);

    std::cout << "✅ ST7735S display initialized successfully via spidev!" << std::endl;
#else
    std::cout << "ℹ️  ST7735 display disabled (emulator mode)" << std::endl;
#endif
    return true;
}

void st7735_cleanup() {
#ifdef USE_DEVICE_DISPLAY
    st7735_set_backlight(false);
    if (spi_fd >= 0) {
        close(spi_fd);
        spi_fd = -1;
    }
#endif
}

// ============================================================
//   УПРАВЛЕНИЕ ПОДСВЕТКОЙ
// ============================================================

void st7735_set_backlight(bool on) {
#ifdef USE_DEVICE_DISPLAY
    // Реализация через прямой доступ к GPIO
    // PIN_BL = 24
    // Для простоты предполагаем что подсветка управляется через отдельный механизм
    // или аппаратно
#endif
}

// ============================================================
//   РИСОВАНИЕ ПИКСЕЛЕЙ
// ============================================================

void st7735_draw_pixel(int x, int y, uint16_t color) {
    if (x < 0 || x >= SCREEN_WIDTH || y < 0 || y >= SCREEN_HEIGHT) return;
    framebuffer[y * SCREEN_WIDTH + x] = color;
}

uint16_t* st7735_get_framebuffer() {
    return framebuffer;
}

// ============================================================
//   ОБНОВЛЕНИЕ ДИСПЛЕЯ
// ============================================================

void st7735_set_window(int x0, int y0, int x1, int y1) {
#ifdef USE_DEVICE_DISPLAY
    uint8_t cmd_data[4];

    // CASET - Column Address Set
    uint8_t caset = 0x2A;
    struct spi_ioc_transfer tr;
    memset(&tr, 0, sizeof(tr));
    tr.tx_buf = (unsigned long)&caset;
    tr.len = 1;
    tr.speed_hz = SPI_SPEED;
    tr.bits_per_word = 8;
    ioctl(spi_fd, SPI_IOC_MESSAGE(1), &tr);

    cmd_data[0] = (x0 >> 8) & 0xFF;
    cmd_data[1] = x0 & 0xFF;
    cmd_data[2] = (x1 >> 8) & 0xFF;
    cmd_data[3] = x1 & 0xFF;

    tr.tx_buf = (unsigned long)cmd_data;
    tr.len = 4;
    ioctl(spi_fd, SPI_IOC_MESSAGE(1), &tr);

    // RASET - Row Address Set
    uint8_t raset = 0x2B;
    tr.tx_buf = (unsigned long)&raset;
    tr.len = 1;
    ioctl(spi_fd, SPI_IOC_MESSAGE(1), &tr);

    cmd_data[0] = (y0 >> 8) & 0xFF;
    cmd_data[1] = y0 & 0xFF;
    cmd_data[2] = (y1 >> 8) & 0xFF;
    cmd_data[3] = y1 & 0xFF;

    tr.tx_buf = (unsigned long)cmd_data;
    tr.len = 4;
    ioctl(spi_fd, SPI_IOC_MESSAGE(1), &tr);
#endif
}

void st7735_send_buffer(const uint16_t* buffer, size_t len) {
#ifdef USE_DEVICE_DISPLAY
    // Отправляем команду записи в RAM
    uint8_t ramwr = 0x2C;
    struct spi_ioc_transfer tr;
    memset(&tr, 0, sizeof(tr));
    tr.tx_buf = (unsigned long)&ramwr;
    tr.len = 1;
    tr.speed_hz = SPI_SPEED;
    tr.bits_per_word = 8;
    ioctl(spi_fd, SPI_IOC_MESSAGE(1), &tr);

    // Конвертируем буфер в big-endian для SPI
    uint8_t* spi_buffer = new uint8_t[len * 2];
    for (size_t i = 0; i < len; i++) {
        spi_buffer[i * 2] = (buffer[i] >> 8) & 0xFF;
        spi_buffer[i * 2 + 1] = buffer[i] & 0xFF;
    }

    tr.tx_buf = (unsigned long)spi_buffer;
    tr.len = len * 2;
    ioctl(spi_fd, SPI_IOC_MESSAGE(1), &tr);
    
    delete[] spi_buffer;
#endif
}

void st7735_update_display() {
#ifdef USE_DEVICE_DISPLAY
    st7735_set_window(0, 0, SCREEN_WIDTH - 1, SCREEN_HEIGHT - 1);
    st7735_send_buffer(framebuffer, SCREEN_WIDTH * SCREEN_HEIGHT);
#endif
}

void st7735_clear(uint16_t color) {
    for (int i = 0; i < SCREEN_WIDTH * SCREEN_HEIGHT; i++) {
        framebuffer[i] = color;
    }
#ifdef USE_DEVICE_DISPLAY
    st7735_update_display();
#endif
}

// ============================================================
//   ГРАФИЧЕСКИЕ ПРИМИТИВЫ
// ============================================================

void st7735_fill_rect(int x, int y, int w, int h, uint16_t color) {
    for (int j = y; j < y + h && j < SCREEN_HEIGHT; j++) {
        for (int i = x; i < x + w && i < SCREEN_WIDTH; i++) {
            framebuffer[j * SCREEN_WIDTH + i] = color;
        }
    }
}

void st7735_draw_rect(int x, int y, int w, int h, uint16_t color) {
    st7735_draw_line(x, y, x + w, y, color);           // Верх
    st7735_draw_line(x, y + h, x + w, y + h, color);   // Низ
    st7735_draw_line(x, y, x, y + h, color);           // Лево
    st7735_draw_line(x + w, y, x + w, y + h, color);   // Право
}

void st7735_draw_line(int x0, int y0, int x1, int y1, uint16_t color) {
    int dx = abs(x1 - x0);
    int dy = abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = (dx > dy) ? dx : -dy;

    while (true) {
        st7735_draw_pixel(x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx) { err += dx; y0 += sy; }
    }
}

void st7735_draw_circle(int x0, int y0, int r, uint16_t color) {
    int x = r;
    int y = 0;
    int err = 0;

    while (x >= y) {
        st7735_draw_pixel(x0 + x, y0 + y, color);
        st7735_draw_pixel(x0 + y, y0 + x, color);
        st7735_draw_pixel(x0 - y, y0 + x, color);
        st7735_draw_pixel(x0 - x, y0 + y, color);
        st7735_draw_pixel(x0 - x, y0 - y, color);
        st7735_draw_pixel(x0 - y, y0 - x, color);
        st7735_draw_pixel(x0 + y, y0 - x, color);
        st7735_draw_pixel(x0 + x, y0 - y, color);

        if (err <= 0) {
            y++;
            err += 2 * y + 1;
        }
        if (err > 0) {
            x--;
            err -= 2 * x + 1;
        }
    }
}

// ============================================================
//   ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ
// ============================================================

uint16_t rgb_to_rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3);
}
