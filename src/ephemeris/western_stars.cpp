#include "qizheng/western_stars.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "ephemeris/reduction.hpp"
#include "qizheng/sidereal.hpp"
#include "qizheng/time.hpp"
#include "rise_set_core.hpp"
#include "western_aspect_core.hpp"

namespace qizheng::western {
namespace {

constexpr double kPi = std::numbers::pi;
constexpr double kJ2000 = 2451545.0;
constexpr double kDaysPerYear = 365.25;
constexpr double kArcsecToRad = kPi / (180.0 * 3600.0);

constexpr std::array<FixedStarDefinition, kFixedStarCount>
    kFixedStarTable = {{
#include "fixed_stars.inc"
    }};

static_assert(kFixedStarTable.size() == kFixedStarCount);

[[nodiscard]] double
normalize_degrees(double degrees) noexcept {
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

[[nodiscard]] Vec3 normalize(const Vec3& value) noexcept {
    const double length = std::sqrt(
        value.x * value.x + value.y * value.y +
        value.z * value.z);
    if (!(length > 0.0)) {
        return Vec3{};
    }
    return Vec3{value.x / length, value.y / length,
                value.z / length};
}

[[nodiscard]] std::expected<
    std::array<double, kChartPointCount>, std::string>
chart_point_longitudes(const Chart& chart) {
    std::array<double, kChartPointCount> result{};
    for (std::size_t index = 0;
         index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* found = nullptr;
        for (const auto& position : chart.bodies) {
            if (position.body == body) {
                found = &position;
                break;
            }
        }
        if (found == nullptr) {
            return std::unexpected(
                "fixed star anchors require all ten "
                "body positions");
        }
        if (!std::isfinite(
                found->ecliptic.longitude_deg)) {
            return std::unexpected(
                "fixed star anchors require finite "
                "body longitudes");
        }
        result[index] =
            found->ecliptic.longitude_deg;
    }
    if (!std::isfinite(chart.angles.ascendant_deg) ||
        !std::isfinite(
            chart.angles.midheaven_deg)) {
        return std::unexpected(
            "fixed star anchors require finite "
            "ascendant and midheaven");
    }
    result[kBodyCount] =
        chart.angles.ascendant_deg;
    result[kBodyCount + 1] =
        chart.angles.midheaven_deg;
    return result;
}

[[nodiscard]] std::expected<std::array<double, kChartPointCount>,
                            std::string>
chart_point_latitudes(const Chart& chart) {
    std::array<double, kChartPointCount> result{};
    for (std::size_t index = 0;
         index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* found = nullptr;
        for (const auto& position : chart.bodies) {
            if (position.body == body) {
                found = &position;
                break;
            }
        }
        if (found == nullptr) {
            return std::unexpected(
                "fixed star latitude anchors require all ten "
                "body positions");
        }
        if (!std::isfinite(
                found->ecliptic.longitude_deg)) {
            return std::unexpected(
                "fixed star latitude anchors require finite "
                "body longitudes");
        }
        const double latitude =
            found->ecliptic.latitude_deg;
        if (!std::isfinite(latitude) ||
            latitude < -90.0 || latitude > 90.0) {
            return std::unexpected(
                "fixed star latitude anchors require finite "
                "ecliptic latitudes in [-90, 90]");
        }
        result[index] = latitude;
    }
    if (!std::isfinite(chart.angles.ascendant_deg) ||
        !std::isfinite(
            chart.angles.midheaven_deg)) {
        return std::unexpected(
            "fixed star latitude anchors require finite "
            "ascendant and midheaven");
    }
    result[kBodyCount] = 0.0;
    result[kBodyCount + 1] = 0.0;
    return result;
}

}  // namespace

std::span<const FixedStarDefinition>
fixed_star_catalog() noexcept {
    return kFixedStarTable;
}

std::string_view
fixed_star_name(FixedStar star) noexcept {
    const std::size_t index =
        static_cast<std::size_t>(star);
    return index < kFixedStarTable.size()
               ? kFixedStarTable[index].name
               : std::string_view{};
}

std::string_view
latitude_aspect_kind_name(LatitudeAspectKind kind) noexcept {
    static constexpr std::array<std::string_view, 2>
        kNames = {"平行", "反平行"};
    const std::size_t index =
        static_cast<std::size_t>(kind);
    return index < kNames.size() ? kNames[index]
                                 : std::string_view{};
}

std::string_view
fixed_star_designation(FixedStar star) noexcept {
    const std::size_t index =
        static_cast<std::size_t>(star);
    return index < kFixedStarTable.size()
               ? kFixedStarTable[index].designation
               : std::string_view{};
}

std::expected<FixedStarPosition, std::string>
fixed_star_position(const EphemerisProvider& provider,
                    FixedStar star, double jd_tdb) {
    const std::size_t index =
        static_cast<std::size_t>(star);
    if (index >= kFixedStarTable.size()) {
        return std::unexpected(
            "fixed star position: invalid star");
    }
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected(
            "fixed star position: jd_tdb must be "
            "finite");
    }
    const FixedStarDefinition& entry =
        kFixedStarTable[index];
    const double ra =
        entry.ra_j2000_deg * kPi / 180.0;
    const double dec =
        entry.dec_j2000_deg * kPi / 180.0;
    const double cos_ra = std::cos(ra);
    const double sin_ra = std::sin(ra);
    const double cos_dec = std::cos(dec);
    const double sin_dec = std::sin(dec);
    const Vec3 position0{
        cos_dec * cos_ra, cos_dec * sin_ra,
        sin_dec};
    const Vec3 east{-sin_ra, cos_ra, 0.0};
    const Vec3 north{
        -cos_ra * sin_dec, -sin_ra * sin_dec,
        cos_dec};
    const double years =
        (jd_tdb - kJ2000) / kDaysPerYear;
    const double pm_ra =
        entry.pm_ra_arcsec_per_year *
        kArcsecToRad;
    const double pm_dec =
        entry.pm_dec_arcsec_per_year *
        kArcsecToRad;
    const Vec3 icrs = normalize(Vec3{
        position0.x + east.x * pm_ra * years +
            north.x * pm_dec * years,
        position0.y + east.y * pm_ra * years +
            north.y * pm_dec * years,
        position0.z + east.z * pm_ra * years +
            north.z * pm_dec * years,
    });
    const auto place =
        detail::apparent_star_of_date(
            provider, icrs, jd_tdb);
    if (!place) {
        return std::unexpected(
            "fixed star position: " +
            place.error());
    }
    const Vec3& eq = place->equatorial;
    const Vec3& ecl = place->ecliptic;
    FixedStarPosition result;
    result.star = star;
    result.right_ascension_deg =
        normalize_degrees(
            std::atan2(eq.y, eq.x) * 180.0 / kPi);
    result.declination_deg =
        std::asin(std::clamp(eq.z, -1.0, 1.0)) *
        180.0 / kPi;
    result.ecliptic_longitude_deg =
        normalize_degrees(
            std::atan2(ecl.y, ecl.x) * 180.0 /
            kPi);
    result.ecliptic_latitude_deg =
        std::asin(std::clamp(ecl.z, -1.0, 1.0)) *
        180.0 / kPi;
    return result;
}

std::expected<FixedStarContactSet, std::string>
fixed_star_contacts(
    const EphemerisProvider& provider,
    const Chart& chart,
    const FixedStarContactOptions& options) {
    if (!std::isfinite(options.orb_deg) ||
        options.orb_deg < 0.0) {
        return std::unexpected(
            "fixed star contacts: orb must be finite "
            "and non-negative");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            "fixed star contacts: natal jd_tdb must be "
            "finite");
    }
    const auto longitudes =
        chart_point_longitudes(chart);
    if (!longitudes) {
        return std::unexpected(
            "fixed star contacts: " +
            longitudes.error());
    }
    FixedStarContactSet result;
    result.allowed_orb_deg = options.orb_deg;
    for (std::size_t star_index = 0;
         star_index < kFixedStarCount;
         ++star_index) {
        const FixedStar star =
            static_cast<FixedStar>(star_index);
        const auto position =
            fixed_star_position(
                provider, star,
                chart.request.jd_tdb);
        if (!position) {
            return std::unexpected(
                "fixed star contacts: " +
                position.error());
        }
        for (std::size_t point_index = 0;
             point_index < kChartPointCount;
             ++point_index) {
            const double orb = std::abs(
                std::remainder(
                    position
                            ->ecliptic_longitude_deg -
                        (*longitudes)[point_index],
                    360.0));
            if (orb <= options.orb_deg) {
                result.contacts.push_back(
                    FixedStarContact{
                        star,
                        static_cast<ChartPoint>(
                            point_index),
                        orb});
            }
        }
    }
    return result;
}

