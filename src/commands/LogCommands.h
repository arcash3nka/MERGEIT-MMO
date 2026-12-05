#pragma once
#include <string>
#include "commands/Command.h"

// команды настройки журналов

// set_logger console | null | file <имя>
class SetLoggerCommand : public Command {
private:
    std::string type_;
    std::string fileName_;

public:
    SetLoggerCommand(std::string type, std::string fileName);
    ActionResult execute(GameFacade& game) const override;
    bool isJournaled() const override;
};

// set_format text | json | csv
class SetFormatCommand : public Command {
private:
    std::string type_;

public:
    explicit SetFormatCommand(std::string type);
    ActionResult execute(GameFacade& game) const override;
    bool isJournaled() const override;
};
