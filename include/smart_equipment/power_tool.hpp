#pragma once

#include "smart_equipment/equipment.hpp"

namespace sem {

class PowerTool final : public Equipment {
public:
    PowerTool(std::string id,
              std::string name,
              std::string location,
              Date purchaseDate,
              int powerWatts,
              bool batteryPowered,
              EquipmentStatus status = EquipmentStatus::available);

    [[nodiscard]] int powerWatts() const noexcept;
    [[nodiscard]] bool batteryPowered() const noexcept;

    [[nodiscard]] EquipmentType type() const noexcept override;
    [[nodiscard]] int maintenanceIntervalDays() const noexcept override;
    [[nodiscard]] double estimatedMaintenanceCost() const noexcept override;
    [[nodiscard]] std::string specification() const override;

private:
    int powerWatts_;
    bool batteryPowered_;
};

} // namespace sem
