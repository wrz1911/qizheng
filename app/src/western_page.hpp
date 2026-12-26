#pragma once

#include <optional>
#include <string>

#include "libliui/core/canvas.hpp"
#include "libliui/ui/theme.hpp"
#include "western_view_model.hpp"

namespace qizheng::app {

/// 在给定区域绘制西洋本命盘整页；区域会先填入页面底色。
[[nodiscard]] libliui_result draw_western_page(
    const libliui::core::Canvas& canvas, const libliui::core::Rect& area,
    const WesternViewModel& view, const libliui::ui::Theme& theme);

/// 绘制比较盘整页：两张本命盘各自独立，左右并列。
[[nodiscard]] libliui_result draw_western_comparison_page(
    const libliui::core::Canvas& canvas, const libliui::core::Rect& area,
    const WesternComparisonViewModel& view,
    const libliui::ui::Theme& theme);

/// 返回窗口坐标处命中的西洋单/双轮星曜点击提示文本；按当前页面几何
/// 的星曜圆点（单轮 0.71R，双轮内圈 0.60R、外圈 0.74R）命中，包含
/// 本命福点或对应外圈福点；比较盘双列不在本函数范围。
[[nodiscard]] std::optional<std::string> western_body_tip_at(
    const WesternViewModel& view, const libliui::core::Rect& area,
    float x, float y);

/// 返回比较盘左右两列星曜圆点的点击提示文本；按比较盘双列轮盘几何
/// 命中，命中文本带“第一盘”或“第二盘”前缀。
[[nodiscard]] std::optional<std::string>
western_comparison_body_tip_at(
    const WesternComparisonViewModel& view,
    const libliui::core::Rect& area, float x, float y);

}  // namespace qizheng::app
