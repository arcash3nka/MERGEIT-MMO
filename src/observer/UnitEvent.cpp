#include "observer/UnitEvent.h"
#include <stdexcept>

long UnitEvent::nextTimestamp_ = 1;

UnitEvent::UnitEvent(UnitEventType type, int unitId, int damage)
    : type_(type), unitId_(unitId), damage_(damage), timestamp_(nextTimestamp_++) {
    if (damage < 0) {
        throw std::invalid_argument("UnitEvent::UnitEvent: damage < 0");
    }
}

UnitEventType UnitEvent::type() const {
    return type_;
}

int UnitEvent::unitId() const {
    return unitId_;
}

int UnitEvent::damage() const {
    return damage_;
}

long UnitEvent::timestamp() const {
    return timestamp_;
}

std::string UnitEvent::typeName() const {
    switch (type_) {
        case UnitEventType::Created: {
            return "Created";
        }
        case UnitEventType::Damaged: {
            return "Damaged";
        }
        case UnitEventType::Destroyed: {
            return "Destroyed";
        }
    }

    throw std::logic_error("UnitEvent::typeName: unknown UnitEventType");
}
