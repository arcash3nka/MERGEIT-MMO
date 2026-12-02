#pragma once
#include <string>
#include <utility>

// итог действия игрока: удалось или нет + сообщение для вывода
// возвращают посредник и фасад
// печатает фасад
class ActionResult {
private:
    bool ok_;
    std::string message_;

    ActionResult(bool ok, std::string message) : ok_(ok), message_(std::move(message)) {}

public:
    static ActionResult success(std::string message) {
        return ActionResult(true, std::move(message));
    }

    static ActionResult failure(std::string message) {
        return ActionResult(false, std::move(message));
    }

    bool ok() const {
        return ok_;
    }

    const std::string& message() const {
        return message_;
    }
};
