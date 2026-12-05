#pragma once
#include <iostream> // std::cout
#include <memory>
#include <ostream>
#include "logging/ILogger.h"

// пишет логи в консоль
class ConsoleLogger : public ILogger {
private:
    std::shared_ptr<const ILogFormatter> formatter_;
    std::ostream& out_;

public:
    explicit ConsoleLogger(std::shared_ptr<const ILogFormatter> formatter, std::ostream& out = std::cout);

    void log(const LogEvent& event) override;
    void setFormatter(std::shared_ptr<const ILogFormatter> formatter) override;
};
