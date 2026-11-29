#include "terrain/Swamp.h"

namespace {
    constexpr double kSpeedMultiplier = 0.5;
    constexpr int kDefenseBonus = 0;
}

// имя параметра не пишем: он не нужен, и компилятор не предупреждает о неиспользуемом
bool Swamp::isPassable(const Unit&) const {
    return true;
}

// результат зависит только от клетки: повторный запрос ничего не накапливает
double Swamp::speedMultiplier(const Unit&) const {
    return kSpeedMultiplier;
}

int Swamp::defenseBonus(const Unit&) const {
    return kDefenseBonus;
}

std::string Swamp::name() const {
    return "Болото";
}

char Swamp::symbol() const {
    return '~';
}
