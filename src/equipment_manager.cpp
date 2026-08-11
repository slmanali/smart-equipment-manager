#include "smart_equipment/equipment_manager.hpp"

#include <algorithm>
#include <utility>

namespace sem {

DuplicateEquipmentError::DuplicateEquipmentError(const std::string& id)
    : std::runtime_error("Equipment ID already exists: " + id) {}

EquipmentNotFoundError::EquipmentNotFoundError(const std::string& id)
    : std::runtime_error("Equipment not found: " + id) {}

void EquipmentManager::add(std::unique_ptr<Equipment> equipment) {
    if (!equipment) {
        throw std::invalid_argument("Cannot add null equipment");
    }
    if (contains(equipment->id())) {
        throw DuplicateEquipmentError{equipment->id()};
    }
    equipment_.push_back(std::move(equipment));
}

bool EquipmentManager::remove(const std::string& id) {
    const auto iterator = std::ranges::find_if(equipment_, [&](const auto& item) {
        return item->id() == id;
    });
    if (iterator == equipment_.end()) {
        return false;
    }
    equipment_.erase(iterator);
    return true;
}

Equipment& EquipmentManager::find(const std::string& id) {
    const auto iterator = std::ranges::find_if(equipment_, [&](const auto& item) {
        return item->id() == id;
    });
    if (iterator == equipment_.end()) {
        throw EquipmentNotFoundError{id};
    }
    return **iterator;
}

const Equipment& EquipmentManager::find(const std::string& id) const {
    const auto iterator = std::ranges::find_if(equipment_, [&](const auto& item) {
        return item->id() == id;
    });
    if (iterator == equipment_.end()) {
        throw EquipmentNotFoundError{id};
    }
    return **iterator;
}

bool EquipmentManager::contains(const std::string& id) const noexcept {
    return std::ranges::any_of(equipment_, [&](const auto& item) { return item->id() == id; });
}

std::size_t EquipmentManager::size() const noexcept {
    return equipment_.size();
}

std::vector<std::reference_wrapper<const Equipment>> EquipmentManager::all() const {
    std::vector<std::reference_wrapper<const Equipment>> result;
    result.reserve(equipment_.size());
    for (const auto& item : equipment_) {
        result.emplace_back(*item);
    }
    return result;
}

std::vector<std::reference_wrapper<const Equipment>>
EquipmentManager::maintenanceDue(const Date& referenceDate) const {
    std::vector<std::reference_wrapper<const Equipment>> result;
    for (const auto& item : equipment_) {
        if (item->isMaintenanceDue(referenceDate)) {
            result.emplace_back(*item);
        }
    }
    return result;
}

FleetSummary EquipmentManager::summary() const noexcept {
    FleetSummary result{};
    result.total = equipment_.size();
    for (const auto& item : equipment_) {
        switch (item->status()) {
        case EquipmentStatus::available:
            ++result.available;
            break;
        case EquipmentStatus::inUse:
            ++result.inUse;
            break;
        case EquipmentStatus::underMaintenance:
            ++result.underMaintenance;
            break;
        case EquipmentStatus::retired:
            ++result.retired;
            break;
        }
    }
    return result;
}

double EquipmentManager::estimatedMaintenanceBudget(const Date& referenceDate) const {
    double result{};
    for (const Equipment& item : maintenanceDue(referenceDate)) {
        result += item.estimatedMaintenanceCost();
    }
    return result;
}

} // namespace sem
