// order.h — заказ клиента и его позиции
#pragma once
#include <iosfwd>
#include <string>

#include "date.h"
#include "dynamic_array.h"
#include "entity.h"
#include "service.h"

namespace salon {

enum class OrderStatus { New, Done, Cancelled };

std::string statusCode(OrderStatus status);                  // NEW, DONE, CANCELLED
std::string statusName(OrderStatus status);                  // «Оформлен», «Выполнен», «Отменён»
OrderStatus statusFromCode(const std::string& code);

// Позиция заказа: копия сведений об услуге на момент оформления
struct OrderItem {
    int serviceId = 0;
    std::string serviceName;
    double price = 0.0;
    double materialCost = 0.0;
};

// перегруженные операторы ввода-вывода для пользовательской структуры
std::ostream& operator<<(std::ostream& out, const OrderItem& item);
std::istream& operator>>(std::istream& in, OrderItem& item);

class Order final : public Entity {
public:
    static const std::size_t MAX_ITEMS = 10;                 // наибольшее число позиций в заказе

    Order() : clientId_(0), masterId_(0), status_(OrderStatus::New), discount_(0.0), masterPercent_(0.0) {}

    std::string typeName() const override { return "Заказ"; }

    // перегруженные методы добавления позиции: готовая позиция либо услуга из прейскуранта
    void addItem(const OrderItem& item);
    void addItem(const Service& service);
    Order& operator+=(const Service& service) {              // перегруженный оператор: заказ += услуга
        addItem(service);
        return *this;
    }
    void removeItem(std::size_t index) { items_.removeAt(index); }

    // показатели заказа, формулы (1.1)–(1.3)
    double subtotal() const;                                 // сумма цен по прейскуранту
    double revenue() const;                                  // выручка (сумма к оплате)
    double materials() const;                                // материальные затраты
    double masterPay() const;                                // оплата труда мастера
    double cost() const { return materials() + masterPay(); }
    double grossProfit() const { return revenue() - cost(); }

    const Date& date() const { return date_; }
    int clientId() const { return clientId_; }
    int masterId() const { return masterId_; }
    OrderStatus status() const { return status_; }
    double discount() const { return discount_; }
    double masterPercent() const { return masterPercent_; }
    const DynamicArray<OrderItem>& items() const { return items_; }

    void setDate(const Date& date) { date_ = date; }
    void setClientId(int id) { clientId_ = id; }
    void setMasterId(int id) { masterId_ = id; }
    void setStatus(OrderStatus status);                      // проверяет допустимость перехода
    void setDiscount(double discount);
    void setMasterPercent(double percent);

    // сравнение заказов по дате, при равных датах — по номеру
    bool operator<(const Order& other) const {
        return date_ != other.date_ ? date_ < other.date_ : id() < other.id();
    }

protected:
    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    Date date_;
    int clientId_, masterId_;
    OrderStatus status_;
    double discount_, masterPercent_;
    DynamicArray<OrderItem> items_;                          // позиции в динамической памяти
};

}  // namespace salon
