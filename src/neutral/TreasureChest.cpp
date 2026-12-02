#include "neutral/TreasureChest.h"
#include <memory>
#include "neutral/strategies/ResourceStrategy.h"
#include "units/Unit.h"

TreasureChest::TreasureChest(int resources)
    : NeutralObject(std::make_unique<ResourceStrategy>(resources)), opened_(false) {}

bool TreasureChest::interact(Unit& unit, Base& base) {
    // повторно не срабатывает: эффект применяется ровно один раз
    if (opened_ || !unit.isAlive()) {
        return false;
    }

    strategy_->apply(unit, base); // виртуальный вызов: что делать, знает стратегия
    opened_ = true;
    return true;
}

std::string TreasureChest::name() const {
    return "Сундук";
}

char TreasureChest::symbol() const {
    return '$';
}

bool TreasureChest::isActive() const {
    return !opened_;
}

bool TreasureChest::givesResources() const {
    return true;
}
