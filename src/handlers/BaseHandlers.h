#pragma once
#include "handlers/Handler.h"

// обработчики команд базы

class BuildHandler : public Handler {
protected:
    std::string keyword() const override;
    std::unique_ptr<Command> parse(const Words& words) const override;

public:
    std::string usage() const override;
};

class ResearchHandler : public Handler {
protected:
    std::string keyword() const override;
    std::unique_ptr<Command> parse(const Words& words) const override;

public:
    std::string usage() const override;
};

class DistributeHandler : public Handler {
protected:
    std::string keyword() const override;
    std::unique_ptr<Command> parse(const Words& words) const override;

public:
    std::string usage() const override;
};

class ProduceHandler : public Handler {
protected:
    std::string keyword() const override;
    std::unique_ptr<Command> parse(const Words& words) const override;

public:
    std::string usage() const override;
};
