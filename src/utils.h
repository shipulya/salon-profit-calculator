// utils.h — вспомогательные функции работы со строками и числами
#pragma once
#include <cmath>
#include <iosfwd>
#include <sstream>
#include <string>
#include <vector>

#include "exceptions.h"

namespace salon {
namespace util {

// ── встроенные (inline) функции ────────────────────────────────────────────
inline double round2(double value) { return std::round(value * 100.0) / 100.0; }
inline double percentOf(double value, double percent) { return value * percent / 100.0; }
inline bool isBlank(const std::string& s) { return s.find_first_not_of(" \t\r\n") == std::string::npos; }

// ── строки ─────────────────────────────────────────────────────────────────
std::string trim(std::string text);                              // параметр передаётся по значению
std::vector<std::string> split(const std::string& line, char delimiter);
std::string toLower(const std::string& text);                    // латиница и кириллица (UTF-8)
bool containsIgnoreCase(const std::string& text, const std::string& part);
std::size_t length(const std::string& text);                     // число символов, а не байтов UTF-8
std::string cut(const std::string& text, std::size_t maxLength); // обрезка до maxLength символов
std::string pad(const std::string& text, std::size_t width);     // дополнение пробелами справа
std::string padLeft(const std::string& text, std::size_t width); // дополнение пробелами слева

// ── числа ──────────────────────────────────────────────────────────────────
std::string fixed2(double value);                                // «18450.00» — для файлов
std::string money(double value);                                 // «18 450.00» — для экрана и отчётов

// Шаблонная функция: преобразование строки в число с контролем ошибок потока
template <typename T>
T parseNumber(const std::string& text, const std::string& fieldName) {
    std::istringstream stream(trim(text));
    T value{};
    stream >> value;
    if (stream.fail() || !stream.eof()) {        // не число либо после числа остались символы
        throw InputException("поле «" + fieldName + "»: значение «" + text + "» не является числом");
    }
    return value;
}

// Чтение следующей содержательной строки файла (пустые строки и комментарии «#» пропускаются)
bool nextDataLine(std::istream& in, std::string& line);

}  // namespace util
}  // namespace salon
