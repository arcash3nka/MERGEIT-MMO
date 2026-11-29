#include "neutral/Trap.h"
#include <memory>
#include "neutral/strategies/DamageStrategy.h"
#include "units/Unit.h"

Trap::Trap(int damage)
    : NeutralObject(std::make_unique<DamageStrategy>(damage)), triggered_(false) {}

bool Trap::interact(Unit& unit, Base& base) {
    // повторно не срабатывает: эффект применяется ровно один раз
    if (triggered_ || !unit.isAlive()) {
        return false;
    }

    strategy_->apply(unit, base); // виртуальный вызов: что делать, знает стратегия
    triggered_ = true;
    return true;
}

std::string Trap::name() const {
    return "Ловушка";
}

char Trap::symbol() const {
    return 'x';
}

bool Trap::isActive() const {
    return !triggered_;
}
