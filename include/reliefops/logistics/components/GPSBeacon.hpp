#ifndef RELIEFOPS_LOGISTICS_COMPONENTS_GPSBEACON_HPP
#define RELIEFOPS_LOGISTICS_COMPONENTS_GPSBEACON_HPP

#include "reliefops/core/Types.hpp"

namespace ReliefOps {
namespace Logistics {

// [Unit III] Containership component: GPSBeacon embedded inside ReliefVehicle
/// Tracks a relief vehicle's live geographic position and telemetry signal strength.
class GPSBeacon {
public:
    /// Constructs a GPSBeacon at a starting GeoPoint with initial signal strength (0..100).
    explicit GPSBeacon(GeoPoint startPos = GeoPoint{0.0, 0.0}, double signalStrength = 100.0);

    /// Returns the current geographic position.
    GeoPoint position() const noexcept;

    /// Returns the current signal strength percentage [0.0, 100.0].
    double signalStrength() const noexcept;

    /// Updates the beacon's geographic position and optionally its signal strength.
    void update(GeoPoint newPos, double newSignal = 100.0) noexcept;

    /// Computes great-circle distance in km from the current position to target.
    double distanceTo(GeoPoint target) const noexcept;

private:
    GeoPoint position_;
    double signalStrength_;
};

}  // namespace Logistics
}  // namespace ReliefOps

#endif  // RELIEFOPS_LOGISTICS_COMPONENTS_GPSBEACON_HPP
