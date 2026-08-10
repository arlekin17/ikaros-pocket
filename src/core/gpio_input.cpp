#include "core/gpio_input.h"

#include <iostream>
#include <fstream>
#include <string>
#include <chrono>
#include <filesystem>
#include <fcntl.h>
#include <unistd.h>
#include <cstring>
#include <cerrno>

namespace {

// ============================================================
//   ПИНЫ WAVESHARE 1.44" LCD HAT
constexpr int GPIO_BASE = 512;

constexpr int PIN_JOY_UP    = GPIO_BASE + 6;
constexpr int PIN_JOY_DOWN  = GPIO_BASE + 19;
constexpr int PIN_JOY_LEFT  = GPIO_BASE + 5;
constexpr int PIN_JOY_RIGHT = GPIO_BASE + 26;
constexpr int PIN_JOY_PRESS = GPIO_BASE + 13;
constexpr int PIN_KEY1      = GPIO_BASE + 21;
constexpr int PIN_KEY2      = GPIO_BASE + 20;
constexpr int PIN_KEY3      = GPIO_BASE + 16;
const int PINS[] = {
    PIN_JOY_UP,
    PIN_JOY_DOWN,
    PIN_JOY_LEFT,
    PIN_JOY_RIGHT,
    PIN_JOY_PRESS,
    PIN_KEY1,
    PIN_KEY2,
    PIN_KEY3
};

constexpr int NUM_PINS = 8;

// ============================================================
//   НАСТРОЙКИ ПОВТОРА / АНТИДРЕБЕЗГА
// ============================================================

constexpr int DEBOUNCE_MS       = 20;
constexpr int INITIAL_REPEAT_MS = 450;
constexpr int REPEAT_MS         = 220;

// ============================================================
//   СОСТОЯНИЕ КНОПОК
// ============================================================

struct ButtonState {
    bool pressed = false;
    bool last_raw = true; // true = кнопка отпущена
    int fd = -1;

    std::chrono::steady_clock::time_point last_change{};
    std::chrono::steady_clock::time_point next_repeat{};
};

ButtonState states[NUM_PINS];
bool owned[NUM_PINS] = {};

using clock = std::chrono::steady_clock;

int elapsed_ms(clock::time_point t) {
    return static_cast<int>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            clock::now() - t
        ).count()
    );
}

InputKey pin_to_key(int pin) {
    switch (pin) {
        case PIN_JOY_UP:    return InputKey::Up;
        case PIN_JOY_DOWN:  return InputKey::Down;
        case PIN_JOY_LEFT:  return InputKey::Left;
        case PIN_JOY_RIGHT: return InputKey::Right;
        case PIN_JOY_PRESS: return InputKey::Enter;
        case PIN_KEY1:      return InputKey::Key1;
        case PIN_KEY2:      return InputKey::Key2;
        case PIN_KEY3:      return InputKey::Key3;
        default:            return InputKey::None;
    }
}

bool write_sysfs(const std::string& path, const std::string& value) {
    std::ofstream file(path);

    if (!file.is_open()) {
        std::cerr << "[GPIO] Cannot open " << path << std::endl;
        return false;
    }

    file << value;
    file.close();

    if (file.fail()) {
        std::cerr << "[GPIO] Failed to write to " << path << std::endl;
        return false;
    }

    return true;
}

int read_value(int fd) {
    if (fd < 0) {
        return -1;
    }

    char buf[2] = {0, 0};

    if (lseek(fd, 0, SEEK_SET) < 0) {
        return -1;
    }

    ssize_t n = read(fd, buf, sizeof(buf));

    if (n <= 0) {
        return -1;
    }

    // Активный низкий уровень:
    // 0 = нажато
    // 1 = отпущено
    return (buf[0] == '0') ? 0 : 1;
}

} // namespace

// ============================================================
//   ИНИЦИАЛИЗАЦИЯ
// ============================================================

bool init_gpio_input() {
    std::error_code ec;

    if (!std::filesystem::exists("/sys/class/gpio", ec)) {
        std::cerr << "[GPIO] /sys/class/gpio not found, GPIO input disabled"
                  << std::endl;
        return false;
    }

    bool ok = true;

    for (int i = 0; i < NUM_PINS; i++) {
        std::string pin_str = std::to_string(PINS[i]);
        std::string gpio_dir = "/sys/class/gpio/gpio" + pin_str;

        if (!std::filesystem::exists(gpio_dir, ec)) {
            if (!write_sysfs("/sys/class/gpio/export", pin_str)) {
                std::cerr << "[GPIO] Failed to export pin " << pin_str
                          << std::endl;
                ok = false;
                continue;
            }

            owned[i] = true;
            usleep(50000);
        }

        if (!write_sysfs(gpio_dir + "/direction", "in")) {
            std::cerr << "[GPIO] Failed to set direction for pin "
                      << pin_str << std::endl;
            ok = false;
        }

        std::string value_path = gpio_dir + "/value";
        int fd = open(value_path.c_str(), O_RDONLY);

        if (fd < 0) {
            std::cerr << "[GPIO] Failed to open " << value_path
                      << ": " << strerror(errno) << std::endl;
            ok = false;
        }

        states[i].fd = fd;
        states[i].pressed = false;
        states[i].last_raw = true;
        states[i].last_change = clock::now();
        states[i].next_repeat = states[i].last_change;
    }

    if (ok) {
        std::cout << "[GPIO] Input initialized" << std::endl;
    } else {
        std::cerr << "[GPIO] Input initialized with errors" << std::endl;
    }

    return ok;
}

// ============================================================
//   ОЧИСТКА
// ============================================================

void cleanup_gpio_input() {
    for (int i = 0; i < NUM_PINS; i++) {
        if (states[i].fd >= 0) {
            close(states[i].fd);
            states[i].fd = -1;
        }

        if (owned[i]) {
            write_sysfs(
                "/sys/class/gpio/unexport",
                std::to_string(PINS[i])
            );

            owned[i] = false;
        }
    }
}

// ============================================================
//   ОПРОС КНОПОК
// ============================================================

InputKey poll_gpio_buttons() {
    auto now = clock::now();

    for (int i = 0; i < NUM_PINS; i++) {
        int value = read_value(states[i].fd);

        if (value < 0) {
            continue;
        }

        bool raw_pressed = (value == 0);

        if (raw_pressed != states[i].last_raw) {
            states[i].last_raw = raw_pressed;
            states[i].last_change = now;
            continue;
        }

        if (elapsed_ms(states[i].last_change) < DEBOUNCE_MS) {
            continue;
        }

        if (raw_pressed && !states[i].pressed) {
            states[i].pressed = true;
            states[i].next_repeat =
                now + std::chrono::milliseconds(INITIAL_REPEAT_MS);

            return pin_to_key(PINS[i]);
        }

        if (!raw_pressed && states[i].pressed) {
            states[i].pressed = false;
            continue;
        }

        if (raw_pressed && states[i].pressed && now >= states[i].next_repeat) {
            states[i].next_repeat +=
                std::chrono::milliseconds(REPEAT_MS);

            return pin_to_key(PINS[i]);
        }
    }

    return InputKey::None;
}
