#pragma once

#include "smart_equipment/equipment_manager.hpp"

#include <filesystem>

namespace sem {

class EquipmentRepository {
public:
    virtual ~EquipmentRepository() = default;

    [[nodiscard]] virtual EquipmentManager load(const std::filesystem::path& path) const = 0;
    virtual void save(const EquipmentManager& manager, const std::filesystem::path& path) const = 0;
};

} // namespace sem
