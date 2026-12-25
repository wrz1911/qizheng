#pragma once

#include <expected>
#include <string>

#include "libliui/core/canvas.hpp"
#include "libliui/ui/theme.hpp"
#include "view_model.hpp"

namespace qizheng::app {

/// 在给定圆心的页面坐标中绘制命盘环。
///
/// 环层自内向外为：命身摘要、十二支与人事宫、二十八宿名与实际宿度、
/// 星曜位置与标签、依落宫归并的神煞 99 表名称、大限起岁环与最外侧度数
/// 刻度。所有位置都按排盘的实际黄经与实际宿度绘制，不做等分装饰；
/// 文字配色沿用五行与命/身标记；神煞环按宫支分区，同一宫支内做无重叠
/// 的逐名排布。
[[nodiscard]] libliui_result draw_chart_wheel_at(
    const libliui::core::Canvas& canvas, const ChartViewModel& view,
    const libliui::ui::Theme& theme, float cx, float cy,
    float outer_radius, float scale);

/// 将大限虚岁年龄映射到大限起岁环上的屏幕顺时针角（度，未取模）。
///
/// 角度以命宫段的起始边界为基准；十二段按 `limit_ranges` 的年龄区间在
/// 各宫界内线性插值。它只服务于起岁环的虚岁年格刻度，不是行限度数，
/// 也不包含当前流年选择、顶度或流年星。年龄超出大限区间时返回错误。
[[nodiscard]] std::expected<double, std::string>
limit_ring_age_angle(const ChartViewModel& view, double age);

}  // namespace qizheng::app
