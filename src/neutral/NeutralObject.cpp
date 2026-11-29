#include "neutral/NeutralObject.h"
#include <utility> // std::move

NeutralObject::NeutralObject(std::unique_ptr<IInteractionStrategy> strategy)
    : strategy_(std::move(strategy)) {}

void NeutralObject::setStrategy(std::unique_ptr<IInteractionStrategy> strategy) {
    strategy_ = std::move(strategy);
}

std::string NeutralObject::effect() const {
    if (!strategy_) {
        return "нет эффекта";
    }
    return strategy_->description();
}
