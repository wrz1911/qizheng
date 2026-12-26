#include "western_page.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <numbers>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "libliui/core/path.hpp"
#include "libliui/ui/canvas.hpp"
#include "qizheng/chart.hpp"
#include "qizheng/life.hpp"
#include "page.hpp"
#include "paint.hpp"
#include "wheel_tip.hpp"

namespace qizheng::app {
namespace {

using libliui::core::Canvas;
using libliui::core::Color;
using libliui::core::Path;
using libliui::core::TextStyle;
using libliui::ui::TextRole;
using libliui::ui::Theme;
using libliui::ui::ThemeColor;

constexpr float kLeftX = 30.0f;
constexpr float kLeftWidth = 360.0f;
constexpr float kRightX = 1248.0f;
constexpr float kRightWidth = 360.0f;
constexpr float kContentRight = 1610.0f;
constexpr float kWheelCx = 820.0f;
constexpr float kWheelCy = 448.0f;
constexpr float kWheelRadius = 372.0f;
constexpr double kPi = std::numbers::pi;

// 热带星座与十二宫支的固定对应：白羊戌、金牛酉、……、双鱼亥。
constexpr std::array<EarthlyBranch, western::kZodiacSignCount> kSignBranches = {
    EarthlyBranch::Xu,   EarthlyBranch::You,  EarthlyBranch::Shen,
    EarthlyBranch::Wei,  EarthlyBranch::Wu,   EarthlyBranch::Si,
    EarthlyBranch::Chen, EarthlyBranch::Mao,  EarthlyBranch::Yin,
    EarthlyBranch::Chou, EarthlyBranch::Zi,   EarthlyBranch::Hai,
};

struct Point {
    float x = 0.0f;
    float y = 0.0f;
};

struct Marker {
    std::string short_name;
    double theta_rad = 0.0;
    double width = 0.0;
    TextStyle style;
    Color color;
    float label_radius = 0.0f;
    std::string tip_text;
};

struct ExtraBodyMarker {
    double longitude_deg = 0.0;
    std::string_view short_name;
    ThemeColor color = ThemeColor::accent;
    std::string tip_text;
};

struct PlacedLabel {
    double theta_rad = 0.0;
    double width = 0.0;
};

[[nodiscard]] std::string western_body_tip_text(
    const WesternBodyRow& row, std::string_view prefix);

[[nodiscard]] double normalize_degrees(double degrees) noexcept {
    double normalized = std::fmod(degrees, 360.0);
    if (normalized < 0.0) {
        normalized += 360.0;
    }
    return normalized;
}

/// 以返回的屏幕角度旋转圆盘，使上升点位于左侧。角度自 12 点钟起顺时针。
[[nodiscard]] double angle_from_lambda(double lambda_deg,
                                       double ascendant_deg) noexcept {
    return normalize_degrees(270.0 + ascendant_deg - lambda_deg);
}

[[nodiscard]] Point point_at(float cx, float cy, float radius,
                             double theta_deg) noexcept {
    const double theta = theta_deg * kPi / 180.0;
    return Point{static_cast<float>(cx + radius * std::sin(theta)),
                 static_cast<float>(cy - radius * std::cos(theta))};
}

[[nodiscard]] libliui_result resolve_color(const Theme& theme,
                                           ThemeColor token, Color& out) {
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

[[nodiscard]] ThemeColor body_color(Body body) noexcept {
    switch (body) {
        case Body::Sun: return ThemeColor::fire;
        case Body::Moon: return ThemeColor::water;
        case Body::Mercury: return ThemeColor::accent;
        case Body::Venus: return ThemeColor::metal;
        case Body::Mars: return ThemeColor::fire;
        case Body::Jupiter: return ThemeColor::wood;
        case Body::Saturn: return ThemeColor::earth;
        case Body::Uranus: return ThemeColor::water;
        case Body::Neptune: return ThemeColor::accent;
        case Body::Pluto: return ThemeColor::danger;
        case Body::Earth: break;
    }
    return ThemeColor::text;
}

[[nodiscard]] Color aspect_color(western::AspectKind kind) noexcept {
    switch (kind) {
        case western::AspectKind::Conjunction: return rgb(0xc28a2c);
        case western::AspectKind::Sextile: return rgb(0x2c8fae);
        case western::AspectKind::Square: return rgb(0xcf5e4d);
        case western::AspectKind::Trine: return rgb(0x3e9468);
        case western::AspectKind::Opposition: return rgb(0x805eb8);
        default: break;
    }
    return rgb(0x8791a8);
}

[[nodiscard]] libliui_result stroke_circles(
    const Canvas& canvas, float cx, float cy,
    std::initializer_list<float> radii, Color color, float width) {
    auto path = Path::create();
    if (!path) {
        return path.error().code;
    }
    for (const float radius : radii) {
        if (auto result = path->circle(cx, cy, radius); !result) {
            return result.error().code;
        }
    }
    if (auto result =
            libliui::core::stroke_path(canvas, *path, color, width);
        !result) {
        return result.error().code;
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] const western::BodyPosition* find_body(
    const western::Chart& chart, Body body) noexcept {
    for (const western::BodyPosition& position : chart.bodies) {
        if (position.body == body) {
            return &position;
        }
    }
    return nullptr;
}

[[nodiscard]] const western::TransitBodyPosition* find_transit_body(
    const western::TransitChart& chart, Body body) noexcept {
    for (const western::TransitBodyPosition& position : chart.bodies) {
        if (position.body == body) {
            return &position;
        }
    }
    return nullptr;
}

[[nodiscard]] libliui_result draw_aspect_lines(
    const Canvas& canvas, const WesternViewModel& view, float cx, float cy,
    float radius, float scale) {
    const double ascendant = view.chart.angles.ascendant_deg;
    for (const western::Aspect& aspect : view.chart.aspects) {
        const western::BodyPosition* first =
            find_body(view.chart, aspect.first);
        const western::BodyPosition* second =
            find_body(view.chart, aspect.second);
        if (first == nullptr || second == nullptr) {
            continue;
        }
        const double first_theta =
            angle_from_lambda(first->ecliptic.longitude_deg, ascendant);
        const double second_theta =
            angle_from_lambda(second->ecliptic.longitude_deg, ascendant);
        if (std::abs(std::remainder(first_theta - second_theta,
                                    360.0)) < 1e-6) {
            continue;
        }
        const Point first_point = point_at(cx, cy, radius, first_theta);
        const Point second_point = point_at(cx, cy, radius, second_theta);
        auto path = Path::create();
        if (!path) {
            return path.error().code;
        }
        if (auto result =
                path->move_to(first_point.x, first_point.y);
            !result) {
            return result.error().code;
        }
        if (auto result =
                path->line_to(second_point.x, second_point.y);
            !result) {
            return result.error().code;
        }
        if (auto result = libliui::core::stroke_path(
                canvas, *path, aspect_color(aspect.kind),
                0.9f * scale);
            !result) {
            return result.error().code;
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_transit_aspect_lines(
    const Canvas& canvas, const WesternViewModel& view, float cx, float cy,
    float radius, float scale) {
    if (!view.transit) {
        return LIBLIUI_RESULT_OK;
    }
    const double ascendant = view.chart.angles.ascendant_deg;
    for (const western::TransitAspect& aspect : view.transit->aspects) {
        const western::TransitBodyPosition* first =
            find_transit_body(*view.transit, aspect.transit_body);
        const western::BodyPosition* second =
            find_body(view.chart, aspect.natal_body);
        if (first == nullptr || second == nullptr) {
            continue;
        }
        const double first_theta =
            angle_from_lambda(first->ecliptic.longitude_deg, ascendant);
        const double second_theta =
            angle_from_lambda(second->ecliptic.longitude_deg, ascendant);
        if (std::abs(std::remainder(first_theta - second_theta,
                                    360.0)) < 1e-6) {
            continue;
        }
        const Point first_point = point_at(cx, cy, radius, first_theta);
        const Point second_point = point_at(cx, cy, radius, second_theta);
        auto path = Path::create();
        if (!path) {
            return path.error().code;
        }
        if (auto result =
                path->move_to(first_point.x, first_point.y);
            !result) {
            return result.error().code;
        }
        if (auto result =
                path->line_to(second_point.x, second_point.y);
            !result) {
            return result.error().code;
        }
        Color color = aspect_color(aspect.kind);
        color.a *= 0.55f;
        if (auto result = libliui::core::stroke_path(
                canvas, *path, color, 0.7f * scale);
            !result) {
            return result.error().code;
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] const WesternBodyRow* find_display_body(
    const std::array<WesternBodyRow, western::kBodyCount>& rows,
    Body body) noexcept {
    for (const WesternBodyRow& row : rows) {
        if (row.body == body) {
            return &row;
        }
    }
    return nullptr;
}

[[nodiscard]] libliui_result draw_relationship_aspect_lines(
    const Canvas& canvas, const WesternViewModel& view, float cx,
    float cy, float radius, float scale) {
    const double ascendant = view.chart.angles.ascendant_deg;
    for (const WesternRelationshipLine& line :
         view.relationship_lines) {
        const WesternBodyRow* base =
            find_display_body(view.bodies, line.base_body);
        const WesternBodyRow* partner = find_display_body(
            view.relationship_bodies, line.partner_body);
        if (base == nullptr || partner == nullptr) {
            continue;
        }
        const double base_theta = angle_from_lambda(
            base->wheel_longitude_deg, ascendant);
        const double partner_theta = angle_from_lambda(
            partner->wheel_longitude_deg, ascendant);
        if (std::abs(std::remainder(base_theta - partner_theta,
                                    360.0)) < 1e-6) {
            continue;
        }
        const Point first_point =
            point_at(cx, cy, radius, base_theta);
        const Point second_point =
            point_at(cx, cy, radius, partner_theta);
        auto path = Path::create();
        if (!path) {
            return path.error().code;
        }
        if (auto result = path->move_to(first_point.x, first_point.y);
            !result) {
            return result.error().code;
        }
        if (auto result =
                path->line_to(second_point.x, second_point.y);
            !result) {
            return result.error().code;
        }
        Color color = aspect_color(line.kind);
        color.a *= 0.55f;
        if (auto result = libliui::core::stroke_path(
                canvas, *path, color, 0.7f * scale);
            !result) {
            return result.error().code;
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_solar_arc_aspect_lines(
    const Canvas& canvas, const WesternViewModel& view, float cx,
    float cy, float radius, float scale) {
    const double ascendant = view.chart.angles.ascendant_deg;
    for (const WesternSolarArcLine& line : view.solar_arc_lines) {
        const WesternBodyRow* natal = find_display_body(
            view.bodies, line.natal_body);
        const WesternBodyRow* directed = find_display_body(
            view.solar_arc_bodies, line.directed_body);
        if (natal == nullptr || directed == nullptr) {
            continue;
        }
        const double natal_theta = angle_from_lambda(
            natal->wheel_longitude_deg, ascendant);
        const double directed_theta = angle_from_lambda(
            directed->wheel_longitude_deg, ascendant);
        if (std::abs(std::remainder(natal_theta - directed_theta,
                                    360.0)) < 1e-6) {
            continue;
        }
        const Point first_point =
            point_at(cx, cy, radius, natal_theta);
        const Point second_point =
            point_at(cx, cy, radius, directed_theta);
        auto path = Path::create();
        if (!path) {
            return path.error().code;
        }
        if (auto result = path->move_to(first_point.x, first_point.y);
            !result) {
            return result.error().code;
        }
        if (auto result =
                path->line_to(second_point.x, second_point.y);
            !result) {
            return result.error().code;
        }
        Color color = aspect_color(line.kind);
        color.a *= 0.55f;
        if (auto result = libliui::core::stroke_path(
                canvas, *path, color, 0.7f * scale);
            !result) {
            return result.error().code;
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_progressed_aspect_lines(
    const Canvas& canvas, const WesternViewModel& view, float cx,
    float cy, float radius, float scale) {
    const double ascendant = view.chart.angles.ascendant_deg;
    for (const WesternProgressedLine& line : view.progression_lines) {
        const WesternBodyRow* progressed = find_display_body(
            view.bodies, line.progressed_body);
        const WesternBodyRow* natal = find_display_body(
            view.progression_natal_bodies, line.natal_body);
        if (progressed == nullptr || natal == nullptr) {
            continue;
        }
        const double progressed_theta = angle_from_lambda(
            progressed->wheel_longitude_deg, ascendant);
        const double natal_theta = angle_from_lambda(
            natal->wheel_longitude_deg, ascendant);
        if (std::abs(std::remainder(progressed_theta - natal_theta,
                                    360.0)) < 1e-6) {
            continue;
        }
        const Point first_point =
            point_at(cx, cy, radius, progressed_theta);
        const Point second_point =
            point_at(cx, cy, radius, natal_theta);
        auto path = Path::create();
        if (!path) {
            return path.error().code;
        }
        if (auto result = path->move_to(first_point.x, first_point.y);
            !result) {
            return result.error().code;
        }
        if (auto result =
                path->line_to(second_point.x, second_point.y);
            !result) {
            return result.error().code;
        }
        Color color = aspect_color(line.kind);
        color.a *= 0.55f;
        if (auto result = libliui::core::stroke_path(
                canvas, *path, color, 0.7f * scale);
            !result) {
            return result.error().code;
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_degree_ticks(
    const Canvas& canvas, const WesternViewModel& view, float cx, float cy,
    float outer_radius, float scale) {
    const float short_inner = outer_radius * 0.974f;
    const float five_inner = outer_radius * 0.959f;
    const double ascendant = view.chart.angles.ascendant_deg;
    auto minor = Path::create();
    auto five = Path::create();
    if (!minor || !five) {
        return LIBLIUI_RESULT_INTERNAL;
    }
    for (int degree = 0; degree < 360; ++degree) {
        const double theta =
            angle_from_lambda(static_cast<double>(degree), ascendant);
        const float inner = degree % 5 == 0 ? five_inner : short_inner;
        const Point from = point_at(cx, cy, inner, theta);
        const Point to = point_at(cx, cy, outer_radius, theta);
        auto& path = degree % 5 == 0 ? *five : *minor;
        if (auto result = path.move_to(from.x, from.y); !result) {
            return result.error().code;
        }
        if (auto result = path.line_to(to.x, to.y); !result) {
            return result.error().code;
        }
    }
    if (auto result = libliui::core::stroke_path(
            canvas, *minor, rgb(0xd3d8e5), 0.55f * scale);
        !result) {
        return result.error().code;
    }
    if (auto result = libliui::core::stroke_path(
            canvas, *five, rgb(0xb4bdcf), 0.75f * scale);
        !result) {
        return result.error().code;
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_zodiac_band(
    const Canvas& canvas, const WesternViewModel& view, float cx, float cy,
    float outer_radius, float zodiac_inner_radius) {
    const double ascendant = view.chart.angles.ascendant_deg;
    const float thickness = outer_radius - zodiac_inner_radius;
    for (int sign = 0; sign < 12; ++sign) {
        if (sign % 2 == 0) {
            continue;
        }
        const double start_lambda = static_cast<double>(sign) * 30.0;
        const double end_lambda = start_lambda + 30.0;
        const double start_theta =
            angle_from_lambda(end_lambda, ascendant);
        if (auto result = canvas.draw_arc(
                {cx - outer_radius, cy - outer_radius,
                 outer_radius * 2.0f, outer_radius * 2.0f},
                thickness,
                static_cast<float>(start_theta * kPi / 180.0),
                static_cast<float>(30.0 * kPi / 180.0),
                rgb(0xf2f6fc));
            !result) {
            return result.error().code;
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_zodiac_lines(
    const Canvas& canvas, const WesternViewModel& view, float cx, float cy,
    float outer_radius, float zodiac_inner_radius, float scale) {
    const double ascendant = view.chart.angles.ascendant_deg;
    auto spokes = Path::create();
    if (!spokes) {
        return spokes.error().code;
    }
    for (int sign = 0; sign < 12; ++sign) {
        const double theta =
            angle_from_lambda(sign * 30.0, ascendant);
        const Point inner =
            point_at(cx, cy, zodiac_inner_radius, theta);
        const Point outer = point_at(cx, cy, outer_radius, theta);
        if (auto result = spokes->move_to(inner.x, inner.y); !result) {
            return result.error().code;
        }
        if (auto result = spokes->line_to(outer.x, outer.y); !result) {
            return result.error().code;
        }
    }
    if (auto result = libliui::core::stroke_path(
            canvas, *spokes, rgb(0xb4bdcf), 0.9f * scale);
        !result) {
        return result.error().code;
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_relationship_partner_house_lines(
    const Canvas& canvas, const WesternViewModel& view, float cx, float cy,
    float inner_radius, float outer_radius, float scale) {
    const double ascendant = view.chart.angles.ascendant_deg;
    auto spokes = Path::create();
    if (!spokes) {
        return spokes.error().code;
    }
    for (const double cusp : view.relationship_partner_cusps_deg) {
        const double theta = angle_from_lambda(cusp, ascendant);
        const Point inner = point_at(cx, cy, inner_radius, theta);
        const Point outer = point_at(cx, cy, outer_radius, theta);
        if (auto result = spokes->move_to(inner.x, inner.y); !result) {
            return result.error().code;
        }
        if (auto result = spokes->line_to(outer.x, outer.y); !result) {
            return result.error().code;
        }
    }
    if (auto result = libliui::core::stroke_path(
            canvas, *spokes, rgb(0x5f93b5), 0.75f * scale);
        !result) {
        return result.error().code;
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_house_lines(
    const Canvas& canvas, const WesternViewModel& view, float cx, float cy,
    float inner_radius, float outer_radius, float scale) {
    const double ascendant = view.chart.angles.ascendant_deg;
    auto spokes = Path::create();
    if (!spokes) {
        return spokes.error().code;
    }
    for (const double cusp : view.chart.houses.cusp_longitudes_deg) {
        const double theta = angle_from_lambda(cusp, ascendant);
        const Point inner = point_at(cx, cy, inner_radius, theta);
        const Point outer = point_at(cx, cy, outer_radius, theta);
        if (auto result = spokes->move_to(inner.x, inner.y); !result) {
            return result.error().code;
        }
        if (auto result = spokes->line_to(outer.x, outer.y); !result) {
            return result.error().code;
        }
    }
    if (auto result = libliui::core::stroke_path(
            canvas, *spokes, rgb(0xc5ccdd), 0.9f * scale);
        !result) {
        return result.error().code;
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_sign_labels(
    const Canvas& canvas, const WesternViewModel& view, float cx, float cy,
    float radius, float scale, const Theme& theme) {
    TextStyle style;
    if (const auto result = resolve_text_style(
            theme, TextRole::heading, ThemeColor::text, style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    style.size = 13.2f * scale;
    style.bold = true;
    const double ascendant = view.chart.angles.ascendant_deg;
    for (std::size_t index = 0; index < 12; ++index) {
        const double middle =
            static_cast<double>(index) * 30.0 + 15.0;
        const double theta = angle_from_lambda(middle, ascendant);
        const Point point = point_at(cx, cy, radius, theta);
        const auto sign = static_cast<western::ZodiacSign>(index);
        if (const auto result = draw_centered_text(
                canvas, point.x, point.y,
                western::zodiac_sign_name(sign), style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_sign_branch_labels(
    const Canvas& canvas, const WesternViewModel& view, float cx, float cy,
    float radius, float scale, const Theme& theme) {
    TextStyle style;
    if (const auto result = resolve_text_style(
            theme, TextRole::caption, ThemeColor::text_dim, style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    style.size = 8.0f * scale;
    const double ascendant = view.chart.angles.ascendant_deg;
    for (std::size_t index = 0; index < western::kZodiacSignCount; ++index) {
        const double middle = static_cast<double>(index) * 30.0 + 15.0;
        const double theta = angle_from_lambda(middle, ascendant);
        const EarthlyBranch branch = kSignBranches[index];
        const auto ruler = branch_ruler(branch);
        if (!ruler) {
            return LIBLIUI_RESULT_INTERNAL;
        }
        std::string label{branch_trigram(branch)};
        label += branch_name(branch);
        label += chart_body_name(*ruler);
        const Point point = point_at(cx, cy, radius, theta);
        if (const auto result = draw_centered_text(
                canvas, point.x, point.y, label, style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_house_labels(
    const Canvas& canvas, const WesternViewModel& view, float cx, float cy,
    float radius, float scale, const Theme& theme) {
    TextStyle style;
    if (const auto result = resolve_text_style(
            theme, TextRole::caption, ThemeColor::text_dim, style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    style.size = 10.5f * scale;
    const double ascendant = view.chart.angles.ascendant_deg;
    for (std::size_t index = 0; index < western::kHouseCount; ++index) {
        const double start = view.chart.houses.cusp_longitudes_deg[index];
        const double next =
            view.chart.houses.cusp_longitudes_deg[(index + 1) %
                                                 western::kHouseCount];
        const double width = normalize_degrees(next - start);
        if (width <= 0.0) {
            continue;
        }
        const double theta =
            angle_from_lambda(start + width * 0.5, ascendant);
        const Point point = point_at(cx, cy, radius, theta);
        if (const auto result = draw_centered_text(
                canvas, point.x, point.y,
                house_name(static_cast<House>(index)),
                style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_angle_markers(
    const Canvas& canvas, const WesternViewModel& view, float cx, float cy,
    float label_radius, float rim_radius, float scale, const Theme& theme) {
    TextStyle style;
    if (const auto result = resolve_text_style(
            theme, TextRole::label, ThemeColor::accent, style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    style.size = 10.8f * scale;
    style.bold = true;
    Color dot_color;
    if (const auto result =
            resolve_color(theme, ThemeColor::accent, dot_color);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    const double ascendant = view.chart.angles.ascendant_deg;
    const std::array<std::pair<double, std::string_view>, 2> markers = {{
        {ascendant, "升"},
        {view.chart.angles.midheaven_deg, "顶"},
    }};
    for (const auto& [longitude, label] : markers) {
        const double theta = angle_from_lambda(longitude, ascendant);
        const Point rim = point_at(cx, cy, rim_radius, theta);
        auto dot = Path::create();
        if (!dot) {
            return dot.error().code;
        }
        if (auto result = dot->circle(rim.x, rim.y, 2.6f * scale); !result) {
            return result.error().code;
        }
        if (auto result =
                libliui::core::fill_path(canvas, *dot, dot_color);
            !result) {
            return result.error().code;
        }
        const Point label_point =
            point_at(cx, cy, label_radius, theta);
        if (const auto result = draw_centered_text(
                canvas, label_point.x, label_point.y, label, style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    return LIBLIUI_RESULT_OK;
}

template <std::size_t N>
[[nodiscard]] libliui_result draw_body_markers(
    const Canvas& canvas, const WesternBodyRow* rows, std::size_t row_count,
    double ascendant, float cx, float cy, float marker_radius,
    const std::array<float, N>& label_radii, float scale,
    const Theme& theme, const ExtraBodyMarker* extras = nullptr,
    std::size_t extra_count = 0,
    std::vector<WheelTipRegion>* regions = nullptr,
    std::string_view prefix = {}) {
    std::vector<Marker> markers;
    markers.reserve(row_count);
    for (std::size_t index = 0; index < row_count; ++index) {
        const WesternBodyRow& row = rows[index];
        const ThemeColor token = body_color(row.body);
        Marker marker;
        marker.short_name = row.short_name;
        marker.theta_rad =
            angle_from_lambda(row.wheel_longitude_deg, ascendant) * kPi /
            180.0;
        if (const auto result = resolve_color(theme, token, marker.color);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = resolve_text_style(
                theme, TextRole::label, token, marker.style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        marker.style.size = 13.0f * scale;
        marker.style.bold = true;
        auto width = canvas.measure_text(row.short_name, marker.style);
        if (!width) {
            return width.error().code;
        }
        marker.width = *width;
        marker.tip_text = western_body_tip_text(row, prefix);
        markers.push_back(marker);
    }
    for (std::size_t index = 0; index < extra_count; ++index) {
        const ExtraBodyMarker& extra = extras[index];
        Marker marker;
        marker.short_name = std::string{extra.short_name};
        marker.theta_rad =
            angle_from_lambda(extra.longitude_deg, ascendant) * kPi / 180.0;
        if (const auto result =
                resolve_color(theme, extra.color, marker.color);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = resolve_text_style(
                theme, TextRole::label, extra.color, marker.style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        marker.style.size = 13.0f * scale;
        marker.style.bold = true;
        auto width = canvas.measure_text(marker.short_name, marker.style);
        if (!width) {
            return width.error().code;
        }
        marker.width = *width;
        if (!extra.tip_text.empty()) {
            marker.tip_text = std::string{prefix};
            if (!marker.tip_text.empty()) {
                marker.tip_text += " ";
            }
            marker.tip_text += "福 · " + extra.tip_text;
        }
        markers.push_back(std::move(marker));
    }

    std::sort(markers.begin(), markers.end(),
              [](const Marker& left, const Marker& right) {
                  return left.theta_rad < right.theta_rad;
              });
    std::array<std::vector<PlacedLabel>, N> placed;
    for (Marker& marker : markers) {
        for (std::size_t lane = 0; lane < label_radii.size(); ++lane) {
            bool fits = true;
            for (const PlacedLabel& other : placed[lane]) {
                const double delta = std::abs(std::remainder(
                    marker.theta_rad - other.theta_rad, 2.0 * kPi));
                const double distance = delta * label_radii[lane];
                if (distance <
                    (marker.width + other.width) * 0.5 + 4.0f * scale) {
                    fits = false;
                    break;
                }
            }
            if (fits || lane + 1 == label_radii.size()) {
                marker.label_radius = label_radii[lane];
                placed[lane].push_back(
                    PlacedLabel{marker.theta_rad, marker.width});
                break;
            }
        }
    }

    for (const Marker& marker : markers) {
        const double theta_deg = marker.theta_rad * 180.0 / kPi;
        const Point dot =
            point_at(cx, cy, marker_radius, theta_deg);
        auto path = Path::create();
        if (!path) {
            return path.error().code;
        }
        if (auto result = path->circle(dot.x, dot.y, 3.4f * scale);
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
        const Point dot =
            point_at(cx, cy, marker_radius, theta_deg);
        const Point label_point =
            point_at(cx, cy, marker.label_radius, theta_deg);
        Color leader = marker.color;
        leader.a *= 0.32f;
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
        if (auto result = libliui::core::stroke_path(
                canvas, *path, leader, 0.8f * scale);
            !result) {
            return result.error().code;
        }
        if (const auto result = draw_centered_text(
                canvas, label_point.x, label_point.y,
                marker.short_name, marker.style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (regions != nullptr && !marker.tip_text.empty()) {
            const auto metrics = canvas.text_metrics(marker.style);
            if (!metrics) {
                return metrics.error().code;
            }
            const double text_height =
                static_cast<double>(metrics->ascent + metrics->descent);
            const double padding = 0.5 * scale;
            regions->push_back(WheelTipRegion{
                {static_cast<float>(
                     label_point.x - marker.width * 0.5 - padding),
                 static_cast<float>(
                     label_point.y - text_height * 0.5 - padding),
                 static_cast<float>(marker.width + 2.0 * padding),
                 static_cast<float>(text_height + 2.0 * padding)},
                marker.tip_text});
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_western_wheel_at(
    const Canvas& canvas, const WesternViewModel& view, const Theme& theme,
    float cx, float cy, float outer_radius, float scale,
    std::vector<WheelTipRegion>* regions = nullptr,
    std::string_view label_prefix = {}) {
    if (outer_radius <= 0.0f || scale <= 0.0f) {
        return LIBLIUI_RESULT_OK;
    }
    const bool transit = view.transit.has_value();
    const bool relationship = !view.relationship_rows.empty();
    const bool progression = !view.progression_rows.empty();
    const bool solar_arc = !view.solar_arc_rows.empty();
    const bool double_wheel =
        transit || relationship || progression || solar_arc;
    const float zodiac_inner = outer_radius * 0.83f;
    const float aspect_circle = outer_radius * 0.40f;
    auto disc = Path::create();
    if (!disc) {
        return disc.error().code;
    }
    if (auto result = disc->circle(cx, cy, outer_radius); !result) {
        return result.error().code;
    }
    if (auto result =
            libliui::core::fill_path(canvas, *disc, rgb(0xffffff));
        !result) {
        return result.error().code;
    }
    if (const auto result = draw_zodiac_band(
            canvas, view, cx, cy, outer_radius, zodiac_inner);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = stroke_circles(
            canvas, cx, cy,
            {outer_radius, outer_radius * 0.95f, outer_radius * 0.89f,
             zodiac_inner, aspect_circle},
            rgb(0x8791a8), 1.0f * scale);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (transit) {
        if (const auto result = draw_transit_aspect_lines(
                canvas, view, cx, cy, aspect_circle, scale);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    } else if (relationship) {
        if (const auto result = draw_relationship_aspect_lines(
                canvas, view, cx, cy, aspect_circle, scale);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    } else if (solar_arc) {
        if (const auto result = draw_solar_arc_aspect_lines(
                canvas, view, cx, cy, aspect_circle, scale);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    } else {
        if (const auto result = draw_aspect_lines(
                canvas, view, cx, cy, aspect_circle, scale);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (progression) {
            if (const auto result = draw_progressed_aspect_lines(
                    canvas, view, cx, cy, aspect_circle, scale);
                result != LIBLIUI_RESULT_OK) {
                return result;
            }
        }
    }
    if (const auto result = draw_house_lines(
            canvas, view, cx, cy, aspect_circle, zodiac_inner, scale);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (relationship) {
        if (const auto result =
                draw_relationship_partner_house_lines(
                    canvas, view, cx, cy, aspect_circle, zodiac_inner,
                    scale);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    if (const auto result = draw_zodiac_lines(
            canvas, view, cx, cy, outer_radius, zodiac_inner, scale);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_degree_ticks(
            canvas, view, cx, cy, outer_radius, scale);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_sign_labels(
            canvas, view, cx, cy,
            outer_radius * 0.925f, scale,
            theme);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_sign_branch_labels(
            canvas, view, cx, cy, outer_radius * 0.848f, scale,
            theme);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_house_labels(
            canvas, view, cx, cy,
            outer_radius * (double_wheel ? 0.78f : 0.77f), scale,
            theme);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_angle_markers(
            canvas, view, cx, cy, outer_radius * 0.36f, aspect_circle,
            scale, theme);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    const double ascendant = view.chart.angles.ascendant_deg;
    ExtraBodyMarker fortune_marker;
    const bool has_fortune = view.fortune_available;
    if (has_fortune) {
        fortune_marker.longitude_deg = view.fortune_longitude_deg;
        fortune_marker.short_name = "福";
        fortune_marker.color = ThemeColor::accent;
        fortune_marker.tip_text = view.fortune;
    }
    ExtraBodyMarker second_fortune_marker;
    bool has_second_fortune = false;
    if (progression) {
        has_second_fortune = view.progression_natal_fortune_available;
        second_fortune_marker.longitude_deg =
            view.progression_natal_fortune_longitude_deg;
    } else if (transit) {
        has_second_fortune = view.transit_own_fortune_available;
        second_fortune_marker.longitude_deg =
            view.transit_own_fortune_longitude_deg;
    } else if (relationship) {
        has_second_fortune = view.relationship_partner_fortune_available;
        second_fortune_marker.longitude_deg =
            view.relationship_partner_fortune_longitude_deg;
    }
    if (has_second_fortune) {
        second_fortune_marker.short_name = "福";
        second_fortune_marker.color = ThemeColor::accent;
        second_fortune_marker.tip_text =
            progression ? view.progression_natal_fortune
            : transit   ? view.transit_own_fortune
                        : view.relationship_partner_fortune;
    }
    if (double_wheel) {
        std::string_view outer_prefix = "外圈";
        if (progression) {
            outer_prefix = "外圈 推运";
        } else if (transit) {
            outer_prefix = "外圈 流年";
        } else if (relationship) {
            outer_prefix = "外圈 关系";
        } else if (solar_arc) {
            outer_prefix = "外圈 太阳弧";
        }
        std::string inner_prefix = "内圈";
        std::string outer_prefix_text{outer_prefix};
        if (!label_prefix.empty()) {
            inner_prefix =
                std::string{label_prefix} + " " + inner_prefix;
            outer_prefix_text =
                std::string{label_prefix} + " " + outer_prefix_text;
        }
        const std::array<float, 4> natal_lanes = {
            outer_radius * 0.56f, outer_radius * 0.52f,
            outer_radius * 0.48f, outer_radius * 0.44f};
        const auto& inner_rows =
            progression ? view.progression_natal_bodies
                        : view.bodies;
        const ExtraBodyMarker* inner_extra = nullptr;
        std::size_t inner_extra_count = 0;
        if (progression) {
            if (has_second_fortune) {
                inner_extra = &second_fortune_marker;
                inner_extra_count = 1;
            }
        } else if (has_fortune) {
            inner_extra = &fortune_marker;
            inner_extra_count = 1;
        }
        if (const auto result = draw_body_markers(
                canvas, inner_rows.data(), inner_rows.size(), ascendant,
                cx, cy, outer_radius * 0.60f, natal_lanes, scale, theme,
                inner_extra, inner_extra_count, regions, inner_prefix);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        const std::array<float, 3> outer_lanes = {
            outer_radius * 0.64f, outer_radius * 0.68f,
            outer_radius * 0.72f};
        const auto& outer_rows =
            progression ? view.bodies
            : transit ? view.transit_bodies
                    : relationship ? view.relationship_bodies
                                   : view.solar_arc_bodies;
        const ExtraBodyMarker* outer_extra = nullptr;
        std::size_t outer_extra_count = 0;
        if (progression) {
            if (has_fortune) {
                outer_extra = &fortune_marker;
                outer_extra_count = 1;
            }
        } else if ((transit || relationship) && has_second_fortune) {
            outer_extra = &second_fortune_marker;
            outer_extra_count = 1;
        }
        return draw_body_markers(
            canvas, outer_rows.data(), outer_rows.size(), ascendant,
            cx, cy, outer_radius * 0.74f, outer_lanes, scale, theme,
            outer_extra, outer_extra_count, regions, outer_prefix_text);
    }
    const std::array<float, 4> label_radii = {
        outer_radius * 0.64f, outer_radius * 0.58f,
        outer_radius * 0.52f, outer_radius * 0.46f};
    return draw_body_markers(canvas, view.bodies.data(),
                             view.bodies.size(), ascendant, cx, cy,
                             outer_radius * 0.71f, label_radii, scale,
                             theme,
                             has_fortune ? &fortune_marker : nullptr,
                             has_fortune ? std::size_t{1} : std::size_t{0},
                             regions, label_prefix);
}

[[nodiscard]] libliui_result draw_header(const PageSurface& surface,
                                         const WesternViewModel& view) {
    TextStyle title;
    TextStyle subtitle;
    TextStyle location;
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
            TextRole::body, ThemeColor::text, 12.2f, false, location);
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
            kContentRight, 42.0f, view.location_subtitle, location,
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
                                         const WesternViewModel& view) {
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

[[nodiscard]] libliui_result draw_label_value(
    const PageSurface& surface, float label_x, float value_x, float top,
    float height, std::string_view label, std::string_view value,
    const TextStyle& label_style, const TextStyle& value_style) {
    if (const auto result = surface.text_row(label_x, top, height, label,
                                              label_style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    return surface.text_row(value_x, top, height, value, value_style);
}

[[nodiscard]] libliui_result draw_info_block(
    const PageSurface& surface, const WesternViewModel& view) {
    const bool progression = !view.progression_rows.empty();
    const bool composite = !view.composite_rows.empty();
    const bool relationship = !view.relationship_rows.empty();
    const bool solar_arc = !view.solar_arc_rows.empty();
    if (const auto result = draw_section_heading(
            surface, kLeftX, 78.0f, kLeftWidth,
            view.transit || solar_arc ? "本命盘面"
                         : progression ? "推运盘面"
                         : composite ? "组合盘面"
                         : relationship ? "关系盘面" : "盘面");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    TextStyle label;
    TextStyle value;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 10.8f, false, label);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::body, ThemeColor::text, 11.8f, false, value);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    constexpr float kRowTop = 108.0f;
    constexpr float kRowHeight = 19.0f;
    const std::string ascendant_value =
        relationship
            ? "一 " + view.ascendant + " / 二 " +
                  view.relationship_partner_ascendant
            : view.ascendant;
    const std::string midheaven_value =
        relationship
            ? "一 " + view.midheaven + " / 二 " +
                  view.relationship_partner_midheaven
            : view.midheaven;
    if (const auto result = draw_label_value(
            surface, kLeftX, 78.0f, kRowTop, kRowHeight, "上升",
            ascendant_value, label, value);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_label_value(
            surface, kLeftX, 78.0f, kRowTop + kRowHeight, kRowHeight,
            "中天", midheaven_value, label, value);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_label_value(
            surface, kLeftX, 78.0f, kRowTop + kRowHeight * 2.0f, kRowHeight,
            "宫制", view.house_system, label, value);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (!view.fortune_available) {
        return LIBLIUI_RESULT_OK;
    }
    std::string fortune_value = view.fortune;
    if (relationship) {
        fortune_value = "一 " + view.fortune;
        if (view.relationship_partner_fortune_available) {
            fortune_value += " / 二 " + view.relationship_partner_fortune;
        }
    }
    return draw_label_value(
        surface, kLeftX, 78.0f, kRowTop + kRowHeight * 3.0f, kRowHeight,
        "福点", fortune_value, label, value);
}

[[nodiscard]] libliui_result draw_relationship_house_table(
    const PageSurface& surface, const WesternViewModel& view) {
    if (const auto result = draw_section_heading(
            surface, kLeftX, 190.0f, kLeftWidth, "两盘十二宫宫头");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    TextStyle header;
    TextStyle label;
    TextStyle value;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 10.0f, false,
            header);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 10.8f, false, label);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::label, ThemeColor::text, 10.8f, false, value);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    constexpr float kBaseX = kLeftX + 88.0f;
    constexpr float kPartnerX = kLeftX + 204.0f;
    if (const auto result = surface.text_row(
            kLeftX, 210.0f, 18.0f, "宫", header);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_row(
            kBaseX, 210.0f, 18.0f, "第一盘", header);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_row(
            kPartnerX, 210.0f, 18.0f, "第二盘", header);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    constexpr float kRowTop = 232.0f;
    constexpr float kRowHeight = 20.2f;
    for (std::size_t index = 0; index < view.houses.size();
         ++index) {
        const float top =
            kRowTop + kRowHeight * static_cast<float>(index);
        if (const auto result = surface.text_row(
                kLeftX, top, kRowHeight, view.houses[index].label,
                label);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = surface.text_row(
                kBaseX, top, kRowHeight,
                view.houses[index].value, value);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = surface.text_row(
                kPartnerX, top, kRowHeight,
                view.relationship_partner_houses[index].value,
                value);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_transit_house_table(
    const PageSurface& surface, const WesternViewModel& view) {
    if (const auto result = draw_section_heading(
            surface, kLeftX, 190.0f, kLeftWidth, "本命/流年十二宫宫头");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    TextStyle header;
    TextStyle label;
    TextStyle value;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 10.0f, false,
            header);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 10.8f, false, label);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::label, ThemeColor::text, 10.8f, false, value);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    constexpr float kBaseX = kLeftX + 88.0f;
    constexpr float kTransitX = kLeftX + 204.0f;
    if (const auto result = surface.text_row(
            kLeftX, 210.0f, 18.0f, "宫", header);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_row(
            kBaseX, 210.0f, 18.0f, "本命", header);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_row(
            kTransitX, 210.0f, 18.0f, "流年", header);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    constexpr float kRowTop = 232.0f;
    constexpr float kRowHeight = 20.2f;
    for (std::size_t index = 0; index < view.houses.size(); ++index) {
        const float top =
            kRowTop + kRowHeight * static_cast<float>(index);
        if (const auto result = surface.text_row(
                kLeftX, top, kRowHeight, view.houses[index].label,
                label);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = surface.text_row(
                kBaseX, top, kRowHeight, view.houses[index].value,
                value);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = surface.text_row(
                kTransitX, top, kRowHeight,
                view.transit_own_houses[index].value, value);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_house_table(
    const PageSurface& surface, const WesternViewModel& view) {
    const bool progression = !view.progression_rows.empty();
    const bool composite = !view.composite_rows.empty();
    const bool relationship = !view.relationship_rows.empty();
    const bool solar_arc = !view.solar_arc_rows.empty();
    if (relationship) {
        return draw_relationship_house_table(surface, view);
    }
    if (view.transit.has_value()) {
        return draw_transit_house_table(surface, view);
    }
    if (const auto result = draw_section_heading(
            surface, kLeftX, 190.0f, kLeftWidth,
            view.transit || solar_arc ? "本命十二宫宫头"
                         : progression ? "推运十二宫宫头"
                         : composite ? "组合十二宫宫头"
                         : relationship ? "第一盘十二宫宫头"
                                       : "十二宫宫头");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    TextStyle label;
    TextStyle value;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 10.8f, false, label);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::label, ThemeColor::text, 11.6f, false, value);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    constexpr float kRowTop = 222.0f;
    constexpr float kRowHeight = 21.5f;
    for (std::size_t index = 0; index < view.houses.size(); ++index) {
        if (const auto result = draw_label_value(
                surface, kLeftX, 78.0f,
                kRowTop + kRowHeight * static_cast<float>(index),
                kRowHeight, view.houses[index].label,
                view.houses[index].value, label, value);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_notes(const PageSurface& surface,
                                        const WesternViewModel& view) {
    if (const auto result = draw_section_heading(
            surface, kLeftX, 510.0f, kLeftWidth, "说明");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    TextStyle style;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 10.8f, false, style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    const bool placidus =
        view.chart.request.options.house_system ==
        western::HouseSystem::Placidus;
    const bool progression = !view.progression_rows.empty();
    const bool composite = !view.composite_rows.empty();
    const bool relationship = !view.relationship_rows.empty();
    const bool solar_arc = !view.solar_arc_rows.empty();
    const std::string composite_house_note =
        view.composite_reference_place
            ? "宫头：按参考地点重算；上升/中天取该地点实际值。"
            : "宫头：两盘宫头中点，按中天对齐 180°。";
    const std::array<std::string_view, 6> notes =
        view.transit
            ? std::array<std::string_view, 6>{
                  "星座：热带黄道，每宫 30°。",
                  placidus ? "宫头：Placidus 半日弧三等分。"
                           : "宫头：整宫制以星座 0° 为界。",
                  "内圈本命，外圈流年；左表列本命/流年宫头。",
                  "中心线为流年→本命相位。",
                  "流年十曜列本命/流年宫位；速度 ±0.5 天。",
                  "相位表含跨盘与流年自身，给出角距/容许度。",
              }
            : solar_arc
                  ? std::array<std::string_view, 6>{
                        "星座：热带黄道，每宫 30°。",
                        placidus ? "宫头：Placidus 半日弧三等分。"
                                 : "宫头：整宫制以星座 0° 为界。",
                        "内圈本命，外圈太阳弧方向；宫位按本命宫头。",
                        "太阳弧：推进太阳 − 本命太阳（次限压缩）。",
                        "方向十曜：本命黄经 + 太阳弧，不重算速度。",
                        "相位表给出实际角距与容许度。",
                    }
            : progression
                  ? std::array<std::string_view, 6>{
                        "星座：热带黄道，每宫 30°。",
                        placidus ? "宫头：Placidus 半日弧三等分。"
                                 : "宫头：整宫制以星座 0° 为界。",
                        "次限：1 天 = 1 回归年（365.2422 天）。",
                        "内圈本命，外圈推运；宫头/角度按推运时刻。",
                        "中心线含推运自身与推运→本命相位。",
                        "相位表按自身与推运→本命分别标出。",
                    }
            : composite
                  ? std::array<std::string_view, 6>{
                        "星座：热带黄道，每宫 30°。",
                        placidus ? "宫头：Placidus 半日弧三等分。"
                                 : "宫头：整宫制以星座 0° 为界。",
                        "星体：两盘对应黄经的较短弧中点。",
                        composite_house_note,
                        "速度与逆行不参与合成。",
                        "相位只计合成十曜黄经，不含入出相。",
                    }
            : relationship
                  ? std::array<std::string_view, 6>{
                        "星座：热带黄道，每宫 30°。",
                        placidus ? "宫头：Placidus 半日弧三等分。"
                                 : "宫头：整宫制以星座 0° 为界。",
                        "内圈第一盘（一），外圈第二盘（二）；灰线第一盘宫头，蓝线第二盘宫头。",
                        "中心线为第一盘→第二盘跨盘相位。",
                        "右侧表列双方星曜互落对方宫位。",
                        "相位只计跨盘十曜黄经，不含入出相。",
                    }
            : std::array<std::string_view, 6>{
                  "星座：热带黄道，每宫 30°。",
                  placidus ? "宫头：Placidus 半日弧三等分。"
                           : "宫头：整宫制以星座 0° 为界。",
                  "上升与中天按真黄道、真春分点。",
                  "相位只计十曜黄经，不含入出相。",
                  "速度：TDB ±0.5 天中心差分。",
                  "相位表给出实际角距与容许度。",
              };
    constexpr float kRowTop = 542.0f;
    constexpr float kRowHeight = 21.0f;
    for (std::size_t index = 0; index < notes.size(); ++index) {
        if (const auto result = surface.text_row(
                kLeftX,
                kRowTop + kRowHeight * static_cast<float>(index),
                kRowHeight, notes[index], style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_rows_block(
    const PageSurface& surface, const std::vector<WesternRow>& rows,
    std::string_view heading) {
    if (rows.empty()) {
        return LIBLIUI_RESULT_OK;
    }
    if (const auto result = draw_section_heading(
            surface, kLeftX, 690.0f, kLeftWidth, heading);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    TextStyle label;
    TextStyle value;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 10.8f, false, label);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::body, ThemeColor::text, 11.8f, false, value);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    constexpr float kRowTop = 720.0f;
    const float row_height = rows.size() > 5 ? 18.5f : 21.0f;
    for (std::size_t index = 0; index < rows.size(); ++index) {
        if (const auto result = draw_label_value(
                surface, kLeftX, 78.0f,
                kRowTop + row_height * static_cast<float>(index),
                row_height, rows[index].label, rows[index].value,
                label, value);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_body_table(
    const PageSurface& surface, const WesternViewModel& view) {
    const bool transit = view.transit.has_value();
    const bool progression = !view.progression_rows.empty();
    const bool composite = !view.composite_rows.empty();
    const bool solar_arc = !view.solar_arc_rows.empty();
    const auto& rows = solar_arc
                           ? view.solar_arc_bodies
                           : transit ? view.transit_bodies : view.bodies;
    if (const auto result = draw_section_heading(
            surface, kRightX, 78.0f, kRightWidth,
            transit ? "流年十曜"
                    : solar_arc ? "太阳弧十曜"
                    : progression ? "推运十曜"
                    : composite ? "组合十曜" : "十曜");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    TextStyle header;
    TextStyle sign;
    TextStyle house;
    TextStyle speed;
    TextStyle retrograde;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 10.4f, false,
            header);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::label, ThemeColor::text, 11.0f, false, sign);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 10.6f, false, house);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 10.4f, false, speed);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::accent, 10.4f, false,
            retrograde);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    constexpr float kHeaderTop = 106.0f;
    constexpr float kHeaderHeight = 18.0f;
    constexpr float kNameX = 1248.0f;
    constexpr float kSignX = 1310.0f;
    constexpr float kHouseX = 1450.0f;
    constexpr float kSpeedEnd = 1608.0f;
    if (const auto result = surface.text_row(
            kNameX, kHeaderTop, kHeaderHeight, "曜", header);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_row(
            kSignX, kHeaderTop, kHeaderHeight, "星座度数", header);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
        if (const auto result = surface.text_row(
                kHouseX, kHeaderTop, kHeaderHeight,
                transit ? "本命/流年宫"
                        : solar_arc ? "本命宫位"
                        : composite ? "合成宫位" : "宫位", header);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_row(
            kSpeedEnd, kHeaderTop, kHeaderHeight, "速度", header,
            TextAnchor::end);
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
    for (std::size_t index = 0; index < rows.size(); ++index) {
        const WesternBodyRow& row = rows[index];
        const float top =
            kRowTop + kRowHeight * static_cast<float>(index);
        TextStyle name_style;
        if (const auto result = surface.style(
                TextRole::label, body_color(row.body), 11.4f, true,
                name_style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = surface.text_row(
                kNameX, top, kRowHeight, row.name, name_style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = surface.text_row(
                kSignX, top, kRowHeight, row.sign_degree, sign);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        std::string house_text = row.house;
        if (transit) {
            const std::uint8_t own_house =
                view.transit_own_body_houses[index];
            if (own_house > 0) {
                house_text += "/" + std::to_string(own_house) + "宫";
            }
        }
        if (const auto result = surface.text_row(
                kHouseX, top, kRowHeight, house_text, house);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = surface.text_row(
                kSpeedEnd, top, kRowHeight, row.speed,
                row.retrograde ? retrograde : speed, TextAnchor::end);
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

[[nodiscard]] libliui_result draw_relationship_body_table(
    const PageSurface& surface, const WesternViewModel& view) {
    if (const auto result = draw_section_heading(
            surface, kRightX, 78.0f, kRightWidth, "关系十曜");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    TextStyle header;
    TextStyle value;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 10.0f, false,
            header);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text, 10.4f, false, value);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    constexpr float kHeaderTop = 106.0f;
    constexpr float kHeaderHeight = 18.0f;
    constexpr float kNameX = 1248.0f;
    constexpr float kBaseX = 1290.0f;
    constexpr float kPartnerX = 1450.0f;
    if (const auto result = surface.text_row(
            kNameX, kHeaderTop, kHeaderHeight, "曜", header);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_row(
            kBaseX, kHeaderTop, kHeaderHeight, "第一盘·落对方宫",
            header);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_row(
            kPartnerX, kHeaderTop, kHeaderHeight,
            "第二盘·落对方宫", header);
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
    for (std::size_t index = 0;
         index < view.relationship_table.size(); ++index) {
        const WesternRelationshipBodyRow& row =
            view.relationship_table[index];
        const float top =
            kRowTop + kRowHeight * static_cast<float>(index);
        TextStyle name_style;
        if (const auto result = surface.style(
                TextRole::label, body_color(row.body), 11.0f, true,
                name_style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = surface.text_row(
                kNameX, top, kRowHeight, row.name, name_style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = surface.text_row(
                kBaseX, top, kRowHeight, row.base_text, value);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = surface.text_row(
                kPartnerX, top, kRowHeight, row.partner_text, value);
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

[[nodiscard]] libliui_result draw_aspect_table(
    const PageSurface& surface, const WesternViewModel& view) {
    const bool transit = view.transit.has_value();
    const bool progression = !view.progression_rows.empty();
    const bool composite = !view.composite_rows.empty();
    const bool relationship = !view.relationship_rows.empty();
    const bool solar_arc = !view.solar_arc_rows.empty();
    std::vector<WesternAspectRow> progression_aspects;
    std::vector<WesternAspectRow> transit_aspects;
    const std::vector<WesternAspectRow>* aspect_rows = &view.aspects;
    if (progression) {
        progression_aspects = view.aspects;
        progression_aspects.insert(
            progression_aspects.end(),
            view.progression_cross_aspects.begin(),
            view.progression_cross_aspects.end());
        aspect_rows = &progression_aspects;
    } else if (solar_arc) {
        aspect_rows = &view.solar_arc_aspects;
    } else if (transit) {
        transit_aspects = view.transit_aspects;
        transit_aspects.insert(transit_aspects.end(),
                               view.transit_own_aspects.begin(),
                               view.transit_own_aspects.end());
        aspect_rows = &transit_aspects;
    } else if (relationship) {
        aspect_rows = &view.relationship_aspects;
    }
    const auto& aspects = *aspect_rows;
    std::string heading;
    if (progression) {
        heading = "推运相位（自身 " +
                  std::to_string(view.aspects.size()) + " · 跨盘 " +
                  std::to_string(view.progression_cross_aspects.size()) +
                  "）";
    } else if (transit) {
        heading = "流年相位（跨盘 " +
                  std::to_string(view.transit_aspects.size()) +
                  " · 自身 " +
                  std::to_string(view.transit_own_aspects.size()) + "）";
    } else {
        std::string filter_suffix;
        if (relationship && !view.relationship_filter_label.empty()) {
            filter_suffix =
                " · 筛选 " + view.relationship_filter_label;
        }
        heading =
            (solar_arc ? "太阳弧相位（"
                     : composite ? "组合相位（"
                     : relationship ? "跨盘相位（" : "主要相位（") +
            std::to_string(aspects.size()) + filter_suffix + "）";
    }
    if (const auto result = draw_section_heading(
            surface, kRightX, 354.0f, kRightWidth, heading);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    TextStyle header;
    TextStyle note;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 10.4f, false,
            header);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 10.8f, false, note);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    constexpr float kHeaderTop = 382.0f;
    constexpr float kHeaderHeight = 18.0f;
    if (const auto result = surface.text_row(
            kRightX, kHeaderTop, kHeaderHeight,
            solar_arc ? "太阳弧→本命 相位 角距/容许度"
            : progression ? "自身 / 推→本命 相位 角距/容许度"
            : transit ? "跨盘 / 流年自身 相位 角距/容许度"
                    : relationship
                          ? "第一盘→第二盘 相位 角距/容许度"
                          : "星曜 相位 角距/容许度",
            header);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    Color border;
    if (const auto result = surface.color(ThemeColor::border, border);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.fill(
            kRightX, 400.0f, kRightWidth, 0.7f, border);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    constexpr float kRowTop = 404.0f;
    const std::size_t columns =
        (transit || relationship || progression || solar_arc) &&
                aspects.size() > 48 ? 3 : 2;
    const std::size_t rows_per_column =
        aspects.empty()
            ? 1
            : (aspects.size() + columns - 1) / columns;
    constexpr float kAvailableBottom = 830.0f;
    const float row_height =
        aspects.empty()
            ? 18.0f
            : std::min(
                  18.0f,
                  (kAvailableBottom - kRowTop) /
                      static_cast<float>(rows_per_column));
    const float font_size = std::min(
        (transit || relationship || progression || solar_arc) &&
                columns == 3
            ? 9.4f : 10.8f,
        row_height * 0.62f);
    TextStyle body;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text, font_size, false, body);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (aspects.empty()) {
        return surface.text_row(
            kRightX, kRowTop, row_height,
            solar_arc ? "无太阳弧相位。"
            : transit ? "无流年相位。"
                    : progression ? "无推运相位。"
                    : relationship ? "无跨盘相位。"
                                  : "本盘无主要相位。",
            note);
    }
    const float column_width =
        kRightWidth / static_cast<float>(columns);
    for (std::size_t index = 0; index < aspects.size(); ++index) {
        const std::size_t column = index / rows_per_column;
        const std::size_t row_in_column = index % rows_per_column;
        const float top =
            kRowTop + row_height * static_cast<float>(row_in_column);
        const float x =
            kRightX + column_width * static_cast<float>(column);
        if (const auto result = surface.text_row(
                x, top, row_height, aspects[index].text, body);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    return LIBLIUI_RESULT_OK;
}

[[nodiscard]] libliui_result draw_western_page_at(
    const Canvas& canvas, const WesternViewModel& view, const Theme& theme,
    float offset_x, float offset_y, float scale,
    std::vector<WheelTipRegion>* regions = nullptr) {
    const PageSurface surface(canvas, theme, offset_x, offset_y, scale);
    if (const auto result = draw_header(surface, view);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_western_wheel_at(
            canvas, view, theme, offset_x + kWheelCx * scale,
            offset_y + kWheelCy * scale, kWheelRadius * scale, scale,
            regions);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_info_block(surface, view);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_house_table(surface, view);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_notes(surface, view);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result =
            draw_rows_block(surface, view.return_rows, "返照");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result =
            draw_rows_block(surface, view.transit_rows, "流年");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result =
            draw_rows_block(surface, view.progression_rows, "推运");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result =
            draw_rows_block(surface, view.composite_rows, "组合");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result =
            draw_rows_block(surface, view.solar_arc_rows, "太阳弧");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result =
            draw_rows_block(surface, view.relationship_rows, "关系");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (!view.relationship_rows.empty()) {
        if (const auto result = draw_relationship_body_table(surface, view);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    } else if (const auto result = draw_body_table(surface, view);
               result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_aspect_table(surface, view);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    return draw_footer(surface, view);
}

constexpr std::array<float, 2> kComparisonColumnX = {30.0f, 840.0f};
constexpr std::array<float, 2> kComparisonWheelCx = {420.0f, 1230.0f};
constexpr float kComparisonColumnWidth = 780.0f;
constexpr float kComparisonWheelCy = 330.0f;
constexpr float kComparisonWheelRadius = 235.0f;
constexpr float kComparisonWheelScale = 0.632f;

[[nodiscard]] libliui_result draw_comparison_header(
    const PageSurface& surface) {
    TextStyle title;
    if (const auto result = surface.style(
            TextRole::title, ThemeColor::text, 24.0f, true, title);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_baseline(
            kLeftX, 42.0f, "比较盘", title);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    float title_width = 0.0f;
    if (const auto result = surface.width("比较盘", title, title_width);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    TextStyle subtitle;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 12.2f, false,
            subtitle);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_baseline(
            kLeftX + title_width + 14.0f, 42.0f,
            "两盘并列 · 各盘独立宫位与相位", subtitle);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    TextStyle hint;
    if (const auto result = surface.style(
            TextRole::body, ThemeColor::text_dim, 11.2f, false,
            hint);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_baseline(
            kContentRight, 42.0f, "第二盘由顶部“第二盘”面板修改", hint,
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

[[nodiscard]] libliui_result draw_comparison_footer(
    const PageSurface& surface, std::string_view footer) {
    Color border;
    if (const auto result = surface.color(ThemeColor::border, border);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.fill(
            kLeftX, 838.0f, kContentRight - kLeftX, 0.8f, border);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    TextStyle style;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 10.6f, false,
            style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    return surface.text_top(
        kLeftX, 846.0f,
        footer.empty() ? std::string_view{"比较盘 · 两盘独立宫位与相位"}
                       : footer,
        style);
}

[[nodiscard]] libliui_result draw_comparison_column(
    const PageSurface& surface, const Canvas& canvas, const Theme& theme,
    const WesternComparisonViewModel& comparison, std::size_t index,
    float offset_x, float offset_y, float scale,
    std::vector<WheelTipRegion>* body_regions = nullptr) {
    const WesternViewModel& view =
        index == 0 ? comparison.first : comparison.second;
    const float column_x = kComparisonColumnX[index];
    const float center_x = kComparisonWheelCx[index];

    TextStyle part_label;
    if (const auto result = surface.style(
            TextRole::label, ThemeColor::accent, 13.0f, true,
            part_label);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_top(
            center_x, 68.0f, index == 0 ? "第一盘" : "第二盘",
            part_label, TextAnchor::center);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = draw_western_wheel_at(
            canvas, view, theme, offset_x + center_x * scale,
            offset_y + kComparisonWheelCy * scale,
            kComparisonWheelRadius * scale,
            scale * kComparisonWheelScale, body_regions,
            index == 0 ? "第一盘 ·" : "第二盘 ·");
        result != LIBLIUI_RESULT_OK) {
        return result;
    }

    TextStyle info;
    TextStyle info_dim;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text, 9.8f, false, info);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 9.8f, false,
            info_dim);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    const std::size_t row_base = index * 2;
    if (row_base + 1 < comparison.rows.size()) {
        if (const auto result = surface.text_row(
                center_x, 571.0f, 14.0f,
                comparison.rows[row_base].value, info,
                TextAnchor::center);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = surface.text_row(
                center_x, 587.0f, 14.0f,
                comparison.rows[row_base + 1].value, info_dim,
                TextAnchor::center);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }

    TextStyle header;
    TextStyle sign_style;
    TextStyle house_style;
    TextStyle speed_style;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 9.4f, false,
            header);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text, 10.0f, false,
            sign_style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 9.8f, false,
            house_style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 9.6f, false,
            speed_style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    constexpr float kTableHeaderTop = 604.0f;
    constexpr float kTableHeaderHeight = 14.0f;
    constexpr float kTableRowTop = 624.0f;
    constexpr float kTableRowHeight = 16.0f;
    constexpr float kNameX = 0.0f;
    constexpr float kSignX = 52.0f;
    constexpr float kHouseX = 225.0f;
    constexpr float kSpeedX = 285.0f;
    if (const auto result = surface.text_row(
            column_x + kNameX, kTableHeaderTop, kTableHeaderHeight,
            "曜", header);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_row(
            column_x + kSignX, kTableHeaderTop, kTableHeaderHeight,
            "星座度数", header);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_row(
            column_x + kHouseX, kTableHeaderTop, kTableHeaderHeight,
            "宫位", header);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_row(
            column_x + kSpeedX, kTableHeaderTop, kTableHeaderHeight,
            "速度", header);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    Color border;
    if (const auto result = surface.color(ThemeColor::border, border);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.fill(
            column_x, 620.0f, kComparisonColumnWidth, 0.6f, border);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    for (std::size_t body_index = 0;
         body_index < western::kBodyCount; ++body_index) {
        const WesternBodyRow& row = view.bodies[body_index];
        const float top =
            kTableRowTop +
            kTableRowHeight * static_cast<float>(body_index);
        TextStyle name_style;
        if (const auto result = surface.style(
                TextRole::label, body_color(row.body), 10.5f, true,
                name_style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        TextStyle row_speed = speed_style;
        if (row.retrograde) {
            row_speed = TextStyle{};
            if (const auto result = surface.style(
                    TextRole::caption, ThemeColor::accent, 9.6f, false,
                    row_speed);
                result != LIBLIUI_RESULT_OK) {
                return result;
            }
        }
        if (const auto result = surface.text_row(
                column_x + kNameX, top, kTableRowHeight, row.name,
                name_style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = surface.text_row(
                column_x + kSignX, top, kTableRowHeight,
                row.sign_degree, sign_style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = surface.text_row(
                column_x + kHouseX, top, kTableRowHeight, row.house,
                house_style);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        if (const auto result = surface.text_row(
                column_x + kSpeedX, top, kTableRowHeight, row.speed,
                row_speed);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    constexpr float kAspectX = 420.0f;
    constexpr float kAspectWidth = 350.0f;
    constexpr float kAspectRowTop = 624.0f;
    constexpr float kAspectRowBottom = 786.0f;
    TextStyle aspect_heading;
    if (const auto result = surface.style(
            TextRole::label, ThemeColor::accent, 10.4f, true,
            aspect_heading);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_row(
            column_x + kAspectX, kTableHeaderTop, kTableHeaderHeight,
            "盘内相位（" + std::to_string(view.aspects.size()) + "）",
            aspect_heading);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (!view.aspects.empty()) {
        const std::size_t count = view.aspects.size();
        const std::size_t columns =
            count > 32 ? 4 : (count > 12 ? 3 : 2);
        const std::size_t rows_per_column =
            (count + columns - 1) / columns;
        const float row_height = std::min(
            18.0f, (kAspectRowBottom - kAspectRowTop) /
                       static_cast<float>(rows_per_column));
        const float font_size =
            std::min(10.4f, row_height * 0.62f);
        TextStyle aspect_body;
        if (const auto result = surface.style(
                TextRole::caption, ThemeColor::text, font_size,
                false, aspect_body);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
        const float aspect_column_width =
            kAspectWidth / static_cast<float>(columns);
        for (std::size_t index = 0; index < count; ++index) {
            const std::size_t column = index / rows_per_column;
            const std::size_t row = index % rows_per_column;
            const float top =
                kAspectRowTop +
                row_height * static_cast<float>(row);
            const float left =
                column_x + kAspectX +
                aspect_column_width *
                    static_cast<float>(column);
            if (const auto result = surface.text_row(
                    left, top, row_height,
                    view.aspects[index].text, aspect_body);
                result != LIBLIUI_RESULT_OK) {
                return result;
            }
        }
    }
    TextStyle footer;
    if (const auto result = surface.style(
            TextRole::caption, ThemeColor::text_dim, 8.8f, false,
            footer);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.text_row(
            center_x, 796.0f, 12.0f, view.footer, footer,
            TextAnchor::center);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    return LIBLIUI_RESULT_OK;
}

struct WesternTipCandidate {
    double longitude_deg = 0.0;
    float marker_radius = 0.0f;
    std::string text;
};

[[nodiscard]] std::string western_body_tip_text(
    const WesternBodyRow& row, std::string_view prefix) {
    std::string tip;
    if (!prefix.empty()) {
        tip = std::string{prefix} + " ";
    }
    tip += row.name;
    if (!row.sign_degree.empty()) {
        tip += " · " + row.sign_degree;
    }
    if (!row.house.empty()) {
        tip += " · " + row.house;
    }
    if (!row.speed.empty() && row.speed != "—") {
        tip += " · " + row.speed;
    }
    return tip;
}

[[nodiscard]] std::optional<std::string>
western_wheel_body_tip_at(const WesternViewModel& view, float cx,
                          float cy, float radius, float scale, float x,
                          float y) {
    if (!(radius > 0.0f) || !(scale > 0.0f) ||
        !std::isfinite(cx) || !std::isfinite(cy) ||
        !std::isfinite(x) || !std::isfinite(y)) {
        return std::nullopt;
    }
    std::vector<WesternTipCandidate> candidates;
    const auto add_rows = [&](const auto& rows, float marker_radius,
                              std::string_view prefix) {
        for (const WesternBodyRow& row : rows) {
            candidates.push_back(WesternTipCandidate{
                row.wheel_longitude_deg, marker_radius,
                western_body_tip_text(row, prefix)});
        }
    };
    const auto add_fortune = [&](bool available, double longitude_deg,
                                 float marker_radius,
                                 std::string_view prefix,
                                 std::string_view text) {
        if (!available || text.empty()) {
            return;
        }
        std::string tip;
        if (!prefix.empty()) {
            tip = std::string{prefix} + " ";
        }
        tip += "福 · " + std::string{text};
        candidates.push_back(
            WesternTipCandidate{longitude_deg, marker_radius,
                                std::move(tip)});
    };
    const bool transit = view.transit.has_value();
    const bool relationship = !view.relationship_rows.empty();
    const bool progression = !view.progression_rows.empty();
    const bool solar_arc = !view.solar_arc_rows.empty();
    const bool double_wheel =
        transit || relationship || progression || solar_arc;
    if (double_wheel) {
        const auto& inner_rows =
            progression ? view.progression_natal_bodies : view.bodies;
        add_rows(inner_rows, radius * 0.60f, "内圈");
        if (progression) {
            add_fortune(
                view.progression_natal_fortune_available,
                view.progression_natal_fortune_longitude_deg,
                radius * 0.60f, "内圈",
                view.progression_natal_fortune);
        } else {
            add_fortune(view.fortune_available,
                        view.fortune_longitude_deg, radius * 0.60f,
                        "内圈", view.fortune);
        }
        std::string_view outer_prefix = "外圈";
        if (progression) {
            outer_prefix = "外圈 推运";
        } else if (transit) {
            outer_prefix = "外圈 流年";
        } else if (relationship) {
            outer_prefix = "外圈 关系";
        } else if (solar_arc) {
            outer_prefix = "外圈 太阳弧";
        }
        const auto& outer_rows =
            progression ? view.bodies
            : transit ? view.transit_bodies
            : relationship ? view.relationship_bodies
                           : view.solar_arc_bodies;
        add_rows(outer_rows, radius * 0.74f, outer_prefix);
        if (progression) {
            add_fortune(view.fortune_available,
                        view.fortune_longitude_deg, radius * 0.74f,
                        outer_prefix, view.fortune);
        } else if (transit) {
            add_fortune(view.transit_own_fortune_available,
                        view.transit_own_fortune_longitude_deg,
                        radius * 0.74f, outer_prefix,
                        view.transit_own_fortune);
        } else if (relationship) {
            add_fortune(view.relationship_partner_fortune_available,
                        view.relationship_partner_fortune_longitude_deg,
                        radius * 0.74f, outer_prefix,
                        view.relationship_partner_fortune);
        }
    } else {
        add_rows(view.bodies, radius * 0.71f, {});
        add_fortune(view.fortune_available, view.fortune_longitude_deg,
                    radius * 0.71f, {}, view.fortune);
    }
    const double ascendant = view.chart.angles.ascendant_deg;
    const float hit_radius =
        std::max(8.0f / scale, radius * 0.02f);
    int best_index = -1;
    float best_distance = hit_radius;
    for (std::size_t index = 0; index < candidates.size(); ++index) {
        const WesternTipCandidate& candidate = candidates[index];
        const double theta_deg =
            angle_from_lambda(candidate.longitude_deg, ascendant);
        const Point dot = point_at(cx, cy, candidate.marker_radius,
                                   theta_deg);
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
    return candidates[static_cast<std::size_t>(best_index)].text;
}

std::optional<std::string> western_wheel_ring_tip_at(
    const WesternViewModel& view, float cx, float cy, float radius,
    float scale, float x, float y) {
    if (!(radius > 0.0f) || !(scale > 0.0f) ||
        !std::isfinite(cx) || !std::isfinite(cy) ||
        !std::isfinite(x) || !std::isfinite(y)) {
        return std::nullopt;
    }
    const double dx = static_cast<double>(x) - cx;
    const double dy = static_cast<double>(y) - cy;
    const double distance = std::hypot(dx, dy);
    if (!(distance > 0.0) || distance > radius) {
        return std::nullopt;
    }
    double theta = std::atan2(dx, -dy) * 180.0 / kPi;
    if (theta < 0.0) {
        theta += 360.0;
    }
    const double ascendant = view.chart.angles.ascendant_deg;
    const double lambda =
        normalize_degrees(270.0 + ascendant - theta);
    if (distance >= radius * 0.83f) {
        const std::size_t sign_index =
            static_cast<std::size_t>(
                std::floor(normalize_degrees(lambda) / 30.0)) %
            western::kZodiacSignCount;
        const auto sign =
            static_cast<western::ZodiacSign>(sign_index);
        const EarthlyBranch branch = kSignBranches[sign_index];
        const auto ruler = branch_ruler(branch);
        if (!ruler) {
            return std::nullopt;
        }
        return "星座 · " +
               std::string{western::zodiac_sign_name(sign)} +
               " · 宫支 " + std::string{branch_name(branch)} +
               " · 宫主 " + std::string{chart_body_name(*ruler)} +
               " · 卦 " + std::string{branch_trigram(branch)};
    }
    if (!(distance >= radius * 0.74f)) {
        return std::nullopt;
    }
    for (std::size_t index = 0; index < western::kHouseCount; ++index) {
        const double start =
            view.chart.houses.cusp_longitudes_deg[index];
        const double next =
            view.chart.houses.cusp_longitudes_deg[
                (index + 1) % western::kHouseCount];
        const double width = normalize_degrees(next - start);
        if (width <= 0.0) {
            continue;
        }
        if (normalize_degrees(lambda - start) > width + 1e-9) {
            continue;
        }
        const double cusp = normalize_degrees(start);
        const std::size_t sign_index =
            static_cast<std::size_t>(cusp / 30.0) %
            western::kZodiacSignCount;
        const EarthlyBranch branch = kSignBranches[sign_index];
        const auto ruler = branch_ruler(branch);
        if (!ruler) {
            return std::nullopt;
        }
        return "宫位 · " +
               std::string{house_name(static_cast<House>(index))} +
               " · 宫头 " + view.houses[index].value +
               " · 宫支 " + std::string{branch_name(branch)} +
               " · 宫主 " + std::string{chart_body_name(*ruler)} +
               " · 卦 " + std::string{branch_trigram(branch)};
    }
    return std::nullopt;
}

std::optional<std::string> western_wheel_angle_tip_at(
    const WesternViewModel& view, float cx, float cy, float radius,
    float scale, float x, float y) {
    if (!(radius > 0.0f) || !(scale > 0.0f) ||
        !std::isfinite(cx) || !std::isfinite(cy) ||
        !std::isfinite(x) || !std::isfinite(y)) {
        return std::nullopt;
    }
    const double ascendant = view.chart.angles.ascendant_deg;
    struct AngleMarker {
        double longitude_deg = 0.0;
        std::string_view label;
        std::string_view text;
    };
    const std::array<AngleMarker, 2> markers = {{
        {ascendant, "上升", view.ascendant},
        {view.chart.angles.midheaven_deg, "中天", view.midheaven},
    }};
    const float hit_radius =
        std::max(8.0f / scale, radius * 0.02f);
    int best_index = -1;
    float best_distance = hit_radius;
    for (std::size_t index = 0; index < markers.size(); ++index) {
        if (markers[index].text.empty()) {
            continue;
        }
        const double theta = angle_from_lambda(
            markers[index].longitude_deg, ascendant);
        for (const float factor : {0.36f, 0.40f}) {
            const Point point =
                point_at(cx, cy, radius * factor, theta);
            const float dx = x - point.x;
            const float dy = y - point.y;
            const float distance = std::sqrt(dx * dx + dy * dy);
            if (distance <= best_distance) {
                best_distance = distance;
                best_index = static_cast<int>(index);
            }
        }
    }
    if (best_index < 0) {
        return std::nullopt;
    }
    const AngleMarker& marker =
        markers[static_cast<std::size_t>(best_index)];
    return std::string{marker.label} + " · " +
           std::string{marker.text};
}

std::optional<std::string> western_wheel_center_tip_at(
    const WesternViewModel& view, float cx, float cy, float radius,
    float scale, float x, float y) {
    if (!(radius > 0.0f) || !(scale > 0.0f) ||
        !std::isfinite(cx) || !std::isfinite(cy) ||
        !std::isfinite(x) || !std::isfinite(y)) {
        return std::nullopt;
    }
    if (std::hypot(static_cast<double>(x) - cx,
                   static_cast<double>(y) - cy) >
        static_cast<double>(radius * 0.10f)) {
        return std::nullopt;
    }
    std::string tip = "中心";
    if (!view.subtitle.empty()) {
        tip += " · " + view.subtitle;
    }
    if (!view.ascendant.empty()) {
        tip += " · 上升 " + view.ascendant;
    }
    if (!view.midheaven.empty()) {
        tip += " · 中天 " + view.midheaven;
    }
    if (view.fortune_available && !view.fortune.empty()) {
        tip += " · 福点 " + view.fortune;
    }
    return tip;
}

[[nodiscard]] double point_segment_distance(
    const Point& point, const Point& from, const Point& to) noexcept {
    const double dx = static_cast<double>(to.x) - from.x;
    const double dy = static_cast<double>(to.y) - from.y;
    const double length_sq = dx * dx + dy * dy;
    if (!(length_sq > 0.0)) {
        return std::hypot(static_cast<double>(point.x) - from.x,
                          static_cast<double>(point.y) - from.y);
    }
    double t = ((static_cast<double>(point.x) - from.x) * dx +
                (static_cast<double>(point.y) - from.y) * dy) /
               length_sq;
    t = std::clamp(t, 0.0, 1.0);
    const double nearest_x = from.x + dx * t;
    const double nearest_y = from.y + dy * t;
    return std::hypot(static_cast<double>(point.x) - nearest_x,
                      static_cast<double>(point.y) - nearest_y);
}

std::optional<std::string> western_wheel_aspect_tip_at(
    const WesternViewModel& view, float cx, float cy, float radius,
    float scale, float x, float y) {
    if (!(radius > 0.0f) || !(scale > 0.0f) ||
        !std::isfinite(cx) || !std::isfinite(cy) ||
        !std::isfinite(x) || !std::isfinite(y)) {
        return std::nullopt;
    }
    const float aspect_radius = radius * 0.40f;
    if (std::hypot(static_cast<double>(x) - cx,
                   static_cast<double>(y) - cy) >
        static_cast<double>(aspect_radius)) {
        return std::nullopt;
    }
    struct Segment {
        Point from;
        Point to;
        std::string text;
    };
    std::vector<Segment> segments;
    const double ascendant = view.chart.angles.ascendant_deg;
    const auto add_segment = [&](double first_longitude,
                                 double second_longitude,
                                 const std::string& row_text) {
        if (row_text.empty()) {
            return;
        }
        const double first_theta =
            angle_from_lambda(first_longitude, ascendant);
        const double second_theta =
            angle_from_lambda(second_longitude, ascendant);
        if (std::abs(std::remainder(first_theta - second_theta,
                                    360.0)) < 1e-6) {
            return;
        }
        segments.push_back(Segment{
            point_at(cx, cy, aspect_radius, first_theta),
            point_at(cx, cy, aspect_radius, second_theta),
            "相位 · " + row_text,
        });
    };
    const bool transit = view.transit.has_value();
    const bool relationship = !view.relationship_rows.empty();
    const bool solar_arc = !view.solar_arc_rows.empty();
    const bool progression = !view.progression_rows.empty();
    if (transit) {
        if (view.transit) {
            for (std::size_t index = 0;
                 index < view.transit->aspects.size() &&
                 index < view.transit_aspects.size();
                 ++index) {
                const western::TransitAspect& aspect =
                    view.transit->aspects[index];
                const western::TransitBodyPosition* first =
                    find_transit_body(*view.transit,
                                      aspect.transit_body);
                const western::BodyPosition* second =
                    find_body(view.chart, aspect.natal_body);
                if (first == nullptr || second == nullptr) {
                    continue;
                }
                add_segment(first->ecliptic.longitude_deg,
                            second->ecliptic.longitude_deg,
                            view.transit_aspects[index].text);
            }
        }
    } else if (relationship) {
        for (std::size_t index = 0;
             index < view.relationship_lines.size() &&
             index < view.relationship_aspects.size();
             ++index) {
            const WesternRelationshipLine& line =
                view.relationship_lines[index];
            const WesternBodyRow* base =
                find_display_body(view.bodies, line.base_body);
            const WesternBodyRow* partner = find_display_body(
                view.relationship_bodies, line.partner_body);
            if (base == nullptr || partner == nullptr) {
                continue;
            }
            add_segment(base->wheel_longitude_deg,
                        partner->wheel_longitude_deg,
                        view.relationship_aspects[index].text);
        }
    } else if (solar_arc) {
        for (std::size_t index = 0;
             index < view.solar_arc_lines.size() &&
             index < view.solar_arc_aspects.size();
             ++index) {
            const WesternSolarArcLine& line =
                view.solar_arc_lines[index];
            const WesternBodyRow* natal =
                find_display_body(view.bodies, line.natal_body);
            const WesternBodyRow* directed = find_display_body(
                view.solar_arc_bodies, line.directed_body);
            if (natal == nullptr || directed == nullptr) {
                continue;
            }
            add_segment(natal->wheel_longitude_deg,
                        directed->wheel_longitude_deg,
                        view.solar_arc_aspects[index].text);
        }
    } else {
        for (std::size_t index = 0;
             index < view.chart.aspects.size() &&
             index < view.aspects.size();
             ++index) {
            const western::Aspect& aspect =
                view.chart.aspects[index];
            const western::BodyPosition* first =
                find_body(view.chart, aspect.first);
            const western::BodyPosition* second =
                find_body(view.chart, aspect.second);
            if (first == nullptr || second == nullptr) {
                continue;
            }
            add_segment(first->ecliptic.longitude_deg,
                        second->ecliptic.longitude_deg,
                        view.aspects[index].text);
        }
        if (progression) {
            for (std::size_t index = 0;
                 index < view.progression_lines.size() &&
                 index < view.progression_cross_aspects.size();
                 ++index) {
                const WesternProgressedLine& line =
                    view.progression_lines[index];
                const WesternBodyRow* progressed =
                    find_display_body(view.bodies,
                                      line.progressed_body);
                const WesternBodyRow* natal = find_display_body(
                    view.progression_natal_bodies,
                    line.natal_body);
                if (progressed == nullptr || natal == nullptr) {
                    continue;
                }
                add_segment(
                    progressed->wheel_longitude_deg,
                    natal->wheel_longitude_deg,
                    view.progression_cross_aspects[index].text);
            }
        }
    }
    if (segments.empty()) {
        return std::nullopt;
    }
    const Point clicked{x, y};
    const float hit_radius = std::max(6.0f / scale, radius * 0.015f);
    float best_distance = hit_radius;
    int best_index = -1;
    for (std::size_t index = 0; index < segments.size(); ++index) {
        const float distance = static_cast<float>(
            point_segment_distance(
                clicked, segments[index].from, segments[index].to));
        if (distance <= best_distance) {
            best_distance = distance;
            best_index = static_cast<int>(index);
        }
    }
    if (best_index < 0) {
        return std::nullopt;
    }
    return segments[static_cast<std::size_t>(best_index)].text;
}

}  // namespace

std::optional<std::string> western_ring_tip_at(
    const WesternViewModel& view, const libliui::core::Rect& area,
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
    return western_wheel_ring_tip_at(
        view, kWheelCx, kWheelCy, kWheelRadius, viewport.scale,
        page_x, page_y);
}

std::optional<std::string> western_angle_tip_at(
    const WesternViewModel& view, const libliui::core::Rect& area,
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
    return western_wheel_angle_tip_at(
        view, kWheelCx, kWheelCy, kWheelRadius, viewport.scale,
        page_x, page_y);
}

std::optional<std::string> western_center_tip_at(
    const WesternViewModel& view, const libliui::core::Rect& area,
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
    return western_wheel_center_tip_at(
        view, kWheelCx, kWheelCy, kWheelRadius, viewport.scale,
        page_x, page_y);
}

std::optional<std::string> western_aspect_tip_at(
    const WesternViewModel& view, const libliui::core::Rect& area,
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
    return western_wheel_aspect_tip_at(
        view, kWheelCx, kWheelCy, kWheelRadius, viewport.scale,
        page_x, page_y);
}

std::optional<std::string> western_body_tip_at(
    const WesternViewModel& view, const libliui::core::Rect& area,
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
    return western_wheel_body_tip_at(
        view, kWheelCx, kWheelCy, kWheelRadius, viewport.scale,
        page_x, page_y);
}

std::optional<std::string> western_comparison_body_tip_at(
    const WesternComparisonViewModel& view,
    const libliui::core::Rect& area, float x, float y) {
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
    for (std::size_t index = 0; index < 2; ++index) {
        const WesternViewModel& chart =
            index == 0 ? view.first : view.second;
        if (const auto tip = western_wheel_body_tip_at(
                chart, kComparisonWheelCx[index],
                kComparisonWheelCy, kComparisonWheelRadius,
                viewport.scale, page_x, page_y)) {
            return std::string{index == 0 ? "第一盘" : "第二盘"} +
                   " · " + *tip;
        }
    }
    return std::nullopt;
}

std::optional<std::string> western_comparison_ring_tip_at(
    const WesternComparisonViewModel& view,
    const libliui::core::Rect& area, float x, float y) {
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
    for (std::size_t index = 0; index < 2; ++index) {
        const WesternViewModel& chart =
            index == 0 ? view.first : view.second;
        if (const auto tip = western_wheel_ring_tip_at(
                chart, kComparisonWheelCx[index],
                kComparisonWheelCy, kComparisonWheelRadius,
                viewport.scale, page_x, page_y)) {
            return std::string{index == 0 ? "第一盘" : "第二盘"} +
                   " · " + *tip;
        }
    }
    return std::nullopt;
}

std::optional<std::string> western_comparison_angle_tip_at(
    const WesternComparisonViewModel& view,
    const libliui::core::Rect& area, float x, float y) {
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
    for (std::size_t index = 0; index < 2; ++index) {
        const WesternViewModel& chart =
            index == 0 ? view.first : view.second;
        if (const auto tip = western_wheel_angle_tip_at(
                chart, kComparisonWheelCx[index],
                kComparisonWheelCy, kComparisonWheelRadius,
                viewport.scale, page_x, page_y)) {
            return std::string{index == 0 ? "第一盘" : "第二盘"} +
                   " · " + *tip;
        }
    }
    return std::nullopt;
}

std::optional<std::string> western_comparison_center_tip_at(
    const WesternComparisonViewModel& view,
    const libliui::core::Rect& area, float x, float y) {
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
    for (std::size_t index = 0; index < 2; ++index) {
        const WesternViewModel& chart =
            index == 0 ? view.first : view.second;
        if (const auto tip = western_wheel_center_tip_at(
                chart, kComparisonWheelCx[index],
                kComparisonWheelCy, kComparisonWheelRadius,
                viewport.scale, page_x, page_y)) {
            return std::string{index == 0 ? "第一盘" : "第二盘"} +
                   " · " + *tip;
        }
    }
    return std::nullopt;
}

std::optional<std::string> western_comparison_aspect_tip_at(
    const WesternComparisonViewModel& view,
    const libliui::core::Rect& area, float x, float y) {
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
    for (std::size_t index = 0; index < 2; ++index) {
        const WesternViewModel& chart =
            index == 0 ? view.first : view.second;
        if (const auto tip = western_wheel_aspect_tip_at(
                chart, kComparisonWheelCx[index],
                kComparisonWheelCy, kComparisonWheelRadius,
                viewport.scale, page_x, page_y)) {
            return std::string{index == 0 ? "第一盘" : "第二盘"} +
                   " · " + *tip;
        }
    }
    return std::nullopt;
}

libliui_result draw_western_page(const Canvas& canvas,
                                 const libliui::core::Rect& area,
                                 const WesternViewModel& view,
                                 const Theme& theme,
                                 std::vector<WheelTipRegion>* regions) {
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
    return draw_western_page_at(canvas, view, theme, area.x + viewport.x,
                                area.y + viewport.y, viewport.scale,
                                regions);
}

libliui_result draw_western_comparison_page(
    const Canvas& canvas, const libliui::core::Rect& area,
    const WesternComparisonViewModel& view, const Theme& theme,
    std::vector<WheelTipRegion>* body_regions) {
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
    const float offset_x = area.x + viewport.x;
    const float offset_y = area.y + viewport.y;
    const PageSurface surface(canvas, theme, offset_x, offset_y,
                              viewport.scale);
    if (const auto result = draw_comparison_header(surface);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    for (std::size_t index = 0; index < 2; ++index) {
        if (const auto result = draw_comparison_column(
                surface, canvas, theme, view, index, offset_x, offset_y,
                viewport.scale, body_regions);
            result != LIBLIUI_RESULT_OK) {
            return result;
        }
    }
    return draw_comparison_footer(surface, view.footer);
}

}  // namespace qizheng::app
