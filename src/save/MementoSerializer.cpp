#include "save/MementoSerializer.h"
#include <cstddef> // std::size_t
#include <cstdint> // std::int64_t
#include <initializer_list> // список ожидаемых ключей: {"id", "x", ...}
#include <limits> // std::numeric_limits
#include <optional>
#include <set>
#include <utility> // std::move
#include "json/JsonWriter.h"
#include "save/SaveError.h"
#include "save/SaveFormat.h"
#include "util/JsonEscape.h"

namespace {
    constexpr int kMaxInt = std::numeric_limits<int>::max();

    // ===================== путь до узла — для сообщений об ошибках =====================

    // "base" + "buildings" -> "base.buildings"; у корня путь пустой
    std::string child(const std::string& path, const std::string& key) {
        return path.empty() ? key : path + "." + key;
    }

    // "units" + 2 -> "units[2]"
    std::string item(const std::string& path, std::size_t index) {
        return path + "[" + std::to_string(index) + "]";
    }

    [[noreturn]] void fail(const std::string& path, const std::string& message) {
        throw SaveError(path.empty() ? message : path + ": " + message);
    }

    // ===================== проверки и чтение узлов =====================

    const JsonValue& expectType(const JsonValue& value, JsonType type, const std::string& path) {
        if (!value.is(type)) {
            fail(path, "ожидалось " + jsonTypeName(type) + ", а здесь " + jsonTypeName(value.type()));
        }
        return value;
    }

    // объект ровно с этими ключами: ни одного пропущенного и ни одного лишнего
    // формат версии 1 строгий — незнакомое поле значит «файл не наш или испорчен»
    void expectKeys(const JsonValue& object, std::initializer_list<const char*> keys, const std::string& path) {
        expectType(object, JsonType::Object, path);
        for (const char* key : keys) {
            if (!object.find(key)) {
                fail(path, std::string("нет поля «") + key + "»");
            }
        }
        for (const auto& member : object.asObject()) {
            bool known = false;
            for (const char* key : keys) {
                if (member.first == key) {
                    known = true;
                    break;
                }
            }
            if (!known) {
                fail(path, "лишнее поле " + jsonString(member.first)); // jsonString: ключ из файла — экранируем
            }
        }
    }

    // поле объекта; вызывается только после expectKeys — поле гарантированно есть
    const JsonValue& at(const JsonValue& object, const char* key) {
        return *object.find(key);
    }

    // в файле число 64-битное: сначала проверяем диапазон, потом сужаем до int
    int toInt(const JsonValue& value, const std::string& path, int min, int max) {
        std::int64_t number = expectType(value, JsonType::Integer, path).asInteger();
        if (number < min || number > max) {
            fail(path, "значение " + std::to_string(number) + " вне допустимого диапазона [" + std::to_string(min)
                           + ", " + std::to_string(max) + "]");
        }
        return static_cast<int>(number);
    }

    int readInt(const JsonValue& object, const char* key, const std::string& path, int min, int max) {
        return toInt(at(object, key), child(path, key), min, max);
    }

    bool readBool(const JsonValue& object, const char* key, const std::string& path) {
        return expectType(at(object, key), JsonType::Bool, child(path, key)).asBool();
    }

    const JsonValue::Array& readArray(const JsonValue& object, const char* key, const std::string& path) {
        return expectType(at(object, key), JsonType::Array, child(path, key)).asArray();
    }

    // строка -> перечисление через таблицу проекта (unitTypeFromId, buildingTypeFromId, ...)
    // шаблон: одна функция на все четыре перечисления — у их функций поиска одинаковая сигнатура
    template <typename T>
    T toEnum(const JsonValue& value, const std::string& path, std::optional<T> (*fromId)(const std::string&),
             const std::string& what) {
        const std::string& id = expectType(value, JsonType::String, path).asString();
        std::optional<T> result = fromId(id);
        if (!result) {
            fail(path, "неизвестный " + what + " " + jsonString(id));
        }
        return *result;
    }

    template <typename T>
    T readEnum(const JsonValue& object, const char* key, const std::string& path,
               std::optional<T> (*fromId)(const std::string&), const std::string& what) {
        return toEnum(at(object, key), child(path, key), fromId, what);
    }

    // insert в set возвращает пару; .second == false — такой ID уже был
    void expectUniqueId(std::set<int>& seen, int id, const std::string& path) {
        if (!seen.insert(id).second) {
            fail(path, "ID " + std::to_string(id) + " повторяется");
        }
    }
}

