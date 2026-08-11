#include "smart_equipment/csv_equipment_repository.hpp"

#include "smart_equipment/power_tool.hpp"
#include "smart_equipment/sensor.hpp"
#include "smart_equipment/vehicle.hpp"

#include <charconv>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace sem {
namespace {

std::string csvEscape(std::string_view value) {
    if (value.find_first_of(",\"") == std::string_view::npos) {
        return std::string{value};
    }

    std::string result{"\""};
    for (const char character : value) {
        if (character == '"') {
            result += "\"\"";
        } else {
            result += character;
        }
    }
    result += '"';
    return result;
}

void writeRow(std::ostream& output, const std::vector<std::string>& fields) {
    for (std::size_t index = 0; index < fields.size(); ++index) {
        if (index != 0U) {
            output << ',';
        }
        output << csvEscape(fields[index]);
    }
    output << '\n';
}

std::vector<std::string> parseRow(std::string_view line) {
    std::vector<std::string> fields;
    std::string field;
    bool quoted = false;

    for (std::size_t index = 0; index < line.size(); ++index) {
        const char character = line[index];
        if (quoted) {
            if (character == '"') {
                if (index + 1U < line.size() && line[index + 1U] == '"') {
                    field += '"';
                    ++index;
                } else {
                    quoted = false;
                }
            } else {
                field += character;
            }
        } else if (character == ',' ) {
            fields.push_back(std::move(field));
            field.clear();
        } else if (character == '"' && field.empty()) {
            quoted = true;
        } else {
            field += character;
        }
    }

    if (quoted) {
        throw std::runtime_error("Unterminated quoted CSV field");
    }
    fields.push_back(std::move(field));
    return fields;
}

std::string formatDouble(double value) {
    std::ostringstream output;
    output << std::setprecision(std::numeric_limits<double>::max_digits10) << value;
    return output.str();
}

double parseDouble(std::string_view value, std::string_view fieldName) {
    std::size_t processed{};
    double result{};
    try {
        result = std::stod(std::string{value}, &processed);
    } catch (const std::exception&) {
        throw std::runtime_error("Invalid " + std::string(fieldName) + ": " + std::string(value));
    }
    if (processed != value.size() || !std::isfinite(result)) {
        throw std::runtime_error("Invalid " + std::string(fieldName) + ": " + std::string(value));
    }
    return result;
}

int parseInt(std::string_view value, std::string_view fieldName) {
    int result{};
    const auto [pointer, error] = std::from_chars(value.data(), value.data() + value.size(), result);
    if (error != std::errc{} || pointer != value.data() + value.size()) {
        throw std::runtime_error("Invalid " + std::string(fieldName) + ": " + std::string(value));
    }
    return result;
}

bool parseBool(std::string_view value, std::string_view fieldName) {
    if (value == "true" || value == "1") {
        return true;
    }
    if (value == "false" || value == "0") {
        return false;
    }
    throw std::runtime_error("Invalid " + std::string(fieldName) + ": " + std::string(value));
}

void saveEquipment(std::ostream& output, const Equipment& equipment) {
    std::vector<std::string> row{
        "EQUIPMENT",
        toString(equipment.type()),
        equipment.id(),
        equipment.name(),
        equipment.location(),
        equipment.purchaseDate().toString(),
        toString(equipment.status()),
    };

    switch (equipment.type()) {
    case EquipmentType::sensor: {
        const auto& sensor = dynamic_cast<const Sensor&>(equipment);
        row.push_back(sensor.measurementUnit());
        row.push_back(formatDouble(sensor.accuracy()));
        row.push_back(sensor.wireless() ? "true" : "false");
        break;
    }
    case EquipmentType::vehicle: {
        const auto& vehicle = dynamic_cast<const Vehicle&>(equipment);
        row.push_back(vehicle.registrationNumber());
        row.push_back(formatDouble(vehicle.mileageKm()));
        row.push_back(vehicle.fuelType());
        break;
    }
    case EquipmentType::powerTool: {
        const auto& tool = dynamic_cast<const PowerTool&>(equipment);
        row.push_back(std::to_string(tool.powerWatts()));
        row.push_back(tool.batteryPowered() ? "true" : "false");
        row.emplace_back();
        break;
    }
    }
    writeRow(output, row);

    for (const MaintenanceRecord& record : equipment.maintenanceHistory()) {
        writeRow(output,
                 {"MAINTENANCE",
                  equipment.id(),
                  record.date().toString(),
                  record.technician(),
                  record.description(),
                  formatDouble(record.cost())});
    }
}

std::unique_ptr<Equipment> loadEquipment(const std::vector<std::string>& fields) {
    if (fields.size() != 10U) {
        throw std::runtime_error("An EQUIPMENT row must contain 10 fields");
    }

    const Date purchaseDate = Date::parse(fields[5]);
    const EquipmentStatus status = statusFromString(fields[6]);
    if (fields[1] == "sensor") {
        return std::make_unique<Sensor>(fields[2],
                                        fields[3],
                                        fields[4],
                                        purchaseDate,
                                        fields[7],
                                        parseDouble(fields[8], "sensor accuracy"),
                                        parseBool(fields[9], "wireless flag"),
                                        status);
    }
    if (fields[1] == "vehicle") {
        return std::make_unique<Vehicle>(fields[2],
                                         fields[3],
                                         fields[4],
                                         purchaseDate,
                                         fields[7],
                                         parseDouble(fields[8], "vehicle mileage"),
                                         fields[9],
                                         status);
    }
    if (fields[1] == "power-tool") {
        return std::make_unique<PowerTool>(fields[2],
                                           fields[3],
                                           fields[4],
                                           purchaseDate,
                                           parseInt(fields[7], "power rating"),
                                           parseBool(fields[8], "battery flag"),
                                           status);
    }
    throw std::runtime_error("Unknown equipment type: " + fields[1]);
}

} // namespace

