#pragma once
#include <memory>
#include <string>
#include "logging/ILogger.h"

// паттерн ПРОКСИ
// тот же интерфейс ILogger
// управляет доступом к настоящему логгеру
// - какой логгер сейчас получатель
// - какой формат у записи
// - если поулчатель сломался при записи - заменит его консолью
// каждая запись передается получателю ровно один раз
class LoggingProxy : public ILogger {
private:
    std::unique_ptr<ILogger> currentLogger_; // прокси — единственный владелец получателя
    std::shared_ptr<const ILogFormatter> formatter_; // общий с получателем

public:
    // nullptr в любом аргументе -> std::invalid_argument
    LoggingProxy(std::unique_ptr<ILogger> logger, std::shared_ptr<const ILogFormatter> formatter);

    // копия поделила бы одного получателя - нельзя
    LoggingProxy(const LoggingProxy&) = delete;
    LoggingProxy& operator=(const LoggingProxy&) = delete;

    void log(const LogEvent& event) override;

    // новый формат получает и текущий логгер
    void setFormatter(std::shared_ptr<const ILogFormatter> formatter) override;

    // новый получатель сразу с текущим форматом; старый удаляется здесь же (файл закрывается — RAII)
    void setLogger(std::unique_ptr<ILogger> logger);

    // для команд игрока: set_logger console | null | file <имя>, set_format text | json | csv
    void setLoggerFromString(const std::string& type, const std::string& fileName = "");
    void setFormatterFromString(const std::string& type);
};
