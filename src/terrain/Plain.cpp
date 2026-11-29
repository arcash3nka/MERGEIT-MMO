#include "terrain/Plain.h"

namespace {
    constexpr double kSpeedMultiplier = 1.0;
    constexpr int kDefenseBonus = 0;
}

// имя параметра не пишем: он не нужен, и компилятор не предупреждает о неиспользуемом
bool Plain::isPassable(const Unit&) const {
    return true;
}

// результат зависит только от клетки: повторный запрос ничего не накапливает
double Plain::speedMultiplier(const Unit&) const {
    return kSpeedMultiplier;
}

int Plain::defenseBonus(const Unit&) const {
    return kDefenseBonus;
}

std::string Plain::name() const {
    return "Равнина";
}

char Plain::symbol() const {
    return '.';
}
