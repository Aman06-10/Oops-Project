#include "reliefops/core/IncidentCommander.hpp"
#include "reliefops/core/InlineUtils.hpp"
#include "reliefops/core/Types.hpp"
#include "reliefops/dispatch/DispatchRequest.hpp"
#include "reliefops/dispatch/Functors.hpp"
#include "reliefops/dispatch/PriorityDispatchQueue.hpp"
#include "reliefops/exceptions/ReliefExceptions.hpp"
#include "reliefops/inventory/DistributionDepot.hpp"
#include "reliefops/inventory/ReliefCargo.hpp"
#include "reliefops/inventory/SupplyAllocator.hpp"
#include "reliefops/io/Manipulators.hpp"
#include "reliefops/logistics/Corridor.hpp"
#include "reliefops/logistics/DispatchCoordinator.hpp"
#include "reliefops/logistics/TransportVehicle.hpp"
#include "reliefops/logistics/vehicles/AerialTransport.hpp"
#include "reliefops/logistics/vehicles/AmphibiousCraft.hpp"
#include "reliefops/logistics/vehicles/AmphibiousMedicalUnit.hpp"
#include "reliefops/logistics/vehicles/GroundConvoy.hpp"
#include "reliefops/persistence/AuditStore.hpp"
#include "reliefops/persistence/BinaryRecords.hpp"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <numeric>
#include <sstream>
#include <string>
#include <vector>

