#pragma once

#include "smart_equipment/equipment.hpp"

#include <string>

namespace sem {

class Sensor final : public Equipment {
public:
    Sensor(std::string id,
           std::string name,
           std::string location,
           Date purchaseDate,
           std::string measurementUnit,
           double accuracy,
           bool wireless,
           EquipmentStatus status = EquipmentStatus::available);

    [[nodiscard]] const std::string& measurementUnit() const noexcept;
    [[nodiscard]] double accuracy() const noexcept;
    [[nodiscard]] bool wireless() const noexcept;

    [[nodiscard]] EquipmentType type() const noexcept override;
    [[nodiscard]] int maintenanceIntervalDays() const noexcept override;
    [[nodiscard]] double estimatedMaintenanceCost() const noexcept override;
    [[nodiscard]] std::string specification() const override;

private:
    std::string measurementUnit_;
    double accuracy_;
    bool wireless_;
};

} // namespace sem
