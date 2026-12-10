// sha256.h — хеширование паролей: SHA-256 (FIPS 180-4) и генерация соли
#pragma once
#include <string>

namespace salon {
namespace crypto {

std::string sha256(const std::string& message);                 // хеш в виде 64 шестнадцатеричных символов
std::string generateSalt(std::size_t length = 16);              // случайная соль из букв и цифр
std::string hashPassword(const std::string& salt, const std::string& password);

}  // namespace crypto
}  // namespace salon
