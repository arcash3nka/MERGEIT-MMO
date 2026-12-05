#include "logging/UnitLogObserver.h"
#include <string>
#include "observer/UnitEvent.h"

namespace {
    std::string point(int x, int y) {
        return "(" + std::to_string(x) + ", " + std::to_string(y) + ")";
    }

    std::string health(const UnitEvent& event) {
        return "hp " + std::to_string(event.health()) + "/" + std::to_string(event.maxHealth());
    }
}

UnitLogObserver::UnitLogObserver(ILogger& logger) : logger_(logger) {}

void UnitLogObserver::onUnitEvent(const UnitEvent& event) {
    const std::string unitSource = "UNIT:" + event.unitType();

    switch (event.type()) {
        case UnitEventType::Created: {
            break; // пишет база: «создан юнит» — это её действие
        }
        case UnitEventType::Moved: {
            logger_.log(LogEvent(LogLevel::Info, unitSource,
                                 event.unit() + " перемещается в " + point(event.x(), event.y())));
            break;
        }
        case UnitEventType::Attacked: {
            logger_.log(LogEvent(LogLevel::Info, unitSource, event.unit() + " атакует " + event.target()));
            break;
        }
        case UnitEventType::Damaged: {
            logger_.log(LogEvent(LogLevel::Info, "COMBAT",
                                 event.unit() + " получает " + std::to_string(event.amount()) + " урона, "
                                     + health(event)));
            break;
        }
        case UnitEventType::Healed: {
            logger_.log(LogEvent(LogLevel::Info, unitSource,
                                 event.unit() + " восстанавливает " + std::to_string(event.amount()) + " hp, "
                                     + health(event)));
            break;
        }
        case UnitEventType::Destroyed: {
            logger_.log(LogEvent(LogLevel::Alert, "COMBAT", event.unit() + " уничтожен!"));
            break;
        }
    }
}
