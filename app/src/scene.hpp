#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "libliui/ui/theme.hpp"
#include "libliui/xun.hpp"
#include "view_model.hpp"

namespace qizheng::app {

/// 十一曜在界面上的分组颜色。仅用于 UI，不参与领域判断。
[[nodiscard]] libliui::ui::ThemeColor
chart_body_color(ChartBody body) noexcept;

/// 生成首版命盘场景：标题、命盘卡片、十一曜表、规则摘要与页脚。
[[nodiscard]] libliui::xun::Scene build_scene(const ChartViewModel& view);

/// 注册命盘与色点自定义叶子。
[[nodiscard]] bool register_chart_leaves(
    libliui::xun::DrawResources& resources, const ChartViewModel& view,
    const libliui::ui::Theme& theme);

}  // namespace qizheng::app