std::expected<EphemerisAccidentalDignitySet, std::string>
accidental_dignities_with_ephemeris(
    const EphemerisProvider& provider, const Chart& chart,
    NodeModel node_model,
    const EphemerisAccidentalDignityOptions& options) {
    const auto valid_orb = [](double value) {
        return std::isfinite(value) &&
               value >= 0.0 && value < 180.0;
    };
    if (!valid_orb(options.node_orb_deg) ||
        !valid_orb(options.regulus_orb_deg) ||
        !valid_orb(options.spica_orb_deg) ||
        !valid_orb(options.algol_orb_deg)) {
        return std::unexpected(
            "accidental dignities with ephemeris: orbs must "
            "be finite, non-negative and less than 180 "
            "degrees");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            "accidental dignities with ephemeris: natal "
            "jd_tdb must be finite");
    }
    if (node_model != NodeModel::TrueNode &&
        node_model != NodeModel::MeanNode) {
        return std::unexpected(
            "accidental dignities with ephemeris: node "
            "model is invalid");
    }
    auto base = accidental_dignities(
        chart, options.accidental);
    if (!base) {
        return std::unexpected(
            "accidental dignities with ephemeris: " +
            base.error());
    }
    const auto lunar =
        provider.lunar_points(chart.request.jd_tdb);
    if (!lunar) {
        return std::unexpected(
            "accidental dignities with ephemeris lunar "
            "points: " + lunar.error());
    }
    const double node =
        node_model == NodeModel::TrueNode
            ? lunar->true_node_deg
            : lunar->mean_node_deg;
    if (!std::isfinite(node)) {
        return std::unexpected(
            "accidental dignities with ephemeris: lunar "
            "node longitude must be finite");
    }
    const auto star_position =
        [&](FixedStar star, const char* label)
        -> std::expected<double, std::string> {
        const auto position = fixed_star_position(
            provider, star, chart.request.jd_tdb);
        if (!position) {
            return std::unexpected(
                std::string("accidental dignities with "
                            "ephemeris ") +
                label + ": " + position.error());
        }
        if (!std::isfinite(
                position->ecliptic_longitude_deg)) {
            return std::unexpected(
                std::string("accidental dignities with "
                            "ephemeris ") +
                label + ": longitude must be finite");
        }
        return normalize_degrees(
            position->ecliptic_longitude_deg);
    };
    const auto regulus =
        star_position(FixedStar::Regulus, "Regulus");
    if (!regulus) {
        return std::unexpected(regulus.error());
    }
    const auto spica =
        star_position(FixedStar::Spica, "Spica");
    if (!spica) {
        return std::unexpected(spica.error());
    }
    const auto algol =
        star_position(FixedStar::Algol, "Algol");
    if (!algol) {
        return std::unexpected(algol.error());
    }
    EphemerisAccidentalDignitySet result;
    result.options = options;
    result.node_model = node_model;
    result.north_node_longitude_deg =
        normalize_degrees(node);
    result.south_node_longitude_deg =
        normalize_degrees(node + 180.0);
    result.regulus_longitude_deg = *regulus;
    result.spica_longitude_deg = *spica;
    result.algol_longitude_deg = *algol;
    result.bodies = base->bodies;
    constexpr std::array<Body, 7> kRulerBodies = {
        Body::Sun,     Body::Moon,   Body::Mercury,
        Body::Venus,   Body::Mars,   Body::Jupiter,
        Body::Saturn};
    const auto separation = [](double left,
                               double right) {
        return std::abs(
            std::remainder(left - right, 360.0));
    };
    const auto add =
        [](AccidentalDignity& body,
           AccidentalDignityKind kind,
           int weight) {
            body.components.push_back(
                AccidentalDignityComponent{
                    kind, weight, std::nullopt});
            body.total_score += weight;
        };
    for (std::size_t index = 0;
         index < result.bodies.size(); ++index) {
        const BodyPosition* position = nullptr;
        for (const auto& candidate : chart.bodies) {
            if (candidate.body ==
                kRulerBodies[index]) {
                position = &candidate;
                break;
            }
        }
        if (position == nullptr ||
            !std::isfinite(
                position->ecliptic
                    .longitude_deg)) {
            return std::unexpected(
                "accidental dignities with ephemeris: "
                "missing or non-finite classical planet "
                "longitude");
        }
        const double longitude =
            normalize_degrees(
                position->ecliptic.longitude_deg);
        auto& body = result.bodies[index];
        if (separation(longitude, node) <
            options.node_orb_deg) {
            add(body,
                AccidentalDignityKind::
                    NorthNodeConjunction,
                4);
        }
        if (separation(
                longitude,
                result.south_node_longitude_deg) <
            options.node_orb_deg) {
            add(body,
                AccidentalDignityKind::
                    SouthNodeConjunction,
                -4);
        }
        if (separation(longitude, *regulus) <=
            options.regulus_orb_deg) {
            add(body,
                AccidentalDignityKind::
                    RegulusConjunction,
                6);
        }
        if (separation(longitude, *spica) <=
            options.spica_orb_deg) {
            add(body,
                AccidentalDignityKind::
                    SpicaConjunction,
                5);
        }
        if (separation(longitude, *algol) <=
            options.algol_orb_deg) {
            add(body,
                AccidentalDignityKind::
                    AlgolConjunction,
                -5);
        }
    }
    return result;
}

