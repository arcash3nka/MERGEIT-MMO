#include "neutral/strategies/ResourceStrategy.h"
#include <stdexcept>
#include "base/Base.h"

ResourceStrategy::ResourceStrategy(int amount) : amount_(amount) {
    if (amount < 0) {
        throw std::invalid_argument("ResourceStrategy::ResourceStrategy: amount < 0");
    }
}

// неиспользуемый параметр без имени: -Wextra не предупреждает
void ResourceStrategy::apply(Unit&, Base& base) const {
    base.addResources(amount_);
}

std::string ResourceStrategy::description() const {
    return "ресурсы базе +" + std::to_string(amount_);
}
