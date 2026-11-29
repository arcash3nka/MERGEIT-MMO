#pragma once
#include "terrain/Terrain.h"

// лес: тяжёлым нельзя, остальным скорость x0.5 и укрытие +10
// настоящая клетка (роль RealSubject): только правила, без проверок и логов
class Forest : public Terrain {
public:
    bool isPassable(const Unit& unit) const override;
    double speedMultiplier(const Unit& unit) const override;
    int defenseBonus(const Unit& unit) const override;
    std::string name() const override;
    char symbol() const override;
};
