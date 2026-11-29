#pragma once
#include "neutral/strategies/IInteractionStrategy.h"

// ресурсы базе (сундук) (роль ConcreteStrategy)
class ResourceStrategy : public IInteractionStrategy {
private:
    int amount_;

public:
    explicit ResourceStrategy(int amount);

    void apply(Unit& unit, Base& base) const override;
    std::string description() const override;
};
