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

# Общие core-файлы.
#
# ВАЖНО:
#   - gpio_input.cpp нужен только для device-сборки
#   - старый gpio_inpit.cpp исключаем на всякий случай
#   - splash.cpp пока исключаем, так как новый main его не использует,
#     и он может тянуть SDL
#
CORE_SOURCES := $(filter-out \
    $(SRC_DIR)/core/gpio_input.cpp \
    $(SRC_DIR)/core/gpio_inpit.cpp \
    $(SRC_DIR)/core/splash.cpp, \
    $(wildcard $(SRC_DIR)/core/*.cpp))

APP_SOURCES := $(wildcard $(SRC_DIR)/app/*.cpp)

COMMON_SOURCES := \
    $(MAIN_SOURCE) \
    $(WEB_SOURCE) \
    $(CORE_SOURCES) \
    $(APP_SOURCES)

# ============================================================
#   UI-БЭКЕНДЫ
# ============================================================

# PC / SDL emulator
UI_SDL_SOURCE = $(SRC_DIR)/ui/sdl_display.cpp

# Raspberry Pi / framebuffer
UI_FB_SOURCE = $(SRC_DIR)/ui/fb_display.cpp

# GPIO нужен только для Pi/device
GPIO_SOURCE = $(SRC_DIR)/core/gpio_input.cpp

# ============================================================
#   НАБОРЫ ФАЙЛОВ ДЛЯ ЦЕЛЕЙ
# ============================================================

EMULATE_SOURCES = \
    $(COMMON_SOURCES) \
    $(UI_SDL_SOURCE)

DEVICE_SOURCES = \
    $(COMMON_SOURCES) \
    $(UI_FB_SOURCE) \
    $(GPIO_SOURCE)

WEB_SOURCES = \
    $(COMMON_SOURCES)

# ============================================================
#   ЦЕЛИ
# ============================================================

.PHONY: all emulate web device clean help

all: emulate

# ------------------------------------------------------------
#   PC / SDL emulator
# ------------------------------------------------------------
emulate: $(EMULATE_SOURCES)
	@echo "🔨 Building SDL emulator..."
	$(CXX) $(CXXFLAGS) -DUSE_SDL_DISPLAY $^ -o emulator \
	    $(LDLIBS_COMMON) \
	    -lSDL2 \
	    -lSDL2_ttf \
	    -lSDL2_image
	@echo "✅ Emulator built: ./emulator"

# ------------------------------------------------------------
#   Web-only mode
# ------------------------------------------------------------
web: $(WEB_SOURCES)
	@echo "🔨 Building web server..."
	$(CXX) $(CXXFLAGS) -DWEB_MODE $^ -o web-server \
	    $(LDLIBS_COMMON)
	@echo "✅ Web server built: ./web-server"

# ------------------------------------------------------------
#   Raspberry Pi Zero + framebuffer + GPIO
# ------------------------------------------------------------
device: $(DEVICE_SOURCES)
	@echo "🔨 Building Pi device version..."
	$(CXX) $(CXXFLAGS) -DUSE_FB_DISPLAY $^ -o $(TARGET) \
	    $(LDLIBS_COMMON)
	@echo "✅ Device build finished: ./$(TARGET)"

# ------------------------------------------------------------
#   Очистка
# ------------------------------------------------------------
clean:
	rm -f emulator web-server $(TARGET)
	rm -rf $(BUILD_DIR)

help:
	@echo "Доступные цели:"
	@echo "  make emulate  - SDL-эмулятор для ПК"
	@echo "  make web      - веб-версия без дисплея"
	@echo "  make device   - версия для Raspberry Pi Zero + framebuffer + GPIO"
	@echo "  make clean    - очистка"