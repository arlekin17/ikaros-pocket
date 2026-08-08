#include "wifi.h"
#include "utils.h"
#include "input.h"
#ifdef USE_DEVICE_DISPLAY
#include "ui/st7735_display.h"
#include "ui/st7735_render.h"
#else
#include "ui/sdl_display.h"
#endif
#include <iostream>
#include <cstdlib>
#include <thread>
#include <chrono>
#include <fstream>
#include <string>
#include <vector>
#include <cstdio>
#include <sys/wait.h>
#include <unistd.h>

//-----------------------------------------------------
//       Класс для запуска команды с таймаутом
//-----------------------------------------------------

class TimedCommandReader {
private:
    int pipe_fd;
    pid_t child_pid;
    
public:
    TimedCommandReader(const std::string& cmd) {
        int pipefd[2];
        pipe(pipefd);
        
        child_pid = fork();
        
        if (child_pid == 0) {
            dup2(pipefd[1], STDOUT_FILENO);
            dup2(pipefd[1], STDERR_FILENO);
            close(pipefd[0]);
            close(pipefd[1]);
            execl("/bin/sh", "sh", "-c", cmd.c_str(), nullptr);
            exit(1);
        }
        
        pipe_fd = pipefd[0];
        close(pipefd[1]);
    }
    
    void stopAndRead() {
        kill(child_pid, SIGTERM);
        usleep(100000);
        
        if (kill(child_pid, 0) == 0) {
            kill(child_pid, SIGKILL);
        }
        
        char buffer[4096];
        while (read(pipe_fd, buffer, sizeof(buffer)) > 0) {}
        
        close(pipe_fd);
        waitpid(child_pid, nullptr, WNOHANG);
    }
    
    ~TimedCommandReader() {
        if (child_pid > 0) {
            kill(child_pid, SIGKILL);
            close(pipe_fd);
            waitpid(child_pid, nullptr, WNOHANG);
        }
    }
};

//-----------------------------------------------------
//              Поиск Wi-Fi интерфейса
//-----------------------------------------------------

std::string find_wifi_interface() {
    FILE* pipe = popen("ip link show | grep -oE 'wl[a-zA-Z0-9]+' | head -1", "r");
    if (!pipe) {
        std::cerr << "\033[0;31mНе удалось выполнить команду поиска интерфейса\033[0m" << std::endl;
        return "";
    }
    
    char buffer[128];
    std::string interface;
    if (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        interface = buffer;
        if (!interface.empty() && interface.back() == '\n') {
            interface.pop_back();
        }
    }
    
    pclose(pipe);
    
    if (interface.empty()) {
        std::cerr << "\033[0;31mWi-Fi интерфейс не найден!\033[0m" << std::endl;
        std::cerr << "Проверьте: подключен ли Wi-Fi адаптер?" << std::endl;
        return "";
    }
    
    return interface;
}

//-----------------------------------------------------
//              Сканирование сетей
//-----------------------------------------------------

std::vector<WiFiNetwork> check_wifi(const std::string& interface) {
    std::vector<WiFiNetwork> networks;
    
    std::string file_prefix = getFreeFilename("scan_result");
    
    std::system("sudo airmon-ng check kill");
    
    std::string stop_cmd = "sudo airmon-ng stop " + interface + "mon 2>/dev/null";
    std::system(stop_cmd.c_str());
    
    std::string start_cmd = "sudo airmon-ng start " + interface;
    std::system(start_cmd.c_str());
    
    std::this_thread::sleep_for(std::chrono::seconds(2));
    
    std::string mon_interface = interface + "mon";
    
    std::string command = "sudo airodump-ng " + mon_interface + 
                         " --write " + file_prefix + 
                         " --output-format csv --write-interval 1";
    
    TimedCommandReader reader(command);
    std::cout << "\033[0;36mСканирование сетей... (30 секунд)\033[0m" << std::endl;
    printBar(30);
    reader.stopAndRead();
    
    std::this_thread::sleep_for(std::chrono::seconds(1));
    
    std::string csv_path = file_prefix + "-01.csv";
    auto csv_data = readCSV(csv_path);
    
    for (const auto& row : csv_data) {
        if (row.size() > 13 && !row[13].empty() && row[0].size() == 17) {
            WiFiNetwork net;
            net.bssid = row[0];
            net.channel = row[3];
            net.essid = row[13];
            
            if (row.size() > 5) {
                net.encryption = row[5];
            } else {
                net.encryption = "Unknown";
            }
            
            networks.push_back(net);
        }
    }
    
    return networks;
}