namespace MementoSerializer {
    // ===================== запись =====================
    // порядок add — порядок ключей в файле: он часть формата и влияет на контрольную сумму

    JsonValue toJson(const UnitData& unit) {
        JsonValue json = JsonValue::object();
        json.add("id", unit.id)
            .add("type", unitTypeInfo(unit.type).id) // перечисление -> слово из таблицы ЛР3: "swordsman"
            .add("x", unit.x)
            .add("y", unit.y)
            .add("health", unit.health)
            .add("attackBonus", unit.attackBonus)
            .add("armorBonus", unit.armorBonus);
        return json;
    }

    JsonValue toJson(const BuildingData& building) {
        JsonValue json = JsonValue::object();
        json.add("id", building.id)
            .add("type", buildingInfo(building.type).id)
            .add("x", building.x)
            .add("y", building.y)
            .add("stock", building.stock);
        return json;
    }

    JsonValue toJson(const BaseData& base) {
        JsonValue buildings = JsonValue::array();
        for (const BuildingData& building : base.buildings) {
            buildings.push(toJson(building));
        }

        JsonValue json = JsonValue::object();
        json.add("x", base.x)
            .add("y", base.y)
            .add("health", base.health)
            .add("defenseLevel", base.defenseLevel)
            .add("maxUnits", base.maxUnits)
            .add("currentUnits", base.currentUnits)
            .add("resources", base.resources)
            .add("nextBuildingId", base.nextBuildingId)
            .add("buildings", std::move(buildings)); // move: массив больше не нужен — не копируем
        return json;
    }

    JsonValue toJson(const MapData& map) {
        JsonValue rows = JsonValue::array();
        for (const std::vector<int>& row : map.terrainTypes) {
            JsonValue cells = JsonValue::array();
            for (int code : row) {
                cells.push(code);
            }
            rows.push(std::move(cells));
        }

        JsonValue json = JsonValue::object();
        json.add("width", map.width).add("height", map.height).add("terrainTypes", std::move(rows));
        return json;
    }

    JsonValue toJson(const NeutralObjectData& object) {
        JsonValue json = JsonValue::object();
        json.add("id", object.id)
            .add("type", neutralObjectTypeInfo(object.type).id)
            .add("x", object.x)
            .add("y", object.y)
            .add("isUsed", object.isUsed)
            .add("power", object.power);
        return json;
    }

    JsonValue toJson(const GameProgressData& progress) {
        JsonValue researched = JsonValue::array();
        for (Technology technology : progress.researched) {
            researched.push(technologyInfo(technology).id);
        }

        JsonValue json = JsonValue::object();
        json.add("turnNumber", progress.turnNumber)
            .add("researched", std::move(researched))
            .add("nextUnitId", progress.nextUnitId)
            .add("nextObjectId", progress.nextObjectId);
        return json;
    }

    JsonValue toJson(const GameMemento& memento) {
        JsonValue units = JsonValue::array();
        for (const UnitData& unit : memento.unitsData()) {
            units.push(toJson(unit));
        }
        JsonValue objects = JsonValue::array();
        for (const NeutralObjectData& object : memento.neutralObjectsData()) {
            objects.push(toJson(object));
        }

        // пять категорий снимка — пять ключей корня
        JsonValue json = JsonValue::object();
        json.add("units", std::move(units))
            .add("base", toJson(memento.baseData()))
            .add("map", toJson(memento.mapData()))
            .add("objects", std::move(objects))
            .add("progress", toJson(memento.gameProgressData()));
        return json;
    }

    std::string toText(const GameMemento& memento) {
        // '\n' в конце: текстовый файл по правилам POSIX заканчивается переводом строки
        return JsonWriter::write(toJson(memento)) + "\n";
    }

    // ===================== чтение =====================
    // каждое поле: тип + диапазон; ID и координаты — не отрицательные, hp — не меньше 1
    // координаты ограничены размером самой большой допустимой карты;
    // попадание в настоящую карту проверит сборка мира

