// entity.h — абстрактный базовый класс всех записей, хранящихся в файлах
#pragma once
#include <iosfwd>
#include <string>
#include <vector>

namespace salon {

class Entity {
public:
    explicit Entity(int id = 0) : id_(id) { ++liveObjects_; }
    Entity(const Entity& other) : id_(other.id_) { ++liveObjects_; }
    Entity& operator=(const Entity& other) = default;
    virtual ~Entity() { --liveObjects_; }                    // виртуальный деструктор

    int id() const { return id_; }
    void setId(int id) { id_ = id; }

    virtual std::string typeName() const = 0;                // название вида записи

    static int liveObjects() { return liveObjects_; }        // статический метод: счётчик объектов

    // дружественные операторы: единый способ записи в поток и чтения из потока
    friend std::ostream& operator<<(std::ostream& out, const Entity& entity);
    friend std::istream& operator>>(std::istream& in, Entity& entity);

protected:
    virtual void write(std::ostream& out) const = 0;         // чисто виртуальные функции
    virtual void read(std::istream& in) = 0;

    // читает строку данных, делит её на поля и проверяет их количество
    static std::vector<std::string> readFields(std::istream& in, std::size_t expected,
                                               const std::string& what);
    // проверка текстового поля: длина и отсутствие разделителя «;»
    static void checkText(const std::string& value, std::size_t minLength, std::size_t maxLength,
                          const std::string& fieldName);

private:
    int id_;
    static int liveObjects_;                                 // статическое поле
};

}  // namespace salon
