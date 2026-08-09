CXX = g++

TARGET = cyberdeck
SRC_DIR = src
BUILD_DIR = build

# ============================================================
#   ФЛАГИ
# ============================================================

CXXFLAGS = -std=c++17 -Wall -pthread -O2 -g
CXXFLAGS += -I$(SRC_DIR)
CXXFLAGS += -I$(SRC_DIR)/core
CXXFLAGS += -I$(SRC_DIR)/ui
CXXFLAGS += -I$(SRC_DIR)/app

LDLIBS_COMMON = -pthread

# ============================================================
#   ИСХОДНИКИ
# ============================================================

MAIN_SOURCE = $(SRC_DIR)/main.cpp
WEB_SOURCE = $(SRC_DIR)/web_server.cpp

# Core-файлы (исключаем старый ошибочный gpio_inpit.cpp)
CORE_SOURCES := $(filter-out \
    $(SRC_DIR)/core/gpio_inpit.cpp, \
    $(wildcard $(SRC_DIR)/core/*.cpp))

APP_SOURCES := $(wildcard $(SRC_DIR)/app/*.cpp)

# UI для SPI
UI_SPI_SOURCE = $(SRC_DIR)/ui/spi_display.cpp

# Дополнительные файлы
SPLASH_SOURCE = $(SRC_DIR)/core/splash.cpp
GPIO_SOURCE = $(SRC_DIR)/core/gpio_input.cpp

# Общие источники (без UI и GPIO, т.к. они добавляются отдельно в цель)
COMMON_SOURCES := \
    $(MAIN_SOURCE) \
    $(WEB_SOURCE) \
    $(CORE_SOURCES) \
    $(APP_SOURCES)

# ============================================================
#   ЦЕЛИ
# ============================================================

.PHONY: all device clean help

all: device

# ------------------------------------------------------------
#   Raspberry Pi Zero + SPI дисплей + GPIO
# ------------------------------------------------------------
device: $(COMMON_SOURCES) $(UI_SPI_SOURCE) $(SPLASH_SOURCE) $(GPIO_SOURCE)
	@echo "🔨 Building Pi device version with SPI display..."
	$(CXX) $(CXXFLAGS) $^ -o $(TARGET) $(LDLIBS_COMMON)
	@echo "✅ Device build finished: ./$(TARGET)"

# ------------------------------------------------------------
#   Очистка
# ------------------------------------------------------------
clean:
	rm -f $(TARGET)
	rm -rf $(BUILD_DIR)

help:
	@echo "Доступные цели:"
	@echo "  make device  - сборка для Raspberry Pi Zero с SPI дисплеем"
	@echo "  make clean   - очистка"