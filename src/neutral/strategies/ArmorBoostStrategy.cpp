#include "neutral/strategies/ArmorBoostStrategy.h"
#include <stdexcept>
#include "units/Unit.h"

ArmorBoostStrategy::ArmorBoostStrategy(int bonus) : bonus_(bonus) {
    if (bonus < 0) {
        throw std::invalid_argument("ArmorBoostStrategy::ArmorBoostStrategy: bonus < 0");
    }
}

// неиспользуемый параметр без имени: -Wextra не предупреждает
void ArmorBoostStrategy::apply(Unit& unit, Base&) const {
    unit.setArmorBonus(bonus_);
}

std::string ArmorBoostStrategy::description() const {
    return "броня +" + std::to_string(bonus_);
}
