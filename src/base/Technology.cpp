#include "base/Technology.h"
#include <stdexcept>

const std::vector<TechnologyInfo>& allTechnologies() {
    // static: таблица создается один раз при первом вызове
    // для экономии ресурсов
    static const std::vector<TechnologyInfo> table = {
        {Technology::AttackUpgrade, "attack_upgrade", "Острота на оружии", 50, 5, 0},
        {Technology::ArmorUpgrade, "armor_upgrade", "Доспехи получше", 40, 0, 5},
    };

    return table;
}

const TechnologyInfo& technologyInfo(Technology technology) {
    for (const TechnologyInfo& info : allTechnologies()) {
        if (info.technology == technology) {
            return info;
        }
    }

    throw std::logic_error("technologyInfo: unknown Technology");
}

std::optional<Technology> technologyFromId(const std::string& id) {
    for (const TechnologyInfo& info : allTechnologies()) {
        if (info.id == id) {
            return info.technology;
        }
    }

    return std::nullopt;
}
