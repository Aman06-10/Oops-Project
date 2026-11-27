#ifndef RELIEFOPS_CORE_INCIDENTCOMMANDER_HPP
#define RELIEFOPS_CORE_INCIDENTCOMMANDER_HPP

#include "reliefops/core/Types.hpp"

#include <string>

namespace ReliefOps {

namespace Inventory {
class ReliefCargo;
class DistributionDepot;
}  // namespace Inventory

namespace Logistics {
class TransportVehicle;
}  // namespace Logistics

// [Unit I] Friend class exercising privileged overrides across encapsulated relief entities
/// Incident commander authorized to perform emergency triage, payload, and stock overrides.
class IncidentCommander {
public:
    /// Constructs an IncidentCommander with the specified operational callsign.
    explicit IncidentCommander(std::string callsign);

    /// Returns the commander's callsign.
    const std::string& callsign() const noexcept;

    /// Forces a cargo lot's triage priority directly via friend access.
    void forceTriage(Inventory::ReliefCargo& cargo, TriageLevel newLevel) const;

    /// Overrides a vehicle's maximum payload capacity (kg) directly via friend access.
    void overridePayloadLimit(Logistics::TransportVehicle& vehicle, double newMaxKg) const;

    /// Requisitions supplies directly from a depot's private stock map via friend access.
    void requisition(Inventory::DistributionDepot& depot, SupplyType type, int qty) const;

private:
    std::string callsign_;
};

}  // namespace ReliefOps

#endif  // RELIEFOPS_CORE_INCIDENTCOMMANDER_HPP
