#include "TestFramework.hpp"

#include "reliefops/dispatch/DispatchRequest.hpp"
#include "reliefops/dispatch/Functors.hpp"
#include "reliefops/dispatch/PriorityDispatchQueue.hpp"
#include "reliefops/exceptions/ReliefExceptions.hpp"
#include "reliefops/inventory/ReliefCargo.hpp"
#include "reliefops/io/Manipulators.hpp"
#include "reliefops/logistics/Corridor.hpp"
#include "reliefops/logistics/DispatchCoordinator.hpp"
#include "reliefops/logistics/vehicles/AerialTransport.hpp"
#include "reliefops/logistics/vehicles/GroundConvoy.hpp"
#include "reliefops/persistence/AuditStore.hpp"
#include "reliefops/persistence/BinaryRecords.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace ReliefOps;
using namespace ReliefOps::Dispatch;
using namespace ReliefOps::Exceptions;
using namespace ReliefOps::Inventory;
using namespace ReliefOps::IO;
using namespace ReliefOps::Logistics;
using namespace ReliefOps::Persistence;

TEST(EmptyPriorityQueueThrowsOutOfRange) {
    PriorityDispatchQueue<DispatchRequest, UrgentMedicalFirst> q;
    CHECK(q.empty());
    CHECK(q.size() == 0);
    CHECK_THROWS(q.top(), std::out_of_range);
    CHECK_THROWS(q.pop(), std::out_of_range);
}

TEST(UrgentMedicalFirstOrderingWithTieBreakers) {
    PriorityDispatchQueue<DispatchRequest, UrgentMedicalFirst> q;
    q.push(DispatchRequest{"REQ-ROUTINE", TriageLevel::Routine, 50, 100, GeoPoint{27.7, 85.3},
                           SupplyType::RationKit, 10});
    q.push(DispatchRequest{"REQ-CRIT-NEW", TriageLevel::Critical, 15, 300, GeoPoint{27.7, 85.3},
                           SupplyType::TraumaMedicine, 10});
    q.push(DispatchRequest{"REQ-CRIT-OLD", TriageLevel::Critical, 15, 120, GeoPoint{27.7, 85.3},
                           SupplyType::TraumaMedicine, 10});
    q.push(DispatchRequest{"REQ-CRIT-MORE", TriageLevel::Critical, 25, 500, GeoPoint{27.7, 85.3},
                           SupplyType::TraumaMedicine, 10});
    q.push(DispatchRequest{"REQ-URGENT", TriageLevel::Urgent, 40, 110, GeoPoint{27.7, 85.3},
                           SupplyType::WaterTank, 5});

    std::vector<std::string> order;
    while (!q.empty()) {
        order.push_back(q.top().id);
        q.pop();
    }

    CHECK(order.size() == 5);
    CHECK(order[0] == "REQ-CRIT-MORE");
    CHECK(order[1] == "REQ-CRIT-OLD");
    CHECK(order[2] == "REQ-CRIT-NEW");
    CHECK(order[3] == "REQ-URGENT");
    CHECK(order[4] == "REQ-ROUTINE");
}

TEST(HeaviestPayloadFirstOrderingAndStlAlgorithms) {
    PriorityDispatchQueue<DispatchRequest, HeaviestPayloadFirst> heavyQ;
    heavyQ.push(DispatchRequest{"LIGHT", TriageLevel::Critical, 5, 100, GeoPoint{0.0, 0.0},
                                SupplyType::TraumaMedicine, 10});  // 15 kg
    heavyQ.push(DispatchRequest{"HEAVY", TriageLevel::Routine, 5, 100, GeoPoint{0.0, 0.0},
                                SupplyType::WaterTank, 20});  // 500 kg
    heavyQ.push(DispatchRequest{"MED", TriageLevel::Urgent, 5, 100, GeoPoint{0.0, 0.0},
                                SupplyType::RationKit, 20});  // 90 kg

    CHECK(heavyQ.top().id == "HEAVY");
    heavyQ.pop();
    CHECK(heavyQ.top().id == "MED");
    heavyQ.pop();
    CHECK(heavyQ.top().id == "LIGHT");

    std::vector<ReliefCargo> lots;
    lots.push_back(ReliefCargo("L1", 1, SupplyType::WaterTank, 4, 25.0, TriageLevel::Urgent));
    lots.push_back(ReliefCargo("L2", 2, SupplyType::RationKit, 10, 4.5, TriageLevel::Routine));
    lots.push_back(ReliefCargo("L3", 3, SupplyType::TraumaMedicine, 20, 1.5, TriageLevel::Critical));

    std::sort(lots.begin(), lots.end(), HeaviestPayloadFirst());
    CHECK(lots[0].manifestId() == "L3");
    CHECK(lots[2].manifestId() == "L1");

    const std::vector<ReliefCargo>::const_iterator critIt =
        std::find_if(lots.begin(), lots.end(), [](const ReliefCargo& c) {
            return c.triage() == TriageLevel::Critical;
        });
    CHECK(critIt != lots.end());
    CHECK(critIt->manifestId() == "L3");

    const double totalKg =
        std::accumulate(lots.begin(), lots.end(), 0.0,
                        [](double acc, const ReliefCargo& c) { return acc + c.totalMassKg(); });
    CHECK(std::fabs(totalKg - 175.0) < 1e-9);
}

