#include <array>
#include <cmath>
#include <cstdio>
#include <string_view>

#include "qizheng/limit.hpp"

// GoodStar qizheng-data v1.0.0 (CC BY 4.0, https://goodstar.app) is the
// source for the printed Zheng-chart values and the palace-year table.

namespace {

constexpr double kDu = 360.0 / 365.2575;

struct LimitCase {
    int chart;
    qizheng::EarthlyBranch palace;
    qizheng::Mansion life_mansion;
    int printed_life_degree;
    int printed_age;
    int goodstar_age;
};

// First limit ages from the forty charts. Chart 29 has no readable first age
// and is omitted; every other chart's life palace, life mansion and life
// degree are readable. `goodstar_age` is the result of GoodStar's
// examples/forty_charts.py rule, with the printed whole degree treated as
// the middle of that ancient degree.
constexpr LimitCase kLimitCases[] = {
    {1, qizheng::EarthlyBranch::Mao, qizheng::Mansion::Di, 7, 12, 13},
    {2, qizheng::EarthlyBranch::Yin, qizheng::Mansion::Wei1, 6, 12, 12},
    {3, qizheng::EarthlyBranch::Xu, qizheng::Mansion::Lou, 8, 18, 18},
    {4, qizheng::EarthlyBranch::Wu, qizheng::Mansion::Zhang, 6, 18, 18},
    {5, qizheng::EarthlyBranch::Wei, qizheng::Mansion::Jing, 18, 14, 14},
    {6, qizheng::EarthlyBranch::Shen, qizheng::Mansion::Bi3, 13, 13, 13},
    {7, qizheng::EarthlyBranch::Yin, qizheng::Mansion::Ji, 3, 17, 17},
    {8, qizheng::EarthlyBranch::Zi, qizheng::Mansion::Xu, 9, 16, 17},
    {9, qizheng::EarthlyBranch::Chen, qizheng::Mansion::Jiao, 6, 15, 15},
    {10, qizheng::EarthlyBranch::Hai, qizheng::Mansion::Shi, 5, 13, 13},
    {11, qizheng::EarthlyBranch::Shen, qizheng::Mansion::Jing, 1, 18, 18},
    {12, qizheng::EarthlyBranch::Wu, qizheng::Mansion::Liu, 11, 13, 13},
    {13, qizheng::EarthlyBranch::You, qizheng::Mansion::Wei3, 9, 12, 12},
    {14, qizheng::EarthlyBranch::Wu, qizheng::Mansion::Xing, 6, 16, 16},
    {15, qizheng::EarthlyBranch::Chou, qizheng::Mansion::Dou, 18, 15, 15},
    {16, qizheng::EarthlyBranch::Xu, qizheng::Mansion::Kui, 10, 13, 13},
    {17, qizheng::EarthlyBranch::Zi, qizheng::Mansion::Nv, 6, 12, 12},
    {18, qizheng::EarthlyBranch::You, qizheng::Mansion::Wei3, 15, 14, 14},
    {19, qizheng::EarthlyBranch::You, qizheng::Mansion::Bi3, 1, 19, 19},
    {20, qizheng::EarthlyBranch::Yin, qizheng::Mansion::Ji, 6, 18, 18},
    {21, qizheng::EarthlyBranch::Shen, qizheng::Mansion::Jing, 1, 18, 18},
    {22, qizheng::EarthlyBranch::Xu, qizheng::Mansion::Lou, 10, 19, 19},
    {23, qizheng::EarthlyBranch::Si, qizheng::Mansion::Zhen, 4, 18, 19},
    {24, qizheng::EarthlyBranch::Shen, qizheng::Mansion::Bi3, 15, 13, 13},
    {25, qizheng::EarthlyBranch::Hai, qizheng::Mansion::Shi, 6, 13, 14},
    {26, qizheng::EarthlyBranch::Shen, qizheng::Mansion::Jing, 3, 19, 19},
    {27, qizheng::EarthlyBranch::Chou, qizheng::Mansion::Niu, 4, 19, 19},
    {28, qizheng::EarthlyBranch::Yin, qizheng::Mansion::Dou, 3, 20, 20},
    {30, qizheng::EarthlyBranch::Zi, qizheng::Mansion::Nv, 5, 12, 12},
    {31, qizheng::EarthlyBranch::Hai, qizheng::Mansion::Shi, 9, 14, 15},
    {32, qizheng::EarthlyBranch::Wei, qizheng::Mansion::Jing, 17, 13, 14},
    {33, qizheng::EarthlyBranch::Chen, qizheng::Mansion::Zhen, 16, 13, 13},
    {34, qizheng::EarthlyBranch::Si, qizheng::Mansion::Zhang, 16, 11, 11},
    {35, qizheng::EarthlyBranch::Mao, qizheng::Mansion::Di, 6, 12, 12},
    {36, qizheng::EarthlyBranch::Si, qizheng::Mansion::Yi, 10, 14, 15},
    {37, qizheng::EarthlyBranch::Zi, qizheng::Mansion::Wei2, 11, 20, 20},
    {38, qizheng::EarthlyBranch::Chen, qizheng::Mansion::Kang, 2, 18, 18},
    {39, qizheng::EarthlyBranch::Mao, qizheng::Mansion::Di, 7, 12, 13},
    {40, qizheng::EarthlyBranch::Wu, qizheng::Mansion::Liu, 6, 11, 11},
};

}  // namespace