std::expected<EphemerisDignityTotalSet, std::string>
dignity_totals_with_ephemeris(
    const EphemerisProvider& provider, const Chart& chart,
    NodeModel node_model,
    const EphemerisDignityTotalOptions& options) {
    const auto totals =
        dignity_totals(chart, options.total);
    if (!totals) {
        return std::unexpected(
            "dignity totals with ephemeris: " +
            totals.error());
    }
    EphemerisAccidentalDignityOptions accidental_options;
    accidental_options.accidental =
        options.total.accidental;
    accidental_options.node_orb_deg =
        options.node_orb_deg;
    accidental_options.regulus_orb_deg =
        options.regulus_orb_deg;
    accidental_options.spica_orb_deg =
        options.spica_orb_deg;
    accidental_options.algol_orb_deg =
        options.algol_orb_deg;
    const auto accidental =
        accidental_dignities_with_ephemeris(
            provider, chart, node_model,
            accidental_options);
    if (!accidental) {
        return std::unexpected(
            "dignity totals with ephemeris: " +
            accidental.error());
    }
    EphemerisDignityTotalSet result;
    result.options = options;
    result.node_model = node_model;
    result.accidental = *accidental;
    for (std::size_t index = 0;
         index < result.bodies.size(); ++index) {
        const int essential =
            totals->bodies[index].essential_score;
        const int mutual =
            totals->bodies[index]
                .mutual_reception_score;
        const int accidental_score =
            accidental->bodies[index].total_score;
        result.bodies[index] = DignityTotal{
            static_cast<ClassicalRuler>(index),
            essential,
            mutual,
            accidental_score,
            essential + mutual + accidental_score,
        };
    }
    return result;
}

