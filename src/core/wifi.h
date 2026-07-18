#ifndef WIFI_H
#define WIFI_H

#include <string>
#include <vector>

struct WiFiNetwork {
    std::string bssid;
    std::string essid;
    std::string channel;
    std::string encryption;
};

std::string find_wifi_interface();
std::vector<WiFiNetwork> check_wifi(const std::string& interface);
void capture_wpa_handshake();

#endif