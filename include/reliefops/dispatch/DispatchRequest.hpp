#ifndef RELIEFOPS_DISPATCH_DISPATCHREQUEST_HPP
#define RELIEFOPS_DISPATCH_DISPATCHREQUEST_HPP

#include "reliefops/core/Types.hpp"

#include <cstdint>
#include <string>

namespace ReliefOps {
namespace Dispatch {

// [Unit IV] Dispatch request record queued in PriorityDispatchQueue
/// Represents an incoming field request for emergency relief supplies.
struct DispatchRequest {
    std::string id;
    TriageLevel triage;
    int casualties;
    std::uint32_t requestedAt;
    GeoPoint location;
    SupplyType need;
    int units;
};

/// Estimates total payload mass in kg for a DispatchRequest based on standard unit masses.
double estimatedMassKg(const DispatchRequest& req) noexcept;

/// Returns true if two DispatchRequest records match across all identifying fields.
bool operator==(const DispatchRequest& a, const DispatchRequest& b) noexcept;

}  // namespace Dispatch
}  // namespace ReliefOps

#endif  // RELIEFOPS_DISPATCH_DISPATCHREQUEST_HPP
