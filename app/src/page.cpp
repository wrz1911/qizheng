#include "page.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <expected>
#include <string>
#include <string_view>
#include <utility>

#include "libliui/core/canvas.hpp"
#include "libliui/ui/canvas.hpp"
#include "paint.hpp"
#include "scene.hpp"
#include "wheel.hpp"

namespace qizheng::app {
namespace {

using libliui::core::Canvas;
using libliui::core::Color;
using libliui::core::TextStyle;
using libliui::ui::TextRole;
using libliui::ui::Theme;
using libliui::ui::ThemeColor;

constexpr float kLeftX = 30.0f;
constexpr float kLeftWidth = 360.0f;
constexpr float kRightX = 1248.0f;
constexpr float kRightWidth = 360.0f;
constexpr float kContentRight = 1610.0f;
constexpr float kStarPatternTop = 522.0f;
constexpr float kStarPatternRowHeight = 16.0f;

[[nodiscard]] libliui_result draw_header(const PageSurface& surface,
                                         const ChartViewModel& view) {
    TextStyle title;
    TextStyle subtitle;
    TextStyle input;
    if (const auto result = surface.style(
            TextRole::title, ThemeColor::text, 24.0f, true, title);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 12.2f, false,
            subtitle);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::body, ThemeColor::text, 12.2f, false, input);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result =
            surface.text_baseline(kLeftX, 42.0f, view.title, title);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    float title_width = 0.0f;
    if (const auto result = surface.width(view.title, title, title_width);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_baseline(
            kLeftX + title_width + 14.0f, 42.0f, view.subtitle, subtitle);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_baseline(
            kContentRight, 42.0f, view.rule_subtitle, input,
            TextAnchor::end);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    Color border;
    if (const auto result = surface.color(ThemeColor::border, border);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    return surface.fill(kLeftX, 60.0f, kContentRight - kLeftX, 0.8f,
                        border);
}

[[nodiscard]] libliui_result draw_footer(const PageSurface& surface,
                                         const ChartViewModel& view) {
    Color border;
    if (const auto result = surface.color(ThemeColor::border, border);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.fill(kLeftX, 838.0f,
                                          kContentRight - kLeftX, 0.8f,
                                          border);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    TextStyle style;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 10.6f, false, style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    return surface.text_top(kLeftX, 846.0f, view.footer, style);
}

[[nodiscard]] libliui_result draw_identity_block(
    const PageSurface& surface, const ChartViewModel& view) {
    if (const auto result = draw_section_heading(
            surface, kLeftX, 78.0f, kLeftWidth, "命身");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    TextStyle life;
    TextStyle body;
    TextStyle self;
    TextStyle dim;
    if (const auto result = surface.style(
            TextRole::label, ThemeColor::accent, 12.6f, true, life);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::body, ThemeColor::text, 12.2f, false, body);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::label, ThemeColor::text, 12.6f, true, self);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 11.8f, false, dim);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    constexpr float kRowTop = 108.0f;
    constexpr float kRowHeight = 21.0f;
    if (const auto result = surface.text_row(
            kLeftX, kRowTop, kRowHeight, view.life_palace, life);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_row(
            kLeftX, kRowTop + kRowHeight, kRowHeight, view.life_degree,
            body);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_row(
            kLeftX, kRowTop + kRowHeight * 2.0f, kRowHeight,
            view.self_palace, self);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_row(
            kLeftX, kRowTop + kRowHeight * 3.0f, kRowHeight,
            view.self_degree, body);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    std::string limit_text = view.limit_age;
    if (!view.flow_child_limit.empty()) {
        limit_text += " · " + view.flow_child_limit;
    }
    if (!view.flow_small_limit.empty()) {
        limit_text += " · " + view.flow_small_limit;
    }
    if (!view.flow_month_limit.empty()) {
        limit_text += " · " + view.flow_month_limit;
    }
    if (!view.flow_fly_limit.empty()) {
        limit_text += " · " + view.flow_fly_limit;
    }
    if (const auto result = surface.text_row(
            kLeftX, kRowTop + kRowHeight * 4.0f, kRowHeight,
            limit_text, dim);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    const std::string today_line = current_date_line(view);
    if (today_line.empty()) {
        return LIBLIUI_RESULT_OK;
    }
    TextStyle today_style;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 10.6f, false,
            today_style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    return surface.text_row(kLeftX, kRowTop + kRowHeight * 5.0f,
                            16.0f, today_line, today_style);
}

[[nodiscard]] libliui_result draw_legend(const PageSurface& surface) {
    if (const auto result = draw_section_heading(
            surface, kLeftX, 236.0f, kLeftWidth, "图例");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    TextStyle label;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 10.8f, false, label);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    constexpr float kRowTop = 266.0f;
    constexpr float kRowHeight = 21.0f;
    constexpr float kValuesX = 80.0f;
    constexpr float kStepX = 25.0f;
    if (const auto result =
            surface.text_row(kLeftX, kRowTop, kRowHeight, "五行", label);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    constexpr std::array<std::pair<std::string_view, ThemeColor>, 5>
        kElements = {{
            {"木", ThemeColor::wood},
            {"火", ThemeColor::fire},
            {"土", ThemeColor::earth},
            {"金", ThemeColor::metal},
            {"水", ThemeColor::water},
        }};
    for (std::size_t index = 0; index < kElements.size(); ++index) {
        TextStyle style;
        if (const auto result = surface.style(
                TextRole::label, kElements[index].second, 11.8f, false,
                style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = surface.text_row(
                kValuesX + kStepX * static_cast<float>(index), kRowTop,
                kRowHeight, kElements[index].first, style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    const float second_top = kRowTop + kRowHeight;
    if (const auto result = surface.text_row(
            kLeftX, second_top, kRowHeight, "四余", label);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    constexpr std::array<std::pair<std::string_view, ThemeColor>, 4>
        kRemainders = {{
            {"罗", ThemeColor::danger},
            {"计", ThemeColor::danger},
            {"孛", ThemeColor::accent},
            {"炁", ThemeColor::accent},
        }};
    for (std::size_t index = 0; index < kRemainders.size(); ++index) {
        TextStyle style;
        if (const auto result = surface.style(
                TextRole::label, kRemainders[index].second, 11.8f, false,
                style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = surface.text_row(
                kValuesX + kStepX * static_cast<float>(index),
                second_top, kRowHeight, kRemainders[index].first, style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_label_value(
    const PageSurface& surface, float label_x, float value_x, float top,
    float height, const RuleRow& row, const TextStyle& label_style,
    const TextStyle& value_style, const TextStyle& alert_style) {
    if (const auto result = surface.text_row(
            label_x, top, height, row.label, label_style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    return surface.text_row(value_x, top, height, row.value,
                            row.alert ? alert_style : value_style);
}

[[nodiscard]] libliui_result draw_shensha_block(
    const PageSurface& surface, const ChartViewModel& view) {
    if (const auto result = draw_section_heading(
            surface, kLeftX, 332.0f, kLeftWidth, "神煞（规则）");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    TextStyle label;
    TextStyle value;
    TextStyle alert;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 10.8f, false, label);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::label, ThemeColor::text, 11.4f, false, value);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::label, ThemeColor::danger, 11.4f, false, alert);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    constexpr float kRowTop = 362.0f;
    constexpr float kRowHeight = 21.0f;
    constexpr float kRuleValueX = 90.0f;
    for (std::size_t index = 0; index < kRuleShenshaRuleCount; ++index) {
        if (const auto result = draw_label_value(
                surface, kLeftX, kRuleValueX,
                kRowTop + kRowHeight * static_cast<float>(index),
                kRowHeight, view.shensha_rules[index], label, value,
                alert);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    TextStyle extra_label;
    TextStyle extra_value;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 9.2f, false,
            extra_label);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::label, ThemeColor::text, 9.4f, false,
            extra_value);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    const std::array<RuleRow, 6> extra_rows = {{
        {"十二长生", view.shensha_long_life[0]},
        {"", view.shensha_long_life[1]},
        {"隔角", view.shensha_ge_jiao},
        {"干神起止宿度", view.shensha_stem_ranges[0]},
        {"", view.shensha_stem_ranges[1]},
        {"", view.shensha_stem_ranges[2]},
    }};
    constexpr float kExtraTop = 428.0f;
    constexpr float kExtraRowHeight = 11.0f;
    for (std::size_t index = 0; index < extra_rows.size(); ++index) {
        if (const auto result = draw_label_value(
                surface, kLeftX, kRuleValueX,
                kExtraTop + kExtraRowHeight * static_cast<float>(index),
                kExtraRowHeight, extra_rows[index], extra_label,
                extra_value, extra_value);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    TextStyle ring_note;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 9.6f, false,
            ring_note);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    const std::string ring_note_text =
        view.flow_age
            ? "星格外环；99 表神煞与长生/空亡/孤虚落宫；选流年时另显流年神煞。"
            : "星格绕排外环；神煞按落宫显示 99 表、十二长生与空亡/孤虚。";
    if (const auto result = surface.text_row(
            kLeftX, 500.0f, 16.0f, ring_note_text, ring_note);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_notes(const PageSurface& surface,
                                        float heading_top) {
    if (const auto result = draw_section_heading(
            surface, kLeftX, heading_top, kLeftWidth, "说明");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    TextStyle style;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 10.8f, false, style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    constexpr float kRowHeight = 21.0f;
    constexpr std::array<std::string_view, 4> kNotes = {
        "命度、宿度采用授时历黄道宿度；四柱由显式输入或四柱用时给出。",
        "大限环数字为虚岁起岁，细刻度为年格；高亮未选时取当前虚岁。",
        "时间源、星历、身法见页脚。",
        "星格按来源篇名着色：绿=吉、红=忌、正文=未分。",
    };
    for (std::size_t index = 0; index < kNotes.size(); ++index) {
        if (const auto result = surface.text_row(
                kLeftX,
                heading_top + 30.0f +
                    kRowHeight * static_cast<float>(index),
                kRowHeight, kNotes[index], style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_star_patterns_block(
    const PageSurface& surface, const ChartViewModel& view) {
    TextStyle style;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text, 10.4f, false, style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    TextStyle auspicious;
    TextStyle inauspicious;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::wood, 10.4f, false,
            auspicious);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::danger, 10.4f, false,
            inauspicious);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    const bool colored = !view.star_pattern_names.empty();
    for (std::size_t index = 0; index < view.star_pattern_lines.size();
         ++index) {
        if (view.star_pattern_lines[index].empty()) {
            continue;
        }
        const float top =
            kStarPatternTop +
            kStarPatternRowHeight * static_cast<float>(index);
        const std::string& line = view.star_pattern_lines[index];
        if (!colored) {
            if (const auto result = surface.text_row(
                    kLeftX, top, kStarPatternRowHeight, line, style);
                result != LIBLIUI_RESULT_OK) {
                return result;
            }
            continue;
        }
        float x = kLeftX;
        std::size_t pos = 0;
        while (pos < line.size()) {
            std::size_t best = line.size();
            std::size_t name_index = 0;
            for (std::size_t name_position = 0;
                 name_position < view.star_pattern_names.size();
                 ++name_position) {
                const std::string& name =
                    view.star_pattern_names[name_position];
                if (name.empty()) {
                    continue;
                }
                const std::size_t found =
                    line.find(name, pos);
                if (found != std::string::npos && found < best) {
                    best = found;
                    name_index = name_position;
                }
            }
            if (best == line.size()) {
                const std::string_view rest =
                    std::string_view(line).substr(pos);
                if (const auto result = surface.text_row(
                        x, top, kStarPatternRowHeight, rest, style);
                    result != LIBLIUI_RESULT_OK) {
                    return result;
                }
                break;
            }
            if (best > pos) {
                const std::string_view chunk =
                    std::string_view(line).substr(pos, best - pos);
                if (const auto result = surface.text_row(
                        x, top, kStarPatternRowHeight, chunk, style);
                    result != LIBLIUI_RESULT_OK) {
                    return result;
                }
                float width = 0.0f;
                if (const auto result =
                        surface.width(chunk, style, width);
                    result != LIBLIUI_RESULT_OK) {
                    return result;
                }
                x += width;
            }
            const std::string& name =
                view.star_pattern_names[name_index];
            const StarPatternNature nature =
                name_index < view.star_pattern_natures.size()
                    ? view.star_pattern_natures[name_index]
                    : StarPatternNature::Unclassified;
            const TextStyle& token_style =
                nature == StarPatternNature::Auspicious
                    ? auspicious
                    : nature == StarPatternNature::Inauspicious
                          ? inauspicious
                          : style;
            if (const auto result = surface.text_row(
                    x, top, kStarPatternRowHeight, name, token_style);
                result != LIBLIUI_RESULT_OK) {
                return result;
            }
            float width = 0.0f;
            if (const auto result = surface.width(name, style, width);
                result != LIBLIUI_RESULT_OK) {
                return result;
            }
            x += width;
            pos = best + name.size();
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_guaqi_block(
    const PageSurface& surface, const ChartViewModel& view,
    float heading_top) {
    if (const auto result = draw_section_heading(
            surface, kLeftX, heading_top, kLeftWidth, "卦气");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    TextStyle style;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text, 10.9f, false, style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    return surface.text_row(kLeftX, heading_top + 20.0f, 18.0f,
                            view.guaqi.empty() ? "—" : view.guaqi, style);
}

[[nodiscard]] libliui_result draw_body_table(
    const PageSurface& surface, const ChartViewModel& view) {
    if (const auto result = draw_section_heading(
            surface, kRightX, 78.0f, kRightWidth, "十一曜");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    TextStyle header_style;
    TextStyle name_style;
    TextStyle house_style;
    TextStyle dignity_style;
    TextStyle secondary_style;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 10.4f, false,
            header_style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::body, ThemeColor::text, 11.2f, false, house_style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text, 10.6f, false,
            dignity_style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 10.6f, false,
            secondary_style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::body, ThemeColor::text, 10.8f, false, name_style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    constexpr float kHeaderTop = 106.0f;
    constexpr float kHeaderHeight = 18.0f;
    constexpr float kNameCenter = 1259.0f;
    constexpr float kHouseX = 1274.0f;
    constexpr float kDignityCenter = 1384.0f;
    constexpr float kLongitudeEnd = 1474.0f;
    constexpr float kMansionEnd = 1608.0f;
    if (const auto result = surface.text_row(
            kNameCenter, kHeaderTop, kHeaderHeight, "曜", header_style,
            TextAnchor::center);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_row(
            kHouseX, kHeaderTop, kHeaderHeight, "宫位", header_style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_row(
            kDignityCenter, kHeaderTop, kHeaderHeight, "庙旺",
            header_style, TextAnchor::center);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_row(
            kLongitudeEnd, kHeaderTop, kHeaderHeight, "黄经",
            header_style, TextAnchor::end);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_row(
            kMansionEnd, kHeaderTop, kHeaderHeight, "宿 / 古度",
            header_style, TextAnchor::end);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    Color border;
    if (const auto result = surface.color(ThemeColor::border, border);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.fill(
            kRightX, 124.0f, kRightWidth, 0.7f, border);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    constexpr float kRowTop = 128.0f;
    constexpr float kRowHeight = 21.5f;
    for (std::size_t index = 0; index < kChartBodyCount; ++index) {
        const BodyRow& row = view.rows[index];
        const float top = kRowTop + kRowHeight * static_cast<float>(index);
        TextStyle row_name_style;
        if (const auto result = surface.style(
                TextRole::label, chart_body_color(row.body), 11.8f, true,
                row_name_style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = surface.text_row(
                kNameCenter, top, kRowHeight, row.name, row_name_style,
                TextAnchor::center);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = surface.text_row(
                kHouseX, top, kRowHeight, row.house + " · " + row.branch,
                house_style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = surface.text_row(
                kDignityCenter, top, kRowHeight, row.dignity,
                row.dignity == "—" ? secondary_style : dignity_style,
                TextAnchor::center);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = surface.text_row(
                kLongitudeEnd, top, kRowHeight, row.longitude,
                secondary_style, TextAnchor::end);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = surface.text_row(
                kMansionEnd, top, kRowHeight,
                row.mansion + " " + row.mansion_degree, name_style,
                TextAnchor::end);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = surface.fill(
                kRightX, top + kRowHeight, kRightWidth, 0.6f,
                rgb(0xe8ecf5));
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] ThemeColor star_text_color(std::string_view text) noexcept {
    if (text == "日") return ThemeColor::fire;
    if (text == "月" || text == "水") return ThemeColor::water;
    if (text == "金") return ThemeColor::metal;
    if (text == "火") return ThemeColor::fire;
    if (text == "木") return ThemeColor::wood;
    if (text == "土") return ThemeColor::earth;
    if (text == "罗" || text == "计") return ThemeColor::danger;
    if (text == "孛" || text == "炁") return ThemeColor::accent;
    if (text == "—") return ThemeColor::text_dim;
    return ThemeColor::text;
}

[[nodiscard]] libliui_result draw_huayao_block(
    const PageSurface& surface, const ChartViewModel& view) {
    if (const auto result = draw_section_heading(
            surface, kRightX, 396.0f, kRightWidth, "年干化曜");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    TextStyle label;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 10.6f, false, label);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    constexpr float kRowTop = 426.0f;
    constexpr float kRowHeight = 20.0f;
    constexpr std::array<float, 3> kColumnX = {1248.0f, 1368.0f,
                                               1488.0f};
    constexpr std::size_t kColumnCount = 3;
    constexpr std::size_t kRowsPerColumn =
        kHuayaoRowCount / kColumnCount;
    for (std::size_t index = 0; index < kHuayaoRowCount; ++index) {
        const std::size_t column = index / kRowsPerColumn;
        const std::size_t row_in_column = index % kRowsPerColumn;
        const RuleRow& row = view.huayao_rows[index];
        const float x = kColumnX[column];
        const float top =
            kRowTop + kRowHeight * static_cast<float>(row_in_column);
        if (const auto result =
                surface.text_row(x, top, kRowHeight, row.label, label);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        TextStyle value_style;
        if (const auto result = surface.style(
                TextRole::label,
                row.alert ? ThemeColor::danger
                          : star_text_color(row.value),
                11.6f, false, value_style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = surface.text_row(
                x + 42.0f, top, kRowHeight, row.value, value_style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    TextStyle note;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 10.3f, false, note);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_top(
            kRightX, 550.0f, "其余化曜（24 表）", note);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    constexpr float kTableTop = 570.0f;
    constexpr float kTableRowHeight = 16.0f;
    constexpr float kTableColumnWidth = 60.0f;
    constexpr float kTableValueOffset = 22.0f;
    constexpr std::size_t kTableColumnCount = 6;
    constexpr std::size_t kTableRowsPerColumn =
        kHuayaoTableCount / kTableColumnCount;
    for (std::size_t index = 0; index < kHuayaoTableCount; ++index) {
        const std::size_t column = index / kTableRowsPerColumn;
        const std::size_t row_in_column = index % kTableRowsPerColumn;
        const RuleRow& row = view.huayao_tables[index];
        const float x = kRightX + kTableColumnWidth * static_cast<float>(column);
        const float top =
            kTableTop + kTableRowHeight * static_cast<float>(row_in_column);
        if (const auto result =
                surface.text_row(x, top, kTableRowHeight, row.label, label);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        TextStyle value_style;
        if (const auto result = surface.style(
                TextRole::label, star_text_color(row.value), 10.8f, false,
                value_style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = surface.text_row(
                x + kTableValueOffset, top, kTableRowHeight, row.value,
                value_style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    if (const auto result = draw_section_heading(
            surface, kRightX, 648.0f, kRightWidth, "化曜规则");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    constexpr float kRuleTop = 678.0f;
    constexpr float kRuleRowHeight = 20.0f;
    constexpr std::array<float, 2> kRuleColumnX = {1248.0f, 1424.0f};
    constexpr std::size_t kRulesPerColumn =
        kHuayaoRuleCount / 2;
    for (std::size_t index = 0; index < kHuayaoRuleCount; ++index) {
        const std::size_t column = index / kRulesPerColumn;
        const std::size_t row_in_column = index % kRulesPerColumn;
        const RuleRow& row = view.huayao_rules[index];
        const float x = kRuleColumnX[column];
        const float top =
            kRuleTop + kRuleRowHeight * static_cast<float>(row_in_column);
        if (const auto result =
                surface.text_row(x, top, kRuleRowHeight, row.label, label);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        TextStyle value_style;
        if (const auto result = surface.style(
                TextRole::label,
                row.alert ? ThemeColor::danger
                          : star_text_color(row.value),
                11.6f, false, value_style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = surface.text_row(
                x + 42.0f, top, kRuleRowHeight, row.value, value_style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_shortcuts(const PageSurface& surface,
                                            bool four_pillars_active) {
    if (const auto result = draw_section_heading(
            surface, kRightX, 732.0f, kRightWidth, "快捷键");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    TextStyle style;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 11.2f, false, style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    constexpr float kFirstTop = 762.0f;
    constexpr float kRowHeight = 21.0f;
    if (const auto result =
            surface.text_row(kRightX, kFirstTop, kRowHeight, "←/→ 时支",
                             style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_row(
            kRightX + 176.0f, kFirstTop, kRowHeight, "↑/↓ 身法", style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    const float second_top = kFirstTop + kRowHeight;
    if (const auto result = surface.text_row(
            kRightX, second_top, kRowHeight, "[ / ] 年柱", style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result =
            surface.text_row(kRightX + 176.0f, second_top, kRowHeight,
                             ", / . 月支", style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (!four_pillars_active) {
        return LIBLIUI_RESULT_OK;
    }
    return surface.text_row(
        kRightX, second_top + kRowHeight, kRowHeight,
        "四柱用时启用：年/月/时柱快捷键暂停", style);
}

[[nodiscard]] libliui_result draw_page(const Canvas& canvas,
                                       const ChartViewModel& view,
                                       const Theme& theme,
                                       float offset_x, float offset_y,
                                       float scale,
                                       std::vector<WheelTipRegion>*
                                           shensha_regions) {
    const PageSurface surface(canvas, theme, offset_x, offset_y, scale);
    if (const auto result = draw_header(surface, view);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_chart_wheel_at(
            canvas, view, theme, offset_x + kPageWheelCx * scale,
            offset_y + kPageWheelCy * scale,
            kPageWheelRadius * scale, scale, shensha_regions);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_identity_block(surface, view);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_legend(surface);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_shensha_block(surface, view);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    std::size_t star_pattern_rows = 0;
    for (std::size_t index = 0;
         index < view.star_pattern_lines.size(); ++index) {
        if (!view.star_pattern_lines[index].empty()) {
            star_pattern_rows = index + 1;
        }
    }
    const float guaqi_top = std::max(
        562.0f,
        kStarPatternTop +
            kStarPatternRowHeight *
                static_cast<float>(star_pattern_rows) +
            8.0f);
    const float notes_top = std::max(610.0f, guaqi_top + 46.0f);
    if (const auto result = draw_star_patterns_block(surface, view);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_guaqi_block(surface, view, guaqi_top);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_notes(surface, notes_top);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_body_table(surface, view);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_huayao_block(surface, view);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_shortcuts(
            surface, view.four_pillars_active);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    return draw_footer(surface, view);
}

}  // namespace

PageViewport fit_page_viewport(float width, float height) noexcept {
    PageViewport viewport;
    if (!(width > 0.0f) || !(height > 0.0f)) {
        viewport.scale = 0.0f;
        return viewport;
    }
    viewport.scale = std::min(width / kPageBaseWidth,
                              height / kPageBaseHeight);
    viewport.x = (width - kPageBaseWidth * viewport.scale) * 0.5f;
    viewport.y = (height - kPageBaseHeight * viewport.scale) * 0.5f;
    return viewport;
}

libliui_result draw_qizheng_page(const Canvas& canvas,
                                 const libliui::core::Rect& area,
                                 const ChartViewModel& view,
                                 const Theme& theme,
                                 std::vector<WheelTipRegion>*
                                     shensha_regions) {
    if (shensha_regions != nullptr) {
        shensha_regions->clear();
    }
    if (area.width <= 0.0f || area.height <= 0.0f) {
        return LIBLIUI_RESULT_OK;
    }
    if (const auto result = as_result(canvas.fill_rect(
            {area.x, area.y, area.width, area.height}, rgb(0xf7f8fb)));
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    const PageViewport viewport = fit_page_viewport(area.width, area.height);
    if (viewport.scale <= 0.0f) {
        return LIBLIUI_RESULT_OK;
    }
    return draw_page(canvas, view, theme,
                     area.x + viewport.x, area.y + viewport.y,
                     viewport.scale, shensha_regions);
}

std::optional<std::string> qizheng_body_tip_at(
    const ChartViewModel& view, const libliui::core::Rect& area,
    float x, float y) {
    if (area.width <= 0.0f || area.height <= 0.0f) {
        return std::nullopt;
    }
    const PageViewport viewport =
        fit_page_viewport(area.width, area.height);
    if (!(viewport.scale > 0.0f)) {
        return std::nullopt;
    }
    const float page_x =
        (x - area.x - viewport.x) / viewport.scale;
    const float page_y =
        (y - area.y - viewport.y) / viewport.scale;
    return wheel_body_tip_at(view, kPageWheelCx, kPageWheelCy,
                             kPageWheelRadius, viewport.scale,
                             page_x, page_y);
}

std::optional<std::string> qizheng_star_pattern_tip_at(
    const ChartViewModel& view, const libliui::core::Rect& area,
    float x, float y) {
    if (area.width <= 0.0f || area.height <= 0.0f) {
        return std::nullopt;
    }
    const PageViewport viewport =
        fit_page_viewport(area.width, area.height);
    if (!(viewport.scale > 0.0f)) {
        return std::nullopt;
    }
    const float page_x =
        (x - area.x - viewport.x) / viewport.scale;
    const float page_y =
        (y - area.y - viewport.y) / viewport.scale;
    return wheel_star_pattern_tip_at(
        view, kPageWheelCx, kPageWheelCy, kPageWheelRadius,
        viewport.scale, page_x, page_y);
}

std::optional<std::string> qizheng_limit_tip_at(
    const ChartViewModel& view, const libliui::core::Rect& area,
    float x, float y) {
    if (area.width <= 0.0f || area.height <= 0.0f) {
        return std::nullopt;
    }
    const PageViewport viewport =
        fit_page_viewport(area.width, area.height);
    if (!(viewport.scale > 0.0f)) {
        return std::nullopt;
    }
    const float page_x =
        (x - area.x - viewport.x) / viewport.scale;
    const float page_y =
        (y - area.y - viewport.y) / viewport.scale;
    return wheel_limit_tip_at(
        view, kPageWheelCx, kPageWheelCy, kPageWheelRadius,
        viewport.scale, page_x, page_y);
}

std::optional<std::string> qizheng_mansion_tip_at(
    const ChartViewModel& view, const libliui::core::Rect& area,
    float x, float y) {
    if (area.width <= 0.0f || area.height <= 0.0f) {
        return std::nullopt;
    }
    const PageViewport viewport =
        fit_page_viewport(area.width, area.height);
    if (!(viewport.scale > 0.0f)) {
        return std::nullopt;
    }
    const float page_x =
        (x - area.x - viewport.x) / viewport.scale;
    const float page_y =
        (y - area.y - viewport.y) / viewport.scale;
    return wheel_mansion_tip_at(
        view, kPageWheelCx, kPageWheelCy, kPageWheelRadius,
        viewport.scale, page_x, page_y);
}

std::optional<std::string> qizheng_house_ring_tip_at(
    const ChartViewModel& view, const libliui::core::Rect& area,
    float x, float y) {
    if (area.width <= 0.0f || area.height <= 0.0f) {
        return std::nullopt;
    }
    const PageViewport viewport =
        fit_page_viewport(area.width, area.height);
    if (!(viewport.scale > 0.0f)) {
        return std::nullopt;
    }
    const float page_x =
        (x - area.x - viewport.x) / viewport.scale;
    const float page_y =
        (y - area.y - viewport.y) / viewport.scale;
    return wheel_house_ring_tip_at(
        view, kPageWheelCx, kPageWheelCy, kPageWheelRadius,
        viewport.scale, page_x, page_y);
}

std::optional<std::string> qizheng_center_tip_at(
    const ChartViewModel& view, const libliui::core::Rect& area,
    float x, float y) {
    if (area.width <= 0.0f || area.height <= 0.0f) {
        return std::nullopt;
    }
    const PageViewport viewport =
        fit_page_viewport(area.width, area.height);
    if (!(viewport.scale > 0.0f)) {
        return std::nullopt;
    }
    const float page_x =
        (x - area.x - viewport.x) / viewport.scale;
    const float page_y =
        (y - area.y - viewport.y) / viewport.scale;
    return wheel_center_tip_at(
        view, kPageWheelCx, kPageWheelCy, kPageWheelRadius,
        viewport.scale, page_x, page_y);
}

std::optional<std::string> qizheng_limit_year_tip_at(
    const ChartViewModel& view, const libliui::core::Rect& area,
    float x, float y) {
    if (area.width <= 0.0f || area.height <= 0.0f) {
        return std::nullopt;
    }
    const PageViewport viewport =
        fit_page_viewport(area.width, area.height);
    if (!(viewport.scale > 0.0f)) {
        return std::nullopt;
    }
    const float page_x =
        (x - area.x - viewport.x) / viewport.scale;
    const float page_y =
        (y - area.y - viewport.y) / viewport.scale;
    return wheel_limit_year_tip_at(
        view, kPageWheelCx, kPageWheelCy, kPageWheelRadius,
        viewport.scale, page_x, page_y);
}

}  // namespace qizheng::app
