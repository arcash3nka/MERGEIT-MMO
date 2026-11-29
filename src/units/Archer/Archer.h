#pragma once
#include "units/Unit.h"

// лучники: Bowman, Crossbowman
// класс всё ещё абстрактный: isHeavy, getType и clone реализуют конкретные виды
class Archer : public Unit {
protected:
    Archer(int unitHealth, int unitArmor, int unitAttack, int unitSpeed, int unitX, int unitY);

public:
    // override: компилятор проверит, что метод действительно переопределяет виртуальный из Unit
    UnitCategory category() const override;
};
