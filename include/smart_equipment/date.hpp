#pragma once

#include <chrono>
#include <compare>
#include <string>
#include <string_view>

namespace sem {

class Date final {
public:
    Date(int year, unsigned month, unsigned day);

    [[nodiscard]] static Date parse(std::string_view value);
    [[nodiscard]] static Date today();

    [[nodiscard]] std::string toString() const;
    [[nodiscard]] Date addDays(int days) const;
    [[nodiscard]] long daysUntil(const Date& other) const noexcept;

    auto operator<=>(const Date&) const = default;

private:
    explicit Date(std::chrono::sys_days value) noexcept;

    std::chrono::sys_days value_;
};

} // namespace sem
