#pragma once

#include "smart_equipment/equipment.hpp"

#include <cstddef>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace sem {

class DuplicateEquipmentError final : public std::runtime_error {
public:
    explicit DuplicateEquipmentError(const std::string& id);
};

class EquipmentNotFoundError final : public std::runtime_error {
public:
    explicit EquipmentNotFoundError(const std::string& id);
};

struct FleetSummary final {
    std::size_t total{};
    std::size_t available{};
    std::size_t inUse{};
    std::size_t underMaintenance{};
    std::size_t retired{};
};

class EquipmentManager final {
public:
    EquipmentManager() = default;
    ~EquipmentManager() = default;

    EquipmentManager(const EquipmentManager&) = delete;
    EquipmentManager& operator=(const EquipmentManager&) = delete;
    EquipmentManager(EquipmentManager&&) noexcept = default;
    EquipmentManager& operator=(EquipmentManager&&) noexcept = default;

    void add(std::unique_ptr<Equipment> equipment);
    [[nodiscard]] bool remove(const std::string& id);
    [[nodiscard]] Equipment& find(const std::string& id);
    [[nodiscard]] const Equipment& find(const std::string& id) const;
    [[nodiscard]] bool contains(const std::string& id) const noexcept;
    [[nodiscard]] std::size_t size() const noexcept;

    [[nodiscard]] std::vector<std::reference_wrapper<const Equipment>> all() const;
    [[nodiscard]] std::vector<std::reference_wrapper<const Equipment>>
    maintenanceDue(const Date& referenceDate) const;
    [[nodiscard]] FleetSummary summary() const noexcept;
    [[nodiscard]] double estimatedMaintenanceBudget(const Date& referenceDate) const;

private:
    std::vector<std::unique_ptr<Equipment>> equipment_;
};

} // namespace sem
