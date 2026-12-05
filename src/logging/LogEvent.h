#pragma once
#include <string>

// тип записи / ее важность
enum class LogLevel {
    Info,
    Warning,
    Error,
    Alert, // событие, которые нельзя пропустить (смерть типочка)
};

// стиль написания для всех форматтеров
std::string toString(LogLevel level);

// одна запись журнала
// когда, уровень важности, кто, что
class LogEvent {
private:
    std::string timestamp_; // когда
    LogLevel level_; // уровень
    std::string source_; // кто
    std::string message_; // сообщение

public:
    // время берется текущее
    LogEvent(LogLevel level, std::string source, std::string message);

    // время задается явно для тестов
    LogEvent(std::string timestamp, LogLevel level, std::string source, std::string message);

    // текущее местное время
    static std::string getCurrentTimestamp();

    const std::string& timestamp() const;
    LogLevel level() const;
    const std::string& source() const;
    const std::string& message() const;
};
