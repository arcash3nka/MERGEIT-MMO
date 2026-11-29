#pragma once
#include <memory>
#include <string>
#include "neutral/strategies/IInteractionStrategy.h"

class Unit;
class Base;

// нейтральный объект на карте: сундук, ловушка, алтарь, источник
// что именно он делает с юнитом — решает стратегия в поле strategy_
// (паттерн «Стратегия»: роль Context)
class NeutralObject {
protected:
    // объект владеет своей стратегией: удаляется объект — удаляется и стратегия
    std::unique_ptr<IInteractionStrategy> strategy_;

    explicit NeutralObject(std::unique_ptr<IInteractionStrategy> strategy);

    // замена стратегии: старая удаляется автоматически (unique_ptr)
    void setStrategy(std::unique_ptr<IInteractionStrategy> strategy);

public:
    virtual ~NeutralObject() = default;

    // юнит закончил ход на клетке объекта
    // false — объект уже использован или юнит мёртв: ничего не произошло
    virtual bool interact(Unit& unit, Base& base) = 0;

    virtual std::string name() const = 0;
    virtual char symbol() const = 0;
    virtual bool isActive() const = 0; // можно ли ещё взаимодействовать

    // что делает текущая стратегия — для вывода
    std::string effect() const;
};
