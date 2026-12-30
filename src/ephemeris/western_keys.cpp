#include "qizheng/western_keys.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string_view>

namespace qizheng::western {
namespace {

constexpr double kPi = std::numbers::pi;
constexpr double kMaxSolarArcDeg = 36000.0;
constexpr double kMeanSolarRaRateDegPerDay = 360.0 / 365.2422;

[[nodiscard]] double normalize_360(double degrees) noexcept {
    double result = std::fmod(degrees, 360.0);
    if (result < 0.0) {
        result += 360.0;
    }
    if (result >= 360.0) {
        result = 0.0;
    }
    return result;
}

// 连续太阳视赤经函数：线性平均运动趋势 + remainder 偏差。太阳相对匀速的
// 赤经偏差全年不超过 ±3°（远小于 ±180°），故 remainder 在此恒等于偏差本身，
// 该函数在整个时间轴上对任意 jd_tdb 严格连续且单调递增，不受整圈回绕影响。
class ContinuousSunRa {
public:
    ContinuousSunRa(const EphemerisProvider& provider, double origin_jd_tdb,
                    double origin_ra_deg, double obliquity_deg)
        : provider_(provider),
          origin_jd_(origin_jd_tdb),
          origin_ra_(normalize_360(origin_ra_deg)),
          epsilon_(obliquity_deg * kPi / 180.0) {}

