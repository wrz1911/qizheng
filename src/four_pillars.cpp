#include "qizheng/four_pillars.hpp"

#include <cmath>
#include <exception>
#include <string>

#include "tyme/calendar/extra.h"
#include "tyme/calendar/lunar.h"
#include "tyme/calendar/solar.h"

namespace qizheng {
namespace {

[[nodiscard]] Pillar to_pillar(const tyme::SixtyCycle& cycle) {
    const int stem = cycle.get_heaven_stem().get_index();
    const int branch = cycle.get_earth_branch().get_index();
    return Pillar{static_cast<HeavenlyStem>(stem),
                  static_cast<EarthlyBranch>(branch)};
}

}  // namespace

std::string pillar_name(const Pillar& pillar) {
    const auto stem = heavenly_stem_name(pillar.stem);
    const auto branch = branch_name(pillar.branch);
    if (stem.empty() || branch.empty()) {
        return {};
    }
    std::string name;
    name.reserve(stem.size() + branch.size());
    name += stem;
    name += branch;
    return name;
}

std::expected<FourPillars, std::string>
four_pillars(const CivilDateTime& local_civil_time,
             FourPillarsOptions options) {
    if (local_civil_time.year < kFourPillarsMinYear ||
        local_civil_time.year > kFourPillarsMaxYear) {
        return std::unexpected(
            "four-pillar civil year is outside the supported range 2..3000");
    }
    if (!std::isfinite(local_civil_time.second) ||
        local_civil_time.second < 0.0 ||
        local_civil_time.second >= 60.0) {
        return std::unexpected(
            "four-pillar seconds must be finite and in [0, 60)");
    }

    try {
        const int second =
            static_cast<int>(std::floor(local_civil_time.second));
        const auto solar = tyme::SolarTime::from_ymd_hms(
            local_civil_time.year, local_civil_time.month,
            local_civil_time.day, local_civil_time.hour,
            local_civil_time.minute, second);
        const auto cycle_hour = solar.get_sixty_cycle_hour();
        tyme::EightChar eight_char = cycle_hour.get_eight_char();
        if (options.late_zi == LateZiRule::SameDay) {
            eight_char = tyme::EightChar(
                cycle_hour.get_year(), cycle_hour.get_month(),
                solar.get_lunar_hour()
                    .get_lunar_day()
                    .get_sixty_cycle(),
                cycle_hour.get_sixty_cycle());
        }
        return FourPillars{
            to_pillar(eight_char.get_year()),
            to_pillar(eight_char.get_month()),
            to_pillar(eight_char.get_day()),
            to_pillar(eight_char.get_hour()),
        };
    } catch (const std::exception& error) {
        return std::unexpected(
            "invalid four-pillar civil time: " +
            std::string(error.what()));
    } catch (...) {
        return std::unexpected("invalid four-pillar civil time");
    }
}

}  // namespace qizheng
