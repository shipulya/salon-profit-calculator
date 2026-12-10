// views.h — вывод таблиц и документов (чек заказа) на экран и в файл
#pragma once
#include <iosfwd>
#include <string>
#include <vector>

#include "datastore.h"

namespace salon {
namespace view {

// Текстовая таблица с выравниванием столбцов (ширина считается в символах UTF-8)
class Table {
public:
    struct Column {
        std::string title;
        std::size_t width;
        bool right = false;      // выравнивание по правому краю (для чисел)
    };

    explicit Table(std::vector<Column> columns) : columns_(std::move(columns)) {}
    void row(std::vector<std::string> cells) { rows_.push_back(std::move(cells)); }
    std::size_t size() const { return rows_.size(); }
    friend std::ostream& operator<<(std::ostream& out, const Table& table);

private:
    std::vector<Column> columns_;
    std::vector<std::vector<std::string>> rows_;
};

// withCost = true — с материальными затратами и признаком активности (для сотрудников)
void printServices(std::ostream& out, const Repository<Service>::List& list, bool withCost);
void printMasters(std::ostream& out, const Repository<Master>::List& list);
void printOrders(std::ostream& out, const Repository<Order>::List& list, const DataStore& store);
void printExpenses(std::ostream& out, const Repository<Expense>::List& list);
void printUsers(std::ostream& out, const Repository<User>::List& list);

// Чек заказа; withProfit = true — с себестоимостью и прибылью (для сотрудников)
void printReceipt(std::ostream& out, const Order& order, const DataStore& store, bool withProfit = false);

}  // namespace view
}  // namespace salon
