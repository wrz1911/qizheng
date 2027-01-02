#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <limits>
#include <string>
#include <string_view>

#include "qizheng/four_pillars.hpp"
#include "qizheng/lunar.hpp"
#include "qizheng/solar_terms.hpp"
#include "qizheng/dayun.hpp"
#include "qizheng/topocentric.hpp"
#include "qizheng/ten_gods.hpp"
#include "qizheng/ganzhi_relations.hpp"
#include "qizheng/ganzhi_nature.hpp"
#include "qizheng/suyao.hpp"
#include "qizheng/ziping_shensha.hpp"
#include "qizheng/stem_roots.hpp"
#include "qizheng/life.hpp"
#include "qizheng/wuxing.hpp"
#include "qizheng/iana_time.hpp"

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

    // ADR-0572：多时区/平太阳时/真太阳时基准四柱（验证纯 Qizheng::Core 自包含）。
    {
        using namespace qizheng;
        const auto fcheck = [&failures](bool ok, const char* msg) {
            if (!ok) {
                std::fprintf(stderr, "four-pillars basis test failed: %s\n", msg);
                ++failures;
            }
        };
        // 验证 IANA 时间桥（iana_time.o）在纯 Core 链接下可用。
        const auto sh = IanaTimeZone::load_named("Asia/Shanghai");
        fcheck(sh.has_value(), "load Asia/Shanghai in pure Core test");
        if (sh) {
            const auto probe_astro = iana_local_to_astro_time(*sh, {2000, 6, 15, 12, 0, 0.0});
            fcheck(probe_astro.has_value(), "iana_local_to_astro_time links in pure Core");
            if (probe_astro) {
                const auto back_astro = iana_astro_time_from_tdb(probe_astro->jd_tdb, *sh);
                fcheck(back_astro && std::abs(back_astro->local.second - probe_astro->local.second) < 1e-3,
                       "iana_astro_time_from_tdb round trip in pure Core");
            }
        }

        // 1) BeijingStandard 与旧 four_pillars 逐柱一致（NextDay / SameDay）。
        if (sh) {
            const CivilDateTime samples[] = {
                {2025, 2, 3, 22, 9, 0.0}, {2025, 2, 3, 22, 12, 0.0},
                {2025, 2, 4, 0, 30, 0.0}, {2025, 6, 21, 10, 42, 0.0},
                {2025, 12, 31, 23, 15, 0.0}, {1990, 5, 20, 14, 30, 45.0},
            };
            bool same_all = true;
            for (const auto& civil : samples) {
                for (const auto rule : {LateZiRule::NextDay, LateZiRule::SameDay}) {
                    FourPillarsOptions fo;
                    fo.late_zi = rule;
                    const auto old_fp = four_pillars(civil, fo);
                    const auto via_local = four_pillars_from_zone_local(
                        *sh, civil, FourPillarsTimeBasis::BeijingStandard, 120.0, {}, fo);
                    if (!old_fp || !via_local) { same_all = false; break; }
                    const auto at_tdb = four_pillars_for_epoch(
                        via_local->astro.jd_tdb, FourPillarsTimeBasis::BeijingStandard, 120.0, fo);
                    if (!at_tdb) { same_all = false; break; }
                    if (pillar_name(at_tdb->pillars.year) != pillar_name(old_fp->year) ||
                        pillar_name(at_tdb->pillars.month) != pillar_name(old_fp->month) ||
                        pillar_name(at_tdb->pillars.day) != pillar_name(old_fp->day) ||
                        pillar_name(at_tdb->pillars.hour) != pillar_name(old_fp->hour)) {
                        same_all = false;
                    }
                }
            }
            fcheck(same_all, "BeijingStandard matches legacy four_pillars across late-zi rules");
        }

        // 2) 全球同一绝对瞬间年月柱一致，不随经度或真太阳时平移节气；
        //    而地方太阳时日/时柱随经度改变。
        if (sh) {
            // 北京 2025-06-21 00:30（地方平太阳时在北京经度 116.4°E 约早 14 分钟到前一日 23:58 等）。
            const auto base = four_pillars_from_zone_local(
                *sh, {2025, 6, 21, 0, 30, 0.0}, FourPillarsTimeBasis::BeijingStandard, 120.0);
            fcheck(base.has_value(), "june solstice base built");
            if (base) {
                const double jd = base->astro.jd_tdb;
                const auto bj = four_pillars_for_epoch(jd, FourPillarsTimeBasis::BeijingStandard);
                const auto ms_west = four_pillars_for_epoch(jd, FourPillarsTimeBasis::LocalMeanSolar, 76.0);
                const auto app_west = four_pillars_for_epoch(jd, FourPillarsTimeBasis::ApparentSolar, 76.0);
                const auto ms_east = four_pillars_for_epoch(jd, FourPillarsTimeBasis::LocalMeanSolar, 140.0);
                fcheck(bj && ms_west && app_west && ms_east, "all non-zone bases built");
                if (bj && ms_west && app_west && ms_east) {
                    const bool ym_same =
                        pillar_name(bj->pillars.year) == pillar_name(ms_west->pillars.year) &&
                        pillar_name(bj->pillars.month) == pillar_name(ms_west->pillars.month) &&
                        pillar_name(bj->pillars.year) == pillar_name(app_west->pillars.year) &&
                        pillar_name(bj->pillars.month) == pillar_name(app_west->pillars.month) &&
                        pillar_name(bj->pillars.year) == pillar_name(ms_east->pillars.year) &&
                        pillar_name(bj->pillars.month) == pillar_name(ms_east->pillars.month);
                    fcheck(ym_same, "year/month pillars invariant across longitude and solar-time basis");
                    // 北京时间 00:30 为子时；西经 76°E 地方平太阳时为前一日 13:26 左右（午时前）。
                    fcheck(bj->pillars.hour.branch == EarthlyBranch::Zi, "beijing 00:30 is Zi hour");
                    fcheck(ms_west->pillars.hour.branch != EarthlyBranch::Zi &&
                           ms_west->pillar_civil.day == bj->pillar_civil.day - 1,
                           "western longitude mean solar shifts back to previous day and non-Zi hour");
                }
            }

            // 3) 立春真实交界前后几秒：不同经度真太阳时与北京时间同时换年柱。
            // 先粗定位立春：2025-02-03 22:10（北京时间立春在 22:10 前后）。
            const auto lichun_probe = four_pillars_from_zone_local(
                *sh, {2025, 2, 3, 22, 10, 0.0}, FourPillarsTimeBasis::BeijingStandard);
            if (lichun_probe) {
                const double jd0 = lichun_probe->astro.jd_tdb;
                bool found_flip = false;
                for (int step = -300; step <= 300; ++step) {
                    const double t1 = jd0 + (step * 10.0 - 5.0) / 86400.0;
                    const double t2 = jd0 + (step * 10.0 + 5.0) / 86400.0;
                    const auto f1 = four_pillars_for_epoch(t1, FourPillarsTimeBasis::BeijingStandard);
                    const auto f2 = four_pillars_for_epoch(t2, FourPillarsTimeBasis::BeijingStandard);
                    if (f1 && f2 && pillar_name(f1->pillars.year) != pillar_name(f2->pillars.year)) {
                        found_flip = true;
                        const auto app1 = four_pillars_for_epoch(t1, FourPillarsTimeBasis::ApparentSolar, 80.0);
                        const auto app2 = four_pillars_for_epoch(t2, FourPillarsTimeBasis::ApparentSolar, 80.0);
                        fcheck(app1 && app2 &&
                               pillar_name(app1->pillars.year) != pillar_name(app2->pillars.year) &&
                               pillar_name(app1->pillars.year) == pillar_name(f1->pillars.year) &&
                               pillar_name(app2->pillars.year) == pillar_name(f2->pillars.year),
                               "apparent solar flips year pillar at same absolute Lichun instant");
                        break;
                    }
                }
                fcheck(found_flip, "located Lichun boundary in 2025-02-03 22:10 +/-50min window");
            }

            // 4) 均时差数值与公式自洽（2 月中旬约 -14 分钟，11 月初约 +16 分钟）。
            const auto feb = four_pillars_from_zone_local(
                *sh, {2025, 2, 12, 12, 0, 0.0}, FourPillarsTimeBasis::ApparentSolar, 116.4);
            const auto nov = four_pillars_from_zone_local(
                *sh, {2025, 11, 3, 12, 0, 0.0}, FourPillarsTimeBasis::ApparentSolar, 116.4);
            fcheck(feb && nov &&
                   feb->four_pillars.equation_of_time_seconds < -600.0 &&
                   feb->four_pillars.equation_of_time_seconds > -1100.0 &&
                   nov->four_pillars.equation_of_time_seconds > 900.0 &&
                   nov->four_pillars.equation_of_time_seconds < 1100.0,
                   "equation of time physical bounds in Feb and Nov");
            if (feb) {
                // 相对 UTC 偏移 = +8h 东八区偏移 + 相对 120° 经度差 + 均时差（±2 秒舍入包络）。
                const int expected_approx = static_cast<int>(std::llround(
                    8.0 * 3600.0 + (116.4 - 120.0) * 240.0 +
                    feb->four_pillars.equation_of_time_seconds));
                fcheck(std::llabs(feb->four_pillars.offset_seconds_from_utc -
                                  expected_approx) <= 2,
                       "pillar_civil offset consistent with longitude and EoT");
            }
            if (feb) {
                const auto r_app = four_pillars_for_epoch(
                    feb->astro.jd_tdb, FourPillarsTimeBasis::ApparentSolar, 116.4);
                const auto r_mean = four_pillars_for_epoch(
                    feb->astro.jd_tdb, FourPillarsTimeBasis::LocalMeanSolar, 116.4);
                fcheck(r_app && r_mean, "feb both solar bases at same TDB");
                if (r_app && r_mean) {
                    const double h_app = r_app->pillar_civil.hour +
                        r_app->pillar_civil.minute / 60.0 +
                        r_app->pillar_civil.second / 3600.0;
                    const double h_mean = r_mean->pillar_civil.hour +
                        r_mean->pillar_civil.minute / 60.0 +
                        r_mean->pillar_civil.second / 3600.0;
                    double diff_h = h_app - h_mean;
                    if (diff_h > 12.0) diff_h -= 24.0;
                    if (diff_h < -12.0) diff_h += 24.0;
                    fcheck(std::abs(diff_h * 3600.0 -
                                    r_app->equation_of_time_seconds) <= 1.5,
                           "apparent minus mean solar equals EoT within 1.5s");
                }
            }
        }

        // 5) 伦敦 DST 重复时消歧与 LocalZoneCivil / BeijingStandard 对比。
        // 2025-10-26 01:30 伦敦本地时间重复两次：BST (UTC+1) -> 北京 08:30 辰时；
        // GMT (UTC+0) -> 北京 09:30 巳时。
        const auto ld = IanaTimeZone::load_named("Europe/London");
        fcheck(ld.has_value(), "load Europe/London");
        if (ld) {
            fcheck(!four_pillars_from_zone_local(*ld, {2025, 10, 26, 1, 30, 0.0}).has_value(),
                   "ambiguous default rejected in four_pillars_from_zone_local");
            LocalTimeOptions early_o;
            early_o.ambiguity = LocalTimeAmbiguity::Earlier;
            LocalTimeOptions late_o;
            late_o.ambiguity = LocalTimeAmbiguity::Later;
            const auto e_bj = four_pillars_from_zone_local(
                *ld, {2025, 10, 26, 1, 30, 0.0}, FourPillarsTimeBasis::BeijingStandard,
                -0.1276, early_o);
            const auto l_bj = four_pillars_from_zone_local(
                *ld, {2025, 10, 26, 1, 30, 0.0}, FourPillarsTimeBasis::BeijingStandard,
                -0.1276, late_o);
            fcheck(e_bj && l_bj &&
                   std::abs((l_bj->astro.jd_tdb - e_bj->astro.jd_tdb) * 86400.0 - 3600.0) < 1e-4 &&
                   e_bj->four_pillars.pillars.hour.branch == EarthlyBranch::Chen &&
                   l_bj->four_pillars.pillars.hour.branch == EarthlyBranch::Si,
                   "London fold instants map to Beijing Chen and Si hours respectively");

            const auto e_loc = four_pillars_from_zone_local(
                *ld, {2025, 10, 26, 1, 30, 0.0}, FourPillarsTimeBasis::LocalZoneCivil,
                -0.1276, early_o);
            const auto l_loc = four_pillars_from_zone_local(
                *ld, {2025, 10, 26, 1, 30, 0.0}, FourPillarsTimeBasis::LocalZoneCivil,
                -0.1276, late_o);
            fcheck(e_loc && l_loc &&
                   e_loc->four_pillars.pillars.hour.branch == EarthlyBranch::Chou &&
                   e_loc->four_pillars.daylight_saving && !l_loc->four_pillars.daylight_saving &&
                   pillar_name(e_loc->four_pillars.pillars.hour) ==
                       pillar_name(l_loc->four_pillars.pillars.hour),
                   "LocalZoneCivil uses local wall clock with DST flag difference");

            // 参数校验。
            fcheck(!four_pillars_for_epoch(2451545.0, FourPillarsTimeBasis::LocalZoneCivil).has_value(),
                   "four_pillars_for_epoch rejects LocalZoneCivil without zone");
            fcheck(!four_pillars_for_epoch(2451545.0, FourPillarsTimeBasis::ApparentSolar, 190.0).has_value(),
                   "longitude out of range rejected");
        }
    }

    // ADR-0573：通用节气 API 元数据与纯 Core 解析 Mock 求根/区间测试。
    {
        using namespace qizheng;
        struct SolarMockProvider final : qizheng::EphemerisProvider {
            std::expected<StateVector, std::string>
            barycentric_state(Body, double) const override {
                return StateVector{};
            }
            std::expected<EclipticPosition, std::string>
            apparent_geocentric_ecliptic(Body body, double jd_tdb) const override {
                if (body != Body::Sun) {
                    return std::unexpected("mock only models Sun");
                }
                const double days = jd_tdb - 2451544.5;
                const double pi = 3.14159265358979323846;
                // 平太阳运动 + 椭圆不均项（±1.9°），模拟真实非匀速视黄经。
                double lon = std::fmod(280.46 + 0.98564736 * days +
                                       1.9 * std::sin(2.0 * pi * days / 365.25), 360.0);
                if (lon < 0) lon += 360.0;
                EclipticPosition p;
                p.longitude_deg = lon;
                return p;
            }
            std::expected<LunarPoints, std::string>
            lunar_points(double) const override {
                return LunarPoints{};
            }
            static double mock_lon(double jd) {
                const double pi = 3.14159265358979323846;
                const double days = jd - 2451544.5;
                double lon = std::fmod(280.46 + 0.98564736 * days +
                                       1.9 * std::sin(2.0 * pi * days / 365.25), 360.0);
                return lon < 0 ? lon + 360.0 : lon;
            }
        } mock;

        const auto scheck = [&failures](bool ok, const char* msg) {
            if (!ok) {
                std::fprintf(stderr, "solar terms mock test failed: %s\n", msg);
                ++failures;
            }
        };
        scheck(kSolarTermCount == 24, "24 count");
        scheck(solar_term_longitude_deg(SolarTermKind::LiChun) == 315.0 &&
               solar_term_longitude_deg(SolarTermKind::ChunFen) == 0.0 &&
               solar_term_longitude_deg(SolarTermKind::DongZhi) == 270.0 &&
               solar_term_longitude_deg(SolarTermKind::XiaoHan) == 285.0,
               "longitude anchors match HKO table");
        int jie_count = 0, zhong_count = 0;
        for (int i = 0; i < 24; ++i) {
            const auto k = static_cast<SolarTermKind>(i);
            if (solar_term_is_jie(k)) ++jie_count; else ++zhong_count;
            if (!solar_term_name(k).empty()) {
                // 名字非空检查
            } else {
                scheck(false, "name non-empty");
            }
        }
        scheck(jie_count == 12 && zhong_count == 12, "12 jie + 12 zhongqi");
        scheck(solar_term_is_jie(SolarTermKind::LiChun) && !solar_term_is_jie(SolarTermKind::YuShui) &&
               solar_term_is_jie(SolarTermKind::XiaoHan) && !solar_term_is_jie(SolarTermKind::DaHan) &&
               solar_term_is_jie(SolarTermKind::DongZhi) == false,
               "jie vs zhongqi classification");
        scheck(solar_term_jie_month_branch(SolarTermKind::LiChun) == EarthlyBranch::Yin &&
               solar_term_jie_month_branch(SolarTermKind::DaXue) == EarthlyBranch::Zi &&
               solar_term_jie_month_branch(SolarTermKind::XiaoHan) == EarthlyBranch::Chou &&
               !solar_term_jie_month_branch(SolarTermKind::DongZhi).has_value(),
               "jie month branches");

        // 求根残差与全年顺序、间隔。
        for (int y : {1583, 1900, 2025, 2100, 3000}) {
            const auto terms = year_solar_terms(mock, y);
            scheck(terms.has_value(), "mock year_solar_terms succeeds");
            if (terms) {
                bool res_ok = true;
                for (const auto& m : *terms) {
                    double err = std::fmod(SolarMockProvider::mock_lon(m.jd_tdb) -
                                           m.target_longitude_deg + 540.0, 360.0) - 180.0;
                    if (std::abs(err) > 1e-6) res_ok = false;
                }
                scheck(res_ok, "mock roots satisfy solar longitude target < 1e-6 deg");
            }
        }

        // 立春左闭右开边界 + 跨年区间（小寒前 / 冬至后）。
        const auto lc = solar_term_moment(mock, 2025, SolarTermKind::LiChun);
        scheck(lc.has_value(), "mock Lichun moment");
        if (lc) {
            const auto before = solar_term_interval_at(mock, lc->jd_tdb - 0.5 / 86400.0);
            const auto after = solar_term_interval_at(mock, lc->jd_tdb + 0.5 / 86400.0);
            const auto exact = solar_term_interval_at(mock, lc->jd_tdb);
            scheck(before && after && exact, "interval around Lichun computed");
            if (before && after && exact) {
                scheck(before->next_jie.kind == SolarTermKind::LiChun &&
                       before->previous_jie.kind == SolarTermKind::XiaoHan &&
                       before->jie_month_branch == EarthlyBranch::Chou,
                       "just before Lichun still DaHan jie (Chou month)");
                scheck(after->previous_jie.kind == SolarTermKind::LiChun &&
                       after->next_jie.kind == SolarTermKind::JingZhe &&
                       after->jie_month_branch == EarthlyBranch::Yin &&
                       exact->previous_jie.kind == SolarTermKind::LiChun,
                       "at/after Lichun instant enters Yin month (left-closed)");
            }
        }
        // 1 月 2 日（小寒前）：上一“节”是上年大雪，上一“气”为上年冬至（若 1 月 2 日在冬至后）。
        const auto xh25 = solar_term_moment(mock, 2025, SolarTermKind::XiaoHan);
        const auto jan = xh25 ? solar_term_interval_at(mock, xh25->jd_tdb - 2.0) : std::expected<SolarTermInterval, std::string>(std::unexpected("xh"));
        scheck(jan.has_value(), "jan interval computed");
        if (jan) {
            scheck(jan->previous_jie.kind == SolarTermKind::DaXue &&
                   jan->next_jie.kind == SolarTermKind::XiaoHan &&
                   jan->jie_month_branch == EarthlyBranch::Zi &&
                   jan->previous_term.kind == SolarTermKind::DongZhi,
                   "Jan 2 cross-year: prev jie DaXue, prev term DongZhi, next jie XiaoHan");
        }
        // 12 月 25 日（冬至后）：上一“节”仍是大雪，下一“节”是次年小寒，下一“气”也是次年小寒。
        const auto dec25 = solar_term_moment(mock, 2025, SolarTermKind::DongZhi);
        if (dec25) {
            const auto winter = solar_term_interval_at(mock, dec25->jd_tdb + 3.0);
            scheck(winter && winter->previous_jie.kind == SolarTermKind::DaXue &&
                   winter->next_jie.kind == SolarTermKind::XiaoHan &&
                   winter->previous_term.kind == SolarTermKind::DongZhi &&
                   winter->next_term.kind == SolarTermKind::XiaoHan &&
                   winter->jie_month_branch == EarthlyBranch::Zi,
                   "after winter solstice: prev jie DaXue, next jie/term XiaoHan");
        }

        // 错误路径。
        scheck(!solar_term_moment(mock, 1500, SolarTermKind::LiChun).has_value() &&
               !solar_term_moment(mock, 2025, static_cast<SolarTermKind>(99)).has_value() &&
               !solar_term_interval_at(mock, std::numeric_limits<double>::quiet_NaN()).has_value(),
               "invalid inputs rejected");
    }

    // ADR-0574：八字大运原典折算算例、顺逆矩阵与六十甲子序列（纯 Core Mock）。
    {
        using namespace qizheng;
        struct DayunSolarMock final : qizheng::EphemerisProvider {
            std::expected<StateVector, std::string>
            barycentric_state(Body, double) const override { return StateVector{}; }
            std::expected<EclipticPosition, std::string>
            apparent_geocentric_ecliptic(Body body, double jd_tdb) const override {
                if (body != Body::Sun) return std::unexpected("mock sun only");
                const double pi = 3.14159265358979323846;
                const double days = jd_tdb - 2451544.5;
                double lon = std::fmod(280.46 + 0.98564736 * days +
                                       1.9 * std::sin(2.0 * pi * days / 365.25), 360.0);
                if (lon < 0) lon += 360.0;
                EclipticPosition p; p.longitude_deg = lon; return p;
            }
            std::expected<LunarPoints, std::string>
            lunar_points(double) const override { return LunarPoints{}; }
        } mock;

        const auto dcheck = [&failures](bool ok, const char* msg) {
            if (!ok) {
                std::fprintf(stderr, "dayun test failed: %s\n", msg);
                ++failures;
            }
        };

        // 顺逆矩阵：阳男阴女顺行、阴男阳女逆行（论节不论气）。
        const auto ref_iv = solar_term_interval_at(mock, 2451544.5 + 20.0); // 2000-01-21 左右（大寒后）
        dcheck(ref_iv.has_value(), "reference interval computed");
        if (ref_iv) {
            const double t_birth = ref_iv->jd_tdb;
            const auto a1 = dayun(mock, t_birth, HeavenlyStem::Jia, {HeavenlyStem::Bing, EarthlyBranch::Yin}, DaYunGender::Male);
            const auto a2 = dayun(mock, t_birth, HeavenlyStem::Jia, {HeavenlyStem::Bing, EarthlyBranch::Yin}, DaYunGender::Female);
            const auto a3 = dayun(mock, t_birth, HeavenlyStem::Yi, {HeavenlyStem::Ji, EarthlyBranch::Mao}, DaYunGender::Male);
            const auto a4 = dayun(mock, t_birth, HeavenlyStem::Yi, {HeavenlyStem::Ji, EarthlyBranch::Mao}, DaYunGender::Female);
            dcheck(a1 && a2 && a3 && a4, "four gender/stem combinations computed");
            if (a1 && a2 && a3 && a4) {
                dcheck(a1->direction == DaYunDirection::Forward &&
                       a2->direction == DaYunDirection::Reverse &&
                       a3->direction == DaYunDirection::Reverse &&
                       a4->direction == DaYunDirection::Forward,
                       "yang-male/yin-female forward, yin-male/yang-female reverse");
                dcheck(solar_term_is_jie(a1->anchor_jie.kind) &&
                       solar_term_is_jie(a1->anchor_jie.kind) &&
                       a1->interval_days >= 0.0 && a2->interval_days >= 0.0,
                       "anchor is a jie (not zhongqi) and distance non-negative");
            }
        }

        // 原典算例精确核对（以锚点节时刻反推精确间隔的出生时刻）：
        // 1) 3 天整 -> 一岁全；2) 3 天多 1 时辰(1/12 天) -> 1岁0月10日（零一旬）；
        // 3) 1 天 -> 0岁4月；4) 5 天 3 时辰(5.25天) -> 630 折算日 = 1岁9月。
        const auto lc = solar_term_moment(mock, 2025, SolarTermKind::LiChun);
        dcheck(lc.has_value(), "Lichun moment for fold tests");
        if (lc) {
            // 顺行出生在其前（下一节即立春）
            struct FoldCase { double days; int y, m, d; };
            const FoldCase cases[] = {
                {3.0, 1, 0, 0},
                {3.0 + 1.0 / 12.0, 1, 0, 10},
                {1.0, 0, 4, 0},
                {5.25, 1, 9, 0},
            };
            for (const auto& c : cases) {
                const double jd_b = lc->jd_tdb - c.days;
                const auto r = dayun(mock, jd_b, HeavenlyStem::Jia, {HeavenlyStem::Bing, EarthlyBranch::Yin},
                                     DaYunGender::Male, 8, 365.2422);
                dcheck(r && r->direction == DaYunDirection::Forward &&
                       r->anchor_jie.kind == SolarTermKind::LiChun &&
                       std::abs(r->interval_days - c.days) < 2e-9 &&
                       std::abs(r->folded_years - c.days / 3.0) < 1e-9 &&
                       r->folded_years_whole == c.y &&
                       r->folded_months == c.m && r->folded_days == c.d,
                       "classic folding case matches exact expected y/m/d");
            }
        }

        // 公开干支序列例：月柱辛丑顺排 壬寅、癸卯、甲辰；逆排 庚子、己亥、戊戌。
        const auto s1 = dayun(mock, 2451545.0, HeavenlyStem::Jia,
                              {HeavenlyStem::Xin, EarthlyBranch::Chou}, DaYunGender::Male, 6);
        const auto s2 = dayun(mock, 2451545.0, HeavenlyStem::Jia,
                              {HeavenlyStem::Xin, EarthlyBranch::Chou}, DaYunGender::Female, 6);
        dcheck(s1 && s2 && s1->direction == DaYunDirection::Forward &&
               s2->direction == DaYunDirection::Reverse, "XinChou forward/reverse direction");
        if (s1 && s2) {
            dcheck(pillar_name(s1->steps[0].pillar) == "壬寅" &&
                   pillar_name(s1->steps[1].pillar) == "癸卯" &&
                   pillar_name(s1->steps[2].pillar) == "甲辰" &&
                   pillar_name(s2->steps[0].pillar) == "庚子" &&
                   pillar_name(s2->steps[1].pillar) == "己亥" &&
                   pillar_name(s2->steps[2].pillar) == "戊戌",
                   "XinChou month forward/ reverse pillars match published example");
            bool cont = true;
            for (std::size_t i = 0; i < s1->steps.size(); ++i) {
                if (std::abs((s1->steps[i].end_age_years - s1->steps[i].start_age_years) - 10.0) > 1e-12) cont = false;
                if (i + 1 < s1->steps.size() &&
                    s1->steps[i].end_jd_tdb != s1->steps[i + 1].start_jd_tdb) cont = false;
            }
            dcheck(cont, "10-year ages and continuous TDB boundaries");
        }

        // 参数校验。
        dcheck(!dayun(mock, 2451545.0, HeavenlyStem::Jia, {HeavenlyStem::Jia, EarthlyBranch::Chou}, DaYunGender::Male).has_value() &&
               !dayun(mock, std::numeric_limits<double>::quiet_NaN(), HeavenlyStem::Jia, {HeavenlyStem::Bing, EarthlyBranch::Yin}, DaYunGender::Male).has_value() &&
               !dayun(mock, 2451545.0, HeavenlyStem::Jia, {HeavenlyStem::Bing, EarthlyBranch::Yin}, DaYunGender::Male, 37).has_value() &&
               !dayun(mock, 2451545.0, HeavenlyStem::Jia, {HeavenlyStem::Bing, EarthlyBranch::Yin}, DaYunGender::Male, 8, 0.0).has_value(),
               "invalid dayun parameters rejected");
        const auto zero_steps = dayun(mock, 2451545.0, HeavenlyStem::Jia, {HeavenlyStem::Bing, EarthlyBranch::Yin},
                                      DaYunGender::Male, 0);
        dcheck(zero_steps && zero_steps->steps.empty() && zero_steps->folded_years > 0.0,
               "step_count=0 returns onset only");
    }

    // ADR-0575：Meeus《Astronomical Algorithms》第 40 章两道原书公开算例精确核对。
    {
        using namespace qizheng;
        const auto tcheck = [&failures](bool ok, const char* msg) {
            if (!ok) {
                std::fprintf(stderr, "topocentric Meeus example failed: %s\n", msg);
                ++failures;
            }
        };
        const auto dms = [](double sign, double d, double m, double s) {
            return sign * (d + m / 60.0 + s / 3600.0);
        };

        // 算例 1：Meeus p.282 习题（黄道直接公式原书精确输出到 0.1"）。
        // 地心 λ=181°46'22.5", β=+2°17'26.2", s=16'15.5"；观测站 φ=50°05'07.8", h=0；
        // ε=23°28'0.8", θ=209°46'07.9", π=59'27.7"（IAU1976 a=6378.14 km 反算距离）。
        const double lam0 = dms(1, 181, 46, 22.5);
        const double bet0 = dms(1, 2, 17, 26.2);
        const double pi_arcsec = (59.0 * 60.0 + 27.7);
        const double d_geo_km = 6378.14 / std::sin(pi_arcsec / 206264.80624709636);
        const double lat0 = dms(1, 50, 5, 7.8);
        const double eps0 = dms(1, 23, 28, 0.8);
        const double theta0 = dms(1, 209, 46, 7.9);
        const auto r_b = topocentric_parallax_from_ecliptic(
            lam0, bet0, d_geo_km, lat0, 0.0, 0.0, theta0, eps0);
        tcheck(r_b.has_value(), "Meeus p.282 exercise computed");
        if (r_b) {
            const double lam_want = dms(1, 181, 48, 5.0);
            const double bet_want = dms(1, 1, 29, 7.1);
            const double err_lon_as = std::abs(r_b->longitude_deg - lam_want) * 3600.0;
            const double err_lat_as = std::abs(r_b->latitude_deg - bet_want) * 3600.0;
            // 地面视半直径放大 = D_geo / D_topo = 1 / distance_ratio；原书 s' = 16'25.5"。
            const double s_topo_arcsec = (16.0 * 60.0 + 15.5) / r_b->distance_ratio_topo_over_geo;
            const double err_s_as = std::abs(s_topo_arcsec - (16.0 * 60.0 + 25.5));
            std::printf("TOPO Meeus p282: lam=%.6f (err %.3f\"), bet=%.6f (err %.3f\"), s'=%.3f\" (err %.3f\")\n",
                        r_b->longitude_deg, err_lon_as, r_b->latitude_deg, err_lat_as, s_topo_arcsec, err_s_as);
            tcheck(err_lon_as < 0.1 && err_lat_as < 0.1 && err_s_as < 0.1,
                   "Meeus p.282 longitude/latitude/semidiameter within 0.1 arcsec");
        }

        // 算例 2：Meeus Example 40.a (p.280)：α=339.530208°, δ=-15.771083°, Δ=0.37276 AU，
        // ρsφ'=0.546861, ρcφ'=0.836339；原书输出 α'=22h38m8.54s, δ'=-15°46'30.0"。
        // 先由 (ρsφ', ρcφ') 解出对应 WGS84 的 (latitude, elevation)：内层二分 h 使 z/a 匹配，
        // 外层二分纬度使 r_cyl/a 匹配（两个量随 φ 在 0..80° 单调、解唯一）。
        const double a1976 = 6378.14;  // 原书 ρ 以地球赤道半径为单位，采用原书椭球尺度
        const double rs_target = 0.546861, rc_target = 0.836339;
        double best_lat = 0.0, best_h = 0.0;
        double lo_phi = 0.0, hi_phi = 80.0;
        for (int iter = 0; iter < 60; ++iter) {
            const double mid_phi = 0.5 * (lo_phi + hi_phi);
            const double phi_r = mid_phi * std::numbers::pi / 180.0;
            const double f = 1.0 / 298.257223563;
            const double e2 = f * (2.0 - f);
            const double a = a1976;
            const double n = a / std::sqrt(1.0 - e2 * std::sin(phi_r) * std::sin(phi_r));
            // 在该纬度求使 z/a == rs_target 的高程 h：z = (N(1-e2)+h) sinφ = rs_target*a
            double h_km = (rs_target * a) / std::max(1e-12, std::sin(phi_r)) - n * (1.0 - e2);
            if (h_km < -5.0 || mid_phi < 1.0) h_km = 0.0;
            const double rc = (n + h_km) * std::cos(phi_r) / a;
            // 若 z 拟合后 rc 偏大则纬度偏低？单调性：纬度升高 z 占主导，rc 随 φ 增大而减小
            if (rc > rc_target) lo_phi = mid_phi; else hi_phi = mid_phi;
        }
        best_lat = 0.5 * (lo_phi + hi_phi);
        {
            const double phi_r = best_lat * std::numbers::pi / 180.0;
            const double f = 1.0 / 298.257223563;
            const double e2 = f * (2.0 - f);
            const double n = a1976 / std::sqrt(1.0 - e2 * std::sin(phi_r) * std::sin(phi_r));
            best_h = (rs_target * a1976) / std::sin(phi_r) - n * (1.0 - e2);
        }
        // 上式 h 由 rs 精确满足，rc 在二分下收敛到 rc_target（误差 <1e-12）；
        // 但若原书 ρ 基于较旧椭球，迭代解出的 (lat, h) 仍严格复现 (rs, rc) 向量，
        // 因此结果应与原书 α', δ' 完全一致。
        // 地方恒星时 last = α' + H' = 22h38m8.54s - 4h44m50.28s（换算为度数）。
        const double last_deg =
            ((22.0 + 38.0 / 60.0 + 8.54 / 3600.0) - (4.0 + 44.0 / 60.0 + 50.28 / 3600.0)) * 15.0;
        const double d_km_ex = a1976 * (0.37276 / std::sin(8.794 / 206264.80624709636));
        const auto r_a = topocentric_parallax_from_equatorial(
            339.530208, -15.771083, d_km_ex, best_lat, 0.0, best_h * 1000.0,
            last_deg, 23.4392911);
        tcheck(r_a.has_value(), "Meeus Example 40.a computed");
        if (r_a) {
            const double ra_want = (22.0 + 38.0 / 60.0 + 8.54 / 3600.0) * 15.0;
            const double dec_want = -(15.0 + 46.0 / 60.0 + 30.0 / 3600.0);
            const double err_ra_arcsec = std::abs(r_a->right_ascension_deg - ra_want) * 3600.0;
            const double err_dec_arcsec = std::abs(r_a->declination_deg - dec_want) * 3600.0;
            std::printf("TOPO Meeus 40.a: ra_err=%.4f\" dec_err=%.4f\" (lat=%.6f h=%.1fm)\n",
                        err_ra_arcsec, err_dec_arcsec, best_lat, best_h * 1000.0);
            tcheck(err_ra_arcsec < 0.1 && err_dec_arcsec < 0.1,
                   "Meeus Example 40.a RA/Dec within 0.1 arcsec");
        }

        // 参数校验。
        tcheck(!topocentric_parallax_from_ecliptic(100, 0, 384400, 95, 0, 0, 0, 23.4).has_value() &&
               !topocentric_parallax_from_ecliptic(100, 0, 384400, 40, 0, 500000, 0, 23.4).has_value() &&
               !topocentric_parallax_from_ecliptic(100, 0, 0, 40, 0, 0, 0, 23.4).has_value(),
               "invalid topo inputs rejected");

        // 纯 Core Mock provider 下的十曜批量接口。
        struct GeoMock final : qizheng::EphemerisProvider {
            std::expected<StateVector, std::string>
            barycentric_state(Body, double) const override { return StateVector{}; }
            std::expected<EclipticPosition, std::string>
            apparent_geocentric_ecliptic(Body body, double) const override {
                EclipticPosition p;
                p.longitude_deg = 10.0 * static_cast<int>(body);
                p.latitude_deg = (body == Body::Moon) ? 3.0 : 0.5;
                p.distance_km = (body == Body::Moon) ? 384400.0 : 150000000.0;
                return p;
            }
            std::expected<LunarPoints, std::string>
            lunar_points(double) const override { return LunarPoints{}; }
        } mock;
        const auto set0 = topocentric_body_positions(mock, 2451545.0, 39.9, 116.4, 0.0);
        const auto set_high = topocentric_body_positions(mock, 2451545.0, 39.9, 116.4, 8848.0);
        tcheck(set0 && set_high && set0->positions.size() == 10,
               "mock ten-body topocentric positions");
        if (set0 && set_high) {
            // 月球视差必须明显大于太阳视差（角秒）。
            tcheck(set0->positions[1].topo.shift_arcsec >
                       5.0 * set0->positions[0].topo.shift_arcsec,
                   "Moon parallax much larger than Sun parallax");
            // 地面与地心向量严格几何关系：高程抬高使月球距离变近（中天附近）时距离比略变，
            // 且对无穷远近似天体差异很小（这里固定距离，检查函数有限合法）。
            tcheck(std::isfinite(set_high->positions[1].topo.longitude_deg) &&
                   std::abs(set0->positions[1].topo.longitude_deg - set_high->positions[1].topo.longitude_deg) < 1.0,
                   "elevation change stays smooth and bounded");
        }
    }

    // ADR-0576：Meeus 第 16 章折射原书算例、地平线下保护、周日光行差与观测链。
    {
        using namespace qizheng;
        const auto ocheck = [&failures](bool ok, const char* msg) {
            if (!ok) {
                std::fprintf(stderr, "observed/refraction test failed: %s\n", msg);
                ++failures;
            }
        };
        // Meeus Example 16.a (p.107)：h0=0.5° -> Bennett 28.754' -> 真下缘 1.246' -> +32' = 33.246' -> Sæmundsson 24.618'。
        const auto b_r = refraction_from_apparent_arcmin(0.5);
        ocheck(b_r.has_value(), "Bennett(0.5) computed");
        double true_lower_min = 0.0, true_upper_deg = 0.0;
        if (b_r) {
            true_lower_min = 30.0 - *b_r;
            true_upper_deg = (true_lower_min + 32.0) / 60.0;
            std::printf("REFR Example 16.a: Bennett(0.5)=%.4f' L=%.4f' U=%.4f'\n", *b_r, true_lower_min, true_upper_deg * 60.0);
            ocheck(std::abs(*b_r - 28.754) < 0.0005 &&
                   std::abs(true_lower_min - 1.246) < 0.0005,
                   "Meeus Example 16.a Bennett 28.754' and L 1.246' exact to 0.001'");
        }
        const auto s_r = refraction_lift_from_true_arcmin(true_upper_deg);
        ocheck(s_r.has_value(), "Saemundsson computed");
        if (s_r) {
            std::printf("REFR Example 16.a Saemundsson(%.4f')=%.4f'\n", true_upper_deg * 60.0, *s_r);
            ocheck(std::abs(*s_r - 24.618) < 0.0005,
                   "Meeus Example 16.a Saemundsson 24.618' exact to 0.001'");
        }
        const auto bc_r = refraction_corrected_from_apparent_arcmin(0.5);
        ocheck(bc_r && b_r && *bc_r < *b_r && (*b_r - *bc_r) < 0.1,
               "corrected Bennett applies small negative correction at low altitude");

        // 气压温度修正与 tan z 公式（>15°）。
        RefractionOptions vacuum = {};
        vacuum.pressure_hpa = 0.0;
        const auto rv0 = refraction_lift_from_true_arcmin(30.0, vacuum);
        RefractionOptions cold_high = {};
        cold_high.temperature_c = -20.0;
        cold_high.pressure_hpa = 1050.0;
        const auto rc_high = refraction_lift_from_true_arcmin(30.0, cold_high);
        const auto rs_norm = refraction_lift_from_true_arcmin(30.0);
        ocheck(rv0 && std::abs(*rv0) < 1e-15 && rc_high && rs_norm && *rc_high > *rs_norm,
               "pressure/temperature scaling monotonic and zero for vacuum");
        const auto tz = refraction_tan_z_arcsec(45.0, true);
        const auto tz_bad = refraction_tan_z_arcsec(10.0, true);
        ocheck(tz && *tz > 50.0 && *tz < 70.0 && !tz_bad.has_value(),
               "tan-z formula value and >15 deg domain guard");

        // 地平线下处理三种模式：默认线性衰减到天底为 0、Horizons 恒钳制、严格拒绝。
        RefractionOptions strict_r;
        strict_r.below_horizon = RefractionBelowHorizonMode::Error;
        RefractionOptions clamp_r;
        clamp_r.below_horizon = RefractionBelowHorizonMode::ClampConstant;
        const auto r_m1 = refraction_lift_from_true_arcmin(-1.0);
        const auto r_m2 = refraction_lift_from_true_arcmin(-2.0);
        const auto r_m20 = refraction_lift_from_true_arcmin(-20.0);
        const auto r_nadir = refraction_lift_from_true_arcmin(-90.0);
        const auto just_above = refraction_lift_from_true_arcmin(-1.0 - 1e-8);
        const auto just_below = refraction_lift_from_true_arcmin(-1.0 - 1e-5);
        const auto r_clamp_nadir = refraction_lift_from_true_arcmin(-90.0, clamp_r);
        ocheck(r_m1 && r_m2 && r_m20 && r_nadir && std::abs(*r_nadir) < 1e-12 &&
               *r_m1 > *r_m2 && *r_m2 > *r_m20 && *r_m20 > 0.0 &&
               just_above && just_below && std::abs(*just_above - *just_below) < 1e-3 &&
               r_clamp_nadir && std::abs(*r_clamp_nadir - *r_m1) < 1e-9 &&
               !refraction_lift_from_true_arcmin(-5.0, strict_r).has_value() &&
               !refraction_lift_from_true_arcmin(-2.0, strict_r).has_value(),
               "default taper reaches zero at nadir, modes continuous and valid");

        // 赤道↔地平坐标一致性：天顶位置（RA=LAST, Dec=纬度）高度=90°、折射抬升后不改变方位且黄经偏移合理。
        const double phi0 = 40.0, gast0 = 40.0;  // lon = 60 -> LAST = 100
        const auto h_zen = equatorial_to_horizontal(100.0, phi0, phi0, 60.0, gast0);
        ocheck(h_zen && std::abs(h_zen->altitude_deg - 90.0) < 1e-9,
               "zenith object has altitude 90");
        // 周日光行差：北极点自转线速度为 0 -> 赤经赤纬变化严格为 0；赤道地平黄经方向光行差接近 0.32"。
        const auto da_pole = diurnal_aberration_equatorial(0.0, 0.0, 90.0, 0.0, 0.0, 0.0);
        const auto da_eq = diurnal_aberration_equatorial(0.0, 0.0, 0.0, 0.0, 0.0, 0.0);
        // 上面 da_pole 传 latitude=90 但 longitude=0, gast=0 -> LAST=0：纬度 90 处 cos(phi)=0，r_cyl 为 0（仅 z_site 非零，速度只依赖 r_cyl！）。
        ocheck(da_pole && std::abs(da_pole->right_ascension_deg) < 1e-12 &&
               std::abs(da_pole->declination_deg) < 1e-12, "zero rotational velocity at geographic pole gives zero diurnal aberration");
        if (da_eq) {
            const double dra_as = std::abs(da_eq->right_ascension_deg) * 3600.0;
            std::printf("DIURNAL_ABERRATION equator delta_ra arcsec = %.5f\n", dra_as);
            ocheck(dra_as > 0.30 && dra_as < 0.34,
                   "equatorial diurnal aberration RA effect ~0.32 arcsec");
        }

        // 完整观测链：纯视差档与 ADR-0575 视差函数结果完全一致（回归不变量）；
        // 开折射后高度恰增 R、方位不变（向量重构法）。
        ObservedPositionOptions opt_p;
        opt_p.include_parallax = true;
        opt_p.include_diurnal_aberration = false;
        opt_p.include_refraction = false;
        const auto pure_p = observed_position_from_ecliptic(180.0, 2.0, 384400.0, 40.0, 100.0, 100.0, 30.0, 23.44, opt_p);
        const auto legacy_p = topocentric_parallax_from_ecliptic(180.0, 2.0, 384400.0, 40.0, 100.0, 100.0, 30.0, 23.44);
        ocheck(pure_p && legacy_p &&
               std::abs(pure_p->stage.longitude_deg - legacy_p->longitude_deg) < 1e-11 &&
               std::abs(pure_p->stage.latitude_deg - legacy_p->latitude_deg) < 1e-11,
               "pure-parallax stage matches ADR-0575 exactly");

        ObservedPositionOptions opt_ab = opt_p;
        opt_ab.include_diurnal_aberration = true;
        const auto r_ab = observed_position_from_ecliptic(180.0, 2.0, 384400.0, 40.0, 100.0, 100.0, 30.0, 23.44, opt_ab);
        ocheck(r_ab && std::abs(r_ab->stage.longitude_deg - pure_p->stage.longitude_deg) < 0.01 &&
               std::abs(r_ab->stage.longitude_deg - pure_p->stage.longitude_deg) > 1e-7,
               "diurnal aberration produces small sub-arcsecond-scale shift");

        ObservedPositionOptions opt_rf = opt_p;
        opt_rf.include_refraction = true;
        const auto r_rf = observed_position_from_ecliptic(180.0, 2.0, 384400.0, 40.0, 100.0, 100.0, 30.0, 23.44, opt_rf);
        ocheck(r_rf && std::abs(r_rf->stage.azimuth_deg - r_rf->stage_after_parallax.azimuth_deg) < 1e-10 &&
               std::abs((r_rf->stage.altitude_deg - r_rf->stage_after_parallax.altitude_deg) -
                        r_rf->refraction_lift_arcmin / 60.0) < 1e-10,
               "refraction changes altitude by exact lift and preserves azimuth");
    }

    // ADR-0577：十神规则与《渊海子平》藏干歌诀集合测试（纯 Core）。
    {
        using namespace qizheng;
        const auto gcheck = [&failures](bool ok, const char* msg) {
            if (!ok) {
                std::fprintf(stderr, "ten gods test failed: %s\n", msg);
                ++failures;
            }
        };
        // 公开标准十神全表：甲日主与乙日主分别见十干的十神（两表独立硬编码核对）。
        const TenGod jia_table[10] = {
            TenGod::BiJian, TenGod::JieCai, TenGod::ShiShen, TenGod::ShangGuan,
            TenGod::PianCai, TenGod::ZhengCai, TenGod::QiSha, TenGod::ZhengGuan,
            TenGod::PianYin, TenGod::ZhengYin};
        const TenGod yi_table[10] = {
            TenGod::JieCai, TenGod::BiJian, TenGod::ShangGuan, TenGod::ShiShen,
            TenGod::ZhengCai, TenGod::PianCai, TenGod::ZhengGuan, TenGod::QiSha,
            TenGod::ZhengYin, TenGod::PianYin};
        bool table_ok = true;
        for (int t = 0; t < 10; ++t) {
            const auto st = static_cast<HeavenlyStem>(t);
            const auto g1 = ten_god_for_stems(HeavenlyStem::Jia, st);
            const auto g2 = ten_god_for_stems(HeavenlyStem::Yi, st);
            if (!g1 || !g2 || *g1 != jia_table[t] || *g2 != yi_table[t] ||
                ten_god_name(*g1).empty()) {
                table_ok = false;
            }
        }
        gcheck(table_ok, "Jia and Yi day master published ten-god tables match");

        // 全部 100 对天干独立五行生克公式核对。
        bool all100_ok = true;
        const WuXing stems_wx[10] = {
            WuXing::Wood, WuXing::Wood, WuXing::Fire, WuXing::Fire, WuXing::Earth,
            WuXing::Earth, WuXing::Metal, WuXing::Metal, WuXing::Water, WuXing::Water};
        for (int d = 0; d < 10; ++d) {
            for (int t = 0; t < 10; ++t) {
                const bool same_yy = (d % 2) == (t % 2);
                TenGod expect = TenGod::BiJian;
                if (d == t || (stems_wx[d] == stems_wx[t])) {
                    expect = same_yy ? TenGod::BiJian : TenGod::JieCai;
                } else if (wuxing_generates(stems_wx[d], stems_wx[t])) {
                    expect = same_yy ? TenGod::ShiShen : TenGod::ShangGuan;
                } else if (wuxing_overcomes(stems_wx[d], stems_wx[t])) {
                    expect = same_yy ? TenGod::PianCai : TenGod::ZhengCai;
                } else if (wuxing_overcomes(stems_wx[t], stems_wx[d])) {
                    expect = same_yy ? TenGod::QiSha : TenGod::ZhengGuan;
                } else {
                    expect = same_yy ? TenGod::PianYin : TenGod::ZhengYin;
                }
                const auto got = ten_god_for_stems(
                    static_cast<HeavenlyStem>(d), static_cast<HeavenlyStem>(t));
                if (!got || *got != expect) all100_ok = false;
            }
        }
        gcheck(all100_ok, "all 100 stem pairs match independent wuxing formula");
        gcheck(ten_god_name(static_cast<TenGod>(99)).empty() &&
               !ten_god_for_stems(static_cast<HeavenlyStem>(12), HeavenlyStem::Jia).has_value(),
               "invalid ten god inputs handled");

        // 藏干歌诀集合（《渊海子平》原文 12 句逐字对应集合）核对。
        const std::vector<std::vector<HeavenlyStem>> verse_sets = {
            {HeavenlyStem::Gui},                                                       // 子宫癸水在其中
            {HeavenlyStem::Xin, HeavenlyStem::Gui, HeavenlyStem::Ji},                  // 丑宫辛癸己土同
            {HeavenlyStem::Jia, HeavenlyStem::Bing, HeavenlyStem::Wu},                 // 寅宫甲木兼丙戊
            {HeavenlyStem::Yi},                                                        // 卯宫乙木独相逢
            {HeavenlyStem::Yi, HeavenlyStem::Wu, HeavenlyStem::Gui},                   // 辰藏乙戊三分癸
            {HeavenlyStem::Geng, HeavenlyStem::Bing, HeavenlyStem::Wu},                // 巳中庚金丙戊丛
            {HeavenlyStem::Ding, HeavenlyStem::Ji},                                    // 午宫丁火并己土
            {HeavenlyStem::Yi, HeavenlyStem::Ji, HeavenlyStem::Ding},                  // 未宫乙己丁其宗
            {HeavenlyStem::Geng, HeavenlyStem::Ren, HeavenlyStem::Wu},                 // 申位庚金壬水戊
            {HeavenlyStem::Xin},                                                       // 酉宫辛字独丰隆
            {HeavenlyStem::Xin, HeavenlyStem::Ding, HeavenlyStem::Wu},                 // 戌宫辛金及丁戊
            {HeavenlyStem::Ren, HeavenlyStem::Jia},                                    // 亥中壬甲是真踪
        };
        bool sets_ok = true;
        for (int b = 0; b < 12; ++b) {
            const auto branch = static_cast<EarthlyBranch>(b);
            const auto got = earthly_branch_hidden_stems(branch);
            const auto main_s = earthly_branch_main_qi_stem(branch);
            if (!main_s || got.empty() || got[0] != *main_s ||
                got.size() != verse_sets[b].size()) { sets_ok = false; break; }
            for (const auto want_s : verse_sets[b]) {
                if (std::find(got.begin(), got.end(), want_s) == got.end()) sets_ok = false;
            }
        }
        gcheck(sets_ok, "hidden stems sets match YuanHai ZiPing 12 verse lines and main-qi first");

        // 地支本气十神（甲日主）：子癸正印、亥壬偏印、午丁伤官、卯乙劫财。
        const auto gz1 = earthly_branch_ten_god(HeavenlyStem::Jia, EarthlyBranch::Zi);
        const auto gz2 = earthly_branch_ten_god(HeavenlyStem::Jia, EarthlyBranch::Hai);
        const auto gz3 = earthly_branch_ten_god(HeavenlyStem::Jia, EarthlyBranch::Wu);
        const auto gz4 = earthly_branch_ten_god(HeavenlyStem::Jia, EarthlyBranch::Mao);
        gcheck(gz1 && gz2 && gz3 && gz4 &&
               *gz1 == TenGod::ZhengYin && *gz2 == TenGod::PianYin &&
               *gz3 == TenGod::ShangGuan && *gz4 == TenGod::JieCai,
               "branch main-qi ten gods for Jia master");
    }

    // ADR-0578：六十甲子纳音双版本名、干支五合/六合/六冲/三合/三会/六害/相刑核对。
    {
        using namespace qizheng;
        const auto rcheck = [&failures](bool ok, const char* msg) {
            if (!ok) {
                std::fprintf(stderr, "ganzhi relations test failed: %s\n", msg);
                ++failures;
            }
        };
        // 30 纳音的五行后缀必须与既有 nayin_element 完全一致；同一对相邻 60 甲子共享同一名称。
        const WuXing nayin_wx_expected[30] = {
            WuXing::Metal, WuXing::Fire, WuXing::Wood, WuXing::Earth, WuXing::Metal,  // 0..4
            WuXing::Fire, WuXing::Water, WuXing::Earth, WuXing::Metal, WuXing::Wood,  // 5..9
            WuXing::Water, WuXing::Earth, WuXing::Fire, WuXing::Wood, WuXing::Water,  // 10..14
            WuXing::Metal, WuXing::Fire, WuXing::Wood, WuXing::Earth, WuXing::Metal,  // 15..19
            WuXing::Fire, WuXing::Water, WuXing::Earth, WuXing::Metal, WuXing::Wood,  // 20..24
            WuXing::Water, WuXing::Earth, WuXing::Fire, WuXing::Wood, WuXing::Water,  // 25..29
        };
        bool nayin_ok = true;
        for (std::size_t c = 0; c < 60; ++c) {
            const auto stem = static_cast<HeavenlyStem>(c % 10);
            const auto branch = static_cast<EarthlyBranch>(c % 12);
            const auto n_common = nayin_name(stem, branch);
            const auto n_smt = nayin_sanming_name(stem, branch);
            const auto n_even = nayin_name(static_cast<HeavenlyStem>((c & ~1U) % 10),
                                           static_cast<EarthlyBranch>((c & ~1U) % 12));
            if (n_common.empty() || n_smt.empty() || n_common != n_even) {
                nayin_ok = false;
                break;
            }
            const WuXing want_wx = nayin_wx_expected[c / 2];
            const auto elem = nayin_element(stem, branch);
            if (!elem || *elem != want_wx) {
                nayin_ok = false;
                break;
            }
            // 检查名称末尾字与五行相符（金木水火土后缀字）。
            const std::string suffix = n_common.substr(n_common.size() - 3);  // UTF-8 中文三字字符
            const char* want_chars = (want_wx == WuXing::Metal) ? "金" :
                                     (want_wx == WuXing::Wood) ? "木" :
                                     (want_wx == WuXing::Water) ? "水" :
                                     (want_wx == WuXing::Fire) ? "火" : "土";
            if (suffix != want_chars) nayin_ok = false;
        }
        rcheck(nayin_ok, "all 60 cycle nayin names share pairs and match nayin_element wuxing");
        // 抽查双版本差异项原文一致性。
        rcheck(nayin_sanming_name(HeavenlyStem::Jia, EarthlyBranch::Chen) == "覆灯火" &&
               nayin_name(HeavenlyStem::Jia, EarthlyBranch::Chen) == "佛灯火" &&
               nayin_sanming_name(HeavenlyStem::Jia, EarthlyBranch::Shen) == "井泉水" &&
               nayin_name(HeavenlyStem::Jia, EarthlyBranch::Shen) == "泉中水" &&
               nayin_name(HeavenlyStem::Jia, EarthlyBranch::Chou).empty(),
               "versioned nayin names and invalid pair rejection");

        // 天干五合对称与六组/六冲对称。
        bool combine_sym = true;
        for (int s = 0; s < 10; ++s) {
            const auto p = heavenly_stem_combine_partner(static_cast<HeavenlyStem>(s));
            if (!p || (s % 5) != (static_cast<int>(*p) % 5) || *p == static_cast<HeavenlyStem>(s)) {
                combine_sym = false;
            }
        }
        rcheck(combine_sym && heavenly_stem_combine_partner(HeavenlyStem::Jia) == HeavenlyStem::Ji,
               "stem wu-he partner symmetric +5 mod 10");

        // 六合公式验证：(13 - b) % 12 对全部 6 对配对正确（子丑、寅亥、卯戌、辰酉、巳申、午未）。
        const std::array<std::pair<int, int>, 6> liuhe_pairs{{
            {0, 1}, {2, 11}, {3, 10}, {4, 9}, {5, 8}, {6, 7}}};
        bool liuhe_ok = true;
        for (const auto& pr : liuhe_pairs) {
            if (earthly_branch_liu_he_partner(static_cast<EarthlyBranch>(pr.first)) !=
                static_cast<EarthlyBranch>(pr.second)) liuhe_ok = false;
        }
        rcheck(liuhe_ok, "liu-he partner formula matches six published pairs");

        // 三合 4 组覆盖 12 支且不重叠，三会 4 组同样覆盖 12 支。
        bool groups_cover_ok = true;
        int count_sh[12] = {};
        int count_hui[12] = {};
        for (int b = 0; b < 12; ++b) {
            const auto br = static_cast<EarthlyBranch>(b);
            const auto gs = earthly_branch_san_he_group(br);
            const auto gh2 = earthly_branch_san_hui_group(br);
            if (!gs || !gh2) { groups_cover_ok = false; continue; }
            count_sh[static_cast<int>(*gs)]++;
            count_hui[static_cast<int>(*gh2)]++;
        }
        for (int g = 0; g < 4; ++g) {
            if (count_sh[g] != 3 || count_hui[g] != 3) groups_cover_ok = false;
        }
        rcheck(groups_cover_ok, "san-he and san-hui groups each partition 12 branches into 4 groups of 3");

        // 相刑规则与两两关系汇总核对（不含六破干扰）。
        rcheck(branches_punish(EarthlyBranch::Yin, EarthlyBranch::Si) &&
               branches_punish(EarthlyBranch::Si, EarthlyBranch::Shen) &&
               branches_punish(EarthlyBranch::Yin, EarthlyBranch::Shen) &&
               branches_punish(EarthlyBranch::Chou, EarthlyBranch::Xu) &&
               branches_punish(EarthlyBranch::Zi, EarthlyBranch::Mao) &&
               branches_punish(EarthlyBranch::Mao, EarthlyBranch::Zi) &&
               branches_punish(EarthlyBranch::Chen, EarthlyBranch::Chen) &&
               branches_punish(EarthlyBranch::Hai, EarthlyBranch::Hai) &&
               !branches_punish(EarthlyBranch::Zi, EarthlyBranch::Zi) &&
               !branches_punish(EarthlyBranch::Mao, EarthlyBranch::Mao) &&
               !branches_punish(EarthlyBranch::Wu, EarthlyBranch::Zi) &&
               !branches_punish(EarthlyBranch::Chen, EarthlyBranch::Xu),
               "punishment pairs vs self-punish vs clash boundaries");

        // 子未仅六害（不含六合六冲相刑）；卯戌为六合；子午为相冲；午戌同三合火局。
        const auto f1 = branch_relations(EarthlyBranch::Zi, EarthlyBranch::Wei);
        const auto f2 = branch_relations(EarthlyBranch::Mao, EarthlyBranch::Xu);
        const auto f3 = branch_relations(EarthlyBranch::Wu, EarthlyBranch::Xu);
        rcheck(f1.harm && !f1.liu_he && !f1.clash && !f1.punish &&
               f2.liu_he && !f2.harm && f3.same_san_he,
               "representative two-branch relation flags");
    }

    // ADR-0580：干支五行阴阳属性与十干十二长生双规则核对（纯 Core）。
    {
        using namespace qizheng;
        const auto lcheck = [&failures](bool ok, const char* msg) {
            if (!ok) {
                std::fprintf(stderr, "stem longevity test failed: %s\n", msg);
                ++failures;
            }
        };
        // 地支五行与阴阳（区分支自身阴阳与藏干阴阳：午阳火支藏丁阴干）。
        const WuXing b_wx[12] = {
            WuXing::Water, WuXing::Earth, WuXing::Wood, WuXing::Wood,
            WuXing::Earth, WuXing::Fire, WuXing::Fire, WuXing::Earth,
            WuXing::Metal, WuXing::Metal, WuXing::Earth, WuXing::Water};
        bool bw_ok = true;
        for (int b = 0; b < 12; ++b) {
            WuXing got = WuXing::Wood;
            const auto is_y = earthly_branch_is_yang(static_cast<EarthlyBranch>(b));
            if (!earthly_branch_wuxing(static_cast<EarthlyBranch>(b), got) ||
                got != b_wx[b] || !is_y || *is_y != (b % 2 == 0)) {
                bw_ok = false;
            }
        }
        lcheck(bw_ok, "earthly branch wuxing and self yin/yang match published table");
        WuXing dummy;
        lcheck(!earthly_branch_wuxing(static_cast<EarthlyBranch>(20), dummy) &&
               !heavenly_stem_is_yang(static_cast<HeavenlyStem>(20)).has_value() &&
               !earthly_branch_is_yang(static_cast<EarthlyBranch>(12)).has_value(),
               "invalid branch/stem rejected");

        // 两派阳干表完全一致；禄位不变量：临官（stage 3）地支恒为日干之禄。
        const EarthlyBranch lu_branches[10] = {
            EarthlyBranch::Yin, EarthlyBranch::Mao, EarthlyBranch::Si, EarthlyBranch::Wu,
            EarthlyBranch::Si, EarthlyBranch::Wu, EarthlyBranch::Shen, EarthlyBranch::You,
            EarthlyBranch::Hai, EarthlyBranch::Zi};
        const EarthlyBranch start_yin_yang[10] = {
            EarthlyBranch::Hai, EarthlyBranch::Wu, EarthlyBranch::Yin, EarthlyBranch::You,
            EarthlyBranch::Yin, EarthlyBranch::You, EarthlyBranch::Si, EarthlyBranch::Zi,
            EarthlyBranch::Shen, EarthlyBranch::Mao};
        bool yy_ok = true, shared_yang_same = true;
        for (int s = 0; s < 10; ++s) {
            const auto stem = static_cast<HeavenlyStem>(s);
            if (long_life_start_branch(stem, LongLifeRule::YinYangSeparate) != start_yin_yang[s]) {
                yy_ok = false;
            }
            for (int b = 0; b < 12; ++b) {
                const auto br = static_cast<EarthlyBranch>(b);
                const bool is_yang = (s % 2 == 0);
                const int sign = is_yang ? 1 : -1;
                int expect_s = ((b - static_cast<int>(start_yin_yang[s])) * sign) % 12;
                if (expect_s < 0) expect_s += 12;
                const auto got_s = stem_long_life_stage_at(stem, br, LongLifeRule::YinYangSeparate);
                if (!got_s || static_cast<int>(*got_s) != expect_s ||
                    stem_long_life_stage_branch(stem, *got_s, LongLifeRule::YinYangSeparate) != br) {
                    yy_ok = false;
                }
                if (is_yang) {
                    const auto got_sh = stem_long_life_stage_at(stem, br, LongLifeRule::WuXingShared);
                    if (!got_sh || *got_sh != *got_s) shared_yang_same = false;
                }
            }
            // 临官即禄：两派阳干临官都在禄位；YinYangSeparate 下阴干临官也在禄位！
            const auto lg_yang_sep = stem_long_life_stage_branch(stem, LongLifeStage::LinGuan, LongLifeRule::YinYangSeparate);
            if (!lg_yang_sep || *lg_yang_sep != lu_branches[s]) yy_ok = false;
        }
        lcheck(yy_ok, "YinYangSeparate 120 cells and Lu-lin-guan identity for all 10 stems");
        lcheck(shared_yang_same, "yang stems identical between WuXingShared and YinYangSeparate");

        // 五行同生派：乙与甲同生亥顺行（阳生阴死派乙生午逆行，两派乙在亥分别为沐浴 vs 长生）。
        const auto yi_at_hai_sep = stem_long_life_stage_at(HeavenlyStem::Yi, EarthlyBranch::Hai, LongLifeRule::YinYangSeparate);
        const auto yi_at_hai_sh = stem_long_life_stage_at(HeavenlyStem::Yi, EarthlyBranch::Hai, LongLifeRule::WuXingShared);
        lcheck(yi_at_hai_sep == LongLifeStage::Si && yi_at_hai_sh == LongLifeStage::ChangSheng,
               "Yi at Hai is Si (death in YinYangSeparate) vs ChangSheng (in WuXingShared)");

        // 四柱日主十二长生：戊日主见卯沐浴、子胎、午帝旺、戌墓。
        const FourPillars fp{
            {HeavenlyStem::Ji, EarthlyBranch::Mao},
            {HeavenlyStem::Bing, EarthlyBranch::Zi},
            {HeavenlyStem::Wu, EarthlyBranch::Wu},
            {HeavenlyStem::Ren, EarthlyBranch::Xu},
        };
        const auto dm_st = four_pillars_day_master_longevity(fp, HeavenlyStem::Wu, LongLifeRule::YinYangSeparate);
        lcheck(dm_st && (*dm_st)[0] == LongLifeStage::MuYu && (*dm_st)[1] == LongLifeStage::Tai &&
               (*dm_st)[2] == LongLifeStage::DiWang && (*dm_st)[3] == LongLifeStage::Mu,
               "Wu day master at Mao/Zi/Wu/Xu = MuYu/Tai/DiWang/Mu");
    }

    // ADR-0581：《宿曜经》二十七宿三九关系与农历本命宿/值日宿
    {
        auto scheck = [&failures](bool ok, const char* what) {
            if (!ok) {
                std::fprintf(stderr, "suyao test failed: %s\n", what);
                ++failures;
            }
        };
        const std::array<std::string_view, 27> kExpectedMansions{{
            "角", "亢", "氐", "房", "心", "尾", "箕", "斗", "女",
            "虚", "危", "室", "壁", "奎", "娄", "胃", "昴", "毕",
            "觜", "参", "井", "鬼", "柳", "星", "张", "翼", "轸",
        }};
        bool names_ok = !qizheng::is_valid_suyao_mansion(-1) &&
                        !qizheng::is_valid_suyao_mansion(27) &&
                        qizheng::suyao_mansion_name(-1).empty() &&
                        qizheng::suyao_mansion_index_from_name("牛") == -1 &&
                        qizheng::suyao_mansion_index_from_name("") == -1;
        for (int i = 0; i < 27; ++i) {
            if (!qizheng::is_valid_suyao_mansion(i) ||
                qizheng::suyao_mansion_name(i) != kExpectedMansions[i] ||
                qizheng::suyao_mansion_index_from_name(kExpectedMansions[i]) != i) {
                names_ok = false;
            }
        }
        scheck(names_ok, "27 mansion names in fixed order, no Niu mansion");

        // 原书《三九秘宿品》毕宿起算完整 27 项原表逐字比对
        const std::array<std::string_view, 27> kBiTableMansions{{
            "毕", "觜", "参", "井", "鬼", "柳", "星", "张", "翼",
            "轸", "角", "亢", "氐", "房", "心", "尾", "箕", "斗",
            "女", "虚", "危", "室", "壁", "奎", "娄", "胃", "昴",
        }};
        using SR = qizheng::SuyaoRelation;
        const std::array<SR, 27> kBiTableRelations{{
            SR::Ming, SR::Rong, SR::Shuai, SR::An, SR::Wei, SR::Cheng, SR::Huai, SR::You, SR::Qin,
            SR::Ye, SR::Rong, SR::Shuai, SR::An, SR::Wei, SR::Cheng, SR::Huai, SR::You, SR::Qin,
            SR::Tai, SR::Rong, SR::Shuai, SR::An, SR::Wei, SR::Cheng, SR::Huai, SR::You, SR::Qin,
        }};
        const int bi_idx = qizheng::suyao_mansion_index_from_name("毕");
        scheck(bi_idx == 17, "Bi mansion index is 17");
        const auto bi_table = qizheng::suyao_three_nine_table(bi_idx);
        bool bi_ok = bi_table.has_value();
        if (bi_table) {
            for (int k = 0; k < 27; ++k) {
                const auto& e = (*bi_table)[static_cast<std::size_t>(k)];
                if (qizheng::suyao_mansion_name(e.target_mansion) != kBiTableMansions[k] ||
                    e.relation != kBiTableRelations[k] ||
                    e.offset != k || e.row != k / 9 + 1 || e.position_in_row != k % 9 + 1 ||
                    qizheng::suyao_relation_name(e.relation).empty()) {
                    bi_ok = false;
                }
            }
        }
        scheck(bi_ok, "Bi-start 27-entry table matches canonical text verbatim");

        // 全部 27 个本命宿的三九表：排列不变量与类别计数（命/业/胎各 1，其余各 3）
        bool table_ok = true;
        for (int m = 0; m < 27; ++m) {
            const auto t = qizheng::suyao_three_nine_table(m);
            if (!t) { table_ok = false; break; }
            std::array<int, 27> seen_m{};
            std::array<int, 11> rel_count{};
            for (int k = 0; k < 27; ++k) {
                const auto& e = (*t)[static_cast<std::size_t>(k)];
                const auto single = qizheng::suyao_relation_between(m, e.target_mansion);
                if (!single || single->relation != e.relation || single->row != e.row ||
                    e.offset != k || e.row != k / 9 + 1 || e.position_in_row != k % 9 + 1 ||
                    e.target_mansion < 0 || e.target_mansion >= 27) {
                    table_ok = false;
                }
                ++seen_m[static_cast<std::size_t>(e.target_mansion)];
                int ri = -1;
                switch (e.relation) {
                    case SR::Ming: ri = 0; break;
                    case SR::Ye: ri = 1; break;
                    case SR::Tai: ri = 2; break;
                    case SR::Rong: ri = 3; break;
                    case SR::Shuai: ri = 4; break;
                    case SR::An: ri = 5; break;
                    case SR::Wei: ri = 6; break;
                    case SR::Cheng: ri = 7; break;
                    case SR::Huai: ri = 8; break;
                    case SR::You: ri = 9; break;
                    case SR::Qin: ri = 10; break;
                }
                if (ri < 0) { table_ok = false; } else { ++rel_count[static_cast<std::size_t>(ri)]; }
            }
            for (int v : seen_m) if (v != 1) table_ok = false;
            for (int i = 0; i < 11; ++i) {
                const int expect = (i < 3) ? 1 : 3;
                if (rel_count[static_cast<std::size_t>(i)] != expect) table_ok = false;
            }
            // 押宿方向非对称抽查（除 k=0 外镜像偏移 27-k 一般不是同关系）
            const auto rev = qizheng::suyao_relation_between((*t)[1].target_mansion, m);
            if (!rev || rev->relation != SR::Qin) table_ok = false;  // 对方荣我，我视对方为亲（对称互补：k=1 与 k=26 互为 26%9=8 亲）
        }
        scheck(table_ok, "all 27 natal tables form permutation with exact class counts");

        // 12 个月望宿表（景风注唐之正月至十二月）
        const std::array<int, 13> kExpectedWang{{-1, 25, 0, 2, 4, 6, 8, 11, 14, 16, 18, 21, 23}};
        bool wang_ok = true;
        for (int m = 1; m <= 12; ++m) {
            const auto w = qizheng::suyao_wang_mansion(m);
            if (!w || *w != kExpectedWang[static_cast<std::size_t>(m)]) wang_ok = false;
        }
        scheck(wang_ok, "monthly wang mansion table for lunar months 1..12");

        // 原书内嵌算例逐条核对：二月望宿角(0)
        scheck(qizheng::suyao_lunar_day_mansion(2, 13).value_or(-1) == 25 &&
               qizheng::suyao_lunar_day_mansion(2, 14).value_or(-1) == 26 &&
               qizheng::suyao_lunar_day_mansion(2, 15).value_or(-1) == 0 &&
               qizheng::suyao_lunar_day_mansion(2, 16).value_or(-1) == 1 &&
               qizheng::suyao_lunar_day_mansion(2, 17).value_or(-1) == 2 &&
               qizheng::suyao_birth_mansion(2, 17).value_or(-1) == 2 &&
               qizheng::suyao_birth_mansion(2, 5).value_or(-1) == 17,  // 三九品“二月五日生属毕”
               "canonical worked examples: 2nd month days 13/14/15/16/17 and day 5 Bi");

        // 全部 12×30 = 360 个非闰农历日：逆顺数法与加十三略算法恒等，本命宿=当日值日宿
        bool identity_ok = true;
        for (int m = 1; m <= 12; ++m) {
            for (int d = 1; d <= 30; ++d) {
                const auto a = qizheng::suyao_lunar_day_mansion(m, d);
                const auto b = qizheng::suyao_lunar_day_mansion_jia13(m, d);
                const auto c = qizheng::suyao_birth_mansion(m, d);
                if (!a || !b || !c || *a != *b || *a != *c) {
                    identity_ok = false;
                }
            }
        }
        scheck(identity_ok, "all 360 lunar day/month pairs: reverse/forward count == jia-13 == birth mansion");

        // 非法输入与闰月显式拒绝
        scheck(!qizheng::suyao_lunar_day_mansion(0, 15).has_value() &&
               !qizheng::suyao_lunar_day_mansion(13, 15).has_value() &&
               !qizheng::suyao_lunar_day_mansion(2, 0).has_value() &&
               !qizheng::suyao_lunar_day_mansion(2, 31).has_value() &&
               !qizheng::suyao_lunar_day_mansion(2, 15, true).has_value() &&
               !qizheng::suyao_lunar_day_mansion_jia13(5, 20, true).has_value() &&
               !qizheng::suyao_wang_mansion(0).has_value() &&
               !qizheng::suyao_wang_mansion(13).has_value() &&
               !qizheng::suyao_relation_between(-1, 0).has_value() &&
               !qizheng::suyao_relation_between(0, 27).has_value() &&
               !qizheng::suyao_three_nine_table(27).has_value() &&
               qizheng::suyao_lunar_day_mansion(2, 15, true).error().rfind("suyao: ", 0) == 0,
               "invalid month/day/index and leap month rejected with suyao: prefix");

        // 公历民用日期桥接（2024-02-10 为甲辰年正月初一；立春年前后不影响农历正月初一）
        CivilDateTime c2024{};
        c2024.year = 2024; c2024.month = 2; c2024.day = 10;
        c2024.hour = 8; c2024.minute = 0; c2024.second = 0;
        const auto cb = qizheng::suyao_birth_mansion_from_civil(c2024);
        scheck(cb.has_value() && cb->lunar_month == 1 && cb->lunar_day == 1 &&
               !cb->is_leap_month && cb->mansion_index == 11,  // 室宿(11)
               "civil 2024-02-10 maps to lunar 1/1 and Shi(11) birth mansion");
        CivilDateTime bad_c{};
        bad_c.year = 1; bad_c.month = 2; bad_c.day = 10;
        scheck(!qizheng::suyao_birth_mansion_from_civil(bad_c).has_value(),
               "out-of-range civil year rejected");
    }

    // ADR-0584：子平四柱神煞测试（与七政 99 神煞区分，纯 Core）
    {
        auto zcheck = [&failures](bool ok, const char* what) {
            if (!ok) {
                std::fprintf(stderr, "ziping shensha test failed: %s\n", what);
                ++failures;
            }
        };
        auto B = [](int v) { return static_cast<EarthlyBranch>(v); };
        auto S = [](int v) { return static_cast<HeavenlyStem>(v); };
        auto names_of = [](const qizheng::BranchTargets& t) {
            std::string s;
            for (std::size_t i = 0; i < t.count; ++i) {
                if (i) s += "、";
                s += qizheng::branch_name(t.branches[i]);
            }
            return s;
        };

        // 1. 天乙贵人：经典版通查口诀 + 《命理探源》阳贵/阴贵原书序列逐字核对
        const std::array<const char*, 10> classic_both{{"丑、未", "子、申", "亥、酉", "亥、酉", "丑、未", "子、申", "丑、未", "寅、午", "卯、巳", "卯、巳"}};
        // 注意壬癸口诀“壬癸兔蛇藏”兔=卯、蛇=巳 → “卯、巳”（索引 8 和 9 均为卯巳，上面已正确写出）
        const std::array<const char*, 10> day_b{{"未", "申", "酉", "亥", "未", "子", "丑", "寅", "卯", "巳"}};
        const std::array<const char*, 10> night_b{{"丑", "子", "亥", "酉", "丑", "申", "未", "午", "巳", "卯"}};
        bool ty_ok = true;
        for (int i = 0; i < 10; ++i) {
            using namespace qizheng;
            if (names_of(tian_yi_branches(S(i), TianYiVariant::ClassicJiaWuGeng, TianYiDayNight::Both)) != classic_both[i] ||
                names_of(tian_yi_branches(S(i), TianYiVariant::ClassicJiaWuGeng, TianYiDayNight::Day)) != day_b[i] ||
                names_of(tian_yi_branches(S(i), TianYiVariant::ClassicJiaWuGeng, TianYiDayNight::Night)) != night_b[i]) {
                ty_ok = false;
            }
            // 通查结果必须恰好等于 {阳贵, 阴贵} 的集合（无序）
            const auto both = tian_yi_branches(S(i), TianYiVariant::ClassicJiaWuGeng, TianYiDayNight::Both);
            const auto dy = tian_yi_branches(S(i), TianYiVariant::ClassicJiaWuGeng, TianYiDayNight::Day).branches[0];
            const auto nt = tian_yi_branches(S(i), TianYiVariant::ClassicJiaWuGeng, TianYiDayNight::Night).branches[0];
            if (!targets_contain(both, dy) || !targets_contain(both, nt) || both.count != 2) ty_ok = false;
        }
        // 兼牛羊变体：庚改为寅午（Day 寅、Night 午）
        using namespace qizheng;
        ty_ok = ty_ok &&
                names_of(tian_yi_branches(HeavenlyStem::Geng, TianYiVariant::JiaWuJian)) == "寅、午" &&
                names_of(tian_yi_branches(HeavenlyStem::Geng, TianYiVariant::JiaWuJian, TianYiDayNight::Day)) == "寅" &&
                names_of(tian_yi_branches(HeavenlyStem::Jia, TianYiVariant::JiaWuJian)) == "丑、未" &&
                tian_yi_branches(static_cast<HeavenlyStem>(99)).count == 0 &&
                tian_yi_branches(HeavenlyStem::Jia, static_cast<TianYiVariant>(9)).count == 0;
        zcheck(ty_ok, "TianYi Both/Day/Night canonical 10-stem sequences and JiaWuJian variant");

        // 2. 文昌、禄神、月德全 10 干/12 支核对；禄神与临官黄金恒等
        const std::array<int, 10> exp_wc{{5, 6, 8, 9, 8, 9, 11, 0, 2, 3}};
        const std::array<int, 10> exp_lu{{2, 3, 5, 6, 5, 6, 8, 9, 11, 0}};
        bool wc_lu_ok = true;
        for (int i = 0; i < 10; ++i) {
            if (wenchang_branch(S(i)).value_or(B(99)) != B(exp_wc[i]) ||
                lu_shen_branch(S(i)).value_or(B(99)) != B(exp_lu[i])) wc_lu_ok = false;
            const auto ling = qizheng::stem_long_life_stage_branch(
                S(i), qizheng::LongLifeStage::LinGuan, qizheng::LongLifeRule::YinYangSeparate);
            if (!ling || *ling != lu_shen_branch(S(i))) wc_lu_ok = false;  // 禄神恒等于临官支
        }
        zcheck(wc_lu_ok && !wenchang_branch(S(10)) && !lu_shen_branch(S(10)), "Wenchang and LuShen tables and Lu==LinGuan invariant");

        // 3. 天德（两种规则）与月德全 12 支核对
        bool td_yd_ok = true;
        // 子0…亥11 对应期望：is_stem 与 干/支序号
        const std::array<bool, 12> yh_stem{{false, true, true, false, true, true, false, true, true, false, true, true}};
        // 子→巳(5)、丑→庚(6干)、寅→丁(3干)、卯→申(8支)、辰→壬(8干)、巳→辛(7干)、午→亥(11支)、未→甲(0干)、申→癸(9干)、酉→寅(2支)、戌→丙(2干)、亥→乙(1干)
        const std::array<int, 12> yh_val{{5, 6, 3, 8, 8, 7, 11, 0, 9, 2, 2, 1}};
        for (int b = 0; b < 12; ++b) {
            const auto yh = tiande_point(B(b), TiandeRule::YuanHaiZiping);
            const auto ky = tiande_point(B(b), TiandeRule::KaoYuanTombs);
            if (!yh || !ky || yh->is_stem != yh_stem[b]) { td_yd_ok = false; continue; }
            const int actual = yh->is_stem ? static_cast<int>(yh->stem) : static_cast<int>(yh->branch);
            if (actual != yh_val[b]) td_yd_ok = false;
            // 考原仅改子卯午酉四仲月（支值变为辰未戌丑），其余同渊海
            const bool is_mid = (b == 0 || b == 3 || b == 6 || b == 9);
            if (ky->is_stem != yh->is_stem || (!is_mid && (ky->is_stem ? (int)ky->stem : (int)ky->branch) != actual)) td_yd_ok = false;

        }
        // 显式核对考原四仲月值（杜绝上段数组初始化兼容问题，直接逐项比对）
        td_yd_ok = td_yd_ok &&
                   tiande_point(EarthlyBranch::Zi, TiandeRule::KaoYuanTombs)->branch == EarthlyBranch::Chen &&
                   tiande_point(EarthlyBranch::Mao, TiandeRule::KaoYuanTombs)->branch == EarthlyBranch::Wei &&
                   tiande_point(EarthlyBranch::Wu, TiandeRule::KaoYuanTombs)->branch == EarthlyBranch::Xu &&
                   tiande_point(EarthlyBranch::You, TiandeRule::KaoYuanTombs)->branch == EarthlyBranch::Chou;
        // 月德：寅午戌丙(2)、申子辰壬(8)、巳酉丑庚(6)、亥卯未甲(0)
        for (int b = 0; b < 12; ++b) {
            const auto g = qizheng::earthly_branch_san_he_group(B(b)).value();
            HeavenlyStem want = HeavenlyStem::Jia;
            if (g == qizheng::SanHeGroup::YinWuXuFire) want = HeavenlyStem::Bing;
            else if (g == qizheng::SanHeGroup::ShenZiChenWater) want = HeavenlyStem::Ren;
            else if (g == qizheng::SanHeGroup::SiYouChouMetal) want = HeavenlyStem::Geng;
            if (yuede_stem(B(b)).value_or(HeavenlyStem(99)) != want) td_yd_ok = false;
        }
        zcheck(td_yd_ok && !tiande_point(B(12)) && !yuede_stem(B(12)), "Tiande both rules and Yuede stem tables");

        // 4. 三合系 6 神煞原书表 + 与十二长生/六冲的交叉黄金不变量（全 12 参考支）
        // 组序：0 申子辰水(生申8, 禄/临官壬)、1 寅午戌火(生寅2)、2 巳酉丑金(生巳5)、3 亥卯未木(生亥11)
        const std::array<int, 4> want_yima{{2, 8, 11, 5}};
        const std::array<int, 4> want_xc{{9, 3, 6, 0}};
        const std::array<int, 4> want_hg{{4, 10, 1, 7}};
        const std::array<int, 4> want_jx{{0, 6, 9, 3}};
        const std::array<int, 4> want_js{{5, 11, 2, 8}};
        const std::array<int, 4> want_ws{{11, 5, 8, 2}};
        bool sh_ok = true;
        for (int b = 0; b < 12; ++b) {
            const auto grp = static_cast<int>(*qizheng::earthly_branch_san_he_group(B(b)));
            auto val = [](std::optional<EarthlyBranch> o) { return o ? (int)*o : -1; };
            if (val(yima_branch(B(b))) != want_yima[grp] ||
                val(xianchi_branch(B(b))) != want_xc[grp] ||
                val(huagai_branch(B(b))) != want_hg[grp] ||
                val(jiangxing_branch(B(b))) != want_jx[grp] ||
                val(jiesha_branch(B(b))) != want_js[grp] ||
                val(wangshen_branch(B(b))) != want_ws[grp]) {
                sh_ok = false;
            }
            // 交叉验证：月德阳干 m（水壬/火丙/金庚/木甲）在 WuXingShared 下的长生冲=驿马、沐浴=咸池、墓=华盖、帝旺=将星、绝=劫煞、临官=亡神
            const auto m = yuede_stem(B(b)).value();
            using LL = qizheng::LongLifeStage;
            auto st_br = [&](LL stage) {
                return qizheng::stem_long_life_stage_branch(m, stage, qizheng::LongLifeRule::WuXingShared).value();
            };
            const auto cs_clash = qizheng::earthly_branch_clash_partner(st_br(LL::ChangSheng)).value();
            if (cs_clash != yima_branch(B(b)).value() ||
                st_br(LL::MuYu) != xianchi_branch(B(b)).value() ||
                st_br(LL::Mu) != huagai_branch(B(b)).value() ||
                st_br(LL::DiWang) != jiangxing_branch(B(b)).value() ||
                st_br(LL::Jue) != jiesha_branch(B(b)).value() ||
                st_br(LL::LinGuan) != wangshen_branch(B(b)).value()) {
                sh_ok = false;
            }
        }
        zcheck(sh_ok, "six SanHe shensha tables match and satisfy 6 stage/clash invariants across all 12 branches");

        // 5. 红鸾、天喜、孤辰、寡宿全 12 年支核对（子0…亥11）
        const std::array<int, 12> want_hl{{3, 2, 1, 0, 11, 10, 9, 8, 7, 6, 5, 4}};
        const std::array<int, 12> want_tx{{9, 8, 7, 6, 5, 4, 3, 2, 1, 0, 11, 10}};
        const std::array<int, 12> want_gc{{2, 2, 5, 5, 5, 8, 8, 8, 11, 11, 11, 2}};
        const std::array<int, 12> want_gs{{10, 10, 1, 1, 1, 4, 4, 4, 7, 7, 7, 10}};
        bool yr_ok = true;
        for (int b = 0; b < 12; ++b) {
            if (hongluan_branch(B(b)) != B(want_hl[b]) || tianxi_branch(B(b)) != B(want_tx[b]) ||
                guchen_branch(B(b)) != B(want_gc[b]) || guasu_branch(B(b)) != B(want_gs[b])) yr_ok = false;
        }
        zcheck(yr_ok && !hongluan_branch(B(12)), "HongLuan/TianXi/GuChen/GuaSu full 12-branch tables");

        // 6. 四柱汇总报告命中掩码：用《命理探源》例“甲子年 丙寅月 丁卯日 庚戌时”
        // 日干丁：文昌在酉(9)、禄在午(6)，四柱支子/寅/卯/戌均不含 → 命中 0；
        // 月支寅天德在丁（干），四柱天干有丁（日干）→ 命中日柱（kShenshaHitDay）；
        // 月支寅月德在丙（干），四柱天干有丙（月干）→ 命中月柱（kShenshaHitMonth）；
        // 年支子红鸾卯(3) → 日支卯命中（日柱）！子年天喜在酉(9) → 无命中；子年孤辰寅(2) → 月支寅命中！
        // 年支子（申子辰水局）驿马在寅 → 按年支起命中月支寅；若改按日支卯（亥卯未木局）起驿马在巳(5)，四支无巳 → 无命中！
        qizheng::FourPillars p{};
        p.year = {S(0), B(0)};    // 甲子
        p.month = {S(2), B(2)};   // 丙寅
        p.day = {S(3), B(3)};     // 丁卯
        p.hour = {S(6), B(10)};   // 庚戌
        const auto rep_y = qizheng::ziping_shensha_report(p);
        qizheng::ZipingShenshaOptions opt_d;
        opt_d.sanhe_ref_by_day_branch = true;
        const auto rep_d = qizheng::ziping_shensha_report(p, opt_d);
        zcheck(rep_y && rep_d &&
               rep_y->wenchang == B(9) && rep_y->wenchang_hits == 0 &&
               rep_y->lu_shen == B(6) && rep_y->lu_shen_hits == 0 &&
               rep_y->tiande.is_stem && rep_y->tiande.stem == S(3) && rep_y->tiande_hits == qizheng::kShenshaHitDay &&
               rep_y->yuede == S(2) && rep_y->yuede_hits == qizheng::kShenshaHitMonth &&
               rep_y->hongluan == B(3) && rep_y->hongluan_hits == qizheng::kShenshaHitDay &&
               rep_y->tianxi_hits == 0 &&
               rep_y->guchen == B(2) && rep_y->guchen_hits == qizheng::kShenshaHitMonth &&
               rep_y->sanhe_ref_branch == B(0) && rep_y->yima == B(2) && rep_y->yima_hits == qizheng::kShenshaHitMonth &&
               rep_d->sanhe_ref_branch == B(3) && rep_d->yima == B(5) && rep_d->yima_hits == 0 &&
               rep_d->year_ref_yima == B(2) && rep_d->day_ref_yima == B(5) &&
               qizheng::shensha_hit_labels(rep_y->tiande_hits) == "日" &&
               qizheng::shensha_hit_labels(0) == "无" &&
               !qizheng::ziping_shensha_report(p, qizheng::ZipingShenshaOptions{TianYiVariant(9)}).has_value() &&
               qizheng::ziping_shensha_report(p).has_value(),
               "ziping_shensha_report hit masks and year/day ref branch toggle");
    }

    // ADR-0585：天干通根与藏干透出测试（纯 Core，集合包含不变量与手工精确算例）
    {
        auto rcheck = [&failures](bool ok, const char* what) {
            if (!ok) {
                std::fprintf(stderr, "stem roots test failed: %s\n", what);
                ++failures;
            }
        };
        auto B = [](int v) { return static_cast<EarthlyBranch>(v); };
        auto S = [](int v) { return static_cast<HeavenlyStem>(v); };

        // 1. 全部 10 干 × 12 支（120 组合）：逻辑包含定理 exact ⊆ same 且 main_qi ⊆ same；
        //    matching_hidden_stems 非空 ⟺ same_wuxing_root；无藏干属于该五行（如木干在申酉）时全部根为 false
        bool inv_ok = true;
        for (int s = 0; s < 10; ++s) {
            qizheng::WuXing sw = qizheng::WuXing::Wood;
            if (!qizheng::heavenly_stem_wuxing(S(s), sw)) inv_ok = false;
            for (int b = 0; b < 12; ++b) {
                const auto st = qizheng::stem_root_in_branch(S(s), B(b));
                if (!st) { inv_ok = false; continue; }
                if (st->exact_stem_root && !st->same_wuxing_root) inv_ok = false;
                if (st->main_qi_root && !st->same_wuxing_root) inv_ok = false;
                if (st->matching_hidden_stems.empty() != !st->same_wuxing_root) inv_ok = false;
                // 独立重算藏干五行包含验证 same_wuxing_root 与 matching 列表
                const auto hid = qizheng::earthly_branch_hidden_stems(B(b));
                std::size_t cnt = 0;
                bool ex = false, mq = false;
                for (std::size_t i = 0; i < hid.size(); ++i) {
                    qizheng::WuXing hw = qizheng::WuXing::Wood;
                    if (!qizheng::heavenly_stem_wuxing(hid[i], hw)) inv_ok = false;
                    if (hw == sw) { ++cnt; if (i == 0) mq = true; }
                    if (hid[i] == S(s)) ex = true;
                }
                if (st->same_wuxing_root != (cnt > 0) || st->matching_hidden_stems.size() != cnt ||
                    st->exact_stem_root != ex || st->main_qi_root != mq) inv_ok = false;
            }
        }
        rcheck(inv_ok, "all 120 stem/branch combinations satisfy subset and independent recount invariants");

        // 2. 《子平真诠》明文判例：“乙逢戌不作此论，以戌中无藏木也” vs “乙逢辰为余气/藏乙根”
        const auto yi_xu = qizheng::stem_root_in_branch(qizheng::HeavenlyStem::Yi, B(10));  // 乙在戌
        const auto yi_chen = qizheng::stem_root_in_branch(qizheng::HeavenlyStem::Yi, B(4));  // 乙在辰
        const auto ding_chou = qizheng::stem_root_in_branch(qizheng::HeavenlyStem::Ding, B(1)); // 丁在丑（丑藏己辛癸无火）
        const auto jia_hai = qizheng::stem_root_in_branch(qizheng::HeavenlyStem::Jia, B(11));   // 甲在亥（亥藏壬甲，本气壬非木）
        const auto jia_mao = qizheng::stem_root_in_branch(qizheng::HeavenlyStem::Jia, B(3));    // 甲在卯（卯藏乙）
        rcheck(yi_xu && !yi_xu->same_wuxing_root && !yi_xu->exact_stem_root && !yi_xu->main_qi_root &&
               yi_chen && yi_chen->same_wuxing_root && yi_chen->exact_stem_root && !yi_chen->main_qi_root &&
               ding_chou && !ding_chou->same_wuxing_root &&
               jia_hai && jia_hai->exact_stem_root && jia_hai->same_wuxing_root && !jia_hai->main_qi_root &&
               jia_mao && !jia_mao->exact_stem_root && jia_mao->main_qi_root && jia_mao->same_wuxing_root &&
               jia_mao->matching_hidden_stems.size() == 1 && jia_mao->matching_hidden_stems[0] == S(1),
               "Zi-ping Zhen-quan explicit root examples (Yi-Xu no wood, Yi-Chen, Jia-Hai, Jia-Mao)");
        rcheck(!qizheng::stem_root_in_branch(S(10), B(0)).has_value() &&
               !qizheng::stem_root_in_branch(S(0), B(12)).has_value() &&
               qizheng::stem_root_in_branch(S(10), B(0)).error().rfind("stem roots: ", 0) == 0,
               "stem_root_in_branch invalid input error prefix");

        // 3. 构造多柱重复天干的地支透出精确掩码：
        //    年柱 甲寅(0,2)、月柱 丙寅(2,2)、日柱 乙卯(1,3)、时柱 甲午(0,6)
        //    - 年支寅藏干 {甲(0), 丙(2), 戊(4)}（寅藏干首项本气为甲）：
        //      甲在年干和时干出现 → exposed_mask = bit0|bit3 = 1|8 = 9；排除本柱（年柱自身）→ other_mask = 8（时柱）；
        //      丙在月干出现 → exposed_mask = bit1 = 2；排除本柱（年柱非丙，本就不含 bit0）→ other_mask = 2；
        //      戊不在四柱天干 {甲,丙,乙,甲} 中 → exposed=false, 掩码均为 0。
        //    - 月支寅藏甲：甲在年/时干 → exposed_mask = 9；排除本柱（月柱天干为丙非甲）→ other_mask 仍为 9（本柱位 bit1 本来就不在 9 里！
        //      注意掩码位含义是“柱位”，排除第 b 位是清除掩码的第 b 位：若月干本身是甲才会清除 bit1，此处月干为丙所以第 1 位本来就 0，结果不变！）
        //    - 为同时检验“本柱天干清除 bit_b”分支，另设一个四柱让月干也是甲：年甲寅、月甲寅、日乙卯、时甲午 → 月支藏甲 exposed_mask 应含 bit0|bit1|bit3 = 11，other_mask = 11 & ~2 = 9！
        {
            qizheng::FourPillars p{};
            p.year = {S(0), B(2)};    // 甲寅
            p.month = {S(0), B(2)};   // 甲寅（月干也为甲，检验本柱清除分支）
            p.day = {S(1), B(3)};     // 乙卯
            p.hour = {S(0), B(6)};    // 甲午
            const auto rep = qizheng::four_pillars_roots_and_exposure(p);
            bool ex_ok = rep.has_value() && rep->day_master == S(1);
            if (rep) {
                const auto& year_br = rep->branches[0];
                const auto& month_br = rep->branches[1];
                if (year_br.items.size() != 3 || month_br.items.size() != 3) ex_ok = false;
                else {
                    // 年支寅藏甲：四柱天干全有甲（年甲、月甲、时甲三位！）→ 甲只出现在年、月、时干，日干是乙！
                    // 掩码应为 bit0|bit1|bit3 = 1 + 2 + 8 = 11；排除年柱自身 bit0 后 = 10（bit1 月 + bit3 时）。
                    const auto& y_jia = year_br.items[0];
                    if (y_jia.stem != S(0) || !y_jia.is_main_qi || y_jia.exposed_mask != 11u ||
                        y_jia.other_pillars_exposed_mask != 10u || !y_jia.exposed) ex_ok = false;
                    // 月支寅藏甲：排除月柱自身 bit1 → 保留 bit0（年甲）与 bit3（时甲）= 9！
                    const auto& m_jia = month_br.items[0];
                    if (m_jia.exposed_mask != 11u || m_jia.other_pillars_exposed_mask != 9u) ex_ok = false;
                    // 年支寅藏丙（索引 1）：丙在四柱天干中不存在（天干为甲甲乙? 实际是 甲、甲、乙、甲 无丙！）→ 透出为假！
                    if (year_br.items[1].stem != S(2) || year_br.items[1].exposed ||
                        year_br.items[1].exposed_mask != 0u || year_br.items[1].other_pillars_exposed_mask != 0u) ex_ok = false;
                    // 十神交叉验证：日主为乙木(1)，甲为劫财（BiJian=0 为比肩，甲对乙异阴阳为劫财 JieCai=1）：
                    // 日主乙木阴，甲阳木 → 同我异阴阳为劫财 `JieCai`（ten_god_for_stems 校验）
                    if (y_jia.ten_god != qizheng::ten_god_for_stems(S(1), S(0)).value_or(qizheng::TenGod(99))) ex_ok = false;
                }
                // 天干通根汇总：年干甲(0)对四支 寅、寅、卯、午：寅藏甲（本干根 true）、卯藏乙（本气同五行，非本干）、午藏丁己（无木）
                // 故年干甲 exact_root_mask = bit0|bit1 = 3，main_qi_root_mask = bit0|bit1|bit2 = 7，same_wuxing_root_mask = 7
                const auto& r0 = rep->stems[0];
                if (r0.exact_root_mask != 3u || r0.main_qi_root_mask != 7u || r0.same_wuxing_root_mask != 7u) ex_ok = false;
            }
            rcheck(ex_ok, "multi-pillar exposed masks, self-pillar exclusion and stem root masks exact match");

            qizheng::FourPillars badp = p;
            badp.month.branch = B(12);
            const auto badrep = qizheng::four_pillars_roots_and_exposure(badp);
            rcheck(!badrep && badrep.error().rfind("stem roots: ", 0) == 0, "report rejects invalid pillar with stem roots: prefix");
        }
    }

    if (failures != 0) {
        std::fprintf(stderr, "%d four-pillar test(s) failed\n", failures);
        return 1;
    }
    std::puts("four-pillar tests passed");
    return 0;
}
