#include "qizheng/planetary_hours.hpp"

#include "qizheng/time.hpp"
#include "rise_set_core.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <expected>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace qizheng::western {
namespace {

constexpr double kPi = std::numbers::pi;

[[nodiscard]] double normalize_degrees(double degrees) noexcept {
    double normalized = std::fmod(degrees, 360.0);
    if (normalized < 0.0) {
        normalized += 360.0;
    }
    return normalized;
}

[[nodiscard]] bool valid_latitude(double latitude_deg) noexcept {
    return std::isfinite(latitude_deg) && latitude_deg > -90.0 &&
           latitude_deg < 90.0;
}

constexpr std::array<std::string_view, 7> kWeekdayNames = {
    "星期日", "星期一", "星期二", "星期三",
    "星期四", "星期五", "星期六",
};

constexpr double kEarthEquatorialRadiusKm = 6378.14;
constexpr double kSolarRiseAltitudeDeg = -0.8333;
constexpr double kStandardRefractionDeg = 0.5667;
constexpr double kMoonRiseParallaxFactor = 0.7275;

struct EquatorialPosition {
    double right_ascension_deg = 0.0;
    double declination_rad = 0.0;
    double gast_deg = 0.0;
    double distance_km = 0.0;
};

[[nodiscard]] std::expected<EquatorialPosition, std::string>
apparent_equatorial(const EphemerisProvider& provider, Body body,
                    double jd_tdb) {
    const auto ecliptic =
        provider.apparent_geocentric_ecliptic(body, jd_tdb);
    if (!ecliptic) {
        return std::unexpected(
            "equatorial position: " + ecliptic.error());
    }
    if (!std::isfinite(ecliptic->longitude_deg) ||
        !std::isfinite(ecliptic->latitude_deg)) {
        return std::unexpected(
            "equatorial position requires finite longitude and "
            "latitude");
    }
    const auto tt = tt_jd_from_tdb(jd_tdb);
    if (!tt) {
        return std::unexpected("equatorial position time: " +
                               tt.error());
    }
    const auto ut1 = ut1_jd_from_tdb(jd_tdb);
    if (!ut1) {
        return std::unexpected("equatorial position time: " +
                               ut1.error());
    }
    const auto orientation = earth_orientation(*ut1, *tt);
    if (!orientation) {
        return std::unexpected(
            "equatorial position orientation: " +
            orientation.error());
    }
    const double obliquity =
        orientation->true_obliquity_deg * kPi / 180.0;
    const double longitude =
        ecliptic->longitude_deg * kPi / 180.0;
    const double latitude =
        ecliptic->latitude_deg * kPi / 180.0;
    const double cos_latitude = std::cos(latitude);
    const double equinox_x =
        cos_latitude * std::cos(longitude);
    const double equinox_y =
        cos_latitude * std::sin(longitude) * std::cos(obliquity) -
        std::sin(latitude) * std::sin(obliquity);
    const double equinox_z =
        cos_latitude * std::sin(longitude) * std::sin(obliquity) +
        std::sin(latitude) * std::cos(obliquity);
    return EquatorialPosition{
        std::atan2(equinox_y, equinox_x) * 180.0 / kPi,
        std::asin(std::clamp(equinox_z, -1.0, 1.0)),
        orientation->gast_deg,
        ecliptic->distance_km};
}

[[nodiscard]] double local_sidereal_minus_ra_deg(
    const EquatorialPosition& position,
    const GeoLocation& location) noexcept {
    return local_apparent_sidereal_time_deg(
               position.gast_deg, location) -
           position.right_ascension_deg;
}

[[nodiscard]] double local_hour_angle_deg(
    const EquatorialPosition& position,
    const GeoLocation& location) noexcept {
    return normalize_degrees(
        local_sidereal_minus_ra_deg(position, location));
}

[[nodiscard]] double signed_local_hour_angle_deg(
    const EquatorialPosition& position,
    const GeoLocation& location) noexcept {
    return std::remainder(
        local_sidereal_minus_ra_deg(position, location),
        360.0);
}

[[nodiscard]] double altitude_deg(
    const EquatorialPosition& position,
    const GeoLocation& location) noexcept {
    const double hour_angle =
        local_hour_angle_deg(position, location) * kPi / 180.0;
    const double latitude =
        location.latitude_deg * kPi / 180.0;
    return std::asin(std::clamp(
               std::sin(latitude) *
                       std::sin(position.declination_rad) +
                   std::cos(latitude) *
                       std::cos(position.declination_rad) *
                       std::cos(hour_angle),
               -1.0, 1.0)) *
           180.0 / kPi;
}

}  // namespace

