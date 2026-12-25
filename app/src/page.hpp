#pragma once

#include "libliui/core/canvas.hpp"
#include "libliui/ui/theme.hpp"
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

/// 在给定区域绘制七政四余整页盘面；区域会先填入页面底色。
[[nodiscard]] libliui_result draw_qizheng_page(
    const libliui::core::Canvas& canvas, const libliui::core::Rect& area,
    const ChartViewModel& view, const libliui::ui::Theme& theme);

}  // namespace qizheng::app
