#pragma once

#include <array>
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

/// 现代 360° 宿度的各宿起点（日期真黄道/真春分点视黄经）。
///
/// 以 28 颗标准今距星（`MansionStarSet::Standard`）的日期真赤道位置
/// （`mansion_star_position`：J2000 ICRS 星表位置 + 年自行 + IAU 2006
/// 岁差 + IAU 2000B 章动，不含周年光行差/视差/引力偏折/透视加速）经日期
/// 真黄赤交角（`earth_orientation`）转为真黄道视黄经，作为各宿起点；
/// 索引与 `Mansion` 枚举顺序一致。授时历觜/参异说的历史距星集在现代黄经
/// 下觜、参次序互换，不能按宿序构成 360° 宿界，因此本口径只采用标准
/// 今距星集，不提供该异说变体。要求 `jd_tdb` 有限、TDB→UT1/TT 与地球
/// 定向成功、距星位置有限；各宿界须按宿序递增（每段宽度为正）且合计
/// 360°，否则返回错误，错误带 `modern mansion start longitudes` 上下文。
/// 不修改既有授时历 `locate_mansion`/`mansion_start_longitudes_deg`，
/// 不读取 `Chart`，实现位于 `qizheng_ephemeris`（仅链接 `Qizheng::Core`
/// 时不可用）；不包含其他星表、其他岁差口径、页面或 LAP。
[[nodiscard]] std::expected<std::array<double, kMansionCount>, std::string>
modern_mansion_start_longitudes_deg(double jd_tdb);

/// 把日期真黄道视黄经归入现代 360° 宿度。
///
/// 每宿从其距星的现代黄经起点沿黄经递增方向到下一宿起点：起点属于该宿、
/// 终点属于下一宿（边界 1e-12° 内归到起点）。返回宿、360 度制入宿度
/// 与古度（`degree × 365.2575 / 360`）。要求黄经与 `jd_tdb` 有限，其余
/// 校验同 `modern_mansion_start_longitudes_deg`（同样只采用标准今距星集）；
/// 不被任何宿区间覆盖时返回错误（带 `modern mansion position` 上下文）。
/// 不读取 `Chart`、不修改既有宿度 API；不包含其他星表、其他岁差口径、
/// 页面或 LAP。
[[nodiscard]] std::expected<MansionPosition, std::string>
locate_modern_mansion(double apparent_ecliptic_longitude_deg,
                      double jd_tdb);

}  // namespace qizheng
