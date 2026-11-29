#pragma once
#include "observer/UnitEvent.h"

// наблюдатель: тот, кто получает события юнитов (паттерн «Наблюдатель»)
// только .h: все методы либо = default, либо = 0
class IObserver {
public:
    virtual ~IObserver() = default;

    // вызывается юнитом синхронно, в момент события
    // ВАЖНО: внутри нельзя удалять юнита — его метод (takeDamage) ещё выполняется
    virtual void onUnitEvent(const UnitEvent& event) = 0;
};
