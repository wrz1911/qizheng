#include "qizheng/huayao.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <iterator>
#include <string>
#include <string_view>

#include "goodstar_huayao.inc"

namespace qizheng {
namespace {

constexpr std::size_t kYearStemIndex = 0;
constexpr std::size_t kYearBranchIndex = 1;
constexpr std::size_t kMonthBranchIndex = 2;
constexpr std::size_t kLifeBranchIndex = 3;
constexpr std::size_t kYearStemLifeBranchIndex = 4;

[[nodiscard]] constexpr std::uint16_t
body_mask(ChartBody body) noexcept {
    return static_cast<std::uint16_t>(
        1u << static_cast<std::size_t>(body));
}

[[nodiscard]] constexpr std::uint16_t
wuxing_star_mask(WuXing element) noexcept {
    switch (element) {
        case WuXing::Wood: return body_mask(ChartBody::Jupiter);
        case WuXing::Fire: return body_mask(ChartBody::Mars);
        case WuXing::Earth: return body_mask(ChartBody::Saturn);
        case WuXing::Metal: return body_mask(ChartBody::Venus);
        case WuXing::Water: return body_mask(ChartBody::Mercury);
    }
    return 0;
}

[[nodiscard]] bool valid_stem(HeavenlyStem stem) noexcept {
    return static_cast<std::size_t>(stem) < kHeavenlyStemCount;
}

[[nodiscard]] bool valid_branch(EarthlyBranch branch) noexcept {
    return static_cast<std::size_t>(branch) < kEarthlyBranchCount;
}

[[nodiscard]] std::expected<std::size_t, std::string>
table_index(std::uint8_t code, std::size_t stem, std::size_t branch,
            std::size_t month, std::size_t life) {
    switch (code) {
        case kYearStemIndex: return stem;
        case kYearBranchIndex: return branch;
        case kMonthBranchIndex: return month;
        case kLifeBranchIndex: return life;
        case kYearStemLifeBranchIndex:
            return stem * kEarthlyBranchCount + life;
        default:
            return std::unexpected("invalid huayao table index code");
    }
}

[[nodiscard]] ChartBodySet branch_stars(std::size_t branch) noexcept {
    return ChartBodySet{detail::kHuayaoBranchStars[branch]};
}

}  // namespace

static_assert(std::size(detail::kHuayaoRowNames) == kHuayaoRowCount);
static_assert(std::size(detail::kHuayaoRowMasks) == kHuayaoRowCount);
static_assert(std::size(detail::kHuayaoTableNames) == kHuayaoTableCount);
static_assert(std::size(detail::kHuayaoTableMasks) == kHuayaoTableCount);
static_assert(std::size(detail::kHuayaoRuleNames) == kHuayaoRuleCount);
static_assert(std::size(detail::kHuayaoBranchStars) == kEarthlyBranchCount);
static_assert(std::size(detail::kHuayaoLuxunBranches) ==
              kHeavenlyStemCount);
static_assert(std::size(detail::kHuayaoYimaBranches) ==
              kEarthlyBranchCount);

std::expected<HuayaoResult, std::string>
huayao(const HuayaoInput& input) {
    if (!valid_stem(input.year_stem)) {
        return std::unexpected("invalid huayao year stem");
    }
    if (!valid_branch(input.year_branch)) {
        return std::unexpected("invalid huayao year branch");
    }
    if (!valid_branch(input.month_branch)) {
        return std::unexpected("invalid huayao month branch");
    }
    if (!valid_branch(input.life_branch)) {
        return std::unexpected("invalid huayao life branch");
    }
    const auto stem = static_cast<std::size_t>(input.year_stem);
    const auto branch = static_cast<std::size_t>(input.year_branch);
    if ((stem % 2) != (branch % 2)) {
        return std::unexpected("invalid huayao sixty-cycle year pillar");
    }
    const auto month = static_cast<std::size_t>(input.month_branch);
    const auto life = static_cast<std::size_t>(input.life_branch);

    HuayaoResult result;
    for (std::size_t index = 0; index < kHuayaoRowCount; ++index) {
        auto& entry = result.rows[index];
        entry.name = detail::kHuayaoRowNames[index];
        entry.stars.bits = detail::kHuayaoRowMasks[index][stem];
        entry.inauspicious = detail::kHuayaoRowInauspicious[index];
    }
    for (std::size_t index = 0; index < kHuayaoTableCount; ++index) {
        auto& entry = result.tables[index];
        entry.name = detail::kHuayaoTableNames[index];
        const auto selected = table_index(
            detail::kHuayaoTableIndexCodes[index], stem, branch, month,
            life);
        if (!selected) {
            return std::unexpected(selected.error());
        }
        if (*selected >= detail::kHuayaoTableLengths[index]) {
            return std::unexpected("huayao table index out of range");
        }
        entry.stars.bits =
            detail::kHuayaoTableMasks[index][*selected];
    }

    result.rules[0].name = detail::kHuayaoRuleNames[0];
    result.rules[0].stars = branch_stars(
        (life + 6) % kEarthlyBranchCount);

    result.rules[1].name = detail::kHuayaoRuleNames[1];
    const auto sound = nayin_element(input.year_stem, input.year_branch);
    if (!sound) {
        return std::unexpected("huayao shouyuan: " + sound.error());
    }
    result.rules[1].stars.bits = wuxing_star_mask(*sound);

    result.rules[2].name = detail::kHuayaoRuleNames[2];
    result.rules[2].stars =
        branch_stars(detail::kHuayaoLuxunBranches[stem]);

    result.rules[3].name = detail::kHuayaoRuleNames[3];
    result.rules[3].stars =
        branch_stars(detail::kHuayaoYimaBranches[branch]);
    return result;
}

std::expected<HuayaoInput, std::string>
huayao_input(const FourPillars& pillars, EarthlyBranch life_branch) {
    const auto cycle =
        sixty_cycle_index(pillars.year.stem, pillars.year.branch);
    if (!cycle) {
        return std::unexpected("invalid huayao bridge year pillar: " +
                               cycle.error());
    }
    if (!valid_branch(pillars.month.branch)) {
        return std::unexpected("invalid huayao bridge month branch");
    }
    if (!valid_branch(life_branch)) {
        return std::unexpected("invalid huayao bridge life branch");
    }
    return HuayaoInput{pillars.year.stem, pillars.year.branch,
                       pillars.month.branch, life_branch};
}

std::expected<HuayaoResult, std::string>
huayao_at(const CivilDateTime& local_civil_time, EarthlyBranch life_branch,
          FourPillarsOptions options) {
    const auto pillars = four_pillars(local_civil_time, options);
    if (!pillars) {
        return std::unexpected("huayao bridge four pillars: " +
                               pillars.error());
    }
    const auto input = huayao_input(*pillars, life_branch);
    if (!input) {
        return std::unexpected(input.error());
    }
    return huayao(*input);
}

}  // namespace qizheng
