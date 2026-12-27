// qizheng app 的民用日期时间输入工具。
//
// 通用解析、格式化、按小时平移与当前本地时间已下沉到 libliui 的
// ui/civil_datetime.h/.hpp（libliui 提交 b4031e2）。本文件只做
// qizheng::CivilDateTime 与 libliui::ui::CivilDateTime 的转换，并保留
// qizheng 的 API、错误文案与 1..3000 年份边界；时间尺度换算
// （UTC/UT1/TT/TDB）仍由 qizheng/time.hpp 提供。

#include "time_input.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "libliui/ui/civil_datetime.hpp"

namespace qizheng::app {
namespace {

constexpr const char* kParseError =
    "expected civil time as YYYY-MM-DDTHH:MM:SS";
constexpr const char* kInvalidError = "civil time is invalid";
constexpr const char* kRangeError =
    "civil time year is outside the supported range 1..3000";

[[nodiscard]] libliui::ui::CivilDateTime to_libliui(
    const qizheng::CivilDateTime& civil) noexcept {
    return libliui::ui::CivilDateTime{
        static_cast<std::int32_t>(civil.year),
        static_cast<std::uint32_t>(civil.month),
        static_cast<std::uint32_t>(civil.day),
        static_cast<std::uint32_t>(civil.hour),
        static_cast<std::uint32_t>(civil.minute),
        civil.second,
    };
}

[[nodiscard]] qizheng::CivilDateTime from_libliui(
    const libliui::ui::CivilDateTime& value) noexcept {
    return qizheng::CivilDateTime{
        static_cast<int>(value.year),
        static_cast<int>(value.month),
        static_cast<int>(value.day),
        static_cast<int>(value.hour),
        static_cast<int>(value.minute),
        value.second,
    };
}

}  // namespace

std::expected<qizheng::CivilDateTime, std::string>
parse_civil_time(std::string_view text) {
    const auto parsed = libliui::ui::parse_civil_datetime(text);
    if (!parsed) {
        return std::unexpected(std::string(kParseError));
    }
    return from_libliui(*parsed);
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
    const auto text = libliui::ui::format_civil_datetime(to_libliui(civil));
    return text ? *text : std::string{};
}

std::string format_civil_date(const qizheng::CivilDateTime& civil) {
    const auto text = libliui::ui::format_civil_date(to_libliui(civil));
    return text ? *text : std::string{};
}

std::expected<qizheng::CivilDateTime, std::string>
shift_civil_time(const qizheng::CivilDateTime& civil, int hours) {
    if (civil.year < 1 || civil.year > 3000) {
        return std::unexpected(std::string(kInvalidError));
    }
    const auto base = to_libliui(civil);
    // 先用 0 小时平移校验输入，区分“输入无效”与“结果越界”两种错误。
    if (!libliui::ui::shift_civil_hours(base, 0)) {
        return std::unexpected(std::string(kInvalidError));
    }
    const auto shifted = libliui::ui::shift_civil_hours(
        base, static_cast<std::int32_t>(hours));
    if (!shifted || shifted->year < 1 || shifted->year > 3000) {
        return std::unexpected(std::string(kRangeError));
    }
    return from_libliui(*shifted);
}

std::optional<qizheng::CivilDateTime> current_local_civil() noexcept {
    try {
        const auto value = libliui::ui::current_local_civil();
        if (!value) {
            return std::nullopt;
        }
        return from_libliui(*value);
    } catch (...) {
        return std::nullopt;
    }
}

}  // namespace qizheng::app
