#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <utility>
#include "Planner.hpp"

#ifdef _WIN32
#include <windows.h>
#endif

const std::string AutoSaveFile = "schedule.csv";

class ConsoleUI final : public IObserver {
public:
    void onScheduleUpdated(const std::string& message) override {
        std::cout << "\n[Уведомление] " << message << "\n";
    }
};

void showMenu() {
    std::cout << "\n================================\n";
    std::cout << "      УЧЕБНЫЙ ПЛАНИРОВЩИК       \n";
    std::cout << "================================\n";
    std::cout << "1. Добавить событие\n";
    std::cout << "2. Удалить событие (по ID)\n";
    std::cout << "3. Показать личные задачи\n";
    std::cout << "4. Показать важные задачи (High Prio)\n";
    std::cout << "5. Сохранить расписание в файл\n";
    std::cout << "6. Редактировать событие\n";
    std::cout << "7. Показать события по дате\n";
    std::cout << "8. Показать события за неделю\n";
    std::cout << "9. Загрузить расписание из файла\n";
    std::cout << "10. Показать все события\n";
    std::cout << "0. Выход\n";
    std::cout << "=> Выберите действие: ";
}

void clearInputBuffer() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

bool hasSemicolon(const std::string& text) {
    return text.find(';') != std::string::npos;
}

void printEvent(const Event& event) {
    std::cout << " [ID: " << event.id << "] "
              << event.date << " | "
              << event.title << " | "
              << eventTypeToString(event.type) << " | "
              << priorityToString(event.priority) << "\n";
}

template <typename GeneratorType>
void printGeneratedEvents(GeneratorType generator, const std::string& title) {
    std::cout << "\n--- " << title << " ---\n";

    bool found = false;

    while (generator.next()) {
        auto* event = generator.value();
        printEvent(*event);
        found = true;
    }

    if (!found) {
        std::cout << " Событий не найдено.\n";
    }
}

template <typename FilterType>
void printEvents(PlannerFacade& planner,
                 const FilterType& filter,
                 const std::string& title) {
    printGeneratedEvents(planner.getFilteredEvents(filter), title);
}

bool readEventData(std::string& title,
                   EventType& type,
                   Priority& priority,
                   std::string& date) {
    int typeInt;
    int priorityInt;

    clearInputBuffer();

    std::cout << "Введите название события: ";
    std::getline(std::cin, title);

    if (title.empty() || hasSemicolon(title)) {
        std::cout << "Некорректное название. Не используйте пустую строку и символ ';'.\n";
        return false;
    }

    std::cout << "Дата события (DD.MM.YYYY): ";
    std::cin >> date;

    if (!isValidDate(date)) {
        std::cout << "Некорректная дата. Используйте формат DD.MM.YYYY.\n";
        clearInputBuffer();
        return false;
    }

    std::cout << "Тип (0 - Пара, 1 - Дедлайн, 2 - Экзамен, 3 - Личное): ";
    if (!(std::cin >> typeInt) || typeInt < 0 || typeInt > 3) {
        std::cout << "Некорректный тип.\n";
        clearInputBuffer();
        return false;
    }

    std::cout << "Приоритет (0 - Низкий, 1 - Средний, 2 - Высокий): ";
    if (!(std::cin >> priorityInt) || priorityInt < 0 || priorityInt > 2) {
        std::cout << "Некорректный приоритет.\n";
        clearInputBuffer();
        return false;
    }

    type = static_cast<EventType>(typeInt);
    priority = static_cast<Priority>(priorityInt);

    return true;
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    PlannerFacade planner;
    auto ui = std::make_shared<ConsoleUI>();
    planner.addObserver(ui);

    planner.loadSchedule(AutoSaveFile);

    bool running = true;

    while (running) {
        showMenu();

        int choice;
        if (!(std::cin >> choice)) {
            clearInputBuffer();
            std::cout << "Ошибка ввода. Введите число.\n";
            continue;
        }

        switch (choice) {
            case 1: {
                std::string id;
                std::string title;
                std::string date;
                EventType type;
                Priority priority;

                std::cout << "\nВведите ID события (без пробелов): ";
                std::cin >> id;

                if (id.empty() || hasSemicolon(id)) {
                    std::cout << "Некорректный ID. Не используйте пустую строку и символ ';'.\n";
                    break;
                }

                if (!readEventData(title, type, priority, date)) {
                    break;
                }

                try {
                    planner.addEvent(Event{
                        id,
                        std::move(title),
                        type,
                        priority,
                        std::move(date)
                    });
                } catch (const std::exception& e) {
                    std::cout << "\n[Ошибка] " << e.what() << "\n";
                }

                break;
            }

            case 2: {
                std::string id;

                std::cout << "\nВведите ID для удаления: ";
                std::cin >> id;

                try {
                    planner.removeEvent(id);
                } catch (const std::exception& e) {
                    std::cout << "\n[Ошибка] " << e.what() << "\n";
                }

                break;
            }

            case 3: {
                TypeFilter filter(EventType::Personal);
                printEvents(planner, filter, "Личные задачи");
                break;
            }

            case 4: {
                PriorityFilter filter(Priority::High);
                printEvents(planner, filter, "Важные задачи");
                break;
            }

            case 5: {
                std::string filename;

                std::cout << "\nВведите имя файла (например, plan.csv): ";
                std::cin >> filename;

                planner.saveSchedule(filename);
                break;
            }

            case 6: {
                std::string id;
                std::string title;
                std::string date;
                EventType type;
                Priority priority;

                std::cout << "\nВведите ID события для редактирования: ";
                std::cin >> id;

                if (!readEventData(title, type, priority, date)) {
                    break;
                }

                try {
                    planner.editEvent(id, Event{
                        id,
                        std::move(title),
                        type,
                        priority,
                        std::move(date)
                    });
                } catch (const std::exception& e) {
                    std::cout << "\n[Ошибка] " << e.what() << "\n";
                }

                break;
            }

            case 7: {
                std::string date;

                std::cout << "\nВведите дату DD.MM.YYYY: ";
                std::cin >> date;

                try {
                    DateFilter filter(date);
                    printEvents(planner, filter, "События на дату " + date);
                } catch (const std::exception& e) {
                    std::cout << "\n[Ошибка] " << e.what() << "\n";
                }

                break;
            }

            case 8: {
                std::string date;

                std::cout << "\nВведите дату начала недели DD.MM.YYYY: ";
                std::cin >> date;

                try {
                    WeekFilter filter(date);
                    printEvents(planner, filter, "События за неделю с " + date);
                } catch (const std::exception& e) {
                    std::cout << "\n[Ошибка] " << e.what() << "\n";
                }

                break;
            }

            case 9: {
                std::string filename;

                std::cout << "\nВведите имя файла (например, plan.csv): ";
                std::cin >> filename;

                planner.loadSchedule(filename);
                break;
            }

            case 10: {
                planner.sortEventsBy([](const Event& left, const Event& right) {
                    return left.date < right.date;
                });

                printGeneratedEvents(planner.getAllEvents(), "Все события");
                break;
            }

            case 0:
                std::cout << "\nАвтоматическое сохранение состояния...\n";
                planner.saveSchedule(AutoSaveFile);
                std::cout << "Выход из планировщика...\n";
                running = false;
                break;

            default:
                std::cout << "\nНеверный выбор. Попробуйте снова.\n";
        }
    }

    return 0;
}