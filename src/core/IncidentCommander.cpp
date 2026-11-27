#include "reliefops/core/IncidentCommander.hpp"

#include "reliefops/exceptions/ReliefExceptions.hpp"
#include "reliefops/inventory/DistributionDepot.hpp"
#include "reliefops/inventory/ReliefCargo.hpp"
#include "reliefops/logistics/TransportVehicle.hpp"

#include <stdexcept>
#include <utility>

namespace ReliefOps {

IncidentCommander::IncidentCommander(std::string callsign) : callsign_(std::move(callsign)) {
    if (callsign_.empty()) {
        throw std::invalid_argument("IncidentCommander callsign must not be empty");
    }
}

const std::string& IncidentCommander::callsign() const noexcept {
    return callsign_;
}

void IncidentCommander::forceTriage(Inventory::ReliefCargo& cargo, TriageLevel newLevel) const {
    // [Unit I] Direct private access granted via friend class declaration
    cargo.triage_ = newLevel;
}

void IncidentCommander::overridePayloadLimit(Logistics::TransportVehicle& vehicle,
                                             double newMaxKg) const {
    if (newMaxKg < 0.0) {
        throw std::invalid_argument("Payload override must be non-negative");
    }
    // [Unit I] Direct private access granted via friend class declaration
    vehicle.maxPayloadKg_ = newMaxKg;
}

void IncidentCommander::requisition(Inventory::DistributionDepot& depot,
                                    SupplyType type,
                                    int qty) const {
    if (qty < 0) {
        throw std::invalid_argument("Requisition quantity must be non-negative");
    }
    // [Unit I] Direct private access to DistributionDepot::stock_ via friend class
    const std::unordered_map<SupplyType, Inventory::ReliefCargo, EnumHash>::iterator it =
        depot.stock_.find(type);
    const int available = (it == depot.stock_.end()) ? 0 : it->second.quantity();
    if (qty > available) {
        throw Exceptions::InventoryShortageException(type, qty, available);
    }
    if (qty > 0) {
        it->second.setQuantity(available - qty);
    }
}

}  // namespace ReliefOps
