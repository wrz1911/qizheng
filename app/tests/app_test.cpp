#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>

#include <xkbcommon/xkbcommon-keysyms.h>

#include "libliui/core/input.hpp"
#include "libliui/ui/theme.hpp"
#include "libliui/xun.hpp"
#include "interaction.hpp"
#include "scene.hpp"
#include "view_model.hpp"

namespace {

constexpr double kJd = 2461000.5;

constexpr std::array<double, 7> kPlanetLongitudes = {
    238.92189723742902,  // Sun
    246.70085386380748,  // Moon
    237.48469101801797,  // Mercury
    227.6290791220565,   // Venus
    251.92231464532395,  // Mars
    115.00767020241071,  // Jupiter
    355.2033618354534,   // Saturn
};

class StubProvider final : public qizheng::EphemerisProvider {
public:
    std::expected<qizheng::StateVector, std::string>
    barycentric_state(qizheng::Body, double) const override {
        return std::unexpected("stub barycentric state is not used");
    }

    std::expected<qizheng::EclipticPosition, std::string>
    apparent_geocentric_ecliptic(qizheng::Body body,
                                 double) const override {
        double longitude = 0.0;
        switch (body) {
            case qizheng::Body::Sun: longitude = kPlanetLongitudes[0]; break;
            case qizheng::Body::Moon: longitude = kPlanetLongitudes[1]; break;
            case qizheng::Body::Mercury: longitude = kPlanetLongitudes[2]; break;
            case qizheng::Body::Venus: longitude = kPlanetLongitudes[3]; break;
            case qizheng::Body::Mars: longitude = kPlanetLongitudes[4]; break;
            case qizheng::Body::Jupiter: longitude = kPlanetLongitudes[5]; break;
            case qizheng::Body::Saturn: longitude = kPlanetLongitudes[6]; break;
            default: return std::unexpected("unexpected stub body");
        }
        return qizheng::EclipticPosition{longitude, 0.0, 1.0};
    }

    std::expected<qizheng::LunarPoints, std::string>
    lunar_points(double) const override {
        return qizheng::LunarPoints{345.2702251557569,
                                    344.34121337076607,
                                    236.662567000886};
    }
};

bool contains(std::string_view text, std::string_view needle) {
    return text.find(needle) != std::string_view::npos;
}

bool near(double actual, double expected, double tolerance) {
    return std::abs(actual - expected) <= tolerance;
}

libliui::core::KeyEvent key_event(std::uint32_t keysym,
                                  bool pressed = true,
                                  bool repeat = false) {
    libliui::core::KeyEvent event;
    event.keysym = keysym;
    event.pressed = pressed;
    event.repeat = repeat;
    return event;
}

const libliui::xun::Node* find_scene_node(
    const libliui::xun::Node& node, std::string_view id) {
    if (node.id == id) {
        return &node;
    }
    for (const auto& child : node.children) {
        if (const auto* found = find_scene_node(child, id)) {
            return found;
        }
    }
    return nullptr;
}

}  // namespace

