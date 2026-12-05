#include "logging/LogEvent.h"
#include <chrono> // std::chrono::system_clock
#include <ctime> // std::time_t, std::tm, std::strftime
#include <stdexcept>
#include <utility> // std::move

std::string toString(LogLevel level) {
    switch (level) {
        case LogLevel::Info: {
            return "INFO";
        }
        case LogLevel::Warning: {
            return "WARNING";
        }
        case LogLevel::Error: {
            return "ERROR";
        }
        case LogLevel::Alert: {
            return "ALERT";
        }
    }

    throw std::logic_error("toString: unknown LogLevel");
}

LogEvent::LogEvent(LogLevel level, std::string source, std::string message)
    : LogEvent(getCurrentTimestamp(), level, std::move(source), std::move(message)) {}

LogEvent::LogEvent(std::string timestamp, LogLevel level, std::string source, std::string message)
    : timestamp_(std::move(timestamp)), level_(level), source_(std::move(source)), message_(std::move(message)) {
    // без источника запись бесполезна: непонятно, кто о чём сообщил
    if (source_.empty()) {
        throw std::invalid_argument("LogEvent::LogEvent: empty source");
    }
    if (timestamp_.empty()) {
        throw std::invalid_argument("LogEvent::LogEvent: empty timestamp");
    }
}

std::string LogEvent::getCurrentTimestamp() {
    std::time_t now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());

    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif

    char buffer[32];
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%S", &local);
    return buffer;
}

const std::string& LogEvent::timestamp() const {
    return timestamp_;
}

LogLevel LogEvent::level() const {
    return level_;
}

const std::string& LogEvent::source() const {
    return source_;
}

const std::string& LogEvent::message() const {
    return message_;
}
