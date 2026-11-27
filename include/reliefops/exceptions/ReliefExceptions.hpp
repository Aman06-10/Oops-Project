#ifndef RELIEFOPS_EXCEPTIONS_RELIEFEXCEPTIONS_HPP
#define RELIEFOPS_EXCEPTIONS_RELIEFEXCEPTIONS_HPP

#include "reliefops/core/Types.hpp"

#include <stdexcept>
#include <string>

namespace ReliefOps {
namespace Exceptions {

// [Unit IV] Custom exception hierarchy deriving from std::runtime_error -> std::exception
/// Base exception for all Emergency Relief Logistics Hub domain failures.
class ReliefOpsException : public std::runtime_error {
public:
    /// Constructs a ReliefOpsException with a descriptive error message.
    explicit ReliefOpsException(const std::string& message);

    /// Virtual destructor.
    ~ReliefOpsException() noexcept override;
};

/// Thrown when loading cargo would exceed a vehicle's maximum payload limit.
class CargoOverweightException : public ReliefOpsException {
public:
    /// Constructs a CargoOverweightException with attempted and limit masses in kg.
    CargoOverweightException(double attemptedKg, double limitKg);

    /// Virtual destructor.
    ~CargoOverweightException() noexcept override;

    /// Returns the attempted total payload mass in kg.
    double attemptedKg() const noexcept;

    /// Returns the maximum permitted payload mass in kg.
    double limitKg() const noexcept;

private:
    double attemptedKg_;
    double limitKg_;
};

/// Thrown when a vehicle lacks sufficient fuel to complete a corridor dispatch.
class FuelDepletionException : public ReliefOpsException {
public:
    /// Constructs a FuelDepletionException with required and available fuel in litres.
    FuelDepletionException(double requiredL, double availableL);

    /// Virtual destructor.
    ~FuelDepletionException() noexcept override;

    /// Returns the fuel required for the route in litres.
    double requiredL() const noexcept;

    /// Returns the fuel currently available in litres.
    double availableL() const noexcept;

private:
    double requiredL_;
    double availableL_;
};

/// Thrown when a ground or amphibious corridor is collapsed or severely damaged.
class DamagedCorridorException : public ReliefOpsException {
public:
    /// Constructs a DamagedCorridorException with corridor ID and normalized damage level.
    DamagedCorridorException(const std::string& corridorId, double damageLevel);

    /// Virtual destructor.
    ~DamagedCorridorException() noexcept override;

    /// Returns the identifier of the obstructed corridor.
    const std::string& corridorId() const noexcept;

    /// Returns the corridor's normalized damage level in [0.0, 1.0].
    double damageLevel() const noexcept;

private:
    std::string corridorId_;
    double damageLevel_;
};

/// Thrown when a depot cannot satisfy a supply deduction or allocation request.
class InventoryShortageException : public ReliefOpsException {
public:
    /// Constructs an InventoryShortageException with supply type, requested units, and available units.
    InventoryShortageException(SupplyType type, int requested, int available);

    /// Virtual destructor.
    ~InventoryShortageException() noexcept override;

    /// Returns the requested supply type.
    SupplyType supplyType() const noexcept;

    /// Returns the requested unit count.
    int requested() const noexcept;

    /// Returns the available unit count at the depot.
    int available() const noexcept;

private:
    SupplyType type_;
    int requested_;
    int available_;
};

/// Thrown when atomic binary persistence or record verification fails.
class PersistenceException : public ReliefOpsException {
public:
    /// Constructs a PersistenceException with file path and failure reason.
    PersistenceException(const std::string& path, const std::string& reason);

    /// Virtual destructor.
    ~PersistenceException() noexcept override;

    /// Returns the target file path.
    const std::string& path() const noexcept;

    /// Returns the diagnostic failure reason.
    const std::string& reason() const noexcept;

private:
    std::string path_;
    std::string reason_;
};

}  // namespace Exceptions
}  // namespace ReliefOps

#endif  // RELIEFOPS_EXCEPTIONS_RELIEFEXCEPTIONS_HPP
