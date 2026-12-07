#include "neutral/TreasureChest.h"
#include <memory>
#include "neutral/strategies/ResourceStrategy.h"
#include "units/Unit.h"

TreasureChest::TreasureChest(int resources, bool opened)
    : NeutralObject(std::make_unique<ResourceStrategy>(resources)), resources_(resources), opened_(opened) {}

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


NeutralObjectType TreasureChest::objectType() const {
    return NeutralObjectType::TreasureChest;
}

int TreasureChest::power() const {
    return resources_;
}
