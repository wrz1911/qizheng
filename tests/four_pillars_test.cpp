#include <array>
#include <chrono>
#include <cstdio>
#include <limits>
#include <string>
#include <string_view>

#include "qizheng/four_pillars.hpp"
#include "qizheng/lunar.hpp"

namespace {

using qizheng::CivilDateTime;
using qizheng::EarthlyBranch;
using qizheng::FourPillars;
using qizheng::FourPillarsOptions;
using qizheng::HeavenlyStem;
using qizheng::LateZiRule;
using qizheng::Pillar;

struct ExpectedFour {
    const char* label;
    CivilDateTime civil;
    LateZiRule rule;
    std::array<std::string_view, 4> pillars;
};

// 1893-12-26 辰时 from the published Mao Zedong birth chart:
// 《一篇读罢头飞雪重读毛泽东》 records 癸巳年、甲子月、丁酉日、甲辰时.
// Birth time 08:30 (辰时):
//   http://shaoshan.gov.cn/11679/11548/content_763642.html
// Four-pillar excerpt:
//   http://newbooks.lib.pku.edu.cn/bookdetail.jsp?bookid=559527
// 2025 立春 is 22:10 and 惊蛰 is 16:07:02 Beijing time; the boundary
// cases below stay at least one minute away from the published instants.
//   https://tv.cctv.cn/2025/02/02/VIDEsGqAejmQJxprTeOVGCtX250202.shtml
//   https://tv.cctv.com/2025/03/05/VIDEV1paFc7Yxu3EwGb6T239250305.shtml
constexpr std::array<ExpectedFour, 9> kExpected = {{
    {"1893-12-26 08:30", {1893, 12, 26, 8, 30, 0.0},
     LateZiRule::NextDay,
     {"癸巳", "甲子", "丁酉", "甲辰"}},
    {"2025-02-03 22:05 before Lichun", {2025, 2, 3, 22, 5, 0.0},
     LateZiRule::NextDay,
     {"甲辰", "丁丑", "癸卯", "癸亥"}},
    {"2025-02-03 22:15 after Lichun", {2025, 2, 3, 22, 15, 0.0},
     LateZiRule::NextDay,
     {"乙巳", "戊寅", "癸卯", "癸亥"}},
    {"2025-02-20 after Yushui", {2025, 2, 20, 12, 0, 0.0},
     LateZiRule::NextDay,
     {"乙巳", "戊寅", "庚申", "壬午"}},
    {"2025-03-05 16:05 before Jingzhe", {2025, 3, 5, 16, 5, 0.0},
     LateZiRule::NextDay,
     {"乙巳", "戊寅", "癸酉", "庚申"}},
    {"2025-03-05 16:10 after Jingzhe", {2025, 3, 5, 16, 10, 0.0},
     LateZiRule::NextDay,
     {"乙巳", "己卯", "癸酉", "庚申"}},
    {"2025-08-01 noon", {2025, 8, 1, 12, 0, 0.0},
     LateZiRule::NextDay,
     {"乙巳", "癸未", "壬寅", "丙午"}},
    {"2024-02-10 23:30 next day", {2024, 2, 10, 23, 30, 0.0},
     LateZiRule::NextDay,
     {"甲辰", "丙寅", "乙巳", "丙子"}},
    {"2024-02-10 23:30 same day", {2024, 2, 10, 23, 30, 0.0},
     LateZiRule::SameDay,
     {"甲辰", "丙寅", "甲辰", "丙子"}},
}};

// Independent Gregorian day-cycle check. The sexagenary day index for
// 2000-01-01 is 戊午 (54), which gives the constant 49; the 1893 example
// above independently anchors the same cycle at 丁酉.
[[nodiscard]] int julian_day_number(int year, int month, int day) {
    const auto date =
        std::chrono::sys_days{std::chrono::year{year} /
                              std::chrono::month{static_cast<unsigned>(month)} /
                              std::chrono::day{static_cast<unsigned>(day)}};
    return static_cast<int>(
               date.time_since_epoch().count()) +
           2440588;
}

[[nodiscard]] std::string_view pillar_text(
    const std::array<std::string_view, 4>& expected,
    std::size_t index) {
    return expected[index];
}

[[nodiscard]] std::string joined(const FourPillars& pillars) {
    std::string text;
    for (const Pillar* pillar :
         {&pillars.year, &pillars.month, &pillars.day, &pillars.hour}) {
        if (!text.empty()) {
            text.push_back(' ');
        }
        text += qizheng::pillar_name(*pillar);
    }
    return text;
}

}  // namespace

