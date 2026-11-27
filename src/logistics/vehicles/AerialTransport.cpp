#include "reliefops/logistics/vehicles/AerialTransport.hpp"

#include "reliefops/core/InlineUtils.hpp"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <utility>

namespace ReliefOps {
namespace Logistics {

namespace {

double effectiveAerialMaxKg(AerialSubtype subtype, double requestedMaxKg) noexcept {
    if (subtype == AerialSubtype::SARQuadcopter) {
        return std::min(requestedMaxKg, 40.0);
    }
    return requestedMaxKg;
}

}  // namespace

AerialTransport::AerialTransport(std::string id,
                                 AerialSubtype subtype,
                                 std::size_t slots,
                                 double maxKg,
                                 double fuelLitres,
                                 double maxRangeKm,
                                 GeoPoint startPos)
    : ReliefVehicle(std::move(id),
                    slots,
                    effectiveAerialMaxKg(subtype, maxKg),
                    fuelLitres,
                    startPos,
                    subtype == AerialSubtype::MedicalHelicopter ? 300.0 : 0.0,
                    subtype == AerialSubtype::MedicalHelicopter ? 4 : 0),
      subtype_(subtype),
      maxRangeKm_(maxRangeKm) {
    if (maxRangeKm_ <= 0.0) {
        throw std::invalid_argument("AerialTransport maxRangeKm must be positive");
    }
}

AerialTransport::~AerialTransport() {
    std::cout << "[dtor] ~AerialTransport(" << id() << ")\n";
}

AerialSubtype AerialTransport::subtype() const noexcept {
    return subtype_;
}

double AerialTransport::maxRangeKm() const noexcept {
    return maxRangeKm_;
}

RouteEvaluation AerialTransport::evaluateRoute(const Corridor& corridor) const {
    const double dist = corridor.lengthKm();
    const double fuel = fuelRequired(dist, fuelBurnPerKm());
    if (dist > maxRangeKm_) {
        return RouteEvaluation{false, dist, 0.0, fuel,
                               "Distance exceeds aerial range limit"};
    }
    const double speedKmh = (subtype_ == AerialSubtype::MedicalHelicopter) ? 220.0 : 65.0;
    const double eta = dist / speedKmh;
    return RouteEvaluation{true, dist, eta, fuel,
                           "Aerial flight clears surface damage"};
}

double AerialTransport::fuelBurnPerKm() const noexcept {
    return (subtype_ == AerialSubtype::MedicalHelicopter) ? 1.8 : 0.25;
}

std::string AerialTransport::kind() const {
    return (subtype_ == AerialSubtype::MedicalHelicopter) ? "MedicalHelicopter"
                                                          : "SARQuadcopter";
}

}  // namespace Logistics
}  // namespace ReliefOps
