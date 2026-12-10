// exceptions.h — собственная иерархия классов исключений приложения
#pragma once
#include <exception>
#include <stdexcept>
#include <string>

namespace salon {

// Базовый класс всех ошибок приложения
class AppException : public std::runtime_error {
public:
    explicit AppException(const std::string& message) : std::runtime_error(message) {}
    // Название категории ошибки (переопределяется в производных классах)
    virtual std::string category() const { return "Ошибка"; }
    std::string fullMessage() const { return category() + ": " + what(); }
};

// Некорректный ввод пользователя
class InputException : public AppException {
public:
    explicit InputException(const std::string& message) : AppException(message) {}
    std::string category() const override { return "Ошибка ввода"; }
};

// Ошибка открытия, чтения или записи файла
class FileException : public AppException {
public:
    FileException(const std::string& fileName, const std::string& message)
        : AppException(message + " (" + fileName + ")"), fileName_(fileName) {}
    std::string category() const override { return "Ошибка работы с файлом"; }
    const std::string& fileName() const { return fileName_; }

private:
    std::string fileName_;
};

// Ошибка авторизации или недостаток прав
class AuthException : public AppException {
public:
    explicit AuthException(const std::string& message) : AppException(message) {}
    std::string category() const override { return "Ошибка авторизации"; }
};

// Запись с указанным идентификатором не найдена
class NotFoundException : public AppException {
public:
    NotFoundException(const std::string& entityName, int id)
        : AppException("запись «" + entityName + "» с идентификатором " + std::to_string(id) + " не найдена"),
          id_(id) {}
    explicit NotFoundException(const std::string& message) : AppException(message), id_(0) {}
    std::string category() const override { return "Запись не найдена"; }
    int id() const { return id_; }

private:
    int id_;
};

// Нарушение ограничений предметной области (отрицательная цена, неверная дата и т. п.)
class ValidationException : public AppException {
public:
    explicit ValidationException(const std::string& message) : AppException(message) {}
    std::string category() const override { return "Недопустимое значение"; }
};

// Поток ввода закрыт (конец ввода) — работа программы завершается
class EndOfInput : public std::exception {
public:
    const char* what() const noexcept override { return "ввод завершён"; }
};

}  // namespace salon
