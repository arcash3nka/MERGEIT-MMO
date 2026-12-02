// модульные тесты классов ЛР1, ЛР2 и ЛР3
// assert: если условие ложно — программа падает и пишет файл и строку проверки
// поэтому собирать тесты нужно БЕЗ -DNDEBUG, иначе assert отключится
// строки [Proxy] и [База] в выводе — это логи самих классов, а не ошибки
#include <cassert>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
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
#include "neutral/Altar.h"
#include "neutral/EnergySource.h"
#include "neutral/Trap.h"
#include "neutral/TreasureChest.h"
#include "terrain/Forest.h"
#include "terrain/Plain.h"
#include "terrain/Swamp.h"
#include "terrain/TerrainMap.h"
#include "terrain/TerrainProxy.h"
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
    TerrainProxy proxy(forest);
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
    TerrainProxy proxy(broken);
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
    TerrainMap map(kTestLayout);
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
        TerrainMap bad({"..", "."});
    } catch (const std::invalid_argument&) {
        thrown = true;
    }
    assert(thrown);
}

// ===================== Base =====================
void testBaseCreateAndRefuse() {
    InfantryFactory infantry;
    GameField field(4, 3, 12);
    TerrainMap map(kTestLayout);
    Base base(field, map, 0, 0, 2);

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
    TerrainMap map(kTestLayout);
    Base base(field, map, 0, 0, 2);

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
    TerrainMap map(kTestLayout);
    Base base(field, map, 0, 0, 5);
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
    TerrainMap map(kTestLayout);
    Base base(field, map, 0, 0, 5);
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
    TerrainMap map(kTestLayout);
    Base base(field, map, 0, 0, 5);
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
    GameMediator world(kTestLayout, 0, 0, 5);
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
    GameMediator world(kTestLayout, 0, 0, 5);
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
    GameMediator world(kTestLayout, 0, 0, 5);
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
    GameMediator world(kLab3Layout, 0, 0, 5);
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
    GameMediator world(kLab3Layout, 0, 0, 5);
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
    GameMediator world(kLab3Layout, 0, 0, 5);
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
    GameMediator world(kLab3Layout, 0, 0, 5);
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
    GameMediator world(kLab3Layout, 0, 0, 5);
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
    GameMediator world(kLab3Layout, 0, 0, 5);
    const Base& base = world.base();
    // у казармы в (1,0) соседи: база (0,0), юниты в (2,0) и (1,1), (1,-1) — за краем
    assert(world.buildBuilding(BuildingType::Barracks, {1, 0}).ok());
    assert(world.createUnit(UnitType::Swordsman, {2, 0}).ok());
    assert(world.createUnit(UnitType::Swordsman, {1, 1}).ok());
    assert(!world.produceUnit(UnitType::Swordsman, 1, std::nullopt).ok());
    assert(base.unitCount() == 2);
}

void testCollectOnceOnlyResources() {
    GameMediator world(kLab3Layout, 0, 0, 5);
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
    GameMediator world(kLab3Layout, 0, 0, 5);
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

    std::cout << "\nВсе тесты пройдены\n";
    return 0;
}
