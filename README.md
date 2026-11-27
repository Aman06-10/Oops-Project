# ERL-HUB: Post-Earthquake Emergency Relief Logistics Hub

A C++ object-oriented programming project that simulates how relief supplies, vehicles and depots are managed and dispatched after an earthquake.

It uses only the C++ standard library (no external dependencies) and works with C++11, C++14 and C++17.

## How to Build and Run

```bash
# Build
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j

# Run the tests
ctest --test-dir build --output-on-failure

# Run the earthquake scenario
./build/erl_hub

# Run the interactive menu
./build/erl_hub --menu
```

No CMake? Use the Makefile instead:

```bash
make          # build
make test     # run all tests
make clean    # remove build files
```

## Project Structure

- `include/reliefops/` - header files
- `src/` - implementation files
- `apps/erl_hub_main.cpp` - main program (scenario and menu)
- `tests/` - unit tests
- `data/seed_inventory.txt` - starting relief inventory
- `docs/` - UML class diagram and sample output
- `scripts/` - helper build and leak-check scripts

## OOP Concepts Used

| Unit | Concepts | Where to find them |
| ---- | -------- | ------------------ |
| **Unit I** | Namespaces, function overloading, call/return by reference, inline functions, friend class | `core/`, `inventory/SupplyAllocator`, `core/InlineUtils.hpp`, `core/IncidentCommander` |
| **Unit II** | Encapsulation, Rule of 3/5, static members, operator overloading | `ReliefCargo`, `TransportVehicle`, `DistributionDepot` |
| **Unit III** | Composition, abstract classes, polymorphism, virtual base (diamond) inheritance, virtual destructors | `logistics/vehicles/` (`ReliefVehicle`, `AerialTransport`, `GroundConvoy`, `AmphibiousCraft`, `AmphibiousMedicalUnit`) |
| **Unit IV** | Custom exceptions, binary file handling, template container, STL, stream manipulators | `exceptions/`, `persistence/`, `dispatch/PriorityDispatchQueue.hpp`, `io/Manipulators.hpp` |

## Documentation

- UML class diagram: `docs/uml/class_diagram.puml`
- Sample output: `docs/sample_output.txt`

## Author

Aman06-10   meetmiglani1
