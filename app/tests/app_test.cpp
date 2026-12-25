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
#include "qizheng/ganzhi.hpp"
#include "qizheng/time.hpp"
#include "interaction.hpp"
#include "scene.hpp"
#include "time_input.hpp"
#include "view_model.hpp"

namespace {

constexpr double kJd = 2461000.5;
constexpr qizheng::app::RuleInput kRuleInput{
    qizheng::HeavenlyStem::Jia,
    qizheng::EarthlyBranch::Zi,
    qizheng::EarthlyBranch::Yin,
};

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
        qizheng::app::make_chart_view_model(provider, request,
                                            kRuleInput);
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
    if (view->rule_subtitle != "显式 甲子年 · 寅月 · 戌时") {
        std::puts("rule subtitle mismatch");
        ++failures;
    }
    constexpr std::array<std::string_view, qizheng::kHuayaoRowCount>
        kHuayaoNames = {
            "天禄", "天暗", "天福", "天耗", "天荫", "天贵", "天刑", "天印",
            "天囚", "天权", "食神", "伤官", "偏才", "正财", "七杀", "天官",
            "枭神", "印绶",
        };
    constexpr std::array<std::string_view, qizheng::kHuayaoRowCount>
        kHuayaoJia = {
            "火", "孛", "木", "金", "土", "月", "水", "炁", "计", "罗",
            "木", "金", "土", "月", "水", "炁", "计", "罗",
        };
    for (std::size_t index = 0; index < kHuayaoNames.size(); ++index) {
        if (view->huayao_rows[index].label != kHuayaoNames[index] ||
            view->huayao_rows[index].value != kHuayaoJia[index]) {
            std::fprintf(stderr, "huayao row %zu mismatch\n", index);
            ++failures;
        }
    }
    for (std::size_t index = 0; index < qizheng::kHuayaoRowCount; ++index) {
        const bool expected_alert =
            index == 1 || index == 3 || index == 6 || index == 8;
        if (view->huayao_rows[index].alert != expected_alert) {
            std::fprintf(stderr, "huayao row %zu alert mismatch\n",
                         index);
            ++failures;
        }
    }
    constexpr std::array<std::string_view, qizheng::kHuayaoRuleCount>
        kHuayaoRuleNames = {"科甲", "寿元", "禄元", "马元"};
    constexpr std::array<std::string_view, qizheng::kHuayaoRuleCount>
        kHuayaoRuleJia = {"木", "金", "木", "木"};
    for (std::size_t index = 0; index < kHuayaoRuleNames.size(); ++index) {
        if (view->huayao_rules[index].label != kHuayaoRuleNames[index] ||
            view->huayao_rules[index].value != kHuayaoRuleJia[index]) {
            std::fprintf(stderr, "huayao rule %zu mismatch\n", index);
            ++failures;
        }
    }
    constexpr std::array<std::string_view,
                         qizheng::app::kRuleShenshaRuleCount>
        kShenshaRuleNames = {"空亡", "孤虚", "四煞"};
    constexpr std::array<std::string_view,
                         qizheng::app::kRuleShenshaRuleCount>
        kShenshaRuleJia = {"戌、亥", "辰、巳", "尾17·牛3·危1·星4"};
    for (std::size_t index = 0; index < kShenshaRuleNames.size(); ++index) {
        if (view->shensha_rules[index].label != kShenshaRuleNames[index] ||
            view->shensha_rules[index].value != kShenshaRuleJia[index]) {
            std::fprintf(stderr, "shensha rule %zu mismatch\n", index);
            ++failures;
        }
    }
    constexpr std::array<std::string_view,
                         qizheng::app::kRuleShenshaTableCount>
        kShenshaTableNames = {
            "天德贵人", "月德贵人", "月合", "月空（按生月）",
            "文昌", "禄勋", "驿马", "岁驾",
        };
    constexpr std::array<std::string_view,
                         qizheng::app::kRuleShenshaTableCount>
        kShenshaTableJia = {
            "丁 → 未、午", "丙 → 午、巳", "辛 → 戌、酉",
            "壬 → 子、亥", "巳", "寅", "寅", "子",
        };
    for (std::size_t index = 0; index < kShenshaTableNames.size();
         ++index) {
        if (view->shensha_tables[index].label != kShenshaTableNames[index] ||
            view->shensha_tables[index].value != kShenshaTableJia[index]) {
            std::fprintf(stderr, "shensha table %zu mismatch\n", index);
            ++failures;
        }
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
    const auto* rule_side_node =
        find_scene_node(scene.root, "rule.side");
    const auto* rule_subtitle_node =
        find_scene_node(scene.root, "rule.subtitle");
    const auto* huayao_value_node =
        find_scene_node(scene.root, "huayao.value.0");
    const auto* shensha_rule_value_node =
        find_scene_node(scene.root, "shensha.rule.value.0");
    const auto* shensha_table_value_node =
        find_scene_node(scene.root, "shensha.table.value.0");
    const auto* huayao_alert_node =
        find_scene_node(scene.root, "huayao.value.1");
    if (rule_side_node == nullptr ||
        rule_subtitle_node == nullptr ||
        rule_subtitle_node->text != "显式 甲子年 · 寅月 · 戌时" ||
        huayao_value_node == nullptr || huayao_value_node->text != "火" ||
        shensha_rule_value_node == nullptr ||
        shensha_rule_value_node->text != "戌、亥" ||
        shensha_table_value_node == nullptr ||
        shensha_table_value_node->text != "丁 → 未、午" ||
        huayao_alert_node == nullptr ||
        !huayao_alert_node->style.text_color ||
        *huayao_alert_node->style.text_color !=
            libliui::ui::ThemeColor::danger) {
        std::puts("scene rule summary mismatch");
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
        engine->solve(*theme, scene, {1520.0f, 800.0f});
    if (!plan) {
        std::puts("xun solve failed");
        return 1;
    }
    if (!plan->diagnostics.empty()) {
        std::fprintf(stderr, "%zu layout diagnostic(s)\n",
                     plan->diagnostics.size());
        for (const auto& diagnostic : plan->diagnostics) {
            std::fprintf(stderr, "  node=%s: %s (required %.1f, available %.1f)\n",
                         diagnostic.node.c_str(),
                         diagnostic.message.c_str(),
                         static_cast<double>(diagnostic.required),
                         static_cast<double>(diagnostic.available));
        }
        ++failures;
    }
    const auto* wheel =
        libliui::xun::find_node(plan->root, "chart.wheel");
    const auto* side =
        libliui::xun::find_node(plan->root, "chart.side");
    const auto* rule_side =
        libliui::xun::find_node(plan->root, "rule.side");
    if (wheel == nullptr || !near(wheel->box.width, 600.0, 1e-3) ||
        !near(wheel->box.height, 600.0, 1e-3) || side == nullptr ||
        !near(side->box.width, 480.0, 1e-3) ||
        !near(side->box.height, 600.0, 1e-3) || rule_side == nullptr ||
        !near(rule_side->box.width, 360.0, 1e-3) ||
        !near(rule_side->box.height, 600.0, 1e-3)) {
        std::puts("solved card geometry mismatch");
        ++failures;
    }

    qizheng::ChartOptions hour_options;
    hour_options.self_palace_model =
        qizheng::SelfPalaceModel::HourToYou;
    const auto hour_view = qizheng::app::make_chart_view_model(
        provider,
        qizheng::ChartRequest{kJd, kJd, qizheng::EarthlyBranch::Xu,
                              hour_options},
        kRuleInput);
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
        qizheng::app::make_chart_view_model(provider, left_request,
                                            kRuleInput);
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
        qizheng::app::make_chart_view_model(provider, right_request,
                                            kRuleInput);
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
        qizheng::app::make_chart_view_model(provider, self_request,
                                            kRuleInput);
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

    const auto next_year =
        qizheng::app::step_year_pillar(kRuleInput, 1);
    if (next_year.year_stem != qizheng::HeavenlyStem::Yi ||
        next_year.year_branch != qizheng::EarthlyBranch::Chou ||
        next_year.month_branch != qizheng::EarthlyBranch::Yin) {
        std::puts("year pillar forward step mismatch");
        ++failures;
    }
    const auto previous_year =
        qizheng::app::step_year_pillar(kRuleInput, -1);
    if (previous_year.year_stem != qizheng::HeavenlyStem::Gui ||
        previous_year.year_branch != qizheng::EarthlyBranch::Hai) {
        std::puts("year pillar backward step mismatch");
        ++failures;
    }
    const qizheng::app::RuleInput gui_hai{
        qizheng::HeavenlyStem::Gui, qizheng::EarthlyBranch::Hai,
        qizheng::EarthlyBranch::Yin};
    const auto wrapped_year =
        qizheng::app::step_year_pillar(gui_hai, 1);
    if (wrapped_year.year_stem != qizheng::HeavenlyStem::Jia ||
        wrapped_year.year_branch != qizheng::EarthlyBranch::Zi) {
        std::puts("year pillar wrap mismatch");
        ++failures;
    }
    const qizheng::app::RuleInput invalid_year{
        qizheng::HeavenlyStem::Jia, qizheng::EarthlyBranch::Chou,
        qizheng::EarthlyBranch::Yin};
    const auto invalid_stepped =
        qizheng::app::step_year_pillar(invalid_year, 1);
    if (invalid_stepped.year_stem != qizheng::HeavenlyStem::Jia ||
        invalid_stepped.year_branch != qizheng::EarthlyBranch::Chou) {
        std::puts("invalid year pillar should be unchanged");
        ++failures;
    }
    if (qizheng::app::step_month_branch(qizheng::EarthlyBranch::Yin, 1) !=
            qizheng::EarthlyBranch::Mao ||
        qizheng::app::step_month_branch(qizheng::EarthlyBranch::Yin, -1) !=
            qizheng::EarthlyBranch::Chou) {
        std::puts("month branch step mismatch");
        ++failures;
    }

    qizheng::app::RuleInput rule_key_input = kRuleInput;
    if (!qizheng::app::apply_rule_key(
            key_event(XKB_KEY_bracketright), rule_key_input) ||
        rule_key_input.year_stem != qizheng::HeavenlyStem::Yi ||
        rule_key_input.year_branch != qizheng::EarthlyBranch::Chou ||
        !qizheng::app::apply_rule_key(
            key_event(XKB_KEY_comma), rule_key_input) ||
        rule_key_input.month_branch != qizheng::EarthlyBranch::Chou ||
        !qizheng::app::apply_rule_key(
            key_event(XKB_KEY_period), rule_key_input) ||
        rule_key_input.month_branch != qizheng::EarthlyBranch::Yin ||
        !qizheng::app::apply_rule_key(
            key_event(XKB_KEY_bracketleft), rule_key_input) ||
        rule_key_input.year_stem != qizheng::HeavenlyStem::Jia ||
        rule_key_input.year_branch != qizheng::EarthlyBranch::Zi) {
        std::puts("rule key mapping mismatch");
        ++failures;
    }
    if (!qizheng::app::apply_rule_key(
            key_event(XKB_KEY_bracketright, true, true),
            rule_key_input) ||
        rule_key_input.year_stem != qizheng::HeavenlyStem::Yi) {
        std::puts("repeated rule key should step year pillar");
        ++failures;
    }
    qizheng::app::RuleInput rule_release = next_year;
    if (qizheng::app::apply_rule_key(
            key_event(XKB_KEY_bracketleft, false), rule_release) ||
        rule_release.year_stem != qizheng::HeavenlyStem::Yi ||
        qizheng::app::apply_rule_key(
            key_event(XKB_KEY_a), rule_release)) {
        std::puts("rule release or unrelated key should be ignored");
        ++failures;
    }
    const auto stepped_year_view = qizheng::app::make_chart_view_model(
        provider, request, next_year);
    if (!stepped_year_view ||
        stepped_year_view->rule_subtitle !=
            "显式 乙丑年 · 寅月 · 戌时" ||
        stepped_year_view->huayao_rows[0].value != "孛") {
        std::puts("stepped year pillar view mismatch");
        ++failures;
    }
    qizheng::app::RuleInput month_rule = kRuleInput;
    month_rule.month_branch =
        qizheng::app::step_month_branch(month_rule.month_branch, 1);
    const auto stepped_month_view = qizheng::app::make_chart_view_model(
        provider, request, month_rule);
    if (!stepped_month_view ||
        stepped_month_view->rule_subtitle !=
            "显式 甲子年 · 卯月 · 戌时" ||
        stepped_month_view->shensha_tables[2].value != "—") {
        std::puts("stepped month branch view mismatch");
        ++failures;
    }

    const qizheng::app::RuleInput second_rule{
        qizheng::HeavenlyStem::Gui,
        qizheng::EarthlyBranch::Hai,
        qizheng::EarthlyBranch::Wu,
    };
    const auto second_view = qizheng::app::make_chart_view_model(
        provider, request, second_rule);
    if (!second_view ||
        second_view->rule_subtitle != "显式 癸亥年 · 午月 · 戌时" ||
        second_view->huayao_rows[0].value != "罗" ||
        second_view->huayao_rules[0].value != "木" ||
        second_view->huayao_rules[1].value != "水" ||
        second_view->huayao_rules[2].value != "土" ||
        second_view->huayao_rules[3].value != "水" ||
        second_view->shensha_rules[0].value != "子、丑" ||
        second_view->shensha_rules[1].value != "午、未" ||
        second_view->shensha_rules[2].value != "翼19·氐1·氐16·胃14" ||
        second_view->shensha_tables[0].value != "乾 → 亥、戌" ||
        second_view->shensha_tables[1].value != "丙 → 午、巳" ||
        second_view->shensha_tables[3].value != "壬 → 子、亥" ||
        second_view->shensha_tables[4].value != "卯" ||
        second_view->shensha_tables[5].value != "子" ||
        second_view->shensha_tables[6].value != "巳" ||
        second_view->shensha_tables[7].value != "亥") {
        std::puts("second rule input mismatch");
        ++failures;
    }
    if (qizheng::app::make_chart_view_model(
            provider, request,
            qizheng::app::RuleInput{
                qizheng::HeavenlyStem::Jia,
                qizheng::EarthlyBranch::Chou,
                qizheng::EarthlyBranch::Yin,
            })) {
        std::puts("invalid year pillar should error");
        ++failures;
    }

    const auto parsed =
        qizheng::app::parse_civil_time("2025-08-01T12:00:00.5");
    if (!parsed || parsed->year != 2025 || parsed->month != 8 ||
        parsed->day != 1 || parsed->hour != 12 || parsed->minute != 0 ||
        !near(parsed->second, 0.5, 1e-12) ||
        qizheng::app::format_civil_time(*parsed) !=
            "2025-08-01 12:00:00.500") {
        std::puts("civil time parse/format mismatch");
        ++failures;
    }
    const auto parsed_space =
        qizheng::app::parse_civil_time("2000-01-01 12:00:00");
    if (!parsed_space ||
        qizheng::app::format_civil_time(*parsed_space) !=
            "2000-01-01 12:00:00" ||
        qizheng::app::parse_civil_time("2025-08-01") ||
        qizheng::app::parse_civil_time("2025-08-01T12:00:00x") ||
        qizheng::app::parse_civil_time("")) {
        std::puts("civil time syntax mismatch");
        ++failures;
    }
    if (parsed_space) {
        const auto utc = qizheng::app::resolve_civil_time(
            *parsed_space, qizheng::CivilTimeBasis::Utc);
        if (!utc ||
            !near(utc->jd_tdb, 2451545.0007428695, 5e-10) ||
            !near(utc->jd_ut1, 2451545.0000041095, 5e-10)) {
            std::puts("UTC resolve mismatch");
            ++failures;
        }
    }
    const auto parsed_2025 =
        qizheng::app::parse_civil_time("2025-08-01T12:00:00");
    if (!parsed_2025) {
        std::puts("2025 civil parse mismatch");
        ++failures;
    } else {
        const auto ut1 = qizheng::app::resolve_civil_time(
            *parsed_2025, qizheng::CivilTimeBasis::Ut1);
        const auto expected_tdb = qizheng::tdb_jd_from_civil(
            *parsed_2025, qizheng::CivilTimeBasis::Ut1);
        if (!ut1 || !expected_tdb ||
            !near(ut1->jd_ut1, 2460889.0, 5e-10) ||
            !near(ut1->jd_tdb, *expected_tdb, 5e-10)) {
            std::puts("UT1 resolve mismatch");
            ++failures;
        }
    }
    const auto leap =
        qizheng::app::parse_civil_time("2016-12-31T23:59:60");
    if (!leap) {
        std::puts("leap-second parse mismatch");
        ++failures;
    } else {
        const auto leap_utc = qizheng::app::resolve_civil_time(
            *leap, qizheng::CivilTimeBasis::Utc);
        if (!leap_utc ||
            !near(leap_utc->jd_ut1, 2457754.49999527, 5e-10) ||
            qizheng::app::resolve_civil_time(
                *leap, qizheng::CivilTimeBasis::Ut1)) {
            std::puts("leap-second UTC resolve mismatch");
            ++failures;
        }
    }
    const auto invalid_date =
        qizheng::app::parse_civil_time("2025-13-01T12:00:00");
    if (!invalid_date ||
        qizheng::app::resolve_civil_time(
            *invalid_date, qizheng::CivilTimeBasis::Utc)) {
        std::puts("invalid civil date should be rejected");
        ++failures;
    }

    if (failures != 0) {
        std::fprintf(stderr, "%d app test(s) failed\n", failures);
        return 1;
    }
    std::puts("app view tests passed");
    return 0;
}
