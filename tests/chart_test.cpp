#include <array>
#include <cmath>
#include <cstdio>
#include <string>

#include "qizheng/chart.hpp"

namespace {

constexpr double kJd = 2461000.5;

constexpr std::array<double, 7> kPlanetLongitudes = {
    238.92189723742902,  // Sun
    246.70085386380748,  // Moon
    237.48469101801797,  // Mercury
    227.6290791220565,   // Venus
    251.92231464532395,  // Mars
    115.00767020241071,  // Jupiter
    355.2033618354534,   // Saturn
};

class StubProvider final : public qizheng::EphemerisProvider {
public:
    bool fail_mars = false;

    std::expected<qizheng::StateVector, std::string>
    barycentric_state(qizheng::Body, double) const override {
        return std::unexpected("stub barycentric state is not used");
    }

    std::expected<qizheng::EclipticPosition, std::string>
    apparent_geocentric_ecliptic(qizheng::Body body,
                                 double) const override {
        if (fail_mars && body == qizheng::Body::Mars) {
            return std::unexpected("stub Mars failure");
        }
        double longitude = 0.0;
        switch (body) {
            case qizheng::Body::Sun: longitude = kPlanetLongitudes[0]; break;
            case qizheng::Body::Moon: longitude = kPlanetLongitudes[1]; break;
            case qizheng::Body::Mercury: longitude = kPlanetLongitudes[2]; break;
            case qizheng::Body::Venus: longitude = kPlanetLongitudes[3]; break;
            case qizheng::Body::Mars: longitude = kPlanetLongitudes[4]; break;
            case qizheng::Body::Jupiter: longitude = kPlanetLongitudes[5]; break;
            case qizheng::Body::Saturn: longitude = kPlanetLongitudes[6]; break;
            default: return std::unexpected("unexpected stub body");
        }
        return qizheng::EclipticPosition{longitude, 0.0, 1.0};
    }

    std::expected<qizheng::LunarPoints, std::string>
    lunar_points(double) const override {
        return qizheng::LunarPoints{345.2702251557569,
                                    344.34121337076607,
                                    236.662567000886};
    }
};

constexpr double kTrueNode = 345.2702251557569;
constexpr double kMeanNode = 344.34121337076607;
constexpr double kMeanApogee = 236.662567000886;

bool near(double actual, double expected, double tolerance) {
    return std::abs(actual - expected) <= tolerance;
}

int check_body(const qizheng::Chart& chart, qizheng::ChartBody body,
               double expected_longitude, double jd_tdb) {
    const auto& position =
        chart.bodies[static_cast<std::size_t>(body)];
    int failures = 0;
    if (!position.ecliptic_longitude_deg ||
        !near(*position.ecliptic_longitude_deg, expected_longitude, 1e-12)) {
        std::fprintf(stderr, "%s longitude mismatch\n",
                     std::string(qizheng::chart_body_name(body)).c_str());
        ++failures;
    }
    const auto mansion =
        qizheng::locate_mansion(expected_longitude, jd_tdb);
    const auto palace =
        qizheng::palace_of_longitude(expected_longitude, jd_tdb);
    if (!mansion || !palace || position.mansion.mansion != mansion->mansion ||
        !near(position.mansion.degree, mansion->degree, 1e-12) ||
        position.palace != *palace) {
        std::fprintf(stderr, "%s mansion/palace mismatch\n",
                     std::string(qizheng::chart_body_name(body)).c_str());
        ++failures;
    }
    return failures;
}

}  // namespace

