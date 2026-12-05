#pragma once
#include "logging/ILogFormatter.h"

// [2025-05-08 14:23:01] [INFO] [USER] move unit 1 to 5,5
class TextFormatter : public ILogFormatter {
public:
    std::string format(const LogEvent& event) const override;
};
