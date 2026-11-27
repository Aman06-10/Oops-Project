#include "reliefops/logistics/vehicles/ReliefVehicle.hpp"

#include "reliefops/exceptions/ReliefExceptions.hpp"

#include <iostream>
#include <stdexcept>
#include <utility>

namespace ReliefOps {
namespace Logistics {

ReliefVehicle::ReliefVehicle(std::string id,
                             std::size_t slots,
                             double maxKg,
                             double fuelLitres,
                             GeoPoint startPos,
                             double oxygenLitres,
                             int patientSlots)
    : TransportVehicle(std::move(id), slots, maxKg),
      beacon_(startPos, 100.0),
      lifeSupport_(oxygenLitres, patientSlots),
      fuelLitres_(fuelLitres) {
    if (fuelLitres_ < 0.0) {
        throw std::invalid_argument("ReliefVehicle fuelLitres must be non-negative");
    }
}

ReliefVehicle::~ReliefVehicle() {
    std::cout << "[dtor] ~ReliefVehicle(" << id() << ")\n";
}

void ReliefVehicle::dispatch(const Corridor& corridor) {
    // [Unit IV] Strong exception guarantee: validate route and fuel before mutating state
    const RouteEvaluation eval = evaluateRoute(corridor);
    if (!eval.feasible) {
        throw Exceptions::ReliefOpsException("Dispatch blocked for '" + id() + "' on '" +
                                             corridor.id() + "': " + eval.note);
    }
    if (fuelLitres_ < eval.fuelNeeded) {
        throw Exceptions::FuelDepletionException(eval.fuelNeeded, fuelLitres_);
    }

    fuelLitres_ -= eval.fuelNeeded;
    beacon_.update(corridor.to(), beacon_.signalStrength());
    if (eval.etaHours > 0.0) {
        lifeSupport_.consume(eval.etaHours);
    }
    recordDispatch(loadedKg());
}

double ReliefVehicle::fuelLitres() const noexcept {
    return fuelLitres_;
}

void ReliefVehicle::refuel(double litres) {
    if (litres < 0.0) {
        throw std::invalid_argument("refuel litres must be non-negative");
    }
    fuelLitres_ += litres;
}

const GPSBeacon& ReliefVehicle::beacon() const noexcept {
    return beacon_;
}

GPSBeacon& ReliefVehicle::beacon() noexcept {
    return beacon_;
}

const EmergencyLifeSupportUnit& ReliefVehicle::lifeSupport() const noexcept {
    return lifeSupport_;
}

EmergencyLifeSupportUnit& ReliefVehicle::lifeSupport() noexcept {
    return lifeSupport_;
}

}  // namespace Logistics
}  // namespace ReliefOps
