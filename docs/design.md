# Design

## Class model

```mermaid
classDiagram
    class Equipment {
        <<abstract>>
        -id
        -name
        -location
        -status
        -maintenanceHistory
        +changeStatus()
        +addMaintenanceRecord()
        +isMaintenanceDue() bool
        +maintenanceIntervalDays()* int
        +estimatedMaintenanceCost()* double
    }

    class Sensor
    class Vehicle
    class PowerTool
    class EquipmentManager {
        -equipment
        +add()
        +find()
        +maintenanceDue()
        +summary()
    }
    class EquipmentRepository {
        <<interface>>
        +load()* EquipmentManager
        +save()*
    }
    class CsvEquipmentRepository
    class MaintenanceRecord

    Equipment <|-- Sensor
    Equipment <|-- Vehicle
    Equipment <|-- PowerTool
    EquipmentManager *-- Equipment
    Equipment *-- MaintenanceRecord
    EquipmentRepository <|.. CsvEquipmentRepository
```

## Responsibilities

| Component | Responsibility |
|---|---|
| `Equipment` | Protect common identity and lifecycle state, own service history, and expose the polymorphic maintenance contract. |
| Concrete equipment classes | Store type-specific data and implement service interval, cost, and specification behavior. |
| `EquipmentManager` | Own the inventory, enforce unique IDs, perform queries, and aggregate reports. |
| `EquipmentRepository` | Isolate the domain model from storage technology. |
| `CsvEquipmentRepository` | Serialize and reconstruct the complete polymorphic object graph. |
| `Date` and `MaintenanceRecord` | Represent validated domain values instead of passing unstructured strings throughout the application. |
| CLI | Translate user commands into domain operations; it contains no persistence or maintenance rules. |

## Key design choices

### Ownership

`EquipmentManager` stores `std::unique_ptr<Equipment>`. This makes ownership explicit, prevents slicing of derived objects, and enables runtime polymorphism without manual memory management.

### Invariants

Objects reject invalid state at their boundaries:

- IDs, names, locations, technicians, and descriptions cannot be blank.
- Dates must be valid ISO calendar dates.
- Maintenance cannot predate purchase.
- Numeric measurements cannot be negative or invalid.
- Duplicate equipment IDs are rejected.
- Retired equipment cannot silently return to active service.

### Open/closed extension points

The domain is open to new equipment and persistence implementations through abstract interfaces. Existing manager logic can process new equipment types through `Equipment` references, so reporting and maintenance queries do not require type switches.

The CSV adapter necessarily identifies concrete types while reconstructing objects. This knowledge is confined to the infrastructure boundary instead of leaking into the manager or CLI.

### Persistence

The CSV file starts with a version marker and uses separate equipment and maintenance rows. Fields are quoted according to CSV rules, and malformed files report the failing line number. The format is intentionally readable and requires no third-party dependency.

## Testing strategy

The test executable covers:

- calendar validation and date arithmetic;
- virtual dispatch across all concrete equipment types;
- maintenance scheduling and history;
- lifecycle transition rules;
- duplicate and missing-ID errors;
- aggregate inventory behavior; and
- lossless CSV round trips, including quoted fields.

GitHub Actions compiles and runs the suite with both GCC and Clang, strict warnings, and warnings-as-errors.