int main() {
    int failures = 0;

    for (const auto& expected : kExpected) {
        const auto result = qizheng::four_pillars(
            expected.civil, FourPillarsOptions{expected.rule});
        if (!result) {
            std::fprintf(stderr, "%s failed: %s\n", expected.label,
                         result.error().c_str());
            ++failures;
            continue;
        }
        const std::array<std::string, 4> actual = {
            qizheng::pillar_name(result->year),
            qizheng::pillar_name(result->month),
            qizheng::pillar_name(result->day),
            qizheng::pillar_name(result->hour),
        };
        for (std::size_t index = 0; index < actual.size(); ++index) {
            if (actual[index] != pillar_text(expected.pillars, index)) {
                std::fprintf(stderr,
                             "%s pillar %zu: got %s, expected %.*s\n",
                             expected.label, index, actual[index].c_str(),
                             static_cast<int>(
                                 pillar_text(expected.pillars, index).size()),
                             pillar_text(expected.pillars, index).data());
                ++failures;
            }
        }
    }

    const auto default_late_zi =
        qizheng::four_pillars({2024, 2, 10, 23, 30, 0.0});
    if (!default_late_zi ||
        qizheng::pillar_name(default_late_zi->day) != "乙巳" ||
        qizheng::pillar_name(default_late_zi->hour) != "丙子") {
        std::puts("default late-zi rule mismatch");
        ++failures;
    }

    const auto fractional =
        qizheng::four_pillars({2025, 8, 1, 12, 0, 0.9});
    const auto whole = qizheng::four_pillars({2025, 8, 1, 12, 0, 0.0});
    if (!fractional || !whole ||
        joined(*fractional) != joined(*whole)) {
        std::puts("fractional seconds should be truncated");
        ++failures;
    }

    // The day-cycle constant used by the 60-day loop is independently
    // anchored by the published 1893 丁酉 day (index 33).
    if ((julian_day_number(1893, 12, 26) + 49) % 60 != 33) {
        std::puts("Gregorian day-cycle anchor mismatch");
        ++failures;
    }

    if (qizheng::pillar_name(Pillar{HeavenlyStem::Jia,
                                    EarthlyBranch::Zi}) != "甲子" ||
        !qizheng::pillar_name(
             Pillar{static_cast<HeavenlyStem>(99), EarthlyBranch::Zi})
             .empty() ||
        !qizheng::pillar_name(
             Pillar{HeavenlyStem::Jia,
                    static_cast<EarthlyBranch>(99)})
             .empty()) {
        std::puts("pillar name mismatch");
        ++failures;
    }

    // Check the sexagenary day/hour cycle independently for 60 days.
    for (int offset = 0; offset < 60; ++offset) {
        const auto date =
            std::chrono::sys_days{std::chrono::year{2025} /
                                  std::chrono::month{1} /
                                  std::chrono::day{1}} +
            std::chrono::days{offset};
        const std::chrono::year_month_day ymd{date};
        const int year = static_cast<int>(ymd.year());
        const int month = static_cast<int>(
            static_cast<unsigned>(ymd.month()));
        const int day = static_cast<int>(
            static_cast<unsigned>(ymd.day()));
        const auto result =
            qizheng::four_pillars({year, month, day, 12, 0, 0.0});
        if (!result) {
            std::fprintf(stderr, "cycle day %d failed: %s\n", offset,
                         result.error().c_str());
            ++failures;
            continue;
        }
        const int day_index =
            (julian_day_number(year, month, day) + 49) % 60;
        const Pillar expected_day{
            static_cast<HeavenlyStem>(day_index % 10),
            static_cast<EarthlyBranch>(day_index % 12)};
        const int hour_branch = 6;  // noon is 午时
        const Pillar expected_hour{
            static_cast<HeavenlyStem>(
                ((day_index % 10 % 5) * 2 + hour_branch) % 10),
            static_cast<EarthlyBranch>(hour_branch)};
        if (qizheng::pillar_name(result->day) !=
                qizheng::pillar_name(expected_day) ||
            qizheng::pillar_name(result->hour) !=
                qizheng::pillar_name(expected_hour)) {
            std::fprintf(stderr, "cycle day %d day/hour mismatch\n",
                         offset);
            ++failures;
        }
    }

    const std::array<CivilDateTime, 9> invalid = {{
        {1, 1, 9, 12, 0, 0.0},
        {3001, 1, 1, 12, 0, 0.0},
        {2025, 13, 1, 12, 0, 0.0},
        {2025, 2, 30, 12, 0, 0.0},
        {1582, 10, 10, 12, 0, 0.0},
        {2025, 1, 1, 24, 0, 0.0},
        {2025, 1, 1, 0, 60, 0.0},
        {2025, 1, 1, 0, 0, 60.0},
        {2025, 1, 1, 0, 0, -0.25},
    }};
    for (const auto& civil : invalid) {
        const auto result = qizheng::four_pillars(civil);
        if (result) {
            std::fprintf(stderr,
                         "invalid civil time %04d-%02d-%02d %02d:%02d:%g "
                         "should fail\n",
                         civil.year, civil.month, civil.day, civil.hour,
                         civil.minute, civil.second);
            ++failures;
        }
    }
    const auto nan_second = std::numeric_limits<double>::quiet_NaN();
    if (qizheng::four_pillars({2025, 1, 1, 0, 0, nan_second})) {
        std::puts("NaN second should fail");
        ++failures;
    }

    if (!qizheng::four_pillars(
            {qizheng::kFourPillarsMinYear, 1, 1, 12, 0, 0.0}) ||
        !qizheng::four_pillars(
            {qizheng::kFourPillarsMaxYear, 12, 31, 12, 0, 0.0})) {
        std::puts("four-pillar year boundary should be supported");
        ++failures;
    }

    {
        const auto expect_lunar = [&](CivilDateTime civil,
                                      std::string_view expected) {
            const auto text = qizheng::lunar_day_text(civil);
            if (!text || *text != expected) {
                std::fprintf(stderr,
                             "lunar date mismatch for %04d-%02d-%02d\n",
                             civil.year, civil.month, civil.day);
                ++failures;
            }
        };
        expect_lunar({2025, 11, 21, 0, 0, 0.0},
                     "农历乙巳年十月初二");
        expect_lunar({2025, 11, 21, 23, 59, 59.0},
                     "农历乙巳年十月初二");
        expect_lunar({2025, 1, 28, 12, 0, 0.0},
                     "农历甲辰年十二月廿九");
        expect_lunar({2025, 1, 29, 12, 0, 0.0},
                     "农历乙巳年正月初一");
        expect_lunar({2024, 2, 10, 12, 0, 0.0},
                     "农历甲辰年正月初一");
        expect_lunar({2023, 3, 22, 12, 0, 0.0},
                     "农历癸卯年闰二月初一");
        const auto expect_month_day = [&](CivilDateTime civil,
                                          std::string_view expected) {
            const auto text = qizheng::lunar_month_day_text(civil);
            if (!text || *text != expected) {
                std::fprintf(stderr,
                             "lunar month/day mismatch for %04d-%02d-%02d\n",
                             civil.year, civil.month, civil.day);
                ++failures;
            }
        };
        expect_month_day({2025, 11, 21, 12, 0, 0.0}, "十月初二");
        expect_month_day({2025, 1, 28, 12, 0, 0.0}, "十二月廿九");
        expect_month_day({2025, 1, 29, 12, 0, 0.0}, "正月初一");
        expect_month_day({2024, 2, 10, 12, 0, 0.0}, "正月初一");
        expect_month_day({2023, 3, 22, 12, 0, 0.0}, "闰二月初一");
        expect_month_day({2026, 2, 10, 12, 0, 0.0}, "十二月廿三");
        expect_month_day({2026, 12, 26, 12, 0, 0.0}, "十一月十八");

        const CivilDateTime invalid[] = {
            {1, 1, 1, 12, 0, 0.0},
            {2025, 13, 1, 12, 0, 0.0},
            {2025, 2, 30, 12, 0, 0.0},
            {2025, 1, 0, 12, 0, 0.0},
        };
        for (const auto& civil : invalid) {
            if (qizheng::lunar_day_text(civil) ||
                qizheng::lunar_month_day_text(civil)) {
                std::fprintf(stderr,
                             "invalid lunar date %04d-%02d-%02d should fail\n",
                             civil.year, civil.month, civil.day);
                ++failures;
            }
        }
        expect_lunar({2, 1, 1, 12, 0, 0.0},
                     "农历辛酉年十一月廿八");
        expect_lunar({3000, 12, 31, 12, 0, 0.0},
                     "农历庚申年十一月十四");
        const auto expect_month = [&](CivilDateTime civil, int expected) {
            const auto month = qizheng::lunar_month_number(civil);
            if (!month || *month != expected) {
                std::fprintf(stderr,
                             "lunar month mismatch for %04d-%02d-%02d\n",
                             civil.year, civil.month, civil.day);
                ++failures;
            }
        };
        expect_month({2025, 11, 21, 12, 0, 0.0}, 10);
        expect_month({2023, 3, 22, 12, 0, 0.0}, 2);
        expect_month({2026, 12, 26, 12, 0, 0.0}, 11);
        for (const auto& civil : invalid) {
            if (qizheng::lunar_month_number(civil)) {
                std::fprintf(stderr,
                             "invalid lunar month %04d-%02d-%02d should fail\n",
                             civil.year, civil.month, civil.day);
                ++failures;
            }
        }
    }

    if (failures != 0) {
        std::fprintf(stderr, "%d four-pillar test(s) failed\n", failures);
        return 1;
    }
    std::puts("four-pillar tests passed");
    return 0;
}
