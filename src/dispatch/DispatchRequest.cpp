#include "reliefops/dispatch/DispatchRequest.hpp"

namespace ReliefOps {
namespace Dispatch {

namespace {

double nominalUnitMassKg(SupplyType type) noexcept {
    switch (type) {
        case SupplyType::RationKit:
            return 4.5;
        case SupplyType::TraumaMedicine:
            return 1.5;
        case SupplyType::WaterTank:
            return 25.0;
        case SupplyType::ThermalBlanket:
            return 1.8;
    }
    return 1.0;
}

}  // namespace

double estimatedMassKg(const DispatchRequest& req) noexcept {
    if (req.units <= 0) {
        return 0.0;
    }
    return static_cast<double>(req.units) * nominalUnitMassKg(req.need);
}

bool operator==(const DispatchRequest& a, const DispatchRequest& b) noexcept {
    return a.id == b.id && a.triage == b.triage && a.casualties == b.casualties &&
           a.requestedAt == b.requestedAt && a.need == b.need && a.units == b.units;
}

}  // namespace Dispatch
}  // namespace ReliefOps
