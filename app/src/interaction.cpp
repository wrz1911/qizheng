#include "interaction.hpp"

#include <xkbcommon/xkbcommon-keysyms.h>

namespace qizheng::app {

EarthlyBranch step_hour_branch(EarthlyBranch branch, int delta) noexcept {
    const int count = static_cast<int>(kEarthlyBranchCount);
    const int index = static_cast<int>(branch);
    if (index < 0 || index >= count) {
        return branch;
    }
    const int next = ((index + delta) % count + count) % count;
    return static_cast<EarthlyBranch>(next);
}

SelfPalaceModel
toggle_self_palace_model(SelfPalaceModel model) noexcept {
    switch (model) {
        case SelfPalaceModel::Moon: return SelfPalaceModel::HourToYou;
        case SelfPalaceModel::HourToYou: return SelfPalaceModel::Moon;
        case SelfPalaceModel::Sunset: return SelfPalaceModel::Moonrise;
        case SelfPalaceModel::Moonrise: return SelfPalaceModel::Moon;
    }
    return SelfPalaceModel::Moon;
}

RuleInput step_year_pillar(RuleInput input, int delta) noexcept {
    const int stem = static_cast<int>(input.year_stem);
    const int branch = static_cast<int>(input.year_branch);
    if (stem < 0 || stem >= static_cast<int>(kHeavenlyStemCount) ||
        branch < 0 ||
        branch >= static_cast<int>(kEarthlyBranchCount) ||
        (stem - branch) % 2 != 0) {
        return input;
    }
    int cycle = -1;
    for (int index = 0; index < 60; ++index) {
        if (index % static_cast<int>(kHeavenlyStemCount) == stem &&
            index % static_cast<int>(kEarthlyBranchCount) == branch) {
            cycle = index;
            break;
        }
    }
    if (cycle < 0) {
        return input;
    }
    cycle = ((cycle + delta) % 60 + 60) % 60;
    input.year_stem = static_cast<HeavenlyStem>(
        cycle % static_cast<int>(kHeavenlyStemCount));
    input.year_branch = static_cast<EarthlyBranch>(
        cycle % static_cast<int>(kEarthlyBranchCount));
    return input;
}

EarthlyBranch step_month_branch(EarthlyBranch branch, int delta) noexcept {
    return step_hour_branch(branch, delta);
}

bool apply_chart_key(const libliui::core::KeyEvent& event,
                     ChartRequest& request,
                     bool allow_hour_branch) noexcept {
    if (!event.pressed) {
        return false;
    }
    if (event.keysym == XKB_KEY_Left ||
        event.keysym == XKB_KEY_Right) {
        if (!allow_hour_branch) {
            return false;
        }
        request.hour_branch = step_hour_branch(
            request.hour_branch,
            event.keysym == XKB_KEY_Left ? -1 : 1);
        return true;
    }
    if (!event.repeat &&
        (event.keysym == XKB_KEY_Up || event.keysym == XKB_KEY_Down)) {
        request.options.self_palace_model =
            toggle_self_palace_model(request.options.self_palace_model);
        return true;
    }
    return false;
}

bool apply_rule_key(const libliui::core::KeyEvent& event,
                    RuleInput& rule_input) noexcept {
    if (!event.pressed) {
        return false;
    }
    if (event.keysym == XKB_KEY_bracketleft ||
        event.keysym == XKB_KEY_bracketright) {
        rule_input = step_year_pillar(
            rule_input,
            event.keysym == XKB_KEY_bracketleft ? -1 : 1);
        return true;
    }
    if (event.keysym == XKB_KEY_comma ||
        event.keysym == XKB_KEY_period) {
        rule_input.month_branch = step_month_branch(
            rule_input.month_branch,
            event.keysym == XKB_KEY_comma ? -1 : 1);
        return true;
    }
    return false;
}

}  // namespace qizheng::app
