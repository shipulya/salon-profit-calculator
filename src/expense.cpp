// expense.cpp — реализация класса Expense
#include "expense.h"

#include <iostream>

#include "exceptions.h"
#include "utils.h"

namespace salon {

const std::vector<ExpenseCategory>& allExpenseCategories() {
    static const std::vector<ExpenseCategory> list = {
        ExpenseCategory::Rent,        ExpenseCategory::Utilities, ExpenseCategory::Salary,
        ExpenseCategory::Advertising, ExpenseCategory::Equipment, ExpenseCategory::Other};
    return list;
}

std::string expenseCode(ExpenseCategory category) {
    switch (category) {
        case ExpenseCategory::Rent: return "RENT";
        case ExpenseCategory::Utilities: return "UTILITIES";
        case ExpenseCategory::Salary: return "SALARY";
        case ExpenseCategory::Advertising: return "ADVERTISING";
        case ExpenseCategory::Equipment: return "EQUIPMENT";
        case ExpenseCategory::Other: return "OTHER";
    }
    return "";
}

std::string expenseName(ExpenseCategory category) {
    switch (category) {
        case ExpenseCategory::Rent: return "Аренда";
        case ExpenseCategory::Utilities: return "Коммунальные услуги";
        case ExpenseCategory::Salary: return "Оклады персонала";
        case ExpenseCategory::Advertising: return "Реклама";
        case ExpenseCategory::Equipment: return "Обслуживание оборудования";
        case ExpenseCategory::Other: return "Прочие";
    }
    return "";
}

ExpenseCategory expenseFromCode(const std::string& code) {
    for (ExpenseCategory category : allExpenseCategories()) {
        if (expenseCode(category) == code) return category;
    }
    throw ValidationException("неизвестная статья расхода «" + code + "»");
}

void Expense::setAmount(double amount) {
    if (amount <= 0.0 || amount > 1000000.0) {
        throw ValidationException("сумма расхода должна быть больше 0 и не более 1 000 000 руб.");
    }
    amount_ = util::round2(amount);
}

void Expense::setDescription(const std::string& description) {
    checkText(description, 0, 80, "комментарий");
    description_ = description;
}

// Формат строки: id;date;category;amount;description
void Expense::write(std::ostream& out) const {
    out << id() << ';' << date_ << ';' << expenseCode(category_) << ';' << util::fixed2(amount_) << ';'
        << description_;
}

void Expense::read(std::istream& in) {
    std::vector<std::string> f = readFields(in, 5, "расход");
    setId(util::parseNumber<int>(f[0], "id"));
    if (id() <= 0) throw ValidationException("идентификатор должен быть больше 0");
    date_ = Date::parse(f[1]);
    category_ = expenseFromCode(f[2]);
    setAmount(util::parseNumber<double>(f[3], "amount"));
    setDescription(f[4]);
}

}  // namespace salon
