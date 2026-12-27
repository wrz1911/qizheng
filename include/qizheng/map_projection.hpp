#pragma once

#include <cstdint>
#include <expected>
#include <string>
#include <string_view>
#include <vector>

#include "qizheng/geo.hpp"

namespace qizheng {

/// 地图投影方式。
enum class MapProjection : std::uint8_t {
    /// 等距圆柱投影：经度与纬度都按线性比例映射。
    Equirectangular,
    /// 墨卡托投影：经度线性，纬度按墨卡托函数 `asinh(tan φ)` 映射。
    Mercator,
};

/// 投影名称（“等距圆柱”“墨卡托”）；未知枚举值为空。
[[nodiscard]] std::string_view map_projection_name(
    MapProjection projection) noexcept;

/// 地图视口的地理范围：经度自西向东、纬度自南向北。
///
/// 要求：所有数值有限、`west_longitude_deg < east_longitude_deg` 且经度
/// 跨度不超过 360°、`south_latitude_deg < north_latitude_deg` 且纬度范围
/// 在 `[-90, 90]`；墨卡托还要求视口纬度严格在 `(-90, 90)` 内（两极在
/// 墨卡托投影下发散）。
struct MapViewport {
    double west_longitude_deg = -180.0;
    double east_longitude_deg = 180.0;
    double south_latitude_deg = -80.0;
    double north_latitude_deg = 80.0;
};

/// 归一化地图坐标：x 向东、y 向南（屏幕坐标）；视口内落在 `[0, 1]`。
struct MapPoint {
    double x = 0.0;
    double y = 0.0;
};

/// 经纬度 → 视口归一化坐标。
///
/// 经度先按 360° 周期归一到 `[west, west + 360°)` 再映射：整圈视口下 x 在
/// `[0, 1)`，部分视口下视口外经度给出 x ≥ 1（由调用方裁剪）。纬度不环绕，
/// 视口外纬度给出 `[0, 1]` 之外的 y。等距圆柱的输入纬度须在 `[-90, 90]`；
/// 墨卡托的输入纬度须在 `(-90, 90)`。输入非有限、视口或枚举非法时返回
/// 错误，错误带 `map projection` 上下文。
[[nodiscard]] std::expected<MapPoint, std::string>
project_map_point(const GeoLocation& location, MapProjection projection,
                  const MapViewport& viewport = {});

/// 经纬度折线 → 归一化地图坐标折线。
///
/// 逐点按 `project_map_point` 的规则投影；相邻点经度先按 360° 周期归一，
/// 若两点经度差超过 180°，把当前点经度调整 ±360° 使该段走较短弧。这样
/// 跨 ±180° 的折线在平面内保持连续，x 可超出 `[0, 1]`（不裁剪）。空折线
/// 返回空结果；任一点非法或视口非法返回错误。
[[nodiscard]] std::expected<std::vector<MapPoint>, std::string>
project_map_path(const std::vector<GeoLocation>& path,
                 MapProjection projection,
                 const MapViewport& viewport = {});

}  // namespace qizheng
