#include "reliefops/logistics/Corridor.hpp"

#include "reliefops/core/InlineUtils.hpp"

#include <stdexcept>
#include <utility>

namespace ReliefOps {
namespace Logistics {

Corridor::Corridor(std::string id,
                   GeoPoint from,
                   GeoPoint to,
                   Terrain terrain,
                   double damageLevel,
                   bool collapsed)
    : id_(std::move(id)),
      from_(from),
      to_(to),
      terrain_(terrain),
      damageLevel_(damageLevel),
      collapsed_(collapsed) {
    if (id_.empty()) {
        throw std::invalid_argument("Corridor id must not be empty");
    }
    if (damageLevel_ < 0.0 || damageLevel_ > 1.0) {
        throw std::invalid_argument("Corridor damageLevel must be in [0.0, 1.0]");
    }
}

const std::string& Corridor::id() const noexcept {
    return id_;
}

GeoPoint Corridor::from() const noexcept {
    return from_;
}

GeoPoint Corridor::to() const noexcept {
    return to_;
}

Terrain Corridor::terrain() const noexcept {
    return terrain_;
}

double Corridor::damageLevel() const noexcept {
    return damageLevel_;
}

bool Corridor::isCollapsed() const noexcept {
    return collapsed_;
}

double Corridor::lengthKm() const noexcept {
    return haversineKm(from_, to_);
}

void Corridor::setDamageLevel(double damageLevel) {
    if (damageLevel < 0.0 || damageLevel > 1.0) {
        throw std::invalid_argument("Corridor damageLevel must be in [0.0, 1.0]");
    }
    damageLevel_ = damageLevel;
}

void Corridor::setCollapsed(bool collapsed) noexcept {
    collapsed_ = collapsed;
}

}  // namespace Logistics
}  // namespace ReliefOps
