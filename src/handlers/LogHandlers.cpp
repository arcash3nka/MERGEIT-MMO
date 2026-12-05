#include "handlers/LogHandlers.h"
#include "commands/LogCommands.h"
#include "handlers/CommandError.h"

// ===== set_logger console | null | file <имя> =====
std::string SetLoggerHandler::keyword() const {
    return "set_logger";
}

std::string SetLoggerHandler::usage() const {
    return "set_logger console | null | file <имя>";
}

std::unique_ptr<Command> SetLoggerHandler::parse(const Words& words) const {
    if (words.size() == 2) {
        return std::make_unique<SetLoggerCommand>(words[1], "");
    }
    if (words.size() == 3) {
        return std::make_unique<SetLoggerCommand>(words[1], words[2]);
    }
    throw CommandError("неверный формат, нужно: " + usage());
}

// ===== set_format text | json | csv =====
std::string SetFormatHandler::keyword() const {
    return "set_format";
}

std::string SetFormatHandler::usage() const {
    return "set_format text | json | csv";
}

std::unique_ptr<Command> SetFormatHandler::parse(const Words& words) const {
    expectSize(words, 2);
    return std::make_unique<SetFormatCommand>(words[1]);
}
