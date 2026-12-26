#pragma once

#include <optional>
#include <string>

#include "libliui/core/canvas.hpp"
#include "libliui/ui/theme.hpp"
#include "wheel_tip.hpp"
#include "western_view_model.hpp"

namespace qizheng::app {

/// 在给定区域绘制西洋本命盘整页；区域会先填入页面底色。
[[nodiscard]] libliui_result draw_western_page(
    const libliui::core::Canvas& canvas, const libliui::core::Rect& area,
    const WesternViewModel& view, const libliui::ui::Theme& theme,
    std::vector<WheelTipRegion>* body_regions = nullptr);

/// 绘制比较盘整页：两张本命盘各自独立，左右并列。
[[nodiscard]] libliui_result draw_western_comparison_page(
    const libliui::core::Canvas& canvas, const libliui::core::Rect& area,
    const WesternComparisonViewModel& view,
    const libliui::ui::Theme& theme,
    std::vector<WheelTipRegion>* body_regions = nullptr);

/// 返回窗口坐标处命中的西洋单/双轮星曜点击提示文本；按当前页面几何
/// 的星曜圆点（单轮 0.71R，双轮内圈 0.60R、外圈 0.74R）命中，包含
/// 本命福点或对应外圈福点；比较盘双列不在本函数范围。
[[nodiscard]] std::optional<std::string> western_body_tip_at(
    const WesternViewModel& view, const libliui::core::Rect& area,
    float x, float y);

/// 返回窗口坐标处命中的西洋星座带或宫位环提示文本。星座带
/// （`0.83R–1.0R`）显示“星座 · 星座名 · 宫支 · 宫主 · 卦”；宫位环
/// （`0.74R–0.83R`）按宫头扇区显示“宫位 · 宫名 · 宫头 · 宫支 · 宫主 ·
/// 卦”。不命中更内侧的星曜或相位区域。
[[nodiscard]] std::optional<std::string> western_ring_tip_at(
    const WesternViewModel& view, const libliui::core::Rect& area,
    float x, float y);

/// 返回窗口坐标处命中的西洋上升/中天标记提示文本；命中上升/中天标签
/// 半径 `0.36R` 或内缘圆点 `0.40R`，显示“上升 · 星座度数”或
/// “中天 · 星座度数”；不命中更外侧的星曜或环层。
[[nodiscard]] std::optional<std::string> western_angle_tip_at(
    const WesternViewModel& view, const libliui::core::Rect& area,
    float x, float y);

/// 返回窗口坐标处命中的西洋轮盘中心摘要：`0.10R` 中心小圆内显示
/// “中心 · 副标题 · 上升 · 中天 · 福点（可用时）”。不命中中心小圆之外。
[[nodiscard]] std::optional<std::string> western_center_tip_at(
    const WesternViewModel& view, const libliui::core::Rect& area,
    float x, float y);

/// 返回窗口坐标处命中的西洋相位线点击提示文本；相位线位于 `0.40R`
/// 相位圆内，按最近线段显示“相位 · 右表相位文本”。按页面当前画出的
/// 相位线区分单轮本命/返照/组合、流年跨盘、推运自身/跨盘、太阳弧与
/// 关系盘跨盘（含关系相位筛选）；比较盘双列不在本函数范围。
[[nodiscard]] std::optional<std::string> western_aspect_tip_at(
    const WesternViewModel& view, const libliui::core::Rect& area,
    float x, float y);

/// 返回比较盘左右两列星曜圆点的点击提示文本；按比较盘双列轮盘几何
/// 命中，命中文本带“第一盘”或“第二盘”前缀。
[[nodiscard]] std::optional<std::string>
western_comparison_body_tip_at(
    const WesternComparisonViewModel& view,
    const libliui::core::Rect& area, float x, float y);

/// 返回比较盘左右两列星座带或宫位环的点击提示文本；两列各用自己的
/// 轮盘几何，命中文本带“第一盘”或“第二盘”前缀；不命中更内侧的星曜或
/// 相位区域。
[[nodiscard]] std::optional<std::string>
western_comparison_ring_tip_at(
    const WesternComparisonViewModel& view,
    const libliui::core::Rect& area, float x, float y);

/// 返回比较盘左右两列上升/中天标记的点击提示文本；两列各用自己的
/// 轮盘几何，命中文本带“第一盘 ·”或“第二盘 ·”前缀。
[[nodiscard]] std::optional<std::string>
western_comparison_angle_tip_at(
    const WesternComparisonViewModel& view,
    const libliui::core::Rect& area, float x, float y);

/// 返回比较盘左右两列中心摘要的点击提示文本；命中文本带“第一盘 ·”
/// 或“第二盘 ·”前缀，每列按自己的轮盘几何计算。
[[nodiscard]] std::optional<std::string>
western_comparison_center_tip_at(
    const WesternComparisonViewModel& view,
    const libliui::core::Rect& area, float x, float y);

/// 返回比较盘左右两列相位线的点击提示文本；两列各用自己的轮盘几何与
/// 盘内相位线，命中文本带“第一盘 ·”或“第二盘 ·”前缀。
[[nodiscard]] std::optional<std::string>
western_comparison_aspect_tip_at(
    const WesternComparisonViewModel& view,
    const libliui::core::Rect& area, float x, float y);

}  // namespace qizheng::app
