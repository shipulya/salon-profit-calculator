// factory.h — паттерн «Фабричный метод»: создание объектов нужного класса по коду из файла
#pragma once
#include <memory>
#include <string>

#include "service.h"
#include "user.h"

namespace salon {

class UserFactory {
public:
    static std::shared_ptr<User> create(Role role);                      // перегруженные методы
    static std::shared_ptr<User> create(const std::string& roleCode);
};

class ServiceFactory {
public:
    static std::shared_ptr<Service> create(Category category);
    static std::shared_ptr<Service> create(const std::string& categoryCode);
};

}  // namespace salon
