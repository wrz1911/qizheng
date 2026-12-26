#pragma once

#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "libliui/core/canvas.hpp"
#include "libliui/ui/theme.hpp"
#include "view_model.hpp"
#include "wheel_tip.hpp"

namespace qizheng::app {

/// 在给定圆心的页面坐标中绘制命盘环。
///
/// 环层自内向外为：命身摘要、十二宫主/宫支、十二星座名、十二人事宫、二十八宿名/度主与实际宿度
/// （宿带内外缘各有度数刻度）、星曜位置与标签、依落宫归并的神煞名称、
/// 命中星格名、大限起岁环与最外侧度数刻度。命盘、星曜与宿度均按实际
/// 黄经绘制；神煞环按宫支分区并做无重叠逐名排布，星格环只承载命中名单、
/// 沿整圈等间距排布；文字配色沿用五行与命/身标记。
[[nodiscard]] libliui_result draw_chart_wheel_at(
    const libliui::core::Canvas& canvas, const ChartViewModel& view,
    const libliui::ui::Theme& theme, float cx, float cy,
    float outer_radius, float scale,
    std::vector<WheelTipRegion>* shensha_regions = nullptr);

/// 七政宫支对应的热带星座中文名（子=水瓶、丑=摩羯、……、亥=双鱼）。
[[nodiscard]] std::string_view
zodiac_label_for_branch(EarthlyBranch branch) noexcept;

/// 将大限虚岁年龄映射到大限起岁环上的屏幕顺时针角（度，未取模）。
///
/// 角度以命宫段的起始边界为基准；十二段按 `limit_ranges` 的年龄区间在
/// 各宫界内线性插值。它只服务于起岁环的虚岁年格刻度，不是行限度数，
/// 也不包含当前流年选择、顶度或流年星。年龄超出大限区间时返回错误。
[[nodiscard]] std::expected<double, std::string>
limit_ring_age_angle(const ChartViewModel& view, double age);

/// 大限起岁环高亮使用的虚岁：已选流年时取所选虚岁；未选流年时取当前
/// 虚岁，且仅当当前虚岁落在某个大限区间内时有效；两者均无有效值时为空。
[[nodiscard]] std::optional<int>
limit_highlight_age(const ChartViewModel& view);

/// 在给定圆心的页面坐标中命中星曜圆点。圆点半径取 `0.62 * radius` 并按
/// 实际黄经放置；`x`/`y` 为页面坐标，`scale` 为整页缩放，用于保证
/// 命中区域在窗口坐标中约为固定像素。只返回命中的星曜提示文本，不改变
/// 视图、选择状态或绘制。
[[nodiscard]] std::optional<std::string> wheel_body_tip_at(
    const ChartViewModel& view, float cx, float cy, float radius,
    float scale, float x, float y);

/// 在给定圆心的页面坐标中命中七政星格外环标签。星格名沿整圈等间距排布，
/// 标签半径按是否选中流年取 `0.825R` 或 `0.820R`；只命中星格环带
/// （神煞环外缘至流年神煞环内缘），按最近标签返回“星格 · 吉/忌/未分 ·
/// 名称 · 规则摘要”。不命中星曜圆点、神煞、宫位或大限环。
[[nodiscard]] std::optional<std::string> wheel_star_pattern_tip_at(
    const ChartViewModel& view, float cx, float cy, float radius,
    float scale, float x, float y);

/// 在给定圆心的页面坐标中命中大限起岁环的起岁标签。标签中心位于各宫支
/// 中点、半径按是否选中流年取 `0.905R` 或 `0.915R`，窗口命中半径约
/// 8 像素；返回“大限 · 宫名 · 起岁–止岁 岁”。不命中其他环层。
[[nodiscard]] std::optional<std::string> wheel_limit_tip_at(
    const ChartViewModel& view, float cx, float cy, float radius,
    float scale, float x, float y);

/// 在给定圆心的页面坐标中命中二十八宿带（`0.36R–0.45R`），按黄经落入
/// 的宿界返回“二十八宿 · 宿名 · 度主 · 宿界 起°–止°”。不命中宿带之外。
[[nodiscard]] std::optional<std::string> wheel_mansion_tip_at(
    const ChartViewModel& view, float cx, float cy, float radius,
    float scale, float x, float y);

/// 在给定圆心的页面坐标中命中十二宫环（`0.17R–0.34R`），按宫界扇区与
/// 半径区分三排：宫支排返回“宫支 · 宫支 · 宫主 · 卦”，星座排返回
/// “星座 · 星座名 · 宫支”，宫位排返回“宫位 · 宫名 · 宫支 · 宫主”。
[[nodiscard]] std::optional<std::string> wheel_house_ring_tip_at(
    const ChartViewModel& view, float cx, float cy, float radius,
    float scale, float x, float y);

/// 在给定圆心的页面坐标中命中中心小圆（`0.14R`），返回“中心 · 命宫 ·
/// 身宫 · 起限”，选中流年时追加小限、大限、流年与虚岁。不命中中心
/// 小圆之外。
[[nodiscard]] std::optional<std::string> wheel_center_tip_at(
    const ChartViewModel& view, float cx, float cy, float radius,
    float scale, float x, float y);

/// 在给定圆心的页面坐标中命中大限起岁环的年格（`limit_ring_inner`–`limit
/// ring_outer`），按环上角度反推虚岁并返回该虚岁年度的行限度数范围：
/// “行限 · 大限宫名 · N 岁 · 宿名 度主 起°–宿名 度主 止°”。不命中环带
/// 之外；起岁标签仍由 `wheel_limit_tip_at` 优先命中。
[[nodiscard]] std::optional<std::string> wheel_limit_year_tip_at(
    const ChartViewModel& view, float cx, float cy, float radius,
    float scale, float x, float y);

}  // namespace qizheng::app
