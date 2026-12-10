// user.cpp — реализация классов пользователей
#include "user.h"

#include <cctype>
#include <iostream>

#include "exceptions.h"
#include "sha256.h"
#include "utils.h"

namespace salon {

// ── User ───────────────────────────────────────────────────────────────────
void User::validateLogin(const std::string& login) {
    if (login.size() < 3 || login.size() > 20) {
        throw ValidationException("логин должен содержать от 3 до 20 символов");
    }
    for (unsigned char c : login) {
        if (!std::isalnum(c) || c >= 0x80) {
            throw ValidationException("логин может состоять только из латинских букв и цифр");
        }
    }
}

void User::validatePassword(const std::string& password) {
    if (util::length(password) < MIN_PASSWORD_LENGTH || util::length(password) > 32) {
        throw ValidationException("пароль должен содержать от 4 до 32 символов");
    }
    if (password.find(' ') != std::string::npos) {
        throw ValidationException("пароль не должен содержать пробелы");
    }
}

void User::validatePhone(const std::string& phone) {
    bool ok = phone.size() == 13 && phone.compare(0, 4, "+375") == 0;
    for (std::size_t i = 4; ok && i < phone.size(); ++i) ok = std::isdigit(static_cast<unsigned char>(phone[i])) != 0;
    if (!ok) throw ValidationException("телефон должен иметь формат +375XXXXXXXXX");
}

void User::setLogin(const std::string& login) {
    validateLogin(login);
    login_ = login;
}

void User::setFullName(const std::string& fullName) {
    checkText(fullName, 3, 60, "ФИО");
    fullName_ = fullName;
}

void User::setPhone(const std::string& phone) {
    validatePhone(phone);
    phone_ = phone;
}

void User::setPassword(const std::string& password) {
    validatePassword(password);
    salt_ = crypto::generateSalt();                  // новая соль при каждой смене пароля
    hash_ = crypto::hashPassword(salt_, password);   // в памяти и в файле хранится только хеш
}

bool User::checkPassword(const std::string& password) const {
    return crypto::hashPassword(salt_, password) == hash_;
}

// Формат строки: role;id;login;salt;hash;fullName;phone;active;extra1;extra2
void User::write(std::ostream& out) const {
    out << roleCode() << ';' << id() << ';' << login_ << ';' << salt_ << ';' << hash_ << ';' << fullName_ << ';'
        << phone_ << ';' << (active_ ? 1 : 0) << ';' << extra1() << ';' << extra2();
}

void User::read(std::istream& in) {
    std::vector<std::string> f = readFields(in, 10, "учётная запись");
    if (f[0] != roleCode()) throw ValidationException("код роли «" + f[0] + "» не соответствует объекту");
    setId(util::parseNumber<int>(f[1], "id"));
    if (id() <= 0) throw ValidationException("идентификатор должен быть больше 0");
    setLogin(f[2]);
    if (f[3].size() != 16 || f[4].size() != 64) throw ValidationException("повреждены соль или хеш пароля");
    salt_ = f[3];
    hash_ = f[4];
    setFullName(f[5]);
    setPhone(f[6]);
    active_ = util::parseNumber<int>(f[7], "active") != 0;
    readExtra(f[8], f[9]);                           // поля, зависящие от роли
}

// ── Employee ───────────────────────────────────────────────────────────────
void Employee::setPosition(const std::string& position) {
    checkText(position, 2, 40, "должность");
    position_ = position;
}

std::string Employee::details() const { return position_ + ", с " + hireDate_.toString(); }

void Employee::readExtra(const std::string& first, const std::string& second) {
    setPosition(first);
    hireDate_ = Date::parse(second);
}

// ── Client ─────────────────────────────────────────────────────────────────
void Client::setDiscount(double discount) {
    if (discount < 0.0 || discount > MAX_DISCOUNT) {
        throw ValidationException("скидка клиента должна быть от 0 до 30 %");
    }
    discount_ = discount;
}

std::string Client::details() const {
    return "скидка " + util::fixed2(discount_) + " %, с " + regDate_.toString();
}

std::string Client::extra1() const { return util::fixed2(discount_); }

void Client::readExtra(const std::string& first, const std::string& second) {
    setDiscount(util::parseNumber<double>(first, "discount"));
    regDate_ = Date::parse(second);
}

}  // namespace salon
