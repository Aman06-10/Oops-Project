#include "reliefops/logistics/components/EmergencyLifeSupportUnit.hpp"

#include <algorithm>
#include <stdexcept>

namespace ReliefOps {
namespace Logistics {

EmergencyLifeSupportUnit::EmergencyLifeSupportUnit(double oxygenLitres, int patientSlots)
    : oxygenLitres_(oxygenLitres), patientSlots_(patientSlots) {
    if (oxygenLitres_ < 0.0) {
        throw std::invalid_argument("oxygenLitres must be non-negative");
    }
    if (patientSlots_ < 0) {
        throw std::invalid_argument("patientSlots must be non-negative");
    }
}

double EmergencyLifeSupportUnit::oxygenLitres() const noexcept {
    return oxygenLitres_;
}

int EmergencyLifeSupportUnit::patientSlots() const noexcept {
    return patientSlots_;
}

bool EmergencyLifeSupportUnit::isOperational() const noexcept {
    return oxygenLitres_ > 0.0 && patientSlots_ > 0;
}

void EmergencyLifeSupportUnit::consume(double hours) {
    if (hours < 0.0) {
        throw std::invalid_argument("consume hours must be non-negative");
    }
    const double kLitresPerHour = 25.0;
    oxygenLitres_ = std::max(0.0, oxygenLitres_ - hours * kLitresPerHour);
}

void EmergencyLifeSupportUnit::refillOxygen(double litres) {
    if (litres < 0.0) {
        throw std::invalid_argument("refillOxygen litres must be non-negative");
    }
    oxygenLitres_ += litres;
}

}  // namespace Logistics
}  // namespace ReliefOps
