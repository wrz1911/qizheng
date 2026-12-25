#include "qizheng/mansion_star.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

#include "ephemeris/reduction.hpp"
#include "goodstar_mansion_stars.inc"

namespace qizheng {
namespace {

constexpr double kPi = std::numbers::pi;
constexpr double kJ2000 = 2451545.0;
constexpr double kDaysPerYear = 365.25;
constexpr double kMasToRad = kPi / (180.0 * 3600.0 * 1000.0);

static_assert(detail::kGoodStarMansionStarCount == kMansionCount);

[[nodiscard]] Vec3 add_scaled(const Vec3& base, const Vec3& direction,
                              double scale) noexcept {
    return Vec3{base.x + scale * direction.x, base.y + scale * direction.y,
                base.z + scale * direction.z};
}

[[nodiscard]] Vec3 normalize(const Vec3& value) noexcept {
    const double length =
        std::sqrt(value.x * value.x + value.y * value.y + value.z * value.z);
    if (!(length > 0.0)) {
        return Vec3{};
    }
    return Vec3{value.x / length, value.y / length, value.z / length};
}

[[nodiscard]] double normalize_degrees(double degrees) noexcept {
    double normalized = std::fmod(degrees, 360.0);
    if (normalized < 0.0) {
        normalized += 360.0;
    }
    return normalized;
}

}  // namespace

std::expected<MansionStarPosition, std::string>
mansion_star_position(Mansion mansion, double jd_tdb, MansionStarSet set) {
    const auto index = static_cast<std::size_t>(mansion);
    if (index >= kMansionCount) {
        return std::unexpected("invalid mansion");
    }
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected("jd_tdb must be finite");
    }
    if (set != MansionStarSet::Standard &&
        set != MansionStarSet::ShoushiHistorical) {
        return std::unexpected("unsupported mansion star set");
    }

    const auto& stars = set == MansionStarSet::Standard
                            ? detail::kGoodStarMansionStarsStandard
                            : detail::kGoodStarMansionStarsShoushiHistorical;
    const auto& star = stars[index];

    const double ra = star.ra_deg * kPi / 180.0;
    const double dec = star.dec_deg * kPi / 180.0;
    const double cos_ra = std::cos(ra);
    const double sin_ra = std::sin(ra);
    const double cos_dec = std::cos(dec);
    const double sin_dec = std::sin(dec);

    const Vec3 position0{cos_dec * cos_ra, cos_dec * sin_ra, sin_dec};
    const Vec3 east{-sin_ra, cos_ra, 0.0};
    const Vec3 north{-cos_ra * sin_dec, -sin_ra * sin_dec, cos_dec};
    const double dt_years = (jd_tdb - kJ2000) / kDaysPerYear;
    const double mu_ra = star.pm_ra_mas_per_year * kMasToRad;
    const double mu_dec = star.pm_dec_mas_per_year * kMasToRad;
    const Vec3 icrs =
        normalize(add_scaled(add_scaled(position0, east, mu_ra * dt_years),
                             north, mu_dec * dt_years));

    const Vec3 true_equatorial =
        detail::icrs_to_true_equator_of_date(icrs, jd_tdb);
    const double ra_out =
        normalize_degrees(std::atan2(true_equatorial.y, true_equatorial.x) *
                         180.0 / kPi);
    const double dec_out =
        std::asin(std::clamp(true_equatorial.z, -1.0, 1.0)) * 180.0 / kPi;
    return MansionStarPosition{ra_out, dec_out};
}

}  // namespace qizheng
