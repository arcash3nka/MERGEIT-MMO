#pragma once
#include "handlers/Handler.h"

// ЛР5: звенья цепочки для save / load

class SaveHandler : public Handler {
protected:
    std::string keyword() const override;
    std::unique_ptr<Command> parse(const Words& words) const override;

public:
    std::string usage() const override;
};

class LoadHandler : public Handler {
protected:
    std::string keyword() const override;
    std::unique_ptr<Command> parse(const Words& words) const override;

public:
    std::string usage() const override;
};
