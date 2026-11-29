#include "neutral/strategies/HealStrategy.h"
#include <stdexcept>
#include "units/Unit.h"

HealStrategy::HealStrategy(int amount) : amount_(amount) {
    if (amount < 0) {
        throw std::invalid_argument("HealStrategy::HealStrategy: amount < 0");
    }
}

// неиспользуемый параметр без имени: -Wextra не предупреждает
void HealStrategy::apply(Unit& unit, Base&) const {
    unit.heal(amount_);
}

std::string HealStrategy::description() const {
    return "лечение +" + std::to_string(amount_) + " hp";
}
