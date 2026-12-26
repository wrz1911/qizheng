#include "qizheng/time.hpp"

#include <cmath>
#include <exception>
#include <string>

#include "goodstar_delta_t.inc"
#include "tyme/calendar/solar.h"

// Time-scale conventions:
//  - UTC from 1972-01-01 uses the published IERS leap-second table; the
//    initial TAI-UTC offset was 10 s. Future leap seconds require a table
//    update.
//  - UT1 uses Delta T = TT - UT1 from the GoodStar qizheng-data annual table
//    (CC BY 4.0), with the Catmull-Rom interpolation specified by that
//    dataset. The table covers -1000..3000; this library exposes 1..3000.
//  - TDB - TT uses the USNO Circular 179 equation 2.6 series.
//  - Dates before 1582-10-15 use the Julian calendar, matching tyme4cpp.

namespace qizheng {
namespace {

constexpr double kSecondsPerDay = 86400.0;
constexpr double kTtMinusTai = 32.184;
constexpr int kMinYear = 1;
constexpr int kMaxYear = 3000;
constexpr int kInitialTaiMinusUtc = 10;
constexpr double kJ2000 = 2451545.0;
constexpr double kDaysPerCentury = 36525.0;

static_assert(detail::kGoodStarDeltaTCount ==
              detail::kGoodStarDeltaTLastYear -
                  detail::kGoodStarDeltaTFirstYear + 1);

struct LeapSecond {
    int year;
    int month;
    int day;
    int tai_minus_utc;
};

// Effective dates of the TAI-UTC offset. The leap second itself occurs at
// 23:59:60 on the preceding day.
constexpr LeapSecond kLeapSeconds[] = {
    {1972, 7, 1, 11},   {1973, 1, 1, 12},   {1974, 1, 1, 13},
    {1975, 1, 1, 14},   {1976, 1, 1, 15},   {1977, 1, 1, 16},
    {1978, 1, 1, 17},   {1979, 1, 1, 18},   {1980, 1, 1, 19},
    {1981, 7, 1, 20},   {1982, 7, 1, 21},   {1983, 7, 1, 22},
    {1985, 7, 1, 23},   {1988, 1, 1, 24},   {1990, 1, 1, 25},
    {1991, 1, 1, 26},   {1992, 7, 1, 27},   {1993, 7, 1, 28},
    {1994, 7, 1, 29},   {1996, 1, 1, 30},   {1997, 7, 1, 31},
    {1999, 1, 1, 32},   {2006, 1, 1, 33},   {2009, 1, 1, 34},
    {2012, 7, 1, 35},   {2015, 7, 1, 36},   {2017, 1, 1, 37},
};

[[nodiscard]] bool is_leap_year(int year) noexcept {
    if (year < 1582) {
        return year % 4 == 0;
    }
    return year % 400 == 0 || (year % 4 == 0 && year % 100 != 0);
}

[[nodiscard]] int days_in_month(int year, int month) noexcept {
    constexpr int kDays[] = {31, 28, 31, 30, 31, 30,
                             31, 31, 30, 31, 30, 31};
    if (month == 2 && is_leap_year(year)) {
        return 29;
    }
    return kDays[month - 1];
}

[[nodiscard]] bool valid_date(const CivilDateTime& civil) noexcept {
    if (civil.year < kMinYear || civil.year > kMaxYear) {
        return false;
    }
    if (civil.month < 1 || civil.month > 12) {
        return false;
    }
    if (civil.day < 1 || civil.day > days_in_month(civil.year, civil.month)) {
        return false;
    }
    if (civil.year == 1582 && civil.month == 10 &&
        civil.day > 4 && civil.day < 15) {
        return false;
    }
    return true;
}

[[nodiscard]] double day_start_jd(int year, int month, int day) {
    return tyme::JulianDay::from_ymd_hms(year, month, day, 0, 0, 0)
        .get_day();
}

[[nodiscard]] bool is_leap_second_day(int year, int month,
                                      int day) noexcept {
    int next_year = year;
    int next_month = month;
    int next_day = day + 1;
    if (next_day > days_in_month(next_year, next_month)) {
        next_day = 1;
        ++next_month;
        if (next_month > 12) {
            next_month = 1;
            ++next_year;
        }
    }
    for (const auto& leap : kLeapSeconds) {
        if (leap.year == next_year && leap.month == next_month &&
            leap.day == next_day) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] int tai_minus_utc_at(int year, int month, int day) noexcept {
    int offset = kInitialTaiMinusUtc;
    for (const auto& leap : kLeapSeconds) {
        const bool reached =
            leap.year < year ||
            (leap.year == year &&
             (leap.month < month ||
              (leap.month == month && leap.day <= day)));
        if (!reached) {
            break;
        }
        offset = leap.tai_minus_utc;
    }
    return offset;
}

[[nodiscard]] std::expected<void, std::string>
validate_civil(const CivilDateTime& civil, CivilTimeBasis basis) {
    if (civil.year < kMinYear || civil.year > kMaxYear) {
        return std::unexpected(
            "civil year is outside the supported range 1..3000");
    }
    if (!valid_date(civil)) {
        return std::unexpected("invalid civil date");
    }
    if (civil.hour < 0 || civil.hour > 23) {
        return std::unexpected("hour must be in 0..23");
    }
    if (civil.minute < 0 || civil.minute > 59) {
        return std::unexpected("minute must be in 0..59");
    }
    if (!std::isfinite(civil.second) || civil.second < 0.0) {
        return std::unexpected("second must be a finite non-negative value");
    }

    if (basis == CivilTimeBasis::Ut1) {
        if (civil.second >= 60.0) {
            return std::unexpected(
                "UT1 has no leap seconds; second must be below 60");
        }
        return {};
    }

    if (civil.year < 1972) {
        return std::unexpected(
            "UTC input requires a date on or after 1972-01-01; "
            "use UT1 for earlier civil times");
    }
    if (civil.second < 60.0) {
        return {};
    }
    if (!(civil.second < 61.0)) {
        return std::unexpected("second must be below 61");
    }
    if (civil.hour != 23 || civil.minute != 59) {
        return std::unexpected("a leap second must occur at 23:59:60");
    }
    if (!is_leap_second_day(civil.year, civil.month, civil.day)) {
        return std::unexpected("23:59:60 is not a leap second on this date");
    }
    return {};
}

[[nodiscard]] double decimal_year_from_jd(int year,
                                          double jd) noexcept {
    const double year_start = day_start_jd(year, 1, 1);
    const double next_year_start = day_start_jd(year + 1, 1, 1);
    return static_cast<double>(year) +
           (jd - year_start) / (next_year_start - year_start);
}

/// GoodStar Delta T table, evaluated with its Catmull-Rom rule.
[[nodiscard]] double goodstar_delta_t(double decimal_year) noexcept {
    const int year = static_cast<int>(std::floor(decimal_year));
    const double fraction = decimal_year - static_cast<double>(year);
    const auto value = [](int requested_year) noexcept {
        if (requested_year < detail::kGoodStarDeltaTFirstYear) {
            return detail::kGoodStarDeltaT[0];
        }
        if (requested_year > detail::kGoodStarDeltaTLastYear) {
            return detail::kGoodStarDeltaT[
                detail::kGoodStarDeltaTCount - 1];
        }
        return detail::kGoodStarDeltaT[
            requested_year - detail::kGoodStarDeltaTFirstYear];
    };
    const double p0 = value(year - 1);
    const double p1 = value(year);
    const double p2 = value(year + 1);
    const double p3 = value(year + 2);
    return p1 + 0.5 * fraction *
                    (p2 - p0 +
                     fraction *
                         (2.0 * p0 - 5.0 * p1 + 4.0 * p2 - p3 +
                          fraction * (3.0 * (p1 - p2) + p3 - p0)));
}

[[nodiscard]] double delta_t_seconds(double decimal_year) noexcept {
    return goodstar_delta_t(decimal_year);
}

}  // namespace

std::expected<double, std::string>
tt_jd_from_civil(const CivilDateTime& civil, CivilTimeBasis basis) {
    if (const auto valid = validate_civil(civil, basis); !valid) {
        return std::unexpected(valid.error());
    }

    const double day_jd = day_start_jd(civil.year, civil.month, civil.day);
    const double seconds_of_day =
        static_cast<double>(civil.hour) * 3600.0 +
        static_cast<double>(civil.minute) * 60.0 + civil.second;

    if (basis == CivilTimeBasis::Utc) {
        const double utc_jd = day_jd + seconds_of_day / kSecondsPerDay;
        const int offset = tai_minus_utc_at(
            civil.year, civil.month, civil.day);
        return utc_jd +
               (static_cast<double>(offset) + kTtMinusTai) / kSecondsPerDay;
    }

    const double ut1_jd = day_jd + seconds_of_day / kSecondsPerDay;
    double decimal_year = decimal_year_from_jd(civil.year, ut1_jd);
    double tt_jd =
        ut1_jd + delta_t_seconds(decimal_year) / kSecondsPerDay;
    // One refinement, because Delta T is evaluated at TT rather than UT1.
    decimal_year = decimal_year_from_jd(civil.year, tt_jd);
    tt_jd = ut1_jd + delta_t_seconds(decimal_year) / kSecondsPerDay;
    return tt_jd;
}

std::expected<double, std::string>
tdb_jd_from_civil(const CivilDateTime& civil, CivilTimeBasis basis) {
    const auto tt = tt_jd_from_civil(civil, basis);
    if (!tt) {
        return std::unexpected(tt.error());
    }
    return *tt + tdb_minus_tt_seconds(*tt) / kSecondsPerDay;
}

std::expected<double, std::string>
ut1_jd_from_civil(const CivilDateTime& civil, CivilTimeBasis basis) {
    if (basis == CivilTimeBasis::Ut1) {
        if (const auto valid = validate_civil(civil, basis); !valid) {
            return std::unexpected(valid.error());
        }
        const double day_jd =
            day_start_jd(civil.year, civil.month, civil.day);
        const double seconds_of_day =
            static_cast<double>(civil.hour) * 3600.0 +
            static_cast<double>(civil.minute) * 60.0 + civil.second;
        return day_jd + seconds_of_day / kSecondsPerDay;
    }

    const auto tt = tt_jd_from_civil(civil, basis);
    if (!tt) {
        return std::unexpected(tt.error());
    }
    double ut1_jd = *tt;
    for (int iteration = 0; iteration < 3; ++iteration) {
        const double decimal_year =
            decimal_year_from_jd(civil.year, ut1_jd);
        ut1_jd = *tt - delta_t_seconds(decimal_year) / kSecondsPerDay;
    }
    return ut1_jd;
}

double tdb_minus_tt_seconds(double jd_tt) noexcept {
    const double t = (jd_tt - kJ2000) / kDaysPerCentury;
    return 0.001657 * std::sin(628.3076 * t + 6.2401) +
           0.000022 * std::sin(575.3385 * t + 4.2970) +
           0.000014 * std::sin(1256.6152 * t + 6.1969) +
           0.000005 * std::sin(606.9777 * t + 4.0212) +
           0.000005 * std::sin(52.9691 * t + 0.4444) +
           0.000002 * std::sin(21.3299 * t + 5.5431) +
           0.000010 * t * std::sin(628.3076 * t + 4.2490);
}

std::expected<double, std::string> tt_jd_from_tdb(double jd_tdb) {
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected("jd_tdb must be finite");
    }
    double tt_jd = jd_tdb;
    for (int iteration = 0; iteration < 4; ++iteration) {
        tt_jd = jd_tdb - tdb_minus_tt_seconds(tt_jd) / kSecondsPerDay;
    }
    return tt_jd;
}

std::expected<double, std::string> tt_jd_from_ut1(double jd_ut1) {
    if (!std::isfinite(jd_ut1)) {
        return std::unexpected("jd_ut1 must be finite");
    }
    int year = 0;
    try {
        year = tyme::JulianDay(jd_ut1)
                   .get_solar_day()
                   .get_year();
    } catch (const std::exception&) {
        return std::unexpected(
            "UT1 civil year is outside the supported range 1..3000");
    }
    if (year < kMinYear || year > kMaxYear) {
        return std::unexpected(
            "UT1 civil year is outside the supported range 1..3000");
    }
    double decimal_year = decimal_year_from_jd(year, jd_ut1);
    double tt_jd =
        jd_ut1 + delta_t_seconds(decimal_year) / kSecondsPerDay;
    decimal_year = decimal_year_from_jd(year, tt_jd);
    tt_jd = jd_ut1 + delta_t_seconds(decimal_year) / kSecondsPerDay;
    if (!std::isfinite(tt_jd)) {
        return std::unexpected(
            "UT1-to-TT result is not finite");
    }
    return tt_jd;
}

std::expected<double, std::string> tdb_jd_from_ut1(double jd_ut1) {
    const auto tt = tt_jd_from_ut1(jd_ut1);
    if (!tt) {
        return std::unexpected(tt.error());
    }
    const double tdb_jd =
        *tt + tdb_minus_tt_seconds(*tt) / kSecondsPerDay;
    if (!std::isfinite(tdb_jd)) {
        return std::unexpected(
            "UT1-to-TDB result is not finite");
    }
    return tdb_jd;
}

std::expected<double, std::string> ut1_jd_from_tdb(double jd_tdb) {
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected("jd_tdb must be finite");
    }
    const auto tt = tt_jd_from_tdb(jd_tdb);
    if (!tt) {
        return std::unexpected(tt.error());
    }
    double ut1_jd = *tt;
    for (int iteration = 0; iteration < 3; ++iteration) {
        const int year =
            tyme::JulianDay(ut1_jd).get_solar_day().get_year();
        if (year < kMinYear || year > kMaxYear) {
            return std::unexpected(
                "UT1 civil year is outside the supported range 1..3000");
        }
        const double decimal_year = decimal_year_from_jd(year, ut1_jd);
        ut1_jd = *tt - delta_t_seconds(decimal_year) / kSecondsPerDay;
    }
    return ut1_jd;
}

std::expected<CivilDateTime, std::string>
civil_from_ut1_jd(double jd_ut1) {
    if (!std::isfinite(jd_ut1)) {
        return std::unexpected("jd_ut1 must be finite");
    }
    const auto time = tyme::JulianDay(jd_ut1).get_solar_time();
    const int year = time.get_year();
    if (year < kMinYear || year > kMaxYear) {
        return std::unexpected(
            "UT1 civil year is outside the supported range 1..3000");
    }
    CivilDateTime result;
    result.year = year;
    result.month = time.get_month();
    result.day = time.get_day();
    result.hour = time.get_hour();
    result.minute = time.get_minute();
    result.second = static_cast<double>(time.get_second());
    return result;
}

}  // namespace qizheng
