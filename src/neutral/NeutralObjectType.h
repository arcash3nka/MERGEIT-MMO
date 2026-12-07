#pragma once
#include <optional>
#include <string>
#include <vector>

// вид нейтрального объекта для сохранения
enum class NeutralObjectType {
    TreasureChest,
    Trap,
    Altar,
    EnergySource,
};

struct NeutralObjectTypeInfo {
    NeutralObjectType type;
    std::string id; // как пишется в файле сохранения - как пример: "chest"
};

// все виды по порядку
const std::vector<NeutralObjectTypeInfo>& allNeutralObjectTypes();

// инфа по виду
const NeutralObjectTypeInfo& neutralObjectTypeInfo(NeutralObjectType type);

// вид по слову из файла; nullopt — такого слова нет
std::optional<NeutralObjectType> neutralObjectTypeFromId(const std::string& id);
