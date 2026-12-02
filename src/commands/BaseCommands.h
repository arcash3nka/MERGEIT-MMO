#pragma once
#include <optional>
#include "base/Building.h"
#include "base/Technology.h"
#include "commands/Command.h"
#include "game/Cell.h"
#include "game/UnitType.h"

// команды управления базой

// build <type> at <x>,<y>
class BuildBuildingCommand : public Command {
private:
    BuildingType type_;
    Cell cell_;

public:
    BuildBuildingCommand(BuildingType type, Cell cell);
    ActionResult execute(GameFacade& game) const override;
};

// research <technology>
class ResearchCommand : public Command {
private:
    Technology technology_;

public:
    explicit ResearchCommand(Technology technology);
    ActionResult execute(GameFacade& game) const override;
};

// distribute <amount> to <buildingId>
class DistributeResourcesCommand : public Command {
private:
    int amount_;
    int buildingId_;

public:
    DistributeResourcesCommand(int amount, int buildingId);
    ActionResult execute(GameFacade& game) const override;
};

// produce <type> in <buildingId> [at <x>,<y>]
class ProduceUnitCommand : public Command {
private:
    UnitType type_;
    int buildingId_;
    std::optional<Cell> at_; // пусто — посредник выберет соседнюю свободную клетку сам

public:
    ProduceUnitCommand(UnitType type, int buildingId, std::optional<Cell> at);
    ActionResult execute(GameFacade& game) const override;
};
