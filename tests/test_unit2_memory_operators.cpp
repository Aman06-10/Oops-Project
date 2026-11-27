#include "TestFramework.hpp"

#include "reliefops/exceptions/ReliefExceptions.hpp"
#include "reliefops/inventory/DistributionDepot.hpp"
#include "reliefops/inventory/ReliefCargo.hpp"
#include "reliefops/logistics/TransportVehicle.hpp"

#include <cmath>
#include <sstream>
#include <utility>

using namespace ReliefOps;
using namespace ReliefOps::Exceptions;
using namespace ReliefOps::Inventory;
using namespace ReliefOps::Logistics;

TEST(ReliefCargoStreamRoundTripAndMalformedInput) {
    ReliefCargo original("CARGO-77", 42, SupplyType::TraumaMedicine, 15, 2.5,
                         TriageLevel::Critical);
    std::ostringstream oss;
    oss << original;

    ReliefCargo parsed;
    std::istringstream iss(oss.str());
    iss >> parsed;
    CHECK(!iss.fail());
    CHECK(parsed == original);
    CHECK(parsed.type() == SupplyType::TraumaMedicine);
    CHECK(parsed.quantity() == 15);
    CHECK(std::fabs(parsed.totalMassKg() - 37.5) < 1e-9);

    // Invalid supplyTypeInt (99) must set failbit and preserve parsed
    std::istringstream badType("BAD-01 1 99 10 2.0 1");
    badType >> parsed;
    CHECK(badType.fail());
    CHECK(parsed == original);

    // Negative quantity must set failbit
    std::istringstream badQty("BAD-02 1 0 -5 2.0 1");
    badQty >> parsed;
    CHECK(badQty.fail());
    CHECK(parsed == original);
}

TEST(ReliefCargoEqualityByManifestAndBatch) {
    ReliefCargo a("LOT-A", 101, SupplyType::RationKit, 10, 4.0, TriageLevel::Routine);
    ReliefCargo sameIdBatch("LOT-A", 101, SupplyType::RationKit, 99, 4.0, TriageLevel::Urgent);
    ReliefCargo diffBatch("LOT-A", 102, SupplyType::RationKit, 10, 4.0, TriageLevel::Routine);
    ReliefCargo diffId("LOT-B", 101, SupplyType::RationKit, 10, 4.0, TriageLevel::Routine);

    CHECK(a == sameIdBatch);
    CHECK(a != diffBatch);
    CHECK(a != diffId);
}

TEST(DistributionDepotOperatorsAndShortageException) {
    DistributionDepot depot("South-Base", GeoPoint{27.6, 85.2});
    ReliefCargo in("MED-1", 1, SupplyType::TraumaMedicine, 20, 1.5, TriageLevel::Urgent);
    ReliefCargo outOk("MED-OUT", 1, SupplyType::TraumaMedicine, 8, 1.5, TriageLevel::Urgent);
    ReliefCargo outTooMuch("MED-OUT", 1, SupplyType::TraumaMedicine, 50, 1.5,
                           TriageLevel::Urgent);
    ReliefCargo zeroOut("MED-OUT", 1, SupplyType::TraumaMedicine, 0, 1.5, TriageLevel::Urgent);

    depot += in;
    CHECK(depot.availableUnits(SupplyType::TraumaMedicine) == 20);

    depot -= outOk;
    CHECK(depot.availableUnits(SupplyType::TraumaMedicine) == 12);

    depot -= zeroOut;
    CHECK(depot.availableUnits(SupplyType::TraumaMedicine) == 12);

    CHECK_THROWS(depot -= outTooMuch, InventoryShortageException);
    // Strong guarantee: stock unchanged after failed deduction
    CHECK(depot.availableUnits(SupplyType::TraumaMedicine) == 12);
}

TEST(TransportVehicleStaticOperationalCount) {
    const int baseCount = TransportVehicle::operationalCount();
    {
        TransportVehicle v1("V-1", 2, 500.0);
        TransportVehicle v2("V-2", 2, 500.0);
        CHECK(TransportVehicle::operationalCount() == baseCount + 2);
    }
    CHECK(TransportVehicle::operationalCount() == baseCount);
}

