#include "qizheng/dignity.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <iterator>
#include <string>
#include <string_view>

#include "goodstar_dignity.inc"

namespace qizheng {
namespace {

[[nodiscard]] bool valid_body(ChartBody body) noexcept {
    return static_cast<std::size_t>(body) < kChartBodyCount;
}

[[nodiscard]] bool valid_branch(EarthlyBranch branch) noexcept {
    return static_cast<std::size_t>(branch) < kEarthlyBranchCount;
}

}  // namespace

std::string_view dignity_name(DignityState state) noexcept {
    constexpr std::array<std::string_view, kDignityStateCount> kNames = {
        "垣", "庙", "旺", "乐", "喜", "怒", "殿",
    };
    const auto index = static_cast<std::size_t>(state);
    return index < kDignityStateCount ? kNames[index]
                                      : std::string_view{};
}

std::expected<DignitySet, std::string>
dignity_set(ChartBody body, EarthlyBranch palace) {
    if (!valid_body(body)) {
        return std::unexpected("invalid chart body");
    }
    if (!valid_branch(palace)) {
        return std::unexpected("invalid palace branch");
    }
    DignitySet result;
    const std::size_t body_index = static_cast<std::size_t>(body);
    const std::uint16_t branch_mask =
        static_cast<std::uint16_t>(
            1u << static_cast<std::size_t>(palace));
    for (std::size_t state_index = 0;
         state_index < std::size(detail::kDignityPalaceMasks);
         ++state_index) {
        if ((detail::kDignityPalaceMasks[state_index][body_index] &
             branch_mask) != 0) {
            result.states |= static_cast<std::uint8_t>(
                1u << state_index);
        }
    }
    return result;
}

std::expected<DignitySet, std::string>
dignity_set(ChartBody body, EarthlyBranch palace, Mansion mansion) {
    const auto base = dignity_set(body, palace);
    if (!base) {
        return std::unexpected(base.error());
    }
    if (static_cast<std::size_t>(mansion) >= kMansionCount) {
        return std::unexpected("invalid mansion");
    }
    const auto ruler = mansion_ruler(mansion);
    if (!ruler) {
        return std::unexpected("missing mansion ruler");
    }
    DignitySet result = *base;
    if (*ruler == body) {
        result.states |= static_cast<std::uint8_t>(
            1u << static_cast<std::size_t>(DignityState::Dian));
    }
    return result;
}

}  // namespace qizheng
