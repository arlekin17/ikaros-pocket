#include "text_viewer.h"
#include <fstream>
#include <iostream>
#include <algorithm>

bool TextViewer::load_file(const std::string& path) {
    lines_.clear();
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Failed to open file: " << path << std::endl;
        return false;
    }
    std::string line;
    max_line_len_ = 0;
    while (std::getline(file, line)) {
        lines_.push_back(line);
        if ((int)line.length() > max_line_len_) {
            max_line_len_ = (int)line.length();
        }
    }
    current_line_ = 0;
    current_offset_ = 0;
    return true;
}

void TextViewer::scroll_up() {
    if (current_line_ > 0) {
        current_line_--;
    }
}

void TextViewer::scroll_down() {
    if (current_line_ < (int)lines_.size() - 1) {
        current_line_++;
    }
}

void TextViewer::scroll_left() {
    if (current_offset_ > 0) {
        current_offset_--;
    }
}

void TextViewer::scroll_right() {
    // ИСПРАВЛЕНО: Максимальный отступ = длина самой длинной строки + 10 символов запаса - ширина экрана
    int max_offset = std::max(0, max_line_len_ + 10 - VIEWER_WIDTH);
    
    if (current_offset_ < max_offset) {
        current_offset_++;
    }
}

const std::vector<std::string>& TextViewer::get_lines() const {
    return lines_;
}

int TextViewer::get_current_line() const {
    return current_line_;
}

int TextViewer::get_current_offset() const {
    return current_offset_;
}