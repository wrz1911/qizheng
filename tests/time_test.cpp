#include <cmath>
#include <cstdio>
#include <string>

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

    if (failures != 0) {
        std::fprintf(stderr, "%d time-scale test(s) failed\n", failures);
        return 1;
    }
    std::puts("time-scale tests passed");
    return 0;
}
