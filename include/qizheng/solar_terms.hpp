#pragma once

// 二十四节气（定气法，太阳地心视黄经每 15°）精确交接时刻与节气区间查询。
// 天文定义依据国家标准 GB/T 33661-2017（“一个回归年内 24 个太阳地心视黄经
// 等于 15° 整数倍的时刻的总称”）与香港天文台公开节气说明。求根使用
// `EphemerisProvider::apparent_geocentric_ecliptic(Body::Sun, jd_tdb)` 的日期
// 地心视黄经，与七政/西洋排盘视黄经同一归约口径；本头不暴露星历类型。

#include <array>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>

#include "qizheng/ephemeris.hpp"
#include "qizheng/ganzhi.hpp"

namespace qizheng {

/// 二十四节气枚举；按公历年内出现先后排列（小寒 = 0，冬至 = 23）。
enum class SolarTermKind : std::uint8_t {
    XiaoHan = 0,     // 小寒 285°（节）
    DaHan,           // 大寒 300°（中气）
    LiChun,          // 立春 315°（节）
    YuShui,          // 雨水 330°（中气）
    JingZhe,         // 惊蛰 345°（节）
    ChunFen,         // 春分 0°（中气）
    QingMing,        // 清明 15°（节）
    GuYu,            // 谷雨 30°（中气）
    LiXia,           // 立夏 45°（节）
    XiaoMan,         // 小满 60°（中气）
    MangZhong,       // 芒种 75°（节）
    XiaZhi,          // 夏至 90°（中气）
    XiaoShu,         // 小暑 105°（节）
    DaShu,           // 大暑 120°（中气）
    LiQiu,           // 立秋 135°（节）
    ChuShu,          // 处暑 150°（中气）
    BaiLu,           // 白露 165°（节）
    QiuFen,          // 秋分 180°（中气）
    HanLu,           // 寒露 195°（节）
    ShuangJiang,     // 霜降 210°（中气）
    LiDong,          // 立冬 225°（节）
    XiaoXue,         // 小雪 240°（中气）
    DaXue,           // 大雪 255°（节）
    DongZhi,         // 冬至 270°（中气）
};

inline constexpr std::size_t kSolarTermCount = 24;

/// 公历年内二十四节气表支持的公历年份范围（格里历通行后）。
inline constexpr int kSolarTermMinYear = 1583;
inline constexpr int kSolarTermMaxYear = 3000;

/// 节气中文名称（如“立春”“冬至”；未知枚举返回空串）。
[[nodiscard]] std::string_view solar_term_name(SolarTermKind kind) noexcept;

/// 节气对应的太阳地心视黄经度数（[0, 360)；未知枚举返回 NaN）。
[[nodiscard]] double solar_term_longitude_deg(SolarTermKind kind) noexcept;

/// 是否为十二“节”之一（立春、惊蛰、清明、立夏、芒种、小暑、立秋、白露、
/// 寒露、立冬、大雪、小寒），false 表示十二“中气”（雨水、春分、谷雨、小满、
/// 夏至、大暑、处暑、秋分、霜降、小雪、冬至、大寒）。
/// 注：英文资料常把中气称 major solar terms、把节称 minor solar terms，
/// 本库以 `is_jie`（是否十二节）消除歧义。
[[nodiscard]] bool solar_term_is_jie(SolarTermKind kind) noexcept;

/// 若 `kind` 是十二“节”之一，返回其起始的节气月支（立春寅、惊蛰卯、清明辰、
/// 立夏巳、芒种午、小暑未、立秋申、白露酉、寒露戌、立冬亥、大雪子、小寒丑）；
/// 若为中气或未知枚举返回 `std::nullopt`。
[[nodiscard]] std::optional<EarthlyBranch>
solar_term_jie_month_branch(SolarTermKind kind) noexcept;

/// 一个节气的精确交接时刻结果。
struct SolarTermMoment {
    SolarTermKind kind = SolarTermKind::XiaoHan;
    double target_longitude_deg = 285.0;
    double jd_tdb = 0.0;  ///< 交接 TDB 儒略日（星历视黄经求根）
};

/// 给定时刻所在的节气区间（区间均为左闭右开 `[start, end)`，即恰在节气
/// 交接瞬间即进入新节气区间）。
struct SolarTermInterval {
    double jd_tdb = 0.0;          ///< 输入时刻
    SolarTermMoment previous_term{};  ///< 上一节气（24 气总称，含中气）
    SolarTermMoment next_term{};      ///< 下一节气（24 气总称，含中气）
    SolarTermMoment previous_jie{};   ///< 上一“节”（十二节之一，即当前节气月起点）
    SolarTermMoment next_jie{};       ///< 下一“节”（下一节气月起点）
    EarthlyBranch jie_month_branch = EarthlyBranch::Yin;  ///< previous_jie 对应月支
    double days_since_previous_jie = 0.0;
    double days_to_next_jie = 0.0;
};

/// 求指定公历年份 `year`（1583..3000）中某节气的精确交接 TDB 儒略日。
///
/// 初值取该节气典型公历日期的格里历儒略日，在 ±6 天（必要时扩至 ±9 天）窗口内
/// 验证 `f = angle_diff(sun_apparent_lon, target)` 严格异号，再用二分/割线保护
/// 迭代求根至 `|f| < 1e-9` 度或区间宽度 `< 2e-9` 天（约 0.2 毫秒）；结果复算残差
/// 须 `< 1e-6` 度，且其公历 UT1 日期年份须等于 `year`。只调用
/// `provider.apparent_geocentric_ecliptic(Body::Sun, ...)`，不读 GMST 或系统时钟；
/// provider 报错（含超出星历覆盖年份）原样带上下文返回，不静默外推。错误前缀
/// `solar term`。见 [ADR-0573](../docs/adr/0573-solar-term-moments-and-intervals.md)。
[[nodiscard]] std::expected<SolarTermMoment, std::string>
solar_term_moment(const EphemerisProvider& provider, int year,
                  SolarTermKind kind);

/// 求指定公历年份 `year`（1583..3000）全部 24 节气交接时刻，按 `SolarTermKind`
/// 顺序（小寒 → 冬至）排列且 `jd_tdb` 严格递增。任一项失败整体报错（前缀 `solar term`）。
[[nodiscard]] std::expected<std::array<SolarTermMoment, kSolarTermCount>, std::string>
year_solar_terms(const EphemerisProvider& provider, int year);

/// 求时刻 `jd_tdb`（TDB 儒略日）所在的节气区间与当前节气月支。
/// 内部对所在公历年的 24 节气按需补算相邻年边界节气（最多 27 项）后定位，
/// 正确处理 1 月初小寒前（上一节为上年大雪、上一气含中气为上年冬至）与
/// 12 月冬至后（下一节为次年小寒）跨年情形。错误前缀 `solar term`。
[[nodiscard]] std::expected<SolarTermInterval, std::string>
solar_term_interval_at(const EphemerisProvider& provider, double jd_tdb);

}  // namespace qizheng
