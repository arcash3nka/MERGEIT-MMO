#pragma once
#include <optional>
#include <string>
#include <vector>
#include "factories/UnitFactory.h"

// 6 видов юнитов для написания в консоль
enum class UnitType {
    Swordsman,
    Tank,
    Bowman,
    Crossbowman,
    LightCavalry,
    HeavyCavalry,
};

// метаданные каждого вида юнита
struct UnitTypeInfo {
    UnitType type;
    std::string id; // написание в команде: "swordsman"
    UnitCategory category; // категория фабрики
    UnitKind kind; // легкий/тяжелый
};

// все виды юнитов по порядку - для вывода и просмотра
const std::vector<UnitTypeInfo>& allUnitTypes();

// инфа по юнитам
const UnitTypeInfo& unitTypeInfo(UnitType type);

// ищет юнитов по слову из команды ("swordsman")
// optional: слова может не быть в таблице — тогда вернётся std::nullopt (пусто),
std::optional<UnitType> unitTypeFromId(const std::string& id);
