#pragma once
#include <string>
#include "logging/LogEvent.h"

// паттерн АДАПТЕР
// самому логгеру нужна строка, это отслеживается через LogEvent
// форматтер приводит событие к нужному виду
// реализации: TextFormatter, JsonFormatter, CsvFormatter
// отсутствие состояние -> один объект можно делить между разными логгерами
class ILogFormatter {
public:
    virtual ~ILogFormatter() = default;

    // запись одной строкой
    virtual std::string format(const LogEvent& event) const = 0;
};
