#include "qizheng/ganzhi.hpp"

#include <array>
#include <cstddef>
#include <expected>
#include <string>
#include <string_view>

#include "tyme/core/loop_types.h"

namespace qizheng {
namespace {

constexpr std::array<std::string_view, kHeavenlyStemCount> kHeavenlyStemNames = {
    "甲", "乙", "丙", "丁", "戊", "己", "庚", "辛", "壬", "癸",
};

constexpr std::array<std::string_view, kWuXingCount> kWuXingNames = {
    "木", "火", "土", "金", "水",
};

[[nodiscard]] bool valid_stem(HeavenlyStem stem) noexcept {
    return static_cast<std::size_t>(stem) < kHeavenlyStemCount;
}

[[nodiscard]] bool valid_branch(EarthlyBranch branch) noexcept {
    return static_cast<std::size_t>(branch) < kEarthlyBranchCount;
}

}  // namespace

std::string_view heavenly_stem_name(HeavenlyStem stem) noexcept {
    const auto index = static_cast<std::size_t>(stem);
    return index < kHeavenlyStemCount ? kHeavenlyStemNames[index]
                                      : std::string_view{};
}

std::string_view wuxing_name(WuXing element) noexcept {
    const auto index = static_cast<std::size_t>(element);
    return index < kWuXingCount ? kWuXingNames[index] : std::string_view{};
}

std::expected<std::size_t, std::string>
sixty_cycle_index(HeavenlyStem stem, EarthlyBranch branch) {
    if (!valid_stem(stem) || !valid_branch(branch)) {
        return std::unexpected("invalid heavenly stem or earthly branch");
    }
    const auto stem_index = static_cast<int>(stem);
    const auto branch_index = static_cast<int>(branch);
    if ((stem_index % 2) != (branch_index % 2)) {
        return std::unexpected("invalid sixty-cycle pair");
    }
    int cycle_index = -1;
    for (int index = 0; index < 60; ++index) {
        if (index % 10 == stem_index && index % 12 == branch_index) {
            cycle_index = index;
            break;
        }
    }
    if (cycle_index < 0) {
        return std::unexpected("invalid sixty-cycle pair");
    }
    return static_cast<std::size_t>(cycle_index);
}

std::expected<WuXing, std::string>
nayin_element(HeavenlyStem stem, EarthlyBranch branch) {
    const auto cycle_index = sixty_cycle_index(stem, branch);
    if (!cycle_index) {
        return std::unexpected(cycle_index.error());
    }
    const auto sound =
        tyme::SixtyCycle(static_cast<int>(*cycle_index))
            .get_sound()
            .get_name_view();
    if (sound.size() < 3) {
        return std::unexpected("missing nayin name");
    }
    const auto element = sound.substr(sound.size() - 3);
    if (element == "木") {
        return WuXing::Wood;
    }
    if (element == "火") {
        return WuXing::Fire;
    }
    if (element == "土") {
        return WuXing::Earth;
    }
    if (element == "金") {
        return WuXing::Metal;
    }
    if (element == "水") {
        return WuXing::Water;
    }
    return std::unexpected("unknown nayin element");
}

}  // namespace qizheng
