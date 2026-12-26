#include "time_input.hpp"

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <optional>
#include <string>

namespace qizheng::app {
namespace {

[[nodiscard]] bool is_leap_year(int year) noexcept {
    if (year < 1582) {
        return year % 4 == 0;
    }
    return year % 400 == 0 || (year % 4 == 0 && year % 100 != 0);
}

[[nodiscard]] int days_in_month(int year, int month) noexcept {
    constexpr std::array<int, 12> kDays = {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31};
    if (month == 2 && is_leap_year(year)) {
        return 29;
    }
    return kDays[static_cast<std::size_t>(month - 1)];
}

[[nodiscard]] bool valid_date(const qizheng::CivilDateTime& civil) noexcept {
    if (civil.year < 1 || civil.year > 3000 ||
        civil.month < 1 || civil.month > 12 ||
        civil.day < 1 ||
        civil.day > days_in_month(civil.year, civil.month)) {
        return false;
    }
    return !(civil.year == 1582 && civil.month == 10 &&
             civil.day > 4 && civil.day < 15);
}

[[nodiscard]] bool next_day(qizheng::CivilDateTime& civil) noexcept {
    if (civil.year == 1582 && civil.month == 10 && civil.day == 4) {
        civil.month = 10;
        civil.day = 15;
        return true;
    }
    if (civil.day < days_in_month(civil.year, civil.month)) {
        ++civil.day;
        return true;
    }
    if (civil.month < 12) {
        ++civil.month;
        civil.day = 1;
        return true;
    }
    if (civil.year >= 3000) {
        return false;
    }
    ++civil.year;
    civil.month = 1;
    civil.day = 1;
    return true;
}

[[nodiscard]] bool previous_day(qizheng::CivilDateTime& civil) noexcept {
    if (civil.year == 1582 && civil.month == 10 && civil.day == 15) {
        civil.month = 10;
        civil.day = 4;
        return true;
    }
    if (civil.day > 1) {
        --civil.day;
        return true;
    }
    if (civil.month > 1) {
        --civil.month;
        civil.day = days_in_month(civil.year, civil.month);
        return true;
    }
    if (civil.year <= 1) {
        return false;
    }
    --civil.year;
    civil.month = 12;
    civil.day = 31;
    return true;
}

}  // namespace

std::expected<qizheng::CivilDateTime, std::string>
parse_civil_time(std::string_view text) {
    if (text.empty()) {
        return std::unexpected(
            "expected civil time as YYYY-MM-DDTHH:MM:SS");
    }
    std::string buffer{text};
    int year = 0;
    int month = 0;
    int day = 0;
    int hour = 0;
    int minute = 0;
    double second = 0.0;
    char separator = '\0';
    int consumed = 0;
    const int count = std::sscanf(
        buffer.c_str(), "%d-%d-%d%c%d:%d:%lf%n", &year, &month, &day,
        &separator, &hour, &minute, &second, &consumed);
    if (count != 7 ||
        (separator != 'T' && separator != 't' && separator != ' ') ||
        consumed != static_cast<int>(text.size())) {
        return std::unexpected(
            "expected civil time as YYYY-MM-DDTHH:MM:SS");
    }
    return qizheng::CivilDateTime{year, month, day, hour, minute,
                                  second};
}

std::expected<CivilTimeJd, std::string>
resolve_civil_time(const qizheng::CivilDateTime& civil,
                   qizheng::CivilTimeBasis basis) {
    const auto tdb = qizheng::tdb_jd_from_civil(civil, basis);
    if (!tdb) {
        return std::unexpected(tdb.error());
    }
    const auto ut1 = qizheng::ut1_jd_from_civil(civil, basis);
    if (!ut1) {
        return std::unexpected(ut1.error());
    }
    return CivilTimeJd{*tdb, *ut1};
}

std::string format_civil_time(const qizheng::CivilDateTime& civil) {
    char buffer[64] = {};
    const double whole = std::floor(civil.second);
    const double fraction = civil.second - whole;
    if (fraction < 1e-9) {
        std::snprintf(buffer, sizeof(buffer),
                      "%04d-%02d-%02d %02d:%02d:%02d", civil.year,
                      civil.month, civil.day, civil.hour,
                      civil.minute, static_cast<int>(whole));
    } else {
        std::snprintf(buffer, sizeof(buffer),
                      "%04d-%02d-%02d %02d:%02d:%06.3f", civil.year,
                      civil.month, civil.day, civil.hour,
                      civil.minute, civil.second);
    }
    return buffer;
}

std::string format_civil_date(const qizheng::CivilDateTime& civil) {
    char buffer[16] = {};
    std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d",
                  civil.year, civil.month, civil.day);
    return buffer;
}

std::expected<qizheng::CivilDateTime, std::string>
shift_civil_time(const qizheng::CivilDateTime& civil, int hours) {
    if (!valid_date(civil) ||
        civil.hour < 0 || civil.hour > 23 ||
        civil.minute < 0 || civil.minute > 59 ||
        !std::isfinite(civil.second) ||
        civil.second < 0.0 || civil.second > 60.0) {
        return std::unexpected("civil time is invalid");
    }
    qizheng::CivilDateTime result = civil;
    const std::int64_t total_minutes =
        static_cast<std::int64_t>(civil.hour) * 60 +
        civil.minute + static_cast<std::int64_t>(hours) * 60;
    std::int64_t day_carry = total_minutes / 1440;
    std::int64_t minute_of_day = total_minutes % 1440;
    if (minute_of_day < 0) {
        minute_of_day += 1440;
        --day_carry;
    }
    result.hour = static_cast<int>(minute_of_day / 60);
    result.minute = static_cast<int>(minute_of_day % 60);
    while (day_carry > 0) {
        if (!next_day(result)) {
            return std::unexpected(
                "civil time year is outside the supported range 1..3000");
        }
        --day_carry;
    }
    while (day_carry < 0) {
        if (!previous_day(result)) {
            return std::unexpected(
                "civil time year is outside the supported range 1..3000");
        }
        ++day_carry;
    }
    return result;
}

std::optional<qizheng::CivilDateTime> current_local_civil() noexcept {
    const std::time_t now = std::time(nullptr);
    const std::tm* local = std::localtime(&now);
    if (local == nullptr) {
        return std::nullopt;
    }
    return qizheng::CivilDateTime{
        local->tm_year + 1900, local->tm_mon + 1, local->tm_mday,
        local->tm_hour, local->tm_min,
        static_cast<double>(local->tm_sec)};
}

}  // namespace qizheng::app
