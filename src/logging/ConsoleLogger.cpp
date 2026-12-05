#include "logging/ConsoleLogger.h"
#include <stdexcept>
#include <utility> // std::move

ConsoleLogger::ConsoleLogger(std::shared_ptr<const ILogFormatter> formatter, std::ostream& out)
    : formatter_(std::move(formatter)), out_(out) {
    if (!formatter_) {
        throw std::invalid_argument("ConsoleLogger::ConsoleLogger: formatter is null");
    }
}

void ConsoleLogger::log(const LogEvent& event) {
    out_ << formatter_->format(event) << '\n';
    if (!out_) {
        throw std::runtime_error("ConsoleLogger: запись в консоль не удалась");
    }
}

void ConsoleLogger::setFormatter(std::shared_ptr<const ILogFormatter> formatter) {
    if (!formatter) {
        throw std::invalid_argument("ConsoleLogger::setFormatter: formatter is null");
    }
    formatter_ = std::move(formatter);
}
