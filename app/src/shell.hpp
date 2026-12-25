#pragma once

#include <array>
#include <cstdint>
#include <string_view>

#include "libliui/core/canvas.hpp"
#include "libliui/core/input.hpp"
#include "libliui/ui/menu.hpp"
#include "libliui/ui/theme.hpp"
#include "libliui/xun.hpp"
#include "view_model.hpp"
#include "western_view_model.hpp"

namespace qizheng::app {

/// 顶部盘种菜单栏的高度（窗口逻辑像素）。
inline constexpr float kShellTopBarHeight = 40.0f;

/// 应用支持的两个盘种。
enum class ChartKind : std::uint8_t {
    Qizheng,
    Western,
};

[[nodiscard]] constexpr std::string_view chart_kind_label(
    ChartKind kind) noexcept {
    switch (kind) {
        case ChartKind::Qizheng: return "七政四余";
        case ChartKind::Western: return "西洋占星";
    }
    return "未知";
}

/// 外壳绘制所需的两个盘面视图；两者都由主程序持有可能为空指针。
struct ShellViews {
    const ChartViewModel* qizheng = nullptr;
    const WesternViewModel* western = nullptr;
};

/// 盘种菜单的交互状态；布局矩形在绘制回调中更新，供指针事件命中。
struct ShellState {
    ChartKind kind = ChartKind::Qizheng;
    bool menu_open = false;
    bool button_hovered = false;
    int hovered_item = -1;
    libliui::core::Rect button_rect{};
    libliui::core::Rect menu_rect{};
};

/// 盘种菜单项；当前盘种带 `checked` 标志，顺序固定为七政四余、西洋占星。
[[nodiscard]] std::array<libliui::ui::MenuItem, 2>
chart_menu_items(ChartKind current);

/// 选择盘种并关闭盘种菜单；返回界面状态是否发生变化。
[[nodiscard]] bool select_chart_kind(ShellState& state,
                                     ChartKind kind) noexcept;

/// 处理外壳指针事件；状态变化时返回 true，调用方据此请求重绘。
[[nodiscard]] bool handle_shell_pointer(
    ShellState& state, const libliui::core::PointerEvent& event);

/// 处理外壳键盘事件；当前只处理 Esc 关闭菜单。
[[nodiscard]] bool handle_shell_key(ShellState& state,
                                    const libliui::core::KeyEvent& event);

/// 绘制顶部盘种菜单、当前盘种页面与弹出的菜单。
[[nodiscard]] libliui_result draw_shell_page(
    libliui_core_canvas* target, const libliui::xun::SolvedNode& node,
    const ShellViews& views, ShellState& state,
    const libliui::ui::Theme& theme);

/// 注册 `qizheng.shell` 根叶子。
[[nodiscard]] bool register_shell_leaf(
    libliui::xun::DrawResources& resources, ShellViews views,
    ShellState& state, const libliui::ui::Theme& theme);

}  // namespace qizheng::app
