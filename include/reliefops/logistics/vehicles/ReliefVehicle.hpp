#ifndef RELIEFOPS_LOGISTICS_VEHICLES_RELIEFVEHICLE_HPP
#define RELIEFOPS_LOGISTICS_VEHICLES_RELIEFVEHICLE_HPP

#include "reliefops/core/Types.hpp"
#include "reliefops/logistics/Corridor.hpp"
#include "reliefops/logistics/TransportVehicle.hpp"
#include "reliefops/logistics/components/EmergencyLifeSupportUnit.hpp"
#include "reliefops/logistics/components/GPSBeacon.hpp"

#include <cstddef>
#include <string>

namespace ReliefOps {
namespace Logistics {

/// Result of evaluating whether a vehicle can traverse a given disaster corridor.
struct RouteEvaluation {
    bool feasible;
    double distanceKm;
    double etaHours;
    double fuelNeeded;
    std::string note;
};

// [Unit III] Abstract base class with pure virtual methods, containership, and virtual destructor
/// Abstract operational relief vehicle extending TransportVehicle with telemetry and routing.
class ReliefVehicle : public TransportVehicle {
public:
    /// Constructs a ReliefVehicle with payload, fuel, starting GPS position, and life support.
    ReliefVehicle(std::string id,
                  std::size_t slots,
                  double maxKg,
                  double fuelLitres,
                  GeoPoint startPos = GeoPoint{0.0, 0.0},
                  double oxygenLitres = 200.0,
                  int patientSlots = 4);

    // Prevent object slicing across polymorphic fleet hierarchy
    ReliefVehicle(const ReliefVehicle&) = delete;
    ReliefVehicle& operator=(const ReliefVehicle&) = delete;

    // [Unit III] Virtual destructor printing trace output for polymorphic cleanup verification
    /// Virtual destructor logging teardown order.
    ~ReliefVehicle() override;

    // [Unit III] Pure virtual interface for runtime polymorphism
    /// Evaluates route feasibility, ETA, and fuel consumption for the given corridor.
    virtual RouteEvaluation evaluateRoute(const Corridor& corridor) const = 0;

    /// Returns nominal fuel burn rate in litres per kilometre.
    virtual double fuelBurnPerKm() const noexcept = 0;

    /// Returns a human-readable vehicle type label.
    virtual std::string kind() const = 0;

    /// Dispatches the vehicle across a corridor after checking feasibility and fuel reserves.
    virtual void dispatch(const Corridor& corridor);

    /// Returns remaining fuel in litres.
    double fuelLitres() const noexcept;

    /// Adds fuel in litres (must be >= 0).
    void refuel(double litres);

    /// Returns a read-only reference to the onboard GPSBeacon.
    const GPSBeacon& beacon() const noexcept;

    /// Returns a mutable reference to the onboard GPSBeacon.
    GPSBeacon& beacon() noexcept;

    /// Returns a read-only reference to the onboard EmergencyLifeSupportUnit.
    const EmergencyLifeSupportUnit& lifeSupport() const noexcept;

    /// Returns a mutable reference to the onboard EmergencyLifeSupportUnit.
    EmergencyLifeSupportUnit& lifeSupport() noexcept;

protected:
    // [Unit III] Containership (has-a composition) rather than inheritance
    GPSBeacon beacon_;
    EmergencyLifeSupportUnit lifeSupport_;
    double fuelLitres_;
};

}  // namespace Logistics
}  // namespace ReliefOps

#endif  // RELIEFOPS_LOGISTICS_VEHICLES_RELIEFVEHICLE_HPP
