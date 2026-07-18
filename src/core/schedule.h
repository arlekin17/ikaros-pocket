#ifndef SCHEDULE_H
#define SCHEDULE_H

#include <string>
#include <vector>

struct Lesson {
    std::string startTime;
    std::string endTime;
    std::string name;
    std::string classroom;
    std::string building;
    std::string teacher;
};

struct DaySchedule {
    std::string date;
    std::vector<Lesson> lessons;
    bool isHoliday;
    bool isShort;
};

// Загрузить расписание с API
bool fetch_schedule(const std::string& student_id, const std::string& date_from, const std::string& date_to);
// Показать расписание на экране
void show_schedule();
// Получить расписание (для других модулей)
const std::vector<DaySchedule>& get_schedule();

#endif