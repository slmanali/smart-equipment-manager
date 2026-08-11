#include "smart_equipment/csv_equipment_repository.hpp"
#include "smart_equipment/power_tool.hpp"
#include "smart_equipment/sensor.hpp"
#include "smart_equipment/vehicle.hpp"

#include <filesystem>
#include <iomanip>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

using sem::CsvEquipmentRepository;
using sem::Date;
using sem::Equipment;
using sem::EquipmentManager;
using sem::MaintenanceRecord;

void printHelp(std::ostream& output) {
    output << "Smart Equipment Manager\n\n"
           << "Usage:\n"
           << "  sem seed <file>\n"
           << "  sem list <file>\n"
           << "  sem due <file> [YYYY-MM-DD]\n"
           << "  sem summary <file> [YYYY-MM-DD]\n"
           << "  sem add-sensor <file> <id> <name> <location> <date> <unit> <accuracy> <wireless>\n"
           << "  sem add-vehicle <file> <id> <name> <location> <date> <registration> <km> <fuel>\n"
           << "  sem add-power-tool <file> <id> <name> <location> <date> <watts> <battery>\n"
           << "  sem set-status <file> <id> <status>\n"
           << "  sem maintain <file> <id> <date> <technician> <cost> <description>\n\n"
           << "Statuses: available, in-use, under-maintenance, retired\n"
           << "Tip: quote arguments that contain spaces.\n";
}

void printEquipment(const EquipmentManager& manager) {
    std::cout << std::left << std::setw(12) << "ID" << std::setw(13) << "TYPE" << std::setw(22)
              << "NAME" << std::setw(20) << "LOCATION" << std::setw(20) << "STATUS"
              << "NEXT SERVICE\n";
    std::cout << std::string(99, '-') << '\n';
    for (const Equipment& item : manager.all()) {
        std::cout << std::left << std::setw(12) << item.id() << std::setw(13)
                  << sem::toString(item.type()) << std::setw(22) << item.name() << std::setw(20)
                  << item.location() << std::setw(20) << sem::toString(item.status())
                  << item.nextMaintenanceDate().toString() << '\n';
    }
}

void printDue(const EquipmentManager& manager, const Date& referenceDate) {
    const auto due = manager.maintenanceDue(referenceDate);
    std::cout << "Maintenance due on " << referenceDate.toString() << ": " << due.size() << "\n";
    for (const Equipment& item : due) {
        std::cout << "  " << item.id() << " | " << item.name() << " | due "
                  << item.nextMaintenanceDate().toString() << " | estimated $" << std::fixed
                  << std::setprecision(2) << item.estimatedMaintenanceCost() << '\n';
    }
}

EquipmentManager sampleData() {
    EquipmentManager manager;
    auto sensor = std::make_unique<sem::Sensor>("SEN-001",
                                                "Temperature Sensor",
                                                "Production Line A",
                                                Date{2025, 1, 15},
                                                "C",
                                                0.2,
                                                true);
    sensor->addMaintenanceRecord(
        MaintenanceRecord{Date{2025, 4, 10}, "A. Petrov", "Calibration and battery check", 135.0});
    manager.add(std::move(sensor));

    manager.add(std::make_unique<sem::Vehicle>("VEH-001",
                                               "Warehouse Forklift",
                                               "Main Warehouse",
                                               Date{2024, 11, 3},
                                               "FL-042",
                                               18'500.0,
                                               "electric",
                                               sem::EquipmentStatus::inUse));
    manager.add(std::make_unique<sem::PowerTool>("TOOL-001",
                                                 "Cordless Drill",
                                                 "Workshop 2",
                                                 Date{2025, 2, 1},
                                                 850,
                                                 true));
    return manager;
}

double parseCost(std::string_view value) {
    std::size_t processed{};
    double cost{};
    try {
        cost = std::stod(std::string{value}, &processed);
    } catch (const std::exception&) {
        throw std::invalid_argument("Cost must be a number");
    }
    if (processed != value.size() || cost < 0.0) {
        throw std::invalid_argument("Cost must be a non-negative number");
    }
    return cost;
}

double parsePositiveNumber(std::string_view value, std::string_view fieldName) {
    const double result = parseCost(value);
    if (result <= 0.0) {
        throw std::invalid_argument(std::string(fieldName) + " must be greater than zero");
    }
    return result;
}

int parsePositiveInteger(std::string_view value, std::string_view fieldName) {
    std::size_t processed{};
    int result{};
    try {
        result = std::stoi(std::string{value}, &processed);
    } catch (const std::exception&) {
        throw std::invalid_argument(std::string(fieldName) + " must be an integer");
    }
    if (processed != value.size() || result <= 0) {
        throw std::invalid_argument(std::string(fieldName) + " must be a positive integer");
    }
    return result;
}

bool parseBoolean(std::string_view value, std::string_view fieldName) {
    if (value == "true" || value == "yes" || value == "1") {
        return true;
    }
    if (value == "false" || value == "no" || value == "0") {
        return false;
    }
    throw std::invalid_argument(std::string(fieldName) + " must be true or false");
}

