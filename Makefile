CXX = g++
CXXFLAGS = -std=c++17 -Wall -pthread -I$(SRC_DIR) -I$(SRC_DIR)/core -I$(SRC_DIR)/ui -I$(SRC_DIR)/app

TARGET = cyberdeck
SRC_DIR = src
BUILD_DIR = build

# Находим все .cpp файлы в src и подпапках
SOURCES = $(wildcard $(SRC_DIR)/*.cpp)
SOURCES += $(wildcard $(SRC_DIR)/core/*.cpp)
SOURCES += $(wildcard $(SRC_DIR)/ui/*.cpp)
SOURCES += $(wildcard $(SRC_DIR)/app/*.cpp)

# ==========================================
# Цели сборки
# ==========================================

# Эмулятор (с SDL2)
emulate: $(SOURCES)
	$(CXX) $(CXXFLAGS) $(SOURCES) -o emulator -lSDL2 -lSDL2_ttf -lSDL2_image
	./emulator

# Веб-версия (без SDL2, только веб-интерфейс)
web: $(SOURCES)
	$(CXX) $(CXXFLAGS) -DWEB_MODE $(SOURCES) -o web-server

# Сборка для Raspberry Pi Zero (с дисплеем ST7735S и GPIO кнопками через spidev и /dev/gpiomem)
device: $(SOURCES)
	$(CXX) $(CXXFLAGS) -DUSE_DEVICE_DISPLAY $(SOURCES) -o $(TARGET)

# Очистка
clean:
	rm -f emulator web-server $(TARGET)
	rm -rf $(BUILD_DIR)

# Помощь
help:
	@echo "Доступные цели:"
	@echo "  make emulate  - Запуск эмулятора на ПК (SDL2)"
	@echo "  make web      - Веб-версия (без дисплея, управление через браузер)"
	@echo "  make device   - Сборка для Raspberry Pi Zero (с дисплеем ST7735S и GPIO)"
	@echo "  make clean    - Очистка скомпилированных файлов"