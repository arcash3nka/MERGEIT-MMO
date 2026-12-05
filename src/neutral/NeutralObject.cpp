#include "neutral/NeutralObject.h"
#include <ostream>
#include <utility> // std::move

int NeutralObject::nextId_ = 1;

NeutralObject::NeutralObject(std::unique_ptr<IInteractionStrategy> strategy)
    : id_(nextId_++), strategy_(std::move(strategy)) {}

void NeutralObject::setStrategy(std::unique_ptr<IInteractionStrategy> strategy) {
    strategy_ = std::move(strategy);
}

std::string NeutralObject::effect() const {
    if (!strategy_) {
        return "нет эффекта";
    }
    return strategy_->description();
}

bool NeutralObject::givesResources() const {
    return false;
}

int NeutralObject::id() const {
    return id_;
}

std::ostream& operator<<(std::ostream& out, const NeutralObject& object) {
    out << object.name() << " (ID=" << object.id() << (object.isActive() ? "" : ", использован") << ")";
    return out;
}
