#include "reliefops/logistics/DispatchCoordinator.hpp"

#include <stdexcept>

namespace ReliefOps {
namespace Logistics {

DispatchCoordinator::DispatchCoordinator() : fleet_(), depots_() {}

DispatchCoordinator::~DispatchCoordinator() {
    // [Unit III] Virtual destructor invoked through base ReliefVehicle* pointers
    for (std::size_t i = 0; i < fleet_.size(); ++i) {
        delete fleet_[i];
        fleet_[i] = nullptr;
    }
    fleet_.clear();
}

void DispatchCoordinator::registerVehicle(ReliefVehicle* vehicle) {
    if (vehicle == nullptr) {
        throw std::invalid_argument("Cannot register null ReliefVehicle*");
    }
    fleet_.push_back(vehicle);
}

void DispatchCoordinator::linkDepot(Inventory::DistributionDepot* depot) {
    if (depot == nullptr) {
        throw std::invalid_argument("Cannot link null DistributionDepot*");
    }
    depots_.push_back(depot);
}

std::size_t DispatchCoordinator::fleetSize() const noexcept {
    return fleet_.size();
}

const std::vector<ReliefVehicle*>& DispatchCoordinator::fleet() const noexcept {
    return fleet_;
}

const std::vector<Inventory::DistributionDepot*>& DispatchCoordinator::depots() const noexcept {
    return depots_;
}

std::vector<VehicleEvaluationEntry> DispatchCoordinator::evaluateAll(
    const Corridor& corridor) const {
    std::vector<VehicleEvaluationEntry> results;
    results.reserve(fleet_.size());

    for (std::size_t i = 0; i < fleet_.size(); ++i) {
        const ReliefVehicle* vehicle = fleet_[i];
        VehicleEvaluationEntry entry;
        entry.vehicleId = vehicle->id();
        entry.vehicleKind = vehicle->kind();
        try {
            entry.evaluation = vehicle->evaluateRoute(corridor);
        } catch (const Exceptions::DamagedCorridorException& ex) {
            entry.evaluation =
                RouteEvaluation{false, corridor.lengthKm(), 0.0,
                                corridor.lengthKm() * vehicle->fuelBurnPerKm(), ex.what()};
        }
        results.push_back(entry);
    }

    return results;
}

}  // namespace Logistics
}  // namespace ReliefOps