std::expected<FixedStarAspectSet, std::string>
fixed_star_aspects(const EphemerisProvider& provider,
                   const Chart& chart,
                   const FixedStarAspectOptions& options) {
    if (const auto valid =
            aspect_core::validate_aspect_orbs(
                options.aspect_orbs);
        !valid) {
        return std::unexpected(
            "fixed star aspects: " + valid.error());
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            "fixed star aspects: natal jd_tdb must be "
            "finite");
    }
    const auto longitudes =
        chart_point_longitudes(chart);
    if (!longitudes) {
        return std::unexpected(
            "fixed star aspects: " +
            longitudes.error());
    }
    FixedStarAspectSet result;
    result.aspect_orbs = options.aspect_orbs;
    for (std::size_t star_index = 0;
         star_index < kFixedStarCount; ++star_index) {
        const FixedStar star =
            static_cast<FixedStar>(star_index);
        const auto position =
            fixed_star_position(
                provider, star,
                chart.request.jd_tdb);
        if (!position) {
            return std::unexpected(
                "fixed star aspects: " +
                position.error());
        }
        for (std::size_t point_index = 0;
             point_index < kChartPointCount;
             ++point_index) {
            const auto match =
                aspect_core::match_aspect(
                    position->ecliptic_longitude_deg,
                    (*longitudes)[point_index],
                    options.aspect_orbs);
            if (!match) {
                continue;
            }
            result.aspects.push_back(FixedStarAspect{
                star,
                static_cast<ChartPoint>(point_index),
                match->kind,
                match->exact_angle_deg,
                match->separation_deg,
                match->orb_deg});
        }
    }
    return result;
}

