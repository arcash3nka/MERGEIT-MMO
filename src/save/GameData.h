#pragma once
#include <vector>
#include "base/Building.h" // BuildingType
#include "base/Technology.h" // Technology
#include "game/UnitType.h" // UnitType
#include "neutral/NeutralObjectType.h" // NeutralObjectType

// данные снимка (DTO, Data Transfer Object): только значения — без указателей и ссылок на живые объекты
// struct с открытыми полями: инварианта у «посылки с данными» нет;
// проверки — там, где данные входят в систему (MementoSerializer) и где применяются (сборка мира)
// значения по умолчанию — чтобы в полях не было мусора; настоящие значения заполняет снимок или загрузчик
// копия любой структуры глубокая: vector копирует элементы — снимок не зависит от мира

// юнит
// итоговая атака и броня не хранятся
// хранение только источников
struct UnitData {
    int id = 0;
    UnitType type = UnitType::Swordsman; // вид; из него — max hp, базовые атака, броня, скорость
    int x = 0;
    int y = 0;
    int health = 0; // текущее hp
    int attackBonus = 0; // бонус алтаря к атаке
    int armorBonus = 0; // бонус алтаря к броне
};

// здание базы
struct BuildingData {
    int id = 0;
    BuildingType type = BuildingType::Barracks;
    int x = 0;
    int y = 0;
    int stock = 0; // ресурсы на складе здания (команда distribute)
};

// база
struct BaseData {
    int x = 0;
    int y = 0;
    int health = 0;
    int defenseLevel = 0;
    int maxUnits = 0; // лимит юнитов
    int currentUnits = 0; // сколько юнитов у базы — сверяется со списком юнитов при загрузке
    int resources = 0; // свободные ресурсы (один вид ресурсов)
    int nextBuildingId = 1; // какой ID получит следующее здание
    std::vector<BuildingData> buildings;
};

// карта ландшафта
// terrainTypes[y][x] — код клетки: 0 — равнина, 1 — лес, 2 — болото (SaveFormat::terrainCode)
struct MapData {
    int width = 0;
    int height = 0;
    std::vector<std::vector<int>> terrainTypes;
};

// нейтральный объект
// одноразовость следует из вида: сундук и ловушка одноразовые, алтарь и источник — нет
struct NeutralObjectData {
    int id = 0;
    NeutralObjectType type = NeutralObjectType::TreasureChest;
    int x = 0;
    int y = 0;
    bool isUsed = false; // одноразовый объект уже сработал
    int power = 0; // сила эффекта: ресурсы сундука, урон ловушки, лечение источника; у алтаря 0
};

// прогресс игры
// исследование и производство в модели мгновенные — поэтому очереди и «процента» нет,
// а прогресс исследований — это список изученных технологий
struct GameProgressData {
    int turnNumber = 0; // сколько успешных действий игрока совершено
    std::vector<Technology> researched; // изученные технологии
    // счётчики ID: новый юнит или объект после загрузки не должен получить ID уже существующего или погибшего
    int nextUnitId = 1;
    int nextObjectId = 1;
};
