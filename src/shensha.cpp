#include "qizheng/shensha.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>

#include "goodstar_shensha.inc"
#include "mansion_internal.hpp"

namespace qizheng {
namespace {

constexpr std::array<std::string_view, kTrigramCount> kTrigramNames = {
    "乾", "坤", "震", "巽", "坎", "离", "艮", "兑",
};

constexpr std::array<std::string_view, kFourKillCount>
    kFourKillStageNames = {"绝", "墓", "死", "沐浴"};

[[nodiscard]] bool valid_branch(EarthlyBranch branch) noexcept {
    return static_cast<std::size_t>(branch) < kEarthlyBranchCount;
}

[[nodiscard]] ShenshaValue decode_value(std::uint8_t code) noexcept {
    if (code == 0) {
        return {};
    }
    if (code <= 12) {
        return {ShenshaValue::Kind::Branch,
                static_cast<std::uint8_t>(code - 1)};
    }
    if (code <= 22) {
        return {ShenshaValue::Kind::Stem,
                static_cast<std::uint8_t>(code - 13)};
    }
    if (code <= 30) {
        return {ShenshaValue::Kind::Trigram,
                static_cast<std::uint8_t>(code - 23)};
    }
    return {};
}

[[nodiscard]] std::expected<std::size_t, std::string>
table_index(std::uint8_t code, std::size_t stem, std::size_t branch,
            std::size_t month, std::size_t hour,
            std::size_t cycle) {
    switch (code) {
        case 0: return stem;
        case 1: return branch;
        case 2: return month;
        case 3: return cycle;
        case 4: return month * kEarthlyBranchCount + hour;
        default:
            return std::unexpected("invalid shensha table index code");
    }
}

[[nodiscard]] MansionPosition
make_position(std::uint8_t mansion, std::uint8_t degree) {
    MansionPosition position;
    position.mansion = static_cast<Mansion>(mansion);
    position.ancient_degree = static_cast<double>(degree);
    position.degree =
        position.ancient_degree * detail::kDegreesPerAncientDegree;
    return position;
}

}  // namespace

static_assert(std::size(detail::kShenshaTableIds) == kShenshaTableCount);
static_assert(std::size(detail::kShenshaTableNames) == kShenshaTableCount);
static_assert(std::size(detail::kShenshaTableIndexCodes) ==
              kShenshaTableCount);
static_assert(std::size(detail::kShenshaTableLengths) ==
              kShenshaTableCount);
static_assert(std::size(detail::kShenshaTableValues) ==
              kShenshaTableCount);
static_assert(std::size(detail::kShenshaLongLifeNames) ==
              kLongLifeStageCount);
static_assert(std::size(detail::kShenshaLongLifeStartBranches) ==
              kWuXingCount);
static_assert(std::size(detail::kShenshaGeJiao) == kShenshaGeJiaoCount);
static_assert(std::size(detail::kShenshaFourKillMansions) ==
              kWuXingCount);
static_assert(std::size(detail::kShenshaFourKillDegrees) ==
              kWuXingCount);
static_assert(std::size(detail::kShenshaFourKillMansions[0]) ==
              kFourKillCount);
static_assert(std::size(detail::kShenshaFourKillDegrees[0]) ==
              kFourKillCount);

std::string_view trigram_name(Trigram trigram) noexcept {
    const auto index = static_cast<std::size_t>(trigram);
    return index < kTrigramCount ? kTrigramNames[index] : std::string_view{};
}

std::optional<EarthlyBranch>
ShenshaValue::branch() const noexcept {
    if (kind != Kind::Branch) {
        return std::nullopt;
    }
    return static_cast<EarthlyBranch>(index);
}

std::optional<HeavenlyStem>
ShenshaValue::stem() const noexcept {
    if (kind != Kind::Stem) {
        return std::nullopt;
    }
    return static_cast<HeavenlyStem>(index);
}

std::optional<Trigram>
ShenshaValue::trigram() const noexcept {
    if (kind != Kind::Trigram) {
        return std::nullopt;
    }
    return static_cast<Trigram>(index);
}

std::string_view ShenshaValue::name() const noexcept {
    switch (kind) {
        case Kind::Branch:
            return branch_name(static_cast<EarthlyBranch>(index));
        case Kind::Stem:
            return heavenly_stem_name(static_cast<HeavenlyStem>(index));
        case Kind::Trigram:
            return trigram_name(static_cast<Trigram>(index));
        case Kind::None:
            return {};
    }
    return {};
}

std::string_view long_life_stage_name(LongLifeStage stage) noexcept {
    const auto index = static_cast<std::size_t>(stage);
    return index < kLongLifeStageCount
               ? detail::kShenshaLongLifeNames[index]
               : std::string_view{};
}

std::string_view four_kill_stage_name(FourKillStage stage) noexcept {
    const auto index = static_cast<std::size_t>(stage);
    return index < kFourKillCount ? kFourKillStageNames[index]
                                  : std::string_view{};
}

std::expected<ShenshaResult, std::string>
shensha(const ShenshaInput& input) {
    if (!valid_branch(input.month_branch)) {
        return std::unexpected("invalid shensha month branch");
    }
    if (!valid_branch(input.hour_branch)) {
        return std::unexpected("invalid shensha hour branch");
    }
    const auto cycle =
        sixty_cycle_index(input.year_stem, input.year_branch);
    if (!cycle) {
        return std::unexpected("invalid shensha year pillar: " +
                               cycle.error());
    }
    const auto element =
        nayin_element(input.year_stem, input.year_branch);
    if (!element) {
        return std::unexpected("shensha nayin: " + element.error());
    }

    const auto stem = static_cast<std::size_t>(input.year_stem);
    const auto branch = static_cast<std::size_t>(input.year_branch);
    const auto month = static_cast<std::size_t>(input.month_branch);
    const auto hour = static_cast<std::size_t>(input.hour_branch);
    const auto cycle_index = *cycle;
    const auto element_index = static_cast<std::size_t>(*element);

    ShenshaResult result;
    for (std::size_t index = 0; index < kShenshaTableCount; ++index) {
        auto& entry = result.tables[index];
        entry.id = detail::kShenshaTableIds[index];
        entry.name = detail::kShenshaTableNames[index];
        const auto code = detail::kShenshaTableIndexCodes[index];
        if (code > static_cast<std::uint8_t>(
                       ShenshaIndex::MonthBranchHourBranch)) {
            return std::unexpected("invalid shensha table index");
        }
        entry.index = static_cast<ShenshaIndex>(code);
        const auto selected =
            table_index(code, stem, branch, month, hour, cycle_index);
        if (!selected) {
            return std::unexpected(selected.error());
        }
        if (*selected >= detail::kShenshaTableLengths[index]) {
            return std::unexpected(
                "shensha table index out of range");
        }
        entry.value = decode_value(
            detail::kShenshaTableValues[index][*selected]);
    }

    const auto start =
        detail::kShenshaLongLifeStartBranches[element_index];
    for (std::size_t offset = 0; offset < kLongLifeStageCount;
         ++offset) {
        const auto at = (start + offset) % kEarthlyBranchCount;
        result.long_life[at] =
            static_cast<LongLifeStage>(offset);
    }

    for (std::size_t index = 0; index < kShenshaGeJiaoCount; ++index) {
        result.ge_jiao[index] =
            static_cast<EarthlyBranch>(detail::kShenshaGeJiao[index]);
    }

    for (std::size_t index = 0; index < kFourKillCount; ++index) {
        auto& item = result.four_kill[index];
        item.stage = static_cast<FourKillStage>(index);
        item.position = make_position(
            detail::kShenshaFourKillMansions[element_index][index],
            detail::kShenshaFourKillDegrees[element_index][index]);
    }

    const std::size_t xun = cycle_index / 10;
    const std::size_t first =
        (10 + kEarthlyBranchCount - 2 * xun) % kEarthlyBranchCount;
    const std::size_t second =
        (11 + kEarthlyBranchCount - 2 * xun) % kEarthlyBranchCount;
    result.kong_wang = {
        static_cast<EarthlyBranch>(first),
        static_cast<EarthlyBranch>(second),
    };
    result.gu_xu = {
        static_cast<EarthlyBranch>(
            (first + kEarthlyBranchCount / 2) % kEarthlyBranchCount),
        static_cast<EarthlyBranch>(
            (second + kEarthlyBranchCount / 2) % kEarthlyBranchCount),
    };
    return result;
}

}  // namespace qizheng
