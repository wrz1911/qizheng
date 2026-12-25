#include <array>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <string>
#include <utility>

#include "qizheng/chart.hpp"
#include "qizheng/ephemeris/jpl.hpp"
#include "qizheng/ziqi.hpp"

namespace {

constexpr double kJd = 2461000.5;

bool near(double actual, double expected, double tolerance) {
    return std::abs(actual - expected) <= tolerance;
}

double normalize_degrees(double degrees) {
    double normalized = std::fmod(degrees, 360.0);
    if (normalized < 0.0) {
        normalized += 360.0;
    }
    return normalized;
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

    if (failures != 0) {
        std::fprintf(stderr, "%d chart JPL test(s) failed\n", failures);
        return 1;
    }
    std::puts("chart JPL tests passed");
    return 0;
}
