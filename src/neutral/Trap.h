#pragma once
#include "neutral/NeutralObject.h"

// ловушка: наносит урон в обход брони; срабатывает один раз
class Trap : public NeutralObject {
private:
    bool triggered_;

public:
    explicit Trap(int damage = 30);

    bool interact(Unit& unit, Base& base) override;
    std::string name() const override;
    char symbol() const override;
    bool isActive() const override;
};
