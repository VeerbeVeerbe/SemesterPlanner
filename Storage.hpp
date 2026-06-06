#pragma once
#include <future>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "Models.hpp"
#include "Exceptions.hpp"

template <typename T>
class AsyncStorage {
public:
    std::future<void> saveAsync(const std::vector<T>& items,
                                const std::string& filename) {
        return std::async(std::launch::async, [items, filename]() {
            std::ofstream out(filename);

            if (!out.is_open()) {
                throw StorageError("Failed to open file for writing: " + filename);
            }

            for (const auto& item : items) {
                out << item.id << ';'
                    << item.title << ';'
                    << static_cast<int>(item.type) << ';'
                    << static_cast<int>(item.priority) << ';'
                    << item.date << '\n';
            }
        });
    }

    std::future<std::vector<T>> loadAsync(const std::string& filename) {
        return std::async(std::launch::async, [filename]() {
            std::ifstream in(filename);

            if (!in.is_open()) {
                throw StorageError("Failed to open file for reading: " + filename);
            }

            std::vector<T> items;
            std::string line;

            while (std::getline(in, line)) {
                if (line.empty()) {
                    continue;
                }

                std::stringstream ss(line);

                std::string id;
                std::string title;
                std::string typeStr;
                std::string priorityStr;
                std::string date;

                std::getline(ss, id, ';');
                std::getline(ss, title, ';');
                std::getline(ss, typeStr, ';');
                std::getline(ss, priorityStr, ';');
                std::getline(ss, date);

                if (id.empty() || title.empty() || typeStr.empty() ||
                    priorityStr.empty() || date.empty()) {
                    throw StorageError("Invalid file format.");
                }

                int type = std::stoi(typeStr);
                int priority = std::stoi(priorityStr);

                if (type < 0 || type > 3 ||
                    priority < 0 || priority > 2 ||
                    !isValidDate(date)) {
                    throw StorageError("Invalid data in file.");
                }

                items.emplace_back(
                    id,
                    title,
                    static_cast<EventType>(type),
                    static_cast<Priority>(priority),
                    date
                );
            }

            return items;
        });
    }
};