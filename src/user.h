// user.h — иерархия пользователей: Entity → User → Employee → Admin / Manager; User → Client
#pragma once
#include <string>

#include "date.h"
#include "entity.h"

namespace salon {

enum class Role { Admin, Manager, Client };

// ── Пользователь (абстрактный класс) ───────────────────────────────────────
class User : public Entity {
public:
    static const int MAX_LOGIN_ATTEMPTS = 3;                 // статическая константа класса
    static const std::size_t MIN_PASSWORD_LENGTH = 4;

    User() : active_(true) {}

    std::string typeName() const override { return "Пользователь"; }
    virtual Role role() const = 0;
    virtual std::string roleCode() const = 0;                // код роли в файле
    virtual std::string roleName() const = 0;                // название роли на русском языке
    virtual std::string details() const = 0;                 // сведения, зависящие от роли

    const std::string& login() const { return login_; }
    const std::string& fullName() const { return fullName_; }
    const std::string& phone() const { return phone_; }
    bool active() const { return active_; }

    void setLogin(const std::string& login);
    void setFullName(const std::string& fullName);
    void setPhone(const std::string& phone);
    void setActive(bool active) { active_ = active; }

    void setPassword(const std::string& password);           // создаёт новую соль и хеш
    bool checkPassword(const std::string& password) const;   // сравнивает хеш введённого пароля

    static void validateLogin(const std::string& login);
    static void validatePassword(const std::string& password);
    static void validatePhone(const std::string& phone);

protected:
    // общий порядок записи и чтения определён здесь, отличия вынесены в виртуальные функции
    void write(std::ostream& out) const final;
    void read(std::istream& in) final;
    virtual std::string extra1() const = 0;
    virtual std::string extra2() const = 0;
    virtual void readExtra(const std::string& first, const std::string& second) = 0;

private:
    std::string login_, salt_, hash_, fullName_, phone_;
    bool active_;
};

// ── Сотрудник салона (абстрактный класс, второй уровень наследования) ─────
class Employee : public User {
public:
    const std::string& position() const { return position_; }
    const Date& hireDate() const { return hireDate_; }
    void setPosition(const std::string& position);
    void setHireDate(const Date& date) { hireDate_ = date; }

    std::string details() const override;
    virtual bool canManageUsers() const = 0;                 // право управления учётными записями

protected:
    std::string extra1() const override { return position_; }
    std::string extra2() const override { return hireDate_.toString(); }
    void readExtra(const std::string& first, const std::string& second) override;

private:
    std::string position_;
    Date hireDate_;
};

// ── Администратор (третий уровень наследования) ───────────────────────────
class Admin final : public Employee {
public:
    Role role() const override { return Role::Admin; }
    std::string roleCode() const override { return "ADMIN"; }
    std::string roleName() const override { return "Администратор"; }
    bool canManageUsers() const override { return true; }
};

// ── Менеджер салона ───────────────────────────────────────────────────────
class Manager final : public Employee {
public:
    Role role() const override { return Role::Manager; }
    std::string roleCode() const override { return "MANAGER"; }
    std::string roleName() const override { return "Менеджер"; }
    bool canManageUsers() const override { return false; }
};

// ── Клиент ────────────────────────────────────────────────────────────────
class Client final : public User {
public:
    static constexpr double MAX_DISCOUNT = 30.0;             // наибольшая скидка, %

    Client() : discount_(0.0) {}

    Role role() const override { return Role::Client; }
    std::string roleCode() const override { return "CLIENT"; }
    std::string roleName() const override { return "Клиент"; }
    std::string details() const override;

    double discount() const { return discount_; }
    const Date& regDate() const { return regDate_; }
    void setDiscount(double discount);
    void setRegDate(const Date& date) { regDate_ = date; }

protected:
    std::string extra1() const override;
    std::string extra2() const override { return regDate_.toString(); }
    void readExtra(const std::string& first, const std::string& second) override;

private:
    double discount_;
    Date regDate_;
};

}  // namespace salon
