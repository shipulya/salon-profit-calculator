// service.h — иерархия услуг: Entity → Service → HairService / NailService / CosmetologyService / MassageService
#pragma once
#include <string>
#include <vector>

#include "entity.h"

namespace salon {

// Вид услуги (он же — специализация мастера)
enum class Category { Hair, Nails, Cosmetology, Massage };

const std::vector<Category>& allCategories();
std::string categoryCode(Category category);                 // HAIR, NAILS, ...
std::string categoryName(Category category);                 // «Парикмахерские услуги», ...
std::string specialistName(Category category);               // «Парикмахер», ...
Category categoryFromCode(const std::string& code);          // ValidationException при неизвестном коде

// ── Услуга (абстрактный класс) ─────────────────────────────────────────────
class Service : public Entity {
public:
    Service() : price_(0.0), duration_(0), active_(true) {}

    std::string typeName() const override { return "Услуга"; }

    virtual Category category() const = 0;
    virtual double materialCost() const = 0;                 // материальные затраты, руб.
    virtual std::string costDetails() const = 0;             // расшифровка затрат для вывода
    virtual std::string param1Name() const = 0;              // названия параметров затрат
    virtual std::string param2Name() const = 0;
    virtual double param1() const = 0;
    virtual double param2() const = 0;
    virtual void setParams(double first, double second) = 0;

    // «Шаблонный метод»: порядок расчёта общий, шаг materialCost() определяют производные классы
    double primeCost(double discount, double masterPercent) const;   // себестоимость, формула (1.2)
    double profit(double discount, double masterPercent) const;      // прибыль от одной услуги

    const std::string& name() const { return name_; }
    double price() const { return price_; }
    int duration() const { return duration_; }
    bool active() const { return active_; }

    void setName(const std::string& name);
    void setPrice(double price);
    void setDuration(int minutes);
    void setActive(bool active) { active_ = active; }

protected:
    void write(std::ostream& out) const final;
    void read(std::istream& in) final;
    static void checkAmount(double value, const std::string& fieldName);   // 0 ≤ value ≤ 10000

private:
    std::string name_;
    double price_;
    int duration_;
    bool active_;
};

// ── Парикмахерская услуга: расход материалов зависит от длины волос ───────
class HairService final : public Service {
public:
    HairService() : baseMaterial_(0.0), lengthCode_(1) {}
    Category category() const override { return Category::Hair; }
    double materialCost() const override { return baseMaterial_ * lengthFactor(lengthCode_); }
    std::string costDetails() const override;
    std::string param1Name() const override { return "Базовая норма материалов, руб."; }
    std::string param2Name() const override { return "Длина волос (1 – короткие, 2 – средние, 3 – длинные)"; }
    double param1() const override { return baseMaterial_; }
    double param2() const override { return lengthCode_; }
    void setParams(double first, double second) override;

    static double lengthFactor(int lengthCode);              // 1,0; 1,5; 2,0
    static std::string lengthName(int lengthCode);

private:
    double baseMaterial_;
    int lengthCode_;
};

// ── Ногтевой сервис: базовые материалы + покрытие и дизайн ────────────────
class NailService final : public Service {
public:
    NailService() : baseMaterial_(0.0), design_(0.0) {}
    Category category() const override { return Category::Nails; }
    double materialCost() const override { return baseMaterial_ + design_; }
    std::string costDetails() const override;
    std::string param1Name() const override { return "Базовые материалы, руб."; }
    std::string param2Name() const override { return "Покрытие и дизайн, руб."; }
    double param1() const override { return baseMaterial_; }
    double param2() const override { return design_; }
    void setParams(double first, double second) override;

private:
    double baseMaterial_, design_;
};

// ── Косметология: препараты + амортизация оборудования ────────────────────
class CosmetologyService final : public Service {
public:
    CosmetologyService() : preparations_(0.0), equipmentWear_(0.0) {}
    Category category() const override { return Category::Cosmetology; }
    double materialCost() const override { return preparations_ + equipmentWear_; }
    std::string costDetails() const override;
    std::string param1Name() const override { return "Косметические препараты, руб."; }
    std::string param2Name() const override { return "Амортизация оборудования на процедуру, руб."; }
    double param1() const override { return preparations_; }
    double param2() const override { return equipmentWear_; }
    void setParams(double first, double second) override;

private:
    double preparations_, equipmentWear_;
};

// ── Массаж: масла + одноразовое бельё ─────────────────────────────────────
class MassageService final : public Service {
public:
    MassageService() : oils_(0.0), linen_(0.0) {}
    Category category() const override { return Category::Massage; }
    double materialCost() const override { return oils_ + linen_; }
    std::string costDetails() const override;
    std::string param1Name() const override { return "Массажные масла, руб."; }
    std::string param2Name() const override { return "Одноразовое бельё и принадлежности, руб."; }
    double param1() const override { return oils_; }
    double param2() const override { return linen_; }
    void setParams(double first, double second) override;

private:
    double oils_, linen_;
};

}  // namespace salon
