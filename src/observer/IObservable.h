#pragma once
#include "observer/IObserver.h"

// наблюдаемый: тот, на кого подписываются (паттерн «Наблюдатель»)
// список подписчиков хранит именно он, а не наблюдатель
// только .h: все методы либо = default, либо = 0
class IObservable {
public:
    virtual ~IObservable() = default;

    virtual void subscribe(IObserver* observer) = 0;
    virtual void unsubscribe(IObserver* observer) = 0;
    virtual void notify(const UnitEvent& event) = 0;
};