    UnitData unitFromJson(const JsonValue& json, const std::string& path) {
        expectKeys(json, {"id", "type", "x", "y", "health", "attackBonus", "armorBonus"}, path);
        UnitData unit;
        unit.id = readInt(json, "id", path, 1, kMaxInt);
        unit.type = readEnum(json, "type", path, &unitTypeFromId, "вид юнита");
        unit.x = readInt(json, "x", path, 0, SaveFormat::kMaxMapSide - 1);
        unit.y = readInt(json, "y", path, 0, SaveFormat::kMaxMapSide - 1);
        unit.health = readInt(json, "health", path, 1, kMaxInt); // мёртвых юнитов в снимке нет
        unit.attackBonus = readInt(json, "attackBonus", path, 0, kMaxInt);
        unit.armorBonus = readInt(json, "armorBonus", path, 0, kMaxInt);
        return unit;
    }

    BuildingData buildingFromJson(const JsonValue& json, const std::string& path) {
        expectKeys(json, {"id", "type", "x", "y", "stock"}, path);
        BuildingData building;
        building.id = readInt(json, "id", path, 1, kMaxInt);
        building.type = readEnum(json, "type", path, &buildingTypeFromId, "вид здания");
        building.x = readInt(json, "x", path, 0, SaveFormat::kMaxMapSide - 1);
        building.y = readInt(json, "y", path, 0, SaveFormat::kMaxMapSide - 1);
        building.stock = readInt(json, "stock", path, 0, kMaxInt);
        return building;
    }

    BaseData baseFromJson(const JsonValue& json, const std::string& path) {
        expectKeys(json, {"x", "y", "health", "defenseLevel", "maxUnits", "currentUnits", "resources",
                          "nextBuildingId", "buildings"}, path);
        BaseData base;
        base.x = readInt(json, "x", path, 0, SaveFormat::kMaxMapSide - 1);
        base.y = readInt(json, "y", path, 0, SaveFormat::kMaxMapSide - 1);
        base.health = readInt(json, "health", path, 1, kMaxInt);
        base.defenseLevel = readInt(json, "defenseLevel", path, 0, kMaxInt);
        base.maxUnits = readInt(json, "maxUnits", path, 1, kMaxInt);
        base.currentUnits = readInt(json, "currentUnits", path, 0, kMaxInt);
        base.resources = readInt(json, "resources", path, 0, kMaxInt);
        base.nextBuildingId = readInt(json, "nextBuildingId", path, 1, kMaxInt);
        if (base.currentUnits > base.maxUnits) {
            fail(child(path, "currentUnits"), "юнитов больше лимита " + std::to_string(base.maxUnits));
        }

        const std::string buildingsPath = child(path, "buildings");
        const JsonValue::Array& buildings = readArray(json, "buildings", path);
        std::set<int> ids;
        for (std::size_t i = 0; i < buildings.size(); ++i) {
            const std::string buildingPath = item(buildingsPath, i);
            BuildingData building = buildingFromJson(buildings[i], buildingPath);
            expectUniqueId(ids, building.id, buildingPath);
            // иначе следующее построенное здание получило бы ID уже существующего
            if (building.id >= base.nextBuildingId) {
                fail(buildingPath, "ID " + std::to_string(building.id) + " должен быть меньше nextBuildingId ("
                                       + std::to_string(base.nextBuildingId) + ")");
            }
            base.buildings.push_back(building);
        }
        return base;
    }

    MapData mapFromJson(const JsonValue& json, const std::string& path) {
        expectKeys(json, {"width", "height", "terrainTypes"}, path);
        MapData map;
        map.width = readInt(json, "width", path, 1, SaveFormat::kMaxMapSide);
        map.height = readInt(json, "height", path, 1, SaveFormat::kMaxMapSide);

        // матрица обязана быть прямоугольной и совпадать с заявленным размером
        const std::string rowsPath = child(path, "terrainTypes");
        const JsonValue::Array& rows = readArray(json, "terrainTypes", path);
        if (rows.size() != static_cast<std::size_t>(map.height)) {
            fail(rowsPath, "строк " + std::to_string(rows.size()) + ", а height = " + std::to_string(map.height));
        }
        for (std::size_t y = 0; y < rows.size(); ++y) {
            const std::string rowPath = item(rowsPath, y);
            const JsonValue::Array& cells = expectType(rows[y], JsonType::Array, rowPath).asArray();
            if (cells.size() != static_cast<std::size_t>(map.width)) {
                fail(rowPath, "клеток " + std::to_string(cells.size()) + ", а width = " + std::to_string(map.width));
            }

            std::vector<int> row;
            row.reserve(cells.size()); // размер известен — память выделяется один раз
            for (std::size_t x = 0; x < cells.size(); ++x) {
                const std::string cellPath = item(rowPath, x);
                int code = toInt(cells[x], cellPath, 0, kMaxInt);
                if (!SaveFormat::terrainSymbol(code)) {
                    fail(cellPath, "неизвестный код ландшафта " + std::to_string(code));
                }
                row.push_back(code);
            }
            map.terrainTypes.push_back(std::move(row));
        }
        return map;
    }

