#include "shell.hpp"

#include <algorithm>
#include <string>
#include <string_view>

#include <xkbcommon/xkbcommon-keysyms.h>

#include "libliui/core/canvas.hpp"
#include "libliui/ui/button.hpp"
#include "libliui/ui/canvas.hpp"
#include "libliui/ui/menu.hpp"
#include "libliui/ui/menu_button.hpp"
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
using libliui::ui::ButtonState;
using libliui::ui::MenuButtonDesc;
using libliui::ui::MenuDesc;
using libliui::ui::MenuItem;
using libliui::ui::TextRole;
using libliui::ui::Theme;
using libliui::ui::ThemeColor;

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

[[nodiscard]] std::string hint_text(ChartKind kind) {
    switch (kind) {
        case ChartKind::Qizheng:
            return "←/→ 时支 · ↑/↓ 身法 · [ ] 年柱 · , . 月支";
        case ChartKind::Western:
            return "本命盘 · 时间与地点由启动参数指定";
    }
    return {};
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

std::array<MenuItem, 2> chart_menu_items(ChartKind current) {
    const auto flags = [current](ChartKind kind) {
        return kind == current ? libliui::ui::MenuItemFlag::checked
                               : libliui::ui::MenuItemFlag::none;
    };
    return {
        MenuItem{chart_kind_label(ChartKind::Qizheng), {},
                 flags(ChartKind::Qizheng)},
        MenuItem{chart_kind_label(ChartKind::Western), {},
                 flags(ChartKind::Western)},
    };
}

bool select_chart_kind(ShellState& state, ChartKind kind) noexcept {
    const bool changed = state.kind != kind || state.menu_open ||
                         state.hovered_item != -1;
    state.kind = kind;
    state.menu_open = false;
    state.hovered_item = -1;
    return changed;
}

bool handle_shell_pointer(ShellState& state, const PointerEvent& event) {
    const bool was_open = state.menu_open;
    bool changed = false;

    auto update_hover = [&] {
        const bool over_button =
            contains(state.button_rect, event.x, event.y);
        if (state.button_hovered != over_button) {
            state.button_hovered = over_button;
            changed = true;
        }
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
        if (state.hovered_item != item) {
            state.hovered_item = item;
            changed = true;
        }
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
            if (state.hovered_item != -1) {
                state.hovered_item = -1;
                changed = true;
            }
            break;
        case PointerEventType::press:
            if (!press_left(event)) {
                break;
            }
            update_hover();
            if (contains(state.button_rect, event.x, event.y)) {
                state.menu_open = !state.menu_open;
                state.hovered_item = -1;
                changed = true;
                break;
            }
            if (was_open) {
                const auto items = chart_menu_items(state.kind);
                const MenuDesc desc{items, -1, -1};
                const auto hit = libliui::ui::hit_menu(
                    desc, state.menu_rect, event.x, event.y);
                if (hit && hit->hit &&
                    (hit->index == 0 || hit->index == 1)) {
                    (void)select_chart_kind(
                        state, hit->index == 0 ? ChartKind::Qizheng
                                               : ChartKind::Western);
                    changed = true;
                    break;
                }
                if (!contains(state.menu_rect, event.x, event.y)) {
                    state.menu_open = false;
                    state.hovered_item = -1;
                    changed = true;
                }
            }
            break;
        case PointerEventType::release:
        case PointerEventType::scroll:
        case PointerEventType::relative_motion:
            break;
    }
    return changed;
}

bool handle_shell_key(ShellState& state,
                      const libliui::core::KeyEvent& event) {
    if (event.keysym != XKB_KEY_Escape || !event.pressed ||
        !state.menu_open) {
        return false;
    }
    state.menu_open = false;
    state.hovered_item = -1;
    return true;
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

    const std::string hint = hint_text(state.kind);
    auto hint_style =
        ui_canvas.text_style(TextRole::caption, ThemeColor::text_dim);
    if (hint_style) {
        auto hint_width = canvas.measure_text(hint, *hint_style);
        auto metrics = canvas.text_metrics(*hint_style);
        if (hint_width && metrics) {
            const float hint_x = content.x + content.width - 14.0f -
                                 *hint_width;
            const float usable =
                content.x + content.width - 14.0f -
                (state.button_rect.x + state.button_rect.width + 12.0f);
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

    const Rect page_area{content.x, content.y + bar_height,
                         content.width, content.height - bar_height};
    if (page_area.height > 0.0f) {
        libliui_result page_result = LIBLIUI_RESULT_OK;
        if (state.kind == ChartKind::Qizheng) {
            if (views.qizheng != nullptr) {
                page_result = draw_qizheng_page(canvas, page_area,
                                                *views.qizheng, theme);
            } else {
                page_result = draw_unavailable_page(
                    canvas, page_area, theme, "七政四余盘当前不可用。");
            }
        } else if (views.western != nullptr) {
            page_result = draw_western_page(canvas, page_area,
                                            *views.western, theme);
        } else {
            page_result = draw_unavailable_page(
                canvas, page_area, theme,
                "西洋盘当前不可用，请检查纬度与宫制。");
        }
        if (page_result != LIBLIUI_RESULT_OK) {
            return page_result;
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
    return LIBLIUI_RESULT_OK;
}

bool register_shell_leaf(libliui::xun::DrawResources& resources,
                         ShellViews views, ShellState& state,
                         const Theme& theme) {
    return resources.leaves.add(
        "qizheng.shell",
        [views, &state, &theme](libliui_core_canvas* target,
                               const libliui::xun::SolvedNode& node)
            -> libliui_result {
            return draw_shell_page(target, node, views, state, theme);
        });
}

}  // namespace qizheng::app
