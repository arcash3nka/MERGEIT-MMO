#pragma once

// броня: неизменяемая, задаётся один раз при создании
class Armor {
private:
    int value_;

public:
    explicit Armor(int unitArmor);

    // уменьшение урона на величину брони: max(0, damage - броня)
    // ЕДИНСТВЕННОЕ место в проекте, где вычитается броня
    int reduceDamage(int damage) const;

    int armor() const; // получить значение брони
};
