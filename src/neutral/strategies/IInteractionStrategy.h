#pragma once
#include <string>

class Unit;
class Base;

// стратегия взаимодействия: ЧТО сделать с юнитом
// нейтральный объект хранит стратегию и передаёт ей работу, алтарь меняет её на ходу
class IInteractionStrategy {
public:
    virtual ~IInteractionStrategy() = default;

    // base нужна только ResourceStrategy (ресурсы хранит база), остальные её не используют
    virtual void apply(Unit& unit, Base& base) const = 0;

    virtual std::string description() const = 0; // что делает — для вывода
};
