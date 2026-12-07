#include "neutral/NeutralObjectType.h"
#include <stdexcept>

const std::vector<NeutralObjectTypeInfo>& allNeutralObjectTypes() {
    static const std::vector<NeutralObjectTypeInfo> table = {
        {NeutralObjectType::TreasureChest, "chest"},
        {NeutralObjectType::Trap, "trap"},
        {NeutralObjectType::Altar, "altar"},
        {NeutralObjectType::EnergySource, "source"},
    };
    return table;
}

const NeutralObjectTypeInfo& neutralObjectTypeInfo(NeutralObjectType type) {
    for (const NeutralObjectTypeInfo& info : allNeutralObjectTypes()) {
        if (info.type == type) {
            return info;
        }
    }
    throw std::logic_error("neutralObjectTypeInfo: unknown NeutralObjectType");
}

std::optional<NeutralObjectType> neutralObjectTypeFromId(const std::string& id) {
    for (const NeutralObjectTypeInfo& info : allNeutralObjectTypes()) {
        if (info.id == id) {
            return info.type;
        }
    }
    return std::nullopt;
}
