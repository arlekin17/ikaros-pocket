CXX = g++
CXXFLAGS = -std=c++17 -Wall -pthread -I$(SRC_DIR) -I$(SRC_DIR)/core -I$(SRC_DIR)/ui -I$(SRC_DIR)/app

TARGET = cyberdeck
SRC_DIR = src
BUILD_DIR = build

# 1. Файлы, которые нужны ВСЕГДА (ядро, логика, веб-сервер)
# Мы ИСКЛЮЧАЕМ gpio_input.cpp отсюда, так как он требует SDL для типов и не нужен в WEB_MODE
CORE_SOURCES = $(filter-out $(SRC_DIR)/core/gpio_input.cpp, $(wildcard $(SRC_DIR)/core/*.cpp))
APP_SOURCES = $(wildcard $(SRC_DIR)/app/*.cpp)
MAIN_SOURCE = $(SRC_DIR)/main.cpp
WEB_SOURCE = $(SRC_DIR)/web_server.cpp

COMMON_SOURCES = $(MAIN_SOURCE) $(WEB_SOURCE) $(CORE_SOURCES) $(APP_SOURCES)

# 2. Файлы, которые нужны ТОЛЬКО для сборки с дисплеем (SDL2 + GPIO)
UI_SOURCES = $(wildcard $(SRC_DIR)/ui/*.cpp)
GPIO_SOURCE = $(SRC_DIR)/core/gpio_input.cpp

# ==========================================
# Цели сборки
# ==========================================

# Эмулятор (с SDL2, для разработки на ПК)
emulate: $(COMMON_SOURCES) $(UI_SOURCES) $(GPIO_SOURCE)
	@echo "🔨 Компиляция эмулятора..."
	$(CXX) $(CXXFLAGS) $^ -o emulator -lSDL2 -lSDL2_ttf -lSDL2_image
	@echo "✅ Эмулятор собран. Запуск..."
	./emulator

# Веб-версия (БЕЗ SDL2 и GPIO, максимальная легкость для Pi Zero)
web: CXXFLAGS += -DWEB_MODE
web: $(COMMON_SOURCES)
	@echo "🔨 Компиляция веб-сервера (без SDL)..."
	$(CXX) $(CXXFLAGS) $^ -o web-server
	@echo "✅ Веб-сервер собран. Запуск..."
	./web-server

# Сборка для Raspberry Pi Zero (с SDL2 для локального дисплея и GPIO)
device: CXXFLAGS += -DUSE_DEVICE_DISPLAY
device: $(COMMON_SOURCES) $(UI_SOURCES) $(GPIO_SOURCE)
	@echo "🔨 Компиляция device-версии..."
	$(CXX) $(CXXFLAGS) $^ -o $(TARGET) -lSDL2 -lSDL2_ttf -lSDL2_image
	@echo "✅ Device-версия собрана."

# Очистка
clean:
	rm -f emulator web-server $(TARGET)
	rm -rf $(BUILD_DIR)

# Помощь
help:
	@echo "Доступные цели:"
	@echo "  make emulate  - Запуск эмулятора на ПК (SDL2)"
	@echo "  make web      - Веб-версия (без дисплея, управление через браузер)"
	@echo "  make device   - Сборка для Raspberry Pi Zero (с дисплеем)"
	@echo "  make clean    - Очистка скомпилированных файлов"