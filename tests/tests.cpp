// модульные тесты классов ЛР1–ЛР5
// assert: если условие ложно — программа падает и пишет файл и строку проверки
// поэтому собирать тесты нужно БЕЗ -DNDEBUG, иначе assert отключится
// строки [INFO] / [WARNING] в выводе — это журнал фасадов из тестов ЛР3, а не ошибки
#include <algorithm> // std::count, std::count_if
#include <cstdint> // std::uint32_t
#include <cassert>
#include <cstdio>  // std::remove
#include <fstream> // std::ifstream
#include <iostream>
#include <sstream> // std::ostringstream
#include <type_traits> // std::is_copy_constructible_v
#include <memory>
#include <stdexcept>
#include <string>
#include <utility> // std::pair
#include <vector>

#include "attributes/Health.h"
#include "base/Base.h"
#include "base/Building.h"
#include "base/Technology.h"
#include "factories/ArcherFactory.h"
#include "factories/CavalryFactory.h"
#include "factories/InfantryFactory.h"
#include "field/GameField.h"
#include "game/GameFacade.h"
#include "game/GameMediator.h"
#include "json/JsonParser.h"
#include "json/JsonWriter.h"
#include "logging/ConsoleLogger.h"
#include "logging/CsvFormatter.h"
#include "logging/FileLogger.h"
#include "logging/JsonFormatter.h"
#include "logging/LogFactory.h"
#include "logging/LoggingProxy.h"
#include "logging/NullLogger.h"
#include "logging/TextFormatter.h"
#include "neutral/Altar.h"
#include "neutral/EnergySource.h"
#include "neutral/Trap.h"
#include "neutral/TreasureChest.h"
#include "save/AtomicFileWriter.h"
#include "save/Crc32.h"
#include "save/FileValidator.h"
#include "save/GameSaver.h"
#include "save/MementoSerializer.h"
#include "save/SaveError.h"
#include "save/SaveFormat.h"
#include "terrain/Forest.h"
#include "terrain/Plain.h"
#include "terrain/Swamp.h"
#include "terrain/TerrainMap.h"
#include "terrain/TerrainProxy.h"
#include "ui/Console.h" // OutputCapture
#include "util/ToString.h"
#include "units/Archer/Bowman.h"
#include "units/Archer/Crossbowman.h"
#include "units/Cavalry/Lightcavalry.h"
#include "units/Infantry/Swordsman.h"
#include "units/Infantry/Tank.h"

// ===================== вспомогательное =====================
// наблюдатель для тестов: просто считает события
class CountingObserver : public IObserver {
public:
    int created = 0;
    int damaged = 0;
    int destroyed = 0;

    void onUnitEvent(const UnitEvent& event) override {
        switch (event.type()) {
            case UnitEventType::Created: ++created; break;
            case UnitEventType::Damaged: ++damaged; break;
            case UnitEventType::Destroyed: ++destroyed; break;
            default: break; // ЛР4: Moved / Attacked / Healed этот наблюдатель не считает
        }
    }
};

// «сломанная» клетка: нарушает контракт (множитель 0) — прокси должен это поймать
class BrokenTerrain : public Terrain {
public:
    bool isPassable(const Unit&) const override { return true; }
    double speedMultiplier(const Unit&) const override { return 0.0; }
    int defenseBonus(const Unit&) const override { return -1; }
    std::string name() const override { return "Сломанная"; }
    char symbol() const override { return '?'; }
};

// ЛР4: журнал для тестов ЛР2–ЛР3 — молчит, чтобы не засорять вывод
// объявлен на уровне файла: живёт дольше любого мира, который на него ссылается
NullLogger silent;

const std::vector<std::string> kTestLayout = {
    "....",
    ".^~.",
    "....",
};

