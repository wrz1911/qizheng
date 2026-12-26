#include "wheel.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <iomanip>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "libliui/core/canvas.hpp"
#include "libliui/core/path.hpp"
#include "libliui/ui/canvas.hpp"
#include "qizheng/ganzhi.hpp"
#include "qizheng/limit.hpp"
#include "qizheng/star_pattern.hpp"
#include "qizheng/western.hpp"
#include "scene.hpp"

namespace qizheng::app {
namespace {

using libliui::core::Canvas;
using libliui::core::Color;
using libliui::core::Path;
using libliui::core::TextStyle;
using libliui::ui::TextRole;
using libliui::ui::Theme;
using libliui::ui::ThemeColor;

constexpr double kPi = 3.14159265358979323846;

[[nodiscard]] constexpr Color rgb(unsigned value) noexcept {
    return {static_cast<float>((value >> 16) & 0xffu) / 255.0f,
            static_cast<float>((value >> 8) & 0xffu) / 255.0f,
            static_cast<float>(value & 0xffu) / 255.0f, 1.0f};
}

struct WheelGeometry {
    float cx = 0.0f;
    float cy = 0.0f;
    float scale = 1.0f;
    float outer_radius = 0.0f;
    float center_disc_radius = 0.0f;
    float house_ring_inner = 0.0f;
    float house_ring_outer = 0.0f;
    float branch_label_radius = 0.0f;
    float zodiac_label_radius = 0.0f;
    float house_label_radius = 0.0f;
    float limit_ring_inner = 0.0f;
    float limit_ring_outer = 0.0f;
    float limit_ring_label_radius = 0.0f;
    float limit_tick_inner = 0.0f;
    float limit_tick_outer = 0.0f;
    float star_dot_radius = 0.0f;
    std::array<float, 3> label_radii{};
    float mansion_inner_radius = 0.0f;
    float mansion_outer_radius = 0.0f;
    std::array<float, 2> mansion_label_radii{};
    float mansion_tick_inner_short = 0.0f;
    float mansion_tick_inner_long = 0.0f;
    float mansion_tick_outer_short = 0.0f;
    float mansion_tick_outer_long = 0.0f;
    float shensha_inner_radius = 0.0f;
    float shensha_outer_radius = 0.0f;
    float star_pattern_label_radius = 0.0f;
    float flow_shensha_inner_radius = 0.0f;
    float flow_shensha_outer_radius = 0.0f;
    float tick_band_inner = 0.0f;
    float tick_short_inner = 0.0f;
};

struct Point {
    float x = 0.0f;
    float y = 0.0f;
};

struct Marker {
    std::size_t row_index = 0;
    double theta_rad = 0.0;
    double width = 0.0;
    TextStyle style;
    Color color;
    float label_radius = 0.0f;
};

struct PlacedLabel {
    double theta_rad = 0.0;
    double width = 0.0;
};

struct MansionLabel {
    std::size_t index = 0;
    double theta_rad = 0.0;
    double width = 0.0;
    float radius = 0.0f;
};

[[nodiscard]] double normalize_degrees(double degrees) noexcept {
    double normalized = std::fmod(degrees, 360.0);
    if (normalized < 0.0) {
        normalized += 360.0;
    }
    return normalized;
}

/// 黄经 λ 在屏幕上的顺时针角度（自 12 点钟方向起）。黄经增加时逆时针。
[[nodiscard]] double angle_from_lambda(double lambda_deg) noexcept {
    return normalize_degrees(270.0 - lambda_deg);
}

[[nodiscard]] Point point_at(float cx, float cy, float radius,
                             double theta_deg) noexcept {
    const double theta = theta_deg * kPi / 180.0;
    return Point{static_cast<float>(cx + radius * std::sin(theta)),
                 static_cast<float>(cy - radius * std::cos(theta))};
}

[[nodiscard]] libliui_result resolve_color(const Theme& theme,
                                           ThemeColor token,
                                           Color& out) {
    auto color = theme.color(token);
    if (!color) {
        return color.error().code;
    }
    out = *color;
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result resolve_text_style(const Theme& theme,
                                                TextRole role,
                                                ThemeColor color,
                                                TextStyle& out) {
    auto style = libliui::ui::text_style(theme, role, color);
    if (!style) {
        return style.error().code;
    }
    out = *style;
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_centered_text(
    const Canvas& canvas, float x, float y, std::string_view text,
    const TextStyle& style) {
    auto width = canvas.measure_text(text, style);
    if (!width) {
        return width.error().code;
    }
    auto metrics = canvas.text_metrics(style);
    if (!metrics) {
        return metrics.error().code;
    }
    const float baseline =
        y + (metrics->ascent - metrics->descent) * 0.5f;
    auto drawn =
        canvas.draw_text(x - *width * 0.5f, baseline, text, style);
    if (!drawn) {
        return drawn.error().code;
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_circles(const Canvas& canvas,
                                          const WheelGeometry& geometry,
                                          std::initializer_list<float>
                                              radii,
                                          Color color, float width) {
    auto path = Path::create();
    if (!path) {
        return path.error().code;
    }
    for (const float radius : radii) {
        if (auto result =
                path->circle(geometry.cx, geometry.cy, radius);
            !result) {
            return result.error().code;
        }
    }
    if (auto result = libliui::core::stroke_path(
            canvas, *path, color, width * geometry.scale);
        !result) {
        return result.error().code;
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] WheelGeometry geometry_for(float cx, float cy,
                                         float radius, float scale,
                                         bool has_flow_year) noexcept {
    WheelGeometry geometry;
    geometry.cx = cx;
    geometry.cy = cy;
    geometry.scale = scale;
    geometry.outer_radius = radius;
    geometry.center_disc_radius = radius * 0.14f;
    geometry.house_ring_inner = radius * 0.17f;
    geometry.house_ring_outer = radius * 0.34f;
    geometry.branch_label_radius = radius * 0.215f;
    geometry.zodiac_label_radius = radius * 0.260f;
    geometry.house_label_radius = radius * 0.305f;
    geometry.limit_ring_outer = radius * 0.945f;
    geometry.limit_tick_inner = radius * 0.925f;
    geometry.limit_tick_outer = radius * 0.938f;
    geometry.star_dot_radius = radius * 0.62f;
    geometry.label_radii = {radius * 0.595f, radius * 0.54f,
                            radius * 0.485f};
    geometry.mansion_inner_radius = radius * 0.36f;
    geometry.mansion_outer_radius = radius * 0.45f;
    geometry.mansion_label_radii = {radius * 0.426f,
                                    radius * 0.392f};
    geometry.mansion_tick_inner_short = radius * 0.353f;
    geometry.mansion_tick_inner_long = radius * 0.346f;
    geometry.mansion_tick_outer_short = radius * 0.457f;
    geometry.mansion_tick_outer_long = radius * 0.464f;
    geometry.shensha_inner_radius = radius * 0.63f;
    geometry.shensha_outer_radius = radius * 0.775f;
    if (has_flow_year) {
        geometry.star_pattern_label_radius = radius * 0.820f;
        geometry.flow_shensha_inner_radius = radius * 0.865f;
        geometry.flow_shensha_outer_radius = radius * 0.895f;
        geometry.limit_ring_inner = radius * 0.900f;
        geometry.limit_ring_label_radius = radius * 0.915f;
    } else {
        geometry.star_pattern_label_radius = radius * 0.825f;
        geometry.flow_shensha_inner_radius = radius * 0.875f;
        geometry.flow_shensha_outer_radius = radius * 0.895f;
        geometry.limit_ring_inner = radius * 0.875f;
        geometry.limit_ring_label_radius = radius * 0.905f;
    }
    geometry.tick_band_inner = radius * 0.955f;
    geometry.tick_short_inner = radius * 0.978f;
    return geometry;
}

[[nodiscard]] libliui_result draw_wheel_background(
    const Canvas& canvas, const ChartViewModel& view,
    const WheelGeometry& geometry) {
    auto disc = Path::create();
    if (!disc) {
        return disc.error().code;
    }
    if (auto result = disc->circle(geometry.cx, geometry.cy,
                                   geometry.outer_radius);
        !result) {
        return result.error().code;
    }
    if (auto result = libliui::core::fill_path(canvas, *disc,
                                               rgb(0xffffff));
        !result) {
        return result.error().code;
    }

    const float thickness =
        geometry.house_ring_outer - geometry.house_ring_inner;
    for (int branch = 0; branch < static_cast<int>(kEarthlyBranchCount);
         ++branch) {
        if (branch % 2 == 0) {
            continue;
        }
        const double start_lambda =
            view.palace_start_longitudes_deg[static_cast<std::size_t>(
                branch)];
        const double end_lambda =
            view.palace_start_longitudes_deg[static_cast<std::size_t>(
                (branch + 11) % 12)];
        const double width = normalize_degrees(end_lambda - start_lambda);
        const double end_theta = angle_from_lambda(end_lambda);
        auto arc = canvas.draw_arc(
            {geometry.cx - geometry.house_ring_outer,
             geometry.cy - geometry.house_ring_outer,
             geometry.house_ring_outer * 2.0f,
             geometry.house_ring_outer * 2.0f},
            thickness, static_cast<float>(end_theta * kPi / 180.0),
            static_cast<float>(width * kPi / 180.0),
            rgb(0xf3f7fd));
        if (!arc) {
            return arc.error().code;
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_house_ring(
    const Canvas& canvas, const ChartViewModel& view, const Theme& theme,
    const WheelGeometry& geometry) {
    Color house_ring_line = rgb(0x9aa4bb);
    if (const auto result = draw_circles(
            canvas, geometry,
            {geometry.house_ring_inner, geometry.house_ring_outer},
            house_ring_line, 0.9f);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }

    auto inner_spokes = Path::create();
    if (!inner_spokes) {
        return inner_spokes.error().code;
    }
    for (std::size_t branch = 0; branch < kEarthlyBranchCount; ++branch) {
        const double theta =
            angle_from_lambda(view.palace_start_longitudes_deg[branch]);
        const Point inner = point_at(geometry.cx, geometry.cy,
                                     geometry.house_ring_inner, theta);
        const Point outer = point_at(geometry.cx, geometry.cy,
                                     geometry.house_ring_outer, theta);
        if (auto result = inner_spokes->move_to(inner.x, inner.y); !result) {
            return result.error().code;
        }
        if (auto result = inner_spokes->line_to(outer.x, outer.y); !result) {
            return result.error().code;
        }
    }
    if (auto result = libliui::core::stroke_path(
            canvas, *inner_spokes, rgb(0xb6c0d4),
            0.9f * geometry.scale);
        !result) {
        return result.error().code;
    }

    TextStyle house_style;
    TextStyle life_style;
    if (const auto result = resolve_text_style(
            theme, TextRole::caption, ThemeColor::text_dim, house_style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = resolve_text_style(
            theme, TextRole::caption, ThemeColor::accent, life_style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    house_style.size = 10.6f * geometry.scale;
    life_style.size = 10.6f * geometry.scale;

    TextStyle zodiac_style;
    if (const auto result = resolve_text_style(
            theme, TextRole::caption, ThemeColor::text_dim, zodiac_style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    zodiac_style.size = 9.4f * geometry.scale;

    for (std::size_t branch = 0; branch < kEarthlyBranchCount; ++branch) {
        const double start_lambda =
            view.palace_start_longitudes_deg[branch];
        const double end_lambda =
            view.palace_start_longitudes_deg[(branch + 11) % 12];
        const double width = normalize_degrees(end_lambda - start_lambda);
        const double middle = angle_from_lambda(start_lambda + width * 0.5);
        const auto branch_enum = static_cast<EarthlyBranch>(branch);
        const auto ruler = branch_ruler(branch_enum);
        if (!ruler) {
            return LIBLIUI_RESULT_INTERNAL;
        }
        TextStyle branch_style;
        if (const auto result = resolve_text_style(
                theme, TextRole::heading, chart_body_color(*ruler),
                branch_style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        branch_style.size = 11.0f * geometry.scale;
        branch_style.bold = true;
        std::string branch_label{chart_body_name(*ruler)};
        branch_label += branch_trigram(branch_enum);
        branch_label += branch_name(branch_enum);

        const Point branch_point =
            point_at(geometry.cx, geometry.cy,
                     geometry.branch_label_radius, middle);
        if (const auto result = draw_centered_text(
                canvas, branch_point.x, branch_point.y,
                branch_label, branch_style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }

        const std::string_view zodiac_label =
            zodiac_label_for_branch(branch_enum);
        if (zodiac_label.empty()) {
            return LIBLIUI_RESULT_INTERNAL;
        }
        const Point zodiac_point =
            point_at(geometry.cx, geometry.cy,
                     geometry.zodiac_label_radius, middle);
        if (const auto result = draw_centered_text(
                canvas, zodiac_point.x, zodiac_point.y, zodiac_label,
                zodiac_style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }

        const auto house = house_of(branch_enum, view.chart.life.palace);
        if (!house) {
            return LIBLIUI_RESULT_INTERNAL;
        }
        const Point house_point =
            point_at(geometry.cx, geometry.cy,
                     geometry.house_label_radius, middle);
        if (const auto result = draw_centered_text(
                canvas, house_point.x, house_point.y, house_name(*house),
                *house == House::Life ? life_style : house_style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_limit_age_ring(
    const Canvas& canvas, const ChartViewModel& view, const Theme& theme,
    const WheelGeometry& geometry) {
    const float thickness =
        geometry.limit_ring_outer - geometry.limit_ring_inner;
    for (std::size_t branch = 0; branch < kEarthlyBranchCount; ++branch) {
        const double start_lambda =
            view.palace_start_longitudes_deg[branch];
        const double end_lambda =
            view.palace_start_longitudes_deg[(branch + 11) % 12];
        const double width = normalize_degrees(end_lambda - start_lambda);
        const double end_theta = angle_from_lambda(end_lambda);
        auto arc = canvas.draw_arc(
            {geometry.cx - geometry.limit_ring_outer,
             geometry.cy - geometry.limit_ring_outer,
             geometry.limit_ring_outer * 2.0f,
             geometry.limit_ring_outer * 2.0f},
            thickness, static_cast<float>(end_theta * kPi / 180.0),
            static_cast<float>(width * kPi / 180.0),
            rgb(0xf5f8fd));
        if (!arc) {
            return arc.error().code;
        }
    }
    const auto ranges = limit_ranges(view.chart.limit);
    if (!ranges) {
        return LIBLIUI_RESULT_INTERNAL;
    }
    const double final_age = ranges->back().end_age;
    const std::optional<int> highlight_age = limit_highlight_age(view);
    if (highlight_age) {
        const double age = static_cast<double>(*highlight_age);
        const qizheng::LimitRange* current_limit = nullptr;
        for (const auto& range : *ranges) {
            if (age >= range.start_age && age < range.end_age) {
                current_limit = &range;
                break;
            }
        }
        if (current_limit == nullptr) {
            return LIBLIUI_RESULT_INTERNAL;
        }
        const auto start_theta = limit_ring_age_angle(
            view, current_limit->start_age);
        const auto end_theta = limit_ring_age_angle(
            view, current_limit->end_age);
        if (!start_theta || !end_theta) {
            return LIBLIUI_RESULT_INTERNAL;
        }
        const float sweep = static_cast<float>(
            (*end_theta - *start_theta) * kPi / 180.0);
        if (sweep > 0.0f) {
            auto arc = canvas.draw_arc(
                {geometry.cx - geometry.limit_ring_outer,
                 geometry.cy - geometry.limit_ring_outer,
                 geometry.limit_ring_outer * 2.0f,
                 geometry.limit_ring_outer * 2.0f},
                thickness,
                static_cast<float>(*start_theta * kPi / 180.0), sweep,
                rgb(0xdbe8fb));
            if (!arc) {
                return arc.error().code;
            }
        }
    }
    if (highlight_age) {
        const auto start_theta = limit_ring_age_angle(
            view, static_cast<double>(*highlight_age));
        const auto end_theta = limit_ring_age_angle(
            view, std::min(static_cast<double>(*highlight_age) + 1.0,
                           final_age));
        if (!start_theta || !end_theta) {
            return LIBLIUI_RESULT_INTERNAL;
        }
        const float sweep = static_cast<float>(
            (*end_theta - *start_theta) * kPi / 180.0);
        if (sweep > 0.0f) {
            auto arc = canvas.draw_arc(
                {geometry.cx - geometry.limit_ring_outer,
                 geometry.cy - geometry.limit_ring_outer,
                 geometry.limit_ring_outer * 2.0f,
                 geometry.limit_ring_outer * 2.0f},
                thickness,
                static_cast<float>(*start_theta * kPi / 180.0), sweep,
                rgb(0xf9d9e2));
            if (!arc) {
                return arc.error().code;
            }
        }
    }
    if (const auto result = draw_circles(
            canvas, geometry,
            {geometry.limit_ring_inner, geometry.limit_ring_outer},
            rgb(0xb6c0d4), 0.9f);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }

    auto spokes = Path::create();
    if (!spokes) {
        return spokes.error().code;
    }
    for (std::size_t branch = 0; branch < kEarthlyBranchCount; ++branch) {
        const double theta =
            angle_from_lambda(view.palace_start_longitudes_deg[branch]);
        const Point inner =
            point_at(geometry.cx, geometry.cy,
                     geometry.limit_ring_inner, theta);
        const Point outer =
            point_at(geometry.cx, geometry.cy,
                     geometry.limit_ring_outer, theta);
        if (auto result = spokes->move_to(inner.x, inner.y); !result) {
            return result.error().code;
        }
        if (auto result = spokes->line_to(outer.x, outer.y); !result) {
            return result.error().code;
        }
    }
    if (auto result = libliui::core::stroke_path(
            canvas, *spokes, rgb(0xdce3ef),
            0.7f * geometry.scale);
        !result) {
        return result.error().code;
    }

    const int max_tick_age =
        static_cast<int>(std::ceil(final_age)) - 1;
    if (max_tick_age >= 2) {
        auto year_ticks = Path::create();
        if (!year_ticks) {
            return year_ticks.error().code;
        }
        for (int age = 2; age <= max_tick_age; ++age) {
            const auto theta = limit_ring_age_angle(
                view, static_cast<double>(age));
            if (!theta) {
                return LIBLIUI_RESULT_INTERNAL;
            }
            const Point inner =
                point_at(geometry.cx, geometry.cy,
                         geometry.limit_tick_inner, *theta);
            const Point outer =
                point_at(geometry.cx, geometry.cy,
                         geometry.limit_tick_outer, *theta);
            if (auto result = year_ticks->move_to(inner.x, inner.y);
                !result) {
                return result.error().code;
            }
            if (auto result = year_ticks->line_to(outer.x, outer.y);
                !result) {
                return result.error().code;
            }
        }
        if (auto result = libliui::core::stroke_path(
                canvas, *year_ticks, rgb(0xb9c4d6),
                0.55f * geometry.scale);
            !result) {
            return result.error().code;
        }
    }

    TextStyle style;
    if (const auto result = resolve_text_style(
            theme, TextRole::caption, ThemeColor::text_dim, style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    style.size = 9.4f * geometry.scale;
    for (std::size_t branch = 0; branch < kEarthlyBranchCount; ++branch) {
        const double start_lambda =
            view.palace_start_longitudes_deg[branch];
        const double end_lambda =
            view.palace_start_longitudes_deg[(branch + 11) % 12];
        const double width = normalize_degrees(end_lambda - start_lambda);
        const double middle = angle_from_lambda(start_lambda + width * 0.5);
        const auto house = house_of(
            static_cast<EarthlyBranch>(branch), view.chart.life.palace);
        if (!house) {
            return LIBLIUI_RESULT_INTERNAL;
        }
        const std::string& age = view.limit_start_ages[
            static_cast<std::size_t>(*house)];
        if (age.empty()) {
            return LIBLIUI_RESULT_INTERNAL;
        }
        const Point label_point =
            point_at(geometry.cx, geometry.cy,
                     geometry.limit_ring_label_radius, middle);
        if (const auto result = draw_centered_text(
                canvas, label_point.x, label_point.y, age, style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_shensha_ring(
    const Canvas& canvas, const ChartViewModel& view, const Theme& theme,
    const WheelGeometry& geometry,
    std::vector<WheelTipRegion>* regions) {
    TextStyle style;
    if (const auto result = resolve_text_style(
            theme, TextRole::caption, ThemeColor::text, style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    style.size = 8.6f * geometry.scale;

    if (const auto result = draw_circles(
            canvas, geometry,
            {geometry.shensha_inner_radius,
             geometry.shensha_outer_radius},
            rgb(0xc7d0df), 0.8f);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }

    auto spokes = Path::create();
    if (!spokes) {
        return spokes.error().code;
    }
    for (std::size_t branch = 0; branch < kEarthlyBranchCount; ++branch) {
        const double theta = angle_from_lambda(
            view.palace_start_longitudes_deg[branch]);
        const Point inner = point_at(geometry.cx, geometry.cy,
                                     geometry.shensha_inner_radius,
                                     theta);
        const Point outer = point_at(geometry.cx, geometry.cy,
                                     geometry.shensha_outer_radius,
                                     theta);
        if (auto result = spokes->move_to(inner.x, inner.y); !result) {
            return result.error().code;
        }
        if (auto result = spokes->line_to(outer.x, outer.y); !result) {
            return result.error().code;
        }
    }
    if (auto result = libliui::core::stroke_path(
            canvas, *spokes, rgb(0xe1e7f0),
            0.65f * geometry.scale);
        !result) {
        return result.error().code;
    }

    struct Label {
        const std::string* text = nullptr;
        double width = 0.0;
        std::size_t index = 0;
    };
    struct Placement {
        Point point;
        double width = 0.0;
        const std::string* text = nullptr;
        std::size_t index = 0;
    };
    // 常规宫支用 8.6；过密时逐级缩小字号并增加候选轨道，直到全部标签
    // 无重叠落位；最小字号档仍失败则报内部错误，不回退到重叠位置。
    constexpr std::array<float, 8> kFontSizes = {
        8.6f, 8.2f, 7.8f, 7.4f, 7.0f, 6.6f, 6.2f, 5.8f};
    for (std::size_t branch = 0; branch < kEarthlyBranchCount; ++branch) {
        const std::vector<std::string>& labels =
            view.shensha_ring_labels[branch];
        if (labels.empty()) {
            continue;
        }
        TextStyle branch_style = style;
        std::vector<Placement> placed;
        bool complete = false;
        double text_height = 0.0;
        for (std::size_t attempt = 0; attempt < kFontSizes.size();
             ++attempt) {
            branch_style.size = kFontSizes[attempt] * geometry.scale;
            const std::size_t lane_count =
                attempt + 1 == kFontSizes.size() ? 18 : 12;
            const auto metrics = canvas.text_metrics(branch_style);
            if (!metrics) {
                return metrics.error().code;
            }
            text_height =
                static_cast<double>(metrics->ascent + metrics->descent) +
                1.0 * geometry.scale;
            const double padding = 1.5 * geometry.scale;
            constexpr double kMarginDeg = 2.0;
            constexpr double kStepDeg = 0.5;
            const double start =
                view.palace_start_longitudes_deg[branch];
            const double end =
                view.palace_start_longitudes_deg[
                    (branch + kEarthlyBranchCount - 1) %
                    kEarthlyBranchCount];
            const double width = normalize_degrees(end - start);
            const double middle =
                angle_from_lambda(start + width * 0.5);
            std::vector<Label> items;
            items.reserve(labels.size());
            for (std::size_t label_index = 0;
                 label_index < labels.size(); ++label_index) {
                const std::string& label = labels[label_index];
                auto measured =
                    canvas.measure_text(label, branch_style);
                if (!measured) {
                    return measured.error().code;
                }
                items.push_back(
                    Label{&label, *measured, label_index});
            }
            std::stable_sort(
                items.begin(), items.end(),
                [](const Label& left, const Label& right) {
                    return left.width > right.width;
                });

            const double lane_min =
                geometry.shensha_inner_radius + text_height * 0.5 +
                1.0 * geometry.scale;
            const double lane_max =
                geometry.shensha_outer_radius - text_height * 0.5 -
                1.0 * geometry.scale;
            const double lane_span =
                std::max(0.0, lane_max - lane_min);
            placed.clear();
            placed.reserve(items.size());
            bool all_found = true;
            for (const Label& label : items) {
                bool found = false;
                Point chosen{};
                for (std::size_t lane = 0; lane < lane_count && !found;
                     ++lane) {
                    const double radius =
                        lane_count == 1
                            ? 0.5 * (lane_min + lane_max)
                            : lane_max - lane_span *
                                            static_cast<double>(lane) /
                                            static_cast<double>(
                                                lane_count - 1);
                    const double half_angle_px =
                        label.width * 0.5 + text_height * 0.5;
                    const double allowed =
                        width * 0.5 - kMarginDeg -
                        (half_angle_px / radius) * 180.0 / kPi;
                    if (allowed < 0.0) {
                        continue;
                    }
                    for (double offset = 0.0;
                         offset <= allowed + 1e-9 && !found;
                         offset += kStepDeg) {
                        for (int sign = 0; sign < 2 && !found; ++sign) {
                            if (offset == 0.0 && sign == 1) {
                                continue;
                            }
                            const double theta =
                                middle + (sign == 0 ? offset : -offset);
                            const Point point = point_at(
                                geometry.cx, geometry.cy, radius, theta);
                            bool overlaps = false;
                            for (const Placement& other : placed) {
                                if (std::abs(point.x - other.point.x) <
                                        (label.width + other.width) * 0.5 +
                                            padding &&
                                    std::abs(point.y - other.point.y) <
                                        text_height + padding) {
                                    overlaps = true;
                                    break;
                                }
                            }
                            if (!overlaps) {
                                chosen = point;
                                found = true;
                            }
                        }
                    }
                }
                if (!found) {
                    all_found = false;
                    break;
                }
                placed.push_back(
                    Placement{chosen, label.width, label.text,
                              label.index});
            }
            if (all_found) {
                complete = true;
                break;
            }
        }
        if (!complete) {
            return LIBLIUI_RESULT_INTERNAL;
        }
        for (const Placement& placement : placed) {
            if (const auto result = draw_centered_text(
                    canvas, placement.point.x, placement.point.y,
                    *placement.text, branch_style);
                result != LIBLIUI_RESULT_OK) {
                return result;
            }
            if (regions != nullptr) {
                const auto& tips = view.shensha_ring_tips[branch];
                const std::string& tip =
                    placement.index < tips.size()
                        ? tips[placement.index]
                        : *placement.text;
                // 命中矩形采用与无重叠排布相同的一半间距，使相邻标签的
                // 外接矩形互不重叠；具体点击半径只在标签中心附近。
                const double padding = 0.75 * geometry.scale;
                regions->push_back(WheelTipRegion{
                    {static_cast<float>(
                         placement.point.x -
                         placement.width * 0.5 - padding),
                     static_cast<float>(
                         placement.point.y - text_height * 0.5 -
                         padding),
                     static_cast<float>(
                         placement.width + 2.0 * padding),
                     static_cast<float>(
                         text_height + 2.0 * padding)},
                    tip});
            }
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_star_pattern_ring(
    const Canvas& canvas, const ChartViewModel& view, const Theme& theme,
    const WheelGeometry& geometry) {
    if (view.star_pattern_names.empty()) {
        return LIBLIUI_RESULT_OK;
    }
    TextStyle base;
    if (const auto result = resolve_text_style(
            theme, TextRole::caption, ThemeColor::text, base);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    TextStyle auspicious;
    TextStyle inauspicious;
    if (const auto result = resolve_text_style(
            theme, TextRole::caption, ThemeColor::wood, auspicious);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = resolve_text_style(
            theme, TextRole::caption, ThemeColor::danger, inauspicious);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    // 星格名不绑定宫支，绕整圈等间距排布；全部名称保持正立。初始 8.6，
    // 按环带宽度与相邻间距逐级选可用字号；命名条目为四字名，参数化
    // 展开为四至五字名，均按实测宽度完整绕排而不截断。
    constexpr std::array<float, 8> kFontSizes = {
        8.6f, 8.2f, 7.8f, 7.4f, 7.0f, 6.6f, 6.2f, 5.8f};
    const double band_inner = geometry.shensha_outer_radius;
    const double band_outer = geometry.flow_shensha_inner_radius;
    const double band_half = (band_outer - band_inner) * 0.5;
    const double radius = geometry.star_pattern_label_radius;
    const double circumference = 2.0 * kPi * radius;
    const double padding = 1.0 * geometry.scale;
    const double count =
        static_cast<double>(view.star_pattern_names.size());
    for (const float font_size : kFontSizes) {
        TextStyle style = base;
        style.size = font_size * geometry.scale;
        auspicious.size = font_size * geometry.scale;
        inauspicious.size = font_size * geometry.scale;
        const auto metrics = canvas.text_metrics(style);
        if (!metrics) {
            return metrics.error().code;
        }
        const double text_height =
            static_cast<double>(metrics->ascent + metrics->descent) +
            0.5 * geometry.scale;
        double max_width = 0.0;
        for (const std::string& name : view.star_pattern_names) {
            const auto width = canvas.measure_text(name, style);
            if (!width) {
                return width.error().code;
            }
            max_width =
                std::max(max_width, static_cast<double>(*width));
        }
        // 正立文字在斜向位置的最远角到中心距离为半宽高斜边；保证所有
        // 角度都不越过环带，同时用中心距条件保证相邻名不会互相重叠。
        if (std::hypot(max_width * 0.5, text_height * 0.5) + padding >
            band_half) {
            continue;
        }
        if (count > 1.0) {
            const double arc = circumference / count;
            if (arc < std::hypot(max_width, text_height) + padding) {
                continue;
            }
        }
        for (std::size_t index = 0;
             index < view.star_pattern_names.size(); ++index) {
            const double theta =
                360.0 * static_cast<double>(index) / count;
            const Point point = point_at(
                geometry.cx, geometry.cy, radius, theta);
            const StarPatternNature nature =
                index < view.star_pattern_natures.size()
                    ? view.star_pattern_natures[index]
                    : StarPatternNature::Unclassified;
            const TextStyle& draw_style =
                nature == StarPatternNature::Auspicious
                    ? auspicious
                    : nature == StarPatternNature::Inauspicious
                          ? inauspicious
                          : style;
            if (const auto result = draw_centered_text(
                    canvas, point.x, point.y,
                    view.star_pattern_names[index], draw_style);
                result != LIBLIUI_RESULT_OK) {
                return result;
            }
        }
        return LIBLIUI_RESULT_OK;
    }
    return LIBLIUI_RESULT_INTERNAL;
}

[[nodiscard]] libliui_result draw_flow_shensha_ring(
    const Canvas& canvas, const ChartViewModel& view, const Theme& theme,
    const WheelGeometry& geometry,
    std::vector<WheelTipRegion>* regions) {
    if (!view.flow_age) {
        return LIBLIUI_RESULT_OK;
    }
    TextStyle style;
    if (const auto result = resolve_text_style(
            theme, TextRole::caption, ThemeColor::accent, style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    style.size = 7.6f * geometry.scale;
    if (const auto result = draw_circles(
            canvas, geometry,
            {geometry.flow_shensha_inner_radius,
             geometry.flow_shensha_outer_radius},
            rgb(0xc7d0df), 0.8f);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    auto spokes = Path::create();
    if (!spokes) {
        return spokes.error().code;
    }
    for (std::size_t branch = 0; branch < kEarthlyBranchCount; ++branch) {
        const double theta = angle_from_lambda(
            view.palace_start_longitudes_deg[branch]);
        const Point inner = point_at(geometry.cx, geometry.cy,
                                     geometry.flow_shensha_inner_radius,
                                     theta);
        const Point outer = point_at(geometry.cx, geometry.cy,
                                     geometry.flow_shensha_outer_radius,
                                     theta);
        if (auto result = spokes->move_to(inner.x, inner.y); !result) {
            return result.error().code;
        }
        if (auto result = spokes->line_to(outer.x, outer.y); !result) {
            return result.error().code;
        }
    }
    if (auto result = libliui::core::stroke_path(
            canvas, *spokes, rgb(0xe1e7f0),
            0.65f * geometry.scale);
        !result) {
        return result.error().code;
    }
    const double label_radius =
        0.5 * (geometry.flow_shensha_inner_radius +
               geometry.flow_shensha_outer_radius);
    const double band_height =
        geometry.flow_shensha_outer_radius -
        geometry.flow_shensha_inner_radius;
    constexpr std::array<float, 5> kFontSizes = {
        7.6f, 7.2f, 6.8f, 6.4f, 6.0f};
    for (std::size_t branch = 0; branch < kEarthlyBranchCount; ++branch) {
        std::vector<const std::string*> labels;
        const auto add_label = [&labels](const std::string& label) {
            if (label.empty()) {
                return;
            }
            for (const std::string* existing : labels) {
                if (*existing == label) {
                    return;
                }
            }
            labels.push_back(&label);
        };
        add_label(view.flow_shensha_labels[branch]);
        for (const std::string& label :
             view.flow_after_shensha_labels[branch]) {
            add_label(label);
        }
        for (const std::string& label :
             view.flow_extra_shensha_labels[branch]) {
            add_label(label);
        }
        for (const std::string& label :
             view.flow_aux_shensha_labels[branch]) {
            add_label(label);
        }
        if (labels.empty()) {
            continue;
        }
        const double start =
            view.palace_start_longitudes_deg[branch];
        const double end =
            view.palace_start_longitudes_deg[
                (branch + kEarthlyBranchCount - 1) %
                kEarthlyBranchCount];
        const double width = normalize_degrees(end - start);
        bool placed = false;
        for (const float font_size : kFontSizes) {
            TextStyle branch_style = style;
            branch_style.size = font_size * geometry.scale;
            const auto metrics = canvas.text_metrics(branch_style);
            if (!metrics) {
                return metrics.error().code;
            }
            const double text_height =
                static_cast<double>(metrics->ascent + metrics->descent);
            if (text_height + 2.0 * geometry.scale > band_height) {
                continue;
            }
            std::vector<double> widths;
            widths.reserve(labels.size());
            double total_width = 0.0;
            for (const std::string* label : labels) {
                const auto measured =
                    canvas.measure_text(*label, branch_style);
                if (!measured) {
                    return measured.error().code;
                }
                widths.push_back(*measured);
                total_width += *measured;
            }
            constexpr double kMarginDeg = 1.5;
            const double available_px =
                (width - 2.0 * kMarginDeg) * kPi / 180.0 *
                label_radius;
            const double min_gap = 1.5 * geometry.scale;
            if (available_px < total_width ||
                (labels.size() > 1 &&
                 available_px - total_width <
                     min_gap * static_cast<double>(labels.size() - 1))) {
                continue;
            }
            const double gap =
                (available_px - total_width) /
                static_cast<double>(labels.size() + 1);
            double cursor = gap;
            for (std::size_t index = 0; index < labels.size();
                 ++index) {
                const double center_px =
                    cursor + widths[index] * 0.5;
                const double longitude =
                    start + kMarginDeg +
                    center_px * 180.0 / (kPi * label_radius);
                const Point point = point_at(
                    geometry.cx, geometry.cy, label_radius,
                    angle_from_lambda(longitude));
                if (const auto result = draw_centered_text(
                        canvas, point.x, point.y, *labels[index],
                        branch_style);
                    result != LIBLIUI_RESULT_OK) {
                    return result;
                }
                if (regions != nullptr) {
                    const auto& tips =
                        view.flow_shensha_tips[branch];
                    const std::string& tip =
                        index < tips.size() ? tips[index]
                                            : *labels[index];
                    // 相邻标签的弧向间距在最少两个标签时为 0.5×scale；
                    // 每侧 0.25×scale 可保证命中矩形不越过可见文字间距。
                    const double padding = 0.25 * geometry.scale;
                    regions->push_back(WheelTipRegion{
                        {static_cast<float>(
                             point.x - widths[index] * 0.5 -
                             padding),
                         static_cast<float>(
                             point.y - text_height * 0.5 -
                             padding),
                         static_cast<float>(
                             widths[index] + 2.0 * padding),
                         static_cast<float>(
                             text_height + 2.0 * padding)},
                        tip});
                }
                cursor += widths[index] + gap;
            }
            placed = true;
            break;
        }
        if (!placed) {
            return LIBLIUI_RESULT_INTERNAL;
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_degree_ticks(
    const Canvas& canvas, const WheelGeometry& geometry) {
    auto ticks = Path::create();
    if (!ticks) {
        return ticks.error().code;
    }
    for (int degree = 0; degree < 360; ++degree) {
        const double theta = angle_from_lambda(static_cast<double>(degree));
        const Point outer = point_at(geometry.cx, geometry.cy,
                                     geometry.outer_radius * 0.998f, theta);
        const Point inner =
            point_at(geometry.cx, geometry.cy,
                     degree % 5 == 0 ? geometry.tick_band_inner
                                     : geometry.tick_short_inner,
                     theta);
        if (auto result = ticks->move_to(outer.x, outer.y); !result) {
            return result.error().code;
        }
        if (auto result = ticks->line_to(inner.x, inner.y); !result) {
            return result.error().code;
        }
    }
    if (auto result = libliui::core::stroke_path(
            canvas, *ticks, rgb(0xaab3c6), 0.75f * geometry.scale);
        !result) {
        return result.error().code;
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_mansion_band(
    const Canvas& canvas, const ChartViewModel& view, const Theme& theme,
    const WheelGeometry& geometry) {
    auto boundaries = Path::create();
    if (!boundaries) {
        return boundaries.error().code;
    }
    for (const double lambda : view.mansion_start_longitudes_deg) {
        const double theta = angle_from_lambda(lambda);
        const Point outer =
            point_at(geometry.cx, geometry.cy,
                     geometry.mansion_outer_radius, theta);
        const Point inner =
            point_at(geometry.cx, geometry.cy,
                     geometry.mansion_inner_radius, theta);
        if (auto result = boundaries->move_to(outer.x, outer.y); !result) {
            return result.error().code;
        }
        if (auto result = boundaries->line_to(inner.x, inner.y); !result) {
            return result.error().code;
        }
    }
    if (auto result = libliui::core::stroke_path(
            canvas, *boundaries, rgb(0x919bb0),
            0.9f * geometry.scale);
        !result) {
        return result.error().code;
    }

    auto ticks = Path::create();
    if (!ticks) {
        return ticks.error().code;
    }
    for (int degree = 0; degree < 360; ++degree) {
        const double theta = angle_from_lambda(static_cast<double>(degree));
        const bool major = degree % 5 == 0;
        const Point inner_edge =
            point_at(geometry.cx, geometry.cy,
                     geometry.mansion_inner_radius, theta);
        const Point inner_end =
            point_at(geometry.cx, geometry.cy,
                     major ? geometry.mansion_tick_inner_long
                           : geometry.mansion_tick_inner_short,
                     theta);
        if (auto result = ticks->move_to(inner_edge.x, inner_edge.y);
            !result) {
            return result.error().code;
        }
        if (auto result = ticks->line_to(inner_end.x, inner_end.y);
            !result) {
            return result.error().code;
        }
        const Point outer_edge =
            point_at(geometry.cx, geometry.cy,
                     geometry.mansion_outer_radius, theta);
        const Point outer_end =
            point_at(geometry.cx, geometry.cy,
                     major ? geometry.mansion_tick_outer_long
                           : geometry.mansion_tick_outer_short,
                     theta);
        if (auto result = ticks->move_to(outer_edge.x, outer_edge.y);
            !result) {
            return result.error().code;
        }
        if (auto result = ticks->line_to(outer_end.x, outer_end.y);
            !result) {
            return result.error().code;
        }
    }
    if (auto result = libliui::core::stroke_path(
            canvas, *ticks, rgb(0xaab3c6), 0.75f * geometry.scale);
        !result) {
        return result.error().code;
    }

    TextStyle label_style;
    if (const auto result = resolve_text_style(
            theme, TextRole::caption, ThemeColor::text_dim, label_style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    label_style.size = 10.4f * geometry.scale;

    std::vector<MansionLabel> labels;
    labels.reserve(kMansionCount);
    for (std::size_t mansion = 0; mansion < kMansionCount; ++mansion) {
        const double start =
            view.mansion_start_longitudes_deg[mansion];
        const double end =
            view.mansion_start_longitudes_deg[(mansion + 1) %
                                              kMansionCount];
        const double width = normalize_degrees(end - start);
        const double middle = angle_from_lambda(start + width * 0.5);
        const double theta_rad = middle * kPi / 180.0;
        auto text_width = canvas.measure_text(
            mansion_name(static_cast<Mansion>(mansion)), label_style);
        if (!text_width) {
            return text_width.error().code;
        }
        labels.push_back(MansionLabel{mansion, theta_rad, *text_width,
                                      geometry.mansion_label_radii[0]});
    }
    std::sort(labels.begin(), labels.end(),
              [](const MansionLabel& left, const MansionLabel& right) {
                  return left.theta_rad < right.theta_rad;
              });

    std::array<std::vector<PlacedLabel>, 2> placed;
    for (MansionLabel& label : labels) {
        bool assigned = false;
        for (std::size_t ring = 0;
             ring < geometry.mansion_label_radii.size(); ++ring) {
            const double radius = geometry.mansion_label_radii[ring];
            bool fits = true;
            for (const PlacedLabel& other : placed[ring]) {
                const double delta = std::abs(std::remainder(
                    label.theta_rad - other.theta_rad, 2.0 * kPi));
                if (delta * radius <
                    (label.width + other.width) * 0.5 +
                        2.5 * geometry.scale) {
                    fits = false;
                    break;
                }
            }
            if (fits || ring + 1 == geometry.mansion_label_radii.size()) {
                label.radius = static_cast<float>(radius);
                placed[ring].push_back(
                    PlacedLabel{label.theta_rad, label.width});
                assigned = true;
                break;
            }
        }
        if (!assigned) {
            return LIBLIUI_RESULT_INTERNAL;
        }
    }

    for (const MansionLabel& label : labels) {
        const Point point =
            point_at(geometry.cx, geometry.cy, label.radius,
                     label.theta_rad * 180.0 / kPi);
        if (const auto result = draw_centered_text(
                canvas, point.x, point.y,
                mansion_name(static_cast<Mansion>(label.index)),
                label_style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    bool all_outer = true;
    for (const MansionLabel& label : labels) {
        if (std::abs(label.radius -
                     geometry.mansion_label_radii[0]) > 0.01f) {
            all_outer = false;
            break;
        }
    }
    if (all_outer) {
        TextStyle ruler_style;
        if (const auto result = resolve_text_style(
                theme, TextRole::caption, ThemeColor::text_dim,
                ruler_style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        ruler_style.size = 8.8f * geometry.scale;
        for (const MansionLabel& label : labels) {
            const auto ruler =
                mansion_ruler(static_cast<Mansion>(label.index));
            if (!ruler) {
                continue;
            }
            const Point point =
                point_at(geometry.cx, geometry.cy,
                         geometry.mansion_label_radii[1],
                         label.theta_rad * 180.0 / kPi);
            if (const auto result = draw_centered_text(
                    canvas, point.x, point.y,
                    chart_body_name(*ruler), ruler_style);
                result != LIBLIUI_RESULT_OK) {
                return result;
            }
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_wheel_lines(
    const Canvas& canvas, const ChartViewModel& view,
    const WheelGeometry& geometry) {
    if (const auto result = draw_circles(
            canvas, geometry,
            {geometry.outer_radius, geometry.house_ring_outer,
             geometry.house_ring_inner},
            rgb(0x8791a8), 1.1f);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_circles(
            canvas, geometry,
            {geometry.mansion_outer_radius,
             geometry.mansion_inner_radius, geometry.tick_band_inner,
             geometry.center_disc_radius},
            rgb(0xbcc5d6), 0.9f);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }

    auto spokes = Path::create();
    if (!spokes) {
        return spokes.error().code;
    }
    for (std::size_t branch = 0; branch < kEarthlyBranchCount; ++branch) {
        const double theta =
            angle_from_lambda(view.palace_start_longitudes_deg[branch]);
        const Point inner = point_at(geometry.cx, geometry.cy,
                                     geometry.house_ring_outer, theta);
        const Point outer = point_at(geometry.cx, geometry.cy,
                                     geometry.mansion_inner_radius, theta);
        if (auto result = spokes->move_to(inner.x, inner.y); !result) {
            return result.error().code;
        }
        if (auto result = spokes->line_to(outer.x, outer.y); !result) {
            return result.error().code;
        }
    }
    if (auto result = libliui::core::stroke_path(
            canvas, *spokes, rgb(0xdce3ef), 0.7f * geometry.scale);
        !result) {
        return result.error().code;
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] std::string body_tip_text(const BodyRow& row) {
    std::string tip = row.name;
    if (!row.house.empty() || !row.branch.empty()) {
        tip += " · " + row.house + "·" + row.branch;
    }
    if (!row.mansion.empty()) {
        tip += " · " + row.mansion + " " + row.mansion_degree + "°";
    }
    if (!row.longitude.empty() && row.longitude != "—") {
        tip += " · 黄经 " + row.longitude;
    }
    if (!row.dignity.empty() && row.dignity != "—") {
        tip += " · 庙旺 " + row.dignity;
    }
    return tip;
}

[[nodiscard]] libliui_result draw_body_markers(
    const Canvas& canvas, const ChartViewModel& view, const Theme& theme,
    const WheelGeometry& geometry,
    std::vector<WheelTipRegion>* regions) {
    std::vector<Marker> markers;
    markers.reserve(kChartBodyCount);
    for (std::size_t index = 0; index < kChartBodyCount; ++index) {
        const BodyRow& row = view.rows[index];
        const ThemeColor color = chart_body_color(row.body);
        Marker marker;
        marker.row_index = index;
        marker.theta_rad =
            angle_from_lambda(row.wheel_longitude_deg) * kPi / 180.0;
        if (const auto result = resolve_color(theme, color, marker.color);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = resolve_text_style(
                theme, TextRole::label, color, marker.style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        marker.style.size = 13.0f * geometry.scale;
        auto width = canvas.measure_text(row.name, marker.style);
        if (!width) {
            return width.error().code;
        }
        marker.width = *width;
        markers.push_back(marker);
    }

    std::sort(markers.begin(), markers.end(),
              [](const Marker& left, const Marker& right) {
                  return left.theta_rad < right.theta_rad;
              });
    std::array<std::vector<PlacedLabel>, 3> placed;
    for (Marker& marker : markers) {
        for (std::size_t ring = 0; ring < geometry.label_radii.size();
             ++ring) {
            bool fits = true;
            for (const PlacedLabel& other : placed[ring]) {
                const double delta = std::abs(std::remainder(
                    marker.theta_rad - other.theta_rad, 2.0 * kPi));
                const double distance =
                    delta * geometry.label_radii[ring];
                if (distance <
                    (marker.width + other.width) * 0.5 +
                        4.0 * geometry.scale) {
                    fits = false;
                    break;
                }
            }
            if (fits || ring + 1 == geometry.label_radii.size()) {
                marker.label_radius = geometry.label_radii[ring];
                placed[ring].push_back(
                    PlacedLabel{marker.theta_rad, marker.width});
                break;
            }
        }
    }

    for (const Marker& marker : markers) {
        const double theta_deg = marker.theta_rad * 180.0 / kPi;
        const Point dot = point_at(geometry.cx, geometry.cy,
                                   geometry.star_dot_radius, theta_deg);
        auto path = Path::create();
        if (!path) {
            return path.error().code;
        }
        if (auto result =
                path->circle(dot.x, dot.y, 3.6f * geometry.scale);
            !result) {
            return result.error().code;
        }
        if (auto result =
                libliui::core::fill_path(canvas, *path, marker.color);
            !result) {
            return result.error().code;
        }
    }

    for (const Marker& marker : markers) {
        const double theta_deg = marker.theta_rad * 180.0 / kPi;
        const Point dot = point_at(geometry.cx, geometry.cy,
                                   geometry.star_dot_radius, theta_deg);
        const Point label_point =
            point_at(geometry.cx, geometry.cy, marker.label_radius,
                     theta_deg);
        Color leader = marker.color;
        leader.a *= 0.32f;
        auto path = Path::create();
        if (!path) {
            return path.error().code;
        }
        if (auto result = path->move_to(dot.x, dot.y); !result) {
            return result.error().code;
        }
        if (auto result = path->line_to(label_point.x, label_point.y);
            !result) {
            return result.error().code;
        }
        if (auto result = libliui::core::stroke_path(
                canvas, *path, leader, 0.8f * geometry.scale);
            !result) {
            return result.error().code;
        }
    }

    for (const Marker& marker : markers) {
        const double theta_deg = marker.theta_rad * 180.0 / kPi;
        const Point label_point =
            point_at(geometry.cx, geometry.cy, marker.label_radius,
                     theta_deg);
        if (const auto result = draw_centered_text(
                canvas, label_point.x, label_point.y,
                view.rows[marker.row_index].name, marker.style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (regions != nullptr) {
            const auto metrics = canvas.text_metrics(marker.style);
            if (!metrics) {
                return metrics.error().code;
            }
            const double text_height =
                static_cast<double>(metrics->ascent + metrics->descent);
            const double padding = 0.5 * geometry.scale;
            regions->push_back(WheelTipRegion{
                {static_cast<float>(
                     label_point.x - marker.width * 0.5 - padding),
                 static_cast<float>(
                     label_point.y - text_height * 0.5 - padding),
                 static_cast<float>(marker.width + 2.0 * padding),
                 static_cast<float>(text_height + 2.0 * padding)},
                body_tip_text(view.rows[marker.row_index])});
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_center_disc(
    const Canvas& canvas, const WheelGeometry& geometry) {
    auto disc = Path::create();
    if (!disc) {
        return disc.error().code;
    }
    if (auto result = disc->circle(geometry.cx, geometry.cy,
                                   geometry.center_disc_radius);
        !result) {
        return result.error().code;
    }
    if (auto result = libliui::core::fill_path(canvas, *disc,
                                               rgb(0xffffff));
        !result) {
        return result.error().code;
    }
    if (auto result = libliui::core::stroke_path(
            canvas, *disc, rgb(0x8791a8), 1.1f * geometry.scale);
        !result) {
        return result.error().code;
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_center_text(
    const Canvas& canvas, const ChartViewModel& view, const Theme& theme,
    const WheelGeometry& geometry) {
    TextStyle life;
    TextStyle body;
    TextStyle caption;
    if (const auto result = resolve_text_style(
            theme, TextRole::label, ThemeColor::accent, life);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = resolve_text_style(
            theme, TextRole::label, ThemeColor::text, body);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = resolve_text_style(
            theme, TextRole::caption, ThemeColor::text_dim, caption);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    life.size = 11.2f * geometry.scale;
    life.bold = true;
    body.size = 11.2f * geometry.scale;
    body.bold = true;
    caption.size = 10.2f * geometry.scale;

    if (!view.flow_age) {
        if (const auto result = draw_centered_text(
                canvas, geometry.cx,
                geometry.cy - 26.0f * geometry.scale,
                view.life_palace, life);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = draw_centered_text(
                canvas, geometry.cx,
                geometry.cy - 2.0f * geometry.scale,
                view.self_palace, body);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        return draw_centered_text(
            canvas, geometry.cx, geometry.cy + 22.0f * geometry.scale,
            view.limit_age, caption);
    }
    if (const auto result = draw_centered_text(
            canvas, geometry.cx,
            geometry.cy - 36.0f * geometry.scale, view.life_palace,
            life);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_centered_text(
            canvas, geometry.cx,
            geometry.cy - 18.0f * geometry.scale, view.self_palace,
            body);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    TextStyle limit_age_style = caption;
    limit_age_style.size = 9.2f * geometry.scale;
    std::string limit_age_text = view.limit_age;
    if (!view.flow_small_limit.empty()) {
        limit_age_text += " · " + view.flow_small_limit;
    }
    if (const auto result = draw_centered_text(
            canvas, geometry.cx, geometry.cy, limit_age_text,
            limit_age_style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    TextStyle limit_house;
    if (const auto result = resolve_text_style(
            theme, TextRole::caption, ThemeColor::text, limit_house);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    limit_house.size = 9.2f * geometry.scale;
    std::string limit_house_text = "大限";
    if (!view.flow_limit_house.empty()) {
        limit_house_text += " " + view.flow_limit_house;
    }
    if (const auto result = draw_centered_text(
            canvas, geometry.cx,
            geometry.cy + 18.0f * geometry.scale, limit_house_text,
            limit_house);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    TextStyle flow;
    if (const auto result = resolve_text_style(
            theme, TextRole::caption, ThemeColor::accent, flow);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    flow.size = 9.2f * geometry.scale;
    std::string flow_text = "流年";
    if (!view.flow_year.empty()) {
        flow_text += " " + view.flow_year;
    }
    flow_text += " · " + std::to_string(*view.flow_age) + " 岁";
    return draw_centered_text(
        canvas, geometry.cx, geometry.cy + 36.0f * geometry.scale,
        flow_text, flow);
}

[[nodiscard]] std::string limit_age_text(double age) {
    const double rounded = std::round(age);
    if (std::abs(age - rounded) < 1e-9) {
        return std::to_string(static_cast<long long>(rounded));
    }
    std::ostringstream out;
    out << std::fixed << std::setprecision(1) << age;
    return out.str();
}

[[nodiscard]] std::optional<int> limit_year_for_age(
    const ChartViewModel& view, double age) {
    if (!view.birth_year || !std::isfinite(age)) {
        return std::nullopt;
    }
    const int age_cell =
        static_cast<int>(std::floor(age + 1e-9));
    if (age_cell < 1) {
        return std::nullopt;
    }
    return *view.birth_year + age_cell - 1;
}

[[nodiscard]] std::string limit_year_range_text(
    const ChartViewModel& view, double start_age, double end_age) {
    if (!view.birth_year) {
        return {};
    }
    const int first_age = std::max(
        1, static_cast<int>(std::floor(start_age + 1e-9)));
    const int last_age = std::max(
        first_age,
        static_cast<int>(std::ceil(end_age - 1e-9)) - 1);
    const int first_year = *view.birth_year + first_age - 1;
    const int last_year = *view.birth_year + last_age - 1;
    if (last_year <= first_year) {
        return std::to_string(first_year) + " 年";
    }
    return std::to_string(first_year) + "–" +
           std::to_string(last_year) + " 年";
}

[[nodiscard]] std::string year_pillar_for_age(
    const ChartViewModel& view, int age) {
    if (!view.rule_year_cycle || age < 1) {
        return {};
    }
    const int index =
        (*view.rule_year_cycle + age - 1) % 60;
    std::string text{heavenly_stem_name(
        static_cast<HeavenlyStem>(index % 10))};
    text += branch_name(
        static_cast<EarthlyBranch>(index % 12));
    return text;
}

[[nodiscard]] std::string small_limit_for_age(
    const ChartViewModel& view, int age) {
    if (const auto palace =
            small_limit_palace(view.chart.life.palace, age)) {
        return "小限 " + std::string{branch_name(*palace)};
    }
    return {};
}

[[nodiscard]] std::string fixed_degrees(double value) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(2) << value;
    return out.str();
}

}  // namespace

std::string_view zodiac_label_for_branch(EarthlyBranch branch) noexcept {
    const std::size_t index = static_cast<std::size_t>(branch);
    if (index >= kEarthlyBranchCount) {
        return {};
    }
    constexpr std::array<western::ZodiacSign, kEarthlyBranchCount> kSigns = {
        western::ZodiacSign::Aquarius,   western::ZodiacSign::Capricorn,
        western::ZodiacSign::Sagittarius, western::ZodiacSign::Scorpio,
        western::ZodiacSign::Libra,      western::ZodiacSign::Virgo,
        western::ZodiacSign::Leo,        western::ZodiacSign::Cancer,
        western::ZodiacSign::Gemini,     western::ZodiacSign::Taurus,
        western::ZodiacSign::Aries,      western::ZodiacSign::Pisces,
    };
    return western::zodiac_sign_name(kSigns[index]);
}

std::optional<int> limit_highlight_age(const ChartViewModel& view) {
    if (view.flow_age) {
        return view.flow_age;
    }
    if (!view.current_age) {
        return std::nullopt;
    }
    const auto ranges = limit_ranges(view.chart.limit);
    if (!ranges) {
        return std::nullopt;
    }
    const double age = static_cast<double>(*view.current_age);
    for (const auto& range : *ranges) {
        if (age >= range.start_age && age < range.end_age) {
            return view.current_age;
        }
    }
    return std::nullopt;
}

std::expected<double, std::string>
limit_ring_age_angle(const ChartViewModel& view, double age) {
    if (!std::isfinite(age)) {
        return std::unexpected("limit ring age must be finite");
    }
    const auto ranges = limit_ranges(view.chart.limit);
    if (!ranges) {
        return std::unexpected(ranges.error());
    }
    const double first_age = ranges->front().start_age;
    const double final_age = ranges->back().end_age;
    if (age < first_age - 1e-9 || age > final_age + 1e-9) {
        return std::unexpected("limit ring age out of range");
    }
    double angle = 0.0;
    for (std::size_t index = 0; index < ranges->size(); ++index) {
        const auto& range = ranges->at(index);
        const auto branch =
            branch_of_house(range.house, view.chart.life.palace);
        if (!branch) {
            return std::unexpected("limit ring house: " + branch.error());
        }
        const auto previous_house =
            ranges->at((index + ranges->size() - 1) % ranges->size()).house;
        const auto previous_branch =
            branch_of_house(previous_house, view.chart.life.palace);
        if (!previous_branch) {
            return std::unexpected("limit ring previous house: " +
                                   previous_branch.error());
        }
        const double start = angle_from_lambda(
            view.palace_start_longitudes_deg[static_cast<std::size_t>(
                *previous_branch)]);
        const double end = angle_from_lambda(
            view.palace_start_longitudes_deg[static_cast<std::size_t>(
                *branch)]);
        const double width = normalize_degrees(end - start);
        if (index == 0) {
            angle = start;
        }
        if (age <= range.end_age + 1e-9) {
            const double span = range.end_age - range.start_age;
            if (!(span > 0.0)) {
                return std::unexpected("limit ring age span must be positive");
            }
            const double fraction =
                std::clamp((age - range.start_age) / span, 0.0, 1.0);
            return angle + fraction * width;
        }
        angle += width;
    }
    return std::unexpected("limit ring age out of range");
}

libliui_result draw_chart_wheel_at(const Canvas& canvas,
                                   const ChartViewModel& view,
                                   const Theme& theme, float cx, float cy,
                                   float outer_radius, float scale,
                                   std::vector<WheelTipRegion>*
                                       shensha_regions) {
    if (outer_radius <= 0.0f) {
        return LIBLIUI_RESULT_OK;
    }
    const WheelGeometry geometry =
        geometry_for(cx, cy, outer_radius, scale,
                     view.flow_age.has_value());
    if (const auto result =
            draw_wheel_background(canvas, view, geometry);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result =
            draw_wheel_lines(canvas, view, geometry);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_house_ring(canvas, view, theme, geometry);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_limit_age_ring(
            canvas, view, theme, geometry);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_shensha_ring(
            canvas, view, theme, geometry, shensha_regions);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_star_pattern_ring(
            canvas, view, theme, geometry);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_flow_shensha_ring(
            canvas, view, theme, geometry, shensha_regions);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_center_disc(canvas, geometry);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_mansion_band(canvas, view, theme, geometry);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result =
            draw_degree_ticks(canvas, geometry);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result =
            draw_body_markers(canvas, view, theme, geometry,
                              shensha_regions);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    return draw_center_text(canvas, view, theme, geometry);
}

std::optional<std::string> wheel_body_tip_at(
    const ChartViewModel& view, float cx, float cy, float radius,
    float scale, float x, float y) {
    if (!(radius > 0.0f) || !(scale > 0.0f) ||
        !std::isfinite(cx) || !std::isfinite(cy) ||
        !std::isfinite(x) || !std::isfinite(y)) {
        return std::nullopt;
    }
    const float dot_radius = radius * 0.62f;
    const float hit_radius =
        std::max(8.0f / scale, radius * 0.02f);
    int best_index = -1;
    float best_distance = hit_radius;
    for (std::size_t index = 0; index < view.rows.size(); ++index) {
        const BodyRow& row = view.rows[index];
        if (!std::isfinite(row.wheel_longitude_deg)) {
            continue;
        }
        const double theta_deg =
            angle_from_lambda(row.wheel_longitude_deg);
        const Point dot =
            point_at(cx, cy, dot_radius, theta_deg);
        const float dx = x - dot.x;
        const float dy = y - dot.y;
        const float distance = std::sqrt(dx * dx + dy * dy);
        if (distance <= best_distance) {
            best_distance = distance;
            best_index = static_cast<int>(index);
        }
    }
    if (best_index < 0) {
        return std::nullopt;
    }
    return body_tip_text(
        view.rows[static_cast<std::size_t>(best_index)]);
}

std::optional<std::string> wheel_star_pattern_tip_at(
    const ChartViewModel& view, float cx, float cy, float radius,
    float scale, float x, float y) {
    if (!(radius > 0.0f) || !(scale > 0.0f) ||
        !std::isfinite(cx) || !std::isfinite(cy) ||
        !std::isfinite(x) || !std::isfinite(y) ||
        view.star_pattern_names.empty()) {
        return std::nullopt;
    }
    const WheelGeometry geometry =
        geometry_for(cx, cy, radius, scale,
                     view.flow_age.has_value());
    const double dx = static_cast<double>(x) - cx;
    const double dy = static_cast<double>(y) - cy;
    const double distance = std::hypot(dx, dy);
    if (!(distance >= geometry.shensha_outer_radius) ||
        !(distance <= geometry.flow_shensha_inner_radius) ||
        distance == 0.0) {
        return std::nullopt;
    }
    double theta_deg =
        std::atan2(dx, -dy) * 180.0 / kPi;
    if (theta_deg < 0.0) {
        theta_deg += 360.0;
    }
    const std::size_t count = view.star_pattern_names.size();
    const double step = 360.0 / static_cast<double>(count);
    const std::size_t index =
        static_cast<std::size_t>(
            std::llround(theta_deg / step)) %
        count;
    std::string tip = "星格";
    if (index < view.star_pattern_natures.size()) {
        tip += " · ";
        tip += star_pattern_nature_name(
            view.star_pattern_natures[index]);
    }
    tip += " · " + view.star_pattern_names[index];
    if (index < view.star_pattern_rules.size() &&
        !view.star_pattern_rules[index].empty()) {
        tip += " · " + view.star_pattern_rules[index];
    }
    return tip;
}

std::optional<std::string> wheel_limit_tip_at(
    const ChartViewModel& view, float cx, float cy, float radius,
    float scale, float x, float y) {
    if (!(radius > 0.0f) || !(scale > 0.0f) ||
        !std::isfinite(cx) || !std::isfinite(cy) ||
        !std::isfinite(x) || !std::isfinite(y)) {
        return std::nullopt;
    }
    const WheelGeometry geometry =
        geometry_for(cx, cy, radius, scale,
                     view.flow_age.has_value());
    const float hit_radius =
        std::max(8.0f / scale, radius * 0.02f);
    const auto ranges = limit_ranges(view.chart.limit);
    if (!ranges) {
        return std::nullopt;
    }
    int best_branch = -1;
    float best_distance = hit_radius;
    for (std::size_t branch = 0; branch < kEarthlyBranchCount;
         ++branch) {
        const double start_lambda =
            view.palace_start_longitudes_deg[branch];
        const double end_lambda =
            view.palace_start_longitudes_deg[
                (branch + kEarthlyBranchCount - 1) %
                kEarthlyBranchCount];
        const double width =
            normalize_degrees(end_lambda - start_lambda);
        const double middle =
            angle_from_lambda(start_lambda + width * 0.5);
        const Point label = point_at(
            cx, cy, geometry.limit_ring_label_radius, middle);
        const float dx = x - label.x;
        const float dy = y - label.y;
        const float distance = std::sqrt(dx * dx + dy * dy);
        if (distance <= best_distance) {
            best_distance = distance;
            best_branch = static_cast<int>(branch);
        }
    }
    if (best_branch < 0) {
        return std::nullopt;
    }
    const auto house = house_of(
        static_cast<EarthlyBranch>(best_branch),
        view.chart.life.palace);
    if (!house) {
        return std::nullopt;
    }
    for (const LimitRange& range : *ranges) {
        if (range.house != *house) {
            continue;
        }
        std::string tip = "大限 · ";
        tip += house_name(*house);
        tip += " · " + limit_age_text(range.start_age) + "–" +
               limit_age_text(range.end_age) + " 岁";
        const std::string years =
            limit_year_range_text(view, range.start_age, range.end_age);
        if (!years.empty()) {
            tip += " · " + years;
        }
        return tip;
    }
    return std::nullopt;
}

std::optional<std::string> wheel_mansion_tip_at(
    const ChartViewModel& view, float cx, float cy, float radius,
    float scale, float x, float y) {
    if (!(radius > 0.0f) || !(scale > 0.0f) ||
        !std::isfinite(cx) || !std::isfinite(cy) ||
        !std::isfinite(x) || !std::isfinite(y)) {
        return std::nullopt;
    }
    const WheelGeometry geometry =
        geometry_for(cx, cy, radius, scale,
                     view.flow_age.has_value());
    const double dx = static_cast<double>(x) - cx;
    const double dy = static_cast<double>(y) - cy;
    const double distance = std::hypot(dx, dy);
    if (!(distance >= geometry.mansion_inner_radius) ||
        !(distance <= geometry.mansion_outer_radius) ||
        distance == 0.0) {
        return std::nullopt;
    }
    double theta_deg = std::atan2(dx, -dy) * 180.0 / kPi;
    if (theta_deg < 0.0) {
        theta_deg += 360.0;
    }
    const double lambda = normalize_degrees(270.0 - theta_deg);
    for (std::size_t index = 0; index < kMansionCount; ++index) {
        const double start =
            view.mansion_start_longitudes_deg[index];
        const double end =
            view.mansion_start_longitudes_deg[
                (index + 1) % kMansionCount];
        const double width = normalize_degrees(end - start);
        if (width <= 0.0) {
            continue;
        }
        if (normalize_degrees(lambda - start) > width + 1e-9) {
            continue;
        }
        const auto mansion = static_cast<Mansion>(index);
        std::string tip =
            "二十八宿 · " + std::string{mansion_name(mansion)};
        if (const auto ruler = mansion_ruler(mansion)) {
            tip += " · 度主 " + std::string{chart_body_name(*ruler)};
        }
        tip += " · 宿界 " +
               fixed_degrees(normalize_degrees(start)) + "°–" +
               fixed_degrees(normalize_degrees(start + width)) +
               "°";
        return tip;
    }
    return std::nullopt;
}

std::optional<std::string> wheel_house_ring_tip_at(
    const ChartViewModel& view, float cx, float cy, float radius,
    float scale, float x, float y) {
    if (!(radius > 0.0f) || !(scale > 0.0f) ||
        !std::isfinite(cx) || !std::isfinite(cy) ||
        !std::isfinite(x) || !std::isfinite(y)) {
        return std::nullopt;
    }
    const WheelGeometry geometry =
        geometry_for(cx, cy, radius, scale,
                     view.flow_age.has_value());
    const double dx = static_cast<double>(x) - cx;
    const double dy = static_cast<double>(y) - cy;
    const double distance = std::hypot(dx, dy);
    if (!(distance >= geometry.house_ring_inner) ||
        !(distance <= geometry.house_ring_outer) ||
        distance == 0.0) {
        return std::nullopt;
    }
    double theta_deg = std::atan2(dx, -dy) * 180.0 / kPi;
    if (theta_deg < 0.0) {
        theta_deg += 360.0;
    }
    const double lambda = normalize_degrees(270.0 - theta_deg);
    for (std::size_t index = 0; index < kEarthlyBranchCount;
         ++index) {
        const double start =
            view.palace_start_longitudes_deg[index];
        const double end =
            view.palace_start_longitudes_deg[
                (index + kEarthlyBranchCount - 1) %
                kEarthlyBranchCount];
        const double width = normalize_degrees(end - start);
        if (width <= 0.0) {
            continue;
        }
        if (normalize_degrees(lambda - start) > width + 1e-9) {
            continue;
        }
        const auto branch = static_cast<EarthlyBranch>(index);
        const auto ruler = branch_ruler(branch);
        if (!ruler) {
            return std::nullopt;
        }
        const std::string branch_text{branch_name(branch)};
        const double branch_threshold =
            0.5 * (geometry.branch_label_radius +
                   geometry.zodiac_label_radius);
        const double zodiac_threshold =
            0.5 * (geometry.zodiac_label_radius +
                   geometry.house_label_radius);
        if (distance < branch_threshold) {
            return "宫支 · " + branch_text + " · 宫主 " +
                   std::string{chart_body_name(*ruler)} + " · 卦 " +
                   std::string{branch_trigram(branch)};
        }
        if (distance < zodiac_threshold) {
            return "星座 · " +
                   std::string{zodiac_label_for_branch(branch)} +
                   " · 宫支 " + branch_text;
        }
        const auto house =
            house_of(branch, view.chart.life.palace);
        if (!house) {
            return std::nullopt;
        }
        return "宫位 · " + std::string{house_name(*house)} +
               " · 宫支 " + branch_text + " · 宫主 " +
               std::string{chart_body_name(*ruler)};
    }
    return std::nullopt;
}

std::optional<std::string> wheel_center_tip_at(
    const ChartViewModel& view, float cx, float cy, float radius,
    float scale, float x, float y) {
    if (!(radius > 0.0f) || !(scale > 0.0f) ||
        !std::isfinite(cx) || !std::isfinite(cy) ||
        !std::isfinite(x) || !std::isfinite(y)) {
        return std::nullopt;
    }
    const WheelGeometry geometry =
        geometry_for(cx, cy, radius, scale,
                     view.flow_age.has_value());
    const double dx = static_cast<double>(x) - cx;
    const double dy = static_cast<double>(y) - cy;
    if (std::hypot(dx, dy) > geometry.center_disc_radius) {
        return std::nullopt;
    }
    std::string tip = "中心 · " + view.life_palace + " · " +
                      view.self_palace + " · " + view.limit_age;
    if (view.flow_age.has_value()) {
        if (!view.flow_child_limit.empty()) {
            tip += " · " + view.flow_child_limit;
        }
        if (!view.flow_small_limit.empty()) {
            tip += " · " + view.flow_small_limit;
        }
        if (!view.flow_month_limit.empty()) {
            tip += " · " + view.flow_month_limit;
        }
        if (!view.flow_fly_limit.empty()) {
            tip += " · " + view.flow_fly_limit;
        }
        if (!view.flow_limit_house.empty()) {
            tip += " · 大限 " + view.flow_limit_house;
        }
        if (!view.flow_year.empty()) {
            tip += " · 流年 " + view.flow_year;
        }
        tip += " · " + std::to_string(*view.flow_age) + " 岁";
    }
    if (!view.birth_civil_text.empty()) {
        tip += " · UT1 " + view.birth_civil_text;
    }
    if (!view.birth_lunar_text.empty()) {
        tip += " · " + view.birth_lunar_text;
    }
    const bool has_current_info =
        !view.current_year_pillar.empty() || view.current_age.has_value() ||
        !view.current_lunar_month_day_text.empty();
    const bool same_flow_current =
        view.current_age && view.flow_age &&
        *view.current_age == *view.flow_age;
    if (has_current_info && !same_flow_current) {
        std::string current_block = "当前";
        if (!view.current_year_pillar.empty()) {
            current_block += " " + view.current_year_pillar + "年";
        }
        if (view.current_age.has_value()) {
            current_block += " · " +
                             std::to_string(*view.current_age) + " 岁";
        }
        if (!view.current_lunar_month_day_text.empty()) {
            current_block += " · 农历" +
                             view.current_lunar_month_day_text;
        }
        tip += " · " + current_block;
        const std::string current_limits = current_limits_line(view);
        if (!current_limits.empty()) {
            tip += " · " + current_limits;
        }
    }
    return tip;
}

namespace {

[[nodiscard]] std::optional<double> limit_ring_age_at_angle(
    const ChartViewModel& view, double theta) {
    const auto ranges = limit_ranges(view.chart.limit);
    if (!ranges) {
        return std::nullopt;
    }
    for (std::size_t index = 0; index < ranges->size(); ++index) {
        const auto& range = ranges->at(index);
        const auto branch =
            branch_of_house(range.house, view.chart.life.palace);
        const auto previous_house =
            ranges->at((index + ranges->size() - 1) % ranges->size())
                .house;
        const auto previous_branch = branch_of_house(
            previous_house, view.chart.life.palace);
        if (!branch || !previous_branch) {
            return std::nullopt;
        }
        const double start = angle_from_lambda(
            view.palace_start_longitudes_deg[static_cast<std::size_t>(
                *previous_branch)]);
        const double end = angle_from_lambda(
            view.palace_start_longitudes_deg[static_cast<std::size_t>(
                *branch)]);
        const double width = normalize_degrees(end - start);
        if (!(width > 0.0)) {
            continue;
        }
        const double offset = normalize_degrees(theta - start);
        if (offset <= width + 1e-9 ||
            index + 1 == ranges->size()) {
            const double fraction =
                std::clamp(offset / width, 0.0, 1.0);
            return range.start_age +
                   fraction * (range.end_age - range.start_age);
        }
    }
    return std::nullopt;
}

[[nodiscard]] std::string limit_mansion_text(
    const ChartViewModel& view, double lambda) {
    for (std::size_t index = 0; index < kMansionCount; ++index) {
        const double start = normalize_degrees(
            view.mansion_start_longitudes_deg[index]);
        const double end = normalize_degrees(
            view.mansion_start_longitudes_deg[
                (index + 1) % kMansionCount]);
        const double width = normalize_degrees(end - start);
        if (!(width > 0.0)) {
            continue;
        }
        const double offset = normalize_degrees(lambda - start);
        if (offset > width + 1e-9) {
            continue;
        }
        const auto mansion = static_cast<Mansion>(index);
        const auto ruler = mansion_ruler(mansion);
        if (!ruler) {
            return {};
        }
        return std::string{mansion_name(mansion)} +
               std::string{chart_body_name(*ruler)} + " " +
               fixed_degrees(offset) + "°";
    }
    return {};
}

}  // namespace

std::optional<std::string> wheel_limit_year_tip_at(
    const ChartViewModel& view, float cx, float cy, float radius,
    float scale, float x, float y) {
    if (!(radius > 0.0f) || !(scale > 0.0f) ||
        !std::isfinite(cx) || !std::isfinite(cy) ||
        !std::isfinite(x) || !std::isfinite(y)) {
        return std::nullopt;
    }
    const WheelGeometry geometry =
        geometry_for(cx, cy, radius, scale,
                     view.flow_age.has_value());
    const double dx = static_cast<double>(x) - cx;
    const double dy = static_cast<double>(y) - cy;
    const double distance = std::hypot(dx, dy);
    if (!(distance >= geometry.limit_ring_inner) ||
        !(distance <= geometry.limit_ring_outer)) {
        return std::nullopt;
    }
    double theta = std::atan2(dx, -dy) * 180.0 / kPi;
    if (theta < 0.0) {
        theta += 360.0;
    }
    const auto age = limit_ring_age_at_angle(view, theta);
    if (!age) {
        return std::nullopt;
    }
    const auto ranges = limit_ranges(view.chart.limit);
    if (!ranges) {
        return std::nullopt;
    }
    const double first_age = ranges->front().start_age;
    const double final_age = ranges->back().end_age;
    if (*age < first_age - 1e-9 || *age > final_age + 1e-9) {
        return std::nullopt;
    }
    double year_age = std::floor(*age + 1e-9);
    if (year_age < first_age) {
        year_age = first_age;
    }
    if (year_age >= final_age - 1e-9) {
        year_age = std::floor(final_age - 1e-9);
    }
    if (year_age < first_age) {
        return std::nullopt;
    }
    const double year_end = std::min(year_age + 1.0, final_age);
    const auto start_theta = limit_ring_age_angle(view, year_age);
    const auto end_theta = limit_ring_age_angle(view, year_end);
    if (!start_theta || !end_theta) {
        return std::nullopt;
    }
    const std::string start_text = limit_mansion_text(
        view, normalize_degrees(270.0 - *start_theta));
    const std::string end_text = limit_mansion_text(
        view, normalize_degrees(270.0 - *end_theta));
    if (start_text.empty() || end_text.empty()) {
        return std::nullopt;
    }
    std::string house;
    for (const auto& range : *ranges) {
        if (year_age >= range.start_age - 1e-9 &&
            year_age < range.end_age - 1e-9) {
            house = house_name(range.house);
            break;
        }
    }
    if (house.empty()) {
        house = house_name(ranges->back().house);
    }
    std::string tip = "行限 · " + house + " · " +
                      std::to_string(static_cast<int>(year_age)) +
                      " 岁";
    if (const auto year = limit_year_for_age(view, year_age)) {
        tip += " · " + std::to_string(*year) + " 年";
    }
    const std::string year_pillar =
        year_pillar_for_age(view, static_cast<int>(year_age));
    if (!year_pillar.empty()) {
        tip += " · " + year_pillar;
    }
    const std::string child =
        child_limit_text(view, static_cast<int>(year_age));
    if (!child.empty()) {
        tip += " · " + child;
    }
    const std::string small =
        small_limit_for_age(view, static_cast<int>(year_age));
    if (!small.empty()) {
        tip += " · " + small;
    }
    const std::string fly =
        fly_limit_text(view, static_cast<int>(year_age));
    if (!fly.empty()) {
        tip += " · " + fly;
    }
    tip += " · " + start_text + "–" + end_text;
    return tip;
}

}  // namespace qizheng::app
