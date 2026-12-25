#include "paint.hpp"

#include "libliui/ui/canvas.hpp"

namespace qizheng::app {

libliui_result PageSurface::color(libliui::ui::ThemeColor token,
                                  libliui::core::Color& out) const {
    auto value = theme_.color(token);
    if (!value) {
        return value.error().code;
    }
    out = *value;
    return LIBLIUI_RESULT_OK;
}

libliui_result PageSurface::style(libliui::ui::TextRole role,
                                  libliui::ui::ThemeColor token,
                                  float size, bool bold,
                                  libliui::core::TextStyle& out) const {
    auto value = libliui::ui::text_style(theme_, role, token);
    if (!value) {
        return value.error().code;
    }
    out = *value;
    out.size = size * scale_;
    out.bold = bold;
    return LIBLIUI_RESULT_OK;
}

libliui_result PageSurface::width(std::string_view text,
                                  const libliui::core::TextStyle& style,
                                  float& out) const {
    // 调用方使用页面坐标排版，宽度也按页面坐标返回。
    auto value = canvas_.measure_text(text, style);
    if (!value) {
        return value.error().code;
    }
    out = *value / scale_;
    return LIBLIUI_RESULT_OK;
}

libliui_result PageSurface::fill(float x, float y, float width,
                                 float height,
                                 libliui::core::Color value) const {
    return as_result(canvas_.fill_rect(
        {offset_x_ + x * scale_, offset_y_ + y * scale_,
         width * scale_, height * scale_},
        value));
}

libliui_result PageSurface::text_top(
    float anchor_x, float top, std::string_view text,
    const libliui::core::TextStyle& style, TextAnchor anchor) const {
    auto metrics = canvas_.text_metrics(style);
    if (!metrics) {
        return metrics.error().code;
    }
    return text_baseline(anchor_x, top + metrics->ascent / scale_, text,
                         style, anchor);
}

libliui_result PageSurface::text_row(
    float anchor_x, float top, float height, std::string_view text,
    const libliui::core::TextStyle& style, TextAnchor anchor) const {
    auto metrics = canvas_.text_metrics(style);
    if (!metrics) {
        return metrics.error().code;
    }
    const float ascent = metrics->ascent / scale_;
    const float descent = metrics->descent / scale_;
    const float baseline = top + (height + ascent - descent) * 0.5f;
    return text_baseline(anchor_x, baseline, text, style, anchor);
}

libliui_result PageSurface::text_baseline(
    float anchor_x, float baseline, std::string_view text,
    const libliui::core::TextStyle& style, TextAnchor anchor) const {
    auto measured = canvas_.measure_text(text, style);
    if (!measured) {
        return measured.error().code;
    }
    float x = offset_x_ + anchor_x * scale_;
    if (anchor == TextAnchor::center) {
        x -= *measured * 0.5f;
    } else if (anchor == TextAnchor::end) {
        x -= *measured;
    }
    return as_result(canvas_.draw_text(
        x, offset_y_ + baseline * scale_, text, style));
}

libliui_result draw_section_heading(const PageSurface& surface,
                                    float x, float top, float width,
                                    std::string_view title) {
    libliui::core::Color accent;
    if (const auto result =
            surface.color(libliui::ui::ThemeColor::accent, accent);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result = surface.fill(x, top + 3.0f, 3.0f, 14.0f,
                                          accent);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    libliui::core::TextStyle style;
    if (const auto result = surface.style(
            libliui::ui::TextRole::heading,
            libliui::ui::ThemeColor::text, 15.5f, true, style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    if (const auto result =
            surface.text_top(x + 11.0f, top, title, style);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    libliui::core::Color border;
    if (const auto result =
            surface.color(libliui::ui::ThemeColor::border, border);
        result != LIBLIUI_RESULT_OK) {
        return result;
    }
    return surface.fill(x, top + 24.0f, width, 0.8f, border);
}

}  // namespace qizheng::app