int main() {
    int failures = 0;

    constexpr std::array<double, qizheng::kLimitSegmentCount>
        kExpectedYears = {10.0, 11.0, 15.0, 8.0, 7.0, 11.0,
                          4.5,  4.5,  4.5,  5.0, 5.0};
    constexpr std::array<std::string_view, qizheng::kLimitSegmentCount>
        kExpectedHouseNames = {"相貌", "福德", "官禄", "迁移", "疾厄",
                               "夫妻", "奴仆", "男女", "田宅", "兄弟",
                               "财帛"};
    const auto years = qizheng::limit_years();
    for (std::size_t index = 0; index < qizheng::kLimitSegmentCount;
         ++index) {
        if (years[index] != kExpectedYears[index] ||
            qizheng::house_name(qizheng::kLimitHouseOrder[index]) !=
                kExpectedHouseNames[index]) {
            std::fprintf(stderr, "limit segment %zu mismatch\n", index);
            ++failures;
        }
    }

    {
        using qizheng::EarthlyBranch;
        constexpr std::array<EarthlyBranch, 4> kSmallLimits = {
            EarthlyBranch::Shen, EarthlyBranch::Wei,
            EarthlyBranch::Wu,   EarthlyBranch::Si};
        for (std::size_t age = 1; age <= kSmallLimits.size(); ++age) {
            const auto palace = qizheng::small_limit_palace(
                EarthlyBranch::Shen, static_cast<int>(age));
            if (!palace || *palace != kSmallLimits[age - 1]) {
                std::puts("small limit sequence mismatch");
                ++failures;
            }
        }
        if (qizheng::small_limit_palace(
                EarthlyBranch::Shen, 13) !=
                std::optional<EarthlyBranch>{EarthlyBranch::Shen} ||
            qizheng::small_limit_palace(
                EarthlyBranch::Shen, 0) ||
            qizheng::small_limit_palace(
                static_cast<EarthlyBranch>(99), 1)) {
            std::puts("small limit wrap/boundary mismatch");
            ++failures;
        }
    }

    {
        const auto expect_end = [&](double degree, int expected) {
            const auto end = qizheng::child_limit_end_age(degree);
            if (!end || *end != expected) {
                std::fprintf(stderr,
                             "child limit end mismatch: %.3f\n", degree);
                ++failures;
            }
        };
        expect_end(0.0, 9);
        expect_end(2.0, 10);
        expect_end(3.0, 10);
        expect_end(12.5, 13);
        expect_end(13.5, 14);
        expect_end(29.9, 19);
        if (qizheng::child_limit_end_age(-0.1) ||
            qizheng::child_limit_end_age(std::nan(""))) {
            std::puts("child limit end invalid input mismatch");
            ++failures;
        }
    }

    {
        using qizheng::EarthlyBranch;
        constexpr std::array<EarthlyBranch, 15> kChildLimitPalaces = {
            EarthlyBranch::Shen, EarthlyBranch::Wei,
            EarthlyBranch::Chou, EarthlyBranch::Yin,
            EarthlyBranch::Xu,   EarthlyBranch::Hai,
            EarthlyBranch::Zi,   EarthlyBranch::Chou,
            EarthlyBranch::Yin,  EarthlyBranch::Mao,
            EarthlyBranch::Chen, EarthlyBranch::Si,
            EarthlyBranch::Wu,   EarthlyBranch::Wei,
            EarthlyBranch::Shen};
        for (std::size_t age = 1; age <= kChildLimitPalaces.size(); ++age) {
            const auto palace = qizheng::child_limit_palace(
                EarthlyBranch::Shen, static_cast<int>(age));
            if (!palace || *palace != kChildLimitPalaces[age - 1]) {
                std::fprintf(stderr,
                             "child limit sequence mismatch: age %zu\n",
                             age);
                ++failures;
            }
        }
        if (qizheng::child_limit_palace(
                EarthlyBranch::Shen, 16) !=
                std::optional<EarthlyBranch>{EarthlyBranch::Shen} ||
            qizheng::child_limit_palace(
                EarthlyBranch::Shen, 0) ||
            qizheng::child_limit_palace(
                static_cast<EarthlyBranch>(99), 1)) {
            std::puts("child limit clamp/boundary mismatch");
            ++failures;
        }
    }

    {
        using qizheng::EarthlyBranch;
        const auto expect = [&](EarthlyBranch life, int age,
                                int birth_month, int current_month,
                                EarthlyBranch expected) {
            const auto palace = qizheng::month_limit_palace(
                life, age, birth_month, current_month);
            if (!palace || *palace != expected) {
                std::fprintf(stderr,
                             "month limit mismatch: age %d, %d->%d\n",
                             age, birth_month, current_month);
                ++failures;
            }
        };
        expect(EarthlyBranch::Shen, 15, 10, 10, EarthlyBranch::Wu);
        expect(EarthlyBranch::Shen, 15, 10, 12, EarthlyBranch::Chen);
        expect(EarthlyBranch::Shen, 15, 10, 2, EarthlyBranch::Mao);
        expect(EarthlyBranch::Shen, 2, 10, 11, EarthlyBranch::Wu);
        expect(EarthlyBranch::Shen, 1, 10, 9, EarthlyBranch::Xu);
        if (qizheng::month_limit_palace(
                EarthlyBranch::Shen, 0, 10, 11) ||
            qizheng::month_limit_palace(
                EarthlyBranch::Shen, 15, 0, 11) ||
            qizheng::month_limit_palace(
                EarthlyBranch::Shen, 15, 10, 13) ||
            qizheng::month_limit_palace(
                static_cast<EarthlyBranch>(99), 15, 10, 11)) {
            std::puts("month limit invalid input mismatch");
            ++failures;
        }
    }

    {
        using qizheng::EarthlyBranch;
        qizheng::LimitStart start;
        start.first_age = 11;
        const auto ranges = qizheng::limit_ranges(start);
        if (!ranges) {
            std::puts("fly limit ranges failed");
            ++failures;
        } else {
            const auto expect = [&](EarthlyBranch life, int age,
                                    EarthlyBranch first,
                                    std::optional<EarthlyBranch> second) {
                const auto value =
                    qizheng::fly_limit_palace(life, *ranges, age);
                if (!value || value->first != first ||
                    value->second != second) {
                    std::fprintf(stderr,
                                 "fly limit mismatch: age %d\n", age);
                    ++failures;
                }
            };
            // 命宫午、起限 11 岁：与《洞微飞限》午宫立命示例核对。
            expect(EarthlyBranch::Wu, 11, EarthlyBranch::Wei,
                   std::nullopt);
            expect(EarthlyBranch::Wu, 13, EarthlyBranch::Chou,
                   std::nullopt);
            expect(EarthlyBranch::Wu, 15, EarthlyBranch::Mao,
                   std::nullopt);
            expect(EarthlyBranch::Wu, 16, EarthlyBranch::Hai,
                   std::nullopt);
            expect(EarthlyBranch::Wu, 77, EarthlyBranch::You,
                   EarthlyBranch::Yin);
            expect(EarthlyBranch::Wu, 86, EarthlyBranch::Hai,
                   EarthlyBranch::Chen);
            expect(EarthlyBranch::Wu, 90, EarthlyBranch::Xu,
                   EarthlyBranch::Shen);
            if (qizheng::fly_limit_palace(
                    static_cast<EarthlyBranch>(99), *ranges, 11) ||
                qizheng::fly_limit_palace(
                    EarthlyBranch::Wu, *ranges, 0) ||
                qizheng::fly_limit_palace(
                    EarthlyBranch::Wu, *ranges, 100)) {
                std::puts("fly limit invalid input mismatch");
                ++failures;
            }
        }
    }

    {
        using qizheng::EarthlyBranch;
        qizheng::LimitStart start;
        start.first_age = 15;
        const auto ranges = qizheng::limit_ranges(start);
        if (!ranges) {
            std::puts("fly limit default ranges failed");
            ++failures;
        } else {
            const auto expect = [&](int age, EarthlyBranch first,
                                    std::optional<EarthlyBranch> second) {
                const auto value = qizheng::fly_limit_palace(
                    EarthlyBranch::Shen, *ranges, age);
                if (!value || value->first != first ||
                    value->second != second) {
                    std::fprintf(stderr,
                                 "default fly limit mismatch: age %d\n",
                                 age);
                    ++failures;
                }
            };
            expect(1, EarthlyBranch::Shen, std::nullopt);
            expect(15, EarthlyBranch::You, std::nullopt);
            expect(25, EarthlyBranch::Xu, std::nullopt);
            expect(77, EarthlyBranch::Mao, std::nullopt);
            expect(81, EarthlyBranch::Hai, EarthlyBranch::Chen);
            expect(90, EarthlyBranch::Chou, EarthlyBranch::Wu);
            expect(95, EarthlyBranch::Xu, EarthlyBranch::Wei);
            expect(100, EarthlyBranch::Mao, std::nullopt);
        }
    }

    // GoodStar shoushi-mansions: 卯宫界在量天尺上为氐 1.1452 古度。
    const qizheng::MansionPosition mao_edge_position{
        qizheng::Mansion::Di, 1.1452 * kDu, 1.1452};
    const auto mao_edge = qizheng::life_degree(
        mao_edge_position, qizheng::EarthlyBranch::Mao,
        qizheng::EarthlyBranch::Mao);
    if (!mao_edge ||
        mao_edge->palace != qizheng::EarthlyBranch::Mao) {
        std::puts("failed to construct Mao palace edge");
        return 1;
    }

    struct BoundaryCase {
        double inside;
        int expected_age;
    };
    constexpr BoundaryCase kBoundaryCases[] = {
        {0.0, 11},    {2.999, 11}, {3.0, 12},
        {26.999, 19}, {27.0, 20},  {29.9, 20},
    };
    for (const auto& item : kBoundaryCases) {
        qizheng::LifePoint life = *mao_edge;
        life.ruler_position_deg = std::fmod(
            mao_edge->ruler_position_deg + item.inside, 360.0);
        if (life.ruler_position_deg < 0.0) {
            life.ruler_position_deg += 360.0;
        }
        const auto start = qizheng::limit_start(life);
        if (!start ||
            std::abs(start->degree_in_palace - item.inside) > 1e-9 ||
            start->first_age != item.expected_age) {
            std::fprintf(stderr, "boundary %.3f mismatch\n", item.inside);
            ++failures;
        }
    }

    {
        qizheng::LimitStart start;
        start.first_age = 15;
        const auto ranges = qizheng::limit_ranges(start);
        constexpr std::array<double, qizheng::kLimitRangeCount>
            kExpectedStarts = {1.0, 15.0, 25.0, 36.0, 51.0,  59.0,
                               66.0, 77.0, 81.5, 86.0, 90.5, 95.5};
        constexpr std::array<double, qizheng::kLimitRangeCount>
            kExpectedEnds = {15.0, 25.0, 36.0, 51.0, 59.0,  66.0,
                             77.0, 81.5, 86.0, 90.5, 95.5, 100.5};
        constexpr std::array<qizheng::House, qizheng::kLimitRangeCount>
            kExpectedHouses = {
                qizheng::House::Life,       qizheng::House::Appearance,
                qizheng::House::Fortune,    qizheng::House::Career,
                qizheng::House::Travel,     qizheng::House::Health,
                qizheng::House::Spouse,     qizheng::House::Servants,
                qizheng::House::Children,   qizheng::House::Property,
                qizheng::House::Siblings,   qizheng::House::Wealth,
            };
        if (!ranges) {
            std::fprintf(stderr, "limit ranges failed: %s\n",
                         ranges.error().c_str());
            ++failures;
        } else {
            for (std::size_t index = 0;
                 index < qizheng::kLimitRangeCount; ++index) {
                if (ranges->at(index).house != kExpectedHouses[index] ||
                    std::abs(ranges->at(index).start_age -
                             kExpectedStarts[index]) > 1e-9 ||
                    std::abs(ranges->at(index).end_age -
                             kExpectedEnds[index]) > 1e-9) {
                    std::fprintf(stderr,
                                 "limit range %zu mismatch\n", index);
                    ++failures;
                }
            }
        }
    }

    {
        qizheng::LimitStart start;
        start.first_age = 11;
        const auto ranges = qizheng::limit_ranges(start);
        if (!ranges || ranges->at(0).start_age != 1.0 ||
            ranges->at(1).start_age != 11.0 ||
            ranges->at(1).house != qizheng::House::Appearance ||
            ranges->at(qizheng::kLimitRangeCount - 1).end_age != 96.5) {
            std::puts("limit range first-age 11 mismatch");
            ++failures;
        }
    }

    {
        qizheng::LimitStart start;
        start.first_age = 130;
        const auto ranges = qizheng::limit_ranges(start);
        if (!ranges || ranges->front().start_age != 1.0 ||
            ranges->front().end_age != 130.0 ||
            ranges->back().end_age != 215.5) {
            std::puts("limit range boundary-wrap first age mismatch");
            ++failures;
        }
    }

    if (qizheng::limit_ranges(qizheng::LimitStart{0.0, 1}) ||
        qizheng::limit_ranges(qizheng::LimitStart{0.0, 0})) {
        std::puts("expected first age below 2 to error");
        ++failures;
    }

    {
        qizheng::LifePoint before = *mao_edge;
        before.ruler_position_deg = std::fmod(
            mao_edge->ruler_position_deg - 1e-13 + 360.0, 360.0);
        const auto start = qizheng::limit_start(before);
        if (!start || start->first_age != 11 ||
            start->degree_in_palace != 0.0) {
            std::puts("boundary wrap mismatch");
            ++failures;
        }
    }

    // GoodStar's visible reference does not clamp a life point just before
    // the palace edge; it wraps to nearly 360 degrees. Keep that behavior.
    {
        qizheng::LifePoint before = *mao_edge;
        before.ruler_position_deg = std::fmod(
            mao_edge->ruler_position_deg - 0.1 + 360.0, 360.0);
        const auto start = qizheng::limit_start(before);
        if (!start ||
            std::abs(start->degree_in_palace - 359.9) > 1e-9 ||
            start->first_age != 130) {
            std::puts("GoodStar boundary wrap behavior mismatch");
            ++failures;
        }
    }

    {
        qizheng::LifePoint invalid;
        invalid.palace = static_cast<qizheng::EarthlyBranch>(99);
        if (qizheng::limit_start(invalid)) {
            std::puts("expected invalid limit palace to error");
            ++failures;
        }
        invalid = *mao_edge;
        invalid.ruler_position_deg = 360.0;
        if (qizheng::limit_start(invalid)) {
            std::puts("expected out-of-range limit position to error");
            ++failures;
        }
        invalid.ruler_position_deg = -1.0;
        if (qizheng::limit_start(invalid)) {
            std::puts("expected negative limit position to error");
            ++failures;
        }
        invalid.ruler_position_deg = std::nan("");
        if (qizheng::limit_start(invalid)) {
            std::puts("expected non-finite limit position to error");
            ++failures;
        }
    }

    int printed_matches = 0;
    int one_year_apart = 0;
    for (const auto& item : kLimitCases) {
        // With hour branch 卯 the life palace does not shift, so life_degree
        // returns the given ruler position unchanged. This is only a test
        // constructor for the printed life point.
        const qizheng::MansionPosition printed{
            item.life_mansion,
            (item.printed_life_degree + 0.5) * kDu,
            item.printed_life_degree + 0.5};
        const auto life = qizheng::life_degree(
            printed, item.palace, qizheng::EarthlyBranch::Mao);
        if (!life || life->palace != item.palace) {
            std::fprintf(stderr, "chart %d life point failed\n",
                         item.chart);
            ++failures;
            continue;
        }
        const auto start = qizheng::limit_start(*life);
        if (!start) {
            std::fprintf(stderr, "chart %d limit: %s\n", item.chart,
                         start.error().c_str());
            ++failures;
            continue;
        }
        if (start->first_age != item.goodstar_age) {
            std::fprintf(stderr,
                         "chart %d first age %d, expected GoodStar %d\n",
                         item.chart, start->first_age,
                         item.goodstar_age);
            ++failures;
        }
        if (start->first_age == item.printed_age) {
            ++printed_matches;
        } else if (std::abs(start->first_age - item.printed_age) == 1) {
            ++one_year_apart;
        } else {
            std::fprintf(stderr, "chart %d is more than one year apart\n",
                         item.chart);
            ++failures;
        }
    }
    if (printed_matches != 31 || one_year_apart != 8) {
        std::fprintf(stderr,
                     "Zheng case match count %d/%d, expected 31/8\n",
                     printed_matches, one_year_apart);
        ++failures;
    }

    if (failures != 0) {
        std::fprintf(stderr, "%d limit test(s) failed\n", failures);
        return 1;
    }
    std::puts("limit tests passed");
    return 0;
}
