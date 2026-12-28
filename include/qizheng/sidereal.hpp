#pragma once

#include <expected>
#include <string>

#include "qizheng/geo.hpp"

namespace qizheng {

/// 日期真赤道/真春分点的地球定向与恒星时。
struct EarthOrientation {
    /// 格林尼治平恒星时，[0, 360)。
    double gmst_deg = 0.0;
    /// 格林尼治视恒星时，[0, 360)。
    double gast_deg = 0.0;
    /// 真黄赤交角。
    double true_obliquity_deg = 0.0;
};

/// 由 UT1 与 TT 求地球定向、格林尼治平/视恒星时和真黄赤交角。
///
/// GMST 采用 IAU 2006 的 ERA 多项式；章动使用与星历相同的 IAU 2000B，
/// 视恒星时包含 Δψ cos ε 及主补充项（Ω、2Ω）。需要显式提供 UT1 和 TT，
/// 不使用系统时钟或隐藏的 ΔT 状态。实现由 tyme4cpp 1.6.0 的
/// `tyme::time::earth_orientation` 提供；本头保留 qizheng 公共 API。
[[nodiscard]] std::expected<EarthOrientation, std::string>
earth_orientation(double jd_ut1, double jd_tt);

/// 由格林尼治视恒星时和东经求（地方）视恒星时，返回 [0, 360)。
[[nodiscard]] double local_apparent_sidereal_time_deg(
    double gast_deg, const GeoLocation& location) noexcept;

}  // namespace qizheng
