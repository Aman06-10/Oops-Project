#ifndef RELIEFOPS_LOGISTICS_VEHICLES_AMPHIBIOUSMEDICALUNIT_HPP
#define RELIEFOPS_LOGISTICS_VEHICLES_AMPHIBIOUSMEDICALUNIT_HPP

#include "reliefops/logistics/vehicles/AmphibiousCraft.hpp"
#include "reliefops/logistics/vehicles/GroundConvoy.hpp"

namespace ReliefOps {
namespace Logistics {

// [Unit III] Diamond inheritance: GroundConvoy and AmphibiousCraft share a single
// virtual ReliefVehicle base sub-object, eliminating ambiguity on id(), manifest_,
// fuelLitres_, beacon_, and lifeSupport_.
/// Dual-mode medical response unit capable of traversing both ground and flooded corridors.
class AmphibiousMedicalUnit final : public GroundConvoy, public AmphibiousCraft {
public:
    /// Constructs an AmphibiousMedicalUnit, explicitly initializing the virtual ReliefVehicle base.
    AmphibiousMedicalUnit(std::string id,
                          std::size_t slots,
                          double maxKg,
                          double fuelLitres,
                          GeoPoint startPos = GeoPoint{0.0, 0.0},
                          double oxygenLitres = 350.0,
                          int patientSlots = 6);

    /// Virtual destructor logging teardown order.
    ~AmphibiousMedicalUnit() override;

    /// Final overrider dispatching to ground or water routing and requiring operational life support.
    RouteEvaluation evaluateRoute(const Corridor& corridor) const override;

    /// Final overrider returning hybrid amphibious fuel burn in litres/km.
    double fuelBurnPerKm() const noexcept override;

    /// Final overrider returning "AmphibiousMedicalUnit".
    std::string kind() const override;
};

}  // namespace Logistics
}  // namespace ReliefOps

#endif  // RELIEFOPS_LOGISTICS_VEHICLES_AMPHIBIOUSMEDICALUNIT_HPP
