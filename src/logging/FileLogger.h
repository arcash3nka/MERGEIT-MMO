#pragma once
#include <fstream>
#include <memory>
#include <string>
#include "logging/ILogger.h"

// пишет запись в файл
class FileLogger : public ILogger {
private:
    std::string fileName_;
    std::shared_ptr<const ILogFormatter> formatter_;
    std::ofstream file_;

public:
    FileLogger(const std::string& fileName, std::shared_ptr<const ILogFormatter> formatter);

    ~FileLogger() override = default;

    // копия означала бы второго владельца, что не нужно
    FileLogger(const FileLogger&) = delete;
    FileLogger& operator=(const FileLogger&) = delete;
    // перемещать тоже незачем: логгер живёт в куче и переходит из рук в руки через unique_ptr
    FileLogger(FileLogger&&) = delete;
    FileLogger& operator=(FileLogger&&) = delete;

    // ошибки записи
    void log(const LogEvent& event) override;
    void setFormatter(std::shared_ptr<const ILogFormatter> formatter) override;

    const std::string& fileName() const;
};