namespace {

using namespace ReliefOps;
using namespace ReliefOps::Dispatch;
using namespace ReliefOps::Exceptions;
using namespace ReliefOps::Inventory;
using namespace ReliefOps::IO;
using namespace ReliefOps::Logistics;
using namespace ReliefOps::Persistence;

std::string resolveDataFile(const std::string& relativeName) {
    const std::string direct = "data/" + relativeName;
    std::ifstream probeDirect(direct.c_str());
    if (probeDirect.good()) {
        return direct;
    }
    const std::string parent = "../data/" + relativeName;
    std::ifstream probeParent(parent.c_str());
    if (probeParent.good()) {
        return parent;
    }
    return direct;
}

std::string resolveDataDirPrefix() {
    std::ifstream probe("data/.gitkeep");
    if (probe.good()) {
        return "data/";
    }
    std::ifstream probeParent("../data/.gitkeep");
    if (probeParent.good()) {
        return "../data/";
    }
    return "data/";
}

void printManifestTable(const TransportVehicle& vehicle) {
    std::cout << "Tabular Manifest for " << vehicle.id() << " (loaded " << std::fixed
              << std::setprecision(1) << vehicle.loadedKg() << " / " << vehicle.maxPayloadKg()
              << " kg, utilisation "
              << payloadUtilisation(vehicle.loadedKg(), vehicle.maxPayloadKg()) << "%):\n";
    std::cout << manifestHeader;
    for (std::size_t i = 0; i < vehicle.count(); ++i) {
        const ReliefCargo& c = vehicle.at(i);
        std::ostringstream massStream;
        massStream << std::fixed << std::setprecision(1) << c.totalMassKg();
        std::cout << "| " << col(12) << c.manifestId() << " | " << col(5) << c.batchNo() << " | "
                  << col(15) << toString(c.type()) << " | " << col(6) << c.quantity() << " | "
                  << col(10) << massStream.str() << " | " << col(8) << toString(c.triage())
                  << " |\n";
    }
    std::cout << rule;
}

void loadSeedIntoTwoDepots(const std::string& seedPath,
                           DistributionDepot& northDepot,
                           DistributionDepot& southDepot) {
    std::ifstream fin(seedPath.c_str());
    if (!fin.is_open()) {
        throw PersistenceException(seedPath, "Seed inventory file not found");
    }

    std::vector<ReliefCargo> loaded;
    ReliefCargo item;
    while (fin >> item) {
        loaded.push_back(item);
    }

    for (std::size_t i = 0; i < loaded.size(); ++i) {
        if (i % 2 == 0) {
            northDepot += loaded[i];
        } else {
            southDepot += loaded[i];
        }
    }
}

int runDisasterScenario() {
    std::cout << "=====================================================================\n";
    std::cout << "  ERL-HUB: Post-Earthquake Multi-Agency Emergency Relief Logistics\n";
    std::cout << "=====================================================================\n\n";

    const std::string seedPath = resolveDataFile("seed_inventory.txt");
    const std::string dataPrefix = resolveDataDirPrefix();
    const std::string transitPath = dataPrefix + "transit_log.bin";
    const std::string auditPath = dataPrefix + "manifest_audit.bin";

    // -------------------------------------------------------------------------
    // 1. [Unit I/II] Load seed_inventory.txt via operator>>, += restock, -= deduct
    // -------------------------------------------------------------------------
    std::cout << "--- [Unit I/II] Step 1: Seed Depot Loading, += Restock, -= Deduction ---\n";
    DistributionDepot northDepot("North-Kathmandu-Hub", GeoPoint{27.7172, 85.3240});
    DistributionDepot southDepot("South-Patan-Hub", GeoPoint{27.6644, 85.3188});
    loadSeedIntoTwoDepots(seedPath, northDepot, southDepot);

    ReliefCargo emergencyAirDrop("AIR-RESTOCK", 901, SupplyType::TraumaMedicine, 25, 1.25,
                                 TriageLevel::Critical);
    northDepot += emergencyAirDrop;
    std::cout << "Restocked North-Kathmandu-Hub with 25 TraumaMedicine units via operator+=.\n";

    ReliefCargo earlyDispatch("EARLY-OUT", 902, SupplyType::RationKit, 20, 4.5, TriageLevel::Urgent);
    northDepot -= earlyDispatch;
    std::cout << "Deducted 20 RationKit units from North-Kathmandu-Hub via operator-=.\n";
    std::cout << northDepot << southDepot << "\n";

    // -------------------------------------------------------------------------
    // 2. [Unit I] Overloaded SupplyAllocator::allocate(), call/return by ref, friend
    // -------------------------------------------------------------------------
    std::cout << "--- [Unit I] Step 2: Overloaded Allocation, Call/Return by Ref, Friend ---\n";
    const VolumeMission volMission{2.0, 150.0};
    const TriageMission triMission{TriageLevel::Critical, 8};

    const int volUnits =
        SupplyAllocator::allocate(northDepot, SupplyType::RationKit, volMission);
    const int triUnits =
        SupplyAllocator::allocate(northDepot, SupplyType::TraumaMedicine, triMission);
    const int expUnits = SupplyAllocator::allocate(southDepot, SupplyType::WaterTank, 5);

    std::cout << "allocate(VolumeMission{2.0 m3, 150 kg}) -> " << volUnits << " RationKit units\n";
    std::cout << "allocate(TriageMission{Critical, 8})    -> " << triUnits
              << " TraumaMedicine units\n";
    std::cout << "allocate(explicit int = 5)              -> " << expUnits
              << " WaterTank units\n";

    ReliefCargo& northMedRef = northDepot.stockOf(SupplyType::TraumaMedicine);
    SupplyAllocator::restock(northMedRef, 10);
    IncidentCommander commander("CMD-NEPAL-01");
    commander.forceTriage(northMedRef, TriageLevel::Critical);
    std::cout << "Return-by-ref + call-by-ref restock + IncidentCommander::forceTriage -> "
              << northMedRef.quantity() << " units, triage=" << toString(northMedRef.triage())
              << "\n\n";

    // -------------------------------------------------------------------------
    // 3-10 inside scoped coordinator block to demonstrate destructor trace order
    // -------------------------------------------------------------------------
    std::vector<AuditRecord> auditRecords;
    std::vector<TransitRecord> transitRecords;

    {
        std::cout << "--- [Unit III] Step 3: Fleet Registration & Operational Count ---\n";
        DispatchCoordinator coordinator;
        coordinator.linkDepot(&northDepot);
        coordinator.linkDepot(&southDepot);

        GroundConvoy* truck =
            new GroundConvoy("TRK-01", 4, 1500.0, 450.0, northDepot.location());
        AerialTransport* heli = new AerialTransport("HELI-01", AerialSubtype::MedicalHelicopter, 3,
                                                    900.0, 500.0, 350.0, northDepot.location());
        AerialTransport* quad = new AerialTransport("QUAD-01", AerialSubtype::SARQuadcopter, 2,
                                                    100.0, 40.0, 35.0, northDepot.location());
        AmphibiousCraft* boat =
            new AmphibiousCraft("BOAT-01", 3, 800.0, 300.0, southDepot.location());
        AmphibiousMedicalUnit* amu = new AmphibiousMedicalUnit("AMU-01", 4, 1200.0, 450.0,
                                                               southDepot.location(), 350.0, 6);

        coordinator.registerVehicle(truck);
        coordinator.registerVehicle(heli);
        coordinator.registerVehicle(quad);
        coordinator.registerVehicle(boat);
        coordinator.registerVehicle(amu);

        std::cout << "Registered 5 polymorphic vehicles (incl. diamond AmphibiousMedicalUnit).\n";
        std::cout << "TransportVehicle::operationalCount() = "
                  << TransportVehicle::operationalCount() << "\n\n";

        // ---------------------------------------------------------------------
        // 4. [Unit IV] PriorityDispatchQueue with 6+ DispatchRequests & STL
        // ---------------------------------------------------------------------
        std::cout << "--- [Unit IV] Step 4: PriorityDispatchQueue (UrgentMedicalFirst) ---\n";
        PriorityDispatchQueue<DispatchRequest, UrgentMedicalFirst> queue;
        std::vector<DispatchRequest> requestLog;

        requestLog.push_back(DispatchRequest{"REQ-01", TriageLevel::Routine, 25, 100u,
                                             GeoPoint{27.74, 85.36}, SupplyType::RationKit, 20});
        requestLog.push_back(DispatchRequest{"REQ-02", TriageLevel::Critical, 18, 220u,
                                             GeoPoint{27.80, 85.42}, SupplyType::TraumaMedicine,
                                             15});
        requestLog.push_back(DispatchRequest{"REQ-03", TriageLevel::Urgent, 30, 150u,
                                             GeoPoint{27.68, 85.34}, SupplyType::WaterTank, 4});
        requestLog.push_back(DispatchRequest{"REQ-04", TriageLevel::Critical, 18, 120u,
                                             GeoPoint{27.79, 85.40}, SupplyType::TraumaMedicine,
                                             12});
        requestLog.push_back(DispatchRequest{"REQ-05", TriageLevel::Urgent, 12, 110u,
                                             GeoPoint{27.70, 85.28}, SupplyType::ThermalBlanket,
                                             30});
        requestLog.push_back(DispatchRequest{"REQ-06", TriageLevel::Critical, 40, 260u,
                                             GeoPoint{27.85, 85.45}, SupplyType::TraumaMedicine,
                                             20});

        for (std::size_t i = 0; i < requestLog.size(); ++i) {
            queue.push(requestLog[i]);
        }

        // Demonstrate std::sort, std::find_if, std::accumulate
        std::vector<DispatchRequest> sortedByMass = requestLog;
        std::sort(sortedByMass.begin(), sortedByMass.end(), HeaviestPayloadFirst());
        const std::vector<DispatchRequest>::const_iterator critIt =
            std::find_if(requestLog.begin(), requestLog.end(), [](const DispatchRequest& r) {
                return r.triage == TriageLevel::Critical;
            });
        const double totalRequestedKg =
            std::accumulate(requestLog.begin(), requestLog.end(), 0.0,
                            [](double acc, const DispatchRequest& r) {
                                return acc + estimatedMassKg(r);
                            });

        std::cout << "Queued " << queue.size() << " requests; total estimated mass = "
                  << std::fixed << std::setprecision(1) << totalRequestedKg << " kg; heaviest = "
                  << sortedByMass.back().id << "; first Critical = " << critIt->id << "\n";

        PriorityDispatchQueue<DispatchRequest, UrgentMedicalFirst> previewQueue = queue;
        std::cout << "Pop order (UrgentMedicalFirst):\n";
        while (!previewQueue.empty()) {
            const DispatchRequest& r = previewQueue.top();
            std::cout << "  " << r.id << " | triage=" << std::setw(8) << std::left
                      << toString(r.triage) << " | casualties=" << std::setw(3) << r.casualties
                      << " | t=" << r.requestedAt << " | need=" << toString(r.need) << " x"
                      << r.units << "\n";
            previewQueue.pop();
        }
        std::cout << "\n";

        // ---------------------------------------------------------------------
        // 5. [Unit III] Polymorphic corridor evaluation across 3 corridors
        // ---------------------------------------------------------------------
        std::cout << "--- [Unit III] Step 5: Polymorphic Corridor Evaluation ---\n";
        const Corridor roadCorridor("CORR-ROAD-E", northDepot.location(),
                                    GeoPoint{27.7600, 85.3900}, Terrain::Road, 0.15, false);
        const Corridor rubbleCorridor("CORR-RUBBLE-N", northDepot.location(),
                                      GeoPoint{27.8500, 85.4500}, Terrain::Rubble, 0.90, true);
        const Corridor floodedCorridor("CORR-FLOOD-S", southDepot.location(),
                                       GeoPoint{27.6200, 85.2900}, Terrain::Water, 0.20, false);

        const Corridor corridors[3] = {roadCorridor, rubbleCorridor, floodedCorridor};
        for (int c = 0; c < 3; ++c) {
            std::cout << "Corridor " << corridors[c].id() << " ("
                      << toString(corridors[c].terrain())
                      << ", damage=" << corridors[c].damageLevel()
                      << ", collapsed=" << (corridors[c].isCollapsed() ? "yes" : "no") << "):\n";
            const std::vector<VehicleEvaluationEntry> evals =
                coordinator.evaluateAll(corridors[c]);
            for (std::size_t i = 0; i < evals.size(); ++i) {
                std::cout << "  " << std::setw(8) << std::left << evals[i].vehicleId << " ("
                          << std::setw(21) << evals[i].vehicleKind << ") -> "
                          << (evals[i].evaluation.feasible ? "FEASIBLE" : "BLOCKED ") << " | "
                          << evals[i].evaluation.note << "\n";
            }
        }
        std::cout << "\n";

        // ---------------------------------------------------------------------
        // 6. [Unit IV] Trigger & catch all domain exceptions + recovery
        // ---------------------------------------------------------------------
        std::cout << "--- [Unit IV] Step 6: Exception Handling & Operational Recovery ---\n";

        // 6a. DamagedCorridorException -> reroute by air
        try {
            std::cout << "Attempting GroundConvoy TRK-01 on collapsed rubble corridor...\n";
            truck->dispatch(rubbleCorridor);
        } catch (const DamagedCorridorException& ex) {
            std::cout << "  [CAUGHT DamagedCorridorException] " << ex.what() << "\n";
            std::cout << "  Rerouting highest-priority request via AerialTransport...\n";
            ReliefVehicle* airAssigned = coordinator.assignNext(queue, rubbleCorridor);
            if (airAssigned != nullptr) {
                std::cout << "  Rerouted and dispatched " << airAssigned->id() << " ("
                          << airAssigned->kind() << ").\n";
                transitRecords.push_back(makeTransitRecord(
                    airAssigned->id(), rubbleCorridor.id(), rubbleCorridor.lengthKm(),
                    airAssigned->loadedKg() / 1000.0, 1700001000u));
            }
        }

        // 6b. CargoOverweightException -> IncidentCommander::overridePayloadLimit -> retry
        ReliefCargo heavyWater("WATER-HVY", 550, SupplyType::WaterTank, 70, 25.0,
                               TriageLevel::Urgent);  // 1750 kg > 1500 kg limit
        try {
            std::cout << "Loading 1750 kg WaterTank onto TRK-01 (limit 1500 kg)...\n";
            *truck += heavyWater;
        } catch (const CargoOverweightException& ex) {
            std::cout << "  [CAUGHT CargoOverweightException] " << ex.what() << "\n";
            commander.overridePayloadLimit(*truck, 2000.0);
            std::cout << "  IncidentCommander " << commander.callsign()
                      << " overrode payload limit to 2000.0 kg. Retrying load...\n";
            *truck += heavyWater;
            std::cout << "  Load succeeded: TRK-01 now carrying " << truck->loadedKg() << " kg.\n";
        }
        truck->dispatch(roadCorridor);
        transitRecords.push_back(makeTransitRecord(truck->id(), roadCorridor.id(),
                                                   roadCorridor.lengthKm(),
                                                   truck->loadedKg() / 1000.0, 1700001100u));

        // Also dispatch AMU across flooded corridor
        *amu += ReliefCargo("AMU-MED", 601, SupplyType::TraumaMedicine, 30, 1.5,
                            TriageLevel::Critical);
        amu->dispatch(floodedCorridor);
        transitRecords.push_back(makeTransitRecord(amu->id(), floodedCorridor.id(),
                                                   floodedCorridor.lengthKm(),
                                                   amu->loadedKg() / 1000.0, 1700001200u));

        // 6c. FuelDepletionException
        try {
            GroundConvoy lowFuelTruck("TRK-RESERVE", 1, 1000.0, 2.0, northDepot.location());
            Corridor longCorridor("CORR-LONG", northDepot.location(), GeoPoint{28.2000, 85.8000},
                                  Terrain::Road, 0.0, false);
            std::cout << "Attempting TRK-RESERVE (2.0 L fuel) on long corridor...\n";
            lowFuelTruck.dispatch(longCorridor);
        } catch (const FuelDepletionException& ex) {
            std::cout << "  [CAUGHT FuelDepletionException] " << ex.what() << "\n";
        }

        // 6d. InventoryShortageException
        try {
            std::cout << "Attempting to deduct 9999 TraumaMedicine units from South-Patan-Hub...\n";
            ReliefCargo impossible("REQ-IMPOSS", 999, SupplyType::TraumaMedicine, 9999, 1.5,
                                   TriageLevel::Critical);
            southDepot -= impossible;
        } catch (const InventoryShortageException& ex) {
            std::cout << "  [CAUGHT InventoryShortageException] " << ex.what() << "\n\n";
        }

        // ---------------------------------------------------------------------
        // 7. [Unit II] Deep copy verification & operator==
        // ---------------------------------------------------------------------
        std::cout << "--- [Unit II] Step 7: Deep Copy Verification & operator== ---\n";
        TransportVehicle manifestOrig("TRK-ARCHIVE", 2, 1500.0);
        manifestOrig += ReliefCargo("ARC-01", 701, SupplyType::RationKit, 40, 4.5,
                                    TriageLevel::Routine);
        manifestOrig += ReliefCargo("ARC-02", 702, SupplyType::ThermalBlanket, 60, 1.8,
                                    TriageLevel::Urgent);

        TransportVehicle manifestCopy(manifestOrig);
        std::cout << "Copy equals original initially? "
                  << (manifestCopy == manifestOrig ? "YES" : "NO") << "\n";
        manifestCopy -= ReliefCargo("ARC-01", 701, SupplyType::RationKit, 40, 4.5,
                                    TriageLevel::Routine);
        std::cout << "After unloading ARC-01 from copy: copy.count()=" << manifestCopy.count()
                  << ", original.count()=" << manifestOrig.count()
                  << ", copy == original? " << (manifestCopy == manifestOrig ? "YES" : "NO")
                  << "\n\n";

        // Build AuditRecords from vehicle manifests
        for (std::size_t i = 0; i < manifestOrig.count(); ++i) {
            const ReliefCargo& c = manifestOrig.at(i);
            auditRecords.push_back(makeAuditRecord(
                c.manifestId(), static_cast<std::uint32_t>(c.batchNo()),
                static_cast<std::uint32_t>(c.type()), static_cast<std::uint32_t>(c.quantity()),
                static_cast<std::uint32_t>(c.triage())));
        }
        for (std::size_t i = 0; i < truck->count(); ++i) {
            const ReliefCargo& c = truck->at(i);
            auditRecords.push_back(makeAuditRecord(
                c.manifestId(), static_cast<std::uint32_t>(c.batchNo()),
                static_cast<std::uint32_t>(c.type()), static_cast<std::uint32_t>(c.quantity()),
                static_cast<std::uint32_t>(c.triage())));
        }

        // ---------------------------------------------------------------------
        // 8. [Unit IV] Atomic binary persistence & checksum verification
        // ---------------------------------------------------------------------
        std::cout << "--- [Unit IV] Step 8: Atomic Binary Persistence & Verification ---\n";
        TransitStore transitStore(transitPath);
        AuditStore auditStore(auditPath);

        transitStore.saveAtomic(transitRecords);
        auditStore.saveAtomic(auditRecords);

        const std::vector<TransitRecord> reloadedTransits = transitStore.load();
        const std::vector<AuditRecord> reloadedAudits = auditStore.load();

        const bool transitsMatch = (reloadedTransits == transitRecords);
        const bool auditsMatch = (reloadedAudits == auditRecords);
        std::cout << "Saved and verified " << reloadedTransits.size() << " transit records ("
                  << (transitsMatch ? "MATCH" : "MISMATCH") << ") and " << reloadedAudits.size()
                  << " audit records (" << (auditsMatch ? "MATCH" : "MISMATCH") << ").\n\n";

        // ---------------------------------------------------------------------
        // 9. [Unit IV] Tabular manifest output with custom manipulators
        // ---------------------------------------------------------------------
        std::cout << "--- [Unit IV] Step 9: Tabular Manifests & Dispatched Tonnage ---\n";
        printManifestTable(*truck);
        printManifestTable(*amu);
        printManifestTable(manifestOrig);
        std::cout << "TransportVehicle::totalDispatchedTonnes() = " << std::fixed
                  << std::setprecision(3) << TransportVehicle::totalDispatchedTonnes()
                  << " tonnes\n\n";

        // ---------------------------------------------------------------------
        // 10. [Unit III] Scope exit destroys coordinator & polymorphic fleet
        // ---------------------------------------------------------------------
        std::cout << "--- [Unit III] Step 10: Fleet Destruction & Virtual Destructor Trace ---\n";
    }

    std::cout << "Post-cleanup TransportVehicle::operationalCount() = "
              << TransportVehicle::operationalCount() << "\n";
    return 0;
}

bool readLineTrimmed(std::string& out) {
    if (!std::getline(std::cin, out)) {
        return false;
    }
    while (!out.empty() && std::isspace(static_cast<unsigned char>(out.back()))) {
        out.pop_back();
    }
    return true;
}

bool promptInt(const std::string& prompt, int minVal, int maxVal, int& out) {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!readLineTrimmed(line)) {
            return false;
        }
        std::istringstream iss(line);
        int val = 0;
        char extra = '\0';
        if ((iss >> val) && !(iss >> extra) && val >= minVal && val <= maxVal) {
            out = val;
            return true;
        }
        std::cout << "Invalid input. Enter an integer between " << minVal << " and " << maxVal
                  << ".\n";
    }
}

