#include "qizheng/planetary_hours.hpp"

#include "qizheng/time.hpp"
#include "rise_set_core.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <expected>
#include <limits>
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
                         const GeoLocation& location,
                         const LunarEclipseOptions& options) {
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
        lunar_eclipse_state(provider, maximum_jd_tdb, options);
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
        lunar_eclipse_contacts(provider, maximum_jd_tdb,
                               options);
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

namespace {

constexpr double kLocalSolarEclipseSunRadiusKm = 695700.0;
constexpr double kLocalSolarEclipseMoonRadiusKm = 1737.4;
constexpr double kLocalSolarEclipseEarthFlattening =
    1.0 / 298.257223563;

struct SolarLocalSample {
    double separation_deg = 0.0;
    double sun_radius_deg = 0.0;
    double moon_radius_deg = 0.0;
    double sun_altitude_deg = 0.0;
};

[[nodiscard]] std::expected<qizheng::EarthOrientation, std::string>
solar_local_orientation(double jd_tdb) {
    const auto tt = tt_jd_from_tdb(jd_tdb);
    if (!tt) {
        return std::unexpected(
            "solar local orientation: " + tt.error());
    }
    const auto ut1 = ut1_jd_from_tdb(jd_tdb);
    if (!ut1) {
        return std::unexpected(
            "solar local orientation: " + ut1.error());
    }
    const auto orientation =
        earth_orientation(*ut1, *tt);
    if (!orientation) {
        return std::unexpected(
            "solar local orientation: " +
            orientation.error());
    }
    return *orientation;
}

[[nodiscard]] std::expected<std::array<double, 3>, std::string>
solar_local_vector(const EphemerisProvider& provider,
                   Body body, double jd_tdb,
                   const qizheng::EarthOrientation& orientation,
                   const GeoLocation& location) {
    const auto position =
        provider.apparent_geocentric_ecliptic(body, jd_tdb);
    if (!position) {
        return std::unexpected(position.error());
    }
    if (!std::isfinite(position->longitude_deg) ||
        !std::isfinite(position->latitude_deg) ||
        !std::isfinite(position->distance_km) ||
        !(position->distance_km > 0.0)) {
        return std::unexpected(
            "solar local sample requires finite positions "
            "with positive distances");
    }
    const double longitude =
        position->longitude_deg * kPi / 180.0;
    const double latitude =
        position->latitude_deg * kPi / 180.0;
    const double obliquity =
        orientation.true_obliquity_deg * kPi / 180.0;
    const double cos_latitude = std::cos(latitude);
    const double geocentric_x =
        position->distance_km * cos_latitude *
        std::cos(longitude);
    const double geocentric_y =
        position->distance_km *
        (cos_latitude * std::sin(longitude) *
             std::cos(obliquity) -
         std::sin(latitude) * std::sin(obliquity));
    const double geocentric_z =
        position->distance_km *
        (cos_latitude * std::sin(longitude) *
             std::sin(obliquity) +
         std::sin(latitude) * std::cos(obliquity));
    const double geodetic_latitude =
        location.latitude_deg * kPi / 180.0;
    const double eccentricity =
        kLocalSolarEclipseEarthFlattening *
        (2.0 - kLocalSolarEclipseEarthFlattening);
    const double sin_latitude = std::sin(geodetic_latitude);
    const double prime_vertical =
        kEarthEquatorialRadiusKm /
        std::sqrt(1.0 - eccentricity * sin_latitude *
                            sin_latitude);
    const double rho_cos =
        prime_vertical * std::cos(geodetic_latitude);
    const double rho_sin =
        prime_vertical * (1.0 - eccentricity) *
        sin_latitude;
    const double sidereal =
        (orientation.gast_deg + location.longitude_deg) *
        kPi / 180.0;
    return std::array<double, 3>{
        geocentric_x - rho_cos * std::cos(sidereal),
        geocentric_y - rho_cos * std::sin(sidereal),
        geocentric_z - rho_sin,
    };
}

[[nodiscard]] std::expected<SolarLocalSample, std::string>
solar_local_sample(const EphemerisProvider& provider,
                   double jd_tdb,
                   const GeoLocation& location) {
    const auto orientation =
        solar_local_orientation(jd_tdb);
    if (!orientation) {
        return std::unexpected(orientation.error());
    }
    const auto sun = solar_local_vector(
        provider, Body::Sun, jd_tdb, *orientation,
        location);
    if (!sun) {
        return std::unexpected("Sun: " + sun.error());
    }
    const auto moon = solar_local_vector(
        provider, Body::Moon, jd_tdb, *orientation,
        location);
    if (!moon) {
        return std::unexpected("Moon: " + moon.error());
    }
    const auto dot = [](const std::array<double, 3>& left,
                        const std::array<double, 3>& right) {
        return left[0] * right[0] + left[1] * right[1] +
               left[2] * right[2];
    };
    const double sun_distance =
        std::sqrt(dot(*sun, *sun));
    const double moon_distance =
        std::sqrt(dot(*moon, *moon));
    if (!(sun_distance >
              kLocalSolarEclipseSunRadiusKm) ||
        !(moon_distance >
              kLocalSolarEclipseMoonRadiusKm)) {
        return std::unexpected(
            "solar local sample requires distances greater "
            "than the body radii");
    }
    SolarLocalSample result;
    const double cosine = std::clamp(
        dot(*sun, *moon) /
            (sun_distance * moon_distance),
        -1.0, 1.0);
    result.separation_deg =
        std::acos(cosine) * 180.0 / kPi;
    result.sun_radius_deg =
        std::asin(std::clamp(
            kLocalSolarEclipseSunRadiusKm /
                sun_distance,
            0.0, 1.0)) *
        180.0 / kPi;
    result.moon_radius_deg =
        std::asin(std::clamp(
            kLocalSolarEclipseMoonRadiusKm /
                moon_distance,
            0.0, 1.0)) *
        180.0 / kPi;
    const double right_ascension =
        std::atan2((*sun)[1], (*sun)[0]) *
        180.0 / kPi;
    const double declination = std::asin(std::clamp(
        (*sun)[2] / sun_distance, -1.0, 1.0));
    const double hour_angle =
        std::remainder(orientation->gast_deg +
                           location.longitude_deg -
                           right_ascension,
                       360.0) *
        kPi / 180.0;
    const double latitude =
        location.latitude_deg * kPi / 180.0;
    result.sun_altitude_deg =
        std::asin(std::clamp(
            std::sin(latitude) * std::sin(declination) +
                std::cos(latitude) * std::cos(declination) *
                    std::cos(hour_angle),
            -1.0, 1.0)) *
        180.0 / kPi;
    return result;
}

[[nodiscard]] double solar_local_obscuration(
    double sun_radius, double moon_radius,
    double separation) {
    if (!(sun_radius > 0.0) || !(moon_radius > 0.0)) {
        return 0.0;
    }
    if (separation >= sun_radius + moon_radius) {
        return 0.0;
    }
    if (separation <=
        std::abs(sun_radius - moon_radius)) {
        return moon_radius >= sun_radius
                   ? 1.0
                   : (moon_radius * moon_radius) /
                         (sun_radius * sun_radius);
    }
    const double distance = separation;
    const double cos_sun = std::clamp(
        (distance * distance + sun_radius * sun_radius -
         moon_radius * moon_radius) /
            (2.0 * distance * sun_radius),
        -1.0, 1.0);
    const double cos_moon = std::clamp(
        (distance * distance + moon_radius * moon_radius -
         sun_radius * sun_radius) /
            (2.0 * distance * moon_radius),
        -1.0, 1.0);
    const double product =
        (-distance + sun_radius + moon_radius) *
        (distance + sun_radius - moon_radius) *
        (distance - sun_radius + moon_radius) *
        (distance + sun_radius + moon_radius);
    const double area =
        sun_radius * sun_radius * std::acos(cos_sun) +
        moon_radius * moon_radius * std::acos(cos_moon) -
        0.5 * std::sqrt(std::max(0.0, product));
    return std::clamp(
        area / (kPi * sun_radius * sun_radius), 0.0,
        1.0);
}

}  // namespace

std::expected<SolarEclipseLocalCircumstances, std::string>
solar_eclipse_local_circumstances(
    const EphemerisProvider& provider,
    double maximum_jd_tdb,
    const GeoLocation& location) {
    constexpr std::string_view kContext =
        "solar eclipse local circumstances";
    if (!std::isfinite(maximum_jd_tdb)) {
        return std::unexpected(
            std::string(kContext) +
            " requires a finite maximum TDB Julian day");
    }
    if (!std::isfinite(location.longitude_deg) ||
        !valid_latitude(location.latitude_deg)) {
        return std::unexpected(
            std::string(kContext) +
            " requires a valid geographic location");
    }
    const auto geocentric =
        solar_eclipse_state(provider, maximum_jd_tdb);
    if (!geocentric) {
        return std::unexpected(
            std::string(kContext) + ": " +
            geocentric.error());
    }
    if (geocentric->kind == SolarEclipseKind::None) {
        return std::unexpected(
            std::string(kContext) +
            ": the given time is not a solar eclipse");
    }
    constexpr double kHalfWindowDays = 0.35;
    constexpr int kSamples = 140;
    constexpr double kStepDays =
        2.0 * kHalfWindowDays /
        static_cast<double>(kSamples);
    const auto separation_at =
        [&](double jd_tdb)
        -> std::expected<double, std::string> {
        const auto sample =
            solar_local_sample(provider, jd_tdb, location);
        if (!sample) {
            return std::unexpected(sample.error());
        }
        return sample->separation_deg;
    };
    double best_jd = maximum_jd_tdb;
    double best_separation =
        std::numeric_limits<double>::infinity();
    for (int index = 0; index <= kSamples; ++index) {
        const double jd =
            maximum_jd_tdb - kHalfWindowDays +
            kStepDays * static_cast<double>(index);
        const auto separation = separation_at(jd);
        if (!separation) {
            return std::unexpected(
                std::string(kContext) + ": " +
                separation.error());
        }
        if (*separation < best_separation) {
            best_separation = *separation;
            best_jd = jd;
        }
    }
    double low = std::max(
        maximum_jd_tdb - kHalfWindowDays,
        best_jd - kStepDays);
    double high = std::min(
        maximum_jd_tdb + kHalfWindowDays,
        best_jd + kStepDays);
    constexpr double kGoldenRatio = 0.6180339887498949;
    double x1 = high - kGoldenRatio * (high - low);
    double x2 = low + kGoldenRatio * (high - low);
    auto f1 = separation_at(x1);
    if (!f1) {
        return std::unexpected(
            std::string(kContext) + ": " + f1.error());
    }
    auto f2 = separation_at(x2);
    if (!f2) {
        return std::unexpected(
            std::string(kContext) + ": " + f2.error());
    }
    for (int index = 0; index < 60; ++index) {
        if (*f1 < *f2) {
            high = x2;
            x2 = x1;
            f2 = f1;
            x1 = high - kGoldenRatio * (high - low);
            f1 = separation_at(x1);
            if (!f1) {
                return std::unexpected(
                    std::string(kContext) + ": " +
                    f1.error());
            }
        } else {
            low = x1;
            x1 = x2;
            f1 = f2;
            x2 = low + kGoldenRatio * (high - low);
            f2 = separation_at(x2);
            if (!f2) {
                return std::unexpected(
                    std::string(kContext) + ": " +
                    f2.error());
            }
        }
    }
    const double local_maximum = 0.5 * (low + high);
    const auto maximum_sample =
        solar_local_sample(provider, local_maximum,
                           location);
    if (!maximum_sample) {
        return std::unexpected(
            std::string(kContext) + ": " +
            maximum_sample.error());
    }
    SolarEclipseLocalCircumstances result;
    result.maximum_jd_tdb = local_maximum;
    result.separation_deg =
        maximum_sample->separation_deg;
    result.sun_radius_deg =
        maximum_sample->sun_radius_deg;
    result.moon_radius_deg =
        maximum_sample->moon_radius_deg;
    result.sun_altitude_deg =
        maximum_sample->sun_altitude_deg;
    result.sun_threshold_deg = kSolarRiseAltitudeDeg;
    if (result.separation_deg >=
        result.sun_radius_deg + result.moon_radius_deg) {
        result.kind = SolarEclipseKind::None;
    } else if (result.separation_deg <=
               std::abs(result.moon_radius_deg -
                        result.sun_radius_deg)) {
        result.kind =
            result.moon_radius_deg >
                    result.sun_radius_deg
                ? SolarEclipseKind::Total
                : SolarEclipseKind::Annular;
    } else {
        result.kind = SolarEclipseKind::Partial;
    }
    result.magnitude =
        (result.sun_radius_deg + result.moon_radius_deg -
         result.separation_deg) /
        (2.0 * result.sun_radius_deg);
    result.obscuration = solar_local_obscuration(
        result.sun_radius_deg, result.moon_radius_deg,
        result.separation_deg);
    result.visible_at_maximum =
        result.kind != SolarEclipseKind::None &&
        result.sun_altitude_deg >
            result.sun_threshold_deg;
    if (result.kind == SolarEclipseKind::None) {
        return result;
    }
    const auto outer = [&](double jd_tdb)
        -> std::expected<double, std::string> {
        const auto sample =
            solar_local_sample(provider, jd_tdb, location);
        if (!sample) {
            return std::unexpected(sample.error());
        }
        return sample->separation_deg -
               (sample->sun_radius_deg +
                sample->moon_radius_deg);
    };
    const auto inner = [&](double jd_tdb)
        -> std::expected<double, std::string> {
        const auto sample =
            solar_local_sample(provider, jd_tdb, location);
        if (!sample) {
            return std::unexpected(sample.error());
        }
        return sample->separation_deg -
               std::abs(sample->moon_radius_deg -
                        sample->sun_radius_deg);
    };
    const auto refine_root =
        [&](double low_jd, double high_jd,
            bool low_is_negative,
            const auto& value_at)
        -> std::expected<double, std::string> {
        for (int index = 0; index < 70; ++index) {
            const double middle =
                0.5 * (low_jd + high_jd);
            const auto value = value_at(middle);
            if (!value) {
                return std::unexpected(value.error());
            }
            if ((*value < 0.0) == low_is_negative) {
                low_jd = middle;
            } else {
                high_jd = middle;
            }
        }
        return 0.5 * (low_jd + high_jd);
    };
    const auto bracket_and_root =
        [&](double direction, const auto& value_at,
            double step_days, int max_steps,
            const char* label)
        -> std::expected<double, std::string> {
        double inside = local_maximum;
        const auto inside_value = value_at(inside);
        if (!inside_value) {
            return std::unexpected(
                std::string(kContext) + ": " +
                inside_value.error());
        }
        if (!(*inside_value < 0.0)) {
            return std::unexpected(
                std::string(kContext) +
                " did not start inside the eclipse for " +
                label);
        }
        for (int index = 0; index < max_steps; ++index) {
            const double candidate =
                inside + direction * step_days;
            const auto candidate_value =
                value_at(candidate);
            if (!candidate_value) {
                return std::unexpected(
                    std::string(kContext) + ": " +
                    candidate_value.error());
            }
            if (*candidate_value >= 0.0) {
                const double low_jd =
                    direction > 0.0 ? inside : candidate;
                const double high_jd =
                    direction > 0.0 ? candidate : inside;
                const auto root = refine_root(
                    low_jd, high_jd,
                    direction > 0.0, value_at);
                if (!root) {
                    return std::unexpected(
                        std::string(kContext) + ": " +
                        root.error());
                }
                return *root;
            }
            inside = candidate;
        }
        return std::unexpected(
            std::string(kContext) + " could not bracket " +
            label);
    };
    const auto first_contact = bracket_and_root(
        -1.0, outer, 0.005, 200, "first contact");
    if (!first_contact) {
        return std::unexpected(first_contact.error());
    }
    const auto fourth_contact = bracket_and_root(
        1.0, outer, 0.005, 200, "fourth contact");
    if (!fourth_contact) {
        return std::unexpected(fourth_contact.error());
    }
    result.first_contact_jd_tdb = *first_contact;
    result.fourth_contact_jd_tdb = *fourth_contact;
    if (result.kind == SolarEclipseKind::Total ||
        result.kind == SolarEclipseKind::Annular) {
        const auto inner_maximum =
            inner(local_maximum);
        if (!inner_maximum) {
            return std::unexpected(
                std::string(kContext) + ": " +
                inner_maximum.error());
        }
        if (*inner_maximum >= 0.0) {
            result.second_contact_jd_tdb =
                local_maximum;
            result.third_contact_jd_tdb =
                local_maximum;
        } else {
            const auto second_contact = bracket_and_root(
                -1.0, inner, 0.0002, 1000,
                "second contact");
            if (!second_contact) {
                return std::unexpected(
                    second_contact.error());
            }
            const auto third_contact = bracket_and_root(
                1.0, inner, 0.0002, 1000,
                "third contact");
            if (!third_contact) {
                return std::unexpected(
                    third_contact.error());
            }
            result.second_contact_jd_tdb =
                *second_contact;
            result.third_contact_jd_tdb =
                *third_contact;
        }
    }
    const auto sun_events = rise_set_events(
        provider, Body::Sun, *first_contact,
        *fourth_contact, location, RiseSetOptions{});
    if (!sun_events) {
        return std::unexpected(
            std::string(kContext) + ": " +
            sun_events.error());
    }
    bool crossing = false;
    for (const auto& event : sun_events->events) {
        if (event.kind == RiseSetEventKind::Rise ||
            event.kind == RiseSetEventKind::Set) {
            crossing = true;
            break;
        }
    }
    bool visible = crossing;
    if (!visible) {
        const auto start_sample =
            solar_local_sample(provider, *first_contact,
                               location);
        if (!start_sample) {
            return std::unexpected(
                std::string(kContext) + ": " +
                start_sample.error());
        }
        visible = start_sample->sun_altitude_deg >
                  kSolarRiseAltitudeDeg;
    }
    result.visible_during_eclipse = visible;
    return result;
}

}  // namespace qizheng::western


