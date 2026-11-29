#pragma once
#include "neutral/strategies/IInteractionStrategy.h"

// урон в обход брони (ловушка) (роль ConcreteStrategy)
class DamageStrategy : public IInteractionStrategy {
private:
    int damage_;

public:
    explicit DamageStrategy(int damage);

    void apply(Unit& unit, Base& base) const override;
    std::string description() const override;
};
