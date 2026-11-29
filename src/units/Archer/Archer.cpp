#include "units/Archer/Archer.h"

Archer::Archer(int unitHealth, int unitArmor, int unitAttack, int unitSpeed, int unitX, int unitY)
    : Unit(unitHealth, unitArmor, unitAttack, unitSpeed, unitX, unitY) {}

UnitCategory Archer::category() const {
    return UnitCategory::Archer;
}
