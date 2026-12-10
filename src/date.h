// date.h — класс календарной даты с перегруженными операторами
#pragma once
#include <iosfwd>
#include <string>

namespace salon {

class Date {
public:
    Date() : day_(1), month_(1), year_(2000) {}
    Date(int day, int month, int year);          // проверяет корректность, иначе ValidationException

    // статические методы: не требуют объекта
    static bool isLeapYear(int year);
    static int daysInMonth(int month, int year);
    static bool isValid(int day, int month, int year);
    static Date today();
    static Date parse(const std::string& text);  // «ДД.ММ.ГГГГ»

    int day() const { return day_; }
    int month() const { return month_; }
    int year() const { return year_; }
    std::string toString() const;                // «ДД.ММ.ГГГГ»

    // операторы сравнения (встроенные функции)
    bool operator==(const Date& o) const { return key() == o.key(); }
    bool operator!=(const Date& o) const { return !(*this == o); }
    bool operator<(const Date& o) const { return key() < o.key(); }
    bool operator<=(const Date& o) const { return key() <= o.key(); }
    bool operator>(const Date& o) const { return key() > o.key(); }
    bool operator>=(const Date& o) const { return key() >= o.key(); }
    int operator-(const Date& o) const;          // разность дат в днях

    // дружественные операторы потокового ввода-вывода
    friend std::ostream& operator<<(std::ostream& out, const Date& date);
    friend std::istream& operator>>(std::istream& in, Date& date);

private:
    int key() const { return year_ * 10000 + month_ * 100 + day_; }
    long dayNumber() const;                      // число дней от начала отсчёта
    int day_, month_, year_;
};

}  // namespace salon
