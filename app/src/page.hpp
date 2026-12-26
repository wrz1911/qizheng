#pragma once

#include <optional>
#include <string>
#include <vector>

#include "libliui/core/canvas.hpp"
#include "libliui/ui/theme.hpp"
#include "view_model.hpp"
#include "wheel_tip.hpp"

namespace qizheng::app {

/// 整页排盘的基准坐标。页面内容按该尺寸排版，再等比缩放到窗口。
inline constexpr float kPageBaseWidth = 1640.0f;
inline constexpr float kPageBaseHeight = 900.0f;
inline constexpr float kPageWheelCx = 820.0f;
inline constexpr float kPageWheelCy = 448.0f;
inline constexpr float kPageWheelRadius = 372.0f;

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
    const ChartViewModel& view, const libliui::ui::Theme& theme,
    std::vector<WheelTipRegion>* shensha_regions = nullptr);

/// 返回窗口坐标处命中的七政星曜点击提示文本；只命中 `draw_chart_wheel_at`
/// 所画的星曜圆点（按实际黄经），不命中星名标签、神煞或宫位扇区。
/// 未命中、区域无效或视图为空时返回空。
[[nodiscard]] std::optional<std::string> qizheng_body_tip_at(
    const ChartViewModel& view, const libliui::core::Rect& area,
    float x, float y);

/// 返回窗口坐标处命中的七政星格外环标签提示文本；只命中神煞环外缘至
/// 流年神煞环内缘之间的星格环带，按最近标签给出名称、吉忌分类与规则
/// 摘要；不命中星曜圆点、神煞或宫位。未命中、区域无效或视图为空时返回空。
[[nodiscard]] std::optional<std::string> qizheng_star_pattern_tip_at(
    const ChartViewModel& view, const libliui::core::Rect& area,
    float x, float y);

/// 返回窗口坐标处命中的大限起岁标签提示文本；只命中起岁环的十二个
/// 起岁标签中心约 8 窗口像素内，给出宫名与起止虚岁；不命中其他环层。
[[nodiscard]] std::optional<std::string> qizheng_limit_tip_at(
    const ChartViewModel& view, const libliui::core::Rect& area,
    float x, float y);

/// 返回窗口坐标处命中的二十八宿带提示文本；按黄经落入的宿界给出宿名、
/// 度主与宿界范围；不命中宿带之外。
[[nodiscard]] std::optional<std::string> qizheng_mansion_tip_at(
    const ChartViewModel& view, const libliui::core::Rect& area,
    float x, float y);

/// 返回窗口坐标处命中的十二宫环标签提示文本；按扇区与半径区分宫支、
/// 星座和宫位三排；不命中宫位环带之外。
[[nodiscard]] std::optional<std::string> qizheng_house_ring_tip_at(
    const ChartViewModel& view, const libliui::core::Rect& area,
    float x, float y);

/// 返回窗口坐标处命中的中心摘要提示文本；只命中中心小圆（`0.14R`），
/// 给出命宫、身宫与起限，选中流年时追加小限、大限、流年与虚岁。
[[nodiscard]] std::optional<std::string> qizheng_center_tip_at(
    const ChartViewModel& view, const libliui::core::Rect& area,
    float x, float y);

/// 返回窗口坐标处命中的大限年格行限提示文本；按大限环带角度反推虚岁，
/// 给出大限宫名、岁数与该年度对应的宿度起止；不命中环带之外。
[[nodiscard]] std::optional<std::string> qizheng_limit_year_tip_at(
    const ChartViewModel& view, const libliui::core::Rect& area,
    float x, float y);

}  // namespace qizheng::app
