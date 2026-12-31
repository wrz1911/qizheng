#include "qizheng/self.hpp"

#include <cmath>
#include <expected>
#include <string>

namespace qizheng {
namespace {

[[nodiscard]] bool valid_branch(EarthlyBranch branch) noexcept {
    return static_cast<std::size_t>(branch) < kEarthlyBranchCount;
}

[[nodiscard]] bool valid_mansion(Mansion mansion) noexcept {
    return static_cast<std::size_t>(mansion) < kMansionCount;
}

[[nodiscard]] int branch_index(EarthlyBranch branch) noexcept {
    return static_cast<int>(branch);
}

[[nodiscard]] EarthlyBranch branch_from_index(int index) noexcept {
    index %= static_cast<int>(kEarthlyBranchCount);
    if (index < 0) {
        index += static_cast<int>(kEarthlyBranchCount);
    }
    return static_cast<EarthlyBranch>(index);
}

}  // namespace

std::expected<EarthlyBranch, std::string>
self_palace(EarthlyBranch moon_palace, EarthlyBranch hour_branch,
            SelfPalaceModel model,
            std::optional<EarthlyBranch> horizon_hour_branch) {
    if (!valid_branch(moon_palace)) {
        return std::unexpected("invalid moon palace");
    }
    if (!valid_branch(hour_branch)) {
        return std::unexpected("invalid hour branch");
    }
    switch (model) {
        case SelfPalaceModel::Moon:
            return moon_palace;
        case SelfPalaceModel::HourToYou:
            return branch_from_index(branch_index(moon_palace) +
                                     branch_index(hour_branch) - 9);
        case SelfPalaceModel::Sunset:
        case SelfPalaceModel::Moonrise:
            if (!horizon_hour_branch.has_value()) {
                return std::unexpected(
                    "self palace: sunset/moonrise model requires horizon hour branch");
            }
            if (!valid_branch(*horizon_hour_branch)) {
                return std::unexpected("invalid horizon hour branch");
            }
            return branch_from_index(
                branch_index(moon_palace) + branch_index(hour_branch) -
                branch_index(*horizon_hour_branch));
    }
    return std::unexpected("unsupported self palace model");
}

std::expected<SelfPoint, std::string>
self_point(const MansionPosition& moon_mansion,
           EarthlyBranch moon_palace, EarthlyBranch hour_branch,
           SelfPalaceModel model,
           std::optional<EarthlyBranch> horizon_hour_branch) {
    if (!valid_mansion(moon_mansion.mansion)) {
        return std::unexpected("invalid moon mansion");
    }
    if (!std::isfinite(moon_mansion.degree) ||
        moon_mansion.degree < 0.0 || moon_mansion.degree >= 360.0) {
        return std::unexpected(
            "moon mansion degree must be in [0, 360)");
    }
    const auto palace = self_palace(moon_palace, hour_branch, model, horizon_hour_branch);
    if (!palace) {
        return std::unexpected(palace.error());
    }
    SelfPoint result;
    result.palace = *palace;
    result.position = moon_mansion;
    result.moon_palace = moon_palace;
    return result;
}

}  // namespace qizheng