TEST(TransportVehicleDeepCopyIndependenceAndEquality) {
    TransportVehicle orig("TRK-DEEP", 2, 1000.0);
    ReliefCargo c1("C-1", 1, SupplyType::RationKit, 10, 5.0, TriageLevel::Routine);
    ReliefCargo c2("C-2", 2, SupplyType::WaterTank, 4, 25.0, TriageLevel::Urgent);
    orig += c1;
    orig += c2;

    TransportVehicle copy(orig);
    CHECK(copy == orig);

    // Mutate copy and verify original is unaffected
    copy -= c1;
    CHECK(copy != orig);
    CHECK(copy.count() == 1);
    CHECK(orig.count() == 2);
    CHECK(std::fabs(orig.loadedKg() - 150.0) < 1e-9);
    CHECK(std::fabs(copy.loadedKg() - 100.0) < 1e-9);
}

TEST(TransportVehicleSelfAssignmentAndCopyAssign) {
    TransportVehicle a("TRK-A", 2, 500.0);
    a += ReliefCargo("X-1", 1, SupplyType::ThermalBlanket, 10, 2.0, TriageLevel::Routine);

    TransportVehicle& alias = a;
    a = alias;  // self-assignment
    CHECK(a.id() == "TRK-A");
    CHECK(a.count() == 1);
    CHECK(std::fabs(a.loadedKg() - 20.0) < 1e-9);

    TransportVehicle b("TRK-B", 1, 200.0);
    b = a;
    CHECK(b == a);
}

TEST(TransportVehicleMoveConstructorAndMovedFromState) {
    const int before = TransportVehicle::operationalCount();
    {
        TransportVehicle src("TRK-MOVE", 2, 500.0);
        src += ReliefCargo("M-1", 1, SupplyType::TraumaMedicine, 10, 2.0, TriageLevel::Critical);

        TransportVehicle dst(std::move(src));
        CHECK(TransportVehicle::operationalCount() == before + 2);
        CHECK(dst.id() == "TRK-MOVE");
        CHECK(dst.count() == 1);
        CHECK(std::fabs(dst.loadedKg() - 20.0) < 1e-9);

        // Moved-from object stays valid and destructible with empty manifest
        CHECK(src.count() == 0);
        CHECK(src.capacity() == 0);
        CHECK(std::fabs(src.loadedKg()) < 1e-9);
    }
    CHECK(TransportVehicle::operationalCount() == before);
}

TEST(TransportVehicleDynamicGrowthAndOverweightStrongGuarantee) {
    TransportVehicle v("TRK-GROW", 1, 100.0);
    v += ReliefCargo("G-1", 1, SupplyType::RationKit, 5, 4.0, TriageLevel::Routine);   // 20 kg
    v += ReliefCargo("G-2", 2, SupplyType::RationKit, 5, 4.0, TriageLevel::Routine);   // 40 kg (grows!)
    v += ReliefCargo("G-3", 3, SupplyType::RationKit, 10, 4.0, TriageLevel::Routine);  // 80 kg (grows!)
    CHECK(v.count() == 3);
    CHECK(v.capacity() >= 4);
    CHECK(std::fabs(v.loadedKg() - 80.0) < 1e-9);

    ReliefCargo tooHeavy("G-4", 4, SupplyType::WaterTank, 2, 25.0, TriageLevel::Urgent);  // +50 -> 130
    CHECK_THROWS(v += tooHeavy, CargoOverweightException);
    // Strong guarantee: manifest unchanged
    CHECK(v.count() == 3);
    CHECK(std::fabs(v.loadedKg() - 80.0) < 1e-9);
}

TEST(TransportVehicleStreamRoundTrip) {
    TransportVehicle v1("TRK-IO", 2, 500.0);
    v1 += ReliefCargo("IO-1", 11, SupplyType::RationKit, 5, 4.0, TriageLevel::Routine);
    v1 += ReliefCargo("IO-2", 12, SupplyType::TraumaMedicine, 10, 1.5, TriageLevel::Critical);

    std::istringstream iss(
        "2\n"
        "IO-1 11 0 5 4.0 0\n"
        "IO-2 12 1 10 1.5 2\n");
    TransportVehicle v2("TRK-IO", 1, 500.0);
    iss >> v2;
    CHECK(!iss.fail());
    CHECK(v2 == v1);
}

int main() {
    return ReliefOps::Test::runAll();
}
