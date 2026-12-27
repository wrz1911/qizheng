#include "qizheng/mansion_star.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

#include "ephemeris/reduction.hpp"
#include "goodstar_mansion_stars.inc"
#include "qizheng/sidereal.hpp"
#include "qizheng/time.hpp"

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


namespace {

[[nodiscard]] std::expected<double, std::string>
modern_mansion_obliquity(double jd_tdb) {
    const auto tt = tt_jd_from_tdb(jd_tdb);
    if (!tt) {
        return std::unexpected("modern mansion: " + tt.error());
    }
    const auto ut1 = ut1_jd_from_tdb(jd_tdb);
    if (!ut1) {
        return std::unexpected("modern mansion: " + ut1.error());
    }
    const auto orientation = earth_orientation(*ut1, *tt);
    if (!orientation) {
        return std::unexpected(
            "modern mansion: " + orientation.error());
    }
    if (!std::isfinite(orientation->true_obliquity_deg) ||
        orientation->true_obliquity_deg <= 0.0 ||
        orientation->true_obliquity_deg >= 90.0) {
        return std::unexpected(
            "modern mansion: true obliquity must be in "
            "(0, 90) degrees");
    }
    return orientation->true_obliquity_deg;
}

constexpr double kModernAncientCircleDu = 365.2575;
constexpr double kModernDegreesPerAncientDegree =
    360.0 / kModernAncientCircleDu;

}  // namespace

std::expected<std::array<double, kMansionCount>, std::string>
modern_mansion_start_longitudes_deg(double jd_tdb) {
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected(
            "modern mansion start longitudes: jd_tdb must "
            "be finite");
    }
    const auto obliquity =
        modern_mansion_obliquity(jd_tdb);
    if (!obliquity) {
        return std::unexpected(
            "modern mansion start longitudes: " +
            obliquity.error());
    }
    const double eps = *obliquity * kPi / 180.0;
    std::array<double, kMansionCount> starts{};
    for (std::size_t index = 0; index < kMansionCount;
         ++index) {
        const auto position = mansion_star_position(
            static_cast<Mansion>(index), jd_tdb,
            MansionStarSet::Standard);
        if (!position) {
            return std::unexpected(
                "modern mansion start longitudes: " +
                position.error());
        }
        if (!std::isfinite(
                position->right_ascension_deg) ||
            !std::isfinite(position->declination_deg)) {
            return std::unexpected(
                "modern mansion start longitudes: star "
                "position must be finite");
        }
        const double ra =
            position->right_ascension_deg * kPi / 180.0;
        const double dec =
            position->declination_deg * kPi / 180.0;
        const double x = std::cos(dec) * std::cos(ra);
        const double y =
            std::cos(dec) * std::sin(ra) * std::cos(eps) +
            std::sin(dec) * std::sin(eps);
        const double lambda = normalize_degrees(
            std::atan2(y, x) * 180.0 / kPi);
        starts[index] = lambda >= 360.0 ? 0.0 : lambda;
    }
    double total = 0.0;
    for (std::size_t index = 0; index < kMansionCount;
         ++index) {
        const double start = starts[index];
        const double next =
            starts[(index + 1) % kMansionCount];
        const double width = normalize_degrees(next - start);
        if (!std::isfinite(width) || !(width > 0.0)) {
            return std::unexpected(
                "modern mansion start longitudes: mansion "
                "boundaries are not in order");
        }
        total += width;
    }
    if (!std::isfinite(total) ||
        std::abs(total - 360.0) > 1e-9) {
        return std::unexpected(
            "modern mansion start longitudes: mansion "
            "boundaries do not cover 360 degrees");
    }
    return starts;
}

std::expected<MansionPosition, std::string>
locate_modern_mansion(double apparent_ecliptic_longitude_deg,
                      double jd_tdb) {
    if (!std::isfinite(apparent_ecliptic_longitude_deg)) {
        return std::unexpected(
            "modern mansion position: longitude must be "
            "finite");
    }
    const auto starts =
        modern_mansion_start_longitudes_deg(jd_tdb);
    if (!starts) {
        return std::unexpected(
            "modern mansion position: " + starts.error());
    }
    const double longitude = normalize_degrees(
        apparent_ecliptic_longitude_deg);
    for (std::size_t index = 0; index < kMansionCount;
         ++index) {
        const double start =
            normalize_degrees((*starts)[index]);
        const double next = normalize_degrees(
            (*starts)[(index + 1) % kMansionCount]);
        const double width = normalize_degrees(next - start);
        if (!(width > 0.0)) {
            continue;
        }
        const double delta =
            normalize_degrees(longitude - start);
        if (delta < width) {
            return MansionPosition{
                static_cast<Mansion>(index),
                delta,
                delta / kModernDegreesPerAncientDegree,
            };
        }
    }
    return std::unexpected(
        "modern mansion position: longitude is not covered "
        "by modern mansion boundaries");
}

}  // namespace qizheng
