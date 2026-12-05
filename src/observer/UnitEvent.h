#pragma once
#include <string>

class Unit;

// тип события юнита
enum class UnitEventType {
    Created,
    Moved,
    Attacked,
    Damaged,
    Healed,
    Destroyed
};

// событие, которое юнит отправляет подписчикам
// данные лежат в самом событии (push-модель)
// подписчику не нужно обращаться к юниту
class UnitEvent {
private:
    UnitEventType type_;
    int unitId_;
    std::string unitType_; // вид юнита: "Swordsman"
    std::string unit_; // строковое представление для юнита (нужно для "<<")
    int amount_; // Damaged — потерянные hp, Healed — восстановленные, Attacked — нанесённый урон
    int x_; // клетки юнита на момент события
    int y_;
    int health_; // hp юнита на момент события
    int maxHealth_;
    std::string target_; // Attacked — представление цели, иначе пусто
    long timestamp_; // порядковый номер события

    // номер следующего события
    // static: один счётчик на весь класс, а не у каждого события свой
    static long nextTimestamp_;

public:
    UnitEvent(UnitEventType type, const Unit& unit, int amount = 0, const Unit* target = nullptr);

    UnitEventType type() const;
    int unitId() const;
    const std::string& unitType() const;
    const std::string& unit() const;
    int amount() const;
    int x() const;
    int y() const;
    int health() const;
    int maxHealth() const;
    const std::string& target() const;
    long timestamp() const; // порядковый номер события

    std::string typeName() const; // для логов
};
