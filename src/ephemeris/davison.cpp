#include "qizheng/davison.hpp"

#include "qizheng/time.hpp"

#include <cmath>
#include <expected>
#include <string>

namespace qizheng::western {
namespace {

[[nodiscard]] bool valid_location(const GeoLocation& location) noexcept {
    return std::isfinite(location.longitude_deg) &&
           std::isfinite(location.latitude_deg) &&
           location.latitude_deg > -90.0 &&
           location.latitude_deg < 90.0;
}

[[nodiscard]] double normalize_degrees(double degrees) noexcept {
    double normalized = std::fmod(degrees, 360.0);
    if (normalized < 0.0) {
        normalized += 360.0;
    }
    return normalized;
}

// Same rule as composite charts and the independent midpoint table: the
// arithmetic mean of normalized longitudes, shifted by 180 degrees when the
// two longitudes are more than a semicircle apart. Exactly 180 degrees apart
// uses the normalized arithmetic mean.
[[nodiscard]] double shorter_arc_midpoint_deg(
    double first, double second) noexcept {
    const double a = normalize_degrees(first);
    const double b = normalize_degrees(second);
    double value = 0.5 * (a + b);
    if (std::abs(a - b) > 180.0) {
        value -= 180.0;
    }
    return normalize_degrees(value);
}

}  // namespace

std::expected<Chart, std::string>
build_davison_chart(const EphemerisProvider& provider,
                    const DavisonBirth& first,
                    const DavisonBirth& second,
                    const DavisonOptions& options) {
    if (!std::isfinite(first.jd_ut1) ||
        !std::isfinite(second.jd_ut1)) {
        return std::unexpected(
            "davison chart requires finite UT1 times");
    }
    if (!valid_location(first.location) ||
        !valid_location(second.location)) {
        return std::unexpected(
            "davison chart requires valid geographic locations");
    }
    const double mid_ut1 =
        0.5 * first.jd_ut1 + 0.5 * second.jd_ut1;
    if (!std::isfinite(mid_ut1)) {
        return std::unexpected(
            "davison chart midpoint UT1 is not finite");
    }
    const auto mid_tt =
        qizheng::tt_jd_from_ut1(mid_ut1);
    if (!mid_tt) {
        return std::unexpected(
            "davison chart time: " + mid_tt.error());
    }
    const auto mid_tdb =
        qizheng::tdb_jd_from_ut1(mid_ut1);
    if (!mid_tdb) {
        return std::unexpected(
            "davison chart time: " + mid_tdb.error());
    }
    const double mid_latitude =
        0.5 * first.location.latitude_deg +
        0.5 * second.location.latitude_deg;
    const double mid_longitude =
        shorter_arc_midpoint_deg(first.location.longitude_deg,
                                 second.location.longitude_deg);
    const GeoLocation mid_location{mid_latitude, mid_longitude};
    if (!valid_location(mid_location)) {
        return std::unexpected(
            "davison chart midpoint location is invalid");
    }
    const ChartRequest request{
        *mid_tdb, mid_ut1, *mid_tt, mid_location,
        options.chart_options};
    const auto chart = build_chart(provider, request);
    if (!chart) {
        return std::unexpected(
            "davison chart: " + chart.error());
    }
    return chart;
}

std::expected<Chart, std::string>
build_marks_chart(const EphemerisProvider& provider,
                  const Chart& natal,
                  const Chart& relationship,
                  const DavisonOptions& options) {
    const DavisonBirth natal_birth{
        natal.request.jd_ut1,
        natal.request.location};
    const DavisonBirth relationship_birth{
        relationship.request.jd_ut1,
        relationship.request.location};
    const auto chart = build_davison_chart(
        provider, natal_birth, relationship_birth,
        options);
    if (!chart) {
        return std::unexpected(
            "marks chart: " + chart.error());
    }
    return chart;
}

}  // namespace qizheng::western
