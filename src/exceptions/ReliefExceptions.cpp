#include "reliefops/exceptions/ReliefExceptions.hpp"

#include <sstream>

namespace ReliefOps {
namespace Exceptions {

namespace {

std::string formatOverweight(double attemptedKg, double limitKg) {
    std::ostringstream oss;
    oss << "Cargo overweight: attempted " << attemptedKg << " kg exceeds limit " << limitKg
        << " kg";
    return oss.str();
}

std::string formatFuel(double requiredL, double availableL) {
    std::ostringstream oss;
    oss << "Fuel depletion: requires " << requiredL << " L, available " << availableL << " L";
    return oss.str();
}

std::string formatCorridor(const std::string& corridorId, double damageLevel) {
    std::ostringstream oss;
    oss << "Damaged corridor '" << corridorId << "' unusable (damage=" << damageLevel << ")";
    return oss.str();
}

std::string formatShortage(SupplyType type, int requested, int available) {
    std::ostringstream oss;
    oss << "Inventory shortage for " << toString(type) << ": requested " << requested
        << ", available " << available;
    return oss.str();
}

std::string formatPersistence(const std::string& path, const std::string& reason) {
    std::ostringstream oss;
    oss << "Persistence error on '" << path << "': " << reason;
    return oss.str();
}

}  // namespace

ReliefOpsException::ReliefOpsException(const std::string& message)
    : std::runtime_error(message) {}

ReliefOpsException::~ReliefOpsException() noexcept {}

CargoOverweightException::CargoOverweightException(double attemptedKg, double limitKg)
    : ReliefOpsException(formatOverweight(attemptedKg, limitKg)),
      attemptedKg_(attemptedKg),
      limitKg_(limitKg) {}

CargoOverweightException::~CargoOverweightException() noexcept {}

double CargoOverweightException::attemptedKg() const noexcept {
    return attemptedKg_;
}

double CargoOverweightException::limitKg() const noexcept {
    return limitKg_;
}

FuelDepletionException::FuelDepletionException(double requiredL, double availableL)
    : ReliefOpsException(formatFuel(requiredL, availableL)),
      requiredL_(requiredL),
      availableL_(availableL) {}

FuelDepletionException::~FuelDepletionException() noexcept {}

double FuelDepletionException::requiredL() const noexcept {
    return requiredL_;
}

double FuelDepletionException::availableL() const noexcept {
    return availableL_;
}

DamagedCorridorException::DamagedCorridorException(const std::string& corridorId,
                                                   double damageLevel)
    : ReliefOpsException(formatCorridor(corridorId, damageLevel)),
      corridorId_(corridorId),
      damageLevel_(damageLevel) {}

DamagedCorridorException::~DamagedCorridorException() noexcept {}

const std::string& DamagedCorridorException::corridorId() const noexcept {
    return corridorId_;
}

double DamagedCorridorException::damageLevel() const noexcept {
    return damageLevel_;
}

InventoryShortageException::InventoryShortageException(SupplyType type,
                                                       int requested,
                                                       int available)
    : ReliefOpsException(formatShortage(type, requested, available)),
      type_(type),
      requested_(requested),
      available_(available) {}

InventoryShortageException::~InventoryShortageException() noexcept {}

SupplyType InventoryShortageException::supplyType() const noexcept {
    return type_;
}

int InventoryShortageException::requested() const noexcept {
    return requested_;
}

int InventoryShortageException::available() const noexcept {
    return available_;
}

PersistenceException::PersistenceException(const std::string& path, const std::string& reason)
    : ReliefOpsException(formatPersistence(path, reason)), path_(path), reason_(reason) {}

PersistenceException::~PersistenceException() noexcept {}

const std::string& PersistenceException::path() const noexcept {
    return path_;
}

const std::string& PersistenceException::reason() const noexcept {
    return reason_;
}

}  // namespace Exceptions
}  // namespace ReliefOps
