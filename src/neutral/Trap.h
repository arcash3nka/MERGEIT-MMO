#pragma once
#include "neutral/NeutralObject.h"

// ловушка: наносит урон в обход брони; срабатывает один раз
class Trap : public NeutralObject {
private:
    int damage_; // урон — для снимка
    bool triggered_;

public:
    // triggered — для загрузки: уже сработавшая ловушка создаётся сразу неактивной
    explicit Trap(int damage = 30, bool triggered = false);

    bool interact(Unit& unit, Base& base) override;
    std::string name() const override;
    char symbol() const override;
    bool isActive() const override;

    NeutralObjectType objectType() const override;
    int power() const override;
};
