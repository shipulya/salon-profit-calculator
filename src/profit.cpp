// profit.cpp — реализация расчёта прибыли
#include "profit.h"

#include <iostream>

#include "exceptions.h"
#include "utils.h"

namespace salon {

ProfitTotals& ProfitTotals::operator+=(const ProfitTotals& other) {
    orders += other.orders;
    revenue += other.revenue;
    materials += other.materials;
    masterPay += other.masterPay;
    return *this;
}

double ProfitReport::profitability() const {
    if (!hasRevenue()) throw ValidationException("рентабельность не определена: выручка за период равна нулю");
    return netProfit() / totals.revenue * 100.0;
}

ProfitTotals ProfitCalculator::totalsOf(const Order& order) {
    ProfitTotals t;
    t.orders = 1;
    t.revenue = order.revenue();         // формула (1.1)
    t.materials = order.materials();
    t.masterPay = order.masterPay();     // формула (1.3)
    return t;
}

ProfitReport ProfitCalculator::calculate(const Date& from, const Date& to) const {
    if (from > to) throw ValidationException("начальная дата периода не может быть позже конечной");
    ProfitReport report;
    report.from = from;
    report.to = to;
    report.salonName = store_.settings().salonName();
    report.taxRate = store_.settings().taxRate();

    // 1. Отбор выполненных заказов за период (фильтрация с предикатом)
    auto done = store_.orders().filter([&](const Order& order) {
        return order.status() == OrderStatus::Done && order.date() >= from && order.date() <= to;
    });

    // 2. Накопление сумм: общий итог и группы по мастерам и видам услуг
    for (const auto& order : done) {
        ProfitTotals orderTotals = totalsOf(*order);
        report.totals += orderTotals;
        report.byMaster[order->masterId()] += orderTotals;
        report.masterNames[order->masterId()] = store_.masterName(order->masterId());

        // вид услуги определяется по прейскуранту; суммы заказа делятся пропорционально ценам позиций
        double subtotal = order->subtotal();
        std::map<Category, bool> counted;
        for (const OrderItem& item : order->items()) {
            auto service = store_.services().find(item.serviceId);
            auto master = store_.masters().find(order->masterId());
            Category category = service ? service->category() : (master ? master->category() : Category::Hair);
            double share = subtotal > 0.0 ? item.price / subtotal : 0.0;
            ProfitTotals part;
            part.orders = counted[category] ? 0 : 1;         // заказ учитывается в группе один раз
            part.revenue = orderTotals.revenue * share;
            part.materials = item.materialCost;
            part.masterPay = orderTotals.masterPay * share;
            report.byCategory[category] += part;
            counted[category] = true;
        }
    }

    // 3. Постоянные расходы за период
    for (const auto& expense : store_.expenses()) {
        if (expense->date() >= from && expense->date() <= to) {
            report.fixedExpenses += expense->amount();
            report.expensesByCategory[expense->category()] += expense->amount();
        }
    }
    return report;
}

namespace {
void row(std::ostream& out, const std::string& title, double value, const std::string& unit = "руб.") {
    out << util::pad(title, 38) << util::padLeft(util::money(value), 14) << ' ' << unit << '\n';
}

void groupHeader(std::ostream& out, const std::string& firstColumn) {
    out << util::pad(firstColumn, 30) << util::padLeft("Заказов", 8) << util::padLeft("Выручка", 13)
        << util::padLeft("Себестоим.", 13) << util::padLeft("Вал. прибыль", 14) << util::padLeft("Доля, %", 9)
        << '\n';
}

void groupRow(std::ostream& out, const std::string& name, const ProfitTotals& t, double totalRevenue) {
    double share = totalRevenue > 0.0 ? t.revenue / totalRevenue * 100.0 : 0.0;
    out << util::pad(name, 30) << util::padLeft(std::to_string(t.orders), 8)
        << util::padLeft(util::money(t.revenue), 13) << util::padLeft(util::money(t.cost()), 13)
        << util::padLeft(util::money(t.grossProfit()), 14) << util::padLeft(util::fixed2(share), 9) << '\n';
}
}  // namespace

std::ostream& operator<<(std::ostream& out, const ProfitReport& r) {
    const std::string line(87, '-');
    out << "ОТЧЁТ О ПРИБЫЛИ – " << r.salonName << '\n';
    out << "Период: " << r.from << " – " << r.to << "      Выполнено заказов: " << r.totals.orders << '\n';
    out << line << '\n';
    row(out, "Выручка", r.totals.revenue);
    row(out, "Материальные затраты", r.totals.materials);
    row(out, "Оплата труда мастеров", r.totals.masterPay);
    row(out, "Валовая прибыль", r.totals.grossProfit());
    row(out, "Постоянные расходы", r.fixedExpenses);
    for (const auto& [category, amount] : r.expensesByCategory) {
        row(out, "   – " + util::toLower(expenseName(category)), amount);
    }
    row(out, "Прибыль до налогообложения", r.profitBeforeTax());
    row(out, "Налог (" + util::fixed2(r.taxRate) + " %)", r.tax());
    row(out, "Чистая прибыль", r.netProfit());
    if (r.hasRevenue()) {
        row(out, "Рентабельность продаж", r.profitability(), "%");
    } else {
        out << "Рентабельность продаж не рассчитывается: за период нет выполненных заказов\n";
    }
    if (r.totals.orders == 0) return out;

    out << '\n' << "ПОКАЗАТЕЛИ ПО МАСТЕРАМ\n" << line << '\n';
    groupHeader(out, "Мастер");
    for (const auto& [masterId, totals] : r.byMaster) {
        auto name = r.masterNames.find(masterId);
        groupRow(out, name != r.masterNames.end() ? name->second : std::to_string(masterId), totals,
                 r.totals.revenue);
    }
    out << '\n' << "ПОКАЗАТЕЛИ ПО ВИДАМ УСЛУГ\n" << line << '\n';
    groupHeader(out, "Вид услуг");
    for (const auto& [category, totals] : r.byCategory) {
        groupRow(out, categoryName(category), totals, r.totals.revenue);
    }
    return out;
}

}  // namespace salon
