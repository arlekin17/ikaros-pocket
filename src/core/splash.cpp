// src/core/splash.cpp

#include "splash.h"
#include "ui/st7735.h"
#include "core/gpio_input.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <chrono>
#include <thread>
#include <iostream>

void show_splash_screen() {
    const char* home = std::getenv("HOME");

    const std::string candidates[] = {
        "splash.png",
        home ? std::string(home) + "/splash.png" : "",
        home ? std::string(home) + "/ikaros-pocket/splash.png" : ""
    };

    std::string path;

    for (const auto& c : candidates) {
        if (!c.empty() && std::filesystem::exists(c)) {
            path = c;
            break;
        }
    }

    if (path.empty()) {
        std::cerr << "[SPLASH] splash.png not found" << std::endl;
        return;
    }

    int w = 0, h = 0, comp = 0;

    unsigned char* data = stbi_load(path.c_str(), &w, &h, &comp, 3);

    if (!data) {
        std::cerr << "[SPLASH] Failed to decode " << path
        << ": " << stbi_failure_reason() << std::endl;
        return;
    }

    // Центрируем, если размер отличается от 128x128
    int ox = (lcd::WIDTH - w) / 2;
    int oy = (lcd::HEIGHT - h) / 2;

    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            const unsigned char* p = &data[(y * w + x) * 3];

            uint16_t c =
            ((p[0] & 0xF8) << 8) |
            ((p[1] & 0xFC) << 3) |
            (p[2] >> 3);

            lcd::draw_pixel(ox + x, oy + y, c);
        }
    }

    stbi_image_free(data);

    lcd::flush();

    std::cout << "[SPLASH] Shown: " << path << std::endl;

    // Держим 2.5 секунды, любая кнопка пропускает
    auto start = std::chrono::steady_clock::now();

    while (std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - start).count() < 2500) {

        if (poll_gpio_buttons() != InputKey::None) {
            break;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
}
