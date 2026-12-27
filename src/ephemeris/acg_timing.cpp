// qizheng 占星地理线（ACG）本地成角时间窗实现。
// 需要 EphemerisProvider、TDB↔UT1/TT 换算与地球定向，属于 qizheng_ephemeris。

#include "qizheng/western.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

#include "qizheng/sidereal.hpp"
#include "qizheng/time.hpp"

namespace qizheng::western {
namespace {

constexpr double kPi = std::numbers::pi;

[[nodiscard]] double normalize_degrees(double degrees) noexcept {
    double value = std::fmod(degrees, 360.0);
    if (value < 0.0) {
        value += 360.0;
    }
    return value;
}

[[nodiscard]] bool valid_latitude(double latitude_deg) noexcept {
    return std::isfinite(latitude_deg) &&
           latitude_deg > -90.0 && latitude_deg < 90.0;
}

[[nodiscard]] bool valid_obliquity(double obliquity_deg) noexcept {
    return std::isfinite(obliquity_deg) &&
           obliquity_deg > 0.0 && obliquity_deg < 90.0;
}

struct AcgTimingState {
    double hour_angle_deg = 0.0;
    double altitude_deg = 0.0;
};

[[nodiscard]] double acg_wrap_half_turn(double degrees) noexcept {
    double value = std::fmod(degrees + 180.0, 360.0);
    if (value < 0.0) {
        value += 360.0;
    }
    return value - 180.0;
}

[[nodiscard]] std::expected<AcgTimingState, std::string>
acg_timing_state(const EphemerisProvider& provider,
                 const GeoLocation& location, Body body,
                 double jd_tdb) {
    const auto ut1 = ut1_jd_from_tdb(jd_tdb);
    if (!ut1) {
        return std::unexpected(
            "astrocartography time windows: " + ut1.error());
    }
    const auto tt = tt_jd_from_tdb(jd_tdb);
    if (!tt) {
        return std::unexpected(
            "astrocartography time windows: " + tt.error());
    }
    const auto orientation = earth_orientation(*ut1, *tt);
    if (!orientation) {
        return std::unexpected(
            "astrocartography time windows: " +
            orientation.error());
    }
    if (!std::isfinite(orientation->gast_deg) ||
        !valid_obliquity(orientation->true_obliquity_deg)) {
        return std::unexpected(
            "astrocartography time windows: invalid Earth "
            "orientation");
    }
    const auto position =
        provider.apparent_geocentric_ecliptic(body, jd_tdb);
    if (!position) {
        return std::unexpected(
            "astrocartography time windows: " +
            position.error());
    }
    if (!std::isfinite(position->longitude_deg) ||
        !std::isfinite(position->latitude_deg) ||
        position->latitude_deg < -90.0 ||
        position->latitude_deg > 90.0) {
        return std::unexpected(
            "astrocartography time windows: body longitude "
            "and latitude must be finite");
    }
    const double eps =
        orientation->true_obliquity_deg * kPi / 180.0;
    const double lon = position->longitude_deg * kPi / 180.0;
    const double lat = position->latitude_deg * kPi / 180.0;
    const double x = std::cos(lat) * std::cos(lon);
    const double y = std::cos(lat) * std::sin(lon) * std::cos(eps) -
                     std::sin(lat) * std::sin(eps);
    const double z = std::sin(lat) * std::cos(eps) +
                     std::cos(lat) * std::sin(eps) * std::sin(lon);
    const double right_ascension =
        normalize_degrees(std::atan2(y, x) * 180.0 / kPi);
    const double declination =
        std::asin(std::clamp(z, -1.0, 1.0));
    const double hour_angle = normalize_degrees(
        orientation->gast_deg + location.longitude_deg -
        right_ascension);
    const double phi = location.latitude_deg * kPi / 180.0;
    const double altitude =
        std::asin(std::clamp(
            std::sin(phi) * std::sin(declination) +
                std::cos(phi) * std::cos(declination) *
                    std::cos(hour_angle * kPi / 180.0),
            -1.0, 1.0)) *
        180.0 / kPi;
    return AcgTimingState{hour_angle, altitude};
}

[[nodiscard]] std::expected<double, std::string>
acg_angle_distance(const EphemerisProvider& provider,
                   const GeoLocation& location, Body body,
                   AstrocartographyLineKind angle,
                   double jd_tdb) {
    const auto state =
        acg_timing_state(provider, location, body, jd_tdb);
    if (!state) {
        return std::unexpected(state.error());
    }
    switch (angle) {
        case AstrocartographyLineKind::Midheaven:
            return std::abs(
                acg_wrap_half_turn(state->hour_angle_deg));
        case AstrocartographyLineKind::ImumCoeli:
            return std::abs(acg_wrap_half_turn(
                state->hour_angle_deg - 180.0));
        case AstrocartographyLineKind::Ascendant:
        case AstrocartographyLineKind::Descendant:
            return std::abs(state->altitude_deg);
    }
    return std::unexpected(
        "astrocartography time windows: invalid angle");
}

[[nodiscard]] std::expected<double, std::string>
acg_window_boundary(const EphemerisProvider& provider,
                    const GeoLocation& location, Body body,
                    AstrocartographyLineKind angle,
                    double exact_jd_tdb, int direction,
                    double limit_jd_tdb, double orb_deg) {
    if (!(orb_deg > 0.0)) {
        return exact_jd_tdb;
    }
    double step = orb_deg / 360.0;
    if (!(step > 1e-9)) {
        step = 1e-9;
    }
    double outside = 0.0;
    while (true) {
        const double probe =
            exact_jd_tdb +
            static_cast<double>(direction) * step;
        if ((direction < 0 && probe <= limit_jd_tdb) ||
            (direction > 0 && probe >= limit_jd_tdb)) {
            const auto distance = acg_angle_distance(
                provider, location, body, angle, limit_jd_tdb);
            if (!distance) {
                return std::unexpected(distance.error());
            }
            if (*distance < orb_deg) {
                return limit_jd_tdb;
            }
            outside = limit_jd_tdb;
            break;
        }
        const auto distance = acg_angle_distance(
            provider, location, body, angle, probe);
        if (!distance) {
            return std::unexpected(distance.error());
        }
        if (*distance >= orb_deg) {
            outside = probe;
            break;
        }
        step *= 2.0;
    }
    double outside_value = outside;
    double inside_value = exact_jd_tdb;
    for (int iteration = 0; iteration < 50; ++iteration) {
        const double middle =
            0.5 * (outside_value + inside_value);
        const auto distance = acg_angle_distance(
            provider, location, body, angle, middle);
        if (!distance) {
            return std::unexpected(distance.error());
        }
        if (*distance >= orb_deg) {
            outside_value = middle;
        } else {
            inside_value = middle;
        }
    }
    return 0.5 * (outside_value + inside_value);
}

}  // namespace

std::expected<AstrocartographyTimeWindowSet, std::string>
astrocartography_time_windows(
    const EphemerisProvider& provider,
    const GeoLocation& location, double start_jd_tdb,
    double end_jd_tdb,
    const AstrocartographyTimingOptions& options) {
    if (!std::isfinite(location.longitude_deg) ||
        !valid_latitude(location.latitude_deg)) {
        return std::unexpected(
            "astrocartography time windows: location must "
            "have finite longitude and latitude in (-90, 90)");
    }
    if (!std::isfinite(start_jd_tdb) ||
        !std::isfinite(end_jd_tdb)) {
        return std::unexpected(
            "astrocartography time windows: start and end "
            "jd_tdb must be finite");
    }
    if (!(end_jd_tdb > start_jd_tdb)) {
        return std::unexpected(
            "astrocartography time windows: end must exceed "
            "start");
    }
    if (!std::isfinite(options.orb_deg) ||
        options.orb_deg < 0.0 ||
        options.orb_deg >= 90.0) {
        return std::unexpected(
            "astrocartography time windows: orb_deg must be "
            "finite and in [0, 90)");
    }
    if (!std::isfinite(options.scan_step_days) ||
        options.scan_step_days <= 0.0) {
        return std::unexpected(
            "astrocartography time windows: scan_step_days "
            "must be finite and positive");
    }
    const double span = end_jd_tdb - start_jd_tdb;
    const double step_count = span / options.scan_step_days;
    if (!std::isfinite(step_count) ||
        step_count > 50000.0) {
        return std::unexpected(
            "astrocartography time windows: scan produces "
            "more than 50000 samples per body");
    }
    const std::size_t steps = std::max<std::size_t>(
        1, static_cast<std::size_t>(std::ceil(step_count)));
    std::vector<double> times(steps + 1);
    for (std::size_t index = 0; index <= steps;
         ++index) {
        times[index] =
            start_jd_tdb +
            span * static_cast<double>(index) /
                static_cast<double>(steps);
    }
    times[steps] = end_jd_tdb;

    AstrocartographyTimeWindowSet result;
    result.location = location;
    result.start_jd_tdb = start_jd_tdb;
    result.end_jd_tdb = end_jd_tdb;
    result.orb_deg = options.orb_deg;
    result.scan_step_days = options.scan_step_days;

    constexpr std::array<AstrocartographyLineKind, 2>
        kHourAngleAngles = {
            AstrocartographyLineKind::Midheaven,
            AstrocartographyLineKind::ImumCoeli,
        };
    for (const Body body : kBodyOrder) {
        const auto first_state = acg_timing_state(
            provider, location, body, times[0]);
        if (!first_state) {
            return std::unexpected(first_state.error());
        }
        AcgTimingState previous = *first_state;
        const auto add_window =
            [&](AstrocartographyLineKind angle,
                double exact) -> std::expected<void, std::string> {
            double left = exact;
            double right = exact;
            if (options.orb_deg > 0.0) {
                const auto left_boundary = acg_window_boundary(
                    provider, location, body, angle, exact, -1,
                    start_jd_tdb, options.orb_deg);
                if (!left_boundary) {
                    return std::unexpected(
                        left_boundary.error());
                }
                const auto right_boundary = acg_window_boundary(
                    provider, location, body, angle, exact, 1,
                    end_jd_tdb, options.orb_deg);
                if (!right_boundary) {
                    return std::unexpected(
                        right_boundary.error());
                }
                left = *left_boundary;
                right = *right_boundary;
            }
            result.windows.push_back(
                AstrocartographyTimeWindow{
                    body, angle, exact, left, right});
            return {};
        };
        const auto find_hour_angle_root =
            [&](double low, double high,
                double target) -> std::expected<double, std::string> {
            for (int iteration = 0; iteration < 60;
                 ++iteration) {
                const double middle = 0.5 * (low + high);
                const auto state = acg_timing_state(
                    provider, location, body, middle);
                if (!state) {
                    return std::unexpected(state.error());
                }
                const double value = acg_wrap_half_turn(
                    state->hour_angle_deg - target);
                if (value < 0.0) {
                    low = middle;
                } else {
                    high = middle;
                }
            }
            return 0.5 * (low + high);
        };
        const auto find_altitude_root =
            [&](double low, double high, bool rising)
                -> std::expected<double, std::string> {
            for (int iteration = 0; iteration < 60;
                 ++iteration) {
                const double middle = 0.5 * (low + high);
                const auto state = acg_timing_state(
                    provider, location, body, middle);
                if (!state) {
                    return std::unexpected(state.error());
                }
                if (rising) {
                    if (state->altitude_deg < 0.0) {
                        low = middle;
                    } else {
                        high = middle;
                    }
                } else {
                    if (state->altitude_deg > 0.0) {
                        low = middle;
                    } else {
                        high = middle;
                    }
                }
            }
            return 0.5 * (low + high);
        };
        for (std::size_t index = 1; index <= steps;
             ++index) {
            const auto current_result = acg_timing_state(
                provider, location, body, times[index]);
            if (!current_result) {
                return std::unexpected(current_result.error());
            }
            const AcgTimingState current = *current_result;
            const double previous_time = times[index - 1];
            const double current_time = times[index];
            for (std::size_t slot = 0;
                 slot < kHourAngleAngles.size(); ++slot) {
                const double target =
                    slot == 0 ? 0.0 : 180.0;
                const double previous_value =
                    acg_wrap_half_turn(
                        previous.hour_angle_deg - target);
                const double current_value =
                    acg_wrap_half_turn(
                        current.hour_angle_deg - target);
                if (previous_value < 0.0 &&
                    current_value >= 0.0) {
                    const auto root = find_hour_angle_root(
                        previous_time, current_time, target);
                    if (!root) {
                        return std::unexpected(root.error());
                    }
                    const auto added = add_window(
                        kHourAngleAngles[slot], *root);
                    if (!added) {
                        return std::unexpected(added.error());
                    }
                }
            }
            if (previous.altitude_deg < 0.0 &&
                current.altitude_deg >= 0.0) {
                const auto root = find_altitude_root(
                    previous_time, current_time, true);
                if (!root) {
                    return std::unexpected(root.error());
                }
                const auto added = add_window(
                    AstrocartographyLineKind::Ascendant, *root);
                if (!added) {
                    return std::unexpected(added.error());
                }
            } else if (previous.altitude_deg > 0.0 &&
                       current.altitude_deg <= 0.0) {
                const auto root = find_altitude_root(
                    previous_time, current_time, false);
                if (!root) {
                    return std::unexpected(root.error());
                }
                const auto added = add_window(
                    AstrocartographyLineKind::Descendant, *root);
                if (!added) {
                    return std::unexpected(added.error());
                }
            }
            previous = current;
        }
    }
    std::sort(result.windows.begin(), result.windows.end(),
              [](const AstrocartographyTimeWindow& left,
                 const AstrocartographyTimeWindow& right) {
                  const auto left_body =
                      static_cast<unsigned>(left.body);
                  const auto right_body =
                      static_cast<unsigned>(right.body);
                  if (left_body != right_body) {
                      return left_body < right_body;
                  }
                  if (left.exact_jd_tdb !=
                      right.exact_jd_tdb) {
                      return left.exact_jd_tdb <
                             right.exact_jd_tdb;
                  }
                  return static_cast<unsigned>(left.angle) <
                         static_cast<unsigned>(right.angle);
              });
    return result;
}

}  // namespace qizheng::western
