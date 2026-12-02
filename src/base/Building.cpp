#include "base/Building.h"
#include <stdexcept>

const std::vector<BuildingInfo>& allBuildingTypes() {
    static const std::vector<BuildingInfo> table = {
        {BuildingType::Barracks, "barracks", "Казарма", 'k', 60},
        {BuildingType::Range, "range", "Стрельбище", 'r', 60},
        {BuildingType::Stable, "stable", "Конюшня", 's', 80},
        {BuildingType::Forge, "forge", "Кузница", 'f', 50},
    };
    return table;
}

const BuildingInfo& buildingInfo(BuildingType type) {
    for (const BuildingInfo& info : allBuildingTypes()) {
        if (info.type == type) {
            return info;
        }
    }
    throw std::logic_error("buildingInfo: unknown BuildingType");
}

std::optional<BuildingType> buildingTypeFromId(const std::string& id) {
    for (const BuildingInfo& info : allBuildingTypes()) {
        if (info.id == id) {
            return info.type;
        }
    }
    return std::nullopt;
}

std::optional<BuildingType> buildingTypeFromId(const std::string& id) {
    for (const BuildingInfo& info : allBuildingTypes()) {
        if (info.id == id) {
            return info.type;
        }
    }
    return std::nullopt;
}

Building::Building(int id, BuildingType type, int x, int y)
    :id_(id), type_(type), x_(x), y_(y), stock_(0) {
        if (id <= 0) {
            throw std::invalid_argument("Building::Building: id <= 0");
        }
        if (x < 0 || y < 0) {
            throw std::invalid_argument("Building::Building: x, y < 0");
        }
}

void Building::deposit(int amount) {
    if (amount <= 0) {
        throw std::invalid_argument("Building::deposit: amount <= 0");
    }

    stock_ += amount;
}

void Building::withdraw(int amount) {
    if (amount <= 0 || amount >= stock_) {
        throw std::logic_error("Building::withdraw: amount out of range");
    }

    stock_ -= amount;
}

bool Building::canProduce(UnitCategory category) const {
    switch (type_) {
        case BuildingType::Barracks: {
            return category == UnitCategory::Infantry;
        }
        case BuildingType::Range: {
            return category == UnitCategory::Archer;
        }
        case BuildingType::Stable: {
            return category == UnitCategory::Cavalry;
        }
        case BuildingType::Forge: {
            return false;
        }
    }

    throw std::logic_error("Building::canProduce: unknown BuildingType");
}

bool Building::canResearch() const {
    return type_ == BuildingType::Forge;
}

int Building::id() const {
    return id_;
}

BuildingType Building::type() const {
    return type_;
}

int Building::x() const {
    return x_;
}

int Building::y() const {
    return y_;
}

int Building::stock() const {
    return stock_;
}

const BuildingInfo& Building::info() const {
    return buildingInfo(type_);
}
