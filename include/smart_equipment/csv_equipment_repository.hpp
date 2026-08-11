#pragma once

#include "smart_equipment/equipment_repository.hpp"

namespace sem {

class CsvEquipmentRepository final : public EquipmentRepository {
public:
    [[nodiscard]] EquipmentManager load(const std::filesystem::path& path) const override;
    void save(const EquipmentManager& manager, const std::filesystem::path& path) const override;
};

} // namespace sem
