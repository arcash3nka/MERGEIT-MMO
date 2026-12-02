#include "handlers/InfoHandlers.h"
#include "commands/InfoCommands.h"
#include "handlers/CommandError.h"

// ===== stats [units | unit <id> | buildings | resources | research | objects] =====
std::string StatsHandler::keyword() const {
    return "stats";
}

std::string StatsHandler::usage() const {
    return "stats [units | unit <id> | buildings | resources | research | objects]";
}

std::unique_ptr<Command> StatsHandler::parse(const Words& words) const {
    if (words.size() == 1) {
        return std::make_unique<StatsCommand>(StatsSection::Summary);
    }
    if (words[1] == "unit") {
        expectSize(words, 3);
        return std::make_unique<UnitStatsCommand>(parseNumber(words[2], "ID юнита"));
    }
    expectSize(words, 2);
    if (words[1] == "units") {
        return std::make_unique<StatsCommand>(StatsSection::Units);
    }
    if (words[1] == "buildings") {
        return std::make_unique<StatsCommand>(StatsSection::Buildings);
    }
    if (words[1] == "resources") {
        return std::make_unique<StatsCommand>(StatsSection::Resources);
    }
    if (words[1] == "research") {
        return std::make_unique<StatsCommand>(StatsSection::Research);
    }
    if (words[1] == "objects") {
        return std::make_unique<StatsCommand>(StatsSection::Objects);
    }
    throw CommandError("нет раздела «" + words[1] + "», нужно: " + usage());
}

// ===== help =====
std::string HelpHandler::keyword() const {
    return "help";
}

std::string HelpHandler::usage() const {
    return "help";
}

std::unique_ptr<Command> HelpHandler::parse(const Words& words) const {
    expectSize(words, 1);
    return std::make_unique<HelpCommand>();
}
