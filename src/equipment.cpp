#include "smart_equipment/equipment.hpp"

#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <utility>

namespace sem {

Equipment::Equipment(std::string id,
                     std::string name,
                     std::string location,
                     Date purchaseDate,
                     EquipmentStatus status)
    : id_(std::move(id)),
      name_(std::move(name)),
      location_(std::move(location)),
      purchaseDate_(purchaseDate),
      status_(status) {
    validateText(id_, "Equipment ID");
    validateText(name_, "Equipment name");
    validateText(location_, "Location");
}

const std::string& Equipment::id() const noexcept {
    return id_;
}

const std::string& Equipment::name() const noexcept {
    return name_;
}

const std::string& Equipment::location() const noexcept {
    return location_;
}

const Date& Equipment::purchaseDate() const noexcept {
    return purchaseDate_;
}

EquipmentStatus Equipment::status() const noexcept {
    return status_;
}

const std::vector<MaintenanceRecord>& Equipment::maintenanceHistory() const noexcept {
    return maintenanceHistory_;
}

void Equipment::rename(std::string name) {
    validateText(name, "Equipment name");
    name_ = std::move(name);
}

void Equipment::relocate(std::string location) {
    validateText(location, "Location");
    location_ = std::move(location);
}

void Equipment::changeStatus(EquipmentStatus newStatus) {
    if (!canTransitionTo(newStatus)) {
        throw std::logic_error("Invalid status transition from " + toString(status_) + " to " +
                               toString(newStatus));
    }
    status_ = newStatus;
}

void Equipment::addMaintenanceRecord(MaintenanceRecord record) {
    if (record.date() < purchaseDate_) {
        throw std::invalid_argument("Maintenance cannot predate the equipment purchase");
    }
    maintenanceHistory_.push_back(std::move(record));
    std::ranges::sort(maintenanceHistory_, {}, &MaintenanceRecord::date);
}

std::optional<Date> Equipment::lastMaintenanceDate() const {
    if (maintenanceHistory_.empty()) {
        return std::nullopt;
    }
    return maintenanceHistory_.back().date();
}

Date Equipment::nextMaintenanceDate() const {
    const Date baseline = lastMaintenanceDate().value_or(purchaseDate_);
    return baseline.addDays(maintenanceIntervalDays());
}

bool Equipment::isMaintenanceDue(const Date& referenceDate) const {
    return status_ != EquipmentStatus::retired && referenceDate >= nextMaintenanceDate();
}

void Equipment::validateText(std::string_view value, std::string_view fieldName) {
    const bool blank = value.empty() || std::ranges::all_of(value, [](unsigned char character) {
                           return std::isspace(character) != 0;
                       });
    if (blank) {
        throw std::invalid_argument(std::string(fieldName) + " cannot be empty");
    }
    if (value.find_first_of("\r\n") != std::string_view::npos) {
        throw std::invalid_argument(std::string(fieldName) + " cannot contain a line break");
    }
}

bool Equipment::canTransitionTo(EquipmentStatus newStatus) const noexcept {
    if (newStatus == status_) {
        return true;
    }
    if (status_ == EquipmentStatus::retired) {
        return false;
    }
    if (newStatus == EquipmentStatus::retired) {
        return true;
    }

    switch (status_) {
    case EquipmentStatus::available:
        return newStatus == EquipmentStatus::inUse ||
               newStatus == EquipmentStatus::underMaintenance;
    case EquipmentStatus::inUse:
        return newStatus == EquipmentStatus::available ||
               newStatus == EquipmentStatus::underMaintenance;
    case EquipmentStatus::underMaintenance:
        return newStatus == EquipmentStatus::available;
    case EquipmentStatus::retired:
        return false;
    }
    return false;
}

} // namespace sem
