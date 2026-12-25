#pragma once

#include <expected>
#include <string>
#include <string_view>

#include "qizheng/time.hpp"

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

}  // namespace qizheng::app
