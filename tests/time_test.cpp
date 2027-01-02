#include <chrono>
#include <cmath>
#include <set>
#include <cstdio>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <utility>
#include <vector>

#include "qizheng/iana_time.hpp"
#include "qizheng/local_time.hpp"
#include "qizheng/time.hpp"

namespace {

struct ExpectedUtc {
    const char* label;
    qizheng::CivilDateTime civil;
    double tt_jd;
    double tdb_jd;
};

// Skyfield 1.55 reference, UTC with the standard leap-second table.
constexpr ExpectedUtc kUtcReference[] = {
    {"1972 epoch", {1972, 1, 1, 0, 0, 0.0},
     2441317.5004882407, 2441317.50048824},
    {"1972 leap second", {1972, 6, 30, 23, 59, 60.0},
     2441499.5004882407, 2441499.5004882417},
    {"1972 July offset", {1972, 7, 1, 0, 0, 0.0},
     2441499.5004998147, 2441499.5004998157},
    {"J2000", {2000, 1, 1, 12, 0, 0.0},
     2451545.0007428704, 2451545.0007428695},
    {"2016 leap second", {2016, 12, 31, 23, 59, 60.0},
     2457754.500789167, 2457754.500789166},
    {"2017 January", {2017, 1, 1, 0, 0, 0.0},
     2457754.500800741, 2457754.5008007404},
    {"2025", {2025, 8, 1, 12, 0, 0.0},
     2460889.000800741, 2460889.0008007325},
    {"2025 fractional", {2025, 8, 1, 12, 0, 0.5},
     2460889.0008065277, 2460889.0008065193},
};

struct ExpectedUt1 {
    const char* label;
    qizheng::CivilDateTime civil;
    double tt_jd;
};

// UT1 reference comments record the Delta T oracle. Skyfield 1.55 uses the
// S15.2020 table (about 656 s at 1312), while this project follows GoodStar's
// qizheng-data table (NASA polynomial through 1973, USNO values from 1974).
// The 2000 and 2025 values below are Skyfield references; they agree with the
// GoodStar interpolation to much better than 0.1 s.
constexpr ExpectedUt1 kUt1Reference[] = {
    // NASA polynomial, 468.2262 s at 1312.0; TT=2200266.0+DeltaT/86400.
    {"1312 Julian date", {1312, 1, 1, 12, 0, 0.0},
     2200266.0054192846},
    // Skyfield 1.55 (S15.2020): 63.82894366979599 s.
    {"J2000", {2000, 1, 1, 12, 0, 0.0},
     2451545.000738761},
    // Skyfield 1.55 (S15.2020): 69.12157237529755 s.
    {"2025", {2025, 8, 1, 12, 0, 0.0},
     2460889.000800018},
};

struct ExpectedUtcUt1 {
    const char* label;
    qizheng::CivilDateTime civil;
    double ut1_jd;
};

// GoodStar Delta T table evaluated at UT1; independent calculation recorded
// for the UTC-to-UT1 model. The annual table is not IERS DUT1/EOP data.
constexpr ExpectedUtcUt1 kUtcUt1Reference[] = {
    {"J2000", {2000, 1, 1, 12, 0, 0.0}, 2451545.0000041095},
    {"2025", {2025, 8, 1, 12, 0, 0.0}, 2460889.0000007767},
    {"2016 leap second", {2016, 12, 31, 23, 59, 60.0},
     2457754.49999527},
};

bool near(double actual, double expected, double tolerance) {
    return std::abs(actual - expected) <= tolerance;
}

int expect_error(const char* label,
                 const std::expected<double, std::string>& result) {
    if (result) {
        std::fprintf(stderr, "%s: expected an error, got %.17g\n",
                     label, *result);
        return 1;
    }
    return 0;
}

}  // namespace

