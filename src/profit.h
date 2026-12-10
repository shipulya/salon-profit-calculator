// profit.h — расчёт прибыли салона за период, формулы (1.1)–(1.8)
#pragma once
#include <iosfwd>
#include <map>
#include <string>

#include "datastore.h"
#include "date.h"
#include "utils.h"

namespace salon {

// Накопленные суммы по группе заказов (салон в целом, мастер или вид услуг)
struct ProfitTotals {
    int orders = 0;              // количество заказов
    double revenue = 0.0;        // выручка
    double materials = 0.0;      // материальные затраты
    double masterPay = 0.0;      // оплата труда мастеров

    double cost() const { return materials + masterPay; }            // себестоимость, формула (1.2)
    double grossProfit() const { return revenue - cost(); }          // валовая прибыль, формула (1.4)

    // перегруженные операторы сложения накопленных сумм
    ProfitTotals& operator+=(const ProfitTotals& other);
    friend ProfitTotals operator+(ProfitTotals left, const ProfitTotals& right) { return left += right; }
};

// Отчёт о прибыли за период
class ProfitReport {
public:
    Date from, to;
    std::string salonName;
    double taxRate = 0.0;                                    // ставка налога, %
    ProfitTotals totals;                                     // итог по салону
    double fixedExpenses = 0.0;                              // постоянные расходы за период
    std::map<ExpenseCategory, double> expensesByCategory;    // расходы по статьям
    std::map<int, ProfitTotals> byMaster;                    // группировка по мастерам
    std::map<Category, ProfitTotals> byCategory;             // группировка по видам услуг
    std::map<int, std::string> masterNames;

    double profitBeforeTax() const { return totals.grossProfit() - fixedExpenses; }   // формула (1.5)
    double tax() const { return util::round2(totals.revenue * taxRate / 100.0); }       // формула (1.6)
    double netProfit() const { return profitBeforeTax() - tax(); }                    // формула (1.7)
    bool hasRevenue() const { return totals.revenue > 0.0; }
    double profitability() const;                            // формула (1.8); при нулевой выручке — исключение

    // вывод отчёта в любой поток: на экран или в файл
    friend std::ostream& operator<<(std::ostream& out, const ProfitReport& report);
};

class ProfitCalculator {
public:
    explicit ProfitCalculator(const DataStore& store) : store_(store) {}
    ProfitReport calculate(const Date& from, const Date& to) const;

    // показатели одного заказа в виде накопленных сумм
    static ProfitTotals totalsOf(const Order& order);

private:
    const DataStore& store_;     // ссылка на хранилище: данные не копируются
};

}  // namespace salon
