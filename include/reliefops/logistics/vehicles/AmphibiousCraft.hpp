#ifndef RELIEFOPS_LOGISTICS_VEHICLES_AMPHIBIOUSCRAFT_HPP
#define RELIEFOPS_LOGISTICS_VEHICLES_AMPHIBIOUSCRAFT_HPP

#include "reliefops/logistics/vehicles/ReliefVehicle.hpp"

namespace ReliefOps {
namespace Logistics {

// [Unit III] Virtual base class ReliefVehicle prevents duplicate sub-objects in diamond
/// Waterborne relief craft operating exclusively on flooded or riverine Water corridors.
class AmphibiousCraft : public virtual ReliefVehicle {
public:
    /// Constructs an AmphibiousCraft with payload, fuel, and starting GPS coordinates.
    AmphibiousCraft(std::string id,
                    std::size_t slots,
                    double maxKg,
                    double fuelLitres,
                    GeoPoint startPos = GeoPoint{0.0, 0.0});

    /// Virtual destructor logging teardown order.
    ~AmphibiousCraft() override;

    /// Evaluates water corridor feasibility (Water terrain only).
    RouteEvaluation evaluateRoute(const Corridor& corridor) const override;

    /// Returns fuel burn rate in litres/km.
    double fuelBurnPerKm() const noexcept override;

    /// Returns "AmphibiousCraft".
    std::string kind() const override;

protected:
    /// Protected constructor for diamond-derived classes initializing virtual base directly.
    AmphibiousCraft() noexcept;
};

}  // namespace Logistics
}  // namespace ReliefOps

#endif  // RELIEFOPS_LOGISTICS_VEHICLES_AMPHIBIOUSCRAFT_HPP
