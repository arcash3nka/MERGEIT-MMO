#pragma once
#include "neutral/strategies/IInteractionStrategy.h"

// лечение (источник); мёртвых не лечит (роль ConcreteStrategy)
class HealStrategy : public IInteractionStrategy {
private:
    int amount_;

public:
    explicit HealStrategy(int amount);

    void apply(Unit& unit, Base& base) const override;
    std::string description() const override;
};
