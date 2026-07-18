#ifndef CAPTURE_H
#define CAPTURE_H

#include <string>

void start_real_capture(const std::string& interface, const std::string& bssid, 
                        const std::string& channel, const std::string& essid);
void stop_real_capture();
bool check_handshake_captured(const std::string& bssid);
bool is_capture_running();

#endif