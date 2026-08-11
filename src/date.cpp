#include "smart_equipment/date.hpp"

#include <charconv>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace sem {
namespace {

int parseInteger(std::string_view value, std::string_view fieldName) {
    int result{};
    const auto [pointer, error] = std::from_chars(value.data(), value.data() + value.size(), result);
    if (error != std::errc{} || pointer != value.data() + value.size()) {
        throw std::invalid_argument("Invalid " + std::string(fieldName) + " in date");
    }
    return result;
}

} // namespace

Date::Date(int yearValue, unsigned monthValue, unsigned dayValue)
    : value_([&] {
          const std::chrono::year_month_day date{
              std::chrono::year{yearValue}, std::chrono::month{monthValue}, std::chrono::day{dayValue}};
          if (!date.ok()) {
              throw std::invalid_argument("Invalid calendar date");
          }
          return std::chrono::sys_days{date};
      }()) {}

Date::Date(std::chrono::sys_days value) noexcept : value_(value) {}

Date Date::parse(std::string_view value) {
    if (value.size() != 10U || value[4] != '-' || value[7] != '-') {
        throw std::invalid_argument("Date must use YYYY-MM-DD format");
    }

    const int yearValue = parseInteger(value.substr(0, 4), "year");
    const int monthValue = parseInteger(value.substr(5, 2), "month");
    const int dayValue = parseInteger(value.substr(8, 2), "day");
    if (monthValue < 0 || dayValue < 0) {
        throw std::invalid_argument("Month and day cannot be negative");
    }
    return Date{yearValue, static_cast<unsigned>(monthValue), static_cast<unsigned>(dayValue)};
}

Date Date::today() {
    return Date{std::chrono::floor<std::chrono::days>(std::chrono::system_clock::now())};
}

std::string Date::toString() const {
    const std::chrono::year_month_day date{value_};
    std::ostringstream output;
    output << std::setfill('0') << std::setw(4) << static_cast<int>(date.year()) << '-'
           << std::setw(2) << static_cast<unsigned>(date.month()) << '-' << std::setw(2)
           << static_cast<unsigned>(date.day());
    return output.str();
}

Date Date::addDays(int days) const {
    return Date{value_ + std::chrono::days{days}};
}

long Date::daysUntil(const Date& other) const noexcept {
    return static_cast<long>((other.value_ - value_).count());
}

} // namespace sem
