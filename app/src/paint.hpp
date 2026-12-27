#pragma once

#include <cstdint>
#include <expected>
#include <string_view>

#include "libliui/core/canvas.hpp"
#include "libliui/ui/scaled_surface.hpp"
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
///
/// 通用坐标换算、主题样式与文字/填充委托 libliui 的
/// `ui::ScaledSurface`（libliui 提交 f095687）；本类保留 qizheng app
/// 既有的构造方式与 `libliui_result` 调用接口。构造参数无效时，后续
/// 方法返回对应的错误码。
class PageSurface {
public:
    PageSurface(const libliui::core::Canvas& canvas,
                const libliui::ui::Theme& theme, float offset_x,
                float offset_y, float scale);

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
    std::expected<libliui::ui::ScaledSurface, libliui::core::Error>
        surface_;
};

[[nodiscard]] libliui_result draw_section_heading(
    const PageSurface& surface, float x, float top, float width,
    std::string_view title);

}  // namespace qizheng::app
