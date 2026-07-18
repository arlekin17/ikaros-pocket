#ifndef UTILS_H
#define UTILS_H

#include <string>
#include <vector>

std::string shellEscape(const std::string& arg);
void printBar(int seconds);
std::string getFreeFilename(const std::string& base_name);
std::vector<std::string> splitCSV(const std::string& line);
std::vector<std::vector<std::string>> readCSV(const std::string& filename);
std::string resolvePathStrict(const std::string& path);

#endif