std::string_view weekday_name(Weekday weekday) noexcept {
    const std::size_t index = static_cast<std::size_t>(weekday);
    return index < kWeekdayNames.size() ? kWeekdayNames[index]
                                        : std::string_view{};
}

std::expected<SolarDayTimes, std::string>
solar_day_times(const EphemerisProvider& provider,
                double target_jd_tdb,
                const GeoLocation& location,
                const SolarTimesOptions& options) {
    if (!std::isfinite(target_jd_tdb)) {
        return std::unexpected(
            "solar day target jd_tdb must be finite");
    }
    if (!std::isfinite(location.longitude_deg) ||
        !valid_latitude(location.latitude_deg)) {
        return std::unexpected(
            "solar day requires a valid geographic "
            "location");
    }
    const double threshold = options.sunrise_altitude_deg;
    if (!std::isfinite(threshold) || threshold <= -90.0 ||
        threshold >= 90.0) {
        return std::unexpected(
            "solar day sunrise altitude must be finite and "
            "between -90 and 90 degrees");
    }

    const auto sun_altitude_deg =
        [&](double jd_tdb) -> std::expected<double, std::string> {
        const auto position =
            apparent_equatorial(provider, Body::Sun, jd_tdb);
        if (!position) {
            return std::unexpected(position.error());
        }
        return altitude_deg(*position, location);
    };
    const auto sun_hour_angle_deg =
        [&](double jd_tdb) -> std::expected<double, std::string> {
        const auto position =
            apparent_equatorial(provider, Body::Sun, jd_tdb);
        if (!position) {
            return std::unexpected(position.error());
        }
        return signed_local_hour_angle_deg(*position, location);
    };

    constexpr double kSearchBeforeDays = 2.0;
    constexpr double kSearchAfterDays = 2.5;
    constexpr double kStepDays = 0.25;
    const double search_start = target_jd_tdb - kSearchBeforeDays;
    const double search_end = target_jd_tdb + kSearchAfterDays;
    std::vector<std::pair<double, bool>> crossings;

    const auto find_root =
        [&](double low, double high,
            double low_value) -> std::expected<double, std::string> {
        for (int iteration = 0; iteration < 60; ++iteration) {
            const double middle = 0.5 * (low + high);
            const auto altitude = sun_altitude_deg(middle);
            if (!altitude) {
                return std::unexpected(altitude.error());
            }
            const double value = *altitude - threshold;
            if (value == 0.0) {
                return middle;
            }
            if ((low_value < 0.0) != (value < 0.0)) {
                high = middle;
            } else {
                low = middle;
                low_value = value;
            }
        }
        return 0.5 * (low + high);
    };

    double previous_jd = search_start;
    const auto first_altitude = sun_altitude_deg(previous_jd);
    if (!first_altitude) {
        return std::unexpected(first_altitude.error());
    }
    double previous_value = *first_altitude - threshold;
    const int step_count = static_cast<int>(
        std::ceil((search_end - search_start) / kStepDays));
    for (int step = 1; step <= step_count; ++step) {
        const double current_jd =
            step == step_count
                ? search_end
                : search_start +
                      static_cast<double>(step) * kStepDays;
        const auto altitude = sun_altitude_deg(current_jd);
        if (!altitude) {
            return std::unexpected(altitude.error());
        }
        const double value = *altitude - threshold;
        if (previous_value < 0.0 && value >= 0.0) {
            double root = current_jd;
            if (value > 0.0) {
                const auto found =
                    find_root(previous_jd, current_jd, previous_value);
                if (!found) {
                    return std::unexpected(found.error());
                }
                root = *found;
            }
            crossings.emplace_back(root, true);
        } else if (previous_value > 0.0 && value <= 0.0) {
            double root = current_jd;
            if (value < 0.0) {
                const auto found =
                    find_root(previous_jd, current_jd, previous_value);
                if (!found) {
                    return std::unexpected(found.error());
                }
                root = *found;
            }
            crossings.emplace_back(root, false);
        }
        previous_jd = current_jd;
        previous_value = value;
    }
    if (crossings.empty()) {
        return std::unexpected(
            "no sunrise or sunset found within the search window");
    }
    std::sort(
        crossings.begin(), crossings.end(),
        [](const auto& left, const auto& right) {
            return left.first < right.first;
        });

    std::optional<std::size_t> sunrise_index;
    for (std::size_t index = 0; index < crossings.size(); ++index) {
        if (crossings[index].second &&
            crossings[index].first <= target_jd_tdb) {
            sunrise_index = index;
        }
    }
    if (!sunrise_index) {
        return std::unexpected(
            "no sunrise at or before the target within the "
            "search window");
    }
    std::optional<std::size_t> sunset_index;
    for (std::size_t index = *sunrise_index + 1;
         index < crossings.size(); ++index) {
        if (!crossings[index].second) {
            sunset_index = index;
            break;
        }
    }
    if (!sunset_index) {
        return std::unexpected(
            "no sunset after the solar day start");
    }
    std::optional<std::size_t> next_sunrise_index;
    for (std::size_t index = *sunset_index + 1;
         index < crossings.size(); ++index) {
        if (crossings[index].second) {
            next_sunrise_index = index;
            break;
        }
    }
    if (!next_sunrise_index) {
        return std::unexpected(
            "no next sunrise after sunset within the "
            "search window");
    }

    const double sunrise = crossings[*sunrise_index].first;
    const double sunset = crossings[*sunset_index].first;
    const double next_sunrise =
        crossings[*next_sunrise_index].first;
    if (!(sunrise < sunset && sunset < next_sunrise)) {
        return std::unexpected(
            "solar day boundaries are not ordered");
    }

    const auto solar_noon =
        [&]() -> std::expected<double, std::string> {
        const auto sunrise_angle =
            sun_hour_angle_deg(sunrise);
        const auto sunset_angle =
            sun_hour_angle_deg(sunset);
        if (!sunrise_angle) {
            return std::unexpected(sunrise_angle.error());
        }
        if (!sunset_angle) {
            return std::unexpected(sunset_angle.error());
        }
        if (!(*sunrise_angle < 0.0 && *sunset_angle > 0.0)) {
            return std::unexpected(
                "solar transit is not bracketed within the "
                "solar day");
        }
        double low = sunrise;
        double high = sunset;
        for (int iteration = 0; iteration < 60; ++iteration) {
            const double middle = 0.5 * (low + high);
            const auto angle = sun_hour_angle_deg(middle);
            if (!angle) {
                return std::unexpected(angle.error());
            }
            if (*angle < 0.0) {
                low = middle;
            } else {
                high = middle;
            }
        }
        return 0.5 * (low + high);
    };
    const auto noon = solar_noon();
    if (!noon) {
        return std::unexpected(noon.error());
    }

    SolarDayTimes result;
    result.target_jd_tdb = target_jd_tdb;
    result.sunrise_jd_tdb = sunrise;
    result.sunset_jd_tdb = sunset;
    result.next_sunrise_jd_tdb = next_sunrise;
    result.solar_noon_jd_tdb = *noon;
    return result;
}

