#include "observer/UnitEvent.h"
#include <stdexcept>
#include "units/Unit.h"
#include "util/ToString.h"

long UnitEvent::nextTimestamp_ = 1;

UnitEvent::UnitEvent(UnitEventType type, const Unit& unit, int amount, const Unit* target)
    : type_(type),
      unitId_(unit.id()),
      unitType_(unit.getType()),
      unit_(toString(unit)),
      amount_(amount),
      x_(unit.x()),
      y_(unit.y()),
      health_(unit.health()),
      maxHealth_(unit.maxHealth()),
      target_(target ? toString(*target) : ""),
      timestamp_(nextTimestamp_++) {
    if (amount < 0) {
        throw std::invalid_argument("UnitEvent::UnitEvent: amount < 0");
    }
}

UnitEventType UnitEvent::type() const {
    return type_;
}

int UnitEvent::unitId() const {
    return unitId_;
}

const std::string& UnitEvent::unitType() const {
    return unitType_;
}

const std::string& UnitEvent::unit() const {
    return unit_;
}

int UnitEvent::amount() const {
    return amount_;
}

int UnitEvent::x() const {
    return x_;
}

int UnitEvent::y() const {
    return y_;
}

int UnitEvent::health() const {
    return health_;
}

int UnitEvent::maxHealth() const {
    return maxHealth_;
}

const std::string& UnitEvent::target() const {
    return target_;
}

long UnitEvent::timestamp() const {
    return timestamp_;
}

std::string UnitEvent::typeName() const {
    switch (type_) {
        case UnitEventType::Created: {
            return "Created";
        }
        case UnitEventType::Moved: {
            return "Moved";
        }
        case UnitEventType::Attacked: {
            return "Attacked";
        }
        case UnitEventType::Damaged: {
            return "Damaged";
        }
        case UnitEventType::Healed: {
            return "Healed";
        }
        case UnitEventType::Destroyed: {
            return "Destroyed";
        }
    }

    throw std::logic_error("UnitEvent::typeName: unknown UnitEventType");
}