Date optionalReferenceDate(int argc, char* argv[], int index) {
    return argc > index ? Date::parse(argv[index]) : Date::today();
}

int run(int argc, char* argv[]) {
    if (argc < 2 || std::string_view{argv[1]} == "help" || std::string_view{argv[1]} == "--help") {
        printHelp(std::cout);
        return 0;
    }
    if (argc < 3) {
        throw std::invalid_argument("A data file is required");
    }

    const std::string command{argv[1]};
    const std::filesystem::path path{argv[2]};
    CsvEquipmentRepository repository;

    if (command == "seed") {
        if (argc != 3) {
            throw std::invalid_argument("Usage: sem seed <file>");
        }
        repository.save(sampleData(), path);
        std::cout << "Created sample inventory at " << path << '\n';
        return 0;
    }

    EquipmentManager manager = repository.load(path);
    if (command == "list") {
        if (argc != 3) {
            throw std::invalid_argument("Usage: sem list <file>");
        }
        printEquipment(manager);
    } else if (command == "due") {
        if (argc > 4) {
            throw std::invalid_argument("Usage: sem due <file> [YYYY-MM-DD]");
        }
        printDue(manager, optionalReferenceDate(argc, argv, 3));
    } else if (command == "summary") {
        if (argc > 4) {
            throw std::invalid_argument("Usage: sem summary <file> [YYYY-MM-DD]");
        }
        const Date referenceDate = optionalReferenceDate(argc, argv, 3);
        const sem::FleetSummary summary = manager.summary();
        std::cout << "Total: " << summary.total << " | available: " << summary.available
                  << " | in use: " << summary.inUse
                  << " | maintenance: " << summary.underMaintenance
                  << " | retired: " << summary.retired << '\n'
                  << "Estimated due-maintenance budget: $" << std::fixed << std::setprecision(2)
                  << manager.estimatedMaintenanceBudget(referenceDate) << '\n';
    } else if (command == "add-sensor") {
        if (argc != 10) {
            throw std::invalid_argument(
                "Usage: sem add-sensor <file> <id> <name> <location> <date> <unit> <accuracy> <wireless>");
        }
        manager.add(std::make_unique<sem::Sensor>(argv[3],
                                                  argv[4],
                                                  argv[5],
                                                  Date::parse(argv[6]),
                                                  argv[7],
                                                  parsePositiveNumber(argv[8], "Accuracy"),
                                                  parseBoolean(argv[9], "Wireless flag")));
        repository.save(manager, path);
        std::cout << "Added sensor " << argv[3] << '\n';
    } else if (command == "add-vehicle") {
        if (argc != 10) {
            throw std::invalid_argument(
                "Usage: sem add-vehicle <file> <id> <name> <location> <date> <registration> <km> <fuel>");
        }
        manager.add(std::make_unique<sem::Vehicle>(argv[3],
                                                   argv[4],
                                                   argv[5],
                                                   Date::parse(argv[6]),
                                                   argv[7],
                                                   parseCost(argv[8]),
                                                   argv[9]));
        repository.save(manager, path);
        std::cout << "Added vehicle " << argv[3] << '\n';
    } else if (command == "add-power-tool") {
        if (argc != 9) {
            throw std::invalid_argument(
                "Usage: sem add-power-tool <file> <id> <name> <location> <date> <watts> <battery>");
        }
        manager.add(std::make_unique<sem::PowerTool>(argv[3],
                                                     argv[4],
                                                     argv[5],
                                                     Date::parse(argv[6]),
                                                     parsePositiveInteger(argv[7], "Power rating"),
                                                     parseBoolean(argv[8], "Battery flag")));
        repository.save(manager, path);
        std::cout << "Added power tool " << argv[3] << '\n';
    } else if (command == "set-status") {
        if (argc != 5) {
            throw std::invalid_argument("Usage: sem set-status <file> <id> <status>");
        }
        Equipment& equipment = manager.find(argv[3]);
        equipment.changeStatus(sem::statusFromString(argv[4]));
        repository.save(manager, path);
        std::cout << equipment.id() << " is now " << sem::toString(equipment.status()) << '\n';
    } else if (command == "maintain") {
        if (argc != 8) {
            throw std::invalid_argument(
                "Usage: sem maintain <file> <id> <date> <technician> <cost> <description>");
        }
        Equipment& equipment = manager.find(argv[3]);
        equipment.addMaintenanceRecord(
            MaintenanceRecord{Date::parse(argv[4]), argv[5], argv[7], parseCost(argv[6])});
        if (equipment.status() == sem::EquipmentStatus::underMaintenance) {
            equipment.changeStatus(sem::EquipmentStatus::available);
        }
        repository.save(manager, path);
        std::cout << "Recorded maintenance for " << equipment.id() << '\n';
    } else {
        throw std::invalid_argument("Unknown command: " + command);
    }
    return 0;
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        return run(argc, argv);
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << "\n\n";
        printHelp(std::cerr);
        return 1;
    }
}