namespace qizheng::western {

std::string_view planetary_motion_event_kind_name(
    PlanetaryMotionEventKind kind) noexcept {
    switch (kind) {
        case PlanetaryMotionEventKind::Ingress:
            return "入座";
        case PlanetaryMotionEventKind::StationDirect:
            return "留顺";
        case PlanetaryMotionEventKind::StationRetrograde:
            return "留逆";
    }
    return std::string_view{};
}

std::expected<std::vector<PlanetaryMotionEvent>, std::string>
find_planetary_motion_events(const EphemerisProvider& provider, Body body,
                             double start_jd_tdb, double end_jd_tdb,
                             double sample_step_days) {
    constexpr std::string_view kFeature = "planetary motion events";
    const auto message = [&](const std::string& detail) {
        return std::string(kFeature) + ": " + detail;
    };
    bool valid_body = false;
    for (const Body candidate : kBodyOrder) {
        if (candidate == body) {
            valid_body = true;
            break;
        }
    }
    if (!valid_body) {
        return std::unexpected(
            message("body must be one of the ten planets"));
    }
    if (!std::isfinite(start_jd_tdb) || !std::isfinite(end_jd_tdb) ||
        !(start_jd_tdb < end_jd_tdb)) {
        return std::unexpected(
            message("start and end TDB must be finite with start < end"));
    }
    const double span = end_jd_tdb - start_jd_tdb;
    if (span > 800.0) {
        return std::unexpected(
            message("window span must not exceed 800 days"));
    }
    if (!std::isfinite(sample_step_days) || !(sample_step_days > 0.0) ||
        sample_step_days > 2.0) {
        return std::unexpected(
            message("sample_step_days must be in (0, 2] days"));
    }

    const auto norm360 = [](double v) {
        double r = std::fmod(v, 360.0);
        if (r < 0.0) r += 360.0;
        return r >= 360.0 ? 0.0 : r;
    };
    const auto lon_at = [&](double jd) -> std::expected<double, std::string> {
        const auto pos = provider.apparent_geocentric_ecliptic(body, jd);
        if (!pos) return std::unexpected(pos.error());
        if (!std::isfinite(pos->longitude_deg)) {
            return std::unexpected(std::string("non-finite longitude"));
        }
        return pos->longitude_deg;
    };
    const auto speed_at = [&](double jd) -> std::expected<double, std::string> {
        const auto l1 = lon_at(jd - 0.03);
        if (!l1) return std::unexpected(l1.error());
        const auto l2 = lon_at(jd + 0.03);
        if (!l2) return std::unexpected(l2.error());
        return std::remainder(*l2 - *l1, 360.0) / 0.06;
    };

    std::vector<double> times, lons, uvals, speeds;
    const std::size_t count = static_cast<std::size_t>(
        std::max(2.0, std::ceil(span / sample_step_days)));
    times.reserve(count + 1);
    lons.reserve(count + 1);
    uvals.reserve(count + 1);
    speeds.reserve(count + 1);
    double prev_u = 0.0;
    for (std::size_t i = 0; i <= count; ++i) {
        const double t = (i == count)
                             ? end_jd_tdb
                             : start_jd_tdb + span * (static_cast<double>(i) / static_cast<double>(count));
        const auto lon = lon_at(t);
        if (!lon) return std::unexpected(message(lon.error()));
        if (i == 0) {
            prev_u = *lon;
        } else {
            prev_u += std::remainder(*lon - lons.back(), 360.0);
        }
        const auto sp = speed_at(t);
        if (!sp) return std::unexpected(message(sp.error()));
        times.push_back(t);
        lons.push_back(*lon);
        uvals.push_back(prev_u);
        speeds.push_back(*sp);
    }

    std::vector<PlanetaryMotionEvent> events;
    const auto mod12 = [](long long m) {
        long long r = m % 12;
        return static_cast<std::uint8_t>(r < 0 ? r + 12 : r);
    };

    for (std::size_t k = 1; k < times.size(); ++k) {
        const double t0 = times[k - 1], t1 = times[k];
        const double u0 = uvals[k - 1], u1 = uvals[k];
        const double lon0 = lons[k - 1];
        const double lo = std::min(u0, u1), hi = std::max(u0, u1);
        const bool increasing = u1 >= u0;
        const long long m_start = static_cast<long long>(std::floor(lo / 30.0)) + 1;
        const long long m_end = static_cast<long long>(std::floor(hi / 30.0 + 1e-12));
        for (long long m = m_start; m <= m_end; ++m) {
            const double boundary = static_cast<double>(m) * 30.0;
            if (boundary <= lo || boundary > hi) continue;
            double a = t0, b = t1;
            for (int it = 0; it < 80; ++it) {
                if (b - a <= 1e-9) break;
                const double mid = 0.5 * (a + b);
                const auto lm = lon_at(mid);
                if (!lm) return std::unexpected(message(lm.error()));
                const double um = u0 + std::remainder(*lm - lon0, 360.0);
                if (increasing) {
                    if (um < boundary) a = mid; else b = mid;
                } else {
                    if (um > boundary) a = mid; else b = mid;
                }
            }
            const double reach = 0.5 * (a + b);
            const auto lr = lon_at(reach);
            if (!lr) return std::unexpected(message(lr.error()));
            const auto sr = speed_at(reach);
            if (!sr) return std::unexpected(message(sr.error()));
            PlanetaryMotionEvent ev;
            ev.body = body;
            ev.kind = PlanetaryMotionEventKind::Ingress;
            ev.jd_tdb = reach;
            ev.longitude_deg = norm360(*lr);
            ev.sign_index = increasing ? mod12(m) : mod12(m - 1);
            ev.direct_motion = increasing;
            ev.speed_deg_per_day = *sr;
            events.push_back(ev);
        }

        const double v0 = speeds[k - 1], v1 = speeds[k];
        PlanetaryMotionEventKind skind = PlanetaryMotionEventKind::Ingress;
        bool is_station = false;
        if (v0 >= 0.0 && v1 < 0.0) {
            skind = PlanetaryMotionEventKind::StationRetrograde;
            is_station = true;
        } else if (v0 < 0.0 && v1 >= 0.0) {
            skind = PlanetaryMotionEventKind::StationDirect;
            is_station = true;
        }
        if (is_station) {
            double a = t0, b = t1;
            for (int it = 0; it < 80; ++it) {
                if (b - a <= 1e-9) break;
                const double mid = 0.5 * (a + b);
                const auto sm = speed_at(mid);
                if (!sm) return std::unexpected(message(sm.error()));
                if (skind == PlanetaryMotionEventKind::StationRetrograde) {
                    if (*sm > 0.0) a = mid; else b = mid;
                } else {
                    if (*sm < 0.0) a = mid; else b = mid;
                }
            }
            const double reach = 0.5 * (a + b);
            const auto lr = lon_at(reach);
            if (!lr) return std::unexpected(message(lr.error()));
            const auto sr = speed_at(reach);
            if (!sr) return std::unexpected(message(sr.error()));
            PlanetaryMotionEvent ev;
            ev.body = body;
            ev.kind = skind;
            ev.jd_tdb = reach;
            ev.longitude_deg = norm360(*lr);
            ev.sign_index = mod12(static_cast<long long>(std::floor(ev.longitude_deg / 30.0)));
            ev.direct_motion = (skind == PlanetaryMotionEventKind::StationDirect);
            ev.speed_deg_per_day = *sr;
            events.push_back(ev);
        }
    }

    std::sort(events.begin(), events.end(),
              [](const PlanetaryMotionEvent& a, const PlanetaryMotionEvent& b) {
                  return a.jd_tdb < b.jd_tdb;
              });
    return events;
}

}  // namespace qizheng::western

