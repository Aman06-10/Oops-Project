#include "TestFramework.hpp"

#include "reliefops/exceptions/ReliefExceptions.hpp"
#include "reliefops/inventory/ReliefCargo.hpp"
#include "reliefops/logistics/Corridor.hpp"
#include "reliefops/logistics/DispatchCoordinator.hpp"
#include "reliefops/logistics/components/EmergencyLifeSupportUnit.hpp"
#include "reliefops/logistics/components/GPSBeacon.hpp"
#include "reliefops/logistics/vehicles/AerialTransport.hpp"
#include "reliefops/logistics/vehicles/AmphibiousCraft.hpp"
#include "reliefops/logistics/vehicles/AmphibiousMedicalUnit.hpp"
#include "reliefops/logistics/vehicles/GroundConvoy.hpp"

#include <cmath>
#include <type_traits>
#include <vector>

using namespace ReliefOps;
using namespace ReliefOps::Exceptions;
using namespace ReliefOps::Inventory;
using namespace ReliefOps::Logistics;

TEST(ReliefVehicleIsAbstractAndNonCopyable) {
    CHECK(std::is_abstract<ReliefVehicle>::value);
    CHECK(!std::is_copy_constructible<ReliefVehicle>::value);
    CHECK(!std::is_copy_assignable<DispatchCoordinator>::value);
}

TEST(ContainershipBeaconAndLifeSupport) {
    GPSBeacon beacon(GeoPoint{27.70, 85.30}, 95.0);
    CHECK(std::fabs(beacon.signalStrength() - 95.0) < 1e-9);
    CHECK(beacon.distanceTo(GeoPoint{27.80, 85.40}) > 10.0);

    beacon.update(GeoPoint{27.80, 85.40}, 88.0);
    CHECK(std::fabs(beacon.distanceTo(GeoPoint{27.80, 85.40})) < 1e-9);

    EmergencyLifeSupportUnit lsu(50.0, 4);
    CHECK(lsu.isOperational());
    lsu.consume(2.0);  // consumes 50 L
    CHECK(!lsu.isOperational());
    lsu.refillOxygen(100.0);
    CHECK(lsu.isOperational());
}

TEST(DiamondSingleVirtualBaseInstance) {
    const int baseCount = TransportVehicle::operationalCount();
    {
        AmphibiousMedicalUnit amu("AMU-01", 4, 1500.0, 400.0, GeoPoint{27.7, 85.3}, 300.0, 6);
        // Only ONE TransportVehicle/ReliefVehicle sub-object exists inside AmphibiousMedicalUnit
        CHECK(TransportVehicle::operationalCount() == baseCount + 1);

        const GroundConvoy* asGround = &amu;
        const AmphibiousCraft* asWater = &amu;
        const ReliefVehicle* baseFromGround = asGround;
        const ReliefVehicle* baseFromWater = asWater;
        CHECK(baseFromGround == baseFromWater);
        CHECK(amu.kind() == "AmphibiousMedicalUnit");
    }
    CHECK(TransportVehicle::operationalCount() == baseCount);
}

TEST(GroundConvoyCorridorDamageAndTerrainRules) {
    GroundConvoy truck("TRK-01", 4, 2000.0, 500.0, GeoPoint{27.7, 85.3});
    Corridor okRoad("C-ROAD", GeoPoint{27.7, 85.3}, GeoPoint{27.75, 85.35}, Terrain::Road, 0.2,
                    false);
    Corridor rubbleSevere("C-RUBBLE", GeoPoint{27.7, 85.3}, GeoPoint{27.75, 85.35}, Terrain::Rubble,
                          0.75, false);
    Corridor collapsed("C-COLLAPSE", GeoPoint{27.7, 85.3}, GeoPoint{27.75, 85.35}, Terrain::Road,
                       0.3, true);
    Corridor water("C-WATER", GeoPoint{27.7, 85.3}, GeoPoint{27.75, 85.35}, Terrain::Water, 0.0,
                   false);

    CHECK(truck.evaluateRoute(okRoad).feasible);
    CHECK(!truck.evaluateRoute(water).feasible);
    CHECK_THROWS(truck.evaluateRoute(rubbleSevere), DamagedCorridorException);
    CHECK_THROWS(truck.evaluateRoute(collapsed), DamagedCorridorException);
}

