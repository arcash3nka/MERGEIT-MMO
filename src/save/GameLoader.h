#pragma once
#include <string>
#include "save/GameMemento.h"

// читает файл -> проверяет заголовок и CRC -> разбирает Json -> проверяет данные -> снимок
class GameLoader {
public:
    static GameMemento load(const std::string& fileName);
};
