#include "shell.hpp"

#include <algorithm>
#include <ctime>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <xkbcommon/xkbcommon-keysyms.h>

#include "libliui/core/canvas.hpp"
#include "libliui/ui/button.hpp"
#include "libliui/ui/canvas.hpp"
#include "libliui/ui/menu.hpp"
#include "libliui/ui/menu_button.hpp"
#include "libliui/ui/segmented.hpp"
#include "libliui/ui/text_field.hpp"
#include "interaction.hpp"
#include "page.hpp"
#include "paint.hpp"
#include "western_page.hpp"

namespace qizheng::app {
namespace {

using libliui::core::Canvas;
using libliui::core::Color;
using libliui::core::PointerButton;
using libliui::core::PointerEvent;
using libliui::core::PointerEventType;
using libliui::core::Rect;
using libliui::core::TextStyle;
using libliui::ui::ButtonDesc;
using libliui::ui::ButtonKind;
using libliui::ui::ButtonState;
using libliui::ui::MenuButtonDesc;
using libliui::ui::MenuDesc;
using libliui::ui::MenuItem;
using libliui::ui::SegmentedDesc;
using libliui::ui::TextFieldDesc;
using libliui::ui::TextFieldState;
using libliui::ui::TextRole;
using libliui::ui::Theme;
using libliui::ui::ThemeColor;

constexpr std::array<std::string_view, 10> kInputStemLabels = {
    "甲", "乙", "丙", "丁", "戊", "己", "庚", "辛", "壬", "癸"};

constexpr std::array<std::string_view, 12> kInputBranchLabels = {
    "子", "丑", "寅", "卯", "辰", "巳",
    "午", "未", "申", "酉", "戌", "亥"};

[[nodiscard]] bool contains(const Rect& rect, float x, float y) noexcept {
    return x >= rect.x && x < rect.x + rect.width && y >= rect.y &&
           y < rect.y + rect.height;
}

[[nodiscard]] bool press_left(const PointerEvent& event) noexcept {
    return event.type == PointerEventType::press &&
           event.button == PointerButton::left;
}

[[nodiscard]] std::string button_label(ChartKind kind) {
    return std::string{"盘种："} + std::string{chart_kind_label(kind)};
}

[[nodiscard]] std::string hint_text(ChartKind kind,
                                    const ShellViews& views) {
    switch (kind) {
        case ChartKind::Qizheng:
            if (views.input != nullptr &&
                views.input->four_pillars.has_value()) {
                return "四柱用时驱动年/月/时柱 · ↑/↓ 身法";
            }
            return "←/→ 时支 · ↑/↓ 身法 · [ ] 年柱 · , . 月支";
        case ChartKind::Western:
            return "时间/地点与宫制可在顶部修改";
        case ChartKind::WesternSolarReturn:
        case ChartKind::WesternLunarReturn:
            return "返照目标与时间/地点可在顶部修改";
        case ChartKind::WesternTransit:
            return "流年/推运目标时刻与时间/地点可在顶部修改";
        case ChartKind::WesternProgression:
            return "推运目标时刻与时间/地点可在顶部修改";
        case ChartKind::WesternComposite:
            return "第二盘、参考地点与第一盘可在顶部修改";
        case ChartKind::WesternRelationship:
            return "第二盘与第一盘可在顶部修改";
        case ChartKind::WesternSolarArc:
            return "太阳弧目标时刻与时间/地点可在顶部修改";
        case ChartKind::WesternComparison:
            return "第二盘与第一盘可在顶部修改";
    }
    return {};
}

[[nodiscard]] const WesternViewModel* western_view_for_kind(
    ChartKind kind, const ShellViews& views) noexcept {
    switch (kind) {
        case ChartKind::Western: return views.western;
        case ChartKind::WesternSolarReturn:
            return views.western_solar_return;
        case ChartKind::WesternLunarReturn:
            return views.western_lunar_return;
        case ChartKind::WesternTransit: return views.western_transit;
        case ChartKind::WesternProgression:
            return views.western_progression;
        case ChartKind::WesternComposite:
            return views.western_composite;
        case ChartKind::WesternRelationship:
            return views.western_relationship;
        case ChartKind::WesternSolarArc:
            return views.western_solar_arc;
        case ChartKind::WesternComparison:
        case ChartKind::Qizheng:
            return nullptr;
    }
    return nullptr;
}

[[nodiscard]] const std::string* wheel_tip_region_at(
    const std::vector<WheelTipRegion>& regions, float x,
    float y) noexcept {
    for (const WheelTipRegion& region : regions) {
        const auto& rect = region.rect;
        if (x >= rect.x && x <= rect.x + rect.width &&
            y >= rect.y && y <= rect.y + rect.height) {
            return &region.text;
        }
    }
    return nullptr;
}

void clear_input_hover(ShellState& state) noexcept {
    state.input_hovered_field = -1;
    state.input_step_hover = -1;
    state.input_pick_hover = -1;
    state.input_picker_hover = -1;
    state.input_basis_hover = -1;
    state.input_house_hover = -1;
    state.input_day_hover = -1;
    state.input_apply_hovered = false;
    state.input_close_hovered = false;
    state.input_flow_now_hovered = false;
}

void clear_partner_hover(ShellState& state) noexcept {
    state.partner_hovered_field = -1;
    state.partner_basis_hover = -1;
    state.partner_apply_hovered = false;
    state.partner_close_hovered = false;
    state.partner_clear_button_hovered = false;
}

void clear_composite_hover(ShellState& state) noexcept {
    state.composite_hovered_field = -1;
    state.composite_method_hover = -1;
    state.composite_apply_hovered = false;
    state.composite_close_hovered = false;
    state.composite_first_preset_hovered = false;
    state.composite_second_preset_hovered = false;
}

void clear_transit_search_hover(ShellState& state) noexcept {
    state.transit_search_hovered_field = -1;
    state.transit_search_body_hover = -1;
    state.transit_search_apply_hovered = false;
    state.transit_search_prev_hovered = false;
    state.transit_search_next_hovered = false;
    state.transit_search_close_hovered = false;
}

void clear_relationship_filter_hover(
    ShellState& state) noexcept {
    state.relationship_filter_aspect_hover = -1;
    state.relationship_filter_body_hover = -1;
    state.relationship_filter_apply_hovered = false;
    state.relationship_filter_close_hovered = false;
}

void close_input_picker(ShellState& state) noexcept {
    state.input_picker_field = -1;
    state.input_picker_stem = -1;
    state.input_picker_hover = -1;
    state.input_picker_rect = {};
}

void close_input_panel(ShellState& state) noexcept {
    close_input_picker(state);
    state.input_open = false;
    state.input_focus = -1;
    state.input_apply_requested = false;
    state.input_error.clear();
    clear_input_hover(state);
}

[[nodiscard]] bool ensure_input_edits(ShellState& state) {
    for (auto& edit : state.input_edits) {
        if (edit) {
            continue;
        }
        auto created = libliui::ui::TextEdit::create(false);
        if (!created) {
            return false;
        }
        edit.emplace(std::move(*created));
    }
    return true;
}

void set_input_focus(ShellState& state, int field) noexcept {
    if (field < 0 || field >= static_cast<int>(state.input_edits.size())) {
        state.input_focus = -1;
        return;
    }
    state.input_focus = field;
    state.input_error.clear();
    auto& edit = state.input_edits[static_cast<std::size_t>(field)];
    if (edit) {
        const std::size_t end = edit->text().size();
        (void)edit->set_selection(end, end);
    }
}

[[nodiscard]] std::string trim_ascii(std::string_view text) {
    std::size_t begin = 0;
    std::size_t end = text.size();
    while (begin < end &&
           (text[begin] == ' ' || text[begin] == '\t' ||
            text[begin] == '\n' || text[begin] == '\r')) {
        ++begin;
    }
    while (end > begin &&
           (text[end - 1] == ' ' || text[end - 1] == '\t' ||
            text[end - 1] == '\n' || text[end - 1] == '\r')) {
        --end;
    }
    return std::string{text.substr(begin, end - begin)};
}

[[nodiscard]] bool fill_current_flow_age(ShellState& state,
                                         const ShellViews& views) {
    std::string birth_text;
    if (state.input_edits[0]) {
        birth_text = trim_ascii(state.input_edits[0]->text());
    }
    if (birth_text.empty() && views.input != nullptr) {
        birth_text = trim_ascii(views.input->civil_time_text);
    }
    if (birth_text.empty()) {
        state.input_error =
            "星盘时刻没有民用日期，无法填入当前虚岁";
        return false;
    }
    const auto civil = parse_civil_time(birth_text);
    if (!civil) {
        state.input_error =
            "星盘时刻格式无效，无法填入当前虚岁：" +
            civil.error();
        return false;
    }
    const std::time_t now = std::time(nullptr);
    const std::tm* local = std::localtime(&now);
    if (local == nullptr) {
        state.input_error = "无法读取当前日期";
        return false;
    }
    const int age =
        (local->tm_year + 1900) - civil->year + 1;
    if (age < 1) {
        state.input_error =
            "当前年份早于出生年份，无法填入当前虚岁";
        return false;
    }
    if (!ensure_input_edits(state) || !state.input_edits[7] ||
        !state.input_edits[7]->set_text(std::to_string(age))) {
        state.input_error = "无法写入流年虚岁字段";
        return false;
    }
    set_input_focus(state, 7);
    return true;
}

[[nodiscard]] bool step_input_draft(ShellState& state,
                                    const ShellViews& views,
                                    int step) {
    if (step < 0 || step >= 6 ||
        !state.input_edits[2] || !state.input_edits[3] ||
        !state.input_edits[4]) {
        return false;
    }
    if (state.input_edits[1] &&
        !state.input_edits[1]->text().empty()) {
        return false;
    }
    const std::size_t field_index =
        2u + static_cast<std::size_t>(step / 2);
    const int delta = (step % 2 == 0) ? -1 : 1;
    auto& edit = state.input_edits[field_index];
    if (!edit) {
        return false;
    }
    std::string text{edit->text()};
    std::string value;
    if (field_index == 2) {
        if (text.empty() && views.input != nullptr) {
            text = views.input->current_year_pillar_text;
        }
        const auto pillar = parse_year_pillar(text);
        if (!pillar) {
            return false;
        }
        const RuleInput base{pillar->stem, pillar->branch,
                             EarthlyBranch::Yin};
        const RuleInput stepped = step_year_pillar(base, delta);
        value = qizheng::pillar_name(
            qizheng::Pillar{stepped.year_stem, stepped.year_branch});
    } else {
        if (text.empty() && views.input != nullptr) {
            text = field_index == 3
                       ? views.input->current_month_branch_text
                       : views.input->current_hour_branch_text;
        }
        const auto branch = parse_branch(text);
        if (!branch) {
            return false;
        }
        const EarthlyBranch next =
            field_index == 3
                ? step_month_branch(*branch, delta)
                : step_hour_branch(*branch, delta);
        value = std::string{qizheng::branch_name(next)};
    }
    if (!edit->set_text(value)) {
        return false;
    }
    set_input_focus(state, static_cast<int>(field_index));
    return true;
}

[[nodiscard]] bool step_time_draft(ShellState& state,
                                   const ShellViews& views,
                                   int field, int direction,
                                   bool whole_days) {
    if ((field != 0 && field != 1) || direction == 0 ||
        !state.input_edits[static_cast<std::size_t>(field)]) {
        return false;
    }
    auto& edit = state.input_edits[static_cast<std::size_t>(field)];
    std::string text = trim_ascii(edit->text());
    if (text.empty() && views.input != nullptr) {
        text = trim_ascii(field == 0
                              ? views.input->civil_time_text
                              : views.input->local_time_text);
    }
    if (text.empty()) {
        return false;
    }
    const auto civil = parse_civil_time(text);
    if (!civil) {
        return false;
    }
    if (field == 0) {
        if (!resolve_civil_time(*civil, state.input_time_basis)) {
            return false;
        }
    } else if (!qizheng::four_pillars(*civil)) {
        return false;
    }
    const int hours = (whole_days ? 24 : 1) * direction;
    const auto shifted = shift_civil_time(*civil, hours);
    if (!shifted) {
        return false;
    }
    if (field == 0) {
        if (!resolve_civil_time(*shifted, state.input_time_basis)) {
            return false;
        }
    } else if (!qizheng::four_pillars(*shifted)) {
        return false;
    }
    if (!edit->set_text(format_civil_time(*shifted))) {
        return false;
    }
    set_input_focus(state, field);
    return true;
}

[[nodiscard]] int input_field_at(const ShellInputLayout& layout, float x,
                                 float y) noexcept {
    const std::array<const Rect*, 10> fields = {
        &layout.time_field, &layout.local_time_field,
        &layout.year_pillar_field, &layout.month_branch_field,
        &layout.hour_branch_field,
        &layout.latitude_field, &layout.longitude_field,
        &layout.flow_age_field, &layout.return_target_field,
        &layout.target_time_field};
    for (std::size_t index = 0; index < fields.size(); ++index) {
        if (contains(*fields[index], x, y)) {
            return static_cast<int>(index);
        }
    }
    return -1;
}

[[nodiscard]] int input_step_at(const ShellInputLayout& layout, float x,
                                float y) noexcept {
    const std::array<const Rect*, 6> steps = {
        &layout.year_pillar_prev, &layout.year_pillar_next,
        &layout.month_branch_prev, &layout.month_branch_next,
        &layout.hour_branch_prev, &layout.hour_branch_next};
    for (std::size_t index = 0; index < steps.size(); ++index) {
        if (contains(*steps[index], x, y)) {
            return static_cast<int>(index);
        }
    }
    return -1;
}

[[nodiscard]] int input_pick_at(const ShellInputLayout& layout, float x,
                                float y) noexcept {
    const std::array<const Rect*, 3> picks = {
        &layout.year_pillar_pick, &layout.month_branch_pick,
        &layout.hour_branch_pick};
    for (std::size_t index = 0; index < picks.size(); ++index) {
        if (contains(*picks[index], x, y)) {
            return static_cast<int>(index);
        }
    }
    return -1;
}

void open_input_panel(ShellState& state, const ShellViews& views) {
    close_partner_panel(state);
    close_composite_panel(state);
    close_transit_search_panel(state);
    close_relationship_filter_panel(state);
    state.menu_open = false;
    state.hovered_item = -1;
    state.input_open = true;
    state.input_focus = -1;
    state.input_error.clear();
    state.input_apply_requested = false;
    close_input_picker(state);
    clear_input_hover(state);

    if (!ensure_input_edits(state)) {
        state.input_error = "无法初始化时间/地点输入字段";
        return;
    }

    const ChartInputCurrent fallback;
    const ChartInputCurrent& current =
        views.input != nullptr ? *views.input : fallback;
    state.input_time_basis = current.time_basis;
    state.input_house_system = current.house_system;
    state.input_day_birth = current.day_birth;
    const std::array<std::string, 10> values = {
        current.has_civil_time ? current.civil_time_text : std::string{},
        current.local_time_text,
        std::string{},
        std::string{},
        std::string{},
        format_coordinate(current.location.latitude_deg),
        format_coordinate(current.location.longitude_deg),
        current.flow_age ? std::to_string(*current.flow_age) : std::string{},
        current.return_target_text,
        current.target_time_text,
    };
    for (std::size_t index = 0; index < values.size(); ++index) {
        const auto set =
            state.input_edits[index]->set_text(values[index]);
        if (!set) {
            state.input_error = "无法写入时间/地点输入字段";
            return;
        }
        const std::size_t end = values[index].size();
        (void)state.input_edits[index]->set_selection(end, end);
    }
}

[[nodiscard]] bool ensure_partner_edits(ShellState& state) {
    for (auto& edit : state.partner_edits) {
        if (edit) {
            continue;
        }
        auto created = libliui::ui::TextEdit::create(false);
        if (!created) {
            return false;
        }
        edit.emplace(std::move(*created));
    }
    return true;
}

void set_partner_focus(ShellState& state, int field) noexcept {
    if (field < 0 ||
        field >= static_cast<int>(state.partner_edits.size())) {
        state.partner_focus = -1;
        return;
    }
    state.partner_focus = field;
    state.partner_error.clear();
    auto& edit = state.partner_edits[static_cast<std::size_t>(field)];
    if (edit) {
        const std::size_t end = edit->text().size();
        (void)edit->set_selection(end, end);
    }
}

[[nodiscard]] int partner_field_at(const ShellPartnerLayout& layout,
                                   float x, float y) noexcept {
    const std::array<const Rect*, 3> fields = {
        &layout.time_field, &layout.latitude_field,
        &layout.longitude_field};
    for (std::size_t index = 0; index < fields.size(); ++index) {
        if (contains(*fields[index], x, y)) {
            return static_cast<int>(index);
        }
    }
    return -1;
}

void open_partner_panel(ShellState& state, const ShellViews& views) {
    if (state.input_open) {
        close_input_panel(state);
    }
    close_composite_panel(state);
    close_transit_search_panel(state);
    close_relationship_filter_panel(state);
    state.menu_open = false;
    state.hovered_item = -1;
    state.partner_open = true;
    state.partner_focus = -1;
    state.partner_error.clear();
    state.partner_apply_requested = false;
    state.partner_clear_jd_requested = false;
    clear_partner_hover(state);

    if (!ensure_partner_edits(state)) {
        state.partner_error = "无法初始化第二盘输入字段";
        return;
    }
    const PartnerInputCurrent fallback;
    const PartnerInputCurrent& current =
        views.partner != nullptr ? *views.partner : fallback;
    state.partner_time_basis = current.time_basis;
    state.partner_time_jd_override = current.time_jd_override;
    const std::array<std::string, 3> values = {
        current.time_text, current.latitude_text,
        current.longitude_text};
    for (std::size_t index = 0; index < values.size(); ++index) {
        const auto set =
            state.partner_edits[index]->set_text(values[index]);
        if (!set) {
            state.partner_error = "无法写入第二盘输入字段";
            return;
        }
        const std::size_t end = values[index].size();
        (void)state.partner_edits[index]->set_selection(end, end);
    }
}

[[nodiscard]] bool ensure_composite_edits(ShellState& state) {
    for (auto& edit : state.composite_edits) {
        if (edit) {
            continue;
        }
        auto created = libliui::ui::TextEdit::create(false);
        if (!created) {
            return false;
        }
        edit.emplace(std::move(*created));
    }
    return true;
}

void set_composite_focus(ShellState& state, int field) noexcept {
    if (field < 0 ||
        field >= static_cast<int>(state.composite_edits.size())) {
        state.composite_focus = -1;
        return;
    }
    state.composite_focus = field;
    state.composite_error.clear();
    auto& edit = state.composite_edits[static_cast<std::size_t>(field)];
    if (edit) {
        const std::size_t end = edit->text().size();
        (void)edit->set_selection(end, end);
    }
}

[[nodiscard]] int composite_field_at(
    const ShellCompositeLayout& layout, float x, float y) noexcept {
    const std::array<const Rect*, 2> fields = {
        &layout.latitude_field, &layout.longitude_field};
    for (std::size_t index = 0; index < fields.size(); ++index) {
        if (contains(*fields[index], x, y)) {
            return static_cast<int>(index);
        }
    }
    return -1;
}

void open_composite_panel(ShellState& state,
                          const ShellViews& views) {
    if (state.input_open) {
        close_input_panel(state);
    }
    close_partner_panel(state);
    close_transit_search_panel(state);
    close_relationship_filter_panel(state);
    state.menu_open = false;
    state.hovered_item = -1;
    state.composite_open = true;
    state.composite_focus = -1;
    state.composite_error.clear();
    state.composite_apply_requested = false;
    clear_composite_hover(state);

    if (!ensure_composite_edits(state)) {
        state.composite_error = "无法初始化组合盘宫头输入字段";
        return;
    }
    const CompositeInputCurrent fallback;
    const CompositeInputCurrent& current =
        views.composite_input != nullptr
            ? *views.composite_input
            : fallback;
    state.composite_use_reference = current.use_reference_place;
    state.composite_first_location = current.first_location;
    state.composite_second_location = current.second_location;
    const std::array<std::string, 2> values = {
        current.has_reference_location
            ? format_coordinate(
                  current.reference_location.latitude_deg)
            : std::string{},
        current.has_reference_location
            ? format_coordinate(
                  current.reference_location.longitude_deg)
            : std::string{},
    };
    for (std::size_t index = 0; index < values.size(); ++index) {
        const auto set =
            state.composite_edits[index]->set_text(values[index]);
        if (!set) {
            state.composite_error = "无法写入组合盘宫头输入字段";
            return;
        }
        const std::size_t end = values[index].size();
        (void)state.composite_edits[index]->set_selection(end, end);
    }
}

[[nodiscard]] libliui_result draw_relationship_filter_panel(
    libliui::ui::Canvas& ui_canvas, ShellState& state) {
    const Rect panel = state.relationship_filter_panel_rect;
    const ShellRelationshipFilterLayout layout =
        shell_relationship_filter_layout(panel);

    if (const auto result =
            ui_canvas.fill(panel, 10.0f, ThemeColor::elevated);
        !result) {
        return result.error().code;
    }
    if (const auto result =
            ui_canvas.stroke(panel, 10.0f, 1.0f, ThemeColor::border);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            panel.x + 20.0f, panel.y + 30.0f, "关系盘相位筛选",
            TextRole::title, ThemeColor::text);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            panel.x + 20.0f, panel.y + 52.0f,
            "只筛选跨盘相位表与连线；互落宫位与两盘升中不变。",
            TextRole::caption, ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            panel.x + 20.0f, panel.y + 74.0f, "相位分组",
            TextRole::caption, ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    static constexpr std::array<std::string_view, 3>
        kAspectLabels = {"全部", "合冲刑", "六合拱"};
    SegmentedDesc aspect_desc;
    aspect_desc.labels = kAspectLabels;
    aspect_desc.selected =
        std::clamp(state.relationship_filter_aspect, 0, 2);
    aspect_desc.hovered = state.relationship_filter_aspect_hover;
    aspect_desc.height = layout.aspect_control.height;
    if (const auto result = libliui::ui::draw_segmented(
            ui_canvas, layout.aspect_control, aspect_desc);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            panel.x + 20.0f, panel.y + 134.0f,
            "星体（任一侧）", TextRole::caption,
            ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    static constexpr std::array<std::string_view, 11>
        kBodyLabels = {"全部", "日", "月", "水", "金", "火",
                       "木", "土", "天", "海", "冥"};
    SegmentedDesc body_desc;
    body_desc.labels = kBodyLabels;
    body_desc.selected =
        std::clamp(state.relationship_filter_body, 0, 10);
    body_desc.hovered = state.relationship_filter_body_hover;
    body_desc.height = layout.body_control.height;
    if (const auto result = libliui::ui::draw_segmented(
            ui_canvas, layout.body_control, body_desc);
        !result) {
        return result.error().code;
    }
    if (!state.relationship_filter_error.empty()) {
        if (const auto result = ui_canvas.draw_text(
                panel.x + 20.0f, panel.y + 252.0f,
                state.relationship_filter_error, TextRole::caption,
                ThemeColor::danger);
            !result) {
            return result.error().code;
        }
    } else if (const auto result = ui_canvas.draw_text(
                   panel.x + 20.0f, panel.y + 252.0f,
                   "只保留所选相位分组或星体；不作吉凶评价。",
                   TextRole::caption, ThemeColor::text_dim);
               !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            panel.x + 20.0f, panel.y + 284.0f,
            "Esc 取消 · 回车应用", TextRole::caption,
            ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }

    ButtonDesc apply_desc;
    apply_desc.label = "应用";
    apply_desc.kind = libliui::ui::ButtonKind::primary;
    apply_desc.height = layout.apply_button.height;
    if (state.relationship_filter_apply_hovered) {
        apply_desc.state = ButtonState::hovered;
    }
    if (const auto result = libliui::ui::draw_button(
            ui_canvas, layout.apply_button, apply_desc);
        !result) {
        return result.error().code;
    }
    ButtonDesc close_desc;
    close_desc.label = "取消";
    close_desc.kind = libliui::ui::ButtonKind::secondary;
    close_desc.height = layout.close_button.height;
    if (state.relationship_filter_close_hovered) {
        close_desc.state = ButtonState::hovered;
    }
    if (const auto result = libliui::ui::draw_button(
            ui_canvas, layout.close_button, close_desc);
        !result) {
        return result.error().code;
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_composite_panel(
    libliui::ui::Canvas& ui_canvas, ShellState& state) {
    const Rect panel = state.composite_panel_rect;
    const ShellCompositeLayout layout =
        shell_composite_layout(panel);

    if (const auto result =
            ui_canvas.fill(panel, 10.0f, ThemeColor::elevated);
        !result) {
        return result.error().code;
    }
    if (const auto result =
            ui_canvas.stroke(panel, 10.0f, 1.0f, ThemeColor::border);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            panel.x + 20.0f, panel.y + 30.0f, "组合盘宫头",
            TextRole::title, ThemeColor::text);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            panel.x + 20.0f, panel.y + 52.0f,
            "默认中点法；参考地点法由合成中天按参考地点重算宫头。",
            TextRole::caption, ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    const auto draw_field =
        [&](std::size_t index, const Rect& rect,
            std::string_view placeholder) -> libliui_result {
        TextFieldDesc desc;
        const auto& edit = state.composite_edits[index];
        const std::string_view value =
            edit ? edit->text() : std::string_view{};
        desc.value = value;
        desc.placeholder = placeholder;
        desc.height = rect.height;
        if (state.composite_focus == static_cast<int>(index)) {
            desc.state = TextFieldState::focused;
        } else if (state.composite_hovered_field ==
                   static_cast<int>(index)) {
            desc.state = TextFieldState::hovered;
        }
        if (const auto result =
                libliui::ui::draw_text_field(ui_canvas, rect, desc);
            !result) {
            return result.error().code;
        }
        if (state.composite_focus != static_cast<int>(index) ||
            !edit) {
            return LIBLIUI_RESULT_OK;
        }
        const std::size_t cursor =
            std::min(edit->cursor(), value.size());
        auto width = ui_canvas.measure_text(
            value.substr(0, cursor), TextRole::label,
            ThemeColor::text);
        if (!width) {
            return width.error().code;
        }
        const float caret_x = std::min(
            rect.x + 12.0f + *width, rect.x + rect.width - 6.0f);
        if (const auto result = ui_canvas.fill(
                Rect{caret_x, rect.y + 9.0f, 2.0f,
                     rect.height - 18.0f},
                0.0f, ThemeColor::accent);
            !result) {
            return result.error().code;
        }
        return LIBLIUI_RESULT_OK;
    };

    if (const auto result = ui_canvas.draw_text(
            layout.method_control.x, panel.y + 72.0f, "宫头方法",
            TextRole::caption, ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    static constexpr std::array<std::string_view, 2>
        kMethodLabels = {"中点", "参考地点"};
    SegmentedDesc method_desc;
    method_desc.labels = kMethodLabels;
    method_desc.selected = state.composite_use_reference ? 1 : 0;
    method_desc.hovered = state.composite_method_hover;
    method_desc.height = layout.method_control.height;
    if (const auto result = libliui::ui::draw_segmented(
            ui_canvas, layout.method_control, method_desc);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            layout.latitude_field.x, panel.y + 132.0f,
            state.composite_use_reference
                ? "参考地点纬度（必填）"
                : "参考地点纬度",
            TextRole::caption, ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            layout.longitude_field.x, panel.y + 132.0f,
            state.composite_use_reference
                ? "参考地点经度（必填）"
                : "参考地点经度",
            TextRole::caption, ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    if (const auto result = draw_field(
            0, layout.latitude_field, "22.3193");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_field(
            1, layout.longitude_field, "114.1694");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (state.composite_error.empty()) {
        if (const auto result = ui_canvas.draw_text(
                panel.x + 20.0f, panel.y + 196.0f,
                state.composite_use_reference
                    ? "参考地点法与中点法都会重建组合盘；设置独立保存。"
                    : "选择参考地点法时需要填写参考地点纬度与经度。",
                TextRole::caption, ThemeColor::text_dim);
            !result) {
            return result.error().code;
        }
    } else if (const auto result = ui_canvas.draw_text(
                   panel.x + 20.0f, panel.y + 196.0f,
                   state.composite_error, TextRole::caption,
                   ThemeColor::danger);
               !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            panel.x + 20.0f, panel.y + 226.0f,
            "Tab 切换字段 · 回车应用 · Esc 取消",
            TextRole::caption, ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }

    ButtonDesc apply_desc;
    apply_desc.label = "应用";
    apply_desc.kind = libliui::ui::ButtonKind::primary;
    apply_desc.height = layout.apply_button.height;
    if (state.composite_apply_hovered) {
        apply_desc.state = ButtonState::hovered;
    }
    if (const auto result = libliui::ui::draw_button(
            ui_canvas, layout.apply_button, apply_desc);
        !result) {
        return result.error().code;
    }
    ButtonDesc close_desc;
    close_desc.label = "取消";
    close_desc.kind = libliui::ui::ButtonKind::secondary;
    close_desc.height = layout.close_button.height;
    if (state.composite_close_hovered) {
        close_desc.state = ButtonState::hovered;
    }
    if (const auto result = libliui::ui::draw_button(
            ui_canvas, layout.close_button, close_desc);
        !result) {
        return result.error().code;
    }
    const auto draw_preset =
        [&](const Rect& rect, std::string_view label,
            bool hovered) -> libliui_result {
        ButtonDesc preset_desc;
        preset_desc.label = label;
        preset_desc.kind = libliui::ui::ButtonKind::secondary;
        preset_desc.height = rect.height;
        if (hovered) {
            preset_desc.state = ButtonState::hovered;
        }
        if (const auto result = libliui::ui::draw_button(
                ui_canvas, rect, preset_desc);
            !result) {
            return result.error().code;
        }
        return LIBLIUI_RESULT_OK;
    };
    if (const auto result = draw_preset(
            layout.first_preset_button, "取第一盘地点",
            state.composite_first_preset_hovered);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_preset(
            layout.second_preset_button, "取第二盘地点",
            state.composite_second_preset_hovered);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_input_panel(
    libliui::ui::Canvas& ui_canvas, ShellState& state) {
    const Rect panel = state.input_panel_rect;
    const ShellInputLayout layout = shell_input_layout(panel);

    if (const auto result =
            ui_canvas.fill(panel, 10.0f, ThemeColor::elevated);
        !result) {
        return result.error().code;
    }
    if (const auto result =
            ui_canvas.stroke(panel, 10.0f, 1.0f, ThemeColor::border);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            panel.x + 20.0f, panel.y + 30.0f, "时间与地点",
            TextRole::title, ThemeColor::text);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            panel.x + 20.0f, panel.y + 52.0f,
            "星盘时刻格式 YYYY-MM-DDTHH:MM:SS；留空保持当前 TDB/UT1。",
            TextRole::caption, ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    const auto draw_field =
        [&](std::size_t index, const Rect& rect,
            std::string_view placeholder) -> libliui_result {
        TextFieldDesc desc;
        const auto& edit = state.input_edits[index];
        const std::string_view value =
            edit ? edit->text() : std::string_view{};
        desc.value = value;
        desc.placeholder = placeholder;
        desc.height = rect.height;
        if (state.input_focus == static_cast<int>(index)) {
            desc.state = TextFieldState::focused;
        } else if (state.input_hovered_field ==
                   static_cast<int>(index)) {
            desc.state = TextFieldState::hovered;
        }
        if (const auto result =
                libliui::ui::draw_text_field(ui_canvas, rect, desc);
            !result) {
            return result.error().code;
        }
        if (state.input_focus != static_cast<int>(index) || !edit) {
            return LIBLIUI_RESULT_OK;
        }
        const std::size_t cursor =
            std::min(edit->cursor(), value.size());
        auto width = ui_canvas.measure_text(
            value.substr(0, cursor), TextRole::label,
            ThemeColor::text);
        if (!width) {
            return width.error().code;
        }
        const float caret_x = std::min(
            rect.x + 12.0f + *width, rect.x + rect.width - 6.0f);
        if (const auto result = ui_canvas.fill(
                Rect{caret_x, rect.y + 9.0f, 2.0f,
                     rect.height - 18.0f},
                0.0f, ThemeColor::accent);
            !result) {
            return result.error().code;
        }
        return LIBLIUI_RESULT_OK;
    };
    const bool steps_enabled =
        !state.input_edits[1] ||
        state.input_edits[1]->text().empty();
    const auto draw_step =
        [&](const Rect& rect, int index,
            std::string_view label) -> libliui_result {
        ButtonDesc desc;
        desc.label = label;
        desc.kind = ButtonKind::ghost;
        desc.height = rect.height;
        if (!steps_enabled) {
            desc.state = ButtonState::disabled;
        } else if (state.input_step_hover == index) {
            desc.state = ButtonState::hovered;
        }
        if (const auto result =
                libliui::ui::draw_button(ui_canvas, rect, desc);
            !result) {
            return result.error().code;
        }
        return LIBLIUI_RESULT_OK;
    };
    const auto draw_pick =
        [&](const Rect& rect, int index) -> libliui_result {
        ButtonDesc desc;
        desc.label = "▾";
        desc.kind = ButtonKind::ghost;
        desc.height = rect.height;
        if (!steps_enabled) {
            desc.state = ButtonState::disabled;
        } else if (state.input_pick_hover == index) {
            desc.state = ButtonState::hovered;
        }
        if (const auto result =
                libliui::ui::draw_button(ui_canvas, rect, desc);
            !result) {
            return result.error().code;
        }
        return LIBLIUI_RESULT_OK;
    };

    if (const auto result = ui_canvas.draw_text(
            layout.time_field.x, panel.y + 72.0f,
            "星盘时刻（滚轮：时，Shift：日）",
            TextRole::caption, ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            layout.basis_control.x, panel.y + 72.0f, "时间基准",
            TextRole::caption, ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            layout.local_time_field.x, panel.y + 134.0f,
            "四柱用时（北京时间；滚轮：时，Shift：日）",
            TextRole::caption,
            ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            layout.year_pillar_field.x, panel.y + 196.0f,
            "显式年柱（如甲子）", TextRole::caption,
            ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            layout.month_branch_field.x, panel.y + 196.0f,
            "月支（如寅）", TextRole::caption,
           ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            layout.hour_branch_field.x, panel.y + 196.0f,
            "时支（如戌）", TextRole::caption,
            ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            layout.latitude_field.x, panel.y + 290.0f,
            "纬度（北纬为正）", TextRole::caption,
            ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            layout.longitude_field.x, panel.y + 290.0f,
            "经度（东经为正）", TextRole::caption,
            ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            layout.flow_age_field.x, panel.y + 352.0f,
            "流年虚岁（1 岁起；留空不标）", TextRole::caption,
            ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            layout.return_target_field.x, panel.y + 414.0f,
            "返照目标时刻（仅返照盘；留空取下一返照）",
            TextRole::caption, ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            layout.target_time_field.x, panel.y + 476.0f,
            "流年/推运/太阳弧目标时刻（留空取星盘时刻）",
            TextRole::caption, ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            layout.house_control.x, panel.y + 538.0f, "宫制",
            TextRole::caption, ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            layout.day_control.x, panel.y + 538.0f, "昼夜（卦气）",
            TextRole::caption, ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }

    if (const auto result = draw_field(
            0, layout.time_field, "YYYY-MM-DDTHH:MM:SS");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result =
            draw_field(1, layout.local_time_field, "YYYY-MM-DDTHH:MM:SS");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result =
            draw_field(2, layout.year_pillar_field, "甲子");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result =
            draw_field(3, layout.month_branch_field, "寅");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result =
            draw_field(4, layout.hour_branch_field, "戌");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    const std::array<std::pair<const Rect*, const char*>, 6> steps = {{
        {&layout.year_pillar_prev, "‹"},
        {&layout.year_pillar_next, "›"},
        {&layout.month_branch_prev, "‹"},
        {&layout.month_branch_next, "›"},
        {&layout.hour_branch_prev, "‹"},
        {&layout.hour_branch_next, "›"},
    }};
    for (std::size_t index = 0; index < steps.size(); ++index) {
        if (const auto result =
                draw_step(*steps[index].first,
                          static_cast<int>(index),
                          steps[index].second);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    const std::array<const Rect*, 3> picks = {
        &layout.year_pillar_pick, &layout.month_branch_pick,
        &layout.hour_branch_pick};
    for (std::size_t index = 0; index < picks.size(); ++index) {
        if (const auto result = draw_pick(
                *picks[index], static_cast<int>(index));
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    if (const auto result =
            draw_field(5, layout.latitude_field, "39.9042");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result =
            draw_field(6, layout.longitude_field, "116.4074");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result =
            draw_field(7, layout.flow_age_field, "15");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    ButtonDesc flow_now_desc;
    flow_now_desc.label = "当前";
    flow_now_desc.kind = ButtonKind::secondary;
    flow_now_desc.height = layout.flow_age_now_button.height;
    if (state.input_flow_now_hovered) {
        flow_now_desc.state = ButtonState::hovered;
    }
    if (const auto result = libliui::ui::draw_button(
            ui_canvas, layout.flow_age_now_button, flow_now_desc);
        !result) {
        return result.error().code;
    }
    if (const auto result =
            draw_field(8, layout.return_target_field,
                       "YYYY-MM-DDTHH:MM:SS");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result =
            draw_field(9, layout.target_time_field,
                       "YYYY-MM-DDTHH:MM:SS");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }

    if (const auto result = ui_canvas.draw_text(
            panel.x + 20.0f, panel.y + 242.0f,
            "留空沿用当前；四柱用时非空时忽略以上三项。",
            TextRole::caption, ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }

    static constexpr std::array<std::string_view, 2> kBasisLabels = {
        "UTC", "UT1"};
    SegmentedDesc basis_desc;
    basis_desc.labels = kBasisLabels;
    basis_desc.selected =
        state.input_time_basis == qizheng::CivilTimeBasis::Utc ? 0 : 1;
    basis_desc.hovered = state.input_basis_hover;
    basis_desc.height = layout.basis_control.height;
    if (const auto result = libliui::ui::draw_segmented(
            ui_canvas, layout.basis_control, basis_desc);
        !result) {
        return result.error().code;
    }

    static constexpr std::array<std::string_view, 2> kHouseLabels = {
        "Placidus", "整宫制"};
    SegmentedDesc house_desc;
    house_desc.labels = kHouseLabels;
    house_desc.selected =
        state.input_house_system ==
                qizheng::western::HouseSystem::Placidus
            ? 0
            : 1;
    house_desc.hovered = state.input_house_hover;
    house_desc.height = layout.house_control.height;
    if (const auto result = libliui::ui::draw_segmented(
            ui_canvas, layout.house_control, house_desc);
        !result) {
        return result.error().code;
    }
    static constexpr std::array<std::string_view, 2> kDayLabels = {
        "昼生", "夜生"};
    SegmentedDesc day_desc;
    day_desc.labels = kDayLabels;
    day_desc.selected = state.input_day_birth ? 0 : 1;
    day_desc.hovered = state.input_day_hover;
    day_desc.height = layout.day_control.height;
    if (const auto result = libliui::ui::draw_segmented(
            ui_canvas, layout.day_control, day_desc);
        !result) {
        return result.error().code;
    }

    if (state.input_error.empty()) {
        if (const auto result = ui_canvas.draw_text(
                panel.x + 20.0f, panel.y + 598.0f,
                "Tab 切换字段 · 回车应用 · Esc 取消",
                TextRole::caption, ThemeColor::text_dim);
            !result) {
            return result.error().code;
        }
    } else if (const auto result = ui_canvas.draw_text(
                   panel.x + 20.0f, panel.y + 598.0f,
                   state.input_error, TextRole::caption,
                   ThemeColor::danger);
               !result) {
        return result.error().code;
    }

    ButtonDesc apply_desc;
    apply_desc.label = "应用";
    apply_desc.kind = libliui::ui::ButtonKind::primary;
    apply_desc.height = layout.apply_button.height;
    if (state.input_apply_hovered) {
        apply_desc.state = ButtonState::hovered;
    }
    if (const auto result = libliui::ui::draw_button(
            ui_canvas, layout.apply_button, apply_desc);
        !result) {
        return result.error().code;
    }
    ButtonDesc close_desc;
    close_desc.label = "取消";
    close_desc.kind = libliui::ui::ButtonKind::secondary;
    close_desc.height = layout.close_button.height;
    if (state.input_close_hovered) {
        close_desc.state = ButtonState::hovered;
    }
    if (const auto result = libliui::ui::draw_button(
            ui_canvas, layout.close_button, close_desc);
        !result) {
        return result.error().code;
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_input_picker(
    libliui::ui::Canvas& ui_canvas, ShellState& state,
    const Rect& content) {
    if (state.input_picker_field < 0) {
        return LIBLIUI_RESULT_OK;
    }
    const auto choices = input_picker_choices(state);
    if (choices.empty()) {
        close_input_picker(state);
        return LIBLIUI_RESULT_OK;
    }
    std::vector<MenuItem> items;
    items.reserve(choices.size());
    for (const InputPickerChoice& choice : choices) {
        items.push_back(MenuItem{
            choice.label, {},
            choice.checked ? libliui::ui::MenuItemFlag::checked
                           : libliui::ui::MenuItemFlag::none});
    }
    const MenuDesc desc{items, state.input_picker_hover, -1};
    const ShellInputLayout layout =
        shell_input_layout(state.input_panel_rect);
    state.input_picker_rect = shell_input_picker_rect(
        layout, content, state.input_picker_field, choices.size());
    if (const auto result = libliui::ui::draw_menu(
            ui_canvas, state.input_picker_rect, desc);
        !result) {
        return result.error().code;
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_partner_panel(
    libliui::ui::Canvas& ui_canvas, ShellState& state) {
    const Rect panel = state.partner_panel_rect;
    const ShellPartnerLayout layout = shell_partner_layout(panel);

    if (const auto result =
            ui_canvas.fill(panel, 10.0f, ThemeColor::elevated);
        !result) {
        return result.error().code;
    }
    if (const auto result =
            ui_canvas.stroke(panel, 10.0f, 1.0f, ThemeColor::border);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            panel.x + 20.0f, panel.y + 30.0f, "第二盘",
            TextRole::title, ThemeColor::text);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            panel.x + 20.0f, panel.y + 52.0f,
            "留空沿用第一盘；时间基准只用于这里填写的民用时。",
            TextRole::caption, ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    const auto draw_field =
        [&](std::size_t index, const Rect& rect,
            std::string_view placeholder) -> libliui_result {
        TextFieldDesc desc;
        const auto& edit = state.partner_edits[index];
        const std::string_view value =
            edit ? edit->text() : std::string_view{};
        desc.value = value;
        desc.placeholder = placeholder;
        desc.height = rect.height;
        if (state.partner_focus == static_cast<int>(index)) {
            desc.state = TextFieldState::focused;
        } else if (state.partner_hovered_field ==
                   static_cast<int>(index)) {
            desc.state = TextFieldState::hovered;
        }
        if (const auto result =
                libliui::ui::draw_text_field(ui_canvas, rect, desc);
            !result) {
            return result.error().code;
        }
        if (state.partner_focus != static_cast<int>(index) || !edit) {
            return LIBLIUI_RESULT_OK;
        }
        const std::size_t cursor =
            std::min(edit->cursor(), value.size());
        auto width = ui_canvas.measure_text(
            value.substr(0, cursor), TextRole::label,
            ThemeColor::text);
        if (!width) {
            return width.error().code;
        }
        const float caret_x = std::min(
            rect.x + 12.0f + *width, rect.x + rect.width - 6.0f);
        if (const auto result = ui_canvas.fill(
                Rect{caret_x, rect.y + 9.0f, 2.0f,
                     rect.height - 18.0f},
                0.0f, ThemeColor::accent);
            !result) {
            return result.error().code;
        }
        return LIBLIUI_RESULT_OK;
    };

    const std::string time_label =
        state.partner_time_jd_override
            ? "第二盘时刻（JD 覆盖；留空保持）"
            : "第二盘时刻（留空沿用第一盘）";
    if (const auto result = ui_canvas.draw_text(
            layout.time_field.x, panel.y + 72.0f, time_label,
            TextRole::caption, ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            layout.basis_control.x, panel.y + 72.0f, "时间基准",
            TextRole::caption, ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            layout.latitude_field.x, panel.y + 132.0f,
            "第二盘纬度（留空沿用第一盘）", TextRole::caption,
            ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            layout.longitude_field.x, panel.y + 132.0f,
            "第二盘经度（留空沿用第一盘）", TextRole::caption,
            ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    if (const auto result = draw_field(
            0, layout.time_field, "YYYY-MM-DDTHH:MM:SS");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_field(
            1, layout.latitude_field, "39.9042");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_field(
            2, layout.longitude_field, "116.4074");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }

    static constexpr std::array<std::string_view, 2> kBasisLabels = {
        "UTC", "UT1"};
    SegmentedDesc basis_desc;
    basis_desc.labels = kBasisLabels;
    basis_desc.selected =
        state.partner_time_basis == qizheng::CivilTimeBasis::Utc ? 0 : 1;
    basis_desc.hovered = state.partner_basis_hover;
    basis_desc.height = layout.basis_control.height;
    if (const auto result = libliui::ui::draw_segmented(
            ui_canvas, layout.basis_control, basis_desc);
        !result) {
        return result.error().code;
    }

    if (const auto result = ui_canvas.draw_text(
            panel.x + 20.0f, panel.y + 196.0f,
            state.partner_time_jd_override
                ? "当前第二盘时刻为命令行 JD 覆盖值；填写民用时覆盖，或点“沿用第一盘时刻”。"
                : "第二盘覆盖值独立保存；清空后回到沿用第一盘。",
            TextRole::caption, ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    if (state.partner_error.empty()) {
        if (const auto result = ui_canvas.draw_text(
                panel.x + 20.0f, panel.y + 226.0f,
                "Tab 切换字段 · 回车应用 · Esc 取消",
                TextRole::caption, ThemeColor::text_dim);
            !result) {
            return result.error().code;
        }
    } else if (const auto result = ui_canvas.draw_text(
                   panel.x + 20.0f, panel.y + 226.0f,
                   state.partner_error, TextRole::caption,
                   ThemeColor::danger);
               !result) {
        return result.error().code;
    }

    ButtonDesc apply_desc;
    apply_desc.label = "应用";
    apply_desc.kind = libliui::ui::ButtonKind::primary;
    apply_desc.height = layout.apply_button.height;
    if (state.partner_apply_hovered) {
        apply_desc.state = ButtonState::hovered;
    }
    if (const auto result = libliui::ui::draw_button(
            ui_canvas, layout.apply_button, apply_desc);
        !result) {
        return result.error().code;
    }
    ButtonDesc close_desc;
    close_desc.label = "取消";
    close_desc.kind = libliui::ui::ButtonKind::secondary;
    close_desc.height = layout.close_button.height;
    if (state.partner_close_hovered) {
        close_desc.state = ButtonState::hovered;
    }
    if (const auto result = libliui::ui::draw_button(
            ui_canvas, layout.close_button, close_desc);
        !result) {
        return result.error().code;
    }
    if (state.partner_time_jd_override) {
        ButtonDesc clear_desc;
        clear_desc.label = "沿用第一盘时刻";
        clear_desc.kind = libliui::ui::ButtonKind::secondary;
        clear_desc.height = layout.clear_button.height;
        if (state.partner_clear_button_hovered) {
            clear_desc.state = ButtonState::hovered;
        }
        if (const auto result = libliui::ui::draw_button(
                ui_canvas, layout.clear_button, clear_desc);
            !result) {
            return result.error().code;
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_unavailable_page(
    const Canvas& canvas, const Rect& area, const Theme& theme,
    std::string_view message) {
    if (const auto result = as_result(canvas.fill_rect(
            {area.x, area.y, area.width, area.height}, rgb(0xf7f8fb)));
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    auto style = libliui::ui::text_style(theme, TextRole::body,
                                         ThemeColor::text_dim);
    if (!style) {
        return style.error().code;
    }
    auto width = canvas.measure_text(message, *style);
    if (!width) {
        return width.error().code;
    }
    auto metrics = canvas.text_metrics(*style);
    if (!metrics) {
        return metrics.error().code;
    }
    const float x = area.x + (area.width - *width) * 0.5f;
    const float baseline =
        area.y + area.height * 0.5f +
        (metrics->ascent - metrics->descent) * 0.5f;
    if (auto result = canvas.draw_text(x, baseline, message, *style);
        !result) {
        return result.error().code;
    }
    return LIBLIUI_RESULT_OK;
}

}  // namespace

std::vector<InputPickerChoice>
input_picker_choices(const ShellState& state) {
    std::vector<InputPickerChoice> choices;
    if (state.input_picker_field == 2) {
        std::optional<qizheng::Pillar> edit;
        if (state.input_edits[2]) {
            if (const auto parsed = parse_year_pillar(
                    state.input_edits[2]->text());
                parsed) {
                edit = *parsed;
            }
        }
        if (state.input_picker_stem < 0) {
            for (std::size_t index = 0;
                 index < kInputStemLabels.size(); ++index) {
                choices.push_back(InputPickerChoice{
                    std::string{kInputStemLabels[index]},
                    edit &&
                        static_cast<int>(edit->stem) ==
                            static_cast<int>(index)});
            }
            return choices;
        }
        if (state.input_picker_stem >=
            static_cast<int>(kHeavenlyStemCount)) {
            return {};
        }
        const std::size_t parity =
            static_cast<std::size_t>(state.input_picker_stem) % 2;
        for (std::size_t index = 0; index < 6; ++index) {
            const std::size_t branch_index = parity + index * 2;
            choices.push_back(InputPickerChoice{
                qizheng::pillar_name(qizheng::Pillar{
                    static_cast<qizheng::HeavenlyStem>(
                        state.input_picker_stem),
                    static_cast<qizheng::EarthlyBranch>(
                        branch_index)}),
                edit &&
                    static_cast<int>(edit->branch) ==
                        static_cast<int>(branch_index) &&
                    static_cast<int>(edit->stem) ==
                        state.input_picker_stem});
        }
        return choices;
    }
    if (state.input_picker_field != 3 &&
        state.input_picker_field != 4) {
        return choices;
    }
    const std::size_t field =
        static_cast<std::size_t>(state.input_picker_field);
    const auto branch =
        state.input_edits[field]
            ? parse_branch(state.input_edits[field]->text())
            : std::optional<qizheng::EarthlyBranch>{};
    for (std::size_t index = 0; index < kInputBranchLabels.size();
         ++index) {
        choices.push_back(InputPickerChoice{
            std::string{kInputBranchLabels[index]},
            branch &&
                static_cast<int>(*branch) == static_cast<int>(index)});
    }
    return choices;
}

Rect shell_input_picker_rect(const ShellInputLayout& layout,
                             const Rect& content, int field,
                             std::size_t item_count) noexcept {
    if (field < 2 || field > 4 || item_count == 0) {
        return {};
    }
    const Rect* anchor = field == 2
                             ? &layout.year_pillar_pick
                         : field == 3 ? &layout.month_branch_pick
                                      : &layout.hour_branch_pick;
    const float height =
        kInputPickerItemHeight * static_cast<float>(item_count);
    float x = anchor->x;
    float y = anchor->y + anchor->height + 4.0f;
    const float min_x = content.x + 8.0f;
    const float min_y = content.y + 8.0f;
    const float max_x =
        content.x + content.width - kInputPickerWidth - 8.0f;
    const float max_y =
        content.y + content.height - height - 8.0f;
    if (x > max_x) {
        x = max_x;
    }
    if (x < min_x) {
        x = min_x;
    }
    if (y > max_y) {
        y = anchor->y - height - 4.0f;
    }
    if (y > max_y) {
        y = max_y;
    }
    if (y < min_y) {
        y = min_y;
    }
    return Rect{x, y, kInputPickerWidth, height};
}

ShellInputLayout shell_input_layout(const Rect& panel) noexcept {
    return ShellInputLayout{
        .time_field = Rect{panel.x + 20.0f, panel.y + 80.0f, 330.0f,
                           36.0f},
        .basis_control = Rect{panel.x + 362.0f, panel.y + 80.0f, 158.0f,
                              36.0f},
        .local_time_field = Rect{panel.x + 20.0f, panel.y + 142.0f,
                                 500.0f, 36.0f},
        .year_pillar_field = Rect{panel.x + 20.0f, panel.y + 204.0f,
                                  104.0f, 36.0f},
        .month_branch_field = Rect{panel.x + 190.0f, panel.y + 204.0f,
                                   104.0f, 36.0f},
        .hour_branch_field = Rect{panel.x + 360.0f, panel.y + 204.0f,
                                  104.0f, 36.0f},
        .year_pillar_prev = Rect{panel.x + 124.0f, panel.y + 204.0f,
                                 17.0f, 36.0f},
        .year_pillar_next = Rect{panel.x + 141.0f, panel.y + 204.0f,
                                 17.0f, 36.0f},
        .month_branch_prev = Rect{panel.x + 294.0f, panel.y + 204.0f,
                                  17.0f, 36.0f},
        .month_branch_next = Rect{panel.x + 311.0f, panel.y + 204.0f,
                                  17.0f, 36.0f},
        .hour_branch_prev = Rect{panel.x + 464.0f, panel.y + 204.0f,
                                 17.0f, 36.0f},
        .hour_branch_next = Rect{panel.x + 481.0f, panel.y + 204.0f,
                                 17.0f, 36.0f},
        .year_pillar_pick = Rect{panel.x + 158.0f, panel.y + 204.0f,
                                 17.0f, 36.0f},
        .month_branch_pick = Rect{panel.x + 328.0f, panel.y + 204.0f,
                                  17.0f, 36.0f},
        .hour_branch_pick = Rect{panel.x + 498.0f, panel.y + 204.0f,
                                 17.0f, 36.0f},
        .latitude_field = Rect{panel.x + 20.0f, panel.y + 298.0f, 240.0f,
                               36.0f},
        .longitude_field = Rect{panel.x + 280.0f, panel.y + 298.0f,
                                240.0f, 36.0f},
        .flow_age_field = Rect{panel.x + 20.0f, panel.y + 360.0f, 390.0f,
                               36.0f},
        .flow_age_now_button = Rect{panel.x + 420.0f,
                                    panel.y + 360.0f, 100.0f, 36.0f},
        .return_target_field = Rect{panel.x + 20.0f, panel.y + 422.0f,
                                    500.0f, 36.0f},
        .target_time_field = Rect{panel.x + 20.0f, panel.y + 484.0f,
                                  500.0f, 36.0f},
        .house_control = Rect{panel.x + 20.0f, panel.y + 546.0f, 240.0f,
                              36.0f},
        .day_control = Rect{panel.x + 280.0f, panel.y + 546.0f, 240.0f,
                            36.0f},
        .apply_button = Rect{panel.x + 20.0f, panel.y + 618.0f, 100.0f,
                             36.0f},
        .close_button = Rect{panel.x + 132.0f, panel.y + 618.0f, 100.0f,
                             36.0f},
    };
}

ShellPartnerLayout shell_partner_layout(const Rect& panel) noexcept {
    return ShellPartnerLayout{
        .time_field = Rect{panel.x + 20.0f, panel.y + 80.0f, 330.0f,
                           36.0f},
        .basis_control = Rect{panel.x + 362.0f, panel.y + 80.0f, 158.0f,
                              36.0f},
        .latitude_field = Rect{panel.x + 20.0f, panel.y + 140.0f, 240.0f,
                               36.0f},
        .longitude_field = Rect{panel.x + 280.0f, panel.y + 140.0f,
                                240.0f, 36.0f},
        .apply_button = Rect{panel.x + 20.0f, panel.y + 254.0f, 100.0f,
                             36.0f},
        .close_button = Rect{panel.x + 132.0f, panel.y + 254.0f, 100.0f,
                             36.0f},
        .clear_button = Rect{panel.x + 244.0f, panel.y + 254.0f, 140.0f,
                             36.0f},
    };
}

void close_partner_panel(ShellState& state) noexcept {
    state.partner_open = false;
    state.partner_focus = -1;
    state.partner_apply_requested = false;
    state.partner_clear_jd_requested = false;
    state.partner_error.clear();
    state.partner_time_jd_override = false;
    clear_partner_hover(state);
}

ShellCompositeLayout shell_composite_layout(
    const Rect& panel) noexcept {
    return ShellCompositeLayout{
        .method_control = Rect{panel.x + 20.0f, panel.y + 80.0f,
                               240.0f, 36.0f},
        .latitude_field = Rect{panel.x + 20.0f, panel.y + 140.0f,
                               240.0f, 36.0f},
        .longitude_field = Rect{panel.x + 280.0f, panel.y + 140.0f,
                                240.0f, 36.0f},
        .apply_button = Rect{panel.x + 20.0f, panel.y + 254.0f,
                             100.0f, 36.0f},
        .close_button = Rect{panel.x + 132.0f, panel.y + 254.0f,
                             100.0f, 36.0f},
        .first_preset_button = Rect{panel.x + 244.0f, panel.y + 254.0f,
                                    128.0f, 36.0f},
        .second_preset_button = Rect{panel.x + 384.0f, panel.y + 254.0f,
                                     128.0f, 36.0f},
    };
}

ShellRelationshipFilterLayout shell_relationship_filter_layout(
    const Rect& panel) noexcept {
    return ShellRelationshipFilterLayout{
        .aspect_control = Rect{panel.x + 20.0f, panel.y + 90.0f,
                               500.0f, 36.0f},
        .body_control = Rect{panel.x + 20.0f, panel.y + 150.0f,
                             500.0f, 36.0f},
        .apply_button = Rect{panel.x + 20.0f, panel.y + 200.0f,
                             100.0f, 36.0f},
        .close_button = Rect{panel.x + 132.0f, panel.y + 200.0f,
                             100.0f, 36.0f},
    };
}

ShellTransitSearchLayout shell_transit_search_layout(
    const Rect& panel) noexcept {
    return ShellTransitSearchLayout{
        .start_field = Rect{panel.x + 20.0f, panel.y + 80.0f,
                            240.0f, 36.0f},
        .end_field = Rect{panel.x + 280.0f, panel.y + 80.0f,
                          240.0f, 36.0f},
        .body_control = Rect{panel.x + 20.0f, panel.y + 142.0f,
                             500.0f, 36.0f},
        .apply_button = Rect{panel.x + 20.0f, panel.y + 508.0f,
                             100.0f, 36.0f},
        .prev_button = Rect{panel.x + 130.0f, panel.y + 508.0f,
                            100.0f, 36.0f},
        .next_button = Rect{panel.x + 240.0f, panel.y + 508.0f,
                            100.0f, 36.0f},
        .close_button = Rect{panel.x + 350.0f, panel.y + 508.0f,
                             100.0f, 36.0f},
    };
}

void close_composite_panel(ShellState& state) noexcept {
    state.composite_open = false;
    state.composite_focus = -1;
    state.composite_apply_requested = false;
    state.composite_error.clear();
    clear_composite_hover(state);
}

void close_transit_search_panel(ShellState& state) noexcept {
    state.transit_search_open = false;
    state.transit_search_focus = -1;
    state.transit_search_apply_requested = false;
    state.transit_search_error.clear();
    state.transit_search_page = 0;
    clear_transit_search_hover(state);
}

void close_relationship_filter_panel(ShellState& state) noexcept {
    state.relationship_filter_open = false;
    state.relationship_filter_apply_requested = false;
    state.relationship_filter_error.clear();
    clear_relationship_filter_hover(state);
}

[[nodiscard]] bool ensure_transit_search_edits(ShellState& state) {
    for (auto& edit : state.transit_search_edits) {
        if (edit) {
            continue;
        }
        auto created = libliui::ui::TextEdit::create(false);
        if (!created) {
            return false;
        }
        edit.emplace(std::move(*created));
    }
    return true;
}

void set_transit_search_focus(ShellState& state,
                              int field) noexcept {
    if (field < 0 ||
        field >= static_cast<int>(
                     state.transit_search_edits.size())) {
        state.transit_search_focus = -1;
        return;
    }
    state.transit_search_focus = field;
    state.transit_search_error.clear();
    auto& edit =
        state.transit_search_edits[static_cast<std::size_t>(field)];
    if (edit) {
        const std::size_t end = edit->text().size();
        (void)edit->set_selection(end, end);
    }
}

[[nodiscard]] int transit_search_field_at(
    const ShellTransitSearchLayout& layout, float x,
    float y) noexcept {
    const std::array<const Rect*, 2> fields = {
        &layout.start_field, &layout.end_field};
    for (std::size_t index = 0; index < fields.size(); ++index) {
        if (contains(*fields[index], x, y)) {
            return static_cast<int>(index);
        }
    }
    return -1;
}

[[nodiscard]] const TransitSearchCurrent* matching_search_current(
    const ShellState& state, const ShellViews& views) noexcept {
    if (views.transit_search == nullptr ||
        !views.transit_search->has_result) {
        return nullptr;
    }
    return views.transit_search->mode == chart_search_mode(state.kind)
               ? views.transit_search
               : nullptr;
}

void open_transit_search_panel(ShellState& state,
                               const ShellViews& views) {
    close_input_panel(state);
    close_partner_panel(state);
    close_composite_panel(state);
    close_relationship_filter_panel(state);
    state.menu_open = false;
    state.hovered_item = -1;
    state.transit_search_open = true;
    state.transit_search_focus = -1;
    state.transit_search_error.clear();
    state.transit_search_apply_requested = false;
    state.transit_search_page = 0;
    clear_transit_search_hover(state);

    if (!ensure_transit_search_edits(state)) {
        state.transit_search_error = "无法初始化搜索字段";
        return;
    }
    const TransitSearchCurrent fallback;
    const TransitSearchCurrent* matched =
        matching_search_current(state, views);
    const TransitSearchCurrent& current =
        matched != nullptr ? *matched : fallback;
    state.transit_search_body =
        current.has_result
            ? static_cast<int>(current.body_index)
            : 0;
    const std::array<std::string, 2> values = {
        current.has_result ? current.start_text : std::string{},
        current.has_result ? current.end_text : std::string{},
    };
    for (std::size_t index = 0; index < values.size(); ++index) {
        const auto set =
            state.transit_search_edits[index]->set_text(values[index]);
        if (!set) {
            state.transit_search_error = "无法写入搜索字段";
            return;
        }
        const std::size_t end = values[index].size();
        (void)state.transit_search_edits[index]->set_selection(end, end);
    }
}

void open_relationship_filter_panel(ShellState& state,
                                    const ShellViews& views) {
    close_input_panel(state);
    close_partner_panel(state);
    close_composite_panel(state);
    close_transit_search_panel(state);
    state.menu_open = false;
    state.hovered_item = -1;
    state.relationship_filter_open = true;
    state.relationship_filter_apply_requested = false;
    state.relationship_filter_error.clear();
    clear_relationship_filter_hover(state);
    const RelationshipFilter fallback;
    const RelationshipFilter& current =
        views.relationship_filter != nullptr
            ? *views.relationship_filter
            : fallback;
    state.relationship_filter_aspect =
        std::clamp(static_cast<int>(current.aspect_group), 0, 2);
    state.relationship_filter_body = 0;
    if (current.body) {
        const auto found = std::find(
            qizheng::western::kBodyOrder.begin(),
            qizheng::western::kBodyOrder.end(), *current.body);
        if (found != qizheng::western::kBodyOrder.end()) {
            state.relationship_filter_body =
                static_cast<int>(found -
                                 qizheng::western::kBodyOrder.begin()) +
                1;
        }
    }
}

int shell_segment_at(const Rect& rect, int count, float x,
                     float y) noexcept {
    if (count <= 0 || rect.width <= 0.0f || !contains(rect, x, y)) {
        return -1;
    }
    const float fraction = (x - rect.x) / rect.width;
    int index = static_cast<int>(fraction * static_cast<float>(count));
    index = std::clamp(index, 0, count - 1);
    return index;
}

std::array<MenuItem, kChartKindCount> chart_menu_items(
    ChartKind current) {
    std::array<MenuItem, kChartKindCount> items{};
    for (std::size_t index = 0; index < kChartKindCount; ++index) {
        const ChartKind kind = chart_kind_at(index);
        items[index] = MenuItem{
            chart_kind_label(kind), {},
            kind == current ? libliui::ui::MenuItemFlag::checked
                            : libliui::ui::MenuItemFlag::none};
    }
    return items;
}

bool select_chart_kind(ShellState& state, ChartKind kind) noexcept {
    const bool changed = state.kind != kind || state.menu_open ||
                         state.hovered_item != -1 || state.input_open ||
                         state.partner_open || state.composite_open ||
                         state.transit_search_open ||
                         state.relationship_filter_open ||
                         !state.wheel_tip.empty();
    state.kind = kind;
    state.wheel_tip.clear();
    state.menu_open = false;
    state.hovered_item = -1;
    if (state.input_open) {
        close_input_panel(state);
    }
    if (state.partner_open) {
        close_partner_panel(state);
    }
    if (state.composite_open) {
        close_composite_panel(state);
    }
    if (state.transit_search_open) {
        close_transit_search_panel(state);
    }
    if (state.relationship_filter_open) {
        close_relationship_filter_panel(state);
    }
    return changed;
}

bool handle_shell_pointer(ShellState& state, const ShellViews& views,
                          const PointerEvent& event) {
    const bool was_menu_open = state.menu_open;
    const ShellInputLayout layout =
        shell_input_layout(state.input_panel_rect);
    const ShellPartnerLayout partner_layout =
        shell_partner_layout(state.partner_panel_rect);
    const ShellCompositeLayout composite_layout =
        shell_composite_layout(state.composite_panel_rect);
    const ShellTransitSearchLayout transit_search_layout =
        shell_transit_search_layout(state.transit_search_panel_rect);
    const ShellRelationshipFilterLayout relationship_filter_layout =
        shell_relationship_filter_layout(
            state.relationship_filter_panel_rect);
    bool changed = false;
    if (event.type == PointerEventType::press &&
        !state.wheel_tip.empty()) {
        state.wheel_tip.clear();
        changed = true;
    }

    if (state.input_open && state.input_picker_field >= 0) {
        const auto choices = input_picker_choices(state);
        if (choices.empty()) {
            close_input_picker(state);
            return false;
        }
        std::vector<MenuItem> items;
        items.reserve(choices.size());
        for (const InputPickerChoice& choice : choices) {
            items.push_back(MenuItem{
                choice.label, {},
                choice.checked
                    ? libliui::ui::MenuItemFlag::checked
                    : libliui::ui::MenuItemFlag::none});
        }
        const MenuDesc desc{items, -1, -1};
        switch (event.type) {
            case PointerEventType::move:
            case PointerEventType::enter: {
                int hovered = -1;
                if (const auto hit = libliui::ui::hit_menu(
                        desc, state.input_picker_rect, event.x,
                        event.y);
                    hit && hit->hit) {
                    hovered = hit->index;
                }
                if (state.input_picker_hover != hovered) {
                    state.input_picker_hover = hovered;
                    return true;
                }
                return false;
            }
            case PointerEventType::leave:
                if (state.input_picker_hover != -1) {
                    state.input_picker_hover = -1;
                    return true;
                }
                return false;
            case PointerEventType::press: {
                if (!press_left(event)) {
                    return false;
                }
                const auto hit = libliui::ui::hit_menu(
                    desc, state.input_picker_rect, event.x, event.y);
                if (!hit || !hit->hit || hit->index < 0 ||
                    static_cast<std::size_t>(hit->index) >=
                        choices.size()) {
                    close_input_picker(state);
                    return true;
                }
                if (state.input_picker_field == 2 &&
                    state.input_picker_stem < 0) {
                    state.input_picker_stem = hit->index;
                    state.input_picker_hover = -1;
                    state.input_picker_rect = {};
                    return true;
                }
                const std::size_t field =
                    static_cast<std::size_t>(state.input_picker_field);
                if (field >= state.input_edits.size() ||
                    !state.input_edits[field]) {
                    close_input_picker(state);
                    return true;
                }
                std::string value;
                if (field == 2) {
                    if (state.input_picker_stem < 0 ||
                        state.input_picker_stem >=
                            static_cast<int>(kHeavenlyStemCount)) {
                        close_input_picker(state);
                        return true;
                    }
                    const std::size_t parity =
                        static_cast<std::size_t>(
                            state.input_picker_stem) %
                        2;
                    const std::size_t branch_index =
                        parity +
                        static_cast<std::size_t>(hit->index) * 2;
                    if (branch_index >= kEarthlyBranchCount) {
                        return true;
                    }
                    value = qizheng::pillar_name(qizheng::Pillar{
                        static_cast<qizheng::HeavenlyStem>(
                            state.input_picker_stem),
                        static_cast<qizheng::EarthlyBranch>(
                            branch_index)});
                } else {
                    if (static_cast<std::size_t>(hit->index) >=
                        kEarthlyBranchCount) {
                        return true;
                    }
                    value = qizheng::branch_name(
                        static_cast<qizheng::EarthlyBranch>(
                            hit->index));
                }
                if (!state.input_edits[field]->set_text(value)) {
                    return true;
                }
                set_input_focus(state,
                                static_cast<int>(field));
                close_input_picker(state);
                return true;
            }
            case PointerEventType::release:
            case PointerEventType::scroll:
            case PointerEventType::relative_motion:
                return false;
        }
    }

    auto update_hover = [&] {
        const auto set = [&](auto& target, auto value) {
            if (target != value) {
                target = value;
                changed = true;
            }
        };
        set(state.button_hovered,
            contains(state.button_rect, event.x, event.y));
        set(state.input_button_hovered,
            contains(state.input_button_rect, event.x, event.y));
        set(state.partner_button_hovered,
            contains(state.partner_button_rect, event.x, event.y));
        set(state.composite_button_hovered,
            contains(state.composite_button_rect, event.x, event.y));
        set(state.transit_search_button_hovered,
            contains(state.transit_search_button_rect, event.x,
                     event.y));
        set(state.relationship_filter_button_hovered,
            contains(state.relationship_filter_button_rect, event.x,
                     event.y));
        int item = -1;
        if (state.menu_open) {
            const auto items = chart_menu_items(state.kind);
            const MenuDesc desc{items, -1, -1};
            if (const auto hit =
                    libliui::ui::hit_menu(desc, state.menu_rect,
                                          event.x, event.y);
                hit && hit->hit) {
                item = hit->index;
            }
        }
        set(state.hovered_item, item);

        int field = -1;
        int step = -1;
        int pick = -1;
        int basis = -1;
        int house = -1;
        int day = -1;
        bool apply = false;
        bool close = false;
        bool flow_now = false;
        if (state.input_open) {
            field = input_field_at(layout, event.x, event.y);
            step = input_step_at(layout, event.x, event.y);
            pick = input_pick_at(layout, event.x, event.y);
            basis = shell_segment_at(layout.basis_control, 2, event.x,
                                     event.y);
            house = shell_segment_at(layout.house_control, 2, event.x,
                                     event.y);
            day = shell_segment_at(layout.day_control, 2, event.x,
                                   event.y);
            apply = contains(layout.apply_button, event.x, event.y);
            close = contains(layout.close_button, event.x, event.y);
            flow_now = contains(layout.flow_age_now_button,
                                event.x, event.y);
        }
        set(state.input_hovered_field, field);
        set(state.input_step_hover, step);
        set(state.input_pick_hover, pick);
        set(state.input_basis_hover, basis);
        set(state.input_house_hover, house);
        set(state.input_day_hover, day);
        set(state.input_apply_hovered, apply);
        set(state.input_close_hovered, close);
        set(state.input_flow_now_hovered, flow_now);

        int partner_field = -1;
        int partner_basis = -1;
        bool partner_apply = false;
        bool partner_close = false;
        bool partner_clear = false;
        if (state.partner_open) {
            partner_field =
                partner_field_at(partner_layout, event.x, event.y);
            partner_basis = shell_segment_at(
                partner_layout.basis_control, 2, event.x, event.y);
            partner_apply = contains(
                partner_layout.apply_button, event.x, event.y);
            partner_close = contains(
                partner_layout.close_button, event.x, event.y);
            partner_clear =
                state.partner_time_jd_override &&
                contains(partner_layout.clear_button, event.x,
                         event.y);
        }
        set(state.partner_hovered_field, partner_field);
        set(state.partner_basis_hover, partner_basis);
        set(state.partner_apply_hovered, partner_apply);
        set(state.partner_close_hovered, partner_close);
        set(state.partner_clear_button_hovered, partner_clear);

        int composite_field = -1;
        int composite_method = -1;
        bool composite_apply = false;
        bool composite_close = false;
        bool composite_first_preset = false;
        bool composite_second_preset = false;
        if (state.composite_open) {
            composite_field = composite_field_at(
                composite_layout, event.x, event.y);
            composite_method = shell_segment_at(
                composite_layout.method_control, 2, event.x, event.y);
            composite_apply = contains(
                composite_layout.apply_button, event.x, event.y);
            composite_close = contains(
                composite_layout.close_button, event.x, event.y);
            composite_first_preset = contains(
                composite_layout.first_preset_button, event.x,
                event.y);
            composite_second_preset = contains(
                composite_layout.second_preset_button, event.x,
                event.y);
        }
        set(state.composite_hovered_field, composite_field);
        set(state.composite_method_hover, composite_method);
        set(state.composite_apply_hovered, composite_apply);
        set(state.composite_close_hovered, composite_close);
        set(state.composite_first_preset_hovered,
            composite_first_preset);
        set(state.composite_second_preset_hovered,
            composite_second_preset);

        int search_field = -1;
        int search_body = -1;
        bool search_apply = false;
        bool search_prev = false;
        bool search_next = false;
        bool search_close = false;
        if (state.transit_search_open) {
            search_field = transit_search_field_at(
                transit_search_layout, event.x, event.y);
            search_body = shell_segment_at(
                transit_search_layout.body_control,
                static_cast<int>(qizheng::western::kBodyCount),
                event.x, event.y);
            const TransitSearchCurrent* search_current =
                matching_search_current(state, views);
            const std::size_t total =
                search_current != nullptr
                    ? search_current->rows.size()
                    : 0;
            const std::size_t pages =
                total == 0
                    ? 1
                    : (total + kTransitSearchPageSize - 1) /
                          kTransitSearchPageSize;
            search_apply = contains(
                transit_search_layout.apply_button, event.x,
                event.y);
            search_prev =
                state.transit_search_page > 0 &&
                contains(transit_search_layout.prev_button, event.x,
                         event.y);
            search_next =
                state.transit_search_page + 1 < pages &&
                contains(transit_search_layout.next_button, event.x,
                         event.y);
            search_close = contains(
                transit_search_layout.close_button, event.x,
                event.y);
        }
        set(state.transit_search_hovered_field, search_field);
        set(state.transit_search_body_hover, search_body);
        set(state.transit_search_apply_hovered, search_apply);
        set(state.transit_search_prev_hovered, search_prev);
        set(state.transit_search_next_hovered, search_next);
        set(state.transit_search_close_hovered, search_close);

        int filter_aspect = -1;
        int filter_body = -1;
        bool filter_apply = false;
        bool filter_close = false;
        if (state.relationship_filter_open) {
            filter_aspect = shell_segment_at(
                relationship_filter_layout.aspect_control, 3,
                event.x, event.y);
            filter_body = shell_segment_at(
                relationship_filter_layout.body_control,
                static_cast<int>(
                    qizheng::western::kBodyCount) +
                    1,
                event.x, event.y);
            filter_apply = contains(
                relationship_filter_layout.apply_button, event.x,
                event.y);
            filter_close = contains(
                relationship_filter_layout.close_button, event.x,
                event.y);
        }
        set(state.relationship_filter_aspect_hover, filter_aspect);
        set(state.relationship_filter_body_hover, filter_body);
        set(state.relationship_filter_apply_hovered, filter_apply);
        set(state.relationship_filter_close_hovered, filter_close);
    };

    switch (event.type) {
        case PointerEventType::move:
        case PointerEventType::enter:
            update_hover();
            break;
        case PointerEventType::leave:
            if (state.button_hovered) {
                state.button_hovered = false;
                changed = true;
            }
            if (state.input_button_hovered) {
                state.input_button_hovered = false;
                changed = true;
            }
            if (state.partner_button_hovered) {
                state.partner_button_hovered = false;
                changed = true;
            }
            if (state.composite_button_hovered) {
                state.composite_button_hovered = false;
                changed = true;
            }
            if (state.transit_search_button_hovered) {
                state.transit_search_button_hovered = false;
                changed = true;
            }
            if (state.relationship_filter_button_hovered) {
                state.relationship_filter_button_hovered = false;
                changed = true;
            }
            if (state.hovered_item != -1) {
                state.hovered_item = -1;
                changed = true;
            }
            if (state.input_hovered_field != -1 ||
                state.input_step_hover != -1 ||
                state.input_pick_hover != -1 ||
                state.input_picker_hover != -1 ||
                state.input_basis_hover != -1 ||
                state.input_house_hover != -1 ||
                state.input_day_hover != -1 ||
                state.input_apply_hovered || state.input_close_hovered ||
                state.input_flow_now_hovered ||
                state.partner_hovered_field != -1 ||
                state.partner_basis_hover != -1 ||
                state.partner_apply_hovered ||
                state.partner_close_hovered ||
                state.partner_clear_button_hovered ||
                state.composite_hovered_field != -1 ||
                state.composite_method_hover != -1 ||
                state.composite_apply_hovered ||
                state.composite_close_hovered ||
                state.composite_first_preset_hovered ||
                state.composite_second_preset_hovered ||
                state.transit_search_hovered_field != -1 ||
                state.transit_search_body_hover != -1 ||
                state.transit_search_apply_hovered ||
                state.transit_search_prev_hovered ||
                state.transit_search_next_hovered ||
                state.transit_search_close_hovered ||
                state.relationship_filter_aspect_hover != -1 ||
                state.relationship_filter_body_hover != -1 ||
                state.relationship_filter_apply_hovered ||
                state.relationship_filter_close_hovered) {
                changed = true;
            }
            clear_input_hover(state);
            clear_partner_hover(state);
            clear_composite_hover(state);
            clear_transit_search_hover(state);
            clear_relationship_filter_hover(state);
            break;
        case PointerEventType::press:
            if (!press_left(event)) {
                break;
            }
            update_hover();
            if (contains(state.button_rect, event.x, event.y)) {
                state.menu_open = !state.menu_open;
                state.hovered_item = -1;
                if (state.menu_open) {
                    close_input_panel(state);
                    close_partner_panel(state);
                    close_composite_panel(state);
                    close_transit_search_panel(state);
                    close_relationship_filter_panel(state);
                }
                changed = true;
                break;
            }
            if (contains(state.input_button_rect, event.x, event.y)) {
                if (state.input_open) {
                    close_input_panel(state);
                } else {
                    open_input_panel(state, views);
                }
                changed = true;
                break;
            }
            if (contains(state.partner_button_rect, event.x, event.y)) {
                if (state.partner_open) {
                    close_partner_panel(state);
                } else {
                    open_partner_panel(state, views);
                }
                changed = true;
                break;
            }
            if (contains(state.composite_button_rect, event.x,
                         event.y)) {
                if (state.composite_open) {
                    close_composite_panel(state);
                } else {
                    open_composite_panel(state, views);
                }
                changed = true;
                break;
            }
            if (contains(state.transit_search_button_rect, event.x,
                         event.y)) {
                if (state.transit_search_open) {
                    close_transit_search_panel(state);
                } else {
                    open_transit_search_panel(state, views);
                }
                changed = true;
                break;
            }
            if (contains(state.relationship_filter_button_rect,
                         event.x, event.y)) {
                if (state.relationship_filter_open) {
                    close_relationship_filter_panel(state);
                } else {
                    open_relationship_filter_panel(state, views);
                }
                changed = true;
                break;
            }
            if (state.input_open) {
                if (state.input_hovered_field >= 0) {
                    set_input_focus(state, state.input_hovered_field);
                    changed = true;
                    break;
                }
                if (state.input_step_hover >= 0) {
                    changed = step_input_draft(
                        state, views, state.input_step_hover);
                    break;
                }
                if (state.input_pick_hover >= 0) {
                    if (!state.input_edits[1] ||
                        state.input_edits[1]->text().empty()) {
                        state.input_picker_field =
                            2 + state.input_pick_hover;
                        state.input_picker_stem = -1;
                        state.input_picker_hover = -1;
                        state.input_picker_rect = {};
                        state.input_error.clear();
                        changed = true;
                    }
                    break;
                }
                if (state.input_basis_hover >= 0) {
                    state.input_time_basis =
                        state.input_basis_hover == 0
                            ? qizheng::CivilTimeBasis::Utc
                            : qizheng::CivilTimeBasis::Ut1;
                    state.input_error.clear();
                    changed = true;
                    break;
                }
                if (state.input_house_hover >= 0) {
                    state.input_house_system =
                        state.input_house_hover == 0
                            ? qizheng::western::HouseSystem::Placidus
                            : qizheng::western::HouseSystem::WholeSign;
                    state.input_error.clear();
                    changed = true;
                    break;
                }
                if (state.input_day_hover >= 0) {
                    state.input_day_birth = state.input_day_hover == 0;
                    state.input_error.clear();
                    changed = true;
                    break;
                }
                if (contains(layout.flow_age_now_button, event.x,
                             event.y)) {
                    (void)fill_current_flow_age(state, views);
                    changed = true;
                    break;
                }
                if (contains(layout.apply_button, event.x, event.y)) {
                    state.input_apply_requested = true;
                    changed = true;
                    break;
                }
                if (contains(layout.close_button, event.x, event.y)) {
                    close_input_panel(state);
                    changed = true;
                    break;
                }
                if (!contains(state.input_panel_rect, event.x, event.y)) {
                    close_input_panel(state);
                    changed = true;
                }
                break;
            }
            if (state.composite_open) {
                if (state.composite_hovered_field >= 0) {
                    set_composite_focus(
                        state, state.composite_hovered_field);
                    changed = true;
                    break;
                }
                if (state.composite_method_hover >= 0) {
                    state.composite_use_reference =
                        state.composite_method_hover == 1;
                    state.composite_error.clear();
                    changed = true;
                    break;
                }
                const auto apply_preset =
                    [&](const qizheng::GeoLocation& location) -> bool {
                    state.composite_use_reference = true;
                    state.composite_error.clear();
                    if (!state.composite_edits[0] ||
                        !state.composite_edits[1]) {
                        return false;
                    }
                    const std::string latitude =
                        format_coordinate(location.latitude_deg);
                    const std::string longitude =
                        format_coordinate(location.longitude_deg);
                    if (!state.composite_edits[0]->set_text(
                            latitude) ||
                        !state.composite_edits[1]->set_text(
                            longitude)) {
                        state.composite_error =
                            "无法写入组合盘宫头输入字段";
                        return false;
                    }
                    (void)state.composite_edits[0]->set_selection(
                        latitude.size(), latitude.size());
                    (void)state.composite_edits[1]->set_selection(
                        longitude.size(), longitude.size());
                    return true;
                };
                if (contains(composite_layout.first_preset_button,
                             event.x, event.y)) {
                    (void)apply_preset(
                        state.composite_first_location);
                    changed = true;
                    break;
                }
                if (contains(composite_layout.second_preset_button,
                             event.x, event.y)) {
                    (void)apply_preset(
                        state.composite_second_location);
                    changed = true;
                    break;
                }
                if (contains(composite_layout.apply_button, event.x,
                             event.y)) {
                    state.composite_apply_requested = true;
                    changed = true;
                    break;
                }
                if (contains(composite_layout.close_button, event.x,
                             event.y)) {
                    close_composite_panel(state);
                    changed = true;
                    break;
                }
                if (!contains(state.composite_panel_rect, event.x,
                              event.y)) {
                    close_composite_panel(state);
                    changed = true;
                }
                break;
            }
            if (state.relationship_filter_open) {
                if (state.relationship_filter_aspect_hover >= 0) {
                    state.relationship_filter_aspect =
                        state.relationship_filter_aspect_hover;
                    state.relationship_filter_error.clear();
                    changed = true;
                    break;
                }
                if (state.relationship_filter_body_hover >= 0) {
                    state.relationship_filter_body =
                        state.relationship_filter_body_hover;
                    state.relationship_filter_error.clear();
                    changed = true;
                    break;
                }
                if (state.relationship_filter_apply_hovered) {
                    state.relationship_filter_apply_requested = true;
                    changed = true;
                    break;
                }
                if (state.relationship_filter_close_hovered) {
                    close_relationship_filter_panel(state);
                    changed = true;
                    break;
                }
                if (!contains(state.relationship_filter_panel_rect,
                              event.x, event.y)) {
                    close_relationship_filter_panel(state);
                    changed = true;
                }
                break;
            }
            if (state.transit_search_open) {
                if (state.transit_search_hovered_field >= 0) {
                    set_transit_search_focus(
                        state, state.transit_search_hovered_field);
                    changed = true;
                    break;
                }
                if (state.transit_search_body_hover >= 0) {
                    state.transit_search_body =
                        state.transit_search_body_hover;
                    state.transit_search_error.clear();
                    changed = true;
                    break;
                }
                if (state.transit_search_apply_hovered) {
                    state.transit_search_apply_requested = true;
                    changed = true;
                    break;
                }
                if (state.transit_search_prev_hovered) {
                    if (state.transit_search_page > 0) {
                        --state.transit_search_page;
                    }
                    changed = true;
                    break;
                }
                if (state.transit_search_next_hovered) {
                    const TransitSearchCurrent* search_current =
                        matching_search_current(state, views);
                    const std::size_t total =
                        search_current != nullptr
                            ? search_current->rows.size()
                            : 0;
                    const std::size_t pages =
                        total == 0
                            ? 1
                            : (total + kTransitSearchPageSize - 1) /
                                  kTransitSearchPageSize;
                    if (state.transit_search_page + 1 < pages) {
                        ++state.transit_search_page;
                    }
                    changed = true;
                    break;
                }
                if (state.transit_search_close_hovered) {
                    close_transit_search_panel(state);
                    changed = true;
                    break;
                }
                if (!contains(state.transit_search_panel_rect,
                              event.x, event.y)) {
                    close_transit_search_panel(state);
                    changed = true;
                }
                break;
            }
            if (state.partner_open) {
                if (state.partner_hovered_field >= 0) {
                    set_partner_focus(state,
                                      state.partner_hovered_field);
                    changed = true;
                    break;
                }
                if (state.partner_basis_hover >= 0) {
                    state.partner_time_basis =
                        state.partner_basis_hover == 0
                            ? qizheng::CivilTimeBasis::Utc
                            : qizheng::CivilTimeBasis::Ut1;
                    state.partner_error.clear();
                    changed = true;
                    break;
                }
                if (contains(partner_layout.apply_button, event.x,
                             event.y)) {
                    state.partner_apply_requested = true;
                    changed = true;
                    break;
                }
                if (contains(partner_layout.close_button, event.x,
                             event.y)) {
                    close_partner_panel(state);
                    changed = true;
                    break;
                }
                if (state.partner_time_jd_override &&
                    contains(partner_layout.clear_button, event.x,
                             event.y)) {
                    state.partner_clear_jd_requested = true;
                    changed = true;
                    break;
                }
                if (!contains(state.partner_panel_rect, event.x,
                              event.y)) {
                    close_partner_panel(state);
                    changed = true;
                }
                break;
            }
            if (was_menu_open) {
                const auto items = chart_menu_items(state.kind);
                const MenuDesc desc{items, -1, -1};
                const auto hit = libliui::ui::hit_menu(
                    desc, state.menu_rect, event.x, event.y);
                if (hit && hit->hit && hit->index >= 0 &&
                    static_cast<std::size_t>(hit->index) <
                        kChartKindCount) {
                    (void)select_chart_kind(
                        state,
                        chart_kind_at(
                            static_cast<std::size_t>(hit->index)));
                    changed = true;
                    break;
                }
                if (!contains(state.menu_rect, event.x, event.y)) {
                    state.menu_open = false;
                    state.hovered_item = -1;
                    changed = true;
                }
            }
            if (!was_menu_open && !state.input_open &&
                !state.partner_open && !state.composite_open &&
                !state.transit_search_open &&
                !state.relationship_filter_open &&
                !state.menu_open) {
                std::optional<std::string> body_tip;
                if (state.kind == ChartKind::Qizheng &&
                    views.qizheng != nullptr) {
                    body_tip = qizheng_body_tip_at(
                        *views.qizheng, state.page_area, event.x,
                        event.y);
                    if (!body_tip) {
                        body_tip =
                            qizheng_star_pattern_tip_at(
                                *views.qizheng,
                                state.page_area, event.x,
                                event.y);
                    }
                    if (!body_tip) {
                        if (const std::string* tip =
                                wheel_tip_region_at(
                                    state.shensha_regions,
                                    event.x, event.y)) {
                            body_tip = *tip;
                        }
                    }
                    if (!body_tip) {
                        body_tip = qizheng_limit_tip_at(
                            *views.qizheng, state.page_area,
                            event.x, event.y);
                    }
                    if (!body_tip) {
                        body_tip = qizheng_limit_year_tip_at(
                            *views.qizheng, state.page_area,
                            event.x, event.y);
                    }
                    if (!body_tip) {
                        body_tip = qizheng_mansion_tip_at(
                            *views.qizheng, state.page_area,
                            event.x, event.y);
                    }
                    if (!body_tip) {
                        body_tip = qizheng_house_ring_tip_at(
                            *views.qizheng, state.page_area,
                            event.x, event.y);
                    }
                    if (!body_tip) {
                        body_tip = qizheng_center_tip_at(
                            *views.qizheng, state.page_area,
                            event.x, event.y);
                    }
                } else if (state.kind == ChartKind::WesternComparison &&
                           views.western_comparison != nullptr) {
                    body_tip = western_comparison_body_tip_at(
                        *views.western_comparison, state.page_area,
                        event.x, event.y);
                    if (!body_tip) {
                        if (const std::string* tip =
                                wheel_tip_region_at(
                                    state.western_body_regions,
                                    event.x, event.y)) {
                            body_tip = *tip;
                        }
                    }
                    if (!body_tip) {
                        body_tip = western_comparison_ring_tip_at(
                            *views.western_comparison,
                            state.page_area, event.x, event.y);
                    }
                    if (!body_tip) {
                        body_tip = western_comparison_angle_tip_at(
                            *views.western_comparison,
                            state.page_area, event.x, event.y);
                    }
                    if (!body_tip) {
                        body_tip =
                            western_comparison_center_tip_at(
                                *views.western_comparison,
                                state.page_area, event.x, event.y);
                    }
                    if (!body_tip) {
                        body_tip =
                            western_comparison_aspect_tip_at(
                                *views.western_comparison,
                                state.page_area, event.x, event.y);
                    }
                } else if (const WesternViewModel* western =
                               western_view_for_kind(state.kind, views)) {
                    body_tip = western_body_tip_at(
                        *western, state.page_area, event.x, event.y);
                    if (!body_tip) {
                        if (const std::string* tip =
                                wheel_tip_region_at(
                                    state.western_body_regions,
                                    event.x, event.y)) {
                            body_tip = *tip;
                        }
                    }
                    if (!body_tip) {
                        body_tip = western_ring_tip_at(
                            *western, state.page_area, event.x,
                            event.y);
                    }
                    if (!body_tip) {
                        body_tip = western_angle_tip_at(
                            *western, state.page_area, event.x,
                            event.y);
                    }
                    if (!body_tip) {
                        body_tip = western_center_tip_at(
                            *western, state.page_area, event.x,
                            event.y);
                    }
                    if (!body_tip) {
                        body_tip = western_aspect_tip_at(
                            *western, state.page_area, event.x,
                            event.y);
                    }
                }
                if (body_tip) {
                    state.wheel_tip = *body_tip;
                    state.wheel_tip_x = event.x;
                    state.wheel_tip_y = event.y;
                    changed = true;
                }
            }
            break;
        case PointerEventType::release:
        case PointerEventType::relative_motion:
            break;
        case PointerEventType::scroll: {
            if (!state.input_open || !event.wheel ||
                event.scroll_y == 0.0f) {
                break;
            }
            const int field =
                input_field_at(layout, event.x, event.y);
            if (field != 0 && field != 1) {
                break;
            }
            const bool whole_days =
                (event.mods & libliui::core::modifier_shift) != 0;
            if (step_time_draft(state, views, field,
                                event.scroll_y > 0.0f ? 1 : -1,
                                whole_days)) {
                changed = true;
            }
            break;
        }
    }
    return changed;
}

bool handle_shell_key(ShellState& state,
                      const libliui::core::KeyEvent& event) {
    if (state.input_open) {
        if (!event.pressed) {
            return true;
        }
        if (state.input_picker_field >= 0) {
            if (event.keysym == XKB_KEY_Escape) {
                close_input_picker(state);
            }
            return true;
        }
        if (event.keysym == XKB_KEY_Escape) {
            close_input_panel(state);
            return true;
        }
        if (event.keysym == XKB_KEY_Tab ||
            event.keysym == XKB_KEY_ISO_Left_Tab) {
            const bool backward =
                event.keysym == XKB_KEY_ISO_Left_Tab ||
                (event.mods & libliui::core::modifier_shift) != 0;
            int next = 0;
            const int count =
                static_cast<int>(state.input_edits.size());
            if (state.input_focus < 0) {
                next = backward ? count - 1 : 0;
            } else {
                next = (state.input_focus +
                        (backward ? count - 1 : 1)) %
                       count;
            }
            set_input_focus(state, next);
            return true;
        }
        if (event.keysym == XKB_KEY_Return ||
            event.keysym == XKB_KEY_KP_Enter) {
            state.input_apply_requested = true;
            return true;
        }
        if (state.input_focus >= 0 &&
            state.input_focus <
                static_cast<int>(state.input_edits.size())) {
            auto& edit = state.input_edits[
                static_cast<std::size_t>(state.input_focus)];
            if (edit) {
                auto result = edit->handle_key(event);
                if (!result) {
                    state.input_error = "编辑输入字段失败";
                } else {
                    if (result->changed) {
                        state.input_error.clear();
                    }
                    if (result->action ==
                        libliui::ui::TextEditKeyAction::cancel) {
                        close_input_panel(state);
                    }
                }
            }
        }
        return true;
    }
    if (state.partner_open) {
        if (!event.pressed) {
            return true;
        }
        if (event.keysym == XKB_KEY_Escape) {
            close_partner_panel(state);
            return true;
        }
        if (event.keysym == XKB_KEY_Tab ||
            event.keysym == XKB_KEY_ISO_Left_Tab) {
            const bool backward =
                event.keysym == XKB_KEY_ISO_Left_Tab ||
                (event.mods & libliui::core::modifier_shift) != 0;
            int next = 0;
            const int count =
                static_cast<int>(state.partner_edits.size());
            if (state.partner_focus < 0) {
                next = backward ? count - 1 : 0;
            } else {
                next = (state.partner_focus +
                        (backward ? count - 1 : 1)) %
                       count;
            }
            set_partner_focus(state, next);
            return true;
        }
        if (event.keysym == XKB_KEY_Return ||
            event.keysym == XKB_KEY_KP_Enter) {
            state.partner_apply_requested = true;
            return true;
        }
        if (state.partner_focus >= 0 &&
            state.partner_focus <
                static_cast<int>(state.partner_edits.size())) {
            auto& edit = state.partner_edits[
                static_cast<std::size_t>(state.partner_focus)];
            if (edit) {
                auto result = edit->handle_key(event);
                if (!result) {
                    state.partner_error = "编辑第二盘输入字段失败";
                } else {
                    if (result->changed) {
                        state.partner_error.clear();
                    }
                    if (result->action ==
                        libliui::ui::TextEditKeyAction::cancel) {
                        close_partner_panel(state);
                    }
                }
            }
        }
        return true;
    }
    if (state.composite_open) {
        if (!event.pressed) {
            return true;
        }
        if (event.keysym == XKB_KEY_Escape) {
            close_composite_panel(state);
            return true;
        }
        if (event.keysym == XKB_KEY_Tab ||
            event.keysym == XKB_KEY_ISO_Left_Tab) {
            const bool backward =
                event.keysym == XKB_KEY_ISO_Left_Tab ||
                (event.mods & libliui::core::modifier_shift) != 0;
            int next = 0;
            const int count =
                static_cast<int>(state.composite_edits.size());
            if (state.composite_focus < 0) {
                next = backward ? count - 1 : 0;
            } else {
                next = (state.composite_focus +
                        (backward ? count - 1 : 1)) %
                       count;
            }
            set_composite_focus(state, next);
            return true;
        }
        if (event.keysym == XKB_KEY_Return ||
            event.keysym == XKB_KEY_KP_Enter) {
            state.composite_apply_requested = true;
            return true;
        }
        if (state.composite_focus >= 0 &&
            state.composite_focus <
                static_cast<int>(state.composite_edits.size())) {
            auto& edit = state.composite_edits[
                static_cast<std::size_t>(state.composite_focus)];
            if (edit) {
                auto result = edit->handle_key(event);
                if (!result) {
                    state.composite_error =
                        "编辑组合盘宫头输入字段失败";
                } else {
                    if (result->changed) {
                        state.composite_error.clear();
                    }
                    if (result->action ==
                        libliui::ui::TextEditKeyAction::cancel) {
                        close_composite_panel(state);
                    }
                }
            }
        }
        return true;
    }
    if (state.relationship_filter_open) {
        if (!event.pressed) {
            return true;
        }
        if (event.keysym == XKB_KEY_Escape) {
            close_relationship_filter_panel(state);
            return true;
        }
        if (event.keysym == XKB_KEY_Return ||
            event.keysym == XKB_KEY_KP_Enter) {
            state.relationship_filter_apply_requested = true;
        }
        return true;
    }
    if (state.transit_search_open) {
        if (!event.pressed) {
            return true;
        }
        if (event.keysym == XKB_KEY_Escape) {
            close_transit_search_panel(state);
            return true;
        }
        if (event.keysym == XKB_KEY_Tab ||
            event.keysym == XKB_KEY_ISO_Left_Tab) {
            const bool backward =
                event.keysym == XKB_KEY_ISO_Left_Tab ||
                (event.mods & libliui::core::modifier_shift) != 0;
            const int count = static_cast<int>(
                state.transit_search_edits.size());
            int next = 0;
            if (state.transit_search_focus < 0) {
                next = backward ? count - 1 : 0;
            } else {
                next = (state.transit_search_focus +
                        (backward ? count - 1 : 1)) %
                       count;
            }
            set_transit_search_focus(state, next);
            return true;
        }
        if (event.keysym == XKB_KEY_Return ||
            event.keysym == XKB_KEY_KP_Enter) {
            state.transit_search_apply_requested = true;
            return true;
        }
        if (state.transit_search_focus >= 0 &&
            state.transit_search_focus <
                static_cast<int>(
                    state.transit_search_edits.size())) {
            auto& edit = state.transit_search_edits[
                static_cast<std::size_t>(
                    state.transit_search_focus)];
            if (edit) {
                auto result = edit->handle_key(event);
                if (!result) {
                    state.transit_search_error =
                        "编辑搜索字段失败";
                } else {
                    if (result->changed) {
                        state.transit_search_error.clear();
                    }
                    if (result->action ==
                        libliui::ui::TextEditKeyAction::cancel) {
                        close_transit_search_panel(state);
                    }
                }
            }
        }
        return true;
    }
    if (event.keysym != XKB_KEY_Escape || !event.pressed ||
        !state.menu_open) {
        return false;
    }
    state.menu_open = false;
    state.hovered_item = -1;
    return true;
}

ChartInputDraft shell_input_draft(const ShellState& state) {
    ChartInputDraft draft;
    draft.time_basis = state.input_time_basis;
    draft.house_system = state.input_house_system;
    draft.day_birth = state.input_day_birth;
    const auto text = [&state](std::size_t index) -> std::string {
        if (index >= state.input_edits.size() ||
            !state.input_edits[index]) {
            return {};
        }
        return std::string{state.input_edits[index]->text()};
    };
    draft.time_text = text(0);
    draft.local_time_text = text(1);
    draft.year_pillar_text = text(2);
    draft.month_branch_text = text(3);
    draft.hour_branch_text = text(4);
    draft.latitude_text = text(5);
    draft.longitude_text = text(6);
    draft.flow_age_text = text(7);
    draft.return_target_text = text(8);
    draft.target_time_text = text(9);
    return draft;
}

PartnerInputDraft shell_partner_input_draft(const ShellState& state) {
    PartnerInputDraft draft;
    draft.time_basis = state.partner_time_basis;
    const auto text = [&state](std::size_t index) -> std::string {
        if (index >= state.partner_edits.size() ||
            !state.partner_edits[index]) {
            return {};
        }
        return std::string{state.partner_edits[index]->text()};
    };
    draft.time_text = text(0);
    draft.latitude_text = text(1);
    draft.longitude_text = text(2);
    return draft;
}

TransitSearchDraft shell_transit_search_draft(
    const ShellState& state) {
    TransitSearchDraft draft;
    draft.body_index =
        static_cast<std::size_t>(std::clamp(
            state.transit_search_body, 0,
            static_cast<int>(qizheng::western::kBodyCount) - 1));
    const auto text = [&state](std::size_t index) -> std::string {
        if (index >= state.transit_search_edits.size() ||
            !state.transit_search_edits[index]) {
            return {};
        }
        return std::string{state.transit_search_edits[index]->text()};
    };
    draft.start_text = text(0);
    draft.end_text = text(1);
    return draft;
}

RelationshipFilter shell_relationship_filter_draft(
    const ShellState& state) {
    RelationshipFilter filter;
    switch (std::clamp(state.relationship_filter_aspect, 0, 2)) {
        case 0:
            filter.aspect_group = RelationshipAspectGroup::All;
            break;
        case 1:
            filter.aspect_group = RelationshipAspectGroup::Hard;
            break;
        default:
            filter.aspect_group = RelationshipAspectGroup::Soft;
            break;
    }
    if (state.relationship_filter_body > 0 &&
        state.relationship_filter_body <=
            static_cast<int>(qizheng::western::kBodyCount)) {
        filter.body = qizheng::western::kBodyOrder[
            static_cast<std::size_t>(
                state.relationship_filter_body - 1)];
    }
    return filter;
}

CompositeInputDraft shell_composite_input_draft(
    const ShellState& state) {
    CompositeInputDraft draft;
    draft.use_reference_place = state.composite_use_reference;
    const auto text = [&state](std::size_t index) -> std::string {
        if (index >= state.composite_edits.size() ||
            !state.composite_edits[index]) {
            return {};
        }
        return std::string{state.composite_edits[index]->text()};
    };
    draft.latitude_text = text(0);
    draft.longitude_text = text(1);
    return draft;
}

[[nodiscard]] libliui_result draw_transit_search_panel(
    libliui::ui::Canvas& ui_canvas, ShellState& state,
    const TransitSearchCurrent* current) {
    constexpr std::array<std::string_view,
                         qizheng::western::kBodyCount>
        kBodyLabels = {"日", "月", "水", "金", "火",
                       "木", "土", "天", "海", "冥"};
    const Rect panel = state.transit_search_panel_rect;
    const ShellTransitSearchLayout layout =
        shell_transit_search_layout(panel);

    if (const auto result =
            ui_canvas.fill(panel, 10.0f, ThemeColor::elevated);
        !result) {
        return result.error().code;
    }
    if (const auto result =
            ui_canvas.stroke(panel, 10.0f, 1.0f, ThemeColor::border);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            panel.x + 20.0f, panel.y + 30.0f,
            chart_search_label(state.kind),
            TextRole::title, ThemeColor::text);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            panel.x + 20.0f, panel.y + 52.0f,
            "精确主要相位；时间基准沿用顶部时间/地点设置。",
            TextRole::caption, ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }

    const auto draw_field =
        [&](std::size_t index, const Rect& rect,
            std::string_view placeholder) -> libliui_result {
        TextFieldDesc desc;
        const auto& edit = state.transit_search_edits[index];
        const std::string_view value =
            edit ? edit->text() : std::string_view{};
        desc.value = value;
        desc.placeholder = placeholder;
        desc.height = rect.height;
        if (state.transit_search_focus == static_cast<int>(index)) {
            desc.state = TextFieldState::focused;
        } else if (state.transit_search_hovered_field ==
                   static_cast<int>(index)) {
            desc.state = TextFieldState::hovered;
        }
        if (const auto result =
                libliui::ui::draw_text_field(ui_canvas, rect, desc);
            !result) {
            return result.error().code;
        }
        if (state.transit_search_focus != static_cast<int>(index) ||
            !edit) {
            return LIBLIUI_RESULT_OK;
        }
        const std::size_t cursor =
            std::min(edit->cursor(), value.size());
        auto width = ui_canvas.measure_text(
            value.substr(0, cursor), TextRole::label,
            ThemeColor::text);
        if (!width) {
            return width.error().code;
        }
        const float caret_x = std::min(
            rect.x + 12.0f + *width, rect.x + rect.width - 6.0f);
        if (const auto result = ui_canvas.fill(
                Rect{caret_x, rect.y + 9.0f, 2.0f,
                     rect.height - 18.0f},
                0.0f, ThemeColor::accent);
            !result) {
            return result.error().code;
        }
        return LIBLIUI_RESULT_OK;
    };

    if (const auto result = ui_canvas.draw_text(
            layout.start_field.x, panel.y + 72.0f, "起始时刻（含端点）",
            TextRole::caption, ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            layout.end_field.x, panel.y + 72.0f, "结束时刻（含端点）",
            TextRole::caption, ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    if (const auto result = draw_field(
            0, layout.start_field, "YYYY-MM-DDTHH:MM:SS");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_field(
            1, layout.end_field, "YYYY-MM-DDTHH:MM:SS");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = ui_canvas.draw_text(
            layout.body_control.x, panel.y + 134.0f,
            state.kind == ChartKind::WesternProgression
                ? "推运星体"
                : (state.kind == ChartKind::WesternSolarArc
                       ? "太阳弧星体" : "流年星体"),
            TextRole::caption, ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }
    libliui::ui::SegmentedDesc body_desc;
    body_desc.labels = kBodyLabels;
    body_desc.selected = state.transit_search_body;
    body_desc.hovered = state.transit_search_body_hover;
    body_desc.height = layout.body_control.height;
    if (const auto result = libliui::ui::draw_segmented(
            ui_canvas, layout.body_control, body_desc);
        !result) {
        return result.error().code;
    }

    const bool has_result =
        current != nullptr && current->has_result;
    const std::size_t total =
        has_result ? current->rows.size() : 0;
    const std::size_t pages =
        total == 0
            ? 1
            : (total + kTransitSearchPageSize - 1) /
                  kTransitSearchPageSize;
    const std::size_t page =
        std::min(state.transit_search_page, pages - 1);
    state.transit_search_page = page;

    if (!state.transit_search_error.empty()) {
        if (const auto result = ui_canvas.draw_text(
                panel.x + 20.0f, panel.y + 204.0f,
                state.transit_search_error, TextRole::caption,
                ThemeColor::danger);
            !result) {
            return result.error().code;
        }
    } else if (has_result) {
        const std::string summary =
            current->summary + " · 第 " + std::to_string(page + 1) +
            "/" + std::to_string(pages) + " 页";
        if (const auto result = ui_canvas.draw_text(
                panel.x + 20.0f, panel.y + 204.0f, summary,
                TextRole::caption, ThemeColor::text_dim);
            !result) {
            return result.error().code;
        }
    } else {
        if (const auto result = ui_canvas.draw_text(
                panel.x + 20.0f, panel.y + 204.0f, "尚未搜索",
                TextRole::caption, ThemeColor::text_dim);
            !result) {
            return result.error().code;
        }
    }

    if (has_result) {
        const std::size_t first = page * kTransitSearchPageSize;
        const std::size_t last =
            std::min(first + kTransitSearchPageSize, total);
        for (std::size_t index = first; index < last; ++index) {
            const float top =
                panel.y + 228.0f +
                18.0f * static_cast<float>(
                            index - first);
            if (const auto result = ui_canvas.draw_text(
                    panel.x + 20.0f, top, current->rows[index],
                    TextRole::caption, ThemeColor::text);
                !result) {
                return result.error().code;
            }
        }
    }

    if (const auto result = ui_canvas.draw_text(
            panel.x + 20.0f, panel.y + 486.0f,
            "回车搜索 · Esc 取消 · 结果时间显示为 UT1",
            TextRole::caption, ThemeColor::text_dim);
        !result) {
        return result.error().code;
    }

    ButtonDesc apply_desc;
    apply_desc.label = "搜索";
    apply_desc.kind = libliui::ui::ButtonKind::primary;
    apply_desc.height = layout.apply_button.height;
    if (state.transit_search_apply_hovered) {
        apply_desc.state = ButtonState::hovered;
    }
    if (const auto result = libliui::ui::draw_button(
            ui_canvas, layout.apply_button, apply_desc);
        !result) {
        return result.error().code;
    }

    ButtonDesc prev_desc;
    prev_desc.label = "上一页";
    prev_desc.kind = libliui::ui::ButtonKind::secondary;
    prev_desc.height = layout.prev_button.height;
    if (page == 0) {
        prev_desc.state = ButtonState::disabled;
    } else if (state.transit_search_prev_hovered) {
        prev_desc.state = ButtonState::hovered;
    }
    if (const auto result = libliui::ui::draw_button(
            ui_canvas, layout.prev_button, prev_desc);
        !result) {
        return result.error().code;
    }

    ButtonDesc next_desc;
    next_desc.label = "下一页";
    next_desc.kind = libliui::ui::ButtonKind::secondary;
    next_desc.height = layout.next_button.height;
    if (page + 1 >= pages) {
        next_desc.state = ButtonState::disabled;
    } else if (state.transit_search_next_hovered) {
        next_desc.state = ButtonState::hovered;
    }
    if (const auto result = libliui::ui::draw_button(
            ui_canvas, layout.next_button, next_desc);
        !result) {
        return result.error().code;
    }

    ButtonDesc close_desc;
    close_desc.label = "取消";
    close_desc.kind = libliui::ui::ButtonKind::secondary;
    close_desc.height = layout.close_button.height;
    if (state.transit_search_close_hovered) {
        close_desc.state = ButtonState::hovered;
    }
    if (const auto result = libliui::ui::draw_button(
            ui_canvas, layout.close_button, close_desc);
        !result) {
        return result.error().code;
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_wheel_tip(
    libliui::ui::Canvas& ui_canvas, const ShellState& state,
    const Rect& content) {
    if (state.wheel_tip.empty()) {
        return LIBLIUI_RESULT_OK;
    }
    auto width = ui_canvas.measure_text(
        state.wheel_tip, TextRole::caption, ThemeColor::text);
    if (!width) {
        return width.error().code;
    }
    const float box_width = *width + 24.0f;
    const float box_height = 30.0f;
    float x = state.wheel_tip_x + 14.0f;
    float y = state.wheel_tip_y + 14.0f;
    if (x + box_width > content.x + content.width - 8.0f) {
        x = content.x + content.width - box_width - 8.0f;
    }
    if (y + box_height > content.y + content.height - 8.0f) {
        y = state.wheel_tip_y - box_height - 14.0f;
    }
    if (x < content.x + 8.0f) {
        x = content.x + 8.0f;
    }
    if (y < content.y + 8.0f) {
        y = content.y + 8.0f;
    }
    const Rect box{x, y, box_width, box_height};
    if (const auto result =
            ui_canvas.fill(box, 6.0f, ThemeColor::elevated);
        !result) {
        return result.error().code;
    }
    if (const auto result =
            ui_canvas.stroke(box, 6.0f, 1.0f, ThemeColor::border);
        !result) {
        return result.error().code;
    }
    if (const auto result = ui_canvas.draw_text(
            x + 12.0f, y + 7.0f, state.wheel_tip,
            TextRole::caption, ThemeColor::text);
        !result) {
        return result.error().code;
    }
    return LIBLIUI_RESULT_OK;
}

libliui_result draw_shell_page(libliui_core_canvas* target,
                               const libliui::xun::SolvedNode& node,
                               const ShellViews& views, ShellState& state,
                               const Theme& theme) {
    if (target == nullptr) {
        return LIBLIUI_RESULT_INVALID_ARGUMENT;
    }
    const Rect content{node.content.x, node.content.y, node.content.width,
                       node.content.height};
    if (content.width <= 0.0f || content.height <= 0.0f) {
        return LIBLIUI_RESULT_OK;
    }
    Canvas canvas = Canvas::from_native(target);
    libliui::ui::Canvas ui_canvas(canvas, theme);

    Color background;
    if (const auto result = theme.color(ThemeColor::bg); !result) {
        return result.error().code;
    } else {
        background = *result;
    }
    if (const auto result = as_result(canvas.fill_rect(
            {content.x, content.y, content.width, content.height},
            background));
        result != LIBLIUI_RESULT_OK) {
        return result;
    }

    const float bar_height =
        std::min(kShellTopBarHeight, content.height);
    Color surface;
    if (const auto result = theme.color(ThemeColor::surface); !result) {
        return result.error().code;
    } else {
        surface = *result;
    }
    if (const auto result = as_result(canvas.fill_rect(
            {content.x, content.y, content.width, bar_height}, surface));
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    Color border;
    if (const auto result = theme.color(ThemeColor::border); !result) {
        return result.error().code;
    } else {
        border = *result;
    }
    if (const auto result = as_result(canvas.fill_rect(
            {content.x, content.y + bar_height - 1.0f, content.width,
             1.0f},
            border));
        result != LIBLIUI_RESULT_OK) {
        return result;
    }

    const std::string label = button_label(state.kind);
    MenuButtonDesc button_desc;
    button_desc.label = label;
    button_desc.kind = libliui::ui::ButtonKind::secondary;
    button_desc.height = 30.0f;
    auto button_size = libliui::ui::measure_menu_button(ui_canvas, button_desc);
    if (!button_size) {
        return button_size.error().code;
    }
    state.button_rect =
        Rect{content.x + 14.0f,
             content.y + (bar_height - button_size->height) * 0.5f,
             button_size->width, button_size->height};
    if (state.menu_open) {
        button_desc.state = ButtonState::pressed;
    } else if (state.button_hovered) {
        button_desc.state = ButtonState::hovered;
    }
    if (const auto result =
            libliui::ui::draw_menu_button(ui_canvas, state.button_rect,
                                          button_desc);
        !result) {
        return result.error().code;
    }

    ButtonDesc input_desc;
    input_desc.label = "时间/地点";
    input_desc.kind = libliui::ui::ButtonKind::secondary;
    input_desc.height = 30.0f;
    auto input_size =
        libliui::ui::measure_button(ui_canvas, input_desc);
    if (!input_size) {
        return input_size.error().code;
    }
    state.input_button_rect =
        Rect{state.button_rect.x + state.button_rect.width + 8.0f,
             content.y +
                 (bar_height - input_size->height) * 0.5f,
             input_size->width, input_size->height};
    if (state.input_open) {
        input_desc.state = ButtonState::pressed;
    } else if (state.input_button_hovered) {
        input_desc.state = ButtonState::hovered;
    }
    if (const auto result = libliui::ui::draw_button(
            ui_canvas, state.input_button_rect, input_desc);
        !result) {
        return result.error().code;
    }

    ButtonDesc partner_desc;
    partner_desc.label = "第二盘";
    partner_desc.kind = libliui::ui::ButtonKind::secondary;
    partner_desc.height = 30.0f;
    auto partner_size =
        libliui::ui::measure_button(ui_canvas, partner_desc);
    if (!partner_size) {
        return partner_size.error().code;
    }
    state.partner_button_rect =
        Rect{state.input_button_rect.x + state.input_button_rect.width +
                 8.0f,
             content.y +
                 (bar_height - partner_size->height) * 0.5f,
             partner_size->width, partner_size->height};
    if (state.partner_open) {
        partner_desc.state = ButtonState::pressed;
    } else if (state.partner_button_hovered) {
        partner_desc.state = ButtonState::hovered;
    }
    if (const auto result = libliui::ui::draw_button(
            ui_canvas, state.partner_button_rect, partner_desc);
        !result) {
        return result.error().code;
    }

    ButtonDesc composite_desc;
    composite_desc.label = "参考地点";
    composite_desc.kind = libliui::ui::ButtonKind::secondary;
    composite_desc.height = 30.0f;
    auto composite_size =
        libliui::ui::measure_button(ui_canvas, composite_desc);
    if (!composite_size) {
        return composite_size.error().code;
    }
    state.composite_button_rect =
        Rect{state.partner_button_rect.x +
                 state.partner_button_rect.width + 8.0f,
             content.y +
                 (bar_height - composite_size->height) * 0.5f,
             composite_size->width, composite_size->height};
    if (state.composite_open) {
        composite_desc.state = ButtonState::pressed;
    } else if (state.composite_button_hovered) {
        composite_desc.state = ButtonState::hovered;
    }
    if (const auto result = libliui::ui::draw_button(
            ui_canvas, state.composite_button_rect, composite_desc);
        !result) {
        return result.error().code;
    }

    const bool show_search = chart_has_search_panel(state.kind);
    if (show_search) {
    ButtonDesc transit_search_desc;
    transit_search_desc.label = chart_search_label(state.kind);
    transit_search_desc.kind = libliui::ui::ButtonKind::secondary;
    transit_search_desc.height = 30.0f;
    auto transit_search_size =
        libliui::ui::measure_button(ui_canvas, transit_search_desc);
    if (!transit_search_size) {
        return transit_search_size.error().code;
    }
    state.transit_search_button_rect =
        Rect{state.composite_button_rect.x +
                 state.composite_button_rect.width + 8.0f,
             content.y +
                 (bar_height - transit_search_size->height) * 0.5f,
             transit_search_size->width, transit_search_size->height};
    if (state.transit_search_open) {
        transit_search_desc.state = ButtonState::pressed;
    } else if (state.transit_search_button_hovered) {
        transit_search_desc.state = ButtonState::hovered;
    }
    if (const auto result = libliui::ui::draw_button(
            ui_canvas, state.transit_search_button_rect,
            transit_search_desc);
        !result) {
        return result.error().code;
    }
    } else {
        state.transit_search_button_rect = Rect{};
    }

    const bool show_relationship_filter =
        state.kind == ChartKind::WesternRelationship;
    if (show_relationship_filter) {
        ButtonDesc filter_desc;
        filter_desc.label = "相位筛选";
        filter_desc.kind = libliui::ui::ButtonKind::secondary;
        filter_desc.height = 30.0f;
        auto filter_size =
            libliui::ui::measure_button(ui_canvas, filter_desc);
        if (!filter_size) {
            return filter_size.error().code;
        }
        const Rect& anchor =
            show_search ? state.transit_search_button_rect
                        : state.composite_button_rect;
        state.relationship_filter_button_rect =
            Rect{anchor.x + anchor.width + 8.0f,
                 content.y +
                     (bar_height - filter_size->height) * 0.5f,
                 filter_size->width, filter_size->height};
        if (state.relationship_filter_open) {
            filter_desc.state = ButtonState::pressed;
        } else if (state.relationship_filter_button_hovered) {
            filter_desc.state = ButtonState::hovered;
        }
        if (const auto result = libliui::ui::draw_button(
                ui_canvas, state.relationship_filter_button_rect,
                filter_desc);
            !result) {
            return result.error().code;
        }
    } else {
        state.relationship_filter_button_rect = Rect{};
    }

    const std::string hint = hint_text(state.kind, views);
    auto hint_style =
        ui_canvas.text_style(TextRole::caption, ThemeColor::text_dim);
    if (hint_style) {
        auto hint_width = canvas.measure_text(hint, *hint_style);
        auto metrics = canvas.text_metrics(*hint_style);
        if (hint_width && metrics) {
            const float hint_x = content.x + content.width - 14.0f -
                                 *hint_width;
            const Rect& last_button =
                show_relationship_filter
                    ? state.relationship_filter_button_rect
                    : (show_search
                           ? state.transit_search_button_rect
                           : state.composite_button_rect);
            const float usable =
                content.x + content.width - 14.0f -
                (last_button.x + last_button.width + 12.0f);
            if (*hint_width <= usable) {
                const float baseline =
                    content.y + bar_height * 0.5f +
                    (metrics->ascent - metrics->descent) * 0.5f;
                if (const auto result =
                        canvas.draw_text(hint_x, baseline, hint,
                                         *hint_style);
                    !result) {
                    return result.error().code;
                }
            }
        }
    }

    float panel_x = state.input_button_rect.x;
    float panel_y = state.input_button_rect.y +
                    state.input_button_rect.height + 4.0f;
    panel_x = std::max(
        std::min(panel_x,
                 content.x + content.width - kShellInputPanelWidth - 8.0f),
        content.x + 8.0f);
    panel_y = std::max(
        std::min(panel_y,
                 content.y + content.height - kShellInputPanelHeight - 8.0f),
        content.y + 8.0f);
    state.input_panel_rect =
        Rect{panel_x, panel_y, kShellInputPanelWidth,
             kShellInputPanelHeight};

    float partner_panel_x = state.partner_button_rect.x;
    float partner_panel_y =
        state.partner_button_rect.y + state.partner_button_rect.height +
        4.0f;
    partner_panel_x = std::max(
        std::min(partner_panel_x,
                 content.x + content.width - kShellPartnerPanelWidth -
                     8.0f),
        content.x + 8.0f);
    partner_panel_y = std::max(
        std::min(partner_panel_y,
                 content.y + content.height - kShellPartnerPanelHeight -
                     8.0f),
        content.y + 8.0f);
    state.partner_panel_rect =
        Rect{partner_panel_x, partner_panel_y,
             kShellPartnerPanelWidth, kShellPartnerPanelHeight};

    float composite_panel_x = state.composite_button_rect.x;
    float composite_panel_y =
        state.composite_button_rect.y +
        state.composite_button_rect.height + 4.0f;
    composite_panel_x = std::max(
        std::min(composite_panel_x,
                 content.x + content.width -
                     kShellCompositePanelWidth - 8.0f),
        content.x + 8.0f);
    composite_panel_y = std::max(
        std::min(composite_panel_y,
                 content.y + content.height -
                     kShellCompositePanelHeight - 8.0f),
        content.y + 8.0f);
    state.composite_panel_rect =
        Rect{composite_panel_x, composite_panel_y,
             kShellCompositePanelWidth, kShellCompositePanelHeight};

    float transit_search_panel_x =
        state.transit_search_button_rect.x;
    float transit_search_panel_y =
        state.transit_search_button_rect.y +
        state.transit_search_button_rect.height + 4.0f;
    transit_search_panel_x = std::max(
        std::min(transit_search_panel_x,
                 content.x + content.width -
                     kShellTransitSearchPanelWidth - 8.0f),
        content.x + 8.0f);
    transit_search_panel_y = std::max(
        std::min(transit_search_panel_y,
                 content.y + content.height -
                     kShellTransitSearchPanelHeight - 8.0f),
        content.y + 8.0f);
    state.transit_search_panel_rect =
        Rect{transit_search_panel_x, transit_search_panel_y,
             kShellTransitSearchPanelWidth,
             kShellTransitSearchPanelHeight};

    float relationship_filter_panel_x =
        state.relationship_filter_button_rect.x;
    float relationship_filter_panel_y =
        state.relationship_filter_button_rect.y +
        state.relationship_filter_button_rect.height + 4.0f;
    relationship_filter_panel_x = std::max(
        std::min(relationship_filter_panel_x,
                 content.x + content.width -
                     kShellRelationshipFilterPanelWidth - 8.0f),
        content.x + 8.0f);
    relationship_filter_panel_y = std::max(
        std::min(relationship_filter_panel_y,
                 content.y + content.height -
                     kShellRelationshipFilterPanelHeight - 8.0f),
        content.y + 8.0f);
    state.relationship_filter_panel_rect =
        Rect{relationship_filter_panel_x,
             relationship_filter_panel_y,
             kShellRelationshipFilterPanelWidth,
             kShellRelationshipFilterPanelHeight};

    const Rect page_area{content.x, content.y + bar_height,
                         content.width, content.height - bar_height};
    state.page_area = page_area;
    if (page_area.height > 0.0f) {
        libliui_result page_result = LIBLIUI_RESULT_OK;
        state.shensha_regions.clear();
        state.western_body_regions.clear();
        if (state.kind == ChartKind::Qizheng) {
            if (views.qizheng != nullptr) {
                page_result = draw_qizheng_page(canvas, page_area,
                                                *views.qizheng, theme,
                                                &state.shensha_regions);
            } else {
                page_result = draw_unavailable_page(
                    canvas, page_area, theme, "七政四余盘当前不可用。");
            }
        } else if (state.kind == ChartKind::WesternComparison) {
            if (views.western_comparison != nullptr) {
                page_result = draw_western_comparison_page(
                    canvas, page_area, *views.western_comparison, theme,
                    &state.western_body_regions);
            } else {
                page_result = draw_unavailable_page(
                    canvas, page_area, theme,
                    "比较盘当前不可用，请检查两盘时刻、地点与宫制。");
            }
        } else {
            const WesternViewModel* western_view = nullptr;
            if (state.kind == ChartKind::Western) {
                western_view = views.western;
            } else if (state.kind == ChartKind::WesternSolarReturn) {
                western_view = views.western_solar_return;
            } else if (state.kind == ChartKind::WesternLunarReturn) {
                western_view = views.western_lunar_return;
            } else if (state.kind == ChartKind::WesternTransit) {
                western_view = views.western_transit;
            } else if (state.kind == ChartKind::WesternProgression) {
                western_view = views.western_progression;
            } else if (state.kind == ChartKind::WesternComposite) {
                western_view = views.western_composite;
            } else if (state.kind == ChartKind::WesternRelationship) {
                western_view = views.western_relationship;
            } else if (state.kind == ChartKind::WesternSolarArc) {
                western_view = views.western_solar_arc;
            }
            if (western_view != nullptr) {
                page_result = draw_western_page(canvas, page_area,
                                                *western_view, theme,
                                                &state.western_body_regions);
            } else if (state.kind == ChartKind::Western) {
                page_result = draw_unavailable_page(
                    canvas, page_area, theme,
                    "西洋盘当前不可用，请检查纬度与宫制。");
            } else if (state.kind == ChartKind::WesternTransit) {
                page_result = draw_unavailable_page(
                    canvas, page_area, theme,
                    "流年盘当前不可用，请检查目标时刻、地点与宫制。");
            } else if (state.kind == ChartKind::WesternProgression) {
                page_result = draw_unavailable_page(
                    canvas, page_area, theme,
                    "推运盘当前不可用，请检查目标时刻、地点与宫制。");
            } else if (state.kind == ChartKind::WesternComposite) {
                page_result = draw_unavailable_page(
                    canvas, page_area, theme,
                    "组合盘当前不可用，请检查两盘时刻、地点与宫制。");
            } else if (state.kind == ChartKind::WesternRelationship) {
                page_result = draw_unavailable_page(
                    canvas, page_area, theme,
                    "关系盘当前不可用，请检查两盘时刻、地点与宫制。");
            } else if (state.kind == ChartKind::WesternSolarArc) {
                page_result = draw_unavailable_page(
                    canvas, page_area, theme,
                    "太阳弧盘当前不可用，请检查目标时刻、地点与宫制。");
            } else {
                page_result = draw_unavailable_page(
                    canvas, page_area, theme,
                    "返照盘当前不可用，请检查返照目标（前后 30 天内需有返照）、"
                    "地点与宫制。");
            }
        }
        if (page_result != LIBLIUI_RESULT_OK) {
            return page_result;
        }
    }
    const bool overlay_open =
        state.menu_open || state.input_open || state.partner_open ||
        state.composite_open || state.transit_search_open ||
        state.relationship_filter_open;
    if (!overlay_open && !state.wheel_tip.empty()) {
        if (const auto result =
                draw_wheel_tip(ui_canvas, state, content);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }

    const auto items = chart_menu_items(state.kind);
    MenuDesc menu_desc{items,
                       state.menu_open ? state.hovered_item : -1, -1};
    auto menu_size = libliui::ui::measure_menu(ui_canvas, menu_desc);
    if (!menu_size) {
        return menu_size.error().code;
    }
    float menu_x = state.button_rect.x;
    float menu_y =
        state.button_rect.y + state.button_rect.height + 4.0f;
    float menu_width = menu_size->width;
    if (menu_x + menu_width > content.x + content.width - 8.0f) {
        menu_x = content.x + content.width - menu_width - 8.0f;
    }
    if (menu_y + menu_size->height > content.y + content.height - 8.0f) {
        menu_y = content.y + content.height - menu_size->height - 8.0f;
    }
    state.menu_rect = Rect{menu_x, menu_y, menu_width, menu_size->height};
    if (state.menu_open) {
        if (const auto result =
                libliui::ui::draw_menu(ui_canvas, state.menu_rect,
                                       menu_desc);
            !result) {
            return result.error().code;
        }
    }
    if (state.input_open) {
        if (const auto result = draw_input_panel(ui_canvas, state);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (state.input_picker_field >= 0) {
            if (const auto result =
                    draw_input_picker(ui_canvas, state, content);
                result != LIBLIUI_RESULT_OK) {
                return result;
            }
        }
    }
    if (state.partner_open) {
        if (const auto result = draw_partner_panel(ui_canvas, state);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    if (state.composite_open) {
        if (const auto result =
                draw_composite_panel(ui_canvas, state);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    if (state.transit_search_open) {
        const TransitSearchCurrent* search_current =
            matching_search_current(state, views);
        if (const auto result = draw_transit_search_panel(
                ui_canvas, state, search_current);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    if (state.relationship_filter_open) {
        if (const auto result = draw_relationship_filter_panel(
                ui_canvas, state);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    return LIBLIUI_RESULT_OK;
}

bool register_shell_leaf(libliui::xun::DrawResources& resources,
                         ShellViews& views, ShellState& state,
                         const Theme& theme) {
    return resources.leaves.add(
        "qizheng.shell",
        [&views, &state, &theme](libliui_core_canvas* target,
                                 const libliui::xun::SolvedNode& node)
            -> libliui_result {
            return draw_shell_page(target, node, views, state, theme);
        });
}

}  // namespace qizheng::app