std::expected<FixedStarDeclinationAspectSet, std::string>
fixed_star_declination_aspects(
    const EphemerisProvider& provider, const Chart& chart,
    const FixedStarDeclinationAspectOptions& options) {
    if (!std::isfinite(options.orb_deg) ||
        options.orb_deg < 0.0) {
        return std::unexpected(
            "fixed star declination aspects: orb must be "
            "finite and non-negative");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            "fixed star declination aspects: natal jd_tdb "
            "must be finite");
    }
    const auto positions = declination_positions(chart);
    if (!positions) {
        return std::unexpected(
            "fixed star declination aspects: " +
            positions.error());
    }
    FixedStarDeclinationAspectSet result;
    result.allowed_orb_deg = options.orb_deg;
    for (std::size_t star_index = 0;
         star_index < kFixedStarCount; ++star_index) {
        const FixedStar star =
            static_cast<FixedStar>(star_index);
        const auto position =
            fixed_star_position(
                provider, star,
                chart.request.jd_tdb);
        if (!position) {
            return std::unexpected(
                "fixed star declination aspects: " +
                position.error());
        }
        for (std::size_t point_index = 0;
             point_index < kChartPointCount;
             ++point_index) {
            const DeclinationPosition& point_position =
                positions->positions[point_index];
            const double star_declination =
                position->declination_deg;
            const double point_declination =
                point_position.declination_deg;
            const bool same_hemisphere =
                star_declination * point_declination >= 0.0;
            const DeclinationAspectKind kind =
                same_hemisphere
                    ? DeclinationAspectKind::Parallel
                    : DeclinationAspectKind::
                          Contraparallel;
            const double deviation =
                same_hemisphere
                    ? std::abs(
                          star_declination -
                          point_declination)
                    : std::abs(
                          star_declination +
                          point_declination);
            if (deviation <= options.orb_deg) {
                result.aspects.push_back(
                    FixedStarDeclinationAspect{
                        star,
                        point_position.point,
                        kind,
                        star_declination,
                        point_declination,
                        deviation,
                    });
            }
        }
    }
    return result;
}

