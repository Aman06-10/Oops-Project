#ifndef RELIEFOPS_LOGISTICS_CORRIDOR_HPP
#define RELIEFOPS_LOGISTICS_CORRIDOR_HPP

#include "reliefops/core/Types.hpp"

#include <string>

namespace ReliefOps {
namespace Logistics {

// [Unit III] Corridor domain model describing route endpoints, terrain, and damage state
/// Represents a disaster transport corridor segment between two geographic coordinates.
class Corridor {
public:
    /// Constructs a Corridor with endpoints, terrain, normalized damage [0..1], and collapse flag.
    Corridor(std::string id,
             GeoPoint from,
             GeoPoint to,
             Terrain terrain,
             double damageLevel = 0.0,
             bool collapsed = false);

    /// Returns the corridor identifier.
    const std::string& id() const noexcept;

    /// Returns the origin GeoPoint.
    GeoPoint from() const noexcept;

    /// Returns the destination GeoPoint.
    GeoPoint to() const noexcept;

    /// Returns the corridor terrain type.
    Terrain terrain() const noexcept;

    /// Returns the normalized damage level in [0.0, 1.0].
    double damageLevel() const noexcept;

    /// Returns true if the corridor is collapsed.
    bool isCollapsed() const noexcept;

    /// Computes the corridor length in kilometres using haversineKm().
    double lengthKm() const noexcept;

    /// Sets the normalized damage level (must be in [0.0, 1.0]).
    void setDamageLevel(double damageLevel);

    /// Sets whether the corridor is collapsed.
    void setCollapsed(bool collapsed) noexcept;

private:
    std::string id_;
    GeoPoint from_;
    GeoPoint to_;
    Terrain terrain_;
    double damageLevel_;
    bool collapsed_;
};

}  // namespace Logistics
}  // namespace ReliefOps

#endif  // RELIEFOPS_LOGISTICS_CORRIDOR_HPP
