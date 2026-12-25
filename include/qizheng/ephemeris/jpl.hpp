#pragma once

#include <expected>
#include <memory>
#include <string>
#include <string_view>

#include "qizheng/ephemeris.hpp"

namespace qizheng::ephemeris {

/// JPL DE SPK 星历后端。
///
/// 当前实现读取 SPK Type 2（位置 Chebyshev 系数）。DE440s 中水星、金星、
/// 地球、月亮使用行星中心段，火星及外行星使用质心段；行星中心修正留待
/// 后续里程碑，使用这些位置时需在结果契约中保留该口径。
class JplEphemeris final : public EphemerisProvider {
public:
    JplEphemeris(const JplEphemeris&) = delete;
    JplEphemeris& operator=(const JplEphemeris&) = delete;
    JplEphemeris(JplEphemeris&& other) noexcept;
    JplEphemeris& operator=(JplEphemeris&& other) noexcept;
    ~JplEphemeris() override;

    [[nodiscard]] static std::expected<JplEphemeris, std::string>
    open(std::string_view spk_path);

    [[nodiscard]] std::expected<StateVector, std::string>
    barycentric_state(Body body, double jd_tdb) const override;

    [[nodiscard]] std::expected<EclipticPosition, std::string>
    apparent_geocentric_ecliptic(Body body, double jd_tdb) const override;

    [[nodiscard]] std::expected<LunarPoints, std::string>
    lunar_points(double jd_tdb) const override;

private:
    struct Impl;
    explicit JplEphemeris(std::unique_ptr<Impl> impl) noexcept;

    std::unique_ptr<Impl> impl_;
};

}  // namespace qizheng::ephemeris
