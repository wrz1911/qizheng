#include "scene.hpp"

#include "page.hpp"

namespace qizheng::app {

libliui::ui::ThemeColor chart_body_color(ChartBody body) noexcept {
    switch (body) {
        case ChartBody::Sun: return libliui::ui::ThemeColor::fire;
        case ChartBody::Moon: return libliui::ui::ThemeColor::water;
        case ChartBody::Mercury: return libliui::ui::ThemeColor::water;
        case ChartBody::Venus: return libliui::ui::ThemeColor::metal;
        case ChartBody::Mars: return libliui::ui::ThemeColor::fire;
        case ChartBody::Jupiter: return libliui::ui::ThemeColor::wood;
        case ChartBody::Saturn: return libliui::ui::ThemeColor::earth;
        case ChartBody::LuoHou: return libliui::ui::ThemeColor::danger;
        case ChartBody::JiDu: return libliui::ui::ThemeColor::danger;
        case ChartBody::YueBei: return libliui::ui::ThemeColor::accent;
        case ChartBody::ZiQi: return libliui::ui::ThemeColor::accent;
    }
    return libliui::ui::ThemeColor::text;
}

libliui::xun::Scene build_scene() {
    using Scene = libliui::xun::Scene;
    Scene scene;
    scene.root.id = "root";
    scene.root.kind = libliui::xun::Kind::custom;
    scene.root.leaf = "qizheng.page";
    scene.root.layout.width = libliui::xun::SizeSpec::fill();
    scene.root.layout.height = libliui::xun::SizeSpec::fill();
    return scene;
}

bool register_chart_leaves(libliui::xun::DrawResources& resources,
                           const ChartViewModel& view,
                           const libliui::ui::Theme& theme) {
    return resources.leaves.add(
        "qizheng.page",
        [&view, &theme](libliui_core_canvas* target,
                        const libliui::xun::SolvedNode& node)
            -> libliui_result {
            return draw_chart_page(target, node, view, theme);
        });
}

}  // namespace qizheng::app
