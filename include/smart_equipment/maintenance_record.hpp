#pragma once

#include "smart_equipment/date.hpp"

#include <string>

namespace sem {

class MaintenanceRecord final {
public:
    MaintenanceRecord(Date date, std::string technician, std::string description, double cost);

    [[nodiscard]] const Date& date() const noexcept;
    [[nodiscard]] const std::string& technician() const noexcept;
    [[nodiscard]] const std::string& description() const noexcept;
    [[nodiscard]] double cost() const noexcept;

private:
    Date date_;
    std::string technician_;
    std::string description_;
    double cost_;
};

} // namespace sem