    NeutralObjectData neutralObjectFromJson(const JsonValue& json, const std::string& path) {
        expectKeys(json, {"id", "type", "x", "y", "isUsed", "power"}, path);
        NeutralObjectData object;
        object.id = readInt(json, "id", path, 1, kMaxInt);
        object.type = readEnum(json, "type", path, &neutralObjectTypeFromId, "вид объекта");
        object.x = readInt(json, "x", path, 0, SaveFormat::kMaxMapSide - 1);
        object.y = readInt(json, "y", path, 0, SaveFormat::kMaxMapSide - 1);
        object.isUsed = readBool(json, "isUsed", path);
        object.power = readInt(json, "power", path, 0, kMaxInt);
        return object;
    }

    GameProgressData progressFromJson(const JsonValue& json, const std::string& path) {
        expectKeys(json, {"turnNumber", "researched", "nextUnitId", "nextObjectId"}, path);
        GameProgressData progress;
        progress.turnNumber = readInt(json, "turnNumber", path, 0, kMaxInt);
        progress.nextUnitId = readInt(json, "nextUnitId", path, 1, kMaxInt);
        progress.nextObjectId = readInt(json, "nextObjectId", path, 1, kMaxInt);

        const std::string researchedPath = child(path, "researched");
        const JsonValue::Array& researched = readArray(json, "researched", path);
        for (std::size_t i = 0; i < researched.size(); ++i) {
            const std::string technologyPath = item(researchedPath, i);
            Technology technology = toEnum(researched[i], technologyPath, &technologyFromId, "технология");
            // технологий всего несколько — линейный поиск повтора проще set
            for (Technology known : progress.researched) {
                if (known == technology) {
                    fail(technologyPath, "технология " + jsonString(technologyInfo(technology).id) + " повторяется");
                }
            }
            progress.researched.push_back(technology);
        }
        return progress;
    }

    GameMemento mementoFromJson(const JsonValue& json) {
        expectKeys(json, {"units", "base", "map", "objects", "progress"}, "");

        std::vector<UnitData> units;
        std::set<int> unitIds;
        const JsonValue::Array& unitsJson = readArray(json, "units", "");
        for (std::size_t i = 0; i < unitsJson.size(); ++i) {
            const std::string unitPath = item("units", i);
            UnitData unit = unitFromJson(unitsJson[i], unitPath);
            expectUniqueId(unitIds, unit.id, unitPath);
            units.push_back(unit);
        }

        BaseData base = baseFromJson(at(json, "base"), "base");
        MapData map = mapFromJson(at(json, "map"), "map");

        std::vector<NeutralObjectData> objects;
        std::set<int> objectIds;
        const JsonValue::Array& objectsJson = readArray(json, "objects", "");
        for (std::size_t i = 0; i < objectsJson.size(); ++i) {
            const std::string objectPath = item("objects", i);
            NeutralObjectData object = neutralObjectFromJson(objectsJson[i], objectPath);
            expectUniqueId(objectIds, object.id, objectPath);
            objects.push_back(object);
        }

        GameProgressData progress = progressFromJson(at(json, "progress"), "progress");

        // ===== сверки между категориями =====
        // все юниты на поле принадлежат базе — счётчик базы обязан совпасть со списком
        if (static_cast<std::size_t>(base.currentUnits) != units.size()) {
            fail("base.currentUnits", "у базы " + std::to_string(base.currentUnits) + " юнитов, а в списке units "
                                          + std::to_string(units.size()));
        }
        // set отсортирован: rbegin() — наибольший ID
        if (!unitIds.empty() && *unitIds.rbegin() >= progress.nextUnitId) {
            fail("progress.nextUnitId", "должен быть больше наибольшего ID юнита ("
                                            + std::to_string(*unitIds.rbegin()) + ")");
        }
        if (!objectIds.empty() && *objectIds.rbegin() >= progress.nextObjectId) {
            fail("progress.nextObjectId", "должен быть больше наибольшего ID объекта ("
                                              + std::to_string(*objectIds.rbegin()) + ")");
        }

        return GameMemento(std::move(units), std::move(base), std::move(map), std::move(objects),
                           std::move(progress));
    }
}
