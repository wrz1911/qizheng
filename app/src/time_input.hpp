#pragma once

#include <expected>
#include <optional>
#include <string>
#include <string_view>

#include "qizheng/time.hpp"

// 通用民用日期时间解析、格式化、按小时平移与当前本地时间已下沉到
// libliui 的 ui/civil_datetime.h/.hpp；本头文件保留 qizheng 的 API、
// 错误文案与 1..3000 年份边界，时间尺度换算仍见 qizheng/time.hpp。
namespace qizheng::app {

struct CivilTimeJd {
    double jd_tdb = 0.0;
    double jd_ut1 = 0.0;
};

/// 解析 “YYYY-MM-DDTHH:MM:SS” 或 “YYYY-MM-DD HH:MM:SS”（秒可带小数）。
[[nodiscard]] std::expected<qizheng::CivilDateTime, std::string>
parse_civil_time(std::string_view text);

/// 民用时 → TDB/UT1 儒略日；Utc 使用闰秒与 ΔT 年表，Ut1 直接给 UT1。
[[nodiscard]] std::expected<CivilTimeJd, std::string>
resolve_civil_time(const qizheng::CivilDateTime& civil,
                   qizheng::CivilTimeBasis basis);

/// 格式化为 “YYYY-MM-DD HH:MM:SS”；有小数秒时保留三位。
[[nodiscard]] std::string
format_civil_time(const qizheng::CivilDateTime& civil);

/// 格式化为 “YYYY-MM-DD”，忽略时刻与秒的小数部分。
[[nodiscard]] std::string
format_civil_date(const qizheng::CivilDateTime& civil);

/// 按民用时字面量加减小时（可为 ±1、±24 等），保留秒的小数部分。
/// 只做民用日历运算，不按 UTC 闰秒、UT1/ΔT 或四柱用时换算；1582-10-04
/// 加一日到 1582-10-15，1582-10-15 减一日到 1582-10-04。年份限定
/// 1..3000，跨越上下界时返回错误。
[[nodiscard]] std::expected<qizheng::CivilDateTime, std::string>
shift_civil_time(const qizheng::CivilDateTime& civil, int hours);

/// 读取本机当前本地民用日期时间（`std::localtime` 口径）；无法读取时为空。
/// 仅用于“当前”相关交互与月限的当前虚岁判断，不用于历史排盘换算。
[[nodiscard]] std::optional<qizheng::CivilDateTime>
current_local_civil() noexcept;

}  // namespace qizheng::app
