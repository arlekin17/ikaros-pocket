#include "schedule.h"
#include "ui/sdl_display.h"
#include "input.h"
#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>
#include <cstdio>
#include <sstream>
#include <fstream>

// -----------------------------------------------------
//   ТВОИ КУКИ (в правильном формате для Netscape)
// -----------------------------------------------------
static const std::string COOKIES_RAW =
    ".AspNetCore.Cookies=CfDJ8GKxtDOlg6pAgKagIEzzpLW61t39Ii3XlVbyZmtlhpRD3faVGhPycglApqCqVjdA53asmX5NtxLScG7WEx2X4eNn9HDSjKLEhjwHrOqBr8nxrXMTCxSnWuCSpFWzCj2hoQyQI68DrXHcbd5LmNs0pODk4F2116sVPbnpg80FG4JlGtnXkEG55CY_DYQ-ZN4IGDmHurcUcekOC5urEH09j-Fxh_JAAhxRxmxH6U0QyL1rNdvFjJORwgoepd37Xm0hmGO7H-VB_5fFvlIkZ3prNEwr_Zaf46TtO4mEdiwnhBZrrTTG8CO6r3Y3mVqc2pDoDV_o6E8spSEUHQ46whyY4ez7G5mrhVNzZmtrqwwb1EKYJ-7v4c6YiRGXP0pvOsZTbA; "
    "c=ru; "
    "uic=ru; "
    ".AspNetCore.Antiforgery.xxxxxx=CfDJ8GKxtDOlg6pAgKagIEzzpLX8QIdB%2BvDd7Wm0%2FpGCqexBLICRUIST18m%2BIFZhM0vb%2BcVHpbflglYG9%2Bd8e4M8GMr%2B47WElasLX5YjrB75ULpsXTE7IcBwQf47JHDksEPiU4ZLeEeK%2F5cJIhc9mm054md4Hlf9IyzfVB%2FpWYGicjuS; "
    "user_token=CfDJ8GKxtDOlg6pAgKagIEzzpLVkJp55LEOJUXUN1O%2FaboNmlNGwTJNnmrN2RMv%2BVf%2B0QlBktDI2UYja7rJpWNx7QqlA7i2bK3sBjaomsYA%2FY8HuaUZ54yGNucO6mf2%2FFc1Wu%2BJFhnD%2BdkeRokiUIp%2BrKAk%3D";

// -----------------------------------------------------
//   Глобальные переменные
// -----------------------------------------------------
static std::vector<DaySchedule> g_schedule;

