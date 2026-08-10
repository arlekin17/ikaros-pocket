// src/core/wifi.cpp

#include "wifi.h"
#include "utils.h"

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
#include <signal.h>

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

        if (pipe(pipefd) != 0) {
            pipe_fd = -1;
            child_pid = -1;
            return;
        }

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
        if (child_pid <= 0 || pipe_fd < 0) {
            return;
        }

        kill(child_pid, SIGTERM);
        usleep(100000);

        if (kill(child_pid, 0) == 0) {
            kill(child_pid, SIGKILL);
        }

        char buffer[4096];

        while (read(pipe_fd, buffer, sizeof(buffer)) > 0) {
            // просто вычитываем вывод
        }

        close(pipe_fd);
        pipe_fd = -1;

        waitpid(child_pid, nullptr, WNOHANG);
        child_pid = -1;
    }

    ~TimedCommandReader() {
        if (child_pid > 0) {
            kill(child_pid, SIGKILL);
            waitpid(child_pid, nullptr, WNOHANG);
        }

        if (pipe_fd >= 0) {
            close(pipe_fd);
        }
    }
};

//-----------------------------------------------------
//              Поиск Wi-Fi интерфейса
//-----------------------------------------------------

std::string find_wifi_interface() {
    FILE* pipe = popen(
        "ip link show | grep -oE 'wl[a-zA-Z0-9]+' | head -1",
        "r"
    );

    if (!pipe) {
        std::cerr << "[WIFI] Не удалось выполнить команду поиска интерфейса"
                  << std::endl;
        return "";
    }

    char buffer[128];
    std::string interface;

    if (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        interface = buffer;

        while (!interface.empty() &&
               (interface.back() == '\n' || interface.back() == '\r')) {
            interface.pop_back();
        }
    }

    pclose(pipe);

    if (interface.empty()) {
        std::cerr << "[WIFI] Wi-Fi интерфейс не найден" << std::endl;
        std::cerr << "[WIFI] Проверьте, подключен ли Wi-Fi адаптер" << std::endl;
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

    std::system("sudo airmon-ng check kill 2>/dev/null");

    std::string stop_cmd =
        "sudo airmon-ng stop " + interface + "mon 2>/dev/null";

    std::system(stop_cmd.c_str());

    std::string start_cmd =
        "sudo airmon-ng start " + interface + " 2>/dev/null";

    std::system(start_cmd.c_str());

    std::this_thread::sleep_for(std::chrono::seconds(2));

    std::string mon_interface = interface + "mon";

    std::string command =
        "sudo airodump-ng " + mon_interface +
        " --write " + file_prefix +
        " --output-format csv --write-interval 1 2>/dev/null";

    TimedCommandReader reader(command);

    std::cout << "[WIFI] Сканирование сетей... 30 секунд" << std::endl;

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
//   Старая терминальная функция больше не используется
//-----------------------------------------------------

void capture_wpa_handshake() {
    std::cerr << "[WIFI] capture_wpa_handshake() disabled in board GUI mode"
              << std::endl;
}
