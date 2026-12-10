// order.cpp — реализация класса Order
#include "order.h"

#include <iostream>
#include <numeric>

#include "exceptions.h"
#include "utils.h"

namespace salon {

std::string statusCode(OrderStatus status) {
    switch (status) {
        case OrderStatus::New: return "NEW";
        case OrderStatus::Done: return "DONE";
        case OrderStatus::Cancelled: return "CANCELLED";
    }
    return "";
}

std::string statusName(OrderStatus status) {
    switch (status) {
        case OrderStatus::New: return "Оформлен";
        case OrderStatus::Done: return "Выполнен";
        case OrderStatus::Cancelled: return "Отменён";
    }
    return "";
}

OrderStatus statusFromCode(const std::string& code) {
    if (code == "NEW") return OrderStatus::New;
    if (code == "DONE") return OrderStatus::Done;
    if (code == "CANCELLED") return OrderStatus::Cancelled;
    throw ValidationException("неизвестный статус заказа «" + code + "»");
}

// ── OrderItem ──────────────────────────────────────────────────────────────
// Формат строки позиции: serviceId;serviceName;price;materialCost
std::ostream& operator<<(std::ostream& out, const OrderItem& item) {
    return out << item.serviceId << ';' << item.serviceName << ';' << util::fixed2(item.price) << ';'
               << util::fixed2(item.materialCost);
}

std::istream& operator>>(std::istream& in, OrderItem& item) {
    std::string line;
    if (!util::nextDataLine(in, line)) return in;            // конец файла: поток уже в состоянии ошибки
    std::vector<std::string> f = util::split(line, ';');
    try {
        if (f.size() != 4) throw ValidationException("неверное число полей");
        OrderItem parsed;
        parsed.serviceId = util::parseNumber<int>(f[0], "serviceId");
        parsed.serviceName = f[1];
        parsed.price = util::parseNumber<double>(f[2], "price");
        parsed.materialCost = util::parseNumber<double>(f[3], "materialCost");
        if (parsed.serviceId <= 0 || parsed.price <= 0.0 || parsed.materialCost < 0.0) {
            throw ValidationException("недопустимые значения");
        }
        item = parsed;
    } catch (const AppException&) {
        in.setstate(std::ios::failbit);                      // ошибка формата — через состояние потока
    }
    return in;
}

// ── Order ──────────────────────────────────────────────────────────────────
void Order::addItem(const OrderItem& item) {
    if (items_.size() >= MAX_ITEMS) {
        throw ValidationException("в заказе не может быть более " + std::to_string(MAX_ITEMS) + " услуг");
    }
    items_.push_back(item);
}

void Order::addItem(const Service& service) {
    OrderItem item;
    item.serviceId = service.id();
    item.serviceName = service.name();
    item.price = service.price();
    item.materialCost = util::round2(service.materialCost());    // полиморфный расчёт затрат
    addItem(item);
}

double Order::subtotal() const {
    return std::accumulate(items_.begin(), items_.end(), 0.0,
                           [](double sum, const OrderItem& item) { return sum + item.price; });
}

double Order::revenue() const { return util::round2((1.0 - discount_ / 100.0) * subtotal()); }

double Order::materials() const {
    double sum = 0.0;
    for (const OrderItem& item : items_) sum += item.materialCost;
    return util::round2(sum);
}

double Order::masterPay() const { return util::round2(util::percentOf(revenue(), masterPercent_)); }

void Order::setStatus(OrderStatus status) {
    if (status_ != OrderStatus::New && status != status_) {
        throw ValidationException("изменить можно только статус заказа «" + statusName(OrderStatus::New) + "»");
    }
    status_ = status;
}

void Order::setDiscount(double discount) {
    if (discount < 0.0 || discount > 30.0) throw ValidationException("скидка по заказу должна быть от 0 до 30 %");
    discount_ = util::round2(discount);
}

void Order::setMasterPercent(double percent) {
    if (percent < 0.0 || percent > 100.0) throw ValidationException("процент оплаты мастера должен быть от 0 до 100 %");
    masterPercent_ = util::round2(percent);
}

// Заголовок: id;date;clientId;masterId;status;discount;masterPercent;itemCount, далее строки позиций
void Order::write(std::ostream& out) const {
    out << id() << ';' << date_ << ';' << clientId_ << ';' << masterId_ << ';' << statusCode(status_) << ';'
        << util::fixed2(discount_) << ';' << util::fixed2(masterPercent_) << ';' << items_.size();
    for (const OrderItem& item : items_) out << '\n' << item;
}

void Order::read(std::istream& in) {
    std::vector<std::string> f = readFields(in, 8, "заказ");
    setId(util::parseNumber<int>(f[0], "id"));
    if (id() <= 0) throw ValidationException("идентификатор должен быть больше 0");
    date_ = Date::parse(f[1]);
    clientId_ = util::parseNumber<int>(f[2], "clientId");
    masterId_ = util::parseNumber<int>(f[3], "masterId");
    status_ = statusFromCode(f[4]);
    setDiscount(util::parseNumber<double>(f[5], "discount"));
    setMasterPercent(util::parseNumber<double>(f[6], "masterPercent"));
    int count = util::parseNumber<int>(f[7], "itemCount");
    if (count < 1 || count > static_cast<int>(MAX_ITEMS)) {
        throw ValidationException("заказ " + f[0] + ": количество позиций должно быть от 1 до 10");
    }
    items_.clear();
    for (int i = 0; i < count; ++i) {
        OrderItem item;
        if (!(in >> item)) {                                 // контроль состояния потока после чтения
            if (!in.eof()) in.clear();                       // сбрасываем ошибку формата, чтобы читать дальше
            throw ValidationException("заказ " + f[0] + ": повреждена позиция № " + std::to_string(i + 1));
        }
        items_.push_back(item);
    }
}

}  // namespace salon
