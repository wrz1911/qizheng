#pragma once

#include <expected>
#include <string>

#include "qizheng/ephemeris.hpp"

namespace qizheng::detail {

/// ICRS 单位方向 → 日期真赤道/真春分点（含岁差、章动与框架偏差；
/// 不含周年光行差与引力偏折）。
[[nodiscard]] Vec3 icrs_to_true_equator_of_date(const Vec3& direction,
                                                double jd_tdb);

/// 由 provider 的质心状态做光行时、周年光行差、岁差/章动与黄道转换。
[[nodiscard]] std::expected<EclipticPosition, std::string>
apparent_geocentric_ecliptic(const EphemerisProvider& provider, Body body,
                             double jd_tdb);

[[nodiscard]] std::expected<LunarPoints, std::string>
lunar_points(const EphemerisProvider& provider, double jd_tdb);

}  // namespace qizheng::detail