std::expected<PlanetaryHoursSet, std::string>
planetary_hours(const EphemerisProvider& provider,
                double target_jd_tdb,
                const GeoLocation& location,
                Weekday day_weekday,
                const SolarTimesOptions& options) {
    if (static_cast<std::size_t>(day_weekday) >=
        kWeekdayNames.size()) {
        return std::unexpected(
            "planetary hours weekday is invalid");
    }
    const auto day =
        solar_day_times(provider, target_jd_tdb, location, options);
    if (!day) {
        return std::unexpected(day.error());
    }
    const double day_length =
        day->sunset_jd_tdb - day->sunrise_jd_tdb;
    const double night_length =
        day->next_sunrise_jd_tdb - day->sunset_jd_tdb;
    if (!std::isfinite(day_length) ||
        !std::isfinite(night_length) || day_length <= 0.0 ||
        night_length <= 0.0) {
        return std::unexpected(
            "planetary hours require positive finite day and "
            "night lengths");
    }

    constexpr std::array<ClassicalRuler, 7> kChaldeanOrder = {
        ClassicalRuler::Sun,     ClassicalRuler::Venus,
        ClassicalRuler::Mercury, ClassicalRuler::Moon,
        ClassicalRuler::Saturn,  ClassicalRuler::Jupiter,
        ClassicalRuler::Mars,
    };
    constexpr std::array<ClassicalRuler, 7> kDayRulers = {
        ClassicalRuler::Sun,     ClassicalRuler::Moon,
        ClassicalRuler::Mars,    ClassicalRuler::Mercury,
        ClassicalRuler::Jupiter, ClassicalRuler::Venus,
        ClassicalRuler::Saturn,
    };
    const std::size_t weekday_index =
        static_cast<std::size_t>(day_weekday);
    const ClassicalRuler day_ruler = kDayRulers[weekday_index];
    std::size_t first_index = 0;
    for (std::size_t index = 0; index < kChaldeanOrder.size();
         ++index) {
        if (kChaldeanOrder[index] == day_ruler) {
            first_index = index;
            break;
        }
    }

    PlanetaryHoursSet result;
    result.target_jd_tdb = target_jd_tdb;
    result.sunrise_jd_tdb = day->sunrise_jd_tdb;
    result.sunset_jd_tdb = day->sunset_jd_tdb;
    result.next_sunrise_jd_tdb = day->next_sunrise_jd_tdb;
    result.solar_noon_jd_tdb = day->solar_noon_jd_tdb;
    result.weekday = day_weekday;
    result.day_ruler = day_ruler;
    const double day_hour_length = day_length / 12.0;
    const double night_hour_length = night_length / 12.0;
    result.hours.reserve(24);
    for (std::size_t index = 0; index < 24; ++index) {
        PlanetaryHour hour;
        hour.index = static_cast<std::uint8_t>(index);
        hour.day_hour = index < 12;
        hour.ruler =
            kChaldeanOrder[(first_index + index) %
                           kChaldeanOrder.size()];
        if (index < 12) {
            hour.start_jd_tdb =
                day->sunrise_jd_tdb +
                static_cast<double>(index) * day_hour_length;
            hour.end_jd_tdb =
                index == 11
                    ? day->sunset_jd_tdb
                    : day->sunrise_jd_tdb +
                          static_cast<double>(index + 1) *
                              day_hour_length;
        } else {
            hour.start_jd_tdb =
                day->sunset_jd_tdb +
                static_cast<double>(index - 12) *
                    night_hour_length;
            hour.end_jd_tdb =
                index == 23
                    ? day->next_sunrise_jd_tdb
                    : day->sunset_jd_tdb +
                          static_cast<double>(index - 11) *
                              night_hour_length;
        }
        result.hours.push_back(hour);
    }
    for (std::size_t index = 0; index < result.hours.size(); ++index) {
        const auto& hour = result.hours[index];
        if (target_jd_tdb >= hour.start_jd_tdb &&
            target_jd_tdb < hour.end_jd_tdb) {
            result.active_index =
                static_cast<std::uint8_t>(index);
            break;
        }
    }
    if (target_jd_tdb >= result.hours.back().end_jd_tdb) {
        return std::unexpected(
            "planetary hours do not contain the target");
    }
    return result;
}

