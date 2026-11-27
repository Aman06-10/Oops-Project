#ifndef RELIEFOPS_DISPATCH_FUNCTORS_HPP
#define RELIEFOPS_DISPATCH_FUNCTORS_HPP

#include "reliefops/dispatch/DispatchRequest.hpp"
#include "reliefops/inventory/ReliefCargo.hpp"
#include "reliefops/logistics/vehicles/ReliefVehicle.hpp"

namespace ReliefOps {
namespace Dispatch {

// [Unit IV] Function objects (functors) for priority heap and STL algorithms

/// Heap comparator prioritizing higher triage, then higher casualties, then older timestamps.
/// Returns true when 'a' has lower priority than 'b' (so 'b' rises to the top of the heap).
struct UrgentMedicalFirst {
    /// Compares two DispatchRequest objects by triage severity, casualties, and request age.
    bool operator()(const DispatchRequest& a, const DispatchRequest& b) const noexcept;
};

/// Comparator prioritizing heavier payloads (higher estimated or loaded mass rises to heap top).
struct HeaviestPayloadFirst {
    /// Compares two DispatchRequest objects by estimated payload mass.
    bool operator()(const DispatchRequest& a, const DispatchRequest& b) const noexcept;

    /// Compares two ReliefCargo lots by total mass.
    bool operator()(const Inventory::ReliefCargo& a,
                    const Inventory::ReliefCargo& b) const noexcept;

    /// Compares two ReliefVehicle pointers by currently loaded payload mass.
    bool operator()(const Logistics::ReliefVehicle* a,
                    const Logistics::ReliefVehicle* b) const noexcept;
};

}  // namespace Dispatch
}  // namespace ReliefOps

#endif  // RELIEFOPS_DISPATCH_FUNCTORS_HPP
