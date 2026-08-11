#include "smart_equipment/csv_equipment_repository.hpp"
#include "smart_equipment/power_tool.hpp"
#include "smart_equipment/sensor.hpp"
#include "smart_equipment/vehicle.hpp"

#include <chrono>
#include <cmath>
#include <filesystem>
#include <functional>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

int failures{};
int assertions{};

void check(bool condition, std::string_view expression, int line) {
    ++assertions;
    if (!condition) {
        ++failures;
        std::cerr << "FAIL line " << line << ": " << expression << '\n';
    }
}

#define CHECK(expression) check((expression), #expression, __LINE__)

template <typename Exception, typename Callable>
void checkThrows(Callable&& callable, std::string_view expression, int line) {
    ++assertions;
    try {
        std::invoke(std::forward<Callable>(callable));
    } catch (const Exception&) {
        return;
    } catch (...) {
        ++failures;
        std::cerr << "FAIL line " << line << ": " << expression << " threw the wrong exception\n";
        return;
    }
    ++failures;
    std::cerr << "FAIL line " << line << ": " << expression << " did not throw\n";
}

#define CHECK_THROWS(exception, expression)                                                          \
    checkThrows<exception>([&] { static_cast<void>(expression); }, #expression, __LINE__)

void testDateValueObject() {
    const sem::Date leapDay = sem::Date::parse("2024-02-29");
    CHECK(leapDay.toString() == "2024-02-29");
    CHECK(leapDay.addDays(1).toString() == "2024-03-01");
    CHECK(leapDay.daysUntil(sem::Date{2024, 3, 10}) == 10);
    CHECK_THROWS(std::invalid_argument, sem::Date::parse("2023-02-29"));
    CHECK_THROWS(std::invalid_argument, sem::Date::parse("29-02-2024"));
}

void testPolymorphismAndMaintenanceRules() {
    std::unique_ptr<sem::Equipment> sensor = std::make_unique<sem::Sensor>(
        "S-1", "Pressure Sensor", "Line A", sem::Date{2025, 1, 1}, "bar", 0.1, true);
    std::unique_ptr<sem::Equipment> vehicle = std::make_unique<sem::Vehicle>(
        "V-1", "Forklift", "Warehouse", sem::Date{2025, 1, 1}, "FL-10", 12'000.0, "electric");
    std::unique_ptr<sem::Equipment> tool = std::make_unique<sem::PowerTool>(
        "T-1", "Drill", "Workshop", sem::Date{2025, 1, 1}, 800, true);

    CHECK(sensor->type() == sem::EquipmentType::sensor);
    CHECK(vehicle->type() == sem::EquipmentType::vehicle);
    CHECK(tool->type() == sem::EquipmentType::powerTool);
    CHECK(sensor->maintenanceIntervalDays() == 90);
    CHECK(vehicle->maintenanceIntervalDays() == 180);
    CHECK(tool->maintenanceIntervalDays() == 120);
    CHECK(!sensor->isMaintenanceDue(sem::Date{2025, 3, 31}));
    CHECK(sensor->isMaintenanceDue(sem::Date{2025, 4, 1}));

    sensor->addMaintenanceRecord(
        sem::MaintenanceRecord{sem::Date{2025, 4, 2}, "Technician", "Calibrated", 100.0});
    CHECK((sensor->nextMaintenanceDate() == sem::Date{2025, 7, 1}));
    CHECK(!sensor->isMaintenanceDue(sem::Date{2025, 6, 30}));
}

void testManagerAndStatusTransitions() {
    sem::EquipmentManager manager;
    manager.add(std::make_unique<sem::Sensor>(
        "S-1", "Temperature Sensor", "Line A", sem::Date{2025, 1, 1}, "C", 0.2, false));
    manager.add(std::make_unique<sem::PowerTool>(
        "T-1", "Saw", "Workshop", sem::Date{2025, 2, 1}, 1'400, false));

    CHECK(manager.size() == 2U);
    CHECK(manager.contains("S-1"));
    CHECK(!manager.contains("missing"));
    CHECK_THROWS(sem::DuplicateEquipmentError,
                 manager.add(std::make_unique<sem::Sensor>(
                     "S-1", "Duplicate", "Line B", sem::Date{2025, 1, 1}, "C", 0.2, true)));
    CHECK_THROWS(sem::EquipmentNotFoundError, manager.find("missing"));

    sem::Equipment& sensor = manager.find("S-1");
    sensor.changeStatus(sem::EquipmentStatus::inUse);
    sensor.changeStatus(sem::EquipmentStatus::underMaintenance);
    sensor.changeStatus(sem::EquipmentStatus::available);
    sensor.changeStatus(sem::EquipmentStatus::retired);
    CHECK_THROWS(std::logic_error, sensor.changeStatus(sem::EquipmentStatus::available));

    const sem::FleetSummary summary = manager.summary();
    CHECK(summary.total == 2U);
    CHECK(summary.retired == 1U);
    CHECK(summary.available == 1U);
    CHECK(manager.remove("T-1"));
    CHECK(!manager.remove("T-1"));
}

void testCsvRepositoryRoundTrip() {
    const auto suffix = std::chrono::steady_clock::now().time_since_epoch().count();
    const std::filesystem::path path =
        std::filesystem::temp_directory_path() / ("sem-test-" + std::to_string(suffix) + ".csv");

    sem::EquipmentManager original;
    auto sensor = std::make_unique<sem::Sensor>("S-CSV",
                                                "Temperature, \"Critical\"",
                                                "Line A",
                                                sem::Date{2025, 1, 15},
                                                "C",
                                                0.25,
                                                true,
                                                sem::EquipmentStatus::underMaintenance);
    sensor->addMaintenanceRecord(
        sem::MaintenanceRecord{sem::Date{2025, 3, 1}, "A. Smith", "Calibration, stage 1", 125.75});
    original.add(std::move(sensor));

    sem::CsvEquipmentRepository repository;
    repository.save(original, path);
    sem::EquipmentManager restored = repository.load(path);

    CHECK(restored.size() == 1U);
    const sem::Equipment& equipment = restored.find("S-CSV");
    CHECK(equipment.name() == "Temperature, \"Critical\"");
    CHECK(equipment.status() == sem::EquipmentStatus::underMaintenance);
    CHECK(equipment.maintenanceHistory().size() == 1U);
    CHECK(std::abs(equipment.maintenanceHistory().front().cost() - 125.75) < 0.0001);
    const auto* restoredSensor = dynamic_cast<const sem::Sensor*>(&equipment);
    CHECK(restoredSensor != nullptr);
    CHECK(restoredSensor != nullptr && restoredSensor->wireless());
    CHECK(restoredSensor != nullptr && std::abs(restoredSensor->accuracy() - 0.25) < 0.0001);

    const bool removed = std::filesystem::remove(path);
    CHECK(removed);
}

} // namespace

int main() {
    testDateValueObject();
    testPolymorphismAndMaintenanceRules();
    testManagerAndStatusTransitions();
    testCsvRepositoryRoundTrip();

    if (failures == 0) {
        std::cout << "All " << assertions << " assertions passed.\n";
        return 0;
    }
    std::cerr << failures << " of " << assertions << " assertions failed.\n";
    return 1;
}
