#include "smart_equipment/sensor.hpp"

#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace sem {

Sensor::Sensor(std::string id,
               std::string name,
               std::string location,
               Date purchaseDate,
               std::string measurementUnit,
               double accuracy,
               bool wireless,
               EquipmentStatus status)
    : Equipment(std::move(id), std::move(name), std::move(location), purchaseDate, status),
      measurementUnit_(std::move(measurementUnit)),
      accuracy_(accuracy),
      wireless_(wireless) {
    validateText(measurementUnit_, "Measurement unit");
    if (accuracy_ <= 0.0) {
        throw std::invalid_argument("Sensor accuracy must be greater than zero");
    }
}

const std::string& Sensor::measurementUnit() const noexcept {
    return measurementUnit_;
}

double Sensor::accuracy() const noexcept {
    return accuracy_;
}

bool Sensor::wireless() const noexcept {
    return wireless_;
}

EquipmentType Sensor::type() const noexcept {
    return EquipmentType::sensor;
}

int Sensor::maintenanceIntervalDays() const noexcept {
    return wireless_ ? 90 : 120;
}

double Sensor::estimatedMaintenanceCost() const noexcept {
    return wireless_ ? 140.0 : 110.0;
}

std::string Sensor::specification() const {
    std::ostringstream output;
    output << std::fixed << std::setprecision(2) << "unit=" << measurementUnit_
           << ", accuracy=+/-" << accuracy_ << ", wireless=" << (wireless_ ? "yes" : "no");
    return output.str();
}

} // namespace sem
