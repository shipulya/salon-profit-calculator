// views.cpp — реализация вывода таблиц и чека
#include "views.h"

#include <iostream>
#include <numeric>

#include "utils.h"

namespace salon {
namespace view {

using util::cut;
using util::fixed2;
using util::money;
using util::pad;
using util::padLeft;

std::ostream& operator<<(std::ostream& out, const Table& table) {
    if (table.rows_.empty()) {
        return out << "Записи не найдены.\n";
    }
    std::size_t total = 0;
    for (const Table::Column& column : table.columns_) {
        out << ' ' << (column.right ? padLeft(column.title, column.width) : pad(column.title, column.width));
        total += column.width + 1;
    }
    out << '\n' << std::string(total + 1, '-') << '\n';
    for (const auto& cells : table.rows_) {
        for (std::size_t i = 0; i < table.columns_.size() && i < cells.size(); ++i) {
            const Table::Column& column = table.columns_[i];
            std::string text = cut(cells[i], column.width);
            out << ' ' << (column.right ? padLeft(text, column.width) : pad(text, column.width));
        }
        out << '\n';
    }
    out << std::string(total + 1, '-') << '\n' << "Записей: " << table.rows_.size() << '\n';
    return out;
}

namespace {
std::string yesNo(bool value) { return value ? "да" : "нет"; }
}  // namespace

void printServices(std::ostream& out, const Repository<Service>::List& list, bool withCost) {
    std::vector<Table::Column> columns = {{"№", 4, true}, {"Наименование", 36}, {"Вид услуги", 21},
                                          {"Цена, руб.", 10, true}, {"Мин", 4, true}};
    if (withCost) {
        columns.push_back({"Материалы", 9, true});
        columns.push_back({"Акт.", 4});
    }
    Table table(columns);
    for (const auto& service : list) {
        std::vector<std::string> cells = {std::to_string(service->id()), service->name(),
                                          categoryName(service->category()), fixed2(service->price()),
                                          std::to_string(service->duration())};
        if (withCost) {
            cells.push_back(fixed2(service->materialCost()));    // виртуальный вызов
            cells.push_back(yesNo(service->active()));
        }
        table.row(cells);
    }
    out << table;
}

void printMasters(std::ostream& out, const Repository<Master>::List& list) {
    Table table({{"№", 4, true}, {"ФИО", 30}, {"Специализация", 21}, {"Оплата, %", 9, true},
                 {"Стаж", 4, true}, {"Телефон", 13}, {"Акт.", 4}});
    for (const auto& master : list) {
        table.row({std::to_string(master->id()), master->fullName(), categoryName(master->category()),
                   fixed2(master->percent()), std::to_string(master->experience()), master->phone(),
                   yesNo(master->active())});
    }
    out << table;
}

void printOrders(std::ostream& out, const Repository<Order>::List& list, const DataStore& store) {
    Table table({{"№", 4, true}, {"Дата", 10}, {"Клиент", 28}, {"Мастер", 26}, {"Статус", 8},
                 {"Услуг", 5, true}, {"Сумма, руб.", 11, true}});
    for (const auto& order : list) {
        table.row({std::to_string(order->id()), order->date().toString(), store.clientName(order->clientId()),
                   store.masterName(order->masterId()), statusName(order->status()),
                   std::to_string(order->items().size()), fixed2(order->revenue())});
    }
    out << table;
    if (!list.empty()) {
        double sum = std::accumulate(list.begin(), list.end(), 0.0,
                                     [](double total, const auto& order) { return total + order->revenue(); });
        out << "Сумма по списку: " << money(sum) << " руб.\n";
    }
}

void printExpenses(std::ostream& out, const Repository<Expense>::List& list) {
    Table table({{"№", 4, true}, {"Дата", 10}, {"Статья расхода", 22}, {"Сумма, руб.", 11, true},
                 {"Комментарий", 40}});
    double sum = 0.0;
    for (const auto& expense : list) {
        table.row({std::to_string(expense->id()), expense->date().toString(), expenseName(expense->category()),
                   fixed2(expense->amount()), expense->description()});
        sum += expense->amount();
    }
    out << table;
    if (!list.empty()) out << "Сумма по списку: " << money(sum) << " руб.\n";
}

void printUsers(std::ostream& out, const Repository<User>::List& list) {
    Table table({{"№", 4, true}, {"Логин", 10}, {"Роль", 13}, {"ФИО", 28}, {"Телефон", 13}, {"Акт.", 4},
                 {"Сведения", 28}});
    for (const auto& user : list) {
        table.row({std::to_string(user->id()), user->login(), user->roleName(), user->fullName(), user->phone(),
                   yesNo(user->active()), user->details()});   // details() — виртуальная функция
    }
    out << table;
}

void printReceipt(std::ostream& out, const Order& order, const DataStore& store, bool withProfit) {
    const std::size_t width = 60;
    const std::string bold(width, '=');
    const std::string thin(width, '-');
    auto line = [&out](const std::string& name, double value) {
        out << pad(name, width - 14) << padLeft(money(value), 14) << '\n';
    };

    out << bold << '\n'
        << "  " << store.settings().salonName() << '\n'
        << "  ЧЕК ЗАКАЗА № " << order.id() << " от " << order.date() << '\n'
        << bold << '\n';
    out << "Клиент: " << store.clientName(order.clientId()) << '\n';
    out << "Мастер: " << store.masterName(order.masterId()) << '\n';
    out << "Статус: " << statusName(order.status()) << '\n' << thin << '\n';
    out << pad(" №  Услуга", width - 14) << padLeft("Цена, руб.", 14) << '\n' << thin << '\n';
    for (std::size_t i = 0; i < order.items().size(); ++i) {
        const OrderItem& item = order.items()[i];
        out << padLeft(std::to_string(i + 1), 2) << "  " << pad(cut(item.serviceName, width - 19), width - 18)
            << padLeft(money(item.price), 14) << '\n';
    }
    out << thin << '\n';
    line("Итого по прейскуранту, руб.:", order.subtotal());
    line("Скидка " + fixed2(order.discount()) + " %, руб.:", order.subtotal() - order.revenue());
    line("К ОПЛАТЕ, руб.:", order.revenue());
    if (withProfit) {
        out << thin << '\n';
        line("Материальные затраты, руб.:", order.materials());
        line("Оплата мастеру " + fixed2(order.masterPercent()) + " %, руб.:", order.masterPay());
        line("Себестоимость заказа, руб.:", order.cost());
        line("Валовая прибыль по заказу, руб.:", order.grossProfit());
    }
    out << bold << '\n';
}

}  // namespace view
}  // namespace salon
