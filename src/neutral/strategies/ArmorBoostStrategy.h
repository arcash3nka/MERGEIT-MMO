#pragma once
#include "neutral/strategies/IInteractionStrategy.h"

// усиление брони (алтарь); бонус задаётся, а не прибавляется (роль ConcreteStrategy)
class ArmorBoostStrategy : public IInteractionStrategy {
private:
    int bonus_;

public:
    explicit ArmorBoostStrategy(int bonus);

    void apply(Unit& unit, Base& base) const override;
    std::string description() const override;
};
