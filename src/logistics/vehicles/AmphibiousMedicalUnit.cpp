#include "reliefops/logistics/vehicles/AmphibiousMedicalUnit.hpp"

#include "reliefops/core/InlineUtils.hpp"

#include <iostream>
#include <utility>

namespace ReliefOps {
namespace Logistics {

// [Unit III] Most-derived class initializes the virtual base ReliefVehicle directly;
// virtual inheritance ensures only ONE ReliefVehicle sub-object exists in memory.
AmphibiousMedicalUnit::AmphibiousMedicalUnit(std::string id,
                                             std::size_t slots,
                                             double maxKg,
                                             double fuelLitres,
                                             GeoPoint startPos,
                                             double oxygenLitres,
                                             int patientSlots)
    : ReliefVehicle(std::move(id), slots, maxKg, fuelLitres, startPos, oxygenLitres, patientSlots),
      GroundConvoy(),
      AmphibiousCraft() {}

AmphibiousMedicalUnit::~AmphibiousMedicalUnit() {
    std::cout << "[dtor] ~AmphibiousMedicalUnit(" << id() << ")\n";
}

RouteEvaluation AmphibiousMedicalUnit::evaluateRoute(const Corridor& corridor) const {
    const double dist = corridor.lengthKm();
    const double fuel = fuelRequired(dist, fuelBurnPerKm());

    if (!lifeSupport_.isOperational()) {
        return RouteEvaluation{false, dist, 0.0, fuel,
                               "Life support unit is non-operational"};
    }

    if (corridor.terrain() == Terrain::Road || corridor.terrain() == Terrain::Rubble) {
        RouteEvaluation eval = GroundConvoy::evaluateRoute(corridor);
        eval.fuelNeeded = fuel;
        eval.note = "AmphibiousMedicalUnit (ground mode): " + eval.note;
        return eval;
    }

    if (corridor.terrain() == Terrain::Water) {
        RouteEvaluation eval = AmphibiousCraft::evaluateRoute(corridor);
        eval.fuelNeeded = fuel;
        eval.note = "AmphibiousMedicalUnit (water mode): " + eval.note;
        return eval;
    }

    return RouteEvaluation{false, dist, 0.0, fuel,
                           "Air terrain infeasible for AmphibiousMedicalUnit"};
}

double AmphibiousMedicalUnit::fuelBurnPerKm() const noexcept {
    return 1.65;
}

std::string AmphibiousMedicalUnit::kind() const {
    return "AmphibiousMedicalUnit";
}

}  // namespace Logistics
}  // namespace ReliefOps
