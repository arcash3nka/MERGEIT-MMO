#include "commands/InfoCommands.h"
#include "game/GameFacade.h"

StatsCommand::StatsCommand(StatsSection section) : section_(section) {}

ActionResult StatsCommand::execute(GameFacade& game) const {
    return game.getStats(section_);
}

UnitStatsCommand::UnitStatsCommand(int unitId) : unitId_(unitId) {}

ActionResult UnitStatsCommand::execute(GameFacade& game) const {
    return game.getUnitStats(unitId_);
}

ActionResult HelpCommand::execute(GameFacade& game) const {
    return game.help();
}
