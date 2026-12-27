// qizheng local-time rule public API.
//
// 实现、时区/夏令时规则与民用日历算术已下沉到 tyme4cpp 1.4.0 的
// tyme::time（tyme/time/local_time.h）。本文件只做 qizheng 公共类型
// 到 tyme::time 的转换，保持 qizheng/local_time.hpp 的既有 API、错误与
// 数值行为不变。

#include "qizheng/local_time.hpp"

#include <cstdint>
#include <string>
#include <utility>

#include "tyme/time/local_time.h"

namespace qizheng {
namespace {

[[nodiscard]] tyme::time::CivilDateTime to_tyme(
    const CivilDateTime& value) noexcept {
    return tyme::time::CivilDateTime{
        value.year,
        value.month,
        value.day,
        value.hour,
        value.minute,
        value.second,
    };
}

[[nodiscard]] CivilDateTime from_tyme(
    const tyme::time::CivilDateTime& value) noexcept {
    return CivilDateTime{
        value.year,
        value.month,
        value.day,
        value.hour,
        value.minute,
        value.second,
    };
}

[[nodiscard]] tyme::time::MonthWeekday to_tyme(
    const MonthWeekday& value) noexcept {
    return tyme::time::MonthWeekday{
        value.month,
        value.week,
        value.weekday,
        value.minute_of_day,
    };
}

[[nodiscard]] tyme::time::LocalTimeRule to_tyme(
    const LocalTimeRule& value) noexcept {
    return tyme::time::LocalTimeRule{
        value.standard_offset_minutes,
        value.daylight_saving,
        value.daylight_offset_minutes,
        to_tyme(value.daylight_start),
        to_tyme(value.daylight_end),
    };
}

[[nodiscard]] tyme::time::LocalTimeAmbiguity to_tyme(
    LocalTimeAmbiguity value) noexcept {
    return static_cast<tyme::time::LocalTimeAmbiguity>(
        static_cast<std::uint8_t>(value));
}

[[nodiscard]] tyme::time::LocalTimeGap to_tyme(
    LocalTimeGap value) noexcept {
    return static_cast<tyme::time::LocalTimeGap>(
        static_cast<std::uint8_t>(value));
}

[[nodiscard]] tyme::time::LocalTimeOptions to_tyme(
    const LocalTimeOptions& value) noexcept {
    return tyme::time::LocalTimeOptions{
        to_tyme(value.ambiguity),
        to_tyme(value.gap),
    };
}

[[nodiscard]] LocalTimeConversion from_tyme(
    const tyme::time::LocalTimeConversion& value) noexcept {
    return LocalTimeConversion{
        from_tyme(value.local),
        from_tyme(value.utc),
        value.offset_minutes,
        value.daylight_saving,
    };
}

}  // namespace

std::expected<LocalTimeConversion, std::string>
local_time_to_utc(const CivilDateTime& local,
                  const LocalTimeRule& rule,
                  const LocalTimeOptions& options) {
    const auto result = tyme::time::local_time_to_utc(
        to_tyme(local), to_tyme(rule), to_tyme(options));
    if (!result) {
        return std::unexpected(result.error());
    }
    return from_tyme(*result);
}

std::expected<LocalTimeConversion, std::string>
utc_to_local_time(const CivilDateTime& utc,
                  const LocalTimeRule& rule) {
    const auto result = tyme::time::utc_to_local_time(
        to_tyme(utc), to_tyme(rule));
    if (!result) {
        return std::unexpected(result.error());
    }
    return from_tyme(*result);
}

}  // namespace qizheng
