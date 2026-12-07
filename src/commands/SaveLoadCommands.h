#pragma once
#include <string>
#include "commands/Command.h"

// ЛР5: команды сохранения и загрузки
// команда только хранит имя файла и вызывает фасад; файл, снимок и журнал SAVE / LOAD — забота фасада:
// save -> GameFacade::saveGame -> createMemento + GameSaver::save
// load -> GameFacade::loadGame -> GameLoader::load + restore

// save <файл>
class SaveCommand : public Command {
private:
    std::string fileName_;

public:
    explicit SaveCommand(std::string fileName);
    ActionResult execute(GameFacade& game) const override;
};

// load <файл>
class LoadCommand : public Command {
private:
    std::string fileName_;

public:
    explicit LoadCommand(std::string fileName);
    ActionResult execute(GameFacade& game) const override;
};
