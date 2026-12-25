#pragma once

namespace qizheng {

/// 地理坐标。经度东经为正，纬度北纬为正，单位均为度。
struct GeoLocation {
    double latitude_deg = 0.0;
    double longitude_deg = 0.0;
};

}  // namespace qizheng
