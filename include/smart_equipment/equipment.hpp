#pragma once

#include "smart_equipment/date.hpp"
#include "smart_equipment/maintenance_record.hpp"
#include "smart_equipment/status.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace sem {

class Equipment {
public:
    Equipment(std::string id,
              std::string name,
              std::string location,
              Date purchaseDate,
              EquipmentStatus status = EquipmentStatus::available);
    virtual ~Equipment() = default;

    Equipment(const Equipment&) = default;
    Equipment& operator=(const Equipment&) = default;
    Equipment(Equipment&&) noexcept = default;
    Equipment& operator=(Equipment&&) noexcept = default;

    [[nodiscard]] const std::string& id() const noexcept;
    [[nodiscard]] const std::string& name() const noexcept;
    [[nodiscard]] const std::string& location() const noexcept;
    [[nodiscard]] const Date& purchaseDate() const noexcept;
    [[nodiscard]] EquipmentStatus status() const noexcept;
    [[nodiscard]] const std::vector<MaintenanceRecord>& maintenanceHistory() const noexcept;

    void rename(std::string name);
    void relocate(std::string location);
    void changeStatus(EquipmentStatus newStatus);
    void addMaintenanceRecord(MaintenanceRecord record);

    [[nodiscard]] std::optional<Date> lastMaintenanceDate() const;
    [[nodiscard]] Date nextMaintenanceDate() const;
    [[nodiscard]] bool isMaintenanceDue(const Date& referenceDate) const;

    [[nodiscard]] virtual EquipmentType type() const noexcept = 0;
    [[nodiscard]] virtual int maintenanceIntervalDays() const noexcept = 0;
    [[nodiscard]] virtual double estimatedMaintenanceCost() const noexcept = 0;
    [[nodiscard]] virtual std::string specification() const = 0;

protected:
    static void validateText(std::string_view value, std::string_view fieldName);

private:
    [[nodiscard]] bool canTransitionTo(EquipmentStatus newStatus) const noexcept;

    std::string id_;
    std::string name_;
    std::string location_;
    Date purchaseDate_;
    EquipmentStatus status_;
    std::vector<MaintenanceRecord> maintenanceHistory_;
};

} // namespace sem
