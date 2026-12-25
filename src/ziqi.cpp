#include "qizheng/ziqi.hpp"

#include <cmath>
#include <string>

#include "goodstar_ziqi.inc"
#include "mansion_internal.hpp"

namespace qizheng {
namespace {

[[nodiscard]] double positive_mod(double value, double modulus) noexcept {
    double remainder = std::fmod(value, modulus);
    if (remainder < 0.0) {
        remainder += modulus;
    }
    return remainder;
}

}  // namespace

std::expected<ZiqiPosition, std::string> ziqi_position(double jd_ut1) {
    if (!std::isfinite(jd_ut1)) {
        return std::unexpected("jd_ut1 must be finite");
    }
    static_assert(detail::kZiqiPeriodDays > 0.0);
    const double cycle_days = positive_mod(
        detail::kZiqiAfterSolsticeDays + jd_ut1 - detail::kShoushiEpochJdUt,
        detail::kZiqiPeriodDays);
    const double scale_position_deg =
        cycle_days / detail::kZiqiPeriodDays * 360.0;

    ZiqiPosition result;
    result.scale_position_deg = scale_position_deg;
    result.position =
        detail::shoushi_mansion_position_at_x(scale_position_deg);
    result.palace = detail::shoushi_palace_at_x(scale_position_deg);
    return result;
}

}  // namespace qizheng
