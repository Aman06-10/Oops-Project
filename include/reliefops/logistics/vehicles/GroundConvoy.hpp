#ifndef RELIEFOPS_LOGISTICS_VEHICLES_GROUNDCONVOY_HPP
#define RELIEFOPS_LOGISTICS_VEHICLES_GROUNDCONVOY_HPP

#include "reliefops/logistics/vehicles/ReliefVehicle.hpp"

namespace ReliefOps {
namespace Logistics {

// [Unit III] Virtual base class ReliefVehicle prevents duplicate sub-objects in diamond
/// Heavy all-terrain truck operating on Road and partially damaged Rubble corridors.
class GroundConvoy : public virtual ReliefVehicle {
public:
    /// Constructs a GroundConvoy with payload, fuel, and starting GPS coordinates.
    GroundConvoy(std::string id,
                 std::size_t slots,
                 double maxKg,
                 double fuelLitres,
                 GeoPoint startPos = GeoPoint{0.0, 0.0});

    /// Virtual destructor logging teardown order.
    ~GroundConvoy() override;

    /// Evaluates ground corridor; throws DamagedCorridorException if collapsed or damage > 0.7.
    RouteEvaluation evaluateRoute(const Corridor& corridor) const override;

    /// Returns fuel burn rate in litres/km.
    double fuelBurnPerKm() const noexcept override;

    /// Returns "GroundConvoy".
    std::string kind() const override;

protected:
    /// Protected constructor for diamond-derived classes initializing virtual base directly.
    GroundConvoy() noexcept;
};

}  // namespace Logistics
}  // namespace ReliefOps

#endif  // RELIEFOPS_LOGISTICS_VEHICLES_GROUNDCONVOY_HPP
