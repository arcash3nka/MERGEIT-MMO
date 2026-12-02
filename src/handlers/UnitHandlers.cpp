#include "handlers/UnitHandlers.h"
#include "commands/UnitCommands.h"

// разбор: проверить форму -> перевести слова в значения -> создать команду
// сама команда здесь НЕ выполняется: обработчик только распознаёт ввод

// ===== create unit <type> at <x>,<y> =====
std::string CreateHandler::keyword() const {
    return "create";
}

std::string CreateHandler::usage() const {
    return "create unit <тип> at <x>,<y>";
}

std::unique_ptr<Command> CreateHandler::parse(const Words& words) const {
    expectSize(words, 5);
    expectWord(words, 1, "unit");
    expectWord(words, 3, "at");
    return std::make_unique<CreateUnitCommand>(parseUnitType(words[2]), parseCell(words[4]));
}

// ===== move unit <id> to <x>,<y> =====
std::string MoveHandler::keyword() const {
    return "move";
}

std::string MoveHandler::usage() const {
    return "move unit <id> to <x>,<y>";
}

std::unique_ptr<Command> MoveHandler::parse(const Words& words) const {
    expectSize(words, 5);
    expectWord(words, 1, "unit");
    expectWord(words, 3, "to");
    return std::make_unique<MoveUnitCommand>(parseNumber(words[2], "ID юнита"), parseCell(words[4]));
}

// ===== attack unit <id> target <id> =====
std::string AttackHandler::keyword() const {
    return "attack";
}

std::string AttackHandler::usage() const {
    return "attack unit <id> target <id>";
}

std::unique_ptr<Command> AttackHandler::parse(const Words& words) const {
    expectSize(words, 5);
    expectWord(words, 1, "unit");
    expectWord(words, 3, "target");
    return std::make_unique<AttackCommand>(parseNumber(words[2], "ID атакующего"), parseNumber(words[4], "ID цели"));
}

// ===== collect unit <id> from <objectId> =====
std::string CollectHandler::keyword() const {
    return "collect";
}

std::string CollectHandler::usage() const {
    return "collect unit <id> from <id объекта>";
}

std::unique_ptr<Command> CollectHandler::parse(const Words& words) const {
    expectSize(words, 5);
    expectWord(words, 1, "unit");
    expectWord(words, 3, "from");
    return std::make_unique<CollectResourceCommand>(parseNumber(words[2], "ID юнита"), parseNumber(words[4], "ID объекта"));
}

// ===== heal unit <id> target <id> =====
std::string HealHandler::keyword() const {
    return "heal";
}

std::string HealHandler::usage() const {
    return "heal unit <id> target <id>";
}

std::unique_ptr<Command> HealHandler::parse(const Words& words) const {
    expectSize(words, 5);
    expectWord(words, 1, "unit");
    expectWord(words, 3, "target");
    return std::make_unique<HealCommand>(parseNumber(words[2], "ID лекаря"), parseNumber(words[4], "ID цели"));
}
