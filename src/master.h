// master.h — мастер салона
#pragma once
#include <string>

#include "entity.h"
#include "service.h"

namespace salon {

class Master final : public Entity {
public:
    Master() : category_(Category::Hair), percent_(40.0), experience_(0), active_(true) {}

    std::string typeName() const override { return "Мастер"; }

    const std::string& fullName() const { return fullName_; }
    Category category() const { return category_; }
    double percent() const { return percent_; }              // процент оплаты труда от стоимости услуг
    int experience() const { return experience_; }
    const std::string& phone() const { return phone_; }
    bool active() const { return active_; }

    void setFullName(const std::string& fullName);
    void setCategory(Category category) { category_ = category; }
    void setPercent(double percent);
    void setExperience(int years);
    void setPhone(const std::string& phone);
    void setActive(bool active) { active_ = active; }

protected:
    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    std::string fullName_;
    Category category_;
    double percent_;
    int experience_;
    std::string phone_;
    bool active_;
};

}  // namespace salon