namespace qizheng::western {

std::expected<HorizonHourBranchResult, std::string> horizon_hour_branch(
    const EphemerisProvider& provider, SelfPalaceModel model,
    double birth_jd_tdb, const GeoLocation& location) {
    constexpr std::string_view kFeature = "horizon hour branch";
    const auto message = [&](const std::string& detail) {
        return std::string(kFeature) + ": " + detail;
    };
    if (model != SelfPalaceModel::Sunset &&
        model != SelfPalaceModel::Moonrise) {
        return std::unexpected(message("model must be Sunset or Moonrise"));
    }
    if (!std::isfinite(birth_jd_tdb)) {
        return std::unexpected(message("birth TDB must be finite"));
    }
    const Body body = (model == SelfPalaceModel::Sunset) ? Body::Sun : Body::Moon;
    const auto set_result = rise_set_events(
        provider, body, birth_jd_tdb - 16.0, birth_jd_tdb, location);
    if (!set_result) {
        return std::unexpected(message(set_result.error()));
    }
    const RiseSetEventKind wanted = (model == SelfPalaceModel::Sunset)
                                        ? RiseSetEventKind::Set
                                        : RiseSetEventKind::Rise;
    double best_jd = -1.0e300;
    bool found = false;
    for (const auto& ev : set_result->events) {
        if (ev.kind == wanted && ev.jd_tdb <= birth_jd_tdb + 1e-9 &&
            ev.jd_tdb > best_jd) {
            best_jd = ev.jd_tdb;
            found = true;
        }
    }
    if (!found) {
        return std::unexpected(message(
            "no matching rise/set event within 16 days before birth"));
    }
    const auto sun_eq = apparent_equatorial(provider, Body::Sun, best_jd);
    if (!sun_eq) {
        return std::unexpected(message(sun_eq.error()));
    }
    const double h_deg = std::remainder(
        local_sidereal_minus_ra_deg(*sun_eq, location), 360.0);
    const int branch_idx = ((static_cast<int>(std::floor(
                                (h_deg + 15.0) / 30.0)) + 6) % 12 + 12) % 12;
    HorizonHourBranchResult result;
    result.event_jd_tdb = best_jd;
    result.hour_branch = static_cast<EarthlyBranch>(branch_idx);
    result.solar_hour_angle_deg = h_deg;
    return result;
}

std::expected<SelfPoint, std::string> self_point_at_horizon(
    const EphemerisProvider& provider,
    const MansionPosition& moon_mansion, EarthlyBranch moon_palace,
    EarthlyBranch hour_branch, SelfPalaceModel model, double birth_jd_tdb,
    const GeoLocation& location) {
    const auto hb = horizon_hour_branch(
        provider, model, birth_jd_tdb, location);
    if (!hb) {
        return std::unexpected(hb.error());
    }
    const auto sp = self_point(
        moon_mansion, moon_palace, hour_branch, model, hb->hour_branch);
    if (!sp) {
        return std::unexpected(std::string("self_point_at_horizon: ") + sp.error());
    }
    return *sp;
}

}  // namespace qizheng::western
