#pragma once

#include "libliui/ui/theme.hpp"
#include "libliui/xun.hpp"
#include "view_model.hpp"

namespace qizheng::app {

/// 在自定义叶子中绘制命盘环、宿度刻度、十一曜与命宫命度。
[[nodiscard]] libliui_result draw_chart_wheel(
    libliui_core_canvas* target, const libliui::xun::SolvedNode& node,
    const ChartViewModel& view, const libliui::ui::Theme& theme);

}  // namespace qizheng::app
