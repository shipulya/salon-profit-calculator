// menu.h — иерархия меню: Menu → UserMenu → AdminMenu / ManagerMenu / ClientMenu; Menu → StartMenu
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "browser.h"
#include "datastore.h"

namespace salon {

// Пункт меню: текст и действие
struct MenuItem {
    std::string text;
    std::function<void()> action;
    bool pauseAfter = true;      // ждать нажатия Enter после выполнения (для подменю — нет)
};

// ── Абстрактное меню (паттерн «Шаблонный метод») ───────────────────────────
class Menu {
public:
    virtual ~Menu() = default;
    // Алгоритм работы меню одинаков для всех ролей; отличаются заголовок и набор пунктов
    void run();

protected:
    virtual std::string title() const = 0;
    virtual std::vector<MenuItem> items() = 0;
    virtual std::string exitText() const { return "Назад"; }

    // цикл «вывести пункты → прочитать выбор → выполнить действие с обработкой ошибок»
    static void loop(const std::string& title, const std::vector<MenuItem>& items, const std::string& exitText);
    // пункт, открывающий вложенное меню
    static MenuItem submenu(const std::string& title, std::vector<MenuItem> items);
};

// ── Меню авторизованного пользователя (абстрактный класс) ─────────────────
class UserMenu : public Menu {
public:
    UserMenu(DataStore& store, std::shared_ptr<User> user) : store_(store), user_(std::move(user)) {}

protected:
    std::string title() const override;
    std::string exitText() const override { return "Выйти из учётной записи"; }

    // операции, общие для нескольких ролей
    void changePassword();
    void showProfile() const;
    void profitReport() const;                               // расчёт прибыли за период
    void createOrder(const Client& client, bool byClient);   // оформление заказа
    void saveReceipt(const Order& order) const;

    // готовые «обозреватели» списков с поиском, сортировкой и фильтрацией
    Browser<Service> serviceBrowser(bool staff) const;
    Browser<Master> masterBrowser() const;
    Browser<Order> orderBrowser(int clientId = 0) const;     // clientId > 0 — только заказы клиента

    // запрос идентификатора и получение записи; nullptr — пользователь отказался (ввёл 0)
    template <typename T>
    std::shared_ptr<T> pick(const Repository<T>& repository, const std::string& prompt) const {
        int id = console::readNumber<int>(prompt + " (0 – отмена): ", 0, 1000000);
        if (id == 0) return nullptr;
        return repository.get(id);                           // NotFoundException, если записи нет
    }

    DataStore& store_;
    std::shared_ptr<User> user_;                             // текущий пользователь
};

// ── Меню администратора ───────────────────────────────────────────────────
class AdminMenu final : public UserMenu {
public:
    using UserMenu::UserMenu;                                // наследование конструктора

protected:
    std::vector<MenuItem> items() override;

private:
    Browser<User> userBrowser() const;
    void addUser();
    void editUser();
    void toggleUser();
    void resetPassword();
    void deleteUser();
    std::size_t activeAdmins() const;

    void addService();
    void editService();
    void toggleService();
    void deleteService();

    void addMaster();
    void editMaster();
    void toggleMaster();
    void deleteMaster();

    void editSettings();
};

// ── Меню менеджера салона ─────────────────────────────────────────────────
class ManagerMenu final : public UserMenu {
public:
    using UserMenu::UserMenu;

protected:
    std::vector<MenuItem> items() override;

private:
    void newOrder();
    void showOrder() const;
    void editOrder();
    void changeStatus(OrderStatus status);
    void deleteOrder();

    Browser<Expense> expenseBrowser() const;
    void addExpense();
    void editExpense();
    void deleteExpense();

    void showClients() const;
    void setClientDiscount();
};

// ── Меню клиента ──────────────────────────────────────────────────────────
class ClientMenu final : public UserMenu {
public:
    using UserMenu::UserMenu;

protected:
    std::vector<MenuItem> items() override;

private:
    Client& client() const;                                  // текущий пользователь как клиент
    void makeOrder();
    void showMyOrder() const;
    void cancelOrder();
    void editProfile();
};

// ── Начальное меню: вход, регистрация ─────────────────────────────────────
class StartMenu final : public Menu {
public:
    explicit StartMenu(DataStore& store) : store_(store) {}

protected:
    std::string title() const override;
    std::vector<MenuItem> items() override;
    std::string exitText() const override { return "Завершить работу"; }

private:
    void login();
    void registerClient();
    void about() const;
    void openSession(const std::shared_ptr<User>& user);

    DataStore& store_;
};

// Фабричная функция: создаёт меню, соответствующее роли пользователя
std::unique_ptr<UserMenu> makeMenu(DataStore& store, const std::shared_ptr<User>& user);

}  // namespace salon
