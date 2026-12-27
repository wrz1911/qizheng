#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "libliui/core/canvas.hpp"
#include "libliui/core/input.hpp"
#include "libliui/ui/menu.hpp"
#include "libliui/ui/text_edit.hpp"
#include "libliui/ui/theme.hpp"
#include "libliui/xun.hpp"
#include "chart_input.hpp"
#include "transit_search.hpp"
#include "view_model.hpp"
#include "western_view_model.hpp"
#include "wheel_tip.hpp"

namespace qizheng::app {

/// 顶部菜单栏的高度（窗口逻辑像素）。
inline constexpr float kShellTopBarHeight = 40.0f;

/// 时间/地点面板的固定窗口逻辑尺寸。
inline constexpr float kShellInputPanelWidth = 540.0f;
inline constexpr float kShellInputPanelHeight = 672.0f;

/// 第二盘面板的固定窗口逻辑尺寸。
inline constexpr float kShellPartnerPanelWidth = 540.0f;
inline constexpr float kShellPartnerPanelHeight = 310.0f;

/// 组合盘宫头/参考地点面板的固定窗口逻辑尺寸。
inline constexpr float kShellCompositePanelWidth = 540.0f;
inline constexpr float kShellCompositePanelHeight = 310.0f;

/// 流年搜索面板的固定窗口逻辑尺寸。
inline constexpr float kShellTransitSearchPanelWidth = 540.0f;
inline constexpr float kShellTransitSearchPanelHeight = 560.0f;

/// 关系盘相位筛选面板的固定窗口逻辑尺寸。
inline constexpr float kShellRelationshipFilterPanelWidth = 540.0f;
inline constexpr float kShellRelationshipFilterPanelHeight = 310.0f;

/// 应用支持的十个盘种。
enum class ChartKind : std::uint8_t {
    Qizheng,
    Western,
    WesternSolarReturn,
    WesternLunarReturn,
    WesternTransit,
    WesternProgression,
    WesternComposite,
    WesternRelationship,
    WesternSolarArc,
    WesternComparison,
};

inline constexpr std::size_t kChartKindCount = 10;

[[nodiscard]] constexpr std::string_view chart_kind_label(
    ChartKind kind) noexcept {
    switch (kind) {
        case ChartKind::Qizheng: return "七政四余";
        case ChartKind::Western: return "西洋占星";
        case ChartKind::WesternSolarReturn: return "太阳返照";
        case ChartKind::WesternLunarReturn: return "太阴返照";
        case ChartKind::WesternTransit: return "流年";
        case ChartKind::WesternProgression: return "推运";
        case ChartKind::WesternComposite: return "组合盘";
        case ChartKind::WesternRelationship: return "关系盘";
        case ChartKind::WesternSolarArc: return "太阳弧角";
        case ChartKind::WesternComparison: return "比较盘";
    }
    return "未知";
}

/// 当前盘种是否提供顶部的流年/推运/太阳弧日期范围搜索面板。
[[nodiscard]] constexpr bool chart_has_search_panel(
    ChartKind kind) noexcept {
    return kind == ChartKind::WesternTransit ||
           kind == ChartKind::WesternProgression ||
           kind == ChartKind::WesternSolarArc;
}

/// 搜索按钮与面板标题：流年/推运/太阳弧页分别为“流年搜索”“推运搜索”
/// “太阳弧搜索”。
[[nodiscard]] constexpr std::string_view chart_search_label(
    ChartKind kind) noexcept {
    switch (kind) {
        case ChartKind::WesternProgression: return "推运搜索";
        case ChartKind::WesternSolarArc: return "太阳弧搜索";
        default: return "流年搜索";
    }
}

/// 当前盘种对应的搜索模式；非搜索页返回流年模式仅供默认值校验使用，
/// 调用方应先以 `chart_has_search_panel` 判断。
[[nodiscard]] constexpr TransitSearchMode chart_search_mode(
    ChartKind kind) noexcept {
    switch (kind) {
        case ChartKind::WesternProgression:
            return TransitSearchMode::Progression;
        case ChartKind::WesternSolarArc:
            return TransitSearchMode::SolarArc;
        default:
            return TransitSearchMode::Transit;
    }
}

/// LAP/命令行使用的盘种稳定标识。
[[nodiscard]] constexpr std::string_view chart_kind_id(
    ChartKind kind) noexcept {
    switch (kind) {
        case ChartKind::Qizheng: return "qizheng";
        case ChartKind::Western: return "western";
        case ChartKind::WesternSolarReturn: return "solar-return";
        case ChartKind::WesternLunarReturn: return "lunar-return";
        case ChartKind::WesternTransit: return "transit";
        case ChartKind::WesternProgression: return "progression";
        case ChartKind::WesternComposite: return "composite";
        case ChartKind::WesternRelationship: return "relationship";
        case ChartKind::WesternSolarArc: return "solar-arc";
        case ChartKind::WesternComparison: return "comparison";
    }
    return "unknown";
}

/// 盘种菜单中的固定顺序：七政四余、西洋占星、太阳返照、太阴返照、流年、
/// 推运、组合盘、关系盘、太阳弧角、比较盘。
[[nodiscard]] constexpr ChartKind chart_kind_at(
    std::size_t index) noexcept {
    switch (index) {
        case 0: return ChartKind::Qizheng;
        case 1: return ChartKind::Western;
        case 2: return ChartKind::WesternSolarReturn;
        case 3: return ChartKind::WesternLunarReturn;
        case 4: return ChartKind::WesternTransit;
        case 5: return ChartKind::WesternProgression;
        case 6: return ChartKind::WesternComposite;
        case 7: return ChartKind::WesternRelationship;
        case 8: return ChartKind::WesternSolarArc;
        case 9: return ChartKind::WesternComparison;
        default: return ChartKind::Qizheng;
    }
}

[[nodiscard]] constexpr bool is_western_chart_kind(
    ChartKind kind) noexcept {
    return kind != ChartKind::Qizheng;
}

/// 外壳绘制所需的七政、西洋本命、两种返照、流年、推运、组合盘、关系盘
/// 与太阳弧角视图，以及当前输入、第二盘覆盖值与组合盘参考地点设置；由
/// 主程序持有，可能为空指针。
struct ShellViews {
    const ChartViewModel* qizheng = nullptr;
    const WesternViewModel* western = nullptr;
    const ChartInputCurrent* input = nullptr;
    const WesternViewModel* western_solar_return = nullptr;
    const WesternViewModel* western_lunar_return = nullptr;
    const WesternViewModel* western_transit = nullptr;
    const WesternViewModel* western_mundane_chart = nullptr;
    const WesternViewModel* western_progression = nullptr;
    const WesternViewModel* western_tertiary = nullptr;
    const WesternViewModel* western_tertiary_ii = nullptr;
    const WesternViewModel* western_composite = nullptr;
    const WesternViewModel* western_davison = nullptr;
    const WesternMarksViewModel* western_marks = nullptr;
    const WesternViewModel* western_relocation = nullptr;
    const WesternViewModel* western_relationship = nullptr;
    const WesternViewModel* western_solar_arc = nullptr;
    const WesternComparisonViewModel* western_comparison = nullptr;
    const PartnerInputCurrent* partner = nullptr;
    const CompositeInputCurrent* composite_input = nullptr;
    const TransitSearchCurrent* transit_search = nullptr;
    const RelationshipFilter* relationship_filter = nullptr;
    const WesternFirdariaViewModel* firdaria = nullptr;
    const WesternProfectionViewModel* profection = nullptr;
    const WesternZodiacalReleasingViewModel*
        zodiacal_releasing = nullptr;
    const WesternDecennialsViewModel* decennials = nullptr;
    const WesternMedievalProfectionViewModel*
        medieval_profection = nullptr;
    const WesternMedievalProfectionPointsViewModel*
        medieval_profection_points = nullptr;
};

/// 输入面板内控件的窗口坐标布局；只依赖面板矩形，便于无头命中测试。
struct ShellInputLayout {
    libliui::core::Rect time_field{};
    libliui::core::Rect basis_control{};
    libliui::core::Rect local_time_field{};
    libliui::core::Rect year_pillar_field{};
    libliui::core::Rect month_branch_field{};
    libliui::core::Rect hour_branch_field{};
    libliui::core::Rect year_pillar_prev{};
    libliui::core::Rect year_pillar_next{};
    libliui::core::Rect month_branch_prev{};
    libliui::core::Rect month_branch_next{};
    libliui::core::Rect hour_branch_prev{};
    libliui::core::Rect hour_branch_next{};
    libliui::core::Rect year_pillar_pick{};
    libliui::core::Rect month_branch_pick{};
    libliui::core::Rect hour_branch_pick{};
    libliui::core::Rect latitude_field{};
    libliui::core::Rect longitude_field{};
    libliui::core::Rect flow_age_field{};
    libliui::core::Rect flow_age_now_button{};
    libliui::core::Rect return_target_field{};
    libliui::core::Rect target_time_field{};
    libliui::core::Rect house_control{};
    libliui::core::Rect day_control{};
    libliui::core::Rect apply_button{};
    libliui::core::Rect close_button{};
};

struct ShellState;

/// 输入面板干支选择菜单的一项；标签指向静态文案。
struct InputPickerChoice {
    std::string label;
    bool checked = false;
};

/// 干支选择菜单每项的逻辑高度与菜单宽度，供布局和 LAP 投影共用。
inline constexpr float kInputPickerItemHeight = 36.0f;
inline constexpr float kInputPickerWidth = 180.0f;

/// 当前输入面板下拉菜单的选项：年柱先列十个天干，选定天干后列六个
/// 相配地支；月支、时支直接列十二支。
[[nodiscard]] std::vector<InputPickerChoice>
input_picker_choices(const ShellState& state);

/// 计算输入面板干支菜单相对面板的矩形；将菜单放在对应选择按钮下方，
/// 超出内容区时向上/向内收拢。
[[nodiscard]] libliui::core::Rect shell_input_picker_rect(
    const ShellInputLayout& layout, const libliui::core::Rect& content,
    int field, std::size_t item_count) noexcept;

[[nodiscard]] ShellInputLayout shell_input_layout(
    const libliui::core::Rect& panel) noexcept;

/// 第二盘面板内控件的窗口坐标布局；只依赖面板矩形，便于无头命中测试。
struct ShellPartnerLayout {
    libliui::core::Rect time_field{};
    libliui::core::Rect basis_control{};
    libliui::core::Rect latitude_field{};
    libliui::core::Rect longitude_field{};
    libliui::core::Rect apply_button{};
    libliui::core::Rect close_button{};
    /// 仅当第二盘时刻来自命令行 JD 覆盖值时显示。
    libliui::core::Rect clear_button{};
};

[[nodiscard]] ShellPartnerLayout shell_partner_layout(
    const libliui::core::Rect& panel) noexcept;

/// 组合盘宫头/参考地点面板内控件的窗口坐标布局。
struct ShellCompositeLayout {
    libliui::core::Rect method_control{};
    libliui::core::Rect latitude_field{};
    libliui::core::Rect longitude_field{};
    libliui::core::Rect apply_button{};
    libliui::core::Rect close_button{};
    libliui::core::Rect first_preset_button{};
    libliui::core::Rect second_preset_button{};
};

[[nodiscard]] ShellCompositeLayout shell_composite_layout(
    const libliui::core::Rect& panel) noexcept;

/// 流年搜索面板内控件的窗口坐标布局。
struct ShellTransitSearchLayout {
    libliui::core::Rect start_field{};
    libliui::core::Rect end_field{};
    libliui::core::Rect body_control{};
    libliui::core::Rect apply_button{};
    libliui::core::Rect prev_button{};
    libliui::core::Rect next_button{};
    libliui::core::Rect close_button{};
};

[[nodiscard]] ShellTransitSearchLayout shell_transit_search_layout(
    const libliui::core::Rect& panel) noexcept;

/// 关系盘相位筛选面板内控件的窗口坐标布局。
struct ShellRelationshipFilterLayout {
    libliui::core::Rect aspect_control{};
    libliui::core::Rect body_control{};
    libliui::core::Rect apply_button{};
    libliui::core::Rect close_button{};
};

[[nodiscard]] ShellRelationshipFilterLayout
shell_relationship_filter_layout(
    const libliui::core::Rect& panel) noexcept;

/// 返回分段控件中命中的段号（0 起），未命中返回 -1。
[[nodiscard]] int shell_segment_at(const libliui::core::Rect& rect,
                                   int count, float x, float y) noexcept;

/// 盘种菜单与时间/地点面板的交互状态；布局矩形在绘制回调中更新，
/// 供指针事件命中。
struct ShellState {
    ChartKind kind = ChartKind::Qizheng;
    libliui::core::Rect page_area{};
    std::string wheel_tip;
    float wheel_tip_x = 0.0f;
    float wheel_tip_y = 0.0f;
    /// 最近一次七政页面绘制得到的星名、神煞环/流年神煞环标签命中矩形
    /// 与提示文本。
    std::vector<WheelTipRegion> shensha_regions;
    /// 最近一次西洋单/双轮页面绘制得到的星名标签命中矩形与提示文本。
    std::vector<WheelTipRegion> western_body_regions;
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
    /// 0=星盘时刻，1=四柱用时，2=显式年柱，3=显式月支，4=显式时支，
    /// 5=纬度，6=经度，7=流年虚岁，8=返照目标，9=流年/推运共享目标时刻。
    std::array<std::optional<libliui::ui::TextEdit>, 10> input_edits;
    libliui::core::Rect input_panel_rect{};
    int input_hovered_field = -1;
    /// 0..5 对应年柱/月支/时支的减一与加一步进按钮；-1 为未悬浮。
    int input_step_hover = -1;
    /// 0..2 对应年柱/月支/时支的选择按钮；-1 为未悬浮。
    int input_pick_hover = -1;
    /// 当前打开的干支选择菜单字段：2=年柱，3=月支，4=时支；-1 关闭。
    int input_picker_field = -1;
    /// 年柱菜单当前选定的天干（0..9）；-1 表示仍在选择天干。
    int input_picker_stem = -1;
    int input_picker_hover = -1;
    libliui::core::Rect input_picker_rect{};
    int input_basis_hover = -1;
    int input_house_hover = -1;
    int input_day_hover = -1;
    bool input_apply_hovered = false;
    bool input_close_hovered = false;
    bool input_flow_now_hovered = false;
    bool input_apply_requested = false;
    bool partner_button_hovered = false;
    libliui::core::Rect partner_button_rect{};
    bool partner_open = false;
    int partner_focus = -1;
    qizheng::CivilTimeBasis partner_time_basis =
        qizheng::CivilTimeBasis::Utc;
    /// 打开面板时第二盘时刻是否来自原始 JD 覆盖值。
    bool partner_time_jd_override = false;
    std::string partner_error;
    /// 0=第二盘时刻，1=纬度，2=经度。
    std::array<std::optional<libliui::ui::TextEdit>, 3> partner_edits;
    libliui::core::Rect partner_panel_rect{};
    int partner_hovered_field = -1;
    int partner_basis_hover = -1;
    bool partner_apply_hovered = false;
    bool partner_close_hovered = false;
    bool partner_clear_button_hovered = false;
    bool partner_apply_requested = false;
    bool partner_clear_jd_requested = false;
    bool composite_button_hovered = false;
    libliui::core::Rect composite_button_rect{};
    bool composite_open = false;
    int composite_focus = -1;
    bool composite_use_reference = false;
    qizheng::GeoLocation composite_first_location{};
    qizheng::GeoLocation composite_second_location{};
    std::string composite_error;
    /// 0=参考地点纬度，1=参考地点经度。
    std::array<std::optional<libliui::ui::TextEdit>, 2> composite_edits;
    libliui::core::Rect composite_panel_rect{};
    int composite_hovered_field = -1;
    int composite_method_hover = -1;
    bool composite_apply_hovered = false;
    bool composite_close_hovered = false;
    bool composite_first_preset_hovered = false;
    bool composite_second_preset_hovered = false;
    bool composite_apply_requested = false;
    bool transit_search_button_hovered = false;
    libliui::core::Rect transit_search_button_rect{};
    bool transit_search_open = false;
    int transit_search_focus = -1;
    std::string transit_search_error;
    /// 0=起始时刻，1=结束时刻。
    std::array<std::optional<libliui::ui::TextEdit>, 2>
        transit_search_edits;
    libliui::core::Rect transit_search_panel_rect{};
    int transit_search_hovered_field = -1;
    int transit_search_body = 0;
    int transit_search_body_hover = -1;
    bool transit_search_apply_hovered = false;
    bool transit_search_prev_hovered = false;
    bool transit_search_next_hovered = false;
    bool transit_search_close_hovered = false;
    bool transit_search_apply_requested = false;
    std::size_t transit_search_page = 0;
    bool relationship_filter_button_hovered = false;
    libliui::core::Rect relationship_filter_button_rect{};
    bool relationship_filter_open = false;
    libliui::core::Rect relationship_filter_panel_rect{};
    int relationship_filter_aspect = 0;
    int relationship_filter_body = 0;
    int relationship_filter_aspect_hover = -1;
    int relationship_filter_body_hover = -1;
    bool relationship_filter_apply_hovered = false;
    bool relationship_filter_close_hovered = false;
    bool relationship_filter_apply_requested = false;
    std::string relationship_filter_error;
};

/// 盘种菜单项；当前盘种带 `checked` 标志，顺序固定为七政四余、西洋占星、
/// 太阳返照、太阴返照、流年、推运、组合盘、关系盘。
[[nodiscard]] std::array<libliui::ui::MenuItem, kChartKindCount>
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

/// 关闭第二盘面板并清除草稿焦点与错误。
void close_partner_panel(ShellState& state) noexcept;

/// 从第二盘面板的文本框与分段选择收集当前草稿。
[[nodiscard]] PartnerInputDraft shell_partner_input_draft(
    const ShellState& state);

/// 关闭组合盘宫头/参考地点面板并清除草稿焦点与错误。
void close_composite_panel(ShellState& state) noexcept;

/// 关闭流年搜索面板并清除草稿焦点与错误。
void close_transit_search_panel(ShellState& state) noexcept;

/// 关闭关系盘相位筛选面板并清除草稿错误。
void close_relationship_filter_panel(ShellState& state) noexcept;

/// 从组合盘宫头/参考地点面板收集当前草稿。
[[nodiscard]] CompositeInputDraft shell_composite_input_draft(
    const ShellState& state);

/// 从流年搜索面板收集当前草稿。
[[nodiscard]] TransitSearchDraft shell_transit_search_draft(
    const ShellState& state);

/// 从关系盘相位筛选面板收集当前草稿。
[[nodiscard]] RelationshipFilter shell_relationship_filter_draft(
    const ShellState& state);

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
