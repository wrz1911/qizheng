#include "paint.hpp"

#include "libliui/ui/canvas.hpp"
#include "libliui/ui/scaled_surface.hpp"

namespace qizheng::app {
namespace {

[[nodiscard]] libliui::ui::TextAnchor to_scaled_anchor(
    TextAnchor anchor) noexcept {
    switch (anchor) {
        case TextAnchor::start:
            return libliui::ui::TextAnchor::start;
        case TextAnchor::center:
            return libliui::ui::TextAnchor::center;
        case TextAnchor::end:
            return libliui::ui::TextAnchor::end;
    }
    return libliui::ui::TextAnchor::start;
}

}  // namespace

PageSurface::PageSurface(const libliui::core::Canvas& canvas,
                         const libliui::ui::Theme& theme, float offset_x,
                         float offset_y, float scale)
    : surface_(libliui::ui::ScaledSurface::create(
          canvas, theme, offset_x, offset_y, scale)) {}

libliui_result PageSurface::color(libliui::ui::ThemeColor token,
                                  libliui::core::Color& out) const {
    if (!surface_) {
        return surface_.error().code;
    }
    const auto value = surface_->color(token);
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
    if (!surface_) {
        return surface_.error().code;
    }
    const auto value = surface_->text_style(role, token, size, bold);
    if (!value) {
        return value.error().code;
    }
    out = *value;
    return LIBLIUI_RESULT_OK;
}

libliui_result PageSurface::width(std::string_view text,
                                  const libliui::core::TextStyle& style,
                                  float& out) const {
    if (!surface_) {
        return surface_.error().code;
    }
    const auto value = surface_->measure_width(text, style);
    if (!value) {
        return value.error().code;
    }
    out = *value;
    return LIBLIUI_RESULT_OK;
}

libliui_result PageSurface::fill(float x, float y, float width,
                                 float height,
                                 libliui::core::Color value) const {
    if (!surface_) {
        return surface_.error().code;
    }
    return as_result(surface_->fill(x, y, width, height, value));
}

libliui_result PageSurface::text_top(
    float anchor_x, float top, std::string_view text,
    const libliui::core::TextStyle& style, TextAnchor anchor) const {
    if (!surface_) {
        return surface_.error().code;
    }
    return as_result(surface_->text_top(
        anchor_x, top, text, style, to_scaled_anchor(anchor)));
}

libliui_result PageSurface::text_row(
    float anchor_x, float top, float height, std::string_view text,
    const libliui::core::TextStyle& style, TextAnchor anchor) const {
    if (!surface_) {
        return surface_.error().code;
    }
    return as_result(surface_->text_row(
        anchor_x, top, height, text, style, to_scaled_anchor(anchor)));
}

libliui_result PageSurface::text_baseline(
    float anchor_x, float baseline, std::string_view text,
    const libliui::core::TextStyle& style, TextAnchor anchor) const {
    if (!surface_) {
        return surface_.error().code;
    }
    return as_result(surface_->text_baseline(
        anchor_x, baseline, text, style, to_scaled_anchor(anchor)));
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
