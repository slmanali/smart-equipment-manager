#include "smart_equipment/maintenance_record.hpp"

#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace sem {
namespace {

void validateText(std::string_view value, std::string_view fieldName) {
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

} // namespace

MaintenanceRecord::MaintenanceRecord(Date date,
                                     std::string technician,
                                     std::string description,
                                     double cost)
    : date_(date),
      technician_(std::move(technician)),
      description_(std::move(description)),
      cost_(cost) {
    validateText(technician_, "Technician");
    validateText(description_, "Maintenance description");
    if (cost_ < 0.0) {
        throw std::invalid_argument("Maintenance cost cannot be negative");
    }
}

const Date& MaintenanceRecord::date() const noexcept {
    return date_;
}

const std::string& MaintenanceRecord::technician() const noexcept {
    return technician_;
}

const std::string& MaintenanceRecord::description() const noexcept {
    return description_;
}

double MaintenanceRecord::cost() const noexcept {
    return cost_;
}

} // namespace sem
