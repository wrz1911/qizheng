#pragma once

#include "libliui/ui/theme.hpp"
#include "libliui/xun.hpp"
#include "view_model.hpp"

namespace qizheng::app {

/// 十一曜在界面上的分组颜色。仅用于 UI，不参与领域判断。
[[nodiscard]] libliui::ui::ThemeColor
chart_body_color(ChartBody body) noexcept;

/// 生成单页排盘场景。整页只由一个自定义 Canvas 叶子组成。
[[nodiscard]] libliui::xun::Scene build_scene();

}  // namespace qizheng::app
