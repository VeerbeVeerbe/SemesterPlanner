#pragma once
#include <algorithm>
#include <filesystem>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include "Models.hpp"
#include "Filters.hpp"
#include "Storage.hpp"
#include "CoroutineGenerator.hpp"
#include "Exceptions.hpp"

class IObserver {
public:
    virtual ~IObserver() = default;
    virtual void onScheduleUpdated(const std::string& message) = 0;
};

class PlannerFacade final {
public:
    void addObserver(std::shared_ptr<IObserver> observer) {
        observers.push_back(std::move(observer));
    }

    void addEvent(Event&& event) {
        if (findEventById(event.id) != events.end()) {
            throw EventAlreadyExistsError("Event with ID " + event.id + " already exists.");
        }

        events.push_back(std::move(event));
        notifyObservers("Event added: " + events.back().title);
    }

    void editEvent(const std::string& id, Event&& updatedEvent) {
        auto it = findEventById(id);

        if (it == events.end()) {
            throw EventNotFoundError("Event with ID " + id + " not found.");
        }

        updatedEvent.id = id;
        *it = std::move(updatedEvent);

        notifyObservers("Event edited: " + id);
    }

    void removeEvent(const std::string& id) {
        auto it = std::remove_if(events.begin(), events.end(),
            [&id](const Event& event) {
                return event.id == id;
            });

        if (it == events.end()) {
            throw EventNotFoundError("Event with ID " + id + " not found.");
        }

        events.erase(it, events.end());
        notifyObservers("Event removed: " + id);
    }

    Generator<const Event*> getFilteredEvents(const IFilterStrategy& filter) const {
        for (const auto& event : events) {
            if (filter.isMatch(event)) {
                co_yield &event;
            }
        }
    }

    Generator<const Event*> getAllEvents() const {
        for (const auto& event : events) {
            co_yield &event;
        }
    }

    void saveSchedule(const std::string& filename) {
        notifyObservers("Saving schedule asynchronously...");
        auto future = storage.saveAsync(events, filename);

        try {
            future.get();
            notifyObservers("Schedule saved to " + filename);
        } catch (const std::exception& e) {
            notifyObservers(std::string("Save failed: ") + e.what());
        }
    }

    void loadSchedule(const std::string& filename) {
        if (!std::filesystem::exists(filename)) {
            notifyObservers("Save file not found. Starting with empty schedule.");
            return;
        }

        notifyObservers("Loading schedule asynchronously...");
        auto future = storage.loadAsync(filename);

        try {
            events = future.get();
            notifyObservers("Schedule loaded from " + filename);
        } catch (const std::exception& e) {
            notifyObservers(std::string("Load failed: ") + e.what());
        }
    }

    template <typename UnaryPredicate>
    size_t countEventsIf(UnaryPredicate pred) const {
        return std::count_if(events.begin(), events.end(), pred);
    }

    template <typename Comparator>
    void sortEventsBy(Comparator comp) {
        std::sort(events.begin(), events.end(), comp);
        notifyObservers("Events sorted.");
    }

private:
    std::vector<Event>::iterator findEventById(const std::string& id) {
        return std::find_if(events.begin(), events.end(),
            [&id](const Event& event) {
                return event.id == id;
            });
    }

    void notifyObservers(const std::string& msg) {
        for (auto& obs : observers) {
            if (obs) {
                obs->onScheduleUpdated(msg);
            }
        }
    }

    std::vector<Event> events;
    std::vector<std::shared_ptr<IObserver>> observers;
    AsyncStorage<Event> storage;
};