bool promptDouble(const std::string& prompt, double minVal, double& out) {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!readLineTrimmed(line)) {
            return false;
        }
        std::istringstream iss(line);
        double val = 0.0;
        char extra = '\0';
        if ((iss >> val) && !(iss >> extra) && val >= minVal) {
            out = val;
            return true;
        }
        std::cout << "Invalid input. Enter a number >= " << minVal << ".\n";
    }
}

bool promptNonEmptyString(const std::string& prompt, std::string& out) {
    while (true) {
        std::cout << prompt;
        std::string line;
        if (!readLineTrimmed(line)) {
            return false;
        }
        std::istringstream iss(line);
        std::string token;
        if (iss >> token) {
            out = token;
            return true;
        }
        std::cout << "Invalid input. Value cannot be empty.\n";
    }
}

int runInteractiveMenu() {
    const std::string seedPath = resolveDataFile("seed_inventory.txt");
    const std::string dataPrefix = resolveDataDirPrefix();
    const std::string transitPath = dataPrefix + "transit_log.bin";
    const std::string auditPath = dataPrefix + "manifest_audit.bin";

    DistributionDepot mainDepot("Interactive-Central-Hub", GeoPoint{27.7172, 85.3240});
    DistributionDepot auxDepot("Interactive-Reserve-Hub", GeoPoint{27.6644, 85.3188});
    try {
        loadSeedIntoTwoDepots(seedPath, mainDepot, auxDepot);
    } catch (const ReliefOpsException& ex) {
        std::cerr << "Warning: " << ex.what() << "\n";
    }

    DispatchCoordinator coordinator;
    coordinator.linkDepot(&mainDepot);
    coordinator.linkDepot(&auxDepot);
    coordinator.registerVehicle(new GroundConvoy("TRK-M1", 4, 2000.0, 500.0, mainDepot.location()));
    coordinator.registerVehicle(new AerialTransport("HELI-M1", AerialSubtype::MedicalHelicopter, 3,
                                                  1000.0, 500.0, 350.0, mainDepot.location()));
    coordinator.registerVehicle(
        new AmphibiousMedicalUnit("AMU-M1", 4, 1500.0, 500.0, mainDepot.location()));

    PriorityDispatchQueue<DispatchRequest, UrgentMedicalFirst> queue;
    std::vector<TransitRecord> transitRecords;
    std::vector<AuditRecord> auditRecords;
    const Corridor activeCorridor("CORR-ACTIVE", mainDepot.location(), GeoPoint{27.76, 85.38},
                                  Terrain::Road, 0.1, false);
    std::uint32_t nextTs = 1700002000u;

    while (true) {
        std::cout << "\n=== ERL-HUB Interactive Console ===\n"
                  << "1. View depot stock\n"
                  << "2. Restock depot\n"
                  << "3. Add dispatch request\n"
                  << "4. Dispatch next request\n"
                  << "5. Save transit & audit logs (atomic)\n"
                  << "6. Load & verify logs\n"
                  << "7. Quit\n";

        int choice = 0;
        if (!promptInt("Select option [1-7]: ", 1, 7, choice)) {
            std::cout << "\nEOF received. Exiting menu.\n";
            break;
        }

        if (choice == 1) {
            std::cout << mainDepot << auxDepot;
        } else if (choice == 2) {
            std::string manifestId;
            int batch = 0;
            int supplyInt = 0;
            int qty = 0;
            double unitKg = 0.0;
            int triageInt = 0;
            if (!promptNonEmptyString("Manifest ID: ", manifestId) ||
                !promptInt("Batch number (>=0): ", 0, 1000000, batch) ||
                !promptInt("SupplyType (0=Ration,1=Medicine,2=Water,3=Blanket): ", 0, 3,
                           supplyInt) ||
                !promptInt("Quantity (>=1): ", 1, 100000, qty) ||
                !promptDouble("Unit mass kg (>=0.1): ", 0.1, unitKg) ||
                !promptInt("Triage (0=Routine,1=Urgent,2=Critical): ", 0, 2, triageInt)) {
                break;
            }
            const ReliefCargo cargo(manifestId, batch, static_cast<SupplyType>(supplyInt), qty,
                                    unitKg, static_cast<TriageLevel>(triageInt));
            mainDepot += cargo;
            auditRecords.push_back(makeAuditRecord(
                manifestId, static_cast<std::uint32_t>(batch),
                static_cast<std::uint32_t>(supplyInt), static_cast<std::uint32_t>(qty),
                static_cast<std::uint32_t>(triageInt)));
            std::cout << "Restocked " << qty << " units of "
                      << toString(static_cast<SupplyType>(supplyInt)) << ".\n";
        } else if (choice == 3) {
            std::string reqId;
            int triageInt = 0;
            int casualties = 0;
            int supplyInt = 0;
            int units = 0;
            if (!promptNonEmptyString("Request ID: ", reqId) ||
                !promptInt("Triage (0=Routine,1=Urgent,2=Critical): ", 0, 2, triageInt) ||
                !promptInt("Casualties (>=1): ", 1, 100000, casualties) ||
                !promptInt("SupplyType (0=Ration,1=Medicine,2=Water,3=Blanket): ", 0, 3,
                           supplyInt) ||
                !promptInt("Requested units (>=1): ", 1, 10000, units)) {
                break;
            }
            const DispatchRequest req{reqId,
                                      static_cast<TriageLevel>(triageInt),
                                      casualties,
                                      nextTs++,
                                      activeCorridor.to(),
                                      static_cast<SupplyType>(supplyInt),
                                      units};
            queue.push(req);
            std::cout << "Queued request " << reqId << " (queue size=" << queue.size() << ").\n";
        } else if (choice == 4) {
            if (queue.empty()) {
                std::cout << "Dispatch queue is empty.\n";
                continue;
            }
            const DispatchRequest peekReq = queue.top();
            ReliefVehicle* assigned = coordinator.assignNext(queue, activeCorridor);
            if (assigned == nullptr) {
                std::cout << "No feasible vehicle available for " << peekReq.id << ".\n";
            } else {
                std::cout << "Dispatched " << peekReq.id << " via " << assigned->id() << " ("
                          << assigned->kind() << ").\n";
                transitRecords.push_back(
                    makeTransitRecord(assigned->id(), activeCorridor.id(), activeCorridor.lengthKm(),
                                      assigned->loadedKg() / 1000.0, peekReq.requestedAt));
            }
        } else if (choice == 5) {
            try {
                TransitStore(transitPath).saveAtomic(transitRecords);
                AuditStore(auditPath).saveAtomic(auditRecords);
                std::cout << "Saved " << transitRecords.size() << " transit records and "
                          << auditRecords.size() << " audit records atomically.\n";
            } catch (const PersistenceException& ex) {
                std::cout << "Save error: " << ex.what() << "\n";
            }
        } else if (choice == 6) {
            try {
                const std::vector<TransitRecord> transits = TransitStore(transitPath).load();
                const std::vector<AuditRecord> audits = AuditStore(auditPath).load();
                std::cout << "Verified " << transits.size() << " transit records and "
                          << audits.size() << " audit records.\n";
            } catch (const PersistenceException& ex) {
                std::cout << "Load error: " << ex.what() << "\n";
            }
        } else if (choice == 7) {
            std::cout << "Shutting down ERL-HUB interactive console.\n";
            break;
        }
    }

    return 0;
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc == 1) {
        return runDisasterScenario();
    }
    if (argc == 2 && std::string(argv[1]) == "--menu") {
        return runInteractiveMenu();
    }
    std::cerr << "Usage: " << argv[0] << " [--menu]\n";
    return 1;
}
