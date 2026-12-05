#pragma once
#include "game/ActionResult.h"

class GameFacade;

// паттерн "Команда"
// одно действие игрока = один объект с параметрами
// команда не считает сама - она только вызывает прикладной метод фасада/получателя
// ссылки на посредника у команлы нет, она знает лишь фасад
class Command {
public:
    virtual ~Command() = default;

    virtual ActionResult execute(GameFacade& game) const = 0;

    virtual bool isJournaled() const {
        return true;
    }
};
