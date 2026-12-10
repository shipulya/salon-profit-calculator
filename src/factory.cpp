// factory.cpp — реализация фабрик
#include "factory.h"

#include "exceptions.h"

namespace salon {

std::shared_ptr<User> UserFactory::create(Role role) {
    switch (role) {
        case Role::Admin: return std::make_shared<Admin>();
        case Role::Manager: return std::make_shared<Manager>();
        case Role::Client: return std::make_shared<Client>();
    }
    throw ValidationException("неизвестная роль пользователя");
}

std::shared_ptr<User> UserFactory::create(const std::string& roleCode) {
    if (roleCode == "ADMIN") return create(Role::Admin);
    if (roleCode == "MANAGER") return create(Role::Manager);
    if (roleCode == "CLIENT") return create(Role::Client);
    throw ValidationException("неизвестная роль пользователя «" + roleCode + "»");
}

std::shared_ptr<Service> ServiceFactory::create(Category category) {
    switch (category) {
        case Category::Hair: return std::make_shared<HairService>();
        case Category::Nails: return std::make_shared<NailService>();
        case Category::Cosmetology: return std::make_shared<CosmetologyService>();
        case Category::Massage: return std::make_shared<MassageService>();
    }
    throw ValidationException("неизвестный вид услуги");
}

std::shared_ptr<Service> ServiceFactory::create(const std::string& categoryCode) {
    return create(categoryFromCode(categoryCode));   // categoryFromCode сообщит о неизвестном коде
}

}  // namespace salon
