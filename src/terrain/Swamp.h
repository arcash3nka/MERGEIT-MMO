#pragma once
#include "terrain/Terrain.h"

// болото: всем можно, скорость x0.5, без бонуса защиты
// настоящая клетка (роль RealSubject): только правила, без проверок и логов
class Swamp : public Terrain {
public:
    bool isPassable(const Unit& unit) const override;
    double speedMultiplier(const Unit& unit) const override;
    int defenseBonus(const Unit& unit) const override;
    std::string name() const override;
    char symbol() const override;
};
