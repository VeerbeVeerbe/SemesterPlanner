#pragma once
#include <chrono>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

enum class EventType {
    Lesson,
    Deadline,
    Exam,
    Personal
};

enum class Priority {
    Low,
    Medium,
    High
};

inline std::chrono::sys_days parseDateToDays(const std::string& date) {
    int day;
    int month;
    int year;
    char dot1;
    char dot2;

    std::istringstream input(date);
    if (!(input >> day >> dot1 >> month >> dot2 >> year) ||
        dot1 != '.' || dot2 != '.' || !input.eof()) {
        throw std::invalid_argument("Invalid date format. Use DD.MM.YYYY.");
    }

    std::chrono::year_month_day ymd{
        std::chrono::year{year},
        std::chrono::month{static_cast<unsigned>(month)},
        std::chrono::day{static_cast<unsigned>(day)}
    };

    if (!ymd.ok()) {
        throw std::invalid_argument("Invalid calendar date.");
    }

    return std::chrono::sys_days{ymd};
}

inline bool isValidDate(const std::string& date) {
    try {
        parseDateToDays(date);
        return true;
    } catch (...) {
        return false;
    }
}

inline std::string eventTypeToString(EventType type) {
    switch (type) {
        case EventType::Lesson:
            return "Пара";
        case EventType::Deadline:
            return "Дедлайн";
        case EventType::Exam:
            return "Экзамен";
        case EventType::Personal:
            return "Личное";
    }

    return "Неизвестно";
}

inline std::string priorityToString(Priority priority) {
    switch (priority) {
        case Priority::Low:
            return "Низкий";
        case Priority::Medium:
            return "Средний";
        case Priority::High:
            return "Высокий";
    }

    return "Неизвестно";
}

struct Event {
    std::string id;
    std::string title;
    EventType type;
    Priority priority;
    std::string date;

    Event(std::string i, std::string t, EventType ty, Priority p, std::string d)
        : id(std::move(i)),
          title(std::move(t)),
          type(ty),
          priority(p),
          date(std::move(d)) {}
};