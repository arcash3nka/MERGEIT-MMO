#include "terrain/Forest.h"
#include "units/Unit.h"

namespace {
    constexpr double kSpeedMultiplier = 0.5;
    constexpr int kDefenseBonus = 10;
}

bool Forest::isPassable(const Unit& unit) const {
    return !unit.isHeavy();
}

// результат зависит только от клетки: повторный запрос ничего не накапливает
double Forest::speedMultiplier(const Unit&) const {
    return kSpeedMultiplier;
}

int Forest::defenseBonus(const Unit&) const {
    return kDefenseBonus;
}

std::string Forest::name() const {
    return "Лес";
}

char Forest::symbol() const {
    return '^';
}
