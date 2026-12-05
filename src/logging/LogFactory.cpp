#include "logging/LogFactory.h"
#include <stdexcept>
#include <utility> // std::move
#include "logging/ConsoleLogger.h"
#include "logging/CsvFormatter.h"
#include "logging/FileLogger.h"
#include "logging/JsonFormatter.h"
#include "logging/NullLogger.h"
#include "logging/TextFormatter.h"

std::unique_ptr<ILogFormatter> createFormatter(const std::string& type) {
    if (type == "text") {
        return std::make_unique<TextFormatter>();
    }
    if (type == "json") {
        return std::make_unique<JsonFormatter>();
    }
    if (type == "csv") {
        return std::make_unique<CsvFormatter>();
    }

    throw std::invalid_argument("нет формата «" + type + "»; есть: text, json, csv");
}

std::unique_ptr<ILogger> createLogger(const std::string& type, const std::string& fileName, std::shared_ptr<const ILogFormatter> formatter) {
    if (type == "file") {
        if (fileName.empty()) {
            throw std::invalid_argument("для журнала в файл нужно имя: set_logger file <имя>");
        }
        return std::make_unique<FileLogger>(fileName, std::move(formatter));
    }
    if (!fileName.empty()) {
        throw std::invalid_argument("имя файла указывается только для set_logger file");
    }
    if (type == "console") {
        return std::make_unique<ConsoleLogger>(std::move(formatter));
    }
    if (type == "null") {
        return std::make_unique<NullLogger>();
    }

    throw std::invalid_argument("нет журнала «" + type + "»; есть: console, file, null");
}
