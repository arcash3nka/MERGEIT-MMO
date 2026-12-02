#pragma once
#include "commands/Command.h"
#include "game/StatsSection.h"

// команды-запросы: только читают состояние, ничего не меняют

// stats [units | buildings | resources | research | objects]
class StatsCommand : public Command {
private:
    StatsSection section_;

public:
    explicit StatsCommand(StatsSection section);
    ActionResult execute(GameFacade& game) const override;
};

// stats unit <id>
class UnitStatsCommand : public Command {
private:
    int unitId_;

public:
    explicit UnitStatsCommand(int unitId);
    ActionResult execute(GameFacade& game) const override;
};

// help
class HelpCommand : public Command {
public:
    ActionResult execute(GameFacade& game) const override;
};
