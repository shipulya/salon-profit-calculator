// entity.cpp — общая часть реализации записей
#include "entity.h"

#include <iostream>

#include "exceptions.h"
#include "utils.h"

namespace salon {

int Entity::liveObjects_ = 0;    // определение статического поля

std::ostream& operator<<(std::ostream& out, const Entity& entity) {
    entity.write(out);           // вызов виртуальной функции: формат зависит от класса объекта
    return out;
}

std::istream& operator>>(std::istream& in, Entity& entity) {
    entity.read(in);
    return in;
}

std::vector<std::string> Entity::readFields(std::istream& in, std::size_t expected, const std::string& what) {
    std::string line;
    if (!util::nextDataLine(in, line)) {
        throw ValidationException(what + ": неожиданный конец данных");
    }
    std::vector<std::string> fields = util::split(line, ';');
    if (fields.size() != expected) {
        throw ValidationException(what + ": ожидалось полей – " + std::to_string(expected) + ", получено – " +
                                  std::to_string(fields.size()));
    }
    return fields;
}

void Entity::checkText(const std::string& value, std::size_t minLength, std::size_t maxLength,
                       const std::string& fieldName) {
    std::size_t len = util::length(value);
    if (len < minLength || len > maxLength) {
        throw ValidationException("поле «" + fieldName + "» должно содержать от " + std::to_string(minLength) +
                                  " до " + std::to_string(maxLength) + " символов");
    }
    if (value.find(';') != std::string::npos) {
        throw ValidationException("поле «" + fieldName + "» не должно содержать символ «;»");
    }
}

}  // namespace salon
