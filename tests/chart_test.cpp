#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "qizheng/chart.hpp"
#include "qizheng/shensha.hpp"
#include "qizheng/star_pattern.hpp"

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
                                    236.662567000886, 0.0};
    }
};

constexpr double kTrueNode = 345.2702251557569;
constexpr double kMeanNode = 344.34121337076607;
constexpr double kMeanApogee = 236.662567000886;
constexpr double kTrueApogee = 0.0;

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
    {
        using qizheng::ChartBody;
        using qizheng::EarthlyBranch;
        constexpr std::array<ChartBody, qizheng::kEarthlyBranchCount>
            kRulers = {
                ChartBody::Saturn,  ChartBody::Saturn,
                ChartBody::Jupiter, ChartBody::Mars,
                ChartBody::Venus,   ChartBody::Mercury,
                ChartBody::Sun,     ChartBody::Moon,
                ChartBody::Mercury, ChartBody::Venus,
                ChartBody::Mars,    ChartBody::Jupiter,
            };
        bool rulers_ok = true;
        for (std::size_t branch = 0; branch < kRulers.size(); ++branch) {
            const auto ruler = qizheng::branch_ruler(
                static_cast<EarthlyBranch>(branch));
            if (!ruler || *ruler != kRulers[branch]) {
                rulers_ok = false;
            }
        }
        if (!rulers_ok ||
            qizheng::branch_ruler(static_cast<EarthlyBranch>(99))) {
            std::puts("branch rulers mismatch");
            ++failures;
        }
    }
    {
        using qizheng::ChartBody;
        using qizheng::Mansion;
        constexpr std::array<ChartBody, qizheng::kMansionCount> kRulers = {
            ChartBody::Jupiter, ChartBody::Venus,   ChartBody::Saturn,
            ChartBody::Sun,     ChartBody::Moon,    ChartBody::Mars,
            ChartBody::Mercury, ChartBody::Jupiter, ChartBody::Venus,
            ChartBody::Saturn,  ChartBody::Sun,     ChartBody::Moon,
            ChartBody::Mars,    ChartBody::Mercury, ChartBody::Jupiter,
            ChartBody::Venus,   ChartBody::Saturn,  ChartBody::Sun,
            ChartBody::Moon,    ChartBody::Mars,    ChartBody::Mercury,
            ChartBody::Jupiter, ChartBody::Venus,   ChartBody::Saturn,
            ChartBody::Sun,     ChartBody::Moon,    ChartBody::Mars,
            ChartBody::Mercury,
        };
        bool rulers_ok = true;
        for (std::size_t mansion = 0; mansion < kRulers.size(); ++mansion) {
            const auto ruler = qizheng::mansion_ruler(
                static_cast<Mansion>(mansion));
            if (!ruler || *ruler != kRulers[mansion]) {
                rulers_ok = false;
            }
        }
        if (!rulers_ok || qizheng::mansion_ruler(
                              static_cast<Mansion>(99))) {
            std::puts("mansion rulers mismatch");
            ++failures;
        }
    }

    const qizheng::ChartRequest request{kJd, kJd,
                                        qizheng::EarthlyBranch::Xu};
    const auto built = qizheng::build_chart(provider, request);
    if (!built) {
        std::fprintf(stderr, "build_chart: %s\n", built.error().c_str());
        return 1;
    }
    const auto& chart = *built;
    {
        // Canonical House sequence for life palace Yin: 寅丑子亥戌酉申未午巳辰卯
        const qizheng::EarthlyBranch expected_branches[12] = {
            qizheng::EarthlyBranch::Yin, qizheng::EarthlyBranch::Chou,
            qizheng::EarthlyBranch::Zi, qizheng::EarthlyBranch::Hai,
            qizheng::EarthlyBranch::Xu, qizheng::EarthlyBranch::You,
            qizheng::EarthlyBranch::Shen, qizheng::EarthlyBranch::Wei,
            qizheng::EarthlyBranch::Wu, qizheng::EarthlyBranch::Si,
            qizheng::EarthlyBranch::Chen, qizheng::EarthlyBranch::Mao};
        for (int h = 0; h < 12; ++h) {
            const auto b = qizheng::branch_of_house(
                static_cast<qizheng::House>(h), qizheng::EarthlyBranch::Yin);
            if (!b || *b != expected_branches[h]) {
                std::puts("canonical house branch order mismatch");
                ++failures;
            }
            const auto lr = qizheng::house_lord_branch(
                static_cast<qizheng::House>(h), qizheng::EarthlyBranch::Yin);
            if (!lr || *lr != *qizheng::branch_ruler(expected_branches[h])) {
                std::puts("house lord branch mismatch");
                ++failures;
            }
        }
        // Specific rulers: Life at Yin -> Jupiter (wood), Wealth at Chou -> Saturn, Career at Si -> Mercury.
        const auto l_life = qizheng::house_lord_branch(qizheng::House::Life, qizheng::EarthlyBranch::Yin);
        const auto l_wealth = qizheng::house_lord_branch(qizheng::House::Wealth, qizheng::EarthlyBranch::Yin);
        const auto l_career = qizheng::house_lord_branch(qizheng::House::Career, qizheng::EarthlyBranch::Yin);
        if (!l_life || *l_life != qizheng::ChartBody::Jupiter ||
            !l_wealth || *l_wealth != qizheng::ChartBody::Saturn ||
            !l_career || *l_career != qizheng::ChartBody::Mercury) {
            std::puts("specific house lords mismatch (Yin life)");
            ++failures;
        }
        const auto lords = qizheng::house_lords(chart);
        if (!lords) {
            std::fprintf(stderr, "house_lords failed: %s\n", lords.error().c_str());
            ++failures;
        } else {
            bool ok = true;
            for (std::size_t i = 0; i < 12; ++i) {
                const auto& info = (*lords)[i];
                if (static_cast<std::size_t>(info.house) != i) ok = false;
                const auto exp_pb = qizheng::branch_of_house(info.house, chart.life.palace);
                const auto exp_lord = qizheng::branch_ruler(*exp_pb);
                if (info.palace_branch != *exp_pb || info.lord != *exp_lord) ok = false;
                const auto lhouse = qizheng::house_of(info.lord_branch, chart.life.palace);
                if (!lhouse || info.lord_house != *lhouse) ok = false;
            }
            if (!ok) {
                std::puts("house_lords consistency check failed");
                ++failures;
            }
        }
        if (qizheng::house_lord_branch(static_cast<qizheng::House>(99), qizheng::EarthlyBranch::Zi) ||
            qizheng::house_lord_branch(qizheng::House::Wealth, static_cast<qizheng::EarthlyBranch>(99))) {
            std::puts("house_lord_branch accepted invalid enum");
            ++failures;
        }
        auto bad_chart = chart;
        bad_chart.life.palace = static_cast<qizheng::EarthlyBranch>(99);
        if (qizheng::house_lords(bad_chart)) {
            std::puts("house_lords accepted invalid life palace");
            ++failures;
        }
    }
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

    qizheng::ChartOptions apogee_options;
    apogee_options.jidu_model = qizheng::JiduModel::MeanApogee;
    const qizheng::ChartRequest apogee_request{
        kJd, kJd, qizheng::EarthlyBranch::Xu, apogee_options};
    const auto apogee_chart =
        qizheng::build_chart(provider, apogee_request);
    if (!apogee_chart) {
        std::fprintf(stderr, "mean apogee build_chart: %s\n",
                     apogee_chart.error().c_str());
        ++failures;
    } else {
        failures += check_body(*apogee_chart, qizheng::ChartBody::JiDu,
                               kMeanApogee, kJd);
        failures += check_body(*apogee_chart, qizheng::ChartBody::LuoHou,
                               kMeanApogee - 180.0, kJd);
        failures += check_body(*apogee_chart, qizheng::ChartBody::YueBei,
                               kMeanApogee, kJd);
    }

    qizheng::ChartOptions swap_options;
    swap_options.swap_luohou_jidu = true;
    const qizheng::ChartRequest swap_request{
        kJd, kJd, qizheng::EarthlyBranch::Xu, swap_options};
    const auto swap_chart = qizheng::build_chart(provider, swap_request);
    if (!swap_chart) {
        std::fprintf(stderr, "swap build_chart: %s\n",
                     swap_chart.error().c_str());
        ++failures;
    } else {
        failures += check_body(*swap_chart, qizheng::ChartBody::LuoHou,
                               kTrueNode, kJd);
        failures += check_body(*swap_chart, qizheng::ChartBody::JiDu,
                               kTrueNode - 180.0, kJd);
        failures += check_body(*swap_chart, qizheng::ChartBody::YueBei,
                               kMeanApogee, kJd);
    }

    qizheng::ChartOptions true_yuebei_options;
    true_yuebei_options.yuebei_model =
        qizheng::YuebeiModel::TrueApogee;
    const qizheng::ChartRequest true_yuebei_request{
        kJd, kJd, qizheng::EarthlyBranch::Xu, true_yuebei_options};
    const auto true_yuebei_chart =
        qizheng::build_chart(provider, true_yuebei_request);
    if (!true_yuebei_chart) {
        std::fprintf(stderr, "true yuebei build_chart: %s\n",
                     true_yuebei_chart.error().c_str());
        ++failures;
    } else {
        failures += check_body(*true_yuebei_chart,
                               qizheng::ChartBody::YueBei,
                               kTrueApogee, kJd);
        failures += check_body(*true_yuebei_chart,
                               qizheng::ChartBody::JiDu,
                               kTrueNode, kJd);
        failures += check_body(*true_yuebei_chart,
                               qizheng::ChartBody::LuoHou,
                               kTrueNode - 180.0, kJd);
    }

    qizheng::ChartOptions apogee_swap_options;
    apogee_swap_options.jidu_model = qizheng::JiduModel::MeanApogee;
    apogee_swap_options.swap_luohou_jidu = true;
    apogee_swap_options.yuebei_model =
        qizheng::YuebeiModel::TrueApogee;
    const qizheng::ChartRequest apogee_swap_request{
        kJd, kJd, qizheng::EarthlyBranch::Xu, apogee_swap_options};
    const auto apogee_swap_chart =
        qizheng::build_chart(provider, apogee_swap_request);
    if (!apogee_swap_chart) {
        std::fprintf(stderr, "apogee swap build_chart: %s\n",
                     apogee_swap_chart.error().c_str());
        ++failures;
    } else {
        failures += check_body(*apogee_swap_chart,
                               qizheng::ChartBody::LuoHou,
                               kMeanApogee, kJd);
        failures += check_body(*apogee_swap_chart,
                               qizheng::ChartBody::JiDu,
                               kMeanApogee - 180.0, kJd);
        failures += check_body(*apogee_swap_chart,
                               qizheng::ChartBody::YueBei,
                               kTrueApogee, kJd);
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

    {
        using qizheng::BranchYinYang;
        constexpr std::array<BranchYinYang, qizheng::kEarthlyBranchCount>
            kExpectedYinYang = {
                BranchYinYang::Yang, BranchYinYang::Yin,
                BranchYinYang::Yang, BranchYinYang::Yin,
                BranchYinYang::Yang, BranchYinYang::Yin,
                BranchYinYang::Yang, BranchYinYang::Yin,
                BranchYinYang::Yang, BranchYinYang::Yin,
                BranchYinYang::Yang, BranchYinYang::Yin,
            };
        bool yin_yang_ok = true;
        for (std::size_t index = 0;
             index < qizheng::kEarthlyBranchCount; ++index) {
            const auto branch =
                static_cast<qizheng::EarthlyBranch>(index);
            const auto actual = qizheng::branch_yin_yang(branch);
            if (!actual || *actual != kExpectedYinYang[index]) {
                yin_yang_ok = false;
            }
        }
        if (!yin_yang_ok ||
            qizheng::branch_yin_yang(
                static_cast<qizheng::EarthlyBranch>(99)) ||
            qizheng::branch_yin_yang_name(BranchYinYang::Yin) != "阴" ||
            qizheng::branch_yin_yang_name(BranchYinYang::Yang) != "阳" ||
            !qizheng::branch_yin_yang_name(
                 static_cast<BranchYinYang>(99)).empty()) {
            std::puts("branch yin-yang mismatch");
            ++failures;
        }
    }

    {
        const auto summary = qizheng::life_self_summary(chart);
        if (!summary) {
            std::fprintf(stderr, "life self summary: %s\n",
                         summary.error().c_str());
            ++failures;
        } else {
            const auto life_ruler =
                qizheng::branch_ruler(chart.life.palace);
            const auto self_ruler =
                qizheng::branch_ruler(chart.self.palace);
            const auto life_degree_ruler =
                qizheng::mansion_ruler(chart.life.position.mansion);
            const auto self_degree_ruler =
                qizheng::mansion_ruler(chart.self.position.mansion);
            const auto life_yin_yang =
                qizheng::branch_yin_yang(chart.life.palace);
            const auto self_yin_yang =
                qizheng::branch_yin_yang(chart.self.palace);
            if (!life_ruler || !self_ruler || !life_degree_ruler ||
                !self_degree_ruler || !life_yin_yang || !self_yin_yang ||
                summary->life.palace != chart.life.palace ||
                summary->life.yin_yang != *life_yin_yang ||
                summary->life.palace_ruler != *life_ruler ||
                summary->life.position.mansion !=
                    chart.life.position.mansion ||
                !near(summary->life.position.degree,
                      chart.life.position.degree, 1e-12) ||
                !near(summary->life.position.ancient_degree,
                      chart.life.position.ancient_degree, 1e-12) ||
                summary->life.degree_ruler != *life_degree_ruler ||
                summary->self.palace != chart.self.palace ||
                summary->self.yin_yang != *self_yin_yang ||
                summary->self.palace_ruler != *self_ruler ||
                summary->self.position.mansion !=
                    chart.self.position.mansion ||
                !near(summary->self.position.degree,
                      chart.self.position.degree, 1e-12) ||
                !near(summary->self.position.ancient_degree,
                      chart.self.position.ancient_degree, 1e-12) ||
                summary->self.degree_ruler != *self_degree_ruler) {
                std::puts("life self summary mismatch");
                ++failures;
            }
        }
    }

    if (hour_self_chart) {
        const auto summary =
            qizheng::life_self_summary(*hour_self_chart);
        const auto& moon = hour_self_chart->bodies[static_cast<
            std::size_t>(qizheng::ChartBody::Moon)];
        const auto self_ruler =
            qizheng::branch_ruler(hour_self_chart->self.palace);
        if (!summary || !self_ruler ||
            summary->self.palace != qizheng::EarthlyBranch::Chen ||
            summary->self.palace_ruler != *self_ruler ||
            summary->self.position.mansion != moon.mansion.mansion ||
            !near(summary->self.position.degree,
                  moon.mansion.degree, 1e-12)) {
            std::puts("hour-to-you life self summary mismatch");
            ++failures;
        }
    }

    {
        const auto expect_summary_error =
            [&](const qizheng::Chart& broken,
                const char* fragment) {
                const auto result =
                    qizheng::life_self_summary(broken);
                if (result ||
                    result.error().find("life self summary") ==
                        std::string::npos ||
                    result.error().find(fragment) ==
                        std::string::npos) {
                    std::fprintf(
                        stderr,
                        "expected life self summary error containing %s\n",
                        fragment);
                    ++failures;
                }
            };
        qizheng::Chart broken = chart;
        broken.life.palace =
            static_cast<qizheng::EarthlyBranch>(99);
        expect_summary_error(broken, "life palace");
        broken = chart;
        broken.self.palace =
            static_cast<qizheng::EarthlyBranch>(99);
        expect_summary_error(broken, "self palace");
        broken = chart;
        broken.life.position.mansion =
            static_cast<qizheng::Mansion>(99);
        expect_summary_error(broken, "life mansion");
        broken = chart;
        broken.self.position.mansion =
            static_cast<qizheng::Mansion>(99);
        expect_summary_error(broken, "self mansion");
        broken = chart;
        broken.life.position.degree = std::nan("");
        expect_summary_error(broken, "life mansion degree");
        broken = chart;
        broken.self.position.degree = 360.0;
        expect_summary_error(broken, "self mansion degree");
        broken = chart;
        broken.life.position.ancient_degree = -1.0;
        expect_summary_error(broken, "life ancient degree");
        broken = chart;
        broken.self.position.ancient_degree = std::nan("");
        expect_summary_error(broken, "self ancient degree");
    }

    {
        qizheng::Chart neutral = chart;
        neutral.life.palace = qizheng::EarthlyBranch::Zi;
        neutral.life.ruler_position_deg = 5.0;
        neutral.self.position.mansion = qizheng::Mansion::Dou;
        neutral.self.position.degree = 20.0;
        for (qizheng::ChartBodyPosition& position : neutral.bodies) {
            position.palace = qizheng::EarthlyBranch::Zi;
            position.mansion.mansion = qizheng::Mansion::Jiao;
            position.house = qizheng::House::Life;
        }
        const auto set_palace =
            [](qizheng::Chart& target, qizheng::ChartBody body,
               qizheng::EarthlyBranch palace) {
                target.bodies[static_cast<std::size_t>(body)].palace =
                    palace;
            };
        const auto set_mansion =
            [](qizheng::Chart& target, qizheng::ChartBody body,
               qizheng::Mansion mansion) {
                target.bodies[static_cast<std::size_t>(body)]
                    .mansion.mansion = mansion;
            };
        const auto set_longitude =
            [](qizheng::Chart& target, qizheng::ChartBody body,
               double value) {
                target.bodies[static_cast<std::size_t>(body)]
                    .ecliptic_longitude_deg = value;
            };
        const auto set_order_longitude =
            [&](qizheng::Chart& target, qizheng::ChartBody body,
                double value) {
                qizheng::ChartBodyPosition& position =
                    target.bodies[static_cast<std::size_t>(body)];
                if (body == qizheng::ChartBody::ZiQi) {
                    const auto mansion = qizheng::locate_mansion(
                        value, target.request.jd_tdb,
                        target.request.options.mansion);
                    if (mansion) {
                        position.mansion = *mansion;
                    }
                } else {
                    position.ecliptic_longitude_deg = value;
                }
            };
        set_palace(neutral, qizheng::ChartBody::Sun,
                   qizheng::EarthlyBranch::You);
        set_palace(neutral, qizheng::ChartBody::Moon,
                   qizheng::EarthlyBranch::Zi);
        set_palace(neutral, qizheng::ChartBody::Mercury,
                   qizheng::EarthlyBranch::You);
        set_palace(neutral, qizheng::ChartBody::Venus,
                   qizheng::EarthlyBranch::Si);
        set_palace(neutral, qizheng::ChartBody::Mars,
                   qizheng::EarthlyBranch::Zi);
        set_palace(neutral, qizheng::ChartBody::Jupiter,
                   qizheng::EarthlyBranch::Wu);
        set_palace(neutral, qizheng::ChartBody::Saturn,
                   qizheng::EarthlyBranch::Chen);
        set_palace(neutral, qizheng::ChartBody::ZiQi,
                   qizheng::EarthlyBranch::Zi);
        set_palace(neutral, qizheng::ChartBody::YueBei,
                   qizheng::EarthlyBranch::Chou);
        set_palace(neutral, qizheng::ChartBody::LuoHou,
                   qizheng::EarthlyBranch::Zi);
        set_palace(neutral, qizheng::ChartBody::JiDu,
                   qizheng::EarthlyBranch::Wu);

        const std::array<std::string_view, 144> kNames = {
            "七政入垣", "五星随月", "五曜环阳", "五曜连珠", "五曜随阳",
            "众曜拱南", "八杀朝天", "出干入坤",
            "出干入巽", "刃临妻位",
            "刃雄守命", "勾陈镇殿", "双鱼戏水", "君臣庆会", "命坐两歧",
            "四余捧月",
            "四余独步",
            "土号太常",
            "土在木宫", "土埋双女", "土好宝瓶", "土孛混杂", "土居水地",
            "土日合照",
            "土水相激", "土罗相会", "土荧相会", "土计掩月", "土金坚实",
            "地雌战室", "天地开明", "天狗临儿", "太乙抱蟾",
            "太白居垣", "孛犯太阳", "孛罗交战", "孤月独明", "孤阳无辅",
            "寒月单行",
            "山泽沉埋", "山泽通气",
            "岁星居垣", "戴天履地", "文武两班", "斗杓指禄",
            "日东月西",
            "日出扶桑", "日到日躔", "日北月南", "日南月北", "日居日位",
            "日居月位", "日帝居阳",
            "日月升殿", "日月失垣", "日月失所", "日月失殿", "日月居垣",
            "日月并明", "日月联辉", "日西月东", "日躔月度",
            "日陷奴宫",
            "月入月垣", "月到日宫", "月升月殿", "月在沧海", "月躔日宿",
            "木入土室", "木入金乡", "木土相克", "木孛符印", "木打宝瓶",
            "木月清贵", "木火文明", "木炁连枝",
            "木罗会合", "木蔽阳光", "木计逢鱼", "朱雀衔符", "水临双女",
            "水乘火位",
            "水土朝北", "水土相会", "水居土室", "水泛白羊", "水润金明",
            "水涵蟾魄", "水清宝瓶",
            "水火相刑", "水火相射", "水计相刑", "泉枯牛壑", "火到金乡",
            "火土会牛",
            "火土高强", "火孛共战", "火孛擎天", "火居水地", "火旺南离",
            "火月同宵", "火烧牛角",
            "火照天门", "火罗犯日", "火金交战", "火金侍月", "炁孛朝斗",
            "炁日同宫", "玄武持旗", "玉女嫦娥", "玉猿守昆", "白虎从驾",
            "祥云捧月", "福宫坐刃", "罗月交辉",
            "罗犯太阳", "罗计中分", "群星朝北", "苍龙入井", "荧惑居垣",
            "虎啸猿吟",
            "计孛交战", "计犯太阳", "身坐两歧",
            "身居福地",
            "身居闲极", "辰星居垣", "金乘火位", "金助月华", "金在木宫",
            "金木同宫", "金水从阳", "金水相涵", "金罗同克", "金莺宿柳", "金计同垣",
            "金骑人马",
            "镇星居垣", "阴阳俱晦", "阴阳得地", "雄破禄宫", "青龙扶砚",
            "风雷相博",
            "风雷鼓舞",
        };
        for (const qizheng::StarPatternMatch& hit :
             qizheng::star_patterns(neutral)) {
            if (std::find(kNames.begin(), kNames.end(), hit.name) !=
                kNames.end()) {
                std::puts(
                    "neutral chart unexpectedly matched named star patterns");
                ++failures;
                break;
            }
        }
        constexpr std::array<std::string_view, 58> kAuspicious = {
            "七政入垣", "出干入巽", "四余独步", "土日合照",
            "土荧相会", "太白居垣", "岁星居垣", "日东月西",
            "日到日躔", "日南月北", "日居日位", "日月升殿",
            "日月居垣", "月入月垣", "月升月殿", "水土朝北",
            "水土相会", "罗计中分", "荧惑居垣", "身居福地",
            "辰星居垣", "镇星居垣", "风雷鼓舞",
            "勾陈镇殿", "朱雀衔符", "玄武持旗", "白虎从驾",
            "青龙扶砚", "天地开明", "山泽通气", "身居闲极",
            "土金坚实", "木火文明", "火土高强",
            "土罗相会", "火月同宵", "金水相涵",
            "金助月华", "阴阳得地", "君臣庆会",
            "五曜连珠", "木月清贵", "出干入坤", "戴天履地",
            "火金侍月", "金计同垣", "水涵蟾魄", "祥云捧月",
            "众曜拱南", "日月并明", "群星朝北", "金水从阳",
            "五曜环阳", "四余捧月", "文武两班", "罗月交辉",
            "五星随月", "五曜随阳",
        };
        constexpr std::array<std::string_view, 47> kInauspicious = {
            "土在木宫", "土居水地", "孛犯太阳", "日居月位",
            "日躔月度", "日陷奴宫", "月到日宫", "月躔日宿",
            "木入土室", "木入金乡", "水乘火位", "水居土室",
            "火到金乡", "火居水地", "炁日同宫", "罗犯太阳",
            "计犯太阳", "金乘火位", "金在木宫", "风雷相博",
            "土计掩月", "木蔽阳光", "火罗犯日",
            "土水相激", "木土相克", "水火相刑", "火金交战",
            "火孛共战", "日北月南", "日西月东", "日月失所",
            "孛罗交战", "计孛交战", "寒月单行",
            "土孛混杂", "山泽沉埋", "金罗同克",
            "刃临妻位", "天狗临儿", "福宫坐刃",
            "地雌战室", "雄破禄宫", "孤阳无辅", "水火相射",
            "日月失垣", "日月失殿", "阴阳俱晦",
        };
        const auto expected_nature =
            [&](std::string_view name) {
                for (const auto item : kAuspicious) {
                    if (item == name) {
                        return qizheng::StarPatternNature::Auspicious;
                    }
                }
                for (const auto item : kInauspicious) {
                    if (item == name) {
                        return qizheng::StarPatternNature::Inauspicious;
                    }
                }
                return qizheng::StarPatternNature::Unclassified;
            };
        if (qizheng::star_pattern_nature_name(
                qizheng::StarPatternNature::Auspicious) != "吉" ||
            qizheng::star_pattern_nature_name(
                qizheng::StarPatternNature::Inauspicious) != "忌" ||
            qizheng::star_pattern_nature_name(
                qizheng::StarPatternNature::Unclassified) != "未分") {
            std::puts("star pattern nature names mismatch");
            ++failures;
        }
        const std::vector<std::pair<
            std::string_view, std::function<void(qizheng::Chart&)>>>
            cases = {
                {"七政入垣",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Sun,
                                qizheng::EarthlyBranch::Wu);
                     set_palace(target, qizheng::ChartBody::Moon,
                                qizheng::EarthlyBranch::Wei);
                     set_palace(target, qizheng::ChartBody::Mercury,
                                qizheng::EarthlyBranch::Si);
                     set_palace(target, qizheng::ChartBody::Venus,
                                qizheng::EarthlyBranch::Chen);
                     set_palace(target, qizheng::ChartBody::Mars,
                                qizheng::EarthlyBranch::Mao);
                     set_palace(target, qizheng::ChartBody::Jupiter,
                                qizheng::EarthlyBranch::Yin);
                     set_palace(target, qizheng::ChartBody::Saturn,
                                qizheng::EarthlyBranch::Zi);
                 }},
                {"出干入巽",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::LuoHou,
                                qizheng::EarthlyBranch::Hai);
                     set_palace(target, qizheng::ChartBody::JiDu,
                                qizheng::EarthlyBranch::Si);
                 }},
                {"四余独步",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::ZiQi,
                                qizheng::EarthlyBranch::Zi);
                     set_palace(target, qizheng::ChartBody::YueBei,
                                qizheng::EarthlyBranch::Chou);
                     set_palace(target, qizheng::ChartBody::LuoHou,
                                qizheng::EarthlyBranch::Yin);
                     set_palace(target, qizheng::ChartBody::JiDu,
                                qizheng::EarthlyBranch::Mao);
                 }},
                {"土在木宫",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Saturn,
                                qizheng::EarthlyBranch::Yin);
                 }},
                {"土埋双女",
                 [&](qizheng::Chart& target) {
                     target.life.palace = qizheng::EarthlyBranch::Si;
                     set_palace(target, qizheng::ChartBody::Saturn,
                                qizheng::EarthlyBranch::Si);
                 }},
                {"土好宝瓶",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Saturn,
                                qizheng::EarthlyBranch::Zi);
                 }},
                {"土居水地",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Saturn,
                                qizheng::EarthlyBranch::Si);
                 }},
                {"土日合照",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Saturn,
                                qizheng::EarthlyBranch::Xu);
                     set_palace(target, qizheng::ChartBody::Sun,
                                qizheng::EarthlyBranch::Xu);
                 }},
                {"土荧相会",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Saturn,
                                qizheng::EarthlyBranch::Chou);
                     set_palace(target, qizheng::ChartBody::Mars,
                                qizheng::EarthlyBranch::Chou);
                 }},
                {"太白居垣",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Venus,
                                qizheng::EarthlyBranch::Chen);
                 }},
                {"孛犯太阳",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Sun,
                                qizheng::EarthlyBranch::Mao);
                     set_palace(target, qizheng::ChartBody::YueBei,
                                qizheng::EarthlyBranch::Mao);
                 }},
                {"岁星居垣",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Jupiter,
                                qizheng::EarthlyBranch::Yin);
                 }},
                {"日东月西",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Sun,
                                qizheng::EarthlyBranch::Yin);
                     set_palace(target, qizheng::ChartBody::Moon,
                                qizheng::EarthlyBranch::Shen);
                 }},
                {"日出扶桑",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Sun,
                                qizheng::EarthlyBranch::Mao);
                 }},
                {"日到日躔",
                 [&](qizheng::Chart& target) {
                     set_mansion(target, qizheng::ChartBody::Sun,
                                 qizheng::Mansion::Xing);
                 }},
                {"日北月南",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Sun,
                                qizheng::EarthlyBranch::Hai);
                     set_palace(target, qizheng::ChartBody::Moon,
                                qizheng::EarthlyBranch::Si);
                 }},
                {"日南月北",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Sun,
                                qizheng::EarthlyBranch::Wu);
                     set_palace(target, qizheng::ChartBody::Moon,
                                qizheng::EarthlyBranch::Zi);
                 }},
                {"日居日位",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Sun,
                                qizheng::EarthlyBranch::Wu);
                 }},
                {"日居月位",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Sun,
                                qizheng::EarthlyBranch::Wei);
                 }},
                {"日帝居阳",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Sun,
                                qizheng::EarthlyBranch::Wu);
                     set_mansion(target, qizheng::ChartBody::Sun,
                                 qizheng::Mansion::Xing);
                 }},
                {"日月升殿",
                 [&](qizheng::Chart& target) {
                     set_mansion(target, qizheng::ChartBody::Sun,
                                 qizheng::Mansion::Fang);
                     set_mansion(target, qizheng::ChartBody::Moon,
                                 qizheng::Mansion::Wei2);
                 }},
                {"日月失所",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Sun,
                                qizheng::EarthlyBranch::Xu);
                     set_palace(target, qizheng::ChartBody::Moon,
                                qizheng::EarthlyBranch::Mao);
                 }},
                {"日月居垣",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Sun,
                                qizheng::EarthlyBranch::Wu);
                     set_palace(target, qizheng::ChartBody::Moon,
                                qizheng::EarthlyBranch::Wei);
                 }},
                {"日西月东",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Sun,
                                qizheng::EarthlyBranch::Shen);
                     set_palace(target, qizheng::ChartBody::Moon,
                                qizheng::EarthlyBranch::Yin);
                 }},
                {"日躔月度",
                 [&](qizheng::Chart& target) {
                     set_mansion(target, qizheng::ChartBody::Sun,
                                 qizheng::Mansion::Wei2);
                 }},
                {"日陷奴宫",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Sun,
                                qizheng::EarthlyBranch::Wei);
                     target.bodies[static_cast<std::size_t>(
                                       qizheng::ChartBody::Sun)]
                         .house = qizheng::House::Servants;
                 }},
                {"月入月垣",
                 [&](qizheng::Chart& target) {
                     set_mansion(target, qizheng::ChartBody::Moon,
                                 qizheng::Mansion::Bi3);
                 }},
                {"月到日宫",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Moon,
                                qizheng::EarthlyBranch::Wu);
                 }},
                {"月升月殿",
                 [&](qizheng::Chart& target) {
                     set_mansion(target, qizheng::ChartBody::Moon,
                                 qizheng::Mansion::Xin);
                 }},
                {"月在沧海",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Moon,
                                qizheng::EarthlyBranch::You);
                 }},
                {"月躔日宿",
                 [&](qizheng::Chart& target) {
                     set_mansion(target, qizheng::ChartBody::Moon,
                                 qizheng::Mansion::Xu);
                 }},
                {"木入土室",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Jupiter,
                                qizheng::EarthlyBranch::Chou);
                 }},
                {"木入金乡",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Jupiter,
                                qizheng::EarthlyBranch::Chen);
                 }},
                {"木孛符印",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Jupiter,
                                qizheng::EarthlyBranch::Wei);
                     set_palace(target, qizheng::ChartBody::YueBei,
                                qizheng::EarthlyBranch::Wei);
                 }},
                {"木打宝瓶",
                 [&](qizheng::Chart& target) {
                     target.life.palace = qizheng::EarthlyBranch::Zi;
                     set_palace(target, qizheng::ChartBody::Jupiter,
                                qizheng::EarthlyBranch::Zi);
                 }},
                {"木罗会合",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Jupiter,
                                qizheng::EarthlyBranch::Yin);
                     set_palace(target, qizheng::ChartBody::LuoHou,
                                qizheng::EarthlyBranch::Yin);
                 }},
                {"水临双女",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Mercury,
                                qizheng::EarthlyBranch::Si);
                 }},
                {"水乘火位",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Mercury,
                                qizheng::EarthlyBranch::Mao);
                 }},
                {"水土朝北",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Mercury,
                                qizheng::EarthlyBranch::Zi);
                     set_palace(target, qizheng::ChartBody::Saturn,
                                qizheng::EarthlyBranch::Zi);
                 }},
                {"水土相会",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Mercury,
                                qizheng::EarthlyBranch::Shen);
                     set_palace(target, qizheng::ChartBody::Saturn,
                                qizheng::EarthlyBranch::Shen);
                 }},
                {"水居土室",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Mercury,
                                qizheng::EarthlyBranch::Chou);
                 }},
                {"水泛白羊",
                 [&](qizheng::Chart& target) {
                     target.life.palace = qizheng::EarthlyBranch::Xu;
                     set_palace(target, qizheng::ChartBody::Mercury,
                                qizheng::EarthlyBranch::Xu);
                 }},
                {"水润金明",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Mercury,
                                qizheng::EarthlyBranch::Chen);
                     set_palace(target, qizheng::ChartBody::Venus,
                                qizheng::EarthlyBranch::Chen);
                 }},
                {"水清宝瓶",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Mercury,
                                qizheng::EarthlyBranch::Zi);
                 }},
                {"泉枯牛壑",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Mercury,
                                qizheng::EarthlyBranch::Chou);
                     set_palace(target, qizheng::ChartBody::Venus,
                                qizheng::EarthlyBranch::Chou);
                 }},
                {"火到金乡",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Mars,
                                qizheng::EarthlyBranch::You);
                 }},
                {"火土会牛",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Mars,
                                qizheng::EarthlyBranch::Chou);
                     set_palace(target, qizheng::ChartBody::Saturn,
                                qizheng::EarthlyBranch::Chou);
                 }},
                {"火居水地",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Mars,
                                qizheng::EarthlyBranch::Shen);
                 }},
                {"火旺南离",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Mars,
                                qizheng::EarthlyBranch::Wu);
                 }},
                {"火烧牛角",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Mars,
                                qizheng::EarthlyBranch::You);
                     set_mansion(target, qizheng::ChartBody::Mars,
                                 qizheng::Mansion::Wei3);
                 }},
                {"火照天门",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Mars,
                                qizheng::EarthlyBranch::Hai);
                     set_mansion(target, qizheng::ChartBody::Mars,
                                 qizheng::Mansion::Shi);
                 }},
                {"炁日同宫",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Sun,
                                qizheng::EarthlyBranch::You);
                     set_palace(target, qizheng::ChartBody::ZiQi,
                                qizheng::EarthlyBranch::You);
                 }},
                {"罗犯太阳",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Sun,
                                qizheng::EarthlyBranch::You);
                     set_palace(target, qizheng::ChartBody::LuoHou,
                                qizheng::EarthlyBranch::You);
                 }},
                {"罗计中分",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::LuoHou,
                                qizheng::EarthlyBranch::Wu);
                     set_palace(target, qizheng::ChartBody::JiDu,
                                qizheng::EarthlyBranch::Zi);
                 }},
                {"荧惑居垣",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Mars,
                                qizheng::EarthlyBranch::Xu);
                 }},
                {"计犯太阳",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Sun,
                                qizheng::EarthlyBranch::You);
                     set_palace(target, qizheng::ChartBody::JiDu,
                                qizheng::EarthlyBranch::You);
                 }},
                {"身居福地",
                 [&](qizheng::Chart& target) {
                     const auto fortune = qizheng::branch_of_house(
                         qizheng::House::Fortune, target.life.palace);
                     if (fortune) {
                         target.self.palace = *fortune;
                     }
                 }},
                {"身居闲极",
                 [&](qizheng::Chart& target) {
                     const auto siblings = qizheng::branch_of_house(
                         qizheng::House::Siblings, target.life.palace);
                     if (siblings) {
                         target.self.palace = *siblings;
                     }
                 }},
                {"辰星居垣",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Mercury,
                                qizheng::EarthlyBranch::Shen);
                 }},
                {"金乘火位",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Venus,
                                qizheng::EarthlyBranch::Mao);
                 }},
                {"金在木宫",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Venus,
                                qizheng::EarthlyBranch::Hai);
                 }},
                {"金水相涵",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Venus,
                                qizheng::EarthlyBranch::Chou);
                     set_palace(target, qizheng::ChartBody::Mercury,
                                qizheng::EarthlyBranch::Chou);
                 }},
                {"金骑人马",
                 [&](qizheng::Chart& target) {
                     target.life.palace = qizheng::EarthlyBranch::Yin;
                 }},
                {"镇星居垣",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Saturn,
                                qizheng::EarthlyBranch::Zi);
                 }},
                {"阴阳得地",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Sun,
                                qizheng::EarthlyBranch::Yin);
                     set_palace(target, qizheng::ChartBody::Moon,
                                qizheng::EarthlyBranch::Hai);
                 }},
                {"风雷相博",
                 [&](qizheng::Chart& target) {
                     target.life.palace = qizheng::EarthlyBranch::Chen;
                     set_palace(target, qizheng::ChartBody::Mercury,
                                qizheng::EarthlyBranch::Mao);
                     set_palace(target, qizheng::ChartBody::Mars,
                                qizheng::EarthlyBranch::Si);
                 }},
                {"风雷鼓舞",
                 [&](qizheng::Chart& target) {
                     target.life.palace = qizheng::EarthlyBranch::Chen;
                     set_palace(target, qizheng::ChartBody::Mercury,
                                qizheng::EarthlyBranch::Si);
                     set_palace(target, qizheng::ChartBody::Mars,
                                qizheng::EarthlyBranch::Mao);
                 }},
                {"土号太常",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Saturn,
                                qizheng::EarthlyBranch::Chou);
                 }},
                {"土水相激",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Saturn,
                                qizheng::EarthlyBranch::Chou);
                     set_palace(target, qizheng::ChartBody::Mercury,
                                qizheng::EarthlyBranch::Chou);
                 }},
                {"土罗相会",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Saturn,
                                qizheng::EarthlyBranch::Chen);
                     set_palace(target, qizheng::ChartBody::LuoHou,
                                qizheng::EarthlyBranch::Chen);
                 }},
                {"天地开明",
                 [&](qizheng::Chart& target) {
                     target.life.palace = qizheng::EarthlyBranch::Shen;
                     set_palace(target, qizheng::ChartBody::Mercury,
                                qizheng::EarthlyBranch::Shen);
                     set_palace(target, qizheng::ChartBody::Jupiter,
                                qizheng::EarthlyBranch::Hai);
                     set_palace(target, qizheng::ChartBody::LuoHou,
                                qizheng::EarthlyBranch::Zi);
                     set_palace(target, qizheng::ChartBody::JiDu,
                                qizheng::EarthlyBranch::Wu);
                 }},
                {"山泽通气",
                 [&](qizheng::Chart& target) {
                     target.life.palace = qizheng::EarthlyBranch::You;
                     set_palace(target, qizheng::ChartBody::Jupiter,
                                qizheng::EarthlyBranch::Yin);
                     set_palace(target, qizheng::ChartBody::Venus,
                                qizheng::EarthlyBranch::You);
                 }},
                {"木土相克",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Jupiter,
                                qizheng::EarthlyBranch::Chou);
                     set_palace(target, qizheng::ChartBody::Saturn,
                                qizheng::EarthlyBranch::Chou);
                 }},
                {"水火相刑",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Mercury,
                                qizheng::EarthlyBranch::You);
                     set_palace(target, qizheng::ChartBody::Mars,
                                qizheng::EarthlyBranch::You);
                 }},
                {"水计相刑",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Mercury,
                                qizheng::EarthlyBranch::Chou);
                     set_palace(target, qizheng::ChartBody::JiDu,
                                qizheng::EarthlyBranch::Chou);
                 }},
                {"火金交战",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Mars,
                                qizheng::EarthlyBranch::You);
                     set_palace(target, qizheng::ChartBody::Venus,
                                qizheng::EarthlyBranch::You);
                 }},
                {"玉女嫦娥",
                 [&](qizheng::Chart& target) {
                     set_mansion(target, qizheng::ChartBody::Mercury,
                                 qizheng::Mansion::Zhen);
                     set_mansion(target, qizheng::ChartBody::Moon,
                                 qizheng::Mansion::Zhang);
                     target.life.position.mansion = qizheng::Mansion::Ji;
                 }},
                {"虎啸猿吟",
                 [&](qizheng::Chart& target) {
                     target.life.palace = qizheng::EarthlyBranch::Hai;
                     set_mansion(target, qizheng::ChartBody::Jupiter,
                                 qizheng::Mansion::Wei1);
                     set_mansion(target, qizheng::ChartBody::Mars,
                                 qizheng::Mansion::Zi);
                 }},
                {"火孛共战",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Mars,
                                qizheng::EarthlyBranch::Chou);
                     set_palace(target, qizheng::ChartBody::YueBei,
                                qizheng::EarthlyBranch::Chou);
                 }},
                {"双鱼戏水",
                 [&](qizheng::Chart& target) {
                     target.life.palace = qizheng::EarthlyBranch::Hai;
                     target.life.position.mansion =
                         qizheng::Mansion::Bi;
                     set_palace(target, qizheng::ChartBody::Mercury,
                                qizheng::EarthlyBranch::Hai);
                     set_mansion(target, qizheng::ChartBody::Mercury,
                                 qizheng::Mansion::Bi);
                 }},
                {"火孛擎天",
                 [&](qizheng::Chart& target) {
                     set_mansion(target, qizheng::ChartBody::Mars,
                                 qizheng::Mansion::Shi);
                     set_mansion(target, qizheng::ChartBody::YueBei,
                                 qizheng::Mansion::Bi);
                 }},
                {"君臣庆会",
                 [&](qizheng::Chart& target) {
                     target.life.palace = qizheng::EarthlyBranch::Wu;
                     set_palace(target, qizheng::ChartBody::Sun,
                                qizheng::EarthlyBranch::Wu);
                     set_palace(target, qizheng::ChartBody::Moon,
                                qizheng::EarthlyBranch::Wei);
                 }},
                {"孛罗交战",
                 [&](qizheng::Chart& target) {
                     target.life.palace = qizheng::EarthlyBranch::Zi;
                     set_palace(target, qizheng::ChartBody::YueBei,
                                qizheng::EarthlyBranch::Chou);
                     set_palace(target, qizheng::ChartBody::LuoHou,
                                qizheng::EarthlyBranch::Chou);
                 }},
                {"计孛交战",
                 [&](qizheng::Chart& target) {
                     target.life.palace = qizheng::EarthlyBranch::Zi;
                     set_palace(target, qizheng::ChartBody::JiDu,
                                qizheng::EarthlyBranch::Chou);
                     set_palace(target, qizheng::ChartBody::YueBei,
                                qizheng::EarthlyBranch::Chou);
                 }},
                {"五曜连珠",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Jupiter,
                                qizheng::EarthlyBranch::Yin);
                     set_palace(target, qizheng::ChartBody::Mars,
                                qizheng::EarthlyBranch::Chou);
                     set_palace(target, qizheng::ChartBody::Saturn,
                                qizheng::EarthlyBranch::Zi);
                     set_palace(target, qizheng::ChartBody::Venus,
                                qizheng::EarthlyBranch::Hai);
                     set_palace(target, qizheng::ChartBody::Mercury,
                                qizheng::EarthlyBranch::Xu);
                 }},
                {"出干入坤",
                 [&](qizheng::Chart& target) {
                     target.life.palace = qizheng::EarthlyBranch::Hai;
                     set_palace(target, qizheng::ChartBody::Moon,
                                qizheng::EarthlyBranch::Hai);
                     set_palace(target, qizheng::ChartBody::Mars,
                                qizheng::EarthlyBranch::Xu);
                     set_palace(target, qizheng::ChartBody::Venus,
                                qizheng::EarthlyBranch::You);
                     set_palace(target, qizheng::ChartBody::Sun,
                                qizheng::EarthlyBranch::Shen);
                 }},
                {"戴天履地",
                 [&](qizheng::Chart& target) {
                     target.life.palace = qizheng::EarthlyBranch::Hai;
                     set_palace(target, qizheng::ChartBody::Moon,
                                qizheng::EarthlyBranch::Shen);
                 }},
                {"苍龙入井",
                 [&](qizheng::Chart& target) {
                     target.life.position.mansion =
                         qizheng::Mansion::Kang;
                     set_mansion(target, qizheng::ChartBody::Venus,
                                 qizheng::Mansion::Jing);
                 }},
                {"火金侍月",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Mars,
                                qizheng::EarthlyBranch::Chou);
                     set_palace(target, qizheng::ChartBody::Venus,
                                qizheng::EarthlyBranch::Chou);
                     set_palace(target, qizheng::ChartBody::Moon,
                                qizheng::EarthlyBranch::Chou);
                 }},
                {"金莺宿柳",
                 [&](qizheng::Chart& target) {
                     target.life.palace =
                         qizheng::EarthlyBranch::You;
                     set_palace(target, qizheng::ChartBody::Venus,
                                qizheng::EarthlyBranch::You);
                     set_mansion(target, qizheng::ChartBody::Venus,
                                 qizheng::Mansion::Liu);
                 }},
                {"金计同垣",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Venus,
                                qizheng::EarthlyBranch::Chou);
                     set_palace(target, qizheng::ChartBody::JiDu,
                                qizheng::EarthlyBranch::Chou);
                 }},
                {"土孛混杂",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Saturn,
                                qizheng::EarthlyBranch::Chou);
                     set_palace(target, qizheng::ChartBody::YueBei,
                                qizheng::EarthlyBranch::Chou);
                 }},
                {"山泽沉埋",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Venus,
                                qizheng::EarthlyBranch::Yin);
                     set_palace(target, qizheng::ChartBody::Jupiter,
                                qizheng::EarthlyBranch::You);
                 }},
                {"金罗同克",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Venus,
                                qizheng::EarthlyBranch::Wei);
                     set_palace(target, qizheng::ChartBody::LuoHou,
                                qizheng::EarthlyBranch::Wei);
                 }},
                {"水涵蟾魄",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Mercury,
                                qizheng::EarthlyBranch::Wei);
                     set_palace(target, qizheng::ChartBody::Moon,
                                qizheng::EarthlyBranch::Wei);
                 }},
                {"炁孛朝斗",
                 [&](qizheng::Chart& target) {
                     set_mansion(target, qizheng::ChartBody::ZiQi,
                                 qizheng::Mansion::Dou);
                     set_mansion(target, qizheng::ChartBody::YueBei,
                                 qizheng::Mansion::Dou);
                 }},
                {"玉猿守昆",
                 [&](qizheng::Chart& target) {
                     target.life.position.mansion =
                         qizheng::Mansion::Shen;
                     set_palace(target, qizheng::ChartBody::Mercury,
                                qizheng::EarthlyBranch::Wu);
                     set_palace(target, qizheng::ChartBody::Sun,
                                qizheng::EarthlyBranch::Wu);
                     set_mansion(target, qizheng::ChartBody::Mercury,
                                 qizheng::Mansion::Shen);
                 }},
                {"孤阳无辅",
                 [&](qizheng::Chart& target) {
                     for (qizheng::ChartBodyPosition& position :
                          target.bodies) {
                         position.palace =
                             qizheng::EarthlyBranch::Chou;
                     }
                     set_palace(target, qizheng::ChartBody::Sun,
                                qizheng::EarthlyBranch::Wu);
                 }},
                {"水火相射",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Mercury,
                                qizheng::EarthlyBranch::Wu);
                     set_palace(target, qizheng::ChartBody::Mars,
                                qizheng::EarthlyBranch::Zi);
                 }},
                {"日月失垣",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Sun,
                                qizheng::EarthlyBranch::Wei);
                     set_palace(target, qizheng::ChartBody::Moon,
                                qizheng::EarthlyBranch::Wu);
                 }},
                {"日月失殿",
                 [&](qizheng::Chart& target) {
                     set_mansion(target, qizheng::ChartBody::Sun,
                                 qizheng::Mansion::Xin);
                     set_mansion(target, qizheng::ChartBody::Moon,
                                 qizheng::Mansion::Xing);
                 }},
                {"日月联辉",
                 [&](qizheng::Chart& target) {
                     for (const qizheng::ChartBody body :
                          {qizheng::ChartBody::Sun,
                           qizheng::ChartBody::Moon,
                           qizheng::ChartBody::Mercury,
                           qizheng::ChartBody::Venus,
                           qizheng::ChartBody::Mars,
                           qizheng::ChartBody::Jupiter,
                           qizheng::ChartBody::Saturn}) {
                         set_palace(target, body,
                                    qizheng::EarthlyBranch::Wu);
                     }
                 }},
                {"众曜拱南",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Sun,
                                qizheng::EarthlyBranch::Si);
                     set_palace(target, qizheng::ChartBody::Moon,
                                qizheng::EarthlyBranch::Wu);
                     set_palace(target, qizheng::ChartBody::Mercury,
                                qizheng::EarthlyBranch::Wei);
                     set_palace(target, qizheng::ChartBody::Venus,
                                qizheng::EarthlyBranch::Si);
                     set_palace(target, qizheng::ChartBody::Mars,
                                qizheng::EarthlyBranch::Wu);
                     set_palace(target, qizheng::ChartBody::Jupiter,
                                qizheng::EarthlyBranch::Wei);
                     set_palace(target, qizheng::ChartBody::Saturn,
                                qizheng::EarthlyBranch::Si);
                 }},
                {"群星朝北",
                 [&](qizheng::Chart& target) {
                     target.life.palace = qizheng::EarthlyBranch::Wu;
                     set_palace(target, qizheng::ChartBody::Sun,
                                qizheng::EarthlyBranch::Hai);
                     set_palace(target, qizheng::ChartBody::Moon,
                                qizheng::EarthlyBranch::Zi);
                     set_palace(target, qizheng::ChartBody::Mercury,
                                qizheng::EarthlyBranch::Chou);
                     set_palace(target, qizheng::ChartBody::Venus,
                                qizheng::EarthlyBranch::Hai);
                     set_palace(target, qizheng::ChartBody::Mars,
                                qizheng::EarthlyBranch::Zi);
                     set_palace(target, qizheng::ChartBody::Jupiter,
                                qizheng::EarthlyBranch::Chou);
                     set_palace(target, qizheng::ChartBody::Saturn,
                                qizheng::EarthlyBranch::Hai);
                 }},
                {"木炁连枝",
                 [&](qizheng::Chart& target) {
                     target.life.palace = qizheng::EarthlyBranch::Shen;
                     set_palace(target, qizheng::ChartBody::Jupiter,
                                qizheng::EarthlyBranch::Hai);
                     set_palace(target, qizheng::ChartBody::ZiQi,
                                qizheng::EarthlyBranch::Hai);
                     set_palace(target, qizheng::ChartBody::YueBei,
                                qizheng::EarthlyBranch::Hai);
                 }},
                {"木计逢鱼",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Jupiter,
                                qizheng::EarthlyBranch::Hai);
                     set_palace(target, qizheng::ChartBody::JiDu,
                                qizheng::EarthlyBranch::Hai);
                 }},
                {"金水从阳",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Sun,
                                qizheng::EarthlyBranch::Wu);
                     set_palace(target, qizheng::ChartBody::Venus,
                                qizheng::EarthlyBranch::Wu);
                     set_palace(target, qizheng::ChartBody::Mercury,
                                qizheng::EarthlyBranch::Wu);
                 }},
                {"五曜环阳",
                 [&](qizheng::Chart& target) {
                     set_order_longitude(target, qizheng::ChartBody::Sun,
                                         10.0);
                     set_order_longitude(target, qizheng::ChartBody::Mercury,
                                         20.0);
                     set_order_longitude(target, qizheng::ChartBody::Venus,
                                         30.0);
                     set_order_longitude(target, qizheng::ChartBody::Mars,
                                         40.0);
                     set_order_longitude(target, qizheng::ChartBody::Jupiter,
                                         50.0);
                     set_order_longitude(target, qizheng::ChartBody::Saturn,
                                         60.0);
                     set_order_longitude(target, qizheng::ChartBody::ZiQi,
                                         100.0);
                     set_order_longitude(target, qizheng::ChartBody::Moon,
                                         200.0);
                     set_order_longitude(target, qizheng::ChartBody::YueBei,
                                         210.0);
                     set_order_longitude(target, qizheng::ChartBody::LuoHou,
                                         220.0);
                     set_order_longitude(target, qizheng::ChartBody::JiDu,
                                         230.0);
                 }},
                {"四余捧月",
                 [&](qizheng::Chart& target) {
                     set_order_longitude(target, qizheng::ChartBody::Moon,
                                         10.0);
                     set_order_longitude(target, qizheng::ChartBody::ZiQi,
                                         20.0);
                     set_order_longitude(target, qizheng::ChartBody::YueBei,
                                         30.0);
                     set_order_longitude(target, qizheng::ChartBody::LuoHou,
                                         40.0);
                     set_order_longitude(target, qizheng::ChartBody::JiDu,
                                         50.0);
                     set_order_longitude(target, qizheng::ChartBody::Sun,
                                         100.0);
                     set_order_longitude(target, qizheng::ChartBody::Mercury,
                                         110.0);
                     set_order_longitude(target, qizheng::ChartBody::Venus,
                                         120.0);
                     set_order_longitude(target, qizheng::ChartBody::Mars,
                                         130.0);
                     set_order_longitude(target, qizheng::ChartBody::Jupiter,
                                         140.0);
                     set_order_longitude(target, qizheng::ChartBody::Saturn,
                                         150.0);
                 }},
                {"文武两班",
                 [&](qizheng::Chart& target) {
                     set_order_longitude(target, qizheng::ChartBody::Sun,
                                         10.0);
                     set_order_longitude(target, qizheng::ChartBody::Moon,
                                         20.0);
                     set_order_longitude(target, qizheng::ChartBody::Mercury,
                                         30.0);
                     set_order_longitude(target, qizheng::ChartBody::Venus,
                                         40.0);
                     set_order_longitude(target, qizheng::ChartBody::Mars,
                                         50.0);
                     set_order_longitude(target, qizheng::ChartBody::Jupiter,
                                         60.0);
                     set_order_longitude(target, qizheng::ChartBody::Saturn,
                                         70.0);
                     set_order_longitude(target, qizheng::ChartBody::ZiQi,
                                         200.0);
                     set_order_longitude(target, qizheng::ChartBody::YueBei,
                                         210.0);
                     set_order_longitude(target, qizheng::ChartBody::LuoHou,
                                         220.0);
                     set_order_longitude(target, qizheng::ChartBody::JiDu,
                                         230.0);
                     set_palace(target, qizheng::ChartBody::Sun,
                                qizheng::EarthlyBranch::Shen);
                     set_palace(target, qizheng::ChartBody::LuoHou,
                                qizheng::EarthlyBranch::Yin);
                 }},
                {"命坐两歧",
                 [&](qizheng::Chart& target) {
                     target.life.ruler_position_deg = 0.5;
                 }},
                {"身坐两歧",
                 [&](qizheng::Chart& target) {
                     target.self.position.mansion =
                         qizheng::Mansion::Fang;
                     target.self.position.degree = 0.5;
                 }},
                {"八杀朝天",
                 [&](qizheng::Chart& target) {
                     target.life.palace = qizheng::EarthlyBranch::Xu;
                     set_palace(target, qizheng::ChartBody::Mars,
                                qizheng::EarthlyBranch::Xu);
                 }},
                {"金木同宫",
                 [&](qizheng::Chart& target) {
                     set_palace(target, qizheng::ChartBody::Venus,
                                qizheng::EarthlyBranch::Wu);
                     set_palace(target, qizheng::ChartBody::Jupiter,
                                qizheng::EarthlyBranch::Wu);
                 }},
            };
        if (cases.size() != 114) {
            std::puts("star pattern test list mismatch");
            ++failures;
        }
        for (const auto& [expected_name, apply] : cases) {
            qizheng::Chart candidate = neutral;
            apply(candidate);
            const auto hits = qizheng::star_patterns(candidate);
            bool found = false;
            int previous = -1;
            bool ordered = true;
            bool nature_ok = true;
            for (const qizheng::StarPatternMatch& hit : hits) {
                const bool parameterized_name =
                    hit.name.starts_with("日月拱") ||
                    hit.name.starts_with("日月夹") ||
                    hit.name.starts_with("命临") ||
                    hit.name.starts_with("命居") ||
                    hit.name.starts_with("命入") ||
                    hit.name.starts_with("命坐") ||
                    hit.name.starts_with("命安") ||
                    hit.name.starts_with("命登") ||
                    hit.name.starts_with("身居") ||
                    hit.name.starts_with("身临") ||
                    hit.name.starts_with("身入") ||
                    hit.name.starts_with("身坐") ||
                    hit.name.starts_with("财") ||
                    hit.name.starts_with("田") ||
                    hit.name.starts_with("官") ||
                    hit.name.starts_with("福") ||
                    hit.name.starts_with("妻") ||
                    hit.name.starts_with("子") ||
                    hit.name.starts_with("嗣") ||
                    hit.name.starts_with("禄");
                const bool named_entry =
                    std::find(kNames.begin(), kNames.end(), hit.name) !=
                    kNames.end();
                if (parameterized_name && !named_entry) {
                    // 参数化展开由后面的专项用例单独核对，
                    // 不计入 144 条命名条目的固定顺序与分类断言。
                    if (hit.rule.empty()) {
                        ordered = false;
                    }
                    continue;
                }
                if (hit.nature != expected_nature(hit.name)) {
                    nature_ok = false;
                }
                std::size_t index = 0;
                while (index < kNames.size() &&
                       kNames[index] != hit.name) {
                    ++index;
                }
                if (index == kNames.size() || hit.rule.empty() ||
                    static_cast<int>(index) <= previous) {
                    ordered = false;
                }
                previous = static_cast<int>(index);
                if (hit.name == expected_name) {
                    found = true;
                }
            }
            if (!found || !ordered || !nature_ok) {
                std::fprintf(stderr,
                             "star pattern case %.*s mismatch\n",
                             static_cast<int>(expected_name.size()),
                             expected_name.data());
                ++failures;
            }
        }
        qizheng::Chart broken = neutral;
        set_palace(broken, qizheng::ChartBody::Sun,
                   qizheng::EarthlyBranch::Wu);
        for (const qizheng::StarPatternMatch& hit :
             qizheng::star_patterns(broken)) {
            if (hit.name == "七政入垣") {
                std::puts("partial seven-regent pattern matched");
                ++failures;
                break;
            }
        }
        qizheng::Chart shared_four = neutral;
        set_palace(shared_four, qizheng::ChartBody::ZiQi,
                   qizheng::EarthlyBranch::Zi);
        set_palace(shared_four, qizheng::ChartBody::YueBei,
                   qizheng::EarthlyBranch::Zi);
        set_palace(shared_four, qizheng::ChartBody::LuoHou,
                   qizheng::EarthlyBranch::Yin);
        set_palace(shared_four, qizheng::ChartBody::JiDu,
                   qizheng::EarthlyBranch::Mao);
        for (const qizheng::StarPatternMatch& hit :
             qizheng::star_patterns(shared_four)) {
            if (hit.name == "四余独步") {
                std::puts("shared-palace four-remainders matched");
                ++failures;
                break;
            }
        }
        {
            const auto has_pattern =
                [](const std::vector<qizheng::StarPatternMatch>& hits,
                   std::string_view name) {
                    for (const qizheng::StarPatternMatch& hit : hits) {
                        if (hit.name == name) {
                            return true;
                        }
                    }
                    return false;
                };
            qizheng::Chart broken_sun_ring = neutral;
            set_order_longitude(broken_sun_ring,
                                qizheng::ChartBody::Sun, 10.0);
            set_order_longitude(broken_sun_ring,
                                qizheng::ChartBody::Mercury, 20.0);
            set_order_longitude(broken_sun_ring,
                                qizheng::ChartBody::ZiQi, 25.0);
            set_order_longitude(broken_sun_ring,
                                qizheng::ChartBody::Venus, 30.0);
            set_order_longitude(broken_sun_ring,
                                qizheng::ChartBody::Mars, 40.0);
            set_order_longitude(broken_sun_ring,
                                qizheng::ChartBody::Jupiter, 50.0);
            set_order_longitude(broken_sun_ring,
                                qizheng::ChartBody::Saturn, 60.0);
            set_order_longitude(broken_sun_ring,
                                qizheng::ChartBody::Moon, 200.0);
            set_order_longitude(broken_sun_ring,
                                qizheng::ChartBody::YueBei, 210.0);
            set_order_longitude(broken_sun_ring,
                                qizheng::ChartBody::LuoHou, 220.0);
            set_order_longitude(broken_sun_ring,
                                qizheng::ChartBody::JiDu, 230.0);
            qizheng::Chart broken_moon_ring = neutral;
            set_order_longitude(broken_moon_ring,
                                qizheng::ChartBody::Moon, 10.0);
            set_order_longitude(broken_moon_ring,
                                qizheng::ChartBody::ZiQi, 20.0);
            set_order_longitude(broken_moon_ring,
                                qizheng::ChartBody::YueBei, 30.0);
            set_order_longitude(broken_moon_ring,
                                qizheng::ChartBody::LuoHou, 40.0);
            set_order_longitude(broken_moon_ring,
                                qizheng::ChartBody::JiDu, 50.0);
            set_order_longitude(broken_moon_ring,
                                qizheng::ChartBody::Sun, 25.0);
            set_order_longitude(broken_moon_ring,
                                qizheng::ChartBody::Mercury, 110.0);
            set_order_longitude(broken_moon_ring,
                                qizheng::ChartBody::Venus, 120.0);
            set_order_longitude(broken_moon_ring,
                                qizheng::ChartBody::Mars, 130.0);
            set_order_longitude(broken_moon_ring,
                                qizheng::ChartBody::Jupiter, 140.0);
            set_order_longitude(broken_moon_ring,
                                qizheng::ChartBody::Saturn, 150.0);
            if (has_pattern(qizheng::star_patterns(broken_sun_ring),
                            "五曜环阳") ||
                has_pattern(qizheng::star_patterns(broken_moon_ring),
                            "四余捧月")) {
                std::puts("contiguous five-planets/four-remainders mismatch");
                ++failures;
            }

            const auto set_seven_link = [&](qizheng::Chart& target,
                                            double first) {
                constexpr std::array<qizheng::ChartBody, 7> bodies = {
                    qizheng::ChartBody::Sun,
                    qizheng::ChartBody::Moon,
                    qizheng::ChartBody::Mercury,
                    qizheng::ChartBody::Venus,
                    qizheng::ChartBody::Mars,
                    qizheng::ChartBody::Jupiter,
                    qizheng::ChartBody::Saturn};
                for (std::size_t index = 0; index < bodies.size();
                     ++index) {
                    set_order_longitude(
                        target, bodies[index],
                        first + static_cast<double>(index) * 10.0);
                }
                set_order_longitude(target, qizheng::ChartBody::ZiQi, 200.0);
                set_order_longitude(target, qizheng::ChartBody::YueBei, 210.0);
                set_order_longitude(target, qizheng::ChartBody::LuoHou, 220.0);
                set_order_longitude(target, qizheng::ChartBody::JiDu, 230.0);
            };
            qizheng::Chart bad_sun_direction = neutral;
            set_seven_link(bad_sun_direction, 10.0);
            set_palace(bad_sun_direction, qizheng::ChartBody::Sun,
                       qizheng::EarthlyBranch::Zi);
            set_palace(bad_sun_direction, qizheng::ChartBody::LuoHou,
                       qizheng::EarthlyBranch::Yin);
            qizheng::Chart bad_luo_direction = neutral;
            set_seven_link(bad_luo_direction, 10.0);
            set_palace(bad_luo_direction, qizheng::ChartBody::Sun,
                       qizheng::EarthlyBranch::Shen);
            set_palace(bad_luo_direction, qizheng::ChartBody::LuoHou,
                       qizheng::EarthlyBranch::Wu);
            qizheng::Chart broken_seven = neutral;
            set_seven_link(broken_seven, 10.0);
            set_order_longitude(broken_seven, qizheng::ChartBody::LuoHou,
                                15.0);
            set_palace(broken_seven, qizheng::ChartBody::Sun,
                       qizheng::EarthlyBranch::Shen);
            set_palace(broken_seven, qizheng::ChartBody::LuoHou,
                       qizheng::EarthlyBranch::Yin);
            qizheng::Chart wrapped_seven = neutral;
            set_seven_link(wrapped_seven, 300.0);
            set_order_longitude(wrapped_seven, qizheng::ChartBody::Saturn,
                                5.0);
            set_order_longitude(wrapped_seven, qizheng::ChartBody::ZiQi,
                                100.0);
            set_order_longitude(wrapped_seven, qizheng::ChartBody::YueBei,
                                110.0);
            set_order_longitude(wrapped_seven, qizheng::ChartBody::LuoHou,
                                120.0);
            set_order_longitude(wrapped_seven, qizheng::ChartBody::JiDu,
                                130.0);
            set_palace(wrapped_seven, qizheng::ChartBody::Sun,
                       qizheng::EarthlyBranch::Shen);
            set_palace(wrapped_seven, qizheng::ChartBody::LuoHou,
                       qizheng::EarthlyBranch::Yin);
            if (has_pattern(qizheng::star_patterns(bad_sun_direction),
                            "文武两班") ||
                has_pattern(qizheng::star_patterns(bad_luo_direction),
                            "文武两班") ||
                has_pattern(qizheng::star_patterns(broken_seven),
                            "文武两班") ||
                !has_pattern(qizheng::star_patterns(wrapped_seven),
                             "文武两班")) {
                std::puts("seven-regent contiguous pattern mismatch");
                ++failures;
            }
            qizheng::Chart life_palace_edge = neutral;
            life_palace_edge.life.ruler_position_deg = 22.05;
            qizheng::Chart life_mansion_edge = neutral;
            life_mansion_edge.life.ruler_position_deg = 0.5;
            qizheng::Chart life_no_edge = neutral;
            life_no_edge.life.ruler_position_deg = 5.0;
            qizheng::Chart self_palace_edge = neutral;
            self_palace_edge.self.position.mansion =
                qizheng::Mansion::Dou;
            self_palace_edge.self.position.degree = 3.548;
            qizheng::Chart self_mansion_edge = neutral;
            self_mansion_edge.self.position.mansion =
                qizheng::Mansion::Fang;
            self_mansion_edge.self.position.degree = 0.5;
            qizheng::Chart self_no_edge = neutral;
            self_no_edge.self.position.mansion = qizheng::Mansion::Dou;
            self_no_edge.self.position.degree = 20.0;
            if (!has_pattern(qizheng::star_patterns(life_palace_edge),
                             "命坐两歧") ||
                !has_pattern(qizheng::star_patterns(life_mansion_edge),
                             "命坐两歧") ||
                has_pattern(qizheng::star_patterns(life_no_edge),
                            "命坐两歧") ||
                !has_pattern(qizheng::star_patterns(self_palace_edge),
                             "身坐两歧") ||
                !has_pattern(qizheng::star_patterns(self_mansion_edge),
                             "身坐两歧") ||
                has_pattern(qizheng::star_patterns(self_no_edge),
                            "身坐两歧")) {
                std::puts("two-fork boundary pattern mismatch");
                ++failures;
            }
            qizheng::Chart bafang_xu = neutral;
            bafang_xu.life.palace = qizheng::EarthlyBranch::Xu;
            set_palace(bafang_xu, qizheng::ChartBody::Mars,
                       qizheng::EarthlyBranch::Xu);
            qizheng::Chart bafang_hai = neutral;
            bafang_hai.life.palace = qizheng::EarthlyBranch::Hai;
            set_palace(bafang_hai, qizheng::ChartBody::Venus,
                       qizheng::EarthlyBranch::Hai);
            qizheng::Chart bafang_wei = neutral;
            bafang_wei.life.palace = qizheng::EarthlyBranch::Wei;
            set_palace(bafang_wei, qizheng::ChartBody::Saturn,
                       qizheng::EarthlyBranch::Wei);
            qizheng::Chart bafang_chen = neutral;
            bafang_chen.life.palace = qizheng::EarthlyBranch::Chen;
            set_palace(bafang_chen, qizheng::ChartBody::Venus,
                       qizheng::EarthlyBranch::Chen);
            qizheng::Chart bafang_no_ruler = neutral;
            bafang_no_ruler.life.palace = qizheng::EarthlyBranch::Xu;
            qizheng::Chart bafang_other_life = neutral;
            bafang_other_life.life.palace = qizheng::EarthlyBranch::Zi;
            set_palace(bafang_other_life, qizheng::ChartBody::Mercury,
                       qizheng::EarthlyBranch::Zi);
            qizheng::Chart jin_mu_different = neutral;
            set_palace(jin_mu_different, qizheng::ChartBody::Venus,
                       qizheng::EarthlyBranch::Wu);
            set_palace(jin_mu_different, qizheng::ChartBody::Jupiter,
                       qizheng::EarthlyBranch::Wei);
            if (!has_pattern(qizheng::star_patterns(bafang_xu),
                             "八杀朝天") ||
                !has_pattern(qizheng::star_patterns(bafang_hai),
                             "八杀朝天") ||
                !has_pattern(qizheng::star_patterns(bafang_wei),
                             "八杀朝天") ||
                !has_pattern(qizheng::star_patterns(bafang_chen),
                             "八杀朝天") ||
                has_pattern(qizheng::star_patterns(bafang_no_ruler),
                            "八杀朝天") ||
                has_pattern(qizheng::star_patterns(bafang_other_life),
                            "八杀朝天") ||
                has_pattern(qizheng::star_patterns(jin_mu_different),
                            "金木同宫")) {
                std::puts("bafang/jinmu star pattern mismatch");
                ++failures;
            }
        }
        {
            struct SunMoonHouseCase {
                qizheng::House house;
                std::string_view arch_name;
                std::string_view flank_name;
                qizheng::StarPatternNature nature;
            };
            constexpr std::array<SunMoonHouseCase, 12>
                sun_moon_house_cases = {{
                    {qizheng::House::Life, "日月拱命", "日月夹命",
                     qizheng::StarPatternNature::Auspicious},
                    {qizheng::House::Wealth, "日月拱财", "日月夹财",
                     qizheng::StarPatternNature::Auspicious},
                    {qizheng::House::Property, "日月拱田", "日月夹田",
                     qizheng::StarPatternNature::Auspicious},
                    {qizheng::House::Career, "日月拱官", "日月夹官",
                     qizheng::StarPatternNature::Auspicious},
                    {qizheng::House::Fortune, "日月拱福", "日月夹福",
                     qizheng::StarPatternNature::Auspicious},
                    {qizheng::House::Spouse, "日月拱妻", "日月夹妻",
                     qizheng::StarPatternNature::Auspicious},
                    {qizheng::House::Children, "日月拱嗣", "日月夹嗣",
                     qizheng::StarPatternNature::Auspicious},
                    {qizheng::House::Servants, "日月拱奴仆", "日月夹奴仆",
                     qizheng::StarPatternNature::Inauspicious},
                    {qizheng::House::Health, "日月拱疾厄", "日月夹疾厄",
                     qizheng::StarPatternNature::Inauspicious},
                    {qizheng::House::Travel, "日月拱迁移", "日月夹迁移",
                     qizheng::StarPatternNature::Inauspicious},
                    {qizheng::House::Siblings, "日月拱兄弟", "日月夹兄弟",
                     qizheng::StarPatternNature::Inauspicious},
                    {qizheng::House::Appearance, "日月拱相貌", "日月夹相貌",
                     qizheng::StarPatternNature::Inauspicious},
                }};
            const auto shifted_branch =
                [](qizheng::EarthlyBranch branch, int offset) {
                    constexpr int count =
                        static_cast<int>(qizheng::kEarthlyBranchCount);
                    int index =
                        (static_cast<int>(branch) + offset) % count;
                    if (index < 0) {
                        index += count;
                    }
                    return static_cast<qizheng::EarthlyBranch>(index);
                };
            const auto sun_moon_family_names =
                [&](const std::vector<qizheng::StarPatternMatch>& hits) {
                    std::vector<std::string_view> names;
                    for (const qizheng::StarPatternMatch& hit : hits) {
                        for (const SunMoonHouseCase& candidate :
                             sun_moon_house_cases) {
                            if (hit.name == candidate.arch_name ||
                                hit.name == candidate.flank_name) {
                                names.push_back(hit.name);
                                break;
                            }
                        }
                    }
                    return names;
                };
            for (const SunMoonHouseCase& item : sun_moon_house_cases) {
                const auto target = qizheng::branch_of_house(
                    item.house, qizheng::EarthlyBranch::Zi);
                if (!target) {
                    std::puts("sun-moon house target missing");
                    ++failures;
                    continue;
                }
                for (const bool reverse : {false, true}) {
                    qizheng::Chart arch = neutral;
                    arch.life.palace = qizheng::EarthlyBranch::Zi;
                    set_palace(arch, qizheng::ChartBody::Sun,
                               shifted_branch(*target, reverse ? -4 : 4));
                    set_palace(arch, qizheng::ChartBody::Moon,
                               shifted_branch(*target, reverse ? 4 : -4));
                    const auto arch_hits = qizheng::star_patterns(arch);
                    const auto arch_names =
                        sun_moon_family_names(arch_hits);
                    bool arch_nature = false;
                    for (const qizheng::StarPatternMatch& hit :
                         arch_hits) {
                        if (hit.name == item.arch_name) {
                            arch_nature = hit.nature == item.nature;
                        }
                    }
                    if (arch_names.size() != 1 ||
                        arch_names[0] != item.arch_name ||
                        !arch_nature) {
                        std::puts("sun-moon arch star pattern mismatch");
                        ++failures;
                    }

                    qizheng::Chart flank = neutral;
                    flank.life.palace = qizheng::EarthlyBranch::Zi;
                    set_palace(flank, qizheng::ChartBody::Sun,
                               shifted_branch(*target, reverse ? -1 : 1));
                    set_palace(flank, qizheng::ChartBody::Moon,
                               shifted_branch(*target, reverse ? 1 : -1));
                    const auto flank_hits =
                        qizheng::star_patterns(flank);
                    const auto flank_names =
                        sun_moon_family_names(flank_hits);
                    bool flank_nature = false;
                    for (const qizheng::StarPatternMatch& hit :
                         flank_hits) {
                        if (hit.name == item.flank_name) {
                            flank_nature = hit.nature == item.nature;
                        }
                    }
                    if (flank_names.size() != 1 ||
                        flank_names[0] != item.flank_name ||
                        !flank_nature) {
                        std::puts("sun-moon flank star pattern mismatch");
                        ++failures;
                    }
                }
            }
            qizheng::Chart not_straddling = neutral;
            not_straddling.life.palace = qizheng::EarthlyBranch::Zi;
            set_palace(not_straddling, qizheng::ChartBody::Sun,
                       qizheng::EarthlyBranch::Chen);
            set_palace(not_straddling, qizheng::ChartBody::Moon,
                       qizheng::EarthlyBranch::Si);
            if (!sun_moon_family_names(
                     qizheng::star_patterns(not_straddling))
                     .empty()) {
                std::puts("non-straddling sun-moon matched expansion");
                ++failures;
            }
        }
        {
            struct SunMoonStarCase {
                qizheng::House house;
                std::string_view arch_name;
                std::string_view flank_name;
                qizheng::StarPatternNature nature;
            };
            constexpr std::array<SunMoonStarCase, 12>
                sun_moon_star_cases = {{
                    {qizheng::House::Life, "日月拱命主",
                     "日月夹命主",
                     qizheng::StarPatternNature::Auspicious},
                    {qizheng::House::Wealth, "日月拱财星",
                     "日月夹财星",
                     qizheng::StarPatternNature::Auspicious},
                    {qizheng::House::Property, "日月拱田主",
                     "日月夹田主",
                     qizheng::StarPatternNature::Auspicious},
                    {qizheng::House::Career, "日月拱官星",
                     "日月夹官星",
                     qizheng::StarPatternNature::Auspicious},
                    {qizheng::House::Fortune, "日月拱福星",
                     "日月夹福星",
                     qizheng::StarPatternNature::Auspicious},
                    {qizheng::House::Spouse, "日月拱妻主",
                     "日月夹妻主",
                     qizheng::StarPatternNature::Auspicious},
                    {qizheng::House::Children, "日月拱嗣星",
                     "日月夹嗣星",
                     qizheng::StarPatternNature::Auspicious},
                    {qizheng::House::Servants, "日月拱奴星",
                     "日月夹奴星",
                     qizheng::StarPatternNature::Inauspicious},
                    {qizheng::House::Health, "日月拱疾星",
                     "日月夹疾星",
                     qizheng::StarPatternNature::Inauspicious},
                    {qizheng::House::Travel, "日月拱迁星",
                     "日月夹迁星",
                     qizheng::StarPatternNature::Inauspicious},
                    {qizheng::House::Siblings, "日月拱兄星",
                     "日月夹兄星",
                     qizheng::StarPatternNature::Inauspicious},
                    {qizheng::House::Appearance, "日月拱相星",
                     "日月夹相星",
                     qizheng::StarPatternNature::Inauspicious},
                }};
            const auto shifted = [](qizheng::EarthlyBranch branch,
                                    int offset) {
                constexpr int count = static_cast<int>(
                    qizheng::kEarthlyBranchCount);
                int index =
                    (static_cast<int>(branch) + offset) % count;
                if (index < 0) {
                    index += count;
                }
                return static_cast<qizheng::EarthlyBranch>(index);
            };
            const auto has_name =
                [](const std::vector<qizheng::StarPatternMatch>& hits,
                   std::string_view name) {
                    for (const qizheng::StarPatternMatch& hit : hits) {
                        if (hit.name == name) {
                            return true;
                        }
                    }
                    return false;
                };
            const auto exact_name =
                [](const std::vector<qizheng::StarPatternMatch>& hits,
                   std::string_view name,
                   qizheng::StarPatternNature nature) {
                    for (const qizheng::StarPatternMatch& hit : hits) {
                        if (hit.name == name) {
                            return hit.nature == nature;
                        }
                    }
                    return false;
                };
            std::array<bool, 12> covered{};
            for (std::size_t case_index = 0;
                 case_index < sun_moon_star_cases.size();
                 ++case_index) {
                const SunMoonStarCase& item =
                    sun_moon_star_cases[case_index];
                for (std::size_t life_index = 0;
                     life_index < qizheng::kEarthlyBranchCount;
                     ++life_index) {
                    const auto life_palace =
                        static_cast<qizheng::EarthlyBranch>(
                            life_index);
                    const auto house_branch =
                        qizheng::branch_of_house(item.house,
                                                 life_palace);
                    if (!house_branch) {
                        std::puts(
                            "sun-moon star house missing");
                        ++failures;
                        continue;
                    }
                    const auto ruler =
                        qizheng::branch_ruler(*house_branch);
                    if (!ruler) {
                        std::puts(
                            "sun-moon star ruler missing");
                        ++failures;
                        continue;
                    }
                    const auto target =
                        neutral
                            .bodies[static_cast<std::size_t>(
                                *ruler)]
                            .palace;
                    if (*ruler == qizheng::ChartBody::Sun ||
                        *ruler == qizheng::ChartBody::Moon) {
                        qizheng::Chart chart = neutral;
                        chart.life.palace = life_palace;
                        const auto hits =
                            qizheng::star_patterns(chart);
                        if (has_name(hits, item.arch_name) ||
                            has_name(hits, item.flank_name)) {
                            std::printf(
                                "self-referential sun-moon star "
                                "matched: %.*s\n",
                                static_cast<int>(
                                    item.arch_name.size()),
                                item.arch_name.data());
                            ++failures;
                        }
                        continue;
                    }
                    for (const bool reverse : {false, true}) {
                        qizheng::Chart arch = neutral;
                        arch.life.palace = life_palace;
                        set_palace(arch, qizheng::ChartBody::Sun,
                                   shifted(target,
                                           reverse ? -4 : 4));
                        set_palace(arch, qizheng::ChartBody::Moon,
                                   shifted(target,
                                           reverse ? 4 : -4));
                        const auto arch_hits =
                            qizheng::star_patterns(arch);
                        if (!exact_name(arch_hits, item.arch_name,
                                        item.nature) ||
                            has_name(arch_hits, item.flank_name)) {
                            std::printf(
                                "sun-moon star arch mismatch: %.*s\n",
                                static_cast<int>(
                                    item.arch_name.size()),
                                item.arch_name.data());
                            ++failures;
                        }
                        qizheng::Chart flank = neutral;
                        flank.life.palace = life_palace;
                        set_palace(flank, qizheng::ChartBody::Sun,
                                   shifted(target,
                                           reverse ? -1 : 1));
                        set_palace(flank, qizheng::ChartBody::Moon,
                                   shifted(target,
                                           reverse ? 1 : -1));
                        const auto flank_hits =
                            qizheng::star_patterns(flank);
                        if (!exact_name(flank_hits, item.flank_name,
                                        item.nature) ||
                            has_name(flank_hits, item.arch_name)) {
                            std::printf(
                                "sun-moon star flank mismatch: %.*s\n",
                                static_cast<int>(
                                    item.flank_name.size()),
                                item.flank_name.data());
                            ++failures;
                        }
                        if (exact_name(arch_hits, item.arch_name,
                                       item.nature) &&
                            exact_name(flank_hits, item.flank_name,
                                       item.nature)) {
                            covered[case_index] = true;
                        }
                    }
                }
                if (!covered[case_index]) {
                    std::printf(
                        "sun-moon star name uncovered: %.*s\n",
                        static_cast<int>(item.arch_name.size()),
                        item.arch_name.data());
                    ++failures;
                }
            }
        }
        {
            struct RulerHouseCase {
                qizheng::House house;
                std::string_view life_name;
                std::string_view self_name;
                qizheng::StarPatternNature nature;
            };
            constexpr std::array<RulerHouseCase, 11>
                ruler_house_cases = {{
                    {qizheng::House::Wealth, "命临财帛", "身居财帛",
                     qizheng::StarPatternNature::Auspicious},
                    {qizheng::House::Property, "命临田宅", "身居田宅",
                     qizheng::StarPatternNature::Auspicious},
                    {qizheng::House::Career, "命临官禄", "身居官禄",
                     qizheng::StarPatternNature::Auspicious},
                    {qizheng::House::Fortune, "命临福德", "身居福德",
                     qizheng::StarPatternNature::Auspicious},
                    {qizheng::House::Spouse, "命临妻位", "身居妻妾",
                     qizheng::StarPatternNature::Auspicious},
                    {qizheng::House::Children, "命临子位", "身居男女",
                     qizheng::StarPatternNature::Auspicious},
                    {qizheng::House::Servants, "命居奴仆", "身入奴宫",
                     qizheng::StarPatternNature::Inauspicious},
                    {qizheng::House::Health, "命临疾厄", "身临疾厄",
                     qizheng::StarPatternNature::Inauspicious},
                    {qizheng::House::Travel, "命居迁移", "身居迁移",
                     qizheng::StarPatternNature::Inauspicious},
                    {qizheng::House::Siblings, "命入闲极", "身居兄弟",
                     qizheng::StarPatternNature::Inauspicious},
                    {qizheng::House::Appearance, "命临相貌", "身居相貌",
                     qizheng::StarPatternNature::Inauspicious},
                }};
            const auto collect_ruler_names =
                [&](const std::vector<qizheng::StarPatternMatch>& hits,
                    bool life) {
                    std::vector<std::string_view> names;
                    for (const qizheng::StarPatternMatch& hit : hits) {
                        for (const RulerHouseCase& item :
                             ruler_house_cases) {
                            const std::string_view expected =
                                life ? item.life_name : item.self_name;
                            if (hit.name == expected) {
                                names.push_back(hit.name);
                                break;
                            }
                        }
                    }
                    return names;
                };
            const auto has_nature =
                [](const std::vector<qizheng::StarPatternMatch>& hits,
                   std::string_view name,
                   qizheng::StarPatternNature nature) {
                    for (const qizheng::StarPatternMatch& hit : hits) {
                        if (hit.name == name) {
                            return hit.nature == nature;
                        }
                    }
                    return false;
                };
            for (const RulerHouseCase& item : ruler_house_cases) {
                const auto target = qizheng::branch_of_house(
                    item.house, qizheng::EarthlyBranch::Zi);
                if (!target) {
                    std::puts("ruler house target missing");
                    ++failures;
                    continue;
                }
                qizheng::Chart life_chart = neutral;
                life_chart.life.palace = qizheng::EarthlyBranch::Zi;
                life_chart.self.palace = qizheng::EarthlyBranch::Yin;
                set_palace(life_chart, qizheng::ChartBody::Saturn,
                           *target);
                set_palace(life_chart, qizheng::ChartBody::Jupiter,
                           qizheng::EarthlyBranch::Zi);
                const auto life_hits =
                    qizheng::star_patterns(life_chart);
                const auto life_names =
                    collect_ruler_names(life_hits, true);
                if (life_names.size() != 1 ||
                    life_names[0] != item.life_name ||
                    !has_nature(life_hits, item.life_name,
                                item.nature) ||
                    !collect_ruler_names(life_hits, false).empty()) {
                    std::puts("life-ruler house pattern mismatch");
                    ++failures;
                }

                qizheng::Chart self_chart = neutral;
                self_chart.life.palace = qizheng::EarthlyBranch::Zi;
                self_chart.self.palace = qizheng::EarthlyBranch::Yin;
                set_palace(self_chart, qizheng::ChartBody::Saturn,
                           qizheng::EarthlyBranch::Zi);
                set_palace(self_chart, qizheng::ChartBody::Jupiter,
                           *target);
                const auto self_hits =
                    qizheng::star_patterns(self_chart);
                const auto self_names =
                    collect_ruler_names(self_hits, false);
                if (self_names.size() != 1 ||
                    self_names[0] != item.self_name ||
                    !has_nature(self_hits, item.self_name,
                                item.nature) ||
                    !collect_ruler_names(self_hits, true).empty()) {
                    std::puts("self-ruler house pattern mismatch");
                    ++failures;
                }
            }
            qizheng::Chart no_ruler_move = neutral;
            no_ruler_move.life.palace = qizheng::EarthlyBranch::Zi;
            no_ruler_move.self.palace = qizheng::EarthlyBranch::Yin;
            set_palace(no_ruler_move, qizheng::ChartBody::Saturn,
                       qizheng::EarthlyBranch::Zi);
            set_palace(no_ruler_move, qizheng::ChartBody::Jupiter,
                       qizheng::EarthlyBranch::Zi);
            const auto no_move_hits =
                qizheng::star_patterns(no_ruler_move);
            if (!collect_ruler_names(no_move_hits, true).empty() ||
                !collect_ruler_names(no_move_hits, false).empty()) {
                std::puts("stationary rulers matched house expansion");
                ++failures;
            }
        }
        {
            struct HouseLordCase {
                qizheng::House lord_house;
                qizheng::House target_house;
                std::string_view name;
                qizheng::StarPatternNature nature;
            };
            constexpr std::array<HouseLordCase, 67> house_lord_cases = {{
                // 正格
                {qizheng::House::Wealth, qizheng::House::Fortune,
                 "财入福宫", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Wealth, qizheng::House::Spouse,
                 "财守妻宫", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Wealth, qizheng::House::Wealth,
                 "财居财位", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Wealth, qizheng::House::Property,
                 "财入田垣", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Wealth, qizheng::House::Career,
                 "财居官禄", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Wealth, qizheng::House::Children,
                 "财星守儿", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Property, qizheng::House::Life,
                 "田主守命", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Property, qizheng::House::Fortune,
                 "田入福宫", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Property, qizheng::House::Spouse,
                 "田守妻宫", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Property, qizheng::House::Wealth,
                 "田入财垣", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Property, qizheng::House::Property,
                 "田居田位", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Property, qizheng::House::Career,
                 "田入官禄", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Property, qizheng::House::Children,
                 "田居儿位", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Career, qizheng::House::Life,
                 "官星守命", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Career, qizheng::House::Fortune,
                 "禄居福位", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Career, qizheng::House::Spouse,
                 "禄守妻宫", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Career, qizheng::House::Wealth,
                 "禄守财宫", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Career, qizheng::House::Property,
                 "官禄临田", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Career, qizheng::House::Career,
                 "官曜居宫", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Career, qizheng::House::Children,
                 "禄守儿宫", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Fortune, qizheng::House::Life,
                 "福星守命", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Fortune, qizheng::House::Fortune,
                 "福星守福", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Fortune, qizheng::House::Spouse,
                 "福守妻妾", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Fortune, qizheng::House::Wealth,
                 "福守财宫", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Fortune, qizheng::House::Property,
                 "福居田宅", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Fortune, qizheng::House::Career,
                 "福入禄宫", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Fortune, qizheng::House::Children,
                 "福守儿宫", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Spouse, qizheng::House::Life,
                 "妻星守命", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Spouse, qizheng::House::Fortune,
                 "妻居福德", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Spouse, qizheng::House::Spouse,
                 "妻居妻位", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Spouse, qizheng::House::Wealth,
                 "妻守财宫", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Spouse, qizheng::House::Property,
                 "妻居田宅", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Spouse, qizheng::House::Career,
                 "妻居禄地", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Spouse, qizheng::House::Children,
                 "妻守儿宫", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Children, qizheng::House::Life,
                 "嗣星守命", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Children, qizheng::House::Fortune,
                 "子居福地", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Children, qizheng::House::Spouse,
                 "嗣守妻宫", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Children, qizheng::House::Wealth,
                 "子居财帛", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Children, qizheng::House::Property,
                 "子入田宫", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Children, qizheng::House::Career,
                 "子居官禄", qizheng::StarPatternNature::Auspicious},
                {qizheng::House::Children, qizheng::House::Children,
                 "子居子位", qizheng::StarPatternNature::Auspicious},
                // 忌格
                {qizheng::House::Wealth, qizheng::House::Travel,
                 "财入迁移", qizheng::StarPatternNature::Inauspicious},
                {qizheng::House::Wealth, qizheng::House::Health,
                 "财临疾厄", qizheng::StarPatternNature::Inauspicious},
                {qizheng::House::Wealth, qizheng::House::Appearance,
                 "财居相貌", qizheng::StarPatternNature::Inauspicious},
                {qizheng::House::Wealth, qizheng::House::Siblings,
                 "财入兄弟", qizheng::StarPatternNature::Inauspicious},
                {qizheng::House::Property, qizheng::House::Servants,
                 "田入奴宫", qizheng::StarPatternNature::Inauspicious},
                {qizheng::House::Property, qizheng::House::Health,
                 "田居疾厄", qizheng::StarPatternNature::Inauspicious},
                {qizheng::House::Property, qizheng::House::Appearance,
                 "田居相貌", qizheng::StarPatternNature::Inauspicious},
                {qizheng::House::Property, qizheng::House::Siblings,
                 "田入闲极", qizheng::StarPatternNature::Inauspicious},
                {qizheng::House::Career, qizheng::House::Servants,
                 "禄陷奴宫", qizheng::StarPatternNature::Inauspicious},
                {qizheng::House::Career, qizheng::House::Health,
                 "禄入疾厄", qizheng::StarPatternNature::Inauspicious},
                {qizheng::House::Career, qizheng::House::Travel,
                 "禄守迁移", qizheng::StarPatternNature::Inauspicious},
                {qizheng::House::Career, qizheng::House::Appearance,
                 "禄居相貌", qizheng::StarPatternNature::Inauspicious},
                {qizheng::House::Career, qizheng::House::Siblings,
                 "禄居闲极", qizheng::StarPatternNature::Inauspicious},
                {qizheng::House::Fortune, qizheng::House::Servants,
                 "福陷奴宫", qizheng::StarPatternNature::Inauspicious},
                {qizheng::House::Fortune, qizheng::House::Health,
                 "福居厄地", qizheng::StarPatternNature::Inauspicious},
                {qizheng::House::Fortune, qizheng::House::Travel,
                 "福入迁移", qizheng::StarPatternNature::Inauspicious},
                {qizheng::House::Fortune, qizheng::House::Appearance,
                 "福居相貌", qizheng::StarPatternNature::Inauspicious},
                {qizheng::House::Spouse, qizheng::House::Servants,
                 "妻陷奴宫", qizheng::StarPatternNature::Inauspicious},
                {qizheng::House::Spouse, qizheng::House::Health,
                 "妻临疾厄", qizheng::StarPatternNature::Inauspicious},
                {qizheng::House::Spouse, qizheng::House::Travel,
                 "妻居迁移", qizheng::StarPatternNature::Inauspicious},
                {qizheng::House::Spouse, qizheng::House::Appearance,
                 "妻居貌位", qizheng::StarPatternNature::Inauspicious},
                {qizheng::House::Children, qizheng::House::Servants,
                 "子入奴宫", qizheng::StarPatternNature::Inauspicious},
                {qizheng::House::Children, qizheng::House::Health,
                 "嗣守疾厄", qizheng::StarPatternNature::Inauspicious},
                {qizheng::House::Children, qizheng::House::Travel,
                 "嗣居迁移", qizheng::StarPatternNature::Inauspicious},
                {qizheng::House::Children, qizheng::House::Appearance,
                 "子居貌位", qizheng::StarPatternNature::Inauspicious},
                {qizheng::House::Children, qizheng::House::Siblings,
                 "子居闲极", qizheng::StarPatternNature::Inauspicious},
            }};
            for (const HouseLordCase& item : house_lord_cases) {
                const auto lord_branch =
                    qizheng::branch_of_house(
                        item.lord_house, qizheng::EarthlyBranch::Zi);
                const auto target_branch =
                    qizheng::branch_of_house(
                        item.target_house, qizheng::EarthlyBranch::Zi);
                if (!lord_branch || !target_branch) {
                    std::puts("house-lord target missing");
                    ++failures;
                    continue;
                }
                const auto ruler = qizheng::branch_ruler(*lord_branch);
                if (!ruler) {
                    std::puts("house-lord ruler missing");
                    ++failures;
                    continue;
                }
                qizheng::Chart chart = neutral;
                chart.life.palace = qizheng::EarthlyBranch::Zi;
                set_palace(chart, *ruler, *target_branch);
                const auto hits = qizheng::star_patterns(chart);
                std::vector<std::string_view> names;
                bool nature_ok = false;
                for (const qizheng::StarPatternMatch& hit : hits) {
                    for (const HouseLordCase& candidate :
                         house_lord_cases) {
                        if (candidate.lord_house == item.lord_house &&
                            hit.name == candidate.name) {
                            names.push_back(hit.name);
                            break;
                        }
                    }
                    if (hit.name == item.name) {
                        nature_ok = hit.nature == item.nature;
                    }
                }
                if (names.size() != 1 ||
                    names[0] != item.name || !nature_ok) {
                    std::printf(
                        "house-lord pattern mismatch: %.*s\n",
                        static_cast<int>(item.name.size()),
                        item.name.data());
                    ++failures;
                }
            }
        }
        {
            struct HouseLordDignityCase {
                qizheng::House house;
                std::string_view ascend;
                std::string_view in_wall;
                std::string_view lose_mansion;
                std::string_view lose_wall;
            };
            constexpr std::array<HouseLordDignityCase, 6>
                house_lord_dignity_cases = {{
                    {qizheng::House::Wealth, "财星升殿", "财星居垣",
                     "财星失躔", "财星失垣"},
                    {qizheng::House::Property, "田星升殿", "田星居垣",
                     "田星失躔", "田星失垣"},
                    {qizheng::House::Career, "官星升殿", "官星居垣",
                     "官星失躔", "官星失垣"},
                    {qizheng::House::Fortune, "福星升殿", "福星居垣",
                     "福星失躔", "福星失垣"},
                    {qizheng::House::Spouse, "妻星升殿", "妻星居垣",
                     "妻星失躔", "妻星失垣"},
                    {qizheng::House::Children, "嗣星升殿", "嗣星居垣",
                     "嗣星失躔", "嗣星失垣"},
                }};
            const auto killer =
                [](qizheng::ChartBody body)
                    -> std::optional<qizheng::ChartBody> {
                switch (body) {
                    case qizheng::ChartBody::Sun:
                        return qizheng::ChartBody::Moon;
                    case qizheng::ChartBody::Moon:
                        return qizheng::ChartBody::Sun;
                    case qizheng::ChartBody::Mercury:
                        return qizheng::ChartBody::Saturn;
                    case qizheng::ChartBody::Venus:
                        return qizheng::ChartBody::Mars;
                    case qizheng::ChartBody::Mars:
                        return qizheng::ChartBody::Mercury;
                    case qizheng::ChartBody::Jupiter:
                        return qizheng::ChartBody::Venus;
                    case qizheng::ChartBody::Saturn:
                        return qizheng::ChartBody::Jupiter;
                    default:
                        return std::nullopt;
                }
            };
            const auto ruled_mansion =
                [](qizheng::ChartBody ruler)
                    -> std::optional<qizheng::Mansion> {
                for (std::size_t index = 0;
                     index < qizheng::kMansionCount; ++index) {
                    const auto mansion =
                        static_cast<qizheng::Mansion>(index);
                    if (qizheng::mansion_ruler(mansion) == ruler) {
                        return mansion;
                    }
                }
                return std::nullopt;
            };
            const auto ruled_palace =
                [](qizheng::ChartBody ruler)
                    -> std::optional<qizheng::EarthlyBranch> {
                for (std::size_t index = 0;
                     index < qizheng::kEarthlyBranchCount; ++index) {
                    const auto branch =
                        static_cast<qizheng::EarthlyBranch>(index);
                    if (qizheng::branch_ruler(branch) == ruler) {
                        return branch;
                    }
                }
                return std::nullopt;
            };
            std::array<bool, 24> covered{};
            for (std::size_t house_index = 0;
                 house_index < house_lord_dignity_cases.size();
                 ++house_index) {
                const HouseLordDignityCase& item =
                    house_lord_dignity_cases[house_index];
                for (std::size_t life_index = 0;
                     life_index < qizheng::kEarthlyBranchCount;
                     ++life_index) {
                    const auto life_palace =
                        static_cast<qizheng::EarthlyBranch>(
                            life_index);
                    const auto lord_branch =
                        qizheng::branch_of_house(item.house,
                                                 life_palace);
                    if (!lord_branch) {
                        std::puts(
                            "house-lord dignity branch missing");
                        ++failures;
                        continue;
                    }
                    const auto ruler =
                        qizheng::branch_ruler(*lord_branch);
                    if (!ruler) {
                        std::puts(
                            "house-lord dignity ruler missing");
                        ++failures;
                        continue;
                    }
                    const auto enemy = killer(*ruler);
                    const auto own_mansion = ruled_mansion(*ruler);
                    const auto enemy_mansion =
                        enemy ? ruled_mansion(*enemy) : std::nullopt;
                    const auto own_palace = ruled_palace(*ruler);
                    const auto enemy_palace =
                        enemy ? ruled_palace(*enemy)
                              : std::nullopt;
                    if (!enemy || !own_mansion ||
                        !enemy_mansion || !own_palace ||
                        !enemy_palace) {
                        std::puts(
                            "house-lord dignity target missing");
                        ++failures;
                        continue;
                    }
                    for (int kind = 0; kind < 4; ++kind) {
                        qizheng::Chart chart = neutral;
                        chart.life.palace = life_palace;
                        switch (kind) {
                            case 0:
                                set_mansion(chart, *ruler,
                                            *own_mansion);
                                break;
                            case 1:
                                set_palace(chart, *ruler,
                                           *own_palace);
                                break;
                            case 2:
                                set_mansion(chart, *ruler,
                                            *enemy_mansion);
                                break;
                            default:
                                set_palace(chart, *ruler,
                                           *enemy_palace);
                                break;
                        }
                        const std::string_view expected =
                            kind == 0
                                ? item.ascend
                                : kind == 1
                                      ? item.in_wall
                                      : kind == 2
                                            ? item.lose_mansion
                                            : item.lose_wall;
                        const std::string_view opposite =
                            kind == 0
                                ? item.lose_mansion
                                : kind == 1
                                      ? item.lose_wall
                                      : kind == 2
                                            ? item.ascend
                                            : item.in_wall;
                        const qizheng::StarPatternNature nature =
                            kind < 2
                                ? qizheng::StarPatternNature::
                                      Auspicious
                                : qizheng::StarPatternNature::
                                      Inauspicious;
                        bool found = false;
                        bool nature_ok = false;
                        bool opposite_hit = false;
                        for (const qizheng::StarPatternMatch& hit :
                             qizheng::star_patterns(chart)) {
                            if (hit.name == expected) {
                                found = true;
                                nature_ok =
                                    hit.nature == nature;
                            }
                            if (hit.name == opposite) {
                                opposite_hit = true;
                            }
                        }
                        if (!found || !nature_ok ||
                            opposite_hit) {
                            std::printf(
                                "house-lord dignity mismatch: %.*s\n",
                                static_cast<int>(
                                    expected.size()),
                                expected.data());
                            ++failures;
                        }
                        if (found) {
                            covered[house_index * 4 +
                                    static_cast<std::size_t>(
                                        kind)] = true;
                        }
                    }
                }
            }
            for (const bool value : covered) {
                if (!value) {
                    std::puts(
                        "house-lord dignity name uncovered");
                    ++failures;
                }
            }
        }
        {
            const qizheng::StarPatternContext full_context{
                qizheng::EarthlyBranch::Yin, true,
                qizheng::HeavenlyStem::Jia, qizheng::EarthlyBranch::Zi,
                qizheng::EarthlyBranch::Xu};
            const auto table_result = qizheng::shensha(
                qizheng::ShenshaInput{
                    qizheng::HeavenlyStem::Jia,
                    qizheng::EarthlyBranch::Zi,
                    qizheng::EarthlyBranch::Yin,
                    qizheng::EarthlyBranch::Xu});
            const auto sun_palace =
                neutral.bodies[static_cast<std::size_t>(
                                    qizheng::ChartBody::Sun)]
                    .palace;
            const auto moon_palace =
                neutral.bodies[static_cast<std::size_t>(
                                    qizheng::ChartBody::Moon)]
                    .palace;
            const auto guaqi_value = qizheng::guaqi(
                qizheng::GuaqiInput{
                    qizheng::HeavenlyStem::Jia, true, sun_palace,
                    moon_palace});
            if (!table_result || !guaqi_value) {
                std::puts("life/self shensha setup failed");
                ++failures;
            } else {
                struct LifeSelfCase {
                    std::string_view name;
                    std::string_view counterpart;
                    bool self;
                    std::string_view source;
                    std::string_view table_id;
                    qizheng::StarPatternNature nature;
                };
                constexpr std::array<LifeSelfCase, 35> life_self_cases = {{
                    // 吉·命
                    {"命临卦气", "身临卦气", false, "guaqi", "",
                     qizheng::StarPatternNature::Auspicious},
                    {"命坐禄勋", "身坐禄勋", false, "table", "luxun",
                     qizheng::StarPatternNature::Auspicious},
                    {"命安马地", "", false, "table", "yima",
                     qizheng::StarPatternNature::Auspicious},
                    {"命坐斗杓", "身居斗杓", false, "table", "doushao",
                     qizheng::StarPatternNature::Auspicious},
                    {"命临长生", "身坐长生", false, "changsheng", "",
                     qizheng::StarPatternNature::Auspicious},
                    {"命临帝旺", "身居帝旺", false, "diwang", "",
                     qizheng::StarPatternNature::Auspicious},
                    {"命登岁驾", "", false, "table", "suijia",
                     qizheng::StarPatternNature::Auspicious},
                    // 吉·身
                    {"身临卦气", "命临卦气", true, "guaqi", "",
                     qizheng::StarPatternNature::Auspicious},
                    {"身坐禄勋", "命坐禄勋", true, "table", "luxun",
                     qizheng::StarPatternNature::Auspicious},
                    {"身居斗杓", "命坐斗杓", true, "table", "doushao",
                     qizheng::StarPatternNature::Auspicious},
                    {"身坐长生", "命临长生", true, "changsheng", "",
                     qizheng::StarPatternNature::Auspicious},
                    {"身居帝旺", "命临帝旺", true, "diwang", "",
                     qizheng::StarPatternNature::Auspicious},
                    {"身居国印", "", true, "table", "guoyin",
                     qizheng::StarPatternNature::Auspicious},
                    // 忌·命
                    {"命临飞廉", "身临飞廉", false, "table", "feilian",
                     qizheng::StarPatternNature::Inauspicious},
                    {"命临剑锋", "身临剑锋", false, "table", "jianfeng",
                     qizheng::StarPatternNature::Inauspicious},
                    {"命临大耗", "身临大耗", false, "table", "dahao",
                     qizheng::StarPatternNature::Inauspicious},
                    {"命临天耗", "身临天耗", false, "table", "tianhao",
                     qizheng::StarPatternNature::Inauspicious},
                    {"命临地耗", "身临地耗", false, "table", "dihao",
                     qizheng::StarPatternNature::Inauspicious},
                    {"命临死符", "身临死符", false, "table", "sifu",
                     qizheng::StarPatternNature::Inauspicious},
                    {"命临病符", "身临病符", false, "table", "bingfu",
                     qizheng::StarPatternNature::Inauspicious},
                    {"命临的杀", "身临的杀", false, "table", "desha",
                     qizheng::StarPatternNature::Inauspicious},
                    {"命临劫杀", "身临劫杀", false, "table", "jiesha",
                     qizheng::StarPatternNature::Inauspicious},
                    {"命坐天雄", "身坐天雄", false, "table", "tianxiong",
                     qizheng::StarPatternNature::Inauspicious},
                    {"命坐刃乡", "身坐刃乡", false, "table", "yangren",
                     qizheng::StarPatternNature::Inauspicious},
                    // 忌·身
                    {"身临飞廉", "命临飞廉", true, "table", "feilian",
                     qizheng::StarPatternNature::Inauspicious},
                    {"身临剑锋", "命临剑锋", true, "table", "jianfeng",
                     qizheng::StarPatternNature::Inauspicious},
                    {"身临大耗", "命临大耗", true, "table", "dahao",
                     qizheng::StarPatternNature::Inauspicious},
                    {"身临天耗", "命临天耗", true, "table", "tianhao",
                     qizheng::StarPatternNature::Inauspicious},
                    {"身临地耗", "命临地耗", true, "table", "dihao",
                     qizheng::StarPatternNature::Inauspicious},
                    {"身临死符", "命临死符", true, "table", "sifu",
                     qizheng::StarPatternNature::Inauspicious},
                    {"身临病符", "命临病符", true, "table", "bingfu",
                     qizheng::StarPatternNature::Inauspicious},
                    {"身临的杀", "命临的杀", true, "table", "desha",
                     qizheng::StarPatternNature::Inauspicious},
                    {"身临劫杀", "命临劫杀", true, "table", "jiesha",
                     qizheng::StarPatternNature::Inauspicious},
                    {"身坐刃乡", "命坐刃乡", true, "table", "yangren",
                     qizheng::StarPatternNature::Inauspicious},
                    {"身坐天雄", "命坐天雄", true, "table", "tianxiong",
                     qizheng::StarPatternNature::Inauspicious},
                }};
                const auto shensha_branch =
                    [&](std::string_view id)
                    -> std::optional<qizheng::EarthlyBranch> {
                    for (const qizheng::ShenshaTableEntry& table :
                         table_result->tables) {
                        if (table.id == id) {
                            return table.value.branch();
                        }
                    }
                    return std::nullopt;
                };
                const auto long_life_branch =
                    [&](qizheng::LongLifeStage stage)
                    -> std::optional<qizheng::EarthlyBranch> {
                    for (std::size_t index = 0;
                         index < qizheng::kEarthlyBranchCount; ++index) {
                        if (table_result->long_life[index] == stage) {
                            return static_cast<qizheng::EarthlyBranch>(
                                index);
                        }
                    }
                    return std::nullopt;
                };
                const auto adjacent =
                    [](qizheng::EarthlyBranch branch) {
                        constexpr int count =
                            static_cast<int>(
                                qizheng::kEarthlyBranchCount);
                        return static_cast<qizheng::EarthlyBranch>(
                            (static_cast<int>(branch) + 1) % count);
                    };
                const auto has_name =
                    [](const std::vector<qizheng::StarPatternMatch>& hits,
                       std::string_view name) {
                        for (const qizheng::StarPatternMatch& hit : hits) {
                            if (hit.name == name) {
                                return true;
                            }
                        }
                        return false;
                    };
                const auto chart_for_life =
                    [&](qizheng::EarthlyBranch branch) {
                        qizheng::Chart chart = neutral;
                        chart.life.palace = branch;
                        chart.self.palace = adjacent(branch);
                        return chart;
                    };
                for (const LifeSelfCase& item : life_self_cases) {
                    std::optional<qizheng::EarthlyBranch> target;
                    if (item.source == "table") {
                        target = shensha_branch(item.table_id);
                    } else if (item.source == "guaqi") {
                        target = guaqi_value->lu_palace;
                    } else if (item.source == "changsheng") {
                        target = long_life_branch(
                            qizheng::LongLifeStage::ChangSheng);
                    } else {
                        target = long_life_branch(
                            qizheng::LongLifeStage::DiWang);
                    }
                    if (!target) {
                        std::printf(
                            "life/self shensha target missing: %.*s\n",
                            static_cast<int>(item.name.size()),
                            item.name.data());
                        ++failures;
                        continue;
                    }
                    qizheng::Chart chart = neutral;
                    const qizheng::EarthlyBranch other =
                        adjacent(*target);
                    if (item.self) {
                        chart.self.palace = *target;
                        chart.life.palace = other;
                    } else {
                        chart.life.palace = *target;
                        chart.self.palace = other;
                    }
                    const auto hits =
                        qizheng::star_patterns(chart, full_context);
                    bool found = false;
                    bool nature_ok = false;
                    bool counterpart_hit = false;
                    for (const qizheng::StarPatternMatch& hit : hits) {
                        if (hit.name == item.name) {
                            found = true;
                            nature_ok = hit.nature == item.nature;
                        }
                        if (!item.counterpart.empty() &&
                            hit.name == item.counterpart) {
                            counterpart_hit = true;
                        }
                    }
                    if (!found || !nature_ok || counterpart_hit) {
                        std::printf(
                            "life/self shensha mismatch: %.*s\n",
                            static_cast<int>(item.name.size()),
                            item.name.data());
                        ++failures;
                    }
                }
                auto no_day = full_context;
                no_day.day_birth.reset();
                auto no_month = full_context;
                no_month.month_branch.reset();
                auto no_hour = full_context;
                no_hour.hour_branch.reset();
                auto no_year = full_context;
                no_year.year_stem.reset();
                no_year.year_branch.reset();
                struct SunMoonShenshaCase {
                    std::string_view arch_name;
                    std::string_view flank_name;
                    std::string_view table_id;
                    qizheng::StarPatternNature nature;
                };
                constexpr std::array<SunMoonShenshaCase, 24>
                    sun_moon_shensha_cases = {{
                        {"日月拱紫微", "日月夹紫微", "tiane",
                         qizheng::StarPatternNature::Auspicious},
                        {"日月拱禄勋", "日月夹禄勋", "luxun",
                         qizheng::StarPatternNature::Auspicious},
                        {"日月拱驿马", "日月夹驿马", "yima",
                         qizheng::StarPatternNature::Auspicious},
                        {"日月拱岁驾", "日月夹岁驾", "suijia",
                         qizheng::StarPatternNature::Auspicious},
                        {"日月拱岁殿", "日月夹岁殿", "suidian",
                         qizheng::StarPatternNature::Auspicious},
                        {"日月拱斗杓", "日月夹斗杓", "doushao",
                         qizheng::StarPatternNature::Auspicious},
                        {"日月拱唐符", "日月夹唐符", "tangfu",
                         qizheng::StarPatternNature::Auspicious},
                        {"日月拱国印", "日月夹国印", "guoyin",
                         qizheng::StarPatternNature::Auspicious},
                        {"日月拱贵人", "日月夹贵人", "tianyi",
                         qizheng::StarPatternNature::Auspicious},
                        {"日月拱刃", "日月夹刃", "yangren",
                         qizheng::StarPatternNature::Inauspicious},
                        {"日月拱天雄", "日月夹天雄", "tianxiong",
                         qizheng::StarPatternNature::Inauspicious},
                        {"日月拱的杀", "日月夹的杀", "desha",
                         qizheng::StarPatternNature::Inauspicious},
                        {"日月拱劫杀", "日月夹劫杀", "jiesha",
                         qizheng::StarPatternNature::Inauspicious},
                        {"日月拱飞廉", "日月夹飞廉", "feilian",
                         qizheng::StarPatternNature::Inauspicious},
                        {"日月拱剑锋", "日月夹剑锋", "jianfeng",
                         qizheng::StarPatternNature::Inauspicious},
                        {"日月拱大耗", "日月夹大耗", "dahao",
                         qizheng::StarPatternNature::Inauspicious},
                        {"日月拱天耗", "日月夹天耗", "tianhao",
                         qizheng::StarPatternNature::Inauspicious},
                        {"日月拱地耗", "日月夹地耗", "dihao",
                         qizheng::StarPatternNature::Inauspicious},
                        {"日月拱死符", "日月夹死符", "sifu",
                         qizheng::StarPatternNature::Inauspicious},
                        {"日月拱病符", "日月夹病符", "bingfu",
                         qizheng::StarPatternNature::Inauspicious},
                        {"日月拱孤辰", "日月夹孤辰", "guchen",
                         qizheng::StarPatternNature::Inauspicious},
                        {"日月拱寡宿", "日月夹寡宿", "guaxiu",
                         qizheng::StarPatternNature::Inauspicious},
                        {"日月拱三刑", "日月夹三刑", "sanxing",
                         qizheng::StarPatternNature::Inauspicious},
                        {"日月拱六害", "日月夹六害", "liuhai",
                         qizheng::StarPatternNature::Inauspicious},
                    }};
                const auto shifted = [](qizheng::EarthlyBranch branch,
                                        int offset) {
                    constexpr int count = static_cast<int>(
                        qizheng::kEarthlyBranchCount);
                    int index =
                        (static_cast<int>(branch) + offset) % count;
                    if (index < 0) {
                        index += count;
                    }
                    return static_cast<qizheng::EarthlyBranch>(index);
                };
                const auto chart_for_arch =
                    [&](qizheng::EarthlyBranch target, int offset) {
                        qizheng::Chart chart = neutral;
                        set_palace(chart, qizheng::ChartBody::Sun,
                                   shifted(target, offset));
                        set_palace(chart, qizheng::ChartBody::Moon,
                                   shifted(target, -offset));
                        return chart;
                    };
                const auto exact_name =
                    [](const std::vector<qizheng::StarPatternMatch>& hits,
                       std::string_view name,
                       qizheng::StarPatternNature nature) {
                        for (const qizheng::StarPatternMatch& hit : hits) {
                            if (hit.name == name) {
                                return hit.nature == nature;
                            }
                        }
                        return false;
                    };
                for (const SunMoonShenshaCase& item :
                     sun_moon_shensha_cases) {
                    const auto target =
                        shensha_branch(item.table_id);
                    if (!target) {
                        std::printf(
                            "sun-moon shensha target missing: %.*s\n",
                            static_cast<int>(item.arch_name.size()),
                            item.arch_name.data());
                        ++failures;
                        continue;
                    }
                    for (const bool reverse : {false, true}) {
                        const auto arch_hits = qizheng::star_patterns(
                            chart_for_arch(*target, reverse ? -4 : 4),
                            full_context);
                        if (!exact_name(arch_hits, item.arch_name,
                                        item.nature) ||
                            has_name(arch_hits, item.flank_name)) {
                            std::printf(
                                "sun-moon arch shensha mismatch: %.*s\n",
                                static_cast<int>(item.arch_name.size()),
                                item.arch_name.data());
                            ++failures;
                        }
                        const auto flank_hits = qizheng::star_patterns(
                            chart_for_arch(*target, reverse ? -1 : 1),
                            full_context);
                        if (!exact_name(flank_hits, item.flank_name,
                                        item.nature) ||
                            has_name(flank_hits, item.arch_name)) {
                            std::printf(
                                "sun-moon flank shensha mismatch: %.*s\n",
                                static_cast<int>(item.flank_name.size()),
                                item.flank_name.data());
                            ++failures;
                        }
                    }
                }
                const auto tianyi = shensha_branch("tianyi");
                const auto yutang = shensha_branch("yutang");
                if (tianyi) {
                    if (has_name(
                            qizheng::star_patterns(
                                chart_for_arch(*tianyi, 4), no_day),
                            "日月拱贵人")) {
                        std::puts(
                            "sun-moon noble ignored missing day_birth");
                        ++failures;
                    }
                }
                if (yutang) {
                    auto night_context = full_context;
                    night_context.day_birth = false;
                    const auto night_hits = qizheng::star_patterns(
                        chart_for_arch(*yutang, 4), night_context);
                    if (!exact_name(
                            night_hits, "日月拱贵人",
                            qizheng::StarPatternNature::Auspicious) ||
                        has_name(night_hits, "日月夹贵人")) {
                        std::puts(
                            "sun-moon night noble arch mismatch");
                        ++failures;
                    }
                }
                const auto shensha_tianhao =
                    shensha_branch("tianhao");
                if (shensha_tianhao &&
                    has_name(
                        qizheng::star_patterns(
                            chart_for_arch(*shensha_tianhao, 4),
                            no_month),
                        "日月拱天耗")) {
                    std::puts(
                        "sun-moon tianhao ignored missing month");
                    ++failures;
                }
                const auto shensha_doushao =
                    shensha_branch("doushao");
                if (shensha_doushao &&
                    (has_name(
                         qizheng::star_patterns(
                             chart_for_arch(*shensha_doushao, 4),
                             no_month),
                         "日月拱斗杓") ||
                     has_name(
                         qizheng::star_patterns(
                             chart_for_arch(*shensha_doushao, 4),
                             no_hour),
                         "日月拱斗杓"))) {
                    std::puts(
                        "sun-moon doushao ignored missing month/hour");
                    ++failures;
                }
                const auto tiane = shensha_branch("tiane");
                if (tiane &&
                    has_name(
                        qizheng::star_patterns(
                            chart_for_arch(*tiane, 4), no_year),
                        "日月拱紫微")) {
                    std::puts(
                        "sun-moon ziwei ignored missing year");
                    ++failures;
                }
                qizheng::Chart guaqi_chart =
                    chart_for_life(guaqi_value->lu_palace);
                if (has_name(qizheng::star_patterns(guaqi_chart, no_day),
                             "命临卦气") ||
                    has_name(qizheng::star_patterns(guaqi_chart, no_year),
                             "命临卦气")) {
                    std::puts("guaqi life rule ignored missing context");
                    ++failures;
                }
                const auto doushao =
                    shensha_branch("doushao");
                const auto tianhao =
                    shensha_branch("tianhao");
                const auto luxun = shensha_branch("luxun");
                if (doushao &&
                    (has_name(
                         qizheng::star_patterns(
                             chart_for_life(*doushao), no_month),
                         "命坐斗杓") ||
                     has_name(
                         qizheng::star_patterns(
                             chart_for_life(*doushao), no_hour),
                         "命坐斗杓"))) {
                    std::puts("doushao life rule ignored missing month/hour");
                    ++failures;
                }
                if (tianhao &&
                    has_name(
                        qizheng::star_patterns(
                            chart_for_life(*tianhao), no_month),
                        "命临天耗")) {
                    std::puts("tianhao life rule ignored missing month");
                    ++failures;
                }
                if (luxun &&
                    has_name(
                        qizheng::star_patterns(
                            chart_for_life(*luxun), no_year),
                        "命坐禄勋")) {
                    std::puts("luxun life rule ignored missing year");
                    ++failures;
                }
            }
        }

        struct MonthCase {
            std::string_view name;
            qizheng::ChartBody body;
            qizheng::EarthlyBranch palace;
            qizheng::EarthlyBranch matching_month;
            qizheng::EarthlyBranch other_month;
        };
        const std::array<MonthCase, 5> month_cases = {{
            {"勾陈镇殿", qizheng::ChartBody::Saturn,
             qizheng::EarthlyBranch::Chen, qizheng::EarthlyBranch::Chen,
             qizheng::EarthlyBranch::Si},
            {"朱雀衔符", qizheng::ChartBody::Mars,
             qizheng::EarthlyBranch::Si, qizheng::EarthlyBranch::Si,
             qizheng::EarthlyBranch::Chen},
            {"玄武持旗", qizheng::ChartBody::Mercury,
             qizheng::EarthlyBranch::Hai, qizheng::EarthlyBranch::Hai,
             qizheng::EarthlyBranch::Chou},
            {"白虎从驾", qizheng::ChartBody::Venus,
             qizheng::EarthlyBranch::Shen, qizheng::EarthlyBranch::Shen,
             qizheng::EarthlyBranch::Wu},
            {"青龙扶砚", qizheng::ChartBody::Jupiter,
             qizheng::EarthlyBranch::Yin, qizheng::EarthlyBranch::Yin,
             qizheng::EarthlyBranch::Wu},
        }};
        const auto has_match =
            [](const std::vector<qizheng::StarPatternMatch>& hits,
               std::string_view name) {
                for (const qizheng::StarPatternMatch& hit : hits) {
                    if (hit.name == name) {
                        return true;
                    }
                }
                return false;
            };
        {
            qizheng::Chart hai_luo = neutral;
            hai_luo.life.palace = qizheng::EarthlyBranch::Hai;
            set_palace(hai_luo, qizheng::ChartBody::YueBei,
                       qizheng::EarthlyBranch::Chou);
            set_palace(hai_luo, qizheng::ChartBody::LuoHou,
                       qizheng::EarthlyBranch::Chou);
            if (has_match(qizheng::star_patterns(hai_luo),
                          "孛罗交战")) {
                std::puts("hai-life bo-luo pattern should not match");
                ++failures;
            }
        }
        for (const qizheng::EarthlyBranch life :
             {qizheng::EarthlyBranch::Hai,
              qizheng::EarthlyBranch::Mao}) {
            qizheng::Chart exceptional = neutral;
            exceptional.life.palace = life;
            set_palace(exceptional, qizheng::ChartBody::JiDu,
                       qizheng::EarthlyBranch::Chou);
            set_palace(exceptional, qizheng::ChartBody::YueBei,
                       qizheng::EarthlyBranch::Chou);
            if (has_match(qizheng::star_patterns(exceptional),
                          "计孛交战")) {
                std::puts("hai/mao-life ji-bei pattern should not match");
                ++failures;
            }
        }
        const auto check_context_match =
            [&](const qizheng::StarPatternMatch& hit,
                std::string_view expected_name,
                qizheng::StarPatternNature expected_kind) {
                return hit.name == expected_name && !hit.rule.empty() &&
                       hit.nature == expected_kind &&
                       expected_nature(hit.name) == expected_kind;
            };
        {
            qizheng::Chart non_continuous = neutral;
            set_palace(non_continuous, qizheng::ChartBody::Jupiter,
                       qizheng::EarthlyBranch::Yin);
            set_palace(non_continuous, qizheng::ChartBody::Mars,
                       qizheng::EarthlyBranch::Chou);
            set_palace(non_continuous, qizheng::ChartBody::Saturn,
                       qizheng::EarthlyBranch::Zi);
            set_palace(non_continuous, qizheng::ChartBody::Venus,
                       qizheng::EarthlyBranch::Hai);
            set_palace(non_continuous, qizheng::ChartBody::Mercury,
                       qizheng::EarthlyBranch::You);
            if (has_match(qizheng::star_patterns(non_continuous),
                          "五曜连珠")) {
                std::puts("non-continuous five-planet pattern matched");
                ++failures;
            }
        }
        {
            qizheng::Chart broken_out = neutral;
            broken_out.life.palace = qizheng::EarthlyBranch::Hai;
            set_palace(broken_out, qizheng::ChartBody::Moon,
                       qizheng::EarthlyBranch::Hai);
            set_palace(broken_out, qizheng::ChartBody::Mars,
                       qizheng::EarthlyBranch::Chou);
            set_palace(broken_out, qizheng::ChartBody::Venus,
                       qizheng::EarthlyBranch::You);
            set_palace(broken_out, qizheng::ChartBody::Sun,
                       qizheng::EarthlyBranch::Shen);
            if (has_match(qizheng::star_patterns(broken_out),
                          "出干入坤")) {
                std::puts("incomplete out-qian pattern matched");
                ++failures;
            }
        }
        {
            for (const qizheng::EarthlyBranch moon :
                 {qizheng::EarthlyBranch::Shen,
                  qizheng::EarthlyBranch::Si}) {
                qizheng::Chart candidate = neutral;
                candidate.life.palace =
                    qizheng::EarthlyBranch::Hai;
                set_palace(candidate, qizheng::ChartBody::Moon,
                           moon);
                if (!has_match(
                        qizheng::star_patterns(candidate),
                        "戴天履地")) {
                    std::puts(
                        "dai-tian-lü-di moon variant mismatch");
                    ++failures;
                }
            }
            qizheng::Chart wrong_life = neutral;
            wrong_life.life.palace =
                qizheng::EarthlyBranch::You;
            set_palace(wrong_life, qizheng::ChartBody::Moon,
                       qizheng::EarthlyBranch::Shen);
            qizheng::Chart wrong_moon = neutral;
            wrong_moon.life.palace =
                qizheng::EarthlyBranch::Hai;
            set_palace(wrong_moon, qizheng::ChartBody::Moon,
                       qizheng::EarthlyBranch::Chou);
            if (has_match(qizheng::star_patterns(wrong_life),
                          "戴天履地") ||
                has_match(qizheng::star_patterns(wrong_moon),
                          "戴天履地")) {
                std::puts("dai-tian-lü-di exclusion mismatch");
                ++failures;
            }
        }
        {
            qizheng::Chart jiao = neutral;
            jiao.life.position.mansion = qizheng::Mansion::Jiao;
            set_mansion(jiao, qizheng::ChartBody::Jupiter,
                        qizheng::Mansion::Jing);
            qizheng::Chart wrong_kang = neutral;
            wrong_kang.life.position.mansion =
                qizheng::Mansion::Kang;
            set_mansion(wrong_kang, qizheng::ChartBody::Jupiter,
                        qizheng::Mansion::Jing);
            qizheng::Chart wrong_jiao = neutral;
            wrong_jiao.life.position.mansion =
                qizheng::Mansion::Jiao;
            set_mansion(wrong_jiao, qizheng::ChartBody::Venus,
                        qizheng::Mansion::Jing);
            if (!has_match(qizheng::star_patterns(jiao),
                           "苍龙入井") ||
                has_match(qizheng::star_patterns(wrong_kang),
                          "苍龙入井") ||
                has_match(qizheng::star_patterns(wrong_jiao),
                          "苍龙入井")) {
                std::puts("cang-long star pattern mismatch");
                ++failures;
            }
        }
        {
            qizheng::Chart fire_metal_only = neutral;
            set_palace(fire_metal_only, qizheng::ChartBody::Mars,
                       qizheng::EarthlyBranch::Chou);
            set_palace(fire_metal_only, qizheng::ChartBody::Venus,
                       qizheng::EarthlyBranch::Chou);
            qizheng::Chart different_life = neutral;
            set_palace(different_life, qizheng::ChartBody::Venus,
                       qizheng::EarthlyBranch::You);
            set_mansion(different_life, qizheng::ChartBody::Venus,
                        qizheng::Mansion::Liu);
            qizheng::Chart not_willow = neutral;
            not_willow.life.palace =
                qizheng::EarthlyBranch::You;
            set_palace(not_willow, qizheng::ChartBody::Venus,
                       qizheng::EarthlyBranch::You);
            set_mansion(not_willow, qizheng::ChartBody::Venus,
                        qizheng::Mansion::Jing);
            qizheng::Chart separated_jin_ji = neutral;
            set_palace(separated_jin_ji, qizheng::ChartBody::Venus,
                       qizheng::EarthlyBranch::Chou);
            set_palace(separated_jin_ji, qizheng::ChartBody::JiDu,
                       qizheng::EarthlyBranch::Yin);
            if (has_match(qizheng::star_patterns(fire_metal_only),
                          "火金侍月") ||
                has_match(qizheng::star_patterns(different_life),
                          "金莺宿柳") ||
                has_match(qizheng::star_patterns(not_willow),
                          "金莺宿柳") ||
                has_match(qizheng::star_patterns(separated_jin_ji),
                          "金计同垣")) {
                std::puts("metal/fire/moon star pattern mismatch");
                ++failures;
            }
        }
        {
            qizheng::Chart separated_tu_bei = neutral;
            set_palace(separated_tu_bei, qizheng::ChartBody::Saturn,
                       qizheng::EarthlyBranch::Chou);
            set_palace(separated_tu_bei, qizheng::ChartBody::YueBei,
                       qizheng::EarthlyBranch::Yin);
            qizheng::Chart missing_wood_you = neutral;
            set_palace(missing_wood_you, qizheng::ChartBody::Venus,
                       qizheng::EarthlyBranch::Yin);
            set_palace(missing_wood_you, qizheng::ChartBody::Jupiter,
                       qizheng::EarthlyBranch::Shen);
            qizheng::Chart separated_jin_luo = neutral;
            set_palace(separated_jin_luo, qizheng::ChartBody::Venus,
                       qizheng::EarthlyBranch::Wei);
            set_palace(separated_jin_luo, qizheng::ChartBody::LuoHou,
                       qizheng::EarthlyBranch::Shen);
            if (has_match(qizheng::star_patterns(separated_tu_bei),
                          "土孛混杂") ||
                has_match(qizheng::star_patterns(missing_wood_you),
                          "山泽沉埋") ||
                has_match(qizheng::star_patterns(separated_jin_luo),
                          "金罗同克")) {
                std::puts("tu-bei/shan-ze/jin-luo pattern mismatch");
                ++failures;
            }
        }
        {
            qizheng::Chart moon_wei_mercury_elsewhere = neutral;
            set_palace(moon_wei_mercury_elsewhere,
                       qizheng::ChartBody::Moon,
                       qizheng::EarthlyBranch::Wei);
            set_palace(moon_wei_mercury_elsewhere,
                       qizheng::ChartBody::Mercury,
                       qizheng::EarthlyBranch::Wu);
            qizheng::Chart moon_wu_mercury_same = neutral;
            set_palace(moon_wu_mercury_same, qizheng::ChartBody::Moon,
                       qizheng::EarthlyBranch::Wu);
            set_palace(moon_wu_mercury_same,
                       qizheng::ChartBody::Mercury,
                       qizheng::EarthlyBranch::Wu);
            qizheng::Chart qi_dou_bei_elsewhere = neutral;
            set_mansion(qi_dou_bei_elsewhere,
                        qizheng::ChartBody::ZiQi,
                        qizheng::Mansion::Dou);
            set_mansion(qi_dou_bei_elsewhere,
                        qizheng::ChartBody::YueBei,
                        qizheng::Mansion::Ji);
            qizheng::Chart yu_apex_non_water_life = neutral;
            yu_apex_non_water_life.life.position.mansion =
                qizheng::Mansion::Jiao;
            set_palace(yu_apex_non_water_life,
                       qizheng::ChartBody::Sun,
                       qizheng::EarthlyBranch::Wu);
            set_palace(yu_apex_non_water_life,
                       qizheng::ChartBody::Mercury,
                       qizheng::EarthlyBranch::Wu);
            set_mansion(yu_apex_non_water_life,
                        qizheng::ChartBody::Mercury,
                        qizheng::Mansion::Shen);
            qizheng::Chart yu_apex_not_shen = neutral;
            yu_apex_not_shen.life.position.mansion =
                qizheng::Mansion::Shen;
            set_palace(yu_apex_not_shen, qizheng::ChartBody::Sun,
                       qizheng::EarthlyBranch::Wu);
            set_palace(yu_apex_not_shen, qizheng::ChartBody::Mercury,
                       qizheng::EarthlyBranch::Wu);
            set_mansion(yu_apex_not_shen, qizheng::ChartBody::Mercury,
                        qizheng::Mansion::Jing);
            qizheng::Chart yu_apex_ji_life = neutral;
            yu_apex_ji_life.life.position.mansion =
                qizheng::Mansion::Ji;
            set_palace(yu_apex_ji_life, qizheng::ChartBody::Sun,
                       qizheng::EarthlyBranch::Wu);
            set_palace(yu_apex_ji_life, qizheng::ChartBody::Mercury,
                       qizheng::EarthlyBranch::Wu);
            set_mansion(yu_apex_ji_life, qizheng::ChartBody::Mercury,
                        qizheng::Mansion::Shen);
            if (has_match(
                    qizheng::star_patterns(
                        moon_wei_mercury_elsewhere),
                    "水涵蟾魄") ||
                has_match(qizheng::star_patterns(moon_wu_mercury_same),
                          "水涵蟾魄") ||
                has_match(qizheng::star_patterns(qi_dou_bei_elsewhere),
                          "炁孛朝斗") ||
                has_match(
                    qizheng::star_patterns(yu_apex_non_water_life),
                    "玉猿守昆") ||
                has_match(qizheng::star_patterns(yu_apex_not_shen),
                          "玉猿守昆") ||
                !has_match(qizheng::star_patterns(yu_apex_ji_life),
                           "玉猿守昆")) {
                std::puts(
                    "shui-han/qi-bei/yu-yuan pattern mismatch");
                ++failures;
            }
        }
        {
            qizheng::Chart sun_alone = neutral;
            for (qizheng::ChartBodyPosition& position :
                 sun_alone.bodies) {
                position.palace = qizheng::EarthlyBranch::Chou;
            }
            set_palace(sun_alone, qizheng::ChartBody::Sun,
                       qizheng::EarthlyBranch::Wu);
            qizheng::Chart sun_with_other = sun_alone;
            set_palace(sun_with_other, qizheng::ChartBody::Moon,
                       qizheng::EarthlyBranch::Wu);
            qizheng::Chart water_fire_maoxu_sishen = neutral;
            set_palace(water_fire_maoxu_sishen,
                       qizheng::ChartBody::Mercury,
                       qizheng::EarthlyBranch::Mao);
            set_palace(water_fire_maoxu_sishen,
                       qizheng::ChartBody::Mars,
                       qizheng::EarthlyBranch::Si);
            qizheng::Chart water_fire_xu_shen = neutral;
            set_palace(water_fire_xu_shen,
                       qizheng::ChartBody::Mercury,
                       qizheng::EarthlyBranch::Xu);
            set_palace(water_fire_xu_shen, qizheng::ChartBody::Mars,
                       qizheng::EarthlyBranch::Shen);
            qizheng::Chart water_fire_mismatch = neutral;
            set_palace(water_fire_mismatch,
                       qizheng::ChartBody::Mercury,
                       qizheng::EarthlyBranch::Wu);
            set_palace(water_fire_mismatch, qizheng::ChartBody::Mars,
                       qizheng::EarthlyBranch::Si);
            qizheng::Chart water_fire_fire_mismatch = neutral;
            set_palace(water_fire_fire_mismatch,
                       qizheng::ChartBody::Mercury,
                       qizheng::EarthlyBranch::Mao);
            set_palace(water_fire_fire_mismatch,
                       qizheng::ChartBody::Mars,
                       qizheng::EarthlyBranch::Wu);
            if (!has_match(
                    qizheng::star_patterns(
                        sun_alone,
                        qizheng::StarPatternContext{std::nullopt, true}),
                    "孤阳无辅") ||
                !has_match(
                    qizheng::star_patterns(
                        sun_alone,
                        qizheng::StarPatternContext{std::nullopt, false}),
                    "孤阳无辅") ||
                has_match(qizheng::star_patterns(sun_with_other),
                          "孤阳无辅") ||
                !has_match(
                    qizheng::star_patterns(water_fire_maoxu_sishen),
                    "水火相射") ||
                !has_match(qizheng::star_patterns(water_fire_xu_shen),
                           "水火相射") ||
                has_match(qizheng::star_patterns(water_fire_mismatch),
                          "水火相射") ||
                has_match(
                    qizheng::star_patterns(water_fire_fire_mismatch),
                    "水火相射")) {
                std::puts("gu-yang/shui-huo pattern mismatch");
                ++failures;
            }
        }
        {
            qizheng::Chart sun_wei_moon_wei = neutral;
            set_palace(sun_wei_moon_wei, qizheng::ChartBody::Sun,
                       qizheng::EarthlyBranch::Wei);
            set_palace(sun_wei_moon_wei, qizheng::ChartBody::Moon,
                       qizheng::EarthlyBranch::Wei);
            qizheng::Chart sun_wu_moon_wu = neutral;
            set_palace(sun_wu_moon_wu, qizheng::ChartBody::Sun,
                       qizheng::EarthlyBranch::Wu);
            set_palace(sun_wu_moon_wu, qizheng::ChartBody::Moon,
                       qizheng::EarthlyBranch::Wu);
            qizheng::Chart sun_xin_moon_jing = neutral;
            set_mansion(sun_xin_moon_jing, qizheng::ChartBody::Sun,
                        qizheng::Mansion::Xin);
            set_mansion(sun_xin_moon_jing, qizheng::ChartBody::Moon,
                        qizheng::Mansion::Jing);
            qizheng::Chart sun_di_moon_fang = neutral;
            set_mansion(sun_di_moon_fang, qizheng::ChartBody::Sun,
                        qizheng::Mansion::Di);
            set_mansion(sun_di_moon_fang, qizheng::ChartBody::Moon,
                        qizheng::Mansion::Fang);
            qizheng::Chart six_together = neutral;
            for (const qizheng::ChartBody body :
                 {qizheng::ChartBody::Sun, qizheng::ChartBody::Moon,
                  qizheng::ChartBody::Mercury,
                  qizheng::ChartBody::Venus,
                  qizheng::ChartBody::Mars,
                  qizheng::ChartBody::Jupiter}) {
                set_palace(six_together, body,
                           qizheng::EarthlyBranch::Wu);
            }
            set_palace(six_together, qizheng::ChartBody::Saturn,
                       qizheng::EarthlyBranch::Chou);
            if (has_match(qizheng::star_patterns(sun_wei_moon_wei),
                          "日月失垣") ||
                has_match(qizheng::star_patterns(sun_wu_moon_wu),
                          "日月失垣") ||
                has_match(qizheng::star_patterns(sun_xin_moon_jing),
                          "日月失殿") ||
                has_match(qizheng::star_patterns(sun_di_moon_fang),
                          "日月失殿") ||
                has_match(qizheng::star_patterns(six_together),
                          "日月联辉")) {
                std::puts("sun-moon star pattern mismatch");
                ++failures;
            }
            qizheng::Chart sun_moon_separate = neutral;
            set_palace(sun_moon_separate, qizheng::ChartBody::Sun,
                       qizheng::EarthlyBranch::Wu);
            set_palace(sun_moon_separate, qizheng::ChartBody::Moon,
                       qizheng::EarthlyBranch::Zi);
            const auto separate_day = qizheng::star_patterns(
                sun_moon_separate,
                qizheng::StarPatternContext{std::nullopt, true});
            if (has_match(separate_day, "日月并明")) {
                std::puts("sun-moon separate pattern mismatch");
                ++failures;
            }
        }
        {
            constexpr std::array<qizheng::ChartBody, 7> seven_bodies = {
                qizheng::ChartBody::Sun,     qizheng::ChartBody::Moon,
                qizheng::ChartBody::Mercury, qizheng::ChartBody::Venus,
                qizheng::ChartBody::Mars,    qizheng::ChartBody::Jupiter,
                qizheng::ChartBody::Saturn,
            };
            qizheng::Chart missing_south = neutral;
            for (const qizheng::ChartBody body : seven_bodies) {
                set_palace(missing_south, body,
                           qizheng::EarthlyBranch::Wu);
            }
            set_palace(missing_south, qizheng::ChartBody::Saturn,
                       qizheng::EarthlyBranch::Yin);
            qizheng::Chart missing_north = neutral;
            for (const qizheng::ChartBody body : seven_bodies) {
                set_palace(missing_north, body,
                           qizheng::EarthlyBranch::Zi);
            }
            set_palace(missing_north, qizheng::ChartBody::Saturn,
                       qizheng::EarthlyBranch::Yin);
            if (has_match(qizheng::star_patterns(missing_south),
                          "众曜拱南") ||
                has_match(qizheng::star_patterns(missing_north),
                          "群星朝北")) {
                std::puts("all-regents direction pattern mismatch");
                ++failures;
            }
        }
        {
            qizheng::Chart wood_life = neutral;
            wood_life.life.palace = qizheng::EarthlyBranch::Yin;
            for (const qizheng::ChartBody body :
                 {qizheng::ChartBody::Jupiter, qizheng::ChartBody::ZiQi,
                  qizheng::ChartBody::YueBei}) {
                set_palace(wood_life, body,
                           qizheng::EarthlyBranch::Yin);
            }
            qizheng::Chart wood_outside = neutral;
            for (const qizheng::ChartBody body :
                 {qizheng::ChartBody::Jupiter, qizheng::ChartBody::ZiQi,
                  qizheng::ChartBody::YueBei}) {
                set_palace(wood_outside, body,
                           qizheng::EarthlyBranch::Yin);
            }
            qizheng::Chart wood_missing = neutral;
            wood_missing.life.palace = qizheng::EarthlyBranch::Shen;
            set_palace(wood_missing, qizheng::ChartBody::Jupiter,
                       qizheng::EarthlyBranch::Hai);
            set_palace(wood_missing, qizheng::ChartBody::ZiQi,
                       qizheng::EarthlyBranch::Hai);
            set_palace(wood_missing, qizheng::ChartBody::YueBei,
                       qizheng::EarthlyBranch::Zi);
            qizheng::Chart wood_ji_separate = neutral;
            set_palace(wood_ji_separate, qizheng::ChartBody::Jupiter,
                       qizheng::EarthlyBranch::Hai);
            set_palace(wood_ji_separate, qizheng::ChartBody::JiDu,
                       qizheng::EarthlyBranch::Zi);
            qizheng::Chart wood_ji_not_hai = neutral;
            set_palace(wood_ji_not_hai, qizheng::ChartBody::Jupiter,
                       qizheng::EarthlyBranch::Yin);
            set_palace(wood_ji_not_hai, qizheng::ChartBody::JiDu,
                       qizheng::EarthlyBranch::Yin);
            qizheng::Chart sun_venus_only = neutral;
            set_palace(sun_venus_only, qizheng::ChartBody::Sun,
                       qizheng::EarthlyBranch::Wu);
            set_palace(sun_venus_only, qizheng::ChartBody::Venus,
                       qizheng::EarthlyBranch::Wu);
            set_palace(sun_venus_only, qizheng::ChartBody::Mercury,
                       qizheng::EarthlyBranch::Zi);
            qizheng::Chart sun_mercury_only = neutral;
            set_palace(sun_mercury_only, qizheng::ChartBody::Sun,
                       qizheng::EarthlyBranch::Wu);
            set_palace(sun_mercury_only, qizheng::ChartBody::Mercury,
                       qizheng::EarthlyBranch::Wu);
            set_palace(sun_mercury_only, qizheng::ChartBody::Venus,
                       qizheng::EarthlyBranch::Zi);
            if (!has_match(qizheng::star_patterns(wood_life),
                           "木炁连枝") ||
                has_match(qizheng::star_patterns(wood_outside),
                          "木炁连枝") ||
                has_match(qizheng::star_patterns(wood_missing),
                          "木炁连枝") ||
                has_match(qizheng::star_patterns(wood_ji_separate),
                          "木计逢鱼") ||
                has_match(qizheng::star_patterns(wood_ji_not_hai),
                          "木计逢鱼") ||
                has_match(qizheng::star_patterns(sun_venus_only),
                          "金水从阳") ||
                has_match(qizheng::star_patterns(sun_mercury_only),
                          "金水从阳")) {
                std::puts("wood and venus star pattern mismatch");
                ++failures;
            }
        }
        constexpr std::size_t year_shensha_cases = 6;
        {
            struct YearShenshaCase {
                std::string_view name;
                qizheng::EarthlyBranch life;
                qizheng::HeavenlyStem year_stem;
                qizheng::EarthlyBranch year_branch;
                qizheng::StarPatternNature nature;
            };
            constexpr qizheng::HeavenlyStem jia =
                qizheng::HeavenlyStem::Jia;
            constexpr qizheng::EarthlyBranch zi =
                qizheng::EarthlyBranch::Zi;
            const std::array<YearShenshaCase, 6> shensha_cases = {{
                {"刃临妻位", qizheng::EarthlyBranch::You, jia, zi,
                 qizheng::StarPatternNature::Inauspicious},
                {"天狗临儿", qizheng::EarthlyBranch::Yin, jia, zi,
                 qizheng::StarPatternNature::Inauspicious},
                {"福宫坐刃", qizheng::EarthlyBranch::Chou, jia, zi,
                 qizheng::StarPatternNature::Inauspicious},
                {"地雌战室", qizheng::EarthlyBranch::Shen, jia, zi,
                 qizheng::StarPatternNature::Inauspicious},
                {"雄破禄宫", qizheng::EarthlyBranch::Si, jia, zi,
                 qizheng::StarPatternNature::Inauspicious},
                {"刃雄守命", qizheng::EarthlyBranch::Wu,
                 qizheng::HeavenlyStem::Bing,
                 qizheng::EarthlyBranch::Xu,
                 qizheng::StarPatternNature::Unclassified},
            }};
            for (const YearShenshaCase& item : shensha_cases) {
                const qizheng::StarPatternContext case_context{
                    std::nullopt, std::nullopt, item.year_stem,
                    item.year_branch};
                qizheng::Chart candidate = neutral;
                candidate.life.palace = item.life;
                bool found = false;
                for (const qizheng::StarPatternMatch& hit :
                     qizheng::star_patterns(candidate, case_context)) {
                    if (check_context_match(hit, item.name,
                                            item.nature)) {
                        found = true;
                    }
                }
                if (!found) {
                    std::fprintf(
                        stderr,
                        "year shensha star pattern %.*s mismatch\n",
                        static_cast<int>(item.name.size()),
                        item.name.data());
                    ++failures;
                }
            }
            const qizheng::StarPatternContext jiazi_context{
                std::nullopt, std::nullopt, jia, zi};
            const qizheng::StarPatternContext bingxu_context{
                std::nullopt, std::nullopt,
                qizheng::HeavenlyStem::Bing,
                qizheng::EarthlyBranch::Xu};
            qizheng::Chart missing_year = neutral;
            missing_year.life.palace =
                qizheng::EarthlyBranch::Shen;
            qizheng::Chart only_male_life = neutral;
            only_male_life.life.palace =
                qizheng::EarthlyBranch::Shen;
            qizheng::Chart only_blade_life = neutral;
            only_blade_life.life.palace =
                qizheng::EarthlyBranch::Mao;
            qizheng::Chart wrong_blade_life = neutral;
            wrong_blade_life.life.palace =
                qizheng::EarthlyBranch::Shen;
            if (has_match(qizheng::star_patterns(missing_year),
                          "刃临妻位") ||
                has_match(qizheng::star_patterns(missing_year),
                          "地雌战室") ||
                has_match(qizheng::star_patterns(missing_year),
                          "雄破禄宫") ||
                has_match(qizheng::star_patterns(missing_year),
                          "刃雄守命") ||
                has_match(qizheng::star_patterns(wrong_blade_life,
                                                 jiazi_context),
                          "刃临妻位") ||
                !has_match(
                    qizheng::star_patterns(wrong_blade_life,
                                           jiazi_context),
                    "地雌战室") ||
                has_match(qizheng::star_patterns(wrong_blade_life,
                                                 jiazi_context),
                          "雄破禄宫") ||
                has_match(qizheng::star_patterns(wrong_blade_life,
                                                 bingxu_context),
                          "刃雄守命") ||
                has_match(qizheng::star_patterns(only_male_life,
                                                 jiazi_context),
                          "刃雄守命") ||
                has_match(qizheng::star_patterns(only_blade_life,
                                                 jiazi_context),
                          "刃雄守命")) {
                std::puts("year shensha exclusion mismatch");
                ++failures;
            }
        }
        constexpr std::size_t moon_phase_cases = 3;
        {
            const qizheng::StarPatternContext night_context{
                qizheng::EarthlyBranch::Wei, false};
            qizheng::Chart lonely = neutral;
            lonely.life.palace = qizheng::EarthlyBranch::You;
            set_palace(lonely, qizheng::ChartBody::Moon,
                       qizheng::EarthlyBranch::Wei);
            set_longitude(lonely, qizheng::ChartBody::Sun, 0.0);
            set_longitude(lonely, qizheng::ChartBody::Moon,
                          180.0);
            const auto lonely_hits = qizheng::star_patterns(
                lonely, night_context);
            qizheng::Chart together = neutral;
            together.life.palace =
                qizheng::EarthlyBranch::You;
            set_palace(together, qizheng::ChartBody::Jupiter,
                       qizheng::EarthlyBranch::Wei);
            set_palace(together, qizheng::ChartBody::Moon,
                       qizheng::EarthlyBranch::Wei);
            set_longitude(together, qizheng::ChartBody::Sun, 0.0);
            set_longitude(together, qizheng::ChartBody::Moon,
                          180.0);
            const auto together_hits =
                qizheng::star_patterns(together, night_context);
            bool found_lonely = false;
            bool found_wood_moon = false;
            for (const qizheng::StarPatternMatch& hit :
                 lonely_hits) {
                if (check_context_match(
                        hit, "孤月独明",
                        qizheng::StarPatternNature::Unclassified)) {
                    found_lonely = true;
                }
            }
            for (const qizheng::StarPatternMatch& hit :
                 together_hits) {
                if (check_context_match(
                        hit, "木月清贵",
                        qizheng::StarPatternNature::Auspicious)) {
                    found_wood_moon = true;
                }
            }
            const auto lonely_day = qizheng::star_patterns(
                lonely,
                qizheng::StarPatternContext{
                    qizheng::EarthlyBranch::Wei, true});
            const auto lonely_winter = qizheng::star_patterns(
                lonely,
                qizheng::StarPatternContext{
                    qizheng::EarthlyBranch::Zi, false});
            const auto lonely_no_month = qizheng::star_patterns(
                lonely,
                qizheng::StarPatternContext{std::nullopt, false});
            qizheng::Chart early_moon = lonely;
            set_longitude(early_moon, qizheng::ChartBody::Moon,
                          60.0);
            const auto early_hits =
                qizheng::star_patterns(early_moon, night_context);
            const auto together_day = qizheng::star_patterns(
                together,
                qizheng::StarPatternContext{
                    qizheng::EarthlyBranch::Wei, true});
            const auto together_winter =
                qizheng::star_patterns(
                    together,
                    qizheng::StarPatternContext{
                        qizheng::EarthlyBranch::Zi, false});
            const auto together_no_month =
                qizheng::star_patterns(
                    together,
                    qizheng::StarPatternContext{std::nullopt,
                                                 false});
            qizheng::Chart together_early = together;
            set_longitude(together_early,
                          qizheng::ChartBody::Moon, 60.0);
            const auto together_early_hits =
                qizheng::star_patterns(together_early,
                                       night_context);
            if (!found_lonely || !found_wood_moon ||
                has_match(lonely_hits, "木月清贵") ||
                has_match(together_hits, "孤月独明") ||
                has_match(lonely_day, "孤月独明") ||
                has_match(lonely_winter, "孤月独明") ||
                has_match(lonely_no_month, "孤月独明") ||
                has_match(qizheng::star_patterns(lonely),
                          "孤月独明") ||
                has_match(early_hits, "孤月独明") ||
                has_match(together_day, "木月清贵") ||
                has_match(together_winter, "木月清贵") ||
                has_match(together_no_month, "木月清贵") ||
                has_match(qizheng::star_patterns(together),
                          "木月清贵") ||
                has_match(together_early_hits, "木月清贵")) {
                std::puts("moon-phase star pattern case mismatch");
                ++failures;
            }
            qizheng::Chart xiangyun = together;
            set_palace(xiangyun, qizheng::ChartBody::ZiQi,
                       qizheng::EarthlyBranch::Wei);
            const auto xiangyun_hits =
                qizheng::star_patterns(xiangyun, night_context);
            bool found_xiangyun = false;
            for (const qizheng::StarPatternMatch& hit :
                 xiangyun_hits) {
                if (check_context_match(
                        hit, "祥云捧月",
                        qizheng::StarPatternNature::Auspicious)) {
                    found_xiangyun = true;
                }
            }
            const auto xiangyun_day = qizheng::star_patterns(
                xiangyun,
                qizheng::StarPatternContext{
                    qizheng::EarthlyBranch::Wei, true});
            const auto xiangyun_winter = qizheng::star_patterns(
                xiangyun,
                qizheng::StarPatternContext{
                    qizheng::EarthlyBranch::Zi, false});
            qizheng::Chart xiangyun_early = xiangyun;
            set_longitude(xiangyun_early, qizheng::ChartBody::Moon,
                          60.0);
            const auto xiangyun_early_hits =
                qizheng::star_patterns(xiangyun_early,
                                       night_context);
            qizheng::Chart xiangyun_apart = xiangyun;
            set_palace(xiangyun_apart, qizheng::ChartBody::ZiQi,
                       qizheng::EarthlyBranch::Zi);
            const auto xiangyun_apart_hits =
                qizheng::star_patterns(xiangyun_apart,
                                       night_context);
            if (!found_xiangyun ||
                has_match(xiangyun_day, "祥云捧月") ||
                !has_match(xiangyun_winter, "祥云捧月") ||
                has_match(xiangyun_early_hits, "祥云捧月") ||
                has_match(xiangyun_apart_hits, "祥云捧月") ||
                has_match(qizheng::star_patterns(xiangyun),
                          "祥云捧月")) {
                std::puts("xiangyun star pattern case mismatch");
                ++failures;
            }
        }
        constexpr std::size_t cold_moon_cases = 1;
        {
            qizheng::Chart candidate = neutral;
            set_palace(candidate, qizheng::ChartBody::Moon,
                       qizheng::EarthlyBranch::Wei);
            const auto night = qizheng::star_patterns(
                candidate,
                qizheng::StarPatternContext{
                    qizheng::EarthlyBranch::Zi, false});
            bool found = false;
            for (const qizheng::StarPatternMatch& hit : night) {
                if (check_context_match(
                        hit, "寒月单行",
                        qizheng::StarPatternNature::Inauspicious)) {
                    found = true;
                }
            }
            const auto day = qizheng::star_patterns(
                candidate,
                qizheng::StarPatternContext{
                    qizheng::EarthlyBranch::Zi, true});
            const auto non_winter = qizheng::star_patterns(
                candidate,
                qizheng::StarPatternContext{
                    qizheng::EarthlyBranch::Wei, false});
            const auto no_day = qizheng::star_patterns(
                candidate,
                qizheng::StarPatternContext{
                    qizheng::EarthlyBranch::Zi, std::nullopt});
            qizheng::Chart accompanied = candidate;
            set_palace(accompanied, qizheng::ChartBody::Jupiter,
                       qizheng::EarthlyBranch::Wei);
            const auto accompanied_night =
                qizheng::star_patterns(
                    accompanied,
                    qizheng::StarPatternContext{
                        qizheng::EarthlyBranch::Zi, false});
            if (!found || has_match(day, "寒月单行") ||
                has_match(non_winter, "寒月单行") ||
                has_match(no_day, "寒月单行") ||
                has_match(accompanied_night, "寒月单行")) {
                std::puts("cold-moon star pattern mismatch");
                ++failures;
            }
        }
        for (const MonthCase& item : month_cases) {
            qizheng::Chart candidate = neutral;
            set_palace(candidate, qizheng::ChartBody::Sun, item.palace);
            set_palace(candidate, item.body, item.palace);
            const auto matching = qizheng::star_patterns(
                candidate,
                qizheng::StarPatternContext{item.matching_month,
                                             std::nullopt});
            bool found = false;
            for (const qizheng::StarPatternMatch& hit : matching) {
                if (check_context_match(
                        hit, item.name,
                        qizheng::StarPatternNature::Auspicious)) {
                    found = true;
                }
            }
            const auto other = qizheng::star_patterns(
                candidate,
                qizheng::StarPatternContext{item.other_month,
                                             std::nullopt});
            const auto day_only = qizheng::star_patterns(
                candidate,
                qizheng::StarPatternContext{std::nullopt, true});
            if (!found || has_match(other, item.name) ||
                has_match(day_only, item.name) ||
                has_match(qizheng::star_patterns(candidate), item.name)) {
                std::fprintf(
                    stderr, "month star pattern case %.*s mismatch\n",
                    static_cast<int>(item.name.size()), item.name.data());
                ++failures;
            }
        }

        struct DayCase {
            std::string_view name;
            qizheng::ChartBody subject;
            qizheng::ChartBody companion;
            qizheng::ChartBody alternative;
            bool day_birth;
            qizheng::StarPatternNature nature;
        };
        const std::array<DayCase, 4> day_cases = {{
            {"土计掩月", qizheng::ChartBody::Moon,
             qizheng::ChartBody::Saturn, qizheng::ChartBody::JiDu,
             false, qizheng::StarPatternNature::Inauspicious},
            {"木蔽阳光", qizheng::ChartBody::Sun,
             qizheng::ChartBody::Jupiter, qizheng::ChartBody::ZiQi,
             true, qizheng::StarPatternNature::Inauspicious},
            {"火罗犯日", qizheng::ChartBody::Sun,
             qizheng::ChartBody::Mars, qizheng::ChartBody::LuoHou,
             true, qizheng::StarPatternNature::Inauspicious},
            {"日月并明", qizheng::ChartBody::Sun,
             qizheng::ChartBody::Moon, qizheng::ChartBody::Moon,
             true, qizheng::StarPatternNature::Auspicious},
        }};
        for (const DayCase& item : day_cases) {
            for (const qizheng::ChartBody companion :
                 {item.companion, item.alternative}) {
                qizheng::Chart candidate = neutral;
                set_palace(candidate, item.subject,
                           qizheng::EarthlyBranch::You);
                set_palace(candidate, companion,
                           qizheng::EarthlyBranch::You);
                const auto matching = qizheng::star_patterns(
                    candidate,
                    qizheng::StarPatternContext{std::nullopt,
                                                 item.day_birth});
                bool found = false;
                for (const qizheng::StarPatternMatch& hit : matching) {
                    if (check_context_match(
                            hit, item.name,
                            item.nature)) {
                        found = true;
                    }
                }
                const auto opposite = qizheng::star_patterns(
                    candidate,
                    qizheng::StarPatternContext{std::nullopt,
                                                 !item.day_birth});
                const auto month_only = qizheng::star_patterns(
                    candidate,
                    qizheng::StarPatternContext{qizheng::EarthlyBranch::Yin,
                                                 std::nullopt});
                if (!found || has_match(opposite, item.name) ||
                    has_match(month_only, item.name) ||
                    has_match(qizheng::star_patterns(candidate),
                              item.name)) {
                    std::fprintf(
                        stderr, "day star pattern case %.*s mismatch\n",
                        static_cast<int>(item.name.size()),
                        item.name.data());
                    ++failures;
                }
            }
        }
        struct MonthPairCase {
            std::string_view name;
            qizheng::ChartBody first;
            qizheng::ChartBody second;
            qizheng::EarthlyBranch matching_month;
            qizheng::EarthlyBranch other_month;
        };
        const std::array<MonthPairCase, 3> month_pair_cases = {{
            {"土金坚实", qizheng::ChartBody::Saturn,
             qizheng::ChartBody::Venus, qizheng::EarthlyBranch::Yin,
             qizheng::EarthlyBranch::Hai},
            {"木火文明", qizheng::ChartBody::Jupiter,
             qizheng::ChartBody::Mars, qizheng::EarthlyBranch::Yin,
             qizheng::EarthlyBranch::Shen},
            {"火土高强", qizheng::ChartBody::Mars,
             qizheng::ChartBody::Saturn, qizheng::EarthlyBranch::Yin,
             qizheng::EarthlyBranch::Wu},
        }};
        for (const MonthPairCase& item : month_pair_cases) {
            qizheng::Chart candidate = neutral;
            set_palace(candidate, item.first,
                       qizheng::EarthlyBranch::Chou);
            set_palace(candidate, item.second,
                       qizheng::EarthlyBranch::Chou);
            const auto matching = qizheng::star_patterns(
                candidate,
                qizheng::StarPatternContext{item.matching_month,
                                             std::nullopt});
            bool found = false;
            for (const qizheng::StarPatternMatch& hit : matching) {
                if (check_context_match(
                        hit, item.name,
                        qizheng::StarPatternNature::Auspicious)) {
                    found = true;
                }
            }
            const auto other = qizheng::star_patterns(
                candidate,
                qizheng::StarPatternContext{item.other_month,
                                             std::nullopt});
            const auto day_only = qizheng::star_patterns(
                candidate,
                qizheng::StarPatternContext{std::nullopt, false});
            if (!found || has_match(other, item.name) ||
                has_match(day_only, item.name) ||
                has_match(qizheng::star_patterns(candidate), item.name)) {
                std::fprintf(
                    stderr, "month pair star pattern case %.*s mismatch\n",
                    static_cast<int>(item.name.size()),
                    item.name.data());
                ++failures;
            }
        }
        constexpr std::size_t fire_moon_cases = 1;
        {
            constexpr std::array<qizheng::EarthlyBranch, 2> palaces = {
                qizheng::EarthlyBranch::Zi,
                qizheng::EarthlyBranch::Chou};
            for (std::size_t index = 0; index < palaces.size(); ++index) {
                const qizheng::EarthlyBranch palace = palaces[index];
                const qizheng::EarthlyBranch other = palaces[1 - index];
                qizheng::Chart candidate = neutral;
                candidate.life.palace = palace;
                set_palace(candidate, qizheng::ChartBody::Mars, palace);
                set_palace(candidate, qizheng::ChartBody::Moon, palace);
                const auto night = qizheng::star_patterns(
                    candidate,
                    qizheng::StarPatternContext{std::nullopt, false});
                bool found = false;
                for (const qizheng::StarPatternMatch& hit : night) {
                    if (check_context_match(
                            hit, "火月同宵",
                            qizheng::StarPatternNature::Auspicious)) {
                        found = true;
                    }
                }
                const auto day = qizheng::star_patterns(
                    candidate,
                    qizheng::StarPatternContext{std::nullopt, true});
                const auto no_context =
                    qizheng::star_patterns(candidate);
                qizheng::Chart outside = neutral;
                outside.life.palace = palace;
                set_palace(outside, qizheng::ChartBody::Mars, other);
                set_palace(outside, qizheng::ChartBody::Moon, other);
                const auto outside_night = qizheng::star_patterns(
                    outside,
                    qizheng::StarPatternContext{std::nullopt, false});
                qizheng::Chart other_life = neutral;
                other_life.life.palace = qizheng::EarthlyBranch::Yin;
                set_palace(other_life, qizheng::ChartBody::Mars,
                           qizheng::EarthlyBranch::Yin);
                set_palace(other_life, qizheng::ChartBody::Moon,
                           qizheng::EarthlyBranch::Yin);
                const auto other_life_night = qizheng::star_patterns(
                    other_life,
                    qizheng::StarPatternContext{std::nullopt, false});
                if (!found || has_match(day, "火月同宵") ||
                    has_match(no_context, "火月同宵") ||
                    has_match(outside_night, "火月同宵") ||
                    has_match(other_life_night, "火月同宵")) {
                    std::puts("fire-moon star pattern case mismatch");
                    ++failures;
                }
            }
        }
        constexpr std::size_t jin_yue_cases = 1;
        {
            constexpr std::array<qizheng::EarthlyBranch, 3> palaces = {
                qizheng::EarthlyBranch::Wei,
                qizheng::EarthlyBranch::Si,
                qizheng::EarthlyBranch::Shen};
            for (const qizheng::EarthlyBranch palace : palaces) {
                qizheng::Chart candidate = neutral;
                candidate.life.palace = qizheng::EarthlyBranch::You;
                set_palace(candidate, qizheng::ChartBody::Venus, palace);
                set_palace(candidate, qizheng::ChartBody::Moon, palace);
                const qizheng::StarPatternContext night_autumn{
                    qizheng::EarthlyBranch::You, false};
                const auto matching =
                    qizheng::star_patterns(candidate, night_autumn);
                bool found = false;
                for (const qizheng::StarPatternMatch& hit : matching) {
                    if (check_context_match(
                            hit, "金助月华",
                            qizheng::StarPatternNature::Auspicious)) {
                        found = true;
                    }
                }
                const auto day = qizheng::star_patterns(
                    candidate,
                    qizheng::StarPatternContext{
                        qizheng::EarthlyBranch::You, true});
                const auto other_month = qizheng::star_patterns(
                    candidate,
                    qizheng::StarPatternContext{
                        qizheng::EarthlyBranch::Zi, false});
                const auto no_context =
                    qizheng::star_patterns(candidate);
                qizheng::Chart bad_life = candidate;
                bad_life.life.palace = qizheng::EarthlyBranch::Yin;
                const auto bad_life_night = qizheng::star_patterns(
                    bad_life, night_autumn);
                qizheng::Chart bad_palace = neutral;
                bad_palace.life.palace =
                    qizheng::EarthlyBranch::You;
                set_palace(bad_palace, qizheng::ChartBody::Venus,
                           qizheng::EarthlyBranch::Mao);
                set_palace(bad_palace, qizheng::ChartBody::Moon,
                           qizheng::EarthlyBranch::Mao);
                const auto bad_palace_night = qizheng::star_patterns(
                    bad_palace, night_autumn);
                if (!found || has_match(day, "金助月华") ||
                    has_match(other_month, "金助月华") ||
                    has_match(no_context, "金助月华") ||
                    has_match(bad_life_night, "金助月华") ||
                    has_match(bad_palace_night, "金助月华")) {
                    std::puts("jin-yue star pattern case mismatch");
                    ++failures;
                }
            }
        }
        {
            qizheng::Chart combined = neutral;
            set_palace(combined, qizheng::ChartBody::Sun,
                       qizheng::EarthlyBranch::Wu);
            set_palace(combined, qizheng::ChartBody::Mars,
                       qizheng::EarthlyBranch::Wu);
            set_palace(combined, qizheng::ChartBody::Jupiter,
                       qizheng::EarthlyBranch::Wu);
            set_palace(combined, qizheng::ChartBody::ZiQi,
                       qizheng::EarthlyBranch::Wu);
            const auto hits = qizheng::star_patterns(
                combined,
                qizheng::StarPatternContext{qizheng::EarthlyBranch::Wu,
                                             true});
            int previous = -1;
            int checked = 0;
            bool ordered = true;
            for (const qizheng::StarPatternMatch& hit : hits) {
                std::size_t index = 0;
                while (index < kNames.size() &&
                       kNames[index] != hit.name) {
                    ++index;
                }
                if (index == kNames.size() &&
                    (hit.name.starts_with("日月拱") ||
                     hit.name.starts_with("日月夹") ||
                     hit.name.starts_with("命临") ||
                     hit.name.starts_with("命居") ||
                     hit.name.starts_with("命入") ||
                     hit.name.starts_with("命坐") ||
                     hit.name.starts_with("命安") ||
                     hit.name.starts_with("命登") ||
                     hit.name.starts_with("身居") ||
                     hit.name.starts_with("身临") ||
                     hit.name.starts_with("身入") ||
                     hit.name.starts_with("身坐") ||
                     hit.name.starts_with("财") ||
                     hit.name.starts_with("田") ||
                     hit.name.starts_with("官") ||
                     hit.name.starts_with("福") ||
                     hit.name.starts_with("妻") ||
                     hit.name.starts_with("子") ||
                     hit.name.starts_with("嗣") ||
                     hit.name.starts_with("禄"))) {
                    continue;
                }
                if (index == kNames.size() ||
                    static_cast<int>(index) <= previous) {
                    ordered = false;
                }
                previous = static_cast<int>(index);
                if (hit.name == "木蔽阳光" || hit.name == "朱雀衔符" ||
                    hit.name == "火罗犯日" || hit.name == "炁日同宫") {
                    ++checked;
                }
            }
            if (!ordered || checked != 4) {
                std::puts("context star pattern order mismatch");
                ++failures;
            }
        }
        constexpr std::size_t taiyi_cases = 1;
        {
            qizheng::Chart candidate = neutral;
            set_palace(candidate, qizheng::ChartBody::Moon,
                       qizheng::EarthlyBranch::Wu);
            set_palace(candidate, qizheng::ChartBody::YueBei,
                       qizheng::EarthlyBranch::Wu);
            set_longitude(candidate, qizheng::ChartBody::Sun, 0.0);
            set_longitude(candidate, qizheng::ChartBody::Moon, 180.0);
            const qizheng::StarPatternContext context{
                qizheng::EarthlyBranch::Yin, false};
            const auto matching =
                qizheng::star_patterns(candidate, context);
            bool found = false;
            for (const qizheng::StarPatternMatch& hit : matching) {
                if (check_context_match(
                        hit, "太乙抱蟾",
                        qizheng::StarPatternNature::Unclassified)) {
                    found = true;
                }
            }
            const auto day = qizheng::star_patterns(
                candidate,
                qizheng::StarPatternContext{
                    qizheng::EarthlyBranch::Yin, true});
            const auto winter = qizheng::star_patterns(
                candidate,
                qizheng::StarPatternContext{
                    qizheng::EarthlyBranch::Hai, false});
            qizheng::Chart not_quarter = candidate;
            set_longitude(not_quarter, qizheng::ChartBody::Moon, 10.0);
            const auto non_phase = qizheng::star_patterns(
                not_quarter, context);
            qizheng::Chart separate = neutral;
            set_palace(separate, qizheng::ChartBody::Moon,
                       qizheng::EarthlyBranch::Wu);
            set_palace(separate, qizheng::ChartBody::YueBei,
                       qizheng::EarthlyBranch::Wei);
            set_longitude(separate, qizheng::ChartBody::Sun, 0.0);
            set_longitude(separate, qizheng::ChartBody::Moon, 180.0);
            const auto different =
                qizheng::star_patterns(separate, context);
            const auto no_month = qizheng::star_patterns(
                candidate,
                qizheng::StarPatternContext{std::nullopt, false});
            const auto no_day = qizheng::star_patterns(
                candidate,
                qizheng::StarPatternContext{
                    qizheng::EarthlyBranch::Yin, std::nullopt});
            if (!found || has_match(day, "太乙抱蟾") ||
                has_match(winter, "太乙抱蟾") ||
                has_match(non_phase, "太乙抱蟾") ||
                has_match(different, "太乙抱蟾") ||
                has_match(no_month, "太乙抱蟾") ||
                has_match(no_day, "太乙抱蟾")) {
                std::puts("taiyi star pattern mismatch");
                ++failures;
            }
        }
        constexpr std::size_t doushao_cases = 1;
        {
            qizheng::Chart candidate = neutral;
            candidate.life.palace = qizheng::EarthlyBranch::Hai;
            const qizheng::StarPatternContext context{
                qizheng::EarthlyBranch::Yin, std::nullopt,
                qizheng::HeavenlyStem::Jia,
                qizheng::EarthlyBranch::Zi,
                qizheng::EarthlyBranch::Xu};
            const auto matching =
                qizheng::star_patterns(candidate, context);
            bool found = false;
            for (const qizheng::StarPatternMatch& hit : matching) {
                if (check_context_match(
                        hit, "斗杓指禄",
                        qizheng::StarPatternNature::Unclassified)) {
                    found = true;
                }
            }
            qizheng::Chart wrong_life = neutral;
            wrong_life.life.palace = qizheng::EarthlyBranch::Zi;
            const auto bad_life =
                qizheng::star_patterns(wrong_life, context);
            const auto wrong_hour = qizheng::star_patterns(
                candidate,
                qizheng::StarPatternContext{
                    qizheng::EarthlyBranch::Yin, std::nullopt,
                    qizheng::HeavenlyStem::Jia,
                    qizheng::EarthlyBranch::Zi,
                    qizheng::EarthlyBranch::Zi});
            const auto no_month = qizheng::star_patterns(
                candidate,
                qizheng::StarPatternContext{
                    std::nullopt, std::nullopt,
                    qizheng::HeavenlyStem::Jia,
                    qizheng::EarthlyBranch::Zi,
                    qizheng::EarthlyBranch::Xu});
            const auto no_hour = qizheng::star_patterns(
                candidate,
                qizheng::StarPatternContext{
                    qizheng::EarthlyBranch::Yin, std::nullopt,
                    qizheng::HeavenlyStem::Jia,
                    qizheng::EarthlyBranch::Zi});
            const auto no_year = qizheng::star_patterns(
                candidate,
                qizheng::StarPatternContext{
                    qizheng::EarthlyBranch::Yin, std::nullopt,
                    std::nullopt, std::nullopt,
                    qizheng::EarthlyBranch::Xu});
            if (!found || has_match(bad_life, "斗杓指禄") ||
                has_match(wrong_hour, "斗杓指禄") ||
                has_match(no_month, "斗杓指禄") ||
                has_match(no_hour, "斗杓指禄") ||
                has_match(no_year, "斗杓指禄")) {
                std::puts("doushao star pattern mismatch");
                ++failures;
            }
        }
        constexpr std::size_t new_moon_cases = 2;
        {
            qizheng::Chart new_moon = neutral;
            set_longitude(new_moon, qizheng::ChartBody::Sun, 0.0);
            set_longitude(new_moon, qizheng::ChartBody::Moon, 30.0);
            set_palace(new_moon, qizheng::ChartBody::Moon,
                       qizheng::EarthlyBranch::Wu);
            set_palace(new_moon, qizheng::ChartBody::LuoHou,
                       qizheng::EarthlyBranch::Wu);
            const qizheng::StarPatternContext night{
                std::nullopt, false};
            bool found_luo_moon = false;
            bool found_both_dim = false;
            for (const qizheng::StarPatternMatch& hit :
                 qizheng::star_patterns(new_moon, night)) {
                if (check_context_match(
                        hit, "罗月交辉",
                        qizheng::StarPatternNature::Auspicious)) {
                    found_luo_moon = true;
                }
                if (check_context_match(
                        hit, "阴阳俱晦",
                        qizheng::StarPatternNature::Inauspicious)) {
                    found_both_dim = true;
                }
            }
            const auto day = qizheng::star_patterns(
                new_moon,
                qizheng::StarPatternContext{std::nullopt, true});
            const auto no_day = qizheng::star_patterns(new_moon);
            qizheng::Chart not_new_moon = neutral;
            set_longitude(not_new_moon, qizheng::ChartBody::Sun, 0.0);
            set_longitude(not_new_moon, qizheng::ChartBody::Moon, 90.0);
            set_palace(not_new_moon, qizheng::ChartBody::Moon,
                       qizheng::EarthlyBranch::Wu);
            set_palace(not_new_moon, qizheng::ChartBody::LuoHou,
                       qizheng::EarthlyBranch::Wu);
            const auto not_new_night = qizheng::star_patterns(
                not_new_moon, night);
            qizheng::Chart separate_luo = new_moon;
            set_palace(separate_luo, qizheng::ChartBody::LuoHou,
                       qizheng::EarthlyBranch::Wei);
            const auto separate_night = qizheng::star_patterns(
                separate_luo, night);
            if (!found_luo_moon || !found_both_dim ||
                has_match(day, "罗月交辉") ||
                has_match(day, "阴阳俱晦") ||
                has_match(no_day, "罗月交辉") ||
                has_match(no_day, "阴阳俱晦") ||
                has_match(not_new_night, "罗月交辉") ||
                has_match(not_new_night, "阴阳俱晦") ||
                has_match(separate_night, "罗月交辉") ||
                !has_match(separate_night, "阴阳俱晦")) {
                std::puts("new-moon star pattern mismatch");
                ++failures;
            }
        }
        constexpr std::size_t leading_regent_cases = 2;
        {
            qizheng::Chart moon_leading = neutral;
            set_order_longitude(moon_leading, qizheng::ChartBody::Moon,
                                10.0);
            set_order_longitude(moon_leading, qizheng::ChartBody::Mercury,
                                20.0);
            set_order_longitude(moon_leading, qizheng::ChartBody::Venus,
                                30.0);
            set_order_longitude(moon_leading, qizheng::ChartBody::Mars,
                                40.0);
            set_order_longitude(moon_leading, qizheng::ChartBody::Jupiter,
                                50.0);
            set_order_longitude(moon_leading, qizheng::ChartBody::Saturn,
                                60.0);
            set_order_longitude(moon_leading, qizheng::ChartBody::Sun,
                                200.0);
            set_order_longitude(moon_leading, qizheng::ChartBody::ZiQi,
                                210.0);
            set_order_longitude(moon_leading, qizheng::ChartBody::YueBei,
                                220.0);
            set_order_longitude(moon_leading, qizheng::ChartBody::LuoHou,
                                230.0);
            set_order_longitude(moon_leading, qizheng::ChartBody::JiDu,
                                240.0);
            const auto night = qizheng::star_patterns(
                moon_leading,
                qizheng::StarPatternContext{std::nullopt, false});
            bool found = false;
            for (const qizheng::StarPatternMatch& hit : night) {
                if (check_context_match(
                        hit, "五星随月",
                        qizheng::StarPatternNature::Auspicious)) {
                    found = true;
                }
            }
            const auto day = qizheng::star_patterns(
                moon_leading,
                qizheng::StarPatternContext{std::nullopt, true});
            const auto no_day = qizheng::star_patterns(moon_leading);
            qizheng::Chart moon_blocked = moon_leading;
            set_order_longitude(moon_blocked, qizheng::ChartBody::Sun,
                                15.0);
            const auto blocked_night = qizheng::star_patterns(
                moon_blocked,
                qizheng::StarPatternContext{std::nullopt, false});
            if (!found || has_match(day, "五星随月") ||
                has_match(no_day, "五星随月") ||
                has_match(blocked_night, "五星随月")) {
                std::puts("moon-leading star pattern mismatch");
                ++failures;
            }
        }
        {
            qizheng::Chart sun_leading = neutral;
            set_order_longitude(sun_leading, qizheng::ChartBody::Sun,
                                10.0);
            set_order_longitude(sun_leading, qizheng::ChartBody::Mercury,
                                20.0);
            set_order_longitude(sun_leading, qizheng::ChartBody::Venus,
                                30.0);
            set_order_longitude(sun_leading, qizheng::ChartBody::Mars,
                                40.0);
            set_order_longitude(sun_leading, qizheng::ChartBody::Jupiter,
                                50.0);
            set_order_longitude(sun_leading, qizheng::ChartBody::Saturn,
                                60.0);
            set_order_longitude(sun_leading, qizheng::ChartBody::Moon,
                                200.0);
            set_order_longitude(sun_leading, qizheng::ChartBody::ZiQi,
                                210.0);
            set_order_longitude(sun_leading, qizheng::ChartBody::YueBei,
                                220.0);
            set_order_longitude(sun_leading, qizheng::ChartBody::LuoHou,
                                230.0);
            set_order_longitude(sun_leading, qizheng::ChartBody::JiDu,
                                240.0);
            const auto day = qizheng::star_patterns(
                sun_leading,
                qizheng::StarPatternContext{std::nullopt, true});
            bool found = false;
            for (const qizheng::StarPatternMatch& hit : day) {
                if (check_context_match(
                        hit, "五曜随阳",
                        qizheng::StarPatternNature::Auspicious)) {
                    found = true;
                }
            }
            const auto night = qizheng::star_patterns(
                sun_leading,
                qizheng::StarPatternContext{std::nullopt, false});
            const auto no_day = qizheng::star_patterns(sun_leading);
            qizheng::Chart sun_blocked = sun_leading;
            set_order_longitude(sun_blocked, qizheng::ChartBody::Moon,
                                15.0);
            const auto blocked_day = qizheng::star_patterns(
                sun_blocked,
                qizheng::StarPatternContext{std::nullopt, true});
            if (!found || has_match(night, "五曜随阳") ||
                has_match(no_day, "五曜随阳") ||
                has_match(blocked_day, "五曜随阳")) {
                std::puts("sun-leading star pattern mismatch");
                ++failures;
            }
        }
        if (cases.size() + month_cases.size() + day_cases.size() +
                month_pair_cases.size() + fire_moon_cases +
                jin_yue_cases + moon_phase_cases +
                cold_moon_cases + year_shensha_cases +
                taiyi_cases + doushao_cases + new_moon_cases +
                leading_regent_cases !=
            kNames.size()) {
            std::puts("star pattern context test list mismatch");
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
    qizheng::ChartOptions invalid_yuebei;
    invalid_yuebei.yuebei_model =
        static_cast<qizheng::YuebeiModel>(99);
    if (qizheng::build_chart(
            provider,
            qizheng::ChartRequest{kJd, kJd, qizheng::EarthlyBranch::Xu,
                                  invalid_yuebei})) {
        std::puts("expected invalid Yuebei model to error");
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
