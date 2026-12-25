#pragma once

#include <expected>
#include <string>

#include "qizheng/mansion.hpp"

namespace qizheng {

/// 距星选择。
enum class MansionStarSet {
    /// 标准今距星（GoodStar 数据中的 standard）。
    Standard,
    /// 授时历觜、参两宿的异说；其余宿与 standard 相同。
    ShoushiHistorical,
};

/// 距星在日期真赤道/真春分点下的位置。
struct MansionStarPosition {
    double right_ascension_deg = 0.0;  ///< [0, 360)
    double declination_deg = 0.0;      ///< [-90, 90]
};

/// 距星位置。
///
/// 从 ICRS 历元 J2000 的星表位置出发，应用年自行、IAU 2006 岁差和
/// IAU 2000B 章动，返回日期的真赤道/真春分点坐标。当前不含周年光行差、
/// 视差、引力偏折，也不含径向速度引起的透视加速；这些效应在后续需要
/// 更高精度时另行加入。`jd_tdb` 为 TDB 儒略日。
[[nodiscard]] std::expected<MansionStarPosition, std::string>
mansion_star_position(Mansion mansion, double jd_tdb,
                      MansionStarSet set = MansionStarSet::Standard);

}  // namespace qizheng
