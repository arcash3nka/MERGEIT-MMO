#include "neutral/strategies/AttackBoostStrategy.h"
#include <stdexcept>
#include "units/Unit.h"

AttackBoostStrategy::AttackBoostStrategy(int bonus) : bonus_(bonus) {
    if (bonus < 0) {
        throw std::invalid_argument("AttackBoostStrategy::AttackBoostStrategy: bonus < 0");
    }
}

// неиспользуемый параметр без имени: -Wextra не предупреждает
void AttackBoostStrategy::apply(Unit& unit, Base&) const {
    unit.setAttackBonus(bonus_);
}

std::string AttackBoostStrategy::description() const {
    return "атака +" + std::to_string(bonus_);
}
