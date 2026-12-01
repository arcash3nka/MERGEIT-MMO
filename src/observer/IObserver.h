#pragma once
#include "observer/UnitEvent.h"

// наблюдатель: тот, кто получает события юнитов
class IObserver {
public:
    virtual ~IObserver() = default;

    virtual void onUnitEvent(const UnitEvent& event) = 0;
};
