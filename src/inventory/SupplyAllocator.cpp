#include "reliefops/inventory/SupplyAllocator.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace ReliefOps {
namespace Inventory {

namespace {

int deductAvailable(DistributionDepot& depot, SupplyType type, int desiredUnits) {
    if (desiredUnits <= 0 || !depot.hasStock(type)) {
        return 0;
    }
    const int available = depot.availableUnits(type);
    const int allocated = std::min(desiredUnits, available);
    if (allocated <= 0) {
        return 0;
    }
    const ReliefCargo& current = depot.stockOf(type);
    ReliefCargo deduction("ALLOC", current.batchNo(), type, allocated, current.unitMassKg(),
                          current.triage());
    depot -= deduction;
    return allocated;
}

int triageMultiplier(TriageLevel level) noexcept {
    switch (level) {
        case TriageLevel::Routine:
            return 1;
        case TriageLevel::Urgent:
            return 2;
        case TriageLevel::Critical:
            return 4;
    }
    return 1;
}

}  // namespace

int SupplyAllocator::allocate(DistributionDepot& depot,
                              SupplyType type,
                              const VolumeMission& mission) {
    if (mission.volumeM3 <= 0.0 || mission.maxKg <= 0.0 || !depot.hasStock(type)) {
        return 0;
    }
    const ReliefCargo& stock = depot.stockOf(type);
    const double unitMass = stock.unitMassKg() > 0.0 ? stock.unitMassKg() : 1.0;
    const double kUnitsPerCubicMeter = 20.0;  // 0.05 m^3 average relief crate volume

    const int maxByMass = static_cast<int>(std::floor(mission.maxKg / unitMass));
    const int maxByVolume = static_cast<int>(std::floor(mission.volumeM3 * kUnitsPerCubicMeter));
    const int target = std::min(maxByMass, maxByVolume);

    return deductAvailable(depot, type, target);
}

int SupplyAllocator::allocate(DistributionDepot& depot,
                              SupplyType type,
                              const TriageMission& mission) {
    if (mission.casualties <= 0 || !depot.hasStock(type)) {
        return 0;
    }
    const int target = mission.casualties * triageMultiplier(mission.level);
    return deductAvailable(depot, type, target);
}

int SupplyAllocator::allocate(DistributionDepot& depot, SupplyType type, int units) {
    if (units <= 0) {
        return 0;
    }
    return deductAvailable(depot, type, units);
}

void SupplyAllocator::restock(ReliefCargo& cargo, int qty) {
    if (qty < 0) {
        throw std::invalid_argument("restock quantity must be non-negative");
    }
    cargo.quantity() += qty;
}

}  // namespace Inventory
}  // namespace ReliefOps
