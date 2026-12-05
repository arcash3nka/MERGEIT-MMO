#pragma once
#include <iosfwd>
#include <memory>
#include <string>
#include "neutral/strategies/IInteractionStrategy.h"

class Unit;
class Base;

// нейтральный объект на карте: сундук, ловушка, алтарь, источник
// что именно он делает с юнитом — решает стратегия в поле strategy_
// (паттерн «Стратегия»: роль Context)
class NeutralObject {
private:
    // счетчики ID для нейтральных объектов
    // необходимы для реализации команды collect
    static int nextId_;
    int id_;

protected:
    // объект владеет своей стратегией: удаляется объект — удаляется и стратегия
    std::unique_ptr<IInteractionStrategy> strategy_;

    explicit NeutralObject(std::unique_ptr<IInteractionStrategy> strategy);

    // замена стратегии: старая удаляется автоматически (unique_ptr)
    void setStrategy(std::unique_ptr<IInteractionStrategy> strategy);

public:
    virtual ~NeutralObject() = default;

    // юнит закончил ход на клетке объекта
    virtual bool interact(Unit& unit, Base& base) = 0;

    virtual std::string name() const = 0;
    virtual char symbol() const = 0;
    virtual bool isActive() const = 0; // можно ли ещё взаимодействовать
    virtual bool givesResources() const; // можно ли собрать с объекты ресурсы

    int id() const;

    // что делает текущая стратегия — для вывода
    std::string effect() const;
};

std::ostream& operator<<(std::ostream& out, const NeutralObject& object);