std::expected<RiseSetResult, std::string>
rise_set_events(const EphemerisProvider& provider, Body body,
                double start_jd_tdb, double end_jd_tdb,
                const GeoLocation& location,
                const RiseSetOptions& options) {
    if (body == Body::Earth ||
        static_cast<std::size_t>(body) >
            static_cast<std::size_t>(Body::Pluto)) {
        return std::unexpected(
            "rise/set events require the Sun, Moon, or a "
            "planet");
    }
    if (!std::isfinite(start_jd_tdb) ||
        !std::isfinite(end_jd_tdb)) {
        return std::unexpected(
            "rise/set search requires finite start and end");
    }
    if (!(start_jd_tdb < end_jd_tdb)) {
        return std::unexpected(
            "rise/set search end must be after start");
    }
    constexpr double kMaxWindowDays = 32.0;
    if (end_jd_tdb - start_jd_tdb > kMaxWindowDays) {
        return std::unexpected(
            "rise/set search window must be at most 32 days");
    }
    if (!std::isfinite(location.longitude_deg) ||
        !valid_latitude(location.latitude_deg)) {
        return std::unexpected(
            "rise/set search requires a valid geographic "
            "location");
    }
    if (options.rise_altitude_deg) {
        const double altitude = *options.rise_altitude_deg;
        if (!std::isfinite(altitude) || altitude <= -90.0 ||
            altitude >= 90.0) {
            return std::unexpected(
                "rise/set altitude must be finite and between "
                "-90 and 90 degrees");
        }
    }

    const auto rise_threshold_deg =
        [&](const EquatorialPosition& position)
        -> std::expected<double, std::string> {
        if (options.rise_altitude_deg) {
            return *options.rise_altitude_deg;
        }
        if (body == Body::Sun) {
            return kSolarRiseAltitudeDeg;
        }
        if (body == Body::Moon) {
            const double distance = position.distance_km;
            if (!std::isfinite(distance) ||
                !(distance > kEarthEquatorialRadiusKm)) {
                return std::unexpected(
                    "moon rise/set requires a finite distance "
                    "greater than Earth's equatorial radius");
            }
            const double parallax_deg =
                std::asin(kEarthEquatorialRadiusKm / distance) *
                180.0 / kPi;
            return kMoonRiseParallaxFactor * parallax_deg -
                   kStandardRefractionDeg;
        }
        return -kStandardRefractionDeg;
    };

    const auto sample_at =
        [&](double jd_tdb)
        -> std::expected<rise_set_core::RiseSetSample,
                         std::string> {
        const auto position =
            apparent_equatorial(provider, body, jd_tdb);
        if (!position) {
            return std::unexpected(position.error());
        }
        const auto threshold = rise_threshold_deg(*position);
        if (!threshold) {
            return std::unexpected(threshold.error());
        }
        const double hour_angle =
            signed_local_hour_angle_deg(*position, location);
        return rise_set_core::RiseSetSample{
            altitude_deg(*position, location),
            *threshold,
            hour_angle,
            std::remainder(hour_angle - 180.0, 360.0)};
    };
    const auto search =
        rise_set_core::search_rise_set_events(
            start_jd_tdb, end_jd_tdb, sample_at);
    if (!search) {
        return std::unexpected(search.error());
    }
    RiseSetResult result;
    result.body = body;
    result.start_jd_tdb = start_jd_tdb;
    result.end_jd_tdb = end_jd_tdb;
    result.window_state = search->window_state;
    result.events = std::move(search->events);
    return result;
}

