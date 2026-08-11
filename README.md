# Smart Equipment Manager

[![CI](https://github.com/slmanali/smart-equipment-manager/actions/workflows/ci.yml/badge.svg)](https://github.com/slmanali/smart-equipment-manager/actions/workflows/ci.yml)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C.svg)](https://isocpp.org/)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

A dependency-free C++20 command-line application for tracking industrial equipment, lifecycle state, and preventive maintenance. The project is designed as a practical demonstration of object-oriented programming rather than a collection of disconnected classroom examples.

## What it does

- Manages sensors, vehicles, and power tools through one common interface.
- Enforces valid lifecycle transitions such as available -> in use -> maintenance.
- Calculates the next service date using type-specific maintenance policies.
- Records maintenance history and estimates the current service budget.
- Saves and restores the complete inventory using a human-readable CSV format.
- Validates dates, numbers, state changes, duplicate IDs, and malformed data.
- Includes a self-contained automated test suite and a GCC/Clang CI matrix.

## OOP principles demonstrated

| Principle | Implementation |
|---|---|
| Encapsulation | `Equipment`, `Date`, and `MaintenanceRecord` protect their state and enforce invariants through public behavior. |
| Abstraction | `Equipment` and `EquipmentRepository` define stable interfaces independent of concrete equipment and storage types. |
| Inheritance | `Sensor`, `Vehicle`, and `PowerTool` specialize the common `Equipment` base class. |
| Polymorphism | Maintenance intervals, cost estimates, type information, and specifications are resolved through virtual functions. |
| Composition | `EquipmentManager` owns equipment objects, while each equipment object owns its maintenance history. |
| Dependency inversion | Application code depends on the repository abstraction; `CsvEquipmentRepository` supplies the persistence implementation. |

See [docs/design.md](docs/design.md) for the class diagram and design rationale.

## Build and test

Requirements:

- A C++20 compiler (GCC 11+, Clang 14+, or a recent MSVC)
- CMake 3.20+

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

The executable is `build/sem` on Linux and macOS, or `build/Release/sem.exe` with a multi-configuration Windows generator.

## Quick start

Create a sample inventory:

```bash
./build/sem seed equipment.csv
./build/sem list equipment.csv
```

Example output:

```text
ID          TYPE         NAME                  LOCATION            STATUS              NEXT SERVICE
---------------------------------------------------------------------------------------------------
SEN-001     sensor       Temperature Sensor    Production Line A   available           2025-07-09
VEH-001     vehicle      Warehouse Forklift    Main Warehouse      in-use              2025-05-02
TOOL-001    power-tool   Cordless Drill        Workshop 2          available           2025-06-01
```

Find equipment requiring service and calculate the budget:

```bash
./build/sem due equipment.csv 2025-08-01
./build/sem summary equipment.csv 2025-08-01
```

Add new equipment:

```bash
./build/sem add-sensor equipment.csv SEN-002 "Pressure Sensor" "Line B" 2025-05-01 bar 0.1 false
./build/sem add-vehicle equipment.csv VEH-002 "Service Van" "North Depot" 2025-04-10 VAN-22 1500 diesel
./build/sem add-power-tool equipment.csv TOOL-002 "Circular Saw" "Workshop 1" 2025-06-01 1400 false
```

Update the lifecycle and record completed maintenance:

```bash
./build/sem set-status equipment.csv SEN-002 under-maintenance
./build/sem maintain equipment.csv SEN-002 2025-07-01 "A. Smith" 90.50 "Calibration completed"
```

Run `./build/sem --help` for the complete command reference. Arguments containing spaces must be quoted.

## Project structure

```text
.
├── .github/workflows/ci.yml      # GCC and Clang build/test matrix
├── docs/design.md                # Architecture and design rationale
├── examples/equipment.csv        # Ready-to-use sample inventory
├── include/smart_equipment/      # Public interfaces
├── src/                          # Domain, persistence, and CLI implementation
├── tests/test_main.cpp           # Dependency-free automated tests
└── CMakeLists.txt
```

## Extending the design

A new equipment type only needs to derive from `Equipment` and implement its maintenance behavior and specification. A new storage backend can derive from `EquipmentRepository` without changing the domain manager.

Possible next iterations include a JSON or SQLite repository, role-based users, maintenance work orders, REST integration, and a Qt desktop interface.

## License

This project is available under the [MIT License](LICENSE).
