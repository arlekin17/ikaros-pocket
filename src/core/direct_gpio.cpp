#include "direct_gpio.h"

#ifdef USE_DEVICE_DISPLAY

#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <iostream>

static int gpio_fd = -1;
static volatile uint32_t *gpio_map = NULL;

// Смещения регистров GPIO для Raspberry Pi
#define BCM2708_PERI_BASE    0x20000000  // Для Pi Zero
#define GPIO_BASE            (BCM2708_PERI_BASE + 0x200000)
#define GPIO_BLOCK_SIZE      4096

#define INP_GPIO(g) *(gpio_map+((g)/10)) &= ~(7<<(((g)%10)*3))
#define OUT_GPIO(g) *(gpio_map+((g)/10)) |= (1<<(((g)%10)*3))
#define SET_GPIO(g) *(gpio_map+((7)<<2)) = (1<<(g))
#define CLR_GPIO(g) *(gpio_map+((10)<<2)) = (1<<(g))
#define GET_GPIO(g) (*(gpio_map+((g)/10))>>(((g)%10)*3))&7

bool direct_gpio_init() {
    gpio_fd = open("/dev/gpiomem", O_RDWR | O_SYNC);
    if (gpio_fd < 0) {
        std::cerr << "Failed to open /dev/gpiomem! Try running as root." << std::endl;
        return false;
    }

    gpio_map = (uint32_t *)mmap(NULL, GPIO_BLOCK_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, gpio_fd, 0);
    if (gpio_map == MAP_FAILED) {
        std::cerr << "Failed to mmap GPIO!" << std::endl;
        close(gpio_fd);
        return false;
    }

    return true;
}

void direct_gpio_cleanup() {
    if (gpio_map != NULL && gpio_map != MAP_FAILED) {
        munmap((void*)gpio_map, GPIO_BLOCK_SIZE);
    }
    if (gpio_fd >= 0) {
        close(gpio_fd);
    }
}

void gpio_set_output(int gpio) {
    if (gpio_map != NULL) {
        INP_GPIO(gpio);
        OUT_GPIO(gpio);
    }
}

void gpio_set_input(int gpio) {
    if (gpio_map != NULL) {
        INP_GPIO(gpio);
    }
}

void gpio_write(int gpio, int value) {
    if (gpio_map != NULL) {
        if (value) {
            SET_GPIO(gpio);
        } else {
            CLR_GPIO(gpio);
        }
    }
}

int gpio_read_pin(int gpio) {
    if (gpio_map != NULL) {
        return GET_GPIO(gpio);
    }
    return 0;
}

#endif // USE_DEVICE_DISPLAY
