#include "units/Infantry/Infantry.h"

Infantry::Infantry(int unitHealth, int unitArmor, int unitAttack, int unitSpeed, int unitX, int unitY)
    : Unit(unitHealth, unitArmor, unitAttack, unitSpeed, unitX, unitY) {}

UnitCategory Infantry::category() const {
    return UnitCategory::Infantry;
}