    [[nodiscard]] std::expected<double, std::string> at(
        double jd_tdb) const {
        const auto position =
            provider_.apparent_geocentric_ecliptic(Body::Sun, jd_tdb);
        if (!position) {
            return std::unexpected(position.error());
        }
        if (!std::isfinite(position->longitude_deg) ||
            !std::isfinite(position->latitude_deg)) {
            return std::unexpected(
                std::string("non-finite sun longitude or latitude"));
        }
        const double lon = position->longitude_deg * kPi / 180.0;
        const double lat = position->latitude_deg * kPi / 180.0;
        const double x = std::cos(lat) * std::cos(lon);
        const double y = std::cos(lat) * std::sin(lon) * std::cos(epsilon_) -
                         std::sin(lat) * std::sin(epsilon_);
        const double ra = normalize_360(std::atan2(y, x) * 180.0 / kPi);
        const double trend =
            origin_ra_ + (jd_tdb - origin_jd_) * kMeanSolarRaRateDegPerDay;
        return trend + std::remainder(ra - trend, 360.0);
    }

private:
    const EphemerisProvider& provider_;
    double origin_jd_;
    double origin_ra_;
    double epsilon_;
};

}  // namespace

std::expected<TrueSolarArcMapping, std::string> true_solar_arc_mapping(
    const EphemerisProvider& provider, double natal_jd_tdb,
    double natal_sun_ra_deg, double obliquity_deg, double arc_deg,
    double year_days) {
    constexpr std::string_view kFeature = "true solar arc time key";
    const auto message = [&](const std::string& detail) {
        return std::string(kFeature) + ": " + detail;
    };
    if (!std::isfinite(natal_jd_tdb)) {
        return std::unexpected(message("natal_jd_tdb must be finite"));
    }
    if (!std::isfinite(natal_sun_ra_deg)) {
        return std::unexpected(message("natal_sun_ra_deg must be finite"));
    }
    if (!std::isfinite(obliquity_deg) || !(obliquity_deg > 0.0) ||
        !(obliquity_deg < 90.0)) {
        return std::unexpected(
            message("obliquity_deg must be finite and in (0, 90) degrees"));
    }
    if (!std::isfinite(arc_deg) || std::abs(arc_deg) > kMaxSolarArcDeg) {
        return std::unexpected(message(
            "arc_deg must be finite with absolute value at most 36000 degrees"));
    }
    if (!std::isfinite(year_days) || !(year_days > 0.0)) {
        return std::unexpected(
            message("year_days must be finite and greater than zero"));
    }

    TrueSolarArcMapping result;
    result.natal_jd_tdb = natal_jd_tdb;
    result.natal_sun_ra_deg = normalize_360(natal_sun_ra_deg);
    result.arc_deg = arc_deg;
    result.abs_arc_deg = std::abs(arc_deg);

    const ContinuousSunRa sun_ra(provider, natal_jd_tdb,
                                 result.natal_sun_ra_deg, obliquity_deg);

    if (result.abs_arc_deg < 1e-12) {
        result.target_ra_deg = result.natal_sun_ra_deg;
        result.reach_jd_tdb = natal_jd_tdb;
        result.days = 0.0;
        result.years = 0.0;
        result.event_jd_tdb = natal_jd_tdb;
    } else {
        const bool forward = arc_deg > 0.0;
        const double a = result.abs_arc_deg;
        result.target_ra_deg =
            forward ? result.natal_sun_ra_deg + a
                    : result.natal_sun_ra_deg - a;

        // 太阳赤经日行在约 0.94°..1.03° 之间；以 0.5°/天 容差包络再留 2 天裕度。
        double low_jd = forward
                            ? natal_jd_tdb + std::max(0.0, a - 2.0 - 0.12 * a)
                            : natal_jd_tdb - (a + 2.0 + 0.12 * a);
        double high_jd =
            forward
                ? natal_jd_tdb + a + 2.0 + 0.12 * a
                : natal_jd_tdb - std::max(0.0, a - 2.0 - 0.12 * a);

        bool bracketed = false;
        for (int attempt = 0; attempt < 5; ++attempt) {
            const auto e_low = sun_ra.at(low_jd);
            if (!e_low) {
                return std::unexpected(message(e_low.error()));
            }
            const auto e_high = sun_ra.at(high_jd);
            if (!e_high) {
                return std::unexpected(message(e_high.error()));
            }
            if (*e_low <= result.target_ra_deg &&
                *e_high >= result.target_ra_deg) {
                bracketed = true;
                break;
            }
            // 端点未夹住则把窗口向两侧扩 1 倍（不改变中点与单调性）。
            const double mid = 0.5 * (low_jd + high_jd);
            const double half = (high_jd - low_jd) * (attempt == 0 ? 0.75 : 1.0);
            low_jd = mid - half;
            high_jd = mid + half;
        }
        if (!bracketed) {
            return std::unexpected(
                message("cannot bracket target sun RA in ephemeris window"));
        }

        double lo = low_jd;
        double hi = high_jd;
        for (int iteration = 0; iteration < 90; ++iteration) {
            if (hi - lo <= 1e-9) {
                break;
            }
            const double mid = 0.5 * (lo + hi);
            const auto value = sun_ra.at(mid);
            if (!value) {
                return std::unexpected(message(value.error()));
            }
            if (*value <= result.target_ra_deg) {
                lo = mid;
            } else {
                hi = mid;
            }
        }
        result.reach_jd_tdb = 0.5 * (lo + hi);
        result.days = std::abs(result.reach_jd_tdb - result.natal_jd_tdb);
        result.years = forward
                           ? result.days
                           : (result.days == 0.0 ? 0.0 : -result.days);
        result.event_jd_tdb =
            result.natal_jd_tdb + result.years * year_days;
    }

    const auto reach_pos = provider.apparent_geocentric_ecliptic(
        Body::Sun, result.reach_jd_tdb);
    if (!reach_pos) {
        return std::unexpected(message(reach_pos.error()));
    }
    if (!std::isfinite(reach_pos->longitude_deg)) {
        return std::unexpected(message("non-finite reached sun longitude"));
    }
    result.target_longitude_deg =
        normalize_360(reach_pos->longitude_deg);

    if (!std::isfinite(result.target_longitude_deg) ||
        !std::isfinite(result.reach_jd_tdb) ||
        !std::isfinite(result.days) || !std::isfinite(result.years) ||
        !std::isfinite(result.event_jd_tdb)) {
        return std::unexpected(message("produces non-finite values"));
    }
    return result;
}

std::expected<TrueSolarArcMapping, std::string> true_solar_arc_mapping(
    const EphemerisProvider& provider, const Chart& chart, double arc_deg,
    double year_days) {
    constexpr std::string_view kFeature = "true solar arc time key";
    const BodyPosition* sun = nullptr;
    for (const BodyPosition& candidate : chart.bodies) {
        if (candidate.body == Body::Sun) {
            sun = &candidate;
            break;
        }
    }
    if (sun == nullptr) {
        return std::unexpected(
            std::string(kFeature) + ": chart requires a sun position");
    }
    const double longitude = sun->ecliptic.longitude_deg;
    const double latitude = sun->ecliptic.latitude_deg;
    if (!std::isfinite(longitude) || !std::isfinite(latitude) ||
        latitude < -90.0 || latitude > 90.0) {
        return std::unexpected(
            std::string(kFeature) +
            ": sun ecliptic longitude and latitude must be finite with "
            "latitude in [-90, 90]");
    }
    const double epsilon =
        chart.orientation.true_obliquity_deg * kPi / 180.0;
    const double lam = longitude * kPi / 180.0;
    const double beta = latitude * kPi / 180.0;
    const double x = std::cos(beta) * std::cos(lam);
    const double y = std::cos(beta) * std::sin(lam) * std::cos(epsilon) -
                     std::sin(beta) * std::sin(epsilon);
    const double sun_ra = normalize_360(std::atan2(y, x) * 180.0 / kPi);
    return true_solar_arc_mapping(
        provider, chart.request.jd_tdb, sun_ra,
        chart.orientation.true_obliquity_deg, arc_deg, year_days);
}

std::expected<TrueSolarArcPairMapping, std::string> true_solar_arc_pair_mapping(
    const EphemerisProvider& provider, const Chart& chart,
    double direct_arc_deg, double converse_arc_deg, double year_days) {
    constexpr std::string_view kFeature = "true solar arc time key";
    if (!std::isfinite(direct_arc_deg) || direct_arc_deg < 0.0 ||
        !std::isfinite(converse_arc_deg) || converse_arc_deg < 0.0) {
        return std::unexpected(
            std::string(kFeature) +
            ": direct and converse arcs must be finite and non-negative");
    }
    const auto direct = true_solar_arc_mapping(
        provider, chart, direct_arc_deg, year_days);
    if (!direct) {
        return std::unexpected(direct.error());
    }
    const auto converse = true_solar_arc_mapping(
        provider, chart, -converse_arc_deg, year_days);
    if (!converse) {
        return std::unexpected(converse.error());
    }
    return TrueSolarArcPairMapping{*direct, *converse};
}

}  // namespace qizheng::western
