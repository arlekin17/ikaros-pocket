#ifndef EMULATOR_H
#define EMULATOR_H

#include <SDL2/SDL.h>
#include <string>
#include <vector>

struct MenuItem {
    std::string icon;
    std::string name;
    int action_id;
};

class CyberdeckEmulator {
public:
    CyberdeckEmulator();
    ~CyberdeckEmulator();

    bool init();
    void run();
    void cleanup();

private:
    SDL_Window* window;
    SDL_Renderer* renderer;
    std::vector<MenuItem> menu_items;
    int selected_index;
    bool running;

    void handle_input();
    void render();
    void draw_menu();
    void draw_text(int x, int y, const std::string& text, SDL_Color color, int size = 16);
};

#endif