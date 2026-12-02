#include "handlers/BaseHandlers.h"
#include <optional>
#include "commands/BaseCommands.h"
#include "handlers/CommandError.h"

// ===== build <type> at <x>,<y> =====
std::string BuildHandler::keyword() const {
    return "build";
}

std::string BuildHandler::usage() const {
    return "build <здание> at <x>,<y>";
}

std::unique_ptr<Command> BuildHandler::parse(const Words& words) const {
    expectSize(words, 4);
    expectWord(words, 2, "at");
    return std::make_unique<BuildBuildingCommand>(parseBuildingType(words[1]), parseCell(words[3]));
}

// ===== research <technology> =====
std::string ResearchHandler::keyword() const {
    return "research";
}

std::string ResearchHandler::usage() const {
    return "research <технология>";
}

std::unique_ptr<Command> ResearchHandler::parse(const Words& words) const {
    expectSize(words, 2);
    return std::make_unique<ResearchCommand>(parseTechnology(words[1]));
}

// ===== distribute <amount> to <buildingId> =====
std::string DistributeHandler::keyword() const {
    return "distribute";
}

std::string DistributeHandler::usage() const {
    return "distribute <количество> to <id здания>";
}

std::unique_ptr<Command> DistributeHandler::parse(const Words& words) const {
    expectSize(words, 4);
    expectWord(words, 2, "to");
    int amount = parseNumber(words[1], "количество");
    if (amount <= 0) {
        // форма верная, но значение бессмысленное — это тоже ошибка аргумента
        throw CommandError("количество должно быть больше 0");
    }
    return std::make_unique<DistributeResourcesCommand>(amount, parseNumber(words[3], "ID здания"));
}

// ===== produce <type> in <buildingId> [at <x>,<y>] =====
std::string ProduceHandler::keyword() const {
    return "produce";
}

std::string ProduceHandler::usage() const {
    return "produce <тип> in <id здания> [at <x>,<y>]";
}

std::unique_ptr<Command> ProduceHandler::parse(const Words& words) const {
    // две формы: без клетки (4 слова) и с клеткой (6 слов)
    if (words.size() != 4 && words.size() != 6) {
        throw CommandError("неверный формат, нужно: " + usage());
    }
    expectWord(words, 2, "in");
    std::optional<Cell> at;
    if (words.size() == 6) {
        expectWord(words, 4, "at");
        at = parseCell(words[5]);
    }
    return std::make_unique<ProduceUnitCommand>(parseUnitType(words[1]), parseNumber(words[3], "ID здания"), at);
}
