#pragma once
#include "handlers/Handler.h"

// обработчики запросов: статистика и справка

class StatsHandler : public Handler {
protected:
    std::string keyword() const override;
    std::unique_ptr<Command> parse(const Words& words) const override;

public:
    std::string usage() const override;
};

class HelpHandler : public Handler {
protected:
    std::string keyword() const override;
    std::unique_ptr<Command> parse(const Words& words) const override;

public:
    std::string usage() const override;
};