EquipmentManager CsvEquipmentRepository::load(const std::filesystem::path& path) const {
    EquipmentManager manager;
    if (!std::filesystem::exists(path)) {
        return manager;
    }

    std::ifstream input{path};
    if (!input) {
        throw std::runtime_error("Cannot open data file: " + path.string());
    }

    std::string line;
    std::size_t lineNumber{};
    if (!std::getline(input, line)) {
        throw std::runtime_error("Data file is empty: " + path.string());
    }
    ++lineNumber;
    if (parseRow(line) != std::vector<std::string>{"SEM_CSV", "1"}) {
        throw std::runtime_error("Unsupported data file format");
    }

    while (std::getline(input, line)) {
        ++lineNumber;
        if (line.empty()) {
            continue;
        }
        try {
            const std::vector<std::string> fields = parseRow(line);
            if (fields.empty()) {
                continue;
            }
            if (fields[0] == "EQUIPMENT") {
                manager.add(loadEquipment(fields));
            } else if (fields[0] == "MAINTENANCE") {
                if (fields.size() != 6U) {
                    throw std::runtime_error("A MAINTENANCE row must contain 6 fields");
                }
                manager.find(fields[1]).addMaintenanceRecord(
                    MaintenanceRecord{Date::parse(fields[2]),
                                      fields[3],
                                      fields[4],
                                      parseDouble(fields[5], "maintenance cost")});
            } else {
                throw std::runtime_error("Unknown row type: " + fields[0]);
            }
        } catch (const std::exception& error) {
            throw std::runtime_error("Invalid data at line " + std::to_string(lineNumber) + ": " +
                                     error.what());
        }
    }
    return manager;
}

void CsvEquipmentRepository::save(const EquipmentManager& manager,
                                  const std::filesystem::path& path) const {
    if (path.has_parent_path()) {
        std::filesystem::create_directories(path.parent_path());
    }
    std::ofstream output{path, std::ios::trunc};
    if (!output) {
        throw std::runtime_error("Cannot write data file: " + path.string());
    }

    writeRow(output, {"SEM_CSV", "1"});
    for (const Equipment& equipment : manager.all()) {
        saveEquipment(output, equipment);
    }
    if (!output) {
        throw std::runtime_error("Failed while writing data file: " + path.string());
    }
}

} // namespace sem
