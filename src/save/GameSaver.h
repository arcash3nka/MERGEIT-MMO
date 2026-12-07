#pragma once
#include <string>
#include "save/GameMemento.h"

class GameFacade; // объявления хватает: в заголовке нужна только ссылка

// хранитель снимка: кладет его в файл, не заглядывая в мир
// файл: сигнатура, версия, Crc32 заголовок, дальше Json снимок
// запись атомарная: при ошибке старый файл с тем же именем остается целым
class GameSaver {
public:
    static void save(const GameMemento& memento, const std::string& fileName);
    // сигнатура из ТЗ: save(движок, файл) — снять снимок с фасада и записать
    static void save(const GameFacade& game, const std::string& fileName);
};