int main() {
    int failures = 0;
    StubProvider provider;

    if (qizheng::chart_body_name(qizheng::ChartBody::Sun) != "日" ||
        qizheng::chart_body_name(qizheng::ChartBody::Moon) != "月" ||
        qizheng::chart_body_name(qizheng::ChartBody::LuoHou) != "罗" ||
        qizheng::chart_body_name(qizheng::ChartBody::JiDu) != "计" ||
        qizheng::chart_body_name(qizheng::ChartBody::YueBei) != "孛" ||
        qizheng::chart_body_name(qizheng::ChartBody::ZiQi) != "炁" ||
        !qizheng::chart_body_name(static_cast<qizheng::ChartBody>(99)).empty()) {
        std::puts("chart body names mismatch");
        ++failures;
    }

    const qizheng::ChartRequest request{kJd, kJd,
                                        qizheng::EarthlyBranch::Xu};
    const auto built = qizheng::build_chart(provider, request);
    if (!built) {
        std::fprintf(stderr, "build_chart: %s\n", built.error().c_str());
        return 1;
    }
    const auto& chart = *built;
    if (chart.request.jd_tdb != kJd || chart.request.jd_ut1 != kJd ||
        chart.request.hour_branch != qizheng::EarthlyBranch::Xu ||
        chart.request.options.jidu_model != qizheng::JiduModel::TrueNode ||
        chart.request.options.self_palace_model !=
            qizheng::SelfPalaceModel::Moon) {
        std::puts("chart request copy mismatch");
        ++failures;
    }

    constexpr std::array<qizheng::ChartBody, 7> kAstroBodies = {
        qizheng::ChartBody::Sun,    qizheng::ChartBody::Moon,
        qizheng::ChartBody::Mercury, qizheng::ChartBody::Venus,
        qizheng::ChartBody::Mars,   qizheng::ChartBody::Jupiter,
        qizheng::ChartBody::Saturn,
    };
    for (std::size_t index = 0; index < kAstroBodies.size(); ++index) {
        failures += check_body(chart, kAstroBodies[index],
                               kPlanetLongitudes[index], kJd);
    }
    failures += check_body(chart, qizheng::ChartBody::JiDu, kTrueNode, kJd);
    failures += check_body(chart, qizheng::ChartBody::LuoHou,
                           kTrueNode - 180.0, kJd);
    failures += check_body(chart, qizheng::ChartBody::YueBei, kMeanApogee,
                           kJd);

    const auto& sun = chart.bodies[static_cast<std::size_t>(
        qizheng::ChartBody::Sun)];
    if (sun.palace != qizheng::EarthlyBranch::Mao ||
        sun.mansion.mansion != qizheng::Mansion::Di ||
        chart.life.palace != qizheng::EarthlyBranch::Shen ||
        sun.house != qizheng::House::Servants) {
        std::puts("Sun/life palace expectation mismatch");
        ++failures;
    }
    const auto expected_life =
        qizheng::life_degree(sun.mansion, sun.palace,
                             qizheng::EarthlyBranch::Xu);
    if (!expected_life ||
        chart.life.palace != expected_life->palace ||
        chart.life.position.mansion != expected_life->position.mansion ||
        !near(chart.life.position.degree,
              expected_life->position.degree, 1e-12) ||
        !near(chart.life.ruler_position_deg,
              expected_life->ruler_position_deg, 1e-12)) {
        std::puts("chart life point mismatch");
        ++failures;
    }

    const auto expected_limit = qizheng::limit_start(chart.life);
    if (!expected_limit || chart.limit != *expected_limit ||
        chart.limit.first_age != 15) {
        std::puts("chart limit expectation mismatch");
        ++failures;
    }

    const auto& moon =
        chart.bodies[static_cast<std::size_t>(qizheng::ChartBody::Moon)];
    if (moon.palace != qizheng::EarthlyBranch::Mao ||
        chart.self.palace != qizheng::EarthlyBranch::Mao ||
        chart.self.moon_palace != moon.palace ||
        chart.self.position.mansion != moon.mansion.mansion ||
        !near(chart.self.position.degree, moon.mansion.degree, 1e-12) ||
        !near(chart.self.position.ancient_degree,
              moon.mansion.ancient_degree, 1e-12)) {
        std::puts("chart default self point mismatch");
        ++failures;
    }

    const auto& venus =
        chart.bodies[static_cast<std::size_t>(qizheng::ChartBody::Venus)];
    const auto& mars =
        chart.bodies[static_cast<std::size_t>(qizheng::ChartBody::Mars)];
    const auto& jupiter =
        chart.bodies[static_cast<std::size_t>(qizheng::ChartBody::Jupiter)];
    const auto& jidu =
        chart.bodies[static_cast<std::size_t>(qizheng::ChartBody::JiDu)];
    if (!sun.dignities.empty() ||
        !moon.dignities.contains(qizheng::DignityState::Xi) ||
        !venus.dignities.contains(qizheng::DignityState::Nu) ||
        !mars.dignities.contains(qizheng::DignityState::Yuan) ||
        !mars.dignities.contains(qizheng::DignityState::Miao) ||
        !mars.dignities.contains(qizheng::DignityState::Le) ||
        !jupiter.dignities.contains(qizheng::DignityState::Wang) ||
        !jupiter.dignities.contains(qizheng::DignityState::Xi) ||
        !jidu.dignities.contains(qizheng::DignityState::Miao)) {
        std::puts("chart sample dignities mismatch");
        ++failures;
    }

    const auto& ziqi_body = chart.bodies[static_cast<std::size_t>(
        qizheng::ChartBody::ZiQi)];
    const auto expected_ziqi = qizheng::ziqi_position(kJd);
    if (!expected_ziqi || ziqi_body.ecliptic_longitude_deg ||
        ziqi_body.mansion.mansion != expected_ziqi->position.mansion ||
        !near(ziqi_body.mansion.degree,
              expected_ziqi->position.degree, 1e-12) ||
        ziqi_body.palace != expected_ziqi->palace) {
        std::puts("chart Ziqi mismatch");
        ++failures;
    }

    qizheng::ChartOptions mean_options;
    mean_options.jidu_model = qizheng::JiduModel::MeanNode;
    const qizheng::ChartRequest mean_request{
        kJd, kJd, qizheng::EarthlyBranch::Xu, mean_options};
    const auto mean_chart = qizheng::build_chart(provider, mean_request);
    if (!mean_chart) {
        std::fprintf(stderr, "mean build_chart: %s\n",
                     mean_chart.error().c_str());
        ++failures;
    } else {
        failures += check_body(*mean_chart, qizheng::ChartBody::JiDu,
                               kMeanNode, kJd);
        failures += check_body(*mean_chart, qizheng::ChartBody::LuoHou,
                               kMeanNode - 180.0, kJd);
        failures += check_body(*mean_chart, qizheng::ChartBody::YueBei,
                               kMeanApogee, kJd);
    }

    qizheng::ChartOptions hour_self_options;
    hour_self_options.self_palace_model =
        qizheng::SelfPalaceModel::HourToYou;
    const qizheng::ChartRequest hour_self_request{
        kJd, kJd, qizheng::EarthlyBranch::Xu, hour_self_options};
    const auto hour_self_chart =
        qizheng::build_chart(provider, hour_self_request);
    if (!hour_self_chart) {
        std::fprintf(stderr, "hour self build_chart: %s\n",
                     hour_self_chart.error().c_str());
        ++failures;
    } else {
        const auto& hour_self_moon = hour_self_chart->bodies[static_cast<
            std::size_t>(qizheng::ChartBody::Moon)];
        if (hour_self_moon.palace != qizheng::EarthlyBranch::Mao ||
            hour_self_chart->self.palace != qizheng::EarthlyBranch::Chen ||
            hour_self_chart->self.moon_palace !=
                hour_self_moon.palace ||
            hour_self_chart->self.position.mansion !=
                hour_self_moon.mansion.mansion) {
            std::puts("chart hour-to-you self point mismatch");
            ++failures;
        }
    }

    // All array slots must be populated with the matching enum value.
    for (std::size_t index = 0; index < qizheng::kChartBodyCount; ++index) {
        if (static_cast<std::size_t>(chart.bodies[index].body) != index) {
            std::fprintf(stderr, "body slot %zu is not populated\n", index);
            ++failures;
        }
        const auto house =
            qizheng::house_of(chart.bodies[index].palace, chart.life.palace);
        if (!house || chart.bodies[index].house != *house) {
            std::fprintf(stderr, "body slot %zu house mismatch\n", index);
            ++failures;
        }
    }

    if (qizheng::build_chart(
            provider,
            qizheng::ChartRequest{std::nan(""), kJd,
                                  qizheng::EarthlyBranch::Xu}) ||
        qizheng::build_chart(
            provider,
            qizheng::ChartRequest{kJd, kJd,
                                  static_cast<qizheng::EarthlyBranch>(99)})) {
        std::puts("expected invalid chart time/hour to error");
        ++failures;
    }
    qizheng::ChartOptions invalid_options;
    invalid_options.jidu_model =
        static_cast<qizheng::JiduModel>(99);
    if (qizheng::build_chart(
            provider,
            qizheng::ChartRequest{kJd, kJd, qizheng::EarthlyBranch::Xu,
                                  invalid_options})) {
        std::puts("expected invalid Jidu model to error");
        ++failures;
    }
    invalid_options = {};
    invalid_options.mansion.scheme =
        static_cast<qizheng::MansionScheme>(99);
    if (qizheng::build_chart(
            provider,
            qizheng::ChartRequest{kJd, kJd, qizheng::EarthlyBranch::Xu,
                                  invalid_options})) {
        std::puts("expected invalid mansion scheme to error");
        ++failures;
    }
    invalid_options = {};
    invalid_options.self_palace_model =
        static_cast<qizheng::SelfPalaceModel>(99);
    if (qizheng::build_chart(
            provider,
            qizheng::ChartRequest{kJd, kJd, qizheng::EarthlyBranch::Xu,
                                  invalid_options})) {
        std::puts("expected invalid self palace model to error");
        ++failures;
    }
    provider.fail_mars = true;
    const auto failed = qizheng::build_chart(provider, request);
    if (failed || failed.error().find("火") == std::string::npos) {
        std::puts("provider error was not propagated with body name");
        ++failures;
    }

    if (failures != 0) {
        std::fprintf(stderr, "%d chart test(s) failed\n", failures);
        return 1;
    }
    std::puts("chart tests passed");
    return 0;
}