// -----------------------------------------------------
//   HTTP запрос через curl с записью кук в файл
// -----------------------------------------------------
std::string http_get_with_cookies(const std::string& url) {
    // Создаём временный файл для кук
    std::string cookie_file = "/tmp/cookies_cyberdeck.txt";
    
    // Записываем куки в файл в формате Netscape
    std::ofstream cookie_out(cookie_file);
    if (cookie_out.is_open()) {
        cookie_out << "# Netscape HTTP Cookie File" << std::endl;
        cookie_out << ".poo.tomedu.ru\tTRUE\t/\tFALSE\t0\t.AspNetCore.Cookies\tCfDJ8GKxtDOlg6pAgKagIEzzpLW61t39Ii3XlVbyZmtlhpRD3faVGhPycglApqCqVjdA53asmX5NtxLScG7WEx2X4eNn9HDSjKLEhjwHrOqBr8nxrXMTCxSnWuCSpFWzCj2hoQyQI68DrXHcbd5LmNs0pODk4F2116sVPbnpg80FG4JlGtnXkEG55CY_DYQ-ZN4IGDmHurcUcekOC5urEH09j-Fxh_JAAhxRxmxH6U0QyL1rNdvFjJORwgoepd37Xm0hmGO7H-VB_5fFvlIkZ3prNEwr_Zaf46TtO4mEdiwnhBZrrTTG8CO6r3Y3mVqc2pDoDV_o6E8spSEUHQ46whyY4ez7G5mrhVNzZmtrqwwb1EKYJ-7v4c6YiRGXP0pvOsZTbA" << std::endl;
        cookie_out << ".poo.tomedu.ru\tTRUE\t/\tFALSE\t0\tc\tru" << std::endl;
        cookie_out << ".poo.tomedu.ru\tTRUE\t/\tFALSE\t0\tuic\tru" << std::endl;
        cookie_out << ".poo.tomedu.ru\tTRUE\t/\tFALSE\t0\t.AspNetCore.Antiforgery.xxxxxx\tCfDJ8GKxtDOlg6pAgKagIEzzpLX8QIdB%2BvDd7Wm0%2FpGCqexBLICRUIST18m%2BIFZhM0vb%2BcVHpbflglYG9%2Bd8e4M8GMr%2B47WElasLX5YjrB75ULpsXTE7IcBwQf47JHDksEPiU4ZLeEeK%2F5cJIhc9mm054md4Hlf9IyzfVB%2FpWYGicjuS" << std::endl;
        cookie_out << ".poo.tomedu.ru\tTRUE\t/\tFALSE\t0\tuser_token\tCfDJ8GKxtDOlg6pAgKagIEzzpLVkJp55LEOJUXUN1O%2FaboNmlNGwTJNnmrN2RMv%2BVf%2B0QlBktDI2UYja7rJpWNx7QqlA7i2bK3sBjaomsYA%2FY8HuaUZ54yGNucO6mf2%2FFc1Wu%2BJFhnD%2BdkeRokiUIp%2BrKAk%3D" << std::endl;
        cookie_out.close();
    }
    
    std::string cmd = "curl -s -b " + cookie_file + " \"" + url + "\"";
    std::cout << "\033[0;33m[DEBUG] Команда: " << cmd << "\033[0m" << std::endl;
    
    FILE* pipe = popen(cmd.c_str(), "r");
    if (!pipe) return "";
    
    std::string result;
    char buffer[4096];
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr) {
        result += buffer;
    }
    pclose(pipe);
    
    // Удаляем временный файл
    std::remove(cookie_file.c_str());
    
    return result;
}

// -----------------------------------------------------
//   Простой JSON парсер
// -----------------------------------------------------
std::string extract_string(const std::string& json, const std::string& key) {
    std::string search = "\"" + key + "\":\"";
    size_t pos = json.find(search);
    if (pos == std::string::npos) return "";
    pos += search.length();
    size_t end = json.find('"', pos);
    if (end == std::string::npos) return "";
    return json.substr(pos, end - pos);
}

std::string extract_string_after(const std::string& json, const std::string& key) {
    std::string search = "\"" + key + "\":";
    size_t pos = json.find(search);
    if (pos == std::string::npos) return "";
    pos += search.length();
    while (pos < json.length() && json[pos] == ' ') pos++;
    
    if (json[pos] == '"') {
        pos++;
        size_t end = json.find('"', pos);
        if (end == std::string::npos) return "";
        return json.substr(pos, end - pos);
    }
    return "";
}

