#pragma once
#include <cstdint>
#include <vector>
#include "save/GameData.h"

// паттерн СНИМОК
// создает и меняет снимок GameFacade::createMemento
// хранит и носит в файл GameSaver / GameLoader
class GameMemento {
private:
    std::vector<UnitData> unitsData_;
    BaseData baseData_;
    MapData mapData_;
    std::vector<NeutralObjectData> neutralObjectsData_;
    GameProgressData gameProgressData_;

    int version_;
    std::uint32_t checksum_;

public:
    GameMemento(std::vector<UnitData> unitsData, BaseData baseData, MapData mapData, std::vector<NeutralObjectData> neutralObjectsData, GameProgressData gameProgressData);

    const std::vector<UnitData>& unitsData() const;
    const BaseData& baseData() const;
    const MapData& mapData() const;
    const std::vector<NeutralObjectData>& neutralObjectsData() const;
    const GameProgressData& gameProgressData() const;

    int version() const;
    std::uint32_t checksum() const;
};
