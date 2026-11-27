#ifndef RELIEFOPS_INVENTORY_DISTRIBUTIONDEPOT_HPP
#define RELIEFOPS_INVENTORY_DISTRIBUTIONDEPOT_HPP

#include "reliefops/core/Types.hpp"
#include "reliefops/inventory/ReliefCargo.hpp"

#include <iosfwd>
#include <string>
#include <unordered_map>

namespace ReliefOps {
namespace Inventory {

// [Unit II] Encapsulated depot inventory using std::unordered_map with EnumHash
/// Stores and tracks emergency relief supplies at a physical distribution hub.
class DistributionDepot {
public:
    /// Constructs a DistributionDepot with a name and geographic location.
    DistributionDepot(std::string name, GeoPoint location);

    /// Returns the depot's name.
    const std::string& name() const noexcept;

    /// Returns the depot's geographic coordinates.
    GeoPoint location() const noexcept;

    /// Returns true if the depot holds an entry for the given supply type.
    bool hasStock(SupplyType type) const noexcept;

    /// Returns the available unit count for a given supply type (0 if absent).
    int availableUnits(SupplyType type) const noexcept;

    /// Returns total cargo mass currently stored across all supply types (kg).
    double totalMassKg() const noexcept;

    // [Unit I] Return-by-reference stock accessors
    /// Returns a mutable reference to the ReliefCargo record for a supply type; throws if absent.
    ReliefCargo& stockOf(SupplyType type);

    /// Returns a const reference to the ReliefCargo record for a supply type; throws if absent.
    const ReliefCargo& stockOf(SupplyType type) const;

    /// Returns a read-only view of the underlying stock map.
    const std::unordered_map<SupplyType, ReliefCargo, EnumHash>& stockMap() const noexcept;

    // [Unit II] Operator+= restocks supply inventory (strong exception guarantee)
    /// Adds cargo quantity to the depot's stock for that supply type.
    DistributionDepot& operator+=(const ReliefCargo& cargo);

    // [Unit II] Operator-= deducts inventory on dispatch; throws InventoryShortageException if short
    /// Deducts cargo quantity from depot stock; throws InventoryShortageException if insufficient.
    DistributionDepot& operator-=(const ReliefCargo& cargo);

    /// Prints a readable summary of the depot's inventory to an output stream.
    friend std::ostream& operator<<(std::ostream& os, const DistributionDepot& depot);

    /// Reads cargo records from a stream until EOF and restocks the depot.
    friend std::istream& operator>>(std::istream& is, DistributionDepot& depot);

    // [Unit I] Friend class authorized to requisition directly from private stock_
    friend class ::ReliefOps::IncidentCommander;

private:
    std::string name_;
    GeoPoint location_;
    std::unordered_map<SupplyType, ReliefCargo, EnumHash> stock_;
};

}  // namespace Inventory
}  // namespace ReliefOps

#endif  // RELIEFOPS_INVENTORY_DISTRIBUTIONDEPOT_HPP
