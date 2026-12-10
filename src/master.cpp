// master.cpp — реализация класса Master
#include "master.h"

#include <iostream>

#include "exceptions.h"
#include "user.h"
#include "utils.h"

namespace salon {

void Master::setFullName(const std::string& fullName) {
    checkText(fullName, 3, 60, "ФИО мастера");
    fullName_ = fullName;
}

void Master::setPercent(double percent) {
    if (percent < 10.0 || percent > 70.0) throw ValidationException("процент оплаты мастера должен быть от 10 до 70 %");
    percent_ = util::round2(percent);
}

void Master::setExperience(int years) {
    if (years < 0 || years > 60) throw ValidationException("стаж мастера должен быть от 0 до 60 лет");
    experience_ = years;
}

void Master::setPhone(const std::string& phone) {
    User::validatePhone(phone);          // используется статический метод другого класса
    phone_ = phone;
}

// Формат строки: id;fullName;category;percent;experience;phone;active
void Master::write(std::ostream& out) const {
    out << id() << ';' << fullName_ << ';' << categoryCode(category_) << ';' << util::fixed2(percent_) << ';'
        << experience_ << ';' << phone_ << ';' << (active_ ? 1 : 0);
}

void Master::read(std::istream& in) {
    std::vector<std::string> f = readFields(in, 7, "мастер");
    setId(util::parseNumber<int>(f[0], "id"));
    if (id() <= 0) throw ValidationException("идентификатор должен быть больше 0");
    setFullName(f[1]);
    category_ = categoryFromCode(f[2]);
    setPercent(util::parseNumber<double>(f[3], "percent"));
    setExperience(util::parseNumber<int>(f[4], "experience"));
    setPhone(f[5]);
    active_ = util::parseNumber<int>(f[6], "active") != 0;
}

}  // namespace salon
