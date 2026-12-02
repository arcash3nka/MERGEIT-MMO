#include "game/UnitType.h"
#include <stdexcept>

const std::vector<UnitTypeInfo>& allUnitTypes() {
    static const std::vector<UnitTypeInfo> table = {
        {UnitType::Swordsman, "swordsman", UnitCategory::Infantry, UnitKind::Light},
        {UnitType::Tank, "tank", UnitCategory::Infantry, UnitKind::Heavy},
        {UnitType::Bowman, "bowman", UnitCategory::Archer, UnitKind::Light},
        {UnitType::Crossbowman, "crossbowman", UnitCategory::Archer, UnitKind::Heavy},
        {UnitType::LightCavalry, "lightcavalry", UnitCategory::Cavalry, UnitKind::Light},
        {UnitType::HeavyCavalry, "heavycavalry", UnitCategory::Cavalry, UnitKind::Heavy},
    };
    return table;
}

const UnitTypeInfo& unitTypeInfo(UnitType type) {
    for (const UnitTypeInfo& info : allUnitTypes()) {
        if (info.type == type) {
            return info;
        }
    }
    throw std::logic_error("unitTypeInfo: unknown UnitType");
}

std::optional<UnitType> unitTypeFromId(const std::string& id) {
    for (const UnitTypeInfo& info : allUnitTypes()) {
        if (info.id == id) {
            return info.type;
        }
    }
    return std::nullopt;
}
