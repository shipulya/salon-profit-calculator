// service.cpp — реализация классов услуг
#include "service.h"

#include <iostream>

#include "exceptions.h"
#include "utils.h"

namespace salon {

// ── виды услуг ─────────────────────────────────────────────────────────────
const std::vector<Category>& allCategories() {
    static const std::vector<Category> list = {Category::Hair, Category::Nails, Category::Cosmetology,
                                               Category::Massage};
    return list;
}

std::string categoryCode(Category category) {
    switch (category) {
        case Category::Hair: return "HAIR";
        case Category::Nails: return "NAILS";
        case Category::Cosmetology: return "COSMETOLOGY";
        case Category::Massage: return "MASSAGE";
    }
    return "";
}

std::string categoryName(Category category) {
    switch (category) {
        case Category::Hair: return "Парикмахерские услуги";
        case Category::Nails: return "Ногтевой сервис";
        case Category::Cosmetology: return "Косметология";
        case Category::Massage: return "Массаж";
    }
    return "";
}

std::string specialistName(Category category) {
    switch (category) {
        case Category::Hair: return "Парикмахер";
        case Category::Nails: return "Мастер ногтевого сервиса";
        case Category::Cosmetology: return "Косметолог";
        case Category::Massage: return "Массажист";
    }
    return "";
}

Category categoryFromCode(const std::string& code) {
    for (Category category : allCategories()) {
        if (categoryCode(category) == code) return category;
    }
    throw ValidationException("неизвестный вид услуги «" + code + "»");
}

// ── Service ────────────────────────────────────────────────────────────────
double Service::primeCost(double discount, double masterPercent) const {
    double revenue = price_ * (1.0 - discount / 100.0);          // выручка с учётом скидки, формула (1.1)
    double masterPay = util::percentOf(revenue, masterPercent);  // оплата мастера, формула (1.3)
    return util::round2(materialCost() + masterPay);             // виртуальный вызов materialCost()
}

double Service::profit(double discount, double masterPercent) const {
    return util::round2(price_ * (1.0 - discount / 100.0) - primeCost(discount, masterPercent));
}

void Service::setName(const std::string& name) {
    checkText(name, 2, 60, "наименование услуги");
    name_ = name;
}

void Service::setPrice(double price) {
    if (price <= 0.0 || price > 10000.0) throw ValidationException("цена услуги должна быть больше 0 и не более 10000 руб.");
    price_ = util::round2(price);
}

void Service::setDuration(int minutes) {
    if (minutes < 5 || minutes > 480) throw ValidationException("длительность услуги должна быть от 5 до 480 мин");
    duration_ = minutes;
}

void Service::checkAmount(double value, const std::string& fieldName) {
    if (value < 0.0 || value > 10000.0) {
        throw ValidationException("значение «" + fieldName + "» должно быть от 0 до 10000 руб.");
    }
}

// Формат строки: category;id;name;price;duration;active;param1;param2
void Service::write(std::ostream& out) const {
    out << categoryCode(category()) << ';' << id() << ';' << name_ << ';' << util::fixed2(price_) << ';'
        << duration_ << ';' << (active_ ? 1 : 0) << ';' << util::fixed2(param1()) << ';';
    if (category() == Category::Hair) out << static_cast<int>(param2());   // код длины — целое число
    else out << util::fixed2(param2());
}

void Service::read(std::istream& in) {
    std::vector<std::string> f = readFields(in, 8, "услуга");
    if (categoryFromCode(f[0]) != category()) throw ValidationException("вид услуги не соответствует объекту");
    setId(util::parseNumber<int>(f[1], "id"));
    if (id() <= 0) throw ValidationException("идентификатор должен быть больше 0");
    setName(f[2]);
    setPrice(util::parseNumber<double>(f[3], "price"));
    setDuration(util::parseNumber<int>(f[4], "duration"));
    active_ = util::parseNumber<int>(f[5], "active") != 0;
    setParams(util::parseNumber<double>(f[6], "param1"), util::parseNumber<double>(f[7], "param2"));
}

// ── HairService ────────────────────────────────────────────────────────────
double HairService::lengthFactor(int lengthCode) {
    switch (lengthCode) {
        case 2: return 1.5;
        case 3: return 2.0;
        default: return 1.0;
    }
}

std::string HairService::lengthName(int lengthCode) {
    switch (lengthCode) {
        case 2: return "средние";
        case 3: return "длинные";
        default: return "короткие";
    }
}

void HairService::setParams(double first, double second) {
    checkAmount(first, "базовая норма материалов");
    int code = static_cast<int>(second);
    if (code < 1 || code > 3 || second != code) throw ValidationException("код длины волос должен быть равен 1, 2 или 3");
    baseMaterial_ = util::round2(first);
    lengthCode_ = code;
}

std::string HairService::costDetails() const {
    return "материалы " + util::fixed2(baseMaterial_) + " × " + util::fixed2(lengthFactor(lengthCode_)) +
           " (волосы " + lengthName(lengthCode_) + ")";
}

// ── NailService ────────────────────────────────────────────────────────────
void NailService::setParams(double first, double second) {
    checkAmount(first, "базовые материалы");
    checkAmount(second, "покрытие и дизайн");
    baseMaterial_ = util::round2(first);
    design_ = util::round2(second);
}

std::string NailService::costDetails() const {
    return "материалы " + util::fixed2(baseMaterial_) + " + дизайн " + util::fixed2(design_);
}

// ── CosmetologyService ─────────────────────────────────────────────────────
void CosmetologyService::setParams(double first, double second) {
    checkAmount(first, "косметические препараты");
    checkAmount(second, "амортизация оборудования");
    preparations_ = util::round2(first);
    equipmentWear_ = util::round2(second);
}

std::string CosmetologyService::costDetails() const {
    return "препараты " + util::fixed2(preparations_) + " + оборудование " + util::fixed2(equipmentWear_);
}

// ── MassageService ─────────────────────────────────────────────────────────
void MassageService::setParams(double first, double second) {
    checkAmount(first, "массажные масла");
    checkAmount(second, "одноразовое бельё");
    oils_ = util::round2(first);
    linen_ = util::round2(second);
}

std::string MassageService::costDetails() const {
    return "масла " + util::fixed2(oils_) + " + бельё " + util::fixed2(linen_);
}

}  // namespace salon
