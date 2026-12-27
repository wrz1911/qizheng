#include "qizheng/local_time.hpp"

#include <cmath>
#include <cstdint>
#include <string>
#include <utility>

namespace qizheng {
namespace {

constexpr double kSecondsPerDay = 86400.0;
constexpr double kSecondsPerMinute = 60.0;

// 一个瞬时：儒略日数 + 当天秒 [0, 86400)。
struct Stamp {
    long long day = 0;
    double second = 0.0;
};

struct OffsetChoice {
    int offset_minutes = 0;
    bool daylight_saving = false;
};

[[nodiscard]] bool is_gregorian_date(int year, int month,
                                     int day) noexcept {
    return year > 1582 ||
           (year == 1582 &&
            (month > 10 || (month == 10 && day >= 15)));
}

[[nodiscard]] int days_in_month(int year, int month) noexcept {
    static constexpr int kDays[12] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31,
    };
    if (month == 2) {
        const bool gregorian = year > 1582;
        const bool leap =
            gregorian
                ? ((year % 4 == 0 && year % 100 != 0) ||
                   year % 400 == 0)
                : (year % 4 == 0);
        return leap ? 29 : 28;
    }
    return kDays[month - 1];
}

// 民用日期 → 儒略日数；1582-10-15 起按格里历，此前按儒略历。
[[nodiscard]] long long jdn_from_civil(int year, int month,
                                       int day) noexcept {
    const long long a = (14 - month) / 12;
    const long long y =
        static_cast<long long>(year) + 4800 - a;
    const long long m = month + 12 * a - 3;
    const long long common =
        day + (153 * m + 2) / 5 + 365 * y + y / 4;
    if (is_gregorian_date(year, month, day)) {
        return common - y / 100 + y / 400 - 32045;
    }
    return common - 32083;
}

// 儒略日数 → 民用日期；与 jdn_from_civil 互逆。
void civil_from_jdn(long long jdn, int& year, int& month,
                    int& day) noexcept {
    long long a = 0;
    long long b = 0;
    long long c = 0;
    if (jdn >= 2299161) {
        a = jdn + 32044;
        b = (4 * a + 3) / 146097;
        c = a - (146097 * b) / 4;
    } else {
        c = jdn + 32082;
    }
    const long long d = (4 * c + 3) / 1461;
    const long long e = c - (1461 * d) / 4;
    const long long m = (5 * e + 2) / 153;
    day = static_cast<int>(e - (153 * m + 2) / 5 + 1);
    month = static_cast<int>(m + 3 - 12 * (m / 10));
    year = static_cast<int>(100 * b + d - 4800 + m / 10);
}

// 星期，0=周日 … 6=周六（由儒略日数）。
[[nodiscard]] int weekday_sunday0(long long jdn) noexcept {
    const long long r = (jdn + 1) % 7;
    return static_cast<int>(r < 0 ? r + 7 : r);
}

[[nodiscard]] bool validate_civil(
    const CivilDateTime& civil,
    std::string& error) {
    if (civil.year < 1 || civil.year > 3000) {
        error = "local time year must be in 1..3000";
        return false;
    }
    if (civil.month < 1 || civil.month > 12) {
        error = "local time month must be in 1..12";
        return false;
    }
    if (!std::isfinite(civil.second) ||
        civil.second < 0.0 || civil.second >= 60.0) {
        error =
            "local time second must be finite and in [0, 60)";
        return false;
    }
    if (civil.hour < 0 || civil.hour > 23) {
        error = "local time hour must be in 0..23";
        return false;
    }
    if (civil.minute < 0 || civil.minute > 59) {
        error = "local time minute must be in 0..59";
        return false;
    }
    const int length =
        days_in_month(civil.year, civil.month);
    if (civil.day < 1 || civil.day > length) {
        error = "local time day is outside its month";
        return false;
    }
    if (civil.year == 1582 && civil.month == 10 &&
        civil.day >= 5 && civil.day <= 14) {
        error =
            "local time 1582-10-05..14 does not exist";
        return false;
    }
    return true;
}

[[nodiscard]] bool validate_month_weekday(
    const MonthWeekday& rule, const char* name,
    std::string& error) {
    if (rule.month < 1 || rule.month > 12) {
        error = std::string("local time rule ") + name +
                " month must be in 1..12";
        return false;
    }
    if (rule.week < 1 || rule.week > 5) {
        error = std::string("local time rule ") + name +
                " week must be in 1..5";
        return false;
    }
    if (rule.weekday > 6) {
        error = std::string("local time rule ") + name +
                " weekday must be in 0..6";
        return false;
    }
    if (rule.minute_of_day < 0 ||
        rule.minute_of_day > 1439) {
        error = std::string("local time rule ") + name +
                " minute_of_day must be in 0..1439";
        return false;
    }
    return true;
}

[[nodiscard]] bool same_switch(
    const MonthWeekday& first,
    const MonthWeekday& second) noexcept {
    return first.month == second.month &&
           first.week == second.week &&
           first.weekday == second.weekday &&
           first.minute_of_day == second.minute_of_day;
}

[[nodiscard]] bool validate_rule(const LocalTimeRule& rule,
                                 std::string& error) {
    const auto offset_ok = [](int value) {
        return value >= -720 && value <= 840;
    };
    if (!offset_ok(rule.standard_offset_minutes)) {
        error =
            "local time rule standard offset must be in "
            "[-720, 840] minutes";
        return false;
    }
    if (!rule.daylight_saving) {
        return true;
    }
    if (!offset_ok(rule.daylight_offset_minutes)) {
        error =
            "local time rule daylight offset must be in "
            "[-720, 840] minutes";
        return false;
    }
    if (rule.daylight_offset_minutes <=
        rule.standard_offset_minutes) {
        error =
            "local time rule daylight offset must exceed "
            "standard offset";
        return false;
    }
    if (!validate_month_weekday(rule.daylight_start,
                                "start", error) ||
        !validate_month_weekday(rule.daylight_end, "end",
                                error)) {
        return false;
    }
    if (same_switch(rule.daylight_start,
                    rule.daylight_end)) {
        error =
            "local time rule daylight start and end must "
            "differ";
        return false;
    }
    return true;
}

[[nodiscard]] Stamp to_stamp(
    const CivilDateTime& civil) noexcept {
    return Stamp{
        jdn_from_civil(civil.year, civil.month, civil.day),
        static_cast<double>(civil.hour) * 3600.0 +
            static_cast<double>(civil.minute) * 60.0 +
            civil.second,
    };
}

// 在保留当天秒精度的前提下平移整数分钟并归一到 [0, 86400)。
[[nodiscard]] Stamp shifted(Stamp stamp,
                            int minutes) noexcept {
    double second =
        stamp.second +
        static_cast<double>(minutes) * kSecondsPerMinute;
    double days = std::floor(second / kSecondsPerDay);
    second -= days * kSecondsPerDay;
    if (second >= kSecondsPerDay) {
        second -= kSecondsPerDay;
        days += 1.0;
    } else if (second < 0.0) {
        second += kSecondsPerDay;
        days -= 1.0;
    }
    return Stamp{
        stamp.day + static_cast<long long>(days), second,
    };
}

[[nodiscard]] int compare_stamp(Stamp first,
                                Stamp second) noexcept {
    if (first.day != second.day) {
        return first.day < second.day ? -1 : 1;
    }
    if (first.second != second.second) {
        return first.second < second.second ? -1 : 1;
    }
    return 0;
}

[[nodiscard]] std::expected<CivilDateTime, std::string>
from_stamp(Stamp stamp) {
    int year = 0;
    int month = 0;
    int day = 0;
    civil_from_jdn(stamp.day, year, month, day);
    if (year < 1 || year > 3000) {
        return std::unexpected(
            "local time conversion leaves years 1..3000");
    }
    const int hour =
        static_cast<int>(stamp.second / 3600.0);
    const double after_hour =
        stamp.second - static_cast<double>(hour) * 3600.0;
    const int minute =
        static_cast<int>(after_hour / 60.0);
    const double second =
        after_hour - static_cast<double>(minute) * 60.0;
    if (hour < 0 || hour > 23 || minute < 0 ||
        minute > 59 || second < 0.0 || second >= 60.0) {
        return std::unexpected(
            "local time conversion produced an invalid "
            "civil time");
    }
    return CivilDateTime{year, month, day, hour, minute,
                         second};
}

// 某年规则切换点的本地瞬时（切换秒固定为 0）。
[[nodiscard]] std::expected<Stamp, std::string>
switch_local_stamp(int year, const MonthWeekday& rule) {
    const long long first_day =
        jdn_from_civil(year, rule.month, 1);
    const int length = days_in_month(year, rule.month);
    const int target = static_cast<int>(rule.weekday);
    int day =
        1 + ((target - weekday_sunday0(first_day) + 7) %
             7) +
        (static_cast<int>(rule.week) - 1) * 7;
    if (rule.week == 5 || day > length) {
        const int last_weekday =
            weekday_sunday0(jdn_from_civil(
                year, rule.month, length));
        day = length -
              ((last_weekday - target + 7) % 7);
    }
    if (day < 1 || day > length ||
        (year == 1582 && rule.month == 10 &&
         day >= 5 && day <= 14)) {
        return std::unexpected(
            "local time rule switch date is not a valid "
            "civil date");
    }
    return Stamp{
        jdn_from_civil(year, rule.month, day),
        static_cast<double>(rule.minute_of_day) * 60.0,
    };
}

// 判断规则是否属于“同年开始、同年结束”的类型（北半球式）。
[[nodiscard]] bool is_northern_rule(
    const LocalTimeRule& rule) {
    const Stamp start =
        *switch_local_stamp(2000, rule.daylight_start);
    const Stamp end =
        *switch_local_stamp(2000, rule.daylight_end);
    return compare_stamp(start, end) < 0;
}

// 给定 UTC 瞬时求采用的偏移与夏令时状态。
[[nodiscard]] std::expected<OffsetChoice, std::string>
offset_at_utc(Stamp utc, const LocalTimeRule& rule,
              bool northern) {
    if (!rule.daylight_saving) {
        return OffsetChoice{
            rule.standard_offset_minutes, false};
    }
    int year = 0;
    int month = 0;
    int day = 0;
    civil_from_jdn(utc.day, year, month, day);
    for (int candidate = year - 1;
         candidate <= year + 1; ++candidate) {
        if (candidate < 0 || candidate > 3001) {
            continue;
        }
        const int end_year =
            northern ? candidate : candidate + 1;
        if (end_year < 0 || end_year > 3001) {
            continue;
        }
        const auto start = switch_local_stamp(
            candidate, rule.daylight_start);
        if (!start) {
            return std::unexpected(start.error());
        }
        const auto end = switch_local_stamp(
            end_year, rule.daylight_end);
        if (!end) {
            return std::unexpected(end.error());
        }
        const Stamp start_utc =
            shifted(*start, -rule.standard_offset_minutes);
        const Stamp end_utc = shifted(
            *end, -rule.daylight_offset_minutes);
        if (compare_stamp(start_utc, end_utc) < 0 &&
            compare_stamp(utc, start_utc) >= 0 &&
            compare_stamp(utc, end_utc) < 0) {
            return OffsetChoice{
                rule.daylight_offset_minutes, true};
        }
    }
    return OffsetChoice{
        rule.standard_offset_minutes, false};
}

[[nodiscard]] std::expected<LocalTimeConversion, std::string>
make_result(const CivilDateTime& local,
            const Stamp& utc_stamp,
            const OffsetChoice& choice) {
    const auto utc = from_stamp(utc_stamp);
    if (!utc) {
        return std::unexpected(utc.error());
    }
    return LocalTimeConversion{
        local, *utc, choice.offset_minutes,
        choice.daylight_saving,
    };
}

}  // namespace

