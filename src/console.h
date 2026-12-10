// console.h — ввод с клавиатуры с контролем ошибок и вывод служебных сообщений
#pragma once
#include <algorithm>
#include <string>
#include <vector>

#include "date.h"
#include "exceptions.h"
#include "utils.h"

namespace salon {
namespace console {

void init();                                                 // настройка кодировки консоли
std::string readLine(const std::string& prompt = "");        // EndOfInput, если ввод закрыт
std::string readPassword(const std::string& prompt);         // ввод без отображения символов
bool confirm(const std::string& question);                   // вопрос «да/нет»
void pause();
void title(const std::string& text);
void info(const std::string& text);
void success(const std::string& text);
void error(const std::string& text);
void error(const AppException& exception);                   // перегрузка: вывод по объекту исключения

// Вывод пронумерованного меню и чтение выбранного пункта (0 — пункт выхода)
int menu(const std::string& heading, const std::vector<std::string>& options, const std::string& exitText);

// Ввод строки заданной длины; во втором варианте пустой ввод оставляет текущее значение
std::string readText(const std::string& prompt, std::size_t minLength, std::size_t maxLength);
std::string readText(const std::string& prompt, std::size_t minLength, std::size_t maxLength,
                     const std::string& current);

Date readDate(const std::string& prompt);
Date readDate(const std::string& prompt, const Date& current);

inline std::string show(int value) { return std::to_string(value); }
inline std::string show(double value) { return util::fixed2(value); }

// Шаблонная функция ввода числа из диапазона [min, max]; повторяет запрос до корректного ввода
template <typename T>
T readNumber(const std::string& prompt, T min, T max) {
    while (true) {
        std::string text = readLine(prompt);
        std::replace(text.begin(), text.end(), ',', '.');    // допускается десятичная запятая
        try {
            T value = util::parseNumber<T>(text, "число");
            if (value < min || value > max) {
                throw InputException("значение должно быть в диапазоне от " + show(min) + " до " + show(max));
            }
            return value;
        } catch (const InputException& exception) {
            error(exception);
        }
    }
}

// Перегрузка: пустой ввод оставляет текущее значение
template <typename T>
T readNumber(const std::string& prompt, T min, T max, T current) {
    while (true) {
        std::string text = readLine(prompt + " [" + show(current) + "]: ");
        if (util::isBlank(text)) return current;
        std::replace(text.begin(), text.end(), ',', '.');
        try {
            T value = util::parseNumber<T>(text, "число");
            if (value < min || value > max) {
                throw InputException("значение должно быть в диапазоне от " + show(min) + " до " + show(max));
            }
            return value;
        } catch (const InputException& exception) {
            error(exception);
        }
    }
}

// Шаблонная функция выбора одного значения из списка; name — функция получения названия значения
template <typename T, typename NameFunction>
T choose(const std::string& heading, const std::vector<T>& values, NameFunction name) {
    info(heading);
    for (std::size_t i = 0; i < values.size(); ++i) {
        info("  " + std::to_string(i + 1) + " – " + name(values[i]));
    }
    int number = readNumber<int>("Ваш выбор: ", 1, static_cast<int>(values.size()));
    return values[static_cast<std::size_t>(number - 1)];
}

// Повторяет ввод, пока метод установки значения не примет его без исключения
template <typename Reader, typename Setter>
void askUntilValid(Reader read, Setter set) {
    while (true) {
        try {
            set(read());
            return;
        } catch (const ValidationException& exception) {
            error(exception);
        }
    }
}

}  // namespace console
}  // namespace salon
