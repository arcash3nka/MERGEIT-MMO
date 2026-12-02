#include "commands/BaseCommands.h"
#include "game/GameFacade.h"

BuildBuildingCommand::BuildBuildingCommand(BuildingType type, Cell cell) : type_(type), cell_(cell) {}

ActionResult BuildBuildingCommand::execute(GameFacade& game) const {
    return game.buildBuilding(type_, cell_);
}

ResearchCommand::ResearchCommand(Technology technology) : technology_(technology) {}

ActionResult ResearchCommand::execute(GameFacade& game) const {
    return game.research(technology_);
}

DistributeResourcesCommand::DistributeResourcesCommand(int amount, int buildingId)
    : amount_(amount), buildingId_(buildingId) {}

ActionResult DistributeResourcesCommand::execute(GameFacade& game) const {
    return game.distributeResources(buildingId_, amount_);
}

ProduceUnitCommand::ProduceUnitCommand(UnitType type, int buildingId, std::optional<Cell> at)
    : type_(type), buildingId_(buildingId), at_(at) {}

ActionResult ProduceUnitCommand::execute(GameFacade& game) const {
    return game.produceUnit(type_, buildingId_, at_);
}
