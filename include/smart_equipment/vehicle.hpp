#pragma once

#include "smart_equipment/equipment.hpp"

#include <string>

namespace sem {

class Vehicle final : public Equipment {
public:
    Vehicle(std::string id,
            std::string name,
            std::string location,
            Date purchaseDate,
            std::string registrationNumber,
            double mileageKm,
            std::string fuelType,
            EquipmentStatus status = EquipmentStatus::available);

    [[nodiscard]] const std::string& registrationNumber() const noexcept;
    [[nodiscard]] double mileageKm() const noexcept;
    [[nodiscard]] const std::string& fuelType() const noexcept;
    void addMileage(double distanceKm);

    [[nodiscard]] EquipmentType type() const noexcept override;
    [[nodiscard]] int maintenanceIntervalDays() const noexcept override;
    [[nodiscard]] double estimatedMaintenanceCost() const noexcept override;
    [[nodiscard]] std::string specification() const override;

private:
    std::string registrationNumber_;
    double mileageKm_;
    std::string fuelType_;
};

} // namespace sem
