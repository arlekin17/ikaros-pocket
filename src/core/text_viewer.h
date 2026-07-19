#ifndef TEXT_VIEWER_H
#define TEXT_VIEWER_H
#include <string>
#include <vector>

class TextViewer {
public:
    // Устанавливаем ширину 20, чтобы она совпадала с отрисовкой
    static const int VIEWER_WIDTH = 20;

    bool load_file(const std::string& path);
    void scroll_up();
    void scroll_down();
    void scroll_left();
    void scroll_right();
    const std::vector<std::string>& get_lines() const;
    int get_current_line() const;
    int get_current_offset() const;

private:
    std::vector<std::string> lines_;
    int current_line_ = 0;
    int current_offset_ = 0;
    int max_line_len_ = 0;   // ← длина самой длинной строки в файле
};
#endif