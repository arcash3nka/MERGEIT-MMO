#pragma once
#include <memory>   // std::unique_ptr
#include <string>   // std::string
#include <vector>   // std::vector
#include "attributes/Armor.h"
#include "attributes/Attack.h"
#include "attributes/Health.h"
#include "observer/IObservable.h"

// категория войск: по ней алтарь выбирает стратегию
// enum надёжнее строки: опечатку в "Archer" компилятор не заметит, а в UnitCategory::Archer — заметит
enum class UnitCategory {
    Infantry,
    Archer,
    Cavalry
};

// абстрактный класс для всех юнитов игры
// IObservable: на юнита можно подписаться и получать его события (паттерн «Наблюдатель»)
class Unit : public IObservable {
private:
    // счётчик для выдачи ID; static — один на весь класс
    static int nextId_;

    int id_; // стабильный ID: не меняется всю жизнь юнита и сохраняется при clone()

    // общие параметры всех юнитов. private: наследники не трогают их напрямую,
    // а передают значения через конструктор Unit
    Health health_;
    Armor armor_;
    Attack attack_;
    int speed_; // базовая скорость: сколько клеток юнит проходит за ход по равнине

    // бонусы от алтаря: задаются, а не прибавляются, поэтому не накапливаются
    int attackBonus_;
    int armorBonus_;

    // позиция юнита на карте
    // источник истины — сетка GameField, здесь копия для удобства (x(), y())
    int x_;
    int y_;

    // подписчики: юнит ими НЕ владеет, только знает о них
    std::vector<IObserver*> observers_;

    // менять позицию может только поле: иначе координаты в юните и клетка в сетке разойдутся
    void move(int newX, int newY);

    // friend: GameField получает доступ к private-части Unit (нужен ему только move)
    friend class GameField;

protected:
    // конструктор могут вызвать только наследники
    Unit(int unitHealth, int unitArmor, int unitAttack, int unitSpeed, int unitX, int unitY);

    // копирование: всё, КРОМЕ подписчиков — у копии их нет
    // иначе юниты копии поля слали бы события той же базе, и гибель посчиталась бы дважды
    // protected: копирует только clone() наследников, снаружи юнита не скопировать
    Unit(const Unit& other);

public:
    // присваивание юнитов не нужно и опасно (подписчики) — запрещаем
    Unit& operator=(const Unit&) = delete;

    // virtual: юниты удаляются через указатель на Unit (unique_ptr<Unit>)
    // без virtual удалилась бы только часть Unit, а часть наследника — нет
    virtual ~Unit() = default;

    // получить уже посчитанный урон; шлёт Damaged, а при гибели — Destroyed (ровно один раз)
    void takeDamage(int damage);
    // лечение; false — если юнит мёртв (мёртвых не лечим)
    bool heal(int amount);
    // атака другого юнита; targetBonus — бонус защиты клетки, на которой стоит цель
    // false — если кто-то мёртв или цель — он сам
    bool attack(Unit& target, int targetBonus = 0);

    // бафф задаётся, а не прибавляется: повторный алтарь не усиливает бесконечно
    void setAttackBonus(int bonus);
    void setArmorBonus(int bonus);

    bool isAlive() const; // проверка здоровья юнита

    int id() const;
    int health() const; // получить текущее количество hp
    int maxHealth() const; // получить максимальное количество hp
    int armor() const; // итоговая броня: база + бафф
    int attackPower() const; // итоговая атака: база + бафф
    int armorBonus() const;
    int attackBonus() const;
    int speed() const; // базовая скорость
    int x() const; // получить x координату
    int y() const; // получить y координату

    // категория строкой — для вывода; не виртуальная, переводит category() в текст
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
    void unsubscribe(IObserver* observer) override; // отписка того, кого нет, — не ошибка
    void notify(const UnitEvent& event) override;
};
