#include "capture.h"
#include <iostream>
#include <cstdlib>
#include <cstdio>
#include <fstream>
#include <unistd.h>

static pid_t g_airodump_pid = 0;
static bool g_capture_running = false;

std::string remove_colons(const std::string& str) {
    std::string result;
    for (char c : str) {
        if (c != ':') result += c;
    }
    return result;
}

void start_real_capture(const std::string& interface, const std::string& bssid, 
                        const std::string& channel, const std::string& essid) {
    std::string safe_name = remove_colons(bssid);
    std::string mon_interface = interface;
    
    std::cout << "Using monitor interface: " << mon_interface << std::endl;
    std::cout << "Starting airodump-ng on " << essid << std::endl;
    
    std::string command = "sudo airodump-ng -c " + channel + 
                          " --bssid " + bssid + 
                          " -w " + safe_name + 
                          " " + mon_interface + " 2>/dev/null &";
    
    std::cout << "Command: " << command << std::endl;
    std::system(command.c_str());
    sleep(1);
    
    FILE* pipe = popen("pgrep -f 'airodump-ng' | head -1", "r");
    char buffer[16];
    if (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        g_airodump_pid = std::stoi(std::string(buffer));
        std::cout << "AIRODUMP PID: " << g_airodump_pid << std::endl;
    }
    pclose(pipe);
    
    g_capture_running = true;
}

void stop_real_capture() {
    if (g_airodump_pid > 0) {
        std::system(("sudo kill " + std::to_string(g_airodump_pid) + " 2>/dev/null").c_str());
        g_airodump_pid = 0;
    }
    std::system("sudo pkill -f airodump-ng 2>/dev/null");
    std::system("sudo airmon-ng stop " + mon_interface + " 2>/dev/null");
    std::system("sudo systemctl restart NetworkManager 2>/dev/null");
    g_capture_running = false;
}

bool check_handshake_captured(const std::string& bssid) {
    std::string safe_name = remove_colons(bssid);
    std::string cap_file = "./" + safe_name + "-01.cap";
    
    std::ifstream file(cap_file);
    if (file.good()) {
        file.seekg(0, std::ios::end);
        size_t size = file.tellg();
        file.close();
        return size > 100;
    }
    return false;
}

bool is_capture_running() {
    return g_capture_running;
}
