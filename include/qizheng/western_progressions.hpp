#pragma once

#include <expected>
#include <string>
#include <utility>

#include "qizheng/ephemeris.hpp"
#include "qizheng/western.hpp"

namespace qizheng::western {

/// 次限推运盘结果：时间键映射与在推进时刻重建的星盘。
struct SecondaryProgressionChart {
    SecondaryProgressionMoment moment{};
    Chart chart;

    SecondaryProgressionChart(
        SecondaryProgressionMoment moment_value,
        Chart chart_value)
        : moment(std::move(moment_value)),
          chart(std::move(chart_value)) {}
};

/// 由本命盘与目标时刻构建次限推运盘。
///
/// 先用 `SecondaryProgressionOptions` 调用
/// `secondary_progression_moment` 求推进 TDB；目标早于本命是否允许由
/// `options.allow_converse` 决定。推进年龄为 0 时沿用本命请求的 UT1/TT
/// （避免 ΔT 往返误差），否则由推进 TDB 反算 UT1/TT；随后以推进 TDB、
/// UT1/TT、本命地点与本命 `ChartOptions` 调用 `build_chart`，星体位置/
/// 速度、上升/中天、宫头、落宫与相位均按推进时刻重算。
///
/// 只使用 `natal.request` 的 TDB、地点与 `ChartOptions`，不读取本命盘
/// 已算出的星体/宫头/相位，不修改 `natal`。目标非有限、时间键错误、
/// UT1/TT 换算失败、provider 或排盘失败时返回错误，错误带
/// `secondary progression chart` 上下文。不处理主限、太阳弧、三限、
/// 返照、推运相位搜索、解释文本、盘面或 LAP。
/// 本函数需要 TT/UT1/TDB 换算与星历，声明位于本头文件、实现属于
/// `qizheng_ephemeris`；仅链接 `Qizheng::Core` 时不可用。
[[nodiscard]] std::expected<SecondaryProgressionChart, std::string>
build_secondary_progression_chart(
    const EphemerisProvider& provider,
    const Chart& natal,
    double target_jd_tdb,
    const SecondaryProgressionOptions& options = {});

/// 三限推运盘结果：T I 时间键映射与在推进时刻重建的星盘。
struct TertiaryProgressionChart {
    TertiaryProgressionMoment moment{};
    Chart chart;

    TertiaryProgressionChart(
        TertiaryProgressionMoment moment_value,
        Chart chart_value)
        : moment(std::move(moment_value)),
          chart(std::move(chart_value)) {}
};

/// 由本命盘与目标时刻构建三限推运（T I）盘。
///
/// 先用 `TertiaryProgressionOptions` 调用
/// `tertiary_progression_moment` 求推进 TDB；目标早于本命是否允许由
/// `options.allow_converse` 决定。推进年龄月数为 0 时沿用本命请求的
/// UT1/TT，否则由推进 TDB 反算 UT1/TT；随后以推进 TDB、UT1/TT、本命
/// 地点与本命 `ChartOptions` 调用 `build_chart`。不生成三限→本命相位
/// 搜索事件，不修改 `natal`；主限、太阳弧、T II/minor/quaternary 推运、
/// 返照、解释文本、盘面或 LAP 均不在本函数范围。
///
/// 目标非有限、时间键错误（含默认拒绝目标早于本命）、UT1/TT 换算失败、
/// provider 或排盘失败时返回错误，错误带 `tertiary progression chart`
/// 上下文。本函数需要 TT/UT1/TDB 换算与星历，声明位于本头文件、实现
/// 属于 `qizheng_ephemeris`；仅链接 `Qizheng::Core` 时不可用。
[[nodiscard]] std::expected<TertiaryProgressionChart, std::string>
build_tertiary_progression_chart(
    const EphemerisProvider& provider,
    const Chart& natal,
    double target_jd_tdb,
    const TertiaryProgressionOptions& options = {});

/// T II/minor 推运盘结果：时间键映射与在推进时刻重建的星盘。
struct TertiaryIIProgressionChart {
    TertiaryIIProgressionMoment moment{};
    Chart chart;

    TertiaryIIProgressionChart(
        TertiaryIIProgressionMoment moment_value,
        Chart chart_value)
        : moment(std::move(moment_value)),
          chart(std::move(chart_value)) {}
};

/// 由本命盘与目标时刻构建 T II/minor 推运盘。
///
/// 先用 `TertiaryIIProgressionOptions` 调用
/// `tertiary_ii_progression_moment` 求推进 TDB；目标早于本命是否允许由
/// `options.allow_converse` 决定。推进年龄年数为 0 时沿用本命请求的
/// UT1/TT，否则由推进 TDB 反算 UT1/TT；随后以推进 TDB、UT1/TT、本命
/// 地点与本命 `ChartOptions` 调用 `build_chart`。不生成 T II→本命相位
/// 搜索事件，不修改 `natal`；主限、太阳弧、T I、次限、返照、解释文本、
/// 盘面或 LAP 均不在本函数范围。
///
/// 目标非有限、时间键错误（含默认拒绝目标早于本命）、UT1/TT 换算失败、
/// provider 或排盘失败时返回错误，错误带 `tertiary II progression chart`
/// 上下文。本函数需要 TT/UT1/TDB 换算与星历，声明位于本头文件、实现
/// 属于 `qizheng_ephemeris`；仅链接 `Qizheng::Core` 时不可用。
[[nodiscard]] std::expected<TertiaryIIProgressionChart, std::string>
build_tertiary_ii_progression_chart(
    const EphemerisProvider& provider,
    const Chart& natal,
    double target_jd_tdb,
    const TertiaryIIProgressionOptions& options = {});

}  // namespace qizheng::western