std::expected<FixedStarLatitudeAspectSet, std::string>
fixed_star_latitude_aspects(
    const EphemerisProvider& provider, const Chart& chart,
    const FixedStarLatitudeAspectOptions& options) {
    if (!std::isfinite(options.orb_deg) ||
        options.orb_deg < 0.0) {
        return std::unexpected(
            "fixed star latitude aspects: orb must be "
            "finite and non-negative");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            "fixed star latitude aspects: natal jd_tdb "
            "must be finite");
    }
    const auto latitudes = chart_point_latitudes(chart);
    if (!latitudes) {
        return std::unexpected(
            "fixed star latitude aspects: " +
            latitudes.error());
    }
    FixedStarLatitudeAspectSet result;
    result.allowed_orb_deg = options.orb_deg;
    for (std::size_t star_index = 0;
         star_index < kFixedStarCount; ++star_index) {
        const FixedStar star =
            static_cast<FixedStar>(star_index);
        const auto position =
            fixed_star_position(
                provider, star,
                chart.request.jd_tdb);
        if (!position) {
            return std::unexpected(
                "fixed star latitude aspects: " +
                position.error());
        }
        for (std::size_t point_index = 0;
             point_index < kChartPointCount;
             ++point_index) {
            const double star_latitude =
                position->ecliptic_latitude_deg;
            const double point_latitude =
                (*latitudes)[point_index];
            const bool same_hemisphere =
                star_latitude * point_latitude >= 0.0;
            const LatitudeAspectKind kind =
                same_hemisphere
                    ? LatitudeAspectKind::Parallel
                    : LatitudeAspectKind::
                          Contraparallel;
            const double deviation =
                same_hemisphere
                    ? std::abs(
                          star_latitude -
                          point_latitude)
                    : std::abs(
                          star_latitude +
                          point_latitude);
            if (deviation <= options.orb_deg) {
                result.aspects.push_back(
                    FixedStarLatitudeAspect{
                        star,
                        static_cast<ChartPoint>(point_index),
                        kind,
                        star_latitude,
                        point_latitude,
                        deviation,
                    });
            }
        }
    }
    return result;
}

std::expected<FixedStarPairAspectSet, std::string>
fixed_star_pair_aspects(
    const EphemerisProvider& provider, double jd_tdb,
    const FixedStarPairAspectOptions& options) {
    if (const auto valid =
            aspect_core::validate_aspect_orbs(
                options.aspect_orbs);
        !valid) {
        return std::unexpected(
            "fixed star pair aspects: " + valid.error());
    }
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected(
            "fixed star pair aspects: jd_tdb must be "
            "finite");
    }
    std::array<double, kFixedStarCount> longitudes{};
    for (std::size_t index = 0;
         index < kFixedStarCount; ++index) {
        const auto position =
            fixed_star_position(
                provider,
                static_cast<FixedStar>(index),
                jd_tdb);
        if (!position) {
            return std::unexpected(
                "fixed star pair aspects: " +
                position.error());
        }
        longitudes[index] =
            position->ecliptic_longitude_deg;
    }
    FixedStarPairAspectSet result;
    result.aspect_orbs = options.aspect_orbs;
    for (std::size_t first = 0;
         first < kFixedStarCount; ++first) {
        for (std::size_t second = first + 1;
             second < kFixedStarCount; ++second) {
            const auto match =
                aspect_core::match_aspect(
                    longitudes[first],
                    longitudes[second],
                    options.aspect_orbs);
            if (!match) {
                continue;
            }
            result.aspects.push_back(
                FixedStarPairAspect{
                    static_cast<FixedStar>(first),
                    static_cast<FixedStar>(second),
                    match->kind,
                    match->exact_angle_deg,
                    match->separation_deg,
                    match->orb_deg});
        }
    }
    return result;
}

