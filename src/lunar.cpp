#include "qizheng/lunar.hpp"

#include <exception>

#include "tyme/calendar/lunar.h"
#include "tyme/calendar/solar.h"

namespace qizheng {

std::optional<std::string>
lunar_day_text(const CivilDateTime& civil) noexcept {
    if (civil.year < 2 || civil.year > 3000) {
        return std::nullopt;
    }
    try {
        const auto solar = tyme::SolarTime::from_ymd_hms(
            civil.year, civil.month, civil.day, 12, 0, 0);
        return solar.get_lunar_hour().get_lunar_day().to_string();
    } catch (...) {
        return std::nullopt;
    }
}

}  // namespace qizheng
