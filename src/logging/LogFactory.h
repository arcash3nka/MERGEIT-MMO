#pragma once
#include <memory>
#include <string>
#include "logging/ILogFormatter.h"
#include "logging/ILogger.h"

// создание форматтеров и логгеров по строке из команды игрока
// единственное место, где строка «json» превращается в класс JsonFormatter:
// новый формат = новый класс + одна ветка здесь, остальной код не меняется
// unique_ptr — владение явно передаётся вызывающему

// type: text | json | csv; другое -> std::invalid_argument
std::unique_ptr<ILogFormatter> createFormatter(const std::string& type);

// type: console | null | file (для file нужен fileName, для остальных его быть не должно)
std::unique_ptr<ILogger> createLogger(const std::string& type, const std::string& fileName, std::shared_ptr<const ILogFormatter> formatter);
