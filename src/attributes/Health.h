#pragma once

// здоровье юнита или базы
// инвариант: 0 <= cur_ <= max_ — менять можно только через decrease / increase
class Health {
private:
    int max_;
    int cur_;

public:
    explicit Health(int unitHealth);

    void decrease(int amount); // получить урон (не ниже 0)
    void increase(int amount); // исцелиться (не выше максимума; мёртвого не лечит)
    bool isZero() const; // проверка на 0hp

    int currentHealth() const; // получить текущее количество hp
    int maxHealth() const; // получить максимальное количество hp
};
