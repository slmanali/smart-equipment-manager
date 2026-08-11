#include "smart_equipment/status.hpp"

#include <algorithm>
#include <cctype>
#include <stdexcept>

namespace sem {
namespace {

std::string normalized(std::string_view value) {
    std::string result{value};
    std::ranges::transform(result, result.begin(), [](unsigned char character) {
        return static_cast<char>(std::tolower(character));
    });
    return result;
}

} // namespace

std::string toString(EquipmentStatus status) {
    switch (status) {
    case EquipmentStatus::available:
        return "available";
    case EquipmentStatus::inUse:
        return "in-use";
    case EquipmentStatus::underMaintenance:
        return "under-maintenance";
    case EquipmentStatus::retired:
        return "retired";
    }
    throw std::invalid_argument("Unknown equipment status");
}

EquipmentStatus statusFromString(std::string_view value) {
    const std::string text = normalized(value);
    if (text == "available") {
        return EquipmentStatus::available;
    }
    if (text == "in-use" || text == "in_use" || text == "inuse") {
        return EquipmentStatus::inUse;
    }
    if (text == "under-maintenance" || text == "maintenance" || text == "under_maintenance") {
        return EquipmentStatus::underMaintenance;
    }
    if (text == "retired") {
        return EquipmentStatus::retired;
    }
    throw std::invalid_argument("Unknown equipment status: " + std::string(value));
}

std::string toString(EquipmentType type) {
    switch (type) {
    case EquipmentType::sensor:
        return "sensor";
    case EquipmentType::vehicle:
        return "vehicle";
    case EquipmentType::powerTool:
        return "power-tool";
    }
    throw std::invalid_argument("Unknown equipment type");
}

} // namespace sem
