#include "handlers/SaveLoadHandlers.h"
#include "commands/SaveLoadCommands.h"

// ===== save <файл> =====
std::string SaveHandler::keyword() const {
    return "save";
}

std::string SaveHandler::usage() const {
    return "save <файл>";
}

std::unique_ptr<Command> SaveHandler::parse(const Words& words) const {
    expectSize(words, 2); // имя файла — одно слово: пробелы в имени не поддерживаются
    return std::make_unique<SaveCommand>(words[1]);
}

// ===== load <файл> =====
std::string LoadHandler::keyword() const {
    return "load";
}

std::string LoadHandler::usage() const {
    return "load <файл>";
}

std::unique_ptr<Command> LoadHandler::parse(const Words& words) const {
    expectSize(words, 2);
    return std::make_unique<LoadCommand>(words[1]);
}
