// console.cpp — реализация консольного ввода-вывода для Windows и macOS
#include "console.h"

#include <iostream>

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <conio.h>
#include <windows.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

namespace salon {
namespace console {

#ifdef _WIN32
namespace {
bool stdinIsConsole() {
    DWORD mode = 0;
    return GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE), &mode) != 0;
}

std::string toUtf8(const std::wstring& wide) {
    if (wide.empty()) return "";
    int size = WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), nullptr, 0, nullptr, nullptr);
    std::string result(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.data(), static_cast<int>(wide.size()), &result[0], size, nullptr, nullptr);
    return result;
}
}  // namespace
#endif

void init() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);     // вывод кириллицы в кодировке UTF-8
    SetConsoleCP(CP_UTF8);
#endif
}

std::string readLine(const std::string& prompt) {
    std::cout << prompt << std::flush;
#ifdef _WIN32
    if (stdinIsConsole()) {          // чтение в Юникоде: кириллица вводится корректно в любой кодовой странице
        wchar_t buffer[1024];
        DWORD read = 0;
        if (!ReadConsoleW(GetStdHandle(STD_INPUT_HANDLE), buffer, 1023, &read, nullptr) || read == 0) {
            throw EndOfInput();
        }
        std::wstring wide(buffer, read);
        if (!wide.empty() && wide[0] == 0x1A) throw EndOfInput();        // Ctrl+Z
        while (!wide.empty() && (wide.back() == L'\n' || wide.back() == L'\r')) wide.pop_back();
        return util::trim(toUtf8(wide));
    }
#endif
    std::string line;
    if (!std::getline(std::cin, line)) {                     // контроль состояния потока ввода
        std::cin.clear();
        throw EndOfInput();
    }
    return util::trim(line);
}

std::string readPassword(const std::string& prompt) {
#ifdef _WIN32
    if (stdinIsConsole()) {
        std::cout << prompt << std::flush;
        std::wstring wide;
        while (true) {
            wint_t ch = _getwch();
            if (ch == L'\r' || ch == L'\n') break;
            if (ch == 3 || ch == 0x1A) throw EndOfInput();   // Ctrl+C, Ctrl+Z
            if (ch == 0 || ch == 0xE0) {                     // функциональные клавиши пропускаются
                _getwch();
                continue;
            }
            if (ch == L'\b') {
                if (!wide.empty()) {
                    wide.pop_back();
                    std::cout << "\b \b" << std::flush;
                }
                continue;
            }
            wide.push_back(static_cast<wchar_t>(ch));
            std::cout << '*' << std::flush;
        }
        std::cout << std::endl;
        return toUtf8(wide);
    }
    return readLine(prompt);
#else
    termios oldSettings{};
    bool terminal = isatty(STDIN_FILENO) && tcgetattr(STDIN_FILENO, &oldSettings) == 0;
    if (terminal) {
        termios hidden = oldSettings;
        hidden.c_lflag &= ~static_cast<tcflag_t>(ECHO);      // отключаем отображение вводимых символов
        tcsetattr(STDIN_FILENO, TCSANOW, &hidden);
    }
    std::string password;
    try {
        password = readLine(prompt);
    } catch (...) {
        if (terminal) tcsetattr(STDIN_FILENO, TCSANOW, &oldSettings);
        throw;                                               // повторная генерация исключения
    }
    if (terminal) {
        tcsetattr(STDIN_FILENO, TCSANOW, &oldSettings);
        std::cout << std::endl;
    }
    return password;
#endif
}

bool confirm(const std::string& question) {
    while (true) {
        std::string answer = util::toLower(readLine(question + " (д/н): "));
        if (answer == "д" || answer == "да" || answer == "y" || answer == "yes") return true;
        if (answer == "н" || answer == "нет" || answer == "n" || answer == "no") return false;
        error("введите «д» (да) или «н» (нет)");
    }
}

void pause() { readLine("\nНажмите Enter для продолжения..."); }

void title(const std::string& text) {
    std::cout << '\n' << std::string(78, '=') << '\n' << "  " << text << '\n' << std::string(78, '=') << '\n';
}

void info(const std::string& text) { std::cout << text << std::endl; }
void success(const std::string& text) { std::cout << "[Готово] " << text << std::endl; }
void error(const std::string& text) { std::cout << "[!] Ошибка ввода: " << text << std::endl; }
void error(const AppException& exception) { std::cout << "[!] " << exception.fullMessage() << std::endl; }

int menu(const std::string& heading, const std::vector<std::string>& options, const std::string& exitText) {
    title(heading);
    for (std::size_t i = 0; i < options.size(); ++i) {
        std::cout << "  " << (i + 1) << " – " << options[i] << '\n';
    }
    std::cout << "  0 – " << exitText << '\n';
    return readNumber<int>("Ваш выбор: ", 0, static_cast<int>(options.size()));
}

std::string readText(const std::string& prompt, std::size_t minLength, std::size_t maxLength) {
    while (true) {
        std::string text = readLine(prompt);
        std::size_t len = util::length(text);
        if (text.find(';') != std::string::npos) {
            error("символ «;» использовать нельзя");
        } else if (len < minLength || len > maxLength) {
            error("длина должна быть от " + std::to_string(minLength) + " до " + std::to_string(maxLength) +
                  " символов");
        } else {
            return text;
        }
    }
}

std::string readText(const std::string& prompt, std::size_t minLength, std::size_t maxLength,
                     const std::string& current) {
    while (true) {
        std::string text = readLine(prompt + " [" + current + "]: ");
        if (text.empty()) return current;
        std::size_t len = util::length(text);
        if (text.find(';') != std::string::npos) {
            error("символ «;» использовать нельзя");
        } else if (len < minLength || len > maxLength) {
            error("длина должна быть от " + std::to_string(minLength) + " до " + std::to_string(maxLength) +
                  " символов");
        } else {
            return text;
        }
    }
}

Date readDate(const std::string& prompt) {
    while (true) {
        try {
            return Date::parse(readLine(prompt));
        } catch (const ValidationException& exception) {
            error(exception);
        }
    }
}

Date readDate(const std::string& prompt, const Date& current) {
    while (true) {
        std::string text = readLine(prompt + " [" + current.toString() + "]: ");
        if (text.empty()) return current;
        try {
            return Date::parse(text);
        } catch (const ValidationException& exception) {
            error(exception);
        }
    }
}

}  // namespace console
}  // namespace salon
