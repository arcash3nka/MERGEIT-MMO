#include "neutral/strategies/DamageStrategy.h"
#include <stdexcept>
#include "units/Unit.h"

DamageStrategy::DamageStrategy(int damage) : damage_(damage) {
    if (damage < 0) {
        throw std::invalid_argument("DamageStrategy::DamageStrategy: damage < 0");
    }
}

// неиспользуемый параметр без имени: -Wextra не предупреждает
void DamageStrategy::apply(Unit& unit, Base&) const {
    unit.takeDamage(damage_);
}

std::string DamageStrategy::description() const {
    return "урон " + std::to_string(damage_) + " в обход брони";
}
