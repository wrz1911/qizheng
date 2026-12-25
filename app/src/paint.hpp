#pragma once

#include <cstdint>
#include <expected>
#include <string_view>

#include "libliui/core/canvas.hpp"
#include "libliui/ui/canvas.hpp"
#include "libliui/ui/theme.hpp"

namespace qizheng::app {

/// 盘面中的自定义浅色底与线条使用的固定颜色。
[[nodiscard]] inline constexpr libliui::core::Color rgb(
    unsigned value) noexcept {
    return {static_cast<float>((value >> 16) & 0xffu) / 255.0f,
            static_cast<float>((value >> 8) & 0xffu) / 255.0f,
            static_cast<float>(value & 0xffu) / 255.0f, 1.0f};
}

template <typename T, typename E>
[[nodiscard]] libliui_result as_result(
    const std::expected<T, E>& result) noexcept {
    return result ? LIBLIUI_RESULT_OK : result.error().code;
}

enum class TextAnchor { start, center, end };

/// 以偏移和比例把页面坐标换算到窗口坐标，字号与线宽同步缩放。
class PageSurface {
public:
    PageSurface(const libliui::core::Canvas& canvas,
                const libliui::ui::Theme& theme, float offset_x,
                float offset_y, float scale)
        : canvas_(canvas), theme_(theme), offset_x_(offset_x),
          offset_y_(offset_y), scale_(scale) {}

    [[nodiscard]] libliui_result color(libliui::ui::ThemeColor token,
                                       libliui::core::Color& out) const;

    [[nodiscard]] libliui_result style(libliui::ui::TextRole role,
                                       libliui::ui::ThemeColor token,
                                       float size, bool bold,
                                       libliui::core::TextStyle& out) const;

    [[nodiscard]] libliui_result width(
        std::string_view text, const libliui::core::TextStyle& style,
        float& out) const;

    [[nodiscard]] libliui_result fill(float x, float y, float width,
                                      float height,
                                      libliui::core::Color value) const;

    [[nodiscard]] libliui_result text_top(
        float anchor_x, float top, std::string_view text,
        const libliui::core::TextStyle& style,
        TextAnchor anchor = TextAnchor::start) const;

    [[nodiscard]] libliui_result text_row(
        float anchor_x, float top, float height, std::string_view text,
        const libliui::core::TextStyle& style,
        TextAnchor anchor = TextAnchor::start) const;

    [[nodiscard]] libliui_result text_baseline(
        float anchor_x, float baseline, std::string_view text,
        const libliui::core::TextStyle& style,
        TextAnchor anchor = TextAnchor::start) const;

private:
    const libliui::core::Canvas& canvas_;
    const libliui::ui::Theme& theme_;
    float offset_x_ = 0.0f;
    float offset_y_ = 0.0f;
    float scale_ = 1.0f;
};

[[nodiscard]] libliui_result draw_section_heading(
    const PageSurface& surface, float x, float top, float width,
    std::string_view title);

}  // namespace qizheng::app
