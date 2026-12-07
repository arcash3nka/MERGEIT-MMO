#pragma once
#include <iosfwd> // std::ostream — только объявление, без всего <iostream>
#include <memory> // std::unique_ptr
#include <string> // std::string
#include <vector> // std::vector
#include "attributes/Armor.h"
#include "attributes/Attack.h"
#include "attributes/Health.h"
#include "observer/IObservable.h"
#include "save/RestoreKey.h"

// категория войск
// по ней алтарь выбирает стратегию
enum class UnitCategory {
    Infantry,
    Archer,
    Cavalry
};

// абстрактный класс для всех юнитов игры
// IObservable: на юнита можно подписаться и получать его события
class Unit : public IObservable {
private:
    // счётчик для выдачи ID; static — один на весь класс
    static int nextId_;
    // стабильный ID: не меняется всю жизнь юнита и сохраняется при clone()
    int id_;

    // общие параметры всех юнитов
    Health health_;
    Armor armor_;
    Attack attack_;
    int speed_; // сколько клеток юнит может пройти за один ход

    // бонусы от алтаря
    // бонусы задаются, но не копятся
    int attackBonus_;
    int armorBonus_;

    // бонусы от исследований базы
    // работают как бонусы
    int upgradeAttack_;
    int upgradeArmor_;

    // позиция юнита на карте
    int x_;
    int y_;

    // подписчики
    // только вектор указателей
    std::vector<IObserver*> observers_;

    // менять позицию может только поле: иначе координаты в юните и клетка в сетке разойдутся
    void move(int newX, int newY);

    // friend: GameField получает доступ к private-части Unit
    // нужен только move
    friend class GameField;

protected:
    // конструктор могут вызвать только наследники
    Unit(int unitHealth, int unitArmor, int unitAttack, int unitSpeed, int unitX, int unitY);

    // копирование: всё, КРОМЕ подписчиков — у копии их нет
    // иначе юниты копии поля слали бы события той же базе, и гибель посчиталась бы дважды
    Unit(const Unit& other);

public:
    // запрет на присваивание юнитов
    Unit& operator=(const Unit&) = delete;

    // virtual: юниты удаляются через указатель на Unit - unique_ptr<Unit>
    // без virtual удалилась бы только часть Unit, а часть наследника — нет
    virtual ~Unit() = default;

    // получить уже посчитанный урон
    // шлёт Damaged, а при гибели Destroyed
    void takeDamage(int damage);
    // лечение
    // false если юнит мертв
    bool heal(int amount);
    // атака другого юнита
    // targetBonus — бонус защиты клетки, на которой стоит цель
    bool attack(Unit& target, int targetBonus = 0);

    // бафф задаётся, а не прибавляется
    // повторный алтарь не усиливает бесконечно
    void setAttackBonus(int bonus);
    void setArmorBonus(int bonus);

    void setUpgradeBonus(int attack, int armor);

    // прежний ID и текущее hp юнита из снимка
    // вызывать сразу после создания фабрикой — до поля и подписок: событий не шлёт, журнал молчит
    // только загрузка мира (нужен RestoreKey); id > 0, 0 < health <= maxHealth — иначе исключение
    void restore(const RestoreKey& key, int id, int health);

    // какой ID получится следующий созданный юнит - сохраняется в снимок
    static int nextId();

    // счетчик ID не меньше next
    static void reserveIds(int next);

    // проверка здоровья юнита
    bool isAlive() const;

    int id() const;
    int health() const; // получить текущее количество hp
    int maxHealth() const; // получить максимальное количество hp
    int armor() const; // итоговая броня: база + бафф алтаря + исследование
    int attackPower() const; // итоговая атака: база + бафф алтаря + исследование
    int armorBonus() const;
    int attackBonus() const;
    int upgradeAttack() const;
    int upgradeArmor() const;
    int speed() const; // базовая скорость
    int x() const; // получить x координату
    int y() const; // получить y координату

    // категория строкой — для вывода
    std::string getCategory() const;

    // = 0: реализацию делает каждый наследник
    virtual UnitCategory category() const = 0; // реализуют Infantry / Archer / Cavalry
    virtual bool isHeavy() const = 0; // тяжёлых не пускает лес; реализуют конкретные виды
    virtual std::string getType() const = 0; // вид юнита

    // «виртуальный конструктор копирования»: поле видит только Unit* и не знает,
    // какой класс копировать; сам объект знает и возвращает копию нужного типа
    virtual std::unique_ptr<Unit> clone() const = 0;

    // ===== IObservable =====
    void subscribe(IObserver* observer) override; // nullptr и повторная подписка игнорируются
    void unsubscribe(IObserver* observer) override; // отписка
    void notify(const UnitEvent& event) override; // уведомление подписчикам
};

std::ostream& operator<<(std::ostream& out, const Unit& unit);
