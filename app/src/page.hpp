#pragma once

#include "libliui/core/canvas.hpp"
#include "libliui/ui/theme.hpp"
#include "libliui/xun.hpp"
#include "view_model.hpp"

namespace qizheng::app {

/// 整页排盘的基准坐标。页面内容按该尺寸排版，再等比缩放到窗口。
inline constexpr float kPageBaseWidth = 1640.0f;
inline constexpr float kPageBaseHeight = 900.0f;

/// 页面在窗口内容区域中的缩放与居中偏移。
struct PageViewport {
    float x = 0.0f;
    float y = 0.0f;
    float scale = 1.0f;
};

/// 把基准页面等比放入给定内容区域；不改变长宽比。
[[nodiscard]] PageViewport fit_page_viewport(float width,
                                             float height) noexcept;

/// 单页排盘叶子：整页浅色盘面、圆环与两侧常显信息块。
[[nodiscard]] libliui_result draw_chart_page(
    libliui_core_canvas* target, const libliui::xun::SolvedNode& node,
    const ChartViewModel& view, const libliui::ui::Theme& theme);

}  // namespace qizheng::app
