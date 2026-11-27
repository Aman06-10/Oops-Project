#include "reliefops/logistics/components/GPSBeacon.hpp"

#include "reliefops/core/InlineUtils.hpp"

#include <algorithm>

namespace ReliefOps {
namespace Logistics {

namespace {

double clampSignal(double signal) noexcept {
    if (signal < 0.0) {
        return 0.0;
    }
    if (signal > 100.0) {
        return 100.0;
    }
    return signal;
}

}  // namespace

GPSBeacon::GPSBeacon(GeoPoint startPos, double signalStrength)
    : position_(startPos), signalStrength_(clampSignal(signalStrength)) {}

GeoPoint GPSBeacon::position() const noexcept {
    return position_;
}

double GPSBeacon::signalStrength() const noexcept {
    return signalStrength_;
}

void GPSBeacon::update(GeoPoint newPos, double newSignal) noexcept {
    position_ = newPos;
    signalStrength_ = clampSignal(newSignal);
}

double GPSBeacon::distanceTo(GeoPoint target) const noexcept {
    return haversineKm(position_, target);
}

}  // namespace Logistics
}  // namespace ReliefOps
