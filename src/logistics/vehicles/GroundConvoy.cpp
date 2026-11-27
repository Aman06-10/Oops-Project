#include "reliefops/logistics/vehicles/GroundConvoy.hpp"

#include "reliefops/core/InlineUtils.hpp"
#include "reliefops/exceptions/ReliefExceptions.hpp"

#include <iostream>
#include <utility>

namespace ReliefOps {
namespace Logistics {

GroundConvoy::GroundConvoy(std::string id,
                           std::size_t slots,
                           double maxKg,
                           double fuelLitres,
                           GeoPoint startPos)
    : ReliefVehicle(std::move(id), slots, maxKg, fuelLitres, startPos, 150.0, 2) {}

GroundConvoy::GroundConvoy() noexcept
    : ReliefVehicle("DEFAULT-GROUND", 1, 0.0, 0.0) {}

GroundConvoy::~GroundConvoy() {
    std::cout << "[dtor] ~GroundConvoy(" << id() << ")\n";
}

RouteEvaluation GroundConvoy::evaluateRoute(const Corridor& corridor) const {
    const double dist = corridor.lengthKm();
    const double fuel = fuelRequired(dist, fuelBurnPerKm());

    if (corridor.terrain() == Terrain::Water || corridor.terrain() == Terrain::Air) {
        return RouteEvaluation{false, dist, 0.0, fuel,
                               "Terrain infeasible for GroundConvoy"};
    }
    if (corridor.isCollapsed() || corridor.damageLevel() > 0.7) {
        throw Exceptions::DamagedCorridorException(corridor.id(), corridor.damageLevel());
    }

    const double speedKmh = 60.0 * (1.0 - 0.5 * corridor.damageLevel());
    const double eta = dist / speedKmh;
    return RouteEvaluation{true, dist, eta, fuel, "Ground corridor passable"};
}

double GroundConvoy::fuelBurnPerKm() const noexcept {
    return 1.25;
}

std::string GroundConvoy::kind() const {
    return "GroundConvoy";
}

}  // namespace Logistics
}  // namespace ReliefOps
