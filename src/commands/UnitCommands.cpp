#include "commands/UnitCommands.h"
#include "game/GameFacade.h"

CreateUnitCommand::CreateUnitCommand(UnitType type, Cell cell) : type_(type), cell_(cell) {}

ActionResult CreateUnitCommand::execute(GameFacade& game) const {
    return game.createUnit(type_, cell_);
}

MoveUnitCommand::MoveUnitCommand(int unitId, Cell to) : unitId_(unitId), to_(to) {}

ActionResult MoveUnitCommand::execute(GameFacade& game) const {
    return game.moveUnit(unitId_, to_);
}

AttackCommand::AttackCommand(int attackerId, int targetId) : attackerId_(attackerId), targetId_(targetId) {}

ActionResult AttackCommand::execute(GameFacade& game) const {
    return game.attack(attackerId_, targetId_);
}

CollectResourceCommand::CollectResourceCommand(int unitId, int objectId) : unitId_(unitId), objectId_(objectId) {}

ActionResult CollectResourceCommand::execute(GameFacade& game) const {
    return game.collectResource(unitId_, objectId_);
}

HealCommand::HealCommand(int healerId, int targetId) : healerId_(healerId), targetId_(targetId) {}

ActionResult HealCommand::execute(GameFacade& game) const {
    return game.heal(healerId_, targetId_);
}
