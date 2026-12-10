// expense.h — постоянный расход салона
#pragma once
#include <string>
#include <vector>

#include "date.h"
#include "entity.h"

namespace salon {

enum class ExpenseCategory { Rent, Utilities, Salary, Advertising, Equipment, Other };

const std::vector<ExpenseCategory>& allExpenseCategories();
std::string expenseCode(ExpenseCategory category);           // RENT, UTILITIES, ...
std::string expenseName(ExpenseCategory category);           // «Аренда», ...
ExpenseCategory expenseFromCode(const std::string& code);

class Expense final : public Entity {
public:
    Expense() : category_(ExpenseCategory::Other), amount_(0.0) {}

    std::string typeName() const override { return "Расход"; }

    const Date& date() const { return date_; }
    ExpenseCategory category() const { return category_; }
    double amount() const { return amount_; }
    const std::string& description() const { return description_; }

    void setDate(const Date& date) { date_ = date; }
    void setCategory(ExpenseCategory category) { category_ = category; }
    void setAmount(double amount);
    void setDescription(const std::string& description);

protected:
    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    Date date_;
    ExpenseCategory category_;
    double amount_;
    std::string description_;
};

}  // namespace salon
