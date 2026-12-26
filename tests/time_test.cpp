#include <cmath>
#include <cstdio>
#include <string>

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

    if (failures != 0) {
        std::fprintf(stderr, "%d time-scale test(s) failed\n", failures);
        return 1;
    }
    std::puts("time-scale tests passed");
    return 0;
}
