#pragma once

#include <expected>
#include <string>

#include "qizheng/astro.hpp"

namespace qizheng {

/// 星历后端接口。输入为 TDB 儒略日；返回值是太阳系质心 ICRF 状态。
///
/// 星历类型（JPL/SPK）不进入公共头；领域层与测试可以替换 provider。
class EphemerisProvider {
public:
    virtual ~EphemerisProvider() = default;

    [[nodiscard]] virtual std::expected<StateVector, std::string>
    barycentric_state(Body body, double jd_tdb) const = 0;

    /// 地心视位置：TDB 输入，返回视黄道经度/纬度/距离。
    /// 当前实现采用 IAU 2006 岁差 + IAU 2000B 章动、光行时与周年光行差；
    /// 不含太阳引力偏折与行星中心修正（后续提交补齐）。
    [[nodiscard]] virtual std::expected<EclipticPosition, std::string>
    apparent_geocentric_ecliptic(Body body, double jd_tdb) const = 0;

    /// 月球轨道点：真/平交点、平远地点与密切远地点（真莉莉丝），
    /// TDB 输入。
    [[nodiscard]] virtual std::expected<LunarPoints, std::string>
    lunar_points(double jd_tdb) const = 0;
};

/// 由 provider 的质心状态减去地球状态得到地心状态。
[[nodiscard]] inline std::expected<StateVector, std::string>
geocentric_state(const EphemerisProvider& provider, Body body, double jd_tdb) {
    const auto body_state = provider.barycentric_state(body, jd_tdb);
    if (!body_state) {
        return std::unexpected(body_state.error());
    }
    const auto earth_state = provider.barycentric_state(Body::Earth, jd_tdb);
    if (!earth_state) {
        return std::unexpected(earth_state.error());
    }
    StateVector result;
    result.position.x = body_state->position.x - earth_state->position.x;
    result.position.y = body_state->position.y - earth_state->position.y;
    result.position.z = body_state->position.z - earth_state->position.z;
    result.velocity.x = body_state->velocity.x - earth_state->velocity.x;
    result.velocity.y = body_state->velocity.y - earth_state->velocity.y;
    result.velocity.z = body_state->velocity.z - earth_state->velocity.z;
    return result;
}

}  // namespace qizheng
