#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>

namespace qizheng::western {

/// 西洋占星十二宫。
inline constexpr std::size_t kHouseCount = 12;

/// 已实现的宫位制；其余宫制后续显式加入，不用未说明含义的开关。
enum class HouseSystem : std::uint8_t {
    Placidus,
    WholeSign,
};

/// 上升与中天的黄经。
struct Angles {
    double ascendant_deg = 0.0;
    double midheaven_deg = 0.0;
};

/// 十二宫宫头黄经，按第一宫到第十二宫排列。
///
/// 对 Placidus，宫头 1 与 10 分别是上升与中天；对整宫制，宫头是宫头所在
/// 星座的起点，因此不直接等于上升度数。
struct HouseCusps {
    std::array<double, kHouseCount> cusp_longitudes_deg{};
};

/// 由地方视恒星时、真黄赤交角与地理纬度求上升点与中天。
///
/// 输入角度单位均为度；地方视恒星时应包含测站东经。纬度取北纬为正。
/// 上升与中天按真黄道、真春分点（日期）返回。
[[nodiscard]] std::expected<Angles, std::string>
angles(double local_apparent_sidereal_time_deg,
       double true_obliquity_deg, double latitude_deg);

/// 由地方视恒星时、真黄赤交角、地理纬度与宫位制求十二宫宫头。
///
/// Placidus 按每个宫头所在黄道点的半日弧三等分迭代；在极圈附近不能定义
/// 时返回错误，不静默退化为其他宫制。整宫制以宫头所在星座的起点为宫头。
[[nodiscard]] std::expected<HouseCusps, std::string>
house_cusps(HouseSystem system,
            double local_apparent_sidereal_time_deg,
            double true_obliquity_deg, double latitude_deg);

}  // namespace qizheng::western
