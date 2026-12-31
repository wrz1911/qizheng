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

struct PalaceInterval {
    double start = 0.0;
    double end = 0.0;
    EarthlyBranch branch = EarthlyBranch::Zi;
};

struct RangeHit {
    double at = 0.0;
    EarthlyBranch branch = EarthlyBranch::Zi;
};

/// 授时历十二宫的宫界在宿度（360 度制）上的区间。区间从该宫宫界开始，
/// 到地支编号减一的下一个宫界结束；跨过 360 度的区间以 end > 360 表示。
[[nodiscard]] std::array<PalaceInterval, kEarthlyBranchCount>
shoushi_palace_intervals() noexcept {
    std::array<double, kEarthlyBranchCount> boundaries{};
    for (const auto& palace : detail::kShoushiPalaces) {
        boundaries[static_cast<std::size_t>(palace.branch)] =
            detail::normalize_degrees(
                detail::shoushi_mansion_start_from_ji_deg(
                    palace.mansion) +
                palace.degree_du * detail::kDegreesPerAncientDegree);
    }
    std::array<PalaceInterval, kEarthlyBranchCount> intervals{};
    for (std::size_t index = 0; index < kEarthlyBranchCount; ++index) {
        const double start = boundaries[index];
        const double next =
            boundaries[(index + kEarthlyBranchCount - 1) %
                       kEarthlyBranchCount];
        const double end = next > start ? next : next + 360.0;
        intervals[index] = {
            start,
            end,
            static_cast<EarthlyBranch>(index),
        };
    }
    return intervals;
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
static_assert(std::size(detail::kShenshaStemRangeNames) == 12);
static_assert(std::size(detail::kShenshaStemRangeCodes) == 12);
static_assert(std::size(detail::kShenshaStemRangeFromMansions) == 12);
static_assert(std::size(detail::kShenshaStemRangeFromDegrees) == 12);
static_assert(std::size(detail::kShenshaStemRangeToMansions) == 12);
static_assert(std::size(detail::kShenshaStemRangeToDegrees) == 12);
static_assert(std::size(detail::kShenshaGuaqiTrigrams) ==
              kHeavenlyStemCount);
static_assert(std::size(detail::kShenshaGuaqiPalaces) ==
              kHeavenlyStemCount);
static_assert(std::size(detail::kShenshaLuxunBranches) ==
              kHeavenlyStemCount);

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

ShenshaPlacement shensha_palaces(ShenshaValue value) noexcept {
    ShenshaPlacement placement;
    if (value.kind == ShenshaValue::Kind::Branch) {
        if (value.index < kEarthlyBranchCount) {
            placement.branches[0] =
                static_cast<EarthlyBranch>(value.index);
            placement.count = 1;
        }
        return placement;
    }
    std::uint8_t code = 0;
    if (value.kind == ShenshaValue::Kind::Stem &&
        value.index < kHeavenlyStemCount) {
        code = static_cast<std::uint8_t>(13 + value.index);
    } else if (value.kind == ShenshaValue::Kind::Trigram &&
               value.index < kTrigramCount) {
        code = static_cast<std::uint8_t>(23 + value.index);
    } else {
        return placement;
    }

    std::size_t range = 0;
    while (range < std::size(detail::kShenshaStemRangeCodes) &&
           detail::kShenshaStemRangeCodes[range] != code) {
        ++range;
    }
    if (range == std::size(detail::kShenshaStemRangeCodes)) {
        return placement;
    }

    const auto position = [](std::uint8_t mansion,
                             std::uint8_t degree) noexcept {
        return detail::normalize_degrees(
            detail::shoushi_mansion_start_from_ji_deg(
                static_cast<Mansion>(mansion)) +
            static_cast<double>(degree) *
                detail::kDegreesPerAncientDegree);
    };
    const double from = position(
        detail::kShenshaStemRangeFromMansions[range],
        detail::kShenshaStemRangeFromDegrees[range]);
    double to = position(detail::kShenshaStemRangeToMansions[range],
                         detail::kShenshaStemRangeToDegrees[range]);
    if (to < from) {
        to += 360.0;
    }

    const auto intervals = shoushi_palace_intervals();
    std::array<RangeHit, kEarthlyBranchCount> hits{};
    std::size_t hit_count = 0;
    for (const auto& interval : intervals) {
        for (int shift = -1; shift <= 1; ++shift) {
            const double offset = static_cast<double>(shift) * 360.0;
            const double start = interval.start + offset;
            const double end = interval.end + offset;
            if (start >= to || end <= from) {
                continue;
            }
            const double at = start > from ? start : from;
            std::size_t index = hit_count;
            while (index > 0 && hits[index - 1].at > at) {
                hits[index] = hits[index - 1];
                --index;
            }
            hits[index] = {at, interval.branch};
            ++hit_count;
        }
    }

    for (std::size_t index = 0;
         index < hit_count && index < placement.branches.size();
         ++index) {
        placement.branches[index] = hits[index].branch;
        ++placement.count;
    }
    return placement;
}

std::array<ShenshaStemRange, kShenshaStemRangeCount>
shensha_stem_ranges() noexcept {
    std::array<ShenshaStemRange, kShenshaStemRangeCount> ranges{};
    for (std::size_t index = 0; index < ranges.size(); ++index) {
        auto& range = ranges[index];
        range.value = decode_value(detail::kShenshaStemRangeCodes[index]);
        range.from = make_position(
            detail::kShenshaStemRangeFromMansions[index],
            detail::kShenshaStemRangeFromDegrees[index]);
        range.to = make_position(
            detail::kShenshaStemRangeToMansions[index],
            detail::kShenshaStemRangeToDegrees[index]);
        range.placement = shensha_palaces(range.value);
    }
    return ranges;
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
        entry.placement = shensha_palaces(entry.value);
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

std::expected<GuaqiResult, std::string>
guaqi(const GuaqiInput& input) {
    // 逆数口径按《张果星宗》卷五百六十八两则算例：起点赋年干，
    // 每沿地支逆序退一宫，天干进一位。
    const int stem = static_cast<int>(input.year_stem);
    if (stem < 0 || stem >= static_cast<int>(kHeavenlyStemCount)) {
        return std::unexpected("invalid guaqi year stem");
    }
    if (!valid_branch(input.sun_palace) ||
        !valid_branch(input.moon_palace)) {
        return std::unexpected("invalid guaqi sun or moon palace");
    }
    const int start = detail::kShenshaGuaqiPalaces[stem];
    const int light = static_cast<int>(
        input.day_birth ? input.sun_palace : input.moon_palace);
    const int branch_count = static_cast<int>(kEarthlyBranchCount);
    const int steps = (start - light + branch_count) % branch_count;
    const int result_stem =
        (stem + steps) % static_cast<int>(kHeavenlyStemCount);

    GuaqiResult result;
    result.trigram =
        static_cast<Trigram>(detail::kShenshaGuaqiTrigrams[stem]);
    result.trigram_palace = static_cast<EarthlyBranch>(start);
    result.light_palace = static_cast<EarthlyBranch>(light);
    result.steps = static_cast<std::size_t>(steps);
    result.result_stem = static_cast<HeavenlyStem>(result_stem);
    result.lu_palace = static_cast<EarthlyBranch>(
        detail::kShenshaLuxunBranches[result_stem]);
    return result;
}

std::expected<ShenshaInput, std::string>
shensha_input(const FourPillars& pillars) {
    const auto cycle =
        sixty_cycle_index(pillars.year.stem, pillars.year.branch);
    if (!cycle) {
        return std::unexpected("invalid shensha bridge year pillar: " +
                               cycle.error());
    }
    if (!valid_branch(pillars.month.branch)) {
        return std::unexpected("invalid shensha bridge month branch");
    }
    if (!valid_branch(pillars.hour.branch)) {
        return std::unexpected("invalid shensha bridge hour branch");
    }
    return ShenshaInput{pillars.year.stem, pillars.year.branch,
                        pillars.month.branch, pillars.hour.branch};
}

std::expected<ShenshaResult, std::string>
shensha_at(const CivilDateTime& local_civil_time,
           FourPillarsOptions options) {
    const auto pillars = four_pillars(local_civil_time, options);
    if (!pillars) {
        return std::unexpected("shensha bridge four pillars: " +
                               pillars.error());
    }
    const auto input = shensha_input(*pillars);
    if (!input) {
        return std::unexpected(input.error());
    }
    return shensha(*input);
}

}  // namespace qizheng
