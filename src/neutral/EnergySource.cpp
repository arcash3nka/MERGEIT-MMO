#include "neutral/EnergySource.h"
#include <memory>
#include "neutral/strategies/HealStrategy.h"
#include "units/Unit.h"

EnergySource::EnergySource(int amount)
    : NeutralObject(std::make_unique<HealStrategy>(amount)), amount_(amount) {}

bool EnergySource::interact(Unit& unit, Base& base) {
    if (!unit.isAlive()) {
        return false;
    }

    strategy_->apply(unit, base);
    return true;
}

std::string EnergySource::name() const {
    return "Источник";
}

char EnergySource::symbol() const {
    return '+';
}

bool EnergySource::isActive() const {
    return true;
}


NeutralObjectType EnergySource::objectType() const {
    return NeutralObjectType::EnergySource;
}

int EnergySource::power() const {
    return amount_;
}
