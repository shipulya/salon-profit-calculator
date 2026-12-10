// client_menu.cpp — функции клиента: прейскурант, оформление и отмена заказа, профиль
#include <iostream>

#include "menu.h"
#include "views.h"

namespace salon {

using std::cout;

std::vector<MenuItem> ClientMenu::items() {
    return {
        {"Прейскурант: просмотр, поиск, сортировка, фильтрация", [this] { serviceBrowser(false).run(); }, false},
        {"Мастера салона",
         [this] {
             view::printMasters(cout, store_.masters().filter([](const Master& m) { return m.active(); }));
         }},
        {"Записаться на услуги (оформить заказ)", [this] { makeOrder(); }},
        {"Мои заказы: просмотр, поиск, сортировка, фильтрация", [this] { orderBrowser(user_->id()).run(); }, false},
        {"Показать чек по заказу", [this] { showMyOrder(); }},
        {"Отменить заказ", [this] { cancelOrder(); }},
        {"Мой профиль", [this] { editProfile(); }},
        {"Сменить пароль", [this] { changePassword(); }},
    };
}

Client& ClientMenu::client() const {
    // приведение ссылки на базовый класс к производному; при несоответствии типа — std::bad_cast
    return dynamic_cast<Client&>(*user_);
}

void ClientMenu::makeOrder() {
    console::title("Запись на услуги");
    console::info("Ваша персональная скидка: " + util::fixed2(client().discount()) + " %.");
    createOrder(client(), true);
}

void ClientMenu::showMyOrder() const {
    int clientId = user_->id();
    view::printOrders(cout, store_.orders().filter([clientId](const Order& o) { return o.clientId() == clientId; }),
                      store_);
    std::shared_ptr<Order> order = pick(store_.orders(), "Номер заказа");
    if (!order) return;
    if (order->clientId() != clientId) throw AuthException("заказ принадлежит другому клиенту");
    view::printReceipt(cout, *order, store_);
}

void ClientMenu::cancelOrder() {
    int clientId = user_->id();
    auto active = store_.orders().filter([clientId](const Order& order) {
        return order.clientId() == clientId && order.status() == OrderStatus::New;
    });
    if (active.empty()) {
        console::info("У вас нет заказов, которые можно отменить.");
        return;
    }
    view::printOrders(cout, active, store_);
    std::shared_ptr<Order> order = pick(store_.orders(), "Номер заказа");
    if (!order) return;
    if (order->clientId() != clientId) throw AuthException("заказ принадлежит другому клиенту");
    if (!console::confirm("Отменить заказ № " + std::to_string(order->id()) + "?")) return;
    order->setStatus(OrderStatus::Cancelled);
    store_.saveOrders();
    console::success("Заказ отменён.");
}

void ClientMenu::editProfile() {
    showProfile();
    if (!console::confirm("Изменить ФИО или телефон?")) return;
    console::info("Пустой ввод оставляет текущее значение.");
    console::askUntilValid([this] { return console::readText("ФИО", 0, 60, user_->fullName()); },
                           [this](const std::string& name) { user_->setFullName(name); });
    console::askUntilValid([this] { return console::readText("Телефон", 0, 13, user_->phone()); },
                           [this](const std::string& phone) { user_->setPhone(phone); });
    store_.saveUsers();
    console::success("Профиль обновлён.");
}

}  // namespace salon