int main() {
    int failures = 0;

    for (const auto& expected : kUtcReference) {
        const auto tt =
            qizheng::tt_jd_from_civil(expected.civil,
                                      qizheng::CivilTimeBasis::Utc);
        const auto tdb =
            qizheng::tdb_jd_from_civil(expected.civil,
                                       qizheng::CivilTimeBasis::Utc);
        if (!tt || !tdb) {
            std::fprintf(stderr, "%s: %s\n", expected.label,
                         !tt ? tt.error().c_str() : tdb.error().c_str());
            ++failures;
            continue;
        }
        if (!near(*tt, expected.tt_jd, 5e-10)) {
            std::fprintf(stderr,
                         "%s TT mismatch: got %.17g, expected %.17g\n",
                         expected.label, *tt, expected.tt_jd);
            ++failures;
        }
        if (!near(*tdb, expected.tdb_jd, 5e-10)) {
            std::fprintf(stderr,
                         "%s TDB mismatch: got %.17g, expected %.17g\n",
                         expected.label, *tdb, expected.tdb_jd);
            ++failures;
        }
    }

    for (const auto& expected : kUt1Reference) {
        const auto tt =
            qizheng::tt_jd_from_civil(expected.civil,
                                      qizheng::CivilTimeBasis::Ut1);
        if (!tt) {
            std::fprintf(stderr, "%s: %s\n", expected.label,
                         tt.error().c_str());
            ++failures;
            continue;
        }
        constexpr double tolerance_seconds = 0.1;
        if (!near(*tt, expected.tt_jd,
                  tolerance_seconds / 86400.0)) {
            std::fprintf(stderr,
                         "%s TT mismatch: got %.17g, expected %.17g "
                         "(tolerance %.2f s)\n",
                         expected.label, *tt, expected.tt_jd,
                         tolerance_seconds);
            ++failures;
        }
    }

    for (const auto& expected : kUtcUt1Reference) {
        const auto ut1 = qizheng::ut1_jd_from_civil(
            expected.civil, qizheng::CivilTimeBasis::Utc);
        if (!ut1) {
            std::fprintf(stderr, "%s: %s\n", expected.label,
                         ut1.error().c_str());
            ++failures;
            continue;
        }
        if (!near(*ut1, expected.ut1_jd, 5e-10)) {
            std::fprintf(stderr,
                         "%s UT1 mismatch: got %.17g, expected %.17g\n",
                         expected.label, *ut1, expected.ut1_jd);
            ++failures;
        }
    }
    const auto ut1_j2000 = qizheng::ut1_jd_from_civil(
        {2000, 1, 1, 12, 0, 0.0}, qizheng::CivilTimeBasis::Ut1);
    const auto ut1_2025 = qizheng::ut1_jd_from_civil(
        {2025, 8, 1, 12, 0, 0.0}, qizheng::CivilTimeBasis::Ut1);
    if (!ut1_j2000 || !ut1_2025 ||
        !near(*ut1_j2000, 2451545.0, 5e-10) ||
        !near(*ut1_2025, 2460889.0, 5e-10)) {
        std::puts("UT1 civil passthrough mismatch");
        ++failures;
    }

    // Proleptic Gregorian dates before the reform are not accepted; this is
    // the Julian/Gregorian calendar gap.
    if (qizheng::tt_jd_from_civil(
            {1582, 10, 10, 12, 0, 0.0},
            qizheng::CivilTimeBasis::Ut1)) {
        std::puts("expected 1582-10-10 to be rejected");
        ++failures;
    }
    if (!qizheng::tt_jd_from_civil(
            {1582, 10, 15, 12, 0, 0.0},
            qizheng::CivilTimeBasis::Ut1)) {
        std::puts("expected 1582-10-15 to be accepted");
        ++failures;
    }

    failures += expect_error(
        "UTC before 1972",
        qizheng::tt_jd_from_civil(
            {1312, 1, 1, 12, 0, 0.0},
            qizheng::CivilTimeBasis::Utc));
    failures += expect_error(
        "UT1 before 1972 from UTC",
        qizheng::ut1_jd_from_civil(
            {1312, 1, 1, 12, 0, 0.0},
            qizheng::CivilTimeBasis::Utc));
    failures += expect_error(
        "UT1 leap second",
        qizheng::tt_jd_from_civil(
            {2000, 1, 1, 12, 0, 60.0},
            qizheng::CivilTimeBasis::Ut1));
    failures += expect_error(
        "UT1 leap second for UT1 JD",
        qizheng::ut1_jd_from_civil(
            {2000, 1, 1, 12, 0, 60.0},
            qizheng::CivilTimeBasis::Ut1));
    failures += expect_error(
        "leap second at noon",
        qizheng::tt_jd_from_civil(
            {2016, 12, 31, 12, 0, 60.0},
            qizheng::CivilTimeBasis::Utc));
    failures += expect_error(
        "leap second on a normal day",
        qizheng::tt_jd_from_civil(
            {2016, 12, 30, 23, 59, 60.0},
            qizheng::CivilTimeBasis::Utc));
    failures += expect_error(
        "invalid month",
        qizheng::tt_jd_from_civil(
            {2025, 13, 1, 0, 0, 0.0},
            qizheng::CivilTimeBasis::Ut1));

    const auto j2000_tt = qizheng::tt_jd_from_tdb(2451545.0007428695);
    const auto y2025_tt = qizheng::tt_jd_from_tdb(2460889.0008007325);
    if (!j2000_tt || !near(*j2000_tt, 2451545.0007428704, 5e-10) ||
        !y2025_tt || !near(*y2025_tt, 2460889.000800741, 5e-10) ||
        qizheng::tt_jd_from_tdb(std::nan(""))) {
        std::puts("TDB-to-TT inverse mismatch");
        ++failures;
    }

    for (const auto& expected : kUtcReference) {
        const auto utc = qizheng::ut1_jd_from_civil(
            expected.civil, qizheng::CivilTimeBasis::Utc);
        const auto from_tdb =
            qizheng::ut1_jd_from_tdb(expected.tdb_jd);
        if (!utc || !from_tdb ||
            !near(*from_tdb, *utc, 2e-9)) {
            std::fprintf(stderr,
                         "%s TDB-to-UT1 mismatch: got %.17g, expected "
                         "%.17g\n",
                         expected.label,
                         from_tdb ? *from_tdb : 0.0,
                         utc ? *utc : 0.0);
            ++failures;
        }
    }
    if (qizheng::ut1_jd_from_tdb(std::nan(""))) {
        std::puts("expected non-finite TDB-to-UT1 to fail");
        ++failures;
    }

    for (const auto& expected : kUtcReference) {
        const auto ut1 = qizheng::ut1_jd_from_civil(
            expected.civil, qizheng::CivilTimeBasis::Utc);
        const auto tt = ut1
                            ? qizheng::tt_jd_from_ut1(*ut1)
                            : std::expected<double, std::string>{
                                  std::unexpected(ut1.error())};
        const auto tdb = ut1
                             ? qizheng::tdb_jd_from_ut1(*ut1)
                             : std::expected<double, std::string>{
                                   std::unexpected(ut1.error())};
        if (!ut1 || !tt || !tdb ||
            !near(*tt, expected.tt_jd, 2e-9) ||
            !near(*tdb, expected.tdb_jd, 2e-9)) {
            std::fprintf(
                stderr,
                "%s UT1-to-TT/TDB mismatch: got %.17g/%.17g, expected "
                "%.17g/%.17g\n",
                expected.label, tt ? *tt : 0.0,
                tdb ? *tdb : 0.0, expected.tt_jd,
                expected.tdb_jd);
            ++failures;
        }
    }
    for (const auto& expected : kUt1Reference) {
        const auto ut1 = qizheng::ut1_jd_from_civil(
            expected.civil, qizheng::CivilTimeBasis::Ut1);
        const auto tt = ut1
                            ? qizheng::tt_jd_from_ut1(*ut1)
                            : std::expected<double, std::string>{
                                  std::unexpected(ut1.error())};
        constexpr double tolerance_seconds = 0.1;
        if (!ut1 || !tt ||
            !near(*tt, expected.tt_jd,
                  tolerance_seconds / 86400.0)) {
            std::fprintf(
                stderr,
                "%s UT1-to-TT reference mismatch: got %.17g, "
                "expected %.17g\n",
                expected.label, tt ? *tt : 0.0,
                expected.tt_jd);
            ++failures;
        }
    }
    failures += expect_error(
        "non-finite UT1 to TT", qizheng::tt_jd_from_ut1(std::nan("")));
    failures += expect_error(
        "non-finite UT1 to TDB",
        qizheng::tdb_jd_from_ut1(INFINITY));
    failures += expect_error(
        "out-of-range UT1 to TT", qizheng::tt_jd_from_ut1(0.0));
    failures += expect_error(
        "out-of-range UT1 to TDB", qizheng::tdb_jd_from_ut1(0.0));

    const auto ut1_civil_2025 = qizheng::civil_from_ut1_jd(2460889.0);
    const auto ut1_civil_2000 = qizheng::civil_from_ut1_jd(2451545.0);
    if (!ut1_civil_2025 || !ut1_civil_2000 ||
        ut1_civil_2025->year != 2025 || ut1_civil_2025->month != 8 ||
        ut1_civil_2025->day != 1 || ut1_civil_2025->hour != 12 ||
        ut1_civil_2025->minute != 0 ||
        !near(ut1_civil_2025->second, 0.0, 1e-12) ||
        ut1_civil_2000->year != 2000 || ut1_civil_2000->month != 1 ||
        ut1_civil_2000->day != 1 || ut1_civil_2000->hour != 12 ||
        ut1_civil_2000->minute != 0 ||
        !near(ut1_civil_2000->second, 0.0, 1e-12) ||
        qizheng::civil_from_ut1_jd(std::nan(""))) {
        std::puts("UT1-JD-to-civil mismatch");
        ++failures;
    }
    for (const auto& expected : kUt1Reference) {
        const auto jd = qizheng::ut1_jd_from_civil(
            expected.civil, qizheng::CivilTimeBasis::Ut1);
        const auto civil = jd ? qizheng::civil_from_ut1_jd(*jd)
                              : std::expected<qizheng::CivilDateTime,
                                              std::string>{
                                    std::unexpected(jd.error())};
        if (!jd || !civil || civil->year != expected.civil.year ||
            civil->month != expected.civil.month ||
            civil->day != expected.civil.day ||
            civil->hour != expected.civil.hour ||
            civil->minute != expected.civil.minute ||
            !near(civil->second, expected.civil.second, 1.5)) {
            std::fprintf(stderr, "%s UT1 civil round-trip mismatch\n",
                         expected.label);
            ++failures;
        }
    }


    {
        using qizheng::CivilDateTime;
        using qizheng::LocalTimeAmbiguity;
        using qizheng::LocalTimeConversion;
        using qizheng::LocalTimeGap;
        using qizheng::LocalTimeOptions;
        using qizheng::LocalTimeRule;

        const auto same_civil = [](const CivilDateTime& first,
                                   const CivilDateTime& second) {
            return first.year == second.year &&
                   first.month == second.month &&
                   first.day == second.day &&
                   first.hour == second.hour &&
                   first.minute == second.minute &&
                   near(first.second, second.second, 1e-9);
        };
        const auto expect_local_error =
            [](const char* label,
               const std::expected<LocalTimeConversion,
                                   std::string>& result) {
                if (result) {
                    std::fprintf(
                        stderr,
                        "%s: expected an error\n", label);
                    return 1;
                }
                return 0;
            };
        const auto expect_conversion =
            [&](const char* label,
                const std::expected<LocalTimeConversion,
                                    std::string>& result,
                const CivilDateTime& local,
                const CivilDateTime& utc, int offset_minutes,
                bool daylight_saving) {
                if (!result ||
                    !same_civil(result->local, local) ||
                    !same_civil(result->utc, utc) ||
                    result->offset_minutes != offset_minutes ||
                    result->daylight_saving !=
                        daylight_saving) {
                    std::fprintf(
                        stderr,
                        "%s: conversion mismatch\n", label);
                    return 1;
                }
                return 0;
            };

        LocalTimeRule fixed{};
        fixed.standard_offset_minutes = 330;
        const CivilDateTime fixed_local{
            2024, 6, 15, 12, 30, 15.5};
        const CivilDateTime fixed_utc{
            2024, 6, 15, 7, 0, 15.5};
        failures += expect_conversion(
            "local fixed offset",
            qizheng::local_time_to_utc(fixed_local, fixed),
            fixed_local, fixed_utc, 330, false);
        failures += expect_conversion(
            "utc fixed offset",
            qizheng::utc_to_local_time(fixed_utc, fixed),
            fixed_local, fixed_utc, 330, false);
        failures += expect_conversion(
            "local fixed cross day",
            qizheng::local_time_to_utc(
                CivilDateTime{2024, 1, 1, 2, 0, 0.0}, fixed),
            CivilDateTime{2024, 1, 1, 2, 0, 0.0},
            CivilDateTime{2023, 12, 31, 20, 30, 0.0}, 330,
            false);
        LocalTimeRule zero{};
        failures += expect_conversion(
            "local 1582 first gregorian day",
            qizheng::local_time_to_utc(
                CivilDateTime{1582, 10, 15, 0, 0, 0.0}, zero),
            CivilDateTime{1582, 10, 15, 0, 0, 0.0},
            CivilDateTime{1582, 10, 15, 0, 0, 0.0}, 0,
            false);
        failures += expect_conversion(
            "local 1582 last julian day",
            qizheng::local_time_to_utc(
                CivilDateTime{1582, 10, 4, 23, 59, 59.0},
                zero),
            CivilDateTime{1582, 10, 4, 23, 59, 59.0},
            CivilDateTime{1582, 10, 4, 23, 59, 59.0}, 0,
            false);

        LocalTimeRule us{};
        us.standard_offset_minutes = -300;
        us.daylight_saving = true;
        us.daylight_offset_minutes = -240;
        us.daylight_start = {3, 2, 0, 120};
        us.daylight_end = {11, 1, 0, 120};
        failures += expect_conversion(
            "us before spring",
            qizheng::local_time_to_utc(
                CivilDateTime{2024, 3, 10, 1, 59, 0.0}, us),
            CivilDateTime{2024, 3, 10, 1, 59, 0.0},
            CivilDateTime{2024, 3, 10, 6, 59, 0.0}, -300,
            false);
        failures += expect_local_error(
            "us gap reject",
            qizheng::local_time_to_utc(
                CivilDateTime{2024, 3, 10, 2, 30, 0.0}, us));
        LocalTimeOptions gap_options{};
        gap_options.gap = LocalTimeGap::ShiftForward;
        failures += expect_conversion(
            "us gap shift",
            qizheng::local_time_to_utc(
                CivilDateTime{2024, 3, 10, 2, 30, 0.0}, us,
                gap_options),
            CivilDateTime{2024, 3, 10, 3, 30, 0.0},
            CivilDateTime{2024, 3, 10, 7, 30, 0.0}, -240,
            true);
        failures += expect_conversion(
            "us after spring",
            qizheng::local_time_to_utc(
                CivilDateTime{2024, 3, 10, 3, 0, 0.0}, us),
            CivilDateTime{2024, 3, 10, 3, 0, 0.0},
            CivilDateTime{2024, 3, 10, 7, 0, 0.0}, -240,
            true);
        failures += expect_local_error(
            "us repeated reject",
            qizheng::local_time_to_utc(
                CivilDateTime{2024, 11, 3, 1, 30, 0.0}, us));
        LocalTimeOptions earlier{};
        earlier.ambiguity = LocalTimeAmbiguity::Earlier;
        failures += expect_conversion(
            "us repeated earlier",
            qizheng::local_time_to_utc(
                CivilDateTime{2024, 11, 3, 1, 30, 0.0}, us,
                earlier),
            CivilDateTime{2024, 11, 3, 1, 30, 0.0},
            CivilDateTime{2024, 11, 3, 5, 30, 0.0}, -240,
            true);
        LocalTimeOptions later{};
        later.ambiguity = LocalTimeAmbiguity::Later;
        failures += expect_conversion(
            "us repeated later",
            qizheng::local_time_to_utc(
                CivilDateTime{2024, 11, 3, 1, 30, 0.0}, us,
                later),
            CivilDateTime{2024, 11, 3, 1, 30, 0.0},
            CivilDateTime{2024, 11, 3, 6, 30, 0.0}, -300,
            false);
        failures += expect_conversion(
            "us after fall",
            qizheng::local_time_to_utc(
                CivilDateTime{2024, 11, 3, 2, 0, 0.0}, us),
            CivilDateTime{2024, 11, 3, 2, 0, 0.0},
            CivilDateTime{2024, 11, 3, 7, 0, 0.0}, -300,
            false);
        failures += expect_conversion(
            "us utc before spring",
            qizheng::utc_to_local_time(
                CivilDateTime{2024, 3, 10, 6, 59, 0.0}, us),
            CivilDateTime{2024, 3, 10, 1, 59, 0.0},
            CivilDateTime{2024, 3, 10, 6, 59, 0.0}, -300,
            false);
        failures += expect_conversion(
            "us utc after spring",
            qizheng::utc_to_local_time(
                CivilDateTime{2024, 3, 10, 7, 0, 0.0}, us),
            CivilDateTime{2024, 3, 10, 3, 0, 0.0},
            CivilDateTime{2024, 3, 10, 7, 0, 0.0}, -240,
            true);
        failures += expect_conversion(
            "us utc fall first",
            qizheng::utc_to_local_time(
                CivilDateTime{2024, 11, 3, 5, 30, 0.0}, us),
            CivilDateTime{2024, 11, 3, 1, 30, 0.0},
            CivilDateTime{2024, 11, 3, 5, 30, 0.0}, -240,
            true);
        failures += expect_conversion(
            "us utc fall second",
            qizheng::utc_to_local_time(
                CivilDateTime{2024, 11, 3, 6, 30, 0.0}, us),
            CivilDateTime{2024, 11, 3, 1, 30, 0.0},
            CivilDateTime{2024, 11, 3, 6, 30, 0.0}, -300,
            false);

        LocalTimeRule au{};
        au.standard_offset_minutes = 600;
        au.daylight_saving = true;
        au.daylight_offset_minutes = 660;
        au.daylight_start = {10, 1, 0, 120};
        au.daylight_end = {4, 1, 0, 180};
        failures += expect_conversion(
            "au summer local",
            qizheng::local_time_to_utc(
                CivilDateTime{2024, 1, 15, 12, 0, 0.0}, au),
            CivilDateTime{2024, 1, 15, 12, 0, 0.0},
            CivilDateTime{2024, 1, 15, 1, 0, 0.0}, 660,
            true);
        failures += expect_conversion(
            "au summer utc",
            qizheng::utc_to_local_time(
                CivilDateTime{2024, 1, 15, 12, 0, 0.0}, au),
            CivilDateTime{2024, 1, 15, 23, 0, 0.0},
            CivilDateTime{2024, 1, 15, 12, 0, 0.0}, 660,
            true);
        failures += expect_local_error(
            "au fall repeated reject",
            qizheng::local_time_to_utc(
                CivilDateTime{2024, 4, 7, 2, 30, 0.0}, au));
        failures += expect_conversion(
            "au fall earlier",
            qizheng::local_time_to_utc(
                CivilDateTime{2024, 4, 7, 2, 30, 0.0}, au,
                earlier),
            CivilDateTime{2024, 4, 7, 2, 30, 0.0},
            CivilDateTime{2024, 4, 6, 15, 30, 0.0}, 660,
            true);
        failures += expect_conversion(
            "au fall later",
            qizheng::local_time_to_utc(
                CivilDateTime{2024, 4, 7, 2, 30, 0.0}, au,
                later),
            CivilDateTime{2024, 4, 7, 2, 30, 0.0},
            CivilDateTime{2024, 4, 6, 16, 30, 0.0}, 600,
            false);
        failures += expect_conversion(
            "au after fall",
            qizheng::local_time_to_utc(
                CivilDateTime{2024, 4, 7, 3, 0, 0.0}, au),
            CivilDateTime{2024, 4, 7, 3, 0, 0.0},
            CivilDateTime{2024, 4, 6, 17, 0, 0.0}, 600,
            false);
        failures += expect_conversion(
            "au utc before fall",
            qizheng::utc_to_local_time(
                CivilDateTime{2024, 4, 6, 15, 30, 0.0}, au),
            CivilDateTime{2024, 4, 7, 2, 30, 0.0},
            CivilDateTime{2024, 4, 6, 15, 30, 0.0}, 660,
            true);
        failures += expect_conversion(
            "au utc after fall",
            qizheng::utc_to_local_time(
                CivilDateTime{2024, 4, 6, 16, 30, 0.0}, au),
            CivilDateTime{2024, 4, 7, 2, 30, 0.0},
            CivilDateTime{2024, 4, 6, 16, 30, 0.0}, 600,
            false);
        failures += expect_local_error(
            "au spring gap reject",
            qizheng::local_time_to_utc(
                CivilDateTime{2024, 10, 6, 2, 30, 0.0}, au));
        failures += expect_conversion(
            "au spring gap shift",
            qizheng::local_time_to_utc(
                CivilDateTime{2024, 10, 6, 2, 30, 0.0}, au,
                gap_options),
            CivilDateTime{2024, 10, 6, 3, 30, 0.0},
            CivilDateTime{2024, 10, 5, 16, 30, 0.0}, 660,
            true);
        failures += expect_conversion(
            "au utc spring",
            qizheng::utc_to_local_time(
                CivilDateTime{2024, 10, 5, 16, 0, 0.0}, au),
            CivilDateTime{2024, 10, 6, 3, 0, 0.0},
            CivilDateTime{2024, 10, 5, 16, 0, 0.0}, 660,
            true);

        LocalTimeRule bad = fixed;
        bad.standard_offset_minutes = 841;
        failures += expect_local_error(
            "rule offset upper",
            qizheng::local_time_to_utc(fixed_local, bad));
        bad = fixed;
        bad.standard_offset_minutes = -721;
        failures += expect_local_error(
            "rule offset lower",
            qizheng::local_time_to_utc(fixed_local, bad));
        bad = us;
        bad.daylight_offset_minutes = -300;
        failures += expect_local_error(
            "rule daylight not greater",
            qizheng::local_time_to_utc(fixed_local, bad));
        bad = us;
        bad.daylight_start.week = 6;
        failures += expect_local_error(
            "rule week",
            qizheng::local_time_to_utc(fixed_local, bad));
        bad = us;
        bad.daylight_start.weekday = 7;
        failures += expect_local_error(
            "rule weekday",
            qizheng::local_time_to_utc(fixed_local, bad));
        bad = us;
        bad.daylight_end.minute_of_day = 1440;
        failures += expect_local_error(
            "rule minute",
            qizheng::local_time_to_utc(fixed_local, bad));
        bad = us;
        bad.daylight_end = bad.daylight_start;
        failures += expect_local_error(
            "rule same switch",
            qizheng::local_time_to_utc(fixed_local, bad));
        failures += expect_local_error(
            "invalid february day",
            qizheng::local_time_to_utc(
                CivilDateTime{2024, 2, 30, 0, 0, 0.0}, fixed));
        failures += expect_local_error(
            "invalid gregorian gap",
            qizheng::local_time_to_utc(
                CivilDateTime{1582, 10, 10, 0, 0, 0.0}, fixed));
        failures += expect_local_error(
            "invalid leap second",
            qizheng::local_time_to_utc(
                CivilDateTime{2024, 1, 1, 0, 0, 60.0}, fixed));
        failures += expect_local_error(
            "invalid year zero",
            qizheng::local_time_to_utc(
                CivilDateTime{0, 1, 1, 0, 0, 0.0}, fixed));
        LocalTimeRule west{};
        west.standard_offset_minutes = -720;
        failures += expect_local_error(
            "conversion beyond year 3000",
            qizheng::local_time_to_utc(
                CivilDateTime{3000, 12, 31, 23, 0, 0.0},
                west));
        LocalTimeRule east{};
        east.standard_offset_minutes = 840;
        failures += expect_local_error(
            "conversion before year 1",
            qizheng::local_time_to_utc(
                CivilDateTime{1, 1, 1, 0, 0, 0.0}, east));
        failures += expect_local_error(
            "utc invalid second",
            qizheng::utc_to_local_time(
                CivilDateTime{2024, 1, 1, 0, 0, 60.0}, fixed));
    }


    {
        using qizheng::CivilDateTime;
        using qizheng::IanaTimeConversion;
        using qizheng::IanaTimeZone;
        using qizheng::LocalTimeAmbiguity;
        using qizheng::LocalTimeGap;
        using qizheng::LocalTimeOptions;

        const auto same_civil =
            [](const CivilDateTime& first,
               const CivilDateTime& second) {
                return first.year == second.year &&
                       first.month == second.month &&
                       first.day == second.day &&
                       first.hour == second.hour &&
                       first.minute == second.minute &&
                       std::abs(first.second - second.second) <
                           1e-9;
            };
        const auto put_u32 = [](std::vector<unsigned char>& out,
                                std::uint32_t value) {
            out.push_back(
                static_cast<unsigned char>((value >> 24) & 0xFF));
            out.push_back(
                static_cast<unsigned char>((value >> 16) & 0xFF));
            out.push_back(
                static_cast<unsigned char>((value >> 8) & 0xFF));
            out.push_back(
                static_cast<unsigned char>(value & 0xFF));
        };
        struct TestType {
            int offset = 0;
            bool dst = false;
            int desig = 0;
        };
        struct TestTransition {
            std::int64_t time = 0;
            int type = 0;
        };
        // 自行构造最小 TZif v2 样本；不复制第三方时区数据。
        const auto build_tzif =
            [&](const std::vector<TestTransition>& trans,
                const std::vector<TestType>& types,
                const std::string& chars,
                const std::string& posix) {
                const auto header = [&](char ver) {
                    std::vector<unsigned char> h = {
                        'T', 'Z', 'i', 'f'};
                    h.push_back(
                        static_cast<unsigned char>(ver));
                    for (int i = 0; i < 15; ++i) {
                        h.push_back(0);
                    }
                    const std::uint32_t counts[6] = {
                        0u, 0u, 0u,
                        static_cast<std::uint32_t>(
                            trans.size()),
                        static_cast<std::uint32_t>(
                            types.size()),
                        static_cast<std::uint32_t>(
                            chars.size()),
                    };
                    for (const std::uint32_t count : counts) {
                        put_u32(h, count);
                    }
                    return h;
                };
                const auto block = [&](bool wide) {
                    std::vector<unsigned char> out;
                    for (const auto& t : trans) {
                        const auto value =
                            static_cast<std::uint64_t>(
                                t.time);
                        if (wide) {
                            put_u32(
                                out,
                                static_cast<std::uint32_t>(
                                    value >> 32));
                        }
                        put_u32(
                            out,
                            static_cast<std::uint32_t>(value));
                    }
                    for (const auto& t : trans) {
                        out.push_back(
                            static_cast<unsigned char>(
                                t.type));
                    }
                    for (const auto& type : types) {
                        put_u32(
                            out,
                            static_cast<std::uint32_t>(
                                static_cast<std::int32_t>(
                                    type.offset)));
                        out.push_back(
                            static_cast<unsigned char>(
                                type.dst ? 1 : 0));
                        out.push_back(
                            static_cast<unsigned char>(
                                type.desig));
                    }
                    out.insert(out.end(), chars.begin(),
                               chars.end());
                    return out;
                };
                std::vector<unsigned char> out = header('2');
                const auto v1 = block(false);
                out.insert(out.end(), v1.begin(), v1.end());
                const auto second = header('2');
                out.insert(out.end(), second.begin(),
                           second.end());
                const auto v2 = block(true);
                out.insert(out.end(), v2.begin(), v2.end());
                out.push_back('\n');
                out.insert(out.end(), posix.begin(), posix.end());
                out.push_back('\n');
                return out;
            };
        const auto write_file =
            [](const std::filesystem::path& path,
               const std::vector<unsigned char>& bytes) {
                std::ofstream out(path,
                                  std::ios::binary |
                                      std::ios::trunc);
                if (!out) {
                    return false;
                }
                out.write(
                    reinterpret_cast<const char*>(
                        bytes.data()),
                    static_cast<std::streamsize>(
                        bytes.size()));
                return static_cast<bool>(out);
            };
        const std::filesystem::path dir =
            std::filesystem::temp_directory_path();
        const std::filesystem::path ny_path =
            dir / "qizheng_iana_time_ny_test.tzif";
        const std::filesystem::path lmt_path =
            dir / "qizheng_iana_time_lmt_test.tzif";

        const std::vector<TestTransition> ny_trans = {
            {1710054000, 1},
            {1730613600, 0},
        };
        const std::vector<TestType> ny_types = {
            {-18000, false, 0},
            {-14400, true, 4},
        };
        const auto ny_written = write_file(
            ny_path,
            build_tzif(ny_trans, ny_types,
                       std::string("EST\0EDT\0", 8),
                       "EST5EDT,M3.2.0,M11.1.0"));
        if (!ny_written) {
            std::fprintf(stderr,
                         "iana ny sample write failed\n");
            ++failures;
        } else {
            const auto zone = IanaTimeZone::load(
                ny_path.string());
            if (!zone) {
                std::fprintf(stderr,
                             "iana ny load: %s\n",
                             zone.error().c_str());
                ++failures;
            } else {
                const auto expect_error =
                    [&](const char* label,
                        const std::expected<
                            IanaTimeConversion,
                            std::string>& result) {
                        if (result) {
                            std::fprintf(
                                stderr,
                                "%s: expected error\n",
                                label);
                            ++failures;
                        }
                    };
                const auto expect_result =
                    [&](const char* label,
                        const std::expected<
                            IanaTimeConversion,
                            std::string>& result,
                        const CivilDateTime& local,
                        const CivilDateTime& utc,
                        int offset_seconds,
                        bool daylight_saving) {
                        if (!result ||
                            !same_civil(result->local,
                                        local) ||
                            !same_civil(result->utc, utc) ||
                            result->offset_seconds !=
                                offset_seconds ||
                            result->daylight_saving !=
                                daylight_saving) {
                            std::fprintf(
                                stderr,
                                "%s: conversion mismatch\n",
                                label);
                            ++failures;
                        }
                    };
                expect_result(
                    "iana ny utc spring",
                    zone->utc_to_local(
                        CivilDateTime{2024, 3, 10, 7, 0,
                                      0.0}),
                    CivilDateTime{2024, 3, 10, 3, 0, 0.0},
                    CivilDateTime{2024, 3, 10, 7, 0, 0.0},
                    -14400, true);
                expect_result(
                    "iana ny local summer",
                    zone->local_to_utc(
                        CivilDateTime{2024, 7, 1, 12, 0,
                                      0.0}),
                    CivilDateTime{2024, 7, 1, 12, 0, 0.0},
                    CivilDateTime{2024, 7, 1, 16, 0, 0.0},
                    -14400, true);
                expect_error(
                    "iana ny ambiguous reject",
                    zone->local_to_utc(
                        CivilDateTime{2024, 11, 3, 1, 30,
                                      0.0}));
                LocalTimeOptions earlier;
                earlier.ambiguity =
                    LocalTimeAmbiguity::Earlier;
                expect_result(
                    "iana ny ambiguous earlier",
                    zone->local_to_utc(
                        CivilDateTime{2024, 11, 3, 1, 30,
                                      0.0},
                        earlier),
                    CivilDateTime{2024, 11, 3, 1, 30, 0.0},
                    CivilDateTime{2024, 11, 3, 5, 30, 0.0},
                    -14400, true);
                LocalTimeOptions later;
                later.ambiguity =
                    LocalTimeAmbiguity::Later;
                expect_result(
                    "iana ny ambiguous later",
                    zone->local_to_utc(
                        CivilDateTime{2024, 11, 3, 1, 30,
                                      0.0},
                        later),
                    CivilDateTime{2024, 11, 3, 1, 30, 0.0},
                    CivilDateTime{2024, 11, 3, 6, 30, 0.0},
                    -18000, false);
                expect_error(
                    "iana ny gap reject",
                    zone->local_to_utc(
                        CivilDateTime{2024, 3, 10, 2, 30,
                                      0.0}));
                LocalTimeOptions shift;
                shift.gap = LocalTimeGap::ShiftForward;
                expect_result(
                    "iana ny gap shift",
                    zone->local_to_utc(
                        CivilDateTime{2024, 3, 10, 2, 30,
                                      0.0},
                        shift),
                    CivilDateTime{2024, 3, 10, 3, 30, 0.0},
                    CivilDateTime{2024, 3, 10, 7, 30, 0.0},
                    -14400, true);
                IanaTimeZone copy = *zone;
                expect_result(
                    "iana ny copy",
                    copy.utc_to_local(
                        CivilDateTime{2024, 3, 10, 7, 0,
                                      0.0}),
                    CivilDateTime{2024, 3, 10, 3, 0, 0.0},
                    CivilDateTime{2024, 3, 10, 7, 0, 0.0},
                    -14400, true);
                expect_error(
                    "iana ny invalid civil",
                    zone->utc_to_local(
                        CivilDateTime{2024, 13, 1, 0, 0,
                                      0.0}));

                // 历史 LMT 的秒级偏移：连续秒与分钟归整不同。
                const auto lmt_written = write_file(
                    lmt_path,
                    build_tzif({}, {{-17762, false, 0}},
                               std::string("LMT\0", 4),
                               ""));
                if (!lmt_written) {
                    std::fprintf(
                        stderr,
                        "iana lmt sample write failed\n");
                    ++failures;
                } else {
                    const auto lmt =
                        IanaTimeZone::load(lmt_path.string());
                    if (!lmt) {
                        std::fprintf(
                            stderr, "iana lmt load: %s\n",
                            lmt.error().c_str());
                        ++failures;
                    } else {
                        expect_result(
                            "iana lmt seconds offset",
                            lmt->utc_to_local(
                                CivilDateTime{1880, 1, 1, 12,
                                              0, 0.0}),
                            CivilDateTime{1880, 1, 1, 7, 3,
                                          58.0},
                            CivilDateTime{1880, 1, 1, 12, 0,
                                          0.0},
                            -17762, false);
                    }
                }
            }
        }
        std::error_code ignored;
        std::filesystem::remove(ny_path, ignored);
        std::filesystem::remove(lmt_path, ignored);

        const auto expect_load_error =
            [&](const char* label,
                const std::expected<IanaTimeZone,
                                    std::string>& result) {
                if (result) {
                    std::fprintf(stderr,
                                 "%s: expected error\n",
                                 label);
                    ++failures;
                }
            };
        expect_load_error(
            "iana missing file",
            IanaTimeZone::load(
                "/nonexistent/qizheng-iana-zone"));

        // 系统 tzdata 存在时，与显式规则入口对照。
        std::error_code code;
        if (std::filesystem::exists(
                "/usr/share/zoneinfo/America/New_York", code)) {
            const auto real = IanaTimeZone::load(
                "/usr/share/zoneinfo/America/New_York");
            if (!real) {
                std::fprintf(stderr, "iana real load: %s\n",
                             real.error().c_str());
                ++failures;
            } else {
                qizheng::LocalTimeRule ny;
                ny.standard_offset_minutes = -300;
                ny.daylight_saving = true;
                ny.daylight_offset_minutes = -240;
                ny.daylight_start = {3, 2, 0, 120};
                ny.daylight_end = {11, 1, 0, 120};
                const auto explicit_result =
                    qizheng::utc_to_local_time(
                        CivilDateTime{2024, 3, 10, 7, 0,
                                      0.0},
                        ny);
                const auto real_result =
                    real->utc_to_local(
                        CivilDateTime{2024, 3, 10, 7, 0,
                                      0.0});
                if (!explicit_result || !real_result ||
                    !same_civil(explicit_result->local,
                                real_result->local) ||
                    explicit_result->offset_minutes * 60 !=
                        real_result->offset_seconds) {
                    std::fprintf(
                        stderr,
                        "iana real ny mismatch with explicit rule\n");
                    ++failures;
                }
            }
        }
    }
    // ADR-0571：IANA 时区名安全解析、目录枚举与天文儒略日桥接。
    {
        using namespace qizheng;
        const auto tcheck = [&failures](bool ok, const char* msg) {
            if (!ok) {
                std::fprintf(stderr, "IANA TZ bridge test failed: %s\n", msg);
                ++failures;
            }
        };
        const auto stamp = std::chrono::steady_clock::now()
                               .time_since_epoch().count();
        const auto root = std::filesystem::temp_directory_path() /
            ("qizheng-iana-bridge-" + std::to_string(stamp));
        struct Cleanup {
            std::filesystem::path p;
            ~Cleanup() { std::error_code ec; std::filesystem::remove_all(p, ec); }
        } cleanup{root};
        std::error_code ec;
        std::filesystem::create_directories(root / "zones/Area", ec);
        std::filesystem::create_directories(root / "zones/B", ec);
        std::filesystem::create_directories(root / "zones/posix/Area", ec);
        std::filesystem::create_directories(root / "zones/right", ec);
        std::filesystem::create_directories(root / "outside", ec);
        std::filesystem::create_directories(root / "zones/Alias", ec);

        // 自行构造最小合法 TZif v2 文件（timecnt=0、typecnt=1 固定偏移）。
        const auto write_fixed_tzif = [](const std::filesystem::path& path,
                                         int offset_seconds) {
            std::vector<unsigned char> buf;
            const auto u32 = [&](std::uint32_t v) {
                buf.push_back(static_cast<unsigned char>((v >> 24) & 0xFF));
                buf.push_back(static_cast<unsigned char>((v >> 16) & 0xFF));
                buf.push_back(static_cast<unsigned char>((v >> 8) & 0xFF));
                buf.push_back(static_cast<unsigned char>(v & 0xFF));
            };
            const auto header = [&]() {
                const char h[20] = {'T', 'Z', 'i', 'f', '2'};
                for (int k = 0; k < 20; ++k) {
                    buf.push_back(static_cast<unsigned char>(h[k]));
                }
                const std::uint32_t counts[6] = {0, 0, 0, 0, 1, 4};
                for (std::uint32_t v : counts) {
                    u32(v);
                }
            };
            const auto data_block = [&]() {
                const std::uint32_t off = static_cast<std::uint32_t>(
                    static_cast<std::int32_t>(offset_seconds));
                u32(off);  // gmtoff 恒为 4 字节
                buf.push_back(0);  // isdst
                buf.push_back(0);  // abbrind
                buf.push_back('T'); buf.push_back('S'); buf.push_back('T');
                buf.push_back(0);
            };
            header();
            data_block();
            header();
            data_block();
            // POSIX TZ 偏移字段为 UTC - local（与 ttinfo 的 local - UTC 符号相反）。
            std::string posix = "TST";
            int posix_off = -offset_seconds;
            posix += posix_off > 0 ? "+" : "-";
            int ap = posix_off < 0 ? -posix_off : posix_off;
            posix += std::to_string(ap / 3600);
            const int rem_min = (ap % 3600) / 60;
            if (rem_min != 0 || ap % 60 != 0) {
                posix += ":" + (rem_min < 10 ? std::string("0") : "") +
                         std::to_string(rem_min);
            }
            if (ap % 60 != 0) {
                posix += ":" + std::to_string(ap % 60);
            }
            posix += "\n";
            buf.push_back('\n');
            for (char ch : posix) {
                buf.push_back(static_cast<unsigned char>(ch));
            }
            std::ofstream out(path, std::ios::binary);
            out.write(reinterpret_cast<const char*>(buf.data()),
                      static_cast<std::streamsize>(buf.size()));
        };
        write_fixed_tzif(root / "zones/Area/East8", 28800);
        write_fixed_tzif(root / "zones/B/Offset-330", -12600);
        write_fixed_tzif(root / "zones/posix/Area/East8", 0);
        write_fixed_tzif(root / "zones/right/UTC", 0);
        write_fixed_tzif(root / "zones/localtime", 0);
        write_fixed_tzif(root / "zones/posixrules", 0);
        write_fixed_tzif(root / "outside/Escape", 3600);
        std::ofstream(root / "zones/tzdata.zi") << "text not tzif\n";
        std::ofstream(root / "zones/README.txt") << "readme\n";
        ec.clear();
        std::filesystem::create_symlink(root / "zones/Area/East8",
                                        root / "zones/Alias/LinkToEast8", ec);
        ec.clear();
        std::filesystem::create_symlink(root / "outside/Escape",
                                        root / "zones/Area/EscapeLink", ec);
        ec.clear();

        tcheck(validate_iana_time_zone_name("UTC").has_value(), "UTC valid");
        tcheck(validate_iana_time_zone_name("Asia/Shanghai").has_value(), "Asia/Shanghai valid");
        tcheck(validate_iana_time_zone_name("Etc/GMT+8").has_value(), "Etc/GMT+8 valid");
        tcheck(validate_iana_time_zone_name("GMT0").has_value(), "GMT0 valid");
        tcheck(validate_iana_time_zone_name("EST5EDT").has_value(), "EST5EDT valid");
        tcheck(validate_iana_time_zone_name("America/Argentina/Buenos_Aires").has_value(), "long segment valid");
        for (const char* bad : {"", "/Asia/Shanghai", "Asia/Shanghai/", "Asia//Shanghai",
                                "../etc", "Asia/../UTC", ".", "..", "./UTC", ".hidden/X",
                                "-GMT/UTC", "Asia/Bad\\Name", "Asia/Bad Name",
                                "Asia/Bad:Name", "A/B/C/D/E/F/G/H/I"}) {
            tcheck(!validate_iana_time_zone_name(bad).has_value(), bad);
        }
        tcheck(!validate_iana_time_zone_name("Asia/Shanghai", 5).has_value(), "max length enforced");

        IanaZonePathOptions po;
        po.search_dirs = {(root / "zones").string()};
        const auto resolved = resolve_iana_time_zone_path("Area/East8", po);
        tcheck(resolved.has_value(), "resolve Area/East8 in custom dir");
        tcheck(!resolve_iana_time_zone_path("Area/EscapeLink", po).has_value(),
               "symlink escape must be rejected");
        tcheck(!resolve_iana_time_zone_path("../outside/Escape", po).has_value(),
               "dotdot escape must be rejected");
        tcheck(!resolve_iana_time_zone_path("tzdata.zi", po).has_value(),
               "non-TZif file must be rejected");

        const auto named = IanaTimeZone::load_named("Area/East8", po);
        tcheck(named.has_value(), "load_named custom East8");
        if (named) {
            const auto c = named->utc_to_local({2025, 6, 15, 4, 0, 0.0});
            tcheck(c && c->local.hour == 12 && c->offset_seconds == 28800,
                   "custom East8 offset works");
        }

        const auto list = list_iana_time_zone_names(po);
        tcheck(list.has_value(), "list custom zones");
        if (list) {
            std::set<std::string> s(list->begin(), list->end());
            tcheck(s.count("Area/East8") == 1 && s.count("B/Offset-330") == 1 &&
                   s.count("Alias/LinkToEast8") == 1,
                   "expected zones and alias symlink included");
            tcheck(s.count("posix/Area/East8") == 0 && s.count("right/UTC") == 0 &&
                   s.count("localtime") == 0 && s.count("posixrules") == 0 &&
                   s.count("tzdata.zi") == 0 && s.count("README.txt") == 0 &&
                   s.count("Area/EscapeLink") == 0,
                   "posix/right/localtime/non-tzif/escape excluded");
            tcheck(std::is_sorted(list->begin(), list->end()), "list sorted");
        }
        IanaZonePathOptions bad_po;
        bad_po.search_dirs = {};
        tcheck(!list_iana_time_zone_names(bad_po).has_value(), "empty search_dirs rejected");
        IanaZonePathOptions missing_po;
        missing_po.search_dirs = {(root / "does_not_exist_dir").string()};
        tcheck(!list_iana_time_zone_names(missing_po).has_value(), "all missing dirs rejected");

        if (named) {
            const CivilDateTime loc_in{2025, 6, 15, 12, 30, 45.25};
            const auto a = iana_local_to_astro_time(*named, loc_in);
            tcheck(a && a->offset_seconds == 28800 &&
                   a->julian_basis == IanaJulianBasis::UtcLeapSeconds, "local to astro East8");
            if (a) {
                const auto back = iana_astro_time_from_tdb(a->jd_tdb, *named);
                tcheck(back && back->offset_seconds == 28800 &&
                       back->local.year == loc_in.year &&
                       back->local.month == loc_in.month &&
                       back->local.day == loc_in.day &&
                       back->local.hour == loc_in.hour &&
                       back->local.minute == loc_in.minute &&
                       std::abs(back->local.second - loc_in.second) < 1e-3,
                       "round trip keeps fractional seconds");
            }
            const auto pre = iana_local_to_astro_time(*named, {1920, 5, 1, 8, 0, 15.5});
            tcheck(pre && pre->julian_basis == IanaJulianBasis::Ut1Approximation,
                   "pre-1972 marked Ut1Approximation");
            if (pre) {
                const auto pback = iana_astro_time_from_tdb(pre->jd_tdb, *named);
                tcheck(pback && pback->julian_basis == IanaJulianBasis::Ut1Approximation &&
                       pback->local.year == 1920 && pback->local.month == 5 &&
                       pback->local.day == 1 && pback->local.hour == 8 &&
                       std::abs(pback->local.second - 15.5) < 1e-3,
                       "pre-1972 round trip consistent");
            }
        }

        std::error_code sys_ec;
        const bool has_sys = std::filesystem::is_directory("/usr/share/zoneinfo", sys_ec) && !sys_ec;
        if (has_sys) {
            const auto sys_list = list_iana_time_zone_names();
            tcheck(sys_list && sys_list->size() > 100, "system zoneinfo list populated");
            if (sys_list) {
                std::set<std::string> names(sys_list->begin(), sys_list->end());
                tcheck(names.count("UTC") == 1 && names.count("Asia/Shanghai") == 1 &&
                       names.count("America/New_York") == 1 && names.count("localtime") == 0,
                       "system list has canonical zones without localtime");
            }
            const auto sh = IanaTimeZone::load_named("Asia/Shanghai");
            tcheck(sh.has_value(), "load Asia/Shanghai");
            if (sh) {
                const auto dst1988 = iana_local_to_astro_time(*sh, {1988, 6, 1, 12, 0, 0.0});
                tcheck(dst1988 && dst1988->offset_seconds == 32400 && dst1988->daylight_saving,
                       "Shanghai 1988 summer DST +09:00");
                const auto std1988 = iana_local_to_astro_time(*sh, {1988, 12, 1, 12, 0, 0.0});
                tcheck(std1988 && std1988->offset_seconds == 28800 && !std1988->daylight_saving,
                       "Shanghai 1988 winter standard +08:00");
            }
            const auto ny = IanaTimeZone::load_named("America/New_York");
            tcheck(ny.has_value(), "load America/New_York");
            if (ny) {
                tcheck(!iana_local_to_astro_time(*ny, {2025, 11, 2, 1, 30, 0.0}).has_value(),
                       "ambiguous default rejected");
                LocalTimeOptions earlier_o;
                earlier_o.ambiguity = LocalTimeAmbiguity::Earlier;
                LocalTimeOptions later_o;
                later_o.ambiguity = LocalTimeAmbiguity::Later;
                const auto e = iana_local_to_astro_time(*ny, {2025, 11, 2, 1, 30, 0.0}, earlier_o);
                const auto l = iana_local_to_astro_time(*ny, {2025, 11, 2, 1, 30, 0.0}, later_o);
                tcheck(e && l && e->offset_seconds == -14400 && e->daylight_saving &&
                       l->offset_seconds == -18000 && !l->daylight_saving &&
                       std::abs((l->jd_tdb - e->jd_tdb) * 86400.0 - 3600.0) < 1e-4,
                       "NY fold earlier/later differ by 3600s");
                if (e && l) {
                    const auto eb = iana_astro_time_from_tdb(e->jd_tdb, *ny);
                    const auto lb = iana_astro_time_from_tdb(l->jd_tdb, *ny);
                    tcheck(eb && lb && eb->local.hour == 1 && eb->local.minute == 30 &&
                           lb->local.hour == 1 && lb->local.minute == 30 &&
                           eb->offset_seconds == -14400 && lb->offset_seconds == -18000,
                           "NY fold instants map back to correct offsets");
                }
                tcheck(!iana_local_to_astro_time(*ny, {2025, 3, 9, 2, 30, 0.0}).has_value(),
                       "gap default rejected");
                LocalTimeOptions gap_o;
                gap_o.gap = LocalTimeGap::ShiftForward;
                const auto g = iana_local_to_astro_time(*ny, {2025, 3, 9, 2, 30, 0.0}, gap_o);
                tcheck(g && g->local.hour == 3 && g->local.minute == 30,
                       "gap ShiftForward moves local to 03:30");
                if (g) {
                    const auto gb = iana_astro_time_from_tdb(g->jd_tdb, *ny);
                    tcheck(gb && gb->local.hour == 3 && gb->local.minute == 30,
                           "gap shifted instant maps back to 03:30");
                }
            }
        }
    }

    if (failures != 0) {
        std::fprintf(stderr, "%d time-scale test(s) failed\n", failures);
        return 1;
    }
    std::puts("time-scale tests passed");
    return 0;
}
