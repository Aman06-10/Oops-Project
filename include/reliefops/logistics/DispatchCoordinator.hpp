#ifndef RELIEFOPS_LOGISTICS_DISPATCHCOORDINATOR_HPP
#define RELIEFOPS_LOGISTICS_DISPATCHCOORDINATOR_HPP

#include "reliefops/exceptions/ReliefExceptions.hpp"
#include "reliefops/inventory/DistributionDepot.hpp"
#include "reliefops/logistics/Corridor.hpp"
#include "reliefops/logistics/vehicles/ReliefVehicle.hpp"

#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace ReliefOps {
namespace Logistics {

/// Pairs a vehicle identifier and kind with its route evaluation result.
struct VehicleEvaluationEntry {
    std::string vehicleId;
    std::string vehicleKind;
    RouteEvaluation evaluation;
};

// [Unit III] Owns raw ReliefVehicle* fleet to demonstrate virtual destructor polymorphism
/// Coordinates fleet registration, polymorphic route evaluation, depot links, and dispatch.
class DispatchCoordinator {
public:
    /// Constructs an empty DispatchCoordinator.
    DispatchCoordinator();

    // Non-copyable ownership of raw ReliefVehicle* fleet
    DispatchCoordinator(const DispatchCoordinator&) = delete;
    DispatchCoordinator& operator=(const DispatchCoordinator&) = delete;

    /// Deletes every registered ReliefVehicle* polymorphically.
    ~DispatchCoordinator();

    /// Registers and takes ownership of a heap-allocated ReliefVehicle*.
    void registerVehicle(ReliefVehicle* vehicle);

    /// Links a non-owned DistributionDepot for supply staging.
    void linkDepot(Inventory::DistributionDepot* depot);

    /// Returns the number of vehicles currently in the fleet.
    std::size_t fleetSize() const noexcept;

    /// Returns read-only access to the registered fleet pointers.
    const std::vector<ReliefVehicle*>& fleet() const noexcept;

    /// Returns read-only access to linked depots.
    const std::vector<Inventory::DistributionDepot*>& depots() const noexcept;

    // [Unit III] Polymorphic calls through base ReliefVehicle* pointers
    /// Evaluates every vehicle in the fleet against a corridor, safely capturing damage failures.
    std::vector<VehicleEvaluationEntry> evaluateAll(const Corridor& corridor) const;

    /// Pops the highest-priority request from a dispatch queue and dispatches a feasible vehicle.
    template <typename QueueT>
    ReliefVehicle* assignNext(QueueT& queue, const Corridor& corridor) {
        if (queue.empty()) {
            return nullptr;
        }
        const typename QueueT::value_type request = queue.top();

        for (std::size_t i = 0; i < fleet_.size(); ++i) {
            ReliefVehicle* vehicle = fleet_[i];
            try {
                const RouteEvaluation eval = vehicle->evaluateRoute(corridor);
                if (!eval.feasible || vehicle->fuelLitres() < eval.fuelNeeded) {
                    continue;
                }
                if (!depots_.empty() && request.units > 0) {
                    Inventory::DistributionDepot* chosenDepot = nullptr;
                    for (std::size_t d = 0; d < depots_.size(); ++d) {
                        if (depots_[d]->availableUnits(request.need) >= request.units) {
                            chosenDepot = depots_[d];
                            break;
                        }
                    }
                    if (chosenDepot != nullptr) {
                        const Inventory::ReliefCargo& stock = chosenDepot->stockOf(request.need);
                        Inventory::ReliefCargo lot(request.id, stock.batchNo(), request.need,
                                                   request.units, stock.unitMassKg(),
                                                   request.triage);
                        if (vehicle->loadedKg() + lot.totalMassKg() <= vehicle->maxPayloadKg()) {
                            *chosenDepot -= lot;
                            try {
                                *vehicle += lot;
                            } catch (...) {
                                *chosenDepot += lot;
                                continue;
                            }
                        }
                    }
                }
                vehicle->dispatch(corridor);
                queue.pop();
                return vehicle;
            } catch (const Exceptions::ReliefOpsException&) {
                continue;
            }
        }
        return nullptr;
    }

private:
    std::vector<ReliefVehicle*> fleet_;
    std::vector<Inventory::DistributionDepot*> depots_;
};

}  // namespace Logistics
}  // namespace ReliefOps

#endif  // RELIEFOPS_LOGISTICS_DISPATCHCOORDINATOR_HPP
