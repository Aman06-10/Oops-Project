#ifndef RELIEFOPS_LOGISTICS_VEHICLES_AERIALTRANSPORT_HPP
#define RELIEFOPS_LOGISTICS_VEHICLES_AERIALTRANSPORT_HPP

#include "reliefops/logistics/vehicles/ReliefVehicle.hpp"

namespace ReliefOps {
namespace Logistics {

/// Airframe classification for aerial relief transports.
enum class AerialSubtype {
    MedicalHelicopter = 0,
    SARQuadcopter = 1
};

// [Unit III] Virtual inheritance from ReliefVehicle
/// Aerial relief transport that bypasses surface damage within its operational range limit.
class AerialTransport : public virtual ReliefVehicle {
public:
    /// Constructs an AerialTransport (quadcopters enforce a small 40 kg payload cap).
    AerialTransport(std::string id,
                    AerialSubtype subtype,
                    std::size_t slots,
                    double maxKg,
                    double fuelLitres,
                    double maxRangeKm,
                    GeoPoint startPos = GeoPoint{0.0, 0.0});

    /// Virtual destructor logging teardown order.
    ~AerialTransport() override;

    /// Returns the aerial subtype.
    AerialSubtype subtype() const noexcept;

    /// Returns maximum operational range in kilometres.
    double maxRangeKm() const noexcept;

    /// Evaluates route ignoring surface damage but enforcing maximum aerial range.
    RouteEvaluation evaluateRoute(const Corridor& corridor) const override;

    /// Returns fuel burn rate in litres/km based on aerial subtype.
    double fuelBurnPerKm() const noexcept override;

    /// Returns subtype label ("MedicalHelicopter" or "SARQuadcopter").
    std::string kind() const override;

private:
    AerialSubtype subtype_;
    double maxRangeKm_;
};

}  // namespace Logistics
}  // namespace ReliefOps

#endif  // RELIEFOPS_LOGISTICS_VEHICLES_AERIALTRANSPORT_HPP
