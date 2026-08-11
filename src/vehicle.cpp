#include "smart_equipment/vehicle.hpp"

#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace sem {

Vehicle::Vehicle(std::string id,
                 std::string name,
                 std::string location,
                 Date purchaseDate,
                 std::string registrationNumber,
                 double mileageKm,
                 std::string fuelType,
                 EquipmentStatus status)
    : Equipment(std::move(id), std::move(name), std::move(location), purchaseDate, status),
      registrationNumber_(std::move(registrationNumber)),
      mileageKm_(mileageKm),
      fuelType_(std::move(fuelType)) {
    validateText(registrationNumber_, "Registration number");
    validateText(fuelType_, "Fuel type");
    if (mileageKm_ < 0.0) {
        throw std::invalid_argument("Mileage cannot be negative");
    }
}

const std::string& Vehicle::registrationNumber() const noexcept {
    return registrationNumber_;
}

double Vehicle::mileageKm() const noexcept {
    return mileageKm_;
}

const std::string& Vehicle::fuelType() const noexcept {
    return fuelType_;
}

void Vehicle::addMileage(double distanceKm) {
    if (distanceKm <= 0.0) {
        throw std::invalid_argument("Added mileage must be greater than zero");
    }
    mileageKm_ += distanceKm;
}

EquipmentType Vehicle::type() const noexcept {
    return EquipmentType::vehicle;
}

int Vehicle::maintenanceIntervalDays() const noexcept {
    return 180;
}

double Vehicle::estimatedMaintenanceCost() const noexcept {
    return 450.0 + (mileageKm_ / 100'000.0) * 100.0;
}

std::string Vehicle::specification() const {
    std::ostringstream output;
    output << std::fixed << std::setprecision(1) << "registration=" << registrationNumber_
           << ", mileage=" << mileageKm_ << " km, fuel=" << fuelType_;
    return output.str();
}

} // namespace sem