std::expected<LunarEclipseVisibility, std::string>
lunar_eclipse_visibility(const EphemerisProvider& provider,
                         double maximum_jd_tdb,
                         const GeoLocation& location) {
    if (!std::isfinite(maximum_jd_tdb)) {
        return std::unexpected(
            "lunar eclipse visibility requires a finite "
            "maximum TDB Julian day");
    }
    if (!std::isfinite(location.longitude_deg) ||
        !valid_latitude(location.latitude_deg)) {
        return std::unexpected(
            "lunar eclipse visibility requires a valid "
            "geographic location");
    }
    const auto state =
        lunar_eclipse_state(provider, maximum_jd_tdb);
    if (!state) {
        return std::unexpected(
            "lunar eclipse visibility: " + state.error());
    }
    if (state->kind == LunarEclipseKind::None) {
        return std::unexpected(
            "lunar eclipse visibility: the given time is "
            "not a lunar eclipse");
    }
    const auto contacts =
        lunar_eclipse_contacts(provider, maximum_jd_tdb);
    if (!contacts) {
        return std::unexpected(
            "lunar eclipse visibility: " +
            contacts.error());
    }
    if (!contacts->p1_jd_tdb || !contacts->p4_jd_tdb) {
        return std::unexpected(
            "lunar eclipse visibility: contacts are "
            "incomplete");
    }
    const auto moon_threshold =
        [&](const EquatorialPosition& position)
        -> std::expected<double, std::string> {
        const double distance = position.distance_km;
        if (!std::isfinite(distance) ||
            !(distance > kEarthEquatorialRadiusKm)) {
            return std::unexpected(
                "lunar eclipse visibility requires a "
                "finite Moon distance greater than "
                "Earth's equatorial radius");
        }
        const double parallax_deg =
            std::asin(kEarthEquatorialRadiusKm / distance) *
            180.0 / kPi;
        return kMoonRiseParallaxFactor * parallax_deg -
               kStandardRefractionDeg;
    };
    const auto maximum_position =
        apparent_equatorial(provider, Body::Moon,
                            maximum_jd_tdb);
    if (!maximum_position) {
        return std::unexpected(
            "lunar eclipse visibility: " +
            maximum_position.error());
    }
    const auto maximum_threshold =
        moon_threshold(*maximum_position);
    if (!maximum_threshold) {
        return std::unexpected(
            "lunar eclipse visibility: " +
            maximum_threshold.error());
    }
    LunarEclipseVisibility result;
    result.kind = state->kind;
    result.maximum_jd_tdb = maximum_jd_tdb;
    result.maximum_altitude_deg =
        altitude_deg(*maximum_position, location);
    result.threshold_deg = *maximum_threshold;
    result.visible_at_maximum =
        result.maximum_altitude_deg > result.threshold_deg;
    const auto events = rise_set_events(
        provider, Body::Moon, *contacts->p1_jd_tdb,
        *contacts->p4_jd_tdb, location, RiseSetOptions{});
    if (!events) {
        return std::unexpected(
            "lunar eclipse visibility: " + events.error());
    }
    bool crossing = false;
    for (const auto& event : events->events) {
        if (event.kind == RiseSetEventKind::Rise ||
            event.kind == RiseSetEventKind::Set) {
            crossing = true;
            break;
        }
    }
    bool visible = crossing;
    if (!visible) {
        const auto start_position =
            apparent_equatorial(provider, Body::Moon,
                                *contacts->p1_jd_tdb);
        if (!start_position) {
            return std::unexpected(
                "lunar eclipse visibility: " +
                start_position.error());
        }
        const auto start_threshold =
            moon_threshold(*start_position);
        if (!start_threshold) {
            return std::unexpected(
                "lunar eclipse visibility: " +
                start_threshold.error());
        }
        visible = altitude_deg(*start_position, location) >
                  *start_threshold;
    }
    result.visible_during_eclipse = visible;
    return result;
}

}  // namespace qizheng::western
