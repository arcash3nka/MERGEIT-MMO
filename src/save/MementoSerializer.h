#pragma once
#include <string>
#include "json/JsonValue.h"
#include "save/GameData.h"
#include "save/GameMemento.h"

// мост «данные снимка <-> дерево JSON»:
// запись (toJson): данные из нашей программы — им доверяем, проверок нет
// чтение (...FromJson): данные из файла — НЕ доверяем, проверяется всё:
//   все ли поля на месте и нет ли лишних, тот ли тип, влезает ли в int, допустимо ли значение,
//   не повторяются ли ID, согласованы ли категории между собой
// ошибка -> SaveError с путём до поля: «units[2].health: ожидалось целое число, а здесь строка»
// path — путь до текущего узла; функции передают детям удлинённый путь
// проверки, которым нужен живой мир (клетка свободна, юнит внутри карты), — при сборке мира (GameMediator)
namespace MementoSerializer {
    // ===== запись =====
    JsonValue toJson(const UnitData& unit);
    JsonValue toJson(const BuildingData& building);
    JsonValue toJson(const BaseData& base);
    JsonValue toJson(const MapData& map);
    JsonValue toJson(const NeutralObjectData& object);
    JsonValue toJson(const GameProgressData& progress);
    JsonValue toJson(const GameMemento& memento);

    // тело файла сохранения: JSON снимка + '\n' в конце
    // единственное место, где определён канонический текст: по нему считают CRC и снимок, и GameSaver
    std::string toText(const GameMemento& memento);

    // ===== чтение =====
    UnitData unitFromJson(const JsonValue& json, const std::string& path);
    BuildingData buildingFromJson(const JsonValue& json, const std::string& path);
    BaseData baseFromJson(const JsonValue& json, const std::string& path);
    MapData mapFromJson(const JsonValue& json, const std::string& path);
    NeutralObjectData neutralObjectFromJson(const JsonValue& json, const std::string& path);
    GameProgressData progressFromJson(const JsonValue& json, const std::string& path);

    // корень файла целиком + сверки между категориями
    GameMemento mementoFromJson(const JsonValue& json);
}
