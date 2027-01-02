#pragma once

// 行星与太阳的会合周期关键点搜索：内行星（水星、金星）上合/下合、
// 外行星（火、木、土、天、海、冥）合日/冲日，以及月球的朔（日月合）/望（日月冲）。
//
// 定义严格无流派分歧（现代球面天文与历算标准口径）：
// - 黄经口径（默认 `EclipticLongitude`）：以 provider 的当日地心视黄经差为判据，
//   合类为黄经差 `0° (mod 360°)`，冲类为 `180° (mod 360°)`。
// - 赤经口径（`RightAscension`）：按当日真黄赤交角将行星与太阳的视黄经黄纬转为
//   赤道视赤经（α = atan2(sin λ cos ε − tan β sin ε, cos λ)），以赤经差 `0°` 为合类、
//   `180°` 为冲类判据（部分传统星历表的“合”采用赤经相等口径，显式区分不混用）。
// - 内行星上合/下合分类采用**物理黄经相对角速度**不变量（不随所选搜索口径改变）：
//   上合（外合，Superior Conjunction）时内行星从太阳西侧顺行越到东侧，`d(λp−λsun)/dt > 0`；
//   下合（内合，Inferior Conjunction）时从太阳东侧逆行越到西侧，`d(λp−λsun)/dt < 0`。
//   水星与金星永不发生冲日，故内行星只搜索合类目标。
// - 只报告精确几何成合/冲时刻，不做大气折射、高度或肉眼可见性判断（可见性属
//   偕日升没与晨昏蒙影问题，需另按观测地点计算）。
// - 两个口径注意事项：① 赤经差曲线受黄纬投影调制，极端几何下个体会合周期在窗口
//   边界附近的事件数可与黄经口径相差（例如某次赤经合偏移后落入窗口之外），本函数
//   如实报告窗口内满足所选坐标判据的精确根，不做跨口径强行配对；② 本函数用
//   provider 的视位置（含光行时与周年光行差），与部分采用纯几何黄经发布的星历表
//   时刻存在约光行差常数（κ≈20.5″）折算的数分钟级差异（实测约 4~8 分钟）。

#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>
#include <vector>

#include "qizheng/ephemeris.hpp"

namespace qizheng {

/// 合日/冲日事件搜索所采用的相对坐标差口径。
enum class SunElongationFrame : std::uint8_t {
    EclipticLongitude,  ///< 黄经差口径（默认，对应视黄经合/冲）
    RightAscension,     ///< 赤道赤经差口径（αp − αsun）
};

/// 合日/冲日事件种类。
enum class SunElongationEventKind : std::uint8_t {
    SuperiorConjunction,  ///< 内行星上合（外合，水星/金星专属）
    InferiorConjunction,  ///< 内行星下合（内合，水星/金星专属）
    Conjunction,          ///< 外行星合日（或月球的朔/日月合）
    Opposition,           ///< 外行星冲日（或月球的望/日月冲）
};

/// 事件种类的通用名称（上合、下合、合日、冲日）；未知枚举返回空串。
[[nodiscard]] std::string_view
sun_elongation_event_kind_name(SunElongationEventKind kind) noexcept;

/// 结合具体星体的中文事件标签：
/// 水星/金星为“上合”“下合”；月球为“朔(日月合)”“望(日月冲)”；其余外行星为“合日”“冲日”。
[[nodiscard]] std::string sun_elongation_event_label(Body body,
                                                     SunElongationEventKind kind);

/// 一次精确的行星—太阳会合/冲事件。
struct SunElongationEvent {
    Body body = Body::Mercury;
    SunElongationEventKind kind = SunElongationEventKind::SuperiorConjunction;
    SunElongationFrame frame = SunElongationFrame::EclipticLongitude;
    double jd_tdb = 0.0;                 ///< 精确成合/冲时刻（TDB 儒略日）
    double longitude_deg = 0.0;          ///< 行星地心视黄经 [0, 360)
    double sun_longitude_deg = 0.0;      ///< 太阳地心视黄经 [0, 360)
    double right_ascension_deg = 0.0;    ///< 行星赤道视赤经 [0, 360)
    double sun_right_ascension_deg = 0.0;  ///< 太阳赤道视赤经 [0, 360)
    /// 行星与太阳的球面视位置角距 [0, 180]（黄经合时等于黄纬差绝对值等真实几何角距，
    /// 通常非零，与“经度差为 0”区分）。
    double separation_deg = 0.0;
    /// 所选坐标差（`frame`）在成合/冲时刻的相对角速度（度/天）。
    double angular_speed_diff_deg_per_day = 0.0;
    /// 行星地心视距离（天文单位 AU）。
    double distance_au = 0.0;
};

/// 搜索选项。
struct SunElongationOptions {
    SunElongationFrame frame = SunElongationFrame::EclipticLongitude;
    double step_days = 0.5;       ///< 粗扫步长 (0, 1] 天（默认 0.5 天）
    std::size_t max_events = 256;  ///< 最大返回事件数（须为正）
    bool include_conjunctions = true;  ///< 包含合类（上合/下合/合日/朔）
    bool include_oppositions = true;   ///< 包含冲类（外行星冲日/月球望；内行星恒不搜冲）
};

/// 在闭区间 `[start_jd_tdb, end_jd_tdb]` 内搜索指定星体与太阳的精确会合/冲事件。
///
/// 支持 `kBodyOrder` 十曜中除太阳外的九颗星体（月、水、金、火、木、土、天、海、冥）；
/// `start_jd_tdb < end_jd_tdb` 且窗口长度不超过 3660 天（10 年）。算法采用连续展开
/// 相对坐标差（步进用 `remainder(..., 360)` 消除 ±180°/±360° 回绕），对每个跨越目标
/// 子区间二分 60 次（子区间内单调收敛）。返回事件按 `jd_tdb` 升序；同一根在相邻区间
/// 端点重复命中时按 `1e-5` 天内去重。参数越界、窗口非法、provider 失败或事件数超过
/// `max_events` 时返回带 `sun elongation search: ` 前缀的错误。
[[nodiscard]] std::expected<std::vector<SunElongationEvent>, std::string>
find_sun_elongation_events(const EphemerisProvider& provider, Body body,
                           double start_jd_tdb, double end_jd_tdb,
                           const SunElongationOptions& options = {});

}  // namespace qizheng
