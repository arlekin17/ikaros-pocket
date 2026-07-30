#include "network.h"
#include "utils.h"
#include <iostream>
#include <cstdio>
#include <string>
#include <vector>
#include <cstdlib>
#include <sstream>
#include <fstream>
#include <chrono>
#include <thread>

// ============================================================
//   ГЛОБАЛЬНЫЕ ПЕРЕМЕННЫЕ
// ============================================================
std::vector<DeviceInfo> g_scan_results;
int g_current_device = 0;
bool g_scan_complete = false;

//-----------------------------------------------------
//              Сканирование портов через nmap
//-----------------------------------------------------

std::vector<PortInfo> scan_networks_nmap(const std::string& target) {
    std::vector<PortInfo> results;
    std::string start_nmap = "nmap -T4 -p- " + shellEscape(target) + " 2>/dev/null | grep -E '^[0-9]+/tcp' | awk '{print $1, $2, $3}'";

    FILE* pipe = popen(start_nmap.c_str(), "r");
    if (!pipe) {
        std::cerr << "\033[0;31mОшибка запуска nmap\033[0m" << std::endl;
        return results;
    }

    char buffer[256];
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        std::string line(buffer);
        std::stringstream ss(line);
        std::string port_state, state, service;

        if (ss >> port_state >> state >> service) {
            size_t slash_pos = port_state.find('/');
            if (slash_pos != std::string::npos) {
                port_state = port_state.substr(0, slash_pos);
            }
            PortInfo info;
            info.port = port_state;
            info.service = service;
            info.state = state;
            results.push_back(info);
        }
    }
    pclose(pipe);
    return results;
}

//-----------------------------------------------------
//              Сканирование с сохранением в глобальные переменные
//-----------------------------------------------------

bool scan_network_and_store() {
    g_scan_results.clear();
    g_current_device = 0;
    g_scan_complete = false;
    
    std::cout << "\033[0;36mСканирование сети...\033[0m" << std::endl;
    
    // Определяем подсеть
    std::string ip_cmd = "ip -4 addr show | grep -v '127.0.0.1' | grep -oP '(?<=inet\\s)\\d+(\\.\\d+){3}/\\d+' | head -1";
    FILE* pipe = popen(ip_cmd.c_str(), "r");
    char buffer[64];
    std::string subnet;
    
    if (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        subnet = buffer;
        if (!subnet.empty() && subnet.back() == '\n') {
            subnet.pop_back();
        }
    }
    pclose(pipe);
    
    if (subnet.empty()) {
        std::cerr << "\033[0;31mНе удалось определить подсеть\033[0m" << std::endl;
        return false;
    }
    
    // Преобразуем IP в сеть
    size_t slash_pos = subnet.find('/');
    if (slash_pos != std::string::npos) {
        std::string ip_part = subnet.substr(0, slash_pos);
        std::string mask = subnet.substr(slash_pos);
        size_t last_dot = ip_part.rfind('.');
        if (last_dot != std::string::npos) {
            subnet = ip_part.substr(0, last_dot + 1) + "0" + mask;
        }
    }
    
    std::cout << "Сканируем: " << subnet << std::endl;
    
    // Генерируем уникальное имя файла
    std::string filename = "nmap_scan_" + std::to_string(time(nullptr));
    std::string output_file = filename + ".nmap";
    
    std::string nmap_cmd = "/usr/bin/nmap -T4 -F " + subnet + " -oN " + output_file + " 2>/dev/null";
    
    int result = std::system(nmap_cmd.c_str());
    
    if (result != 0) {
        std::cerr << "\033[0;31mОшибка запуска nmap\033[0m" << std::endl;
        return false;
    }
    
    // Проверяем файл
    std::ifstream file_check(output_file);
    if (!file_check.good()) {
        std::cerr << "\033[0;31mФайл результатов не создан\033[0m" << std::endl;
        return false;
    }
    file_check.close();
    
    // Парсим файл
    std::ifstream file(output_file);
    if (!file.is_open()) {
        return false;
    }
    
    DeviceInfo current_device;
    bool has_current = false;
    
    std::string line;
    while (std::getline(file, line)) {
        if (line.find("Nmap scan report for") != std::string::npos) {
            if (has_current) {
                if (!current_device.ports.empty()) {
                    g_scan_results.push_back(current_device);
                }
            }
            
            current_device = DeviceInfo();
            has_current = true;
            
            size_t pos = line.find("for ");
            if (pos != std::string::npos) {
                std::string ip_part = line.substr(pos + 4);
                size_t bracket = ip_part.find('(');
                if (bracket != std::string::npos) {
                    ip_part = ip_part.substr(0, bracket);
                }
                ip_part.erase(0, ip_part.find_first_not_of(" \t\n\r"));
                ip_part.erase(ip_part.find_last_not_of(" \t\n\r") + 1);
                current_device.ip = ip_part;
            }
        }
        
        if (line.find("/tcp") != std::string::npos && line.find("open") != std::string::npos) {
            std::stringstream ss(line);
            std::string port_state, state, service;
            
            if (ss >> port_state >> state >> service) {
                size_t slash_pos2 = port_state.find('/');
                if (slash_pos2 != std::string::npos) {
                    port_state = port_state.substr(0, slash_pos2);
                }
                
                PortInfo port;
                port.port = port_state;
                port.service = service;
                port.state = state;
                current_device.ports.push_back(port);
            }
        }
    }
    file.close();
    
    if (has_current && !current_device.ports.empty()) {
        g_scan_results.push_back(current_device);
    }
    
    std::remove(output_file.c_str());
    
    g_scan_complete = true;
    return !g_scan_results.empty();
}

//-----------------------------------------------------
//              Получить результаты сканирования
//-----------------------------------------------------

const std::vector<DeviceInfo>& get_scan_results() {
    return g_scan_results;
}

int get_current_device_index() {
    return g_current_device;
}

void set_current_device_index(int index) {
    if (index >= 0 && index < (int)g_scan_results.size()) {
        g_current_device = index;
    }
}

bool is_scan_complete() {
    return g_scan_complete;
}

//-----------------------------------------------------
//              Показать сканирование (без блокировки)
//-----------------------------------------------------

void show_network_scan() {
    // Запускаем сканирование
    if (!scan_network_and_store()) {
        std::cout << "\033[0;31mНе удалось выполнить сканирование\033[0m" << std::endl;
        return;
    }
    
    // Результаты уже в глобальных переменных
    std::cout << "\033[0;32mСканирование завершено. Найдено устройств: " 
              << g_scan_results.size() << "\033[0m" << std::endl;
}