#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>

namespace qizheng {

/// 二十八宿，按传统顺序从角宿起。枚举值与 `detail` 中的数据表一致。
enum class Mansion : std::uint8_t {
    Jiao,   // 角
    Kang,   // 亢
    Di,     // 氐
    Fang,   // 房
    Xin,    // 心
    Wei1,   // 尾（GoodStar id: wei1）
    Ji,     // 箕
    Dou,    // 斗
    Niu,    // 牛
    Nv,     // 女
    Xu,     // 虚
    Wei2,   // 危
    Shi,    // 室
    Bi,     // 壁
    Kui,    // 奎
    Lou,    // 娄
    Wei3,   // 胃
    Mao,    // 昴
    Bi3,    // 毕
    Zi,     // 觜
    Shen,   // 参
    Jing,   // 井
    Gui,    // 鬼
    Liu,    // 柳
    Xing,   // 星
    Zhang,  // 张
    Yi,     // 翼
    Zhen,   // 轸
};

inline constexpr std::size_t kMansionCount = 28;

[[nodiscard]] std::string_view mansion_name(Mansion mansion) noexcept;
[[nodiscard]] std::string_view mansion_id(Mansion mansion) noexcept;

/// 宿制方案。当前只定义并实现了授时历黄道宿度；其他方案必须先明确
/// 定义后加入，不能按未说明含义的开关切换。
enum class MansionScheme {
    Shoushi,
};

struct MansionOptions {
    MansionScheme scheme = MansionScheme::Shoushi;
};

struct MansionPosition {
    Mansion mansion = Mansion::Jiao;
    /// 入宿度，360 度制（从该宿起点量起）。
    double degree = 0.0;
    /// 入宿度，古度（一周 365.2575 古度）。
    double ancient_degree = 0.0;
};

/// 把日期的地心视黄经换算为宿与入宿度。
///
/// 输入黄经必须是真黄道、真春分点（日期）下的视黄经；时间参数为 TDB
/// 儒略日。当前 `MansionScheme::Shoushi` 使用授时历黄道宿度。
[[nodiscard]] std::expected<MansionPosition, std::string>
locate_mansion(double apparent_ecliptic_longitude_deg, double jd_tdb,
               MansionOptions options = {});

/// 各宿起点在日期真黄道上的视黄经，索引与 `Mansion` 枚举顺序一致。
[[nodiscard]] std::expected<std::array<double, kMansionCount>, std::string>
mansion_start_longitudes_deg(double jd_tdb, MansionOptions options = {});

}  // namespace qizheng
