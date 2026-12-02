#pragma once
#include <optional>
#include <string>
#include <vector>
#include "units/Unit.h" // UnitCategory

// типы зданий
// три производства - фабрики для войск
// кузница - для исследований
enum class BuildingType {
    Barracks, // казарма - пехота
    Range, // стрельбище - лучники
    Stable, // конюшня - конница
    Forge, // кузница - исследования
};

struct BuildingInfo {
    BuildingType type;
    std::string id; // как пишется в команды: barracks
    std::string name; // для вывода
    char symbol; // значок на карте
    int cost; // цена постройки
};

// все типы зданий по порядку - для вывода и просмотра
const std::vector<BuildingInfo>& allBuildingTypes();

// инфа по зданиям
const BuildingInfo& buildingInfo(BuildingType type);

// ищет тип здания по слову из команды ("barracks")
// optional: слова может не быть в таблице — тогда вернётся std::nullopt (пусто),
std::optional<BuildingType> buildingTypeFromId(const std::string& id);

// здание базы
// зданиями владеет Base и наружу отдает только const Building&
// менять склад может только Base
class Building {
private:
    int id_; // номер внутри базы
    BuildingType type_;
    int x_;
    int y_;

    // ресурсы, выделенные зданию коммандой distribute
    // это часть общего учета базы: ресурсы переложены, а не созданы заново
    int stock_;

public:
    Building(int id, BuildingType type, int x, int y);

    // функции для того, чтобы Base могла менять склад
    void deposit(int amount); // amount > 0
    void withdraw(int amount); // 0 < amount <= stock

    // что умеет здание решает его тип
    bool canProduce(UnitCategory category) const;
    bool canResearch() const;

    int id() const;
    BuildingType type() const;
    int x() const;
    int y() const;
    int stock() const;
    const BuildingInfo& info() const; // имя, значок, цена
};
