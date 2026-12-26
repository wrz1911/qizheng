#pragma once

#include <expected>
#include <string>

#include "qizheng/ephemeris.hpp"
#include "qizheng/geo.hpp"
#include "qizheng/western.hpp"

namespace qizheng::western {

/// 戴维森盘的一侧出生输入：显式 UT1 瞬时与出生地点。
///
/// `jd_ut1` 使用项目的 UT1（Universal Time）口径；不接收民用日期、时区或
/// DST，调用方须先在输入层把本地时间换算为同一 UT1 瞬时。地点经度东经
/// 为正、纬度北纬为正。
struct DavisonBirth {
    double jd_ut1 = 0.0;
    GeoLocation location{};
};

/// 戴维森盘选项；`chart_options` 决定中点时刻/地点下的宫制与相位容许度。
struct DavisonOptions {
    ChartOptions chart_options{};
};

/// 由两侧出生输入构建戴维森关系盘（Davison time-space midpoint chart）。
///
/// 时间中点取两侧显式 `jd_ut1` 的算术平均，再用离线 ΔT 年表反算 TT 与
/// TDB；空间中点取两侧纬度的算术平均与经度的较短弧平均（两侧经度恰差
/// 180° 时取归一化算术平均，与组合盘/独立中点表的较短弧中点规则相同）。
/// 随后以该时刻、地点与 `options.chart_options` 调用 `build_chart`，得到
/// 一张真实时刻和地点的星盘。两方输入的 `jd_ut1` 与 `location` 之外的字段
/// 不使用；结果星的星体位置、速度、宫位与相位均按中点时刻/地点重算。
///
/// 非有限 UT1、经纬度非法、UT1 年份超出 1..3000、时间换算失败、provider
/// 失败或中点地点下排盘失败（如极区 Placidus）时返回错误；错误带
/// `davison chart` 上下文。不实现时区/DST/UTC 输入、城市库、大圆空间中点
/// 变体、马盘（本头文件下方 `build_marks_chart` 单独提供）、戴维森的
/// 推运/返照变体、解释文本、盘种、界面或 LAP。
/// 本函数需要 TT/UT1/TDB 换算，声明位于本头文件、实现属于
/// `qizheng_ephemeris`；仅链接 `Qizheng::Core` 时不可用。
[[nodiscard]] std::expected<Chart, std::string>
build_davison_chart(const EphemerisProvider& provider,
                    const DavisonBirth& first,
                    const DavisonBirth& second,
                    const DavisonOptions& options = {});

/// 由一方本命盘与戴维森关系盘构建该方的马盘（Marks chart）。
///
/// 公开定义把马盘描述为“本命盘与戴维森关系盘再做一次戴维森中点盘”：
/// 时间取两盘的显式 UT1 平均，再反算 TT/TDB；空间取纬度算术平均与
/// 经度较短弧平均；随后按 `options.chart_options` 调用 `build_chart`。
/// 两方各得一张马盘，分别以各自本命与同一关系盘调用本函数。
///
/// 只使用 `natal` 与 `relationship` 的 `request.jd_ut1` 与 `location`，
/// 不读取其他时刻字段或各自 `ChartOptions`；`relationship` 应为
/// `build_davison_chart` 的结果，本函数无法验证其来源。错误边界同
/// `build_davison_chart`，错误带 `marks chart` 上下文。不实现民用时/
/// 时区、关系盘或马盘的推运/返照变体、解释文本、盘种、界面或 LAP。
/// 本函数需要 TT/UT1/TDB 换算，声明位于本头文件、实现属于
/// `qizheng_ephemeris`；仅链接 `Qizheng::Core` 时不可用。
[[nodiscard]] std::expected<Chart, std::string>
build_marks_chart(const EphemerisProvider& provider,
                  const Chart& natal,
                  const Chart& relationship,
                  const DavisonOptions& options = {});

}  // namespace qizheng::western
