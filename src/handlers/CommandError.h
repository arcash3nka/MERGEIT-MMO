#pragma once
#include <stdexcept>

// известная команда, но неверный аргумент
// бросает обработчик при разборе, ловит фасад в processInput
// команда при этом не создается
class CommandError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error; // конструкторы родителя CommandError("string")
};
