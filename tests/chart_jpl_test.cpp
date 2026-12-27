#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <expected>
#include <filesystem>
#include <limits>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "qizheng/ayanamsa.hpp"
#include "qizheng/chart.hpp"
#include "qizheng/davison.hpp"
#include "qizheng/ephemeris/jpl.hpp"
#include "qizheng/planetary_hours.hpp"
#include "qizheng/time.hpp"
#include "qizheng/western.hpp"
#include "qizheng/western_progressions.hpp"
#include "qizheng/western_stars.hpp"
#include "qizheng/ziqi.hpp"

namespace {

constexpr double kJd = 2461000.5;

bool near(double actual, double expected, double tolerance) {
    return std::abs(actual - expected) <= tolerance;
}

bool same_western_chart(const qizheng::western::Chart& left,
                        const qizheng::western::Chart& right) {
    if (!near(left.angles.ascendant_deg,
              right.angles.ascendant_deg, 1e-12) ||
        !near(left.angles.midheaven_deg,
              right.angles.midheaven_deg, 1e-12) ||
        !near(left.orientation.gast_deg,
              right.orientation.gast_deg, 1e-12) ||
        !near(left.orientation.true_obliquity_deg,
              right.orientation.true_obliquity_deg, 1e-12)) {
        return false;
    }
    for (std::size_t index = 0;
         index < left.houses.cusp_longitudes_deg.size();
         ++index) {
        if (!near(left.houses.cusp_longitudes_deg[index],
                  right.houses.cusp_longitudes_deg[index],
                  1e-12)) {
            return false;
        }
    }
    for (std::size_t index = 0;
         index < qizheng::western::kBodyCount; ++index) {
        const auto& first = left.bodies[index];
        const auto& second = right.bodies[index];
        if (!near(first.ecliptic.longitude_deg,
                  second.ecliptic.longitude_deg, 1e-12) ||
            !near(first.ecliptic.latitude_deg,
                  second.ecliptic.latitude_deg, 1e-12) ||
            !near(first.longitude_speed_deg_per_day,
                  second.longitude_speed_deg_per_day, 1e-12) ||
            first.house != second.house ||
            first.retrograde != second.retrograde) {
            return false;
        }
    }
    if (left.aspects.size() != right.aspects.size()) {
        return false;
    }
    for (std::size_t index = 0;
         index < left.aspects.size(); ++index) {
        const auto& first = left.aspects[index];
        const auto& second = right.aspects[index];
        if (first.first != second.first ||
            first.second != second.second ||
            first.kind != second.kind ||
            !near(first.exact_angle_deg,
                  second.exact_angle_deg, 1e-12) ||
            !near(first.separation_deg,
                  second.separation_deg, 1e-12) ||
            !near(first.orb_deg, second.orb_deg, 1e-12)) {
            return false;
        }
    }
    return true;
}

double normalize_degrees(double degrees) {
    double normalized = std::fmod(degrees, 360.0);
    if (normalized < 0.0) {
        normalized += 360.0;
    }
    return normalized;
}

struct TestBodyPosition {
    double altitude_deg = 0.0;
    double hour_angle_deg = 0.0;
    double declination_rad = 0.0;
    double distance_km = 0.0;
};

std::expected<TestBodyPosition, std::string> test_body_position(
    const qizheng::EphemerisProvider& provider, qizheng::Body body,
    double jd_tdb,
    const qizheng::GeoLocation& location) {
    const auto ecliptic = provider.apparent_geocentric_ecliptic(
        body, jd_tdb);
    if (!ecliptic) {
        return std::unexpected(ecliptic.error());
    }
    const auto tt = qizheng::tt_jd_from_tdb(jd_tdb);
    if (!tt) {
        return std::unexpected(tt.error());
    }
    const auto ut1 = qizheng::ut1_jd_from_tdb(jd_tdb);
    if (!ut1) {
        return std::unexpected(ut1.error());
    }
    const auto orientation =
        qizheng::earth_orientation(*ut1, *tt);
    if (!orientation) {
        return std::unexpected(orientation.error());
    }
    const double obliquity =
        orientation->true_obliquity_deg * std::numbers::pi / 180.0;
    const double longitude =
        ecliptic->longitude_deg * std::numbers::pi / 180.0;
    const double latitude =
        ecliptic->latitude_deg * std::numbers::pi / 180.0;
    const double x = std::cos(latitude) * std::cos(longitude);
    const double y = std::cos(latitude) * std::sin(longitude) *
                         std::cos(obliquity) -
                     std::sin(latitude) * std::sin(obliquity);
    const double z = std::cos(latitude) * std::sin(longitude) *
                         std::sin(obliquity) +
                     std::sin(latitude) * std::cos(obliquity);
    const double ra =
        std::atan2(y, x) * 180.0 / std::numbers::pi;
    const double dec = std::asin(std::clamp(z, -1.0, 1.0));
    const double last = qizheng::local_apparent_sidereal_time_deg(
        orientation->gast_deg, location);
    const double hour_angle_deg =
        std::remainder(last - ra, 360.0);
    const double hour_angle =
        hour_angle_deg * std::numbers::pi / 180.0;
    const double location_latitude =
        location.latitude_deg * std::numbers::pi / 180.0;
    const double altitude = std::asin(std::clamp(
        std::sin(location_latitude) * std::sin(dec) +
            std::cos(location_latitude) * std::cos(dec) *
                std::cos(hour_angle),
        -1.0, 1.0));
    return TestBodyPosition{
        altitude * 180.0 / std::numbers::pi,
        hour_angle_deg,
        dec,
        ecliptic->distance_km};
}

std::expected<TestBodyPosition, std::string> test_solar_position(
    const qizheng::EphemerisProvider& provider, double jd_tdb,
    const qizheng::GeoLocation& location) {
    return test_body_position(
        provider, qizheng::Body::Sun, jd_tdb, location);
}

struct TestStarPosition {
    double altitude_deg = 0.0;
    double hour_angle_deg = 0.0;
    double declination_rad = 0.0;
};

std::expected<TestStarPosition, std::string> test_star_position(
    const qizheng::EphemerisProvider& provider,
    qizheng::western::FixedStar star, double jd_tdb,
    const qizheng::GeoLocation& location) {
    const auto star_position =
        qizheng::western::fixed_star_position(
            provider, star, jd_tdb);
    if (!star_position) {
        return std::unexpected(star_position.error());
    }
    const auto tt = qizheng::tt_jd_from_tdb(jd_tdb);
    if (!tt) {
        return std::unexpected(tt.error());
    }
    const auto ut1 = qizheng::ut1_jd_from_tdb(jd_tdb);
    if (!ut1) {
        return std::unexpected(ut1.error());
    }
    const auto orientation =
        qizheng::earth_orientation(*ut1, *tt);
    if (!orientation) {
        return std::unexpected(orientation.error());
    }
    const double last =
        qizheng::local_apparent_sidereal_time_deg(
            orientation->gast_deg, location);
    const double hour_angle_deg = std::remainder(
        last - star_position->right_ascension_deg, 360.0);
    const double hour_angle =
        hour_angle_deg * std::numbers::pi / 180.0;
    const double declination =
        star_position->declination_deg *
        std::numbers::pi / 180.0;
    const double location_latitude =
        location.latitude_deg * std::numbers::pi / 180.0;
    const double altitude = std::asin(std::clamp(
        std::sin(location_latitude) * std::sin(declination) +
            std::cos(location_latitude) * std::cos(declination) *
                std::cos(hour_angle),
        -1.0, 1.0));
    return TestStarPosition{
        altitude * 180.0 / std::numbers::pi,
        hour_angle_deg,
        declination};
}

std::expected<double, std::string> test_solar_altitude_deg(
    const qizheng::EphemerisProvider& provider, double jd_tdb,
    const qizheng::GeoLocation& location) {
    const auto position =
        test_solar_position(provider, jd_tdb, location);
    if (!position) {
        return std::unexpected(position.error());
    }
    return position->altitude_deg;
}

class LinearSunProvider final : public qizheng::EphemerisProvider {
public:
    double base_jd = 0.0;
    double base_longitude_deg = 0.0;
    double speed_deg_per_day = 0.985647;
    bool fail_sun = false;

    std::expected<qizheng::StateVector, std::string>
    barycentric_state(qizheng::Body, double) const override {
        return std::unexpected("stub barycentric state is not used");
    }

    std::expected<qizheng::EclipticPosition, std::string>
    apparent_geocentric_ecliptic(qizheng::Body body,
                                 double jd_tdb) const override {
        if (body != qizheng::Body::Sun) {
            return std::unexpected("stub only supports the Sun");
        }
        if (fail_sun) {
            return std::unexpected("stub Sun failure");
        }
        return qizheng::EclipticPosition{
            normalize_degrees(
                base_longitude_deg +
                speed_deg_per_day * (jd_tdb - base_jd)),
            0.0, 1.0};
    }

    std::expected<qizheng::LunarPoints, std::string>
    lunar_points(double) const override {
        return std::unexpected("stub lunar points are not used");
    }
};

class FixedBodyProvider final : public qizheng::EphemerisProvider {
public:
    qizheng::Body target = qizheng::Body::Moon;
    double longitude_deg = 0.0;
    double latitude_deg = 0.0;
    double distance_km = 384400.0;
    bool fail = false;
    bool fail_distance = false;

    std::expected<qizheng::StateVector, std::string>
    barycentric_state(qizheng::Body, double) const override {
        return std::unexpected("stub barycentric state is not used");
    }

    std::expected<qizheng::EclipticPosition, std::string>
    apparent_geocentric_ecliptic(qizheng::Body body,
                                 double) const override {
        if (body != target) {
            return std::unexpected(
                "stub only supports the configured body");
        }
        if (fail) {
            return std::unexpected("stub body failure");
        }
        return qizheng::EclipticPosition{
            longitude_deg, latitude_deg,
            fail_distance ? 0.0 : distance_km};
    }

    std::expected<qizheng::LunarPoints, std::string>
    lunar_points(double) const override {
        return std::unexpected("stub lunar points are not used");
    }
};

class FixedBodiesProvider final : public qizheng::EphemerisProvider {
public:
    std::array<qizheng::EclipticPosition,
               qizheng::western::kBodyCount>
        positions = [] {
            std::array<qizheng::EclipticPosition,
                       qizheng::western::kBodyCount>
                result{};
            for (std::size_t index = 0;
                 index < result.size(); ++index) {
                result[index] = qizheng::EclipticPosition{
                    static_cast<double>(index) * 30.0,
                    0.0, 1.0};
            }
            return result;
        }();
    bool fail = false;

    std::expected<qizheng::StateVector, std::string>
    barycentric_state(qizheng::Body, double) const override {
        return std::unexpected(
            "stub barycentric state is not used");
    }

    std::expected<qizheng::EclipticPosition, std::string>
    apparent_geocentric_ecliptic(qizheng::Body body,
                                 double) const override {
        if (fail) {
            return std::unexpected("stub body failure");
        }
        const std::size_t index =
            static_cast<std::size_t>(body);
        if (index >= positions.size()) {
            return std::unexpected(
                "stub body is not supported");
        }
        return positions[index];
    }

    std::expected<qizheng::LunarPoints, std::string>
    lunar_points(double) const override {
        return std::unexpected(
            "stub lunar points are not used");
    }
};

class NodeDignityProvider final : public qizheng::EphemerisProvider {
public:
    qizheng::LunarPoints points{};

    std::expected<qizheng::StateVector, std::string>
    barycentric_state(qizheng::Body, double) const override {
        return std::unexpected(
            "stub barycentric state failure");
    }

    std::expected<qizheng::EclipticPosition, std::string>
    apparent_geocentric_ecliptic(qizheng::Body,
                                 double) const override {
        return std::unexpected(
            "stub apparent position failure");
    }

    std::expected<qizheng::LunarPoints, std::string>
    lunar_points(double) const override {
        return points;
    }
};

template <typename T>
int expect_error(const char* label,
                 const std::expected<T, std::string>& result) {
    if (result) {
        std::fprintf(stderr, "%s: expected an error\n", label);
        return 1;
    }
    return 0;
}

}  // namespace

int main() {
    const std::filesystem::path kernel =
        std::filesystem::path(QIZHENG_SOURCE_DIR) / "data" / "de440s.bsp";
    if (!std::filesystem::exists(kernel)) {
        std::puts("SKIP: data/de440s.bsp is not present");
        return 77;
    }
    const auto ephemeris =
        qizheng::ephemeris::JplEphemeris::open(kernel.string());
    if (!ephemeris) {
        std::fprintf(stderr, "open: %s\n", ephemeris.error().c_str());
        return 1;
    }

    const qizheng::ChartRequest request{
        kJd, kJd, qizheng::EarthlyBranch::Xu};
    const auto chart = qizheng::build_chart(*ephemeris, request);
    if (!chart) {
        std::fprintf(stderr, "build_chart: %s\n", chart.error().c_str());
        return 1;
    }
    int failures = 0;

    {
        const auto summary = qizheng::life_self_summary(*chart);
        const auto life_ruler =
            qizheng::branch_ruler(chart->life.palace);
        const auto self_ruler =
            qizheng::branch_ruler(chart->self.palace);
        const auto life_degree_ruler =
            qizheng::mansion_ruler(chart->life.position.mansion);
        const auto self_degree_ruler =
            qizheng::mansion_ruler(chart->self.position.mansion);
        const auto life_yin_yang =
            qizheng::branch_yin_yang(chart->life.palace);
        const auto self_yin_yang =
            qizheng::branch_yin_yang(chart->self.palace);
        if (!summary || !life_ruler || !self_ruler ||
            !life_degree_ruler || !self_degree_ruler ||
            !life_yin_yang || !self_yin_yang ||
            summary->life.palace != chart->life.palace ||
            summary->life.yin_yang != *life_yin_yang ||
            summary->life.palace_ruler != *life_ruler ||
            summary->life.position.mansion !=
                chart->life.position.mansion ||
            !near(summary->life.position.degree,
                  chart->life.position.degree, 1e-12) ||
            !near(summary->life.position.ancient_degree,
                  chart->life.position.ancient_degree, 1e-12) ||
            summary->life.degree_ruler != *life_degree_ruler ||
            summary->self.palace != chart->self.palace ||
            summary->self.yin_yang != *self_yin_yang ||
            summary->self.palace_ruler != *self_ruler ||
            summary->self.position.mansion !=
                chart->self.position.mansion ||
            !near(summary->self.position.degree,
                  chart->self.position.degree, 1e-12) ||
            !near(summary->self.position.ancient_degree,
                  chart->self.position.ancient_degree, 1e-12) ||
            summary->self.degree_ruler != *self_degree_ruler) {
            std::puts("life self summary JPL mismatch");
            ++failures;
        }
    }

    constexpr std::array<std::pair<qizheng::ChartBody, qizheng::Body>, 7>
        kAstroBodies = {{
            {qizheng::ChartBody::Sun, qizheng::Body::Sun},
            {qizheng::ChartBody::Moon, qizheng::Body::Moon},
            {qizheng::ChartBody::Mercury, qizheng::Body::Mercury},
            {qizheng::ChartBody::Venus, qizheng::Body::Venus},
            {qizheng::ChartBody::Mars, qizheng::Body::Mars},
            {qizheng::ChartBody::Jupiter, qizheng::Body::Jupiter},
            {qizheng::ChartBody::Saturn, qizheng::Body::Saturn},
        }};
    for (const auto& [chart_body, astro_body] : kAstroBodies) {
        const auto direct =
            ephemeris->apparent_geocentric_ecliptic(astro_body, kJd);
        if (!direct) {
            std::fprintf(stderr, "%s direct: %s\n",
                         std::string(qizheng::chart_body_name(chart_body))
                             .c_str(),
                         direct.error().c_str());
            ++failures;
            continue;
        }
        const auto& body = chart->bodies[static_cast<std::size_t>(chart_body)];
        if (!body.ecliptic_longitude_deg ||
            !near(*body.ecliptic_longitude_deg, direct->longitude_deg,
                  1e-12)) {
            std::fprintf(stderr, "%s longitude differs from provider\n",
                         std::string(qizheng::chart_body_name(chart_body))
                             .c_str());
            ++failures;
        }
    }

    const auto lunar = ephemeris->lunar_points(kJd);
    if (!lunar) {
        std::fprintf(stderr, "lunar points: %s\n", lunar.error().c_str());
        return 1;
    }
    const auto& jidu =
        chart->bodies[static_cast<std::size_t>(qizheng::ChartBody::JiDu)];
    const auto& luohou =
        chart->bodies[static_cast<std::size_t>(qizheng::ChartBody::LuoHou)];
    const auto& yuebei =
        chart->bodies[static_cast<std::size_t>(qizheng::ChartBody::YueBei)];
    if (!jidu.ecliptic_longitude_deg ||
        !near(*jidu.ecliptic_longitude_deg, lunar->true_node_deg, 1e-12) ||
        !luohou.ecliptic_longitude_deg ||
        !near(*luohou.ecliptic_longitude_deg,
              normalize_degrees(lunar->true_node_deg + 180.0), 1e-12) ||
        !yuebei.ecliptic_longitude_deg ||
        !near(*yuebei.ecliptic_longitude_deg, lunar->mean_apogee_deg,
              1e-12)) {
        std::puts("Jidu/Luohou/Yuebei mapping mismatch");
        ++failures;
    }

    const auto& sun =
        chart->bodies[static_cast<std::size_t>(qizheng::ChartBody::Sun)];
    if (sun.palace != qizheng::EarthlyBranch::Mao ||
        sun.mansion.mansion != qizheng::Mansion::Di ||
        chart->life.palace != qizheng::EarthlyBranch::Shen ||
        sun.house != qizheng::House::Servants) {
        std::puts("2025 Sun/life palace expectation mismatch");
        ++failures;
    }

    const auto& moon =
        chart->bodies[static_cast<std::size_t>(qizheng::ChartBody::Moon)];
    if (moon.palace != qizheng::EarthlyBranch::Mao ||
        chart->self.palace != qizheng::EarthlyBranch::Mao ||
        chart->self.moon_palace != moon.palace ||
        chart->self.position.mansion != moon.mansion.mansion ||
        !near(chart->self.position.degree, moon.mansion.degree, 1e-12)) {
        std::puts("2025 default self point mismatch");
        ++failures;
    }

    const auto& mars =
        chart->bodies[static_cast<std::size_t>(qizheng::ChartBody::Mars)];
    const auto& jupiter =
        chart->bodies[static_cast<std::size_t>(qizheng::ChartBody::Jupiter)];
    if (!sun.dignities.empty() ||
        !moon.dignities.contains(qizheng::DignityState::Xi) ||
        !mars.dignities.contains(qizheng::DignityState::Miao) ||
        !mars.dignities.contains(qizheng::DignityState::Le) ||
        !jupiter.dignities.contains(qizheng::DignityState::Wang) ||
        !jupiter.dignities.contains(qizheng::DignityState::Xi) ||
        !jidu.dignities.contains(qizheng::DignityState::Miao)) {
        std::puts("2025 sample dignities mismatch");
        ++failures;
    }

    const auto expected_ziqi = qizheng::ziqi_position(kJd);
    const auto& ziqi =
        chart->bodies[static_cast<std::size_t>(qizheng::ChartBody::ZiQi)];
    if (!expected_ziqi || ziqi.ecliptic_longitude_deg ||
        ziqi.mansion.mansion != expected_ziqi->position.mansion ||
        !near(ziqi.mansion.degree, expected_ziqi->position.degree, 1e-12) ||
        ziqi.palace != expected_ziqi->palace) {
        std::puts("Ziqi mapping mismatch");
        ++failures;
    }

    const auto expected_life =
        qizheng::life_degree(sun.mansion, sun.palace,
                             qizheng::EarthlyBranch::Xu);
    if (!expected_life ||
        chart->life.palace != expected_life->palace ||
        chart->life.position.mansion != expected_life->position.mansion ||
        !near(chart->life.position.degree,
              expected_life->position.degree, 1e-12)) {
        std::puts("life point mapping mismatch");
        ++failures;
    }

    const auto expected_limit = qizheng::limit_start(chart->life);
    if (!expected_limit || chart->limit != *expected_limit ||
        chart->limit.first_age != 15) {
        std::puts("2025 limit expectation mismatch");
        ++failures;
    }

    if (sun.ecliptic_longitude_deg && moon.ecliptic_longitude_deg) {
        const auto check_return = [&](qizheng::western::ReturnBody body,
                                      double natal_longitude,
                                      double target_jd,
                                      double span_days,
                                      const char* label) {
            const auto found = qizheng::western::find_return(
                *ephemeris, body, natal_longitude, target_jd, span_days);
            if (!found) {
                std::fprintf(stderr, "%s: %s\n", label,
                             found.error().c_str());
                ++failures;
                return;
            }
            const qizheng::Body astro_body =
                body == qizheng::western::ReturnBody::Sun
                    ? qizheng::Body::Sun
                    : qizheng::Body::Moon;
            const auto position =
                ephemeris->apparent_geocentric_ecliptic(
                    astro_body, found->jd_tdb);
            if (!position ||
                !near(std::remainder(position->longitude_deg -
                                         natal_longitude,
                                     360.0),
                      0.0, 1e-6) ||
                !near(found->longitude_deg, natal_longitude, 1e-6)) {
                std::fprintf(stderr, "%s longitude mismatch\n", label);
                ++failures;
            }
        };
        check_return(qizheng::western::ReturnBody::Sun,
                     *sun.ecliptic_longitude_deg, kJd + 365.2422, 3.0,
                     "solar return JPL");
        check_return(qizheng::western::ReturnBody::Moon,
                     *moon.ecliptic_longitude_deg, kJd + 27.32166, 2.0,
                     "lunar return JPL");
        if (const auto sun_return = qizheng::western::find_return(
                *ephemeris, qizheng::western::ReturnBody::Sun,
                *sun.ecliptic_longitude_deg, kJd + 365.2422, 3.0);
            !sun_return || !near(sun_return->jd_tdb - kJd, 365.2422,
                                 3.0)) {
            std::puts("solar return JPL target window mismatch");
            ++failures;
        }
    } else {
        std::puts("JPL sun/moon longitude missing for return check");
        ++failures;
    }

    {
        const auto western_tt = qizheng::tt_jd_from_tdb(kJd);
        const auto western_ut1 = qizheng::ut1_jd_from_tdb(kJd);
        if (!western_tt || !western_ut1) {
            std::puts("western natal time conversion failed");
            ++failures;
        } else {
            const qizheng::GeoLocation beijing{39.9042, 116.4074};
            const qizheng::western::ChartRequest western_request{
                kJd, *western_ut1, *western_tt, beijing};
            const auto natal = qizheng::western::build_chart(
                *ephemeris, western_request);
            if (!natal) {
                std::fprintf(stderr, "western natal: %s\n",
                             natal.error().c_str());
                ++failures;
            } else {
                {
                    const auto before_lunar =
                        ephemeris->lunar_points(kJd - 0.5);
                    const auto after_lunar =
                        ephemeris->lunar_points(kJd + 0.5);
                    if (!before_lunar || !after_lunar) {
                        std::puts(
                            "western lunar point before/after provider failed");
                        ++failures;
                    } else {
                        const auto check_lunar =
                            [&](qizheng::western::NodeModel model,
                                double north_node_deg) {
                                const auto points =
                                    qizheng::western::lunar_point_positions(
                                        *ephemeris, kJd, natal->houses,
                                        model);
                                if (!points) {
                                    std::fprintf(
                                        stderr,
                                        "western lunar points: %s\n",
                                        points.error().c_str());
                                    ++failures;
                                    return;
                                }
                                const double north_speed =
                                    std::remainder(
                                        (model ==
                                                 qizheng::western::NodeModel::
                                                     TrueNode
                                             ? after_lunar->true_node_deg
                                             : after_lunar->mean_node_deg) -
                                            (model ==
                                                     qizheng::western::NodeModel::
                                                         TrueNode
                                                 ? before_lunar
                                                       ->true_node_deg
                                                 : before_lunar
                                                       ->mean_node_deg),
                                        360.0);
                                const double lilith_speed =
                                    std::remainder(
                                        after_lunar->mean_apogee_deg -
                                            before_lunar->mean_apogee_deg,
                                        360.0);
                                const double true_lilith_speed =
                                    std::remainder(
                                        after_lunar->true_apogee_deg -
                                            before_lunar->true_apogee_deg,
                                        360.0);
                                const std::array<double, 6> expected_lon = {
                                    normalize_degrees(north_node_deg),
                                    normalize_degrees(
                                        north_node_deg + 180.0),
                                    normalize_degrees(
                                        lunar->mean_apogee_deg),
                                    normalize_degrees(
                                        lunar->true_apogee_deg),
                                    normalize_degrees(
                                        lunar->mean_apogee_deg + 180.0),
                                    normalize_degrees(
                                        lunar->true_apogee_deg + 180.0),
                                };
                                const std::array<double, 6>
                                    expected_speed = {
                                        north_speed, north_speed,
                                        lilith_speed,
                                        true_lilith_speed,
                                        lilith_speed,
                                        true_lilith_speed};
                                const std::array<
                                    qizheng::western::LunarPointKind, 6>
                                    expected_kind = {
                                        qizheng::western::LunarPointKind::
                                            NorthNode,
                                        qizheng::western::LunarPointKind::
                                            SouthNode,
                                        qizheng::western::LunarPointKind::
                                            MeanLilith,
                                        qizheng::western::LunarPointKind::
                                            TrueLilith,
                                        qizheng::western::LunarPointKind::
                                            MeanPerigee,
                                        qizheng::western::LunarPointKind::
                                            TruePerigee,
                                    };
                                if (!near(points->jd_tdb, kJd, 0.0) ||
                                    points->node_model != model) {
                                    std::puts(
                                        "western lunar point header mismatch");
                                    ++failures;
                                }
                                for (std::size_t index = 0;
                                     index < expected_lon.size();
                                     ++index) {
                                    const auto& row =
                                        points->positions[index];
                                    const auto zodiac =
                                        qizheng::western::zodiac_position(
                                            expected_lon[index]);
                                    const auto house =
                                        qizheng::western::house_of_longitude(
                                            natal->houses,
                                            expected_lon[index]);
                                    if (!zodiac || !house ||
                                        row.kind != expected_kind[index] ||
                                        !near(row.longitude_deg,
                                              expected_lon[index],
                                              1e-9) ||
                                        !near(row.speed_deg_per_day,
                                              expected_speed[index],
                                              1e-9) ||
                                        row.retrograde !=
                                            (expected_speed[index] < 0.0) ||
                                        row.zodiac.sign !=
                                            zodiac->sign ||
                                        !near(
                                            row.zodiac.degree_in_sign,
                                            zodiac->degree_in_sign,
                                            1e-9) ||
                                        row.house != *house) {
                                        std::fprintf(
                                            stderr,
                                            "western lunar point %zu mismatch\n",
                                            index);
                                        ++failures;
                                    }
                                }
                            };
                        check_lunar(
                            qizheng::western::NodeModel::TrueNode,
                            lunar->true_node_deg);
                        check_lunar(
                            qizheng::western::NodeModel::MeanNode,
                            lunar->mean_node_deg);
                    }
                }
                {
                    const auto phased =
                        qizheng::western::phased_aspects(*natal);
                    if (!phased) {
                        std::fprintf(
                            stderr,
                            "western phased aspects: %s\n",
                            phased.error().c_str());
                        ++failures;
                    } else {
                        constexpr std::array<
                            double,
                            qizheng::western::kBodyCount>
                            kDefaultOrbs = {
                                15.0, 12.0, 7.0, 7.0, 8.0,
                                9.0,  9.0,  0.0, 0.0, 0.0,
                            };
                        bool phased_ok =
                            phased->combination ==
                                qizheng::western::
                                    OrbCombination::Moiety &&
                            phased->body_orb_deg ==
                                kDefaultOrbs &&
                            !phased->aspects.empty();
                        for (const auto& aspect :
                             phased->aspects) {
                            std::size_t first_index =
                                qizheng::western::kBodyCount;
                            std::size_t second_index =
                                qizheng::western::kBodyCount;
                            const qizheng::western::
                                BodyPosition* first_position =
                                nullptr;
                            const qizheng::western::
                                BodyPosition* second_position =
                                nullptr;
                            for (std::size_t index = 0;
                                 index <
                                 qizheng::western::kBodyCount;
                                 ++index) {
                                if (natal->bodies[index].body ==
                                    aspect.first) {
                                    first_index = index;
                                    first_position =
                                        &natal->bodies[index];
                                }
                                if (natal->bodies[index].body ==
                                    aspect.second) {
                                    second_index = index;
                                    second_position =
                                        &natal->bodies[index];
                                }
                            }
                            if (first_position == nullptr ||
                                second_position == nullptr ||
                                first_index >= second_index ||
                                second_index >= 7 ||
                                !near(
                                    aspect.allowed_orb_deg,
                                    (phased->body_orb_deg[first_index] +
                                     phased->body_orb_deg[second_index]) /
                                        2.0,
                                    1e-9) ||
                                aspect.orb_deg >
                                    aspect.allowed_orb_deg +
                                        1e-12 ||
                                !near(
                                    aspect.orb_deg,
                                    std::abs(
                                        aspect.separation_deg -
                                        aspect.exact_angle_deg),
                                    1e-9)) {
                                phased_ok = false;
                                continue;
                            }
                            const double difference =
                                std::remainder(
                                    first_position->ecliptic
                                        .longitude_deg -
                                        second_position->ecliptic
                                            .longitude_deg,
                                    360.0);
                            const double error =
                                aspect.separation_deg -
                                aspect.exact_angle_deg;
                            qizheng::western::AspectApplication
                                expected =
                                    qizheng::western::
                                        AspectApplication::Neither;
                            if (std::abs(error) > 1e-12) {
                                const double direction =
                                    difference > 0.0
                                        ? 1.0
                                        : (difference < 0.0
                                               ? -1.0
                                               : 0.0);
                                const double rate =
                                    direction *
                                    (first_position
                                         ->longitude_speed_deg_per_day -
                                     second_position
                                         ->longitude_speed_deg_per_day);
                                const double error_rate =
                                    (error > 0.0 ? 1.0 : -1.0) *
                                    rate;
                                expected =
                                    error_rate < 0.0
                                        ? qizheng::western::
                                              AspectApplication::
                                                  Applying
                                        : (error_rate > 0.0
                                               ? qizheng::western::
                                                     AspectApplication::
                                                         Separating
                                               : qizheng::western::
                                                     AspectApplication::
                                                         Neither);
                            }
                            if (aspect.application != expected) {
                                phased_ok = false;
                            }
                        }
                        if (!phased_ok) {
                            std::puts(
                                "western phased aspects mismatch");
                            ++failures;
                        }
                    }
                }
                {
                    const auto astro =
                        qizheng::western::astrocartography(
                            *natal);
                    if (!astro) {
                        std::fprintf(
                            stderr,
                            "western astrocartography: %s\n",
                            astro.error().c_str());
                        ++failures;
                    } else {
                        bool astro_ok =
                            astro->bodies.size() ==
                                qizheng::western::kBodyCount &&
                            astro->lines.size() == 40 &&
                            near(astro->gast_deg,
                                 normalize_degrees(
                                     natal->orientation.gast_deg),
                                 1e-12) &&
                            near(astro->true_obliquity_deg,
                                 natal->orientation
                                     .true_obliquity_deg,
                                 1e-12) &&
                            near(astro->max_abs_latitude_deg,
                                 89.0, 1e-12) &&
                            near(astro->latitude_step_deg, 1.0,
                                 1e-12);
                        const auto declinations =
                            qizheng::western::
                                declination_positions(*natal);
                        if (!declinations) {
                            astro_ok = false;
                        }
                        constexpr std::array<
                            qizheng::western::
                                AstrocartographyLineKind,
                            4>
                            kAstroKinds = {
                                qizheng::western::
                                    AstrocartographyLineKind::
                                        Midheaven,
                                qizheng::western::
                                    AstrocartographyLineKind::
                                        ImumCoeli,
                                qizheng::western::
                                    AstrocartographyLineKind::
                                        Ascendant,
                                qizheng::western::
                                    AstrocartographyLineKind::
                                        Descendant};
                        for (std::size_t body_index = 0;
                             body_index <
                             qizheng::western::kBodyCount;
                             ++body_index) {
                            const auto& body =
                                astro->bodies[body_index];
                            if (body.body !=
                                    qizheng::western::
                                        kBodyOrder[body_index] ||
                                !std::isfinite(
                                    body.right_ascension_deg) ||
                                !(body.right_ascension_deg >=
                                  0.0) ||
                                !(body.right_ascension_deg <
                                  360.0) ||
                                !std::isfinite(
                                    body.declination_deg) ||
                                body.declination_deg < -90.0 ||
                                body.declination_deg > 90.0) {
                                astro_ok = false;
                            }
                            if (declinations &&
                                !near(
                                    body.declination_deg,
                                    declinations
                                        ->positions[body_index]
                                        .declination_deg,
                                    1e-9)) {
                                astro_ok = false;
                            }
                        }
                        for (std::size_t kind_index = 0;
                             kind_index < kAstroKinds.size();
                             ++kind_index) {
                            for (std::size_t body_index = 0;
                                 body_index <
                                 qizheng::western::kBodyCount;
                                 ++body_index) {
                                const auto& line =
                                    astro->lines
                                        [kind_index *
                                             qizheng::western::
                                                 kBodyCount +
                                         body_index];
                                const auto& body =
                                    astro->bodies[body_index];
                                if (line.body != body.body ||
                                    line.kind !=
                                        kAstroKinds[kind_index] ||
                                    line.points.size() < 2) {
                                    astro_ok = false;
                                    continue;
                                }
                                for (std::size_t point_index = 0;
                                     point_index <
                                     line.points.size();
                                     ++point_index) {
                                    const auto& point =
                                        line.points[point_index];
                                    if (!(point.latitude_deg >=
                                          -89.0 - 1e-9) ||
                                        !(point.latitude_deg <=
                                          89.0 + 1e-9) ||
                                        !(point.longitude_deg >
                                          -180.0) ||
                                        !(point.longitude_deg <=
                                          180.0) ||
                                        (point_index > 0 &&
                                         !(point.latitude_deg >
                                           line.points
                                               [point_index - 1]
                                                   .latitude_deg))) {
                                        astro_ok = false;
                                    }
                                }
                                if (line.kind ==
                                        qizheng::western::
                                            AstrocartographyLineKind::
                                                Midheaven ||
                                    line.kind ==
                                        qizheng::western::
                                            AstrocartographyLineKind::
                                                ImumCoeli) {
                                    const double expected_longitude =
                                        line.kind ==
                                                qizheng::western::
                                                    AstrocartographyLineKind::
                                                        Midheaven
                                            ? body
                                                  .midheaven_longitude_deg
                                            : body
                                                  .imum_coeli_longitude_deg;
                                    if (!near(
                                            line.points.front()
                                                .latitude_deg,
                                            -89.0, 1e-9) ||
                                        !near(
                                            line.points.back()
                                                .latitude_deg,
                                            89.0, 1e-9)) {
                                        astro_ok = false;
                                    }
                                    for (const auto& point :
                                         line.points) {
                                        if (!near(
                                                point.longitude_deg,
                                                expected_longitude,
                                                1e-9)) {
                                            astro_ok = false;
                                        }
                                    }
                                } else {
                                    const double natural_limit =
                                        90.0 -
                                        std::abs(
                                            body.declination_deg);
                                    const double expected_bound =
                                        std::min(89.0,
                                                 natural_limit);
                                    if (!near(
                                            line.points.front()
                                                .latitude_deg,
                                            -expected_bound,
                                            1e-9) ||
                                        !near(
                                            line.points.back()
                                                .latitude_deg,
                                            expected_bound,
                                            1e-9)) {
                                        astro_ok = false;
                                    }
                                    for (const auto& point :
                                         line.points) {
                                        if (std::abs(
                                                point.latitude_deg) >
                                            natural_limit + 1e-9) {
                                            astro_ok = false;
                                        }
                                    }
                                }
                                const qizheng::GeoLocation*
                                    reference_point =
                                        &line.points.front();
                                for (const auto& point :
                                     line.points) {
                                    if (std::abs(
                                            point.latitude_deg) <
                                        std::abs(
                                            reference_point
                                                ->latitude_deg)) {
                                        reference_point =
                                            &point;
                                    }
                                }
                                const auto position =
                                    test_body_position(
                                        *ephemeris,
                                        body.body, kJd,
                                        *reference_point);
                                if (!position) {
                                    astro_ok = false;
                                    continue;
                                }
                                if (line.kind ==
                                        qizheng::western::
                                            AstrocartographyLineKind::
                                                Midheaven) {
                                    if (!near(
                                            std::remainder(
                                                position
                                                    ->hour_angle_deg,
                                                360.0),
                                            0.0, 1e-8)) {
                                        astro_ok = false;
                                    }
                                } else if (line.kind ==
                                           qizheng::western::
                                               AstrocartographyLineKind::
                                                   ImumCoeli) {
                                    if (!near(
                                            std::remainder(
                                                position
                                                        ->hour_angle_deg -
                                                    180.0,
                                                360.0),
                                            0.0, 1e-8)) {
                                        astro_ok = false;
                                    }
                                } else {
                                    const double argument =
                                        -std::tan(
                                             reference_point
                                                     ->latitude_deg *
                                             std::numbers::pi /
                                             180.0) *
                                        std::tan(
                                            body.declination_deg *
                                            std::numbers::pi /
                                            180.0);
                                    const double expected_hour_angle =
                                        (line.kind ==
                                                 qizheng::western::
                                                     AstrocartographyLineKind::
                                                         Ascendant
                                             ? -1.0
                                             : 1.0) *
                                        std::acos(std::clamp(
                                            argument, -1.0,
                                            1.0)) *
                                        180.0 /
                                        std::numbers::pi;
                                    if (!near(
                                            position
                                                ->altitude_deg,
                                            0.0, 1e-8) ||
                                        !near(
                                            position
                                                ->hour_angle_deg,
                                            expected_hour_angle,
                                            1e-8)) {
                                        astro_ok = false;
                                    }
                                }
                            }
                        }
                        if (!astro_ok) {
                            std::puts(
                                "western astrocartography mismatch");
                            ++failures;
                        }
                    }
                }
                {
                    const auto local =
                        qizheng::western::local_space_lines(
                            *natal);
                    if (!local) {
                        std::fprintf(
                            stderr,
                            "western local space: %s\n",
                            local.error().c_str());
                        ++failures;
                    } else {
                        const double latitude =
                            natal->request.location
                                .latitude_deg;
                        const double longitude =
                            natal->request.location
                                .longitude_deg;
                        const auto geographic_longitude =
                            [](double value) {
                                double normalized =
                                    normalize_degrees(
                                        value + 180.0) -
                                    180.0;
                                return normalized <= -180.0
                                           ? 180.0
                                           : normalized;
                            };
                        const qizheng::GeoLocation origin{
                            latitude,
                            geographic_longitude(longitude)};
                        const qizheng::GeoLocation antipode{
                            -latitude,
                            geographic_longitude(
                                longitude + 180.0)};
                        const double local_sidereal =
                            normalize_degrees(
                                natal->orientation.gast_deg +
                                longitude);
                        const auto expected_equatorial =
                            [&](double longitude_deg,
                                double latitude_deg) {
                                const double lambda =
                                    longitude_deg *
                                    std::numbers::pi / 180.0;
                                const double beta =
                                    latitude_deg *
                                    std::numbers::pi / 180.0;
                                const double eps =
                                    natal->orientation
                                        .true_obliquity_deg *
                                    std::numbers::pi / 180.0;
                                const double cos_beta =
                                    std::cos(beta);
                                const double sin_beta =
                                    std::sin(beta);
                                const double x =
                                    cos_beta * std::cos(lambda);
                                const double y =
                                    cos_beta * std::sin(lambda) *
                                        std::cos(eps) -
                                    sin_beta * std::sin(eps);
                                const double z =
                                    cos_beta * std::sin(lambda) *
                                        std::sin(eps) +
                                    sin_beta * std::cos(eps);
                                return std::pair<double, double>{
                                    normalize_degrees(
                                        std::atan2(y, x) *
                                        180.0 /
                                        std::numbers::pi),
                                    std::asin(std::clamp(
                                        z, -1.0, 1.0)) *
                                        180.0 /
                                        std::numbers::pi};
                            };
                        const auto expected_horizontal =
                            [&](double right_ascension_deg,
                                double declination_deg) {
                                const double phi =
                                    latitude *
                                    std::numbers::pi / 180.0;
                                const double declination =
                                    declination_deg *
                                    std::numbers::pi / 180.0;
                                const double hour_angle =
                                    normalize_degrees(
                                        local_sidereal -
                                        right_ascension_deg) *
                                    std::numbers::pi / 180.0;
                                const double sin_phi =
                                    std::sin(phi);
                                const double cos_phi =
                                    std::cos(phi);
                                const double east =
                                    -std::cos(declination) *
                                    std::sin(hour_angle);
                                const double north =
                                    cos_phi *
                                        std::sin(declination) -
                                    sin_phi *
                                        std::cos(declination) *
                                        std::cos(hour_angle);
                                const double up =
                                    sin_phi *
                                        std::sin(declination) +
                                    cos_phi *
                                        std::cos(declination) *
                                        std::cos(hour_angle);
                                const double horizontal =
                                    std::hypot(east, north);
                                const double azimuth =
                                    horizontal <= 1e-15
                                        ? 0.0
                                        : normalize_degrees(
                                              std::atan2(
                                                  east, north) *
                                              180.0 /
                                              std::numbers::pi);
                                return std::pair<double, double>{
                                    azimuth,
                                    std::atan2(up, horizontal) *
                                        180.0 /
                                        std::numbers::pi};
                            };
                        const auto angular_distance =
                            [&](const qizheng::GeoLocation& first,
                                const qizheng::GeoLocation& second) {
                                const double phi1 =
                                    first.latitude_deg *
                                    std::numbers::pi / 180.0;
                                const double phi2 =
                                    second.latitude_deg *
                                    std::numbers::pi / 180.0;
                                const double delta_phi =
                                    phi2 - phi1;
                                const double delta_lambda =
                                    (second.longitude_deg -
                                     first.longitude_deg) *
                                    std::numbers::pi / 180.0;
                                const double haversine =
                                    std::sin(delta_phi / 2.0) *
                                        std::sin(
                                            delta_phi / 2.0) +
                                    std::cos(phi1) *
                                        std::cos(phi2) *
                                        std::sin(
                                            delta_lambda / 2.0) *
                                        std::sin(
                                            delta_lambda / 2.0);
                                return 2.0 *
                                       std::asin(std::sqrt(
                                           std::clamp(
                                               haversine, 0.0,
                                               1.0))) *
                                       180.0 /
                                       std::numbers::pi;
                            };
                        bool local_ok =
                            local->lines.size() ==
                                qizheng::western::kBodyCount &&
                            near(local->gast_deg,
                                 normalize_degrees(
                                     natal->orientation
                                         .gast_deg),
                                 1e-12) &&
                            near(local->true_obliquity_deg,
                                 natal->orientation
                                     .true_obliquity_deg,
                                 1e-12) &&
                            near(local->line_length_deg, 360.0,
                                 0.0) &&
                            near(local->point_step_deg, 1.0,
                                 0.0);
                        for (std::size_t body_index = 0;
                             body_index <
                             local->lines.size();
                             ++body_index) {
                            const auto& line =
                                local->lines[body_index];
                            const auto& body =
                                natal->bodies[body_index];
                            if (line.body !=
                                    qizheng::western::
                                        kBodyOrder[body_index] ||
                                body.body !=
                                    line.body ||
                                line.points.size() != 361) {
                                local_ok = false;
                                continue;
                            }
                            const auto equatorial =
                                expected_equatorial(
                                    body.ecliptic
                                        .longitude_deg,
                                    body.ecliptic
                                        .latitude_deg);
                            const auto horizontal =
                                expected_horizontal(
                                    equatorial.first,
                                    equatorial.second);
                            if (!near(
                                    line.right_ascension_deg,
                                    equatorial.first, 1e-9) ||
                                !near(line.declination_deg,
                                      equatorial.second,
                                      1e-9) ||
                                !near(line.azimuth_deg,
                                      horizontal.first,
                                      1e-9) ||
                                !near(line.altitude_deg,
                                      horizontal.second,
                                      1e-8) ||
                                !near(
                                    line.points.front()
                                        .latitude_deg,
                                    origin.latitude_deg,
                                    1e-9) ||
                                !near(
                                    line.points.front()
                                        .longitude_deg,
                                    origin.longitude_deg,
                                    1e-9) ||
                                !near(
                                    line.points.back()
                                        .latitude_deg,
                                    origin.latitude_deg,
                                    1e-9) ||
                                !near(
                                    line.points.back()
                                        .longitude_deg,
                                    origin.longitude_deg,
                                    1e-9)) {
                                local_ok = false;
                            }
                            for (const qizheng::GeoLocation& point :
                                 line.points) {
                                if (!std::isfinite(
                                        point.latitude_deg) ||
                                    !std::isfinite(
                                        point.longitude_deg) ||
                                    point.latitude_deg < -90.0 ||
                                    point.latitude_deg > 90.0 ||
                                    point.longitude_deg <=
                                        -180.0 ||
                                    point.longitude_deg >
                                        180.0) {
                                    local_ok = false;
                                }
                            }
                            for (const std::size_t sample :
                                 {std::size_t{0},
                                  std::size_t{90},
                                  std::size_t{180},
                                  std::size_t{270},
                                  std::size_t{360}}) {
                                const double expected_distance =
                                    sample <= 180
                                        ? static_cast<double>(
                                              sample)
                                        : 360.0 -
                                              static_cast<double>(
                                                  sample);
                                if (!near(
                                        angular_distance(
                                            origin,
                                            line.points[sample]),
                                        expected_distance,
                                        1e-4)) {
                                    local_ok = false;
                                }
                            }
                        }
                        const auto half =
                            qizheng::western::
                                local_space_lines(
                                    *natal,
                                    qizheng::western::
                                        LocalSpaceOptions{
                                            180.0, 30.0});
                        if (!half ||
                            half->line_length_deg != 180.0 ||
                            half->point_step_deg != 30.0 ||
                            half->lines.size() !=
                                qizheng::western::kBodyCount) {
                            local_ok = false;
                        } else {
                            for (const auto& line :
                                 half->lines) {
                                if (line.points.size() != 7 ||
                                    !near(
                                        line.points.front()
                                            .latitude_deg,
                                        origin.latitude_deg,
                                        1e-9) ||
                                    !near(
                                        line.points.front()
                                            .longitude_deg,
                                        origin.longitude_deg,
                                        1e-9) ||
                                    !near(
                                        line.points.back()
                                            .latitude_deg,
                                        antipode.latitude_deg,
                                        1e-9) ||
                                    !near(
                                        line.points.back()
                                            .longitude_deg,
                                        antipode.longitude_deg,
                                        1e-9)) {
                                    local_ok = false;
                                }
                            }
                        }
                        if (!local_ok) {
                            std::puts(
                                "western local space mismatch");
                            ++failures;
                        }
                    }
                }
                {
                    const auto parans_default =
                        qizheng::western::parans(*natal);
                    if (!parans_default) {
                        std::fprintf(
                            stderr,
                            "western parans: %s\n",
                            parans_default.error().c_str());
                        ++failures;
                    } else {
                        const double natal_gast =
                            normalize_degrees(
                                natal->orientation.gast_deg);
                        const double obliquity =
                            natal->orientation
                                .true_obliquity_deg;
                        std::array<double,
                                   qizheng::western::kBodyCount>
                            right_ascensions{};
                        std::array<double,
                                   qizheng::western::kBodyCount>
                            declinations{};
                        for (std::size_t index = 0;
                             index <
                             qizheng::western::kBodyCount;
                             ++index) {
                            const auto& body =
                                natal->bodies[index];
                            const double lambda =
                                body.ecliptic.longitude_deg *
                                std::numbers::pi / 180.0;
                            const double beta =
                                body.ecliptic.latitude_deg *
                                std::numbers::pi / 180.0;
                            const double eps =
                                obliquity *
                                std::numbers::pi / 180.0;
                            const double cos_beta =
                                std::cos(beta);
                            const double x =
                                cos_beta * std::cos(lambda);
                            const double y =
                                cos_beta * std::sin(lambda) *
                                    std::cos(eps) -
                                std::sin(beta) * std::sin(eps);
                            const double z =
                                cos_beta * std::sin(lambda) *
                                    std::sin(eps) +
                                std::sin(beta) * std::cos(eps);
                            right_ascensions[index] =
                                normalize_degrees(
                                    std::atan2(y, x) *
                                    180.0 /
                                    std::numbers::pi);
                            declinations[index] =
                                std::asin(std::clamp(
                                    z, -1.0, 1.0)) *
                                180.0 /
                                std::numbers::pi;
                        }
                        const auto body_index =
                            [&](qizheng::Body body) {
                                for (std::size_t index = 0;
                                     index <
                                     qizheng::western::
                                         kBodyCount;
                                     ++index) {
                                    if (qizheng::western::
                                            kBodyOrder[index] ==
                                        body) {
                                        return index;
                                    }
                                }
                                return qizheng::western::
                                    kBodyCount;
                            };
                        const auto signed_degrees =
                            [](double degrees) {
                                double normalized =
                                    normalize_degrees(degrees);
                                if (normalized > 180.0) {
                                    normalized -= 360.0;
                                }
                                return normalized;
                            };
                        const auto hour_angle_at =
                            [&](std::size_t index,
                                double longitude_deg) {
                                return signed_degrees(
                                    natal_gast +
                                    longitude_deg -
                                    right_ascensions[index]);
                            };
                        const auto altitude_at =
                            [&](std::size_t index,
                                double latitude_deg,
                                double longitude_deg) {
                                const double phi =
                                    latitude_deg *
                                    std::numbers::pi / 180.0;
                                const double delta =
                                    declinations[index] *
                                    std::numbers::pi / 180.0;
                                const double hour_angle =
                                    hour_angle_at(
                                        index,
                                        longitude_deg) *
                                    std::numbers::pi / 180.0;
                                return std::asin(std::clamp(
                                           std::sin(phi) *
                                                   std::sin(delta) +
                                               std::cos(phi) *
                                                   std::cos(delta) *
                                                   std::cos(
                                                       hour_angle),
                                           -1.0, 1.0)) *
                                       180.0 /
                                       std::numbers::pi;
                            };
                        const auto is_horizon =
                            [](qizheng::western::
                                   AstrocartographyLineKind
                                       kind) {
                                return kind ==
                                           qizheng::western::
                                               AstrocartographyLineKind::
                                                   Ascendant ||
                                       kind ==
                                           qizheng::western::
                                               AstrocartographyLineKind::
                                                   Descendant;
                            };
                        const auto flip_kind =
                            [](qizheng::western::
                                   AstrocartographyLineKind
                                       kind) {
                                using qizheng::western::
                                    AstrocartographyLineKind;
                                switch (kind) {
                                    case AstrocartographyLineKind::
                                        Ascendant:
                                        return AstrocartographyLineKind::
                                            Descendant;
                                    case AstrocartographyLineKind::
                                        Descendant:
                                        return AstrocartographyLineKind::
                                            Ascendant;
                                    case AstrocartographyLineKind::
                                        Midheaven:
                                        return AstrocartographyLineKind::
                                            ImumCoeli;
                                    case AstrocartographyLineKind::
                                        ImumCoeli:
                                        return AstrocartographyLineKind::
                                            Midheaven;
                                }
                                return kind;
                            };
                        const auto near_meridian =
                            [&](double hour_angle) {
                                return near(hour_angle, 0.0,
                                            1e-7) ||
                                       near(std::abs(hour_angle),
                                            180.0, 1e-7);
                            };
                        const auto normalize_geographic =
                            [&](double value) {
                                double normalized =
                                    normalize_degrees(
                                        value + 180.0) -
                                    180.0;
                                return normalized <= -180.0
                                           ? 180.0
                                           : normalized;
                            };
                        const auto validate_geometry =
                            [&](const qizheng::western::
                                    ParanSet& set) {
                                bool ok = !set.parans.empty();
                                for (const auto& event :
                                     set.parans) {
                                    if (static_cast<unsigned>(
                                            event.first_body) >=
                                            static_cast<unsigned>(
                                                event
                                                    .second_body) ||
                                        !(is_horizon(
                                              event.first_kind) ||
                                          is_horizon(
                                              event.second_kind)) ||
                                        !std::isfinite(
                                            event.latitude_deg) ||
                                        !std::isfinite(
                                            event.longitude_deg) ||
                                        event.latitude_deg <=
                                            -90.0 ||
                                        event.latitude_deg >=
                                            90.0 ||
                                        std::abs(
                                            event.latitude_deg) >
                                            set
                                                    .max_abs_latitude_deg +
                                                1e-12 ||
                                        event.longitude_deg <=
                                            -180.0 ||
                                        event.longitude_deg >
                                            180.0) {
                                        ok = false;
                                        continue;
                                    }
                                    const auto check_angle =
                                        [&](qizheng::Body body,
                                            qizheng::western::
                                                AstrocartographyLineKind
                                                    kind) {
                                            const std::size_t index =
                                                body_index(body);
                                            if (index >=
                                                qizheng::western::
                                                    kBodyCount) {
                                                ok = false;
                                                return;
                                            }
                                            const double hour_angle =
                                                hour_angle_at(
                                                    index,
                                                    event
                                                        .longitude_deg);
                                            if (is_horizon(kind)) {
                                                if (!near(
                                                        altitude_at(
                                                            index,
                                                            event
                                                                .latitude_deg,
                                                            event
                                                                .longitude_deg),
                                                        0.0,
                                                        1e-6) ||
                                                    (kind ==
                                                             qizheng::western::
                                                                 AstrocartographyLineKind::
                                                                     Ascendant
                                                         ? !(hour_angle <
                                                             0.0)
                                                         : !(hour_angle >
                                                             0.0)) ||
                                                    near_meridian(
                                                        hour_angle)) {
                                                    ok = false;
                                                }
                                            } else if (
                                                kind ==
                                                qizheng::western::
                                                    AstrocartographyLineKind::
                                                        Midheaven) {
                                                if (!near(
                                                        hour_angle,
                                                        0.0,
                                                        1e-7)) {
                                                    ok = false;
                                                }
                                            } else {
                                                if (!near(
                                                        std::abs(
                                                            hour_angle),
                                                        180.0,
                                                        1e-7)) {
                                                    ok = false;
                                                }
                                            }
                                        };
                                    check_angle(
                                        event.first_body,
                                        event.first_kind);
                                    check_angle(
                                        event.second_body,
                                        event.second_kind);
                                }
                                return ok;
                            };
                        const auto validate_antipodes =
                            [&](const qizheng::western::
                                    ParanSet& set) {
                                for (const auto& event :
                                     set.parans) {
                                    const double expected_latitude =
                                        -event.latitude_deg;
                                    const double expected_longitude =
                                        normalize_geographic(
                                            event.longitude_deg +
                                            180.0);
                                    bool found = false;
                                    for (const auto& partner :
                                         set.parans) {
                                        if (partner.first_body ==
                                                event
                                                    .first_body &&
                                            partner.second_body ==
                                                event
                                                    .second_body &&
                                            partner.first_kind ==
                                                flip_kind(
                                                    event
                                                        .first_kind) &&
                                            partner.second_kind ==
                                                flip_kind(
                                                    event
                                                        .second_kind) &&
                                            near(
                                                partner
                                                    .latitude_deg,
                                                expected_latitude,
                                                1e-6) &&
                                            near(
                                                partner
                                                    .longitude_deg,
                                                expected_longitude,
                                                1e-6)) {
                                            found = true;
                                            break;
                                        }
                                    }
                                    if (!found) {
                                        return false;
                                    }
                                }
                                return true;
                            };
                        const auto validate_set =
                            [&](const qizheng::western::
                                    ParanSet& set,
                                double expected_max) {
                                return near(
                                           set.gast_deg,
                                           natal_gast,
                                           1e-12) &&
                                       near(
                                           set.true_obliquity_deg,
                                           obliquity,
                                           1e-12) &&
                                       near(
                                           set.max_abs_latitude_deg,
                                           expected_max,
                                           0.0) &&
                                       validate_geometry(set) &&
                                       validate_antipodes(set);
                            };
                        const bool default_ok =
                            validate_set(*parans_default, 89.0);
                        const auto parans_limited =
                            qizheng::western::parans(
                                *natal,
                                qizheng::western::
                                    ParanOptions{60.0});
                        const bool limited_ok =
                            parans_limited &&
                            validate_set(*parans_limited,
                                         60.0);
                        if (!default_ok || !limited_ok) {
                            std::puts(
                                "western parans mismatch");
                            ++failures;
                        }
                    }
                }
                {
                    const auto auxiliary =
                        qizheng::western::auxiliary_points(
                            *natal);
                    if (!auxiliary) {
                        std::fprintf(
                            stderr,
                            "western auxiliary points: %s\n",
                            auxiliary.error().c_str());
                        ++failures;
                    } else {
                        constexpr double kPi =
                            std::numbers::pi;
                        const double lst =
                            normalize_degrees(
                                natal->orientation.gast_deg +
                                natal->request.location
                                    .longitude_deg);
                        const double obliquity =
                            natal->orientation
                                .true_obliquity_deg;
                        const double latitude =
                            natal->request.location
                                .latitude_deg;
                        const double theta =
                            lst * kPi / 180.0;
                        const double eps =
                            obliquity * kPi / 180.0;
                        const double phi =
                            latitude * kPi / 180.0;
                        const double expected_east =
                            normalize_degrees(
                                std::atan2(
                                    std::cos(theta),
                                    -std::sin(theta) *
                                        std::cos(eps)) *
                                180.0 / kPi);
                        const double expected_vertex =
                            normalize_degrees(
                                std::atan2(
                                    -std::cos(theta),
                                    std::sin(theta) *
                                            std::cos(eps) -
                                        std::sin(eps) /
                                            std::tan(phi)) *
                                180.0 / kPi);
                        const std::array<double, 4>
                            expected_longitudes = {
                                expected_vertex,
                                normalize_degrees(
                                    expected_vertex + 180.0),
                                expected_east,
                                normalize_degrees(
                                    expected_east + 180.0)};
                        const auto expected_house =
                            [&](double longitude_deg) {
                                const double lon =
                                    normalize_degrees(
                                        longitude_deg);
                                for (std::size_t house = 0;
                                     house <
                                     qizheng::western::
                                         kHouseCount;
                                     ++house) {
                                    const double start =
                                        normalize_degrees(
                                            natal->houses
                                                .cusp_longitudes_deg
                                                    [house]);
                                    const double end =
                                        normalize_degrees(
                                            natal->houses
                                                .cusp_longitudes_deg
                                                    [(house + 1) %
                                                     qizheng::western::
                                                         kHouseCount]);
                                    const double width =
                                        normalize_degrees(
                                            end - start);
                                    if (width <= 0.0) {
                                        continue;
                                    }
                                    if (normalize_degrees(
                                            lon - start) <
                                        width) {
                                        return static_cast<
                                            std::uint8_t>(
                                            house + 1);
                                    }
                                }
                                return std::uint8_t{0};
                            };
                        bool auxiliary_ok =
                            near(auxiliary->local_sidereal_deg,
                                 lst, 1e-12) &&
                            near(auxiliary
                                     ->true_obliquity_deg,
                                 obliquity, 1e-12) &&
                            near(auxiliary->latitude_deg,
                                 latitude, 1e-12);
                        for (std::size_t index = 0;
                             index < 4; ++index) {
                            const auto& position =
                                auxiliary->positions[index];
                            const double normalized =
                                normalize_degrees(
                                    expected_longitudes
                                        [index]);
                            const double sign_float =
                                std::floor(normalized /
                                           30.0);
                            const auto expected_sign =
                                static_cast<
                                    qizheng::western::
                                        ZodiacSign>(
                                    static_cast<
                                        std::size_t>(
                                        sign_float));
                            if (position.kind !=
                                    static_cast<
                                        qizheng::western::
                                            AuxiliaryPointKind>(
                                        index) ||
                                !near(position.longitude_deg,
                                      normalized, 1e-9) ||
                                position.zodiac.sign !=
                                    expected_sign ||
                                !near(
                                    position.zodiac
                                        .degree_in_sign,
                                    normalized -
                                        30.0 *
                                            sign_float,
                                    1e-9) ||
                                position.house !=
                                    expected_house(
                                        normalized)) {
                                auxiliary_ok = false;
                            }
                        }
                        // 主垂圈法向量是地平圈北点 N；宿命点在主垂圈上
                        // 即 R·N≈0，且取西侧分支 R·E<0。
                        const double vertex_lambda =
                            expected_vertex * kPi / 180.0;
                        const double vertex_x =
                            std::cos(vertex_lambda);
                        const double vertex_y =
                            std::sin(vertex_lambda) *
                            std::cos(eps);
                        const double vertex_z =
                            std::sin(vertex_lambda) *
                            std::sin(eps);
                        const double vertex_dot_east =
                            vertex_x * (-std::sin(theta)) +
                            vertex_y * std::cos(theta);
                        const double vertex_dot_north =
                            vertex_x * (-std::sin(phi) *
                                        std::cos(theta)) +
                            vertex_y * (-std::sin(phi) *
                                        std::sin(theta)) +
                            vertex_z * std::cos(phi);
                        // 东升点在赤道观测者的地平圈上。
                        const double east_lambda =
                            expected_east * kPi / 180.0;
                        const double east_x =
                            std::cos(east_lambda);
                        const double east_y =
                            std::sin(east_lambda) *
                            std::cos(eps);
                        const double east_dot_zenith =
                            east_x * std::cos(theta) +
                            east_y * std::sin(theta);
                        if (!auxiliary_ok ||
                            std::abs(vertex_dot_north) >
                                1e-9 ||
                            vertex_dot_east >= 0.0 ||
                            std::abs(east_dot_zenith) >
                                1e-9) {
                            std::puts(
                                "western auxiliary points mismatch");
                            ++failures;
                        }
                    }
                }
                {
                    using qizheng::AyanamsaKind;
                    using qizheng::AyanamsaSystem;
                    const auto mean = qizheng::ayanamsa_deg(
                        natal->request.jd_tt,
                        AyanamsaSystem::Lahiri,
                        AyanamsaKind::Mean);
                    const auto true_value =
                        qizheng::ayanamsa_deg(
                            natal->request.jd_tt,
                            AyanamsaSystem::Lahiri,
                            AyanamsaKind::True);
                    if (!mean || !true_value) {
                        std::fprintf(
                            stderr,
                            "western ayanamsa: %s\n",
                            (!mean ? mean.error()
                                   : true_value.error())
                                .c_str());
                        ++failures;
                    } else {
                        constexpr double kPi =
                            std::numbers::pi;
                        const double eps =
                            natal->orientation
                                .true_obliquity_deg *
                            kPi / 180.0;
                        const double equation_of_equinoxes_deg =
                            std::remainder(
                                natal->orientation.gast_deg -
                                    natal->orientation
                                        .gmst_deg,
                                360.0);
                        const double expected_nutation_deg =
                            equation_of_equinoxes_deg /
                            std::cos(eps);
                        const double actual_nutation_deg =
                            std::remainder(
                                *true_value - *mean,
                                360.0);
                        const double sun_tropical =
                            natal->bodies[0]
                                .ecliptic.longitude_deg;
                        const auto sidereal =
                            qizheng::sidereal_longitude_deg(
                                sun_tropical,
                                natal->request.jd_tt,
                                AyanamsaSystem::Lahiri,
                                AyanamsaKind::True);
                        bool ayanamsa_ok =
                            near(actual_nutation_deg,
                                 expected_nutation_deg,
                                 1e-4);
                        if (!sidereal) {
                            ayanamsa_ok = false;
                        } else {
                            const auto back =
                                qizheng::tropical_longitude_deg(
                                    *sidereal,
                                    natal->request.jd_tt,
                                    AyanamsaSystem::Lahiri,
                                    AyanamsaKind::True);
                            if (!back ||
                                !near(*back, sun_tropical,
                                      1e-12)) {
                                ayanamsa_ok = false;
                            }
                        }
                        if (!ayanamsa_ok) {
                            std::puts(
                                "western ayanamsa mismatch");
                            ++failures;
                        }
                    }
                }
                {
                    using qizheng::western::SolarProximityKind;
                    const auto proximities =
                        qizheng::western::solar_proximities(
                            *natal);
                    if (!proximities) {
                        std::fprintf(
                            stderr,
                            "western solar proximities: %s\n",
                            proximities.error().c_str());
                        ++failures;
                    } else {
                        const double sun_longitude =
                            natal->bodies[0]
                                .ecliptic.longitude_deg;
                        const auto expected_kind =
                            [](double separation) {
                                if (separation <=
                                    17.0 / 60.0) {
                                    return SolarProximityKind::
                                        Cazimi;
                                }
                                if (separation <= 8.5) {
                                    return SolarProximityKind::
                                        Combust;
                                }
                                if (separation <= 17.0) {
                                    return SolarProximityKind::
                                        UnderBeams;
                                }
                                return SolarProximityKind::Free;
                            };
                        bool proximity_ok =
                            near(proximities
                                     ->sun_longitude_deg,
                                 normalize_degrees(
                                     sun_longitude),
                                 1e-12) &&
                            near(proximities
                                     ->options
                                     .cazimi_orb_deg,
                                 17.0 / 60.0, 0.0) &&
                            near(proximities
                                     ->options
                                     .combust_orb_deg,
                                 8.5, 0.0) &&
                            near(proximities
                                     ->options
                                     .beams_orb_deg,
                                 17.0, 0.0);
                        for (std::size_t index = 0;
                             index <
                             proximities->bodies.size();
                             ++index) {
                            const auto& row =
                                proximities->bodies[index];
                            const auto& body =
                                natal->bodies[index + 1];
                            const double separation =
                                std::abs(std::remainder(
                                    body.ecliptic
                                            .longitude_deg -
                                        sun_longitude,
                                    360.0));
                            if (row.body !=
                                    qizheng::western::
                                        kBodyOrder[index + 1] ||
                                row.kind !=
                                    expected_kind(
                                        separation) ||
                                !near(row.separation_deg,
                                      separation, 1e-12) ||
                                !near(row.longitude_deg,
                                      normalize_degrees(
                                          body.ecliptic
                                              .longitude_deg),
                                      1e-12)) {
                                proximity_ok = false;
                            }
                        }
                        if (!proximity_ok) {
                            std::puts(
                                "western solar proximity mismatch");
                            ++failures;
                        }
                    }
                }
                {
                    using qizheng::western::AspectKind;
                    using qizheng::western::VoidOfCourseOptions;
                    using qizheng::western::VoidOfCourseScope;
                    const auto find_body =
                        [&](qizheng::Body wanted)
                        -> const qizheng::western::
                            BodyPosition* {
                        for (const auto& position :
                             natal->bodies) {
                            if (position.body == wanted) {
                                return &position;
                            }
                        }
                        return nullptr;
                    };
                    const auto kind_for =
                        [](double target) {
                            if (target == 0.0) {
                                return AspectKind::Conjunction;
                            }
                            if (target == 60.0 ||
                                target == 300.0) {
                                return AspectKind::Sextile;
                            }
                            if (target == 90.0 ||
                                target == 270.0) {
                                return AspectKind::Square;
                            }
                            if (target == 120.0 ||
                                target == 240.0) {
                                return AspectKind::Trine;
                            }
                            return AspectKind::Opposition;
                        };
                    constexpr std::array<double, 8>
                        kTargets = {
                            0.0, 60.0, 90.0, 120.0,
                            180.0, 240.0, 270.0, 300.0};
                    constexpr std::array<qizheng::Body, 9>
                        kBodies = {
                            qizheng::Body::Sun,
                            qizheng::Body::Mercury,
                            qizheng::Body::Venus,
                            qizheng::Body::Mars,
                            qizheng::Body::Jupiter,
                            qizheng::Body::Saturn,
                            qizheng::Body::Uranus,
                            qizheng::Body::Neptune,
                            qizheng::Body::Pluto};
                    const auto verify_scope =
                        [&](VoidOfCourseScope scope) {
                            const auto result =
                                qizheng::western::
                                    void_of_course_moon(
                                        *natal,
                                        VoidOfCourseOptions{
                                            scope});
                            if (!result) {
                                std::fprintf(
                                    stderr,
                                    "western void of course: "
                                    "%s\n",
                                    result.error().c_str());
                                ++failures;
                                return;
                            }
                            const auto* moon =
                                find_body(
                                    qizheng::Body::Moon);
                            if (moon == nullptr) {
                                std::puts(
                                    "western void of course "
                                    "missing Moon");
                                ++failures;
                                return;
                            }
                            const double moon_longitude =
                                normalize_degrees(
                                    moon->ecliptic
                                        .longitude_deg);
                            const double moon_speed =
                                moon->longitude_speed_deg_per_day;
                            const double exit_days =
                                (30.0 -
                                 std::fmod(moon_longitude,
                                           30.0)) /
                                moon_speed;
                            bool ok =
                                result->scope == scope &&
                                near(result->moon_longitude_deg,
                                     moon_longitude,
                                     1e-12) &&
                                near(result
                                         ->moon_speed_deg_per_day,
                                     moon_speed, 1e-12) &&
                                near(result->sign_exit_days,
                                     exit_days, 1e-12);
                            std::optional<qizheng::western::
                                              VoidOfCourseAspect>
                                expected;
                            double best_days = exit_days;
                            const std::size_t count =
                                scope ==
                                        VoidOfCourseScope::
                                            Traditional
                                    ? 6
                                    : kBodies.size();
                            for (std::size_t index = 0;
                                 index < count; ++index) {
                                const auto* position =
                                    find_body(kBodies[index]);
                                if (position == nullptr) {
                                    ok = false;
                                    continue;
                                }
                                const double relative_speed =
                                    position
                                        ->longitude_speed_deg_per_day -
                                    moon_speed;
                                if (std::abs(relative_speed) <=
                                    1e-12) {
                                    continue;
                                }
                                const double delta0 =
                                    normalize_degrees(
                                        position->ecliptic
                                            .longitude_deg -
                                        moon_longitude);
                                for (const double target :
                                     kTargets) {
                                    const double offset =
                                        normalize_degrees(
                                            target - delta0);
                                    double days = 0.0;
                                    if (offset < 1e-12) {
                                        days =
                                            360.0 /
                                            std::abs(
                                                relative_speed);
                                    } else if (
                                        relative_speed > 0.0) {
                                        days =
                                            offset /
                                            relative_speed;
                                    } else {
                                        days =
                                            (offset - 360.0) /
                                            relative_speed;
                                    }
                                    if (!(days > 0.0) ||
                                        days >= exit_days) {
                                        continue;
                                    }
                                    if (!expected ||
                                        days <
                                            best_days - 1e-12) {
                                        best_days = days;
                                        expected =
                                            qizheng::western::
                                                VoidOfCourseAspect{
                                                    kBodies[index],
                                                    kind_for(target),
                                                    target,
                                                    days};
                                    }
                                }
                            }
                            if (expected) {
                                ok = ok &&
                                     !result->void_of_course &&
                                     result->next_aspect &&
                                     result->next_aspect
                                             ->body ==
                                         expected->body &&
                                     result->next_aspect
                                             ->kind ==
                                         expected->kind &&
                                     near(
                                         result->next_aspect
                                             ->target_separation_deg,
                                         expected
                                             ->target_separation_deg,
                                         1e-9) &&
                                     near(
                                         result->next_aspect
                                             ->days_from_chart,
                                         expected
                                             ->days_from_chart,
                                         1e-9);
                                const auto* body =
                                    find_body(
                                        result->next_aspect
                                            ->body);
                                if (body == nullptr) {
                                    ok = false;
                                } else {
                                    const double t =
                                        result->next_aspect
                                            ->days_from_chart;
                                    const double separation =
                                        normalize_degrees(
                                            body->ecliptic
                                                    .longitude_deg +
                                            body
                                                    ->longitude_speed_deg_per_day *
                                                t -
                                            (moon_longitude +
                                             moon_speed * t));
                                    ok = ok &&
                                         std::abs(std::remainder(
                                             separation -
                                                 result
                                                     ->next_aspect
                                                     ->target_separation_deg,
                                             360.0)) <= 1e-8;
                                }
                            } else {
                                ok = ok &&
                                     result->void_of_course &&
                                     !result->next_aspect;
                            }
                            if (!ok) {
                                std::puts(
                                    "western void of course "
                                    "mismatch");
                                ++failures;
                            }
                        };
                    verify_scope(
                        VoidOfCourseScope::Traditional);
                    verify_scope(
                        VoidOfCourseScope::Modern);
                    const auto verify_lilly =
                        [&](const qizheng::western::Chart& chart,
                            VoidOfCourseScope scope,
                            const char* label) {
                            using qizheng::western::
                                VoidOfCourseAspect;
                            using qizheng::western::
                                VoidOfCourseModel;
                            using qizheng::western::
                                VoidOfCourseOptions;
                            const auto find_in =
                                [&chart](
                                    qizheng::Body wanted)
                                -> const qizheng::western::
                                    BodyPosition* {
                                    for (const auto& position :
                                         chart.bodies) {
                                        if (position.body ==
                                            wanted) {
                                            return &position;
                                        }
                                    }
                                    return nullptr;
                                };
                            const auto* moon =
                                find_in(qizheng::Body::Moon);
                            if (moon == nullptr) {
                                std::fprintf(
                                    stderr,
                                    "%s: missing Moon\n",
                                    label);
                                ++failures;
                                return;
                            }
                            const double moon_lon =
                                normalize_degrees(
                                    moon->ecliptic
                                        .longitude_deg);
                            const double moon_speed =
                                moon
                                    ->longitude_speed_deg_per_day;
                            const double in_sign =
                                std::fmod(moon_lon, 30.0);
                            const double exit_days =
                                (30.0 - in_sign) /
                                moon_speed;
                            const int moon_sign =
                                static_cast<int>(
                                    moon_lon / 30.0);
                            const bool mitigation =
                                moon_sign == 1 ||
                                moon_sign == 3 ||
                                moon_sign == 8 ||
                                moon_sign == 11;
                            const VoidOfCourseOptions options{
                                scope,
                                VoidOfCourseModel::LillyOrb};
                            const auto result =
                                qizheng::western::
                                    void_of_course_moon(
                                        chart, options);
                            if (!result) {
                                std::fprintf(
                                    stderr,
                                    "%s: %s\n", label,
                                    result.error().c_str());
                                ++failures;
                                return;
                            }
                            bool ok =
                                result->scope == scope &&
                                result->model ==
                                    VoidOfCourseModel::
                                        LillyOrb &&
                                result->sign_mitigation ==
                                    mitigation &&
                                near(
                                    result->moon_longitude_deg,
                                    moon_lon, 1e-12) &&
                                near(result->sign_exit_days,
                                     exit_days, 1e-12);
                            std::optional<VoidOfCourseAspect>
                                expected;
                            double best_days = exit_days;
                            bool expected_after_exit = false;
                            const std::size_t count =
                                scope ==
                                        VoidOfCourseScope::
                                            Traditional
                                    ? 6
                                    : kBodies.size();
                            for (std::size_t index = 0;
                                 index < count; ++index) {
                                const auto* position =
                                    find_in(kBodies[index]);
                                if (position == nullptr ||
                                    !std::isfinite(
                                        position->ecliptic
                                            .longitude_deg)) {
                                    ok = false;
                                    continue;
                                }
                                const double relative_speed =
                                    position
                                        ->longitude_speed_deg_per_day -
                                    moon_speed;
                                if (std::abs(relative_speed) <=
                                    1e-12) {
                                    continue;
                                }
                                const double delta0 =
                                    normalize_degrees(
                                        position->ecliptic
                                            .longitude_deg -
                                        moon_lon);
                                for (const double target :
                                     kTargets) {
                                    const double offset =
                                        normalize_degrees(
                                            target - delta0);
                                    double days = 0.0;
                                    if (offset < 1e-12) {
                                        days =
                                            360.0 /
                                            std::abs(
                                                relative_speed);
                                    } else if (
                                        relative_speed > 0.0) {
                                        days =
                                            offset /
                                            relative_speed;
                                    } else {
                                        days =
                                            (offset - 360.0) /
                                            relative_speed;
                                    }
                                    if (!(days > 0.0) ||
                                        days >= exit_days) {
                                        continue;
                                    }
                                    if (!expected ||
                                        days <
                                            best_days - 1e-12) {
                                        best_days = days;
                                        expected =
                                            VoidOfCourseAspect{
                                                kBodies[index],
                                                kind_for(target),
                                                target,
                                                days};
                                    }
                                }
                            }
                            if (!expected &&
                                in_sign >= 18.0) {
                                for (std::size_t index = 0;
                                     index < count; ++index) {
                                    const auto* position =
                                        find_in(
                                            kBodies[index]);
                                    if (position == nullptr ||
                                        !std::isfinite(
                                            position->ecliptic
                                                .longitude_deg)) {
                                        ok = false;
                                        continue;
                                    }
                                    const double target_lon =
                                        normalize_degrees(
                                            position
                                                ->ecliptic
                                                .longitude_deg);
                                    const int target_sign =
                                        static_cast<int>(
                                            target_lon /
                                            30.0);
                                    const double target_in_sign =
                                        target_lon -
                                        30.0 *
                                            static_cast<double>(
                                                target_sign);
                                    if (target_sign ==
                                            moon_sign ||
                                        !(target_in_sign <
                                          10.0)) {
                                        continue;
                                    }
                                    const double relative_speed =
                                        position
                                            ->longitude_speed_deg_per_day -
                                        moon_speed;
                                    if (std::abs(
                                            relative_speed) <=
                                        1e-12) {
                                        continue;
                                    }
                                    const double delta0 =
                                        normalize_degrees(
                                            target_lon -
                                            moon_lon);
                                    for (const double target :
                                         kTargets) {
                                        const double offset =
                                            normalize_degrees(
                                                target -
                                                delta0);
                                        if (offset < 1e-12) {
                                            continue;
                                        }
                                        double days = 0.0;
                                        double arc = 0.0;
                                        if (relative_speed >
                                            0.0) {
                                            days =
                                                offset /
                                                relative_speed;
                                            arc = offset;
                                        } else {
                                            days =
                                                (offset -
                                                 360.0) /
                                                relative_speed;
                                            arc =
                                                360.0 -
                                                offset;
                                        }
                                        if (!(days > 0.0) ||
                                            arc >
                                                12.5 +
                                                    1e-12) {
                                            continue;
                                        }
                                        if (!expected ||
                                            days <
                                                best_days -
                                                    1e-12) {
                                            best_days = days;
                                            expected =
                                                VoidOfCourseAspect{
                                                    kBodies
                                                        [index],
                                                    kind_for(
                                                        target),
                                                    target,
                                                    days};
                                            expected_after_exit =
                                                days >=
                                                exit_days -
                                                    1e-12;
                                        }
                                    }
                                }
                            }
                            if (expected) {
                                ok =
                                    ok &&
                                    !result->void_of_course &&
                                    result->next_aspect &&
                                    result->next_aspect
                                            ->body ==
                                        expected->body &&
                                    result->next_aspect
                                            ->kind ==
                                        expected->kind &&
                                    near(
                                        result->next_aspect
                                            ->target_separation_deg,
                                        expected
                                            ->target_separation_deg,
                                        1e-9) &&
                                    near(
                                        result->next_aspect
                                            ->days_from_chart,
                                        expected
                                            ->days_from_chart,
                                        1e-9) &&
                                    result
                                            ->next_aspect_after_sign_exit ==
                                        expected_after_exit;
                            } else {
                                ok =
                                    ok &&
                                    result->void_of_course &&
                                    !result->next_aspect &&
                                    !result
                                         ->next_aspect_after_sign_exit;
                            }
                            if (!ok) {
                                std::fprintf(
                                    stderr,
                                    "%s: lilly mismatch\n",
                                    label);
                                ++failures;
                            }
                        };
                    verify_lilly(
                        *natal,
                        VoidOfCourseScope::Traditional,
                        "western void of course lilly traditional");
                    verify_lilly(
                        *natal,
                        VoidOfCourseScope::Modern,
                        "western void of course lilly modern");
                    auto lilly_cancer = *natal;
                    for (auto& position :
                         lilly_cancer.bodies) {
                        if (position.body ==
                            qizheng::Body::Moon) {
                            position.ecliptic
                                .longitude_deg = 117.0;
                            break;
                        }
                    }
                    verify_lilly(
                        lilly_cancer,
                        VoidOfCourseScope::Traditional,
                        "western void of course lilly cancer");
                }
                {
                    using qizheng::western::ChartSect;
                    using qizheng::western::ClassicalRuler;
                    using qizheng::western::SectMembership;
                    using qizheng::western::SectStatus;
                    constexpr std::array<qizheng::Body, 7>
                        kBodies = {
                            qizheng::Body::Sun,
                            qizheng::Body::Moon,
                            qizheng::Body::Mercury,
                            qizheng::Body::Venus,
                            qizheng::Body::Mars,
                            qizheng::Body::Jupiter,
                            qizheng::Body::Saturn};
                    constexpr std::array<ClassicalRuler, 7>
                        kRulers = {
                            ClassicalRuler::Sun,
                            ClassicalRuler::Moon,
                            ClassicalRuler::Mercury,
                            ClassicalRuler::Venus,
                            ClassicalRuler::Mars,
                            ClassicalRuler::Jupiter,
                            ClassicalRuler::Saturn};
                    constexpr std::array<std::uint8_t, 7>
                        kJoyHouses = {
                            9, 3, 1, 5, 6, 11, 12};
                    constexpr std::array<SectMembership, 7>
                        kMemberships = {
                            SectMembership::Diurnal,
                            SectMembership::Nocturnal,
                            SectMembership::Common,
                            SectMembership::Nocturnal,
                            SectMembership::Nocturnal,
                            SectMembership::Diurnal,
                            SectMembership::Diurnal};
                    const auto find_body =
                        [&](qizheng::Body wanted)
                        -> const qizheng::western::
                            BodyPosition* {
                        for (const auto& position :
                             natal->bodies) {
                            if (position.body == wanted) {
                                return &position;
                            }
                        }
                        return nullptr;
                    };
                    const auto joys =
                        qizheng::western::planetary_joys(
                            *natal);
                    if (!joys) {
                        std::fprintf(
                            stderr,
                            "western planetary joys: %s\n",
                            joys.error().c_str());
                        ++failures;
                    } else {
                        bool joys_ok = true;
                        for (std::size_t index = 0;
                             index < kBodies.size();
                             ++index) {
                            const auto* body =
                                find_body(kBodies[index]);
                            if (body == nullptr) {
                                joys_ok = false;
                                continue;
                            }
                            const auto house =
                                qizheng::western::
                                    house_of_longitude(
                                        natal->houses,
                                        body->ecliptic
                                            .longitude_deg);
                            if (!house) {
                                joys_ok = false;
                                continue;
                            }
                            const auto& row =
                                joys->bodies[index];
                            if (row.ruler != kRulers[index] ||
                                row.joy_house !=
                                    kJoyHouses[index] ||
                                row.actual_house != *house ||
                                row.in_joy !=
                                    (*house ==
                                     kJoyHouses[index])) {
                                joys_ok = false;
                            }
                        }
                        if (!joys_ok) {
                            std::puts(
                                "western planetary joys mismatch");
                            ++failures;
                        }
                    }
                    const auto sects =
                        qizheng::western::planetary_sects(
                            *natal);
                    if (!sects) {
                        std::fprintf(
                            stderr,
                            "western planetary sects: %s\n",
                            sects.error().c_str());
                        ++failures;
                    } else {
                        bool sects_ok = true;
                        const auto dignities =
                            qizheng::western::
                                classical_dignities(*natal);
                        if (dignities) {
                            sects_ok =
                                sects_ok &&
                                sects->sect ==
                                    (dignities->day_chart
                                         ? ChartSect::Day
                                         : ChartSect::Night);
                        }
                        for (std::size_t index = 0;
                             index < kRulers.size();
                             ++index) {
                            const bool day =
                                sects->sect ==
                                ChartSect::Day;
                            const bool in_sect =
                                day
                                    ? kMemberships[index] ==
                                          SectMembership::Diurnal
                                    : kMemberships[index] ==
                                          SectMembership::Nocturnal;
                            const SectStatus expected_status =
                                kMemberships[index] ==
                                        SectMembership::Common
                                    ? SectStatus::Common
                                    : (in_sect
                                           ? SectStatus::InSect
                                           : SectStatus::
                                                 OutOfSect);
                            if (sects->bodies[index]
                                        .ruler !=
                                    kRulers[index] ||
                                sects->bodies[index]
                                        .membership !=
                                    kMemberships[index] ||
                                sects->bodies[index]
                                        .status !=
                                    expected_status) {
                                sects_ok = false;
                            }
                        }
                        if (!sects_ok) {
                            std::puts(
                                "western planetary sects mismatch");
                            ++failures;
                        }
                    }
                    const auto hayz =
                        qizheng::western::planetary_hayz(
                            *natal);
                    const auto local_space =
                        qizheng::western::
                            local_space_lines(*natal);
                    if (!hayz) {
                        std::fprintf(
                            stderr,
                            "western planetary hayz: %s\n",
                            hayz.error().c_str());
                        ++failures;
                    } else if (!sects || !local_space) {
                        std::puts(
                            "western planetary hayz cross-check "
                            "inputs failed");
                        ++failures;
                    } else {
                        bool hayz_ok =
                            hayz->sect == sects->sect &&
                            local_space->lines.size() ==
                                qizheng::western::kBodyCount;
                        constexpr std::array<
                            qizheng::western::PlanetaryGender, 7>
                            kHayzGenders = {
                                qizheng::western::PlanetaryGender::
                                    Masculine,
                                qizheng::western::PlanetaryGender::
                                    Feminine,
                                qizheng::western::PlanetaryGender::
                                    Neutral,
                                qizheng::western::PlanetaryGender::
                                    Feminine,
                                qizheng::western::PlanetaryGender::
                                    Masculine,
                                qizheng::western::PlanetaryGender::
                                    Masculine,
                                qizheng::western::PlanetaryGender::
                                    Masculine};
                        for (std::size_t index = 0;
                             index < kBodies.size();
                             ++index) {
                            const auto* body =
                                find_body(kBodies[index]);
                            if (body == nullptr) {
                                hayz_ok = false;
                                continue;
                            }
                            const auto zodiac =
                                qizheng::western::zodiac_position(
                                    body->ecliptic
                                        .longitude_deg);
                            const double altitude =
                                local_space->lines[index]
                                    .altitude_deg;
                            const bool above =
                                altitude > 0.0;
                            const bool day =
                                hayz->sect ==
                                ChartSect::Day;
                            const bool day_planet =
                                kMemberships[index] ==
                                SectMembership::Diurnal;
                            const bool preferred_above =
                                day == day_planet;
                            const bool halb =
                                kMemberships[index] !=
                                    SectMembership::Common &&
                                above == preferred_above;
                            const bool masculine =
                                zodiac &&
                                static_cast<std::size_t>(
                                    zodiac->sign) %
                                        2 ==
                                    0;
                            bool gender_matches = false;
                            if (kHayzGenders[index] ==
                                qizheng::western::
                                    PlanetaryGender::
                                        Masculine) {
                                gender_matches = masculine;
                            } else if (
                                kHayzGenders[index] ==
                                qizheng::western::
                                    PlanetaryGender::
                                        Feminine) {
                                gender_matches = !masculine;
                            }
                            const auto& row =
                                hayz->bodies[index];
                            if (row.ruler !=
                                    kRulers[index] ||
                                row.membership !=
                                    kMemberships[index] ||
                                row.gender !=
                                    kHayzGenders[index] ||
                                !zodiac ||
                                row.sign != zodiac->sign ||
                                !near(row.altitude_deg,
                                      altitude, 1e-9) ||
                                row.above_horizon !=
                                    above ||
                                row.halb != halb ||
                                row.hayz !=
                                    (halb && gender_matches)) {
                                hayz_ok = false;
                            }
                        }
                        if (!hayz_ok) {
                            std::puts(
                                "western planetary hayz mismatch");
                            ++failures;
                        }
                    }
                }
                {
                    using qizheng::western::
                        PlanetaryPhaseKind;
                    const auto phases =
                        qizheng::western::planetary_phases(
                            *natal);
                    if (!phases) {
                        std::fprintf(
                            stderr,
                            "western planetary phases: %s\n",
                            phases.error().c_str());
                        ++failures;
                    } else {
                        constexpr std::array<
                            qizheng::Body, 5>
                            kPhaseBodies = {
                                qizheng::Body::Mercury,
                                qizheng::Body::Venus,
                                qizheng::Body::Mars,
                                qizheng::Body::Jupiter,
                                qizheng::Body::Saturn};
                        const auto find_phase_body =
                            [&](qizheng::Body wanted)
                            -> const qizheng::western::
                                BodyPosition* {
                            for (const auto& position :
                                 natal->bodies) {
                                if (position.body ==
                                    wanted) {
                                    return &position;
                                }
                            }
                            return nullptr;
                        };
                        const auto* sun =
                            find_phase_body(
                                qizheng::Body::Sun);
                        bool phases_ok =
                            phases->bodies.size() ==
                                kPhaseBodies.size() &&
                            sun != nullptr;
                        if (sun != nullptr) {
                            const auto normalize_phase =
                                [](double value) {
                                    double normalized =
                                        std::fmod(
                                            value, 360.0);
                                    if (normalized < 0.0) {
                                        normalized +=
                                            360.0;
                                    }
                                    return normalized;
                                };
                            const double sun_longitude =
                                normalize_phase(
                                    sun->ecliptic
                                        .longitude_deg);
                            phases_ok =
                                phases_ok &&
                                near(phases
                                         ->sun_longitude_deg,
                                     sun_longitude,
                                     1e-12);
                            for (std::size_t index = 0;
                                 index <
                                 kPhaseBodies.size();
                                 ++index) {
                                const auto* body =
                                    find_phase_body(
                                        kPhaseBodies[index]);
                                if (body == nullptr) {
                                    phases_ok = false;
                                    continue;
                                }
                                const double body_longitude =
                                    normalize_phase(
                                        body->ecliptic
                                            .longitude_deg);
                                const double forward =
                                    normalize_phase(
                                        sun_longitude -
                                        body_longitude);
                                PlanetaryPhaseKind
                                    expected =
                                        PlanetaryPhaseKind::
                                            Undetermined;
                                if (forward > 1e-12 &&
                                    forward <
                                        180.0 - 1e-12) {
                                    expected =
                                        PlanetaryPhaseKind::
                                            Oriental;
                                } else if (
                                    forward >
                                        180.0 + 1e-12 &&
                                    forward <
                                        360.0 - 1e-12) {
                                    expected =
                                        PlanetaryPhaseKind::
                                            Occidental;
                                }
                                const auto& row =
                                    phases->bodies[index];
                                if (row.body !=
                                        kPhaseBodies[index] ||
                                    row.kind != expected ||
                                    !near(row.longitude_deg,
                                          body_longitude,
                                          1e-12) ||
                                    !near(row
                                              .forward_separation_deg,
                                          forward, 1e-9)) {
                                    phases_ok = false;
                                }
                            }
                        }
                        if (!phases_ok) {
                            std::puts(
                                "western planetary phases "
                                "mismatch");
                            ++failures;
                        }
                    }
                }
                {
                    using qizheng::western::
                        AccidentalDignityKind;
                    using qizheng::western::
                        ClassicalRuler;
                    qizheng::western::
                        AccidentalDignityOptions base_options;
                    base_options.include_aspects = false;
                    base_options.include_besiegement = false;
                    const auto accidental =
                        qizheng::western::
                            accidental_dignities(
                                *natal, base_options);
                    if (!accidental) {
                        std::fprintf(
                            stderr,
                            "western accidental dignities: "
                            "%s\n",
                            accidental.error().c_str());
                        ++failures;
                    } else {
                        constexpr std::array<
                            qizheng::Body, 7>
                            kAccidentalBodies = {
                                qizheng::Body::Sun,
                                qizheng::Body::Moon,
                                qizheng::Body::Mercury,
                                qizheng::Body::Venus,
                                qizheng::Body::Mars,
                                qizheng::Body::Jupiter,
                                qizheng::Body::Saturn};
                        const auto find_accidental_body =
                            [&](qizheng::Body wanted)
                            -> const qizheng::western::
                                BodyPosition* {
                            for (const auto& position :
                                 natal->bodies) {
                                if (position.body ==
                                    wanted) {
                                    return &position;
                                }
                            }
                            return nullptr;
                        };
                        std::array<
                            const qizheng::western::
                                BodyPosition*,
                            7>
                            positions{};
                        bool accidental_ok = true;
                        for (std::size_t index = 0;
                             index <
                             kAccidentalBodies.size();
                             ++index) {
                            positions[index] =
                                find_accidental_body(
                                    kAccidentalBodies[index]);
                            if (positions[index] ==
                                nullptr) {
                                accidental_ok = false;
                            }
                        }
                        const auto solar =
                            qizheng::western::
                                solar_proximities(*natal);
                        const auto phases =
                            qizheng::western::
                                planetary_phases(*natal);
                        if (!solar || !phases) {
                            accidental_ok = false;
                        }
                        if (accidental_ok) {
                            constexpr std::array<double, 7>
                                kMeanMotion = {
                                    (59.0 + 8.0 / 60.0) /
                                        60.0,
                                    13.0 + 10.0 / 60.0 +
                                        36.0 / 3600.0,
                                    (59.0 + 8.0 / 60.0) /
                                        60.0,
                                    (59.0 + 8.0 / 60.0) /
                                        60.0,
                                    (31.0 + 27.0 / 60.0) /
                                        60.0,
                                    (4.0 + 59.0 / 60.0) /
                                        60.0,
                                    (2.0 + 1.0 / 60.0) /
                                        60.0};
                            const auto normalize_value =
                                [](double value) {
                                    double normalized =
                                        std::fmod(value,
                                                  360.0);
                                    if (normalized < 0.0) {
                                        normalized += 360.0;
                                    }
                                    return normalized;
                                };
                            const double sun_longitude =
                                normalize_value(
                                    positions[0]
                                        ->ecliptic
                                        .longitude_deg);
                            for (std::size_t index = 0;
                                 index <
                                 kAccidentalBodies.size();
                                 ++index) {
                                const auto* position =
                                    positions[index];
                                const auto house =
                                    qizheng::western::
                                        house_of_longitude(
                                            natal->houses,
                                            position
                                                ->ecliptic
                                                .longitude_deg);
                                if (!house) {
                                    accidental_ok = false;
                                    break;
                                }
                                std::vector<std::pair<
                                    AccidentalDignityKind,
                                    int>>
                                    expected;
                                int house_score = 0;
                                switch (*house) {
                                    case 1:
                                    case 10:
                                        house_score = 5;
                                        break;
                                    case 4:
                                    case 7:
                                    case 11:
                                        house_score = 4;
                                        break;
                                    case 2:
                                    case 5:
                                        house_score = 3;
                                        break;
                                    case 9:
                                        house_score = 2;
                                        break;
                                    case 3:
                                        house_score = 1;
                                        break;
                                    case 6:
                                    case 8:
                                        house_score = -2;
                                        break;
                                    case 12:
                                        house_score = -5;
                                        break;
                                }
                                expected.push_back(
                                    {AccidentalDignityKind::
                                         House,
                                     house_score});
                                const double speed =
                                    position
                                        ->longitude_speed_deg_per_day;
                                if (index != 0 &&
                                    index != 1) {
                                    if (speed > 0.0) {
                                        expected.push_back(
                                            {AccidentalDignityKind::
                                                 DirectMotion,
                                             4});
                                    } else if (
                                        speed < 0.0) {
                                        expected.push_back(
                                            {AccidentalDignityKind::
                                                 RetrogradeMotion,
                                             -5});
                                    }
                                }
                                if (speed >
                                    kMeanMotion[index]) {
                                    expected.push_back(
                                        {AccidentalDignityKind::
                                             SwiftMotion,
                                         2});
                                } else if (
                                    speed <
                                    kMeanMotion[index]) {
                                    expected.push_back(
                                        {AccidentalDignityKind::
                                             SlowMotion,
                                         -2});
                                }
                                if (index != 0) {
                                    const qizheng::western::
                                        SolarProximity*
                                        proximity = nullptr;
                                    for (const auto& item :
                                         solar->bodies) {
                                        if (item.body ==
                                            kAccidentalBodies
                                                [index]) {
                                            proximity =
                                                &item;
                                        }
                                    }
                                    if (proximity ==
                                        nullptr) {
                                        accidental_ok = false;
                                        break;
                                    }
                                    using Kind =
                                        qizheng::western::
                                            SolarProximityKind;
                                    if (proximity->kind ==
                                        Kind::Cazimi) {
                                        expected.push_back(
                                            {AccidentalDignityKind::
                                                 Cazimi,
                                             5});
                                    } else if (
                                        proximity->kind ==
                                        Kind::Combust) {
                                        expected.push_back(
                                            {AccidentalDignityKind::
                                                 Combust,
                                             -5});
                                    } else if (
                                        proximity->kind ==
                                        Kind::UnderBeams) {
                                        expected.push_back(
                                            {AccidentalDignityKind::
                                                 UnderBeams,
                                             -4});
                                    } else {
                                        expected.push_back(
                                            {AccidentalDignityKind::
                                                 FreeFromSun,
                                             5});
                                    }
                                }
                                if (index == 1) {
                                    const double forward =
                                        normalize_value(
                                            normalize_value(
                                                position
                                                    ->ecliptic
                                                    .longitude_deg) -
                                            sun_longitude);
                                    if (forward > 1e-12 &&
                                        forward <
                                            180.0 - 1e-12) {
                                        expected.push_back(
                                            {AccidentalDignityKind::
                                                 MoonWaxing,
                                             2});
                                    } else if (
                                        forward >
                                            180.0 + 1e-12 &&
                                        forward <
                                            360.0 - 1e-12) {
                                        expected.push_back(
                                            {AccidentalDignityKind::
                                                 MoonWaning,
                                             -2});
                                    }
                                }
                                if (index >= 2) {
                                    const auto& phase =
                                        phases->bodies
                                            [index - 2];
                                    const bool superior =
                                        index >= 4;
                                    if (phase.kind ==
                                        qizheng::western::
                                            PlanetaryPhaseKind::
                                                Oriental) {
                                        expected.push_back(
                                            {superior
                                                 ? AccidentalDignityKind::
                                                       SuperiorOriental
                                                 : AccidentalDignityKind::
                                                       InferiorOriental,
                                             superior ? 2
                                                      : -2});
                                    } else if (
                                        phase.kind ==
                                        qizheng::western::
                                            PlanetaryPhaseKind::
                                                Occidental) {
                                        expected.push_back(
                                            {superior
                                                 ? AccidentalDignityKind::
                                                       SuperiorOccidental
                                                 : AccidentalDignityKind::
                                                       InferiorOccidental,
                                             superior ? -2
                                                      : 2});
                                    }
                                }
                                int total = 0;
                                for (const auto& item :
                                     expected) {
                                    total += item.second;
                                }
                                const auto& row =
                                    accidental->bodies
                                        [index];
                                if (row.ruler !=
                                        static_cast<
                                            ClassicalRuler>(
                                            index) ||
                                    row.house != *house ||
                                    row.total_score !=
                                        total ||
                                    row.components.size() !=
                                        expected.size()) {
                                    accidental_ok = false;
                                    break;
                                }
                                for (std::size_t component_index =
                                         0;
                                     component_index <
                                     expected.size();
                                     ++component_index) {
                                    if (row.components
                                                [component_index]
                                                    .kind !=
                                            expected
                                                [component_index]
                                                    .first ||
                                        row.components
                                                [component_index]
                                                    .weight !=
                                            expected
                                                [component_index]
                                                    .second) {
                                        accidental_ok = false;
                                        break;
                                    }
                                }
                                if (!accidental_ok) {
                                    break;
                                }
                            }
                        }
                        if (!accidental_ok) {
                            std::puts(
                                "western accidental "
                                "dignities mismatch");
                            ++failures;
                        }
                    }
                }
                {
                    using qizheng::western::
                        AccidentalDignityComponent;
                    using qizheng::western::
                        AccidentalDignityKind;
                    using qizheng::western::
                        ClassicalRuler;
                    constexpr std::array<qizheng::Body, 7>
                        kBodyOrder = {
                            qizheng::Body::Sun,
                            qizheng::Body::Moon,
                            qizheng::Body::Mercury,
                            qizheng::Body::Venus,
                            qizheng::Body::Mars,
                            qizheng::Body::Jupiter,
                            qizheng::Body::Saturn};
                    const auto locate =
                        [&](qizheng::Body wanted)
                        -> const qizheng::western::
                            BodyPosition* {
                        for (const auto& position :
                             natal->bodies) {
                            if (position.body == wanted) {
                                return &position;
                            }
                        }
                        return nullptr;
                    };
                    qizheng::western::
                        AccidentalDignityOptions base_options;
                    base_options.include_aspects = false;
                    base_options.include_besiegement = false;
                    const auto full =
                        qizheng::western::
                            accidental_dignities(*natal);
                    const auto base =
                        qizheng::western::
                            accidental_dignities(
                                *natal, base_options);
                    const auto besieged =
                        qizheng::western::
                            besiegements(*natal);
                    if (!full || !base || !besieged) {
                        std::fprintf(
                            stderr,
                            "western accidental extended: "
                            "%s / %s / %s\n",
                            full ? "ok"
                                 : full.error().c_str(),
                            base ? "ok"
                                 : base.error().c_str(),
                            besieged
                                ? "ok"
                                : besieged.error()
                                      .c_str());
                        ++failures;
                    } else {
                        bool extended_ok = true;
                        std::array<
                            const qizheng::western::
                                BodyPosition*,
                            7>
                            positions{};
                        for (std::size_t index = 0;
                             index < kBodyOrder.size();
                             ++index) {
                            positions[index] =
                                locate(kBodyOrder[index]);
                            if (positions[index] ==
                                nullptr) {
                                extended_ok = false;
                            }
                        }
                        if (extended_ok) {
                            constexpr std::array<
                                qizheng::Body, 2>
                                kBenefics = {
                                    qizheng::Body::Venus,
                                    qizheng::Body::Jupiter};
                            constexpr std::array<
                                qizheng::Body, 2>
                                kMalefics = {
                                    qizheng::Body::Mars,
                                    qizheng::Body::Saturn};
                            for (std::size_t index = 0;
                                 index <
                                 kBodyOrder.size();
                                 ++index) {
                                std::vector<
                                    AccidentalDignityComponent>
                                    expected =
                                        base->bodies[index]
                                            .components;
                                const auto is_partile =
                                    [&](qizheng::Body
                                            witness_body,
                                        double exact_angle) {
                                        for (std::size_t
                                                 witness_index = 0;
                                             witness_index <
                                             kBodyOrder.size();
                                             ++witness_index) {
                                            if (kBodyOrder
                                                    [witness_index] !=
                                                witness_body) {
                                                continue;
                                            }
                                            const double
                                                separation =
                                                    std::abs(
                                                        std::remainder(
                                                            positions
                                                                    [index]
                                                                        ->ecliptic
                                                                        .longitude_deg -
                                                                positions
                                                                    [witness_index]
                                                                        ->ecliptic
                                                                        .longitude_deg,
                                                            360.0));
                                            return std::abs(
                                                       separation -
                                                       exact_angle) <
                                                   1.0;
                                        }
                                        return false;
                                    };
                                const qizheng::Body self =
                                    kBodyOrder[index];
                                for (const qizheng::Body
                                         witness :
                                     kBenefics) {
                                    if (witness != self &&
                                        is_partile(witness,
                                                   0.0)) {
                                        expected.push_back(
                                            {AccidentalDignityKind::
                                                 BeneficConjunction,
                                             5, witness});
                                    }
                                }
                                for (const qizheng::Body
                                         witness :
                                     kBenefics) {
                                    if (witness != self &&
                                        is_partile(witness,
                                                   120.0)) {
                                        expected.push_back(
                                            {AccidentalDignityKind::
                                                 BeneficTrine,
                                             4, witness});
                                    }
                                }
                                for (const qizheng::Body
                                         witness :
                                     kBenefics) {
                                    if (witness != self &&
                                        is_partile(witness,
                                                   60.0)) {
                                        expected.push_back(
                                            {AccidentalDignityKind::
                                                 BeneficSextile,
                                             3, witness});
                                    }
                                }
                                for (const qizheng::Body
                                         witness :
                                     kMalefics) {
                                    if (witness != self &&
                                        is_partile(witness,
                                                   0.0)) {
                                        expected.push_back(
                                            {AccidentalDignityKind::
                                                 MaleficConjunction,
                                             -5, witness});
                                    }
                                }
                                for (const qizheng::Body
                                         witness :
                                     kMalefics) {
                                    if (witness != self &&
                                        is_partile(witness,
                                                   180.0)) {
                                        expected.push_back(
                                            {AccidentalDignityKind::
                                                 MaleficOpposition,
                                             -4, witness});
                                    }
                                }
                                for (const qizheng::Body
                                         witness :
                                     kMalefics) {
                                    if (witness != self &&
                                        is_partile(witness,
                                                   90.0)) {
                                        expected.push_back(
                                            {AccidentalDignityKind::
                                                 MaleficSquare,
                                             -3, witness});
                                    }
                                }
                                bool is_besieged = false;
                                for (const auto& item :
                                     *besieged) {
                                    if (item.target ==
                                        self) {
                                        is_besieged = true;
                                    }
                                }
                                if (is_besieged) {
                                    expected.push_back(
                                        {AccidentalDignityKind::
                                             Besieged,
                                         -5,
                                         std::nullopt});
                                }
                                int total = 0;
                                for (const auto& item :
                                     expected) {
                                    total += item.weight;
                                }
                                const auto& row =
                                    full->bodies[index];
                                if (row.ruler !=
                                        static_cast<
                                            ClassicalRuler>(
                                            index) ||
                                    row.total_score !=
                                        total ||
                                    row.components.size() !=
                                        expected.size()) {
                                    extended_ok = false;
                                    break;
                                }
                                for (std::size_t
                                         component_index = 0;
                                     component_index <
                                     expected.size();
                                     ++component_index) {
                                    if (row.components
                                                [component_index]
                                                    .kind !=
                                            expected
                                                [component_index]
                                                    .kind ||
                                        row.components
                                                [component_index]
                                                    .weight !=
                                            expected
                                                [component_index]
                                                    .weight ||
                                        row.components
                                                [component_index]
                                                    .witness !=
                                            expected
                                                [component_index]
                                                    .witness) {
                                        extended_ok = false;
                                        break;
                                    }
                                }
                                if (!extended_ok) {
                                    break;
                                }
                            }
                        }
                        if (!extended_ok) {
                            std::puts(
                                "western accidental "
                                "extended mismatch");
                            ++failures;
                        }
                    }
                }
                {
                    using qizheng::western::
                        ClassicalRuler;
                    using qizheng::western::
                        ReceptionDignity;
                    constexpr std::array<ClassicalRuler, 7>
                        kRulers = {
                            ClassicalRuler::Sun,
                            ClassicalRuler::Moon,
                            ClassicalRuler::Mercury,
                            ClassicalRuler::Venus,
                            ClassicalRuler::Mars,
                            ClassicalRuler::Jupiter,
                            ClassicalRuler::Saturn};
                    const auto totals =
                        qizheng::western::
                            dignity_totals(*natal);
                    const auto essential =
                        qizheng::western::
                            dignity_scores(*natal);
                    const auto accidental =
                        qizheng::western::
                            accidental_dignities(*natal);
                    const auto reception_set =
                        qizheng::western::receptions(*natal);
                    qizheng::western::
                        DignityTotalOptions base_options;
                    base_options.include_mutual_reception =
                        false;
                    const auto no_mutual =
                        qizheng::western::
                            dignity_totals(*natal,
                                           base_options);
                    if (!totals || !essential ||
                        !accidental || !reception_set ||
                        !no_mutual) {
                        std::fprintf(
                            stderr,
                            "western dignity totals "
                            "inputs failed\n");
                        ++failures;
                    } else {
                        bool totals_ok = true;
                        for (std::size_t index = 0;
                             index < kRulers.size();
                             ++index) {
                            int expected_mutual = 0;
                            for (std::size_t first = 0;
                                 first < kRulers.size();
                                 ++first) {
                                for (std::size_t second =
                                         first + 1;
                                     second <
                                     kRulers.size();
                                     ++second) {
                                    for (const auto dignity :
                                         {ReceptionDignity::
                                              Domicile,
                                          ReceptionDignity::
                                              Exaltation}) {
                                        bool forward = false;
                                        bool reverse = false;
                                        for (const auto&
                                                 item :
                                             reception_set
                                                 ->receptions) {
                                            if (item.receiver ==
                                                    kRulers
                                                        [first] &&
                                                item.received ==
                                                    kRulers
                                                        [second] &&
                                                item.dignity ==
                                                    dignity) {
                                                forward =
                                                    true;
                                            }
                                            if (item.receiver ==
                                                    kRulers
                                                        [second] &&
                                                item.received ==
                                                    kRulers
                                                        [first] &&
                                                item.dignity ==
                                                    dignity) {
                                                reverse =
                                                    true;
                                            }
                                        }
                                        if (forward &&
                                            reverse &&
                                            (index ==
                                                 first ||
                                             index ==
                                                 second)) {
                                            expected_mutual +=
                                                dignity ==
                                                        ReceptionDignity::
                                                            Domicile
                                                    ? 5
                                                    : 4;
                                        }
                                    }
                                }
                            }
                            const auto& row =
                                totals->bodies[index];
                            if (row.ruler !=
                                    kRulers[index] ||
                                row.essential_score !=
                                    essential->bodies
                                        [index]
                                            .score ||
                                row.accidental_score !=
                                    accidental->bodies
                                        [index]
                                            .total_score ||
                                row.mutual_reception_score !=
                                    expected_mutual ||
                                row.total_score !=
                                    row.essential_score +
                                        row.mutual_reception_score +
                                        row.accidental_score ||
                                no_mutual->bodies[index]
                                        .mutual_reception_score !=
                                    0 ||
                                no_mutual->bodies[index]
                                        .total_score !=
                                    no_mutual->bodies[index]
                                            .essential_score +
                                        no_mutual->bodies[index]
                                            .accidental_score) {
                                totals_ok = false;
                            }
                        }
                        if (!totals_ok) {
                            std::puts(
                                "western dignity totals "
                                "mismatch");
                            ++failures;
                        }
                    }
                }
                {
                    using qizheng::western::ClassicalRuler;
                    using qizheng::western::DegreeAlmuten;
                    constexpr std::array<ClassicalRuler, 7>
                        kRulers = {
                            ClassicalRuler::Sun,
                            ClassicalRuler::Moon,
                            ClassicalRuler::Mercury,
                            ClassicalRuler::Venus,
                            ClassicalRuler::Mars,
                            ClassicalRuler::Jupiter,
                            ClassicalRuler::Saturn};
                    const auto same_degree =
                        [](const DegreeAlmuten& first,
                           const DegreeAlmuten& second) {
                            return first.longitude_deg ==
                                       second.longitude_deg &&
                                   first.day_chart ==
                                       second.day_chart &&
                                   first.zodiac.sign ==
                                       second.zodiac.sign &&
                                   first.zodiac
                                           .degree_in_sign ==
                                       second.zodiac
                                           .degree_in_sign &&
                                   first.scores ==
                                       second.scores &&
                                   first.almutens ==
                                       second.almutens;
                        };
                    const auto essential =
                        qizheng::western::dignity_scores(
                            *natal);
                    bool almutens_ok = essential.has_value();
                    if (almutens_ok) {
                        for (std::size_t index = 0;
                             index < kRulers.size();
                             ++index) {
                            const qizheng::western::
                                BodyPosition* body =
                                nullptr;
                            for (const auto& position :
                                 natal->bodies) {
                                if (position.body ==
                                    static_cast<
                                        qizheng::Body>(
                                        index)) {
                                    body = &position;
                                    break;
                                }
                            }
                            if (body == nullptr) {
                                almutens_ok = false;
                                break;
                            }
                            const auto degree =
                                qizheng::western::
                                    almuten_of_degree(
                                        *natal,
                                        body->ecliptic
                                            .longitude_deg);
                            if (!degree ||
                                degree->day_chart !=
                                    essential->day_chart ||
                                degree->scores[index] !=
                                    essential->bodies[index]
                                        .score) {
                                almutens_ok = false;
                                break;
                            }
                            int best =
                                degree->scores[0];
                            for (const int score :
                                 degree->scores) {
                                if (score > best) {
                                    best = score;
                                }
                            }
                            std::vector<ClassicalRuler>
                                expected;
                            for (std::size_t ruler_index =
                                     0;
                                 ruler_index <
                                 degree->scores.size();
                                 ++ruler_index) {
                                if (degree->scores
                                        [ruler_index] ==
                                    best) {
                                    expected.push_back(
                                        static_cast<
                                            ClassicalRuler>(
                                            ruler_index));
                                }
                            }
                            if (degree->almutens !=
                                expected) {
                                almutens_ok = false;
                                break;
                            }
                        }
                        const auto mc =
                            qizheng::western::
                                midheaven_almuten(*natal);
                        const auto mc_by_degree =
                            qizheng::western::
                                almuten_of_degree(
                                    *natal,
                                    natal->angles
                                        .midheaven_deg);
                        if (!mc || !mc_by_degree ||
                            mc->longitude_deg !=
                                natal->angles
                                    .midheaven_deg ||
                            !same_degree(*mc,
                                         *mc_by_degree)) {
                            almutens_ok = false;
                        }
                    }
                    if (almutens_ok) {
                        const auto houses =
                            qizheng::western::
                                house_almutens(*natal);
                        if (!houses ||
                            houses->day_chart !=
                                essential->day_chart) {
                            almutens_ok = false;
                        } else {
                            for (std::size_t index = 0;
                                 index <
                                 qizheng::western::
                                     kHouseCount;
                                 ++index) {
                                const auto degree =
                                    qizheng::western::
                                        almuten_of_degree(
                                            *natal,
                                            natal->houses
                                                .cusp_longitudes_deg
                                                    [index]);
                                if (!degree ||
                                    !same_degree(
                                        houses
                                            ->houses[index],
                                        *degree)) {
                                    almutens_ok = false;
                                    break;
                                }
                            }
                        }
                    }
                    if (!almutens_ok) {
                        std::puts(
                            "western degree and house "
                            "almutens mismatch");
                        ++failures;
                    }
                }
                {
                    using qizheng::Body;
                    using qizheng::western::AccidentalDignityKind;
                    using qizheng::western::ClassicalRuler;
                    using qizheng::western::EphemerisAccidentalDignityOptions;
                    using qizheng::western::EphemerisAccidentalDignitySet;
                    using qizheng::western::FixedStar;
                    using qizheng::western::NodeModel;
                    const auto normalize =
                        [](double value) {
                            double result =
                                std::fmod(value, 360.0);
                            if (result < 0.0) {
                                result += 360.0;
                            }
                            return result;
                        };
                    const auto separation =
                        [](double left, double right) {
                            return std::abs(std::remainder(
                                left - right, 360.0));
                        };
                    constexpr std::array<Body, 7>
                        kRulerBodies = {
                            Body::Sun, Body::Moon,
                            Body::Mercury, Body::Venus,
                            Body::Mars, Body::Jupiter,
                            Body::Saturn};
                    const auto set_longitude =
                        [](qizheng::western::Chart chart,
                           Body target, double longitude) {
                            for (auto& position :
                                 chart.bodies) {
                                if (position.body ==
                                    target) {
                                    position.ecliptic
                                        .longitude_deg =
                                        longitude;
                                    break;
                                }
                            }
                            return chart;
                        };
                    const auto has_kind =
                        [](const EphemerisAccidentalDignitySet&
                               set,
                           ClassicalRuler ruler,
                           AccidentalDignityKind kind) {
                            for (const auto& row :
                                 set.bodies) {
                                if (row.ruler != ruler) {
                                    continue;
                                }
                                for (const auto& component :
                                     row.components) {
                                    if (component.kind ==
                                        kind) {
                                        return true;
                                    }
                                }
                            }
                            return false;
                        };
                    const auto check_extension =
                        [&](const qizheng::western::Chart&
                                chart,
                            NodeModel model,
                            const EphemerisAccidentalDignityOptions&
                                options,
                            const char* label) {
                            const auto base =
                                qizheng::western::
                                    accidental_dignities(
                                        chart,
                                        options.accidental);
                            const auto extended =
                                qizheng::western::
                                    accidental_dignities_with_ephemeris(
                                        *ephemeris, chart,
                                        model, options);
                            if (!base || !extended) {
                                std::fprintf(
                                    stderr,
                                    "%s: %s\n", label,
                                    !base
                                        ? base.error()
                                              .c_str()
                                        : extended.error()
                                              .c_str());
                                ++failures;
                                return;
                            }
                            const auto lunar =
                                ephemeris->lunar_points(
                                    chart.request.jd_tdb);
                            const auto regulus =
                                qizheng::western::
                                    fixed_star_position(
                                        *ephemeris,
                                        FixedStar::Regulus,
                                        chart.request.jd_tdb);
                            const auto spica =
                                qizheng::western::
                                    fixed_star_position(
                                        *ephemeris,
                                        FixedStar::Spica,
                                        chart.request.jd_tdb);
                            const auto algol =
                                qizheng::western::
                                    fixed_star_position(
                                        *ephemeris,
                                        FixedStar::Algol,
                                        chart.request.jd_tdb);
                            if (!lunar || !regulus ||
                                !spica || !algol) {
                                std::fprintf(
                                    stderr,
                                    "%s: reference failed\n",
                                    label);
                                ++failures;
                                return;
                            }
                            const double north =
                                normalize(
                                    model ==
                                            NodeModel::
                                                TrueNode
                                        ? lunar->true_node_deg
                                        : lunar->mean_node_deg);
                            const double south =
                                normalize(north + 180.0);
                            const double regulus_lon =
                                normalize(
                                    regulus
                                        ->ecliptic_longitude_deg);
                            const double spica_lon =
                                normalize(
                                    spica
                                        ->ecliptic_longitude_deg);
                            const double algol_lon =
                                normalize(
                                    algol
                                        ->ecliptic_longitude_deg);
                            if (extended->node_model !=
                                    model ||
                                extended->options
                                        .node_orb_deg !=
                                    options.node_orb_deg ||
                                extended->options
                                        .regulus_orb_deg !=
                                    options
                                        .regulus_orb_deg ||
                                extended->options
                                        .spica_orb_deg !=
                                    options
                                        .spica_orb_deg ||
                                extended->options
                                        .algol_orb_deg !=
                                    options
                                        .algol_orb_deg ||
                                extended
                                        ->north_node_longitude_deg !=
                                    north ||
                                extended
                                        ->south_node_longitude_deg !=
                                    south ||
                                extended
                                        ->regulus_longitude_deg !=
                                    regulus_lon ||
                                extended
                                        ->spica_longitude_deg !=
                                    spica_lon ||
                                extended
                                        ->algol_longitude_deg !=
                                    algol_lon) {
                                std::fprintf(
                                    stderr,
                                    "%s: header mismatch\n",
                                    label);
                                ++failures;
                                return;
                            }
                            bool ok = true;
                            for (std::size_t index = 0;
                                 index <
                                 kRulerBodies.size();
                                 ++index) {
                                const auto& base_row =
                                    base->bodies[index];
                                const auto& ext_row =
                                    extended
                                        ->bodies[index];
                                if (ext_row.ruler !=
                                        base_row.ruler ||
                                    ext_row.components
                                            .size() <
                                        base_row
                                            .components
                                            .size()) {
                                    ok = false;
                                    break;
                                }
                                for (std::size_t j = 0;
                                     j <
                                     base_row.components
                                         .size();
                                     ++j) {
                                    if (ext_row
                                            .components[j]
                                            .kind !=
                                            base_row
                                                .components[j]
                                                .kind ||
                                        ext_row
                                                .components[j]
                                                .weight !=
                                            base_row
                                                .components[j]
                                                .weight ||
                                        ext_row
                                            .components[j]
                                            .witness !=
                                            base_row
                                                .components[j]
                                                .witness) {
                                        ok = false;
                                        break;
                                    }
                                }
                                if (!ok) {
                                    break;
                                }
                                double longitude =
                                    std::nan("");
                                for (const auto& position :
                                     chart.bodies) {
                                    if (position.body ==
                                        kRulerBodies
                                            [index]) {
                                        longitude =
                                            position
                                                .ecliptic
                                                .longitude_deg;
                                        break;
                                    }
                                }
                                if (!std::isfinite(
                                        longitude)) {
                                    ok = false;
                                    break;
                                }
                                longitude =
                                    normalize(longitude);
                                std::vector<std::pair<
                                    AccidentalDignityKind,
                                    int>>
                                    expected;
                                if (separation(
                                        longitude,
                                        north) <
                                    options
                                        .node_orb_deg) {
                                    expected.push_back(
                                        {AccidentalDignityKind::
                                             NorthNodeConjunction,
                                         4});
                                }
                                if (separation(
                                        longitude,
                                        south) <
                                    options
                                        .node_orb_deg) {
                                    expected.push_back(
                                        {AccidentalDignityKind::
                                             SouthNodeConjunction,
                                         -4});
                                }
                                if (separation(
                                        longitude,
                                        regulus_lon) <=
                                    options
                                        .regulus_orb_deg) {
                                    expected.push_back(
                                        {AccidentalDignityKind::
                                             RegulusConjunction,
                                         6});
                                }
                                if (separation(
                                        longitude,
                                        spica_lon) <=
                                    options
                                        .spica_orb_deg) {
                                    expected.push_back(
                                        {AccidentalDignityKind::
                                             SpicaConjunction,
                                         5});
                                }
                                if (separation(
                                        longitude,
                                        algol_lon) <=
                                    options
                                        .algol_orb_deg) {
                                    expected.push_back(
                                        {AccidentalDignityKind::
                                             AlgolConjunction,
                                         -5});
                                }
                                if (ext_row.components
                                        .size() !=
                                    base_row.components
                                            .size() +
                                        expected.size()) {
                                    ok = false;
                                    break;
                                }
                                int added = 0;
                                for (std::size_t j = 0;
                                     j < expected.size();
                                     ++j) {
                                    const auto& component =
                                        ext_row.components
                                            [base_row
                                                 .components
                                                 .size() +
                                             j];
                                    if (component.kind !=
                                            expected[j]
                                                .first ||
                                        component.weight !=
                                            expected[j]
                                                .second ||
                                        component.witness
                                            .has_value()) {
                                        ok = false;
                                        break;
                                    }
                                    added +=
                                        expected[j].second;
                                }
                                if (!ok ||
                                    ext_row.total_score !=
                                        base_row
                                                .total_score +
                                            added) {
                                    ok = false;
                                    break;
                                }
                            }
                            if (!ok) {
                                std::fprintf(
                                    stderr,
                                    "%s: bodies mismatch\n",
                                    label);
                                ++failures;
                            }
                        };
                    const EphemerisAccidentalDignityOptions
                        defaults;
                    check_extension(
                        *natal, NodeModel::TrueNode,
                        defaults,
                        "ephemeris accidental natal");
                    const auto lunar =
                        ephemeris->lunar_points(
                            natal->request.jd_tdb);
                    const auto regulus =
                        qizheng::western::
                            fixed_star_position(
                                *ephemeris,
                                FixedStar::Regulus,
                                natal->request.jd_tdb);
                    const auto spica =
                        qizheng::western::
                            fixed_star_position(
                                *ephemeris, FixedStar::Spica,
                                natal->request.jd_tdb);
                    const auto algol =
                        qizheng::western::
                            fixed_star_position(
                                *ephemeris, FixedStar::Algol,
                                natal->request.jd_tdb);
                    if (!lunar || !regulus ||
                        !spica || !algol) {
                        std::puts(
                            "western ephemeris accidental "
                            "reference failed");
                        ++failures;
                    } else {
                        const double north =
                            normalize(
                                lunar->true_node_deg);
                        const double mean_node =
                            normalize(
                                lunar->mean_node_deg);
                        const double south =
                            normalize(north + 180.0);
                        const double regulus_lon =
                            normalize(
                                regulus
                                    ->ecliptic_longitude_deg);
                        const double spica_lon =
                            normalize(
                                spica
                                    ->ecliptic_longitude_deg);
                        const double algol_lon =
                            normalize(
                                algol
                                    ->ecliptic_longitude_deg);
                        const auto check_present =
                            [&](const qizheng::western::
                                    Chart& chart,
                                NodeModel model,
                                const EphemerisAccidentalDignityOptions&
                                    options,
                                ClassicalRuler ruler,
                                AccidentalDignityKind kind,
                                bool present,
                                const char* label) {
                                const auto result =
                                    qizheng::western::
                                        accidental_dignities_with_ephemeris(
                                            *ephemeris,
                                            chart, model,
                                            options);
                                if (!result ||
                                    has_kind(*result, ruler,
                                             kind) !=
                                        present) {
                                    std::fprintf(
                                        stderr,
                                        "%s: expected %s\n",
                                        label,
                                        present
                                            ? "present"
                                            : "absent");
                                    ++failures;
                                }
                            };
                        const auto north_hit =
                            set_longitude(
                                *natal, Body::Moon,
                                normalize(north + 0.5));
                        check_extension(
                            north_hit,
                            NodeModel::TrueNode,
                            defaults,
                            "ephemeris accidental north hit");
                        check_present(
                            north_hit,
                            NodeModel::TrueNode, defaults,
                            ClassicalRuler::Moon,
                            AccidentalDignityKind::
                                NorthNodeConjunction,
                            true, "north inside");
                        const auto north_edge =
                            set_longitude(
                                *natal, Body::Moon,
                                normalize(north + 1.0));
                        check_present(
                            north_edge,
                            NodeModel::TrueNode, defaults,
                            ClassicalRuler::Moon,
                            AccidentalDignityKind::
                                NorthNodeConjunction,
                            false, "north edge");
                        const auto south_hit =
                            set_longitude(
                                *natal, Body::Moon,
                                normalize(south + 0.5));
                        check_present(
                            south_hit,
                            NodeModel::TrueNode, defaults,
                            ClassicalRuler::Moon,
                            AccidentalDignityKind::
                                SouthNodeConjunction,
                            true, "south inside");
                        const auto regulus_hit =
                            set_longitude(
                                *natal, Body::Moon,
                                normalize(
                                    regulus_lon + 6.0));
                        check_extension(
                            regulus_hit,
                            NodeModel::TrueNode,
                            defaults,
                            "ephemeris accidental regulus hit");
                        check_present(
                            regulus_hit,
                            NodeModel::TrueNode, defaults,
                            ClassicalRuler::Moon,
                            AccidentalDignityKind::
                                RegulusConjunction,
                            true, "regulus edge");
                        const auto regulus_out =
                            set_longitude(
                                *natal, Body::Moon,
                                normalize(
                                    regulus_lon + 6.001));
                        check_present(
                            regulus_out,
                            NodeModel::TrueNode, defaults,
                            ClassicalRuler::Moon,
                            AccidentalDignityKind::
                                RegulusConjunction,
                            false, "regulus outside");
                        const auto spica_hit =
                            set_longitude(
                                *natal, Body::Moon,
                                normalize(
                                    spica_lon + 5.0));
                        check_present(
                            spica_hit,
                            NodeModel::TrueNode, defaults,
                            ClassicalRuler::Moon,
                            AccidentalDignityKind::
                                SpicaConjunction,
                            true, "spica edge");
                        const auto spica_out =
                            set_longitude(
                                *natal, Body::Moon,
                                normalize(
                                    spica_lon + 5.001));
                        check_present(
                            spica_out,
                            NodeModel::TrueNode, defaults,
                            ClassicalRuler::Moon,
                            AccidentalDignityKind::
                                SpicaConjunction,
                            false, "spica outside");
                        const auto algol_hit =
                            set_longitude(
                                *natal, Body::Moon,
                                normalize(
                                    algol_lon + 5.0));
                        check_present(
                            algol_hit,
                            NodeModel::TrueNode, defaults,
                            ClassicalRuler::Moon,
                            AccidentalDignityKind::
                                AlgolConjunction,
                            true, "algol edge");
                        const auto algol_out =
                            set_longitude(
                                *natal, Body::Moon,
                                normalize(
                                    algol_lon + 5.001));
                        check_present(
                            algol_out,
                            NodeModel::TrueNode, defaults,
                            ClassicalRuler::Moon,
                            AccidentalDignityKind::
                                AlgolConjunction,
                            false, "algol outside");
                        EphemerisAccidentalDignityOptions
                            small_regulus;
                        small_regulus.regulus_orb_deg =
                            0.5;
                        const auto small_regulus_in =
                            set_longitude(
                                *natal, Body::Moon,
                                normalize(
                                    regulus_lon + 0.4));
                        check_present(
                            small_regulus_in,
                            NodeModel::TrueNode,
                            small_regulus,
                            ClassicalRuler::Moon,
                            AccidentalDignityKind::
                                RegulusConjunction,
                            true,
                            "regulus custom inside");
                        check_extension(
                            small_regulus_in,
                            NodeModel::TrueNode,
                            small_regulus,
                            "ephemeris accidental custom regulus");
                        const auto small_regulus_out =
                            set_longitude(
                                *natal, Body::Moon,
                                normalize(
                                    regulus_lon + 0.6));
                        check_present(
                            small_regulus_out,
                            NodeModel::TrueNode,
                            small_regulus,
                            ClassicalRuler::Moon,
                            AccidentalDignityKind::
                                RegulusConjunction,
                            false,
                            "regulus custom outside");
                        EphemerisAccidentalDignityOptions
                            small_node;
                        small_node.node_orb_deg = 0.5;
                        const auto small_node_in =
                            set_longitude(
                                *natal, Body::Moon,
                                normalize(north + 0.4));
                        check_present(
                            small_node_in,
                            NodeModel::TrueNode,
                            small_node,
                            ClassicalRuler::Moon,
                            AccidentalDignityKind::
                                NorthNodeConjunction,
                            true,
                            "node custom inside");
                        const auto small_node_out =
                            set_longitude(
                                *natal, Body::Moon,
                                normalize(north + 0.5));
                        check_present(
                            small_node_out,
                            NodeModel::TrueNode,
                            small_node,
                            ClassicalRuler::Moon,
                            AccidentalDignityKind::
                                NorthNodeConjunction,
                            false,
                            "node custom outside");
                        const auto mean_hit =
                            set_longitude(
                                *natal, Body::Moon,
                                normalize(
                                    mean_node + 0.5));
                        check_extension(
                            mean_hit,
                            NodeModel::MeanNode,
                            defaults,
                            "ephemeris accidental mean node");
                        check_present(
                            mean_hit,
                            NodeModel::MeanNode, defaults,
                            ClassicalRuler::Moon,
                            AccidentalDignityKind::
                                NorthNodeConjunction,
                            true, "mean node inside");
                        EphemerisAccidentalDignityOptions
                            wide_node;
                        wide_node.node_orb_deg = 179.0;
                        const auto multi =
                            set_longitude(
                                *natal, Body::Moon,
                                normalize(
                                    regulus_lon + 2.0));
                        check_extension(
                            multi,
                            NodeModel::TrueNode,
                            wide_node,
                            "ephemeris accidental multi");
                        check_present(
                            multi,
                            NodeModel::TrueNode,
                            wide_node,
                            ClassicalRuler::Moon,
                            AccidentalDignityKind::
                                RegulusConjunction,
                            true, "multi regulus");
                    }
                    {
                        EphemerisAccidentalDignityOptions bad;
                        bad.node_orb_deg = -0.01;
                        failures += expect_error(
                            "ephemeris accidental negative node orb",
                            qizheng::western::
                                accidental_dignities_with_ephemeris(
                                    *ephemeris, *natal,
                                    NodeModel::TrueNode,
                                    bad));
                        bad = {};
                        bad.regulus_orb_deg = 180.0;
                        failures += expect_error(
                            "ephemeris accidental regulus orb 180",
                            qizheng::western::
                                accidental_dignities_with_ephemeris(
                                    *ephemeris, *natal,
                                    NodeModel::TrueNode,
                                    bad));
                        bad = {};
                        bad.spica_orb_deg =
                            std::numeric_limits<
                                double>::infinity();
                        failures += expect_error(
                            "ephemeris accidental spica orb non-finite",
                            qizheng::western::
                                accidental_dignities_with_ephemeris(
                                    *ephemeris, *natal,
                                    NodeModel::TrueNode,
                                    bad));
                        bad = {};
                        bad.algol_orb_deg = std::nan("");
                        failures += expect_error(
                            "ephemeris accidental algol orb non-finite",
                            qizheng::western::
                                accidental_dignities_with_ephemeris(
                                    *ephemeris, *natal,
                                    NodeModel::TrueNode,
                                    bad));
                        failures += expect_error(
                            "ephemeris accidental invalid node model",
                            qizheng::western::
                                accidental_dignities_with_ephemeris(
                                    *ephemeris, *natal,
                                    static_cast<
                                        NodeModel>(99)));
                        auto bad_tdb = *natal;
                        bad_tdb.request.jd_tdb =
                            std::nan("");
                        failures += expect_error(
                            "ephemeris accidental non-finite tdb",
                            qizheng::western::
                                accidental_dignities_with_ephemeris(
                                    *ephemeris, bad_tdb,
                                    NodeModel::TrueNode));
                        auto missing = *natal;
                        missing.bodies[0].body =
                            Body::Moon;
                        failures += expect_error(
                            "ephemeris accidental missing sun",
                            qizheng::western::
                                accidental_dignities_with_ephemeris(
                                    *ephemeris, missing,
                                    NodeModel::TrueNode));
                        auto nonfinite = *natal;
                        nonfinite.bodies[1]
                            .ecliptic.longitude_deg =
                            std::nan("");
                        failures += expect_error(
                            "ephemeris accidental non-finite longitude",
                            qizheng::western::
                                accidental_dignities_with_ephemeris(
                                    *ephemeris, nonfinite,
                                    NodeModel::TrueNode));
                        FixedBodiesProvider failing;
                        failures += expect_error(
                            "ephemeris accidental lunar failure",
                            qizheng::western::
                                accidental_dignities_with_ephemeris(
                                    failing, *natal,
                                    NodeModel::TrueNode));
                        NodeDignityProvider node_failure;
                        node_failure.points.true_node_deg =
                            0.0;
                        failures += expect_error(
                            "ephemeris accidental star failure",
                            qizheng::western::
                                accidental_dignities_with_ephemeris(
                                    node_failure, *natal,
                                    NodeModel::TrueNode));
                        node_failure.points.true_node_deg =
                            std::nan("");
                        failures += expect_error(
                            "ephemeris accidental node non-finite",
                            qizheng::western::
                                accidental_dignities_with_ephemeris(
                                    node_failure, *natal,
                                    NodeModel::TrueNode));
                    }
                }
                {
                    using qizheng::western::
                        AccidentalDignityComponent;
                    using qizheng::western::
                        EphemerisAccidentalDignityOptions;
                    using qizheng::western::
                        EphemerisDignityTotalOptions;
                    using qizheng::western::NodeModel;
                    using qizheng::western::TriplicitySystem;
                    const auto same_components =
                        [](const std::vector<
                               AccidentalDignityComponent>&
                               left,
                           const std::vector<
                               AccidentalDignityComponent>&
                               right) {
                            if (left.size() != right.size()) {
                                return false;
                            }
                            for (std::size_t index = 0;
                                 index < left.size();
                                 ++index) {
                                if (left[index].kind !=
                                        right[index].kind ||
                                    left[index].weight !=
                                        right[index].weight ||
                                    left[index].witness !=
                                        right[index].witness) {
                                    return false;
                                }
                            }
                            return true;
                        };
                    const auto check_total =
                        [&](const qizheng::western::Chart&
                                chart,
                            NodeModel model,
                            const EphemerisDignityTotalOptions&
                                options,
                            const char* label) {
                            const auto totals =
                                qizheng::western::
                                    dignity_totals(
                                        chart,
                                        options.total);
                            EphemerisAccidentalDignityOptions
                                acc_options;
                            acc_options.accidental =
                                options.total.accidental;
                            acc_options.node_orb_deg =
                                options.node_orb_deg;
                            acc_options.regulus_orb_deg =
                                options.regulus_orb_deg;
                            acc_options.spica_orb_deg =
                                options.spica_orb_deg;
                            acc_options.algol_orb_deg =
                                options.algol_orb_deg;
                            const auto accidental =
                                qizheng::western::
                                    accidental_dignities_with_ephemeris(
                                        *ephemeris, chart,
                                        model, acc_options);
                            const auto combined =
                                qizheng::western::
                                    dignity_totals_with_ephemeris(
                                        *ephemeris, chart,
                                        model, options);
                            if (!totals || !accidental ||
                                !combined) {
                                std::fprintf(
                                    stderr, "%s: %s\n",
                                    label,
                                    !totals
                                        ? totals.error()
                                              .c_str()
                                        : !accidental
                                              ? accidental
                                                    .error()
                                                    .c_str()
                                              : combined
                                                    .error()
                                                    .c_str());
                                ++failures;
                                return;
                            }
                            bool ok =
                                combined->node_model ==
                                    model &&
                                combined->options
                                        .node_orb_deg ==
                                    options.node_orb_deg &&
                                combined->options
                                        .regulus_orb_deg ==
                                    options
                                        .regulus_orb_deg &&
                                combined->options
                                        .spica_orb_deg ==
                                    options
                                        .spica_orb_deg &&
                                combined->options
                                        .algol_orb_deg ==
                                    options
                                        .algol_orb_deg &&
                                combined->options.total
                                        .include_mutual_reception ==
                                    options.total
                                        .include_mutual_reception &&
                                combined->options.total
                                        .essential
                                        .triplicity_system ==
                                    options.total
                                        .essential
                                        .triplicity_system &&
                                combined->options.total
                                        .accidental
                                        .partile_orb_deg ==
                                    options.total
                                        .accidental
                                        .partile_orb_deg &&
                                combined->accidental
                                        .node_model ==
                                    accidental->node_model &&
                                combined->accidental
                                        .north_node_longitude_deg ==
                                    accidental
                                        ->north_node_longitude_deg &&
                                combined->accidental
                                        .south_node_longitude_deg ==
                                    accidental
                                        ->south_node_longitude_deg &&
                                combined->accidental
                                        .regulus_longitude_deg ==
                                    accidental
                                        ->regulus_longitude_deg &&
                                combined->accidental
                                        .spica_longitude_deg ==
                                    accidental
                                        ->spica_longitude_deg &&
                                combined->accidental
                                        .algol_longitude_deg ==
                                    accidental
                                        ->algol_longitude_deg &&
                                combined->accidental
                                        .options
                                        .node_orb_deg ==
                                    acc_options
                                        .node_orb_deg &&
                                combined->accidental
                                        .options
                                        .regulus_orb_deg ==
                                    acc_options
                                        .regulus_orb_deg &&
                                combined->accidental
                                        .options
                                        .spica_orb_deg ==
                                    acc_options
                                        .spica_orb_deg &&
                                combined->accidental
                                        .options
                                        .algol_orb_deg ==
                                    acc_options
                                        .algol_orb_deg;
                            for (std::size_t index = 0;
                                 index <
                                     combined->bodies.size() &&
                                 ok;
                                 ++index) {
                                const auto& row =
                                    combined
                                        ->bodies[index];
                                const auto& total_row =
                                    totals
                                        ->bodies[index];
                                const auto& acc_row =
                                    accidental
                                        ->bodies[index];
                                ok =
                                    row.ruler ==
                                        total_row.ruler &&
                                    row.essential_score ==
                                        total_row
                                            .essential_score &&
                                    row.mutual_reception_score ==
                                        total_row
                                            .mutual_reception_score &&
                                    row.accidental_score ==
                                        acc_row.total_score &&
                                    row.total_score ==
                                        row.essential_score +
                                            row
                                                .mutual_reception_score +
                                            row
                                                .accidental_score &&
                                    same_components(
                                        combined
                                            ->accidental
                                            .bodies[index]
                                            .components,
                                        acc_row.components) &&
                                    combined
                                            ->accidental
                                            .bodies[index]
                                            .total_score ==
                                        acc_row.total_score;
                            }
                            if (!ok) {
                                std::fprintf(
                                    stderr,
                                    "%s: mismatch\n",
                                    label);
                                ++failures;
                            }
                        };
                    check_total(
                        *natal, NodeModel::TrueNode, {},
                        "western ephemeris dignity totals default");
                    EphemerisDignityTotalOptions no_mr;
                    no_mr.total
                        .include_mutual_reception = false;
                    check_total(
                        *natal, NodeModel::TrueNode, no_mr,
                        "western ephemeris dignity totals no mutual");
                    EphemerisDignityTotalOptions custom;
                    custom.total.essential
                        .triplicity_system =
                        TriplicitySystem::Ptolemaic;
                    custom.total.accidental
                        .partile_orb_deg = 0.5;
                    custom.node_orb_deg = 0.5;
                    custom.regulus_orb_deg = 2.0;
                    custom.spica_orb_deg = 2.0;
                    custom.algol_orb_deg = 2.0;
                    check_total(
                        *natal, NodeModel::TrueNode, custom,
                        "western ephemeris dignity totals custom");
                    check_total(
                        *natal, NodeModel::MeanNode, {},
                        "western ephemeris dignity totals mean node");
                    failures += expect_error(
                        "ephemeris dignity totals invalid node model",
                        qizheng::western::
                            dignity_totals_with_ephemeris(
                                *ephemeris, *natal,
                                static_cast<NodeModel>(99)));
                    EphemerisDignityTotalOptions bad;
                    bad.node_orb_deg = -1.0;
                    failures += expect_error(
                        "ephemeris dignity totals negative instance orb",
                        qizheng::western::
                            dignity_totals_with_ephemeris(
                                *ephemeris, *natal,
                                NodeModel::TrueNode, bad));
                    bad = {};
                    bad.total.essential
                        .triplicity_system =
                        static_cast<TriplicitySystem>(99);
                    failures += expect_error(
                        "ephemeris dignity totals invalid essential",
                        qizheng::western::
                            dignity_totals_with_ephemeris(
                                *ephemeris, *natal,
                                NodeModel::TrueNode, bad));
                    bad = {};
                    bad.total.accidental
                        .partile_orb_deg = 30.0;
                    failures += expect_error(
                        "ephemeris dignity totals invalid accidental",
                        qizheng::western::
                            dignity_totals_with_ephemeris(
                                *ephemeris, *natal,
                                NodeModel::TrueNode, bad));
                    auto missing = *natal;
                    missing.bodies[0].body =
                        qizheng::Body::Moon;
                    failures += expect_error(
                        "ephemeris dignity totals missing sun",
                        qizheng::western::
                            dignity_totals_with_ephemeris(
                                *ephemeris, missing,
                                NodeModel::TrueNode));
                    FixedBodiesProvider failing;
                    failures += expect_error(
                        "ephemeris dignity totals provider failure",
                        qizheng::western::
                            dignity_totals_with_ephemeris(
                                failing, *natal,
                                NodeModel::TrueNode));
                }
                {
                    using qizheng::AyanamsaKind;
                    using qizheng::AyanamsaSystem;
                    const auto sidereal =
                        qizheng::western::sidereal_chart(
                            *natal,
                            AyanamsaSystem::Lahiri,
                            AyanamsaKind::True);
                    const auto offset =
                        qizheng::ayanamsa_deg(
                            natal->request.jd_tt,
                            AyanamsaSystem::Lahiri,
                            AyanamsaKind::True);
                    const auto before_offset =
                        qizheng::ayanamsa_deg(
                            natal->request.jd_tt - 0.5,
                            AyanamsaSystem::Lahiri,
                            AyanamsaKind::True);
                    const auto after_offset =
                        qizheng::ayanamsa_deg(
                            natal->request.jd_tt + 0.5,
                            AyanamsaSystem::Lahiri,
                            AyanamsaKind::True);
                    if (!sidereal || !offset ||
                        !before_offset || !after_offset) {
                        std::fprintf(
                            stderr,
                            "western sidereal chart: %s\n",
                            !sidereal
                                ? sidereal.error().c_str()
                                : !offset
                                      ? offset.error()
                                            .c_str()
                                      : !before_offset
                                            ? before_offset
                                                  .error()
                                                  .c_str()
                                            : after_offset
                                                  .error()
                                                  .c_str());
                        ++failures;
                    } else {
                        bool ok =
                            sidereal->system ==
                                AyanamsaSystem::Lahiri &&
                            sidereal->kind ==
                                AyanamsaKind::True &&
                            near(
                                sidereal->ayanamsa_deg,
                                *offset, 1e-12) &&
                            near(
                                sidereal
                                    ->ayanamsa_speed_deg_per_day,
                                std::remainder(
                                    *after_offset -
                                        *before_offset,
                                    360.0),
                                1e-12) &&
                            sidereal->chart.request.jd_tt ==
                                natal->request.jd_tt &&
                            sidereal->chart.request.jd_tdb ==
                                natal->request.jd_tdb &&
                            sidereal->chart.aspects.size() ==
                                natal->aspects.size();
                        for (std::size_t index = 0;
                             index <
                                 qizheng::western::kBodyCount &&
                             ok;
                             ++index) {
                            const auto& before =
                                natal->bodies[index];
                            const auto& after =
                                sidereal->chart
                                    .bodies[index];
                            const double expected =
                                normalize_degrees(
                                    before.ecliptic
                                            .longitude_deg -
                                        *offset);
                            const auto zodiac =
                                qizheng::western::
                                    zodiac_position(expected);
                            ok =
                                near(
                                    after.ecliptic
                                        .longitude_deg,
                                    expected, 1e-12) &&
                                zodiac &&
                                after.zodiac.sign ==
                                    zodiac->sign &&
                                near(
                                    after.zodiac
                                        .degree_in_sign,
                                    zodiac
                                        ->degree_in_sign,
                                    1e-12) &&
                                near(
                                    after.ecliptic
                                        .latitude_deg,
                                    before.ecliptic
                                        .latitude_deg,
                                    1e-12) &&
                                after.house ==
                                    before.house &&
                                near(
                                    after
                                        .longitude_speed_deg_per_day,
                                    before
                                            .longitude_speed_deg_per_day -
                                        sidereal
                                            ->ayanamsa_speed_deg_per_day,
                                    1e-12) &&
                                after.retrograde ==
                                    (after
                                         .longitude_speed_deg_per_day <
                                     0.0);
                        }
                        ok =
                            ok &&
                            near(
                                sidereal->chart.angles
                                    .ascendant_deg,
                                normalize_degrees(
                                    natal->angles
                                            .ascendant_deg -
                                        *offset),
                                1e-12) &&
                            near(
                                sidereal->chart.angles
                                    .midheaven_deg,
                                normalize_degrees(
                                    natal->angles
                                            .midheaven_deg -
                                        *offset),
                                1e-12);
                        for (std::size_t index = 0;
                             index <
                                 qizheng::western::
                                     kHouseCount &&
                             ok;
                             ++index) {
                            ok = near(
                                sidereal->chart.houses
                                    .cusp_longitudes_deg
                                        [index],
                                normalize_degrees(
                                    natal->houses
                                            .cusp_longitudes_deg
                                                [index] -
                                        *offset),
                                1e-12);
                        }
                        for (std::size_t index = 0;
                             index <
                                 natal->aspects.size() &&
                             ok;
                             ++index) {
                            const auto& before =
                                natal->aspects[index];
                            const auto& after =
                                sidereal->chart
                                    .aspects[index];
                            ok =
                                before.first ==
                                    after.first &&
                                before.second ==
                                    after.second &&
                                before.kind ==
                                    after.kind &&
                                near(
                                    before.exact_angle_deg,
                                    after.exact_angle_deg,
                                    1e-12) &&
                                near(
                                    before.separation_deg,
                                    after.separation_deg,
                                    1e-12) &&
                                near(
                                    before.orb_deg,
                                    after.orb_deg,
                                    1e-12);
                        }
                        const auto sun_offset =
                            qizheng::sidereal_longitude_deg(
                                natal->bodies[0]
                                    .ecliptic.longitude_deg,
                                natal->request.jd_tt,
                                AyanamsaSystem::Lahiri,
                                AyanamsaKind::True);
                        ok = ok && sun_offset &&
                             near(*sun_offset,
                                  sidereal->chart.bodies[0]
                                      .ecliptic.longitude_deg,
                                  1e-12);
                        if (!ok) {
                            std::puts(
                                "western sidereal chart mismatch");
                            ++failures;
                        }
                    }
                }
                {
                    using qizheng::AyanamsaKind;
                    using qizheng::AyanamsaSystem;
                    qizheng::western::ChartRequest
                        sidereal_request = natal->request;
                    sidereal_request.options.sidereal
                        .enabled = true;
                    sidereal_request.options.sidereal
                        .system = AyanamsaSystem::Lahiri;
                    sidereal_request.options.sidereal
                        .kind = AyanamsaKind::True;
                    const auto built =
                        qizheng::western::build_chart(
                            *ephemeris, sidereal_request);
                    const auto direct =
                        qizheng::western::sidereal_chart(
                            *natal, AyanamsaSystem::Lahiri,
                            AyanamsaKind::True);
                    if (!built || !direct) {
                        std::fprintf(
                            stderr,
                            "western sidereal build: %s\n",
                            !built
                                ? built.error().c_str()
                                : direct.error()
                                      .c_str());
                        ++failures;
                    } else {
                        bool ok =
                            built->request.options.sidereal
                                    .enabled &&
                            built->request.options.sidereal
                                    .system ==
                                AyanamsaSystem::Lahiri &&
                            built->request.options.sidereal
                                    .kind ==
                                AyanamsaKind::True &&
                            direct->chart.request.options
                                .sidereal.enabled &&
                            !natal->request.options.sidereal
                                 .enabled;
                        for (std::size_t index = 0;
                             index <
                                 qizheng::western::kBodyCount &&
                             ok;
                             ++index) {
                            const auto& left =
                                built->bodies[index];
                            const auto& right =
                                direct->chart
                                    .bodies[index];
                            ok =
                                near(
                                    left.ecliptic
                                        .longitude_deg,
                                    right.ecliptic
                                        .longitude_deg,
                                    1e-12) &&
                                near(
                                    left
                                        .longitude_speed_deg_per_day,
                                    right
                                        .longitude_speed_deg_per_day,
                                    1e-12) &&
                                left.retrograde ==
                                    right.retrograde &&
                                left.zodiac.sign ==
                                    right.zodiac.sign &&
                                near(
                                    left.zodiac
                                        .degree_in_sign,
                                    right.zodiac
                                        .degree_in_sign,
                                    1e-12) &&
                                left.house ==
                                    right.house &&
                                near(
                                    left.ecliptic
                                        .latitude_deg,
                                    right.ecliptic
                                        .latitude_deg,
                                    1e-12);
                        }
                        ok =
                            ok &&
                            near(
                                built->angles
                                    .ascendant_deg,
                                direct->chart.angles
                                    .ascendant_deg,
                                1e-12) &&
                            near(
                                built->angles
                                    .midheaven_deg,
                                direct->chart.angles
                                    .midheaven_deg,
                                1e-12);
                        for (std::size_t index = 0;
                             index <
                                 qizheng::western::
                                     kHouseCount &&
                             ok;
                             ++index) {
                            ok = near(
                                built->houses
                                    .cusp_longitudes_deg
                                        [index],
                                direct->chart.houses
                                    .cusp_longitudes_deg
                                        [index],
                                1e-12);
                        }
                        ok = ok &&
                             built->aspects.size() ==
                                 direct->chart.aspects
                                     .size();
                        for (std::size_t index = 0;
                             index <
                                 built->aspects.size() &&
                             ok;
                             ++index) {
                            const auto& left =
                                built->aspects[index];
                            const auto& right =
                                direct->chart
                                    .aspects[index];
                            ok =
                                left.first ==
                                    right.first &&
                                left.second ==
                                    right.second &&
                                left.kind ==
                                    right.kind &&
                                near(
                                    left.separation_deg,
                                    right.separation_deg,
                                    1e-12);
                        }
                        if (!ok) {
                            std::puts(
                                "western sidereal build mismatch");
                            ++failures;
                        }
                        if (qizheng::western::sidereal_chart(
                                *built,
                                AyanamsaSystem::Lahiri,
                                AyanamsaKind::True)) {
                            std::puts(
                                "western sidereal build allows "
                                "double conversion");
                            ++failures;
                        }
                        sidereal_request.options.sidereal
                            .system =
                            static_cast<AyanamsaSystem>(2);
                        if (qizheng::western::build_chart(
                                *ephemeris,
                                sidereal_request)) {
                            std::puts(
                                "western sidereal build "
                                "accepted invalid system");
                            ++failures;
                        }
                    }
                }
                {
                    const auto primary =
                        qizheng::western::primary_directions(
                            *natal);
                    if (!primary) {
                        std::fprintf(
                            stderr,
                            "western primary directions: %s\n",
                            primary.error().c_str());
                        ++failures;
                    } else {
                        bool primary_ok =
                            primary->directions.size() == 40 &&
                            near(primary->natal_jd_tdb,
                                 natal->request.jd_tdb,
                                 1e-12) &&
                            near(primary->ramc_deg,
                                 qizheng::local_apparent_sidereal_time_deg(
                                     natal->orientation.gast_deg,
                                     natal->request.location),
                                 1e-9) &&
                            near(primary->arc_deg_per_year, 1.0,
                                 1e-12) &&
                            near(primary->year_days, 365.2422,
                                 1e-12);
                        const auto ecliptic_to_equatorial =
                            [&](double longitude_deg,
                                double latitude_deg) {
                                const double obliquity =
                                    natal->orientation
                                        .true_obliquity_deg *
                                    std::numbers::pi / 180.0;
                                const double longitude =
                                    longitude_deg *
                                    std::numbers::pi / 180.0;
                                const double latitude =
                                    latitude_deg *
                                    std::numbers::pi / 180.0;
                                const double cos_latitude =
                                    std::cos(latitude);
                                const double sin_latitude =
                                    std::sin(latitude);
                                const double x =
                                    cos_latitude *
                                    std::cos(longitude);
                                const double y =
                                    cos_latitude *
                                        std::sin(longitude) *
                                        std::cos(obliquity) -
                                    sin_latitude *
                                        std::sin(obliquity);
                                const double z =
                                    cos_latitude *
                                        std::sin(longitude) *
                                        std::sin(obliquity) +
                                    sin_latitude *
                                        std::cos(obliquity);
                                return std::pair<double, double>{
                                    normalize_degrees(
                                        std::atan2(y, x) * 180.0 /
                                        std::numbers::pi),
                                    std::asin(std::clamp(
                                        z, -1.0, 1.0)) *
                                        180.0 / std::numbers::pi};
                            };
                        const double latitude_rad =
                            natal->request.location.latitude_deg *
                            std::numbers::pi / 180.0;
                        const double tan_latitude =
                            std::tan(latitude_rad);
                        const auto mc_equatorial =
                            ecliptic_to_equatorial(
                                natal->angles.midheaven_deg,
                                0.0);
                        if (!near(
                                std::remainder(
                                    mc_equatorial.first -
                                        primary->ramc_deg,
                                    360.0),
                                0.0, 1e-8)) {
                            primary_ok = false;
                        }
                        const auto asc_equatorial =
                            ecliptic_to_equatorial(
                                natal->angles.ascendant_deg,
                                0.0);
                        const double asc_argument =
                            tan_latitude *
                            std::tan(
                                asc_equatorial.second *
                                std::numbers::pi / 180.0);
                        const double asc_ad =
                            std::asin(std::clamp(
                                asc_argument, -1.0, 1.0)) *
                            180.0 / std::numbers::pi;
                        if (!near(
                                std::remainder(
                                    normalize_degrees(
                                        asc_equatorial.first -
                                        asc_ad) -
                                        (primary->ramc_deg +
                                         90.0),
                                    360.0),
                                0.0, 1e-8)) {
                            primary_ok = false;
                        }
                        const auto dsc_equatorial =
                            ecliptic_to_equatorial(
                                normalize_degrees(
                                    natal->angles
                                        .ascendant_deg +
                                    180.0),
                                0.0);
                        const double dsc_argument =
                            tan_latitude *
                            std::tan(
                                dsc_equatorial.second *
                                std::numbers::pi / 180.0);
                        const double dsc_ad =
                            std::asin(std::clamp(
                                dsc_argument, -1.0, 1.0)) *
                            180.0 / std::numbers::pi;
                        if (!near(
                                std::remainder(
                                    normalize_degrees(
                                        dsc_equatorial.first +
                                        dsc_ad) -
                                        (primary->ramc_deg +
                                         270.0),
                                    360.0),
                                0.0, 1e-8)) {
                            primary_ok = false;
                        }
                        constexpr std::array<
                            qizheng::western::
                                PrimaryDirectionTarget,
                            4>
                            kTargets = {
                                qizheng::western::
                                    PrimaryDirectionTarget::
                                        Midheaven,
                                qizheng::western::
                                    PrimaryDirectionTarget::
                                        ImumCoeli,
                                qizheng::western::
                                    PrimaryDirectionTarget::
                                        Ascendant,
                                qizheng::western::
                                    PrimaryDirectionTarget::
                                        Descendant};
                        if (primary->directions.size() == 40) {
                            for (std::size_t body_index = 0;
                                 body_index <
                                 qizheng::western::kBodyCount;
                                 ++body_index) {
                                const auto& body =
                                    natal->bodies[body_index];
                                const auto eq =
                                    ecliptic_to_equatorial(
                                        body.ecliptic
                                            .longitude_deg,
                                        body.ecliptic
                                            .latitude_deg);
                                const double argument =
                                    tan_latitude *
                                    std::tan(
                                        eq.second *
                                        std::numbers::pi /
                                        180.0);
                                if (!(argument >= -1.0 -
                                          1e-12 &&
                                      argument <= 1.0 +
                                          1e-12)) {
                                    primary_ok = false;
                                    continue;
                                }
                                const double ad =
                                    std::asin(std::clamp(
                                        argument, -1.0, 1.0)) *
                                    180.0 / std::numbers::pi;
                                const double oa =
                                    normalize_degrees(
                                        eq.first - ad);
                                const double od =
                                    normalize_degrees(
                                        eq.first + ad);
                                for (std::size_t target_index = 0;
                                     target_index <
                                     kTargets.size();
                                     ++target_index) {
                                    const auto& direction =
                                        primary->directions
                                            [body_index *
                                                 kTargets.size() +
                                             target_index];
                                    if (direction.body !=
                                            body.body ||
                                        direction.target !=
                                            kTargets[target_index] ||
                                        direction.direct_arc_deg <
                                            0.0 ||
                                        direction.direct_arc_deg >=
                                            360.0 ||
                                        direction.converse_arc_deg <
                                            0.0 ||
                                        direction.converse_arc_deg >=
                                            360.0) {
                                        primary_ok = false;
                                    }
                                    if (direction.direct_arc_deg ==
                                        0.0) {
                                        if (direction
                                                .converse_arc_deg !=
                                            0.0) {
                                            primary_ok = false;
                                        }
                                    } else if (!near(
                                                   direction
                                                           .direct_arc_deg +
                                                       direction
                                                           .converse_arc_deg,
                                                   360.0,
                                                   1e-9)) {
                                        primary_ok = false;
                                    }
                                    if (!near(
                                            direction.direct_years,
                                            direction
                                                .direct_arc_deg,
                                            1e-9) ||
                                        !near(
                                            direction
                                                .converse_years,
                                            -direction
                                                 .converse_arc_deg,
                                            1e-9) ||
                                        !near(
                                            direction.direct_jd_tdb,
                                            natal->request
                                                    .jd_tdb +
                                                direction
                                                        .direct_years *
                                                    365.2422,
                                            1e-6) ||
                                        !near(
                                            direction
                                                .converse_jd_tdb,
                                            natal->request
                                                    .jd_tdb +
                                                direction
                                                        .converse_years *
                                                    365.2422,
                                            1e-6)) {
                                        primary_ok = false;
                                    }
                                    double source_deg = 0.0;
                                    double target_deg = 0.0;
                                    switch (kTargets[target_index]) {
                                        case qizheng::western::
                                            PrimaryDirectionTarget::
                                                Midheaven:
                                            source_deg = eq.first;
                                            target_deg =
                                                primary->ramc_deg;
                                            break;
                                        case qizheng::western::
                                            PrimaryDirectionTarget::
                                                ImumCoeli:
                                            source_deg = eq.first;
                                            target_deg =
                                                primary->ramc_deg +
                                                180.0;
                                            break;
                                        case qizheng::western::
                                            PrimaryDirectionTarget::
                                                Ascendant:
                                            source_deg = oa;
                                            target_deg =
                                                primary->ramc_deg +
                                                90.0;
                                            break;
                                        case qizheng::western::
                                            PrimaryDirectionTarget::
                                                Descendant:
                                            source_deg = od;
                                            target_deg =
                                                primary->ramc_deg +
                                                270.0;
                                            break;
                                    }
                                    double expected_arc =
                                        normalize_degrees(
                                            source_deg -
                                            target_deg);
                                    if (expected_arc < 1e-9 ||
                                        expected_arc >
                                            360.0 - 1e-9) {
                                        expected_arc = 0.0;
                                    }
                                    if (!near(
                                            std::remainder(
                                                direction
                                                        .direct_arc_deg -
                                                    expected_arc,
                                                360.0),
                                            0.0, 1e-9)) {
                                        primary_ok = false;
                                    }
                                }
                            }
                        }
                        if (!primary_ok) {
                            std::puts(
                                "western primary directions mismatch");
                            ++failures;
                        }
                    }
                }
                {
                    const auto lots =
                        qizheng::western::hermetic_lots(*natal);
                    if (!lots) {
                        std::fprintf(stderr,
                                     "western hermetic lots: %s\n",
                                     lots.error().c_str());
                        ++failures;
                    } else {
                        constexpr std::array<
                            qizheng::western::LotKind, 7>
                            kLotKinds = {
                                qizheng::western::LotKind::Fortune,
                                qizheng::western::LotKind::Spirit,
                                qizheng::western::LotKind::Eros,
                                qizheng::western::LotKind::Necessity,
                                qizheng::western::LotKind::Courage,
                                qizheng::western::LotKind::Victory,
                                qizheng::western::LotKind::Nemesis,
                            };
                        const auto fortune =
                            qizheng::western::part_of_fortune(*natal);
                        if (!fortune ||
                            !near(lots->positions[0].longitude_deg,
                                  *fortune, 1e-9)) {
                            std::puts(
                                "western fortune lot and part_of_fortune mismatch");
                            ++failures;
                        }
                        for (std::size_t index = 0;
                             index < kLotKinds.size(); ++index) {
                            const auto& row = lots->positions[index];
                            const auto zodiac =
                                qizheng::western::zodiac_position(
                                    row.longitude_deg);
                            const auto house =
                                qizheng::western::house_of_longitude(
                                    natal->houses, row.longitude_deg);
                            if (row.kind != kLotKinds[index] ||
                                !std::isfinite(row.longitude_deg) ||
                                !zodiac || !house ||
                                row.zodiac.sign != zodiac->sign ||
                                !near(row.zodiac.degree_in_sign,
                                      zodiac->degree_in_sign, 1e-9) ||
                                row.house != *house) {
                                std::fprintf(
                                    stderr,
                                    "western hermetic lot %zu mismatch\n",
                                    index);
                                ++failures;
                            }
                        }
                    }
                }
                {
                    const auto midpoints =
                        qizheng::western::chart_midpoints(*natal);
                    if (!midpoints) {
                        std::fprintf(stderr,
                                     "western midpoints: %s\n",
                                     midpoints.error().c_str());
                        ++failures;
                    } else if (
                        midpoints->positions.size() != 66 ||
                        midpoints->positions.front().first !=
                            qizheng::western::MidpointAnchor::Sun ||
                        midpoints->positions.front().second !=
                            qizheng::western::MidpointAnchor::Moon ||
                        midpoints->positions.back().first !=
                            qizheng::western::MidpointAnchor::Ascendant ||
                        midpoints->positions.back().second !=
                            qizheng::western::MidpointAnchor::Midheaven) {
                        std::puts(
                            "western midpoint count or order mismatch");
                        ++failures;
                    } else {
                        for (const auto& row :
                             midpoints->positions) {
                            const auto direct_zodiac =
                                qizheng::western::zodiac_position(
                                    row.direct_longitude_deg);
                            const auto opposite_zodiac =
                                qizheng::western::zodiac_position(
                                    row.opposite_longitude_deg);
                            const auto direct_house =
                                qizheng::western::house_of_longitude(
                                    natal->houses,
                                    row.direct_longitude_deg);
                            const auto opposite_house =
                                qizheng::western::house_of_longitude(
                                    natal->houses,
                                    row.opposite_longitude_deg);
                            if (static_cast<int>(row.first) >=
                                    static_cast<int>(row.second) ||
                                !std::isfinite(
                                    row.direct_longitude_deg) ||
                                !std::isfinite(
                                    row.opposite_longitude_deg) ||
                                !near(row.opposite_longitude_deg,
                                      normalize_degrees(
                                          row.direct_longitude_deg +
                                          180.0),
                                      1e-9) ||
                                !direct_zodiac || !opposite_zodiac ||
                                row.direct_zodiac.sign !=
                                    direct_zodiac->sign ||
                                !near(
                                    row.direct_zodiac.degree_in_sign,
                                    direct_zodiac->degree_in_sign,
                                    1e-9) ||
                                row.opposite_zodiac.sign !=
                                    opposite_zodiac->sign ||
                                !near(
                                    row.opposite_zodiac.degree_in_sign,
                                    opposite_zodiac->degree_in_sign,
                                    1e-9) ||
                                !direct_house || !opposite_house ||
                                row.direct_house != *direct_house ||
                                row.opposite_house !=
                                    *opposite_house) {
                                std::puts(
                                    "western midpoint field mismatch");
                                ++failures;
                            }
                        }
                        const auto find_body =
                            [&](qizheng::Body body)
                            -> const qizheng::western::BodyPosition* {
                            for (const auto& position :
                                 natal->bodies) {
                                if (position.body == body) {
                                    return &position;
                                }
                            }
                            return nullptr;
                        };
                        const auto* sun_position =
                            find_body(qizheng::Body::Sun);
                        const auto* moon_position =
                            find_body(qizheng::Body::Moon);
                        if (sun_position == nullptr ||
                            moon_position == nullptr) {
                            std::puts(
                                "western midpoint missing Sun or Moon");
                            ++failures;
                        } else {
                            const double a = normalize_degrees(
                                sun_position->ecliptic.longitude_deg);
                            const double b = normalize_degrees(
                                moon_position->ecliptic.longitude_deg);
                            double expected_direct =
                                0.5 * (a + b);
                            if (std::abs(a - b) > 180.0) {
                                expected_direct -= 180.0;
                            }
                            expected_direct =
                                normalize_degrees(expected_direct);
                            if (!near(
                                    midpoints->positions.front()
                                        .direct_longitude_deg,
                                    expected_direct, 1e-9)) {
                                std::puts(
                                    "western Sun/Moon midpoint mismatch");
                                ++failures;
                            }
                        }
                    }
                }
                {
                    using qizheng::western::
                        ExtendedMidpointAnchor;
                    using qizheng::western::MidpointAnchor;
                    const auto lots =
                        qizheng::western::hermetic_lots(
                            *natal);
                    const auto base =
                        qizheng::western::chart_midpoints(
                            *natal);
                    const auto extended =
                        qizheng::western::
                            chart_midpoints_extended(
                                *natal);
                    if (!lots || !base || !extended) {
                        std::fprintf(
                            stderr,
                            "western extended midpoints: %s\n",
                            lots
                                ? (base
                                       ? extended.error().c_str()
                                       : base.error().c_str())
                                : lots.error().c_str());
                        ++failures;
                    } else if (
                        extended->positions.size() != 171 ||
                        extended->positions.front().first !=
                            ExtendedMidpointAnchor::Sun ||
                        extended->positions.front().second !=
                            ExtendedMidpointAnchor::Moon ||
                        extended->positions.back().first !=
                            ExtendedMidpointAnchor::Victory ||
                        extended->positions.back().second !=
                            ExtendedMidpointAnchor::Nemesis ||
                        extended->positions[11].first !=
                            ExtendedMidpointAnchor::Sun ||
                        extended->positions[11].second !=
                            ExtendedMidpointAnchor::Fortune) {
                        std::puts(
                            "western extended midpoint count "
                            "or order mismatch");
                        ++failures;
                    } else {
                        std::array<double, 19> longitudes{};
                        for (std::size_t index = 0;
                             index < qizheng::western::
                                         kBodyCount;
                             ++index) {
                            const qizheng::western::
                                BodyPosition* position =
                                nullptr;
                            for (const auto& body :
                                 natal->bodies) {
                                if (body.body ==
                                    qizheng::western::
                                        kBodyOrder[index]) {
                                    position = &body;
                                    break;
                                }
                            }
                            if (position == nullptr) {
                                std::puts(
                                    "western extended midpoint "
                                    "missing body");
                                ++failures;
                                break;
                            }
                            longitudes[index] =
                                position->ecliptic
                                    .longitude_deg;
                        }
                        longitudes[10] =
                            natal->angles.ascendant_deg;
                        longitudes[11] =
                            natal->angles.midheaven_deg;
                        for (std::size_t index = 0;
                             index < 7; ++index) {
                            longitudes[12 + index] =
                                lots->positions[index]
                                    .longitude_deg;
                        }
                        for (const auto& row :
                             extended->positions) {
                            const std::size_t first =
                                static_cast<std::size_t>(
                                    row.first);
                            const std::size_t second =
                                static_cast<std::size_t>(
                                    row.second);
                            if (first >= second ||
                                second >=
                                    longitudes.size()) {
                                std::puts(
                                    "western extended midpoint "
                                    "anchor order mismatch");
                                ++failures;
                                break;
                            }
                            const double a =
                                normalize_degrees(
                                    longitudes[first]);
                            const double b =
                                normalize_degrees(
                                    longitudes[second]);
                            double expected_direct =
                                0.5 * (a + b);
                            if (std::abs(a - b) >
                                180.0) {
                                expected_direct -= 180.0;
                            }
                            expected_direct =
                                normalize_degrees(
                                    expected_direct);
                            const auto direct_zodiac =
                                qizheng::western::
                                    zodiac_position(
                                        row
                                            .direct_longitude_deg);
                            const auto opposite_zodiac =
                                qizheng::western::
                                    zodiac_position(
                                        row
                                            .opposite_longitude_deg);
                            const auto direct_house =
                                qizheng::western::
                                    house_of_longitude(
                                        natal->houses,
                                        row
                                            .direct_longitude_deg);
                            const auto opposite_house =
                                qizheng::western::
                                    house_of_longitude(
                                        natal->houses,
                                        row
                                            .opposite_longitude_deg);
                            if (!near(
                                    row.direct_longitude_deg,
                                    expected_direct, 1e-9) ||
                                !near(
                                    row.opposite_longitude_deg,
                                    normalize_degrees(
                                        expected_direct +
                                        180.0),
                                    1e-9) ||
                                !direct_zodiac ||
                                !opposite_zodiac ||
                                row.direct_zodiac.sign !=
                                    direct_zodiac->sign ||
                                !near(
                                    row.direct_zodiac
                                        .degree_in_sign,
                                    direct_zodiac
                                        ->degree_in_sign,
                                    1e-9) ||
                                row.opposite_zodiac.sign !=
                                    opposite_zodiac->sign ||
                                !near(
                                    row.opposite_zodiac
                                        .degree_in_sign,
                                    opposite_zodiac
                                        ->degree_in_sign,
                                    1e-9) ||
                                !direct_house ||
                                !opposite_house ||
                                row.direct_house !=
                                    *direct_house ||
                                row.opposite_house !=
                                    *opposite_house) {
                                std::puts(
                                    "western extended midpoint "
                                    "field mismatch");
                                ++failures;
                                break;
                            }
                        }
                        std::size_t base_index = 0;
                        bool base_ok = true;
                        for (const auto& row :
                             extended->positions) {
                            if (static_cast<std::size_t>(
                                    row.first) >= 12 ||
                                static_cast<std::size_t>(
                                    row.second) >= 12) {
                                continue;
                            }
                            if (base_index >=
                                base->positions.size()) {
                                base_ok = false;
                                break;
                            }
                            const auto& want =
                                base->positions[base_index++];
                            if (static_cast<MidpointAnchor>(
                                    row.first) != want.first ||
                                static_cast<MidpointAnchor>(
                                    row.second) != want.second ||
                                !near(
                                    row.direct_longitude_deg,
                                    want.direct_longitude_deg,
                                    1e-9) ||
                                !near(
                                    row.opposite_longitude_deg,
                                    want.opposite_longitude_deg,
                                    1e-9) ||
                                row.direct_house !=
                                    want.direct_house ||
                                row.opposite_house !=
                                    want.opposite_house) {
                                base_ok = false;
                                break;
                            }
                        }
                        if (!base_ok ||
                            base_index !=
                                base->positions.size()) {
                            std::puts(
                                "western extended midpoint base "
                                "mismatch");
                            ++failures;
                        }
                    }
                }
                {
                    const auto firdaria =
                        qizheng::western::firdaria_periods(
                            *natal);
                    if (!firdaria) {
                        std::fprintf(stderr,
                                     "western firdaria: %s\n",
                                     firdaria.error().c_str());
                        ++failures;
                    } else {
                        if (!near(
                                firdaria->natal_jd_tdb,
                                natal->request.jd_tdb, 0.0) ||
                            firdaria->majors.size() != 9 ||
                            !near(
                                firdaria->majors.front()
                                    .start_age_years,
                                0.0, 0.0) ||
                            !near(
                                firdaria->majors.back()
                                    .end_age_years,
                                75.0, 1e-9)) {
                            std::puts(
                                "western firdaria structure mismatch");
                            ++failures;
                        }
                        const auto first_ruler =
                            firdaria->day_chart
                                ? qizheng::western::FirdariaRuler::Sun
                                : qizheng::western::FirdariaRuler::Moon;
                        if (firdaria->majors.front().ruler !=
                            first_ruler) {
                            std::puts(
                                "western firdaria sect ruler mismatch");
                            ++failures;
                        }
                        for (std::size_t index = 0;
                             index < firdaria->majors.size();
                             ++index) {
                            const auto& major =
                                firdaria->majors[index];
                            const bool is_node =
                                major.ruler ==
                                    qizheng::western::FirdariaRuler::NorthNode ||
                                major.ruler ==
                                    qizheng::western::FirdariaRuler::SouthNode;
                            if (!std::isfinite(
                                    major.start_age_years) ||
                                !std::isfinite(
                                    major.end_age_years) ||
                                !std::isfinite(
                                    major.start_jd_tdb) ||
                                !std::isfinite(
                                    major.end_jd_tdb) ||
                                major.end_age_years <=
                                    major.start_age_years ||
                                !near(
                                    major.start_jd_tdb,
                                    firdaria->natal_jd_tdb +
                                        major.start_age_years *
                                            firdaria->year_days,
                                    1e-9) ||
                                !near(
                                    major.end_jd_tdb,
                                    firdaria->natal_jd_tdb +
                                        major.end_age_years *
                                            firdaria->year_days,
                                    1e-9) ||
                                (is_node &&
                                 !major.subperiods.empty()) ||
                                (!is_node &&
                                 major.subperiods.size() != 7)) {
                                std::fprintf(
                                    stderr,
                                    "western firdaria major %zu mismatch\n",
                                    index);
                                ++failures;
                            }
                            if (!is_node &&
                                !major.subperiods.empty()) {
                                const auto& first_sub =
                                    major.subperiods.front();
                                const auto& last_sub =
                                    major.subperiods.back();
                                if (first_sub.ruler !=
                                        major.ruler ||
                                    !near(
                                        first_sub.start_age_years,
                                        major.start_age_years,
                                        1e-9) ||
                                    !near(
                                        last_sub.end_age_years,
                                        major.end_age_years,
                                        1e-9)) {
                                    std::fprintf(
                                        stderr,
                                        "western firdaria subperiod %zu mismatch\n",
                                        index);
                                    ++failures;
                                }
                            }
                        }
                        const auto at_birth =
                            qizheng::western::firdaria_at(
                                *natal,
                                natal->request.jd_tdb);
                        if (!at_birth ||
                            !at_birth->subperiod ||
                            at_birth->major.ruler !=
                                first_ruler ||
                            at_birth->subperiod->ruler !=
                                first_ruler ||
                            !near(at_birth->age_years, 0.0,
                                  0.0)) {
                            std::puts(
                                "western firdaria birth lookup mismatch");
                            ++failures;
                        }
                        const auto at_nodes =
                            qizheng::western::firdaria_at(
                                *natal,
                                natal->request.jd_tdb +
                                    71.0 * firdaria->year_days);
                        if (!at_nodes ||
                            at_nodes->subperiod ||
                            at_nodes->major.ruler !=
                                qizheng::western::FirdariaRuler::NorthNode) {
                            std::puts(
                                "western firdaria node lookup mismatch");
                            ++failures;
                        }
                        qizheng::western::FirdariaOptions no_nodes;
                        no_nodes.include_nodes = false;
                        const auto without_nodes =
                            qizheng::western::firdaria_periods(
                                *natal, no_nodes);
                        if (!without_nodes ||
                            without_nodes->majors.size() != 7 ||
                            !near(
                                without_nodes->majors.back()
                                    .end_age_years,
                                70.0, 1e-9)) {
                            std::puts(
                                "western firdaria without nodes mismatch");
                            ++failures;
                        }
                        qizheng::western::FirdariaOptions two_cycles;
                        two_cycles.cycle_count = 2;
                        const auto repeated =
                            qizheng::western::firdaria_periods(
                                *natal, two_cycles);
                        if (!repeated ||
                            repeated->majors.size() != 18 ||
                            !near(
                                repeated->majors.back()
                                    .end_age_years,
                                150.0, 1e-9) ||
                            repeated->majors[9].ruler !=
                                first_ruler ||
                            !near(
                                repeated->majors[9]
                                    .start_age_years,
                                75.0, 1e-9)) {
                            std::puts(
                                "western firdaria repeated cycle mismatch");
                            ++failures;
                        }
                        const auto firdaria_years =
                            [](qizheng::western::FirdariaRuler
                                   ruler) -> double {
                            using qizheng::western::FirdariaRuler;
                            switch (ruler) {
                                case FirdariaRuler::Sun:
                                    return 10.0;
                                case FirdariaRuler::Venus:
                                    return 8.0;
                                case FirdariaRuler::Mercury:
                                    return 13.0;
                                case FirdariaRuler::Moon:
                                    return 9.0;
                                case FirdariaRuler::Saturn:
                                    return 11.0;
                                case FirdariaRuler::Jupiter:
                                    return 12.0;
                                case FirdariaRuler::Mars:
                                    return 7.0;
                                case FirdariaRuler::NorthNode:
                                    return 3.0;
                                case FirdariaRuler::SouthNode:
                                    return 2.0;
                            }
                            return 0.0;
                        };
                        qizheng::western::FirdariaOptions
                            ab_options;
                        ab_options.subperiod_method =
                            qizheng::western::
                                FirdariaSubperiodMethod::
                                    AbProportional;
                        const auto ab_periods =
                            qizheng::western::firdaria_periods(
                                *natal, ab_options);
                        if (!ab_periods) {
                            std::fprintf(
                                stderr,
                                "western firdaria AB: %s\n",
                                ab_periods.error().c_str());
                            ++failures;
                        } else {
                            bool ab_ok =
                                ab_periods->subperiod_method ==
                                    qizheng::western::
                                        FirdariaSubperiodMethod::
                                            AbProportional &&
                                ab_periods->majors.size() == 9 &&
                                near(
                                    ab_periods->majors.back()
                                        .end_age_years,
                                    75.0, 1e-9);
                            for (std::size_t index = 0;
                                 index <
                                     ab_periods->majors.size();
                                 ++index) {
                                const auto& major =
                                    ab_periods->majors[index];
                                const bool is_node =
                                    major.ruler ==
                                        qizheng::western::
                                            FirdariaRuler::
                                                NorthNode ||
                                    major.ruler ==
                                        qizheng::western::
                                            FirdariaRuler::
                                                SouthNode;
                                if (is_node) {
                                    if (!major.subperiods.empty()) {
                                        ab_ok = false;
                                    }
                                    continue;
                                }
                                if (major.subperiods.size() != 9) {
                                    ab_ok = false;
                                    continue;
                                }
                                const double major_length =
                                    firdaria_years(major.ruler);
                                if (!near(
                                        major.subperiods.front()
                                            .start_age_years,
                                        major.start_age_years,
                                        1e-9) ||
                                    !near(
                                        major.subperiods.back()
                                            .end_age_years,
                                        major.end_age_years,
                                        1e-9)) {
                                    ab_ok = false;
                                }
                                for (std::size_t sub = 0;
                                     sub <
                                     major.subperiods.size();
                                     ++sub) {
                                    const auto& subperiod =
                                        major.subperiods[sub];
                                    const auto expected_ruler =
                                        ab_periods->majors[
                                            (index + sub) %
                                            ab_periods->majors
                                                .size()]
                                            .ruler;
                                    if (subperiod.ruler !=
                                            expected_ruler ||
                                        !near(
                                            subperiod
                                                    .end_age_years -
                                                subperiod
                                                    .start_age_years,
                                            major_length *
                                                firdaria_years(
                                                    subperiod
                                                        .ruler) /
                                                75.0,
                                            1e-9) ||
                                        !near(
                                            subperiod
                                                .start_jd_tdb,
                                            ab_periods
                                                    ->natal_jd_tdb +
                                                subperiod
                                                        .start_age_years *
                                                    ab_periods
                                                        ->year_days,
                                            1e-9) ||
                                        !near(
                                            subperiod
                                                .end_jd_tdb,
                                            ab_periods
                                                    ->natal_jd_tdb +
                                                subperiod
                                                        .end_age_years *
                                                    ab_periods
                                                        ->year_days,
                                            1e-9)) {
                                        ab_ok = false;
                                    }
                                    if (sub > 0 &&
                                        !near(
                                            subperiod
                                                .start_age_years,
                                            major
                                                .subperiods[sub -
                                                            1]
                                                .end_age_years,
                                            1e-9)) {
                                        ab_ok = false;
                                    }
                                }
                            }
                            if (!ab_ok) {
                                std::puts(
                                    "western firdaria AB mismatch");
                                ++failures;
                            }
                            const auto& first_ab_major =
                                ab_periods->majors.front();
                            if (first_ab_major.subperiods.size() >=
                                2) {
                                const auto at_ab_second =
                                    qizheng::western::
                                        firdaria_at(
                                            *natal,
                                            first_ab_major
                                                .subperiods[1]
                                                .start_jd_tdb,
                                            ab_options);
                                if (!at_ab_second ||
                                    !at_ab_second->subperiod ||
                                    at_ab_second->subperiod
                                            ->ruler !=
                                        first_ab_major
                                            .subperiods[1]
                                            .ruler) {
                                    std::puts(
                                        "western firdaria AB "
                                        "lookup mismatch");
                                    ++failures;
                                }
                            }
                        }
                    }
                }
                {
                    const double natal_jd =
                        natal->request.jd_tdb;
                    const double year_days = 365.2422;
                    const auto at_birth =
                        qizheng::western::profection_at(
                            *natal, natal_jd);
                    if (!at_birth) {
                        std::fprintf(
                            stderr,
                            "western profection at birth: %s\n",
                            at_birth.error().c_str());
                        ++failures;
                    } else {
                        const auto ascendant_zodiac =
                            qizheng::western::zodiac_position(
                                natal->angles.ascendant_deg);
                        if (!ascendant_zodiac ||
                            at_birth->completed_years != 0 ||
                            !near(at_birth->age_years, 0.0,
                                  0.0) ||
                            at_birth->month_index != 0 ||
                            at_birth->direction !=
                                qizheng::western::ProfectionDirection::Direct ||
                            !near(
                                at_birth->origin_longitude_deg,
                                normalize_degrees(
                                    natal->angles.ascendant_deg),
                                1e-9) ||
                            at_birth->origin_zodiac.sign !=
                                ascendant_zodiac->sign ||
                            at_birth->year.house != 1 ||
                            at_birth->month.house != 1 ||
                            at_birth->day_index != 0 ||
                            at_birth->day.sign !=
                                at_birth->month.sign ||
                            at_birth->day.ruler !=
                                at_birth->month.ruler ||
                            at_birth->day.house !=
                                at_birth->month.house ||
                            at_birth->year.sign !=
                                at_birth->month.sign ||
                            at_birth->year.ruler !=
                                at_birth->month.ruler ||
                            !near(
                                at_birth->year.start_jd_tdb,
                                natal_jd, 1e-9) ||
                            !near(
                                at_birth->year.end_jd_tdb,
                                natal_jd + year_days,
                                1e-9) ||
                            !near(
                                at_birth->month.start_jd_tdb,
                                natal_jd, 1e-9) ||
                            !near(
                                at_birth->month.end_jd_tdb,
                                natal_jd + year_days / 12.0,
                                1e-9) ||
                            !near(
                                at_birth->day.start_jd_tdb,
                                natal_jd, 1e-9) ||
                            !near(
                                at_birth->day.end_jd_tdb,
                                natal_jd +
                                    year_days / 144.0,
                                1e-9)) {
                            std::puts(
                                "western profection birth fields mismatch");
                            ++failures;
                        }
                        const auto at_one_year =
                            qizheng::western::profection_at(
                                *natal, natal_jd + year_days);
                        if (!at_one_year ||
                            at_one_year->completed_years != 1 ||
                            at_one_year->month_index != 0 ||
                            at_one_year->year.house != 2 ||
                            at_one_year->month.house != 2 ||
                            at_one_year->day_index != 0 ||
                            at_one_year->day.sign !=
                                at_one_year->month.sign ||
                            at_one_year->day.house != 2 ||
                            !ascendant_zodiac ||
                            at_one_year->year.sign !=
                                static_cast<qizheng::western::ZodiacSign>(
                                    (static_cast<std::size_t>(
                                         ascendant_zodiac->sign) +
                                     1) %
                                    12)) {
                            std::puts(
                                "western profection year mismatch");
                            ++failures;
                        }
                        const qizheng::western::BodyPosition*
                            sun_position =
                            nullptr;
                        for (const auto& position :
                             natal->bodies) {
                            if (position.body ==
                                qizheng::Body::Sun) {
                                sun_position = &position;
                                break;
                            }
                        }
                        if (sun_position != nullptr) {
                            qizheng::western::ProfectionOptions
                                sun_origin;
                            sun_origin.origin_longitude_deg =
                                sun_position->ecliptic
                                    .longitude_deg;
                            const auto at_sun_origin =
                                qizheng::western::profection_at(
                                    *natal, natal_jd,
                                    sun_origin);
                            const auto sun_zodiac =
                                qizheng::western::zodiac_position(
                                    sun_position->ecliptic
                                        .longitude_deg);
                            if (!at_sun_origin ||
                                !sun_zodiac ||
                                at_sun_origin->origin_zodiac.sign !=
                                    sun_zodiac->sign ||
                                at_sun_origin->year.sign !=
                                    sun_zodiac->sign ||
                                at_sun_origin->year.house != 1 ||
                                at_sun_origin->day_index != 0 ||
                                at_sun_origin->day.sign !=
                                    at_sun_origin->month.sign ||
                                at_sun_origin->day.house != 1) {
                                std::puts(
                                    "western profection Sun origin mismatch");
                                ++failures;
                            }
                        }
                        qizheng::western::ProfectionOptions
                            converse;
                        converse.direction =
                            qizheng::western::ProfectionDirection::Converse;
                        const auto converse_year =
                            qizheng::western::profection_at(
                                *natal, natal_jd + year_days,
                                converse);
                        if (!converse_year ||
                            !ascendant_zodiac ||
                            converse_year->year.sign !=
                                static_cast<qizheng::western::ZodiacSign>(
                                    (static_cast<std::size_t>(
                                         ascendant_zodiac->sign) +
                                     11) %
                                    12) ||
                            converse_year->day_index != 0 ||
                            converse_year->day.sign !=
                                converse_year->year.sign ||
                            converse_year->day.house != 2) {
                            std::puts(
                                "western profection converse mismatch");
                            ++failures;
                        }
                        const auto at_first_day =
                            qizheng::western::profection_at(
                                *natal,
                                natal_jd + year_days / 144.0);
                        if (!at_first_day ||
                            at_first_day->completed_years != 0 ||
                            at_first_day->month_index != 0 ||
                            at_first_day->day_index != 1 ||
                            !ascendant_zodiac ||
                            at_first_day->day.sign !=
                                static_cast<
                                    qizheng::western::ZodiacSign>(
                                    (static_cast<std::size_t>(
                                         ascendant_zodiac->sign) +
                                     1) %
                                    12) ||
                            at_first_day->day.house != 2) {
                            std::puts(
                                "western profection first day mismatch");
                            ++failures;
                        }
                        const double kMonth13 =
                            year_days / 13.0;
                        const double kDay13 =
                            year_days / 169.0;
                        qizheng::western::ProfectionOptions
                            thirteen;
                        thirteen.division =
                            qizheng::western::ProfectionDivision::
                                ThirteenEqual;
                        const auto thirteen_birth =
                            qizheng::western::profection_at(
                                *natal, natal_jd, thirteen);
                        if (!thirteen_birth ||
                            !ascendant_zodiac ||
                            thirteen_birth->division !=
                                qizheng::western::ProfectionDivision::
                                    ThirteenEqual ||
                            thirteen_birth->month_index != 0 ||
                            thirteen_birth->day_index != 0 ||
                            thirteen_birth->day.sign !=
                                thirteen_birth->month.sign ||
                            !near(
                                thirteen_birth->month
                                    .end_jd_tdb,
                                natal_jd + kMonth13,
                                1e-9) ||
                            !near(
                                thirteen_birth->day
                                    .end_jd_tdb,
                                natal_jd + kDay13,
                                1e-9)) {
                            std::puts(
                                "western profection thirteen birth mismatch");
                            ++failures;
                        }
                        const auto thirteen_first_day =
                            qizheng::western::profection_at(
                                *natal,
                                natal_jd + kDay13,
                                thirteen);
                        if (!thirteen_first_day ||
                            !ascendant_zodiac ||
                            thirteen_first_day->month_index !=
                                0 ||
                            thirteen_first_day->day_index !=
                                1 ||
                            thirteen_first_day->day.sign !=
                                static_cast<
                                    qizheng::western::ZodiacSign>(
                                    (static_cast<std::size_t>(
                                         ascendant_zodiac->sign) +
                                     1) %
                                    12) ||
                            thirteen_first_day->day.house !=
                                2) {
                            std::puts(
                                "western profection thirteen first day mismatch");
                            ++failures;
                        }
                        const auto thirteen_last_month =
                            qizheng::western::profection_at(
                                *natal,
                                natal_jd + 12.0 * kMonth13,
                                thirteen);
                        if (!thirteen_last_month ||
                            !ascendant_zodiac ||
                            thirteen_last_month->month_index !=
                                12 ||
                            thirteen_last_month->year.sign !=
                                ascendant_zodiac->sign ||
                            thirteen_last_month->month.sign !=
                                ascendant_zodiac->sign ||
                            thirteen_last_month->month.house !=
                                1 ||
                            thirteen_last_month->day_index !=
                                0 ||
                            thirteen_last_month->day.sign !=
                                thirteen_last_month->month
                                    .sign ||
                            !near(
                                thirteen_last_month->month
                                    .end_jd_tdb,
                                natal_jd + year_days,
                                1e-9)) {
                            std::puts(
                                "western profection thirteen last month mismatch");
                            ++failures;
                        }
                        const auto thirteen_next_year =
                            qizheng::western::profection_at(
                                *natal,
                                natal_jd + year_days,
                                thirteen);
                        if (!thirteen_next_year ||
                            !ascendant_zodiac ||
                            thirteen_next_year
                                    ->completed_years !=
                                1 ||
                            thirteen_next_year->month_index !=
                                0 ||
                            thirteen_next_year->year.sign !=
                                static_cast<
                                    qizheng::western::ZodiacSign>(
                                    (static_cast<std::size_t>(
                                         ascendant_zodiac->sign) +
                                     1) %
                                    12) ||
                            thirteen_next_year->day_index !=
                                0 ||
                            thirteen_next_year->day.sign !=
                                thirteen_next_year->month
                                    .sign ||
                            thirteen_next_year->month.house !=
                                2) {
                            std::puts(
                                "western profection thirteen year boundary mismatch");
                            ++failures;
                        }
                        qizheng::western::ProfectionOptions
                            thirteen_converse;
                        thirteen_converse.division =
                            qizheng::western::ProfectionDivision::
                                ThirteenEqual;
                        thirteen_converse.direction =
                            qizheng::western::ProfectionDirection::
                                Converse;
                        const auto thirteen_converse_month =
                            qizheng::western::profection_at(
                                *natal,
                                natal_jd + kMonth13,
                                thirteen_converse);
                        if (!thirteen_converse_month ||
                            !ascendant_zodiac ||
                            thirteen_converse_month
                                    ->month_index !=
                                1 ||
                            thirteen_converse_month->month
                                    .sign !=
                                static_cast<
                                    qizheng::western::ZodiacSign>(
                                    (static_cast<std::size_t>(
                                         ascendant_zodiac->sign) +
                                     11) %
                                    12) ||
                            thirteen_converse_month->month
                                    .house !=
                                2 ||
                            thirteen_converse_month->day_index !=
                                0 ||
                            thirteen_converse_month->day
                                    .sign !=
                                thirteen_converse_month->month
                                    .sign) {
                            std::puts(
                                "western profection thirteen converse mismatch");
                            ++failures;
                        }
                        if (qizheng::western::profection_at(
                                *natal, natal_jd - 1.0)) {
                            std::puts(
                                "western profection accepted target before birth");
                            ++failures;
                        }
                        const auto medieval_birth =
                            qizheng::western::medieval_profection_at(
                                *natal, natal_jd);
                        const auto medieval_one_year =
                            qizheng::western::medieval_profection_at(
                                *natal, natal_jd + year_days);
                        const auto medieval_12_5 =
                            qizheng::western::medieval_profection_at(
                                *natal,
                                natal_jd + 12.5 * year_days);
                        const auto progressed_12_5 =
                            qizheng::western::zodiac_position(
                                normalize_degrees(
                                natal->angles.ascendant_deg +
                                375.0));
                        if (!ascendant_zodiac || !at_birth ||
                            !at_one_year || !medieval_birth ||
                            !medieval_one_year || !medieval_12_5 ||
                            !progressed_12_5 ||
                            medieval_birth->completed_years != 0 ||
                            !near(medieval_birth->shift_deg,
                                  0.0, 1e-12) ||
                            !near(
                                medieval_birth->origin_longitude_deg,
                                normalize_degrees(
                                    natal->angles.ascendant_deg),
                                1e-9) ||
                            medieval_birth->origin_zodiac.sign !=
                                ascendant_zodiac->sign ||
                            !near(
                                medieval_birth
                                    ->origin_zodiac.degree_in_sign,
                                ascendant_zodiac->degree_in_sign,
                                1e-9) ||
                            !near(
                                medieval_birth
                                    ->progressed_longitude_deg,
                                normalize_degrees(
                                    natal->angles.ascendant_deg),
                                1e-9) ||
                            medieval_birth->progressed_zodiac.sign !=
                                ascendant_zodiac->sign ||
                            medieval_birth->year_sign !=
                                at_birth->year.sign ||
                            medieval_birth->year_ruler !=
                                at_birth->year.ruler ||
                            medieval_one_year->completed_years != 1 ||
                            !near(medieval_one_year->shift_deg,
                                  30.0, 1e-9) ||
                            !near(
                                medieval_one_year
                                    ->progressed_longitude_deg,
                                normalize_degrees(
                                    natal->angles.ascendant_deg +
                                    30.0),
                                1e-9) ||
                            medieval_one_year->year_sign !=
                                at_one_year->year.sign ||
                            medieval_one_year->year_ruler !=
                                at_one_year->year.ruler ||
                            medieval_12_5->completed_years != 12 ||
                            !near(medieval_12_5->shift_deg,
                                  375.0, 1e-9) ||
                            !near(
                                medieval_12_5
                                    ->progressed_longitude_deg,
                                normalize_degrees(
                                    natal->angles.ascendant_deg +
                                    375.0),
                                1e-9) ||
                            medieval_12_5->year_sign !=
                                at_birth->year.sign ||
                            medieval_12_5->year_ruler !=
                                at_birth->year.ruler ||
                            !near(
                                medieval_12_5
                                    ->progressed_zodiac
                                    .degree_in_sign,
                                progressed_12_5
                                    ->degree_in_sign,
                                1e-9) ||
                            medieval_12_5->progressed_zodiac.sign !=
                                progressed_12_5->sign) {
                            std::puts(
                                "western medieval profection mismatch");
                            ++failures;
                        }
                        if (qizheng::western::
                                medieval_profection_at(
                                *natal, natal_jd - 1.0)) {
                            std::puts(
                                "western medieval profection accepted target before birth");
                            ++failures;
                        }
                    }
                }
                {
                    using qizheng::western::AspectKind;
                    using qizheng::western::
                        MedievalProfectionAspectOptions;
                    using qizheng::western::ProfectionDirection;
                    const auto events =
                        qizheng::western::
                            medieval_profection_aspects(
                                *natal);
                    if (!events || events->empty()) {
                        std::puts(
                            "western medieval profection "
                            "aspects missing");
                        ++failures;
                    } else {
                        bool valid = true;
                        double last_age = -1.0;
                        std::size_t last_body = 0;
                        std::size_t last_aspect = 0;
                        for (const auto& event :
                             *events) {
                            if (!(event.age_years >= 0.0) ||
                                event.age_years > 100.0) {
                                valid = false;
                                break;
                            }
                            const std::size_t body_index =
                                static_cast<std::size_t>(
                                    event.body);
                            const std::size_t
                                aspect_index =
                                    static_cast<std::size_t>(
                                        event.aspect);
                            if (event.age_years < last_age) {
                                valid = false;
                                break;
                            }
                            if (event.age_years ==
                                last_age) {
                                if (body_index <
                                        last_body ||
                                    (body_index ==
                                         last_body &&
                                     aspect_index <
                                         last_aspect)) {
                                    valid = false;
                                    break;
                                }
                            }
                            last_age = event.age_years;
                            last_body = body_index;
                            last_aspect = aspect_index;
                            if (body_index >= 7) {
                                valid = false;
                                break;
                            }
                            if (event.aspect !=
                                    AspectKind::Conjunction &&
                                event.aspect !=
                                    AspectKind::Sextile &&
                                event.aspect !=
                                    AspectKind::Square &&
                                event.aspect !=
                                    AspectKind::Trine &&
                                event.aspect !=
                                    AspectKind::Opposition) {
                                valid = false;
                                break;
                            }
                            if (!near(
                                    event.jd_tdb,
                                    natal->request.jd_tdb +
                                        event.age_years *
                                            365.2422,
                                    1e-6)) {
                                valid = false;
                                break;
                            }
                            const auto at =
                                qizheng::western::
                                    medieval_profection_at(
                                        *natal,
                                        event.jd_tdb);
                            if (!at ||
                                std::abs(std::remainder(
                                    at->progressed_longitude_deg -
                                        event
                                            .progressed_longitude_deg,
                                    360.0)) > 1e-6) {
                                valid = false;
                                break;
                            }
                        }
                        if (!valid) {
                            std::puts(
                                "western medieval "
                                "profection aspects "
                                "mismatch");
                            ++failures;
                        }
                    }
                    MedievalProfectionAspectOptions
                        reverse;
                    reverse.direction =
                        ProfectionDirection::Converse;
                    const auto reverse_events =
                        qizheng::western::
                            medieval_profection_aspects(
                                *natal, reverse);
                    if (!reverse_events ||
                        reverse_events->empty()) {
                        std::puts(
                            "western medieval profection "
                            "aspects converse missing");
                        ++failures;
                    }
                }
                {
                    using qizheng::western::ChartPoint;
                    using qizheng::western::
                        MedievalProfectionOptions;
                    using qizheng::western::
                        ProfectionDirection;
                    const double natal_jd =
                        natal->request.jd_tdb;
                    const double target =
                        natal_jd + 5.0 * 365.2422;
                    const auto profection =
                        qizheng::western::
                            medieval_profection_at(
                                *natal, target);
                    const auto points =
                        qizheng::western::
                            medieval_profection_points(
                                *natal, target);
                    if (!profection || !points ||
                        points->size() !=
                            qizheng::western::
                                kChartPointCount) {
                        std::puts(
                            "western medieval profection "
                            "points missing");
                        ++failures;
                    } else {
                        bool valid = true;
                        for (std::size_t index = 0;
                             index < qizheng::western::
                                         kBodyCount;
                             ++index) {
                            const auto& point =
                                points->at(index);
                            if (point.point !=
                                static_cast<ChartPoint>(
                                    index)) {
                                valid = false;
                                break;
                            }
                            const double natal_longitude =
                                natal->bodies[index]
                                    .ecliptic
                                    .longitude_deg;
                            const double expected =
                                normalize_degrees(
                                    natal_longitude +
                                    profection->shift_deg);
                            if (!near(
                                    point.natal_longitude_deg,
                                    normalize_degrees(
                                        natal_longitude),
                                    1e-9) ||
                                !near(
                                    point.progressed_longitude_deg,
                                    expected, 1e-9)) {
                                valid = false;
                                break;
                            }
                        }
                        const std::array<double, 2>
                            angle_natal = {
                                natal->angles
                                    .ascendant_deg,
                                natal->angles
                                    .midheaven_deg};
                        for (std::size_t index = 0;
                             index < 2; ++index) {
                            const auto& point =
                                points->at(
                                    qizheng::western::
                                        kBodyCount +
                                    index);
                            if (point.point !=
                                static_cast<ChartPoint>(
                                    qizheng::western::
                                        kBodyCount +
                                    index)) {
                                valid = false;
                                break;
                            }
                            const double expected =
                                normalize_degrees(
                                    angle_natal[index] +
                                    profection->shift_deg);
                            if (!near(
                                    point.natal_longitude_deg,
                                    normalize_degrees(
                                        angle_natal[index]),
                                    1e-9) ||
                                !near(
                                    point.progressed_longitude_deg,
                                    expected, 1e-9)) {
                                valid = false;
                                break;
                            }
                        }
                        if (!valid) {
                            std::puts(
                                "western medieval profection "
                                "points mismatch");
                            ++failures;
                        }
                        MedievalProfectionOptions reverse;
                        reverse.direction =
                            ProfectionDirection::Converse;
                        const auto reverse_points =
                            qizheng::western::
                                medieval_profection_points(
                                    *natal, target, reverse);
                        if (!reverse_points ||
                            reverse_points->size() !=
                                qizheng::western::
                                    kChartPointCount ||
                            reverse_points->at(0)
                                    .progressed_longitude_deg ==
                                points->at(0)
                                    .progressed_longitude_deg) {
                            std::puts(
                                "western medieval profection "
                                "points converse missing");
                            ++failures;
                        }
                    }
                }
                {
                    using qizheng::western::AspectKind;
                    using qizheng::western::ChartPoint;
                    using qizheng::western::
                        MedievalProfectionAspectOptions;
                    using qizheng::western::
                        ProfectionDirection;
                    const double natal_jd =
                        natal->request.jd_tdb;
                    const auto angle_events =
                        qizheng::western::
                            medieval_profection_angle_aspects(
                                *natal);
                    if (!angle_events ||
                        angle_events->empty()) {
                        std::puts(
                            "western medieval profection "
                            "angle aspects missing");
                        ++failures;
                    } else {
                        bool valid = true;
                        double last_age = -1.0;
                        std::size_t last_point = 0;
                        std::size_t last_aspect = 0;
                        for (const auto& event :
                             *angle_events) {
                            if (event.age_years <
                                last_age) {
                                valid = false;
                                break;
                            }
                            if (event.age_years ==
                                last_age) {
                                const std::size_t point =
                                    static_cast<std::size_t>(
                                        event.point);
                                const std::size_t aspect =
                                    static_cast<std::size_t>(
                                        event.aspect);
                                if (point < last_point ||
                                    (point == last_point &&
                                     aspect <
                                         last_aspect)) {
                                    valid = false;
                                    break;
                                }
                            }
                            if (event.point !=
                                    ChartPoint::Ascendant &&
                                event.point !=
                                    ChartPoint::Midheaven) {
                                valid = false;
                                break;
                            }
                            last_age = event.age_years;
                            last_point =
                                static_cast<std::size_t>(
                                    event.point);
                            last_aspect =
                                static_cast<std::size_t>(
                                    event.aspect);
                            if (!near(
                                    event.jd_tdb,
                                    natal_jd +
                                        event.age_years *
                                            365.2422,
                                    1e-9)) {
                                valid = false;
                                break;
                            }
                            const auto progressed =
                                qizheng::western::
                                    medieval_profection_at(
                                        *natal,
                                        event.jd_tdb);
                            if (!progressed) {
                                valid = false;
                                break;
                            }
                            const double wrap =
                                normalize_degrees(
                                    progressed
                                            ->progressed_longitude_deg -
                                    event
                                        .progressed_longitude_deg);
                            if (std::min(
                                    wrap,
                                    360.0 - wrap) >
                                1e-9) {
                                valid = false;
                                break;
                            }
                            const double target =
                                event.point ==
                                        ChartPoint::Ascendant
                                    ? natal->angles
                                          .ascendant_deg
                                    : natal->angles
                                          .midheaven_deg;
                            const double raw_difference =
                                normalize_degrees(
                                    event
                                            .progressed_longitude_deg -
                                    target);
                            const double separation =
                                std::min(
                                    raw_difference,
                                    360.0 -
                                        raw_difference);
                            double exact = 0.0;
                            switch (event.aspect) {
                            case AspectKind::Conjunction:
                                exact = 0.0;
                                break;
                            case AspectKind::Sextile:
                                exact = 60.0;
                                break;
                            case AspectKind::Square:
                                exact = 90.0;
                                break;
                            case AspectKind::Trine:
                                exact = 120.0;
                                break;
                            case AspectKind::Opposition:
                                exact = 180.0;
                                break;
                            default:
                                valid = false;
                                break;
                            }
                            if (!valid ||
                                !near(separation, exact,
                                      1e-9)) {
                                valid = false;
                                break;
                            }
                        }
                        if (!valid) {
                            std::puts(
                                "western medieval profection "
                                "angle aspects mismatch");
                            ++failures;
                        }
                    }
                    MedievalProfectionAspectOptions
                        reverse;
                    reverse.direction =
                        ProfectionDirection::Converse;
                    const auto reverse_angles =
                        qizheng::western::
                            medieval_profection_angle_aspects(
                                *natal, reverse);
                    if (!reverse_angles ||
                        reverse_angles->empty()) {
                        std::puts(
                            "western medieval profection "
                            "angle aspects converse missing");
                        ++failures;
                    }
                }
                {
                    using qizheng::western::AspectKind;
                    using qizheng::western::LotKind;
                    using qizheng::western::
                        MedievalProfectionAspectOptions;
                    using qizheng::western::
                        ProfectionDirection;
                    const double natal_jd =
                        natal->request.jd_tdb;
                    const auto fortune =
                        qizheng::western::
                            part_of_fortune(*natal);
                    if (!fortune) {
                        std::fprintf(
                            stderr,
                            "western part of fortune for "
                            "lots: %s\n",
                            fortune.error().c_str());
                        ++failures;
                    } else {
                        const double spirit =
                            normalize_degrees(
                                2.0 *
                                    natal->angles
                                        .ascendant_deg -
                                *fortune);
                        const auto lot_events =
                            qizheng::western::
                                medieval_profection_lot_aspects(
                                    *natal);
                        if (!lot_events ||
                            lot_events->empty()) {
                            std::puts(
                                "western medieval profection "
                                "lot aspects missing");
                            ++failures;
                        } else {
                            bool valid = true;
                            double last_age = -1.0;
                            std::size_t last_lot = 0;
                            std::size_t last_aspect = 0;
                            for (const auto& event :
                                 *lot_events) {
                                if (event.age_years <
                                    last_age) {
                                    valid = false;
                                    break;
                                }
                                if (event.age_years ==
                                    last_age) {
                                    const std::size_t lot =
                                        static_cast<std::size_t>(
                                            event.lot);
                                    const std::size_t aspect =
                                        static_cast<std::size_t>(
                                            event.aspect);
                                    if (lot < last_lot ||
                                        (lot == last_lot &&
                                         aspect <
                                             last_aspect)) {
                                        valid = false;
                                        break;
                                    }
                                }
                                last_age = event.age_years;
                                last_lot =
                                    static_cast<std::size_t>(
                                        event.lot);
                                last_aspect =
                                    static_cast<std::size_t>(
                                        event.aspect);
                                if (event.lot !=
                                        LotKind::Fortune &&
                                    event.lot !=
                                        LotKind::Spirit) {
                                    valid = false;
                                    break;
                                }
                                if (!near(
                                        event.jd_tdb,
                                        natal_jd +
                                            event.age_years *
                                                365.2422,
                                        1e-9)) {
                                    valid = false;
                                    break;
                                }
                                const auto progressed =
                                    qizheng::western::
                                        medieval_profection_at(
                                            *natal,
                                            event.jd_tdb);
                                if (!progressed) {
                                    valid = false;
                                    break;
                                }
                                const double wrap =
                                    normalize_degrees(
                                        progressed
                                                ->progressed_longitude_deg -
                                        event
                                            .progressed_longitude_deg);
                                if (std::min(
                                        wrap,
                                        360.0 - wrap) >
                                    1e-9) {
                                    valid = false;
                                    break;
                                }
                                const double target =
                                    event.lot ==
                                            LotKind::Fortune
                                        ? *fortune
                                        : spirit;
                                const double raw_difference =
                                    normalize_degrees(
                                        event
                                                .progressed_longitude_deg -
                                        target);
                                const double separation =
                                    std::min(
                                        raw_difference,
                                        360.0 -
                                            raw_difference);
                                double exact = 0.0;
                                switch (event.aspect) {
                                case AspectKind::Conjunction:
                                    exact = 0.0;
                                    break;
                                case AspectKind::Sextile:
                                    exact = 60.0;
                                    break;
                                case AspectKind::Square:
                                    exact = 90.0;
                                    break;
                                case AspectKind::Trine:
                                    exact = 120.0;
                                    break;
                                case AspectKind::Opposition:
                                    exact = 180.0;
                                    break;
                                default:
                                    valid = false;
                                    break;
                                }
                                if (!valid ||
                                    !near(separation, exact,
                                          1e-9)) {
                                    valid = false;
                                    break;
                                }
                            }
                            if (!valid) {
                                std::puts(
                                    "western medieval profection "
                                    "lot aspects mismatch");
                                ++failures;
                            }
                        }
                        MedievalProfectionAspectOptions
                            reverse;
                        reverse.direction =
                            ProfectionDirection::Converse;
                        const auto reverse_lots =
                            qizheng::western::
                                medieval_profection_lot_aspects(
                                    *natal, reverse);
                        if (!reverse_lots ||
                            reverse_lots->empty()) {
                            std::puts(
                                "western medieval profection "
                                "lot aspects converse missing");
                            ++failures;
                        }
                    }
                }
                {
                    using qizheng::western::AspectKind;
                    using qizheng::western::LotKind;
                    using qizheng::western::
                        MedievalProfectionAspectOptions;
                    using qizheng::western::
                        ProfectionDirection;
                    const double natal_jd =
                        natal->request.jd_tdb;
                    const auto lots =
                        qizheng::western::
                            hermetic_lots(*natal);
                    if (!lots) {
                        std::fprintf(
                            stderr,
                            "western hermetic lots for "
                            "profection: %s\n",
                            lots.error().c_str());
                        ++failures;
                    } else {
                        const auto lot_events =
                            qizheng::western::
                                medieval_profection_hermetic_lot_aspects(
                                    *natal);
                        if (!lot_events ||
                            lot_events->empty()) {
                            std::puts(
                                "western medieval profection "
                                "hermetic lot aspects missing");
                            ++failures;
                        } else {
                            bool valid = true;
                            double last_age = -1.0;
                            std::size_t last_lot = 0;
                            std::size_t last_aspect = 0;
                            for (const auto& event :
                                 *lot_events) {
                                if (event.age_years <
                                    last_age) {
                                    valid = false;
                                    break;
                                }
                                if (event.age_years ==
                                    last_age) {
                                    const std::size_t lot =
                                        static_cast<std::size_t>(
                                            event.lot);
                                    const std::size_t aspect =
                                        static_cast<std::size_t>(
                                            event.aspect);
                                    if (lot < last_lot ||
                                        (lot == last_lot &&
                                         aspect <
                                             last_aspect)) {
                                        valid = false;
                                        break;
                                    }
                                }
                                last_age = event.age_years;
                                last_lot =
                                    static_cast<std::size_t>(
                                        event.lot);
                                last_aspect =
                                    static_cast<std::size_t>(
                                        event.aspect);
                                const std::size_t lot_index =
                                    static_cast<std::size_t>(
                                        event.lot);
                                if (lot_index >=
                                    lots->positions.size()) {
                                    valid = false;
                                    break;
                                }
                                const double target =
                                    lots->positions
                                        [lot_index]
                                            .longitude_deg;
                                if (!near(
                                        event.jd_tdb,
                                        natal_jd +
                                            event.age_years *
                                                365.2422,
                                        1e-9)) {
                                    valid = false;
                                    break;
                                }
                                const auto progressed =
                                    qizheng::western::
                                        medieval_profection_at(
                                            *natal,
                                            event.jd_tdb);
                                if (!progressed) {
                                    valid = false;
                                    break;
                                }
                                const double wrap =
                                    normalize_degrees(
                                        progressed
                                                ->progressed_longitude_deg -
                                        event
                                            .progressed_longitude_deg);
                                if (std::min(
                                        wrap,
                                        360.0 - wrap) >
                                    1e-9) {
                                    valid = false;
                                    break;
                                }
                                const double raw_difference =
                                    normalize_degrees(
                                        event
                                                .progressed_longitude_deg -
                                        target);
                                const double separation =
                                    std::min(
                                        raw_difference,
                                        360.0 -
                                            raw_difference);
                                double exact = 0.0;
                                switch (event.aspect) {
                                case AspectKind::Conjunction:
                                    exact = 0.0;
                                    break;
                                case AspectKind::Sextile:
                                    exact = 60.0;
                                    break;
                                case AspectKind::Square:
                                    exact = 90.0;
                                    break;
                                case AspectKind::Trine:
                                    exact = 120.0;
                                    break;
                                case AspectKind::Opposition:
                                    exact = 180.0;
                                    break;
                                default:
                                    valid = false;
                                    break;
                                }
                                if (!valid ||
                                    !near(separation, exact,
                                          1e-9)) {
                                    valid = false;
                                    break;
                                }
                            }
                            if (!valid) {
                                std::puts(
                                    "western medieval profection "
                                    "hermetic lot aspects "
                                    "mismatch");
                                ++failures;
                            }
                        }
                        MedievalProfectionAspectOptions
                            reverse;
                        reverse.direction =
                            ProfectionDirection::Converse;
                        const auto reverse_lots =
                            qizheng::western::
                                medieval_profection_hermetic_lot_aspects(
                                    *natal, reverse);
                        if (!reverse_lots ||
                            reverse_lots->empty()) {
                            std::puts(
                                "western medieval profection "
                                "hermetic lot aspects converse "
                                "missing");
                            ++failures;
                        }
                    }
                }
                {
                    using qizheng::western::
                        ProfectionDirection;
                    using qizheng::western::
                        SolarProfectionOptions;
                    const double natal_jd =
                        natal->request.jd_tdb;
                    const qizheng::western::BodyPosition* sun =
                        nullptr;
                    for (const auto& position :
                         natal->bodies) {
                        if (position.body ==
                            qizheng::Body::Sun) {
                            sun = &position;
                            break;
                        }
                    }
                    const auto ascendant =
                        qizheng::western::zodiac_position(
                            natal->angles.ascendant_deg);
                    if (sun == nullptr || !ascendant) {
                        std::puts(
                            "western solar profection fixture "
                            "missing Sun or ascendant");
                        ++failures;
                    } else {
                        const double natal_sun =
                            sun->ecliptic.longitude_deg;
                        const auto first_return =
                            qizheng::western::find_return(
                                *ephemeris,
                                qizheng::western::
                                    ReturnBody::Sun,
                                natal_sun,
                                natal_jd + 365.2422,
                                3.0);
                        const auto second_return =
                            qizheng::western::find_return(
                                *ephemeris,
                                qizheng::western::
                                    ReturnBody::Sun,
                                natal_sun,
                                natal_jd + 2.0 * 365.2422,
                                3.0);
                        if (!first_return ||
                            !second_return) {
                            std::fprintf(
                                stderr,
                                "western solar profection returns: %s\n",
                                first_return
                                    ? second_return
                                          .error()
                                          .c_str()
                                    : first_return
                                          .error()
                                          .c_str());
                            ++failures;
                        } else {
                            const double first =
                                first_return->jd_tdb;
                            const double second =
                                second_return->jd_tdb;
                            const auto birth =
                                qizheng::western::
                                    solar_profection_at(
                                        *ephemeris, *natal,
                                        natal_jd);
                            const auto first_year =
                                qizheng::western::
                                    solar_profection_at(
                                        *ephemeris, *natal,
                                        first + 1.0);
                            const auto second_year =
                                qizheng::western::
                                    solar_profection_at(
                                        *ephemeris, *natal,
                                        second + 1.0);
                            const double first_month_lon =
                                normalize_degrees(
                                    natal_sun + 30.0);
                            const double second_month_lon =
                                normalize_degrees(
                                    natal_sun + 60.0);
                            const auto birth_month_end =
                                qizheng::western::
                                    find_return(
                                        *ephemeris,
                                        qizheng::western::
                                            ReturnBody::Sun,
                                        first_month_lon,
                                        natal_jd + 30.0,
                                        30.0);
                            const auto first_month_end =
                                qizheng::western::
                                    find_return(
                                        *ephemeris,
                                        qizheng::western::
                                            ReturnBody::Sun,
                                        first_month_lon,
                                        first + 30.0,
                                        30.0);
                            const double direct_mid =
                                first + 40.0;
                            const auto direct_mid_result =
                                qizheng::western::
                                    solar_profection_at(
                                        *ephemeris, *natal,
                                        direct_mid);
                            const auto direct_month_start =
                                qizheng::western::
                                    find_return(
                                        *ephemeris,
                                        qizheng::western::
                                            ReturnBody::Sun,
                                        first_month_lon,
                                        direct_mid, 30.0);
                            const auto direct_month_end =
                                qizheng::western::
                                    find_return(
                                        *ephemeris,
                                        qizheng::western::
                                            ReturnBody::Sun,
                                        second_month_lon,
                                        direct_mid, 30.0);
                            if (!birth || !first_year ||
                                !second_year ||
                                !birth_month_end ||
                                !first_month_end ||
                                !direct_mid_result ||
                                !direct_month_start ||
                                !direct_month_end) {
                                std::puts(
                                    "western solar profection "
                                    "basic result failed");
                                ++failures;
                            } else {
                                const std::size_t asc_index =
                                    static_cast<std::size_t>(
                                        ascendant->sign);
                                const auto year_sign_one =
                                    static_cast<
                                        qizheng::western::
                                            ZodiacSign>(
                                        (asc_index + 1) %
                                        12);
                                const auto year_sign_two =
                                    static_cast<
                                        qizheng::western::
                                            ZodiacSign>(
                                        (asc_index + 2) %
                                        12);
                                const auto month_sign_mid =
                                    static_cast<
                                        qizheng::western::
                                            ZodiacSign>(
                                        (asc_index + 2) %
                                        12);
                                const auto mid_sun =
                                    ephemeris->
                                        apparent_geocentric_ecliptic(
                                            qizheng::Body::Sun,
                                            direct_mid);
                                const double mid_sun_longitude =
                                    mid_sun
                                        ? mid_sun->longitude_deg
                                        : std::nan("");
                                bool valid =
                                    mid_sun &&
                                    birth->completed_years ==
                                        0 &&
                                    birth->month_index == 0 &&
                                    near(
                                        birth->year.start_jd_tdb,
                                        natal_jd, 1e-9) &&
                                    near(
                                        birth->month.start_jd_tdb,
                                        natal_jd, 1e-9) &&
                                    near(
                                        birth->year.end_jd_tdb,
                                        first, 1e-6) &&
                                    near(
                                        birth->month.end_jd_tdb,
                                        birth_month_end->jd_tdb,
                                        1e-4) &&
                                    near(
                                        birth->sun_advance_deg,
                                        0.0, 1e-6) &&
                                    birth->year.house == 1 &&
                                    birth->month.house == 1 &&
                                    birth->year.sign ==
                                        ascendant->sign &&
                                    birth->month.sign ==
                                        ascendant->sign &&
                                    first_year->completed_years ==
                                        1 &&
                                    first_year->month_index == 0 &&
                                    first_year->year.house ==
                                        2 &&
                                    first_year->month.house ==
                                        2 &&
                                    first_year->year.sign ==
                                        year_sign_one &&
                                    first_year->month.sign ==
                                        year_sign_one &&
                                    near(
                                        first_year
                                            ->year.start_jd_tdb,
                                        first, 1e-6) &&
                                    near(
                                        first_year
                                            ->year.end_jd_tdb,
                                        second, 1e-6) &&
                                    near(
                                        first_year
                                            ->month.start_jd_tdb,
                                        first, 1e-6) &&
                                    near(
                                        first_year
                                            ->month.end_jd_tdb,
                                        first_month_end
                                            ->jd_tdb,
                                        1e-4) &&
                                    second_year
                                            ->completed_years ==
                                        2 &&
                                    second_year->month_index ==
                                        0 &&
                                    second_year->year.house ==
                                        3 &&
                                    second_year->year.sign ==
                                        year_sign_two &&
                                    second_year->month.sign ==
                                        year_sign_two &&
                                    near(
                                        second_year
                                            ->year.start_jd_tdb,
                                        second, 1e-6) &&
                                    direct_mid_result
                                            ->completed_years ==
                                        1 &&
                                    direct_mid_result
                                            ->month_index ==
                                        1 &&
                                    direct_mid_result
                                            ->year.sign ==
                                        year_sign_one &&
                                    direct_mid_result
                                            ->month.house ==
                                        3 &&
                                    direct_mid_result
                                            ->month.sign ==
                                        month_sign_mid &&
                                    near(
                                        direct_mid_result
                                            ->month.start_jd_tdb,
                                        direct_month_start
                                            ->jd_tdb,
                                        1e-4) &&
                                    near(
                                        direct_mid_result
                                            ->month.end_jd_tdb,
                                        direct_month_end
                                            ->jd_tdb,
                                        1e-4) &&
                                    near(
                                        direct_mid_result
                                            ->natal_sun_longitude_deg,
                                        natal_sun, 1e-12) &&
                                    near(
                                        direct_mid_result
                                            ->target_sun_longitude_deg,
                                        mid_sun_longitude,
                                        1e-9) &&
                                    near(
                                        direct_mid_result
                                            ->sun_advance_deg,
                                        normalize_degrees(
                                            mid_sun_longitude -
                                                natal_sun),
                                        1e-9);
                                if (!valid) {
                                    std::puts(
                                        "western solar profection "
                                        "year/month mismatch");
                                    ++failures;
                                }
                                SolarProfectionOptions
                                    converse;
                                converse.origin_longitude_deg =
                                    0.0;
                                converse.direction =
                                    ProfectionDirection::Converse;
                                const auto converse_year =
                                    qizheng::western::
                                        solar_profection_at(
                                            *ephemeris,
                                            *natal,
                                            first + 1.0,
                                            converse);
                                const auto converse_month =
                                    qizheng::western::
                                        solar_profection_at(
                                            *ephemeris,
                                            *natal,
                                            direct_mid,
                                            converse);
                                if (!converse_year ||
                                    !converse_month ||
                                    converse_year
                                            ->origin_zodiac
                                            .sign !=
                                        static_cast<
                                            qizheng::western::
                                                ZodiacSign>(
                                            0) ||
                                    converse_year
                                            ->completed_years !=
                                        1 ||
                                    converse_year->year.house !=
                                        2 ||
                                    converse_year->year.sign !=
                                        static_cast<
                                            qizheng::western::
                                                ZodiacSign>(
                                            11) ||
                                    converse_year
                                            ->month_index !=
                                        0 ||
                                    converse_year->month.sign !=
                                        converse_year
                                            ->year.sign ||
                                    converse_month
                                            ->month_index !=
                                        1 ||
                                    converse_month
                                            ->month.house !=
                                        3 ||
                                    converse_month->month.sign !=
                                        static_cast<
                                            qizheng::western::
                                                ZodiacSign>(
                                            10)) {
                                    std::puts(
                                        "western solar profection "
                                        "converse mismatch");
                                    ++failures;
                                }
                                failures += expect_error(
                                    "solar profection before birth",
                                    qizheng::western::
                                        solar_profection_at(
                                            *ephemeris,
                                            *natal,
                                            natal_jd - 1.0));
                                failures += expect_error(
                                    "solar profection non-finite target",
                                    qizheng::western::
                                        solar_profection_at(
                                            *ephemeris,
                                            *natal,
                                            std::nan("")));
                                SolarProfectionOptions
                                    bad_direction;
                                bad_direction.direction =
                                    static_cast<
                                        ProfectionDirection>(
                                        99);
                                failures += expect_error(
                                    "solar profection invalid direction",
                                    qizheng::western::
                                        solar_profection_at(
                                            *ephemeris,
                                            *natal,
                                            first + 1.0,
                                            bad_direction));
                                SolarProfectionOptions
                                    bad_origin;
                                bad_origin
                                    .origin_longitude_deg =
                                    std::nan("");
                                failures += expect_error(
                                    "solar profection non-finite origin",
                                    qizheng::western::
                                        solar_profection_at(
                                            *ephemeris,
                                            *natal,
                                            first + 1.0,
                                            bad_origin));
                                auto missing_sun = *natal;
                                missing_sun.bodies[0].body =
                                    qizheng::Body::Earth;
                                failures += expect_error(
                                    "solar profection missing Sun",
                                    qizheng::western::
                                        solar_profection_at(
                                            *ephemeris,
                                            missing_sun,
                                            first + 1.0));
                                auto non_finite_sun = *natal;
                                non_finite_sun.bodies[0]
                                    .ecliptic.longitude_deg =
                                    std::nan("");
                                failures += expect_error(
                                    "solar profection non-finite Sun",
                                    qizheng::western::
                                        solar_profection_at(
                                            *ephemeris,
                                            non_finite_sun,
                                            first + 1.0));
                                auto missing_ascendant =
                                    *natal;
                                missing_ascendant.angles
                                    .ascendant_deg =
                                    std::nan("");
                                failures += expect_error(
                                    "solar profection missing ascendant",
                                    qizheng::western::
                                        solar_profection_at(
                                            *ephemeris,
                                            missing_ascendant,
                                            first + 1.0));
                                SolarProfectionOptions
                                    explicit_origin;
                                explicit_origin
                                    .origin_longitude_deg =
                                    0.0;
                                const auto with_explicit_origin =
                                    qizheng::western::
                                        solar_profection_at(
                                            *ephemeris,
                                            missing_ascendant,
                                            first + 1.0,
                                            explicit_origin);
                                if (!with_explicit_origin ||
                                    with_explicit_origin
                                            ->origin_zodiac
                                            .sign !=
                                        static_cast<
                                            qizheng::western::
                                                ZodiacSign>(
                                            0) ||
                                    with_explicit_origin
                                            ->year.house !=
                                        2) {
                                    std::puts(
                                        "solar profection explicit "
                                        "origin mismatch");
                                    ++failures;
                                }
                                failures += expect_error(
                                    "solar profection excessively large age",
                                    qizheng::western::
                                        solar_profection_at(
                                            *ephemeris,
                                            *natal,
                                            natal_jd + 1e300));
                                LinearSunProvider
                                    failing_solar_profection_provider;
                                failing_solar_profection_provider
                                    .fail_sun = true;
                                failures += expect_error(
                                    "solar profection provider failure",
                                    qizheng::western::
                                        solar_profection_at(
                                            failing_solar_profection_provider,
                                            *natal,
                                            first + 1.0));
                            }
                        }
                    }
                }
                {
                    const auto fortune =
                        qizheng::western::part_of_fortune(
                            *natal);
                    const auto releasing =
                        qizheng::western::zodiacal_releasing(
                            natal->request.jd_tdb,
                            fortune ? *fortune : 0.0,
                            25.0);
                    if (!fortune) {
                        std::fprintf(
                            stderr,
                            "western zodiacal releasing "
                            "fortune: %s\n",
                            fortune.error().c_str());
                        ++failures;
                    } else if (!releasing) {
                        std::fprintf(
                            stderr,
                            "western zodiacal releasing: %s\n",
                            releasing.error().c_str());
                        ++failures;
                    } else {
                        const auto fortune_zodiac =
                            qizheng::western::zodiac_position(
                                *fortune);
                        constexpr std::array<double, 12>
                            kYears = {
                                15.0, 8.0, 20.0, 25.0,
                                19.0, 20.0, 8.0, 15.0,
                                12.0, 27.0, 30.0, 12.0,
                            };
                        if (!fortune_zodiac ||
                            releasing->max_level != 2 ||
                            !near(
                                releasing->start_jd_tdb,
                                natal->request.jd_tdb,
                                0.0) ||
                            !near(
                                releasing->end_jd_tdb,
                                natal->request.jd_tdb +
                                    25.0 * 360.0,
                                1e-9) ||
                            releasing->start_zodiac.sign !=
                                fortune_zodiac->sign ||
                            releasing->periods.empty()) {
                            std::puts(
                                "western zodiacal releasing "
                                "metadata mismatch");
                            ++failures;
                        } else {
                            const auto& first =
                                releasing->periods.front();
                            const std::size_t sign =
                                static_cast<std::size_t>(
                                    first.sign);
                            const double expected_end =
                                std::min(
                                    natal->request.jd_tdb +
                                        kYears[sign] * 360.0,
                                    natal->request.jd_tdb +
                                        25.0 * 360.0);
                            if (first.level != 1 ||
                                first.sign !=
                                    fortune_zodiac->sign ||
                                !near(
                                    first.start_jd_tdb,
                                    natal->request.jd_tdb,
                                    0.0) ||
                                !near(
                                    first.end_jd_tdb,
                                    expected_end,
                                    1e-9) ||
                                first.children.empty() ||
                                first.children.front()
                                        .sign != first.sign ||
                                !near(
                                    first.children.front()
                                        .start_jd_tdb,
                                    first.start_jd_tdb,
                                    0.0) ||
                                !near(
                                    first.children.back()
                                        .end_jd_tdb,
                                    first.end_jd_tdb,
                                    1e-9)) {
                                std::puts(
                                    "western zodiacal "
                                    "releasing L1/L2 mismatch");
                                ++failures;
                            }

                            qizheng::western::ZodiacalReleasingOptions
                                deep_options;
                            deep_options.max_level = 4;
                            const auto deep_releasing =
                                qizheng::western::zodiacal_releasing(
                                    natal->request.jd_tdb,
                                    *fortune, 25.0,
                                    deep_options);
                            if (!deep_releasing) {
                                std::fprintf(
                                    stderr,
                                    "western zodiacal releasing "
                                    "deep: %s\n",
                                    deep_releasing.error()
                                        .c_str());
                                ++failures;
                            } else if (
                                deep_releasing->max_level !=
                                    4 ||
                                deep_releasing->periods.empty()) {
                                std::puts(
                                    "western zodiacal "
                                    "releasing deep metadata "
                                    "mismatch");
                                ++failures;
                            } else {
                                const auto& deep_root =
                                    deep_releasing->periods
                                        .front();
                                bool deep_ok =
                                    !deep_root.children
                                         .empty() &&
                                    !deep_root.children
                                         .front()
                                         .children.empty() &&
                                    !deep_root.children
                                         .front()
                                         .children.front()
                                         .children.empty();
                                if (deep_ok) {
                                    const auto& deep_l2 =
                                        deep_root.children
                                            .front();
                                    const auto& deep_l3 =
                                        deep_l2.children
                                            .front();
                                    const auto& deep_l4 =
                                        deep_l3.children
                                            .front();
                                    deep_ok =
                                        deep_l2.level == 2 &&
                                        deep_l3.level == 3 &&
                                        deep_l4.level == 4 &&
                                        deep_l4.children
                                            .empty() &&
                                        deep_l2.sign ==
                                            first.children
                                                .front()
                                                .sign &&
                                        near(
                                            deep_l2
                                                .start_jd_tdb,
                                            first.children
                                                .front()
                                                .start_jd_tdb,
                                            0.0) &&
                                        near(
                                            deep_l2
                                                .end_jd_tdb,
                                            first.children
                                                .front()
                                                .end_jd_tdb,
                                            0.0);
                                }
                                if (deep_root.sign !=
                                        first.sign ||
                                    !near(
                                        deep_root
                                            .start_jd_tdb,
                                        first.start_jd_tdb,
                                        0.0) ||
                                    !near(
                                        deep_root
                                            .end_jd_tdb,
                                        first.end_jd_tdb,
                                        0.0) ||
                                    !deep_ok) {
                                    std::puts(
                                        "western zodiacal "
                                        "releasing L3/L4 "
                                        "nesting mismatch");
                                    ++failures;
                                }
                            }

                            const double spirit_raw =
                                normalize_degrees(
                                    2.0 *
                                        natal->angles
                                            .ascendant_deg -
                                    *fortune);
                            const auto spirit_zodiac =
                                qizheng::western::zodiac_position(
                                    spirit_raw);
                            const bool same_sign =
                                spirit_zodiac &&
                                fortune_zodiac->sign ==
                                    spirit_zodiac->sign;
                            const double spirit_start =
                                same_sign
                                    ? normalize_degrees(
                                          spirit_raw + 30.0)
                                    : spirit_raw;
                            const auto spirit_start_zodiac =
                                qizheng::western::zodiac_position(
                                    spirit_start);
                            const auto fortune_auto =
                                qizheng::western::
                                    zodiacal_releasing_from_chart(
                                        *natal,
                                        qizheng::western::
                                            LotKind::Fortune,
                                        25.0);
                            const auto spirit_auto =
                                qizheng::western::
                                    zodiacal_releasing_from_chart(
                                        *natal,
                                        qizheng::western::
                                            LotKind::Spirit,
                                        25.0);
                            const auto spirit_direct =
                                qizheng::western::zodiacal_releasing(
                                    natal->request.jd_tdb,
                                    spirit_start, 25.0);
                            if (!fortune_auto || !spirit_auto ||
                                !spirit_start_zodiac ||
                                !spirit_direct ||
                                !near(
                                    fortune_auto->start_jd_tdb,
                                    natal->request.jd_tdb,
                                    0.0) ||
                                !near(
                                    spirit_auto->start_jd_tdb,
                                    natal->request.jd_tdb,
                                    0.0) ||
                                fortune_auto->start_zodiac.sign !=
                                    fortune_zodiac->sign ||
                                !near(
                                    fortune_auto->start_zodiac
                                        .degree_in_sign,
                                    fortune_zodiac
                                        ->degree_in_sign,
                                    1e-9) ||
                                spirit_auto->start_zodiac.sign !=
                                    spirit_start_zodiac->sign ||
                                !near(
                                    spirit_auto->start_zodiac
                                        .degree_in_sign,
                                    spirit_start_zodiac
                                        ->degree_in_sign,
                                    1e-9) ||
                                fortune_auto->periods.empty() ||
                                spirit_auto->periods.empty() ||
                                fortune_auto->periods.front()
                                        .sign !=
                                    fortune_zodiac->sign ||
                                spirit_auto->periods.front()
                                        .sign !=
                                    spirit_start_zodiac->sign ||
                                !near(
                                    fortune_auto->end_jd_tdb,
                                    releasing->end_jd_tdb,
                                    1e-9) ||
                                !near(
                                    spirit_auto->end_jd_tdb,
                                    spirit_direct->end_jd_tdb,
                                    1e-9)) {
                                std::puts(
                                    "western zodiacal "
                                    "releasing auto-start "
                                    "mismatch");
                                ++failures;
                            }

                            const auto check_real_peak_flags =
                                [&](auto&& self,
                                    const qizheng::western::
                                        ZodiacalReleasingPeriod&
                                            period) -> void {
                                    const int offset =
                                        (static_cast<int>(
                                             period.sign) -
                                         static_cast<int>(
                                             fortune_zodiac
                                                 ->sign) +
                                         12) %
                                        12;
                                    const bool angular =
                                        offset == 0 ||
                                        offset == 3 ||
                                        offset == 6 ||
                                        offset == 9;
                                    const bool peak =
                                        offset == 9;
                                    const bool major =
                                        offset == 0 ||
                                        offset == 9;
                                    const bool moderate =
                                        offset == 6;
                                    const bool minor =
                                        offset == 3;
                                    if (period.is_angular !=
                                            angular ||
                                        period.is_peak !=
                                            peak ||
                                        period.is_major !=
                                            major ||
                                        period.is_moderate !=
                                            moderate ||
                                        period.is_minor !=
                                            minor) {
                                        std::puts(
                                            "western zodiacal "
                                            "releasing peak "
                                            "flags mismatch");
                                        ++failures;
                                    }
                                    for (const auto& child :
                                         period.children) {
                                        self(self, child);
                                    }
                                };
                            if (fortune_auto) {
                                for (const auto& period :
                                     fortune_auto->periods) {
                                    check_real_peak_flags(
                                        check_real_peak_flags,
                                        period);
                                }
                            }
                            if (spirit_auto) {
                                for (const auto& period :
                                     spirit_auto->periods) {
                                    check_real_peak_flags(
                                        check_real_peak_flags,
                                        period);
                                }
                            }
                            const auto explicit_auto =
                                qizheng::western::
                                    zodiacal_releasing_from_chart_longitude(
                                        *natal, spirit_raw,
                                        25.0);
                            const auto explicit_direct =
                                qizheng::western::
                                    zodiacal_releasing(
                                        natal->request.jd_tdb,
                                        spirit_raw, 25.0);
                            bool explicit_valid =
                                explicit_auto &&
                                explicit_direct &&
                                spirit_zodiac &&
                                near(
                                    explicit_auto->start_jd_tdb,
                                    natal->request.jd_tdb,
                                    0.0) &&
                                near(
                                    explicit_auto->end_jd_tdb,
                                    explicit_direct->end_jd_tdb,
                                    1e-9) &&
                                explicit_auto->start_zodiac.sign ==
                                    spirit_zodiac->sign &&
                                near(
                                    explicit_auto->start_zodiac
                                        .degree_in_sign,
                                    spirit_zodiac
                                        ->degree_in_sign,
                                    1e-9) &&
                                !explicit_auto->periods.empty() &&
                                explicit_auto->periods.front().sign ==
                                    spirit_zodiac->sign &&
                                explicit_auto->periods.size() ==
                                    explicit_direct->periods.size() &&
                                !explicit_direct->periods.front()
                                     .is_angular &&
                                !explicit_direct->periods.front()
                                     .is_peak &&
                                !explicit_direct->periods.front()
                                     .is_major &&
                                !explicit_direct->periods.front()
                                     .is_moderate &&
                                !explicit_direct->periods.front()
                                     .is_minor;
                            if (!explicit_valid) {
                                std::puts(
                                    "western zodiacal releasing "
                                    "explicit point mismatch");
                                ++failures;
                            }
                            if (explicit_auto) {
                                for (const auto& period :
                                     explicit_auto->periods) {
                                    check_real_peak_flags(
                                        check_real_peak_flags,
                                        period);
                                }
                            }
                        }
                    }
                }
                {
                    const auto dec =
                        qizheng::western::decennials(
                            *natal, 80.0);
                    const auto fird =
                        qizheng::western::firdaria_periods(
                            *natal);
                    constexpr std::array<qizheng::Body, 7>
                        kDecBodies = {
                            qizheng::Body::Sun,
                            qizheng::Body::Moon,
                            qizheng::Body::Mercury,
                            qizheng::Body::Venus,
                            qizheng::Body::Mars,
                            qizheng::Body::Jupiter,
                            qizheng::Body::Saturn,
                        };
                    std::array<double, 7> longitudes{};
                    bool have_all_bodies = true;
                    for (std::size_t index = 0;
                         index < kDecBodies.size();
                         ++index) {
                        bool found = false;
                        for (const auto& body :
                             natal->bodies) {
                            if (body.body ==
                                kDecBodies[index]) {
                                longitudes[index] =
                                    body.ecliptic
                                        .longitude_deg;
                                found = true;
                                break;
                            }
                        }
                        if (!found) {
                            have_all_bodies = false;
                        }
                    }
                    if (!dec || !fird || !have_all_bodies) {
                        std::fprintf(
                            stderr,
                            "western decennials setup: %s\n",
                            !dec ? dec.error().c_str()
                                 : !fird
                                       ? fird.error().c_str()
                                       : "missing body");
                        ++failures;
                    } else {
                        const bool day =
                            fird->day_chart;
                        const std::size_t sect_index =
                            day ? 0 : 1;
                        std::array<
                            qizheng::western::ClassicalRuler,
                            7>
                            expected_sequence{};
                        expected_sequence[0] =
                            static_cast<
                                qizheng::western::ClassicalRuler>(
                                sect_index);
                        std::vector<std::pair<
                            double,
                            qizheng::western::ClassicalRuler>>
                            ordered;
                        for (std::size_t index = 0;
                             index < 7; ++index) {
                            if (index == sect_index) {
                                continue;
                            }
                            ordered.push_back({
                                normalize_degrees(
                                    longitudes[index] -
                                    longitudes[sect_index]),
                                static_cast<
                                    qizheng::western::ClassicalRuler>(
                                    index),
                            });
                        }
                        std::sort(
                            ordered.begin(),
                            ordered.end(),
                            [](const auto& left,
                               const auto& right) {
                                return left.first <
                                       right.first;
                            });
                        for (std::size_t index = 0;
                             index < ordered.size();
                             ++index) {
                            expected_sequence[index + 1] =
                                ordered[index].second;
                        }
                        const auto minor_months =
                            [](qizheng::western::ClassicalRuler
                                   ruler) -> double {
                            using qizheng::western::ClassicalRuler;
                            switch (ruler) {
                                case ClassicalRuler::Sun: return 19.0;
                                case ClassicalRuler::Moon: return 25.0;
                                case ClassicalRuler::Mercury: return 20.0;
                                case ClassicalRuler::Venus: return 8.0;
                                case ClassicalRuler::Mars: return 15.0;
                                case ClassicalRuler::Jupiter: return 12.0;
                                case ClassicalRuler::Saturn: return 30.0;
                            }
                            return 0.0;
                        };
                        const double natal_jd =
                            natal->request.jd_tdb;
                        const double majors_days =
                            129.0 * 30.0;
                        if (dec->day_chart != day ||
                            dec->first_ruler !=
                                expected_sequence[0] ||
                            dec->sequence !=
                                expected_sequence ||
                            dec->periods.size() != 8 ||
                            !near(
                                dec->natal_jd_tdb,
                                natal_jd, 0.0) ||
                            !near(
                                dec->start_jd_tdb,
                                natal_jd, 0.0) ||
                            !near(
                                dec->end_jd_tdb,
                                natal_jd + 80.0 * 360.0,
                                1e-9)) {
                            std::puts(
                                "western decennials header "
                                "mismatch");
                            ++failures;
                        } else {
                            const std::size_t last_index =
                                dec->periods.size() - 1;
                            double total = 0.0;
                            for (std::size_t index = 0;
                                 index <
                                 dec->periods.size();
                                 ++index) {
                                const auto& period =
                                    dec->periods[index];
                                const double expected_start =
                                    natal_jd +
                                    static_cast<double>(index) *
                                        majors_days;
                                const double expected_end =
                                    std::min(
                                        expected_start +
                                            majors_days,
                                        natal_jd +
                                            80.0 * 360.0);
                                if (period.level != 1 ||
                                    period.ruler !=
                                        expected_sequence[
                                            index % 7] ||
                                    !near(
                                        period.start_jd_tdb,
                                        expected_start,
                                        1e-9) ||
                                    !near(
                                        period.end_jd_tdb,
                                        expected_end,
                                        1e-9) ||
                                    period.children.empty()) {
                                    std::fprintf(
                                        stderr,
                                        "western decennials "
                                        "major %zu mismatch\n",
                                        index);
                                    ++failures;
                                    continue;
                                }
                                double child_sum = 0.0;
                                for (std::size_t offset = 0;
                                     offset <
                                     period.children.size();
                                     ++offset) {
                                    const auto& child =
                                        period.children[offset];
                                    const auto expected_ruler =
                                        expected_sequence[
                                            (index + offset) %
                                            7];
                                    const double full_length =
                                        minor_months(
                                            expected_ruler) *
                                        30.0;
                                    const double child_start =
                                        period.start_jd_tdb +
                                        child_sum;
                                    const double child_end =
                                        std::min(
                                            child_start +
                                                full_length,
                                            period.end_jd_tdb);
                                    if (child.level != 2 ||
                                        child.ruler !=
                                            expected_ruler ||
                                        !near(
                                            child.start_jd_tdb,
                                            child_start,
                                            1e-9) ||
                                        !near(
                                            child.end_jd_tdb,
                                            child_end,
                                            1e-9) ||
                                        !near(
                                            child.end_jd_tdb -
                                                child.start_jd_tdb,
                                            std::min(
                                                full_length,
                                                period.end_jd_tdb -
                                                    child_start),
                                            1e-9)) {
                                        std::fprintf(
                                            stderr,
                                            "western decennials "
                                            "major %zu sub %zu "
                                            "mismatch\n",
                                            index, offset);
                                        ++failures;
                                    }
                                    child_sum =
                                        child_end -
                                        period.start_jd_tdb;
                                }
                                if (!near(
                                        child_sum,
                                        period.end_jd_tdb -
                                            period.start_jd_tdb,
                                        1e-9)) {
                                    std::fprintf(
                                        stderr,
                                        "western decennials "
                                        "major %zu child sum "
                                        "mismatch\n",
                                        index);
                                    ++failures;
                                }
                                total +=
                                    period.end_jd_tdb -
                                    period.start_jd_tdb;
                            }
                            if (!near(total,
                                      80.0 * 360.0, 1e-9) ||
                                !near(
                                    dec->periods[last_index]
                                            .end_jd_tdb -
                                        dec->periods[last_index]
                                            .start_jd_tdb,
                                    natal_jd +
                                        80.0 * 360.0 -
                                        (natal_jd +
                                         7.0 *
                                             majors_days),
                                    1e-9)) {
                                std::puts(
                                    "western decennials total "
                                    "mismatch");
                                ++failures;
                            }
                        }
                    }
                }
                {
                    const auto patterns =
                        qizheng::western::aspect_patterns(
                            *natal);
                    if (!patterns) {
                        std::fprintf(
                            stderr,
                            "western aspect patterns: %s\n",
                            patterns.error().c_str());
                        ++failures;
                    } else {
                        constexpr std::array<
                            qizheng::Body, 10>
                            kPatternBodies = {
                                qizheng::Body::Sun,
                                qizheng::Body::Moon,
                                qizheng::Body::Mercury,
                                qizheng::Body::Venus,
                                qizheng::Body::Mars,
                                qizheng::Body::Jupiter,
                                qizheng::Body::Saturn,
                                qizheng::Body::Uranus,
                                qizheng::Body::Neptune,
                                qizheng::Body::Pluto,
                            };
                        std::array<double, 10>
                            longitudes{};
                        bool have_all_bodies = true;
                        for (const qizheng::Body body :
                             kPatternBodies) {
                            bool found = false;
                            for (const auto& row :
                                 natal->bodies) {
                                if (row.body == body) {
                                    longitudes[
                                        static_cast<
                                            std::size_t>(
                                            body)] =
                                        row.ecliptic
                                            .longitude_deg;
                                    found = true;
                                    break;
                                }
                            }
                            if (!found) {
                                have_all_bodies = false;
                            }
                        }
                        if (!have_all_bodies ||
                            patterns->body_count != 10) {
                            std::puts(
                                "western aspect patterns "
                                "body set mismatch");
                            ++failures;
                        }
                        const auto& options =
                            patterns->options;
                        const auto separation =
                            [&](qizheng::Body left,
                                qizheng::Body right) {
                            return std::abs(
                                std::remainder(
                                    longitudes[
                                        static_cast<
                                            std::size_t>(
                                            left)] -
                                        longitudes[
                                            static_cast<
                                                std::size_t>(
                                                right)],
                                    360.0));
                        };
                        const auto within =
                            [&](qizheng::Body left,
                                qizheng::Body right,
                                double exact,
                                double orb) {
                            return std::abs(
                                       separation(
                                           left, right) -
                                       exact) <=
                                   orb;
                        };
                        const auto body_less =
                            [](qizheng::Body left,
                               qizheng::Body right) {
                            return static_cast<
                                       unsigned>(left) <
                                   static_cast<
                                       unsigned>(right);
                        };
                        const auto ascending =
                            [&](const std::vector<
                                    qizheng::Body>& bodies,
                                std::size_t begin,
                                std::size_t end) {
                            for (std::size_t index =
                                     begin + 1;
                                 index < end; ++index) {
                                if (body_less(
                                        bodies[index],
                                        bodies[index -
                                               1])) {
                                    return false;
                                }
                            }
                            return true;
                        };
                        for (std::size_t index = 0;
                             index <
                             patterns->patterns.size();
                             ++index) {
                            const auto& pattern =
                                patterns->patterns[index];
                            const auto& body =
                                pattern.bodies;
                            bool valid = true;
                            for (std::size_t left = 0;
                                 left < body.size();
                                 ++left) {
                                for (std::size_t right =
                                         left + 1;
                                     right < body.size();
                                     ++right) {
                                    if (body[left] ==
                                        body[right]) {
                                        valid = false;
                                    }
                                }
                            }
                            if (pattern.kind !=
                                qizheng::western::
                                    AspectPatternKind::
                                        Stellium) {
                                valid = valid &&
                                        !pattern.sign;
                            }
                            switch (pattern.kind) {
                                case qizheng::western::
                                    AspectPatternKind::
                                        GrandTrine:
                                    valid = valid &&
                                        body.size() == 3 &&
                                        ascending(
                                            body, 0, 3) &&
                                        within(
                                            body[0],
                                            body[1], 120.0,
                                            options
                                                .trine_orb_deg) &&
                                        within(
                                            body[1],
                                            body[2], 120.0,
                                            options
                                                .trine_orb_deg) &&
                                        within(
                                            body[0],
                                            body[2], 120.0,
                                            options
                                                .trine_orb_deg);
                                    break;
                                case qizheng::western::
                                    AspectPatternKind::
                                        TSquare:
                                    valid = valid &&
                                        body.size() == 3 &&
                                        ascending(
                                            body, 0, 2) &&
                                        within(
                                            body[0],
                                            body[1], 180.0,
                                            options
                                                .opposition_orb_deg) &&
                                        within(
                                            body[0],
                                            body[2], 90.0,
                                            options
                                                .square_orb_deg) &&
                                        within(
                                            body[1],
                                            body[2], 90.0,
                                            options
                                                .square_orb_deg);
                                    break;
                                case qizheng::western::
                                    AspectPatternKind::
                                        GrandCross:
                                    valid = valid &&
                                        body.size() == 4 &&
                                        ascending(
                                            body, 0, 2) &&
                                        ascending(
                                            body, 2, 4) &&
                                        body_less(
                                            body[0],
                                            body[2]) &&
                                        within(
                                            body[0],
                                            body[1], 180.0,
                                            options
                                                .opposition_orb_deg) &&
                                        within(
                                            body[2],
                                            body[3], 180.0,
                                            options
                                                .opposition_orb_deg) &&
                                        within(
                                            body[0],
                                            body[2], 90.0,
                                            options
                                                .square_orb_deg) &&
                                        within(
                                            body[0],
                                            body[3], 90.0,
                                            options
                                                .square_orb_deg) &&
                                        within(
                                            body[1],
                                            body[2], 90.0,
                                            options
                                                .square_orb_deg) &&
                                        within(
                                            body[1],
                                            body[3], 90.0,
                                            options
                                                .square_orb_deg);
                                    break;
                                case qizheng::western::
                                    AspectPatternKind::
                                        Yod:
                                    valid = valid &&
                                        body.size() == 3 &&
                                        ascending(
                                            body, 0, 2) &&
                                        within(
                                            body[0],
                                            body[1], 60.0,
                                            options
                                                .sextile_orb_deg) &&
                                        within(
                                            body[0],
                                            body[2], 150.0,
                                            options
                                                .quincunx_orb_deg) &&
                                        within(
                                            body[1],
                                            body[2], 150.0,
                                            options
                                                .quincunx_orb_deg);
                                    break;
                                case qizheng::western::
                                    AspectPatternKind::
                                        Kite:
                                    valid = valid &&
                                        body.size() == 4 &&
                                        ascending(
                                            body, 2, 4) &&
                                        within(
                                            body[0],
                                            body[1], 180.0,
                                            options
                                                .opposition_orb_deg) &&
                                        within(
                                            body[0],
                                            body[2], 60.0,
                                            options
                                                .sextile_orb_deg) &&
                                        within(
                                            body[0],
                                            body[3], 60.0,
                                            options
                                                .sextile_orb_deg) &&
                                        within(
                                            body[1],
                                            body[2], 120.0,
                                            options
                                                .trine_orb_deg) &&
                                        within(
                                            body[1],
                                            body[3], 120.0,
                                            options
                                                .trine_orb_deg) &&
                                        within(
                                            body[2],
                                            body[3], 120.0,
                                            options
                                                .trine_orb_deg);
                                    break;
                                case qizheng::western::
                                    AspectPatternKind::
                                        MysticRectangle:
                                    valid = valid &&
                                        body.size() == 4 &&
                                        ascending(
                                            body, 0, 2) &&
                                        ascending(
                                            body, 2, 4) &&
                                        body_less(
                                            body[0],
                                            body[2]) &&
                                        within(
                                            body[0],
                                            body[1], 180.0,
                                            options
                                                .opposition_orb_deg) &&
                                        within(
                                            body[2],
                                            body[3], 180.0,
                                            options
                                                .opposition_orb_deg) &&
                                        ((within(
                                              body[0],
                                              body[2], 120.0,
                                              options
                                                  .trine_orb_deg) &&
                                          within(
                                              body[0],
                                              body[3], 60.0,
                                              options
                                                  .sextile_orb_deg) &&
                                          within(
                                              body[1],
                                              body[2], 60.0,
                                              options
                                                  .sextile_orb_deg) &&
                                          within(
                                              body[1],
                                              body[3], 120.0,
                                              options
                                                  .trine_orb_deg)) ||
                                         (within(
                                              body[0],
                                              body[2], 60.0,
                                              options
                                                  .sextile_orb_deg) &&
                                          within(
                                              body[0],
                                              body[3], 120.0,
                                              options
                                                  .trine_orb_deg) &&
                                          within(
                                              body[1],
                                              body[2], 120.0,
                                              options
                                                  .trine_orb_deg) &&
                                          within(
                                              body[1],
                                              body[3], 60.0,
                                              options
                                                  .sextile_orb_deg)));
                                    break;
                                case qizheng::western::
                                    AspectPatternKind::
                                        Stellium:
                                    valid = valid &&
                                        body.size() >=
                                            options
                                                .min_stellium_bodies &&
                                        ascending(
                                            body, 0,
                                            body.size()) &&
                                        pattern.sign
                                            .has_value();
                                    if (valid) {
                                        for (const auto
                                                 member :
                                             body) {
                                            const auto sign =
                                                static_cast<
                                                    std::size_t>(
                                                    longitudes[
                                                        static_cast<
                                                            std::size_t>(
                                                            member)] /
                                                    30.0);
                                            if (sign !=
                                                static_cast<
                                                    std::size_t>(
                                                    *pattern
                                                         .sign)) {
                                                valid = false;
                                                break;
                                            }
                                        }
                                    }
                                    break;
                                case qizheng::western::
                                    AspectPatternKind::
                                        Cradle:
                                    valid = valid &&
                                        body.size() == 4 &&
                                        ascending(
                                            body, 0, 2) &&
                                        ascending(
                                            body, 2, 4) &&
                                        within(
                                            body[0],
                                            body[1], 180.0,
                                            options
                                                .opposition_orb_deg) &&
                                        ((within(
                                              body[0],
                                              body[2], 120.0,
                                              options
                                                  .trine_orb_deg) &&
                                          within(
                                              body[3],
                                              body[1], 120.0,
                                              options
                                                  .trine_orb_deg) &&
                                          within(
                                              body[2],
                                              body[3], 60.0,
                                              options
                                                  .sextile_orb_deg) &&
                                          within(
                                              body[0],
                                              body[3], 60.0,
                                              options
                                                  .sextile_orb_deg) &&
                                          within(
                                              body[2],
                                              body[1], 60.0,
                                              options
                                                  .sextile_orb_deg)) ||
                                         (within(
                                              body[0],
                                              body[3], 120.0,
                                              options
                                                  .trine_orb_deg) &&
                                          within(
                                              body[2],
                                              body[1], 120.0,
                                              options
                                                  .trine_orb_deg) &&
                                          within(
                                              body[2],
                                              body[3], 60.0,
                                              options
                                                  .sextile_orb_deg) &&
                                          within(
                                              body[0],
                                              body[2], 60.0,
                                              options
                                                  .sextile_orb_deg) &&
                                          within(
                                              body[3],
                                              body[1], 60.0,
                                              options
                                                  .sextile_orb_deg)));
                                    break;
                                case qizheng::western::
                                    AspectPatternKind::
                                        GrandSextile: {
                                    valid = valid &&
                                        body.size() == 6 &&
                                        ascending(
                                            body, 0, 6);
                                    if (valid) {
                                        std::array<double, 6>
                                            ordered{};
                                        for (std::size_t
                                                 member = 0;
                                             member < 6;
                                             ++member) {
                                            ordered[member] =
                                                longitudes[
                                                    static_cast<
                                                        std::size_t>(
                                                        body[member])];
                                        }
                                        std::sort(
                                            ordered.begin(),
                                            ordered.end());
                                        for (std::size_t
                                                 member = 0;
                                             member < 6;
                                             ++member) {
                                            double gap =
                                                ordered[(member +
                                                         1) %
                                                        6] -
                                                ordered[member];
                                            if (gap <= 0.0) {
                                                gap += 360.0;
                                            }
                                            if (std::abs(
                                                    gap -
                                                    60.0) >
                                                options
                                                    .sextile_orb_deg) {
                                                valid = false;
                                                break;
                                            }
                                        }
                                    }
                                    break;
                                }
                                case qizheng::western::
                                    AspectPatternKind::
                                        SextileChain:
                                    valid = valid &&
                                        body.size() == 4 &&
                                        body_less(
                                            body[0],
                                            body[3]) &&
                                        within(
                                            body[0],
                                            body[1], 60.0,
                                            options
                                                .sextile_orb_deg) &&
                                        within(
                                            body[1],
                                            body[2], 60.0,
                                            options
                                                .sextile_orb_deg) &&
                                        within(
                                            body[2],
                                            body[3], 60.0,
                                            options
                                                .sextile_orb_deg) &&
                                        within(
                                            body[0],
                                            body[3], 180.0,
                                            options
                                                .opposition_orb_deg);
                                    break;
                                case qizheng::western::
                                    AspectPatternKind::
                                        MinorGrandTrine:
                                    valid = valid &&
                                        body.size() == 3 &&
                                        ascending(
                                            body, 0, 2) &&
                                        within(
                                            body[0],
                                            body[1], 120.0,
                                            options
                                                .trine_orb_deg) &&
                                        within(
                                            body[0],
                                            body[2], 60.0,
                                            options
                                                .sextile_orb_deg) &&
                                        within(
                                            body[1],
                                            body[2], 60.0,
                                            options
                                                .sextile_orb_deg);
                                    break;
                                case qizheng::western::
                                    AspectPatternKind::
                                        Wedge:
                                    valid = valid &&
                                        body.size() == 3 &&
                                        ascending(
                                            body, 0, 2) &&
                                        within(
                                            body[0],
                                            body[1], 180.0,
                                            options
                                                .opposition_orb_deg) &&
                                        ((within(
                                              body[0],
                                              body[2], 120.0,
                                              options
                                                  .trine_orb_deg) &&
                                          within(
                                              body[1],
                                              body[2], 60.0,
                                              options
                                                  .sextile_orb_deg)) ||
                                         (within(
                                              body[0],
                                              body[2], 60.0,
                                              options
                                                  .sextile_orb_deg) &&
                                          within(
                                              body[1],
                                              body[2], 120.0,
                                              options
                                                  .trine_orb_deg)));
                                    break;
                                case qizheng::western::
                                    AspectPatternKind::
                                        BoomerangYod:
                                    valid = valid &&
                                        body.size() == 4 &&
                                        ascending(
                                            body, 0, 2) &&
                                        within(
                                            body[0],
                                            body[1], 60.0,
                                            options
                                                .sextile_orb_deg) &&
                                        within(
                                            body[0],
                                            body[2], 150.0,
                                            options
                                                .quincunx_orb_deg) &&
                                        within(
                                            body[1],
                                            body[2], 150.0,
                                            options
                                                .quincunx_orb_deg) &&
                                        within(
                                            body[2],
                                            body[3], 180.0,
                                            options
                                                .opposition_orb_deg);
                                    break;
                                case qizheng::western::
                                    AspectPatternKind::
                                        ThorHammer:
                                    valid = valid &&
                                        body.size() == 3 &&
                                        ascending(
                                            body, 0, 2) &&
                                        within(
                                            body[0],
                                            body[1], 90.0,
                                            options
                                                .square_orb_deg) &&
                                        within(
                                            body[0],
                                            body[2], 135.0,
                                            options
                                                .sesquiquadrate_orb_deg) &&
                                        within(
                                            body[1],
                                            body[2], 135.0,
                                            options
                                                .sesquiquadrate_orb_deg);
                                    break;
                            }
                            if (!valid) {
                                std::fprintf(
                                    stderr,
                                    "western aspect pattern "
                                    "%zu invalid\n",
                                    index);
                                ++failures;
                            }
                        }
                        for (std::size_t left = 0;
                             left <
                             patterns->patterns.size();
                             ++left) {
                            for (std::size_t right =
                                     left + 1;
                                 right <
                                 patterns->patterns.size();
                                 ++right) {
                                const auto& first =
                                    patterns
                                        ->patterns[left];
                                const auto& second =
                                    patterns
                                        ->patterns[right];
                                if (first.kind ==
                                        second.kind &&
                                    first.bodies ==
                                        second.bodies &&
                                    first.sign ==
                                        second.sign) {
                                    std::puts(
                                        "western aspect "
                                        "patterns duplicate");
                                    ++failures;
                                }
                            }
                        }
                        bool sorted = true;
                        for (std::size_t index = 1;
                             index <
                             patterns->patterns.size();
                             ++index) {
                            if (patterns
                                    ->patterns[index - 1]
                                    .kind >
                                patterns
                                    ->patterns[index]
                                    .kind) {
                                sorted = false;
                                break;
                            }
                        }
                        if (!sorted) {
                            std::puts(
                                "western aspect patterns "
                                "order mismatch");
                            ++failures;
                        }

                        qizheng::western::
                            AspectPatternOptions no_stellium;
                        no_stellium.min_stellium_bodies = 10;
                        const auto without_stellium =
                            qizheng::western::
                                aspect_patterns(
                                    *natal,
                                    no_stellium);
                        if (!without_stellium) {
                            std::fprintf(
                                stderr,
                                "western aspect patterns no "
                                "stellium: %s\n",
                                without_stellium
                                    .error()
                                    .c_str());
                            ++failures;
                        } else {
                            for (const auto& pattern :
                                 without_stellium
                                     ->patterns) {
                                if (pattern.kind ==
                                    qizheng::western::
                                        AspectPatternKind::
                                            Stellium) {
                                    std::puts(
                                        "western aspect "
                                        "patterns stellium "
                                        "threshold mismatch");
                                    ++failures;
                                    break;
                                }
                            }
                        }
                    }
                }
                {
                    constexpr std::array<qizheng::Body, 7>
                        kClassicalBodies = {
                            qizheng::Body::Sun,
                            qizheng::Body::Moon,
                            qizheng::Body::Mercury,
                            qizheng::Body::Venus,
                            qizheng::Body::Mars,
                            qizheng::Body::Jupiter,
                            qizheng::Body::Saturn,
                        };
                    constexpr std::array<
                        qizheng::western::ClassicalRuler, 7>
                        kClassicalRulers = {
                            qizheng::western::ClassicalRuler::Sun,
                            qizheng::western::ClassicalRuler::Moon,
                            qizheng::western::ClassicalRuler::Mercury,
                            qizheng::western::ClassicalRuler::Venus,
                            qizheng::western::ClassicalRuler::Mars,
                            qizheng::western::ClassicalRuler::Jupiter,
                            qizheng::western::ClassicalRuler::Saturn,
                        };
                    const auto firdaria =
                        qizheng::western::firdaria_periods(
                            *natal);
                    const auto check_real_dignities =
                        [&](const qizheng::western::ClassicalDignitySet&
                                set,
                            const char* label) {
                        if (firdaria &&
                            set.day_chart !=
                                firdaria->day_chart) {
                            std::fprintf(
                                stderr,
                                "western %s dignity sect "
                                "mismatch\n",
                                label);
                            ++failures;
                        }
                        for (std::size_t index = 0;
                             index < kClassicalBodies.size();
                             ++index) {
                            const auto& dignity =
                                set.bodies[index];
                            const auto& natal_body =
                                natal->bodies[index];
                            const auto zodiac =
                                qizheng::western::zodiac_position(
                                    natal_body.ecliptic
                                        .longitude_deg);
                            if (!zodiac ||
                                dignity.body !=
                                    kClassicalBodies[index] ||
                                !near(
                                    dignity.longitude_deg,
                                    normalize_degrees(
                                        natal_body.ecliptic
                                            .longitude_deg),
                                    1e-9) ||
                                dignity.zodiac.sign !=
                                    zodiac->sign ||
                                !near(
                                    dignity.zodiac
                                        .degree_in_sign,
                                    zodiac->degree_in_sign,
                                    1e-9) ||
                                !std::isfinite(
                                    dignity.term_start_deg) ||
                                !std::isfinite(
                                    dignity.term_end_deg) ||
                                dignity.zodiac.degree_in_sign <
                                    dignity.term_start_deg ||
                                dignity.zodiac.degree_in_sign >=
                                    dignity.term_end_deg ||
                                dignity.face_index < 1 ||
                                dignity.face_index > 3 ||
                                dignity.domicile !=
                                    (dignity.domicile_ruler ==
                                     kClassicalRulers[index]) ||
                                dignity.exaltation !=
                                    (dignity.exaltation_ruler &&
                                     *dignity.exaltation_ruler ==
                                         kClassicalRulers[index]) ||
                                dignity.term !=
                                    (dignity.term_ruler ==
                                     kClassicalRulers[index]) ||
                                dignity.face !=
                                    (dignity.face_ruler ==
                                     kClassicalRulers[index]) ||
                                dignity.detriment !=
                                    (dignity.detriment_ruler ==
                                     kClassicalRulers[index]) ||
                                dignity.fall !=
                                    (dignity.fall_ruler &&
                                     *dignity.fall_ruler ==
                                         kClassicalRulers[index])) {
                                std::fprintf(
                                    stderr,
                                    "western %s dignity body "
                                    "%zu mismatch\n",
                                    label, index);
                                ++failures;
                            }
                            const bool expected_triplicity =
                                (set.day_chart &&
                                 dignity.triplicity_rulers.day ==
                                     kClassicalRulers[index]) ||
                                (!set.day_chart &&
                                 dignity.triplicity_rulers.night ==
                                     kClassicalRulers[index]) ||
                                (set.options
                                     .count_participating_triplicity &&
                                 dignity.triplicity_rulers
                                     .participating &&
                                 *dignity.triplicity_rulers
                                      .participating ==
                                     kClassicalRulers[index]);
                            if (dignity.triplicity !=
                                expected_triplicity) {
                                std::fprintf(
                                    stderr,
                                    "western %s dignity "
                                    "triplicity body %zu "
                                    "mismatch\n",
                                    label, index);
                                ++failures;
                            }
                        }
                    };
                    const auto dignities =
                        qizheng::western::classical_dignities(
                            *natal);
                    if (!dignities) {
                        std::fprintf(
                            stderr,
                            "western classical dignities: %s\n",
                            dignities.error().c_str());
                        ++failures;
                    } else {
                        if (dignities->options.triplicity_system !=
                                qizheng::western::
                                    TriplicitySystem::Dorothean ||
                            dignities->options.term_system !=
                                qizheng::western::
                                    TermSystem::Egyptian ||
                            dignities->options
                                .count_participating_triplicity ||
                            !dignities->bodies[0]
                                 .triplicity_rulers
                                 .participating) {
                            std::puts(
                                "western classical dignity defaults "
                                "mismatch");
                            ++failures;
                        }
                        check_real_dignities(
                            *dignities, "default");
                    }
                    qizheng::western::DignityOptions alternative;
                    alternative.triplicity_system =
                        qizheng::western::
                            TriplicitySystem::Ptolemaic;
                    alternative.term_system =
                        qizheng::western::TermSystem::Ptolemaic;
                    alternative.count_participating_triplicity =
                        true;
                    const auto alternate =
                        qizheng::western::classical_dignities(
                            *natal, alternative);
                    if (!alternate) {
                        std::fprintf(
                            stderr,
                            "western classical dignities "
                            "alternative: %s\n",
                            alternate.error().c_str());
                        ++failures;
                    } else {
                        if (alternate->options.triplicity_system !=
                                qizheng::western::
                                    TriplicitySystem::Ptolemaic ||
                            alternate->options.term_system !=
                                qizheng::western::
                                    TermSystem::Ptolemaic ||
                            !alternate->options
                                 .count_participating_triplicity ||
                            alternate->bodies[0]
                                .triplicity_rulers
                                .participating) {
                            std::puts(
                                "western classical dignity "
                                "alternative options mismatch");
                            ++failures;
                        }
                        check_real_dignities(
                            *alternate, "alternative");
                    }
                }
                {
                    using qizheng::Body;
                    using qizheng::western::AspectKind;
                    using qizheng::western::ClassicalRuler;
                    using qizheng::western::DispositorTermination;
                    using qizheng::western::MutualReception;
                    using qizheng::western::Reception;
                    using qizheng::western::ReceptionDignity;
                    using qizheng::western::ReceptionOptions;
                    using qizheng::western::ReceptionSet;

                    constexpr std::array<Body, 7>
                        kClassicalBodies = {
                            Body::Sun,
                            Body::Moon,
                            Body::Mercury,
                            Body::Venus,
                            Body::Mars,
                            Body::Jupiter,
                            Body::Saturn,
                        };
                    constexpr std::array<ClassicalRuler, 7>
                        kClassicalRulers = {
                            ClassicalRuler::Sun,
                            ClassicalRuler::Moon,
                            ClassicalRuler::Mercury,
                            ClassicalRuler::Venus,
                            ClassicalRuler::Mars,
                            ClassicalRuler::Jupiter,
                            ClassicalRuler::Saturn,
                        };
                    const auto dignities =
                        qizheng::western::classical_dignities(
                            *natal);
                    const auto reception_set =
                        qizheng::western::receptions(*natal);
                    const auto dispositions =
                        qizheng::western::dispositor_chains(
                            *natal);
                    if (!dispositions) {
                        std::fprintf(
                            stderr,
                            "western dispositor chains: "
                            "%s\n",
                            dispositions.error().c_str());
                        ++failures;
                    } else {
                        constexpr std::array<
                            ClassicalRuler, 12>
                            kDomicile = {
                                ClassicalRuler::Mars,
                                ClassicalRuler::Venus,
                                ClassicalRuler::Mercury,
                                ClassicalRuler::Moon,
                                ClassicalRuler::Sun,
                                ClassicalRuler::Mercury,
                                ClassicalRuler::Venus,
                                ClassicalRuler::Mars,
                                ClassicalRuler::Jupiter,
                                ClassicalRuler::Saturn,
                                ClassicalRuler::Saturn,
                                ClassicalRuler::Jupiter,
                            };
                        std::array<double, 7>
                            longitude{};
                        bool have_all = true;
                        for (std::size_t index = 0;
                             index < 7; ++index) {
                            bool found = false;
                            for (const auto& row :
                                 natal->bodies) {
                                if (row.body !=
                                    kClassicalBodies[index]) {
                                    continue;
                                }
                                double value =
                                    std::fmod(
                                        row.ecliptic
                                            .longitude_deg,
                                        360.0);
                                if (value < 0.0) {
                                    value += 360.0;
                                }
                                longitude[index] = value;
                                found = true;
                                break;
                            }
                            if (!found) {
                                have_all = false;
                            }
                        }
                        if (!have_all) {
                            std::puts(
                                "western dispositor chains "
                                "bodies missing");
                            ++failures;
                        } else {
                            const auto ruler_of =
                                [&](ClassicalRuler ruler) {
                                    const std::size_t index =
                                        static_cast<
                                            std::size_t>(
                                            ruler);
                                    const std::size_t sign =
                                        static_cast<
                                            std::size_t>(
                                            longitude[index] /
                                            30.0);
                                    return kDomicile[sign];
                                };
                            const auto ruler_less =
                                [](ClassicalRuler left,
                                   ClassicalRuler right) {
                                    return static_cast<
                                               unsigned>(
                                               left) <
                                           static_cast<
                                               unsigned>(
                                               right);
                                };
                            bool valid = true;
                            for (std::size_t index = 0;
                                 index < 7 && valid;
                                 ++index) {
                                const auto& chain =
                                    dispositions
                                        ->chains[index];
                                if (chain.subject !=
                                        kClassicalRulers[
                                            index] ||
                                    chain.chain.empty() ||
                                    chain.chain.front() !=
                                        chain.subject ||
                                    chain.is_self_disposed !=
                                        (ruler_of(
                                             chain.subject) ==
                                         chain.subject)) {
                                    valid = false;
                                    break;
                                }
                                std::array<bool, 7>
                                    seen{};
                                for (const auto member :
                                     chain.chain) {
                                    const std::size_t
                                        member_index =
                                            static_cast<
                                                std::size_t>(
                                                member);
                                    if (member_index >= 7 ||
                                        seen[member_index]) {
                                        valid = false;
                                        break;
                                    }
                                    seen[member_index] =
                                        true;
                                }
                                if (!valid) {
                                    break;
                                }
                                for (std::size_t step = 0;
                                     step + 1 <
                                     chain.chain.size();
                                     ++step) {
                                    if (ruler_of(
                                            chain.chain[
                                                step]) !=
                                        chain.chain[step +
                                                    1]) {
                                        valid = false;
                                        break;
                                    }
                                }
                                if (!valid) {
                                    break;
                                }
                                if (chain.termination ==
                                    DispositorTermination::
                                        FinalDispositor) {
                                    if (ruler_of(
                                            chain.chain
                                                .back()) !=
                                            chain.chain
                                                .back() ||
                                        !chain.cycle_members
                                             .empty()) {
                                        valid = false;
                                        break;
                                    }
                                } else {
                                    const ClassicalRuler entry =
                                        ruler_of(
                                            chain.chain
                                                .back());
                                    const auto found =
                                        std::find(
                                            chain.chain
                                                .begin(),
                                            chain.chain
                                                .end(),
                                            entry);
                                    if (found ==
                                            chain.chain
                                                .end() ||
                                        chain.is_self_disposed) {
                                        valid = false;
                                        break;
                                    }
                                    const std::vector<
                                        ClassicalRuler>
                                        expected(
                                            found,
                                            chain.chain
                                                .end());
                                    if (chain.cycle_members !=
                                        expected) {
                                        valid = false;
                                        break;
                                    }
                                }
                            }
                            std::vector<ClassicalRuler>
                                final_expected;
                            std::vector<std::vector<
                                ClassicalRuler>>
                                cycles_expected;
                            for (const auto& chain :
                                 dispositions->chains) {
                                if (chain.termination ==
                                    DispositorTermination::
                                        FinalDispositor) {
                                    const ClassicalRuler
                                        final_ruler =
                                            chain.chain
                                                .back();
                                    if (std::find(
                                            final_expected
                                                .begin(),
                                            final_expected
                                                .end(),
                                            final_ruler) ==
                                        final_expected
                                            .end()) {
                                        final_expected
                                            .push_back(
                                                final_ruler);
                                    }
                                } else {
                                    auto members =
                                        chain
                                            .cycle_members;
                                    std::sort(
                                        members.begin(),
                                        members.end(),
                                        ruler_less);
                                    if (std::find(
                                            cycles_expected
                                                .begin(),
                                            cycles_expected
                                                .end(),
                                            members) ==
                                        cycles_expected
                                            .end()) {
                                        cycles_expected
                                            .push_back(
                                                std::move(
                                                    members));
                                    }
                                }
                            }
                            std::sort(
                                final_expected.begin(),
                                final_expected.end(),
                                ruler_less);
                            std::sort(
                                cycles_expected.begin(),
                                cycles_expected.end(),
                                [&](const auto& left,
                                    const auto& right) {
                                    return std::
                                        lexicographical_compare(
                                            left.begin(),
                                            left.end(),
                                            right.begin(),
                                            right.end(),
                                            ruler_less);
                                });
                            valid = valid &&
                                dispositions
                                        ->final_dispositors ==
                                    final_expected &&
                                dispositions->cycles ==
                                    cycles_expected;
                            if (!valid) {
                                std::puts(
                                    "western dispositor "
                                    "chains mismatch");
                                ++failures;
                            }
                        }
                    }
                    {
                        using qizheng::western::CollectionOfLight;
                        using qizheng::western::TranslationOfLight;

                        std::array<double, 7>
                            light_longitudes{};
                        std::array<double, 7>
                            light_speeds{};
                        bool have_light_bodies = true;
                        for (std::size_t index = 0;
                             index < 7; ++index) {
                            bool found = false;
                            for (const auto& row :
                                 natal->bodies) {
                                if (row.body !=
                                    kClassicalBodies[index]) {
                                    continue;
                                }
                                double value = std::fmod(
                                    row.ecliptic
                                        .longitude_deg,
                                    360.0);
                                if (value < 0.0) {
                                    value += 360.0;
                                }
                                light_longitudes[index] =
                                    value;
                                light_speeds[index] =
                                    row
                                        .longitude_speed_deg_per_day;
                                found = true;
                                break;
                            }
                            if (!found) {
                                have_light_bodies = false;
                            }
                        }
                        if (!have_light_bodies) {
                            std::puts(
                                "western light transfer "
                                "bodies missing");
                            ++failures;
                        } else {
                            constexpr std::array<
                                Body, 7>
                                kLightWeightOrder = {
                                    Body::Moon,
                                    Body::Mercury,
                                    Body::Venus,
                                    Body::Sun,
                                    Body::Mars,
                                    Body::Jupiter,
                                    Body::Saturn,
                                };
                            const auto light_weight =
                                [&](Body body) {
                                    std::size_t result =
                                        kLightWeightOrder
                                            .size();
                                    for (std::size_t index =
                                             0;
                                         index <
                                         kLightWeightOrder
                                             .size();
                                         ++index) {
                                        if (kLightWeightOrder
                                                [index] ==
                                            body) {
                                            result = index;
                                            break;
                                        }
                                    }
                                    return result;
                                };
                            constexpr std::array<
                                AspectKind, 5>
                                kLightAspects = {
                                    AspectKind::Conjunction,
                                    AspectKind::Sextile,
                                    AspectKind::Square,
                                    AspectKind::Trine,
                                    AspectKind::Opposition,
                                };
                            constexpr std::array<
                                double, 5>
                                kLightAngles = {
                                    0.0, 60.0, 90.0,
                                    120.0, 180.0,
                                };
                            constexpr std::array<
                                double, 5>
                                kLightOrbs = {
                                    8.0, 6.0, 7.0, 7.0,
                                    8.0,
                                };
                            struct LightMatch {
                                std::size_t index = 0;
                                double exact = 0.0;
                                double separation = 0.0;
                                double orb = 0.0;
                            };
                            const auto major_match =
                                [&](double first,
                                    double second)
                                -> std::optional<
                                    LightMatch> {
                                const double separation =
                                    std::abs(
                                        std::remainder(
                                            first -
                                                second,
                                            360.0));
                                std::optional<
                                    LightMatch>
                                    best;
                                for (std::size_t index =
                                         0;
                                     index <
                                     kLightAspects
                                         .size();
                                     ++index) {
                                    const double orb =
                                        std::abs(
                                            separation -
                                            kLightAngles
                                                [index]);
                                    if (orb <=
                                            kLightOrbs
                                                [index] &&
                                        (!best ||
                                         orb <
                                             best
                                                 ->orb)) {
                                        best = LightMatch{
                                            index,
                                            kLightAngles
                                                [index],
                                            separation,
                                            orb};
                                    }
                                }
                                return best;
                            };
                            enum class LightDirection {
                                Applying,
                                Separating,
                                Neither,
                            };
                            const auto light_direction =
                                [&](std::size_t first,
                                    std::size_t second,
                                    const LightMatch&
                                        match) {
                                    const double
                                        difference =
                                            std::remainder(
                                                light_longitudes
                                                        [first] -
                                                    light_longitudes
                                                        [second],
                                                360.0);
                                    const double error =
                                        match
                                            .separation -
                                        match.exact;
                                    if (std::abs(error) <=
                                        1e-12) {
                                        return LightDirection::
                                            Neither;
                                    }
                                    const double direction =
                                        difference > 0.0
                                            ? 1.0
                                            : (difference <
                                                       0.0
                                                   ? -1.0
                                                   : 0.0);
                                    const double rate =
                                        direction *
                                        (light_speeds
                                             [first] -
                                         light_speeds
                                             [second]);
                                    const double
                                        error_rate =
                                            (error > 0.0
                                                 ? 1.0
                                                 : -1.0) *
                                            rate;
                                    if (error_rate <
                                        0.0) {
                                        return LightDirection::
                                            Applying;
                                    }
                                    if (error_rate >
                                        0.0) {
                                        return LightDirection::
                                            Separating;
                                    }
                                    return LightDirection::
                                        Neither;
                                };
                            std::vector<TranslationOfLight>
                                expected_translations;
                            for (std::size_t translator = 0;
                                 translator < 7;
                                 ++translator) {
                                for (std::size_t source = 0;
                                     source < 7; ++source) {
                                    if (source == translator) {
                                        continue;
                                    }
                                    if (light_weight(
                                            kClassicalBodies[
                                                translator]) >=
                                        light_weight(
                                            kClassicalBodies[
                                                source])) {
                                        continue;
                                    }
                                    const auto source_match =
                                        major_match(
                                            light_longitudes[
                                                translator],
                                            light_longitudes[
                                                source]);
                                    if (!source_match ||
                                        light_direction(
                                            translator, source,
                                            *source_match) !=
                                            LightDirection::
                                                Separating) {
                                        continue;
                                    }
                                    for (std::size_t target = 0;
                                         target < 7;
                                         ++target) {
                                        if (target == translator ||
                                            target == source) {
                                            continue;
                                        }
                                        if (light_weight(
                                                kClassicalBodies[
                                                    translator]) >=
                                            light_weight(
                                                kClassicalBodies[
                                                    target])) {
                                            continue;
                                        }
                                        const auto target_match =
                                            major_match(
                                                light_longitudes[
                                                    translator],
                                                light_longitudes[
                                                    target]);
                                        if (!target_match ||
                                            light_direction(
                                                translator,
                                                target,
                                                *target_match) !=
                                                LightDirection::
                                                    Applying) {
                                            continue;
                                        }
                                        TranslationOfLight event;
                                        event.translator =
                                            kClassicalBodies[
                                                translator];
                                        event.source =
                                            kClassicalBodies[
                                                source];
                                        event.target =
                                            kClassicalBodies[
                                                target];
                                        event.source_aspect =
                                            kLightAspects[
                                                source_match
                                                    ->index];
                                        event.target_aspect =
                                            kLightAspects[
                                                target_match
                                                    ->index];
                                        event.source_orb_deg =
                                            source_match->orb;
                                        event.target_orb_deg =
                                            target_match->orb;
                                        expected_translations
                                            .push_back(event);
                                    }
                                }
                            }
                            std::vector<CollectionOfLight>
                                expected_collections;
                            for (std::size_t collector = 0;
                                 collector < 7;
                                 ++collector) {
                                for (std::size_t first = 0;
                                     first < 7; ++first) {
                                    if (first == collector) {
                                        continue;
                                    }
                                    if (light_weight(
                                            kClassicalBodies[
                                                first]) >=
                                        light_weight(
                                            kClassicalBodies[
                                                collector])) {
                                        continue;
                                    }
                                    const auto first_match =
                                        major_match(
                                            light_longitudes[
                                                collector],
                                            light_longitudes[
                                                first]);
                                    if (!first_match ||
                                        light_direction(
                                            collector, first,
                                            *first_match) !=
                                            LightDirection::
                                                Applying) {
                                        continue;
                                    }
                                    for (std::size_t second =
                                             first + 1;
                                         second < 7; ++second) {
                                        if (second == collector) {
                                            continue;
                                        }
                                        if (light_weight(
                                                kClassicalBodies[
                                                    second]) >=
                                            light_weight(
                                                kClassicalBodies[
                                                    collector])) {
                                            continue;
                                        }
                                        const auto second_match =
                                            major_match(
                                                light_longitudes[
                                                    collector],
                                                light_longitudes[
                                                    second]);
                                        if (!second_match ||
                                            light_direction(
                                                collector,
                                                second,
                                                *second_match) !=
                                                LightDirection::
                                                    Applying) {
                                            continue;
                                        }
                                        if (major_match(
                                                light_longitudes[
                                                    first],
                                                light_longitudes[
                                                    second])) {
                                            continue;
                                        }
                                        CollectionOfLight event;
                                        event.collector =
                                            kClassicalBodies[
                                                collector];
                                        event.first =
                                            kClassicalBodies[
                                                first];
                                        event.second =
                                            kClassicalBodies[
                                                second];
                                        event.first_aspect =
                                            kLightAspects[
                                                first_match
                                                    ->index];
                                        event.second_aspect =
                                            kLightAspects[
                                                second_match
                                                    ->index];
                                        event.first_orb_deg =
                                            first_match->orb;
                                        event.second_orb_deg =
                                            second_match->orb;
                                        expected_collections
                                            .push_back(event);
                                    }
                                }
                            }
                            const auto translations_result =
                                qizheng::western::
                                    translations_of_light(
                                        *natal);
                            const auto collections_result =
                                qizheng::western::
                                    collections_of_light(
                                        *natal);
                            bool valid_light =
                                translations_result &&
                                collections_result &&
                                translations_result->size() ==
                                    expected_translations
                                        .size() &&
                                collections_result->size() ==
                                    expected_collections
                                        .size();
                            if (valid_light) {
                                for (std::size_t index = 0;
                                     index <
                                     expected_translations
                                         .size();
                                     ++index) {
                                    const auto& actual =
                                        (*translations_result)
                                            [index];
                                    const auto& expected =
                                        expected_translations
                                            [index];
                                    if (actual.translator !=
                                            expected
                                                .translator ||
                                        actual.source !=
                                            expected.source ||
                                        actual.target !=
                                            expected.target ||
                                        actual.source_aspect !=
                                            expected
                                                .source_aspect ||
                                        actual.target_aspect !=
                                            expected
                                                .target_aspect ||
                                        !near(
                                            actual
                                                .source_orb_deg,
                                            expected
                                                .source_orb_deg,
                                            1e-9) ||
                                        !near(
                                            actual
                                                .target_orb_deg,
                                            expected
                                                .target_orb_deg,
                                            1e-9)) {
                                        valid_light = false;
                                        break;
                                    }
                                }
                            }
                            if (valid_light) {
                                for (std::size_t index = 0;
                                     index <
                                     expected_collections
                                         .size();
                                     ++index) {
                                    const auto& actual =
                                        (*collections_result)
                                            [index];
                                    const auto& expected =
                                        expected_collections
                                            [index];
                                    if (actual.collector !=
                                            expected
                                                .collector ||
                                        actual.first !=
                                            expected.first ||
                                        actual.second !=
                                            expected.second ||
                                        actual.first_aspect !=
                                            expected
                                                .first_aspect ||
                                        actual.second_aspect !=
                                            expected
                                                .second_aspect ||
                                        !near(
                                            actual
                                                .first_orb_deg,
                                            expected
                                                .first_orb_deg,
                                            1e-9) ||
                                        !near(
                                            actual
                                                .second_orb_deg,
                                            expected
                                                .second_orb_deg,
                                            1e-9)) {
                                        valid_light = false;
                                        break;
                                    }
                                }
                            }
                            if (!translations_result) {
                                std::fprintf(
                                    stderr,
                                    "western translations of "
                                    "light: %s\n",
                                    translations_result
                                        .error()
                                        .c_str());
                            }
                            if (!collections_result) {
                                std::fprintf(
                                    stderr,
                                    "western collections of "
                                    "light: %s\n",
                                    collections_result
                                        .error()
                                        .c_str());
                            }
                            if (!valid_light) {
                                std::puts(
                                    "western light transfer "
                                    "mismatch");
                                ++failures;
                            }
                        }
                    }
                    {
                        using qizheng::western::Besiegement;

                        std::array<double, 7>
                            besiege_longitudes{};
                        bool have_besiege_bodies = true;
                        for (std::size_t index = 0;
                             index < 7; ++index) {
                            bool found = false;
                            for (const auto& row :
                                 natal->bodies) {
                                if (row.body !=
                                    kClassicalBodies[index]) {
                                    continue;
                                }
                                double value = std::fmod(
                                    row.ecliptic
                                        .longitude_deg,
                                    360.0);
                                if (value < 0.0) {
                                    value += 360.0;
                                }
                                besiege_longitudes[index] =
                                    value;
                                found = true;
                                break;
                            }
                            if (!found) {
                                have_besiege_bodies = false;
                            }
                        }
                        std::vector<Besiegement>
                            expected_besiegements;
                        if (have_besiege_bodies) {
                            const auto normalize =
                                [](double value) {
                                    double result = std::fmod(
                                        value, 360.0);
                                    if (result < 0.0) {
                                        result += 360.0;
                                    }
                                    return result;
                                };
                            const double mars =
                                besiege_longitudes[4];
                            const double saturn =
                                besiege_longitudes[6];
                            for (std::size_t index = 0;
                                 index < 7; ++index) {
                                if (index == 4 ||
                                    index == 6) {
                                    continue;
                                }
                                const double target =
                                    besiege_longitudes[index];
                                const double mars_behind =
                                    normalize(target - mars);
                                const double mars_ahead =
                                    normalize(mars - target);
                                const double saturn_behind =
                                    normalize(target -
                                              saturn);
                                const double saturn_ahead =
                                    normalize(saturn -
                                              target);
                                const bool mars_first =
                                    mars_behind > 0.0 &&
                                    saturn_ahead > 0.0 &&
                                    mars_behind <= 12.0 &&
                                    saturn_ahead <= 12.0;
                                const bool saturn_first =
                                    saturn_behind > 0.0 &&
                                    mars_ahead > 0.0 &&
                                    saturn_behind <= 12.0 &&
                                    mars_ahead <= 12.0;
                                if (mars_first == saturn_first) {
                                    continue;
                                }
                                Besiegement event;
                                event.target =
                                    kClassicalBodies[index];
                                if (mars_first) {
                                    event.behind = Body::Mars;
                                    event.ahead =
                                        Body::Saturn;
                                    event.behind_gap_deg =
                                        mars_behind;
                                    event.ahead_gap_deg =
                                        saturn_ahead;
                                } else {
                                    event.behind =
                                        Body::Saturn;
                                    event.ahead = Body::Mars;
                                    event.behind_gap_deg =
                                        saturn_behind;
                                    event.ahead_gap_deg =
                                        mars_ahead;
                                }
                                expected_besiegements
                                    .push_back(event);
                            }
                        }
                        const auto besiegement_result =
                            qizheng::western::
                                besiegements(*natal);
                        bool valid_besiege =
                            have_besiege_bodies &&
                            besiegement_result &&
                            besiegement_result->size() ==
                                expected_besiegements
                                    .size();
                        if (valid_besiege) {
                            for (std::size_t index = 0;
                                 index <
                                 expected_besiegements
                                     .size();
                                 ++index) {
                                const auto& actual =
                                    (*besiegement_result)
                                        [index];
                                const auto& expected =
                                    expected_besiegements
                                        [index];
                                if (actual.target !=
                                        expected.target ||
                                    actual.behind !=
                                        expected.behind ||
                                    actual.ahead !=
                                        expected.ahead ||
                                    !near(
                                        actual
                                            .behind_gap_deg,
                                        expected
                                            .behind_gap_deg,
                                        1e-9) ||
                                    !near(
                                        actual
                                            .ahead_gap_deg,
                                        expected
                                            .ahead_gap_deg,
                                        1e-9)) {
                                    valid_besiege = false;
                                    break;
                                }
                            }
                        }
                        if (!besiegement_result) {
                            std::fprintf(
                                stderr,
                                "western besiegements: %s\n",
                                besiegement_result
                                    .error()
                                    .c_str());
                        }
                        if (!valid_besiege) {
                            std::puts(
                                "western besiegement mismatch");
                            ++failures;
                        }
                        std::vector<Besiegement>
                            expected_benefic;
                        const double venus =
                            besiege_longitudes[3];
                        const double jupiter =
                            besiege_longitudes[5];
                        const auto normalize_benefic =
                            [](double value) {
                                double result =
                                    std::fmod(value, 360.0);
                                if (result < 0.0) {
                                    result += 360.0;
                                }
                                return result;
                            };
                        for (std::size_t index = 0;
                             index < 7; ++index) {
                            if (index == 3 ||
                                index == 5) {
                                continue;
                            }
                            const double target =
                                besiege_longitudes[index];
                            const double venus_behind =
                                normalize_benefic(target - venus);
                            const double venus_ahead =
                                normalize_benefic(venus - target);
                            const double jupiter_behind =
                                normalize_benefic(target - jupiter);
                            const double jupiter_ahead =
                                normalize_benefic(jupiter - target);
                            const bool venus_first =
                                venus_behind > 0.0 &&
                                jupiter_ahead > 0.0 &&
                                venus_behind <= 12.0 &&
                                jupiter_ahead <= 12.0;
                            const bool jupiter_first =
                                jupiter_behind > 0.0 &&
                                venus_ahead > 0.0 &&
                                jupiter_behind <= 12.0 &&
                                venus_ahead <= 12.0;
                            if (venus_first ==
                                jupiter_first) {
                                continue;
                            }
                            Besiegement event;
                            event.target =
                                kClassicalBodies[index];
                            if (venus_first) {
                                event.behind =
                                    Body::Venus;
                                event.ahead =
                                    Body::Jupiter;
                                event.behind_gap_deg =
                                    venus_behind;
                                event.ahead_gap_deg =
                                    jupiter_ahead;
                            } else {
                                event.behind =
                                    Body::Jupiter;
                                event.ahead =
                                    Body::Venus;
                                event.behind_gap_deg =
                                    jupiter_behind;
                                event.ahead_gap_deg =
                                    venus_ahead;
                            }
                            expected_benefic.push_back(
                                event);
                        }
                        const auto benefic_result =
                            qizheng::western::
                                benefic_besiegements(
                                    *natal);
                        bool valid_benefic =
                            benefic_result &&
                            benefic_result->size() ==
                                expected_benefic.size();
                        if (valid_benefic) {
                            for (std::size_t index = 0;
                                 index <
                                 expected_benefic.size();
                                 ++index) {
                                const auto& actual =
                                    (*benefic_result)[index];
                                const auto& expected =
                                    expected_benefic[index];
                                if (actual.target !=
                                        expected.target ||
                                    actual.behind !=
                                        expected.behind ||
                                    actual.ahead !=
                                        expected.ahead ||
                                    !near(
                                        actual
                                            .behind_gap_deg,
                                        expected
                                            .behind_gap_deg,
                                        1e-9) ||
                                    !near(
                                        actual
                                            .ahead_gap_deg,
                                        expected
                                            .ahead_gap_deg,
                                        1e-9)) {
                                    valid_benefic = false;
                                    break;
                                }
                            }
                        }
                        if (!benefic_result) {
                            std::fprintf(
                                stderr,
                                "western benefic "
                                "besiegements: %s\n",
                                benefic_result
                                    .error()
                                    .c_str());
                        }
                        if (!valid_benefic) {
                            std::puts(
                                "western benefic "
                                "besiegement mismatch");
                            ++failures;
                        }
                    }
                    {
                        using qizheng::western::
                            AlBiruniBesiegement;
                        using qizheng::western::
                            AlBiruniBesiegementKind;
                        using qizheng::western::
                            AlBiruniBesiegementOptions;
                        using qizheng::western::
                            AlBiruniBesiegementPair;
                        std::array<double, 7>
                            al_longitudes{};
                        bool have_al_bodies = true;
                        for (std::size_t index = 0;
                             index < 7; ++index) {
                            bool found = false;
                            for (const auto& row :
                                 natal->bodies) {
                                if (row.body !=
                                    kClassicalBodies[index]) {
                                    continue;
                                }
                                double value = std::fmod(
                                    row.ecliptic
                                        .longitude_deg,
                                    360.0);
                                if (value < 0.0) {
                                    value += 360.0;
                                }
                                al_longitudes[index] =
                                    value;
                                found = true;
                                break;
                            }
                            if (!found) {
                                have_al_bodies = false;
                            }
                        }
                        const auto al_normalize =
                            [](double value) {
                                double result = std::fmod(
                                    value, 360.0);
                                if (result < 0.0) {
                                    result += 360.0;
                                }
                                return result;
                            };
                        const auto al_sign_of =
                            [](double longitude) {
                                double value = std::fmod(
                                    longitude, 360.0);
                                if (value < 0.0) {
                                    value += 360.0;
                                }
                                return static_cast<
                                           std::size_t>(
                                           std::floor(
                                               value / 30.0)) %
                                       12;
                            };
                        const auto calculate_al_biruni =
                            [&](AlBiruniBesiegementPair
                                    pair) {
                                std::vector<
                                    AlBiruniBesiegement>
                                    expected;
                                if (!have_al_bodies) {
                                    return expected;
                                }
                                const bool malefics =
                                    pair ==
                                    AlBiruniBesiegementPair::
                                        Malefics;
                                const std::size_t first =
                                    malefics ? 4 : 3;
                                const std::size_t second =
                                    malefics ? 6 : 5;
                                const Body first_body =
                                    kClassicalBodies[first];
                                const Body second_body =
                                    kClassicalBodies[second];
                                const double first_longitude =
                                    al_longitudes[first];
                                const double second_longitude =
                                    al_longitudes[second];
                                const std::size_t first_sign =
                                    al_sign_of(
                                        first_longitude);
                                const std::size_t second_sign =
                                    al_sign_of(
                                        second_longitude);
                                for (std::size_t index = 0;
                                     index < 7; ++index) {
                                    if (index == first ||
                                        index == second) {
                                        continue;
                                    }
                                    const Body target =
                                        kClassicalBodies[index];
                                    const double target_longitude =
                                        al_longitudes[index];
                                    const std::size_t target_sign =
                                        al_sign_of(
                                            target_longitude);
                                    AlBiruniBesiegement event;
                                    event.target = target;
                                    bool found = false;
                                    if (first_sign ==
                                            target_sign &&
                                        second_sign ==
                                            target_sign) {
                                        const bool first_before =
                                            first_longitude <
                                            target_longitude;
                                        const bool second_before =
                                            second_longitude <
                                            target_longitude;
                                        if (first_before !=
                                            second_before) {
                                            const bool
                                                first_is_behind =
                                                    first_before;
                                            event.kind =
                                                AlBiruniBesiegementKind::
                                                    SameSign;
                                            event.behind =
                                                first_is_behind
                                                    ? first_body
                                                    : second_body;
                                            event.ahead =
                                                first_is_behind
                                                    ? second_body
                                                    : first_body;
                                            event
                                                .behind_gap_deg =
                                                al_normalize(
                                                    target_longitude -
                                                    (first_is_behind
                                                         ? first_longitude
                                                         : second_longitude));
                                            event
                                                .ahead_gap_deg =
                                                al_normalize(
                                                    (first_is_behind
                                                         ? second_longitude
                                                         : first_longitude) -
                                                    target_longitude);
                                            found = true;
                                        }
                                    } else {
                                        const std::size_t
                                            behind_sign =
                                                (target_sign +
                                                 11) %
                                                12;
                                        const std::size_t
                                            ahead_sign =
                                                (target_sign +
                                                 1) %
                                                12;
                                        const bool first_behind =
                                            first_sign ==
                                            behind_sign;
                                        const bool first_ahead =
                                            first_sign ==
                                            ahead_sign;
                                        const bool second_behind =
                                            second_sign ==
                                            behind_sign;
                                        const bool second_ahead =
                                            second_sign ==
                                            ahead_sign;
                                        if ((first_behind &&
                                             second_ahead) ||
                                            (second_behind &&
                                             first_ahead)) {
                                            const bool
                                                behind_is_first =
                                                    first_behind;
                                            event.kind =
                                                AlBiruniBesiegementKind::
                                                    NeighbouringSigns;
                                            event.behind =
                                                behind_is_first
                                                    ? first_body
                                                    : second_body;
                                            event.ahead =
                                                behind_is_first
                                                    ? second_body
                                                    : first_body;
                                            event
                                                .behind_gap_deg =
                                                al_normalize(
                                                    target_longitude -
                                                    (behind_is_first
                                                         ? first_longitude
                                                         : second_longitude));
                                            event
                                                .ahead_gap_deg =
                                                al_normalize(
                                                    (behind_is_first
                                                         ? second_longitude
                                                         : first_longitude) -
                                                    target_longitude);
                                            found = true;
                                        }
                                    }
                                    if (found) {
                                        expected.push_back(
                                            event);
                                    }
                                }
                                return expected;
                            };
                        for (const auto pair :
                             {AlBiruniBesiegementPair::
                                  Malefics,
                              AlBiruniBesiegementPair::
                                  Benefics}) {
                            AlBiruniBesiegementOptions
                                al_options;
                            al_options.pair = pair;
                            const auto actual_al =
                                qizheng::western::
                                    al_biruni_besiegements(
                                        *natal,
                                        al_options);
                            const auto expected_al =
                                calculate_al_biruni(
                                    pair);
                            bool valid_al =
                                have_al_bodies &&
                                actual_al &&
                                actual_al->size() ==
                                    expected_al.size();
                            if (valid_al) {
                                for (std::size_t index = 0;
                                     index <
                                     expected_al.size();
                                     ++index) {
                                    const auto& actual =
                                        (*actual_al)[index];
                                    const auto& expected =
                                        expected_al[index];
                                    if (actual.target !=
                                            expected.target ||
                                        actual.behind !=
                                            expected.behind ||
                                        actual.ahead !=
                                            expected.ahead ||
                                        actual.kind !=
                                            expected.kind ||
                                        !near(
                                            actual
                                                .behind_gap_deg,
                                            expected
                                                .behind_gap_deg,
                                            1e-12) ||
                                        !near(
                                            actual
                                                .ahead_gap_deg,
                                            expected
                                                .ahead_gap_deg,
                                            1e-12)) {
                                        valid_al = false;
                                        break;
                                    }
                                }
                            }
                            if (!actual_al) {
                                std::fprintf(
                                    stderr,
                                    "western al-Biruni "
                                    "besiegements: %s\n",
                                    actual_al
                                        .error()
                                        .c_str());
                            }
                            if (!valid_al) {
                                std::puts(
                                    "western al-Biruni "
                                    "besiegement mismatch");
                                ++failures;
                            }
                        }
                    }
                    {
                        using qizheng::western::
                            AlBiruniBesiegementPair;
                        using qizheng::western::
                            AlBiruniRayBesiegement;
                        using qizheng::western::
                            AlBiruniRayBesiegementOptions;
                        using qizheng::western::AspectKind;
                        std::array<double, 7>
                            ray_longitudes{};
                        bool have_ray_bodies = true;
                        for (std::size_t index = 0;
                             index < 7; ++index) {
                            bool found = false;
                            for (const auto& row :
                                 natal->bodies) {
                                if (row.body !=
                                    kClassicalBodies[index]) {
                                    continue;
                                }
                                double value = std::fmod(
                                    row.ecliptic
                                        .longitude_deg,
                                    360.0);
                                if (value < 0.0) {
                                    value += 360.0;
                                }
                                ray_longitudes[index] =
                                    value;
                                found = true;
                                break;
                            }
                            if (!found) {
                                have_ray_bodies = false;
                            }
                        }
                        const auto ray_normalize =
                            [](double value) {
                                double result = std::fmod(
                                    value, 360.0);
                                if (result < 0.0) {
                                    result += 360.0;
                                }
                                return result;
                            };
                        const auto calculate_ray_besiegements =
                            [&](AlBiruniBesiegementPair
                                    pair) {
                                std::vector<
                                    AlBiruniRayBesiegement>
                                    expected;
                                if (!have_ray_bodies) {
                                    return expected;
                                }
                                const bool malefics =
                                    pair ==
                                    AlBiruniBesiegementPair::
                                        Malefics;
                                const std::size_t first =
                                    malefics ? 4 : 3;
                                const std::size_t second =
                                    malefics ? 6 : 5;
                                const Body first_body =
                                    kClassicalBodies[first];
                                const Body second_body =
                                    kClassicalBodies[second];
                                struct RayFit {
                                    Body ahead =
                                        Body::Mars;
                                    Body behind =
                                        Body::Saturn;
                                    AspectKind aspect =
                                        AspectKind::Sextile;
                                    double ahead_gap = 0.0;
                                    double behind_gap = 0.0;
                                    double ahead_orb = 0.0;
                                    double behind_orb = 0.0;
                                    double total = 0.0;
                                };
                                for (std::size_t index = 0;
                                     index < 7; ++index) {
                                    if (index == first ||
                                        index == second) {
                                        continue;
                                    }
                                    const Body target =
                                        kClassicalBodies[index];
                                    const double target_longitude =
                                        ray_longitudes[index];
                                    const auto fit_for =
                                        [&](AspectKind aspect,
                                            double exact,
                                            double limit)
                                        -> std::optional<
                                            RayFit> {
                                        const double
                                            first_ahead_gap =
                                                ray_normalize(
                                                    ray_longitudes
                                                        [first] -
                                                    target_longitude);
                                        const double
                                            second_ahead_gap =
                                                ray_normalize(
                                                    ray_longitudes
                                                        [second] -
                                                    target_longitude);
                                        const double
                                            first_behind_gap =
                                                ray_normalize(
                                                    target_longitude -
                                                    ray_longitudes
                                                        [first]);
                                        const double
                                            second_behind_gap =
                                                ray_normalize(
                                                    target_longitude -
                                                    ray_longitudes
                                                        [second]);
                                        const auto
                                            satisfies =
                                                [&](double gap) {
                                                    return std::abs(
                                                               gap -
                                                               exact) <=
                                                           limit;
                                                };
                                        const bool first_ahead =
                                            satisfies(
                                                first_ahead_gap);
                                        const bool first_behind =
                                            satisfies(
                                                first_behind_gap);
                                        const bool second_ahead =
                                            satisfies(
                                                second_ahead_gap);
                                        const bool second_behind =
                                            satisfies(
                                                second_behind_gap);
                                        const auto make_fit =
                                            [&](Body ahead,
                                                Body behind,
                                                double ahead_gap,
                                                double behind_gap) {
                                                RayFit fit;
                                                fit.ahead =
                                                    ahead;
                                                fit.behind =
                                                    behind;
                                                fit.aspect =
                                                    aspect;
                                                fit.ahead_gap =
                                                    ahead_gap;
                                                fit.behind_gap =
                                                    behind_gap;
                                                fit.ahead_orb =
                                                    std::abs(
                                                        ahead_gap -
                                                        exact);
                                                fit.behind_orb =
                                                    std::abs(
                                                        behind_gap -
                                                        exact);
                                                fit.total =
                                                    fit.ahead_orb +
                                                    fit.behind_orb;
                                                return fit;
                                            };
                                        if (first_ahead &&
                                            second_behind) {
                                            return make_fit(
                                                first_body,
                                                second_body,
                                                first_ahead_gap,
                                                second_behind_gap);
                                        }
                                        if (second_ahead &&
                                            first_behind) {
                                            return make_fit(
                                                second_body,
                                                first_body,
                                                second_ahead_gap,
                                                first_behind_gap);
                                        }
                                        return std::nullopt;
                                    };
                                    const auto sextile = fit_for(
                                        AspectKind::Sextile,
                                        60.0, 6.0);
                                    const auto square = fit_for(
                                        AspectKind::Square,
                                        90.0, 7.0);
                                    std::optional<RayFit>
                                        chosen;
                                    if (sextile &&
                                        (!square ||
                                         sextile->total <=
                                             square->total)) {
                                        chosen = sextile;
                                    } else if (square) {
                                        chosen = square;
                                    }
                                    if (chosen) {
                                        AlBiruniRayBesiegement
                                            event;
                                        event.target =
                                            target;
                                        event.ahead =
                                            chosen->ahead;
                                        event.behind =
                                            chosen->behind;
                                        event.aspect =
                                            chosen->aspect;
                                        event.ahead_gap_deg =
                                            chosen->ahead_gap;
                                        event.behind_gap_deg =
                                            chosen->behind_gap;
                                        event.ahead_orb_deg =
                                            chosen->ahead_orb;
                                        event.behind_orb_deg =
                                            chosen->behind_orb;
                                        expected.push_back(
                                            event);
                                    }
                                }
                                return expected;
                            };
                        for (const auto pair :
                             {AlBiruniBesiegementPair::
                                  Malefics,
                              AlBiruniBesiegementPair::
                                  Benefics}) {
                            AlBiruniRayBesiegementOptions
                                ray_options;
                            ray_options.pair = pair;
                            const auto actual_ray =
                                qizheng::western::
                                    al_biruni_ray_besiegements(
                                        *natal,
                                        ray_options);
                            const auto expected_ray =
                                calculate_ray_besiegements(
                                    pair);
                            bool valid_ray =
                                have_ray_bodies &&
                                actual_ray &&
                                actual_ray->size() ==
                                    expected_ray.size();
                            if (valid_ray) {
                                for (std::size_t index = 0;
                                     index <
                                     expected_ray.size();
                                     ++index) {
                                    const auto& actual =
                                        (*actual_ray)[index];
                                    const auto& expected =
                                        expected_ray[index];
                                    if (actual.target !=
                                            expected.target ||
                                        actual.ahead !=
                                            expected.ahead ||
                                        actual.behind !=
                                            expected.behind ||
                                        actual.aspect !=
                                            expected.aspect ||
                                        !near(
                                            actual
                                                .ahead_gap_deg,
                                            expected
                                                .ahead_gap_deg,
                                            1e-12) ||
                                        !near(
                                            actual
                                                .behind_gap_deg,
                                            expected
                                                .behind_gap_deg,
                                            1e-12) ||
                                        !near(
                                            actual
                                                .ahead_orb_deg,
                                            expected
                                                .ahead_orb_deg,
                                            1e-12) ||
                                        !near(
                                            actual
                                                .behind_orb_deg,
                                            expected
                                                .behind_orb_deg,
                                            1e-12)) {
                                        valid_ray = false;
                                        break;
                                    }
                                }
                            }
                            if (!actual_ray) {
                                std::fprintf(
                                    stderr,
                                    "western al-Biruni ray "
                                    "besiegements: %s\n",
                                    actual_ray
                                        .error()
                                        .c_str());
                            }
                            if (!valid_ray) {
                                std::puts(
                                    "western al-Biruni ray "
                                    "besiegement mismatch");
                                ++failures;
                            }
                        }
                    }
                    {
                        using qizheng::western::
                            AlBiruniBesiegementPair;
                        using qizheng::western::
                            EnclosureIntervention;
                        using qizheng::western::
                            EnclosureInterventionOptions;
                        using qizheng::western::AspectKind;
                        std::array<double, 7>
                            intervention_longitudes{};
                        bool have_intervention_bodies = true;
                        for (std::size_t index = 0;
                             index < 7; ++index) {
                            bool found = false;
                            for (const auto& row :
                                 natal->bodies) {
                                if (row.body !=
                                    kClassicalBodies[index]) {
                                    continue;
                                }
                                double value = std::fmod(
                                    row.ecliptic
                                        .longitude_deg,
                                    360.0);
                                if (value < 0.0) {
                                    value += 360.0;
                                }
                                intervention_longitudes
                                    [index] = value;
                                found = true;
                                break;
                            }
                            if (!found) {
                                have_intervention_bodies =
                                    false;
                            }
                        }
                        const auto normalize_intervention =
                            [](double value) {
                                double result = std::fmod(
                                    value, 360.0);
                                if (result < 0.0) {
                                    result += 360.0;
                                }
                                return result;
                            };
                        const auto calculate_interventions =
                            [&](AlBiruniBesiegementPair
                                    pair) {
                                std::vector<
                                    EnclosureIntervention>
                                    expected;
                                if (!have_intervention_bodies) {
                                    return expected;
                                }
                                const bool malefics =
                                    pair ==
                                    AlBiruniBesiegementPair::
                                        Malefics;
                                const std::size_t first =
                                    malefics ? 4 : 3;
                                const std::size_t second =
                                    malefics ? 6 : 5;
                                struct Ray {
                                    AspectKind kind;
                                    double exact;
                                };
                                constexpr std::array<Ray, 5>
                                    rays = {{
                                        {AspectKind::
                                             Conjunction,
                                         0.0},
                                        {AspectKind::
                                             Sextile,
                                         60.0},
                                        {AspectKind::Square,
                                         90.0},
                                        {AspectKind::Trine,
                                         120.0},
                                        {AspectKind::
                                             Opposition,
                                         180.0},
                                    }};
                                for (std::size_t
                                         target_index = 0;
                                     target_index < 7;
                                     ++target_index) {
                                    if (target_index == first ||
                                        target_index ==
                                            second) {
                                        continue;
                                    }
                                    const Body target =
                                        kClassicalBodies
                                            [target_index];
                                    const double target_longitude =
                                        intervention_longitudes
                                            [target_index];
                                    for (std::size_t
                                             intervenor_index =
                                             0;
                                         intervenor_index < 7;
                                         ++intervenor_index) {
                                        if (intervenor_index ==
                                                target_index ||
                                            intervenor_index ==
                                                first ||
                                            intervenor_index ==
                                                second) {
                                            continue;
                                        }
                                        const Body
                                            intervenor =
                                                kClassicalBodies
                                                    [intervenor_index];
                                        const double
                                            intervenor_longitude =
                                                intervention_longitudes
                                                    [intervenor_index];
                                        const double
                                            directed =
                                                std::remainder(
                                                    target_longitude -
                                                        intervenor_longitude,
                                                    360.0);
                                        const double
                                            separation =
                                                std::abs(
                                                    directed);
                                        bool found = false;
                                        EnclosureIntervention
                                            event;
                                        event.target =
                                            target;
                                        event.intervenor =
                                            intervenor;
                                        double best_error =
                                            0.0;
                                        for (const Ray& ray :
                                             rays) {
                                            const double
                                                error =
                                                    std::abs(
                                                        separation -
                                                        ray.exact);
                                            if (error > 7.0) {
                                                continue;
                                            }
                                            if (found &&
                                                error >=
                                                    best_error) {
                                                continue;
                                            }
                                            const double
                                                point =
                                                    normalize_intervention(
                                                        directed >=
                                                                0.0
                                                            ? intervenor_longitude +
                                                                  ray.exact
                                                            : intervenor_longitude -
                                                                  ray.exact);
                                            event.aspect =
                                                ray.kind;
                                            event
                                                .point_longitude_deg =
                                                point;
                                            event
                                                .offset_from_target_deg =
                                                std::remainder(
                                                    point -
                                                        target_longitude,
                                                    360.0);
                                            event.orb_deg =
                                                error;
                                            best_error =
                                                error;
                                            found = true;
                                        }
                                        if (found) {
                                            expected
                                                .push_back(
                                                    event);
                                        }
                                    }
                                }
                                return expected;
                            };
                        for (const auto pair :
                             {AlBiruniBesiegementPair::
                                  Benefics,
                              AlBiruniBesiegementPair::
                                  Malefics}) {
                            EnclosureInterventionOptions
                                intervention_options;
                            intervention_options.pair =
                                pair;
                            const auto actual_intervention =
                                qizheng::western::
                                    enclosure_interventions(
                                        *natal,
                                        intervention_options);
                            const auto
                                expected_intervention =
                                    calculate_interventions(
                                        pair);
                            bool valid_intervention =
                                have_intervention_bodies &&
                                actual_intervention &&
                                actual_intervention
                                        ->size() ==
                                    expected_intervention
                                        .size();
                            if (valid_intervention) {
                                for (std::size_t index = 0;
                                     index <
                                     expected_intervention
                                         .size();
                                     ++index) {
                                    const auto& actual =
                                        (*actual_intervention)
                                            [index];
                                    const auto& expected =
                                        expected_intervention
                                            [index];
                                    if (actual.target !=
                                            expected.target ||
                                        actual.intervenor !=
                                            expected.intervenor ||
                                        actual.aspect !=
                                            expected.aspect ||
                                        !near(
                                            actual
                                                .point_longitude_deg,
                                            expected
                                                .point_longitude_deg,
                                            1e-12) ||
                                        !near(
                                            actual
                                                .offset_from_target_deg,
                                            expected
                                                .offset_from_target_deg,
                                            1e-12) ||
                                        !near(
                                            actual.orb_deg,
                                            expected.orb_deg,
                                            1e-12)) {
                                        valid_intervention =
                                            false;
                                        break;
                                    }
                                }
                            }
                            if (!actual_intervention) {
                                std::fprintf(
                                    stderr,
                                    "western enclosure "
                                    "interventions: %s\n",
                                    actual_intervention
                                        .error()
                                        .c_str());
                            }
                            if (!valid_intervention) {
                                std::puts(
                                    "western enclosure "
                                    "intervention mismatch");
                                ++failures;
                            }
                        }
                    }
                    {
                        using qizheng::western::AspectKind;
                        using qizheng::western::Containment;
                        using qizheng::western::ZodiacSign;
                        std::array<double, 7>
                            containment_longitudes{};
                        bool have_containment_bodies = true;
                        for (std::size_t index = 0;
                             index < 7; ++index) {
                            bool found = false;
                            for (const auto& row :
                                 natal->bodies) {
                                if (row.body !=
                                    kClassicalBodies[index]) {
                                    continue;
                                }
                                double value = std::fmod(
                                    row.ecliptic
                                        .longitude_deg,
                                    360.0);
                                if (value < 0.0) {
                                    value += 360.0;
                                }
                                containment_longitudes
                                    [index] = value;
                                found = true;
                                break;
                            }
                            if (!found) {
                                have_containment_bodies =
                                    false;
                            }
                        }
                        const auto containment_sign =
                            [](double longitude) {
                                double value = std::fmod(
                                    longitude, 360.0);
                                if (value < 0.0) {
                                    value += 360.0;
                                }
                                return static_cast<
                                           std::size_t>(
                                           std::floor(
                                               value / 30.0)) %
                                       12;
                            };
                        const auto containment_aspect =
                            [](std::size_t offset)
                            -> std::optional<AspectKind> {
                            switch (offset) {
                                case 2:
                                case 10:
                                    return AspectKind::
                                        Sextile;
                                case 3:
                                case 9:
                                    return AspectKind::
                                        Square;
                                case 4:
                                case 8:
                                    return AspectKind::
                                        Trine;
                                case 6:
                                    return AspectKind::
                                        Opposition;
                                default:
                                    return std::nullopt;
                            }
                        };
                        std::vector<Containment>
                            expected_containment;
                        if (have_containment_bodies) {
                            for (std::size_t
                                     target_index = 0;
                                 target_index < 7;
                                 ++target_index) {
                                const Body target =
                                    kClassicalBodies
                                        [target_index];
                                const std::size_t
                                    target_sign =
                                        containment_sign(
                                            containment_longitudes
                                                [target_index]);
                                const std::size_t
                                    behind_sign =
                                        (target_sign + 11) %
                                        12;
                                const std::size_t
                                    ahead_sign =
                                        (target_sign + 1) %
                                        12;
                                for (std::size_t
                                         encloser_index = 0;
                                     encloser_index < 7;
                                     ++encloser_index) {
                                    if (encloser_index ==
                                        target_index) {
                                        continue;
                                    }
                                    const Body encloser =
                                        kClassicalBodies
                                            [encloser_index];
                                    const std::size_t
                                        encloser_sign =
                                            containment_sign(
                                                containment_longitudes
                                                    [encloser_index]);
                                    const auto
                                        behind_aspect =
                                            containment_aspect(
                                                (behind_sign +
                                                 12 -
                                                 encloser_sign) %
                                                12);
                                    const auto
                                        ahead_aspect =
                                            containment_aspect(
                                                (ahead_sign +
                                                 12 -
                                                 encloser_sign) %
                                                12);
                                    if (!behind_aspect ||
                                        !ahead_aspect) {
                                        continue;
                                    }
                                    Containment event;
                                    event.target = target;
                                    event.encloser =
                                        encloser;
                                    event.target_sign =
                                        static_cast<
                                            ZodiacSign>(
                                            target_sign);
                                    event.behind_sign =
                                        static_cast<
                                            ZodiacSign>(
                                            behind_sign);
                                    event.ahead_sign =
                                        static_cast<
                                            ZodiacSign>(
                                            ahead_sign);
                                    event.behind_aspect =
                                        *behind_aspect;
                                    event.ahead_aspect =
                                        *ahead_aspect;
                                    expected_containment
                                        .push_back(event);
                                }
                            }
                        }
                        const auto actual_containment =
                            qizheng::western::containments(
                                *natal);
                        bool valid_containment =
                            have_containment_bodies &&
                            actual_containment &&
                            actual_containment->size() ==
                                expected_containment
                                    .size();
                        if (valid_containment) {
                            for (std::size_t index = 0;
                                 index <
                                 expected_containment
                                     .size();
                                 ++index) {
                                const auto& actual =
                                    (*actual_containment)
                                        [index];
                                const auto& expected =
                                    expected_containment
                                        [index];
                                if (actual.target !=
                                        expected.target ||
                                    actual.encloser !=
                                        expected.encloser ||
                                    actual.target_sign !=
                                        expected.target_sign ||
                                    actual.behind_sign !=
                                        expected.behind_sign ||
                                    actual.ahead_sign !=
                                        expected.ahead_sign ||
                                    actual.behind_aspect !=
                                        expected.behind_aspect ||
                                    actual.ahead_aspect !=
                                        expected.ahead_aspect) {
                                    valid_containment =
                                        false;
                                    break;
                                }
                            }
                        }
                        if (!actual_containment) {
                            std::fprintf(
                                stderr,
                                "western containments: %s\n",
                                actual_containment
                                    .error()
                                    .c_str());
                        }
                        if (!valid_containment) {
                            std::puts(
                                "western containment "
                                "mismatch");
                            ++failures;
                        }
                    }
                    {
                        using qizheng::western::
                            AlBiruniBesiegementPair;
                        using qizheng::western::
                            Besiegement;
                        using qizheng::western::
                            EnclosureInterventionOptions;
                        using qizheng::western::
                            UnmitigatedBesiegementOptions;
                        const auto filter_unmitigated =
                            [](const auto& besieged,
                               const auto& interventions) {
                                std::vector<Besiegement>
                                    result;
                                if (!besieged ||
                                    !interventions) {
                                    return result;
                                }
                                for (const auto& event :
                                     *besieged) {
                                    bool mitigated = false;
                                    for (const auto&
                                             intervention :
                                         *interventions) {
                                        if (intervention
                                                .target ==
                                            event.target) {
                                            mitigated = true;
                                            break;
                                        }
                                    }
                                    if (!mitigated) {
                                        result.push_back(
                                            event);
                                    }
                                }
                                return result;
                            };
                        const auto same_besiegements =
                            [&](const auto& actual,
                                const std::vector<
                                    Besiegement>&
                                    expected) {
                                if (!actual ||
                                    actual->size() !=
                                        expected.size()) {
                                    return false;
                                }
                                for (std::size_t index = 0;
                                     index <
                                     expected.size();
                                     ++index) {
                                    const auto& a =
                                        (*actual)[index];
                                    const auto& e =
                                        expected[index];
                                    if (a.target !=
                                            e.target ||
                                        a.behind !=
                                            e.behind ||
                                        a.ahead !=
                                            e.ahead ||
                                        !near(
                                            a.behind_gap_deg,
                                            e.behind_gap_deg,
                                            1e-12) ||
                                        !near(
                                            a.ahead_gap_deg,
                                            e.ahead_gap_deg,
                                            1e-12)) {
                                        return false;
                                    }
                                }
                                return true;
                            };
                        const auto malefic_body =
                            qizheng::western::
                                besiegements(*natal);
                        const auto malefic_interventions =
                            qizheng::western::
                                enclosure_interventions(
                                    *natal);
                        const auto benefic_body =
                            qizheng::western::
                                benefic_besiegements(
                                    *natal);
                        EnclosureInterventionOptions
                            benefic_intervention_options;
                        benefic_intervention_options.pair =
                            AlBiruniBesiegementPair::
                                Benefics;
                        const auto benefic_interventions =
                            qizheng::western::
                                enclosure_interventions(
                                    *natal,
                                    benefic_intervention_options);
                        const auto malefic_actual =
                            qizheng::western::
                                unmitigated_besiegements(
                                    *natal);
                        UnmitigatedBesiegementOptions
                            benefic_unmitigated_options;
                        benefic_unmitigated_options.pair =
                            AlBiruniBesiegementPair::
                                Benefics;
                        const auto benefic_actual =
                            qizheng::western::
                                unmitigated_besiegements(
                                    *natal,
                                    benefic_unmitigated_options);
                        const bool malefic_valid =
                            malefic_body &&
                            malefic_interventions;
                        const bool benefic_valid =
                            benefic_body &&
                            benefic_interventions;
                        if (!malefic_valid ||
                            !benefic_valid ||
                            !same_besiegements(
                                malefic_actual,
                                filter_unmitigated(
                                    malefic_body,
                                    malefic_interventions)) ||
                            !same_besiegements(
                                benefic_actual,
                                filter_unmitigated(
                                    benefic_body,
                                    benefic_interventions))) {
                            std::puts(
                                "western unmitigated "
                                "besiegement mismatch");
                            ++failures;
                        }
                    }
                    if (!dignities) {
                        std::fprintf(
                            stderr,
                            "western classical dignities for "
                            "reception: %s\n",
                            dignities.error().c_str());
                        ++failures;
                    } else if (!reception_set) {
                        std::fprintf(
                            stderr,
                            "western receptions: %s\n",
                            reception_set.error().c_str());
                        ++failures;
                    } else {
                        const auto same_receptions =
                            [](const ReceptionSet& first,
                               const ReceptionSet& second) {
                            if (first.receptions.size() !=
                                    second.receptions.size() ||
                                first.mutual_receptions.size() !=
                                    second.mutual_receptions.size()) {
                                return false;
                            }
                            for (std::size_t index = 0;
                                 index <
                                 first.receptions.size();
                                 ++index) {
                                const auto& a =
                                    first.receptions[index];
                                const auto& b =
                                    second.receptions[index];
                                if (a.receiver != b.receiver ||
                                    a.received != b.received ||
                                    a.dignity != b.dignity ||
                                    a.aspect != b.aspect) {
                                    return false;
                                }
                            }
                            for (std::size_t index = 0;
                                 index < first
                                             .mutual_receptions
                                             .size();
                                 ++index) {
                                const auto& a = first
                                                    .mutual_receptions
                                                    [index];
                                const auto& b = second
                                                    .mutual_receptions
                                                    [index];
                                if (a.first != b.first ||
                                    a.second != b.second) {
                                    return false;
                                }
                            }
                            return true;
                        };
                        if (reception_set->day_chart !=
                                dignities->day_chart ||
                            reception_set->require_aspect ||
                            reception_set->dignity_options
                                    .triplicity_system !=
                                qizheng::western::
                                    TriplicitySystem::Dorothean ||
                            reception_set->dignity_options
                                    .term_system !=
                                qizheng::western::
                                    TermSystem::Egyptian ||
                            reception_set->dignity_options
                                .count_participating_triplicity ||
                            !near(
                                reception_set->aspect_orbs
                                    .conjunction_deg,
                                8.0, 0.0) ||
                            !near(
                                reception_set->aspect_orbs
                                    .sextile_deg,
                                6.0, 0.0) ||
                            reception_set->aspect_orbs
                                .quintile_deg) {
                            std::puts(
                                "western reception defaults "
                                "mismatch");
                            ++failures;
                        }
                        const auto aspect_between =
                            [&](Body first, Body second)
                                -> std::optional<AspectKind> {
                            for (const auto& aspect :
                                 natal->aspects) {
                                if ((aspect.first == first &&
                                     aspect.second == second) ||
                                    (aspect.first == second &&
                                     aspect.second == first)) {
                                    return aspect.kind;
                                }
                            }
                            return std::nullopt;
                        };
                        std::vector<Reception> expected;
                        for (std::size_t receiver_index = 0;
                             receiver_index <
                             kClassicalRulers.size();
                             ++receiver_index) {
                            const auto receiver =
                                kClassicalRulers
                                    [receiver_index];
                            for (std::size_t received_index = 0;
                                 received_index <
                                 kClassicalRulers.size();
                                 ++received_index) {
                                if (receiver_index ==
                                    received_index) {
                                    continue;
                                }
                                const auto received =
                                    kClassicalRulers
                                        [received_index];
                                const auto& dignity =
                                    dignities
                                        ->bodies[received_index];
                                const auto aspect =
                                    aspect_between(
                                        kClassicalBodies
                                            [received_index],
                                        kClassicalBodies
                                            [receiver_index]);
                                const auto add =
                                    [&](ReceptionDignity
                                            kind) {
                                    expected.push_back(
                                        Reception{
                                            receiver,
                                            received,
                                            kind,
                                            aspect,
                                        });
                                };
                                if (dignity.domicile_ruler ==
                                    receiver) {
                                    add(ReceptionDignity::
                                            Domicile);
                                }
                                if (dignity.exaltation_ruler &&
                                    *dignity
                                         .exaltation_ruler ==
                                        receiver) {
                                    add(ReceptionDignity::
                                            Exaltation);
                                }
                                const auto triplicity_ruler =
                                    dignities->day_chart
                                        ? dignity
                                              .triplicity_rulers
                                              .day
                                        : dignity
                                              .triplicity_rulers
                                              .night;
                                if (triplicity_ruler ==
                                    receiver) {
                                    add(ReceptionDignity::
                                            Triplicity);
                                }
                                if (dignity.term_ruler ==
                                    receiver) {
                                    add(ReceptionDignity::
                                            Term);
                                }
                                if (dignity.face_ruler ==
                                    receiver) {
                                    add(ReceptionDignity::
                                            Face);
                                }
                            }
                        }
                        std::array<
                            std::array<bool,
                                       kClassicalRulers.size()>,
                            kClassicalRulers.size()>
                            received_by{};
                        for (const auto& reception :
                             expected) {
                            const auto receiver =
                                static_cast<std::size_t>(
                                    reception.receiver);
                            const auto received =
                                static_cast<std::size_t>(
                                    reception.received);
                            received_by[receiver]
                                       [received] = true;
                            if (receiver == received) {
                                std::puts(
                                    "western reception "
                                    "self relation");
                                ++failures;
                            }
                        }
                        std::vector<MutualReception>
                            expected_mutual;
                        for (std::size_t first = 0;
                             first <
                             kClassicalRulers.size();
                             ++first) {
                            for (std::size_t second = first + 1;
                                 second <
                                 kClassicalRulers.size();
                                 ++second) {
                                if (received_by[first][second] &&
                                    received_by[second][first]) {
                                    expected_mutual.push_back(
                                        MutualReception{
                                            kClassicalRulers
                                                [first],
                                            kClassicalRulers
                                                [second],
                                        });
                                }
                            }
                        }
                        if (reception_set->receptions.size() !=
                                expected.size() ||
                            reception_set->mutual_receptions
                                    .size() !=
                                expected_mutual.size()) {
                            std::puts(
                                "western reception count "
                                "mismatch");
                            ++failures;
                        } else {
                            for (std::size_t index = 0;
                                 index < expected.size();
                                 ++index) {
                                const auto& actual =
                                    reception_set
                                        ->receptions[index];
                                const auto& wanted =
                                    expected[index];
                                if (actual.receiver !=
                                        wanted.receiver ||
                                    actual.received !=
                                        wanted.received ||
                                    actual.dignity !=
                                        wanted.dignity ||
                                    actual.aspect !=
                                        wanted.aspect) {
                                    std::fprintf(
                                        stderr,
                                        "western reception row "
                                        "%zu mismatch\n",
                                        index);
                                    ++failures;
                                }
                            }
                            for (std::size_t index = 0;
                                 index <
                                 expected_mutual.size();
                                 ++index) {
                                const auto& actual =
                                    reception_set
                                        ->mutual_receptions
                                            [index];
                                const auto& wanted =
                                    expected_mutual[index];
                                if (actual.first !=
                                        wanted.first ||
                                    actual.second !=
                                        wanted.second) {
                                    std::fprintf(
                                        stderr,
                                        "western mutual "
                                        "reception row %zu "
                                        "mismatch\n",
                                        index);
                                    ++failures;
                                }
                            }
                        }
                        auto without_houses = *natal;
                        without_houses.houses
                            .cusp_longitudes_deg.fill(
                                std::nan(""));
                        const auto house_free =
                            qizheng::western::receptions(
                                without_houses);
                        if (!house_free ||
                            !same_receptions(
                                *reception_set,
                                *house_free)) {
                            std::puts(
                                "western reception should "
                                "not require houses");
                            ++failures;
                        }
                        ReceptionOptions required;
                        required.require_aspect = true;
                        const auto with_aspect =
                            qizheng::western::receptions(
                                *natal, required);
                        auto without_aspect_list = *natal;
                        without_aspect_list.aspects.clear();
                        const auto recomputed_aspects =
                            qizheng::western::receptions(
                                without_aspect_list,
                                required);
                        const auto expected_with_aspect =
                            static_cast<std::size_t>(
                                std::count_if(
                                    expected.begin(),
                                    expected.end(),
                                    [](const Reception&
                                           reception) {
                                        return reception
                                            .aspect
                                            .has_value();
                                    }));
                        if (!with_aspect ||
                            !recomputed_aspects ||
                            with_aspect->receptions.size() !=
                                expected_with_aspect ||
                            !std::all_of(
                                with_aspect->receptions
                                    .begin(),
                                with_aspect->receptions
                                    .end(),
                                [](const Reception&
                                       reception) {
                                    return reception.aspect
                                        .has_value();
                                }) ||
                            !same_receptions(
                                *with_aspect,
                                *recomputed_aspects)) {
                            std::puts(
                                "western reception aspect "
                                "mismatch");
                            ++failures;
                        }
                    }
                }
                {
                    using qizheng::Body;
                    using qizheng::western::AlmutenFigurisSet;
                    using qizheng::western::AlmutenPlaceKind;
                    using qizheng::western::ClassicalRuler;
                    using qizheng::western::SyzygyKind;

                    const auto dignities =
                        qizheng::western::classical_dignities(
                            *natal);
                    const auto scores =
                        qizheng::western::dignity_scores(
                            *natal);
                    if (!dignities) {
                        std::fprintf(
                            stderr,
                            "western dignity scores "
                            "dignities: %s\n",
                            dignities.error().c_str());
                        ++failures;
                    } else if (!scores) {
                        std::fprintf(
                            stderr,
                            "western dignity scores: %s\n",
                            scores.error().c_str());
                        ++failures;
                    } else {
                        if (scores->day_chart !=
                                dignities->day_chart ||
                            scores->options
                                    .triplicity_system !=
                                qizheng::western::
                                    TriplicitySystem::Dorothean ||
                            scores->options.term_system !=
                                qizheng::western::
                                    TermSystem::Egyptian ||
                            scores->options
                                .count_participating_triplicity) {
                            std::puts(
                                "western dignity score "
                                "defaults mismatch");
                            ++failures;
                        }
                        for (std::size_t index = 0;
                             index < scores->bodies.size();
                             ++index) {
                            const auto& dignity =
                                dignities->bodies[index];
                            int expected = 0;
                            expected += dignity.domicile ? 5 : 0;
                            expected +=
                                dignity.exaltation ? 4 : 0;
                            expected +=
                                dignity.triplicity ? 3 : 0;
                            expected += dignity.term ? 2 : 0;
                            expected += dignity.face ? 1 : 0;
                            expected -= dignity.detriment ? 5 : 0;
                            expected -= dignity.fall ? 4 : 0;
                            const bool peregrine =
                                !dignity.domicile &&
                                !dignity.exaltation &&
                                !dignity.triplicity &&
                                !dignity.term &&
                                !dignity.face &&
                                !dignity.detriment &&
                                !dignity.fall;
                            if (peregrine) {
                                expected -= 5;
                            }
                            if (scores->bodies[index].ruler !=
                                    static_cast<
                                        ClassicalRuler>(
                                        index) ||
                                scores->bodies[index].score !=
                                    expected ||
                                scores->bodies[index]
                                        .peregrine !=
                                    peregrine) {
                                std::fprintf(
                                    stderr,
                                    "western dignity score "
                                    "row %zu mismatch\n",
                                    index);
                                ++failures;
                            }
                        }
                    }

                    const auto syzygy =
                        qizheng::western::prenatal_syzygy(
                            *ephemeris, kJd);
                    if (!syzygy) {
                        std::fprintf(
                            stderr,
                            "western prenatal syzygy: %s\n",
                            syzygy.error().c_str());
                        ++failures;
                    } else {
                        if (syzygy->jd_tdb > kJd + 1e-9 ||
                            syzygy->jd_tdb < kJd - 16.0) {
                            std::puts(
                                "western prenatal syzygy "
                                "time out of range");
                            ++failures;
                        }
                        const auto sun =
                            ephemeris
                                ->apparent_geocentric_ecliptic(
                                    Body::Sun,
                                    syzygy->jd_tdb);
                        const auto moon =
                            ephemeris
                                ->apparent_geocentric_ecliptic(
                                    Body::Moon,
                                    syzygy->jd_tdb);
                        if (!sun || !moon) {
                            std::puts(
                                "western prenatal syzygy "
                                "provider lookup failed");
                            ++failures;
                        } else {
                            const double sun_lon =
                                normalize_degrees(
                                    sun->longitude_deg);
                            const double moon_lon =
                                normalize_degrees(
                                    moon->longitude_deg);
                            const double separation =
                                std::abs(std::remainder(
                                    moon_lon - sun_lon,
                                    360.0));
                            const double expected_separation =
                                syzygy->kind ==
                                        SyzygyKind::NewMoon
                                    ? 0.0
                                    : 180.0;
                            if (!near(
                                    syzygy
                                        ->sun_longitude_deg,
                                    sun_lon, 1e-6) ||
                                !near(
                                    syzygy
                                        ->moon_longitude_deg,
                                    moon_lon, 1e-6) ||
                                !near(
                                    separation,
                                    expected_separation,
                                    1e-6)) {
                                std::puts(
                                    "western prenatal syzygy "
                                    "longitude mismatch");
                                ++failures;
                            }
                        }
                    }

                    const auto fortune =
                        qizheng::western::part_of_fortune(
                            *natal);
                    if (!fortune) {
                        std::fprintf(
                            stderr,
                            "western almuten fortune: %s\n",
                            fortune.error().c_str());
                        ++failures;
                    }
                    const auto almuten =
                        qizheng::western::almuten_figuris(
                            *ephemeris, *natal);
                    if (!almuten) {
                        std::fprintf(
                            stderr,
                            "western almuten figuris: %s\n",
                            almuten.error().c_str());
                        ++failures;
                    } else if (dignities && syzygy &&
                               fortune) {
                        const AlmutenFigurisSet& set =
                            *almuten;
                        if (set.day_chart !=
                                dignities->day_chart ||
                            set.options
                                    .triplicity_system !=
                                qizheng::western::
                                    TriplicitySystem::Dorothean ||
                            set.options.term_system !=
                                qizheng::western::
                                    TermSystem::Egyptian ||
                            set.options
                                .count_participating_triplicity ||
                            set.syzygy.kind !=
                                syzygy->kind ||
                            !near(
                                set.syzygy.jd_tdb,
                                syzygy->jd_tdb, 1e-9) ||
                            !near(
                                set.syzygy
                                    .sun_longitude_deg,
                                syzygy
                                    ->sun_longitude_deg,
                                1e-9) ||
                            !near(
                                set.syzygy
                                    .moon_longitude_deg,
                                syzygy
                                    ->moon_longitude_deg,
                                1e-9)) {
                            std::puts(
                                "western almuten metadata "
                                "mismatch");
                            ++failures;
                        }
                        const std::array<double, 5>
                            expected_longitudes = {
                                normalize_degrees(
                                    natal->bodies[0]
                                        .ecliptic
                                        .longitude_deg),
                                normalize_degrees(
                                    natal->bodies[1]
                                        .ecliptic
                                        .longitude_deg),
                                normalize_degrees(
                                    natal->angles
                                        .ascendant_deg),
                                normalize_degrees(*fortune),
                                normalize_degrees(
                                    syzygy
                                        ->moon_longitude_deg),
                            };
                        for (std::size_t index = 0;
                             index <
                             set.places.size();
                             ++index) {
                            const auto& place =
                                set.places[index];
                            const auto zodiac =
                                qizheng::western::
                                    zodiac_position(
                                        expected_longitudes
                                            [index]);
                            if (place.kind !=
                                    static_cast<
                                        AlmutenPlaceKind>(
                                        index) ||
                                !near(
                                    place.longitude_deg,
                                    expected_longitudes
                                        [index],
                                    1e-9)) {
                                std::fprintf(
                                    stderr,
                                    "western almuten place "
                                    "%zu mismatch\n",
                                    index);
                                ++failures;
                                continue;
                            }
                            int best =
                                place.scores[0];
                            for (const int score :
                                 place.scores) {
                                if (score > best) {
                                    best = score;
                                }
                            }
                            std::vector<ClassicalRuler>
                                expected_almutens;
                            for (std::size_t ruler = 0;
                                 ruler <
                                 place.scores.size();
                                 ++ruler) {
                                if (place
                                        .scores[ruler] ==
                                    best) {
                                    expected_almutens
                                        .push_back(
                                            static_cast<
                                                ClassicalRuler>(
                                                ruler));
                                }
                            }
                            if (!zodiac ||
                                place.zodiac.sign !=
                                    zodiac->sign ||
                                !near(
                                    place.zodiac
                                        .degree_in_sign,
                                    zodiac
                                        ->degree_in_sign,
                                    1e-9) ||
                                place.almutens !=
                                    expected_almutens) {
                                std::fprintf(
                                    stderr,
                                    "western almuten place "
                                    "%zu almutens mismatch\n",
                                    index);
                                ++failures;
                            }
                        }
                        std::array<int, 7> totals{};
                        for (std::size_t index = 0;
                             index <
                             set.places.size();
                             ++index) {
                            for (std::size_t ruler = 0;
                                 ruler < totals.size();
                                 ++ruler) {
                                totals[ruler] +=
                                    set.places[index]
                                        .scores[ruler];
                            }
                        }
                        if (totals != set.totals) {
                            std::puts(
                                "western almuten totals "
                                "mismatch");
                            ++failures;
                        }
                        int best_total =
                            set.totals[0];
                        for (const int total :
                             set.totals) {
                            if (total > best_total) {
                                best_total = total;
                            }
                        }
                        std::vector<ClassicalRuler>
                            expected_almutens;
                        for (std::size_t ruler = 0;
                             ruler < set.totals.size();
                             ++ruler) {
                            if (set.totals[ruler] ==
                                best_total) {
                                expected_almutens
                                    .push_back(
                                        static_cast<
                                            ClassicalRuler>(
                                            ruler));
                            }
                        }
                        if (set.almutens !=
                            expected_almutens) {
                            std::puts(
                                "western almuten winners "
                                "mismatch");
                            ++failures;
                        }
                    }
                }
                {
                    constexpr std::array<qizheng::Body, 10>
                        kPointBodies = {
                            qizheng::Body::Sun,
                            qizheng::Body::Moon,
                            qizheng::Body::Mercury,
                            qizheng::Body::Venus,
                            qizheng::Body::Mars,
                            qizheng::Body::Jupiter,
                            qizheng::Body::Saturn,
                            qizheng::Body::Uranus,
                            qizheng::Body::Neptune,
                            qizheng::Body::Pluto,
                        };
                    const auto point_longitude =
                        [&](std::size_t index) -> double {
                        if (index < kPointBodies.size()) {
                            return natal->bodies[index]
                                .ecliptic.longitude_deg;
                        }
                        return index == 10
                                   ? natal->angles
                                         .ascendant_deg
                                   : natal->angles
                                         .midheaven_deg;
                    };
                    const auto same_zodiac =
                        [&](double first, double second) {
                        const auto first_zodiac =
                            qizheng::western::zodiac_position(
                                first);
                        const auto second_zodiac =
                            qizheng::western::zodiac_position(
                                second);
                        return first_zodiac &&
                               second_zodiac &&
                               first_zodiac->sign ==
                                   second_zodiac->sign &&
                               near(first_zodiac
                                        ->degree_in_sign,
                                    second_zodiac
                                        ->degree_in_sign,
                                    1e-9);
                    };
                    const auto antiscions =
                        qizheng::western::antiscion_positions(
                            *natal);
                    if (!antiscions) {
                        std::fprintf(
                            stderr,
                            "western antiscion positions: %s\n",
                            antiscions.error().c_str());
                        ++failures;
                    } else {
                        for (std::size_t index = 0;
                             index <
                             qizheng::western::kChartPointCount;
                             ++index) {
                            const auto& row =
                                antiscions->positions[index];
                            const double source =
                                normalize_degrees(
                                    point_longitude(index));
                            const double antiscion =
                                normalize_degrees(
                                    180.0 - source);
                            const double contra =
                                normalize_degrees(
                                    360.0 - source);
                            const auto antiscion_house =
                                qizheng::western::
                                    house_of_longitude(
                                        natal->houses,
                                        antiscion);
                            const auto contra_house =
                                qizheng::western::
                                    house_of_longitude(
                                        natal->houses,
                                        contra);
                            if (row.point !=
                                    static_cast<
                                        qizheng::western::
                                            ChartPoint>(index) ||
                                !near(row.longitude_deg,
                                      source, 1e-9) ||
                                !same_zodiac(row.longitude_deg,
                                             source) ||
                                !near(row.antiscion_longitude_deg,
                                      antiscion, 1e-9) ||
                                !near(row.contra_antiscion_longitude_deg,
                                      contra, 1e-9) ||
                                !same_zodiac(
                                    row.antiscion_longitude_deg,
                                    antiscion) ||
                                !same_zodiac(
                                    row.contra_antiscion_longitude_deg,
                                    contra) ||
                                !antiscion_house ||
                                !contra_house ||
                                row.antiscion_house !=
                                    *antiscion_house ||
                                row.contra_antiscion_house !=
                                    *contra_house) {
                                std::fprintf(
                                    stderr,
                                    "western antiscion "
                                    "position %zu mismatch\n",
                                    index);
                                ++failures;
                            }
                        }
                    }
                    const auto contacts =
                        qizheng::western::antiscion_contacts(
                            *natal);
                    if (!contacts) {
                        std::fprintf(
                            stderr,
                            "western antiscion contacts: %s\n",
                            contacts.error().c_str());
                        ++failures;
                    } else {
                        if (!near(contacts->allowed_orb_deg,
                                  1.0, 0.0)) {
                            std::puts(
                                "western antiscion contact "
                                "default orb mismatch");
                            ++failures;
                        }
                        for (const auto& contact :
                             contacts->contacts) {
                            const std::size_t first =
                                static_cast<std::size_t>(
                                    contact.first);
                            const std::size_t second =
                                static_cast<std::size_t>(
                                    contact.second);
                            const double first_longitude =
                                normalize_degrees(
                                    point_longitude(first));
                            const double second_longitude =
                                normalize_degrees(
                                    point_longitude(second));
                            const double expected_reflected =
                                contact.kind ==
                                        qizheng::western::
                                            AntiscionKind::
                                                Antiscion
                                    ? normalize_degrees(
                                          180.0 -
                                          first_longitude)
                                    : normalize_degrees(
                                          360.0 -
                                          first_longitude);
                            const double expected_orb =
                                std::abs(std::remainder(
                                    second_longitude -
                                        expected_reflected,
                                    360.0));
                            if (first >= second ||
                                !near(
                                    contact
                                        .reflected_longitude_deg,
                                    expected_reflected,
                                    1e-9) ||
                                !near(contact.orb_deg,
                                      expected_orb, 1e-9) ||
                                contact.orb_deg >
                                    contacts->allowed_orb_deg +
                                        1e-12) {
                                std::puts(
                                    "western antiscion contact "
                                    "mismatch");
                                ++failures;
                            }
                        }
                    }
                    const auto declinations =
                        qizheng::western::declination_positions(
                            *natal);
                    if (!declinations) {
                        std::fprintf(
                            stderr,
                            "western declination positions: %s\n",
                            declinations.error().c_str());
                        ++failures;
                    } else {
                        for (std::size_t index = 0;
                             index <
                             qizheng::western::kChartPointCount;
                             ++index) {
                            const auto& row =
                                declinations->positions[index];
                            const double longitude =
                                normalize_degrees(
                                    point_longitude(index));
                            const double latitude =
                                index < kPointBodies.size()
                                    ? natal->bodies[index]
                                          .ecliptic
                                          .latitude_deg
                                    : 0.0;
                            const auto expected =
                                qizheng::western::
                                    declination_deg(
                                        longitude, latitude,
                                        natal->orientation
                                            .true_obliquity_deg);
                            if (!expected ||
                                row.point !=
                                    static_cast<
                                        qizheng::western::
                                            ChartPoint>(index) ||
                                !near(row.longitude_deg,
                                      longitude, 1e-9) ||
                                !near(row.latitude_deg,
                                      latitude, 1e-9) ||
                                !near(row.declination_deg,
                                      *expected, 1e-9)) {
                                std::fprintf(
                                    stderr,
                                    "western declination "
                                    "position %zu mismatch\n",
                                    index);
                                ++failures;
                            }
                        }
                    }
                    const auto declination_aspects =
                        qizheng::western::
                            declination_aspects(*natal);
                    if (!declination_aspects) {
                        std::fprintf(
                            stderr,
                            "western declination aspects: %s\n",
                            declination_aspects.error().c_str());
                        ++failures;
                    } else {
                        if (!near(
                                declination_aspects
                                    ->allowed_orb_deg,
                                1.2, 0.0)) {
                            std::puts(
                                "western declination aspect "
                                "default orb mismatch");
                            ++failures;
                        }
                        for (const auto& aspect :
                             declination_aspects->aspects) {
                            const std::size_t first =
                                static_cast<std::size_t>(
                                    aspect.first);
                            const std::size_t second =
                                static_cast<std::size_t>(
                                    aspect.second);
                            const bool same_hemisphere =
                                aspect.first_declination_deg *
                                    aspect
                                        .second_declination_deg >=
                                0.0;
                            const bool expected_parallel =
                                same_hemisphere;
                            const double expected_orb =
                                same_hemisphere
                                    ? std::abs(
                                          aspect
                                                  .first_declination_deg -
                                              aspect
                                                  .second_declination_deg)
                                    : std::abs(
                                          aspect
                                                  .first_declination_deg +
                                              aspect
                                                  .second_declination_deg);
                            if (first >= second ||
                                (aspect.kind ==
                                 qizheng::western::
                                     DeclinationAspectKind::
                                         Parallel) !=
                                    expected_parallel ||
                                !near(aspect.orb_deg,
                                      expected_orb, 1e-9) ||
                                aspect.orb_deg >
                                    declination_aspects
                                            ->allowed_orb_deg +
                                        1e-12) {
                                std::puts(
                                    "western declination "
                                    "aspect mismatch");
                                ++failures;
                            }
                        }
                    }
                }
                {
                    constexpr std::array<qizheng::Body, 10>
                        kPointBodies = {
                            qizheng::Body::Sun,
                            qizheng::Body::Moon,
                            qizheng::Body::Mercury,
                            qizheng::Body::Venus,
                            qizheng::Body::Mars,
                            qizheng::Body::Jupiter,
                            qizheng::Body::Saturn,
                            qizheng::Body::Uranus,
                            qizheng::Body::Neptune,
                            qizheng::Body::Pluto,
                        };
                    const auto point_longitude =
                        [&](std::size_t index) -> double {
                        if (index < kPointBodies.size()) {
                            return natal->bodies[index]
                                .ecliptic.longitude_deg;
                        }
                        return index == 10
                                   ? natal->angles
                                         .ascendant_deg
                                   : natal->angles
                                         .midheaven_deg;
                    };
                    const auto exact_angle =
                        [](qizheng::western::AspectKind
                               kind) -> double {
                        using qizheng::western::AspectKind;
                        switch (kind) {
                            case AspectKind::Conjunction:
                                return 0.0;
                            case AspectKind::Sextile:
                                return 60.0;
                            case AspectKind::Square:
                                return 90.0;
                            case AspectKind::Trine:
                                return 120.0;
                            case AspectKind::Opposition:
                                return 180.0;
                            default:
                                return -1.0;
                        }
                    };
                    const auto known_midpoints =
                        qizheng::western::chart_midpoints(
                            *natal);
                    const auto aspects =
                        qizheng::western::midpoint_aspects(
                            *natal);
                    if (!aspects) {
                        std::fprintf(
                            stderr,
                            "western midpoint aspects: %s\n",
                            aspects.error().c_str());
                        ++failures;
                    } else {
                        if (!near(
                                aspects->allowed_orb_deg,
                                1.5, 0.0)) {
                            std::puts(
                                "western midpoint aspect "
                                "default orb mismatch");
                            ++failures;
                        }
                        if (!known_midpoints) {
                            std::fprintf(
                                stderr,
                                "western midpoint aspects "
                                "midpoint table: %s\n",
                                known_midpoints.error().c_str());
                            ++failures;
                        } else {
                            bool first_row = true;
                            std::size_t previous_first = 0;
                            std::size_t previous_second = 0;
                            std::size_t previous_trigger = 0;
                            for (const auto& aspect :
                                 aspects->aspects) {
                                const std::size_t first =
                                    static_cast<std::size_t>(
                                        aspect.first);
                                const std::size_t second =
                                    static_cast<std::size_t>(
                                        aspect.second);
                                const std::size_t trigger =
                                    static_cast<std::size_t>(
                                        aspect.trigger);
                                const qizheng::western::
                                    MidpointPosition* midpoint =
                                        nullptr;
                                for (const auto& row :
                                     known_midpoints
                                         ->positions) {
                                    if (row.first ==
                                            aspect.first &&
                                        row.second ==
                                            aspect.second) {
                                        midpoint = &row;
                                        break;
                                    }
                                }
                                const double exact =
                                    exact_angle(
                                        aspect.kind);
                                const double separation =
                                    std::abs(std::remainder(
                                        normalize_degrees(
                                            point_longitude(
                                                trigger)) -
                                            (midpoint
                                                 ? midpoint
                                                       ->direct_longitude_deg
                                                 : 0.0),
                                        360.0));
                                if (first >= second ||
                                    trigger == first ||
                                    trigger == second ||
                                    midpoint == nullptr ||
                                    exact < 0.0 ||
                                    !near(
                                        aspect
                                            .midpoint_longitude_deg,
                                        midpoint
                                            ->direct_longitude_deg,
                                        1e-9) ||
                                    !near(
                                        aspect.separation_deg,
                                        separation, 1e-9) ||
                                    !near(
                                        aspect.exact_angle_deg,
                                        exact, 1e-9) ||
                                    !near(
                                        aspect.orb_deg,
                                        std::abs(
                                            separation -
                                            exact),
                                        1e-9) ||
                                    aspect.orb_deg >
                                        aspects
                                                ->allowed_orb_deg +
                                            1e-12) {
                                    std::puts(
                                        "western midpoint "
                                        "aspect mismatch");
                                    ++failures;
                                }
                                if (!first_row &&
                                    (first <
                                         previous_first ||
                                     (first ==
                                          previous_first &&
                                      (second <
                                           previous_second ||
                                       (second ==
                                            previous_second &&
                                        trigger <=
                                            previous_trigger))))) {
                                    std::puts(
                                        "western midpoint "
                                        "aspect order mismatch");
                                    ++failures;
                                }
                                first_row = false;
                                previous_first = first;
                                previous_second = second;
                                previous_trigger = trigger;
                            }
                        }
                    }
                    qizheng::western::MidpointAspectOptions
                        opposite_options;
                    opposite_options.include_opposite = true;
                    const auto opposite_aspects =
                        qizheng::western::midpoint_aspects(
                            *natal, opposite_options);
                    if (!opposite_aspects) {
                        std::fprintf(
                            stderr,
                            "western midpoint opposite aspects: %s\n",
                            opposite_aspects.error().c_str());
                        ++failures;
                    } else {
                        const auto opposite_kind =
                            [](qizheng::western::AspectKind
                                   kind)
                            -> qizheng::western::AspectKind {
                            using qizheng::western::AspectKind;
                            switch (kind) {
                                case AspectKind::Conjunction:
                                    return AspectKind::Opposition;
                                case AspectKind::Sextile:
                                    return AspectKind::Trine;
                                case AspectKind::Square:
                                    return AspectKind::Square;
                                case AspectKind::Trine:
                                    return AspectKind::Sextile;
                                case AspectKind::Opposition:
                                    return AspectKind::Conjunction;
                                default:
                                    return kind;
                            }
                        };
                        bool valid =
                            opposite_aspects
                                ->include_opposite &&
                            near(
                                opposite_aspects
                                    ->allowed_orb_deg,
                                1.5, 0.0) &&
                            aspects &&
                            opposite_aspects
                                    ->aspects.size() ==
                                2 * aspects->aspects.size();
                        if (valid) {
                            for (std::size_t index = 0;
                                 index <
                                 aspects->aspects.size();
                                 ++index) {
                                const auto& expected =
                                    aspects->aspects[index];
                                const auto& direct =
                                    opposite_aspects
                                        ->aspects[2 * index];
                                const auto& opposite =
                                    opposite_aspects
                                        ->aspects[2 * index + 1];
                                if (direct.pole !=
                                        qizheng::western::
                                            MidpointPole::Direct ||
                                    direct.first !=
                                        expected.first ||
                                    direct.second !=
                                        expected.second ||
                                    direct.trigger !=
                                        expected.trigger ||
                                    direct.kind !=
                                        expected.kind ||
                                    !near(
                                        direct
                                            .midpoint_longitude_deg,
                                        expected
                                            .midpoint_longitude_deg,
                                        1e-9) ||
                                    !near(
                                        direct.exact_angle_deg,
                                        expected
                                            .exact_angle_deg,
                                        1e-9) ||
                                    !near(
                                        direct.separation_deg,
                                        expected.separation_deg,
                                        1e-9) ||
                                    !near(direct.orb_deg,
                                          expected.orb_deg,
                                          1e-9) ||
                                    opposite.pole !=
                                        qizheng::western::
                                            MidpointPole::Opposite ||
                                    opposite.first !=
                                        direct.first ||
                                    opposite.second !=
                                        direct.second ||
                                    opposite.trigger !=
                                        direct.trigger ||
                                    opposite.kind !=
                                        opposite_kind(
                                            direct.kind) ||
                                    !near(
                                        opposite
                                            .midpoint_longitude_deg,
                                        normalize_degrees(
                                            direct
                                                    .midpoint_longitude_deg +
                                                180.0),
                                        1e-9) ||
                                    !near(
                                        opposite.exact_angle_deg,
                                        exact_angle(
                                            opposite
                                                .kind),
                                        1e-9) ||
                                    !near(
                                        opposite.separation_deg,
                                        180.0 -
                                            direct
                                                .separation_deg,
                                        1e-9) ||
                                    !near(opposite.orb_deg,
                                          direct.orb_deg,
                                          1e-9) ||
                                    opposite.orb_deg >
                                        opposite_aspects
                                                ->allowed_orb_deg +
                                            1e-12) {
                                    valid = false;
                                    break;
                                }
                            }
                        }
                        if (!valid) {
                            std::puts(
                                "western midpoint opposite "
                                "mismatch");
                            ++failures;
                        }
                    }
                    const auto dial =
                        qizheng::western::dial90(*natal);
                    if (!dial) {
                        std::fprintf(
                            stderr, "western dial 90: %s\n",
                            dial.error().c_str());
                        ++failures;
                    } else {
                        bool dial_ok =
                            near(dial->allowed_orb_deg,
                                 1.0, 0.0) &&
                            dial->points.size() ==
                                qizheng::western::
                                    kChartPointCount;
                        for (std::size_t index = 0;
                             index <
                             qizheng::western::
                                 kChartPointCount;
                             ++index) {
                            const double longitude =
                                point_longitude(index);
                            double expected_dial = std::fmod(
                                normalize_degrees(longitude),
                                90.0);
                            if (expected_dial < 0.0) {
                                expected_dial += 90.0;
                            }
                            if (expected_dial >=
                                90.0 - 1e-9) {
                                expected_dial = 0.0;
                            }
                            if (dial->points[index].point !=
                                    static_cast<
                                        qizheng::western::
                                            ChartPoint>(
                                        index) ||
                                !near(
                                    dial->points[index]
                                        .longitude_deg,
                                    normalize_degrees(
                                        longitude),
                                    1e-9) ||
                                !near(
                                    dial->points[index]
                                        .dial_position_deg,
                                    expected_dial,
                                    1e-9)) {
                                dial_ok = false;
                            }
                        }
                        for (const auto& contact :
                             dial->contacts) {
                            const double first =
                                point_longitude(
                                    static_cast<std::size_t>(
                                        contact.first));
                            const double second =
                                point_longitude(
                                    static_cast<std::size_t>(
                                        contact.second));
                            const double separation =
                                std::abs(std::remainder(
                                    normalize_degrees(first) -
                                        normalize_degrees(second),
                                    360.0));
                            if (contact.first >=
                                    contact.second ||
                                contact.orb_deg >
                                    dial->allowed_orb_deg +
                                        1e-12 ||
                                !near(contact.separation_deg,
                                      separation, 1e-9) ||
                                !near(
                                    contact.orb_deg,
                                    std::abs(
                                        separation -
                                        contact
                                            .exact_angle_deg),
                                    1e-9)) {
                                dial_ok = false;
                            }
                        }
                        for (std::size_t focus = 0;
                             focus <
                             dial->midpoint_tree.size();
                             ++focus) {
                            const auto& entry =
                                dial->midpoint_tree[focus];
                            if (entry.focus !=
                                static_cast<
                                    qizheng::western::
                                        ChartPoint>(
                                    focus)) {
                                dial_ok = false;
                            }
                            for (const auto& picture :
                                 entry.pictures) {
                                if (picture.focus !=
                                        entry.focus ||
                                    picture.focus ==
                                        picture.first ||
                                    picture.focus ==
                                        picture.second ||
                                    picture.first >=
                                        picture.second ||
                                    picture.orb_deg >
                                        dial->allowed_orb_deg +
                                            1e-12) {
                                    dial_ok = false;
                                }
                            }
                        }
                        if (!dial_ok) {
                            std::puts(
                                "western dial 90 mismatch");
                            ++failures;
                        }
                    }
                    const auto check_folded_dial =
                        [&](qizheng::western::MidpointDialKind
                                kind,
                            double modulus,
                            const char* label) {
                            const auto result =
                                qizheng::western::
                                    midpoint_dial(
                                        *natal, kind);
                            if (!result) {
                                std::fprintf(
                                    stderr,
                                    "western midpoint dial %s: %s\n",
                                    label,
                                    result.error().c_str());
                                ++failures;
                                return;
                            }
                            bool valid =
                                result->dial == kind &&
                                near(result->modulus_deg,
                                     modulus, 0.0) &&
                                near(result->allowed_orb_deg,
                                     1.0, 0.0) &&
                                result->points.size() ==
                                    qizheng::western::
                                        kChartPointCount;
                            for (std::size_t index = 0;
                                 valid &&
                                 index <
                                     result->points.size();
                                 ++index) {
                                const double longitude =
                                    point_longitude(index);
                                double expected = std::fmod(
                                    normalize_degrees(
                                        longitude),
                                    modulus);
                                if (expected < 0.0) {
                                    expected += modulus;
                                }
                                if (expected >=
                                    modulus - 1e-9) {
                                    expected = 0.0;
                                }
                                if (result->points[index]
                                        .point !=
                                        static_cast<
                                            qizheng::western::
                                                ChartPoint>(
                                            index) ||
                                    !near(
                                        result->points[index]
                                            .longitude_deg,
                                        normalize_degrees(
                                            longitude),
                                        1e-9) ||
                                    !near(
                                        result->points[index]
                                            .dial_position_deg,
                                        expected, 1e-9)) {
                                    valid = false;
                                }
                            }
                            for (const auto& contact :
                                 result->contacts) {
                                const double first =
                                    point_longitude(
                                        static_cast<
                                            std::size_t>(
                                            contact.first));
                                const double second =
                                    point_longitude(
                                        static_cast<
                                            std::size_t>(
                                            contact.second));
                                const double separation =
                                    std::abs(std::remainder(
                                        normalize_degrees(
                                            first) -
                                            normalize_degrees(
                                                second),
                                        360.0));
                                if (contact.first >=
                                        contact.second ||
                                    contact.orb_deg >
                                        result
                                                ->allowed_orb_deg +
                                            1e-12 ||
                                    !near(
                                        contact.separation_deg,
                                        separation, 1e-9) ||
                                    !near(
                                        contact.orb_deg,
                                        std::abs(
                                            separation -
                                            contact
                                                .exact_angle_deg),
                                        1e-9) ||
                                    !near(
                                        std::abs(
                                            std::remainder(
                                                contact
                                                    .exact_angle_deg,
                                                modulus)),
                                        0.0, 1e-9)) {
                                    valid = false;
                                }
                            }
                            for (const auto& entry :
                                 result->midpoint_tree) {
                                for (const auto& picture :
                                     entry.pictures) {
                                    if (picture.focus !=
                                            entry.focus ||
                                        picture.focus ==
                                            picture.first ||
                                        picture.focus ==
                                            picture.second ||
                                        picture.first >=
                                            picture.second ||
                                        picture.orb_deg >
                                            result
                                                    ->allowed_orb_deg +
                                                1e-12 ||
                                        !near(
                                            std::abs(
                                                std::remainder(
                                                    picture
                                                        .exact_angle_deg,
                                                    modulus)),
                                            0.0,
                                            1e-9)) {
                                        valid = false;
                                    }
                                }
                            }
                            if (!valid) {
                                std::fprintf(
                                    stderr,
                                    "western midpoint dial %s mismatch\n",
                                    label);
                                ++failures;
                            }
                        };
                    check_folded_dial(
                        qizheng::western::
                            MidpointDialKind::FortyFive,
                        45.0, "45");
                    check_folded_dial(
                        qizheng::western::
                            MidpointDialKind::
                                TwentyTwoPointFive,
                        22.5, "22.5");
                }
                const double transit_jd = kJd + 30.0;
                const auto transit =
                    qizheng::western::build_transit_chart(
                        *ephemeris, *natal, transit_jd);
                if (!transit) {
                    std::fprintf(stderr, "western transit: %s\n",
                                 transit.error().c_str());
                    ++failures;
                } else {
                    constexpr std::array<std::uint8_t,
                                         qizheng::western::kBodyCount>
                        kTransitHouses = {1, 1, 1, 1, 1,
                                          8, 3, 6, 4, 2};
                    if (!near(transit->jd_tdb, transit_jd, 0.0) ||
                        transit->aspects.size() != 40 ||
                        transit->bodies[5].retrograde != true ||
                        !near(transit->bodies[5]
                                  .longitude_speed_deg_per_day,
                              -0.114823041651, 1e-6)) {
                        std::puts("western transit summary mismatch");
                        ++failures;
                    }
                    for (std::size_t index = 0;
                         index < qizheng::western::kBodyCount;
                         ++index) {
                        const auto& row = transit->bodies[index];
                        const auto direct =
                            ephemeris->apparent_geocentric_ecliptic(
                                row.body, transit_jd);
                        if (row.body !=
                                qizheng::western::kBodyOrder[index] ||
                            !direct ||
                            !near(row.ecliptic.longitude_deg,
                                  direct->longitude_deg, 1e-9) ||
                            !std::isfinite(
                                row.longitude_speed_deg_per_day) ||
                            row.retrograde !=
                                (row.longitude_speed_deg_per_day < 0.0) ||
                            row.natal_house != kTransitHouses[index]) {
                            std::fprintf(
                                stderr,
                                "western transit body %zu mismatch\n",
                                index);
                            ++failures;
                        }
                    }
                    const auto aspect = std::find_if(
                        transit->aspects.begin(),
                        transit->aspects.end(),
                        [](const qizheng::western::TransitAspect&
                               value) {
                            return value.transit_body ==
                                       qizheng::Body::Sun &&
                                   value.natal_body ==
                                       qizheng::Body::Neptune;
                        });
                    if (aspect == transit->aspects.end() ||
                        aspect->kind !=
                            qizheng::western::AspectKind::Square ||
                        !near(aspect->exact_angle_deg, 90.0, 1e-9) ||
                        !near(aspect->separation_deg,
                              90.119102179, 1e-6) ||
                        !near(aspect->orb_deg, 0.119102179, 1e-6)) {
                        std::puts("western transit Sun-Neptune aspect mismatch");
                        ++failures;
                    }
                }
                {
                    const auto events =
                        qizheng::western::find_transit_aspects(
                            *ephemeris, *natal, qizheng::Body::Sun, kJd,
                            kJd + 30.0);
                    if (!events || events->empty()) {
                        std::puts("western transit range search failed");
                        ++failures;
                    } else {
                        double previous_jd = -INFINITY;
                        for (const auto& event : *events) {
                            const auto natal_body = std::find_if(
                                natal->bodies.begin(),
                                natal->bodies.end(),
                                [&](const qizheng::western::BodyPosition&
                                        position) {
                                    return position.body ==
                                           event.natal_body;
                                });
                            const auto position =
                                ephemeris->apparent_geocentric_ecliptic(
                                    qizheng::Body::Sun, event.jd_tdb);
                            if (natal_body == natal->bodies.end() ||
                                !position ||
                                event.transit_body != qizheng::Body::Sun ||
                                event.jd_tdb < kJd - 1e-6 ||
                                event.jd_tdb > kJd + 30.0 + 1e-6 ||
                                event.jd_tdb < previous_jd - 1e-9 ||
                                !near(event.transit_longitude_deg,
                                      normalize_degrees(
                                          position->longitude_deg),
                                      1e-6) ||
                                !near(event.separation_deg,
                                      std::abs(std::remainder(
                                          event.transit_longitude_deg -
                                              natal_body->ecliptic
                                                  .longitude_deg,
                                          360.0)),
                                      1e-6) ||
                                !near(event.orb_deg,
                                      std::abs(event.separation_deg -
                                               event.exact_angle_deg),
                                      1e-6) ||
                                event.orb_deg > 1e-4) {
                                std::puts(
                                    "western transit range search event mismatch");
                                ++failures;
                                break;
                            }
                            previous_jd = event.jd_tdb;
                        }
                    }
                }
                {
                    constexpr double kMonth = 29.530588;
                    constexpr double kYear = 365.2422;
                    const auto check_ii_events =
                        [&](const char* label,
                            const auto& events,
                            double range_start,
                            double range_end,
                            double month_days,
                            double year_days) {
                            if (!events || events->empty()) {
                                std::fprintf(
                                    stderr, "%s: no events\n",
                                    label);
                                return false;
                            }
                            double previous_jd = -INFINITY;
                            for (const auto& event : *events) {
                                const auto natal_body =
                                    std::find_if(
                                        natal->bodies.begin(),
                                        natal->bodies.end(),
                                        [&](const qizheng::western::
                                                BodyPosition&
                                                position) {
                                            return position.body ==
                                                   event.natal_body;
                                        });
                                const auto position =
                                    ephemeris->
                                        apparent_geocentric_ecliptic(
                                            event.progressed_body,
                                            event.progressed_jd_tdb);
                                if (natal_body ==
                                        natal->bodies.end() ||
                                    !position ||
                                    event.progressed_body !=
                                        qizheng::Body::Sun ||
                                    event.jd_tdb <
                                        range_start - 1e-6 ||
                                    event.jd_tdb >
                                        range_end + 1e-6 ||
                                    event.jd_tdb <
                                        previous_jd - 1e-9 ||
                                    !near(event.age_years,
                                          (event.jd_tdb - kJd) /
                                              year_days,
                                          1e-9) ||
                                    !near(event.progressed_jd_tdb,
                                          kJd +
                                              event.age_years *
                                                  month_days,
                                          1e-6) ||
                                    !near(
                                        event.progressed_longitude_deg,
                                        normalize_degrees(
                                            position->longitude_deg),
                                        1e-6) ||
                                    !near(
                                        event.separation_deg,
                                        std::abs(std::remainder(
                                            event
                                                    .progressed_longitude_deg -
                                                natal_body->ecliptic
                                                    .longitude_deg,
                                            360.0)),
                                        1e-6) ||
                                    !near(
                                        event.orb_deg,
                                        std::abs(
                                            event.separation_deg -
                                            event.exact_angle_deg),
                                        1e-6) ||
                                    event.orb_deg > 1e-4) {
                                    std::fprintf(
                                        stderr,
                                        "%s: event mismatch\n",
                                        label);
                                    return false;
                                }
                                previous_jd = event.jd_tdb;
                            }
                            return true;
                        };

                    const double search_start = kJd + kYear;
                    const double search_end =
                        kJd + 3.0 * kYear;
                    const auto default_events =
                        qizheng::western::
                            find_tertiary_ii_progression_aspects(
                                *ephemeris, *natal,
                                qizheng::Body::Sun,
                                search_start, search_end);
                    if (!check_ii_events(
                            "T II progression search",
                            default_events, search_start,
                            search_end, kMonth, kYear)) {
                        ++failures;
                    }

                    qizheng::western::
                        TertiaryIIProgressionSearchOptions
                            custom_options;
                    custom_options.progression.month_days =
                        30.0;
                    custom_options.progression.year_days =
                        360.0;
                    const double custom_start =
                        kJd + 360.0;
                    const double custom_end =
                        kJd + 3.0 * 360.0;
                    const auto custom_events =
                        qizheng::western::
                            find_tertiary_ii_progression_aspects(
                                *ephemeris, *natal,
                                qizheng::Body::Sun,
                                custom_start, custom_end,
                                custom_options);
                    if (!check_ii_events(
                            "T II progression custom search",
                            custom_events, custom_start,
                            custom_end, 30.0, 360.0)) {
                        ++failures;
                    }

                    qizheng::western::
                        TertiaryIIProgressionSearchOptions
                            converse_options;
                    converse_options.progression
                        .allow_converse = true;
                    const double converse_start =
                        kJd - 3.0 * kYear;
                    const double converse_end =
                        kJd - kYear;
                    const auto converse_events =
                        qizheng::western::
                            find_tertiary_ii_progression_aspects(
                                *ephemeris, *natal,
                                qizheng::Body::Sun,
                                converse_start, converse_end,
                                converse_options);
                    if (!check_ii_events(
                            "T II progression converse search",
                            converse_events, converse_start,
                            converse_end, kMonth, kYear)) {
                        ++failures;
                    } else {
                        for (const auto& event :
                             *converse_events) {
                            if (event.jd_tdb >= kJd ||
                                event.age_years >= 0.0) {
                                std::puts(
                                    "T II progression converse event mismatch");
                                ++failures;
                                break;
                            }
                        }
                    }

                    failures += expect_error(
                        "T II progression search reversed range",
                        qizheng::western::
                            find_tertiary_ii_progression_aspects(
                                *ephemeris, *natal,
                                qizheng::Body::Sun,
                                search_end, search_start));
                    failures += expect_error(
                        "T II progression search non-finite range",
                        qizheng::western::
                            find_tertiary_ii_progression_aspects(
                                *ephemeris, *natal,
                                qizheng::Body::Sun,
                                search_start, std::nan("")));
                    qizheng::western::
                        TertiaryIIProgressionSearchOptions
                            bad_options;
                    bad_options.sample_days = 0.0;
                    failures += expect_error(
                        "T II progression search zero sample",
                        qizheng::western::
                            find_tertiary_ii_progression_aspects(
                                *ephemeris, *natal,
                                qizheng::Body::Sun,
                                search_start, search_end,
                                bad_options));
                    bad_options = {};
                    bad_options.sample_days = 20.0;
                    failures += expect_error(
                        "T II progression search large sample",
                        qizheng::western::
                            find_tertiary_ii_progression_aspects(
                                *ephemeris, *natal,
                                qizheng::Body::Sun,
                                search_start, search_end,
                                bad_options));
                    bad_options = {};
                    bad_options.max_events = 0;
                    failures += expect_error(
                        "T II progression search zero max events",
                        qizheng::western::
                            find_tertiary_ii_progression_aspects(
                                *ephemeris, *natal,
                                qizheng::Body::Sun,
                                search_start, search_end,
                                bad_options));
                    failures += expect_error(
                        "T II progression search unsupported body",
                        qizheng::western::
                            find_tertiary_ii_progression_aspects(
                                *ephemeris, *natal,
                                qizheng::Body::Earth,
                                search_start, search_end));
                    failures += expect_error(
                        "T II progression search converse default",
                        qizheng::western::
                            find_tertiary_ii_progression_aspects(
                                *ephemeris, *natal,
                                qizheng::Body::Sun,
                                converse_start,
                                converse_end));
                    bad_options = {};
                    bad_options.progression.month_days =
                        0.0;
                    failures += expect_error(
                        "T II progression search zero month",
                        qizheng::western::
                            find_tertiary_ii_progression_aspects(
                                *ephemeris, *natal,
                                qizheng::Body::Sun,
                                search_start, search_end,
                                bad_options));
                    bad_options = {};
                    bad_options.progression.year_days = 0.0;
                    failures += expect_error(
                        "T II progression search zero year",
                        qizheng::western::
                            find_tertiary_ii_progression_aspects(
                                *ephemeris, *natal,
                                qizheng::Body::Sun,
                                search_start, search_end,
                                bad_options));
                    LinearSunProvider
                        failing_ii_search;
                    failing_ii_search.fail_sun = true;
                    failures += expect_error(
                        "T II progression search provider failure",
                        qizheng::western::
                            find_tertiary_ii_progression_aspects(
                                failing_ii_search, *natal,
                                qizheng::Body::Sun,
                                search_start, search_end));
                }
                {
                    const double search_start = kJd + 365.2422;
                    const double search_end = kJd + 30.0 * 365.2422;
                    const auto events =
                        qizheng::western::
                            find_tertiary_progression_aspects(
                                *ephemeris, *natal,
                                qizheng::Body::Sun,
                                search_start, search_end);
                    if (!events || events->empty()) {
                        std::puts(
                            "western tertiary progression range search failed");
                        ++failures;
                    } else {
                        double previous_jd = -INFINITY;
                        for (const auto& event : *events) {
                            const auto natal_body = std::find_if(
                                natal->bodies.begin(),
                                natal->bodies.end(),
                                [&](const qizheng::western::BodyPosition&
                                        position) {
                                    return position.body ==
                                           event.natal_body;
                                });
                            const auto position =
                                ephemeris->apparent_geocentric_ecliptic(
                                    qizheng::Body::Sun,
                                    event.progressed_jd_tdb);
                            if (natal_body == natal->bodies.end() ||
                                !position ||
                                event.progressed_body !=
                                    qizheng::Body::Sun ||
                                event.jd_tdb < search_start - 1e-6 ||
                                event.jd_tdb > search_end + 1e-6 ||
                                event.jd_tdb < previous_jd - 1e-9 ||
                                !near(event.age_months,
                                      (event.jd_tdb - kJd) / 27.321582,
                                      1e-9) ||
                                !near(event.progressed_jd_tdb,
                                      kJd + event.age_months,
                                      1e-6) ||
                                !near(event.progressed_longitude_deg,
                                      normalize_degrees(
                                          position->longitude_deg),
                                      1e-6) ||
                                !near(event.separation_deg,
                                      std::abs(std::remainder(
                                          event.progressed_longitude_deg -
                                              natal_body->ecliptic
                                                  .longitude_deg,
                                          360.0)),
                                      1e-6) ||
                                !near(event.orb_deg,
                                      std::abs(event.separation_deg -
                                               event.exact_angle_deg),
                                      1e-6) ||
                                event.orb_deg > 1e-4) {
                                std::puts(
                                    "western tertiary progression range search event mismatch");
                                ++failures;
                                break;
                            }
                            previous_jd = event.jd_tdb;
                        }
                    }
                    failures += expect_error(
                        "tertiary progression search reversed range",
                        qizheng::western::
                            find_tertiary_progression_aspects(
                                *ephemeris, *natal,
                                qizheng::Body::Sun,
                                search_end, search_start));
                    qizheng::western::
                        TertiaryProgressionSearchOptions
                            bad_options;
                    bad_options.sample_days = 0.0;
                    failures += expect_error(
                        "tertiary progression search zero sample",
                        qizheng::western::
                            find_tertiary_progression_aspects(
                                *ephemeris, *natal,
                                qizheng::Body::Sun,
                                search_start, search_end,
                                bad_options));
                    bad_options =
                        qizheng::western::
                            TertiaryProgressionSearchOptions{};
                    bad_options.sample_days = 30.0;
                    failures += expect_error(
                        "tertiary progression search step too large",
                        qizheng::western::
                            find_tertiary_progression_aspects(
                                *ephemeris, *natal,
                                qizheng::Body::Sun,
                                search_start, search_end,
                                bad_options));
                    bad_options =
                        qizheng::western::
                            TertiaryProgressionSearchOptions{};
                    bad_options.max_events = 0;
                    failures += expect_error(
                        "tertiary progression search zero max_events",
                        qizheng::western::
                            find_tertiary_progression_aspects(
                                *ephemeris, *natal,
                                qizheng::Body::Sun,
                                search_start, search_end,
                                bad_options));
                    failures += expect_error(
                        "tertiary progression search invalid body",
                        qizheng::western::
                            find_tertiary_progression_aspects(
                                *ephemeris, *natal,
                                qizheng::Body::Earth,
                                search_start, search_end));
                    failures += expect_error(
                        "tertiary progression search converse rejected",
                        qizheng::western::
                            find_tertiary_progression_aspects(
                                *ephemeris, *natal,
                                qizheng::Body::Sun,
                                kJd - 30.0 * 365.2422,
                                kJd - 365.2422));
                    qizheng::western::
                        TertiaryProgressionSearchOptions
                            custom_options;
                    custom_options.progression
                        .days_per_month = 0.5;
                    const auto custom_events =
                        qizheng::western::
                            find_tertiary_progression_aspects(
                                *ephemeris, *natal,
                                qizheng::Body::Sun,
                                search_start, search_end,
                                custom_options);
                    if (!custom_events ||
                        custom_events->empty()) {
                        std::puts(
                            "western tertiary progression custom search failed");
                        ++failures;
                    } else {
                        const auto& event =
                            custom_events->front();
                        if (!near(
                                event.age_months,
                                (event.jd_tdb - kJd) /
                                    27.321582,
                                1e-9) ||
                            !near(
                                event.progressed_jd_tdb,
                                kJd + event.age_months *
                                          0.5,
                                1e-6)) {
                            std::puts(
                                "western tertiary progression custom option mismatch");
                            ++failures;
                        }
                    }
                    qizheng::western::
                        TertiaryProgressionSearchOptions
                            converse_options;
                    converse_options.progression
                        .allow_converse = true;
                    const auto converse_events =
                        qizheng::western::
                            find_tertiary_progression_aspects(
                                *ephemeris, *natal,
                                qizheng::Body::Sun,
                                kJd - 30.0 * 365.2422,
                                kJd - 365.2422,
                                converse_options);
                    if (!converse_events) {
                        std::puts(
                            "western tertiary progression converse search failed");
                        ++failures;
                    } else {
                        for (const auto& event :
                             *converse_events) {
                            if (event.jd_tdb >= kJd ||
                                event.age_months >= 0.0 ||
                                !near(event.age_months,
                                      (event.jd_tdb - kJd) /
                                          27.321582,
                                      1e-9)) {
                                std::puts(
                                    "western tertiary progression converse event mismatch");
                                ++failures;
                                break;
                            }
                        }
                    }
                }
                {
                    const double search_start = kJd + 365.2422;
                    const double search_end = kJd + 30.0 * 365.2422;
                    const auto events =
                        qizheng::western::find_progression_aspects(
                            *ephemeris, *natal, qizheng::Body::Sun,
                            search_start, search_end);
                    if (!events || events->empty()) {
                        std::puts(
                            "western progression range search failed");
                        ++failures;
                    } else {
                        double previous_jd = -INFINITY;
                        for (const auto& event : *events) {
                            const auto natal_body = std::find_if(
                                natal->bodies.begin(),
                                natal->bodies.end(),
                                [&](const qizheng::western::BodyPosition&
                                        position) {
                                    return position.body ==
                                           event.natal_body;
                                });
                            const auto position =
                                ephemeris->apparent_geocentric_ecliptic(
                                    qizheng::Body::Sun,
                                    event.progressed_jd_tdb);
                            if (natal_body == natal->bodies.end() ||
                                !position ||
                                event.progressed_body !=
                                    qizheng::Body::Sun ||
                                event.jd_tdb < search_start - 1e-6 ||
                                event.jd_tdb > search_end + 1e-6 ||
                                event.jd_tdb < previous_jd - 1e-9 ||
                                !near(event.age_years,
                                      (event.jd_tdb - kJd) / 365.2422,
                                      1e-9) ||
                                !near(event.progressed_jd_tdb,
                                      kJd + event.age_years, 1e-6) ||
                                !near(event.progressed_longitude_deg,
                                      normalize_degrees(
                                          position->longitude_deg),
                                      1e-6) ||
                                !near(event.separation_deg,
                                      std::abs(std::remainder(
                                          event.progressed_longitude_deg -
                                              natal_body->ecliptic
                                                  .longitude_deg,
                                          360.0)),
                                      1e-6) ||
                                !near(event.orb_deg,
                                      std::abs(event.separation_deg -
                                               event.exact_angle_deg),
                                      1e-6) ||
                                event.orb_deg > 1e-4) {
                                std::puts(
                                    "western progression range search event mismatch");
                                ++failures;
                                break;
                            }
                            previous_jd = event.jd_tdb;
                        }
                    }
                }
                {
                    const double search_start = kJd + 365.2422;
                    const double search_end = kJd + 30.0 * 365.2422;
                    const auto events =
                        qizheng::western::find_solar_arc_aspects(
                            *ephemeris, *natal, qizheng::Body::Sun,
                            search_start, search_end);
                    if (!events || events->empty()) {
                        std::puts(
                            "western solar arc range search failed");
                        ++failures;
                    } else {
                        double previous_jd = -INFINITY;
                        for (const auto& event : *events) {
                            const auto natal_body = std::find_if(
                                natal->bodies.begin(),
                                natal->bodies.end(),
                                [&](const qizheng::western::BodyPosition&
                                        position) {
                                    return position.body ==
                                           event.natal_body;
                                });
                            const auto position =
                                ephemeris->apparent_geocentric_ecliptic(
                                    qizheng::Body::Sun,
                                    event.progressed_jd_tdb);
                            if (natal_body == natal->bodies.end() ||
                                !position ||
                                event.directed_body !=
                                    qizheng::Body::Sun ||
                                event.jd_tdb < search_start - 1e-6 ||
                                event.jd_tdb > search_end + 1e-6 ||
                                event.jd_tdb < previous_jd - 1e-9 ||
                                !near(event.age_years,
                                      (event.jd_tdb - kJd) / 365.2422,
                                      1e-9) ||
                                !near(event.progressed_jd_tdb,
                                      kJd + event.age_years, 1e-6) ||
                                !near(event.arc_deg,
                                      normalize_degrees(
                                          position->longitude_deg -
                                              natal->bodies[0]
                                                  .ecliptic.longitude_deg),
                                      1e-6) ||
                                !near(event.directed_longitude_deg,
                                      normalize_degrees(
                                          position->longitude_deg),
                                      1e-6) ||
                                !near(event.separation_deg,
                                      std::abs(std::remainder(
                                          event.directed_longitude_deg -
                                              natal_body->ecliptic
                                                  .longitude_deg,
                                          360.0)),
                                      1e-6) ||
                                !near(event.orb_deg,
                                      std::abs(event.separation_deg -
                                               event.exact_angle_deg),
                                      1e-6) ||
                                event.orb_deg > 1e-4) {
                                std::puts(
                                    "western solar arc range search event mismatch");
                                ++failures;
                                break;
                            }
                            previous_jd = event.jd_tdb;
                        }
                    }
                }
                const double progression_target =
                    kJd + 30.0 * 365.2422;
                const auto progression =
                    qizheng::western::secondary_progression_moment(
                        kJd, progression_target);
                if (!progression ||
                    !near(progression->age_years, 30.0, 1e-9) ||
                    !near(progression->progressed_jd_tdb,
                          kJd + 30.0, 1e-9)) {
                    std::puts(
                        "western secondary progression mapping mismatch");
                    ++failures;
                } else {
                    const auto progressed_tt = qizheng::tt_jd_from_tdb(
                        progression->progressed_jd_tdb);
                    const auto progressed_ut1 = qizheng::ut1_jd_from_tdb(
                        progression->progressed_jd_tdb);
                    if (!progressed_tt || !progressed_ut1) {
                        std::puts(
                            "western progression time conversion failed");
                        ++failures;
                    } else {
                        const auto progressed =
                            qizheng::western::build_chart(
                                *ephemeris,
                                qizheng::western::ChartRequest{
                                    progression->progressed_jd_tdb,
                                    *progressed_ut1, *progressed_tt,
                                    beijing});
                        const auto progressed_sun =
                            ephemeris->apparent_geocentric_ecliptic(
                                qizheng::Body::Sun,
                                progression->progressed_jd_tdb);
                        if (!progressed ||
                            progressed->request.jd_tdb !=
                                progression->progressed_jd_tdb ||
                            !progressed_sun ||
                            !near(progressed->bodies[0]
                                      .ecliptic.longitude_deg,
                                  progressed_sun->longitude_deg, 1e-9) ||
                            !near(std::remainder(
                                      progressed_sun->longitude_deg -
                                          natal->bodies[0]
                                              .ecliptic.longitude_deg,
                                      360.0),
                                  30.0, 5.0)) {
                            std::puts(
                                "western secondary progression chart mismatch");
                            ++failures;
                        }
                    }
                }
                {
                    const double solar_arc_target =
                        kJd + 30.0 * 365.2422;
                    const auto solar_arc =
                        qizheng::western::build_solar_arc_chart(
                            *ephemeris, *natal, solar_arc_target);
                    if (!solar_arc) {
                        std::fprintf(stderr,
                                     "western solar arc: %s\n",
                                     solar_arc.error().c_str());
                        ++failures;
                    } else {
                        const double progressed_jd =
                            kJd + 30.0;
                        const auto progressed_sun =
                            ephemeris->apparent_geocentric_ecliptic(
                                qizheng::Body::Sun, progressed_jd);
                        if (!progressed_sun ||
                            !near(solar_arc->moment.age_years, 30.0,
                                  1e-9) ||
                            !near(solar_arc->moment.progressed_jd_tdb,
                                  progressed_jd, 1e-6)) {
                            std::puts(
                                "western solar arc moment mismatch");
                            ++failures;
                        } else {
                            const double expected_arc =
                                std::fmod(
                                    progressed_sun->longitude_deg -
                                        natal->bodies[0]
                                            .ecliptic.longitude_deg +
                                        720.0,
                                    360.0);
                            if (!near(solar_arc->arc_deg,
                                      expected_arc, 1e-9)) {
                                std::puts(
                                    "western solar arc degree mismatch");
                                ++failures;
                            }
                            bool bodies_ok = true;
                            for (std::size_t index = 0;
                                 index <
                                 qizheng::western::kBodyCount;
                                 ++index) {
                                const auto& row =
                                    solar_arc->bodies[index];
                                const double expected_longitude =
                                    std::fmod(
                                        natal->bodies[index]
                                                .ecliptic
                                                .longitude_deg +
                                            expected_arc +
                                            720.0,
                                        360.0);
                                const auto expected_zodiac =
                                    qizheng::western::zodiac_position(
                                        expected_longitude);
                                const auto expected_house =
                                    qizheng::western::house_of_longitude(
                                        natal->houses,
                                        expected_longitude);
                                if (!expected_zodiac ||
                                    !expected_house ||
                                    !near(row.longitude_deg,
                                          expected_longitude, 1e-9) ||
                                    row.zodiac.sign !=
                                        expected_zodiac->sign ||
                                    row.natal_house !=
                                        *expected_house) {
                                    bodies_ok = false;
                                }
                            }
                            if (!bodies_ok ||
                                solar_arc->aspects.empty()) {
                                std::puts(
                                    "western solar arc bodies mismatch");
                                ++failures;
                            }
                        }
                    }
                }
                {
                    const double partner_jd = kJd + 3652.5;
                    const auto partner_tt =
                        qizheng::tt_jd_from_tdb(partner_jd);
                    const auto partner_ut1 =
                        qizheng::ut1_jd_from_tdb(partner_jd);
                    if (!partner_tt || !partner_ut1) {
                        std::puts(
                            "western relationship time conversion failed");
                        ++failures;
                    } else {
                        const auto partner =
                            qizheng::western::build_chart(
                                *ephemeris,
                                qizheng::western::ChartRequest{
                                    partner_jd, *partner_ut1,
                                    *partner_tt, beijing});
                        if (!partner) {
                            std::fprintf(
                                stderr,
                                "western relationship partner: %s\n",
                                partner.error().c_str());
                            ++failures;
                        } else {
                            const auto relationship =
                                qizheng::western::
                                    build_relationship_chart(
                                        *natal, *partner);
                            if (!relationship) {
                                std::fprintf(
                                    stderr,
                                    "western relationship: %s\n",
                                    relationship.error().c_str());
                                ++failures;
                            } else {
                                bool bodies_ok = true;
                                for (std::size_t index = 0;
                                     index <
                                     qizheng::western::kBodyCount;
                                     ++index) {
                                    const auto base_house =
                                        qizheng::western::
                                            house_of_longitude(
                                                partner->houses,
                                                natal->bodies[index]
                                                    .ecliptic
                                                    .longitude_deg);
                                    const auto partner_house =
                                        qizheng::western::
                                            house_of_longitude(
                                                natal->houses,
                                                partner->bodies[index]
                                                    .ecliptic
                                                    .longitude_deg);
                                    if (!base_house ||
                                        !partner_house ||
                                        relationship->base_bodies
                                                [index]
                                                    .other_house !=
                                            *base_house ||
                                        relationship->partner_bodies
                                                [index]
                                                    .other_house !=
                                            *partner_house ||
                                        !near(
                                            relationship->base_bodies
                                                    [index]
                                                        .ecliptic
                                                        .longitude_deg,
                                            natal->bodies[index]
                                                .ecliptic
                                                .longitude_deg,
                                            0.0) ||
                                        !near(
                                            relationship->partner_bodies
                                                    [index]
                                                        .ecliptic
                                                        .longitude_deg,
                                            partner->bodies[index]
                                                .ecliptic
                                                .longitude_deg,
                                            0.0)) {
                                        bodies_ok = false;
                                    }
                                }
                                bool aspects_ok =
                                    !relationship->aspects.empty();
                                std::size_t previous_base = 0;
                                std::size_t previous_partner = 0;
                                bool first = true;
                                for (const auto& aspect :
                                     relationship->aspects) {
                                    const auto base_it = std::find(
                                        qizheng::western::kBodyOrder
                                            .begin(),
                                        qizheng::western::kBodyOrder
                                            .end(),
                                        aspect.base_body);
                                    const auto partner_it =
                                        std::find(
                                            qizheng::western::
                                                kBodyOrder.begin(),
                                            qizheng::western::
                                                kBodyOrder.end(),
                                            aspect.partner_body);
                                    const double limit =
                                        aspect.kind ==
                                                qizheng::western::
                                                    AspectKind::
                                                        Conjunction
                                            ? 8.0
                                            : aspect.kind ==
                                                      qizheng::
                                                          western::
                                                              AspectKind::
                                                                  Sextile
                                                  ? 6.0
                                                  : aspect.kind ==
                                                            qizheng::
                                                                western::
                                                                    AspectKind::
                                                                        Square
                                                        ? 7.0
                                                        : aspect.kind ==
                                                                  qizheng::
                                                                      western::
                                                                          AspectKind::
                                                                              Trine
                                                              ? 7.0
                                                              : 8.0;
                                    if (base_it ==
                                            qizheng::western::
                                                kBodyOrder.end() ||
                                        partner_it ==
                                            qizheng::western::
                                                kBodyOrder.end() ||
                                        aspect.orb_deg >
                                            limit + 1e-9 ||
                                        aspect.orb_deg < 0.0) {
                                        aspects_ok = false;
                                        continue;
                                    }
                                    const auto base_index =
                                        static_cast<std::size_t>(
                                            base_it -
                                            qizheng::western::
                                                kBodyOrder.begin());
                                    const auto partner_index =
                                        static_cast<std::size_t>(
                                            partner_it -
                                            qizheng::western::
                                                kBodyOrder.begin());
                                    if (!first &&
                                        (base_index < previous_base ||
                                         (base_index ==
                                              previous_base &&
                                          partner_index <=
                                              previous_partner))) {
                                        aspects_ok = false;
                                    }
                                    first = false;
                                    previous_base = base_index;
                                    previous_partner = partner_index;
                                }
                                if (!bodies_ok || !aspects_ok) {
                                    std::puts(
                                        "western relationship mismatch");
                                    ++failures;
                                }
                                {
                                    const auto composite =
                                        qizheng::western::
                                            build_composite_chart(
                                                *natal, *partner);
                                    if (!composite) {
                                        std::fprintf(
                                            stderr,
                                            "western composite: %s\n",
                                            composite.error().c_str());
                                        ++failures;
                                    } else {
                                        bool bodies_ok = true;
                                        for (std::size_t index = 0;
                                             index <
                                             qizheng::western::
                                                 kBodyCount;
                                             ++index) {
                                            const auto& row =
                                                composite->bodies
                                                    [index];
                                            const auto house =
                                                qizheng::western::
                                                    house_of_longitude(
                                                        composite
                                                            ->houses,
                                                        row
                                                            .longitude_deg);
                                            const auto zodiac =
                                                qizheng::western::
                                                    zodiac_position(
                                                        row
                                                            .longitude_deg);
                                            if (!house || !zodiac ||
                                                row.body !=
                                                    qizheng::western::
                                                        kBodyOrder
                                                            [index] ||
                                                row.house != *house ||
                                                row.zodiac.sign !=
                                                    zodiac->sign ||
                                                !near(
                                                    row.zodiac
                                                        .degree_in_sign,
                                                    zodiac
                                                        ->degree_in_sign,
                                                    1e-9)) {
                                                bodies_ok = false;
                                            }
                                        }
                                        bool cusps_ok = true;
                                        for (std::size_t index = 0;
                                             index <
                                             qizheng::western::
                                                 kHouseCount;
                                             ++index) {
                                            const auto house =
                                                qizheng::western::
                                                    house_of_longitude(
                                                        composite
                                                            ->houses,
                                                        composite
                                                            ->houses
                                                            .cusp_longitudes_deg
                                                                [index]);
                                            if (!house ||
                                                *house !=
                                                    static_cast<
                                                        std::uint8_t>(
                                                        index +
                                                        1)) {
                                                cusps_ok = false;
                                            }
                                        }
                                        if (!near(
                                                composite->angles
                                                    .ascendant_deg,
                                                composite->houses
                                                    .cusp_longitudes_deg
                                                        [0],
                                                0.0) ||
                                            !near(
                                                composite->angles
                                                    .midheaven_deg,
                                                composite->houses
                                                    .cusp_longitudes_deg
                                                        [9],
                                                0.0)) {
                                            cusps_ok = false;
                                        }
                                        bool aspects_ok =
                                            !composite->aspects
                                                 .empty();
                                        for (const auto& aspect :
                                             composite->aspects) {
                                            const auto first =
                                                std::find(
                                                    qizheng::
                                                        western::
                                                            kBodyOrder
                                                                .begin(),
                                                    qizheng::
                                                        western::
                                                            kBodyOrder
                                                                .end(),
                                                    aspect.first);
                                            const auto second =
                                                std::find(
                                                    qizheng::
                                                        western::
                                                            kBodyOrder
                                                                .begin(),
                                                    qizheng::
                                                        western::
                                                            kBodyOrder
                                                                .end(),
                                                    aspect.second);
                                            const double limit =
                                                aspect.kind ==
                                                        qizheng::western::
                                                            AspectKind::
                                                                Conjunction
                                                    ? 8.0
                                                    : aspect.kind ==
                                                              qizheng::western::
                                                                  AspectKind::
                                                                      Sextile
                                                          ? 6.0
                                                          : aspect.kind ==
                                                                    qizheng::western::
                                                                        AspectKind::
                                                                            Square
                                                                ? 7.0
                                                                : aspect.kind ==
                                                                          qizheng::western::
                                                                              AspectKind::
                                                                                  Trine
                                                                      ? 7.0
                                                                      : 8.0;
                                            if (first ==
                                                    qizheng::western::
                                                        kBodyOrder
                                                            .end() ||
                                                second ==
                                                    qizheng::western::
                                                        kBodyOrder
                                                            .end() ||
                                                first >= second ||
                                                aspect.orb_deg >
                                                    limit + 1e-9 ||
                                                aspect.orb_deg <
                                                    0.0) {
                                                aspects_ok = false;
                                            }
                                        }
                                        if (!bodies_ok ||
                                            !cusps_ok ||
                                            !aspects_ok) {
                                            std::puts(
                                                "western composite mismatch");
                                            ++failures;
                                        }
                                    }
                                    {
                                        using qizheng::western::
                                            CompositeOptions;
                                        using qizheng::western::
                                            CompositeReferencePlace;
                                        using qizheng::western::
                                            HouseSystem;
                                        CompositeOptions
                                            reference_options;
                                        reference_options
                                            .reference_place =
                                            CompositeReferencePlace{
                                                qizheng::GeoLocation{
                                                    22.3193,
                                                    114.1694},
                                                HouseSystem::
                                                    Placidus};
                                        const auto reference =
                                            qizheng::western::
                                                build_composite_chart(
                                                    *natal,
                                                    *partner,
                                                    reference_options);
                                        const auto midpoint =
                                            qizheng::western::
                                                build_composite_chart(
                                                    *natal,
                                                    *partner);
                                        if (!reference ||
                                            !midpoint) {
                                            std::fprintf(
                                                stderr,
                                                "western composite reference: %s\n",
                                                reference
                                                    ? midpoint
                                                          .error()
                                                          .c_str()
                                                    : reference
                                                          .error()
                                                          .c_str());
                                            ++failures;
                                        } else {
                                            const double first_mc =
                                                normalize_degrees(
                                                    natal->houses
                                                        .cusp_longitudes_deg
                                                            [9]);
                                            const double second_mc =
                                                normalize_degrees(
                                                    partner
                                                        ->houses
                                                        .cusp_longitudes_deg
                                                            [9]);
                                            double reference_mc =
                                                0.5 *
                                                (first_mc +
                                                 second_mc);
                                            if (std::abs(
                                                    first_mc -
                                                    second_mc) >
                                                180.0) {
                                                reference_mc -=
                                                    180.0;
                                            }
                                            reference_mc =
                                                normalize_degrees(
                                                    reference_mc);
                                            bool reference_ok =
                                                near(
                                                    reference
                                                        ->angles
                                                        .midheaven_deg,
                                                    reference_mc,
                                                    1e-9) &&
                                                near(
                                                    reference
                                                        ->houses
                                                        .cusp_longitudes_deg
                                                            [9],
                                                    reference
                                                        ->angles
                                                        .midheaven_deg,
                                                    1e-9) &&
                                                near(
                                                    reference
                                                        ->houses
                                                        .cusp_longitudes_deg
                                                            [0],
                                                    reference
                                                        ->angles
                                                        .ascendant_deg,
                                                    1e-9);
                                            for (std::size_t index = 0;
                                                 index <
                                                     qizheng::
                                                         western::
                                                             kHouseCount &&
                                                 reference_ok;
                                                 ++index) {
                                                const auto house =
                                                    qizheng::
                                                        western::
                                                            house_of_longitude(
                                                                reference
                                                                    ->houses,
                                                                reference
                                                                    ->houses
                                                                    .cusp_longitudes_deg
                                                                        [index]);
                                                if (!house ||
                                                    *house !=
                                                        static_cast<
                                                            std::uint8_t>(
                                                            index +
                                                            1)) {
                                                    reference_ok =
                                                        false;
                                                }
                                            }
                                            for (std::size_t index = 0;
                                                 index <
                                                     qizheng::
                                                         western::
                                                             kBodyCount &&
                                                 reference_ok;
                                                 ++index) {
                                                const auto house =
                                                    qizheng::
                                                        western::
                                                            house_of_longitude(
                                                                reference
                                                                    ->houses,
                                                                reference
                                                                    ->bodies
                                                                        [index]
                                                                        .longitude_deg);
                                                if (!house ||
                                                    *house !=
                                                        reference
                                                            ->bodies
                                                                [index]
                                                                .house ||
                                                    !near(
                                                        reference
                                                            ->bodies
                                                                [index]
                                                            .longitude_deg,
                                                        midpoint
                                                            ->bodies
                                                                [index]
                                                            .longitude_deg,
                                                        0.0)) {
                                                    reference_ok =
                                                        false;
                                                }
                                            }
                                            reference_ok =
                                                reference_ok &&
                                                reference
                                                        ->aspects
                                                        .size() ==
                                                    midpoint
                                                        ->aspects
                                                        .size();
                                            bool differs = false;
                                            for (std::size_t index = 0;
                                                 index <
                                                 qizheng::
                                                     western::
                                                         kHouseCount;
                                                 ++index) {
                                                if (!near(
                                                        reference
                                                            ->houses
                                                            .cusp_longitudes_deg
                                                                [index],
                                                        midpoint
                                                            ->houses
                                                            .cusp_longitudes_deg
                                                                [index],
                                                        1e-6)) {
                                                    differs = true;
                                                }
                                            }
                                            reference_ok =
                                                reference_ok &&
                                                differs;
                                            if (!reference_ok) {
                                                std::puts(
                                                    "western composite reference mismatch");
                                                ++failures;
                                            }
                                            reference_options
                                                .reference_place
                                                ->house_system =
                                                HouseSystem::
                                                    WholeSign;
                                            const auto whole =
                                                qizheng::
                                                    western::
                                                        build_composite_chart(
                                                            *natal,
                                                            *partner,
                                                            reference_options);
                                            if (!whole) {
                                                std::fprintf(
                                                    stderr,
                                                    "western composite reference whole sign: %s\n",
                                                    whole
                                                        .error()
                                                        .c_str());
                                                ++failures;
                                            } else {
                                                const double
                                                    sign_start =
                                                        std::floor(
                                                            whole
                                                                    ->angles
                                                                    .ascendant_deg /
                                                                30.0) *
                                                        30.0;
                                                bool whole_ok =
                                                    near(
                                                        whole
                                                            ->angles
                                                            .midheaven_deg,
                                                        reference_mc,
                                                        1e-9);
                                                for (std::size_t
                                                         index = 0;
                                                     index <
                                                         qizheng::
                                                             western::
                                                                 kHouseCount &&
                                                     whole_ok;
                                                     ++index) {
                                                    whole_ok =
                                                        near(
                                                            whole
                                                                ->houses
                                                                .cusp_longitudes_deg
                                                                    [index],
                                                            normalize_degrees(
                                                                sign_start +
                                                                30.0 *
                                                                    static_cast<
                                                                        double>(
                                                                        index)),
                                                            1e-9);
                                                }
                                                if (!whole_ok) {
                                                    std::puts(
                                                        "western composite reference whole-sign mismatch");
                                                    ++failures;
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    {
        using qizheng::western::ClassicalRuler;
        using qizheng::western::SolarDayTimes;
        using qizheng::western::SolarTimesOptions;
        using qizheng::western::Weekday;

        constexpr std::array<ClassicalRuler, 7> kChaldean = {
            ClassicalRuler::Sun,     ClassicalRuler::Venus,
            ClassicalRuler::Mercury, ClassicalRuler::Moon,
            ClassicalRuler::Saturn,  ClassicalRuler::Jupiter,
            ClassicalRuler::Mars,
        };
        constexpr std::array<ClassicalRuler, 7> kWeekdayRulers = {
            ClassicalRuler::Sun,     ClassicalRuler::Moon,
            ClassicalRuler::Mars,    ClassicalRuler::Mercury,
            ClassicalRuler::Jupiter, ClassicalRuler::Venus,
            ClassicalRuler::Saturn,
        };
        constexpr double kRiseAltitude = -0.8333;
        const qizheng::GeoLocation equator{0.0, 0.0};

        LinearSunProvider stub;
        stub.base_jd = kJd;
        stub.base_longitude_deg = 0.0;
        const auto initial =
            qizheng::western::solar_day_times(
                stub, kJd + 0.2, equator);
        SolarDayTimes stub_day{};
        double stub_target = 0.0;
        bool have_stub_day = false;
        if (!initial) {
            std::fprintf(
                stderr, "solar day stub initial: %s\n",
                initial.error().c_str());
            ++failures;
        } else {
            stub_target =
                initial->sunrise_jd_tdb +
                0.28 * (initial->sunset_jd_tdb -
                        initial->sunrise_jd_tdb);
            const auto day =
                qizheng::western::solar_day_times(
                    stub, stub_target, equator);
            if (!day) {
                std::fprintf(
                    stderr, "solar day stub: %s\n",
                    day.error().c_str());
                ++failures;
            } else {
                stub_day = *day;
                have_stub_day = true;
                if (!(stub_day.sunrise_jd_tdb <
                          stub_day.solar_noon_jd_tdb &&
                      stub_day.solar_noon_jd_tdb <
                          stub_day.sunset_jd_tdb &&
                      stub_day.sunset_jd_tdb <
                          stub_day.next_sunrise_jd_tdb) ||
                    !(stub_target >=
                          stub_day.sunrise_jd_tdb &&
                      stub_target <
                          stub_day.next_sunrise_jd_tdb)) {
                    std::puts(
                        "solar day stub order mismatch");
                    ++failures;
                }
                const auto rise_altitude =
                    test_solar_altitude_deg(
                        stub,
                        stub_day.sunrise_jd_tdb,
                        equator);
                const auto set_altitude =
                    test_solar_altitude_deg(
                        stub,
                        stub_day.sunset_jd_tdb,
                        equator);
                const auto noon_altitude =
                    test_solar_altitude_deg(
                        stub,
                        stub_day.solar_noon_jd_tdb,
                        equator);
                if (!rise_altitude || !set_altitude ||
                    !noon_altitude ||
                    !near(*rise_altitude,
                          kRiseAltitude, 1e-6) ||
                    !near(*set_altitude,
                          kRiseAltitude, 1e-6) ||
                    !(*noon_altitude >
                      *rise_altitude + 1.0)) {
                    std::puts(
                        "solar day stub altitude mismatch");
                    ++failures;
                } else {
                    const auto noon_position =
                        test_solar_position(
                            stub,
                            stub_day.solar_noon_jd_tdb,
                            equator);
                    const auto rise_position =
                        test_solar_position(
                            stub,
                            stub_day.sunrise_jd_tdb,
                            equator);
                    const auto set_position =
                        test_solar_position(
                            stub,
                            stub_day.sunset_jd_tdb,
                            equator);
                    if (!noon_position ||
                        !rise_position || !set_position ||
                        std::abs(
                            noon_position->hour_angle_deg) >
                            1e-6 ||
                        !(rise_position->hour_angle_deg <
                              0.0 &&
                          set_position->hour_angle_deg >
                              0.0)) {
                        std::puts(
                            "solar noon stub hour angle "
                            "mismatch");
                        ++failures;
                    }
                }
                const auto before_rise =
                    test_solar_altitude_deg(
                        stub,
                        stub_day.sunrise_jd_tdb - 0.005,
                        equator);
                const auto after_rise =
                    test_solar_altitude_deg(
                        stub,
                        stub_day.sunrise_jd_tdb + 0.005,
                        equator);
                const auto before_set =
                    test_solar_altitude_deg(
                        stub,
                        stub_day.sunset_jd_tdb - 0.005,
                        equator);
                const auto after_set =
                    test_solar_altitude_deg(
                        stub,
                        stub_day.sunset_jd_tdb + 0.005,
                        equator);
                if (!before_rise || !after_rise ||
                    !before_set || !after_set ||
                    !(*before_rise < kRiseAltitude &&
                      *after_rise > kRiseAltitude &&
                      *before_set > kRiseAltitude &&
                      *after_set < kRiseAltitude)) {
                    std::puts(
                        "solar day stub crossing direction "
                        "mismatch");
                    ++failures;
                }
                const double day_length =
                    stub_day.sunset_jd_tdb -
                    stub_day.sunrise_jd_tdb;
                if (!(day_length > 0.4 &&
                      day_length < 0.6)) {
                    std::puts(
                        "solar day stub length mismatch");
                    ++failures;
                }
            }
        }

        SolarTimesOptions high_sun;
        high_sun.sunrise_altitude_deg = 5.0;
        if (have_stub_day) {
            const auto high =
                qizheng::western::solar_day_times(
                    stub, stub_target, equator,
                    high_sun);
            if (!high ||
                !(high->sunrise_jd_tdb >
                  stub_day.sunrise_jd_tdb) ||
                !(high->sunset_jd_tdb <
                  stub_day.sunset_jd_tdb)) {
                std::puts(
                    "solar day custom altitude mismatch");
                ++failures;
            }
        }

        LinearSunProvider polar;
        polar.base_jd = kJd;
        polar.base_longitude_deg = 90.0;
        failures += expect_error(
            "solar day polar day",
            qizheng::western::solar_day_times(
                polar, kJd, qizheng::GeoLocation{80.0, 0.0}));
        stub.fail_sun = true;
        failures += expect_error(
            "solar day provider failure",
            qizheng::western::solar_day_times(
                stub, stub_target, equator));
        stub.fail_sun = false;
        failures += expect_error(
            "solar day non-finite target",
            qizheng::western::solar_day_times(
                stub, std::nan(""), equator));
        failures += expect_error(
            "solar day invalid latitude",
            qizheng::western::solar_day_times(
                stub, stub_target,
                qizheng::GeoLocation{95.0, 0.0}));
        failures += expect_error(
            "solar day non-finite longitude",
            qizheng::western::solar_day_times(
                stub, stub_target,
                qizheng::GeoLocation{
                    0.0, std::nan("")}));
        SolarTimesOptions bad_altitude;
        bad_altitude.sunrise_altitude_deg = 90.0;
        failures += expect_error(
            "solar day bad altitude",
            qizheng::western::solar_day_times(
                stub, stub_target, equator,
                bad_altitude));

        constexpr std::array<std::string_view, 7>
            kWeekdayNames = {
                "星期日", "星期一", "星期二",
                "星期三", "星期四", "星期五",
                "星期六",
            };
        for (std::size_t index = 0;
             index < kWeekdayNames.size(); ++index) {
            if (qizheng::western::weekday_name(
                    static_cast<Weekday>(index)) !=
                kWeekdayNames[index]) {
                std::fprintf(
                    stderr,
                    "weekday name %zu mismatch\n",
                    index);
                ++failures;
            }
        }
        if (!qizheng::western::weekday_name(
                 static_cast<Weekday>(99))
                 .empty()) {
            std::puts(
                "unknown weekday name should be empty");
            ++failures;
        }

        if (have_stub_day) {
            const auto hours =
                qizheng::western::planetary_hours(
                    stub, stub_target, equator,
                    Weekday::Wednesday);
            if (!hours) {
                std::fprintf(
                    stderr, "planetary hours stub: %s\n",
                    hours.error().c_str());
                ++failures;
            } else {
                const auto& rows = hours->hours;
                bool valid = rows.size() == 24;
                if (valid) {
                    valid =
                        hours->weekday ==
                            Weekday::Wednesday &&
                        hours->day_ruler ==
                            ClassicalRuler::Mercury &&
                        hours->active_index == 3 &&
                        rows[0].ruler ==
                            ClassicalRuler::Mercury &&
                        rows[0].day_hour &&
                        !rows[12].day_hour &&
                        near(rows[0].start_jd_tdb,
                             hours->sunrise_jd_tdb,
                             1e-9) &&
                        near(rows[11].end_jd_tdb,
                             hours->sunset_jd_tdb,
                             1e-9) &&
                        near(rows[12].start_jd_tdb,
                             hours->sunset_jd_tdb,
                             1e-9) &&
                        near(rows[23].end_jd_tdb,
                             hours->next_sunrise_jd_tdb,
                             1e-9);
                }
                const double day_hour_length =
                    (hours->sunset_jd_tdb -
                     hours->sunrise_jd_tdb) /
                    12.0;
                const double night_hour_length =
                    (hours->next_sunrise_jd_tdb -
                     hours->sunset_jd_tdb) /
                    12.0;
                for (std::size_t index = 0;
                     valid && index < rows.size();
                     ++index) {
                    const auto& row = rows[index];
                    valid =
                        row.index == index &&
                        row.day_hour == (index < 12) &&
                        near(row.end_jd_tdb -
                                 row.start_jd_tdb,
                             index < 12
                                 ? day_hour_length
                                 : night_hour_length,
                             1e-9) &&
                        row.ruler ==
                            kChaldean[
                                (2 + index) % 7];
                    if (index > 0) {
                        valid =
                            valid &&
                            near(rows[index - 1]
                                     .end_jd_tdb,
                                 row.start_jd_tdb,
                                 1e-9);
                    }
                    if (index ==
                        hours->active_index) {
                        valid =
                            valid &&
                            stub_target >=
                                row.start_jd_tdb &&
                            stub_target <
                                row.end_jd_tdb;
                    }
                }
                if (!valid) {
                    std::puts(
                        "planetary hours stub mismatch");
                    ++failures;
                }
            }

            for (std::size_t index = 0;
                 index < kWeekdayRulers.size();
                 ++index) {
                const auto set =
                    qizheng::western::planetary_hours(
                        stub, stub_target, equator,
                        static_cast<Weekday>(index));
                if (!set ||
                    set->day_ruler !=
                        kWeekdayRulers[index] ||
                    set->hours.empty() ||
                    set->hours.front().ruler !=
                        kWeekdayRulers[index]) {
                    std::fprintf(
                        stderr,
                        "planetary hours weekday %zu "
                        "mismatch\n",
                        index);
                    ++failures;
                }
            }

            constexpr double kEpsilonDays = 1e-4;
            const std::array<double, 4>
                boundary_targets = {
                    stub_day.sunrise_jd_tdb +
                        kEpsilonDays,
                    stub_day.sunset_jd_tdb -
                        kEpsilonDays,
                    stub_day.sunset_jd_tdb +
                        kEpsilonDays,
                    stub_day.next_sunrise_jd_tdb -
                        kEpsilonDays,
                };
            constexpr std::array<std::uint8_t, 4>
                expected_active = {0, 11, 12, 23};
            for (std::size_t index = 0;
                 index < boundary_targets.size();
                 ++index) {
                const auto set =
                    qizheng::western::planetary_hours(
                        stub, boundary_targets[index],
                        equator, Weekday::Wednesday);
                if (!set ||
                    set->active_index !=
                        expected_active[index]) {
                    std::fprintf(
                        stderr,
                        "planetary hours boundary %zu "
                        "mismatch\n",
                        index);
                    ++failures;
                }
            }
        }

        failures += expect_error(
            "planetary hours invalid weekday",
            qizheng::western::planetary_hours(
                stub, stub_target, equator,
                static_cast<Weekday>(7)));
        failures += expect_error(
            "planetary hours invalid location",
            qizheng::western::planetary_hours(
                stub, stub_target,
                qizheng::GeoLocation{95.0, 0.0},
                Weekday::Sunday));
        failures += expect_error(
            "planetary hours polar day",
            qizheng::western::planetary_hours(
                polar, kJd,
                qizheng::GeoLocation{80.0, 0.0},
                Weekday::Sunday));

        const qizheng::GeoLocation beijing{39.9042, 116.4074};
        const auto real_day =
            qizheng::western::solar_day_times(
                *ephemeris, kJd, beijing);
        if (!real_day) {
            std::fprintf(
                stderr, "solar day JPL: %s\n",
                real_day.error().c_str());
            ++failures;
        } else if (
            !(real_day->sunrise_jd_tdb <
                  real_day->solar_noon_jd_tdb &&
              real_day->solar_noon_jd_tdb <
                  real_day->sunset_jd_tdb &&
              real_day->sunset_jd_tdb <
                  real_day->next_sunrise_jd_tdb) ||
            !(kJd >= real_day->sunrise_jd_tdb &&
              kJd < real_day->next_sunrise_jd_tdb)) {
            std::puts(
                "solar day JPL order mismatch");
            ++failures;
        } else {
            const auto rise_altitude =
                test_solar_altitude_deg(
                    *ephemeris,
                    real_day->sunrise_jd_tdb,
                    beijing);
            const auto set_altitude =
                test_solar_altitude_deg(
                    *ephemeris,
                    real_day->sunset_jd_tdb,
                    beijing);
            if (!rise_altitude || !set_altitude ||
                !near(*rise_altitude,
                      kRiseAltitude, 1e-5) ||
                !near(*set_altitude,
                      kRiseAltitude, 1e-5)) {
                std::puts(
                    "solar day JPL altitude mismatch");
                ++failures;
            }
            const auto rise_position =
                test_solar_position(
                    *ephemeris,
                    real_day->sunrise_jd_tdb,
                    beijing);
            const auto set_position =
                test_solar_position(
                    *ephemeris,
                    real_day->sunset_jd_tdb,
                    beijing);
            const auto noon_position =
                test_solar_position(
                    *ephemeris,
                    real_day->solar_noon_jd_tdb,
                    beijing);
            if (!rise_position || !set_position ||
                !noon_position ||
                std::abs(
                    noon_position->hour_angle_deg) >
                    1e-6 ||
                !(rise_position->hour_angle_deg < 0.0 &&
                  set_position->hour_angle_deg > 0.0)) {
                std::puts(
                    "solar noon JPL hour angle mismatch");
                ++failures;
            }
            const double real_target =
                real_day->sunrise_jd_tdb +
                0.28 * (real_day->sunset_jd_tdb -
                        real_day->sunrise_jd_tdb);
            const auto real_hours =
                qizheng::western::planetary_hours(
                    *ephemeris, real_target,
                    beijing, Weekday::Friday);
            if (!real_hours) {
                std::fprintf(
                    stderr,
                    "planetary hours JPL: %s\n",
                    real_hours.error().c_str());
                ++failures;
            } else {
                const auto& rows =
                    real_hours->hours;
                bool valid =
                    rows.size() == 24 &&
                    real_hours->day_ruler ==
                        ClassicalRuler::Venus &&
                    real_hours->active_index == 3 &&
                    !rows.empty() &&
                    rows.front().ruler ==
                        ClassicalRuler::Venus &&
                    near(rows.front().start_jd_tdb,
                         real_hours->sunrise_jd_tdb,
                         1e-9) &&
                    near(rows.back().end_jd_tdb,
                         real_hours->next_sunrise_jd_tdb,
                         1e-9);
                for (std::size_t index = 0;
                     valid && index < rows.size();
                     ++index) {
                    valid =
                        rows[index].index == index &&
                        rows[index].day_hour ==
                            (index < 12) &&
                        rows[index].ruler ==
                            kChaldean[(1 + index) % 7];
                    if (index > 0) {
                        valid =
                            valid &&
                            near(rows[index - 1]
                                     .end_jd_tdb,
                                 rows[index]
                                     .start_jd_tdb,
                                 1e-9);
                    }
                }
                if (!valid) {
                    std::puts(
                        "planetary hours JPL mismatch");
                    ++failures;
                }
            }
        }
    }

    {
        using qizheng::western::LunarPhaseKind;
        const auto phases =
            qizheng::western::lunar_phase_times(
                *ephemeris, kJd, kJd + 70.0);
        if (!phases) {
            std::fprintf(
                stderr, "lunar phases JPL: %s\n",
                phases.error().c_str());
            ++failures;
        } else if (phases->empty()) {
            std::puts(
                "lunar phases JPL returned no events");
            ++failures;
        } else {
            constexpr std::array<LunarPhaseKind, 4>
                kKinds = {
                    LunarPhaseKind::NewMoon,
                    LunarPhaseKind::FirstQuarter,
                    LunarPhaseKind::FullMoon,
                    LunarPhaseKind::LastQuarter,
                };
            constexpr std::array<double, 4>
                kAngles = {0.0, 90.0, 180.0, 270.0};
            std::array<bool, 4> seen{};
            bool valid = true;
            for (std::size_t index = 0;
                 index < phases->size(); ++index) {
                const auto& event = (*phases)[index];
                std::size_t kind_index = 0;
                for (std::size_t candidate = 0;
                     candidate < kKinds.size();
                     ++candidate) {
                    if (kKinds[candidate] ==
                        event.kind) {
                        kind_index = candidate;
                        break;
                    }
                }
                seen[kind_index] = true;
                if (index > 0) {
                    const auto& previous =
                        (*phases)[index - 1];
                    std::size_t previous_index = 0;
                    for (std::size_t candidate = 0;
                         candidate < kKinds.size();
                         ++candidate) {
                        if (kKinds[candidate] ==
                            previous.kind) {
                            previous_index = candidate;
                            break;
                        }
                    }
                    valid =
                        valid &&
                        event.jd_tdb >
                            previous.jd_tdb &&
                        kind_index ==
                            (previous_index + 1) % 4;
                    const double gap_days =
                        event.jd_tdb -
                        previous.jd_tdb;
                    valid = valid &&
                            gap_days > 5.0 &&
                            gap_days < 10.0;
                }
                const auto sun =
                    ephemeris
                        ->apparent_geocentric_ecliptic(
                            qizheng::Body::Sun,
                            event.jd_tdb);
                const auto moon =
                    ephemeris
                        ->apparent_geocentric_ecliptic(
                            qizheng::Body::Moon,
                            event.jd_tdb);
                if (!sun || !moon) {
                    valid = false;
                    continue;
                }
                const double angle =
                    normalize_degrees(
                        moon->longitude_deg -
                        sun->longitude_deg);
                const double difference =
                    std::remainder(
                        angle - kAngles[kind_index],
                        360.0);
                if (std::abs(difference) > 1e-5) {
                    std::fprintf(
                        stderr,
                        "lunar phase JPL %zu angle "
                        "mismatch\n",
                        index);
                    ++failures;
                }
            }
            for (const bool found : seen) {
                valid = valid && found;
            }
            if (!valid) {
                std::puts(
                    "lunar phases JPL sequence mismatch");
                ++failures;
            }
        }
    }

    {
        using qizheng::western::RiseSetEventKind;
        using qizheng::western::RiseSetOptions;
        using qizheng::western::RiseSetWindowState;

        const qizheng::GeoLocation equator{0.0, 0.0};
        constexpr double kEarthRadiusKm = 6378.14;
        constexpr double kMoonDistanceKm = 384400.0;
        const auto moon_threshold = [](double distance_km) {
            return 0.7275 *
                       std::asin(kEarthRadiusKm / distance_km) *
                       180.0 / std::numbers::pi -
                   0.5667;
        };
        const auto kind_counts = [](const auto& events) {
            std::array<int, 4> counts{};
            for (const auto& event : events) {
                ++counts[static_cast<std::size_t>(event.kind)];
            }
            return counts;
        };
        const auto no_duplicate_events = [](const auto& events) {
            for (std::size_t index = 0;
                 index < events.size(); ++index) {
                for (std::size_t previous = 0;
                     previous < index; ++previous) {
                    if (events[previous].kind ==
                            events[index].kind &&
                        std::abs(events[previous].jd_tdb -
                                 events[index].jd_tdb) <= 1e-9) {
                        return false;
                    }
                }
            }
            return true;
        };
        const auto first_event_time = [](const auto& events,
                                         RiseSetEventKind kind) {
            for (const auto& event : events) {
                if (event.kind == kind) {
                    return event.jd_tdb;
                }
            }
            return 0.0;
        };
        const auto sorted_events = [](const auto& events) {
            for (std::size_t index = 1;
                 index < events.size(); ++index) {
                if (!(events[index].jd_tdb >
                      events[index - 1].jd_tdb)) {
                    return false;
                }
            }
            return true;
        };

        FixedBodyProvider moon;
        moon.target = qizheng::Body::Moon;
        moon.distance_km = kMoonDistanceKm;
        const double moon_threshold_deg =
            moon_threshold(kMoonDistanceKm);
        const auto moon_result =
            qizheng::western::rise_set_events(
                moon, qizheng::Body::Moon, kJd,
                kJd + 3.0, equator);
        if (!moon_result) {
            std::fprintf(
                stderr, "rise/set moon stub: %s\n",
                moon_result.error().c_str());
            ++failures;
        } else {
            const auto& events = moon_result->events;
            const auto counts = kind_counts(events);
            bool valid =
                moon_result->body == qizheng::Body::Moon &&
                near(moon_result->start_jd_tdb, kJd,
                     1e-12) &&
                near(moon_result->end_jd_tdb, kJd + 3.0,
                     1e-12) &&
                moon_result->window_state ==
                    RiseSetWindowState::HasRiseOrSet &&
                counts[0] >= 2 && counts[1] >= 2 &&
                counts[2] >= 2 && counts[3] >= 2 &&
                sorted_events(events) &&
                no_duplicate_events(events);
            for (std::size_t index = 0;
                 valid && index < events.size(); ++index) {
                const auto& event = events[index];
                const auto position = test_body_position(
                    moon, qizheng::Body::Moon,
                    event.jd_tdb, equator);
                if (!position) {
                    valid = false;
                    break;
                }
                if (event.kind ==
                        RiseSetEventKind::Rise ||
                    event.kind ==
                        RiseSetEventKind::Set) {
                    if (!near(position->altitude_deg,
                              moon_threshold_deg, 1e-6)) {
                        valid = false;
                        break;
                    }
                    const auto before = test_body_position(
                        moon, qizheng::Body::Moon,
                        event.jd_tdb - 0.001, equator);
                    const auto after = test_body_position(
                        moon, qizheng::Body::Moon,
                        event.jd_tdb + 0.001, equator);
                    if (!before || !after) {
                        valid = false;
                        break;
                    }
                    if (event.kind ==
                        RiseSetEventKind::Rise) {
                        valid = valid &&
                            before->altitude_deg <
                                moon_threshold_deg &&
                            after->altitude_deg >
                                moon_threshold_deg;
                    } else {
                        valid = valid &&
                            before->altitude_deg >
                                moon_threshold_deg &&
                            after->altitude_deg <
                                moon_threshold_deg;
                    }
                } else if (event.kind ==
                           RiseSetEventKind::UpperTransit) {
                    valid = valid &&
                        std::abs(position->hour_angle_deg) <=
                            1e-6;
                } else {
                    valid = valid &&
                        std::abs(std::remainder(
                            position->hour_angle_deg - 180.0,
                            360.0)) <= 1e-6;
                }
            }
            if (!valid) {
                std::puts("rise/set moon stub mismatch");
                ++failures;
            }

            const double first_rise = first_event_time(
                events, RiseSetEventKind::Rise);
            const double first_upper = first_event_time(
                events, RiseSetEventKind::UpperTransit);
            if (first_rise > 0.0) {
                const auto restarted =
                    qizheng::western::rise_set_events(
                        moon, qizheng::Body::Moon, first_rise,
                        first_rise + 1.0, equator);
                bool found = false;
                if (restarted) {
                    for (const auto& event :
                         restarted->events) {
                        if (event.kind ==
                                RiseSetEventKind::Rise &&
                            near(event.jd_tdb, first_rise,
                                 1e-9)) {
                            found = true;
                        }
                    }
                }
                if (!found) {
                    std::puts(
                        "rise/set start boundary mismatch");
                    ++failures;
                }
            } else {
                std::puts("rise/set stub has no rise");
                ++failures;
            }
            if (first_upper > 0.0) {
                const auto restarted =
                    qizheng::western::rise_set_events(
                        moon, qizheng::Body::Moon, first_upper,
                        first_upper + 0.5, equator);
                bool found = false;
                if (restarted) {
                    for (const auto& event :
                         restarted->events) {
                        if (event.kind ==
                                RiseSetEventKind::UpperTransit &&
                            near(event.jd_tdb, first_upper,
                                 1e-9)) {
                            found = true;
                        }
                    }
                }
                if (!found) {
                    std::puts(
                        "rise/set transit boundary mismatch");
                    ++failures;
                }
            }
        }

        FixedBodyProvider jupiter;
        jupiter.target = qizheng::Body::Jupiter;
        const auto jupiter_result =
            qizheng::western::rise_set_events(
                jupiter, qizheng::Body::Jupiter, kJd,
                kJd + 2.0, equator);
        if (!jupiter_result) {
            std::fprintf(
                stderr, "rise/set planet stub: %s\n",
                jupiter_result.error().c_str());
            ++failures;
        } else {
            const auto counts =
                kind_counts(jupiter_result->events);
            bool valid =
                jupiter_result->window_state ==
                    RiseSetWindowState::HasRiseOrSet &&
                counts[0] >= 1 && counts[1] >= 1 &&
                counts[2] >= 1 && counts[3] >= 1 &&
                sorted_events(jupiter_result->events) &&
                no_duplicate_events(jupiter_result->events);
            for (std::size_t index = 0;
                 valid &&
                 index < jupiter_result->events.size();
                 ++index) {
                const auto& event =
                    jupiter_result->events[index];
                const auto position = test_body_position(
                    jupiter, qizheng::Body::Jupiter,
                    event.jd_tdb, equator);
                if (!position) {
                    valid = false;
                    break;
                }
                if (event.kind ==
                        RiseSetEventKind::Rise ||
                    event.kind == RiseSetEventKind::Set) {
                    valid = valid &&
                        near(position->altitude_deg,
                             -0.5667, 1e-6);
                } else if (event.kind ==
                           RiseSetEventKind::UpperTransit) {
                    valid = valid &&
                        std::abs(position->hour_angle_deg) <=
                            1e-6;
                } else {
                    valid = valid &&
                        std::abs(std::remainder(
                            position->hour_angle_deg - 180.0,
                            360.0)) <= 1e-6;
                }
            }
            if (!valid) {
                std::puts("rise/set planet stub mismatch");
                ++failures;
            }
        }

        LinearSunProvider sun_stub;
        sun_stub.base_jd = kJd;
        const auto solar_day =
            qizheng::western::solar_day_times(
                sun_stub, kJd + 0.2, equator);
        const auto sun_result =
            qizheng::western::rise_set_events(
                sun_stub, qizheng::Body::Sun, kJd - 2.0,
                kJd + 3.0, equator);
        if (!solar_day || !sun_result) {
            std::fprintf(
                stderr, "rise/set sun stub: %s\n",
                solar_day
                    ? sun_result.error().c_str()
                    : solar_day.error().c_str());
            ++failures;
        } else {
            const auto nearest =
                [&](RiseSetEventKind kind, double time) {
                    const qizheng::western::RiseSetEvent*
                        best = nullptr;
                    for (const auto& event :
                         sun_result->events) {
                        if (event.kind != kind) {
                            continue;
                        }
                        if (best == nullptr ||
                            std::abs(event.jd_tdb - time) <
                                std::abs(best->jd_tdb - time)) {
                            best = &event;
                        }
                    }
                    return best;
                };
            const auto sunrise = nearest(
                RiseSetEventKind::Rise,
                solar_day->sunrise_jd_tdb);
            const auto sunset = nearest(
                RiseSetEventKind::Set,
                solar_day->sunset_jd_tdb);
            const auto next_sunrise = nearest(
                RiseSetEventKind::Rise,
                solar_day->next_sunrise_jd_tdb);
            const auto noon = nearest(
                RiseSetEventKind::UpperTransit,
                solar_day->solar_noon_jd_tdb);
            bool valid =
                sun_result->window_state ==
                    RiseSetWindowState::HasRiseOrSet &&
                sorted_events(sun_result->events) &&
                no_duplicate_events(sun_result->events) &&
                sunrise != nullptr && sunset != nullptr &&
                next_sunrise != nullptr && noon != nullptr &&
                near(sunrise->jd_tdb,
                     solar_day->sunrise_jd_tdb, 1e-6) &&
                near(sunset->jd_tdb,
                     solar_day->sunset_jd_tdb, 1e-6) &&
                near(next_sunrise->jd_tdb,
                     solar_day->next_sunrise_jd_tdb, 1e-6) &&
                near(noon->jd_tdb,
                     solar_day->solar_noon_jd_tdb, 1e-6);
            if (valid) {
                const auto rise_position =
                    test_body_position(
                        sun_stub, qizheng::Body::Sun,
                        sunrise->jd_tdb, equator);
                const auto set_position =
                    test_body_position(
                        sun_stub, qizheng::Body::Sun,
                        sunset->jd_tdb, equator);
                const auto noon_position =
                    test_body_position(
                        sun_stub, qizheng::Body::Sun,
                        noon->jd_tdb, equator);
                valid = rise_position && set_position &&
                        noon_position &&
                        near(rise_position->altitude_deg,
                             -0.8333, 1e-6) &&
                        near(set_position->altitude_deg,
                             -0.8333, 1e-6) &&
                        std::abs(
                            noon_position->hour_angle_deg) <=
                            1e-6;
            }
            if (!valid) {
                std::puts("rise/set sun stub mismatch");
                ++failures;
            }
        }

        const qizheng::GeoLocation high_north{80.0, 0.0};
        FixedBodyProvider above;
        above.target = qizheng::Body::Moon;
        above.longitude_deg = 90.0;
        above.distance_km = kMoonDistanceKm;
        const auto above_result =
            qizheng::western::rise_set_events(
                above, qizheng::Body::Moon, kJd,
                kJd + 2.0, high_north);
        if (!above_result) {
            std::fprintf(
                stderr, "rise/set always above: %s\n",
                above_result.error().c_str());
            ++failures;
        } else {
            const auto counts =
                kind_counts(above_result->events);
            bool valid =
                above_result->window_state ==
                    RiseSetWindowState::
                        AboveThresholdThroughout &&
                counts[0] == 0 && counts[1] == 0 &&
                counts[2] >= 1 && counts[3] >= 1;
            for (const auto& event :
                 above_result->events) {
                const auto position = test_body_position(
                    above, qizheng::Body::Moon,
                    event.jd_tdb, high_north);
                valid = valid && position &&
                        position->altitude_deg >
                            moon_threshold_deg;
            }
            if (!valid) {
                std::puts(
                    "rise/set always above mismatch");
                ++failures;
            }
        }

        FixedBodyProvider below;
        below.target = qizheng::Body::Moon;
        below.longitude_deg = 270.0;
        below.distance_km = kMoonDistanceKm;
        const auto below_result =
            qizheng::western::rise_set_events(
                below, qizheng::Body::Moon, kJd,
                kJd + 2.0, high_north);
        if (!below_result) {
            std::fprintf(
                stderr, "rise/set always below: %s\n",
                below_result.error().c_str());
            ++failures;
        } else {
            const auto counts =
                kind_counts(below_result->events);
            bool valid =
                below_result->window_state ==
                    RiseSetWindowState::
                        BelowThresholdThroughout &&
                counts[0] == 0 && counts[1] == 0 &&
                counts[2] >= 1 && counts[3] >= 1;
            for (const auto& event :
                 below_result->events) {
                const auto position = test_body_position(
                    below, qizheng::Body::Moon,
                    event.jd_tdb, high_north);
                valid = valid && position &&
                        position->altitude_deg <
                            moon_threshold_deg;
            }
            if (!valid) {
                std::puts(
                    "rise/set always below mismatch");
                ++failures;
            }
        }

        FixedBodyProvider grazing;
        grazing.target = qizheng::Body::Moon;
        grazing.longitude_deg = 90.0;
        grazing.distance_km = kMoonDistanceKm;
        const qizheng::GeoLocation grazing_north{
            66.5, 0.0};
        const auto grazing_lower_base =
            qizheng::western::rise_set_events(
                grazing, qizheng::Body::Moon, kJd,
                kJd + 2.0, grazing_north);
        if (!grazing_lower_base) {
            std::fprintf(
                stderr, "rise/set lower base: %s\n",
                grazing_lower_base.error().c_str());
            ++failures;
        } else {
            const double lower = first_event_time(
                grazing_lower_base->events,
                RiseSetEventKind::LowerTransit);
            const auto at_lower = test_body_position(
                grazing, qizheng::Body::Moon, lower,
                grazing_north);
            if (lower <= 0.0 || !at_lower) {
                std::puts(
                    "rise/set lower transit missing");
                ++failures;
            } else {
                RiseSetOptions narrow;
                narrow.rise_altitude_deg =
                    at_lower->altitude_deg + 0.002;
                const auto narrow_result =
                    qizheng::western::rise_set_events(
                        grazing, qizheng::Body::Moon,
                        lower - 0.004, lower + 0.004,
                        grazing_north, narrow);
                bool valid = narrow_result.has_value();
                if (narrow_result) {
                    const auto counts =
                        kind_counts(narrow_result->events);
                    const double set_time =
                        first_event_time(
                            narrow_result->events,
                            RiseSetEventKind::Set);
                    const double rise_time =
                        first_event_time(
                            narrow_result->events,
                            RiseSetEventKind::Rise);
                    valid =
                        valid &&
                        narrow_result->window_state ==
                            RiseSetWindowState::HasRiseOrSet &&
                        counts[0] == 1 && counts[1] == 1 &&
                        counts[2] == 0 && counts[3] == 1 &&
                        set_time > 0.0 && rise_time > 0.0 &&
                        set_time < lower && lower < rise_time;
                }
                if (!valid) {
                    std::puts(
                        "rise/set lower grazing mismatch");
                    ++failures;
                }
            }
        }

        const qizheng::GeoLocation grazing_south{
            -66.5, 0.0};
        const auto grazing_upper_base =
            qizheng::western::rise_set_events(
                grazing, qizheng::Body::Moon, kJd,
                kJd + 2.0, grazing_south);
        if (!grazing_upper_base) {
            std::fprintf(
                stderr, "rise/set upper base: %s\n",
                grazing_upper_base.error().c_str());
            ++failures;
        } else {
            const double upper = first_event_time(
                grazing_upper_base->events,
                RiseSetEventKind::UpperTransit);
            const auto at_upper = test_body_position(
                grazing, qizheng::Body::Moon, upper,
                grazing_south);
            if (upper <= 0.0 || !at_upper ||
                grazing_upper_base->window_state !=
                    RiseSetWindowState::
                        BelowThresholdThroughout) {
                std::puts(
                    "rise/set upper base mismatch");
                ++failures;
            } else {
                RiseSetOptions narrow;
                narrow.rise_altitude_deg =
                    at_upper->altitude_deg - 0.002;
                const auto narrow_result =
                    qizheng::western::rise_set_events(
                        grazing, qizheng::Body::Moon,
                        upper - 0.004, upper + 0.004,
                        grazing_south, narrow);
                bool valid = narrow_result.has_value();
                if (narrow_result) {
                    const auto counts =
                        kind_counts(narrow_result->events);
                    const double rise_time =
                        first_event_time(
                            narrow_result->events,
                            RiseSetEventKind::Rise);
                    const double set_time =
                        first_event_time(
                            narrow_result->events,
                            RiseSetEventKind::Set);
                    valid =
                        valid &&
                        narrow_result->window_state ==
                            RiseSetWindowState::HasRiseOrSet &&
                        counts[0] == 1 && counts[1] == 1 &&
                        counts[2] == 1 && counts[3] == 0 &&
                        rise_time > 0.0 && rise_time < upper &&
                        upper < set_time;
                }
                if (!valid) {
                    std::puts(
                        "rise/set upper grazing mismatch");
                    ++failures;
                }
            }
        }

        FixedBodyProvider no_distance;
        no_distance.target = qizheng::Body::Moon;
        no_distance.fail_distance = true;
        failures += expect_error(
            "rise/set moon distance failure",
            qizheng::western::rise_set_events(
                no_distance, qizheng::Body::Moon, kJd,
                kJd + 1.0, equator));
        RiseSetOptions override_option;
        override_option.rise_altitude_deg = -0.5;
        const auto override_result =
            qizheng::western::rise_set_events(
                no_distance, qizheng::Body::Moon, kJd,
                kJd + 1.0, equator, override_option);
        if (!override_result) {
            std::fprintf(
                stderr, "rise/set override: %s\n",
                override_result.error().c_str());
            ++failures;
        } else {
            bool valid =
                override_result->window_state ==
                RiseSetWindowState::HasRiseOrSet;
            for (const auto& event :
                 override_result->events) {
                if (event.kind == RiseSetEventKind::Rise ||
                    event.kind == RiseSetEventKind::Set) {
                    const auto position =
                        test_body_position(
                            no_distance, qizheng::Body::Moon,
                            event.jd_tdb, equator);
                    valid = valid && position &&
                            near(position->altitude_deg,
                                 -0.5, 1e-6);
                }
            }
            if (!valid) {
                std::puts("rise/set override mismatch");
                ++failures;
            }
        }

        failures += expect_error(
            "rise/set Earth body",
            qizheng::western::rise_set_events(
                moon, qizheng::Body::Earth, kJd,
                kJd + 1.0, equator));
        failures += expect_error(
            "rise/set invalid body",
            qizheng::western::rise_set_events(
                moon, static_cast<qizheng::Body>(99), kJd,
                kJd + 1.0, equator));
        failures += expect_error(
            "rise/set non-finite start",
            qizheng::western::rise_set_events(
                moon, qizheng::Body::Moon, std::nan(""),
                kJd + 1.0, equator));
        failures += expect_error(
            "rise/set non-finite end",
            qizheng::western::rise_set_events(
                moon, qizheng::Body::Moon, kJd,
                std::nan(""), equator));
        failures += expect_error(
            "rise/set empty window",
            qizheng::western::rise_set_events(
                moon, qizheng::Body::Moon, kJd, kJd,
                equator));
        failures += expect_error(
            "rise/set reversed window",
            qizheng::western::rise_set_events(
                moon, qizheng::Body::Moon, kJd + 1.0, kJd,
                equator));
        failures += expect_error(
            "rise/set overlong window",
            qizheng::western::rise_set_events(
                moon, qizheng::Body::Moon, kJd,
                kJd + 32.5, equator));
        failures += expect_error(
            "rise/set invalid latitude",
            qizheng::western::rise_set_events(
                moon, qizheng::Body::Moon, kJd,
                kJd + 1.0,
                qizheng::GeoLocation{90.0, 0.0}));
        failures += expect_error(
            "rise/set non-finite longitude",
            qizheng::western::rise_set_events(
                moon, qizheng::Body::Moon, kJd,
                kJd + 1.0,
                qizheng::GeoLocation{0.0, std::nan("")}));
        RiseSetOptions bad_altitude;
        bad_altitude.rise_altitude_deg = std::nan("");
        failures += expect_error(
            "rise/set non-finite altitude",
            qizheng::western::rise_set_events(
                moon, qizheng::Body::Moon, kJd,
                kJd + 1.0, equator, bad_altitude));
        bad_altitude.rise_altitude_deg = 90.0;
        failures += expect_error(
            "rise/set altitude 90",
            qizheng::western::rise_set_events(
                moon, qizheng::Body::Moon, kJd,
                kJd + 1.0, equator, bad_altitude));
        bad_altitude.rise_altitude_deg = -90.0;
        failures += expect_error(
            "rise/set altitude -90",
            qizheng::western::rise_set_events(
                moon, qizheng::Body::Moon, kJd,
                kJd + 1.0, equator, bad_altitude));
        FixedBodyProvider failing = moon;
        failing.fail = true;
        failures += expect_error(
            "rise/set provider failure",
            qizheng::western::rise_set_events(
                failing, qizheng::Body::Moon, kJd,
                kJd + 1.0, equator));
    }

    {
        using qizheng::western::RiseSetEventKind;
        using qizheng::western::RiseSetWindowState;

        const qizheng::GeoLocation beijing{
            39.9042, 116.4074};
        constexpr double kEarthRadiusKm = 6378.14;
        const double window_start = kJd;
        const double window_end = kJd + 3.0;
        const auto check_body =
            [&](qizheng::Body body, bool moon_threshold,
                const char* label) {
            const auto result =
                qizheng::western::rise_set_events(
                    *ephemeris, body, window_start,
                    window_end, beijing);
            if (!result) {
                std::fprintf(
                    stderr, "rise/set JPL %s: %s\n", label,
                    result.error().c_str());
                ++failures;
                return;
            }
            std::array<int, 4> counts{};
            bool valid =
                result->body == body &&
                near(result->start_jd_tdb, window_start,
                     1e-12) &&
                near(result->end_jd_tdb, window_end,
                     1e-12) &&
                result->window_state ==
                    RiseSetWindowState::HasRiseOrSet;
            for (std::size_t index = 0;
                 index < result->events.size(); ++index) {
                const auto& event = result->events[index];
                if (index > 0) {
                    valid = valid &&
                        event.jd_tdb >
                            result->events[index - 1]
                                .jd_tdb;
                }
                for (std::size_t previous = 0;
                     previous < index; ++previous) {
                    if (result->events[previous].kind ==
                            event.kind &&
                        std::abs(
                            result->events[previous].jd_tdb -
                            event.jd_tdb) <= 1e-9) {
                        valid = false;
                    }
                }
                ++counts[static_cast<std::size_t>(event.kind)];
                const auto position = test_body_position(
                    *ephemeris, body, event.jd_tdb,
                    beijing);
                if (!position) {
                    valid = false;
                    continue;
                }
                if (event.kind ==
                        RiseSetEventKind::Rise ||
                    event.kind == RiseSetEventKind::Set) {
                    double threshold =
                        body == qizheng::Body::Sun
                            ? -0.8333
                            : -0.5667;
                    if (moon_threshold) {
                        if (!std::isfinite(
                                position->distance_km) ||
                            !(position->distance_km >
                              kEarthRadiusKm)) {
                            valid = false;
                            continue;
                        }
                        threshold =
                            0.7275 *
                                std::asin(
                                    kEarthRadiusKm /
                                    position->distance_km) *
                                180.0 / std::numbers::pi -
                            0.5667;
                    }
                    if (!near(position->altitude_deg,
                              threshold, 1e-5)) {
                        valid = false;
                    }
                } else if (event.kind ==
                           RiseSetEventKind::UpperTransit) {
                    if (std::abs(
                            position->hour_angle_deg) >
                        1e-5) {
                        valid = false;
                    }
                } else if (std::abs(std::remainder(
                               position->hour_angle_deg -
                                   180.0,
                               360.0)) > 1e-5) {
                    valid = false;
                }
            }
            valid = valid && counts[0] >= 2 &&
                    counts[1] >= 2 && counts[2] >= 2 &&
                    counts[3] >= 2;
            if (!valid) {
                std::fprintf(
                    stderr,
                    "rise/set JPL %s mismatch\n", label);
                ++failures;
            }
        };
        check_body(qizheng::Body::Moon, true, "Moon");
        check_body(qizheng::Body::Jupiter, false, "Jupiter");
        check_body(qizheng::Body::Sun, false, "Sun");

        const auto solar_day =
            qizheng::western::solar_day_times(
                *ephemeris, kJd, beijing);
        const auto sun_result =
            qizheng::western::rise_set_events(
                *ephemeris, qizheng::Body::Sun,
                kJd - 2.0, kJd + 3.0, beijing);
        if (!solar_day || !sun_result) {
            std::fprintf(
                stderr, "rise/set JPL solar day: %s\n",
                solar_day
                    ? sun_result.error().c_str()
                    : solar_day.error().c_str());
            ++failures;
        } else {
            const auto nearest =
                [&](RiseSetEventKind kind, double time) {
                    const qizheng::western::RiseSetEvent*
                        best = nullptr;
                    for (const auto& event :
                         sun_result->events) {
                        if (event.kind != kind) {
                            continue;
                        }
                        if (best == nullptr ||
                            std::abs(event.jd_tdb - time) <
                                std::abs(best->jd_tdb - time)) {
                            best = &event;
                        }
                    }
                    return best;
                };
            const auto sunrise = nearest(
                RiseSetEventKind::Rise,
                solar_day->sunrise_jd_tdb);
            const auto sunset = nearest(
                RiseSetEventKind::Set,
                solar_day->sunset_jd_tdb);
            const auto next_sunrise = nearest(
                RiseSetEventKind::Rise,
                solar_day->next_sunrise_jd_tdb);
            const auto noon = nearest(
                RiseSetEventKind::UpperTransit,
                solar_day->solar_noon_jd_tdb);
            const bool valid =
                solar_day->target_jd_tdb == kJd &&
                sunrise != nullptr && sunset != nullptr &&
                next_sunrise != nullptr && noon != nullptr &&
                near(sunrise->jd_tdb,
                     solar_day->sunrise_jd_tdb, 1e-6) &&
                near(sunset->jd_tdb,
                     solar_day->sunset_jd_tdb, 1e-6) &&
                near(next_sunrise->jd_tdb,
                     solar_day->next_sunrise_jd_tdb, 1e-6) &&
                near(noon->jd_tdb,
                     solar_day->solar_noon_jd_tdb, 1e-6);
            if (!valid) {
                std::puts(
                    "rise/set JPL sun consistency mismatch");
                ++failures;
            }
        }
    }

    {
        using qizheng::western::FixedStar;
        using qizheng::western::RiseSetEventKind;
        using qizheng::western::RiseSetOptions;
        using qizheng::western::RiseSetWindowState;

        const qizheng::GeoLocation beijing{
            39.9042, 116.4074};
        const double window_start = kJd;
        const double window_end = kJd + 3.0;
        const auto validate_events =
            [&](const auto& result, FixedStar star,
                double threshold, const char* label) {
                if (!result) {
                    std::fprintf(
                        stderr, "fixed star rise/set JPL %s: %s\n",
                        label, result.error().c_str());
                    ++failures;
                    return;
                }
                std::array<int, 4> counts{};
                bool valid =
                    result->star == star &&
                    near(result->start_jd_tdb,
                         window_start, 1e-12) &&
                    near(result->end_jd_tdb,
                         window_end, 1e-12) &&
                    result->window_state ==
                        RiseSetWindowState::HasRiseOrSet;
                const double delta_days = 1e-3;
                for (std::size_t index = 0;
                     valid && index < result->events.size();
                     ++index) {
                    const auto& event = result->events[index];
                    if (index > 0 &&
                        !(event.jd_tdb >
                          result->events[index - 1].jd_tdb)) {
                        valid = false;
                        break;
                    }
                    for (std::size_t previous = 0;
                         previous < index; ++previous) {
                        if (result->events[previous].kind ==
                                event.kind &&
                            std::abs(
                                result->events[previous].jd_tdb -
                                event.jd_tdb) <= 1e-9) {
                            valid = false;
                            break;
                        }
                    }
                    ++counts[static_cast<std::size_t>(
                        event.kind)];
                    const auto position =
                        test_star_position(
                            *ephemeris, star, event.jd_tdb,
                            beijing);
                    if (!position) {
                        valid = false;
                        break;
                    }
                    if (event.kind ==
                            RiseSetEventKind::Rise ||
                        event.kind ==
                            RiseSetEventKind::Set) {
                        if (!near(position->altitude_deg,
                                  threshold, 1e-5)) {
                            valid = false;
                        }
                        const auto before =
                            test_star_position(
                                *ephemeris, star,
                                event.jd_tdb - delta_days,
                                beijing);
                        const auto after =
                            test_star_position(
                                *ephemeris, star,
                                event.jd_tdb + delta_days,
                                beijing);
                        if (!before || !after) {
                            valid = false;
                        } else if (event.kind ==
                                   RiseSetEventKind::Rise) {
                            valid = valid &&
                                before->altitude_deg <
                                    threshold &&
                                after->altitude_deg >
                                    threshold;
                        } else {
                            valid = valid &&
                                before->altitude_deg >
                                    threshold &&
                                after->altitude_deg <
                                    threshold;
                        }
                    } else if (event.kind ==
                               RiseSetEventKind::UpperTransit) {
                        if (std::abs(
                                position->hour_angle_deg) >
                            1e-5) {
                            valid = false;
                        }
                    } else if (std::abs(std::remainder(
                                       position->hour_angle_deg -
                                           180.0,
                                       360.0)) > 1e-5) {
                        valid = false;
                    }
                }
                valid = valid && counts[0] >= 2 &&
                        counts[1] >= 2 &&
                        counts[2] >= 2 &&
                        counts[3] >= 2;
                if (!valid) {
                    std::fprintf(
                        stderr,
                        "fixed star rise/set JPL %s mismatch\n",
                        label);
                    ++failures;
                }
            };

        constexpr double kDefaultStarThreshold = -0.5667;
        const auto sirius =
            qizheng::western::fixed_star_rise_set_events(
                *ephemeris, FixedStar::Sirius,
                window_start, window_end, beijing);
        validate_events(
            sirius, FixedStar::Sirius,
            kDefaultStarThreshold, "Sirius");
        RiseSetOptions custom_threshold;
        custom_threshold.rise_altitude_deg = 10.0;
        const auto sirius_ten =
            qizheng::western::fixed_star_rise_set_events(
                *ephemeris, FixedStar::Sirius,
                window_start, window_end, beijing,
                custom_threshold);
        validate_events(
            sirius_ten, FixedStar::Sirius, 10.0,
            "Sirius 10deg");

        const auto check_circumpolar =
            [&](FixedStar star,
                RiseSetWindowState expected,
                const char* label) {
                const auto result =
                    qizheng::western::fixed_star_rise_set_events(
                        *ephemeris, star, window_start,
                        window_end, beijing);
                if (!result) {
                    std::fprintf(
                        stderr,
                        "fixed star rise/set JPL %s: %s\n",
                        label, result.error().c_str());
                    ++failures;
                    return;
                }
                bool has_rise_or_set = false;
                bool has_transit = false;
                for (const auto& event : result->events) {
                    if (event.kind ==
                            RiseSetEventKind::Rise ||
                        event.kind ==
                            RiseSetEventKind::Set) {
                        has_rise_or_set = true;
                    } else {
                        has_transit = true;
                    }
                }
                if (result->star != star ||
                    result->window_state != expected ||
                    has_rise_or_set || !has_transit) {
                    std::fprintf(
                        stderr,
                        "fixed star rise/set JPL %s state mismatch\n",
                        label);
                    ++failures;
                }
            };
        check_circumpolar(
            FixedStar::Polaris,
            RiseSetWindowState::AboveThresholdThroughout,
            "Polaris");
        check_circumpolar(
            FixedStar::Achernar,
            RiseSetWindowState::BelowThresholdThroughout,
            "Achernar");

        const FixedStar invalid_star =
            static_cast<FixedStar>(
                qizheng::western::kFixedStarCount);
        failures += expect_error(
            "fixed star rise/set invalid star",
            qizheng::western::fixed_star_rise_set_events(
                *ephemeris, invalid_star, window_start,
                window_end, beijing));
        failures += expect_error(
            "fixed star rise/set non-finite start",
            qizheng::western::fixed_star_rise_set_events(
                *ephemeris, FixedStar::Sirius, std::nan(""),
                window_end, beijing));
        failures += expect_error(
            "fixed star rise/set non-finite end",
            qizheng::western::fixed_star_rise_set_events(
                *ephemeris, FixedStar::Sirius, window_start,
                std::nan(""), beijing));
        failures += expect_error(
            "fixed star rise/set reversed window",
            qizheng::western::fixed_star_rise_set_events(
                *ephemeris, FixedStar::Sirius, window_end,
                window_start, beijing));
        failures += expect_error(
            "fixed star rise/set empty window",
            qizheng::western::fixed_star_rise_set_events(
                *ephemeris, FixedStar::Sirius, window_start,
                window_start, beijing));
        failures += expect_error(
            "fixed star rise/set long window",
            qizheng::western::fixed_star_rise_set_events(
                *ephemeris, FixedStar::Sirius, window_start,
                window_start + 33.0, beijing));
        failures += expect_error(
            "fixed star rise/set invalid latitude",
            qizheng::western::fixed_star_rise_set_events(
                *ephemeris, FixedStar::Sirius, window_start,
                window_end,
                qizheng::GeoLocation{90.0, 0.0}));
        failures += expect_error(
            "fixed star rise/set non-finite longitude",
            qizheng::western::fixed_star_rise_set_events(
                *ephemeris, FixedStar::Sirius, window_start,
                window_end,
                qizheng::GeoLocation{0.0, std::nan("")}));
        RiseSetOptions bad_altitude;
        bad_altitude.rise_altitude_deg = std::nan("");
        failures += expect_error(
            "fixed star rise/set non-finite altitude",
            qizheng::western::fixed_star_rise_set_events(
                *ephemeris, FixedStar::Sirius, window_start,
                window_end, beijing, bad_altitude));
        bad_altitude.rise_altitude_deg = 90.0;
        failures += expect_error(
            "fixed star rise/set altitude 90",
            qizheng::western::fixed_star_rise_set_events(
                *ephemeris, FixedStar::Sirius, window_start,
                window_end, beijing, bad_altitude));
        bad_altitude.rise_altitude_deg = -90.0;
        failures += expect_error(
            "fixed star rise/set altitude -90",
            qizheng::western::fixed_star_rise_set_events(
                *ephemeris, FixedStar::Sirius, window_start,
                window_end, beijing, bad_altitude));
        LinearSunProvider failing_star_provider;
        failing_star_provider.fail_sun = true;
        failures += expect_error(
            "fixed star rise/set provider failure",
            qizheng::western::fixed_star_rise_set_events(
                failing_star_provider, FixedStar::Sirius,
                window_start, window_end, beijing));
    }

    {
        const auto western_tt = qizheng::tt_jd_from_tdb(kJd);
        const auto western_ut1 = qizheng::ut1_jd_from_tdb(kJd);
        if (!western_tt || !western_ut1) {
            std::puts("relocation JPL time conversion failed");
            ++failures;
        } else {
            const qizheng::GeoLocation beijing{
                39.9042, 116.4074};
            const qizheng::GeoLocation new_york{
                40.7128, -74.0060};
            const qizheng::western::ChartRequest natal_request{
                kJd, *western_ut1, *western_tt, beijing};
            const auto natal = qizheng::western::build_chart(
                *ephemeris, natal_request);
            if (!natal) {
                std::fprintf(
                    stderr, "relocation JPL natal: %s\n",
                    natal.error().c_str());
                ++failures;
            } else {
                const auto relocated =
                    qizheng::western::build_relocation_chart(
                        *ephemeris, *natal, new_york);
                const auto direct =
                    qizheng::western::build_chart(
                        *ephemeris,
                        qizheng::western::ChartRequest{
                            kJd, *western_ut1, *western_tt,
                            new_york});
                if (!relocated || !direct) {
                    std::fprintf(
                        stderr, "relocation JPL: %s\n",
                        relocated ? direct.error().c_str()
                                  : relocated.error().c_str());
                    ++failures;
                } else {
                    bool valid =
                        relocated->request.jd_tdb ==
                            natal->request.jd_tdb &&
                        relocated->request.jd_ut1 ==
                            natal->request.jd_ut1 &&
                        relocated->request.jd_tt ==
                            natal->request.jd_tt &&
                        near(
                            relocated->request.location
                                .latitude_deg,
                            new_york.latitude_deg, 0.0) &&
                        near(
                            relocated->request.location
                                .longitude_deg,
                            new_york.longitude_deg, 0.0) &&
                        relocated->request.options
                                .house_system ==
                            natal->request.options
                                .house_system &&
                        near(
                            relocated->request.options
                                .aspect_orbs.sextile_deg,
                            natal->request.options
                                .aspect_orbs.sextile_deg,
                            0.0) &&
                        near(
                            relocated->angles.ascendant_deg,
                            direct->angles.ascendant_deg,
                            1e-12) &&
                        near(
                            relocated->angles.midheaven_deg,
                            direct->angles.midheaven_deg,
                            1e-12) &&
                        !near(
                            relocated->angles.ascendant_deg,
                            natal->angles.ascendant_deg,
                            1e-3);
                    for (std::size_t index = 0;
                         valid &&
                         index < qizheng::western::kBodyCount;
                         ++index) {
                        const auto& actual =
                            relocated->bodies[index];
                        const auto& original =
                            natal->bodies[index];
                        valid = valid &&
                            near(
                                actual.ecliptic.longitude_deg,
                                original.ecliptic.longitude_deg,
                                1e-12) &&
                            near(
                                actual.ecliptic.latitude_deg,
                                original.ecliptic.latitude_deg,
                                1e-12) &&
                            near(
                                actual.longitude_speed_deg_per_day,
                                original.longitude_speed_deg_per_day,
                                1e-12) &&
                            actual.house ==
                                direct->bodies[index].house;
                    }
                    for (std::size_t index = 0;
                         valid &&
                         index <
                             relocated->houses
                                 .cusp_longitudes_deg.size();
                         ++index) {
                        valid = valid &&
                            near(
                                relocated->houses
                                    .cusp_longitudes_deg[index],
                                direct->houses
                                    .cusp_longitudes_deg[index],
                                1e-12);
                    }
                    valid = valid &&
                        relocated->aspects.size() ==
                            natal->aspects.size();
                    for (std::size_t index = 0;
                         valid &&
                         index < natal->aspects.size();
                         ++index) {
                        const auto& actual =
                            relocated->aspects[index];
                        const auto& original =
                            natal->aspects[index];
                        valid = valid &&
                            actual.first == original.first &&
                            actual.second == original.second &&
                            actual.kind == original.kind &&
                            near(actual.exact_angle_deg,
                                 original.exact_angle_deg,
                                 1e-12) &&
                            near(actual.separation_deg,
                                 original.separation_deg,
                                 1e-12) &&
                            near(actual.orb_deg,
                                 original.orb_deg, 1e-12);
                    }
                    valid = valid &&
                        near(
                            natal->request.location.latitude_deg,
                            beijing.latitude_deg, 0.0) &&
                        near(
                            natal->request.location.longitude_deg,
                            beijing.longitude_deg, 0.0);
                    bool house_changed = false;
                    for (std::size_t index = 0;
                         index < qizheng::western::kBodyCount;
                         ++index) {
                        if (natal->bodies[index].house !=
                            relocated->bodies[index].house) {
                            house_changed = true;
                        }
                    }
                    valid = valid && house_changed;
                    if (!valid) {
                        std::puts(
                            "relocation chart JPL mismatch");
                        ++failures;
                    }
                }
                failures += expect_error(
                    "relocation JPL invalid latitude",
                    qizheng::western::build_relocation_chart(
                        *ephemeris, *natal,
                        qizheng::GeoLocation{90.0, 0.0}));
                failures += expect_error(
                    "relocation JPL polar Placidus",
                    qizheng::western::build_relocation_chart(
                        *ephemeris, *natal,
                        qizheng::GeoLocation{70.0, 0.0}));
            }
        }
    }

    {
        using qizheng::western::ChartOptions;
        using qizheng::western::DavisonBirth;
        using qizheng::western::DavisonOptions;

        FixedBodiesProvider davison_provider;
        const DavisonBirth first{
            2460889.0, qizheng::GeoLocation{39.9042, 116.4074}};
        const DavisonBirth second{
            2460920.4, qizheng::GeoLocation{40.7128, -74.0060}};
        DavisonOptions davison_options;
        davison_options.chart_options.house_system =
            qizheng::western::HouseSystem::Equal;
        davison_options.chart_options.aspect_orbs.sextile_deg =
            3.0;
        constexpr double kExpectedUt1 = 2460904.7;
        constexpr double kExpectedLatitude = 40.3085;
        constexpr double kExpectedLongitude = 201.2007;
        const auto expected_tt =
            qizheng::tt_jd_from_ut1(kExpectedUt1);
        const auto expected_tdb =
            qizheng::tdb_jd_from_ut1(kExpectedUt1);
        const auto davison =
            qizheng::western::build_davison_chart(
                davison_provider, first, second,
                davison_options);
        const auto direct =
            qizheng::western::build_chart(
                davison_provider,
                qizheng::western::ChartRequest{
                    expected_tdb ? *expected_tdb : 0.0,
                    kExpectedUt1,
                    expected_tt ? *expected_tt : 0.0,
                    qizheng::GeoLocation{
                        kExpectedLatitude,
                        kExpectedLongitude},
                    davison_options.chart_options});
        if (!expected_tt || !expected_tdb || !davison ||
            !direct) {
            std::fprintf(
                stderr, "davison chart stub: %s\n",
                !davison
                    ? davison.error().c_str()
                    : (!direct ? direct.error().c_str()
                               : "time conversion failed"));
            ++failures;
        } else {
            const auto swapped =
                qizheng::western::build_davison_chart(
                    davison_provider, second, first,
                    davison_options);
            bool valid =
                near(davison->request.jd_ut1, kExpectedUt1,
                     1e-12) &&
                near(davison->request.jd_tt, *expected_tt,
                     1e-12) &&
                near(davison->request.jd_tdb, *expected_tdb,
                     1e-12) &&
                near(davison->request.location.latitude_deg,
                     kExpectedLatitude, 1e-12) &&
                near(davison->request.location.longitude_deg,
                     kExpectedLongitude, 1e-12) &&
                davison->request.options.house_system ==
                    qizheng::western::HouseSystem::Equal &&
                near(davison->request.options.aspect_orbs
                         .sextile_deg,
                     3.0, 0.0) &&
                same_western_chart(*davison, *direct) &&
                swapped &&
                same_western_chart(*davison, *swapped);
            if (!valid) {
                std::puts("davison chart stub mismatch");
                ++failures;
            }
        }

        const auto make_natal =
            [&](const DavisonBirth& birth)
            -> std::expected<qizheng::western::Chart,
                             std::string> {
            const auto tt =
                qizheng::tt_jd_from_ut1(birth.jd_ut1);
            if (!tt) {
                return std::unexpected(tt.error());
            }
            const auto tdb =
                qizheng::tdb_jd_from_ut1(birth.jd_ut1);
            if (!tdb) {
                return std::unexpected(tdb.error());
            }
            return qizheng::western::build_chart(
                davison_provider,
                qizheng::western::ChartRequest{
                    *tdb, birth.jd_ut1, *tt,
                    birth.location,
                    davison_options.chart_options});
        };
        const auto natal_first = make_natal(first);
        const auto natal_second = make_natal(second);
        if (!natal_first || !natal_second || !davison) {
            std::puts("marks chart stub natal setup failed");
            ++failures;
        } else {
            const auto marks_first =
                qizheng::western::build_marks_chart(
                    davison_provider, *natal_first,
                    *davison, davison_options);
            const auto marks_second =
                qizheng::western::build_marks_chart(
                    davison_provider, *natal_second,
                    *davison, davison_options);
            constexpr double kMarksFirstUt1 =
                2460896.85;
            constexpr double kMarksSecondUt1 =
                2460912.55;
            constexpr double kMarksFirstLatitude =
                40.10635;
            constexpr double kMarksFirstLongitude =
                158.80405;
            constexpr double kMarksSecondLatitude =
                40.51065;
            constexpr double kMarksSecondLongitude =
                243.59735;
            const auto marks_first_tt =
                qizheng::tt_jd_from_ut1(kMarksFirstUt1);
            const auto marks_first_tdb =
                qizheng::tdb_jd_from_ut1(kMarksFirstUt1);
            const auto marks_second_tt =
                qizheng::tt_jd_from_ut1(kMarksSecondUt1);
            const auto marks_second_tdb =
                qizheng::tdb_jd_from_ut1(kMarksSecondUt1);
            if (!marks_first || !marks_second ||
                !marks_first_tt || !marks_first_tdb ||
                !marks_second_tt || !marks_second_tdb) {
                std::fprintf(
                    stderr, "marks chart stub: %s\n",
                    !marks_first
                        ? marks_first.error().c_str()
                        : (!marks_second
                               ? marks_second.error().c_str()
                               : "time conversion failed"));
                ++failures;
            } else {
                const auto marks_first_direct =
                    qizheng::western::build_chart(
                        davison_provider,
                        qizheng::western::ChartRequest{
                            *marks_first_tdb,
                            kMarksFirstUt1,
                            *marks_first_tt,
                            qizheng::GeoLocation{
                                kMarksFirstLatitude,
                                kMarksFirstLongitude},
                            davison_options.chart_options});
                const auto marks_second_direct =
                    qizheng::western::build_chart(
                        davison_provider,
                        qizheng::western::ChartRequest{
                            *marks_second_tdb,
                            kMarksSecondUt1,
                            *marks_second_tt,
                            qizheng::GeoLocation{
                                kMarksSecondLatitude,
                                kMarksSecondLongitude},
                            davison_options.chart_options});
                bool valid =
                    near(marks_first->request.jd_ut1,
                         0.75 * first.jd_ut1 +
                             0.25 * second.jd_ut1,
                         1e-12) &&
                    near(marks_second->request.jd_ut1,
                         0.25 * first.jd_ut1 +
                             0.75 * second.jd_ut1,
                         1e-12) &&
                    near(marks_first->request.jd_ut1,
                         kMarksFirstUt1, 1e-12) &&
                    near(marks_second->request.jd_ut1,
                         kMarksSecondUt1, 1e-12) &&
                    near(marks_first->request.jd_tt,
                         *marks_first_tt, 1e-12) &&
                    near(marks_second->request.jd_tt,
                         *marks_second_tt, 1e-12) &&
                    near(marks_first->request.jd_tdb,
                         *marks_first_tdb, 1e-12) &&
                    near(marks_second->request.jd_tdb,
                         *marks_second_tdb, 1e-12) &&
                    near(marks_first->request.location
                             .latitude_deg,
                         kMarksFirstLatitude, 1e-12) &&
                    near(marks_first->request.location
                             .longitude_deg,
                         kMarksFirstLongitude, 1e-12) &&
                    near(marks_second->request.location
                             .latitude_deg,
                         kMarksSecondLatitude, 1e-12) &&
                    near(marks_second->request.location
                             .longitude_deg,
                         kMarksSecondLongitude, 1e-12) &&
                    marks_first->request.options
                            .house_system ==
                        qizheng::western::HouseSystem::Equal &&
                    marks_second->request.options
                            .house_system ==
                        qizheng::western::HouseSystem::Equal &&
                    near(marks_first->request.options
                             .aspect_orbs.sextile_deg,
                         3.0, 0.0) &&
                    near(marks_second->request.options
                             .aspect_orbs.sextile_deg,
                         3.0, 0.0) &&
                    marks_first_direct &&
                    marks_second_direct &&
                    same_western_chart(
                        *marks_first,
                        *marks_first_direct) &&
                    same_western_chart(
                        *marks_second,
                        *marks_second_direct);
                if (!valid) {
                    std::puts(
                        "marks chart stub mismatch");
                    ++failures;
                }
                auto relaxed_natal = *natal_first;
                relaxed_natal.request.jd_tdb =
                    std::nan("");
                relaxed_natal.request.jd_tt =
                    std::nan("");
                const auto relaxed_marks_natal =
                    qizheng::western::build_marks_chart(
                        davison_provider,
                        relaxed_natal, *davison,
                        davison_options);
                auto relaxed_relationship = *davison;
                relaxed_relationship.request.jd_tdb =
                    std::nan("");
                relaxed_relationship.request.jd_tt =
                    std::nan("");
                const auto relaxed_marks_relationship =
                    qizheng::western::build_marks_chart(
                        davison_provider, *natal_first,
                        relaxed_relationship,
                        davison_options);
                if (!relaxed_marks_natal ||
                    !relaxed_marks_relationship ||
                    !same_western_chart(
                        *marks_first,
                        *relaxed_marks_natal) ||
                    !same_western_chart(
                        *marks_first,
                        *relaxed_marks_relationship)) {
                    std::puts(
                        "marks chart input time leakage");
                    ++failures;
                }
                auto bad_natal_time = *natal_first;
                bad_natal_time.request.jd_ut1 =
                    std::nan("");
                failures += expect_error(
                    "marks chart non-finite natal time",
                    qizheng::western::build_marks_chart(
                        davison_provider,
                        bad_natal_time, *davison));
                auto bad_relationship_time = *davison;
                bad_relationship_time.request.jd_ut1 =
                    std::nan("");
                failures += expect_error(
                    "marks chart non-finite relationship time",
                    qizheng::western::build_marks_chart(
                        davison_provider, *natal_first,
                        bad_relationship_time));
                auto bad_natal_latitude = *natal_first;
                bad_natal_latitude.request.location
                    .latitude_deg = 90.0;
                failures += expect_error(
                    "marks chart invalid natal latitude",
                    qizheng::western::build_marks_chart(
                        davison_provider,
                        bad_natal_latitude, *davison));
                auto bad_relationship_longitude =
                    *davison;
                bad_relationship_longitude.request
                    .location.longitude_deg =
                    std::nan("");
                failures += expect_error(
                    "marks chart invalid relationship longitude",
                    qizheng::western::build_marks_chart(
                        davison_provider, *natal_first,
                        bad_relationship_longitude));
                FixedBodiesProvider failing_marks;
                failing_marks.fail = true;
                failures += expect_error(
                    "marks chart provider failure",
                    qizheng::western::build_marks_chart(
                        failing_marks, *natal_first,
                        *davison, davison_options));
                auto north_natal = *natal_first;
                north_natal.request.location
                    .latitude_deg = 60.0;
                auto north_relationship = *davison;
                north_relationship.request.location
                    .latitude_deg = 80.0;
                failures += expect_error(
                    "marks chart polar Placidus",
                    qizheng::western::build_marks_chart(
                        davison_provider, north_natal,
                        north_relationship));
            }
        }

        const DavisonBirth wrap_first{
            2460889.0, qizheng::GeoLocation{0.0, 350.0}};
        const DavisonBirth wrap_second{
            2460920.4, qizheng::GeoLocation{0.0, 10.0}};
        const auto wrapped =
            qizheng::western::build_davison_chart(
                davison_provider, wrap_first, wrap_second);
        const DavisonBirth tie_first{
            2460889.0, qizheng::GeoLocation{0.0, 0.0}};
        const DavisonBirth tie_second{
            2460920.4, qizheng::GeoLocation{0.0, 180.0}};
        const auto tied =
            qizheng::western::build_davison_chart(
                davison_provider, tie_first, tie_second);
        if (!wrapped || !tied ||
            !near(wrapped->request.location.longitude_deg,
                  0.0, 1e-12) ||
            !near(tied->request.location.longitude_deg,
                  90.0, 1e-12)) {
            std::puts(
                "davison chart longitude midpoint mismatch");
            ++failures;
        }

        auto bad_first = first;
        bad_first.jd_ut1 = std::nan("");
        failures += expect_error(
            "davison non-finite first time",
            qizheng::western::build_davison_chart(
                davison_provider, bad_first, second));
        auto bad_second = second;
        bad_second.jd_ut1 = std::nan("");
        failures += expect_error(
            "davison non-finite second time",
            qizheng::western::build_davison_chart(
                davison_provider, first, bad_second));
        auto bad_latitude = first;
        bad_latitude.location.latitude_deg = 90.0;
        failures += expect_error(
            "davison invalid latitude",
            qizheng::western::build_davison_chart(
                davison_provider, bad_latitude, second));
        auto bad_longitude = second;
        bad_longitude.location.longitude_deg = std::nan("");
        failures += expect_error(
            "davison non-finite longitude",
            qizheng::western::build_davison_chart(
                davison_provider, first, bad_longitude));
        auto out_of_range = first;
        out_of_range.jd_ut1 = 0.0;
        failures += expect_error(
            "davison out-of-range time",
            qizheng::western::build_davison_chart(
                davison_provider, out_of_range, second));
        FixedBodiesProvider failing_provider;
        failing_provider.fail = true;
        failures += expect_error(
            "davison provider failure",
            qizheng::western::build_davison_chart(
                failing_provider, first, second));
        const DavisonBirth north_first{
            2460889.0, qizheng::GeoLocation{60.0, 0.0}};
        const DavisonBirth north_second{
            2460920.4, qizheng::GeoLocation{80.0, 0.0}};
        failures += expect_error(
            "davison polar Placidus",
            qizheng::western::build_davison_chart(
                davison_provider, north_first, north_second));
    }

    {
        using qizheng::western::DavisonBirth;
        using qizheng::western::DavisonOptions;

        const DavisonBirth first{
            2460889.0, qizheng::GeoLocation{39.9042, 116.4074}};
        const DavisonBirth second{
            2461889.0, qizheng::GeoLocation{40.7128, -74.0060}};
        DavisonOptions davison_options;
        davison_options.chart_options.house_system =
            qizheng::western::HouseSystem::Equal;
        davison_options.chart_options.aspect_orbs.sextile_deg =
            3.0;
        constexpr double kExpectedUt1 = 2461389.0;
        constexpr double kExpectedLatitude = 40.3085;
        constexpr double kExpectedLongitude = 201.2007;
        const auto expected_tt =
            qizheng::tt_jd_from_ut1(kExpectedUt1);
        const auto expected_tdb =
            qizheng::tdb_jd_from_ut1(kExpectedUt1);
        const auto davison =
            qizheng::western::build_davison_chart(
                *ephemeris, first, second, davison_options);
        const auto direct =
            qizheng::western::build_chart(
                *ephemeris,
                qizheng::western::ChartRequest{
                    expected_tdb ? *expected_tdb : 0.0,
                    kExpectedUt1,
                    expected_tt ? *expected_tt : 0.0,
                    qizheng::GeoLocation{
                        kExpectedLatitude,
                        kExpectedLongitude},
                    davison_options.chart_options});
        if (!expected_tt || !expected_tdb || !davison ||
            !direct) {
            std::fprintf(
                stderr, "davison chart JPL: %s\n",
                !davison
                    ? davison.error().c_str()
                    : (!direct ? direct.error().c_str()
                               : "time conversion failed"));
            ++failures;
        } else {
            const auto sun =
                ephemeris->apparent_geocentric_ecliptic(
                    qizheng::Body::Sun,
                    davison->request.jd_tdb);
            const bool valid =
                near(davison->request.jd_ut1, kExpectedUt1,
                     1e-12) &&
                near(davison->request.jd_tt, *expected_tt,
                     1e-12) &&
                near(davison->request.jd_tdb, *expected_tdb,
                     1e-12) &&
                near(davison->request.location.latitude_deg,
                     kExpectedLatitude, 1e-12) &&
                near(davison->request.location.longitude_deg,
                     kExpectedLongitude, 1e-12) &&
                davison->request.options.house_system ==
                    qizheng::western::HouseSystem::Equal &&
                near(davison->request.options.aspect_orbs
                         .sextile_deg,
                     3.0, 0.0) &&
                same_western_chart(*davison, *direct) &&
                sun &&
                near(davison->bodies[0].ecliptic.longitude_deg,
                     sun->longitude_deg, 1e-9);
            if (!valid) {
                std::puts("davison chart JPL mismatch");
                ++failures;
            }
        }

        if (davison) {
            const auto make_natal =
                [&](double ut1_jd,
                    const qizheng::GeoLocation& location)
                -> std::expected<
                    qizheng::western::Chart,
                    std::string> {
                const auto tt =
                    qizheng::tt_jd_from_ut1(ut1_jd);
                if (!tt) {
                    return std::unexpected(tt.error());
                }
                const auto tdb =
                    qizheng::tdb_jd_from_ut1(ut1_jd);
                if (!tdb) {
                    return std::unexpected(tdb.error());
                }
                return qizheng::western::build_chart(
                    *ephemeris,
                    qizheng::western::ChartRequest{
                        *tdb, ut1_jd, *tt, location,
                        davison_options.chart_options});
            };
            const auto natal_first = make_natal(
                first.jd_ut1, first.location);
            const auto natal_second = make_natal(
                second.jd_ut1, second.location);
            if (!natal_first || !natal_second) {
                std::fprintf(
                    stderr, "marks chart JPL natal: %s\n",
                    !natal_first
                        ? natal_first.error().c_str()
                        : natal_second.error().c_str());
                ++failures;
            } else {
                const auto marks_first =
                    qizheng::western::build_marks_chart(
                        *ephemeris, *natal_first,
                        *davison, davison_options);
                const auto marks_second =
                    qizheng::western::build_marks_chart(
                        *ephemeris, *natal_second,
                        *davison, davison_options);
                constexpr double kMarksFirstUt1 =
                    2461139.0;
                constexpr double kMarksSecondUt1 =
                    2461639.0;
                constexpr double kMarksFirstLatitude =
                    40.10635;
                constexpr double kMarksFirstLongitude =
                    158.80405;
                constexpr double kMarksSecondLatitude =
                    40.51065;
                constexpr double kMarksSecondLongitude =
                    243.59735;
                const auto marks_first_tt =
                    qizheng::tt_jd_from_ut1(kMarksFirstUt1);
                const auto marks_first_tdb =
                    qizheng::tdb_jd_from_ut1(kMarksFirstUt1);
                const auto marks_second_tt =
                    qizheng::tt_jd_from_ut1(kMarksSecondUt1);
                const auto marks_second_tdb =
                    qizheng::tdb_jd_from_ut1(kMarksSecondUt1);
                if (!marks_first || !marks_second ||
                    !marks_first_tt || !marks_first_tdb ||
                    !marks_second_tt || !marks_second_tdb) {
                    std::fprintf(
                        stderr, "marks chart JPL: %s\n",
                        !marks_first
                            ? marks_first.error().c_str()
                            : (!marks_second
                                   ? marks_second.error().c_str()
                                   : "time conversion failed"));
                    ++failures;
                } else {
                    const auto marks_first_direct =
                        qizheng::western::build_chart(
                            *ephemeris,
                            qizheng::western::ChartRequest{
                                *marks_first_tdb,
                                kMarksFirstUt1,
                                *marks_first_tt,
                                qizheng::GeoLocation{
                                    kMarksFirstLatitude,
                                    kMarksFirstLongitude},
                                davison_options.chart_options});
                    const auto marks_second_direct =
                        qizheng::western::build_chart(
                            *ephemeris,
                            qizheng::western::ChartRequest{
                                *marks_second_tdb,
                                kMarksSecondUt1,
                                *marks_second_tt,
                                qizheng::GeoLocation{
                                    kMarksSecondLatitude,
                                    kMarksSecondLongitude},
                                davison_options.chart_options});
                    const bool valid =
                        near(marks_first->request.jd_ut1,
                             0.75 * first.jd_ut1 +
                                 0.25 * second.jd_ut1,
                             1e-12) &&
                        near(marks_second->request.jd_ut1,
                             0.25 * first.jd_ut1 +
                                 0.75 * second.jd_ut1,
                             1e-12) &&
                        near(marks_first->request.jd_ut1,
                             kMarksFirstUt1, 1e-12) &&
                        near(marks_second->request.jd_ut1,
                             kMarksSecondUt1, 1e-12) &&
                        near(marks_first->request.jd_tt,
                             *marks_first_tt, 1e-12) &&
                        near(marks_second->request.jd_tt,
                             *marks_second_tt, 1e-12) &&
                        near(marks_first->request.jd_tdb,
                             *marks_first_tdb, 1e-12) &&
                        near(marks_second->request.jd_tdb,
                             *marks_second_tdb, 1e-12) &&
                        near(marks_first->request.location
                                 .latitude_deg,
                             kMarksFirstLatitude, 1e-12) &&
                        near(marks_first->request.location
                                 .longitude_deg,
                             kMarksFirstLongitude, 1e-12) &&
                        near(marks_second->request.location
                                 .latitude_deg,
                             kMarksSecondLatitude, 1e-12) &&
                        near(marks_second->request.location
                                 .longitude_deg,
                             kMarksSecondLongitude, 1e-12) &&
                        marks_first->request.options
                                .house_system ==
                            qizheng::western::
                                HouseSystem::Equal &&
                        marks_second->request.options
                                .house_system ==
                            qizheng::western::
                                HouseSystem::Equal &&
                        near(marks_first->request.options
                                 .aspect_orbs.sextile_deg,
                             3.0, 0.0) &&
                        near(marks_second->request.options
                                 .aspect_orbs.sextile_deg,
                             3.0, 0.0) &&
                        marks_first_direct &&
                        marks_second_direct &&
                        same_western_chart(
                            *marks_first,
                            *marks_first_direct) &&
                        same_western_chart(
                            *marks_second,
                            *marks_second_direct);
                    if (!valid) {
                        std::puts(
                            "marks chart JPL mismatch");
                        ++failures;
                    }
                }
            }
        }
    }

    {
        const auto special_tt =
            qizheng::tt_jd_from_tdb(kJd);
        const auto special_ut1 =
            qizheng::ut1_jd_from_tdb(kJd);
        if (!special_tt || !special_ut1) {
            std::puts(
                "special degree time conversion failed");
            ++failures;
        } else {
            const auto special_natal =
                qizheng::western::build_chart(
                    *ephemeris,
                    qizheng::western::ChartRequest{
                        kJd, *special_ut1, *special_tt,
                        qizheng::GeoLocation{
                            39.9042, 116.4074}});
            if (!special_natal) {
                std::fprintf(
                    stderr, "special degree natal: %s\n",
                    special_natal.error().c_str());
                ++failures;
            } else {
                const auto positions =
                    qizheng::western::
                        special_degree_positions(
                            *special_natal);
                if (!positions) {
                    std::fprintf(
                        stderr,
                        "special degree positions JPL: %s\n",
                        positions.error().c_str());
                    ++failures;
                } else {
                    constexpr std::array<qizheng::Body, 10>
                        kBodies = {
                            qizheng::Body::Sun,
                            qizheng::Body::Moon,
                            qizheng::Body::Mercury,
                            qizheng::Body::Venus,
                            qizheng::Body::Mars,
                            qizheng::Body::Jupiter,
                            qizheng::Body::Saturn,
                            qizheng::Body::Uranus,
                            qizheng::Body::Neptune,
                            qizheng::Body::Pluto,
                        };
                    std::array<double,
                               qizheng::western::
                                   kChartPointCount>
                        longitudes{};
                    bool all_bodies = true;
                    for (std::size_t index = 0;
                         index < kBodies.size();
                         ++index) {
                        const auto found = std::find_if(
                            special_natal->bodies.begin(),
                            special_natal->bodies.end(),
                            [&](const qizheng::western::
                                    BodyPosition& position) {
                                return position.body ==
                                       kBodies[index];
                            });
                        if (found ==
                            special_natal->bodies.end()) {
                            all_bodies = false;
                            break;
                        }
                        longitudes[index] =
                            found->ecliptic.longitude_deg;
                    }
                    longitudes[10] =
                        special_natal->angles
                            .ascendant_deg;
                    longitudes[11] =
                        special_natal->angles
                            .midheaven_deg;
                    if (!all_bodies) {
                        std::puts(
                            "special degree natal bodies missing");
                        ++failures;
                    } else {
                        for (std::size_t index = 0;
                             index < longitudes.size();
                             ++index) {
                            const auto expected =
                                qizheng::western::
                                    special_degree_at(
                                        longitudes[index]);
                            const auto& position =
                                positions->positions[index];
                            if (!expected ||
                                position.point !=
                                    static_cast<qizheng::western::
                                                    ChartPoint>(
                                        index) ||
                                !near(
                                    position.info.longitude_deg,
                                    expected->longitude_deg,
                                    1e-12) ||
                                position.info.zodiac.sign !=
                                    expected->zodiac.sign ||
                                position.info.degree_index !=
                                    expected->degree_index ||
                                !near(
                                    position.info.zodiac
                                        .degree_in_sign,
                                    expected->zodiac
                                        .degree_in_sign,
                                    1e-12) ||
                                position.info.deep !=
                                    expected->deep ||
                                position.info.lame !=
                                    expected->lame ||
                                position.info
                                        .increasing_fortune !=
                                    expected->
                                        increasing_fortune) {
                                std::fprintf(
                                    stderr,
                                    "special degree JPL position %zu mismatch\n",
                                    index);
                                ++failures;
                            }
                        }
                    }
                }
            }
        }
    }

    {
        constexpr double kRayJd = 2461001.5;
        const auto ray_tt =
            qizheng::tt_jd_from_tdb(kRayJd);
        const auto ray_ut1 =
            qizheng::ut1_jd_from_tdb(kRayJd);
        if (!ray_tt || !ray_ut1) {
            std::puts(
                "ray besiegement time conversion failed");
            ++failures;
        } else {
            const auto ray_natal =
                qizheng::western::build_chart(
                    *ephemeris,
                    qizheng::western::ChartRequest{
                        kRayJd, *ray_ut1, *ray_tt,
                        qizheng::GeoLocation{
                            39.9042, 116.4074}});
            if (!ray_natal) {
                std::fprintf(
                    stderr, "ray besiegement natal: %s\n",
                    ray_natal.error().c_str());
                ++failures;
            } else {
                const auto actual =
                    qizheng::western::
                        ray_besiegements(*ray_natal);
                if (!actual) {
                    std::fprintf(
                        stderr,
                        "ray besiegements JPL: %s\n",
                        actual.error().c_str());
                    ++failures;
                } else {
                    constexpr std::array<
                        qizheng::Body, 7>
                        kClassical = {
                            qizheng::Body::Sun,
                            qizheng::Body::Moon,
                            qizheng::Body::Mercury,
                            qizheng::Body::Venus,
                            qizheng::Body::Mars,
                            qizheng::Body::Jupiter,
                            qizheng::Body::Saturn,
                        };
                    std::array<double, 7> longitudes{};
                    std::array<double, 7> speeds{};
                    bool complete = true;
                    for (std::size_t index = 0;
                         index < kClassical.size();
                         ++index) {
                        const auto found = std::find_if(
                            ray_natal->bodies.begin(),
                            ray_natal->bodies.end(),
                            [&](const qizheng::western::
                                    BodyPosition& position) {
                                return position.body ==
                                       kClassical[index];
                            });
                        if (found ==
                            ray_natal->bodies.end()) {
                            complete = false;
                            break;
                        }
                        longitudes[index] =
                            found->ecliptic.longitude_deg;
                        speeds[index] =
                            found->longitude_speed_deg_per_day;
                    }
                    if (!complete) {
                        std::puts(
                            "ray besiegement bodies missing");
                        ++failures;
                    } else {
                        enum class Direction {
                            Applying,
                            Separating,
                            Neither,
                        };
                        struct HardAspect {
                            qizheng::western::AspectKind
                                kind =
                                    qizheng::western::
                                        AspectKind::Conjunction;
                            double exact = 0.0;
                            double orb_limit = 0.0;
                        };
                        struct HardRelation {
                            qizheng::western::AspectKind
                                kind =
                                    qizheng::western::
                                        AspectKind::Conjunction;
                            double orb = 0.0;
                            Direction direction =
                                Direction::Neither;
                        };
                        constexpr std::array<HardAspect, 3>
                            kHard = {{
                                {qizheng::western::
                                     AspectKind::Conjunction,
                                 0.0, 8.0},
                                {qizheng::western::
                                     AspectKind::Square,
                                 90.0, 7.0},
                                {qizheng::western::
                                     AspectKind::Opposition,
                                 180.0, 8.0},
                            }};
                        const auto relation =
                            [&](std::size_t target,
                                std::size_t malefic)
                            -> std::optional<
                                HardRelation> {
                            const double separation =
                                std::abs(std::remainder(
                                    longitudes[target] -
                                        longitudes[malefic],
                                    360.0));
                            std::optional<HardAspect> best;
                            double best_orb = 0.0;
                            for (const auto& aspect :
                                 kHard) {
                                const double orb =
                                    std::abs(
                                        separation -
                                        aspect.exact);
                                if (orb <= aspect.orb_limit &&
                                    (!best ||
                                     orb < best_orb)) {
                                    best = aspect;
                                    best_orb = orb;
                                }
                            }
                            if (!best) {
                                return std::nullopt;
                            }
                            const double difference =
                                std::remainder(
                                    longitudes[target] -
                                        longitudes[malefic],
                                    360.0);
                            const double error =
                                separation - best->exact;
                            Direction direction =
                                Direction::Neither;
                            if (std::abs(error) > 1e-12) {
                                const double direction_sign =
                                    difference > 0.0
                                        ? 1.0
                                        : (difference < 0.0
                                               ? -1.0
                                               : 0.0);
                                const double rate =
                                    direction_sign *
                                    (speeds[target] -
                                     speeds[malefic]);
                                const double error_rate =
                                    (error > 0.0 ? 1.0
                                                 : -1.0) *
                                    rate;
                                if (error_rate < 0.0) {
                                    direction =
                                        Direction::Applying;
                                } else if (error_rate >
                                           0.0) {
                                    direction =
                                        Direction::Separating;
                                }
                            }
                            if (direction ==
                                Direction::Neither) {
                                return std::nullopt;
                            }
                            return HardRelation{
                                best->kind, best_orb,
                                direction};
                        };
                        struct ExpectedRay {
                            qizheng::Body target =
                                qizheng::Body::Sun;
                            qizheng::Body from =
                                qizheng::Body::Mars;
                            qizheng::Body to =
                                qizheng::Body::Saturn;
                            qizheng::western::AspectKind
                                from_kind =
                                    qizheng::western::
                                        AspectKind::Conjunction;
                            qizheng::western::AspectKind
                                to_kind =
                                    qizheng::western::
                                        AspectKind::Conjunction;
                            double from_orb = 0.0;
                            double to_orb = 0.0;
                        };
                        std::vector<ExpectedRay> expected;
                        for (std::size_t target = 0;
                             target < kClassical.size();
                             ++target) {
                            const qizheng::Body body =
                                kClassical[target];
                            if (body == qizheng::Body::Mars ||
                                body == qizheng::Body::Saturn) {
                                continue;
                            }
                            const auto mars =
                                relation(target, 4);
                            const auto saturn =
                                relation(target, 6);
                            if (!mars || !saturn) {
                                continue;
                            }
                            if (mars->direction ==
                                    Direction::Separating &&
                                saturn->direction ==
                                    Direction::Applying) {
                                expected.push_back(
                                    {body,
                                     qizheng::Body::Mars,
                                     qizheng::Body::Saturn,
                                     mars->kind,
                                     saturn->kind,
                                     mars->orb,
                                     saturn->orb});
                            } else if (
                                saturn->direction ==
                                    Direction::Separating &&
                                mars->direction ==
                                    Direction::Applying) {
                                expected.push_back(
                                    {body,
                                     qizheng::Body::Saturn,
                                     qizheng::Body::Mars,
                                     saturn->kind,
                                     mars->kind,
                                     saturn->orb,
                                     mars->orb});
                            }
                        }
                        if (expected.empty()) {
                            std::puts(
                                "ray besiegements JPL fixture has no events");
                            ++failures;
                        }
                        bool valid =
                            actual->size() ==
                            expected.size();
                        if (valid) {
                            for (std::size_t index = 0;
                                 index < expected.size();
                                 ++index) {
                                const auto& event =
                                    (*actual)[index];
                                const auto& want =
                                    expected[index];
                                if (event.target !=
                                        want.target ||
                                    event.separating_from !=
                                        want.from ||
                                    event.applying_to !=
                                        want.to ||
                                    event.separating_aspect !=
                                        want.from_kind ||
                                    event.applying_aspect !=
                                        want.to_kind ||
                                    !near(
                                        event
                                            .separating_orb_deg,
                                        want.from_orb,
                                        1e-9) ||
                                    !near(
                                        event
                                            .applying_orb_deg,
                                        want.to_orb,
                                        1e-9)) {
                                    valid = false;
                                    break;
                                }
                            }
                        }
                        if (!valid) {
                            std::puts(
                                "ray besiegements JPL mismatch");
                            ++failures;
                        }
                    }
                }
            }
        }
    }

    {
        using qizheng::western::FixedStar;
        const auto catalog =
            qizheng::western::fixed_star_catalog();
        bool catalog_ok =
            catalog.size() ==
                qizheng::western::kFixedStarCount &&
            catalog.size() == 60;
        std::array<bool, 10000> seen_hr{};
        for (std::size_t index = 0;
             index < catalog.size(); ++index) {
            const auto& entry = catalog[index];
            if (entry.star !=
                    static_cast<FixedStar>(index) ||
                entry.name.empty() ||
                entry.designation.empty() ||
                entry.hr_number == 0 ||
                entry.hr_number >= seen_hr.size() ||
                seen_hr[entry.hr_number] ||
                !(entry.ra_j2000_deg >= 0.0 &&
                  entry.ra_j2000_deg < 360.0) ||
                !(entry.dec_j2000_deg >= -90.0 &&
                  entry.dec_j2000_deg <= 90.0) ||
                !std::isfinite(
                    entry.pm_ra_arcsec_per_year) ||
                !std::isfinite(
                    entry.pm_dec_arcsec_per_year) ||
                !std::isfinite(
                    entry.visual_magnitude) ||
                qizheng::western::fixed_star_name(
                    entry.star) != entry.name ||
                qizheng::western::fixed_star_designation(
                    entry.star) != entry.designation) {
                catalog_ok = false;
            }
            if (entry.hr_number < seen_hr.size()) {
                seen_hr[entry.hr_number] = true;
            }
            if (index > 0 &&
                !(catalog[index - 1].name <
                  entry.name)) {
                catalog_ok = false;
            }
        }
        const auto& sirius =
            catalog[static_cast<std::size_t>(
                FixedStar::Sirius)];
        const auto& regulus =
            catalog[static_cast<std::size_t>(
                FixedStar::Regulus)];
        const auto& vega =
            catalog[static_cast<std::size_t>(
                FixedStar::Vega)];
        const auto& spica =
            catalog[static_cast<std::size_t>(
                FixedStar::Spica)];
        if (sirius.hr_number != 2491 ||
            !near(sirius.ra_j2000_deg, 101.2871,
                  1e-6) ||
            !near(sirius.dec_j2000_deg, -16.7161,
                  1e-6) ||
            !near(sirius.pm_ra_arcsec_per_year,
                  -0.553, 1e-6) ||
            !near(sirius.pm_dec_arcsec_per_year,
                  -1.205, 1e-6) ||
            !near(sirius.visual_magnitude, -1.46,
                  1e-6) ||
            sirius.designation != "Alp CMa" ||
            regulus.hr_number != 3982 ||
            !near(regulus.ra_j2000_deg, 152.0929,
                  1e-6) ||
            !near(regulus.dec_j2000_deg, 11.9672,
                  1e-6) ||
            vega.hr_number != 7001 ||
            !near(vega.ra_j2000_deg, 279.2346,
                  1e-6) ||
            !near(vega.dec_j2000_deg, 38.7836,
                  1e-6) ||
            spica.hr_number != 5056 ||
            !near(spica.ra_j2000_deg, 201.2983,
                  1e-6) ||
            !near(spica.dec_j2000_deg, -11.1614,
                  1e-6)) {
            catalog_ok = false;
        }
        if (!qizheng::western::fixed_star_name(
                 static_cast<FixedStar>(200))
                 .empty() ||
            !qizheng::western::fixed_star_designation(
                 static_cast<FixedStar>(200))
                 .empty()) {
            catalog_ok = false;
        }
        if (!catalog_ok) {
            std::puts("fixed star catalog mismatch");
            ++failures;
        }
    }
    {
        using qizheng::western::FixedStar;
        const auto check_star_position =
            [&](FixedStar star, double jd_tdb,
                double expected_lon,
                double expected_lat) {
                const auto position =
                    qizheng::western::
                        fixed_star_position(
                            *ephemeris, star, jd_tdb);
                if (!position ||
                    position->star != star ||
                    !std::isfinite(
                        position->right_ascension_deg) ||
                    !std::isfinite(
                        position->declination_deg) ||
                    !(position->ecliptic_longitude_deg >=
                          0.0 &&
                      position->ecliptic_longitude_deg <
                          360.0) ||
                    !(position->declination_deg >=
                          -90.0 &&
                      position->declination_deg <= 90.0) ||
                    !(position->ecliptic_latitude_deg >=
                          -90.0 &&
                      position->ecliptic_latitude_deg <=
                          90.0) ||
                    !near(
                        position->ecliptic_longitude_deg,
                        expected_lon, 0.03) ||
                    !near(
                        position->ecliptic_latitude_deg,
                        expected_lat, 0.02)) {
                    std::fprintf(
                        stderr,
                        "fixed star position mismatch at %.1f JD\n",
                        jd_tdb);
                    ++failures;
                }
            };
        check_star_position(FixedStar::Regulus,
                            2451545.0, 149.829, 0.465);
        check_star_position(FixedStar::Spica,
                            2451545.0, 203.836, -2.054);
        check_star_position(FixedStar::Aldebaran,
                            2451545.0, 69.790, -5.468);
        check_star_position(FixedStar::Antares,
                            2451545.0, 249.753, -4.570);
        check_star_position(FixedStar::Fomalhaut,
                            2451545.0, 333.853, -21.137);
        check_star_position(FixedStar::Regulus,
                            kJd, 150.190, 0.466);
        check_star_position(FixedStar::Spica,
                            kJd, 204.199, -2.056);
        check_star_position(FixedStar::Sirius,
                            kJd, 104.444, -39.608);
        check_star_position(FixedStar::Vega,
                            kJd, 285.672, 61.735);
        const auto regulus_j2000 =
            qizheng::western::fixed_star_position(
                *ephemeris, FixedStar::Regulus,
                2451545.0);
        if (!regulus_j2000 ||
            !near(
                regulus_j2000->right_ascension_deg,
                152.0929, 0.02) ||
            !near(regulus_j2000->declination_deg,
                  11.9672, 0.02)) {
            std::puts(
                "fixed star J2000 RA/Dec mismatch");
            ++failures;
        }
        failures += expect_error(
            "fixed star invalid enum",
            qizheng::western::fixed_star_position(
                *ephemeris,
                static_cast<FixedStar>(
                    qizheng::western::
                        kFixedStarCount),
                2451545.0));
        failures += expect_error(
            "fixed star non-finite jd",
            qizheng::western::fixed_star_position(
                *ephemeris, FixedStar::Regulus,
                std::nan("")));
        LinearSunProvider failing_star_provider;
        failures += expect_error(
            "fixed star provider failure",
            qizheng::western::fixed_star_position(
                failing_star_provider,
                FixedStar::Regulus, 2451545.0));
    }
    {
        using qizheng::Body;
        using qizheng::western::ChartPoint;
        using qizheng::western::FixedStar;
        using qizheng::western::FixedStarContact;
        const auto regulus =
            qizheng::western::fixed_star_position(
                *ephemeris, FixedStar::Regulus, kJd);
        const auto spica =
            qizheng::western::fixed_star_position(
                *ephemeris, FixedStar::Spica, kJd);
        if (!regulus || !spica) {
            std::puts(
                "fixed star contact fixture position failed");
            ++failures;
        } else {
            const qizheng::western::ChartRequest
                request{kJd, kJd, kJd,
                        qizheng::GeoLocation{0.0, 0.0}};
            qizheng::western::Chart chart{
                request,
                qizheng::EarthOrientation{},
                qizheng::western::Angles{},
                qizheng::western::HouseCusps{},
                {},
                {}};
            constexpr std::array<Body, 10> kBodies = {
                Body::Sun,     Body::Moon,   Body::Mercury,
                Body::Venus,   Body::Mars,   Body::Jupiter,
                Body::Saturn,  Body::Uranus, Body::Neptune,
                Body::Pluto,
            };
            const std::array<double, 10> body_lons = {
                regulus->ecliptic_longitude_deg + 0.5,
                regulus->ecliptic_longitude_deg + 1.5,
                spica->ecliptic_longitude_deg,
                spica->ecliptic_longitude_deg - 0.75,
                10.0,
                60.0,
                120.0,
                regulus->ecliptic_longitude_deg,
                200.0,
                250.0,
            };
            for (std::size_t index = 0;
                 index < kBodies.size(); ++index) {
                chart.bodies[index].body =
                    kBodies[index];
                chart.bodies[index].ecliptic
                    .longitude_deg =
                    body_lons[index];
                chart.bodies[index].ecliptic
                    .latitude_deg = 0.0;
            }
            chart.angles.ascendant_deg =
                regulus->ecliptic_longitude_deg;
            chart.angles.midheaven_deg =
                spica->ecliptic_longitude_deg;
            std::array<double,
                       qizheng::western::
                           kChartPointCount>
                point_lons{};
            for (std::size_t index = 0;
                 index < kBodies.size(); ++index) {
                point_lons[index] = body_lons[index];
            }
            point_lons[10] =
                chart.angles.ascendant_deg;
            point_lons[11] =
                chart.angles.midheaven_deg;
            bool positions_ok = true;
            const auto expected_contacts =
                [&](double orb_limit) {
                    std::vector<FixedStarContact>
                        expected;
                    for (std::size_t star_index = 0;
                         star_index <
                         qizheng::western::
                             kFixedStarCount;
                         ++star_index) {
                        const FixedStar star =
                            static_cast<FixedStar>(
                                star_index);
                        const auto position =
                            qizheng::western::
                                fixed_star_position(
                                    *ephemeris, star,
                                    kJd);
                        if (!position) {
                            positions_ok = false;
                            return expected;
                        }
                        for (std::size_t point_index = 0;
                             point_index <
                             point_lons.size();
                             ++point_index) {
                            const double orb =
                                std::abs(
                                    std::remainder(
                                        position
                                                ->ecliptic_longitude_deg -
                                            point_lons
                                                [point_index],
                                        360.0));
                            if (orb <= orb_limit) {
                                expected.push_back(
                                    FixedStarContact{
                                        star,
                                        static_cast<
                                            ChartPoint>(
                                            point_index),
                                        orb});
                            }
                        }
                    }
                    return expected;
                };
            const auto compare_contacts =
                [&](double orb_limit) {
                    const auto actual =
                        qizheng::western::
                            fixed_star_contacts(
                                *ephemeris, chart,
                                qizheng::western::
                                    FixedStarContactOptions{
                                        orb_limit});
                    const auto expected =
                        expected_contacts(orb_limit);
                    if (!positions_ok || !actual ||
                        actual->contacts.size() !=
                            expected.size() ||
                        !near(actual->allowed_orb_deg,
                              orb_limit, 0.0)) {
                        std::fprintf(
                            stderr,
                            "fixed star contacts mismatch at orb %.3f\n",
                            orb_limit);
                        ++failures;
                        return;
                    }
                    for (std::size_t index = 0;
                         index < expected.size();
                         ++index) {
                        const auto& got =
                            actual->contacts[index];
                        const auto& want =
                            expected[index];
                        if (got.star != want.star ||
                            got.point != want.point ||
                            !near(got.orb_deg,
                                  want.orb_deg,
                                  1e-12)) {
                            std::fprintf(
                                stderr,
                                "fixed star contact %zu mismatch\n",
                                index);
                            ++failures;
                            return;
                        }
                    }
                };
            compare_contacts(1.0);
            compare_contacts(2.0);
            compare_contacts(0.25);
            const auto contacts =
                qizheng::western::fixed_star_contacts(
                    *ephemeris, chart);
            const auto has_contact =
                [](const auto& result, FixedStar star,
                   ChartPoint point) {
                    if (!result) {
                        return false;
                    }
                    for (const auto& contact :
                         result->contacts) {
                        if (contact.star == star &&
                            contact.point == point) {
                            return true;
                        }
                    }
                    return false;
                };
            if (!has_contact(
                    contacts, FixedStar::Regulus,
                    ChartPoint::Sun) ||
                !has_contact(
                    contacts, FixedStar::Regulus,
                    ChartPoint::Uranus) ||
                !has_contact(
                    contacts, FixedStar::Regulus,
                    ChartPoint::Ascendant) ||
                has_contact(
                    contacts, FixedStar::Regulus,
                    ChartPoint::Moon) ||
                !has_contact(
                    contacts, FixedStar::Spica,
                    ChartPoint::Mercury) ||
                !has_contact(
                    contacts, FixedStar::Spica,
                    ChartPoint::Venus) ||
                !has_contact(
                    contacts, FixedStar::Spica,
                    ChartPoint::Midheaven)) {
                std::puts(
                    "fixed star contact fixture mismatch");
                ++failures;
            }
            qizheng::western::
                FixedStarContactOptions negative_orb;
            negative_orb.orb_deg = -1.0;
            failures += expect_error(
                "fixed star contacts negative orb",
                qizheng::western::
                    fixed_star_contacts(
                        *ephemeris, chart,
                        negative_orb));
            qizheng::western::
                FixedStarContactOptions nan_orb;
            nan_orb.orb_deg = std::nan("");
            failures += expect_error(
                "fixed star contacts non-finite orb",
                qizheng::western::
                    fixed_star_contacts(
                        *ephemeris, chart,
                        nan_orb));
            auto missing_body = chart;
            missing_body.bodies[0].body =
                Body::Earth;
            failures += expect_error(
                "fixed star contacts missing body",
                qizheng::western::
                    fixed_star_contacts(
                        *ephemeris, missing_body));
            auto non_finite_body = chart;
            non_finite_body.bodies[2].ecliptic
                .longitude_deg = std::nan("");
            failures += expect_error(
                "fixed star contacts non-finite body",
                qizheng::western::
                    fixed_star_contacts(
                        *ephemeris, non_finite_body));
            auto non_finite_angle = chart;
            non_finite_angle.angles.ascendant_deg =
                std::nan("");
            failures += expect_error(
                "fixed star contacts non-finite ascendant",
                qizheng::western::
                    fixed_star_contacts(
                        *ephemeris, non_finite_angle));
            auto non_finite_mc = chart;
            non_finite_mc.angles.midheaven_deg =
                std::nan("");
            failures += expect_error(
                "fixed star contacts non-finite midheaven",
                qizheng::western::
                    fixed_star_contacts(
                        *ephemeris, non_finite_mc));
            auto non_finite_time = chart;
            non_finite_time.request.jd_tdb =
                std::nan("");
            failures += expect_error(
                "fixed star contacts non-finite time",
                qizheng::western::
                    fixed_star_contacts(
                        *ephemeris, non_finite_time));
            LinearSunProvider
                failing_star_provider;
            failures += expect_error(
                "fixed star contacts provider failure",
                qizheng::western::
                    fixed_star_contacts(
                        failing_star_provider,
                        chart));
        }
    }

    {
        using qizheng::Body;
        using qizheng::western::AspectKind;
        using qizheng::western::AspectOrbs;
        using qizheng::western::ChartPoint;
        using qizheng::western::FixedStar;
        using qizheng::western::FixedStarAspect;
        using qizheng::western::FixedStarAspectOptions;
        const auto regulus =
            qizheng::western::fixed_star_position(
                *ephemeris, FixedStar::Regulus, kJd);
        if (!regulus) {
            std::puts(
                "fixed star aspect fixture position failed");
            ++failures;
        } else {
            const qizheng::western::ChartRequest
                request{kJd, kJd, kJd,
                        qizheng::GeoLocation{0.0, 0.0}};
            qizheng::western::Chart chart{
                request,
                qizheng::EarthOrientation{},
                qizheng::western::Angles{},
                qizheng::western::HouseCusps{},
                {},
                {}};
            constexpr std::array<Body, 10> kBodies = {
                Body::Sun,     Body::Moon,   Body::Mercury,
                Body::Venus,   Body::Mars,   Body::Jupiter,
                Body::Saturn,  Body::Uranus, Body::Neptune,
                Body::Pluto,
            };
            const double r =
                regulus->ecliptic_longitude_deg;
            const std::array<double, 10> body_lons = {
                r + 90.0,  r + 120.0, r + 60.0,
                r + 180.0, r,         r + 30.0,
                200.0,     250.0,     300.0,
                350.0,
            };
            for (std::size_t index = 0;
                 index < kBodies.size(); ++index) {
                chart.bodies[index].body =
                    kBodies[index];
                chart.bodies[index].ecliptic
                    .longitude_deg =
                    body_lons[index];
                chart.bodies[index].ecliptic
                    .latitude_deg = 0.0;
            }
            chart.angles.ascendant_deg = r + 45.0;
            chart.angles.midheaven_deg = r + 135.0;
            std::array<double,
                       qizheng::western::
                           kChartPointCount>
                point_lons{};
            for (std::size_t index = 0;
                 index < kBodies.size(); ++index) {
                point_lons[index] = body_lons[index];
            }
            point_lons[10] =
                chart.angles.ascendant_deg;
            point_lons[11] =
                chart.angles.midheaven_deg;

            constexpr std::array<
                std::pair<AspectKind, double>, 11>
                kAspectTable = {{
                    {AspectKind::Conjunction, 0.0},
                    {AspectKind::Sextile, 60.0},
                    {AspectKind::Square, 90.0},
                    {AspectKind::Trine, 120.0},
                    {AspectKind::Opposition, 180.0},
                    {AspectKind::SemiSextile, 30.0},
                    {AspectKind::SemiSquare, 45.0},
                    {AspectKind::Quintile, 72.0},
                    {AspectKind::Sesquiquadrate, 135.0},
                    {AspectKind::Biquintile, 144.0},
                    {AspectKind::Quincunx, 150.0},
                }};
            const auto orb_for =
                [](const AspectOrbs& orbs,
                   AspectKind kind) -> std::optional<double> {
                switch (kind) {
                    case AspectKind::Conjunction:
                        return orbs.conjunction_deg;
                    case AspectKind::Sextile:
                        return orbs.sextile_deg;
                    case AspectKind::Square:
                        return orbs.square_deg;
                    case AspectKind::Trine:
                        return orbs.trine_deg;
                    case AspectKind::Opposition:
                        return orbs.opposition_deg;
                    case AspectKind::SemiSextile:
                        return orbs.semi_sextile_deg;
                    case AspectKind::SemiSquare:
                        return orbs.semi_square_deg;
                    case AspectKind::Quintile:
                        return orbs.quintile_deg;
                    case AspectKind::Sesquiquadrate:
                        return orbs.sesquiquadrate_deg;
                    case AspectKind::Biquintile:
                        return orbs.biquintile_deg;
                    case AspectKind::Quincunx:
                        return orbs.quincunx_deg;
                }
                return std::nullopt;
            };
            bool positions_ok = true;
            const auto expected_aspects =
                [&](const AspectOrbs& orbs) {
                    std::vector<FixedStarAspect> expected;
                    for (std::size_t star_index = 0;
                         star_index <
                             qizheng::western::
                                 kFixedStarCount;
                         ++star_index) {
                        const FixedStar star =
                            static_cast<FixedStar>(
                                star_index);
                        const auto position =
                            qizheng::western::
                                fixed_star_position(
                                    *ephemeris, star,
                                    kJd);
                        if (!position) {
                            positions_ok = false;
                            return expected;
                        }
                        for (std::size_t point_index = 0;
                             point_index <
                                 point_lons.size();
                             ++point_index) {
                            const double separation =
                                std::abs(std::remainder(
                                    position
                                            ->ecliptic_longitude_deg -
                                        point_lons
                                            [point_index],
                                    360.0));
                            std::optional<
                                FixedStarAspect>
                                best;
                            for (const auto& [kind, exact] :
                                 kAspectTable) {
                                const auto limit =
                                    orb_for(orbs, kind);
                                if (!limit) {
                                    continue;
                                }
                                const double orb =
                                    std::abs(
                                        separation - exact);
                                if (orb <= *limit &&
                                    (!best ||
                                     orb <
                                         best->orb_deg)) {
                                    best =
                                        FixedStarAspect{
                                            star,
                                            static_cast<
                                                ChartPoint>(
                                                point_index),
                                            kind,
                                            exact,
                                            separation,
                                            orb};
                                }
                            }
                            if (best) {
                                expected.push_back(*best);
                            }
                        }
                    }
                    return expected;
                };
            const auto compare_aspects =
                [&](const FixedStarAspectOptions& options,
                    const char* label) {
                    const auto actual =
                        qizheng::western::
                            fixed_star_aspects(
                                *ephemeris, chart,
                                options);
                    const auto expected =
                        expected_aspects(
                            options.aspect_orbs);
                    if (!positions_ok || !actual ||
                        actual->aspects.size() !=
                            expected.size()) {
                        std::fprintf(
                            stderr,
                            "fixed star aspects %s count mismatch\n",
                            label);
                        ++failures;
                        return;
                    }
                    for (std::size_t index = 0;
                         index < expected.size();
                         ++index) {
                        const auto& got =
                            actual->aspects[index];
                        const auto& want =
                            expected[index];
                        if (got.star != want.star ||
                            got.point != want.point ||
                            got.kind != want.kind ||
                            !near(got.exact_angle_deg,
                                  want.exact_angle_deg,
                                  1e-12) ||
                            !near(got.separation_deg,
                                  want.separation_deg,
                                  1e-12) ||
                            !near(got.orb_deg,
                                  want.orb_deg,
                                  1e-12)) {
                            std::fprintf(
                                stderr,
                                "fixed star aspects %s item %zu mismatch\n",
                                label, index);
                            ++failures;
                            return;
                        }
                    }
                };
            compare_aspects(FixedStarAspectOptions{},
                            "default");
            FixedStarAspectOptions custom;
            custom.aspect_orbs.semi_sextile_deg = 1.0;
            custom.aspect_orbs.semi_square_deg = 1.0;
            custom.aspect_orbs.sesquiquadrate_deg = 1.0;
            compare_aspects(custom, "custom");
            const auto default_result =
                qizheng::western::fixed_star_aspects(
                    *ephemeris, chart);
            const auto custom_result =
                qizheng::western::fixed_star_aspects(
                    *ephemeris, chart, custom);
            const auto find_aspect =
                [](const auto& result, FixedStar star,
                   ChartPoint point)
                -> const FixedStarAspect* {
                if (!result) {
                    return nullptr;
                }
                for (const auto& aspect :
                     result->aspects) {
                    if (aspect.star == star &&
                        aspect.point == point) {
                        return &aspect;
                    }
                }
                return nullptr;
            };
            const auto check_aspect =
                [&](const auto& result, FixedStar star,
                    ChartPoint point, AspectKind kind,
                    double expected_orb) {
                    const auto* aspect =
                        find_aspect(result, star, point);
                    return aspect != nullptr &&
                           aspect->kind == kind &&
                           near(aspect->orb_deg,
                                expected_orb, 1e-9);
                };
            if (!check_aspect(
                    default_result, FixedStar::Regulus,
                    ChartPoint::Sun, AspectKind::Square,
                    0.0) ||
                !check_aspect(
                    default_result, FixedStar::Regulus,
                    ChartPoint::Moon,
                    AspectKind::Trine, 0.0) ||
                !check_aspect(
                    default_result, FixedStar::Regulus,
                    ChartPoint::Mercury,
                    AspectKind::Sextile, 0.0) ||
                !check_aspect(
                    default_result, FixedStar::Regulus,
                    ChartPoint::Venus,
                    AspectKind::Opposition, 0.0) ||
                !check_aspect(
                    default_result, FixedStar::Regulus,
                    ChartPoint::Mars,
                    AspectKind::Conjunction, 0.0) ||
                find_aspect(
                    default_result, FixedStar::Regulus,
                    ChartPoint::Jupiter) != nullptr ||
                find_aspect(
                    default_result, FixedStar::Regulus,
                    ChartPoint::Ascendant) != nullptr ||
                !check_aspect(
                    custom_result, FixedStar::Regulus,
                    ChartPoint::Jupiter,
                    AspectKind::SemiSextile, 0.0) ||
                !check_aspect(
                    custom_result, FixedStar::Regulus,
                    ChartPoint::Ascendant,
                    AspectKind::SemiSquare, 0.0) ||
                !check_aspect(
                    custom_result, FixedStar::Regulus,
                    ChartPoint::Midheaven,
                    AspectKind::Sesquiquadrate, 0.0) ||
                !default_result ||
                !custom_result ||
                default_result->aspect_orbs
                     .semi_sextile_deg.has_value() ||
                !custom_result->aspect_orbs
                     .semi_sextile_deg.has_value() ||
                !near(
                    *custom_result->aspect_orbs
                         .semi_sextile_deg,
                    1.0, 0.0)) {
                std::puts(
                    "fixed star aspects fixture mismatch");
                ++failures;
            }
            FixedStarAspectOptions bad_orb;
            bad_orb.aspect_orbs.semi_sextile_deg = -1.0;
            failures += expect_error(
                "fixed star aspects negative optional orb",
                qizheng::western::fixed_star_aspects(
                    *ephemeris, chart, bad_orb));
            bad_orb = {};
            bad_orb.aspect_orbs.conjunction_deg =
                std::nan("");
            failures += expect_error(
                "fixed star aspects non-finite orb",
                qizheng::western::fixed_star_aspects(
                    *ephemeris, chart, bad_orb));
            auto non_finite_aspect_body = chart;
            non_finite_aspect_body.bodies[2].ecliptic
                .longitude_deg = std::nan("");
            failures += expect_error(
                "fixed star aspects non-finite body",
                qizheng::western::fixed_star_aspects(
                    *ephemeris,
                    non_finite_aspect_body));
            auto non_finite_aspect_asc = chart;
            non_finite_aspect_asc.angles.ascendant_deg =
                std::nan("");
            failures += expect_error(
                "fixed star aspects non-finite ascendant",
                qizheng::western::fixed_star_aspects(
                    *ephemeris, non_finite_aspect_asc));
            auto non_finite_aspect_mc = chart;
            non_finite_aspect_mc.angles.midheaven_deg =
                std::nan("");
            failures += expect_error(
                "fixed star aspects non-finite midheaven",
                qizheng::western::fixed_star_aspects(
                    *ephemeris, non_finite_aspect_mc));
            auto non_finite_aspect_time = chart;
            non_finite_aspect_time.request.jd_tdb =
                std::nan("");
            failures += expect_error(
                "fixed star aspects non-finite time",
                qizheng::western::fixed_star_aspects(
                    *ephemeris, non_finite_aspect_time));
            LinearSunProvider failing_aspect_provider;
            failures += expect_error(
                "fixed star aspects provider failure",
                qizheng::western::fixed_star_aspects(
                    failing_aspect_provider, chart));
        }
    }

    {
        using qizheng::western::AspectKind;
        using qizheng::western::AspectOrbs;
        using qizheng::western::FixedStar;
        using qizheng::western::FixedStarPairAspect;
        using qizheng::western::FixedStarPairAspectOptions;
        constexpr std::array<
            std::pair<AspectKind, double>, 11>
            kAspectTable = {{
                {AspectKind::Conjunction, 0.0},
                {AspectKind::Sextile, 60.0},
                {AspectKind::Square, 90.0},
                {AspectKind::Trine, 120.0},
                {AspectKind::Opposition, 180.0},
                {AspectKind::SemiSextile, 30.0},
                {AspectKind::SemiSquare, 45.0},
                {AspectKind::Quintile, 72.0},
                {AspectKind::Sesquiquadrate, 135.0},
                {AspectKind::Biquintile, 144.0},
                {AspectKind::Quincunx, 150.0},
            }};
        const auto orb_for =
            [](const AspectOrbs& orbs,
               AspectKind kind) -> std::optional<double> {
            switch (kind) {
                case AspectKind::Conjunction:
                    return orbs.conjunction_deg;
                case AspectKind::Sextile:
                    return orbs.sextile_deg;
                case AspectKind::Square:
                    return orbs.square_deg;
                case AspectKind::Trine:
                    return orbs.trine_deg;
                case AspectKind::Opposition:
                    return orbs.opposition_deg;
                case AspectKind::SemiSextile:
                    return orbs.semi_sextile_deg;
                case AspectKind::SemiSquare:
                    return orbs.semi_square_deg;
                case AspectKind::Quintile:
                    return orbs.quintile_deg;
                case AspectKind::Sesquiquadrate:
                    return orbs.sesquiquadrate_deg;
                case AspectKind::Biquintile:
                    return orbs.biquintile_deg;
                case AspectKind::Quincunx:
                    return orbs.quincunx_deg;
            }
            return std::nullopt;
        };
        std::array<double, qizheng::western::kFixedStarCount>
            star_longitudes{};
        bool positions_ok = true;
        for (std::size_t index = 0;
             index < star_longitudes.size(); ++index) {
            const auto position =
                qizheng::western::fixed_star_position(
                    *ephemeris,
                    static_cast<FixedStar>(index), kJd);
            if (!position) {
                positions_ok = false;
                break;
            }
            star_longitudes[index] =
                position->ecliptic_longitude_deg;
        }
        const auto expected_pairs =
            [&](const AspectOrbs& orbs) {
                std::vector<FixedStarPairAspect> expected;
                if (!positions_ok) {
                    return expected;
                }
                for (std::size_t first = 0;
                     first < star_longitudes.size();
                     ++first) {
                    for (std::size_t second = first + 1;
                         second < star_longitudes.size();
                         ++second) {
                        const double separation =
                            std::abs(std::remainder(
                                star_longitudes[first] -
                                    star_longitudes[second],
                                360.0));
                        std::optional<
                            FixedStarPairAspect>
                            best;
                        for (const auto& [kind, exact] :
                             kAspectTable) {
                            const auto limit =
                                orb_for(orbs, kind);
                            if (!limit) {
                                continue;
                            }
                            const double orb =
                                std::abs(separation - exact);
                            if (orb <= *limit &&
                                (!best ||
                                 orb < best->orb_deg)) {
                                best = FixedStarPairAspect{
                                    static_cast<FixedStar>(
                                        first),
                                    static_cast<FixedStar>(
                                        second),
                                    kind,
                                    exact,
                                    separation,
                                    orb};
                            }
                        }
                        if (best) {
                            expected.push_back(*best);
                        }
                    }
                }
                return expected;
            };
        const auto compare_pairs =
            [&](const FixedStarPairAspectOptions& options,
                const char* label) {
                const auto actual =
                    qizheng::western::
                        fixed_star_pair_aspects(
                            *ephemeris, kJd, options);
                const auto expected =
                    expected_pairs(options.aspect_orbs);
                if (!positions_ok || !actual ||
                    actual->aspects.size() !=
                        expected.size()) {
                    std::fprintf(
                        stderr,
                        "fixed star pair aspects %s count mismatch\n",
                        label);
                    ++failures;
                    return;
                }
                for (std::size_t index = 0;
                     index < expected.size(); ++index) {
                    const auto& got =
                        actual->aspects[index];
                    const auto& want =
                        expected[index];
                    if (got.first != want.first ||
                        got.second != want.second ||
                        got.kind != want.kind ||
                        !near(got.exact_angle_deg,
                              want.exact_angle_deg,
                              1e-12) ||
                        !near(got.separation_deg,
                              want.separation_deg,
                              1e-12) ||
                        !near(got.orb_deg,
                              want.orb_deg,
                              1e-12)) {
                        std::fprintf(
                            stderr,
                            "fixed star pair aspects %s item %zu mismatch\n",
                            label, index);
                        ++failures;
                        return;
                    }
                }
            };
        compare_pairs(
            FixedStarPairAspectOptions{}, "default");
        FixedStarPairAspectOptions custom;
        custom.aspect_orbs.semi_sextile_deg = 1.0;
        custom.aspect_orbs.semi_square_deg = 1.0;
        custom.aspect_orbs.sesquiquadrate_deg = 1.0;
        compare_pairs(custom, "custom");
        const auto default_result =
            qizheng::western::fixed_star_pair_aspects(
                *ephemeris, kJd);
        const auto custom_result =
            qizheng::western::fixed_star_pair_aspects(
                *ephemeris, kJd, custom);
        const auto find_pair =
            [](const auto& result, FixedStar first,
               FixedStar second)
            -> const FixedStarPairAspect* {
            if (!result) {
                return nullptr;
            }
            for (const auto& aspect : result->aspects) {
                if (aspect.first == first &&
                    aspect.second == second) {
                    return &aspect;
                }
            }
            return nullptr;
        };
        const auto* regulus_spica =
            find_pair(default_result, FixedStar::Regulus,
                      FixedStar::Spica);
        const auto* regulus_vega =
            find_pair(custom_result, FixedStar::Regulus,
                      FixedStar::Vega);
        const auto* antares_spica =
            find_pair(custom_result, FixedStar::Antares,
                      FixedStar::Spica);
        if (!default_result || !custom_result ||
            default_result->aspect_orbs
                .semi_sextile_deg.has_value() ||
            !custom_result->aspect_orbs
                 .semi_sextile_deg.has_value() ||
            !near(*custom_result->aspect_orbs
                       .semi_sextile_deg,
                  1.0, 0.0) ||
            regulus_spica == nullptr ||
            regulus_spica->kind != AspectKind::Sextile ||
            !(regulus_spica->orb_deg <= 6.0) ||
            regulus_vega == nullptr ||
            regulus_vega->kind !=
                AspectKind::Sesquiquadrate ||
            !(regulus_vega->orb_deg <= 1.0) ||
            antares_spica == nullptr ||
            antares_spica->kind !=
                AspectKind::SemiSquare ||
            !(antares_spica->orb_deg <= 1.0)) {
            std::puts(
                "fixed star pair aspects fixture mismatch");
            ++failures;
        }
        FixedStarPairAspectOptions bad_orb;
        bad_orb.aspect_orbs.semi_square_deg = -1.0;
        failures += expect_error(
            "fixed star pair aspects negative orb",
            qizheng::western::fixed_star_pair_aspects(
                *ephemeris, kJd, bad_orb));
        failures += expect_error(
            "fixed star pair aspects non-finite time",
            qizheng::western::fixed_star_pair_aspects(
                *ephemeris, std::nan("")));
        LinearSunProvider failing_pair_provider;
        failures += expect_error(
            "fixed star pair aspects provider failure",
            qizheng::western::fixed_star_pair_aspects(
                failing_pair_provider, kJd));
    }

    {
        using qizheng::western::SecondaryProgressionOptions;
        using qizheng::western::TertiaryProgressionOptions;
        using qizheng::western::TertiaryIIProgressionOptions;
        const auto progression_tt =
            qizheng::tt_jd_from_tdb(kJd);
        const auto progression_ut1 =
            qizheng::ut1_jd_from_tdb(kJd);
        if (!progression_tt || !progression_ut1) {
            std::puts(
                "progression chart time conversion failed");
            ++failures;
        } else {
            qizheng::western::ChartOptions
                progression_options;
            progression_options.house_system =
                qizheng::western::HouseSystem::Equal;
            progression_options.aspect_orbs.sextile_deg =
                3.0;
            const qizheng::western::ChartRequest
                natal_request{
                    kJd, *progression_ut1,
                    *progression_tt,
                    qizheng::GeoLocation{
                        39.9042, 116.4074},
                    progression_options};
            const auto natal_chart =
                qizheng::western::build_chart(
                    *ephemeris, natal_request);
            if (!natal_chart) {
                std::fprintf(
                    stderr,
                    "progression chart natal: %s\n",
                    natal_chart.error().c_str());
                ++failures;
            } else {
                const auto check_request =
                    [&](const qizheng::western::Chart&
                            chart,
                        double tdb, double ut1,
                        double tt) {
                        return near(chart.request.jd_tdb,
                                    tdb, 1e-12) &&
                               near(chart.request.jd_ut1,
                                    ut1, 1e-12) &&
                               near(chart.request.jd_tt,
                                    tt, 1e-12) &&
                               near(
                                   chart.request.location
                                       .latitude_deg,
                                   natal_chart->request
                                       .location.latitude_deg,
                                   1e-12) &&
                               near(
                                   chart.request.location
                                       .longitude_deg,
                                   natal_chart->request
                                       .location.longitude_deg,
                                   1e-12) &&
                               chart.request.options
                                       .house_system ==
                                   natal_chart->request
                                       .options.house_system &&
                               near(
                                   chart.request.options
                                       .aspect_orbs
                                       .sextile_deg,
                                   natal_chart->request
                                       .options.aspect_orbs
                                       .sextile_deg,
                                   1e-12);
                    };
                const auto rebuild_chart =
                    [&](double tdb, double ut1,
                        double tt) {
                        return qizheng::western::
                            build_chart(
                                *ephemeris,
                                qizheng::western::
                                    ChartRequest{
                                        tdb, ut1, tt,
                                        natal_chart->request
                                            .location,
                                        natal_chart->request
                                            .options});
                    };
                const double ten_years =
                    10.0 * 365.2422;
                const double progression_target =
                    kJd + ten_years;

                const auto secondary =
                    qizheng::western::
                        build_secondary_progression_chart(
                            *ephemeris, *natal_chart,
                            progression_target);
                if (!secondary) {
                    std::fprintf(
                        stderr,
                        "secondary progression chart: %s\n",
                        secondary.error().c_str());
                    ++failures;
                } else {
                    const auto expected_moment =
                        qizheng::western::
                            secondary_progression_moment(
                                kJd, progression_target);
                    const auto expected_ut1 =
                        qizheng::ut1_jd_from_tdb(
                            secondary->moment
                                .progressed_jd_tdb);
                    const auto expected_tt =
                        qizheng::tt_jd_from_tdb(
                            secondary->moment
                                .progressed_jd_tdb);
                    bool ok = expected_moment &&
                              expected_ut1 &&
                              expected_tt &&
                              near(secondary->moment
                                       .age_years,
                                   expected_moment
                                       ->age_years,
                                   1e-12) &&
                              near(secondary->moment
                                       .progressed_jd_tdb,
                                   expected_moment
                                       ->progressed_jd_tdb,
                                   1e-12) &&
                              near(secondary->moment
                                       .target_jd_tdb,
                                   progression_target,
                                   1e-12);
                    if (ok) {
                        const auto direct =
                            rebuild_chart(
                                secondary->moment
                                    .progressed_jd_tdb,
                                *expected_ut1,
                                *expected_tt);
                        ok =
                            direct &&
                            check_request(
                                secondary->chart,
                                secondary->moment
                                    .progressed_jd_tdb,
                                *expected_ut1,
                                *expected_tt) &&
                            same_western_chart(
                                secondary->chart,
                                *direct);
                    }
                    if (!ok) {
                        std::puts(
                            "secondary progression chart mismatch");
                        ++failures;
                    }
                }

                const auto secondary_zero =
                    qizheng::western::
                        build_secondary_progression_chart(
                            *ephemeris, *natal_chart,
                            kJd);
                if (!secondary_zero ||
                    !near(secondary_zero->moment
                              .age_years,
                          0.0, 1e-12) ||
                    !near(secondary_zero->moment
                              .progressed_jd_tdb,
                          kJd, 1e-12) ||
                    !check_request(
                        secondary_zero->chart, kJd,
                        natal_chart->request.jd_ut1,
                        natal_chart->request.jd_tt) ||
                    !same_western_chart(
                        secondary_zero->chart,
                        *natal_chart)) {
                    std::puts(
                        "secondary progression zero-age chart mismatch");
                    ++failures;
                }

                const double converse_target =
                    kJd - ten_years;
                failures += expect_error(
                    "secondary progression chart converse rejected",
                    qizheng::western::
                        build_secondary_progression_chart(
                            *ephemeris, *natal_chart,
                            converse_target));
                SecondaryProgressionOptions
                    secondary_converse;
                secondary_converse.allow_converse =
                    true;
                const auto secondary_back =
                    qizheng::western::
                        build_secondary_progression_chart(
                            *ephemeris, *natal_chart,
                            converse_target,
                            secondary_converse);
                if (!secondary_back ||
                    !near(secondary_back->moment
                              .age_years,
                          -10.0, 1e-9) ||
                    !(secondary_back->chart.request
                          .jd_tdb < kJd)) {
                    std::puts(
                        "secondary progression converse chart mismatch");
                    ++failures;
                }

                SecondaryProgressionOptions
                    secondary_custom;
                secondary_custom.days_per_year =
                    0.5;
                const auto secondary_half =
                    qizheng::western::
                        build_secondary_progression_chart(
                            *ephemeris, *natal_chart,
                            progression_target,
                            secondary_custom);
                const auto custom_secondary_moment =
                    qizheng::western::
                        secondary_progression_moment(
                            kJd, progression_target,
                            secondary_custom);
                if (!secondary_half ||
                    !custom_secondary_moment ||
                    !near(secondary_half->moment
                              .progressed_jd_tdb,
                          custom_secondary_moment
                              ->progressed_jd_tdb,
                          1e-12) ||
                    !near(secondary_half->chart.request
                              .jd_tdb,
                          custom_secondary_moment
                              ->progressed_jd_tdb,
                          1e-12)) {
                    std::puts(
                        "secondary progression custom chart mismatch");
                    ++failures;
                }
                failures += expect_error(
                    "secondary progression chart non-finite target",
                    qizheng::western::
                        build_secondary_progression_chart(
                            *ephemeris, *natal_chart,
                            std::nan("")));
                SecondaryProgressionOptions
                    secondary_bad;
                secondary_bad.days_per_year = 0.0;
                failures += expect_error(
                    "secondary progression chart invalid option",
                    qizheng::western::
                        build_secondary_progression_chart(
                            *ephemeris, *natal_chart,
                            progression_target,
                            secondary_bad));
                LinearSunProvider
                    failing_progression_provider;
                failures += expect_error(
                    "secondary progression chart provider failure",
                    qizheng::western::
                        build_secondary_progression_chart(
                            failing_progression_provider,
                            *natal_chart,
                            progression_target));

                const auto tertiary =
                    qizheng::western::
                        build_tertiary_progression_chart(
                            *ephemeris, *natal_chart,
                            progression_target);
                if (!tertiary) {
                    std::fprintf(
                        stderr,
                        "tertiary progression chart: %s\n",
                        tertiary.error().c_str());
                    ++failures;
                } else {
                    const auto expected_moment =
                        qizheng::western::
                            tertiary_progression_moment(
                                kJd, progression_target);
                    const auto expected_ut1 =
                        qizheng::ut1_jd_from_tdb(
                            tertiary->moment
                                .progressed_jd_tdb);
                    const auto expected_tt =
                        qizheng::tt_jd_from_tdb(
                            tertiary->moment
                                .progressed_jd_tdb);
                    bool ok = expected_moment &&
                              expected_ut1 &&
                              expected_tt &&
                              near(tertiary->moment
                                       .age_months,
                                   expected_moment
                                       ->age_months,
                                   1e-12) &&
                              near(tertiary->moment
                                       .progressed_jd_tdb,
                                   expected_moment
                                       ->progressed_jd_tdb,
                                   1e-12) &&
                              near(tertiary->moment
                                       .target_jd_tdb,
                                   progression_target,
                                   1e-12);
                    if (ok) {
                        const auto direct =
                            rebuild_chart(
                                tertiary->moment
                                    .progressed_jd_tdb,
                                *expected_ut1,
                                *expected_tt);
                        ok =
                            direct &&
                            check_request(
                                tertiary->chart,
                                tertiary->moment
                                    .progressed_jd_tdb,
                                *expected_ut1,
                                *expected_tt) &&
                            same_western_chart(
                                tertiary->chart,
                                *direct);
                    }
                    if (!ok) {
                        std::puts(
                            "tertiary progression chart mismatch");
                        ++failures;
                    }
                }

                const auto tertiary_zero =
                    qizheng::western::
                        build_tertiary_progression_chart(
                            *ephemeris, *natal_chart,
                            kJd);
                if (!tertiary_zero ||
                    !near(tertiary_zero->moment
                              .age_months,
                          0.0, 1e-12) ||
                    !near(tertiary_zero->moment
                              .progressed_jd_tdb,
                          kJd, 1e-12) ||
                    !check_request(
                        tertiary_zero->chart, kJd,
                        natal_chart->request.jd_ut1,
                        natal_chart->request.jd_tt) ||
                    !same_western_chart(
                        tertiary_zero->chart,
                        *natal_chart)) {
                    std::puts(
                        "tertiary progression zero-age chart mismatch");
                    ++failures;
                }

                failures += expect_error(
                    "tertiary progression chart converse rejected",
                    qizheng::western::
                        build_tertiary_progression_chart(
                            *ephemeris, *natal_chart,
                            converse_target));
                TertiaryProgressionOptions
                    tertiary_converse;
                tertiary_converse.allow_converse =
                    true;
                const auto tertiary_back =
                    qizheng::western::
                        build_tertiary_progression_chart(
                            *ephemeris, *natal_chart,
                            converse_target,
                            tertiary_converse);
                if (!tertiary_back ||
                    !near(tertiary_back->moment
                              .age_months,
                          -10.0 * 365.2422 /
                              27.321582,
                          1e-9) ||
                    !(tertiary_back->chart.request
                          .jd_tdb < kJd)) {
                    std::puts(
                        "tertiary progression converse chart mismatch");
                    ++failures;
                }

                TertiaryProgressionOptions
                    tertiary_custom;
                tertiary_custom.days_per_month =
                    0.5;
                const auto tertiary_half =
                    qizheng::western::
                        build_tertiary_progression_chart(
                            *ephemeris, *natal_chart,
                            progression_target,
                            tertiary_custom);
                const auto custom_tertiary_moment =
                    qizheng::western::
                        tertiary_progression_moment(
                            kJd, progression_target,
                            tertiary_custom);
                if (!tertiary_half ||
                    !custom_tertiary_moment ||
                    !near(tertiary_half->moment
                              .progressed_jd_tdb,
                          custom_tertiary_moment
                              ->progressed_jd_tdb,
                          1e-12) ||
                    !near(tertiary_half->chart.request
                              .jd_tdb,
                          custom_tertiary_moment
                              ->progressed_jd_tdb,
                          1e-12)) {
                    std::puts(
                        "tertiary progression custom chart mismatch");
                    ++failures;
                }
                failures += expect_error(
                    "tertiary progression chart non-finite target",
                    qizheng::western::
                        build_tertiary_progression_chart(
                            *ephemeris, *natal_chart,
                            std::nan("")));
                TertiaryProgressionOptions
                    tertiary_bad;
                tertiary_bad.month_days = 0.0;
                failures += expect_error(
                    "tertiary progression chart invalid option",
                    qizheng::western::
                        build_tertiary_progression_chart(
                            *ephemeris, *natal_chart,
                            progression_target,
                            tertiary_bad));
                failures += expect_error(
                    "tertiary progression chart provider failure",
                    qizheng::western::
                        build_tertiary_progression_chart(
                            failing_progression_provider,
                            *natal_chart,
                            progression_target));

                const auto tertiary_ii =
                    qizheng::western::
                        build_tertiary_ii_progression_chart(
                            *ephemeris, *natal_chart,
                            progression_target);
                if (!tertiary_ii) {
                    std::fprintf(
                        stderr,
                        "tertiary II progression chart: %s\n",
                        tertiary_ii.error().c_str());
                    ++failures;
                } else {
                    const auto expected_moment =
                        qizheng::western::
                            tertiary_ii_progression_moment(
                                kJd, progression_target);
                    const auto expected_ut1 =
                        qizheng::ut1_jd_from_tdb(
                            tertiary_ii->moment
                                .progressed_jd_tdb);
                    const auto expected_tt =
                        qizheng::tt_jd_from_tdb(
                            tertiary_ii->moment
                                .progressed_jd_tdb);
                    bool ok = expected_moment &&
                              expected_ut1 &&
                              expected_tt &&
                              near(tertiary_ii->moment
                                       .age_years,
                                   expected_moment
                                       ->age_years,
                                   1e-12) &&
                              near(tertiary_ii->moment
                                       .progressed_jd_tdb,
                                   expected_moment
                                       ->progressed_jd_tdb,
                                   1e-12) &&
                              near(tertiary_ii->moment
                                       .target_jd_tdb,
                                   progression_target,
                                   1e-12);
                    if (ok) {
                        const auto direct =
                            rebuild_chart(
                                tertiary_ii->moment
                                    .progressed_jd_tdb,
                                *expected_ut1,
                                *expected_tt);
                        ok =
                            direct &&
                            check_request(
                                tertiary_ii->chart,
                                tertiary_ii->moment
                                    .progressed_jd_tdb,
                                *expected_ut1,
                                *expected_tt) &&
                            same_western_chart(
                                tertiary_ii->chart,
                                *direct);
                    }
                    if (!ok) {
                        std::puts(
                            "tertiary II progression chart mismatch");
                        ++failures;
                    }
                }

                const auto tertiary_ii_zero =
                    qizheng::western::
                        build_tertiary_ii_progression_chart(
                            *ephemeris, *natal_chart, kJd);
                if (!tertiary_ii_zero ||
                    !near(tertiary_ii_zero->moment
                              .age_years,
                          0.0, 1e-12) ||
                    !near(tertiary_ii_zero->moment
                              .progressed_jd_tdb,
                          kJd, 1e-12) ||
                    !check_request(
                        tertiary_ii_zero->chart, kJd,
                        natal_chart->request.jd_ut1,
                        natal_chart->request.jd_tt) ||
                    !same_western_chart(
                        tertiary_ii_zero->chart,
                        *natal_chart)) {
                    std::puts(
                        "tertiary II zero-age chart mismatch");
                    ++failures;
                }

                failures += expect_error(
                    "tertiary II progression chart converse rejected",
                    qizheng::western::
                        build_tertiary_ii_progression_chart(
                            *ephemeris, *natal_chart,
                            converse_target));
                TertiaryIIProgressionOptions
                    tertiary_ii_converse;
                tertiary_ii_converse.allow_converse =
                    true;
                const auto tertiary_ii_back =
                    qizheng::western::
                        build_tertiary_ii_progression_chart(
                            *ephemeris, *natal_chart,
                            converse_target,
                            tertiary_ii_converse);
                if (!tertiary_ii_back ||
                    !near(tertiary_ii_back->moment
                              .age_years,
                          -10.0, 1e-9) ||
                    !(tertiary_ii_back->chart.request
                          .jd_tdb < kJd)) {
                    std::puts(
                        "tertiary II converse chart mismatch");
                    ++failures;
                }

                TertiaryIIProgressionOptions
                    tertiary_ii_custom;
                tertiary_ii_custom.month_days =
                    27.321582;
                const auto tertiary_ii_sidereal =
                    qizheng::western::
                        build_tertiary_ii_progression_chart(
                            *ephemeris, *natal_chart,
                            progression_target,
                            tertiary_ii_custom);
                const auto custom_tertiary_ii_moment =
                    qizheng::western::
                        tertiary_ii_progression_moment(
                            kJd, progression_target,
                            tertiary_ii_custom);
                if (!tertiary_ii_sidereal ||
                    !custom_tertiary_ii_moment ||
                    !near(
                        tertiary_ii_sidereal->moment
                            .progressed_jd_tdb,
                        custom_tertiary_ii_moment
                            ->progressed_jd_tdb,
                        1e-12) ||
                    !near(
                        tertiary_ii_sidereal->chart
                            .request.jd_tdb,
                        custom_tertiary_ii_moment
                            ->progressed_jd_tdb,
                        1e-12)) {
                    std::puts(
                        "tertiary II custom chart mismatch");
                    ++failures;
                }
                failures += expect_error(
                    "tertiary II progression chart non-finite target",
                    qizheng::western::
                        build_tertiary_ii_progression_chart(
                            *ephemeris, *natal_chart,
                            std::nan("")));
                TertiaryIIProgressionOptions
                    tertiary_ii_bad;
                tertiary_ii_bad.month_days = 0.0;
                failures += expect_error(
                    "tertiary II progression chart invalid month",
                    qizheng::western::
                        build_tertiary_ii_progression_chart(
                            *ephemeris, *natal_chart,
                            progression_target,
                            tertiary_ii_bad));
                tertiary_ii_bad = TertiaryIIProgressionOptions{};
                tertiary_ii_bad.year_days = 0.0;
                failures += expect_error(
                    "tertiary II progression chart invalid year",
                    qizheng::western::
                        build_tertiary_ii_progression_chart(
                            *ephemeris, *natal_chart,
                            progression_target,
                            tertiary_ii_bad));
                failures += expect_error(
                    "tertiary II progression chart provider failure",
                    qizheng::western::
                        build_tertiary_ii_progression_chart(
                            failing_progression_provider,
                            *natal_chart,
                            progression_target));
            }
        }
    }

    {
        const auto special_tt =
            qizheng::tt_jd_from_tdb(kJd);
        const auto special_ut1 =
            qizheng::ut1_jd_from_tdb(kJd);
        if (!special_tt || !special_ut1) {
            std::puts(
                "special chart time conversion failed");
            ++failures;
        } else {
            const auto natal =
                qizheng::western::build_chart(
                    *ephemeris,
                    qizheng::western::ChartRequest{
                        kJd, *special_ut1,
                        *special_tt,
                        qizheng::GeoLocation{
                            39.9042, 116.4074}});
            if (!natal) {
                std::fprintf(
                    stderr,
                    "special chart natal: %s\n",
                    natal.error().c_str());
                ++failures;
            } else {
                const auto draconic =
                    qizheng::western::
                        build_draconic_chart(
                            *ephemeris, *natal,
                            qizheng::western::
                                NodeModel::TrueNode);
                const auto lunar =
                    ephemeris->lunar_points(kJd);
                bool draconic_ok =
                    draconic && lunar &&
                    near(draconic->node_longitude_deg,
                         normalize_degrees(
                             lunar->true_node_deg),
                         1e-9) &&
                    near(draconic->chart.request
                             .jd_tdb,
                         kJd, 1e-12) &&
                    near(draconic->chart.request
                             .jd_ut1,
                         natal->request.jd_ut1,
                         1e-12) &&
                    near(draconic->chart.request
                             .jd_tt,
                         natal->request.jd_tt,
                         1e-12) &&
                    draconic->chart.aspects.size() ==
                        natal->aspects.size();
                if (draconic_ok) {
                    for (std::size_t index = 0;
                         index <
                         qizheng::western::kBodyCount;
                         ++index) {
                        const auto& source =
                            natal->bodies[index];
                        const auto& target =
                            draconic->chart.bodies[index];
                        const double expected =
                            normalize_degrees(
                                source.ecliptic
                                        .longitude_deg -
                                draconic
                                    ->node_longitude_deg);
                        const auto zodiac =
                            qizheng::western::
                                zodiac_position(
                                    expected);
                        if (!zodiac ||
                            !near(target.ecliptic
                                      .longitude_deg,
                                  expected, 1e-9) ||
                            target.zodiac.sign !=
                                zodiac->sign ||
                            !near(
                                target.zodiac
                                    .degree_in_sign,
                                zodiac
                                    ->degree_in_sign,
                                1e-9) ||
                            !near(
                                target.ecliptic
                                    .latitude_deg,
                                source.ecliptic
                                    .latitude_deg,
                                1e-12) ||
                            !near(
                                target
                                    .longitude_speed_deg_per_day,
                                source
                                    .longitude_speed_deg_per_day,
                                1e-12) ||
                            target.house !=
                                source.house ||
                            target.retrograde !=
                                source.retrograde) {
                            draconic_ok = false;
                            break;
                        }
                    }
                }
                if (draconic_ok) {
                    for (std::size_t index = 0;
                         index <
                         qizheng::western::kHouseCount;
                         ++index) {
                        if (!near(
                                draconic->chart.houses
                                    .cusp_longitudes_deg
                                        [index],
                                normalize_degrees(
                                    natal->houses
                                        .cusp_longitudes_deg
                                            [index] -
                                    draconic
                                        ->node_longitude_deg),
                                1e-9)) {
                            draconic_ok = false;
                            break;
                        }
                    }
                }
                if (!draconic_ok) {
                    std::puts(
                        "draconic chart JPL mismatch");
                    ++failures;
                }
                const auto harmonic =
                    qizheng::western::
                        build_harmonic_chart(
                            *natal, 5);
                bool harmonic_ok =
                    harmonic &&
                    harmonic->harmonic == 5;
                std::array<double,
                           qizheng::western::
                               kChartPointCount>
                    source_longitudes{};
                for (std::size_t index = 0;
                     index <
                     qizheng::western::kBodyCount;
                     ++index) {
                    source_longitudes[index] =
                        natal->bodies[index]
                            .ecliptic.longitude_deg;
                }
                source_longitudes[10] =
                    natal->angles.ascendant_deg;
                source_longitudes[11] =
                    natal->angles.midheaven_deg;
                if (harmonic_ok) {
                    for (std::size_t index = 0;
                         index <
                         source_longitudes.size();
                         ++index) {
                        const double expected =
                            normalize_degrees(
                                5.0 *
                                normalize_degrees(
                                    source_longitudes
                                        [index]));
                        const auto& point =
                            harmonic->points[index];
                        const auto zodiac =
                            qizheng::western::
                                zodiac_position(
                                    expected);
                        if (!zodiac ||
                            point.point !=
                                static_cast<
                                    qizheng::western::
                                        ChartPoint>(
                                    index) ||
                            !near(
                                point.longitude_deg,
                                expected, 1e-9) ||
                            point.zodiac.sign !=
                                zodiac->sign ||
                            !near(
                                point.zodiac
                                    .degree_in_sign,
                                zodiac
                                    ->degree_in_sign,
                                1e-9)) {
                            harmonic_ok = false;
                            break;
                        }
                    }
                }
                if (!harmonic_ok) {
                    std::puts(
                        "harmonic chart JPL mismatch");
                    ++failures;
                }
            }
        }
    }

    if (failures != 0) {
        std::fprintf(stderr, "%d chart JPL test(s) failed\n", failures);
        return 1;
    }
    std::puts("chart JPL tests passed");
    return 0;
}
