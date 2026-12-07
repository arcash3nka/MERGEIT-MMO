#include "neutral/Altar.h"
#include <stdexcept>
#include "neutral/strategies/ArmorBoostStrategy.h"
#include "neutral/strategies/AttackBoostStrategy.h"

namespace {
    constexpr int kInfantryArmorBonus = 10;
    constexpr int kArcherAttackBonus = 15;
    constexpr int kCavalryAttackBonus = 10;
}

// стратегии ещё нет: она выбирается в момент взаимодействия, под конкретного юнита
Altar::Altar() : NeutralObject(nullptr) {}

std::unique_ptr<IInteractionStrategy> Altar::strategyFor(UnitCategory category) {
    switch (category) {
        case UnitCategory::Infantry: {
            return std::make_unique<ArmorBoostStrategy>(kInfantryArmorBonus);
        }
        case UnitCategory::Archer: {
            return std::make_unique<AttackBoostStrategy>(kArcherAttackBonus);
        }
        case UnitCategory::Cavalry: {
            return std::make_unique<AttackBoostStrategy>(kCavalryAttackBonus);
        }
    }

    throw std::logic_error("Altar::strategyFor: unknown UnitCategory");
}

bool Altar::interact(Unit& unit, Base& base) {
    if (!unit.isAlive()) {
        return false;
    }

    // 1. выбрать стратегию по категории (category() — виртуальный вызов)
    // 2. заменить текущую: старая стратегия удалится сама
    // 3. применить (apply — виртуальный вызов)
    setStrategy(strategyFor(unit.category()));
    strategy_->apply(unit, base);
    return true;
}

std::string Altar::name() const {
    return "Алтарь";
}

char Altar::symbol() const {
    return 'A';
}

bool Altar::isActive() const {
    return true;
}

NeutralObjectType Altar::objectType() const {
    return NeutralObjectType::Altar;
}

int Altar::power() const {
    return 0;
}
