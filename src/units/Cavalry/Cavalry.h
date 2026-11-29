#pragma once
#include "units/Unit.h"

// конница: Lightcavalry, Heavycavalry
// класс всё ещё абстрактный: isHeavy, getType и clone реализуют конкретные виды
class Cavalry : public Unit {
protected:
    Cavalry(int unitHealth, int unitArmor, int unitAttack, int unitSpeed, int unitX, int unitY);

public:
    // override: компилятор проверит, что метод действительно переопределяет виртуальный из Unit
    UnitCategory category() const override;
};