TEST(AerialTransportIgnoresDamageAndEnforcesRangeAndQuadCap) {
    AerialTransport heli("HELI-1", AerialSubtype::MedicalHelicopter, 2, 1200.0, 500.0, 200.0);
    AerialTransport quad("QUAD-1", AerialSubtype::SARQuadcopter, 1, 500.0, 50.0, 20.0);

    // Quadcopter enforces small payload cap (40 kg)
    CHECK(quad.maxPayloadKg() <= 40.0);
    CHECK_THROWS(quad += ReliefCargo("HEAVY", 1, SupplyType::WaterTank, 3, 25.0,
                                     TriageLevel::Urgent),
                 CargoOverweightException);

    Corridor collapsedShort("C-SHORT", GeoPoint{27.70, 85.30}, GeoPoint{27.75, 85.35},
                            Terrain::Rubble, 1.0, true);
    Corridor longAir("C-LONG", GeoPoint{27.70, 85.30}, GeoPoint{30.50, 88.00}, Terrain::Air, 0.0,
                     false);

    CHECK(heli.evaluateRoute(collapsedShort).feasible);
    CHECK(quad.evaluateRoute(collapsedShort).feasible);
    CHECK(!heli.evaluateRoute(longAir).feasible);
}

TEST(AmphibiousCraftWaterOnlyAndDiamondDualMode) {
    AmphibiousCraft boat("BOAT-1", 2, 800.0, 300.0);
    AmphibiousMedicalUnit amu("AMU-2", 4, 1400.0, 500.0);

    Corridor road("C-R", GeoPoint{27.70, 85.30}, GeoPoint{27.75, 85.35}, Terrain::Road, 0.1, false);
    Corridor water("C-W", GeoPoint{27.70, 85.30}, GeoPoint{27.75, 85.35}, Terrain::Water, 0.0,
                   false);

    CHECK(!boat.evaluateRoute(road).feasible);
    CHECK(boat.evaluateRoute(water).feasible);

    CHECK(amu.evaluateRoute(road).feasible);
    CHECK(amu.evaluateRoute(water).feasible);

    // When life support oxygen runs out, AmphibiousMedicalUnit becomes infeasible
    amu.lifeSupport().consume(100.0);
    CHECK(!amu.lifeSupport().isOperational());
    CHECK(!amu.evaluateRoute(water).feasible);
}

TEST(DispatchUpdatesBeaconFuelAndStaticTonnes) {
    const double beforeTonnes = TransportVehicle::totalDispatchedTonnes();
    GroundConvoy truck("TRK-DISPATCH", 2, 2000.0, 200.0, GeoPoint{27.70, 85.30});
    truck += ReliefCargo("RAT-1", 1, SupplyType::RationKit, 100, 5.0, TriageLevel::Urgent);  // 500 kg

    Corridor road("C-D", GeoPoint{27.70, 85.30}, GeoPoint{27.80, 85.30}, Terrain::Road, 0.0, false);
    truck.dispatch(road);

    CHECK(std::fabs(TransportVehicle::totalDispatchedTonnes() - (beforeTonnes + 0.5)) < 1e-6);
    CHECK(truck.fuelLitres() < 200.0);
    CHECK(std::fabs(truck.beacon().position().lat - 27.80) < 1e-6);
}

TEST(DispatchFuelDepletionThrowsStrongGuarantee) {
    GroundConvoy truck("TRK-LOWFUEL", 2, 1000.0, 1.0, GeoPoint{27.70, 85.30});
    Corridor road("C-FAR", GeoPoint{27.70, 85.30}, GeoPoint{28.20, 85.30}, Terrain::Road, 0.0, false);
    CHECK_THROWS(truck.dispatch(road), FuelDepletionException);
    CHECK(std::fabs(truck.fuelLitres() - 1.0) < 1e-9);
}

TEST(CoordinatorPolymorphicEvaluateAndVirtualDestructorCleanup) {
    const int before = TransportVehicle::operationalCount();
    {
        DispatchCoordinator coord;
        coord.registerVehicle(new GroundConvoy("C-TRK", 2, 2000.0, 500.0));
        coord.registerVehicle(
            new AerialTransport("C-HELI", AerialSubtype::MedicalHelicopter, 2, 1000.0, 500.0, 300.0));
        coord.registerVehicle(new AmphibiousCraft("C-BOAT", 2, 900.0, 400.0));
        coord.registerVehicle(new AmphibiousMedicalUnit("C-AMU", 4, 1400.0, 500.0));
        CHECK(TransportVehicle::operationalCount() == before + 4);

        Corridor flooded("C-FLOOD", GeoPoint{27.70, 85.30}, GeoPoint{27.75, 85.35}, Terrain::Water,
                         0.0, false);
        const std::vector<VehicleEvaluationEntry> evals = coord.evaluateAll(flooded);
        CHECK(evals.size() == 4);
        CHECK(!evals[0].evaluation.feasible);  // GroundConvoy infeasible on water
        CHECK(evals[1].evaluation.feasible);   // Helicopter feasible
        CHECK(evals[2].evaluation.feasible);   // Boat feasible
        CHECK(evals[3].evaluation.feasible);   // AMU feasible on water
    }
    // Coordinator destructor must have deleted all 4 polymorphic ReliefVehicle* instances
    CHECK(TransportVehicle::operationalCount() == before);
}

int main() {
    return ReliefOps::Test::runAll();
}
