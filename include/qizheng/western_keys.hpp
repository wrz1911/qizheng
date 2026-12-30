#pragma once

#include <expected>
#include <string>

#include "qizheng/ephemeris.hpp"
#include "qizheng/western.hpp"

namespace qizheng::western {

/// 真太阳弧（True Solar Arc in RA）时间键的一次映射结果。
///
/// 真太阳弧时间键（Placidus 键 / solar RA key）不用固定度数速率，而以
/// 太阳在次限推进中每天的真实赤经运动计时：顺向弧 `A > 0` 的目标太阳
/// 赤经为 `RA_sun + A`，逆向弧 `A < 0` 的目标太阳赤经为 `RA_sun − |A|`，
/// 在星历上分别向未来/过去求太阳视黄经到达该目标赤经所对应黄道黄经的
/// 时刻 `reach_jd_tdb`。星历经过天数幅值 `days = |reach − natal|` 按
/// “1 星历天 = 1 岁”直接作为年龄幅值，故 `years = sign(arc) * days`；
/// `event_jd_tdb` 是把该年龄再按 `year_days` 映射回人生时间轴的 TDB。
/// `reach_jd_tdb` 是星历上太阳视赤经连续推进到 `target_ra_deg` 的时刻
/// （可直接调 provider 核对太阳赤经同余于 `target_ra_deg` 且圈数正确），
/// `target_longitude_deg` 为该时刻的太阳实际视黄经（`[0,360)`）；
/// `reach_jd_tdb` 与人生时间轴上的 `event_jd_tdb` 区分。
struct TrueSolarArcMapping {
    double natal_jd_tdb = 0.0;
    double natal_sun_ra_deg = 0.0;
    double arc_deg = 0.0;
    double abs_arc_deg = 0.0;
    double target_ra_deg = 0.0;
    double target_longitude_deg = 0.0;
    double reach_jd_tdb = 0.0;
    double days = 0.0;
    double years = 0.0;
    double event_jd_tdb = 0.0;
};

/// 用星历 provider 按真太阳弧（RA 口径）把主限弧 `arc_deg` 映射为岁数。
///
/// `arc_deg` 正表示顺向（向星历未来找太阳）、负表示逆向（向星历过去找
/// 太阳，对应逆向次限推进计时）；支持有限 `0 ≤ |arc_deg| ≤ 36000`（约
/// 100 圈）。当 `arc_deg == 0` 时 `reach_jd_tdb == natal_jd_tdb`、
/// `days == years == 0`。需要 `natal_jd_tdb`、`natal_sun_ra_deg` 有限，
/// `obliquity_deg` 有限且在 `(0, 90)`，`year_days` 有限且大于 0。失败返回
/// 带 `true solar arc time key` 上下文的错误。本函数属于
/// `qizheng_ephemeris`。见
/// [ADR-0552](../../docs/adr/0552-western-true-solar-arc-key.md)。
[[nodiscard]] std::expected<TrueSolarArcMapping, std::string>
true_solar_arc_mapping(const EphemerisProvider& provider,
                       double natal_jd_tdb, double natal_sun_ra_deg,
                       double obliquity_deg, double arc_deg,
                       double year_days = 365.2422);

/// 由本命盘的太阳视位置与时刻构建真太阳弧时间映射；太阳黄经与黄纬须
/// 有限（黄纬在 `[-90, 90]`）。其余同显式参数重载。
[[nodiscard]] std::expected<TrueSolarArcMapping, std::string>
true_solar_arc_mapping(const EphemerisProvider& provider,
                       const Chart& chart, double arc_deg,
                       double year_days = 365.2422);

/// 一对正逆真太阳弧时间映射；`direct` 字段为正（年龄 `years >= 0`）、
/// `converse` 字段为负（年龄 `years <= 0`）。
struct TrueSolarArcPairMapping {
    TrueSolarArcMapping direct;
    TrueSolarArcMapping converse;
};

/// 将非负的主限直接弧与逆向弧（均须有限且在 `[0,360]` 或更大的非负有限
/// 角度，最大 `36000`）分别映射为顺向（`+direct_arc_deg`）与逆向
/// （`-converse_arc_deg`）真太阳弧时间键结果。输入为负或非法时返回带
/// `true solar arc time key` 上下文的错误。
[[nodiscard]] std::expected<TrueSolarArcPairMapping, std::string>
true_solar_arc_pair_mapping(const EphemerisProvider& provider,
                            const Chart& chart, double direct_arc_deg,
                            double converse_arc_deg,
                            double year_days = 365.2422);

}  // namespace qizheng::western
