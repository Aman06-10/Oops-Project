#ifndef RELIEFOPS_INVENTORY_SUPPLYALLOCATOR_HPP
#define RELIEFOPS_INVENTORY_SUPPLYALLOCATOR_HPP

#include "reliefops/core/Types.hpp"
#include "reliefops/inventory/DistributionDepot.hpp"
#include "reliefops/inventory/ReliefCargo.hpp"

namespace ReliefOps {
namespace Inventory {

/// Mission sizing parameters constrained by cargo bay volume and payload limit.
struct VolumeMission {
    double volumeM3;
    double maxKg;
};

/// Mission sizing parameters driven by medical triage severity and casualty count.
struct TriageMission {
    TriageLevel level;
    int casualties;
};

// [Unit I] Function overloading and call-by-reference semantics
/// Allocates emergency supplies from a depot using overloaded mission criteria.
class SupplyAllocator {
public:
    /// Allocates units constrained by mission volume (m^3) and payload limit (kg).
    static int allocate(DistributionDepot& depot, SupplyType type, const VolumeMission& mission);

    /// Allocates units scaled by casualty count and triage severity (Critical > Urgent > Routine).
    static int allocate(DistributionDepot& depot, SupplyType type, const TriageMission& mission);

    /// Allocates up to an explicit unit count from the depot.
    static int allocate(DistributionDepot& depot, SupplyType type, int units);

    // [Unit I] Call-by-reference mutator incrementing cargo quantity in place
    /// Restocks a ReliefCargo item in place by reference.
    static void restock(ReliefCargo& cargo, int qty);
};

}  // namespace Inventory
}  // namespace ReliefOps

#endif  // RELIEFOPS_INVENTORY_SUPPLYALLOCATOR_HPP
