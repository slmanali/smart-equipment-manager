#pragma once

#include <string>
#include <string_view>

namespace sem {

enum class EquipmentStatus {
    available,
    inUse,
    underMaintenance,
    retired,
};

enum class EquipmentType {
    sensor,
    vehicle,
    powerTool,
};

[[nodiscard]] std::string toString(EquipmentStatus status);
[[nodiscard]] EquipmentStatus statusFromString(std::string_view value);
[[nodiscard]] std::string toString(EquipmentType type);

} // namespace sem
