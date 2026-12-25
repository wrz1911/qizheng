#pragma once

#include "libliui/core/input.hpp"

#include "qizheng/chart.hpp"
#include "qizheng/life.hpp"
#include "qizheng/self.hpp"
#include "view_model.hpp"

namespace qizheng::app {

/// 时支按十二支循环前后移动。
[[nodiscard]] EarthlyBranch step_hour_branch(EarthlyBranch branch,
                                             int delta) noexcept;

/// 在太阴为身与生时逆酉之间切换。
[[nodiscard]] SelfPalaceModel
toggle_self_palace_model(SelfPalaceModel model) noexcept;

/// 年柱在六十甲子中循环前进/后退；非法年柱保持不变。
[[nodiscard]] RuleInput step_year_pillar(RuleInput input,
                                         int delta) noexcept;

/// 节气月支按十二支循环前进/后退。
[[nodiscard]] EarthlyBranch step_month_branch(EarthlyBranch branch,
                                              int delta) noexcept;

/// 将方向键映射到排盘请求。
///
/// 左/右改变时支（允许按键重复）；上/下切换身宫法（忽略重复事件，
/// 避免按住时来回翻转）。`allow_hour_branch` 为 false 时左右键不改变
/// 时支（供四柱用时驱动的状态使用）。其他按键或释放事件返回 false。
[[nodiscard]] bool apply_chart_key(const libliui::core::KeyEvent& event,
                                   ChartRequest& request,
                                   bool allow_hour_branch = true) noexcept;

/// 将年柱/月支键映射到规则输入。
///
/// `[`/`]` 改变年柱，`,`/`.` 改变节气月支（允许按键重复）；
/// 释放事件与其他键返回 false。
[[nodiscard]] bool apply_rule_key(const libliui::core::KeyEvent& event,
                                  RuleInput& rule_input) noexcept;

}  // namespace qizheng::app
