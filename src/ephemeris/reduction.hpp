#pragma once

#include <expected>
#include <string>

#include "qizheng/ephemeris.hpp"

namespace qizheng::detail {

/// ICRS 单位方向 → 日期真赤道/真春分点（含岁差、章动与框架偏差；
/// 不含周年光行差与引力偏折）。
[[nodiscard]] Vec3 icrs_to_true_equator_of_date(const Vec3& direction,
                                                double jd_tdb);

/// 日期真黄赤交角（弧度；IAU 2006 平交角 + IAU 2000B Δε）。
[[nodiscard]] double true_obliquity_rad(double jd_tdb) noexcept;

/// 恒星视位置：ICRS 单位方向 → 日期真赤道与真黄道单位向量。
///
/// 含（可选的）太阳引力偏折、周年光行差、IAU 2006 岁差、IAU 2000B
/// 章动与框架偏差；不含光行时与视差。`provider` 提供地球速度与日地距离。
struct ApparentStarPlace {
    Vec3 equatorial{};
    Vec3 ecliptic{};
};

[[nodiscard]] std::expected<ApparentStarPlace, std::string>
apparent_star_of_date(const EphemerisProvider& provider,
                      const Vec3& icrs_direction, double jd_tdb,
                      bool solar_deflection = true);

/// 由 provider 的质心状态做光行时、周年光行差、岁差/章动与黄道转换。
[[nodiscard]] std::expected<EclipticPosition, std::string>
apparent_geocentric_ecliptic(const EphemerisProvider& provider, Body body,
                             double jd_tdb);

[[nodiscard]] std::expected<LunarPoints, std::string>
lunar_points(const EphemerisProvider& provider, double jd_tdb);

}  // namespace qizheng::detail
