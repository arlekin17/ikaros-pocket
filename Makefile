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

# Эмуляция
emulate:
	$(CXX) $(CXXFLAGS) $(SOURCES) -o emulator -lSDL2 -lSDL2_ttf -lSDL2_image
	./emulator
# Очистка
clean:
	rm -f emulator