std::expected<LocalTimeConversion, std::string>
local_time_to_utc(const CivilDateTime& local,
                  const LocalTimeRule& rule,
                  const LocalTimeOptions& options) {
    std::string error;
    if (!validate_rule(rule, error) ||
        !validate_civil(local, error)) {
        return std::unexpected(error);
    }
    const Stamp local_stamp = to_stamp(local);
    const bool northern =
        rule.daylight_saving ? is_northern_rule(rule)
                             : false;
    const Stamp standard_utc = shifted(
        local_stamp, -rule.standard_offset_minutes);
    const auto standard_choice = offset_at_utc(
        standard_utc, rule, northern);
    if (!standard_choice) {
        return std::unexpected(standard_choice.error());
    }
    const bool standard_valid =
        !standard_choice->daylight_saving;
    if (!rule.daylight_saving) {
        return make_result(local, standard_utc,
                           *standard_choice);
    }
    const Stamp daylight_utc =
        shifted(local_stamp, -rule.daylight_offset_minutes);
    const auto daylight_choice = offset_at_utc(
        daylight_utc, rule, northern);
    if (!daylight_choice) {
        return std::unexpected(daylight_choice.error());
    }
    const bool daylight_valid =
        daylight_choice->daylight_saving;

    if (standard_valid && daylight_valid) {
        if (options.ambiguity ==
            LocalTimeAmbiguity::Reject) {
            return std::unexpected(
                "local time is ambiguous: repeated at "
                "daylight saving end");
        }
        // daylight_offset > standard_offset, so the daylight
        // interpretation is always the earlier UTC instant.
        if (options.ambiguity ==
            LocalTimeAmbiguity::Earlier) {
            return make_result(local, daylight_utc,
                               *daylight_choice);
        }
        return make_result(local, standard_utc,
                           *standard_choice);
    }
    if (!standard_valid && !daylight_valid) {
        if (options.gap == LocalTimeGap::Reject) {
            return std::unexpected(
                "local time does not exist: skipped at "
                "daylight saving start");
        }
        const Stamp shifted_local = shifted(
            standard_utc, rule.daylight_offset_minutes);
        const OffsetChoice dst{
            rule.daylight_offset_minutes, true};
        const auto utc = from_stamp(standard_utc);
        if (!utc) {
            return std::unexpected(utc.error());
        }
        const auto local_out = from_stamp(shifted_local);
        if (!local_out) {
            return std::unexpected(local_out.error());
        }
        return LocalTimeConversion{
            *local_out, *utc, dst.offset_minutes,
            dst.daylight_saving,
        };
    }
    if (standard_valid) {
        return make_result(local, standard_utc,
                           *standard_choice);
    }
    return make_result(local, daylight_utc,
                       *daylight_choice);
}

std::expected<LocalTimeConversion, std::string>
utc_to_local_time(const CivilDateTime& utc,
                  const LocalTimeRule& rule) {
    std::string error;
    if (!validate_rule(rule, error) ||
        !validate_civil(utc, error)) {
        return std::unexpected(error);
    }
    const Stamp utc_stamp = to_stamp(utc);
    const bool northern =
        rule.daylight_saving ? is_northern_rule(rule)
                             : false;
    const auto choice =
        offset_at_utc(utc_stamp, rule, northern);
    if (!choice) {
        return std::unexpected(choice.error());
    }
    const Stamp local_stamp =
        shifted(utc_stamp, choice->offset_minutes);
    const auto local = from_stamp(local_stamp);
    if (!local) {
        return std::unexpected(local.error());
    }
    return LocalTimeConversion{
        *local, utc, choice->offset_minutes,
        choice->daylight_saving,
    };
}

}  // namespace qizheng
