// repository.h — шаблонный класс хранилища записей одного типа
#pragma once
#include <algorithm>
#include <iterator>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "exceptions.h"

namespace salon {

template <typename T>
class Repository {
public:
    using Ptr = std::shared_ptr<T>;
    using List = std::vector<Ptr>;

    explicit Repository(const std::string& entityName = "Запись") : entityName_(entityName) {}

    // идентификатор новой записи: максимальный существующий + 1
    int nextId() const { return index_.empty() ? 1 : index_.rbegin()->first + 1; }

    Ptr add(Ptr item) {
        if (item->id() <= 0) item->setId(nextId());
        if (index_.count(item->id()) != 0) {
            throw ValidationException(entityName_ + ": идентификатор " + std::to_string(item->id()) +
                                      " уже используется");
        }
        items_.push_back(item);
        index_[item->id()] = item;
        return item;
    }

    // перегруженные методы поиска: по идентификатору и по произвольному условию
    Ptr find(int id) const {
        auto it = index_.find(id);                           // поиск в std::map за O(log n)
        return it == index_.end() ? nullptr : it->second;
    }

    template <typename Predicate>
    Ptr find(Predicate predicate) const {
        auto it = std::find_if(items_.begin(), items_.end(),
                               [&predicate](const Ptr& item) { return predicate(*item); });
        return it == items_.end() ? nullptr : *it;
    }

    // получение записи с проверкой существования
    Ptr get(int id) const {
        Ptr item = find(id);
        if (!item) throw NotFoundException(entityName_, id);
        return item;
    }

    void remove(int id) {
        if (index_.erase(id) == 0) throw NotFoundException(entityName_, id);
        items_.erase(std::remove_if(items_.begin(), items_.end(),
                                    [id](const Ptr& item) { return item->id() == id; }),
                     items_.end());
    }

    // шаблонный метод фильтрации: возвращает копию списка указателей, исходный список не меняется
    template <typename Predicate>
    List filter(Predicate predicate) const {
        List result;
        std::copy_if(items_.begin(), items_.end(), std::back_inserter(result),
                     [&predicate](const Ptr& item) { return predicate(*item); });
        return result;
    }

    // шаблонный статический метод сортировки по переданному критерию (паттерн «Стратегия»)
    template <typename Comparator>
    static void sort(List& list, Comparator less, bool ascending = true) {
        std::sort(list.begin(), list.end(), [&less, ascending](const Ptr& a, const Ptr& b) {
            return ascending ? less(*a, *b) : less(*b, *a);
        });
    }

    template <typename Predicate>
    std::size_t count(Predicate predicate) const {
        return static_cast<std::size_t>(std::count_if(
            items_.begin(), items_.end(), [&predicate](const Ptr& item) { return predicate(*item); }));
    }

    const List& all() const { return items_; }
    std::size_t size() const { return items_.size(); }
    bool empty() const { return items_.empty(); }
    void clear() {
        items_.clear();
        index_.clear();
    }
    const std::string& entityName() const { return entityName_; }

    typename List::const_iterator begin() const { return items_.begin(); }
    typename List::const_iterator end() const { return items_.end(); }

private:
    List items_;                 // записи в порядке добавления
    std::map<int, Ptr> index_;   // индекс «идентификатор → запись»
    std::string entityName_;
};

}  // namespace salon
