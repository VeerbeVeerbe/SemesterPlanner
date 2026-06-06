#pragma once
#include "Models.hpp"
#include <chrono>
#include <string>
#include <utility>

class IFilterStrategy {
public:
    virtual ~IFilterStrategy() = default;
    virtual bool isMatch(const Event& event) const = 0;
};

class TypeFilter final : public IFilterStrategy {
    EventType targetType;

public:
    explicit TypeFilter(EventType type) : targetType(type) {}

    bool isMatch(const Event& event) const override {
        return event.type == targetType;
    }
};

class PriorityFilter final : public IFilterStrategy {
    Priority targetPriority;

public:
    explicit PriorityFilter(Priority priority) : targetPriority(priority) {}

    bool isMatch(const Event& event) const override {
        return event.priority == targetPriority;
    }
};

class DateFilter final : public IFilterStrategy {
    std::string targetDate;

public:
    explicit DateFilter(std::string date) : targetDate(std::move(date)) {
        parseDateToDays(targetDate);
    }

    bool isMatch(const Event& event) const override {
        return event.date == targetDate;
    }
};

class WeekFilter final : public IFilterStrategy {
    std::chrono::sys_days weekStart;
    std::chrono::sys_days weekEnd;

public:
    explicit WeekFilter(const std::string& startDate)
        : weekStart(parseDateToDays(startDate)),
          weekEnd(weekStart + std::chrono::days{6}) {}

    bool isMatch(const Event& event) const override {
        auto eventDate = parseDateToDays(event.date);
        return eventDate >= weekStart && eventDate <= weekEnd;
    }
};