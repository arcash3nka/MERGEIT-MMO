#include "commands/SaveLoadCommands.h"
#include <utility> // std::move
#include "game/GameFacade.h"

SaveCommand::SaveCommand(std::string fileName) : fileName_(std::move(fileName)) {}

ActionResult SaveCommand::execute(GameFacade& game) const {
    return game.saveGame(fileName_);
}

LoadCommand::LoadCommand(std::string fileName) : fileName_(std::move(fileName)) {}

ActionResult LoadCommand::execute(GameFacade& game) const {
    // команда хранит только имя файла и не держит ссылок на мир — замена мира ей не мешает
    return game.loadGame(fileName_);
}
