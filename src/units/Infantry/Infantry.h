#pragma once
#include "units/Unit.h"

// пехота: Swordsman, Tank
// класс всё ещё абстрактный: isHeavy, getType и clone реализуют конкретные виды
class Infantry : public Unit {
protected:
    Infantry(int unitHealth, int unitArmor, int unitAttack, int unitSpeed, int unitX, int unitY);

public:
    // override: компилятор проверит, что метод действительно переопределяет виртуальный из Unit
    UnitCategory category() const override;
};