std::expected<FixedStarPairDeclinationAspectSet, std::string>
fixed_star_pair_declination_aspects(
    const EphemerisProvider& provider, double jd_tdb,
    const FixedStarPairDeclinationAspectOptions& options) {
    if (!std::isfinite(options.orb_deg) ||
        options.orb_deg < 0.0) {
        return std::unexpected(
            "fixed star pair declination aspects: orb "
            "must be finite and non-negative");
    }
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected(
            "fixed star pair declination aspects: jd_tdb "
            "must be finite");
    }
    std::array<double, kFixedStarCount> declinations{};
    for (std::size_t index = 0;
         index < kFixedStarCount; ++index) {
        const auto position =
            fixed_star_position(
                provider,
                static_cast<FixedStar>(index),
                jd_tdb);
        if (!position) {
            return std::unexpected(
                "fixed star pair declination aspects: " +
                position.error());
        }
        declinations[index] =
            position->declination_deg;
    }
    FixedStarPairDeclinationAspectSet result;
    result.allowed_orb_deg = options.orb_deg;
    for (std::size_t first = 0;
         first < kFixedStarCount; ++first) {
        for (std::size_t second = first + 1;
             second < kFixedStarCount; ++second) {
            const double first_declination =
                declinations[first];
            const double second_declination =
                declinations[second];
            const bool same_hemisphere =
                first_declination *
                    second_declination >=
                0.0;
            const DeclinationAspectKind kind =
                same_hemisphere
                    ? DeclinationAspectKind::Parallel
                    : DeclinationAspectKind::
                          Contraparallel;
            const double deviation =
                same_hemisphere
                    ? std::abs(
                          first_declination -
                          second_declination)
                    : std::abs(
                          first_declination +
                          second_declination);
            if (deviation <= options.orb_deg) {
                result.aspects.push_back(
                    FixedStarPairDeclinationAspect{
                        static_cast<FixedStar>(first),
                        static_cast<FixedStar>(second),
                        kind,
                        first_declination,
                        second_declination,
                        deviation,
                    });
            }
        }
    }
    return result;
}

std::expected<FixedStarPairLatitudeAspectSet, std::string>
fixed_star_pair_latitude_aspects(
    const EphemerisProvider& provider, double jd_tdb,
    const FixedStarPairLatitudeAspectOptions& options) {
    if (!std::isfinite(options.orb_deg) ||
        options.orb_deg < 0.0) {
        return std::unexpected(
            "fixed star pair latitude aspects: orb must "
            "be finite and non-negative");
    }
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected(
            "fixed star pair latitude aspects: jd_tdb "
            "must be finite");
    }
    std::array<double, kFixedStarCount> latitudes{};
    for (std::size_t index = 0;
         index < kFixedStarCount; ++index) {
        const auto position =
            fixed_star_position(
                provider,
                static_cast<FixedStar>(index),
                jd_tdb);
        if (!position) {
            return std::unexpected(
                "fixed star pair latitude aspects: " +
                position.error());
        }
        latitudes[index] =
            position->ecliptic_latitude_deg;
    }
    FixedStarPairLatitudeAspectSet result;
    result.allowed_orb_deg = options.orb_deg;
    for (std::size_t first = 0;
         first < kFixedStarCount; ++first) {
        for (std::size_t second = first + 1;
             second < kFixedStarCount; ++second) {
            const double first_latitude =
                latitudes[first];
            const double second_latitude =
                latitudes[second];
            const bool same_hemisphere =
                first_latitude *
                    second_latitude >=
                0.0;
            const LatitudeAspectKind kind =
                same_hemisphere
                    ? LatitudeAspectKind::Parallel
                    : LatitudeAspectKind::
                          Contraparallel;
            const double deviation =
                same_hemisphere
                    ? std::abs(
                          first_latitude -
                          second_latitude)
                    : std::abs(
                          first_latitude +
                          second_latitude);
            if (deviation <= options.orb_deg) {
                result.aspects.push_back(
                    FixedStarPairLatitudeAspect{
                        static_cast<FixedStar>(first),
                        static_cast<FixedStar>(second),
                        kind,
                        first_latitude,
                        second_latitude,
                        deviation,
                    });
            }
        }
    }
    return result;
}

