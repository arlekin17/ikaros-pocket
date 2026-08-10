# ============================================================
#   Ikaros-Pocket - board-only Makefile
# ============================================================
#
# Сборка только для Raspberry Pi Zero 2W + Waveshare 1.44"
#
# Без SDL.
# Без WEB_MODE.
# Только GPIO-кнопки и SPI-дисплей.
#
# ============================================================

CXX ?= g++

CXXFLAGS := \
    -std=c++17 \
    -O2 \
    -Wall \
    -Wextra \
    -Isrc \
    -DUSE_FB_DISPLAY \
    -MMD \
    -MP

LDFLAGS := -pthread

TARGET := ikaros-pocket

# ============================================================
#   Исходники
# ============================================================
#
# Важно:
#
# - app/menu.cpp НЕ компилируем, потому что теперь main в src/main.cpp
# - core/input.cpp не нужен, это терминальный legacy
# - core/crypto.cpp пока не компилируем, он завязан на cin/cout/SDL
# - core/splash.cpp пока не компилируем, он завязан на SDL
#
# ============================================================

SRCS := \
    src/main.cpp \
    src/app/app_state.cpp \
    src/app/event_handler.cpp \
    src/app/menu_actions.cpp \
    src/app/menu_data.cpp \
    src/core/capture.cpp \
    src/core/file_manager.cpp \
    src/core/gpio_input.cpp \
    src/core/network.cpp \
    src/core/splash.cpp \
    src/core/text_viewer.cpp \
    src/core/utils.cpp \
    src/core/wifi.cpp \
    src/ui/gui.cpp \
    src/ui/st7735.cpp \
    src/core/wifi_connect.cpp \
# ============================================================
#   Если хочешь добавить web_server, раскомментируй строку ниже
# ============================================================
#
# Только если у тебя реально есть файл src/web_server.cpp
#
# ============================================================

# SRCS += src/web_server.cpp

OBJS := $(SRCS:.cpp=.o)
DEPS := $(OBJS:.o=.d)

# ============================================================
#   Сборка
# ============================================================

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $@ $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# ============================================================
#   Очистка
# ============================================================

clean:
	rm -f $(OBJS) $(DEPS) $(TARGET)

-include $(DEPS)

.PHONY: all clean
