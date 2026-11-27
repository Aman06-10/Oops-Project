#ifndef RELIEFOPS_INVENTORY_RELIEFCARGO_HPP
#define RELIEFOPS_INVENTORY_RELIEFCARGO_HPP

#include "reliefops/core/Types.hpp"

#include <iosfwd>
#include <string>

namespace ReliefOps {
namespace Inventory {

// [Unit II] Abstract Data Type (ADT) encapsulating relief cargo with validated invariants
/// Represents an identifiable lot of emergency relief supplies with mass and triage metadata.
class ReliefCargo {
public:
    /// Default constructor creating an unassigned cargo slot.
    ReliefCargo();

    /// Constructs a validated ReliefCargo item.
    ReliefCargo(std::string manifestId,
                int batchNo,
                SupplyType type,
                int quantity,
                double unitMassKg,
                TriageLevel triage);

    /// Returns the cargo manifest identifier.
    const std::string& manifestId() const noexcept;

    /// Returns the cargo batch number.
    int batchNo() const noexcept;

    /// Returns the supply category.
    SupplyType type() const noexcept;

    // [Unit I] Return-by-reference accessor (non-const and const overloads)
    /// Returns a mutable reference to the unit quantity.
    int& quantity() noexcept;

    /// Returns the unit quantity by value.
    int quantity() const noexcept;

    /// Returns the mass of a single unit in kilograms.
    double unitMassKg() const noexcept;

    /// Returns the triage priority level.
    TriageLevel triage() const noexcept;

    /// Computes total cargo mass (quantity * unitMassKg) in kilograms.
    double totalMassKg() const noexcept;

    /// Sets the manifest identifier (must not be empty).
    void setManifestId(const std::string& id);

    /// Sets the batch number (must be >= 0).
    void setBatchNo(int batchNo);

    /// Sets the supply category.
    void setType(SupplyType type) noexcept;

    /// Sets the unit quantity (must be >= 0).
    void setQuantity(int qty);

    /// Sets the single-unit mass in kg (must be >= 0.0).
    void setUnitMassKg(double massKg);

    /// Sets the triage level.
    void setTriage(TriageLevel triage) noexcept;

    // [Unit II] Operator== detects duplicate cargo by manifestId AND batchNo
    /// Compares two cargo records by manifest identity and batch number.
    bool operator==(const ReliefCargo& other) const noexcept;

    /// Returns true if manifest identity or batch number differs.
    bool operator!=(const ReliefCargo& other) const noexcept;

    // [Unit II] Stream insertion and extraction operators matching seed_inventory.txt
    /// Writes a single space-separated cargo record line to an output stream.
    friend std::ostream& operator<<(std::ostream& os, const ReliefCargo& cargo);

    /// Reads and validates a single cargo record line from an input stream, setting failbit on error.
    friend std::istream& operator>>(std::istream& is, ReliefCargo& cargo);

    // [Unit I] Friend class authorized to override triage priority directly
    friend class ::ReliefOps::IncidentCommander;

private:
    std::string manifestId_;
    int batchNo_;
    SupplyType type_;
    int quantity_;
    double unitMassKg_;
    TriageLevel triage_;
};

}  // namespace Inventory
}  // namespace ReliefOps

#endif  // RELIEFOPS_INVENTORY_RELIEFCARGO_HPP
