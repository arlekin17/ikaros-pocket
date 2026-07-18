#include "utils.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <filesystem>
#include <sstream>
#include <iomanip>
#include <cstdlib>
#include <fstream>
#include <ctime>

std::string shellEscape(const std::string& arg) {
    std::string escaped;
    escaped += '\'';
    for (char c : arg) {
        if (c == '\'') {
            escaped += "'\\''";
        } else {
            escaped += c;
        }
    }
    escaped += '\'';
    return escaped;
}

void printBar(int seconds) {
    const int BAR_WIDTH = 32;
    if (seconds <= 0) {
        std::cout << "[===] 100%" << std::endl;
        return;
    }
    auto start = std::chrono::steady_clock::now();
    int total_steps = 100;
    
    for (int i = 0; i <= total_steps; i++) {
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - start
        ).count();
        
        if (elapsed >= seconds * 1000) {
            std::cout << "\r[" << std::string(BAR_WIDTH - 2, '=') << "] 100%" << std::flush;
            break;
        }
        
        int progress = (elapsed * 100) / (seconds * 1000);
        int fill = (BAR_WIDTH - 2) * progress / 100;
        
        std::string bar = "[";
        bar += std::string(fill, '=');
        if (progress < 100) bar += '>';
        bar += std::string(BAR_WIDTH - 2 - fill - (progress < 100 ? 1 : 0), ' ');
        bar += "]";
        
        std::cout << "\r" << bar << " " << progress << "%" << std::flush;
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    std::cout << std::endl;
}

std::string resolvePathStrict(const std::string& path) {
    if (path.empty()) return "";
    
    std::string result = path;
    
    if (result[0] == '~') {
        const char* home = std::getenv("HOME");
        if (home) {
            result = std::string(home) + result.substr(1);
        }
    }
    
    try {
        return std::filesystem::canonical(result).string();
    } catch (const std::filesystem::filesystem_error& e) {
        std::cerr << "Ошибка пути: " << e.what() << std::endl;
        return result;
    }
}

std::string getFreeFilename(const std::string& base_name) {
    for (int i = 1; i <= 100; i++) {
        std::stringstream ss;
        ss << base_name << "-" << std::setw(2) << std::setfill('0') << i << ".csv";
        
        if (!std::filesystem::exists(ss.str())) {
            std::stringstream result;
            result << base_name << "-" << std::setw(2) << std::setfill('0') << i;
            return result.str(); 
        }
    }
    return base_name + "-" + std::to_string(time(nullptr));
}

std::vector<std::string> splitCSV(const std::string& line) {
    std::vector<std::string> columns;
    std::stringstream ss(line);
    std::string cell;
    
    while (std::getline(ss, cell, ',')) {
        if (cell.size() >= 2 && cell.front() == '"' && cell.back() == '"') {
            cell = cell.substr(1, cell.size() - 2);
        }
        columns.push_back(cell);
    }
    return columns;
}

std::vector<std::vector<std::string>> readCSV(const std::string& filename) {
    std::vector<std::vector<std::string>> data;
    std::ifstream file(filename);
    
    if (!file.is_open()) {
        return data;
    }
    
    std::string line;
    bool is_first_line = true;
    
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        
        if (is_first_line) {
            is_first_line = false;
            continue;
        }
        
        std::vector<std::string> columns = splitCSV(line);
        if (columns.size() >= 14) {
            data.push_back(columns);
        }
    }
    
    return data;
}