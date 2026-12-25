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
    }
    return SelfPalaceModel::Moon;
}

bool apply_chart_key(const libliui::core::KeyEvent& event,
                     ChartRequest& request) noexcept {
    if (!event.pressed) {
        return false;
    }
    if (event.keysym == XKB_KEY_Left ||
        event.keysym == XKB_KEY_Right) {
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

}  // namespace qizheng::app
