#pragma once
#include <memory>
#include "logging/ILogFormatter.h"
#include "logging/LogEvent.h"

// приёмник журнала: куда уходит запись (консоль, файл, никуда)
// реализации: ConsoleLogger, FileLogger, NullLogger и заместитель LoggingProxy
// игровые классы знают только этот интерфейс и получают его ссылкой — владеет журналом фасад
class ILogger {
public:
    // virtual: логгеры удаляются через std::unique_ptr<ILogger>
    virtual ~ILogger() = default;

    virtual void log(const LogEvent& event) = 0;

    // shared_ptr — реальное совместное владение: один форматтер держат и прокси, и текущий логгер
    // const — форматтер без состояния, менять его через логгер нельзя
    virtual void setFormatter(std::shared_ptr<const ILogFormatter> formatter) = 0;
};
