#include "save/GameMemento.h"
#include <utility> // std::move
#include "save/Crc32.h"
#include "save/MementoSerializer.h"
#include "save/SaveFormat.h"

GameMemento::GameMemento(std::vector<UnitData> unitsData, BaseData baseData, MapData mapData, std::vector<NeutralObjectData> neutralObjectsData, GameProgressData gameProgressData)
    : unitsData_(std::move(unitsData)),
      baseData_(std::move(baseData)),
      mapData_(std::move(mapData)),
      neutralObjectsData_(std::move(neutralObjectsData)),
      gameProgressData_(std::move(gameProgressData)),
      version_(SaveFormat::kVersion),
      checksum_(0) {
    // в теле конструктора все поля уже на месте — снимок можно сериализовать и снять отпечаток
    // тот же текст GameSaver запишет в файл: CRC в заголовке по построению равен checksum()
    checksum_ = crc32(MementoSerializer::toText(*this));
}

const std::vector<UnitData>& GameMemento::unitsData() const {
    return unitsData_;
}

const BaseData& GameMemento::baseData() const {
    return baseData_;
}

const MapData& GameMemento::mapData() const {
    return mapData_;
}

const std::vector<NeutralObjectData>& GameMemento::neutralObjectsData() const {
    return neutralObjectsData_;
}

const GameProgressData& GameMemento::gameProgressData() const {
    return gameProgressData_;
}

int GameMemento::version() const {
    return version_;
}

std::uint32_t GameMemento::checksum() const {
    return checksum_;
}