std::expected<FixedStarRiseSetResult, std::string>
fixed_star_rise_set_events(
    const EphemerisProvider& provider, FixedStar star,
    double start_jd_tdb, double end_jd_tdb,
    const GeoLocation& location,
    const RiseSetOptions& options) {
    const std::size_t index =
        static_cast<std::size_t>(star);
    if (index >= kFixedStarTable.size()) {
        return std::unexpected(
            "fixed star rise/set: invalid star");
    }
    if (!std::isfinite(start_jd_tdb) ||
        !std::isfinite(end_jd_tdb)) {
        return std::unexpected(
            "fixed star rise/set search requires finite "
            "start and end");
    }
    if (!(start_jd_tdb < end_jd_tdb)) {
        return std::unexpected(
            "fixed star rise/set search end must be after "
            "start");
    }
    constexpr double kMaxWindowDays = 32.0;
    if (end_jd_tdb - start_jd_tdb > kMaxWindowDays) {
        return std::unexpected(
            "fixed star rise/set search window must be at "
            "most 32 days");
    }
    if (!std::isfinite(location.longitude_deg) ||
        !valid_latitude(location.latitude_deg)) {
        return std::unexpected(
            "fixed star rise/set search requires a valid "
            "geographic location");
    }
    if (options.rise_altitude_deg) {
        const double altitude = *options.rise_altitude_deg;
        if (!std::isfinite(altitude) || altitude <= -90.0 ||
            altitude >= 90.0) {
            return std::unexpected(
                "fixed star rise/set altitude must be finite "
                "and between -90 and 90 degrees");
        }
    }
    constexpr double kStandardRefractionDeg = 0.5667;
    const double threshold_deg =
        options.rise_altitude_deg.value_or(
            -kStandardRefractionDeg);
    const auto sample_at =
        [&](double jd_tdb)
        -> std::expected<rise_set_core::RiseSetSample,
                         std::string> {
        const auto position =
            fixed_star_position(provider, star, jd_tdb);
        if (!position) {
            return std::unexpected(
                "fixed star rise/set position: " +
                position.error());
        }
        const auto tt = tt_jd_from_tdb(jd_tdb);
        if (!tt) {
            return std::unexpected(
                "fixed star rise/set time: " + tt.error());
        }
        const auto ut1 = ut1_jd_from_tdb(jd_tdb);
        if (!ut1) {
            return std::unexpected(
                "fixed star rise/set time: " + ut1.error());
        }
        const auto orientation =
            earth_orientation(*ut1, *tt);
        if (!orientation) {
            return std::unexpected(
                "fixed star rise/set orientation: " +
                orientation.error());
        }
        const double local_sidereal =
            local_apparent_sidereal_time_deg(
                orientation->gast_deg, location);
        const double hour_angle = std::remainder(
            local_sidereal -
                position->right_ascension_deg,
            360.0);
        const double hour_angle_rad =
            hour_angle * kPi / 180.0;
        const double latitude_rad =
            location.latitude_deg * kPi / 180.0;
        const double declination_rad =
            position->declination_deg * kPi / 180.0;
        const double altitude = std::asin(std::clamp(
            std::sin(latitude_rad) *
                    std::sin(declination_rad) +
                std::cos(latitude_rad) *
                    std::cos(declination_rad) *
                    std::cos(hour_angle_rad),
            -1.0, 1.0)) *
            180.0 / kPi;
        return rise_set_core::RiseSetSample{
            altitude,
            threshold_deg,
            hour_angle,
            std::remainder(hour_angle - 180.0, 360.0)};
    };
    const auto search =
        rise_set_core::search_rise_set_events(
            start_jd_tdb, end_jd_tdb, sample_at);
    if (!search) {
        return std::unexpected(search.error());
    }
    FixedStarRiseSetResult result;
    result.star = star;
    result.start_jd_tdb = start_jd_tdb;
    result.end_jd_tdb = end_jd_tdb;
    result.window_state = search->window_state;
    result.events = std::move(search->events);
    return result;
}

}  // namespace qizheng::western
