#include "TestFramework.hpp"

#include "reliefops/core/IncidentCommander.hpp"
#include "reliefops/core/InlineUtils.hpp"
#include "reliefops/core/Types.hpp"
#include "reliefops/exceptions/ReliefExceptions.hpp"
#include "reliefops/inventory/DistributionDepot.hpp"
#include "reliefops/inventory/ReliefCargo.hpp"
#include "reliefops/inventory/SupplyAllocator.hpp"
#include "reliefops/logistics/TransportVehicle.hpp"

#include <cmath>
#include <cstring>
#include <exception>
#include <stdexcept>
#include <string>
#include <unordered_map>

using namespace ReliefOps;
using namespace ReliefOps::Exceptions;
using namespace ReliefOps::Inventory;
using namespace ReliefOps::Logistics;

TEST(EnumToStringAndValidation) {
    CHECK(std::strcmp(toString(SupplyType::RationKit), "RationKit") == 0);
    CHECK(std::strcmp(toString(SupplyType::TraumaMedicine), "TraumaMedicine") == 0);
    CHECK(std::strcmp(toString(TriageLevel::Critical), "Critical") == 0);
    CHECK(std::strcmp(toString(Terrain::Rubble), "Rubble") == 0);

    CHECK(isValidSupplyType(0));
    CHECK(isValidSupplyType(3));
    CHECK(!isValidSupplyType(-1));
    CHECK(!isValidSupplyType(4));

    CHECK(isValidTriageLevel(0));
    CHECK(isValidTriageLevel(2));
    CHECK(!isValidTriageLevel(3));

    CHECK(isValidTerrain(0));
    CHECK(isValidTerrain(3));
    CHECK(!isValidTerrain(-2));
}

TEST(EnumHashInUnorderedMap) {
    std::unordered_map<SupplyType, int, EnumHash> counts;
    counts[SupplyType::RationKit] = 50;
    counts[SupplyType::TraumaMedicine] = 12;
    CHECK(counts.size() == 2);
    CHECK(counts[SupplyType::RationKit] == 50);
    CHECK(counts[SupplyType::TraumaMedicine] == 12);
}

TEST(MakeUniqueCompatConstructsObject) {
    std::unique_ptr<GeoPoint> pt = make_unique_compat<GeoPoint>(GeoPoint{27.7172, 85.3240});
    CHECK(pt != nullptr);
    CHECK(std::fabs(pt->lat - 27.7172) < 1e-6);
    CHECK(std::fabs(pt->lon - 85.3240) < 1e-6);
}

TEST(HaversineDistanceKnownPoints) {
    const GeoPoint a{27.7172, 85.3240};
    const GeoPoint b{27.7172, 85.3240};
    CHECK(std::fabs(haversineKm(a, b)) < 1e-9);

    const GeoPoint p1{0.0, 0.0};
    const GeoPoint p2{0.0, 1.0};
    const double d = haversineKm(p1, p2);
    CHECK(d > 110.0 && d < 112.5);
}

TEST(PayloadUtilisationAndFuelEdgeCases) {
    CHECK(std::fabs(payloadUtilisation(250.0, 1000.0) - 25.0) < 1e-9);
    CHECK(std::fabs(payloadUtilisation(100.0, 0.0)) < 1e-9);
    CHECK(std::fabs(payloadUtilisation(-5.0, 100.0)) < 1e-9);

    CHECK(std::fabs(fuelRequired(40.0, 2.5) - 100.0) < 1e-9);
    CHECK(std::fabs(fuelRequired(-10.0, 2.5)) < 1e-9);
    CHECK(std::fabs(fuelRequired(10.0, 0.0)) < 1e-9);
}

TEST(ExceptionHierarchyPolymorphicCatch) {
    bool caughtBase = false;
    bool caughtStd = false;
    try {
        throw CargoOverweightException(1250.0, 1000.0);
    } catch (const ReliefOpsException& ex) {
        caughtBase = true;
        const std::exception& stdEx = ex;
        caughtStd = std::string(stdEx.what()).find("1250") != std::string::npos;
    }
    CHECK(caughtBase);
    CHECK(caughtStd);
}

