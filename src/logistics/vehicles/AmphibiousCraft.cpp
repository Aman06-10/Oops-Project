#include "reliefops/logistics/vehicles/AmphibiousCraft.hpp"

#include "reliefops/core/InlineUtils.hpp"
#include "reliefops/exceptions/ReliefExceptions.hpp"

#include <iostream>
#include <utility>

namespace ReliefOps {
namespace Logistics {

AmphibiousCraft::AmphibiousCraft(std::string id,
                                 std::size_t slots,
                                 double maxKg,
                                 double fuelLitres,
                                 GeoPoint startPos)
    : ReliefVehicle(std::move(id), slots, maxKg, fuelLitres, startPos, 150.0, 2) {}

AmphibiousCraft::AmphibiousCraft() noexcept
    : ReliefVehicle("DEFAULT-AMPHIB", 1, 0.0, 0.0) {}

AmphibiousCraft::~AmphibiousCraft() {
    std::cout << "[dtor] ~AmphibiousCraft(" << id() << ")\n";
}

RouteEvaluation AmphibiousCraft::evaluateRoute(const Corridor& corridor) const {
    const double dist = corridor.lengthKm();
    const double fuel = fuelRequired(dist, fuelBurnPerKm());

    if (corridor.terrain() != Terrain::Water) {
        return RouteEvaluation{false, dist, 0.0, fuel,
                               "AmphibiousCraft requires Water terrain"};
    }
    if (corridor.isCollapsed()) {
        throw Exceptions::DamagedCorridorException(corridor.id(), corridor.damageLevel());
    }

    const double speedKmh = 35.0;
    const double eta = dist / speedKmh;
    return RouteEvaluation{true, dist, eta, fuel, "Water corridor navigable"};
}

double AmphibiousCraft::fuelBurnPerKm() const noexcept {
    return 1.5;
}

std::string AmphibiousCraft::kind() const {
    return "AmphibiousCraft";
}

}  // namespace Logistics
}  // namespace ReliefOps
