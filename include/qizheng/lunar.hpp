#pragma once

#include <optional>
#include <string>

#include "qizheng/time.hpp"

namespace qizheng {

/// 由民用日期求农历日期文本，格式如“农历乙巳年十月初二”。
///
/// 只使用 `CivilDateTime` 的年、月、日，时区与日界由调用方给出的民用
/// 日期决定；本函数不做 UTC/UT1、本地时区或真太阳时换算。底层使用
/// tyme4cpp，支持年份 2..3000；非法日期或转换失败时返回空值。
[[nodiscard]] std::optional<std::string>
lunar_day_text(const CivilDateTime& civil) noexcept;

/// 由民用日期求农历月日文本（不含“农历”与年），如“十一月十八”
/// “闰二月初一”；支持年份、校验与 `lunar_day_text` 相同；非法日期或
/// 转换失败时返回空值。
[[nodiscard]] std::optional<std::string>
lunar_month_day_text(const CivilDateTime& civil) noexcept;

/// 农历月数字（1..12，忽略闰月标记）。支持年份、校验与
/// `lunar_day_text` 相同；非法日期或转换失败时返回空值。
[[nodiscard]] std::optional<int>
lunar_month_number(const CivilDateTime& civil) noexcept;

}  // namespace qizheng
