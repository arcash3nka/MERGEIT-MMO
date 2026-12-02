#pragma once
#include "commands/Command.h"
#include "game/Cell.h"
#include "game/UnitType.h"

// команды управляют юнитами
// у каждой только параметры и execute
// команда передает их фасаду

// create unit <type> at <x>, <y>
class CreateUnitCommand : public Command {
private:
    UnitType type_;
    Cell cell_;

public:
    CreateUnitCommand(UnitType type, Cell cell);
    ActionResult execute(GameFacade& game) const override;
};

// move unit <id> to <x>,<y>
class MoveUnitCommand : public Command {
private:
    int unitId_;
    Cell to_;

public:
    MoveUnitCommand(int unitId, Cell to);
    ActionResult execute(GameFacade& game) const override;
};

// attack unit <id> target <id>
class AttackCommand : public Command {
private:
    int attackerId_;
    int targetId_;

public:
    AttackCommand(int attackerId, int targetId);
    ActionResult execute(GameFacade& game) const override;
};

// collect unit <id> from <objectId>
class CollectResourceCommand : public Command {
private:
    int unitId_;
    int objectId_;

public:
    CollectResourceCommand(int unitId, int objectId);
    ActionResult execute(GameFacade& game) const override;
};

// heal unit <id> target <id>
class HealCommand : public Command {
private:
    int healerId_;
    int targetId_;

public:
    HealCommand(int healerId, int targetId);
    ActionResult execute(GameFacade& game) const override;
};
