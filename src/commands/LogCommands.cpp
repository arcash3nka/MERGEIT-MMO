#include "commands/LogCommands.h"
#include <utility> // std::move
#include "game/GameFacade.h"

SetLoggerCommand::SetLoggerCommand(std::string type, std::string fileName)
    : type_(std::move(type)), fileName_(std::move(fileName)) {}

ActionResult SetLoggerCommand::execute(GameFacade& game) const {
    return game.setLogger(type_, fileName_);
}

bool SetLoggerCommand::isJournaled() const {
    return false;
}

SetFormatCommand::SetFormatCommand(std::string type) : type_(std::move(type)) {}

ActionResult SetFormatCommand::execute(GameFacade& game) const {
    return game.setFormat(type_);
}

bool SetFormatCommand::isJournaled() const {
    return false;
}
