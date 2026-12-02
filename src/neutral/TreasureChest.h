#pragma once
#include "neutral/NeutralObject.h"

// сундук: даёт ресурсы базе; одноразовый — после сбора пуст
class TreasureChest : public NeutralObject {
private:
    bool opened_;

public:
    explicit TreasureChest(int resources = 100);

    bool interact(Unit& unit, Base& base) override;
    std::string name() const override;
    char symbol() const override;
    bool isActive() const override;

    bool givesResources() const override; // сундук - единственный нейтральный объект, с которого можно что то собрать
};
