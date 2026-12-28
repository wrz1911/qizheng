#pragma once

#include <cstdint>
#include <expected>
#include <string>
#include <string_view>

#include "qizheng/ayanamsa_types.hpp"
#include "qizheng/western.hpp"

namespace qizheng {

/// ayanamsa 体系名称："Fagan/Bradley"、"Lahiri"、"Krishnamurti"、"Raman"、"Yukteshwar"、"Usha/Shashi"、"De Luce"、"Hipparchos"、"Sassanian"、"Babylonian/Britton"、"Vettius Valens"、"Suryasiddhanta"、"Suryasiddhanta, mean Sun"、"Aryabhata"、"Aryabhata, mean Sun"、"SS Revati"、"SS Citra"、"Babylonian/Kugler 1"、"Babylonian/Kugler 2"、"Babylonian/Kugler 3"、"Babylonian/Huber"、"Babylonian/Eta Piscium"、"Babylonian/Aldebaran = 15 Tau"、"J2000"、"J1900"、"B1950"、"Aryabhata 522"、"Lahiri 1940"、"Lahiri VP285"、"Krishnamurti-Senthilathiban"、"Lahiri ICRC"、"Skydram (Mardyks)"、"Galactic Equator (Fiorenza)"、"Djwhal Khul"、"J.N. Bhasin"；未知枚举值为空。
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

/// 由用户自定义锚点求 ayanamsa。
///
/// 公式为 `normalize(anchor.ayanamsa_deg + P03(jd_tt) −
/// P03(anchor.jd_tt) + (kind == True ? Δψ(jd_tt) : 0))`，其中 P03 为
/// IAU 2006 总进动黄经、Δψ 为 IAU 2000B 黄经章动；与系统重载使用同一
/// 传播与章动模型。要求 `jd_tt`、`anchor.jd_tt`、`anchor.ayanamsa_deg`
/// 有限且 `kind` 已定义；不调用星历、不依赖 UT1/ΔT。错误带 `ayanamsa`
/// 上下文。
[[nodiscard]] std::expected<double, std::string>
ayanamsa_deg(double jd_tt, const AyanamsaAnchor& anchor,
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

/// 由用户自定义锚点求恒星黄经：`normalize(tropical - ayanamsa)`。
///
/// 黄经须有限；锚点与 `kind` 规则同 `ayanamsa_deg(jd_tt, anchor, kind)`；
/// 错误带 `sidereal longitude` 上下文。
[[nodiscard]] std::expected<double, std::string>
sidereal_longitude_deg(double tropical_longitude_deg, double jd_tt,
                       const AyanamsaAnchor& anchor,
                       AyanamsaKind kind);

/// 由用户自定义锚点求热带黄经：`normalize(sidereal + ayanamsa)`。
///
/// 黄经须有限；锚点与 `kind` 规则同上；错误带 `tropical longitude`
/// 上下文。
[[nodiscard]] std::expected<double, std::string>
tropical_longitude_deg(double sidereal_longitude_deg, double jd_tt,
                       const AyanamsaAnchor& anchor,
                       AyanamsaKind kind);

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

/// 以用户自定义锚点得到的恒星黄道盘与转换信息。
///
/// `chart` 的星体视黄经、星座/度数、视黄经速度、上升/中天与十二宫宫头
/// 均已按 `normalize(longitude − ayanamsa)` 换算；
/// `chart.request.options.sidereal` 置为 `enabled=true`、`kind=kind`、
/// `anchor=anchor`（`system` 保留输入值，anchor 优先）。`anchor` 与 `kind`
/// 回显所用定义；`ayanamsa_deg` 为目标时刻值，
/// `ayanamsa_speed_deg_per_day` 为 TT ±0.5 天中心差分速率。
struct AnchoredSiderealChart {
    Chart chart;
    AyanamsaAnchor anchor;
    AyanamsaKind kind;
    double ayanamsa_deg;
    double ayanamsa_speed_deg_per_day;
};

/// 将热带 `Chart` 转换为用户自定义锚点的恒星黄道盘。
///
/// 以 `chart.request.jd_tt`、`anchor` 与 `kind` 调用
/// `ayanamsa_deg(jd_tt, anchor, kind)` 求 ayanamsa，并按
/// `sidereal_chart(chart, system, kind)` 相同规则换算十曜黄经、星座/度数、
/// 视黄经速度（减 ayanamsa 中心差分速率并重设逆行）、上升/中天与十二宫
/// 宫头；黄纬、落宫、`Chart::orientation`、`ChartRequest` 其他字段与
/// `Chart::aspects` 保留。输入 `request.options.sidereal.enabled` 已为真时
/// 返回错误；`jd_tt`、锚点两项、`kind`、十曜黄经/速度、上升/中天与宫头
/// 须有限/合法；错误带 `sidereal chart` 上下文。不调用星历、不修改传入
/// `Chart`。
[[nodiscard]] std::expected<AnchoredSiderealChart, std::string>
sidereal_chart(const Chart& chart, const AyanamsaAnchor& anchor,
               AyanamsaKind kind);

/// 将热带 `Chart` 转换为恒星黄道盘。
///
/// 以 `chart.request.jd_tt` 与显式 `system`/`kind` 求 ayanamsa，并按
/// `normalize(longitude - ayanamsa)` 转换：十曜的视黄经、各曜的星座与
/// 星座内度数、视黄经速度（减去 ayanamsa 的 ±0.5 天中心差分速率，并
/// 重新设置逆行标志）、上升/中天与十二宫宫头。星体视黄经速度以外的
/// 运动字段、黄纬、落宫、`Chart::orientation`、`ChartRequest` 除
/// `options.sidereal` 外的字段与 `Chart::aspects`（相位角距与容许度不随
/// 整体黄经平移改变）保持不变；成功结果的
/// `request.options.sidereal` 设为 `{true, system, kind}`。`True` 适用于
/// 真黄道/真春分点的 `build_chart` 输出，`Mean` 适用于平黄道输入。
///
/// 若输入 `request.options.sidereal.enabled` 已为真，返回错误以避免重复
/// 扣除 ayanamsa。只使用 `chart.request.jd_tt`、`Chart` 中的黄经/速度与
/// ayanamsa；不调用星历、不修改 `Chart` 布局、传入的 `Chart` 或其他
/// API。需要 `jd_tt` 有限、`system`/`kind` 已定义、十曜黄经与速度、
/// 上升/中天及十二宫宫头均有限；错误带 `sidereal chart:` 上下文。见
/// [ADR-0231](../../docs/adr/0231-western-sidereal-chart.md) 与
/// [ADR-0232](../../docs/adr/0232-western-chart-options-sidereal-mode.md)。
[[nodiscard]] std::expected<SiderealChart, std::string>
sidereal_chart(const Chart& chart, AyanamsaSystem system,
               AyanamsaKind kind);

}  // namespace qizheng::western
