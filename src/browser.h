// browser.h — шаблонный класс просмотра списка записей: поиск, сортировка, фильтрация
#pragma once
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include "console.h"
#include "repository.h"

namespace salon {

template <typename T>
class Browser {
public:
    using List = typename Repository<T>::List;
    using Source = std::function<List()>;                          // откуда брать записи
    using Printer = std::function<void(const List&)>;              // как выводить таблицу
    using Less = std::function<bool(const T&, const T&)>;          // критерий сортировки (стратегия)
    using Predicate = std::function<bool(const T&)>;               // условие отбора
    using Matcher = std::function<bool(const T&, const std::string&)>;
    using FilterMaker = std::function<Predicate()>;                // запрашивает параметры и строит условие

    Browser(std::string heading, Source source, Printer printer)
        : heading_(std::move(heading)), source_(std::move(source)), printer_(std::move(printer)) {}

    // методы настройки возвращают ссылку на объект, что позволяет записывать вызовы цепочкой
    Browser& searchBy(const std::string& hint, Matcher matcher) {
        searchHint_ = hint;
        matcher_ = std::move(matcher);
        return *this;
    }
    Browser& sortBy(const std::string& name, Less less) {
        sorts_.push_back({name, std::move(less)});
        return *this;
    }
    Browser& filterBy(const std::string& name, FilterMaker maker) {
        filters_.push_back({name, std::move(maker)});
        return *this;
    }

    void showAll() const { printer_(source_()); }

    void run() const {
        while (true) {
            int choice = console::menu(heading_, {"Показать все записи", "Поиск", "Сортировка", "Фильтрация"},
                                       "Назад");
            if (choice == 0) return;
            try {
                if (choice == 1) showAll();
                if (choice == 2) search();
                if (choice == 3) sort();
                if (choice == 4) filter();
            } catch (const AppException& exception) {
                console::error(exception);
            }
            console::pause();
        }
    }

private:
    void search() const {
        std::string query = console::readText("Поиск (" + searchHint_ + "): ", 1, 60);
        printer_(select([this, &query](const T& item) { return matcher_(item, query); }));
    }

    void sort() const {
        std::vector<std::string> names;
        for (const auto& option : sorts_) names.push_back(option.first);
        int criterion = console::menu("Сортировка: выберите признак", names, "Отмена");
        if (criterion == 0) return;
        int direction = console::readNumber<int>("Порядок (1 – по возрастанию, 2 – по убыванию): ", 1, 2);
        List list = source_();
        Repository<T>::sort(list, sorts_[static_cast<std::size_t>(criterion - 1)].second, direction == 1);
        printer_(list);
    }

    void filter() const {
        std::vector<std::string> names;
        for (const auto& option : filters_) names.push_back(option.first);
        int number = console::menu("Фильтрация: выберите условие", names, "Отмена");
        if (number == 0) return;
        Predicate predicate = filters_[static_cast<std::size_t>(number - 1)].second();
        printer_(select(predicate));
    }

    // отбор записей источника по условию
    template <typename Condition>
    List select(Condition condition) const {
        List result;
        for (const auto& item : source_()) {
            if (condition(*item)) result.push_back(item);
        }
        return result;
    }

    std::string heading_;
    Source source_;
    Printer printer_;
    std::string searchHint_;
    Matcher matcher_;
    std::vector<std::pair<std::string, Less>> sorts_;
    std::vector<std::pair<std::string, FilterMaker>> filters_;
};

}  // namespace salon
