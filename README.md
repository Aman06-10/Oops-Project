# ERL-HUB: Post-Earthquake Multi-Agency Emergency Relief Logistics Hub

ERL-HUB is a modular C++11/14/17 object-oriented disaster-logistics simulation and dispatch engine built with zero external dependencies, strict compiler warnings (`-Wall -Wextra -Wpedantic -Werror`), atomic binary persistence, and unit-level verification.

## Build & Run

### CMake (Recommended)
```bash
# Build with default C++17
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure

# Run scripted earthquake scenario
./build/erl_hub

# Run interactive console menu
./build/erl_hub --menu
```

### Multi-Standard Verification (C++11, C++14, C++17)
```bash
./scripts/build_all_standards.sh
```

### Debug Sanitizers (ASan + UBSan)
```bash
cmake -S . -B build_debug -DCMAKE_BUILD_TYPE=Debug -DERL_ENABLE_SANITIZERS=ON
cmake --build build_debug -j
ctest --test-dir build_debug --output-on-failure
./build_debug/erl_hub
```

### Fallback Makefile
```bash
make            # builds build_make/c++17/erl_hub and test binaries
make test       # runs all unit tests
make debug      # builds and tests with -g -fsanitize=address,undefined
make std11      # builds and tests with -std=c++11
make std14      # builds and tests with -std=c++14
make std17      # builds and tests with -std=c++17
make clean
```

### Valgrind Leak Check
```bash
./scripts/run_valgrind.sh
```

## Project Layout
- `include/reliefops/` — Public headers organized by namespace (`core`, `exceptions`, `inventory`, `logistics`, `dispatch`, `persistence`, `io`).
- `src/` — Implementation files mirroring `include/reliefops/`.
- `apps/erl_hub_main.cpp` — Scripted 10-step disaster scenario and `--menu` interactive console.
- `tests/` — Dependency-free unit tests (`TestFramework.hpp`, `test_unit1_core.cpp` .. `test_unit4_streams_stl.cpp`).
- `data/seed_inventory.txt` — Seed relief inventory loaded via `operator>>`.
- `docs/` — UML class diagram (`docs/uml/class_diagram.puml`) and captured run output (`docs/sample_output.txt`).

## Syllabus-to-File Mapping

| Unit | Concept / Requirement | Key Files & Symbols |
| :--- | :--- | :--- |
| **Unit I** | Namespaces & forward declarations | `include/reliefops/core/Types.hpp` (`ReliefOps`, `Inventory`, `Logistics`, `Dispatch`, `Exceptions`, `Persistence`, `IO`, fwd-decl `IncidentCommander`) |
| **Unit I** | Function overloading | `include/reliefops/inventory/SupplyAllocator.hpp`, `src/inventory/SupplyAllocator.cpp` (`allocate` for `VolumeMission`, `TriageMission`, `int`) |
| **Unit I** | Call by reference & return by reference | `SupplyAllocator::restock(ReliefCargo&, int)`, `ReliefCargo::quantity()`, `DistributionDepot::stockOf(SupplyType)` |
| **Unit I** | Inline functions | `include/reliefops/core/InlineUtils.hpp` (`haversineKm`, `payloadUtilisation`, `fuelRequired`) |
| **Unit I** | `friend class` privileged overrides | `include/reliefops/core/IncidentCommander.hpp`, `src/core/IncidentCommander.cpp` (`forceTriage`, `overridePayloadLimit`, `requisition`) |
| **Unit II** | Encapsulated ADT | `include/reliefops/inventory/ReliefCargo.hpp`, `src/inventory/ReliefCargo.cpp` |
| **Unit II** | Raw dynamic array, Rule of 3/5, copy-and-swap | `include/reliefops/logistics/TransportVehicle.hpp`, `src/logistics/TransportVehicle.cpp` (`ReliefCargo* manifest_`, copy/move ctors, `operator=`, virtual dtor) |
| **Unit II** | Static data members & methods | `TransportVehicle::s_operational`, `s_dispatchedTonnes`, `operationalCount()`, `totalDispatchedTonnes()` |
| **Unit II** | Operator overloading (`+=`, `-=`, `==`, `<<`, `>>`) | `ReliefCargo` (`==`, `<<`, `>>`), `DistributionDepot` (`+=`, `-=`, `<<`, `>>`), `TransportVehicle` (`+=`, `-=`, `==`, `<<`, `>>`) |
| **Unit III** | Containership (composition) | `ReliefVehicle` embeds `GPSBeacon` and `EmergencyLifeSupportUnit` (`include/reliefops/logistics/components/`) |
| **Unit III** | Abstract base, pure virtuals, runtime polymorphism | `include/reliefops/logistics/vehicles/ReliefVehicle.hpp`, `AerialTransport`, `GroundConvoy`, `AmphibiousCraft`, `DispatchCoordinator::evaluateAll()` |
| **Unit III** | Virtual base diamond inheritance | `include/reliefops/logistics/vehicles/AmphibiousMedicalUnit.hpp`, `src/logistics/vehicles/AmphibiousMedicalUnit.cpp` |
| **Unit III** | Virtual destructor cleanup | `ReliefVehicle::~ReliefVehicle()`, `DispatchCoordinator::~DispatchCoordinator()` |
| **Unit IV** | Custom `std::exception` hierarchy & strong guarantees | `include/reliefops/exceptions/ReliefExceptions.hpp` (`ReliefOpsException` + 5 derived domain exceptions) |
| **Unit IV** | Atomic binary `std::fstream` persistence & checksums | `include/reliefops/persistence/BinaryRecords.hpp`, `AuditStore.hpp` (`saveAtomic`, `load`, field-by-field I/O, FNV-1a) |
| **Unit IV** | Header-only template container | `include/reliefops/dispatch/PriorityDispatchQueue.hpp` (`std::vector` + `std::push_heap`/`pop_heap`) |
| **Unit IV** | STL containers, algorithms & functors | `EnumHash` + `std::unordered_map`, `std::vector`, `std::sort`, `std::find_if`, `std::accumulate`, `UrgentMedicalFirst`, `HeaviestPayloadFirst` |
| **Unit IV** | User-defined stream manipulators | `include/reliefops/io/Manipulators.hpp`, `src/io/Manipulators.cpp` (`manifestHeader`, `rule`, `col(w)`) |
