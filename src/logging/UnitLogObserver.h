#pragma once
#include "logging/ILogger.h"
#include "observer/IObserver.h"

// мост между Observer и журналом
// юнит не знает про журнал: он просто сообщает подписчикам «я походил / атаковал / получил урон»
// этот подписчик переводит события юнита в записи журнала:
//   Moved, Attacked, Healed -> UNIT:<вид>  INFO
//   Damaged                 -> COMBAT      INFO
//   Destroyed               -> COMBAT      ALERT
//   Created                 -> не пишем: создание юнита — событие базы, его пишет Base (иначе две записи)
// подписывает его база — вместе с собой, в том же месте, где юнит появляется на поле
class UnitLogObserver : public IObserver {
private:
    // журналом владеет фасад
    // наблюдатель пишет в него
    ILogger& logger_;

public:
    explicit UnitLogObserver(ILogger& logger);

    void onUnitEvent(const UnitEvent& event) override;
};