TEST(ExceptionContextGetters) {
    CargoOverweightException ov(600.0, 500.0);
    CHECK(std::fabs(ov.attemptedKg() - 600.0) < 1e-9);
    CHECK(std::fabs(ov.limitKg() - 500.0) < 1e-9);

    FuelDepletionException fd(120.5, 45.0);
    CHECK(std::fabs(fd.requiredL() - 120.5) < 1e-9);
    CHECK(std::fabs(fd.availableL() - 45.0) < 1e-9);

    DamagedCorridorException dc("CORR-NW", 0.85);
    CHECK(dc.corridorId() == "CORR-NW");
    CHECK(std::fabs(dc.damageLevel() - 0.85) < 1e-9);

    InventoryShortageException is(SupplyType::WaterTank, 30, 10);
    CHECK(is.supplyType() == SupplyType::WaterTank);
    CHECK(is.requested() == 30);
    CHECK(is.available() == 10);

    PersistenceException pe("data/bad.bin", "bad checksum");
    CHECK(pe.path() == "data/bad.bin");
    CHECK(pe.reason() == "bad checksum");
}

TEST(SupplyAllocatorOverloadsAndCallByReference) {
    DistributionDepot depot("Central-Hub", GeoPoint{27.7, 85.3});
    depot += ReliefCargo("MED-1", 1, SupplyType::TraumaMedicine, 100, 1.5, TriageLevel::Urgent);
    depot += ReliefCargo("RAT-1", 2, SupplyType::RationKit, 200, 4.0, TriageLevel::Routine);

    const VolumeMission vm{2.0, 120.0};  // 40 by vol, 30 by mass -> 30
    const int allocVol = SupplyAllocator::allocate(depot, SupplyType::RationKit, vm);
    CHECK(allocVol == 30);
    CHECK(depot.availableUnits(SupplyType::RationKit) == 170);

    const TriageMission tmRoutine{TriageLevel::Routine, 5};
    const TriageMission tmCritical{TriageLevel::Critical, 5};
    const int allocRoutine = SupplyAllocator::allocate(depot, SupplyType::TraumaMedicine, tmRoutine);
    const int allocCritical =
        SupplyAllocator::allocate(depot, SupplyType::TraumaMedicine, tmCritical);
    CHECK(allocRoutine == 5);
    CHECK(allocCritical == 20);
    CHECK(allocCritical > allocRoutine);

    const int allocExplicit = SupplyAllocator::allocate(depot, SupplyType::RationKit, 25);
    CHECK(allocExplicit == 25);
    CHECK(depot.availableUnits(SupplyType::RationKit) == 145);

    ReliefCargo lot("LOT-9", 9, SupplyType::WaterTank, 10, 20.0, TriageLevel::Routine);
    SupplyAllocator::restock(lot, 15);
    CHECK(lot.quantity() == 25);
}

TEST(ReturnByReferenceAndIncidentCommanderFriend) {
    DistributionDepot depot("North-Depot", GeoPoint{27.8, 85.4});
    depot += ReliefCargo("WTR-1", 10, SupplyType::WaterTank, 30, 25.0, TriageLevel::Routine);

    ReliefCargo& ref = depot.stockOf(SupplyType::WaterTank);
    ref.quantity() += 5;
    CHECK(depot.availableUnits(SupplyType::WaterTank) == 35);

    const DistributionDepot& cdepot = depot;
    CHECK(cdepot.stockOf(SupplyType::WaterTank).quantity() == 35);

    IncidentCommander cmdr("ALPHA-1");
    cmdr.forceTriage(ref, TriageLevel::Critical);
    CHECK(depot.stockOf(SupplyType::WaterTank).triage() == TriageLevel::Critical);

    cmdr.requisition(depot, SupplyType::WaterTank, 10);
    CHECK(depot.availableUnits(SupplyType::WaterTank) == 25);
    CHECK_THROWS(cmdr.requisition(depot, SupplyType::WaterTank, 100), InventoryShortageException);

    TransportVehicle truck("TRK-01", 2, 100.0);
    cmdr.overridePayloadLimit(truck, 500.0);
    CHECK(std::fabs(truck.maxPayloadKg() - 500.0) < 1e-9);
}

int main() {
    return ReliefOps::Test::runAll();
}
