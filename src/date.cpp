// date.cpp — реализация класса Date
#include "date.h"

#include <cstdio>
#include <ctime>
#include <iostream>

#include "exceptions.h"

namespace salon {

Date::Date(int day, int month, int year) : day_(day), month_(month), year_(year) {
    if (!isValid(day, month, year)) {
        throw ValidationException("дата " + std::to_string(day) + "." + std::to_string(month) + "." +
                                  std::to_string(year) + " не существует");
    }
}

bool Date::isLeapYear(int year) { return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0; }

int Date::daysInMonth(int month, int year) {
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12) return 0;
    return (month == 2 && isLeapYear(year)) ? 29 : days[month - 1];
}

bool Date::isValid(int day, int month, int year) {
    return year >= 2000 && year <= 2100 && month >= 1 && month <= 12 && day >= 1 &&
           day <= daysInMonth(month, year);
}

Date Date::today() {
    std::time_t now = std::time(nullptr);
    std::tm* local = std::localtime(&now);
    return Date(local->tm_mday, local->tm_mon + 1, local->tm_year + 1900);
}

Date Date::parse(const std::string& text) {
    int d = 0, m = 0, y = 0;
    char tail = 0;
    // формат строго ДД.ММ.ГГГГ: три числа, разделённые точками, без лишних символов
    if (text.size() != 10 || std::sscanf(text.c_str(), "%2d.%2d.%4d%c", &d, &m, &y, &tail) != 3) {
        throw ValidationException("дата «" + text + "» должна быть записана в формате ДД.ММ.ГГГГ");
    }
    return Date(d, m, y);
}

std::string Date::toString() const {
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%02d.%02d.%04d", day_, month_, year_);
    return buffer;
}

long Date::dayNumber() const {
    long days = day_;
    for (int y = 2000; y < year_; ++y) days += isLeapYear(y) ? 366 : 365;
    for (int m = 1; m < month_; ++m) days += daysInMonth(m, year_);
    return days;
}

int Date::operator-(const Date& o) const { return static_cast<int>(dayNumber() - o.dayNumber()); }

std::ostream& operator<<(std::ostream& out, const Date& date) { return out << date.toString(); }

std::istream& operator>>(std::istream& in, Date& date) {
    std::string token;
    if (in >> token) {
        try {
            date = Date::parse(token);
        } catch (const ValidationException&) {
            in.setstate(std::ios::failbit);      // сообщаем об ошибке через состояние потока
        }
    }
    return in;
}

}  // namespace salon
