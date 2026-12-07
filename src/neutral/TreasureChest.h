#pragma once
#include "neutral/NeutralObject.h"

// сундук: даёт ресурсы базе; одноразовый — после сбора пуст
class TreasureChest : public NeutralObject {
private:
    int resources_; // сколько ресурсов в сундуке — для снимка (стратегия хранит то же число у себя)
    bool opened_;

public:
    // opened — для загрузки: сундук, уже открытый в сохранённой игре, создаётся сразу пустым
    explicit TreasureChest(int resources = 100, bool opened = false);

    bool interact(Unit& unit, Base& base) override;
    std::string name() const override;
    char symbol() const override;
    bool isActive() const override;

    bool givesResources() const override; // сундук - единственный нейтральный объект, с которого можно что то собрать

    NeutralObjectType objectType() const override;
    int power() const override;
};
