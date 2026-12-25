#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "libliui/core/canvas.hpp"
#include "libliui/core/input.hpp"
#include "libliui/ui/menu.hpp"
#include "libliui/ui/text_edit.hpp"
#include "libliui/ui/theme.hpp"
#include "libliui/xun.hpp"
#include "chart_input.hpp"
#include "view_model.hpp"
#include "western_view_model.hpp"

namespace qizheng::app {

/// 顶部菜单栏的高度（窗口逻辑像素）。
inline constexpr float kShellTopBarHeight = 40.0f;

/// 时间/地点面板的固定窗口逻辑尺寸。
inline constexpr float kShellInputPanelWidth = 540.0f;
inline constexpr float kShellInputPanelHeight = 486.0f;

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

/// 外壳绘制所需的两个盘面视图与当前输入；三者也由主程序持有可能为空指针。
struct ShellViews {
    const ChartViewModel* qizheng = nullptr;
    const WesternViewModel* western = nullptr;
    const ChartInputCurrent* input = nullptr;
};

/// 输入面板内控件的窗口坐标布局；只依赖面板矩形，便于无头命中测试。
struct ShellInputLayout {
    libliui::core::Rect time_field{};
    libliui::core::Rect basis_control{};
    libliui::core::Rect local_time_field{};
    libliui::core::Rect latitude_field{};
    libliui::core::Rect longitude_field{};
    libliui::core::Rect flow_age_field{};
    libliui::core::Rect house_control{};
    libliui::core::Rect day_control{};
    libliui::core::Rect apply_button{};
    libliui::core::Rect close_button{};
};

[[nodiscard]] ShellInputLayout shell_input_layout(
    const libliui::core::Rect& panel) noexcept;

/// 返回分段控件中命中的段号（0 起），未命中返回 -1。
[[nodiscard]] int shell_segment_at(const libliui::core::Rect& rect,
                                   int count, float x, float y) noexcept;

/// 盘种菜单与时间/地点面板的交互状态；布局矩形在绘制回调中更新，
/// 供指针事件命中。
struct ShellState {
    ChartKind kind = ChartKind::Qizheng;
    bool menu_open = false;
    bool button_hovered = false;
    int hovered_item = -1;
    libliui::core::Rect button_rect{};
    libliui::core::Rect menu_rect{};
    bool input_button_hovered = false;
    libliui::core::Rect input_button_rect{};
    bool input_open = false;
    int input_focus = -1;
    qizheng::CivilTimeBasis input_time_basis =
        qizheng::CivilTimeBasis::Utc;
    qizheng::western::HouseSystem input_house_system =
        qizheng::western::HouseSystem::Placidus;
    bool input_day_birth = true;
    std::string input_error;
    /// 0=星盘时刻，1=四柱用时，2=纬度，3=经度，4=流年虚岁。
    std::array<std::optional<libliui::ui::TextEdit>, 5> input_edits;
    libliui::core::Rect input_panel_rect{};
    int input_hovered_field = -1;
    int input_basis_hover = -1;
    int input_house_hover = -1;
    int input_day_hover = -1;
    bool input_apply_hovered = false;
    bool input_close_hovered = false;
    bool input_apply_requested = false;
};

/// 盘种菜单项；当前盘种带 `checked` 标志，顺序固定为七政四余、西洋占星。
[[nodiscard]] std::array<libliui::ui::MenuItem, 2>
chart_menu_items(ChartKind current);

/// 选择盘种并关闭盘种菜单与输入面板；返回界面状态是否发生变化。
[[nodiscard]] bool select_chart_kind(ShellState& state,
                                     ChartKind kind) noexcept;

/// 处理外壳指针事件；状态变化时返回 true，调用方据此请求重绘。
[[nodiscard]] bool handle_shell_pointer(
    ShellState& state, const ShellViews& views,
    const libliui::core::PointerEvent& event);

/// 处理外壳键盘事件；输入面板打开时接管编辑键与 Tab/回车/Esc。
[[nodiscard]] bool handle_shell_key(ShellState& state,
                                    const libliui::core::KeyEvent& event);

/// 从输入面板的文本框与分段选择收集当前草稿。
[[nodiscard]] ChartInputDraft shell_input_draft(const ShellState& state);

/// 绘制顶部菜栏、时间/地点面板、当前盘种页面与弹出的盘种菜单。
[[nodiscard]] libliui_result draw_shell_page(
    libliui_core_canvas* target, const libliui::xun::SolvedNode& node,
    const ShellViews& views, ShellState& state,
    const libliui::ui::Theme& theme);

/// 注册 `qizheng.shell` 根叶子。
[[nodiscard]] bool register_shell_leaf(
    libliui::xun::DrawResources& resources, ShellViews& views,
    ShellState& state, const libliui::ui::Theme& theme);

}  // namespace qizheng::app