TEST(AuditStoreAndTransitStoreAtomicRoundTrip) {
    const std::string auditPath = "/tmp/erl_test_audit.bin";
    const std::string transitPath = "/tmp/erl_test_transit.bin";
    std::remove(auditPath.c_str());
    std::remove(transitPath.c_str());

    std::vector<AuditRecord> audits;
    audits.push_back(makeAuditRecord("CARGO-01", 101, 1, 50, 2));
    audits.push_back(makeAuditRecord("CARGO-02", 102, 0, 120, 1));

    AuditStore aStore(auditPath);
    aStore.saveAtomic(audits);
    const std::vector<AuditRecord> loadedAudits = aStore.load();
    CHECK(loadedAudits.size() == audits.size());
    CHECK(loadedAudits[0] == audits[0]);
    CHECK(loadedAudits[1] == audits[1]);

    std::vector<TransitRecord> transits;
    transits.push_back(makeTransitRecord("HELI-01", "CORR-A", 42.5, 0.85, 1700000100u));
    transits.push_back(makeTransitRecord("TRK-01", "CORR-B", 18.0, 1.40, 1700000200u));

    TransitStore tStore(transitPath);
    tStore.saveAtomic(transits);
    const std::vector<TransitRecord> loadedTransits = tStore.load();
    CHECK(loadedTransits.size() == transits.size());
    CHECK(loadedTransits[0] == transits[0]);
    CHECK(loadedTransits[1] == transits[1]);

    std::remove(auditPath.c_str());
    std::remove(transitPath.c_str());
}

TEST(PersistenceMissingFileAndCorruptedFileThrow) {
    AuditStore missing("/tmp/erl_definitely_missing_12345.bin");
    CHECK_THROWS(missing.load(), PersistenceException);

    const std::string badPath = "/tmp/erl_corrupt_audit.bin";
    std::remove(badPath.c_str());
    AuditStore store(badPath);

    std::vector<AuditRecord> audits;
    audits.push_back(makeAuditRecord("CORR-TST", 7, 2, 10, 2));
    store.saveAtomic(audits);

    // Flip one byte in payload to corrupt checksum
    std::fstream f(badPath.c_str(), std::ios::in | std::ios::out | std::ios::binary);
    CHECK(f.is_open());
    f.seekp(24, std::ios::beg);
    char byte = 0;
    f.read(&byte, 1);
    byte = static_cast<char>(byte ^ 0xFF);
    f.seekp(24, std::ios::beg);
    f.write(&byte, 1);
    f.close();

    CHECK_THROWS(store.load(), PersistenceException);

    // Overwrite with invalid magic header
    std::ofstream badMagic(badPath.c_str(), std::ios::binary | std::ios::trunc);
    badMagic.write("NOPE\x01\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00\x00", 16);
    badMagic.close();
    CHECK_THROWS(store.load(), PersistenceException);

    std::remove(badPath.c_str());
}

TEST(CustomStreamManipulatorsAlignManifestColumns) {
    std::ostringstream oss;
    oss << manifestHeader;
    oss << "| " << col(12) << "CARGO-M01"
        << " | " << col(5) << 201
        << " | " << col(15) << "TraumaMedicine"
        << " | " << col(6) << 80
        << " | " << col(10) << "100.0"
        << " | " << col(8) << "Critical"
        << " |\n";
    oss << rule;

    const std::string table = oss.str();
    CHECK(table.find("MANIFEST_ID") != std::string::npos);
    CHECK(table.find("CARGO-M01") != std::string::npos);
    CHECK(table.find("TraumaMedicine") != std::string::npos);
    CHECK(table.find("+--------------+") != std::string::npos);
}

TEST(DispatchCoordinatorAssignNextUsesQueueAndDepot) {
    DistributionDepot depot("East-Depot", GeoPoint{27.7, 85.3});
    depot += ReliefCargo("SEED-MED", 1, SupplyType::TraumaMedicine, 50, 1.5, TriageLevel::Critical);

    DispatchCoordinator coord;
    coord.linkDepot(&depot);
    coord.registerVehicle(new GroundConvoy("TRK-N", 2, 2000.0, 500.0));
    coord.registerVehicle(
        new AerialTransport("HELI-N", AerialSubtype::MedicalHelicopter, 2, 1000.0, 500.0, 300.0));

    PriorityDispatchQueue<DispatchRequest, UrgentMedicalFirst> q;
    q.push(DispatchRequest{"REQ-1", TriageLevel::Critical, 10, 100, GeoPoint{27.75, 85.35},
                           SupplyType::TraumaMedicine, 20});

    Corridor collapsed("C-RUB", GeoPoint{27.7, 85.3}, GeoPoint{27.75, 85.35}, Terrain::Rubble,
                       0.9, true);
    ReliefVehicle* chosen = coord.assignNext(q, collapsed);
    CHECK(chosen != nullptr);
    CHECK(chosen->id() == "HELI-N");
    CHECK(q.empty());
    CHECK(depot.availableUnits(SupplyType::TraumaMedicine) == 30);
}

TEST(EmptyStoreSaveAndLoadRoundTrip) {
    const std::string emptyPath = "/tmp/erl_empty_store.bin";
    std::remove(emptyPath.c_str());

    AuditStore store(emptyPath);
    std::vector<AuditRecord> emptyVec;
    store.saveAtomic(emptyVec);
    const std::vector<AuditRecord> reloaded = store.load();
    CHECK(reloaded.empty());

    std::remove(emptyPath.c_str());
}

int main() {
    return ReliefOps::Test::runAll();
}
