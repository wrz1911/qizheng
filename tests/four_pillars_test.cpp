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

    if (failures != 0) {
        std::fprintf(stderr, "%d four-pillar test(s) failed\n", failures);
        return 1;
    }
    std::puts("four-pillar tests passed");
    return 0;
}
