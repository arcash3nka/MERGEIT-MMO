#pragma once
#include <memory>
#include "neutral/NeutralObject.h"
#include "units/Unit.h"

// алтарь: усиливает юнита, и КАК — зависит от его категории
// главная демонстрация паттерна «Стратегия»: один объект, один вызов interact,
// а эффект разный — алтарь подставляет нужную стратегию перед применением
// многоразовый: бонус задаётся, а не прибавляется, поэтому не накапливается; действует до гибели
class Altar : public NeutralObject {
private:
    // выбор стратегии отделён от её выполнения
    static std::unique_ptr<IInteractionStrategy> strategyFor(UnitCategory category);

public:
    Altar();

    bool interact(Unit& unit, Base& base) override;
    std::string name() const override;
    char symbol() const override;
    bool isActive() const override;
    NeutralObjectType objectType() const override;
    int power() const override; // у алтаря силы нет: бонус зависит от категории юнита и задан в Altar.cpp
};
