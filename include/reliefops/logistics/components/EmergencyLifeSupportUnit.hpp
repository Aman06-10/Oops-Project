#ifndef RELIEFOPS_LOGISTICS_COMPONENTS_EMERGENCYLIFESUPPORTUNIT_HPP
#define RELIEFOPS_LOGISTICS_COMPONENTS_EMERGENCYLIFESUPPORTUNIT_HPP

namespace ReliefOps {
namespace Logistics {

// [Unit III] Containership component: EmergencyLifeSupportUnit embedded inside ReliefVehicle
/// Onboard medical oxygen and patient-stabilisation subsystem carried by relief vehicles.
class EmergencyLifeSupportUnit {
public:
    /// Constructs a life-support unit with initial oxygen reserves (litres) and patient slots.
    explicit EmergencyLifeSupportUnit(double oxygenLitres = 200.0, int patientSlots = 4);

    /// Returns remaining medical oxygen in litres.
    double oxygenLitres() const noexcept;

    /// Returns the number of supported patient stabilisation bays.
    int patientSlots() const noexcept;

    /// Returns true if oxygen is available and at least one patient slot is active.
    bool isOperational() const noexcept;

    /// Consumes oxygen proportionally to mission duration in hours (25 L/hour per active unit).
    void consume(double hours);

    /// Refills medical oxygen reserves (litres must be >= 0).
    void refillOxygen(double litres);

private:
    double oxygenLitres_;
    int patientSlots_;
};

}  // namespace Logistics
}  // namespace ReliefOps

#endif  // RELIEFOPS_LOGISTICS_COMPONENTS_EMERGENCYLIFESUPPORTUNIT_HPP
