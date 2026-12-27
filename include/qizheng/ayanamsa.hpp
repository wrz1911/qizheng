#pragma once

#include <cstdint>
#include <expected>
#include <string>
#include <string_view>

#include "qizheng/western.hpp"

namespace qizheng {

/// 恒星黄道（sidereal zodiac）使用的 ayanamsa 体系。
///
/// 两个体系都以公开定义的参考历元与 ayanamsa 值作为锚点，再用 IAU 2006
/// （P03）总进动黄经从锚点传播到目标日期：
/// - `FaganBradley`：B1950.0 的 SVP 335°57′28″.64（等价 ayanamsa
///   24°02′31″.36），取字面 1950 年定义；
/// - `Lahiri`：J2000.0 的官方值 23°51′25″.53。
enum class AyanamsaSystem : std::uint8_t {
    FaganBradley,
    Lahiri,
};

/// ayanamsa 所对应的春分点：平春分点（不含章动）或真春分点。
///
/// `True` 在平值上加当前日期的 IAU 2000B 黄经章动 Δψ。若热带黄经来自
/// `apparent_geocentric_ecliptic` 等真位置，应使用 `True`；若输入是平
/// 黄经，则使用 `Mean`。这里只加黄经章动，不加方程差里除 Δψ 外的小项。
enum class AyanamsaKind : std::uint8_t {
    Mean,
    True,
};

/// ayanamsa 体系名称："Fagan/Bradley"、"Lahiri"；未知枚举值为空。
[[nodiscard]] std::string_view
ayanamsa_system_name(AyanamsaSystem system) noexcept;

/// ayanamsa 种类名称："平"、"真"；未知枚举值为空。
[[nodiscard]] std::string_view
ayanamsa_kind_name(AyanamsaKind kind) noexcept;

/// 求给定 TT 儒略日的 ayanamsa，单位度并归一到 [0, 360)。
///
/// 用参考锚点与 P03 总进动黄经多项式传播；`True` 另加 IAU 2000B 黄经
/// 章动。要求 `jd_tt` 有限、体系与种类均为已定义枚举值；不调用星历、
/// 不依赖 UT1 或 ΔT。错误带 `ayanamsa` 上下文。
[[nodiscard]] std::expected<double, std::string>
ayanamsa_deg(double jd_tt, AyanamsaSystem system,
             AyanamsaKind kind);

/// 由热带黄经求恒星黄经：`sidereal = normalize(tropical - ayanamsa)`。
///
/// `kind` 必须与输入的春分点一致：真位置用 `True`，平位置用 `Mean`。
/// 要求黄经与 TT 儒略日有限。不接入 `Chart`、盘种、应用或 LAP；见
/// [ADR-0216](../../docs/adr/0216-ayanamsa-sidereal-zodiac.md)。
[[nodiscard]] std::expected<double, std::string>
sidereal_longitude_deg(double tropical_longitude_deg, double jd_tt,
                       AyanamsaSystem system, AyanamsaKind kind);

/// 由恒星黄经反求热带黄经：`tropical = normalize(sidereal + ayanamsa)`。
[[nodiscard]] std::expected<double, std::string>
tropical_longitude_deg(double sidereal_longitude_deg, double jd_tt,
                       AyanamsaSystem system, AyanamsaKind kind);

}  // namespace qizheng

namespace qizheng::western {

/// 恒星黄道化后的本命盘与转换信息。
///
/// `chart` 的星体视黄经、星座/度数、星体视黄经速度、上升/中天与十二宫
/// 宫头均已换算为恒星黄经；`system`/`kind`/`ayanamsa_deg` 记录实际转换，
/// `ayanamsa_speed_deg_per_day` 为所用 ayanamsa 在 TT ±0.5 天的中心差分
/// 速率。
struct SiderealChart {
    Chart chart;
    AyanamsaSystem system;
    AyanamsaKind kind;
    double ayanamsa_deg;
    double ayanamsa_speed_deg_per_day;
};

/// 将热带 `Chart` 转换为恒星黄道盘。
///
/// 以 `chart.request.jd_tt` 与显式 `system`/`kind` 求 ayanamsa，并按
/// `normalize(longitude - ayanamsa)` 转换：十曜的视黄经、各曜的星座与
/// 星座内度数、视黄经速度（减去 ayanamsa 的 ±0.5 天中心差分速率，并
/// 重新设置逆行标志）、上升/中天与十二宫宫头。星体视黄经速度以外的
/// 运动字段、黄纬、落宫、`Chart::orientation`、`ChartRequest` 与
/// `Chart::aspects`（相位角距与容许度不随整体黄经平移改变）保持不变。
/// `True` 适用于真黄道/真春分点的 `build_chart` 输出，`Mean` 适用于平
/// 黄道输入。
///
/// 只使用 `chart.request.jd_tt`、`Chart` 中的黄经/速度与 ayanamsa；不
/// 调用星历、不修改 `Chart` 布局、传入的 `Chart` 或其他 API。需要
/// `jd_tt` 有限、`system`/`kind` 已定义、十曜黄经与速度、上升/中天及
/// 十二宫宫头均有限；错误带 `sidereal chart:` 上下文。见
/// [ADR-0231](../../docs/adr/0231-western-sidereal-chart.md)。
[[nodiscard]] std::expected<SiderealChart, std::string>
sidereal_chart(const Chart& chart, AyanamsaSystem system,
               AyanamsaKind kind);

}  // namespace qizheng::western
