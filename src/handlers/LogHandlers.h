#pragma once
#include "handlers/Handler.h"

class SetLoggerHandler : public Handler {
protected:
    std::string keyword() const override;
    std::unique_ptr<Command> parse(const Words& words) const override;

public:
    std::string usage() const override;
};

class SetFormatHandler : public Handler {
protected:
    std::string keyword() const override;
    std::unique_ptr<Command> parse(const Words& words) const override;

public:
    std::string usage() const override;
};
