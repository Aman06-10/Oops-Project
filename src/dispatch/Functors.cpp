#include "reliefops/dispatch/Functors.hpp"

namespace ReliefOps {
namespace Dispatch {

bool UrgentMedicalFirst::operator()(const DispatchRequest& a,
                                      const DispatchRequest& b) const noexcept {
    if (a.triage != b.triage) {
        return static_cast<int>(a.triage) < static_cast<int>(b.triage);
    }
    if (a.casualties != b.casualties) {
        return a.casualties < b.casualties;
    }
    if (a.requestedAt != b.requestedAt) {
        return a.requestedAt > b.requestedAt;  // smaller timestamp = older = higher priority
    }
    return a.id > b.id;
}

bool HeaviestPayloadFirst::operator()(const DispatchRequest& a,
                                        const DispatchRequest& b) const noexcept {
    return estimatedMassKg(a) < estimatedMassKg(b);
}

bool HeaviestPayloadFirst::operator()(const Inventory::ReliefCargo& a,
                                        const Inventory::ReliefCargo& b) const noexcept {
    return a.totalMassKg() < b.totalMassKg();
}

bool HeaviestPayloadFirst::operator()(const Logistics::ReliefVehicle* a,
                                        const Logistics::ReliefVehicle* b) const noexcept {
    const double massA = (a != nullptr) ? a->loadedKg() : 0.0;
    const double massB = (b != nullptr) ? b->loadedKg() : 0.0;
    return massA < massB;
}

}  // namespace Dispatch
}  // namespace ReliefOps