// ===================== Health =====================
void testHealthCreate() {
    Health h(100);
    assert(h.currentHealth() == 100);
    assert(h.maxHealth() == 100);
    assert(!h.isZero());

    // здоровье <= 0 — объект не создаётся
    bool thrown = false;
    try {
        Health bad(0);
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    assert(thrown);
}

void testHealthDecreaseIncrease() {
    Health h(100);
    h.decrease(30);
    assert(h.currentHealth() == 70);

    // лечение не выше максимума
    h.increase(50);
    assert(h.currentHealth() == 100);

    // урон больше здоровья — обрезается до 0
    h.decrease(1000);
    assert(h.isZero());

    bool thrown = false;
    try {
        h.increase(-1);
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    assert(thrown);
}

void testHealthDeadIsNotHealed() {
    Health h(100);
    h.decrease(100);

    // дыра 2 из ЛР1: раньше здесь юнит «воскресал»
    h.increase(50);
    assert(h.isZero());
}

// ===================== Unit =====================
void testUnitAttack() {
    Swordsman a(0, 0);
    Swordsman b(1, 0);

    // урон = атака a - броня b = 25 - 5 = 20
    assert(a.attack(b));
    assert(b.health() == 80);
    assert(a.health() == 100);

    // бонус клетки цели прибавляется к броне: 25 - (5 + 10) = 10
    assert(a.attack(b, 10));
    assert(b.health() == 70);
}

void testUnitAttackSelfAndDead() {
    Swordsman a(0, 0);
    Swordsman b(1, 0);

    // дыра 5 из ЛР1: раньше юнит мог ударить сам себя
    assert(!a.attack(a));
    assert(a.health() == 100);

    b.takeDamage(1000);
    assert(!a.attack(b));
    assert(!b.attack(a));
}

void testUnitIdAndClone() {
    Swordsman a(0, 0);
    Swordsman b(1, 0);
    assert(a.id() != b.id());

    // копия — снимок того же юнита: ID сохраняется, объект другой
    std::unique_ptr<Unit> copy = a.clone();
    assert(copy->id() == a.id());
    assert(copy.get() != &a);
}

void testUnitBonusNotAccumulated() {
    Bowman bowman(0, 0);
    bowman.setAttackBonus(15);
    bowman.setAttackBonus(15);
    // бонус задаётся, а не прибавляется
    assert(bowman.attackPower() == 30 + 15);

    bowman.setArmorBonus(10);
    assert(bowman.armor() == 5 + 10);
}

void testUnitHeal() {
    Swordsman unit(0, 0);
    unit.takeDamage(50);
    assert(unit.heal(30));
    assert(unit.health() == 80);

    unit.takeDamage(1000);
    assert(!unit.heal(30));
    assert(unit.health() == 0);
}

// ===================== Observer =====================
void testUnitEventsDestroyedOnce() {
    CountingObserver observer;
    Swordsman unit(0, 0);
    unit.subscribe(&observer);
    unit.subscribe(&observer); // повторная подписка игнорируется

    unit.takeDamage(40);
    assert(observer.damaged == 1);
    assert(observer.destroyed == 0);

    unit.takeDamage(1000);
    unit.takeDamage(1000); // по мёртвому — событий больше нет
    assert(observer.damaged == 2);
    assert(observer.destroyed == 1);
}

void testUnsubscribe() {
    CountingObserver observer;
    Swordsman unit(0, 0);
    unit.subscribe(&observer);
    unit.unsubscribe(&observer);
    unit.unsubscribe(&observer); // отписка того, кого нет, — не ошибка

    unit.takeDamage(10);
    assert(observer.damaged == 0);
}

void testCloneHasNoSubscribers() {
    CountingObserver observer;
    Swordsman unit(0, 0);
    unit.subscribe(&observer);

    // копия не должна слать события тем же подписчикам
    std::unique_ptr<Unit> copy = unit.clone();
    copy->takeDamage(1000);
    assert(observer.damaged == 0);
    assert(observer.destroyed == 0);
}

// ===================== GameField =====================
void testFieldConstIteration() {
    InfantryFactory infantry;
    GameField field(3, 3, 5);
    field.spawnUnit(infantry, UnitKind::Light, 0, 0);
    field.spawnUnit(infantry, UnitKind::Heavy, 2, 2);

    const GameField& view = field;
    int count = 0;
    for (const Unit& unit : view) {
        assert(unit.isAlive());
        ++count;
    }
    assert(count == 2);

    const GameField empty(2, 2, 1);
    assert(empty.begin() == empty.end());
}

void testFieldFindById() {
    InfantryFactory infantry;
    GameField field(3, 3, 5);
    field.spawnUnit(infantry, UnitKind::Light, 1, 1);
    Unit* unit = field.getUnit(1, 1);
    assert(field.findById(unit->id()) == unit);
    assert(field.findById(-1) == nullptr);
}

// ===================== Terrain и Proxy =====================
void testTerrainRules() {
    Plain plain;
    Forest forest;
    Swamp swamp;
    Swordsman light(0, 0);
    Tank heavy(0, 0);

    // нейтральный множитель — 1, а не 0
    assert(plain.isPassable(heavy));
    assert(plain.speedMultiplier(heavy) == 1.0);
    assert(plain.defenseBonus(heavy) == 0);

    assert(!forest.isPassable(heavy));
    assert(forest.isPassable(light));
    assert(forest.defenseBonus(light) == 10);

    assert(swamp.isPassable(heavy));
    assert(swamp.speedMultiplier(heavy) == 0.5);
}

void testProxyDelegatesAndChecks() {
    Forest forest;
    TerrainProxy proxy(forest, silent);
    Swordsman light(0, 0);
    Tank heavy(0, 0);

    // тот же ответ, что у настоящей клетки
    assert(proxy.isPassable(light));
    assert(!proxy.isPassable(heavy));
    assert(proxy.defenseBonus(light) == 10);

    // проверка самого прокси: мёртвый не ходит, бонуса не получает
    light.takeDamage(1000);
    assert(!proxy.isPassable(light));
    assert(proxy.defenseBonus(light) == 0);
}

void testProxyRejectsBrokenTerrain() {
    BrokenTerrain broken;
    TerrainProxy proxy(broken, silent);
    Swordsman unit(0, 0);

    bool thrown = false;
    try {
        proxy.speedMultiplier(unit);
    } catch (const std::logic_error&) {
        thrown = true;
    }
    assert(thrown);

    thrown = false;
    try {
        proxy.defenseBonus(unit);
    } catch (const std::logic_error&) {
        thrown = true;
    }
    assert(thrown);
}

void testTerrainMap() {
    TerrainMap map(kTestLayout, silent);
    assert(map.width() == 4);
    assert(map.height() == 3);
    assert(map.terrainAt(1, 1).symbol() == '^');

    // карта отдаёт прокси: проверка «мёртвый не ходит» срабатывает даже на равнине
    Swordsman dead(0, 0);
    dead.takeDamage(1000);
    assert(!map.terrainAt(0, 0).isPassable(dead));

    // объекты: одна клетка — один объект
    assert(map.placeObject(3, 2, std::make_unique<Trap>()));
    assert(!map.placeObject(3, 2, std::make_unique<Altar>()));
    assert(map.getNeutralObjectAt(3, 2) != nullptr);
    assert(map.getNeutralObjectAt(0, 0) == nullptr);

    bool thrown = false;
    try {
        TerrainMap bad({"..", "."}, silent);
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    assert(thrown);
}

// ===================== Base =====================
void testBaseCreateAndRefuse() {
    InfantryFactory infantry;
    GameField field(4, 3, 12);
    TerrainMap map(kTestLayout, silent);
    Base base(field, map, 0, 0, 2, silent);

    assert(base.createUnit(infantry, UnitKind::Light, 1, 0));
    assert(base.unitCount() == 1);
    assert(base.resources() == 200 - Base::unitCost());

    // отказы: ни база, ни поле не меняются
    assert(!base.createUnit(infantry, UnitKind::Light, 1, 0)); // занято
    assert(!base.createUnit(infantry, UnitKind::Heavy, 1, 1)); // Tank в лес
    assert(!base.createUnit(infantry, UnitKind::Light, 0, 0)); // клетка базы
    assert(base.unitCount() == 1);
    assert(field.size() == 1);
    assert(base.resources() == 200 - Base::unitCost());

    assert(base.createUnit(infantry, UnitKind::Light, 2, 0));
    assert(!base.createUnit(infantry, UnitKind::Light, 3, 0)); // лимит 2
    assert(field.size() == 2);
}

void testBaseDestroyedFreesLimitOnce() {
    InfantryFactory infantry;
    ArcherFactory archers;
    GameField field(4, 3, 12);
    TerrainMap map(kTestLayout, silent);
    Base base(field, map, 0, 0, 2, silent);

    base.createUnit(archers, UnitKind::Heavy, 1, 0);
    base.createUnit(infantry, UnitKind::Light, 2, 0);
    Unit* victim = field.getUnit(2, 0);
    int victimId = victim->id();

    victim->takeDamage(1000);
    assert(base.unitCount() == 1); // освободилось сразу, по событию
    assert(!base.hasUnit(victimId));

    // уборка с поля: второй раз лимит не освобождается
    assert(base.removeUnit(victimId));
    assert(base.unitCount() == 1);
    assert(field.size() == 1);
    assert(!base.removeUnit(victimId)); // на поле его больше нет

    assert(base.createUnit(infantry, UnitKind::Light, 2, 0));
    assert(base.unitCount() == 2);
}

// ===================== Strategy и нейтральные объекты =====================
void testAltarDependsOnCategory() {
    GameField field(4, 3, 12);
    TerrainMap map(kTestLayout, silent);
    Base base(field, map, 0, 0, 5, silent);
    Altar altar;

    Bowman archer(0, 0);
    Swordsman infantry(0, 0);
    Lightcavalry cavalry(0, 0);

    // один объект, один вызов — разные эффекты
    assert(altar.interact(archer, base));
    assert(archer.attackBonus() == 15 && archer.armorBonus() == 0);
    assert(altar.interact(infantry, base));
    assert(infantry.armorBonus() == 10 && infantry.attackBonus() == 0);
    assert(altar.interact(cavalry, base));
    assert(cavalry.attackBonus() == 10);

    // повторно — бонус не накапливается
    assert(altar.interact(archer, base));
    assert(archer.attackBonus() == 15);
}

void testOneShotObjects() {
    GameField field(4, 3, 12);
    TerrainMap map(kTestLayout, silent);
    Base base(field, map, 0, 0, 5, silent);
    TreasureChest chest;
    Trap trap;
    Swordsman unit(0, 0);

    int before = base.resources();
    assert(chest.interact(unit, base));
    assert(base.resources() == before + 100);
    assert(!chest.interact(unit, base));
    assert(base.resources() == before + 100);

    assert(trap.interact(unit, base));
    assert(unit.health() == 100 - 30); // в обход брони
    assert(!trap.interact(unit, base));
    assert(unit.health() == 70);
}

void testEnergySourceDoesNotRevive() {
    GameField field(4, 3, 12);
    TerrainMap map(kTestLayout, silent);
    Base base(field, map, 0, 0, 5, silent);
    EnergySource source;
    Swordsman unit(0, 0);

    unit.takeDamage(60);
    assert(source.interact(unit, base));
    assert(unit.health() == 80);

    unit.takeDamage(1000);
    assert(!source.interact(unit, base));
    assert(unit.health() == 0);
}

// ===================== GameMediator =====================
// раскладка kTestLayout: (1,1) — лес, (2,1) — болото, остальное — равнина; база в (0,0)
void testMoveRefusalKeepsPosition() {
    InfantryFactory infantry;
    CavalryFactory cavalry;
    GameMediator world(kTestLayout, 0, 0, 5, silent);
    world.spawnUnit(infantry, UnitKind::Heavy, 0, 1); // Tank, скорость 1
    world.spawnUnit(cavalry, UnitKind::Light, 3, 0);  // Lightcavalry, скорость 4

    // Tank в лес — отказ, координаты прежние
    assert(!world.moveUnit(0, 1, 1, 1));
    assert(world.unitAt(0, 1) != nullptr);
    assert(world.unitAt(0, 1)->x() == 0 && world.unitAt(0, 1)->y() == 1);

    // Tank слишком далеко: расстояние 2 > скорость 1
    assert(!world.moveUnit(0, 1, 2, 1));
    assert(world.unitAt(0, 1) != nullptr);

    // на клетку базы нельзя
    assert(!world.moveUnit(3, 0, 0, 0));
    assert(world.unitAt(3, 0) != nullptr);

    // в болото можно: расстояние 2 <= 4
    assert(world.moveUnit(3, 0, 2, 1));
    assert(world.unitAt(3, 0) == nullptr);
    assert(world.unitAt(2, 1)->x() == 2 && world.unitAt(2, 1)->y() == 1);
}

void testMoveSpeedFromSwamp() {
    CavalryFactory cavalry;
    GameMediator world(kTestLayout, 0, 0, 5, silent);
    world.spawnUnit(cavalry, UnitKind::Light, 2, 1); // Lightcavalry в болоте

    // из болота скорость 4 * 0.5 = 2; до (0,2) расстояние 3 — отказ, позиция прежняя
    assert(!world.moveUnit(2, 1, 0, 2));
    assert(world.unitAt(2, 1) != nullptr);
    assert(world.unitAt(2, 1)->x() == 2 && world.unitAt(2, 1)->y() == 1);

    // расстояние 2 — можно
    assert(world.moveUnit(2, 1, 3, 2));
    assert(world.unitAt(3, 2) != nullptr);
}

void testAttackKillsAndCleansUp() {
    InfantryFactory infantry;
    ArcherFactory archers;
    GameMediator world(kTestLayout, 0, 0, 5, silent);
    world.spawnUnit(archers, UnitKind::Heavy, 1, 0);  // Crossbowman, атака 50
    world.spawnUnit(infantry, UnitKind::Light, 2, 0); // Swordsman, hp 100

    world.attack(1, 0, 2, 0);
    world.attack(1, 0, 2, 0);
    world.attack(1, 0, 2, 0);
    // погибший убран с поля, база освободила место один раз
    assert(world.unitAt(2, 0) == nullptr);
    assert(world.base().unitCount() == 1);
    assert(world.field().size() == 1);
}

// ===================== ЛР3: здания, ресурсы, исследования =====================
// своя раскладка: побольше, чтобы было где строить; (1,1) — лес, (2,1) — болото, база в (0,0)
const std::vector<std::string> kLab3Layout = {
    "......",
    ".^~...",
    "......",
    "......",
};
constexpr int kMissingId = 100000; // заведомо несуществующий ID

void testBuildingStock() {
    Building barracks(1, BuildingType::Barracks, 2, 2);
    assert(barracks.canProduce(UnitCategory::Infantry));
    assert(!barracks.canProduce(UnitCategory::Archer));
    assert(!barracks.canResearch());

    // весь склад забрать можно, больше — ошибка кода
    barracks.deposit(50);
    barracks.withdraw(50);
    assert(barracks.stock() == 0);
    bool thrown = false;
    try {
        barracks.withdraw(1);
    } catch (const std::logic_error&) {
        thrown = true;
    }
    assert(thrown);

    // поиск типа по слову из команды
    assert(buildingTypeFromId("forge") == BuildingType::Forge);
    assert(!buildingTypeFromId("castle"));
    assert(technologyFromId("attack_upgrade") == Technology::AttackUpgrade);
    assert(!technologyFromId("magic"));
}

void testBuildRefusalsChangeNothing() {
    GameMediator world(kLab3Layout, 0, 0, 5, silent);
    const Base& base = world.base();
    assert(world.createUnit(UnitType::Swordsman, {1, 0}).ok());
    int before = base.resources();

    // клетка базы, клетка с юнитом, вне карты — отказ без списания
    assert(!world.buildBuilding(BuildingType::Barracks, {0, 0}).ok());
    assert(!world.buildBuilding(BuildingType::Barracks, {1, 0}).ok());
    assert(!world.buildBuilding(BuildingType::Barracks, {9, 9}).ok());
    assert(base.resources() == before);
    assert(base.buildings().empty());

    assert(world.buildBuilding(BuildingType::Barracks, {3, 0}).ok());
    assert(base.resources() == before - buildingInfo(BuildingType::Barracks).cost);
    assert(base.findBuilding(1) != nullptr);

    // на здание нельзя ни построить, ни создать юнита, ни сходить
    assert(!world.buildBuilding(BuildingType::Forge, {3, 0}).ok());
    assert(!world.createUnit(UnitType::Swordsman, {3, 0}).ok());
    assert(!world.moveUnit(1, 0, 3, 0));
    assert(world.unitAt(1, 0) != nullptr);
    assert(base.buildings().size() == 1);
}

void testBuildNotEnoughResources() {
    GameMediator world(kLab3Layout, 0, 0, 5, silent);
    const Base& base = world.base();
    int cost = buildingInfo(BuildingType::Stable).cost;
    int built = 0;
    // строим, пока хватает; следующая попытка — отказ без списания
    while (base.resources() >= cost) {
        assert(world.buildBuilding(BuildingType::Stable, {built + 1, 3}).ok());
        ++built;
    }
    int left = base.resources();
    assert(!world.buildBuilding(BuildingType::Stable, {5, 0}).ok());
    assert(base.resources() == left);
    assert(static_cast<int>(base.buildings().size()) == built);
}

void testDistributeKeepsTotal() {
    GameMediator world(kLab3Layout, 0, 0, 5, silent);
    const Base& base = world.base();
    assert(world.buildBuilding(BuildingType::Barracks, {3, 0}).ok());
    int total = base.totalResources();
    int free = base.resources();

    assert(world.distributeResources(1, 50).ok());
    assert(base.findBuilding(1)->stock() == 50);
    assert(base.resources() == free - 50);
    assert(base.totalResources() == total); // переложили, а не создали

    // больше, чем есть; нет здания — ничего не меняется
    assert(!world.distributeResources(1, 100000).ok());
    assert(!world.distributeResources(7, 10).ok());
    assert(base.findBuilding(1)->stock() == 50);
    assert(base.totalResources() == total);
}

void testResearchOnceForAllUnits() {
    GameMediator world(kLab3Layout, 0, 0, 5, silent);
    const Base& base = world.base();
    const TechnologyInfo& tech = technologyInfo(Technology::AttackUpgrade);
    assert(world.createUnit(UnitType::Swordsman, {1, 0}).ok());
    int attack = world.unitAt(1, 0)->attackPower();

    // нет кузницы; кузница есть, но склад пуст
    assert(!world.research(Technology::AttackUpgrade).ok());
    assert(world.buildBuilding(BuildingType::Forge, {3, 0}).ok());
    assert(!world.research(Technology::AttackUpgrade).ok());
    assert(!base.isResearched(Technology::AttackUpgrade));

    assert(world.distributeResources(1, tech.cost).ok());
    assert(world.research(Technology::AttackUpgrade).ok());
    assert(base.isResearched(Technology::AttackUpgrade));
    assert(base.findBuilding(1)->stock() == 0);
    assert(world.unitAt(1, 0)->attackPower() == attack + tech.attackBonus); // живой юнит получил бонус

    // повтор — отказ, бонус не удваивается, ресурсы не списаны
    int free = base.resources();
    assert(!world.research(Technology::AttackUpgrade).ok());
    assert(world.unitAt(1, 0)->attackPower() == attack + tech.attackBonus);
    assert(base.resources() == free);

    // новый юнит получает бонус сразу
    assert(world.createUnit(UnitType::Swordsman, {0, 1}).ok());
    assert(world.unitAt(0, 1)->attackPower() == attack + tech.attackBonus);
}

void testProduceUsesBuildingStock() {
    GameMediator world(kLab3Layout, 0, 0, 5, silent);
    const Base& base = world.base();
    assert(world.buildBuilding(BuildingType::Barracks, {1, 0}).ok());

    // склад пуст; не та категория; клетка не рядом со зданием
    assert(!world.produceUnit(UnitType::Swordsman, 1, std::nullopt).ok());
    assert(world.distributeResources(1, Base::unitCost()).ok());
    assert(!world.produceUnit(UnitType::Bowman, 1, std::nullopt).ok());
    assert(!world.produceUnit(UnitType::Swordsman, 1, Cell{4, 3}).ok());
    assert(base.unitCount() == 0);

    int free = base.resources();
    assert(world.produceUnit(UnitType::Swordsman, 1, std::nullopt).ok());
    assert(world.unitAt(2, 0) != nullptr); // первая свободная соседняя клетка
    assert(base.unitCount() == 1);
    assert(base.findBuilding(1)->stock() == 0); // заплатил склад здания,
    assert(base.resources() == free);           // а не свободные ресурсы
}

void testProduceNoFreeCell() {
    GameMediator world(kLab3Layout, 0, 0, 5, silent);
    const Base& base = world.base();
    // у казармы в (1,0) соседи: база (0,0), юниты в (2,0) и (1,1), (1,-1) — за краем
    assert(world.buildBuilding(BuildingType::Barracks, {1, 0}).ok());
    assert(world.createUnit(UnitType::Swordsman, {2, 0}).ok());
    assert(world.createUnit(UnitType::Swordsman, {1, 1}).ok());
    assert(!world.produceUnit(UnitType::Swordsman, 1, std::nullopt).ok());
    assert(base.unitCount() == 2);
}

void testCollectOnceOnlyResources() {
    GameMediator world(kLab3Layout, 0, 0, 5, silent);
    const Base& base = world.base();
    std::unique_ptr<NeutralObject> chest = std::make_unique<TreasureChest>();
    std::unique_ptr<NeutralObject> trap = std::make_unique<Trap>();
    int chestId = chest->id();
    int trapId = trap->id();
    assert(world.placeObject(3, 0, std::move(chest)));
    assert(world.placeObject(2, 2, std::move(trap)));
    assert(world.createUnit(UnitType::Swordsman, {1, 0}).ok());
    int unitId = world.unitAt(1, 0)->id();

    assert(!world.collectResource(unitId, chestId).ok()); // далеко: расстояние 2
    assert(world.moveUnitById(unitId, {2, 0}).ok());
    int before = base.resources();
    assert(world.collectResource(unitId, chestId).ok());
    assert(base.resources() == before + 100);

    // повтор события: сундук пуст, ресурсы не начислены второй раз
    assert(!world.collectResource(unitId, chestId).ok());
    assert(base.resources() == before + 100);

    // ловушка не источник ресурсов и не срабатывает; объекта нет
    assert(!world.collectResource(unitId, trapId).ok());
    assert(world.unitAt(2, 0)->health() == 100);
    assert(!world.collectResource(unitId, kMissingId).ok());
}

void testHealNotAboveMax() {
    GameMediator world(kLab3Layout, 0, 0, 5, silent);
    assert(world.createUnit(UnitType::Crossbowman, {1, 0}).ok());
    assert(world.createUnit(UnitType::Swordsman, {2, 0}).ok());
    int healer = world.unitAt(1, 0)->id();
    int target = world.unitAt(2, 0)->id();
    assert(world.attackById(healer, target).ok());
    assert(world.unitAt(2, 0)->health() == 55); // 50 - 5: одна формула урона

    assert(world.heal(healer, target).ok()); // 80
    assert(world.heal(healer, target).ok()); // 105 -> 100
    assert(world.unitAt(2, 0)->health() == 100);
    assert(!world.heal(healer, target).ok()); // здоров
    assert(!world.heal(healer, healer).ok()); // сам себя

    assert(world.createUnit(UnitType::Swordsman, {5, 3}).ok());
    assert(!world.heal(world.unitAt(5, 3)->id(), target).ok()); // не сосед
}

// ===================== ЛР3: Command, Chain of Responsibility, Facade =====================
bool isUnknown(const ActionResult& result) {
    return result.message().find("неизвестная команда") != std::string::npos;
}

void testChainUnknownVsBadArguments() {
    GameFacade game(kLab3Layout, 0, 0, 5);
    const Base& base = game.world().base();

    // никто не узнал первое слово
    ActionResult unknown = game.processInput("fly to the moon");
    assert(!unknown.ok() && isUnknown(unknown));

    // слово узнано, аргументы плохие: ошибка формата, а не «неизвестная команда»
    const std::vector<std::string> invalid = {
        "move unit abc to 1,1",      "create unit dragon at 1,1", "create unit swordsman at 1",
        "create unit swordsman at 1,1,1", "move unit 1 to",       "build barracks",
        "distribute 0 to 1",         "research magic",            "stats weather",
        "help me",                   "produce swordsman in 1 at",
    };
    for (const std::string& input : invalid) {
        ActionResult result = game.processInput(input);
        assert(!result.ok() && !isUnknown(result));
    }
    assert(!game.processInput("").ok());
    assert(!game.processInput("   ").ok());

    // ни одна ошибка не изменила мир
    assert(base.unitCount() == 0);
    assert(base.resources() == 200);
    assert(base.buildings().empty());
}

void testNumberParsing() {
    GameFacade game(kLab3Layout, 0, 0, 5);
    // «12abc» — не число целиком; std::stoi вернул бы 12
    assert(game.processInput("move unit 12abc to 1,1").message().find("ожидалось целое число") != std::string::npos);
    assert(game.processInput("move unit 99999999999 to 1,1").message().find("слишком большое") != std::string::npos);
}

void testFacadeEndToEnd() {
    GameFacade game(kLab3Layout, 0, 0, 5);
    // база: стройка, склад, производство (200 - 60 - 50 = 90 свободно)
    assert(game.processInput("build barracks at 3,3").ok());
    assert(game.processInput("distribute 50 to 1").ok());
    assert(game.processInput("produce swordsman in 1").ok());
    assert(game.world().field().getUnit(4, 3) != nullptr); // первая свободная клетка рядом с казармой
    // регистр не важен
    assert(game.processInput("Create Unit Crossbowman at 1,0").ok());
    assert(game.world().base().unitCount() == 2);

    std::string attacker = std::to_string(game.world().field().getUnit(1, 0)->id());
    std::string target = std::to_string(game.world().field().getUnit(4, 3)->id());
    assert(game.processInput("attack unit " + attacker + " target " + target).ok());
    assert(game.world().field().getUnit(4, 3)->health() == 55); // 50 - 5
    assert(game.processInput("move unit " + target + " to 5,3").ok());
    assert(game.world().field().getUnit(5, 3) != nullptr);
    assert(game.world().field().getUnit(4, 3) == nullptr);

    // запросы
    assert(game.processInput("stats").ok());
    assert(game.processInput("stats units").ok());
    assert(game.processInput("stats unit " + target).ok());
    assert(!game.processInput("stats unit " + std::to_string(kMissingId)).ok());
}

void testStatsChangesNothing() {
    GameFacade game(kLab3Layout, 0, 0, 5);
    const TechnologyInfo& tech = technologyInfo(Technology::AttackUpgrade);
    assert(game.processInput("create unit swordsman at 1,0").ok());
    assert(game.processInput("build forge at 3,0").ok());
    assert(game.processInput("distribute " + std::to_string(tech.cost) + " to 1").ok());
    assert(game.processInput("research attack_upgrade").ok());
    int attack = game.world().field().getUnit(1, 0)->attackPower();
    int resources = game.world().base().totalResources();
    for (int i = 0; i < 3; ++i) {
        assert(game.processInput("stats").ok());
        assert(game.processInput("stats research").ok());
    }
    assert(game.world().field().getUnit(1, 0)->attackPower() == attack);
    assert(game.world().base().totalResources() == resources);
}

void testHelpBuiltFromChain() {
    GameFacade game(kLab3Layout, 0, 0, 5);
    ActionResult help = game.processInput("help");
    assert(help.ok());
    // справку собирает цепочка: в ней есть каждый обработчик
    for (const char* keyword : {"create", "move", "attack", "collect", "heal", "build", "research", "distribute",
                                "produce", "stats", "help"}) {
        assert(help.message().find(keyword) != std::string::npos);
    }
}

// ===================== ЛР4: журнал =====================
// фиксированное время — чтобы сравнивать вывод форматтеров с точной строкой
const std::string kTime = "2025-05-08T14:23:01";

// приёмник для тестов прокси: запоминает записи и сообщает о своём удалении
class SpyLogger : public ILogger {
private:
    std::vector<std::string>& records_;
    bool* destroyed_;

public:
    SpyLogger(std::vector<std::string>& records, bool* destroyed) : records_(records), destroyed_(destroyed) {}
    ~SpyLogger() override {
        if (destroyed_) {
            *destroyed_ = true;
        }
    }
    void log(const LogEvent& event) override { records_.push_back(event.source() + ":" + event.message()); }
    void setFormatter(std::shared_ptr<const ILogFormatter>) override {}
};

// приёмник, у которого «сломался диск»: любая запись — исключение
class BrokenLogger : public ILogger {
public:
    void log(const LogEvent&) override { throw std::runtime_error("диск полон"); }
    void setFormatter(std::shared_ptr<const ILogFormatter>) override {}
};

std::vector<std::string> fileLines(const std::string& fileName) {
    std::vector<std::string> lines;
    std::ifstream file(fileName);
    std::string line;
    while (std::getline(file, line)) {
        lines.push_back(line);
    }
    return lines;
}

void testLogEvent() {
    LogEvent event(kTime, LogLevel::Alert, "COMBAT", "boom");
    assert(event.timestamp() == kTime && event.level() == LogLevel::Alert);
    assert(event.source() == "COMBAT" && event.message() == "boom");

    // текущее время: ровно ISO-шаблон ГГГГ-ММ-ДДTЧЧ:ММ:СС
    std::string now = LogEvent::getCurrentTimestamp();
    assert(now.size() == 19 && now[4] == '-' && now[7] == '-' && now[10] == 'T' && now[13] == ':' && now[16] == ':');

    bool thrown = false;
    try {
        LogEvent(LogLevel::Info, "", "без источника");
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    assert(thrown);
}

void testTextFormatter() {
    TextFormatter text;
    assert(text.format(LogEvent(kTime, LogLevel::Info, "USER", "move unit 1 to 5,5"))
           == "[2025-05-08 14:23:01] [INFO] [USER] move unit 1 to 5,5");
    // одна запись — одна строка
    assert(text.format(LogEvent(kTime, LogLevel::Warning, "BASE", "a\nb")) == "[2025-05-08 14:23:01] [WARNING] [BASE] a b");
}

void testJsonFormatter() {
    JsonFormatter json;
    assert(json.format(LogEvent(kTime, LogLevel::Info, "USER", "build barracks"))
           == "{\"timestamp\":\"2025-05-08T14:23:01\",\"level\":\"INFO\",\"source\":\"USER\",\"message\":\"build barracks\"}");
    // экранирование: кавычка, обратный слеш, перевод строки, табуляция, управляющий символ
    std::string escaped = json.format(LogEvent(kTime, LogLevel::Info, "UNIT:\"X\"", "a\\b\n\tc\x01"));
    assert(escaped.find("\"source\":\"UNIT:\\\"X\\\"\"") != std::string::npos);
    assert(escaped.find("\"message\":\"a\\\\b\\n\\tc\\u0001\"") != std::string::npos);
    // кириллица остаётся как есть (UTF-8)
    assert(json.format(LogEvent(kTime, LogLevel::Info, "BASE", "построено")).find("построено") != std::string::npos);
}

void testCsvFormatter() {
    CsvFormatter csv;
    assert(csv.format(LogEvent(kTime, LogLevel::Info, "USER", "move unit 1 to 5,5"))
           == "2025-05-08 14:23:01;INFO;USER;move unit 1 to 5,5");
    // ';' и переводы строк внутри полей не ломают запись: ровно 3 разделителя, одна строка
    std::string line = csv.format(LogEvent(kTime, LogLevel::Alert, "A;B", "x;y\nz"));
    assert(line == "2025-05-08 14:23:01;ALERT;A B;x y z");
    assert(std::count(line.begin(), line.end(), ';') == 3);
}

void testFactories() {
    LogEvent event(kTime, LogLevel::Info, "USER", "stats");
    assert(createFormatter("text")->format(event) == TextFormatter().format(event));
    assert(createFormatter("json")->format(event) == JsonFormatter().format(event));
    assert(createFormatter("csv")->format(event) == CsvFormatter().format(event));

    std::shared_ptr<const ILogFormatter> text = createFormatter("text");
    for (const char* bad : {"xml", ""}) {
        bool thrown = false;
        try {
            createFormatter(bad);
        } catch (const std::invalid_argument&) {
            thrown = true;
        }
        assert(thrown);
    }
    // file без имени, console с именем, неизвестный тип — неверные аргументы
    const std::vector<std::pair<std::string, std::string>> invalid = {{"file", ""}, {"console", "x.log"}, {"radio", ""}};
    for (const auto& [type, name] : invalid) {
        bool thrown = false;
        try {
            createLogger(type, name, text);
        } catch (const std::invalid_argument&) {
            thrown = true;
        }
        assert(thrown);
    }
}

void testConsoleLogger() {
    std::ostringstream out;
    ConsoleLogger console(createFormatter("csv"), out);
    console.log(LogEvent(kTime, LogLevel::Info, "USER", "stats"));
    console.setFormatter(createFormatter("text"));
    console.log(LogEvent(kTime, LogLevel::Info, "USER", "help"));
    assert(out.str() == "2025-05-08 14:23:01;INFO;USER;stats\n[2025-05-08 14:23:01] [INFO] [USER] help\n");
}

void testFileLoggerRaii() {
    // владелец открытого файла не копируется — передаётся как зависимость (unique_ptr / ссылка)
    static_assert(!std::is_copy_constructible_v<FileLogger>);
    static_assert(!std::is_copy_assignable_v<FileLogger>);
    static_assert(!std::is_copy_constructible_v<LoggingProxy>);

    const std::string name = "test_lab4_raii.log";
    std::remove(name.c_str());

    // успех: файл закрывается на выходе из блока, записи на диске
    {
        FileLogger file(name, createFormatter("text"));
        file.log(LogEvent(kTime, LogLevel::Info, "USER", "first"));
    }
    assert(fileLines(name).size() == 1);

    // исключение: стек раскручивается, деструктор всё равно закрывает файл; дозапись не стирает старое
    try {
        FileLogger file(name, createFormatter("text"));
        file.log(LogEvent(kTime, LogLevel::Info, "USER", "second"));
        throw std::runtime_error("ошибка посреди работы");
    } catch (const std::runtime_error&) {
    }
    std::vector<std::string> lines = fileLines(name);
    assert(lines.size() == 2 && lines[1] == "[2025-05-08 14:23:01] [INFO] [USER] second");
    std::remove(name.c_str());

    // файл не открылся — объекта нет, исключение
    bool thrown = false;
    try {
        FileLogger broken("no_such_dir/x/y.log", createFormatter("text"));
    } catch (const std::runtime_error&) {
        thrown = true;
    }
    assert(thrown);
}

void testProxySwitchesLoggers() {
    std::vector<std::string> first;
    std::vector<std::string> second;
    bool firstDestroyed = false;

    LoggingProxy proxy(std::make_unique<SpyLogger>(first, &firstDestroyed), createFormatter("text"));
    proxy.log(LogEvent(LogLevel::Info, "USER", "a"));

    // замена получателя: старый удалён (у FileLogger здесь закрылся бы файл), записи идут новому
    proxy.setLogger(std::make_unique<SpyLogger>(second, nullptr));
    assert(firstDestroyed);
    proxy.log(LogEvent(LogLevel::Info, "USER", "b"));
    // каждая запись — ровно у одного получателя и ровно один раз
    assert(first == std::vector<std::string>{"USER:a"});
    assert(second == std::vector<std::string>{"USER:b"});

    // null: запись принята и выброшена
    proxy.setLogger(std::make_unique<NullLogger>());
    proxy.log(LogEvent(LogLevel::Info, "USER", "c"));
    assert(second.size() == 1);

    // ошибка при смене — прежнее состояние сохраняется
    proxy.setLogger(std::make_unique<SpyLogger>(second, nullptr));
    bool thrown = false;
    try {
        proxy.setLoggerFromString("file", "no_such_dir/x/y.log");
    } catch (const std::runtime_error&) {
        thrown = true;
    }
    assert(thrown);
    proxy.log(LogEvent(LogLevel::Info, "USER", "d"));
    assert(second.back() == "USER:d");
}

void testProxyFormatAndFile() {
    const std::string name = "test_lab4_proxy.json";
    std::remove(name.c_str());
    {
        LoggingProxy proxy(std::make_unique<NullLogger>(), createFormatter("text"));
        proxy.setLoggerFromString("file", name);
        proxy.setFormatterFromString("json"); // формат меняется у уже открытого файла
        proxy.log(LogEvent(kTime, LogLevel::Info, "USER", "build barracks"));
        proxy.setFormatterFromString("csv");
        proxy.log(LogEvent(kTime, LogLevel::Info, "BASE", "ok"));
        proxy.setLoggerFromString("null"); // FileLogger удалён — файл закрыт
        proxy.log(LogEvent(kTime, LogLevel::Info, "USER", "не в файл"));
    }
    std::vector<std::string> lines = fileLines(name);
    assert(lines.size() == 2);
    assert(lines[0] == "{\"timestamp\":\"2025-05-08T14:23:01\",\"level\":\"INFO\",\"source\":\"USER\",\"message\":\"build barracks\"}");
    assert(lines[1] == "2025-05-08 14:23:01;INFO;BASE;ok");
    std::remove(name.c_str());
}

void testProxyWriteError() {
    // запись упала — прокси не роняет игру: переключается на консоль, сообщает ERROR и не теряет запись
    LoggingProxy proxy(std::make_unique<BrokenLogger>(), createFormatter("text"));
    std::vector<std::string> lines;
    {
        OutputCapture capture;
        proxy.log(LogEvent(kTime, LogLevel::Info, "USER", "stats"));
        proxy.log(LogEvent(kTime, LogLevel::Info, "USER", "help"));
        lines = capture.lines();
    }
    assert(lines.size() == 3);
    assert(lines[0].find("[ERROR] [LOGGER] диск полон") != std::string::npos);
    assert(lines[1] == "[2025-05-08 14:23:01] [INFO] [USER] stats");
    assert(lines[2] == "[2025-05-08 14:23:01] [INFO] [USER] help");
}

void testOutputOperators() {
    Swordsman unit(0, 0);
    assert(toString(unit) == "Swordsman (ID=" + std::to_string(unit.id()) + ")");

    GameField field(4, 3, 12);
    TerrainMap map(kTestLayout, silent);
    Base base(field, map, 0, 0, 5, silent);
    assert(toString(base) == "Base (0, 0) hp 500/500, юнитов 0/5, ресурсов 200");

    TreasureChest chest;
    std::string id = std::to_string(chest.id());
    assert(toString(chest) == "Сундук (ID=" + id + ")");
    Swordsman opener(0, 0);
    chest.interact(opener, base);
    assert(toString(chest) == "Сундук (ID=" + id + ", использован)");
}

void testCopyVsReference() {
    // присваивание объекта C++ копирует его целиком, ссылка — это второе имя того же объекта
    GameField original(4, 3, 12);
    original.addUnit(std::make_unique<Swordsman>(1, 1));

    GameField copy(original);  // глубокая копия: у копии свои юниты (clone)
    GameField& alias = original; // ссылка: тот же объект

    copy.getUnit(1, 1)->takeDamage(30); // меняем вложенный объект копии
    assert(original.getUnit(1, 1)->health() == 100);
    assert(copy.getUnit(1, 1)->health() == 70);

    alias.getUnit(1, 1)->takeDamage(10); // меняем через ссылку — меняется оригинал
    assert(original.getUnit(1, 1)->health() == 90);
    assert(copy.getUnit(1, 1)->health() == 70);

    // LogEvent — значение: копия независима и не ссылается на источник
    LogEvent first(kTime, LogLevel::Info, "USER", "a");
    LogEvent second = first;
    first = LogEvent(kTime, LogLevel::Alert, "COMBAT", "b");
    assert(second.source() == "USER" && second.message() == "a");
}

// мир игры пишет каждое событие в нужную категорию и ровно один раз
void testGameJournal() {
    const std::string name = "test_lab4_game.csv";
    std::remove(name.c_str());
    {
        GameFacade game(kLab3Layout, 0, 0, 5);
        assert(game.processInput("set_logger file " + name).ok());
        assert(game.processInput("set_format csv").ok());
        game.placeObject(5, 0, std::make_unique<TreasureChest>());

        assert(game.processInput("create unit swordsman at 3,2").ok());      // USER, BASE
        assert(game.processInput("create unit crossbowman at 2,2").ok());    // USER, BASE
        std::string sword = std::to_string(game.world().field().getUnit(3, 2)->id());
        std::string bow = std::to_string(game.world().field().getUnit(2, 2)->id());
        assert(game.processInput("move unit " + sword + " to 3,3").ok());    // USER, UNIT
        for (int i = 0; i < 3; ++i) {                                         // 3x USER, UNIT, COMBAT
            assert(game.processInput("attack unit " + bow + " target " + sword).ok());
        }                                                                     // + COMBAT ALERT, BASE
        assert(game.processInput("create unit swordsman at 4,0").ok());      // USER, BASE
        std::string worker = std::to_string(game.world().field().getUnit(4, 0)->id());
        assert(game.processInput("collect unit " + worker + " from "
                                 + std::to_string(game.world().map().getNeutralObjectAt(5, 0)->id())).ok()); // USER, UNIT
        assert(game.processInput("move unit " + worker + " to 5,0").ok()); // USER, UNIT, ENV (сундук уже пуст)
        assert(!game.processInput("fly").ok());                             // USER WARNING
        assert(game.processInput("set_logger null").ok());                  // не журналируется
        assert(game.processInput("stats").ok());                            // в null — никуда
    }
    std::vector<std::string> lines = fileLines(name);
    auto count = [&lines](const std::string& text) {
        return std::count_if(lines.begin(), lines.end(),
                             [&text](const std::string& line) { return line.find(text) != std::string::npos; });
    };
    assert(count(";INFO;USER;") == 9);
    assert(count(";WARNING;USER;fly") == 1);
    assert(count(";BASE;создан ") == 3);
    assert(count(";UNIT:Swordsman;") == 3);           // ход, сбор, ход
    assert(count(";UNIT:Crossbowman;") == 3);         // три атаки
    assert(count(";INFO;COMBAT;") == 3);              // три урона
    assert(count(";ALERT;COMBAT;") == 1);             // гибель — ровно одна запись
    assert(count(";BASE;место освободилось") == 1);
    assert(count(";ENV;") >= 1);
    assert(count("set_logger") == 0 && count("set_format") == 0 && count("stats") == 0);
    std::remove(name.c_str());
}

// ===================== ЛР5: сохранение и загрузка =====================
// файлы тестов ЛР5 — test_lab5_*; каждый тест удаляет свои файлы сам

std::string fileBytes(const std::string& fileName) {
    std::ifstream file(fileName, std::ios::binary);
    std::ostringstream bytes;
    bytes << file.rdbuf();
    return bytes.str();
}

void writeBytes(const std::string& fileName, const std::string& bytes) {
    std::ofstream file(fileName, std::ios::binary | std::ios::trunc);
    file << bytes;
}

// файл сохранения из произвольного тела — с правильным заголовком и CRC
std::string saveFileFor(const std::string& body) {
    return "GAME_SAVE_V1\nversion 1\ncrc32 " + SaveFormat::checksumToHex(crc32(body)) + "\n" + body;
}

// юнит по ID в мире только для чтения (GameField::findById — не const)
const Unit* findUnit(const GameFacade& game, int id) {
    for (const Unit& unit : game.world().field()) {
        if (unit.id() == id) {
            return &unit;
        }
    }
    return nullptr;
}

// мир со всеми пятью категориями: юниты (один ранен и стоит на алтаре), кузница со складом,
// лес и болото, объекты всех четырёх видов, изученная технология, несколько ходов
// возвращает {ID мечника, ID арбалетчика}
std::pair<int, int> prepareLab5World(GameFacade& game) {
    game.setLogger("null", "");
    assert(game.placeObject(5, 0, std::make_unique<TreasureChest>()));
    assert(game.placeObject(5, 3, std::make_unique<Trap>()));
    assert(game.placeObject(4, 2, std::make_unique<Altar>()));
    assert(game.placeObject(3, 3, std::make_unique<EnergySource>()));
    assert(game.processInput("create unit swordsman at 3,2").ok());
    assert(game.processInput("create unit crossbowman at 2,2").ok());
    int swordsman = game.world().field().getUnit(3, 2)->id();
    int crossbowman = game.world().field().getUnit(2, 2)->id();
    assert(game.processInput("build forge at 4,0").ok());
    int forge = game.world().base().buildings().front().id();
    assert(game.processInput("distribute 50 to " + std::to_string(forge)).ok());
    assert(game.processInput("research armor_upgrade").ok());
    assert(game.processInput("move unit " + std::to_string(swordsman) + " to 4,2").ok()); // на алтарь
    assert(game.processInput("attack unit " + std::to_string(crossbowman) + " target "
                             + std::to_string(swordsman)).ok());
    return {swordsman, crossbowman};
}

void testCrc32Reference() {
    assert(crc32("123456789") == 0xCBF43926u); // эталонный вектор CRC-32/IEEE
    assert(crc32("") == 0u);
    assert(SaveFormat::checksumToHex(0x0a1b2c3du) == "0a1b2c3d");
    assert(SaveFormat::checksumFromHex("0a1b2c3d") == 0x0a1b2c3du);
    assert(!SaveFormat::checksumFromHex("0A1B2C3D")); // только нижний регистр
    assert(!SaveFormat::checksumFromHex("0a1b2c3"));  // ровно 8 цифр
}

void testJsonWriteParse() {
    JsonValue root = JsonValue::object();
    root.add("name", "Мечник \"№1\"\n");
    root.add("hp", 100);
    root.add("used", false);
    root.add("empty", nullptr);
    JsonValue list = JsonValue::array();
    list.push(1).push(JsonValue::object()); // add / push возвращают сам контейнер — цепочка вызовов
    root.add("list", list);
    std::string text = JsonWriter::write(root);
    assert(JsonParser::parse(text) == root); // круг без потерь, порядок ключей сохранён
    assert(JsonWriter::write(JsonParser::parse(text)) == text); // и текст тот же

    // недоверенный текст: каждое нарушение — JsonParseError с позицией
    for (const char* bad : {"{\"a\":1,\"a\":2}", "[1,]", "01", "1.5", "1e3", "99999999999999999999", "1 2", "",
                            "\"\\x\"", "{\"a\" 1}", "tru"}) {
        bool thrown = false;
        try {
            JsonParser::parse(bad);
        } catch (const JsonParseError& error) {
            thrown = error.line() >= 1 && error.column() >= 1;
        }
        assert(thrown);
    }
    std::string deep(JsonParser::kMaxDepth + 1, '[');
    bool thrown = false;
    try {
        JsonParser::parse(deep);
    } catch (const JsonParseError&) {
        thrown = true;
    }
    assert(thrown);
}

// снимок — значение: копия и присваивание независимы, мир после снимка снимок не меняет
void testMementoIsIndependentValue() {
    GameFacade game(kLab3Layout, 0, 0, 5);
    prepareLab5World(game);
    GameMemento first = game.createMemento();
    GameMemento copy = first; // копия — отдельные данные
    std::uint32_t checksum = first.checksum();

    const std::string firstText = MementoSerializer::toText(first);
    const int crossbowman = game.world().field().getUnit(2, 2)->id();
    assert(game.processInput("move unit " + std::to_string(crossbowman) + " to 2,3").ok()); // мир меняется
    GameMemento second = game.createMemento();
    assert(second.checksum() != checksum);
    assert(first.checksum() == checksum && MementoSerializer::toText(first) == firstText); // снимок не изменился

    copy = second; // присваивание заменяет данные копии, first не трогает
    assert(copy.checksum() == second.checksum() && MementoSerializer::toText(first) == firstText);
    assert(copy.unitsData().back().y == 3 && first.unitsData().back().y == 2);
}

// круг: мир -> файл -> другой мир; все категории, ID и счётчики совпадают
void testSaveLoadRoundTrip() {
    const std::string name = "test_lab5_round.sav";
    GameFacade game(kLab3Layout, 0, 0, 5);
    auto [swordsman, crossbowman] = prepareLab5World(game);
    assert(game.processInput("save " + name).ok());
    const GameMemento saved = game.createMemento();

    GameFacade other(kLab3Layout, 0, 0, 5);
    other.setLogger("null", "");
    assert(other.processInput("load " + name).ok());
    const GameMemento loaded = other.createMemento();
    assert(loaded.checksum() == saved.checksum());
    assert(MementoSerializer::toText(loaded) == MementoSerializer::toText(saved));

    // выборочно — что именно вернулось
    const Unit* sword = findUnit(other, swordsman);
    const Unit* cross = findUnit(other, crossbowman);
    const Unit* original = findUnit(game, swordsman);
    assert(sword && sword->x() == 4 && sword->y() == 2); // стоит на алтаре — так можно
    assert(sword->health() == original->health() && sword->health() < sword->maxHealth()); // ранен, как был
    assert(sword->armorBonus() == original->armorBonus() && sword->attackBonus() == original->attackBonus());
    assert(cross && cross->upgradeArmor() == 5); // бонус исследования выдан заново
    assert(other.world().base().isResearched(Technology::ArmorUpgrade));
    assert(other.world().base().buildings().size() == 1 && other.world().base().buildings().front().stock() == 10);
    assert(other.world().map().terrainAt(1, 1).symbol() == '^' && other.world().map().terrainAt(2, 1).symbol() == '~');
    assert(other.world().turn() == game.world().turn());

    // повторное сохранение загруженного — тот же файл байт в байт
    const std::string again = "test_lab5_again.sav";
    GameSaver::save(other, again);
    assert(fileBytes(again) == fileBytes(name));

    // новые юниты не получат уже занятых ID: счётчик не ниже сохранённого
    assert(Unit::nextId() >= saved.gameProgressData().nextUnitId);
    std::remove(name.c_str());
    std::remove(again.c_str());
}

// любая порча файла -> отказ с причиной; мир не меняется
void testCorruptedFilesRejected() {
    const std::string good = "test_lab5_good.sav";
    const std::string bad = "test_lab5_bad.sav";
    GameFacade game(kLab3Layout, 0, 0, 5);
    prepareLab5World(game);
    assert(game.saveGame(good).ok());
    assert(FileValidator::validate(good));
    const std::string bytes = fileBytes(good);
    const std::size_t body = bytes.find('{');

    std::string flipped = bytes;
    flipped[body + 20] = static_cast<char>(flipped[body + 20] ^ 0x01);
    std::string crlf;
    for (char c : bytes) {
        crlf += (c == '\n') ? std::string("\r\n") : std::string(1, c);
    }
    std::string badData = MementoSerializer::toText(game.createMemento());
    badData.replace(badData.find("\"maxUnits\": 5"), 13, "\"maxUnits\": 0"); // CRC верный, данные — нет

    const std::vector<std::pair<std::string, std::string>> cases = {
        {flipped, "контрольная сумма не совпадает"},
        {"GAME_SAVE_V2" + bytes.substr(12), "это не файл сохранения"},
        {std::string(bytes).replace(bytes.find("version 1"), 9, "version 7"), "версия формата 7 не поддерживается"},
        {std::string(bytes).replace(bytes.find("crc32 ") + 6, 1, "X"), "8 шестнадцатеричными цифрами"},
        {bytes.substr(0, body), "нет данных после заголовка"},
        {bytes.substr(0, 20), "файл оборвался"},
        {crlf, "CRLF"},
        {"", "файл оборвался"},
        {saveFileFor("{\"units\": [}\n"), "JSON, строка 1"},
        {saveFileFor(badData), "base.maxUnits"},
    };
    const std::string before = MementoSerializer::toText(game.createMemento());
    for (const auto& [content, reason] : cases) {
        writeBytes(bad, content);
        ActionResult result = game.loadGame(bad);
        assert(!result.ok());
        assert(result.message().find(reason) != std::string::npos);
        assert(result.message().find("мир не изменён") != std::string::npos);
        assert(MementoSerializer::toText(game.createMemento()) == before);
    }
    assert(!game.loadGame("test_lab5_missing.sav").ok());
    assert(!FileValidator::validate("test_lab5_missing.sav"));
    std::remove(good.c_str());
    std::remove(bad.c_str());
}

// снимок противоречит правилам мира -> restore отказывает, мир прежний (строгая гарантия)
void testRestoreIsAtomic() {
    GameFacade game(kLab3Layout, 0, 0, 5);
    prepareLab5World(game);
    const GameMemento good = game.createMemento();
    const std::string before = MementoSerializer::toText(good);

    std::vector<UnitData> onBase = good.unitsData();
    onBase.back().x = 0; // последний юнит — на клетку базы: упадёт уже после того, как первые поставлены
    onBase.back().y = 0;
    std::vector<UnitData> heavyInForest = good.unitsData();
    heavyInForest[0].type = UnitType::Tank;
    heavyInForest[0].x = 1;
    heavyInForest[0].y = 1;
    std::vector<NeutralObjectData> onForge = good.neutralObjectsData();
    onForge[0].x = 4;
    onForge[0].y = 0;

    const std::vector<GameMemento> broken = {
        GameMemento(onBase, good.baseData(), good.mapData(), good.neutralObjectsData(), good.gameProgressData()),
        GameMemento(heavyInForest, good.baseData(), good.mapData(), good.neutralObjectsData(), good.gameProgressData()),
        GameMemento(good.unitsData(), good.baseData(), good.mapData(), onForge, good.gameProgressData()),
    };
    for (const GameMemento& memento : broken) {
        bool thrown = false;
        try {
            game.restore(memento);
        } catch (const SaveError&) {
            thrown = true;
        }
        assert(thrown);
        assert(MementoSerializer::toText(game.createMemento()) == before);
    }
    // а исправный снимок восстанавливается
    game.restore(good);
    assert(MementoSerializer::toText(game.createMemento()) == before);
}

// после загрузки каждый юнит подписан на журнал и базу ровно один раз
void testSubscriptionsOnceAfterLoad() {
    const std::string save = "test_lab5_mid.sav";
    const std::string log = "test_lab5_log.csv";
    std::remove(log.c_str());
    int attacks = 0;
    {
        GameFacade game(kLab3Layout, 0, 0, 5);
        auto [swordsman, crossbowman] = prepareLab5World(game);
        const std::string attack = "attack unit " + std::to_string(crossbowman) + " target " + std::to_string(swordsman);
        const int savedHealth = findUnit(game, swordsman)->health();
        assert(game.saveGame(save).ok());
        assert(game.processInput(attack).ok());
        assert(findUnit(game, swordsman)->health() < savedHealth);
        assert(game.loadGame(save).ok()); // hp как при сохранении
        assert(game.loadGame(save).ok()); // и ещё раз: подписки не должны копиться
        assert(findUnit(game, swordsman)->health() == savedHealth);

        assert(game.processInput("set_logger file " + log).ok());
        assert(game.processInput("set_format csv").ok());
        const int units = game.world().base().unitCount();
        while (findUnit(game, swordsman) && attacks < 10) { // бьём до гибели
            assert(game.processInput(attack).ok());
            ++attacks;
        }
        assert(!findUnit(game, swordsman) && attacks >= 1);
        assert(game.world().base().unitCount() == units - 1); // лимит освобождён ровно один раз
        assert(game.processInput("set_logger null").ok());
    }
    std::vector<std::string> lines = fileLines(log);
    auto count = [&lines](const std::string& text) {
        return static_cast<int>(std::count_if(lines.begin(), lines.end(), [&text](const std::string& line) {
            return line.find(text) != std::string::npos;
        }));
    };
    // каждая атака и каждый урон записаны ровно один раз, гибель — одна запись ALERT
    assert(count(";UNIT:Crossbowman;") == attacks);
    assert(count(";INFO;COMBAT;") == attacks);
    assert(count(";ALERT;COMBAT;") == 1);
    assert(count(";BASE;место освободилось") == 1);
    std::remove(save.c_str());
    std::remove(log.c_str());
}

// RAII-запись: без commit старый файл цел, .tmp удалён; commit заменяет целиком
void testAtomicFileWriter() {
    const std::string name = "test_lab5_atomic.txt";
    writeBytes(name, "old");
    {
        AtomicFileWriter writer(name);
        writer.write("new content");
        // commit не вызван — как будто посреди записи случилось исключение
    }
    assert(fileBytes(name) == "old");
    assert(!std::ifstream(name + ".tmp"));
    {
        AtomicFileWriter writer(name);
        writer.write("new ");
        writer.write("content");
        writer.commit();
    }
    assert(fileBytes(name) == "new content");
    assert(!std::ifstream(name + ".tmp"));

    // запись провалилась (нет каталога) — исключение SaveError, следов нет
    bool thrown = false;
    try {
        AtomicFileWriter writer("test_lab5_no_such_dir/file.sav");
    } catch (const SaveError&) {
        thrown = true;
    }
    assert(thrown);
    std::remove(name.c_str());
}

// save / load — звенья цепочки обязанностей ЛР4
void testSaveLoadCommands() {
    const std::string name = "test_lab5_cmd.sav";
    GameFacade game(kLab3Layout, 0, 0, 5);
    game.setLogger("null", "");
    assert(!game.processInput("save").ok());              // нет имени файла
    assert(!game.processInput("load a b").ok());          // лишнее слово
    assert(game.processInput("create unit swordsman at 3,2").ok());
    int turn = game.world().turn();
    assert(game.processInput("save " + name).ok());
    assert(game.processInput("stats").ok());
    assert(game.world().turn() == turn); // save и stats — не ходы
    const int first = game.world().field().getUnit(3, 2)->id();
    assert(game.processInput("create unit swordsman at 3,3").ok()); // мир ушёл вперёд после save
    assert(game.processInput("load " + name).ok());
    assert(game.world().turn() == turn && game.world().base().unitCount() == 1);
    assert(game.world().field().getUnit(3, 2)->id() == first); // ID прежний
    assert(game.processInput("create unit bowman at 3,3").ok());
    assert(game.world().field().getUnit(3, 3)->id() > first); // новый юнит — новый ID
    std::string help = game.help().message();
    assert(help.find("save <файл>") != std::string::npos && help.find("load <файл>") != std::string::npos);
    std::remove(name.c_str());
}

// ===================== main =====================
int main() {
    testHealthCreate();
    testHealthDecreaseIncrease();
    testHealthDeadIsNotHealed();
    std::cout << "Health: OK\n";

    testUnitAttack();
    testUnitAttackSelfAndDead();
    testUnitIdAndClone();
    testUnitBonusNotAccumulated();
    testUnitHeal();
    std::cout << "Unit: OK\n";

    testUnitEventsDestroyedOnce();
    testUnsubscribe();
    testCloneHasNoSubscribers();
    std::cout << "Observer: OK\n";

    testFieldConstIteration();
    testFieldFindById();
    std::cout << "GameField: OK\n";

    testTerrainRules();
    testProxyDelegatesAndChecks();
    testProxyRejectsBrokenTerrain();
    testTerrainMap();
    std::cout << "Terrain / Proxy / TerrainMap: OK\n";

    testBaseCreateAndRefuse();
    testBaseDestroyedFreesLimitOnce();
    std::cout << "Base: OK\n";

    testAltarDependsOnCategory();
    testOneShotObjects();
    testEnergySourceDoesNotRevive();
    std::cout << "Strategy / нейтральные объекты: OK\n";

    testMoveRefusalKeepsPosition();
    testMoveSpeedFromSwamp();
    testAttackKillsAndCleansUp();
    std::cout << "GameMediator: OK\n";

    testBuildingStock();
    testBuildRefusalsChangeNothing();
    testBuildNotEnoughResources();
    testDistributeKeepsTotal();
    testResearchOnceForAllUnits();
    testProduceUsesBuildingStock();
    testProduceNoFreeCell();
    std::cout << "ЛР3 Base: здания, ресурсы, исследования: OK\n";

    testCollectOnceOnlyResources();
    testHealNotAboveMax();
    std::cout << "ЛР3 GameMediator: сбор и лечение: OK\n";

    testChainUnknownVsBadArguments();
    testNumberParsing();
    testFacadeEndToEnd();
    testStatsChangesNothing();
    testHelpBuiltFromChain();
    std::cout << "ЛР3 Command / Chain of Responsibility / Facade: OK\n";

    testLogEvent();
    testTextFormatter();
    testJsonFormatter();
    testCsvFormatter();
    testFactories();
    std::cout << "ЛР4 LogEvent / Adapter (text, json, csv) / фабрики: OK\n";

    testConsoleLogger();
    testFileLoggerRaii();
    std::cout << "ЛР4 ConsoleLogger / FileLogger (RAII): OK\n";

    testProxySwitchesLoggers();
    testProxyFormatAndFile();
    testProxyWriteError();
    std::cout << "ЛР4 LoggingProxy: OK\n";

    testOutputOperators();
    testCopyVsReference();
    testGameJournal();
    std::cout << "ЛР4 operator<<, копии и ссылки, журнал игры: OK\n";

    testCrc32Reference();
    testJsonWriteParse();
    std::cout << "ЛР5 CRC-32 / JSON: OK\n";

    testMementoIsIndependentValue();
    testSaveLoadRoundTrip();
    testRestoreIsAtomic();
    testSubscriptionsOnceAfterLoad();
    std::cout << "ЛР5 Memento: снимок, круг save/load, атомарная замена, подписки: OK\n";

    testCorruptedFilesRejected();
    testAtomicFileWriter();
    testSaveLoadCommands();
    std::cout << "ЛР5 валидация файла, RAII-запись, команды save/load: OK\n";

    std::cout << "\nВсе тесты пройдены\n";
    return 0;
}
