#pragma once
#include "logging/ILogFormatter.h"

// {"timestamp":"2025-05-08T14:23:01","level":"INFO","source":"USER","message":"build barracks at 3,3"}
class JsonFormatter : public ILogFormatter {
public:
    std::string format(const LogEvent& event) const override;
};
