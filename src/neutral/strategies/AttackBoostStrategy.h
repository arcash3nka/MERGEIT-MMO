#pragma once
#include "neutral/strategies/IInteractionStrategy.h"

// усиление атаки (алтарь); бонус задаётся, а не прибавляется (роль ConcreteStrategy)
class AttackBoostStrategy : public IInteractionStrategy {
private:
    int bonus_;

public:
    explicit AttackBoostStrategy(int bonus);

    void apply(Unit& unit, Base& base) const override;
    std::string description() const override;
};