int main() {
    int failures = 0;
    StubProvider provider;
    const qizheng::ChartRequest request{
        kJd, kJd, qizheng::EarthlyBranch::Xu};
    const auto view =
        qizheng::app::make_chart_view_model(provider, request);
    if (!view) {
        std::fprintf(stderr, "view model: %s\n", view.error().c_str());
        return 1;
    }

    if (view->chart.life.palace != qizheng::EarthlyBranch::Shen ||
        view->life_palace != "命宫 申" ||
        view->life_degree != "命度 参 1.86 古度" ||
        view->self_palace != "身宫 卯" ||
        view->self_degree != "身度 房 4.74 古度" ||
        view->limit_age != "起限 15 岁" ||
        !contains(view->subtitle, "时支 戌") ||
        !contains(view->footer, "TDB") ||
        !contains(view->footer, "UT1") ||
        !contains(view->footer, "身法 太阴为身")) {
        std::puts("view summary mismatch");
        ++failures;
    }

    const auto& sun = view->rows[0];
    if (sun.name != "日" || sun.house != "奴仆" || sun.branch != "卯" ||
        sun.mansion != "氐" || sun.longitude != "238.92°" ||
        sun.mansion_degree != "13.25" ||
        !near(sun.wheel_longitude_deg, 238.92189723742902, 1e-9)) {
        std::puts("Sun row mismatch");
        ++failures;
    }
    const auto& ziqi = view->rows[10];
    if (ziqi.name != "炁" || ziqi.longitude != "—" ||
        !std::isfinite(ziqi.wheel_longitude_deg) ||
        ziqi.wheel_longitude_deg < 0.0 ||
        ziqi.wheel_longitude_deg >= 360.0) {
        std::puts("ZiQi row mismatch");
        ++failures;
    }
    if (view->rows[0].dignity != "—" ||
        view->rows[1].dignity != "喜" ||
        view->rows[3].dignity != "怒" ||
        view->rows[4].dignity != "垣·庙·乐" ||
        view->rows[5].dignity != "旺·喜" ||
        view->rows[8].dignity != "庙") {
        std::puts("body dignity text mismatch");
        ++failures;
    }
    constexpr std::array<std::string_view, qizheng::kChartBodyCount>
        kBodyNames = {"日", "月", "水", "金", "火", "木",
                      "土", "罗", "计", "孛", "炁"};
    for (std::size_t index = 0; index < view->rows.size(); ++index) {
        const auto& row = view->rows[index];
        if (row.name != kBodyNames[index] || row.house.empty() ||
            row.branch.empty() || row.mansion.empty() ||
            row.mansion_degree.empty()) {
            std::fprintf(stderr, "body row %zu field mismatch\n", index);
            ++failures;
        }
    }

    auto scene = qizheng::app::build_scene(*view);
    if (scene.root.children.size() != 3) {
        std::puts("scene root child count mismatch");
        ++failures;
    }
    const auto* footer_node = find_scene_node(scene.root, "footer");
    if (footer_node == nullptr ||
        !contains(footer_node->text, "身法 太阴为身")) {
        std::puts("scene footer self model mismatch");
        ++failures;
    }
    const auto* wheel_node = find_scene_node(scene.root, "chart.wheel");
    if (wheel_node == nullptr ||
        wheel_node->kind != libliui::xun::Kind::custom ||
        wheel_node->leaf != "qizheng.wheel" ||
        wheel_node->layout.width.mode != libliui::xun::SizeMode::fixed ||
        wheel_node->layout.height.mode != libliui::xun::SizeMode::fixed) {
        std::puts("wheel scene node mismatch");
        ++failures;
    }
    for (std::size_t index = 0; index < qizheng::kChartBodyCount; ++index) {
        const std::string id = "body.row." + std::to_string(index);
        if (find_scene_node(scene.root, id) == nullptr) {
            std::fprintf(stderr, "missing body row %zu\n", index);
            ++failures;
        }
    }
    const auto* mars_dignity =
        find_scene_node(scene.root, "body.dignity.4");
    if (mars_dignity == nullptr || mars_dignity->text != "垣·庙·乐") {
        std::puts("scene Mars dignity mismatch");
        ++failures;
    }

    auto theme =
        libliui::ui::Theme::create(libliui::ui::ThemeKind::dark);
    if (!theme) {
        std::puts("theme creation failed");
        return 1;
    }
    auto engine = libliui::xun::Engine::create();
    if (!engine) {
        std::puts("xun engine creation failed");
        return 1;
    }
    libliui::xun::DrawResources resources;
    if (!qizheng::app::register_chart_leaves(resources, *view, *theme) ||
        !resources.leaves.contains("qizheng.wheel")) {
        std::puts("chart leaf registration failed");
        ++failures;
    }
    for (std::size_t index = 0; index < qizheng::kChartBodyCount; ++index) {
        if (!resources.leaves.contains("qizheng.dot." +
                                       std::to_string(index))) {
            std::fprintf(stderr, "missing body dot leaf %zu\n", index);
            ++failures;
        }
    }
    const auto plan =
        engine->solve(*theme, scene, {1200.0f, 800.0f});
    if (!plan) {
        std::puts("xun solve failed");
        return 1;
    }
    if (!plan->diagnostics.empty()) {
        std::fprintf(stderr, "%zu layout diagnostic(s)\n",
                     plan->diagnostics.size());
        ++failures;
    }
    const auto* wheel =
        libliui::xun::find_node(plan->root, "chart.wheel");
    const auto* side =
        libliui::xun::find_node(plan->root, "chart.side");
    if (wheel == nullptr || !near(wheel->box.width, 600.0, 1e-3) ||
        !near(wheel->box.height, 600.0, 1e-3) || side == nullptr ||
        !near(side->box.width, 480.0, 1e-3) ||
        !near(side->box.height, 600.0, 1e-3)) {
        std::puts("solved card geometry mismatch");
        ++failures;
    }

    qizheng::ChartOptions hour_options;
    hour_options.self_palace_model =
        qizheng::SelfPalaceModel::HourToYou;
    const auto hour_view = qizheng::app::make_chart_view_model(
        provider,
        qizheng::ChartRequest{kJd, kJd, qizheng::EarthlyBranch::Xu,
                              hour_options});
    if (!hour_view || hour_view->self_palace != "身宫 辰" ||
        hour_view->self_degree != "身度 房 4.74 古度" ||
        hour_view->limit_age != "起限 15 岁" ||
        !contains(hour_view->footer, "身法 生时逆酉")) {
        std::puts("hour-to-you view mismatch");
        ++failures;
    }

    if (qizheng::app::step_hour_branch(qizheng::EarthlyBranch::Xu, 1) !=
            qizheng::EarthlyBranch::Hai ||
        qizheng::app::step_hour_branch(qizheng::EarthlyBranch::Xu, -1) !=
            qizheng::EarthlyBranch::You ||
        qizheng::app::step_hour_branch(qizheng::EarthlyBranch::Hai, 1) !=
            qizheng::EarthlyBranch::Zi ||
        qizheng::app::step_hour_branch(qizheng::EarthlyBranch::Zi, -1) !=
            qizheng::EarthlyBranch::Hai) {
        std::puts("hour branch wrapping mismatch");
        ++failures;
    }
    const auto invalid_branch =
        static_cast<qizheng::EarthlyBranch>(99);
    if (qizheng::app::step_hour_branch(invalid_branch, 1) !=
        invalid_branch) {
        std::puts("invalid hour branch should be unchanged");
        ++failures;
    }
    if (qizheng::app::toggle_self_palace_model(
            qizheng::SelfPalaceModel::Moon) !=
            qizheng::SelfPalaceModel::HourToYou ||
        qizheng::app::toggle_self_palace_model(
            qizheng::SelfPalaceModel::HourToYou) !=
            qizheng::SelfPalaceModel::Moon) {
        std::puts("self palace toggle mismatch");
        ++failures;
    }

    qizheng::ChartRequest left_request{
        kJd, kJd, qizheng::EarthlyBranch::Xu};
    if (!qizheng::app::apply_chart_key(
            key_event(XKB_KEY_Left), left_request) ||
        left_request.hour_branch != qizheng::EarthlyBranch::You) {
        std::puts("left key did not step the hour branch");
        ++failures;
    }
    const auto left_view =
        qizheng::app::make_chart_view_model(provider, left_request);
    if (!left_view || left_view->life_palace != "命宫 酉") {
        std::puts("left key view did not move the life palace");
        ++failures;
    }

    qizheng::ChartRequest right_request{
        kJd, kJd, qizheng::EarthlyBranch::Xu};
    if (!qizheng::app::apply_chart_key(
            key_event(XKB_KEY_Right), right_request) ||
        right_request.hour_branch != qizheng::EarthlyBranch::Hai) {
        std::puts("right key did not step the hour branch");
        ++failures;
    }
    const auto right_view =
        qizheng::app::make_chart_view_model(provider, right_request);
    if (!right_view || right_view->life_palace != "命宫 未") {
        std::puts("right key view did not move the life palace");
        ++failures;
    }

    qizheng::ChartRequest self_request{
        kJd, kJd, qizheng::EarthlyBranch::Xu};
    if (!qizheng::app::apply_chart_key(
            key_event(XKB_KEY_Up), self_request) ||
        self_request.options.self_palace_model !=
            qizheng::SelfPalaceModel::HourToYou) {
        std::puts("up key did not toggle self palace model");
        ++failures;
    }
    const auto self_view =
        qizheng::app::make_chart_view_model(provider, self_request);
    if (!self_view || self_view->self_palace != "身宫 辰") {
        std::puts("self palace key view mismatch");
        ++failures;
    }

    qizheng::ChartRequest repeat_request{
        kJd, kJd, qizheng::EarthlyBranch::Xu};
    if (qizheng::app::apply_chart_key(
            key_event(XKB_KEY_Up, true, true), repeat_request) ||
        repeat_request.options.self_palace_model !=
            qizheng::SelfPalaceModel::Moon) {
        std::puts("repeated self palace key should be ignored");
        ++failures;
    }
    qizheng::ChartRequest release_request{
        kJd, kJd, qizheng::EarthlyBranch::Xu};
    if (qizheng::app::apply_chart_key(
            key_event(XKB_KEY_Left, false), release_request) ||
        release_request.hour_branch != qizheng::EarthlyBranch::Xu ||
        qizheng::app::apply_chart_key(
            key_event(XKB_KEY_a), release_request)) {
        std::puts("release or unrelated key should be ignored");
        ++failures;
    }

    if (failures != 0) {
        std::fprintf(stderr, "%d app test(s) failed\n", failures);
        return 1;
    }
    std::puts("app view tests passed");
    return 0;
}