//-----------------------------------------------------
//              Захват WPA Handshake
//-----------------------------------------------------

void capture_wpa_handshake() {
    std::string wifi_interface = find_wifi_interface();
    
    if (wifi_interface.empty()) {
        std::cerr << "\033[0;31mWi-Fi интерфейс не найден!\033[0m" << std::endl;
        std::cerr << "Убедитесь, что Wi-Fi адаптер подключен и включен" << std::endl;
        return;
    }
    
    std::cout << "\033[0;32mНайден Wi-Fi интерфейс: " << wifi_interface << "\033[0m" << std::endl;
    enable_raw_mode();
    std::cout << "Начинаю сканирование сетей..." << std::endl;
    
    std::vector<WiFiNetwork> networks = check_wifi(wifi_interface);
    
    if (networks.empty()) {
        std::cerr << "\033[0;31mСети не найдены!\033[0m" << std::endl;
        std::cerr << "Проверьте: включён ли Wi-Fi, есть ли доступные сети" << std::endl;
        return;
    }
    
    int selected = 0;
    int scroll_offset = 0;
    int running = 1;
    

#ifdef USE_DEVICE_DISPLAY
    draw_networks_menu_st7735(networks, selected, scroll_offset);
#else
    draw_networks_menu(networks, selected, scroll_offset);
#endif

    while (running) {
        int key = get_keypress();

        switch (key) {
            case 1000:
                if (selected > 0) {
                    selected--;
                    if (selected < scroll_offset) {
                        scroll_offset = selected;
                    }
#ifdef USE_DEVICE_DISPLAY
                    draw_networks_menu_st7735(networks, selected, scroll_offset);
#else
                    draw_networks_menu(networks, selected, scroll_offset);
#endif
                }
                break;

            case 1001:
                if (selected < (int)networks.size() - 1) {
                    selected++;
                    if (selected >= scroll_offset + 10) {
                        scroll_offset = selected - 9;
                    }
#ifdef USE_DEVICE_DISPLAY
                    draw_networks_menu_st7735(networks, selected, scroll_offset);
#else
                    draw_networks_menu(networks, selected, scroll_offset);
#endif
                }
                break;

            case 2000:
                running = 0;
                break;

            case 'q':
            case 'Q':
                std::cout << "Сканирование отменено" << std::endl;
                return;
        }
    }
    
    std::string target_name = networks[selected].essid;
    std::string BSSID = networks[selected].bssid;
    std::string Number_chanel = networks[selected].channel;
    
    std::cout << "\n" << "\033[0;32mВыбрана сеть: " << target_name << "\033[0m" << std::endl;
    std::cout << "BSSID: " << BSSID << std::endl;
    std::cout << "Канал: " << Number_chanel << std::endl;
    
    const char* home = std::getenv("HOME");
    std::string handshake_dir = std::string(home) + "/Automated-WPA2-Handshake-Cracking-Script/handshake";
    
    std::system(("mkdir -p " + handshake_dir).c_str());
    std::system(("sudo airmon-ng stop " + wifi_interface + "mon 2>/dev/null").c_str());
    std::system(("sudo airmon-ng start " + wifi_interface + " " + Number_chanel).c_str());
    
    std::string mon_interface = wifi_interface + "mon";
    std::this_thread::sleep_for(std::chrono::seconds(2));
    
    std::cout << "\n=============================================" << std::endl;
    std::cout << "Начинаем перехват handshake для сети: " << target_name << std::endl;
    std::cout << "BSSID: " << BSSID << " | Канал: " << Number_chanel << std::endl;
    std::cout << "Файлы будут сохранены в: " << handshake_dir << "/" << target_name << std::endl;
    std::cout << "=============================================" << std::endl;
    std::cout << "\n[!] Нажмите Ctrl+C, когда handshake будет пойман" << std::endl;
    std::cout << "[!] Или подождите, пока клиент подключится к сети\n" << std::endl;
    
    std::string command = "sudo airodump-ng -c " + Number_chanel + 
                          " --bssid " + shellEscape(BSSID) + 
                          " -w " + shellEscape(handshake_dir + "/" + target_name) + 
                          " " + mon_interface;
    
    std::cout << "\033[0;36mЖдём handshake...\033[0m" << std::endl;
    printBar(15);
    
    std::system(command.c_str());
}