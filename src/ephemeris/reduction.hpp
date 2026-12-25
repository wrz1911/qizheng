#pragma once

#include <expected>
#include <string>

#include "qizheng/ephemeris.hpp"

namespace qizheng::detail {

/// 由 provider 的质心状态做光行时、周年光行差、岁差/章动与黄道转换。
[[nodiscard]] std::expected<EclipticPosition, std::string>
apparent_geocentric_ecliptic(const EphemerisProvider& provider, Body body,
                             double jd_tdb);

[[nodiscard]] std::expected<LunarPoints, std::string>
lunar_points(const EphemerisProvider& provider, double jd_tdb);

}  // namespace qizheng::detail
