#pragma once

#include <cstdint>
#include <string_view>

namespace qizheng {

/// 七政四余领域使用的星曜；Earth 保留给地心坐标与后续太阳/月亮出没计算。
enum class Body : std::uint8_t {
    Sun,
    Moon,
    Mercury,
    Venus,
    Mars,
    Jupiter,
    Saturn,
    Uranus,
    Neptune,
    Pluto,
    Earth,
};

/// 笛卡尔坐标三元组。
struct Vec3 {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

/// 质心/地心 ICRF（J2000）位置与速度；位置单位 km，速度单位 km/day。
struct StateVector {
    Vec3 position;
    Vec3 velocity;
};

/// 地心视黄道坐标；`longitude_deg` 为 [0, 360)，*_deg 单位度。
struct EclipticPosition {
    double longitude_deg = 0.0;
    double latitude_deg = 0.0;
    double distance_km = 0.0;
};

/// 月球轨道点；角度均在真黄道/真春分点（日期）下。
struct LunarPoints {
    double true_node_deg = 0.0;    ///< 瞬时/振动交点（升交点）
    double mean_node_deg = 0.0;    ///< 平升交点（加章动，真春分点）
    double mean_apogee_deg = 0.0;  ///< 平远地点（投影到黄道，加章动）
    /// 瞬时/密切远地点（真莉莉丝），由地心月球状态求密切轨道并投影到
    /// 真黄道/真春分点（日期）。
    double true_apogee_deg = 0.0;
};

[[nodiscard]] std::string_view body_name(Body body) noexcept;

}  // namespace qizheng
