#pragma once

#include "libliui/core/canvas.hpp"
#include "libliui/ui/theme.hpp"
#include "view_model.hpp"

namespace qizheng::app {

/// 在给定圆心的页面坐标中绘制命盘环。
///
/// 环层自内向外为：命身摘要、十二支与人事宫、星曜位置与标签、二十八宿名
/// 与实际宿度、最外侧度数刻度。所有位置都按排盘的实际黄经绘制，不做等分
/// 装饰；文字配色沿用五行与命/身标记。
[[nodiscard]] libliui_result draw_chart_wheel_at(
    const libliui::core::Canvas& canvas, const ChartViewModel& view,
    const libliui::ui::Theme& theme, float cx, float cy,
    float outer_radius, float scale);

}  // namespace qizheng::app
