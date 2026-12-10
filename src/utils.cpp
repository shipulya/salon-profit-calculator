// utils.cpp — реализация вспомогательных функций
#include "utils.h"

#include <cstdio>
#include <istream>

namespace salon {
namespace util {

std::string trim(std::string text) {
    const char* spaces = " \t\r\n";
    text.erase(0, text.find_first_not_of(spaces));
    text.erase(text.find_last_not_of(spaces) + 1);
    return text;
}

std::vector<std::string> split(const std::string& line, char delimiter) {
    std::vector<std::string> fields;
    std::string field;
    for (char c : line) {
        if (c == delimiter) {
            fields.push_back(trim(field));
            field.clear();
        } else {
            field += c;
        }
    }
    fields.push_back(trim(field));
    return fields;
}

// Перевод в нижний регистр: ASCII и двухбайтовые символы кириллицы в кодировке UTF-8
std::string toLower(const std::string& text) {
    std::string result;
    result.reserve(text.size());
    for (std::size_t i = 0; i < text.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if (c < 0x80) {
            result += static_cast<char>(c >= 'A' && c <= 'Z' ? c + 32 : c);
        } else if ((c == 0xD0 || c == 0xD1) && i + 1 < text.size()) {
            unsigned char next = static_cast<unsigned char>(text[i + 1]);
            unsigned code = ((c & 0x1Fu) << 6) | (next & 0x3Fu);     // код символа Юникода
            if (code >= 0x410 && code <= 0x42F) code += 0x20;        // А..Я → а..я
            else if (code == 0x401) code = 0x451;                    // Ё → ё
            result += static_cast<char>(0xC0 | (code >> 6));
            result += static_cast<char>(0x80 | (code & 0x3F));
            ++i;
        } else {
            result += static_cast<char>(c);
        }
    }
    return result;
}

bool containsIgnoreCase(const std::string& text, const std::string& part) {
    return toLower(text).find(toLower(part)) != std::string::npos;
}

std::size_t length(const std::string& text) {
    std::size_t count = 0;
    for (unsigned char c : text) {
        if ((c & 0xC0) != 0x80) ++count;         // байты продолжения UTF-8 не считаются
    }
    return count;
}

std::string cut(const std::string& text, std::size_t maxLength) {
    if (length(text) <= maxLength) return text;
    std::string result;
    std::size_t count = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if ((c & 0xC0) != 0x80 && ++count > maxLength - 1) break;
        result += text[i];
    }
    return result + "…";
}

std::string pad(const std::string& text, std::size_t width) {
    std::string result = cut(text, width);
    std::size_t len = length(result);
    return len < width ? result + std::string(width - len, ' ') : result;
}

std::string padLeft(const std::string& text, std::size_t width) {
    std::string result = cut(text, width);
    std::size_t len = length(result);
    return len < width ? std::string(width - len, ' ') + result : result;
}

std::string fixed2(double value) {
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%.2f", round2(value) + 0.0);
    std::string s = buffer;
    return s == "-0.00" ? "0.00" : s;
}

std::string money(double value) {
    std::string digits = fixed2(std::fabs(value));
    std::string whole = digits.substr(0, digits.size() - 3);
    std::string grouped;
    for (std::size_t i = 0; i < whole.size(); ++i) {
        if (i != 0 && (whole.size() - i) % 3 == 0) grouped += ' ';   // разделитель групп разрядов
        grouped += whole[i];
    }
    bool negative = round2(value) < 0;
    return (negative ? "-" : "") + grouped + digits.substr(digits.size() - 3);
}

bool nextDataLine(std::istream& in, std::string& line) {
    while (std::getline(in, line)) {
        // удаляем метку порядка байтов UTF-8, которую могут добавить редакторы Windows
        if (line.size() >= 3 && line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.erase(0, 3);
        std::string content = trim(line);
        if (content.empty() || content[0] == '#') continue;
        line = content;
        return true;
    }
    return false;
}

}  // namespace util
}  // namespace salon
