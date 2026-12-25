#pragma once

#include "libliui/core/canvas.hpp"
#include "libliui/ui/theme.hpp"
#include "western_view_model.hpp"

namespace qizheng::app {

/// 在给定区域绘制西洋本命盘整页；区域会先填入页面底色。
[[nodiscard]] libliui_result draw_western_page(
    const libliui::core::Canvas& canvas, const libliui::core::Rect& area,
    const WesternViewModel& view, const libliui::ui::Theme& theme);

}  // namespace qizheng::app
