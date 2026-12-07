#pragma once
#include "neutral/NeutralObject.h"

// источник энергии: лечит; многоразовый, мёртвых не лечит
class EnergySource : public NeutralObject {
private:
    int amount_; // сила лечения — для снимка

public:
    explicit EnergySource(int amount = 40);

    bool interact(Unit& unit, Base& base) override;
    std::string name() const override;
    char symbol() const override;
    bool isActive() const override;

    NeutralObjectType objectType() const override;
    int power() const override;
};
