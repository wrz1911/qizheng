#pragma once

// 行星距角、行星相位（圆面照亮比例/相位角）与赤道视直径，以及内行星（水星、金星）
// 东大距/西大距精确时刻搜索（位于 `qizheng_core`）。
//
// 公式与口径来源（公版球面天文与 NASA 公开物理常数）：
// - 球面距角/角距：行星与太阳视方向的球面角距 `sep`（`acos` 余弦定理，[0, 180]）；
//   黄经距角 `D = remainder(λp − λsun, 360)`（(-180, 180]，正为太阳以东、负为太阳以西）。
// - 相位角 `i`（Sun–Planet–Earth 夹角，顶点在行星）：取太阳地心距离 R、行星地心距离 Δ、
//   角距 sep，由余弦定理求行星到太阳距离 r = √(Δ² + R² − 2ΔR cos(sep))，再
//   cos(i) = (r² + Δ² − R²)/(2rΔ)（Meeus《Astronomical Algorithms》第 41 章）。
// - 圆面几何照亮比例 `illuminated_fraction = (1 + cos i)/2`（下合 0、上合/冲日 1、i=90° 时 0.5），
//   与既有 `MoonIllumination` 同一公式惯例；不含大气散射/相位反常亮度改正或星等。
// - 赤道视直径 `apparent_diameter_arcsec = 2·asin(R_eq / distance_km)·(180/π)·3600`：
//   半径取 NASA Planetary Fact Sheet 赤道半径（月球取平均半径 1737.4 km 与既有食模型一致；
//   木星/土星按 1 bar 赤道半径，不含土星环）。大距时的半相照亮比例由 (1+cos i)/2 精确给出。

#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "qizheng/ephemeris.hpp"

namespace qizheng {

/// 天体赤道半径（km）：支持十曜（含太阳 695700 km；月球取 1737.4 km 与既有食模型一致）；
/// `Body::Earth` 或非法枚举返回 `std::nullopt`。
[[nodiscard]] std::optional<double>
planetary_equatorial_radius_km(Body body) noexcept;

/// 由距离（km）计算赤道视圆面直径（角秒）：`2·asin(R_eq / distance_km)`。
/// 半径不受支持、距离非有限或 `distance_km <= R_eq` 时返回 `std::nullopt`。
[[nodiscard]] std::optional<double>
planetary_apparent_diameter_arcsec(Body body, double distance_km) noexcept;

/// 给定时刻行星相对太阳的距角、相位与视直径状态。
struct PlanetaryPhaseState {
    Body body = Body::Mercury;
    double jd_tdb = 0.0;
    /// 有符号黄经距角 remainder(λp − λsun, 360)，范围 (-180, 180]，正为东、负为西。
    double longitude_elongation_deg = 0.0;
    /// 球面视位置角距 [0, 180]（°）。
    double angular_separation_deg = 0.0;
    /// 相位角（行星处看太阳与地球的张角）[0, 180]（°）。
    double phase_angle_deg = 0.0;
    /// 圆面照亮比例 `(1 + cos i)/2`，[0, 1]。
    double illuminated_fraction = 0.0;
    /// 赤道视圆面直径（角秒）。
    double apparent_diameter_arcsec = 0.0;
    /// 行星地心距离（AU）。
    double distance_au = 0.0;
    /// 太阳地心距离（AU）。
    double sun_distance_au = 0.0;
    /// 行星到太阳距离（AU）。
    double planet_sun_distance_au = 0.0;
};

/// 求非太阳九颗十曜星体（月、水、金、火、木、土、天、海、冥）在 `jd_tdb` 的距角与相位状态。
/// 使用 provider 的地心视位置（含光行时/周年光行差的视黄经黄纬及返回的地心距离），
/// 不做折射、高度或星等计算。错误带 `planetary phase: ` 前缀。
[[nodiscard]] std::expected<PlanetaryPhaseState, std::string>
planetary_phase_at(const EphemerisProvider& provider, Body body, double jd_tdb);

/// 大距极值口径。
enum class ElongationMeasure : std::uint8_t {
    LongitudeDifference,  ///< 黄经距角极值口径（默认，大英百科全书与经典历书定义）
    AngularSeparation,    ///< 球面视位置角距极值口径
};

/// 大距方向：东大距（太阳以东极大值，昏星傍晚可见）与西大距（太阳以西极大值，晨星黎明可见）。
enum class GreatestElongationKind : std::uint8_t {
    Eastern,
    Western,
};

[[nodiscard]] std::string_view
greatest_elongation_kind_name(GreatestElongationKind kind) noexcept;

/// 一次内行星大距事件。
struct GreatestElongationEvent {
    Body body = Body::Mercury;
    GreatestElongationKind kind = GreatestElongationKind::Eastern;
    ElongationMeasure measure = ElongationMeasure::LongitudeDifference;
    double jd_tdb = 0.0;                    ///< 极值时刻 TDB
    double longitude_elongation_deg = 0.0;  ///< 极值时带符号黄经距角（东正西负）
    double angular_separation_deg = 0.0;    ///< 极值时球面角距
    double phase_angle_deg = 0.0;           ///< 极值时相位角
    double illuminated_fraction = 0.0;      ///< 极值时照亮比例
    double apparent_diameter_arcsec = 0.0;  ///< 极值时赤道视直径（角秒）
    double distance_au = 0.0;               ///< 极值时地心距离 AU
};

/// 大距搜索选项。
struct GreatestElongationOptions {
    ElongationMeasure measure = ElongationMeasure::LongitudeDifference;
    double step_days = 0.25;         ///< 粗扫步长 (0, 1] 天（默认 0.25 天）
    std::size_t max_events = 64;     ///< 最大返回事件数（须为正）
    bool include_east = true;        ///< 包含东大距
    bool include_west = true;        ///< 包含西大距
};

/// 在闭区间 `[start_jd_tdb, end_jd_tdb]` 内搜索水星或金星的大距精确时刻。
///
/// 大距是内行星专有概念，仅支持 `Body::Mercury` 与 `Body::Venus`。算法先以 `step_days`
/// 粗扫，只在离散网格点构成局部极峰（前后邻居值不超过中心且至少一个严格小于）且位于
/// 对应半平面（东大距黄经距角 > 0，西大距 < 0）的粗邻域 `[t_{k-1}, t_{k+1}]` 内，对该邻域
/// 目标量（黄经口径下东取 `D`、西取 `−D`；球面口径下均取角距 `sep`）的中心差分导数做 50 次
/// 二分（步长 0.001 天，突破纯函数值黄金分割的 sqrt(ε) 舍入平台，极值时刻精度优于 1e-10 天）。
/// 紧邻窗口两端不足一个粗扫间隔的边缘极值不强行报告（保证每个报告的大距都在窗口内为真实
/// 局部极值）。结果按 `jd_tdb` 升序并按 `1e-4` 天内去重。错误带 `greatest elongation search: ` 前缀。
[[nodiscard]] std::expected<std::vector<GreatestElongationEvent>, std::string>
find_greatest_elongation_events(const EphemerisProvider& provider, Body body,
                                double start_jd_tdb, double end_jd_tdb,
                                const GreatestElongationOptions& options = {});

}  // namespace qizheng
