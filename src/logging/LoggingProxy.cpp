#include "logging/LoggingProxy.h"
#include <exception>
#include <stdexcept>
#include <utility> // std::move
#include "logging/ConsoleLogger.h"
#include "logging/LogFactory.h"

LoggingProxy::LoggingProxy(std::unique_ptr<ILogger> logger, std::shared_ptr<const ILogFormatter> formatter)
    : currentLogger_(std::move(logger)), formatter_(std::move(formatter)) {
    if (!currentLogger_) {
        throw std::invalid_argument("LoggingProxy::LoggingProxy: logger is null");
    }
    if (!formatter_) {
        throw std::invalid_argument("LoggingProxy::LoggingProxy: formatter is null");
    }
    currentLogger_->setFormatter(formatter_);
}

void LoggingProxy::log(const LogEvent& event) {
    try {
        currentLogger_->log(event);
    } catch (const std::exception& error) {
        currentLogger_ = std::make_unique<ConsoleLogger>(formatter_);
        currentLogger_->log(LogEvent(LogLevel::Error, "LOGGER", std::string(error.what()) + " — журнал переключён на консоль"));
        currentLogger_->log(event);
    }
}

void LoggingProxy::setFormatter(std::shared_ptr<const ILogFormatter> formatter) {
    if (!formatter) {
        throw std::invalid_argument("LoggingProxy::setFormatter: formatter is null");
    }
    currentLogger_->setFormatter(formatter);
    formatter_ = std::move(formatter);
}

void LoggingProxy::setLogger(std::unique_ptr<ILogger> logger) {
    if (!logger) {
        throw std::invalid_argument("LoggingProxy::setLogger: logger is null");
    }
    logger->setFormatter(formatter_);
    // присваивание unique_ptr удаляет прежнего получателя: FileLogger закрывает файл в деструкторе
    currentLogger_ = std::move(logger);
}

void LoggingProxy::setLoggerFromString(const std::string& type, const std::string& fileName) {
    // новый логгер создаётся ДО замены: если фабрика бросит исключение, прежний останется на месте
    setLogger(createLogger(type, fileName, formatter_));
}

void LoggingProxy::setFormatterFromString(const std::string& type) {
    setFormatter(createFormatter(type));
}
