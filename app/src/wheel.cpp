#include "wheel.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <string_view>
#include <vector>

#include "libliui/core/canvas.hpp"
#include "libliui/core/path.hpp"
#include "libliui/ui/canvas.hpp"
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

struct WheelGeometry {
    float cx = 0.0f;
    float cy = 0.0f;
    float outer_radius = 0.0f;
    float inner_radius = 0.0f;
    float branch_label_radius = 0.0f;
    float house_label_radius = 0.0f;
    float tick_outer_radius = 0.0f;
    float tick_inner_radius = 0.0f;
    float body_dot_radius = 0.0f;
    std::array<float, 3> label_radii{};
    float center_disc_radius = 0.0f;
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
    double label_radius = 0.0;
};

struct PlacedLabel {
    double theta_rad = 0.0;
    double width = 0.0;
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

[[nodiscard]] WheelGeometry geometry_for(
    const libliui::xun::SolvedNode& node) noexcept {
    WheelGeometry geometry;
    geometry.cx = node.content.x + node.content.width * 0.5f;
    geometry.cy = node.content.y + node.content.height * 0.5f;
    geometry.outer_radius =
        std::min(node.content.width, node.content.height) * 0.5f - 18.0f;
    const float thickness = geometry.outer_radius * 0.255f;
    geometry.inner_radius = geometry.outer_radius - thickness;
    geometry.branch_label_radius =
        geometry.outer_radius - thickness * 0.30f;
    geometry.house_label_radius =
        geometry.outer_radius - thickness * 0.67f;
    geometry.tick_outer_radius = geometry.inner_radius - 2.0f;
    geometry.tick_inner_radius = geometry.inner_radius - 14.0f;
    geometry.body_dot_radius = geometry.inner_radius - 24.0f;
    geometry.label_radii = {
        geometry.inner_radius - 48.0f,
        geometry.inner_radius - 80.0f,
        geometry.inner_radius - 112.0f,
    };
    geometry.center_disc_radius = geometry.inner_radius * 0.34f;
    return geometry;
}

[[nodiscard]] libliui_result draw_palace_ring(
    const Canvas& canvas, const ChartViewModel& view, const Theme& theme,
    const WheelGeometry& geometry) {
    Color even;
    Color odd;
    Color border;
    if (const auto result =
            resolve_color(theme, ThemeColor::surface, even);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result =
            resolve_color(theme, ThemeColor::elevated, odd);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result =
            resolve_color(theme, ThemeColor::border, border);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }

    const float thickness =
        geometry.outer_radius - geometry.inner_radius;
    for (int branch = 0; branch < static_cast<int>(kEarthlyBranchCount);
         ++branch) {
        const double start_lambda =
            view.palace_start_longitudes_deg[static_cast<std::size_t>(
                branch)];
        const double end_lambda =
            view.palace_start_longitudes_deg[static_cast<std::size_t>(
                (branch + 11) % 12)];
        const double width = normalize_degrees(end_lambda - start_lambda);
        const double end_theta = angle_from_lambda(end_lambda);
        auto arc = canvas.draw_arc(
            {geometry.cx - geometry.outer_radius,
             geometry.cy - geometry.outer_radius,
             geometry.outer_radius * 2.0f,
             geometry.outer_radius * 2.0f},
            thickness, static_cast<float>(end_theta * kPi / 180.0),
            static_cast<float>(width * kPi / 180.0),
            branch % 2 == 0 ? even : odd);
        if (!arc) {
            return arc.error().code;
        }
    }

    auto circles = Path::create();
    if (!circles) {
        return circles.error().code;
    }
    if (auto result =
            circles->circle(geometry.cx, geometry.cy,
                            geometry.outer_radius);
        !result) {
        return result.error().code;
    }
    if (auto result =
            circles->circle(geometry.cx, geometry.cy,
                            geometry.inner_radius);
        !result) {
        return result.error().code;
    }
    if (auto result =
            libliui::core::stroke_path(canvas, *circles, border, 1.2f);
        !result) {
        return result.error().code;
    }

    auto spokes = Path::create();
    if (!spokes) {
        return spokes.error().code;
    }
    for (std::size_t branch = 0; branch < kEarthlyBranchCount; ++branch) {
        const double theta =
            angle_from_lambda(view.palace_start_longitudes_deg[branch]);
        const Point inner = point_at(geometry.cx, geometry.cy,
                                     geometry.inner_radius, theta);
        const Point outer = point_at(geometry.cx, geometry.cy,
                                     geometry.outer_radius, theta);
        if (auto result = spokes->move_to(inner.x, inner.y); !result) {
            return result.error().code;
        }
        if (auto result = spokes->line_to(outer.x, outer.y); !result) {
            return result.error().code;
        }
    }
    if (auto result =
            libliui::core::stroke_path(canvas, *spokes, border, 1.0f);
        !result) {
        return result.error().code;
    }

    TextStyle branch_style;
    TextStyle house_style;
    TextStyle life_style;
    if (const auto result = resolve_text_style(
            theme, TextRole::heading, ThemeColor::text, branch_style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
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

    for (std::size_t branch = 0; branch < kEarthlyBranchCount; ++branch) {
        const double start_lambda =
            view.palace_start_longitudes_deg[branch];
        const double end_lambda =
            view.palace_start_longitudes_deg[(branch + 11) % 12];
        const double width = normalize_degrees(end_lambda - start_lambda);
        const double middle = angle_from_lambda(start_lambda + width * 0.5);

        const Point branch_point =
            point_at(geometry.cx, geometry.cy,
                     geometry.branch_label_radius, middle);
        if (const auto result = draw_centered_text(
                canvas, branch_point.x, branch_point.y,
                branch_name(static_cast<EarthlyBranch>(branch)),
                branch_style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }

        const auto house = house_of(
            static_cast<EarthlyBranch>(branch), view.chart.life.palace);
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

[[nodiscard]] libliui_result draw_mansion_ticks(
    const Canvas& canvas, const ChartViewModel& view, const Theme& theme,
    const WheelGeometry& geometry) {
    Color tick_color;
    if (const auto result =
            resolve_color(theme, ThemeColor::line, tick_color);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    auto ticks = Path::create();
    if (!ticks) {
        return ticks.error().code;
    }
    for (const double lambda : view.mansion_start_longitudes_deg) {
        const double theta = angle_from_lambda(lambda);
        const Point outer = point_at(geometry.cx, geometry.cy,
                                     geometry.tick_outer_radius, theta);
        const Point inner = point_at(geometry.cx, geometry.cy,
                                     geometry.tick_inner_radius, theta);
        if (auto result = ticks->move_to(outer.x, outer.y); !result) {
            return result.error().code;
        }
        if (auto result = ticks->line_to(inner.x, inner.y); !result) {
            return result.error().code;
        }
    }
    if (auto result =
            libliui::core::stroke_path(canvas, *ticks, tick_color, 1.0f);
        !result) {
        return result.error().code;
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_center_disc(
    const Canvas& canvas, const Theme& theme,
    const WheelGeometry& geometry) {
    Color background;
    Color border;
    if (const auto result =
            resolve_color(theme, ThemeColor::bg, background);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result =
            resolve_color(theme, ThemeColor::border, border);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    auto disc = Path::create();
    if (!disc) {
        return disc.error().code;
    }
    if (auto result = disc->circle(geometry.cx, geometry.cy,
                                   geometry.center_disc_radius);
        !result) {
        return result.error().code;
    }
    if (auto result =
            libliui::core::fill_path(canvas, *disc, background);
        !result) {
        return result.error().code;
    }
    if (auto result = libliui::core::stroke_path(canvas, *disc, border,
                                                 1.0f);
        !result) {
        return result.error().code;
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_body_markers(
    const Canvas& canvas, const ChartViewModel& view, const Theme& theme,
    const WheelGeometry& geometry) {
    if (const auto result = draw_center_disc(canvas, theme, geometry);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }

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
                theme, TextRole::body, color, marker.style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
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
                const double delta = std::abs(
                    std::remainder(marker.theta_rad - other.theta_rad,
                                   2.0 * kPi));
                const double distance =
                    delta * geometry.label_radii[ring];
                if (distance < (marker.width + other.width) * 0.5 + 6.0) {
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
        const Point dot =
            point_at(geometry.cx, geometry.cy,
                     geometry.body_dot_radius, theta_deg);
        auto path = Path::create();
        if (!path) {
            return path.error().code;
        }
        if (auto result = path->circle(dot.x, dot.y, 4.0f); !result) {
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
        const Point dot =
            point_at(geometry.cx, geometry.cy,
                     geometry.body_dot_radius, theta_deg);
        const Point label_point =
            point_at(geometry.cx, geometry.cy,
                     static_cast<float>(marker.label_radius), theta_deg);
        Color leader = marker.color;
        leader.a *= 0.35f;
        auto path = Path::create();
        if (!path) {
            return path.error().code;
        }
        if (auto result = path->move_to(dot.x, dot.y); !result) {
            return result.error().code;
        }
        if (auto result =
                path->line_to(label_point.x, label_point.y);
            !result) {
            return result.error().code;
        }
        if (auto result =
                libliui::core::stroke_path(canvas, *path, leader, 1.0f);
            !result) {
            return result.error().code;
        }
    }

    for (const Marker& marker : markers) {
        const double theta_deg = marker.theta_rad * 180.0 / kPi;
        const Point label_point =
            point_at(geometry.cx, geometry.cy,
                     static_cast<float>(marker.label_radius), theta_deg);
        if (const auto result = draw_centered_text(
                canvas, label_point.x, label_point.y,
                view.rows[marker.row_index].name, marker.style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_center_text(
    const Canvas& canvas, const ChartViewModel& view, const Theme& theme,
    const WheelGeometry& geometry) {
    TextStyle heading;
    TextStyle caption;
    if (const auto result = resolve_text_style(
            theme, TextRole::heading, ThemeColor::text, heading);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = resolve_text_style(
            theme, TextRole::caption, ThemeColor::text_dim, caption);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_centered_text(
            canvas, geometry.cx, geometry.cy - 46.0f,
            view.life_palace, heading);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_centered_text(
            canvas, geometry.cx, geometry.cy - 27.0f,
            view.life_degree, caption);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_centered_text(
            canvas, geometry.cx, geometry.cy - 3.0f,
            view.self_palace, heading);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_centered_text(
            canvas, geometry.cx, geometry.cy + 16.0f,
            view.self_degree, caption);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    return draw_centered_text(canvas, geometry.cx, geometry.cy + 39.0f,
                              view.limit_age, caption);
}

}  // namespace

libliui_result draw_chart_wheel(libliui_core_canvas* target,
                                const libliui::xun::SolvedNode& node,
                                const ChartViewModel& view,
                                const libliui::ui::Theme& theme) {
    const Canvas canvas = Canvas::from_native(target);
    const WheelGeometry geometry = geometry_for(node);
    if (const auto result =
            draw_palace_ring(canvas, view, theme, geometry);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result =
            draw_mansion_ticks(canvas, view, theme, geometry);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result =
            draw_body_markers(canvas, view, theme, geometry);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    return draw_center_text(canvas, view, theme, geometry);
}

bool register_chart_leaves(libliui::xun::DrawResources& resources,
                           const ChartViewModel& view,
                           const libliui::ui::Theme& theme) {
    if (!resources.leaves.add(
            "qizheng.wheel",
            [&view, &theme](libliui_core_canvas* target,
                            const libliui::xun::SolvedNode& node)
                -> libliui_result {
                return draw_chart_wheel(target, node, view, theme);
            })) {
        return false;
    }
    for (std::size_t index = 0; index < kChartBodyCount; ++index) {
        auto color = theme.color(chart_body_color(
            static_cast<ChartBody>(index)));
        if (!color) {
            return false;
        }
        const std::string name =
            "qizheng.dot." + std::to_string(index);
        if (!resources.leaves.add(
                name,
                [paint = *color](libliui_core_canvas* target,
                                 const libliui::xun::SolvedNode& node)
                    -> libliui_result {
                    if (node.box.width <= 0.0f ||
                        node.box.height <= 0.0f) {
                        return LIBLIUI_RESULT_OK;
                    }
                    const Canvas canvas = Canvas::from_native(target);
                    auto path = Path::create();
                    if (!path) {
                        return path.error().code;
                    }
                    const float radius =
                        std::min(node.box.width, node.box.height) * 0.5f;
                    if (auto result = path->circle(
                            node.box.x + node.box.width * 0.5f,
                            node.box.y + node.box.height * 0.5f,
                            radius);
                        !result) {
                        return result.error().code;
                    }
                    if (auto result = libliui::core::fill_path(
                            canvas, *path, paint);
                        !result) {
                        return result.error().code;
                    }
                    return LIBLIUI_RESULT_OK;
                })) {
            return false;
        }
    }
    return true;
}

}  // namespace qizheng::app
