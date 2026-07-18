#ifndef NETWORK_H
#define NETWORK_H

#include <string>
#include <vector>

struct PortInfo {
    std::string port;
    std::string service;
    std::string state;
};

struct DeviceInfo {
    std::string ip;
    std::vector<PortInfo> ports;
};

// Глобальные переменные
extern std::vector<DeviceInfo> g_scan_results;
extern int g_current_device;
extern bool g_scan_complete;

// Сканирование
std::vector<PortInfo> scan_networks_nmap(const std::string& target);
bool scan_network_and_store();
void show_network_scan();

// Доступ к результатам
const std::vector<DeviceInfo>& get_scan_results();
int get_current_device_index();
void set_current_device_index(int index);
bool is_scan_complete();

#endif