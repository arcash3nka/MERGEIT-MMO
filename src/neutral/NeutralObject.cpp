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

void NeutralObject::restoreId(const RestoreKey&, int id) {
    if (id <= 0) {
        throw std::invalid_argument("NeutralObject::restoreId: id <= 0");
    }

    if (id_ + 1 == nextId_) {
        nextId_ = id_;
    }
    id_ = id;

    reserveIds(id + 1); // следующий объект не получит этот ID
}

int NeutralObject::nextId() {
    return nextId_;
}

void NeutralObject::reserveIds(int next) {
    if (next > nextId_) {
        nextId_ = next;
    }
}

int NeutralObject::id() const {
    return id_;
}

std::ostream& operator<<(std::ostream& out, const NeutralObject& object) {
    out << object.name() << " (ID=" << object.id() << (object.isActive() ? "" : ", использован") << ")";
    return out;
}
