#pragma once
#include <cstddef>
#include <memory>
#include <string>
#include <vector>
#include "base/Building.h"
#include "base/Technology.h"
#include "commands/Command.h"
#include "game/Cell.h"
#include "game/UnitType.h"

using Words = std::vector<std::string>; // команда, разбитая на слова

// паттерн "Цепочка обязанностей"
// каждая обработка знает свое первое слово команды
// нужное слово: разбирает аргмуенты и возвращает объект команды
// не нужное слово: передает ввод следующим (next_)
// до конца цепочки никто не узнал -> nullptr
// слово правильное, но аргумент нет -> CommandError
class Handler {
private:
    // обработка ссылки на следующего владельца
    std::unique_ptr<Handler> next_;

protected:
    // первое слово, которое узнает обработчик: "move", "build" и тд
    virtual std::string keyword() const = 0;
    // разбор аргументов
    virtual std::unique_ptr<Command> parse(const Words& words) const = 0;

    // вспомогательные функции для разбора
    // при неверной форме кидает подсказку
    void expectSize(const Words& words, std::size_t size) const;
    void expectWord(const Words& words, std::size_t index, const std::string& word) const;

    static int parseNumber(const std::string& text, const std::string& what); // целое число
    static Cell parseCell(const std::string& text); // x, y
    static UnitType parseUnitType(const std::string& text);
    static BuildingType parseBuildingType(const std::string& text);
    static Technology parseTechnology(const std::string& text);

public:
    virtual ~Handler() = default;

    // взятие следующего звена -> его возвращение
    // позволяет собрать цепочку одной строкой
    // first->setNext(a).setNext(b).setNext(c)
    Handler& setNext(std::unique_ptr<Handler> next);

    // точка входа цепочки
    std::unique_ptr<Command> handle(const Words& words) const;

    // формат команды этого обработчика
    // для подсказок и help
    virtual std::string usage() const = 0;

    // справка по всей цепочке
    void collectUsage(std::vector<std::string>& lines) const;
};
