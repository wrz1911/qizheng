#include "qizheng/lunar.hpp"

#include <exception>
#include <optional>

#include "tyme/calendar/lunar.h"
#include "tyme/calendar/solar.h"

namespace qizheng {
namespace {

std::optional<tyme::LunarDay>
lunar_day(const CivilDateTime& civil) noexcept {
    if (civil.year < 2 || civil.year > 3000) {
        return std::nullopt;
    }
    try {
        const auto solar = tyme::SolarTime::from_ymd_hms(
            civil.year, civil.month, civil.day, 12, 0, 0);
        return solar.get_lunar_hour().get_lunar_day();
    } catch (...) {
        return std::nullopt;
    }
}

}  // namespace

std::optional<std::string>
lunar_day_text(const CivilDateTime& civil) noexcept {
    const auto day = lunar_day(civil);
    if (!day) {
        return std::nullopt;
    }
    return day->to_string();
}

std::optional<std::string>
lunar_month_day_text(const CivilDateTime& civil) noexcept {
    const auto day = lunar_day(civil);
    if (!day) {
        return std::nullopt;
    }
    try {
        return day->get_lunar_month().get_name() + day->get_name();
    } catch (...) {
        return std::nullopt;
    }
}

std::optional<int>
lunar_month_number(const CivilDateTime& civil) noexcept {
    const auto day = lunar_day(civil);
    if (!day) {
        return std::nullopt;
    }
    const int month =
        day->get_lunar_month().get_month_with_leap();
    return month < 0 ? -month : month;
}

}  // namespace qizheng
