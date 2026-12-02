#pragma once
#include "handlers/Handler.h"

// обработчики команд юнитов: по одному на первое слово

class CreateHandler : public Handler {
protected:
    std::string keyword() const override;
    std::unique_ptr<Command> parse(const Words& words) const override;

public:
    std::string usage() const override;
};

class MoveHandler : public Handler {
protected:
    std::string keyword() const override;
    std::unique_ptr<Command> parse(const Words& words) const override;

public:
    std::string usage() const override;
};

class AttackHandler : public Handler {
protected:
    std::string keyword() const override;
    std::unique_ptr<Command> parse(const Words& words) const override;

public:
    std::string usage() const override;
};

class CollectHandler : public Handler {
protected:
    std::string keyword() const override;
    std::unique_ptr<Command> parse(const Words& words) const override;

public:
    std::string usage() const override;
};

class HealHandler : public Handler {
protected:
    std::string keyword() const override;
    std::unique_ptr<Command> parse(const Words& words) const override;

public:
    std::string usage() const override;
};