// -----------------------------------------------------
//   Парсинг расписания
// -----------------------------------------------------
bool parse_schedule(const std::string& json) {
    g_schedule.clear();
    
    if (json.find("401") != std::string::npos || json.find("Unauthorized") != std::string::npos) {
        std::cerr << "\033[0;31mОшибка авторизации! Проверьте куки.\033[0m" << std::endl;
        return false;
    }
    
    if (json.empty() || json.length() < 10) {
        std::cerr << "\033[0;31mПустой ответ от сервера\033[0m" << std::endl;
        return false;
    }
    
    size_t pos = 0;
    while (true) {
        size_t day_start = json.find("{\"date\":", pos);
        if (day_start == std::string::npos) break;
        
        int brace_count = 0;
        size_t day_end = day_start;
        for (size_t i = day_start; i < json.length(); i++) {
            if (json[i] == '{') brace_count++;
            else if (json[i] == '}') {
                brace_count--;
                if (brace_count == 0) { day_end = i; break; }
            }
        }
        if (day_end == day_start) break;
        
        std::string day_json = json.substr(day_start, day_end - day_start + 1);
        DaySchedule day;
        day.date = extract_string(day_json, "date");
        day.isHoliday = day_json.find("\"isHoliday\":true") != std::string::npos;
        day.isShort = day_json.find("\"isShort\":true") != std::string::npos;
        
        size_t lessons_start = day_json.find("\"lessons\":[");
        if (lessons_start != std::string::npos) {
            size_t lessons_end = day_json.find("]", lessons_start);
            if (lessons_end != std::string::npos) {
                std::string lessons_json = day_json.substr(lessons_start, lessons_end - lessons_start + 1);
                size_t lesson_pos = 0;
                while (true) {
                    size_t l_start = lessons_json.find("{\"startTime\":", lesson_pos);
                    if (l_start == std::string::npos) break;
                    
                    size_t l_end = l_start;
                    int l_brace = 0;
                    for (size_t i = l_start; i < lessons_json.length(); i++) {
                        if (lessons_json[i] == '{') l_brace++;
                        else if (lessons_json[i] == '}') {
                            l_brace--;
                            if (l_brace == 0) { l_end = i; break; }
                        }
                    }
                    if (l_end == l_start) break;
                    
                    std::string lesson_json = lessons_json.substr(l_start, l_end - l_start + 1);
                    Lesson lesson;
                    lesson.startTime = extract_string(lesson_json, "startTime");
                    lesson.endTime = extract_string(lesson_json, "endTime");
                    lesson.name = extract_string_after(lesson_json, "name");
                    
                    day.lessons.push_back(lesson);
                    lesson_pos = l_end + 1;
                }
            }
        }
        
        g_schedule.push_back(day);
        pos = day_end + 1;
    }
    
    return !g_schedule.empty();
}

// -----------------------------------------------------
//   Загрузка расписания
// -----------------------------------------------------
bool fetch_schedule(const std::string& student_id, const std::string& date_from, const std::string& date_to) {
    std::string url = "https://poo.tomedu.ru/services/students/" + student_id + "/lessons/" + date_from + "/" + date_to;
    std::cout << "\033[0;36mЗагружаем расписание...\033[0m" << std::endl;
    std::cout << "URL: " << url << std::endl;
    
    std::string json = http_get_with_cookies(url);
    
    if (json.empty()) {
        std::cerr << "\033[0;31mНе удалось загрузить расписание (пустой ответ)\033[0m" << std::endl;
        return false;
    }
    
    std::cout << "\033[0;33m[DEBUG] Ответ сервера (первые 300 символов):\033[0m" << std::endl;
    std::cout << json.substr(0, 300) << std::endl;
    
    return parse_schedule(json);
}

// -----------------------------------------------------
//   Получить расписание
// -----------------------------------------------------
const std::vector<DaySchedule>& get_schedule() {
    return g_schedule;
}

// -----------------------------------------------------
//   Показать расписание
// -----------------------------------------------------
void show_schedule() {
    if (g_schedule.empty()) {
        std::cout << "\033[31mРасписание не загружено\033[0m" << std::endl;
        return;
    }
    
    system("clear");
    std::cout << "\033[0;32m=============================================\033[0m" << std::endl;
    std::cout << "\033[0;31m        РАСПИСАНИЕ\033[0m" << std::endl;
    std::cout << "\033[0;32m=============================================\033[0m" << std::endl;
    
    for (const auto& day : g_schedule) {
        std::cout << "\033[0;36m\nДата: " << day.date << "\033[0m" << std::endl;
        if (day.isHoliday) {
            std::cout << "\033[0;33m  ВЫХОДНОЙ\033[0m" << std::endl;
            continue;
        }
        if (day.lessons.empty()) {
            std::cout << "  (нет пар)" << std::endl;
        } else {
            for (const auto& lesson : day.lessons) {
                std::cout << "  " << lesson.startTime << "-" << lesson.endTime;
                if (!lesson.name.empty()) std::cout << " | " << lesson.name;
                std::cout << std::endl;
            }
        }
    }
    
    std::cout << "\033[0;32m=============================================\033[0m" << std::endl;
    std::cout << "Нажмите Enter для возврата...";
    std::cin.ignore();
    std::cin.get();
}