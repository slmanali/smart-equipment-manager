#include "smart_equipment/power_tool.hpp"

#include <sstream>
#include <stdexcept>
#include <utility>

namespace sem {

PowerTool::PowerTool(std::string id,
                     std::string name,
                     std::string location,
                     Date purchaseDate,
                     int powerWatts,
                     bool batteryPowered,
                     EquipmentStatus status)
    : Equipment(std::move(id), std::move(name), std::move(location), purchaseDate, status),
      powerWatts_(powerWatts),
      batteryPowered_(batteryPowered) {
    if (powerWatts_ <= 0) {
        throw std::invalid_argument("Power rating must be greater than zero");
    }
}

int PowerTool::powerWatts() const noexcept {
    return powerWatts_;
}

bool PowerTool::batteryPowered() const noexcept {
    return batteryPowered_;
}

EquipmentType PowerTool::type() const noexcept {
    return EquipmentType::powerTool;
}

int PowerTool::maintenanceIntervalDays() const noexcept {
    return batteryPowered_ ? 120 : 150;
}

double PowerTool::estimatedMaintenanceCost() const noexcept {
    return batteryPowered_ ? 95.0 : 75.0;
}

std::string PowerTool::specification() const {
    std::ostringstream output;
    output << "power=" << powerWatts_ << " W, battery=" << (batteryPowered_ ? "yes" : "no");
    return output.str();
}

} // namespace sem
