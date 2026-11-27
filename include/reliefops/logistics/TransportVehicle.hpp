#ifndef RELIEFOPS_LOGISTICS_TRANSPORTVEHICLE_HPP
#define RELIEFOPS_LOGISTICS_TRANSPORTVEHICLE_HPP

#include "reliefops/core/Types.hpp"
#include "reliefops/inventory/ReliefCargo.hpp"

#include <cstddef>
#include <iosfwd>
#include <string>

namespace ReliefOps {
namespace Logistics {

// [Unit II] Dynamic memory ownership (raw ReliefCargo*), Rule of 3/5, static counters, operators
/// Data-layer transport vehicle managing a dynamically allocated manifest of ReliefCargo items.
class TransportVehicle {
public:
    /// Constructs a TransportVehicle with dynamic manifest slots and maximum payload capacity (kg).
    TransportVehicle(std::string id, std::size_t slots, double maxKg);

    // [Unit II] Copy constructor (deep copy)
    /// Deep-copies another vehicle's dynamic cargo manifest.
    TransportVehicle(const TransportVehicle& other);

    // [Unit II] Move constructor (noexcept)
    /// Transfers manifest ownership from a temporary vehicle without reallocating.
    TransportVehicle(TransportVehicle&& other) noexcept;

    // [Unit II] Copy-and-swap assignment operator (strong exception guarantee)
    /// Assigns another vehicle's state using the copy-and-swap idiom.
    TransportVehicle& operator=(TransportVehicle other);

    // [Unit II] Virtual destructor freeing dynamic manifest array
    /// Releases the dynamic manifest array and decrements the operational vehicle counter.
    virtual ~TransportVehicle();

    /// Swaps all members with another TransportVehicle without throwing.
    void swap(TransportVehicle& other) noexcept;

    /// Returns the vehicle identifier.
    const std::string& id() const noexcept;

    /// Returns the number of cargo items currently loaded on the manifest.
    std::size_t count() const noexcept;

    /// Returns the allocated manifest array capacity.
    std::size_t capacity() const noexcept;

    /// Returns the maximum payload capacity in kilograms.
    double maxPayloadKg() const noexcept;

    /// Returns the total mass currently loaded in kilograms.
    double loadedKg() const noexcept;

    /// Returns a const reference to the cargo item at index; throws std::out_of_range if invalid.
    const Inventory::ReliefCargo& at(std::size_t index) const;

    /// Returns a mutable reference to the cargo item at index; throws std::out_of_range if invalid.
    Inventory::ReliefCargo& at(std::size_t index);

    // [Unit II] Operator+= loads cargo (throws CargoOverweightException, grows capacity if full)
    /// Loads a cargo lot onto the manifest, growing storage if needed or throwing on overweight.
    TransportVehicle& operator+=(const Inventory::ReliefCargo& cargo);

    // [Unit II] Operator-= unloads cargo matching manifest identity and batch number
    /// Unloads a cargo lot matching manifestId and batchNo; throws if not found.
    TransportVehicle& operator-=(const Inventory::ReliefCargo& cargo);

    /// Compares two vehicles by identifier and exact manifest contents.
    bool operator==(const TransportVehicle& other) const noexcept;

    /// Returns true if vehicles differ in identifier or manifest contents.
    bool operator!=(const TransportVehicle& other) const noexcept;

    /// Prints a formatted manifest table to an output stream.
    friend std::ostream& operator<<(std::ostream& os, const TransportVehicle& vehicle);

    /// Reads cargo manifest entries from an input stream into the vehicle.
    friend std::istream& operator>>(std::istream& is, TransportVehicle& vehicle);

    // [Unit II] Static members tracking live fleet count and cumulative dispatched tonnage
    /// Returns the number of currently live TransportVehicle instances.
    static int operationalCount() noexcept;

    /// Returns cumulative mass dispatched across all vehicles in metric tonnes.
    static double totalDispatchedTonnes() noexcept;

    // [Unit I] Friend class authorized to override maxPayloadKg_ directly
    friend class ::ReliefOps::IncidentCommander;

protected:
    /// Records a completed dispatch of kg mass into the static dispatched-tonnes counter.
    void recordDispatch(double kg) noexcept;

private:
    std::string id_;
    Inventory::ReliefCargo* manifest_;
    std::size_t capacity_;
    std::size_t count_;
    double maxPayloadKg_;
    double loadedKg_;

    static int s_operational;
    static double s_dispatchedTonnes;
};

}  // namespace Logistics
}  // namespace ReliefOps

#endif  // RELIEFOPS_LOGISTICS_TRANSPORTVEHICLE_HPP
