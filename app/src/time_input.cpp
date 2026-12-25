#include "time_input.hpp"

#include <cmath>
#include <cstdio>
#include <string>

namespace qizheng::app {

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

}  // namespace qizheng::app
