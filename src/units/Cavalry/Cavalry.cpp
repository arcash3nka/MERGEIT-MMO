#include "units/Cavalry/Cavalry.h"

Cavalry::Cavalry(int unitHealth, int unitArmor, int unitAttack, int unitSpeed, int unitX, int unitY)
    : Unit(unitHealth, unitArmor, unitAttack, unitSpeed, unitX, unitY) {}

UnitCategory Cavalry::category() const {
    return UnitCategory::Cavalry;
}
