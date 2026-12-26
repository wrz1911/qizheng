#include "qizheng/limit.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <expected>
#include <iterator>
#include <optional>
#include <string>

#include "goodstar_life_ruler.inc"
#include "goodstar_limits.inc"
#include "mansion_internal.hpp"

namespace qizheng {
namespace {

// limits.json: 每三度管一岁；走完命宫、进入相貌宫的虚岁为
// 十一加命度在命宫里的度数除以三取整。
inline constexpr int kLimitBaseAge = 11;
inline constexpr double kLimitDegreesPerYear = 3.0;

inline constexpr std::array<House, 15> kChildLimitHouses = {
    House::Life,     House::Wealth,   House::Health,
    House::Spouse,   House::Fortune,  House::Career,
    House::Travel,   House::Health,   House::Spouse,
    House::Servants, House::Children, House::Property,
    House::Siblings, House::Wealth,   House::Life,
};

[[nodiscard]] bool valid_branch(EarthlyBranch branch) noexcept {
    return static_cast<std::size_t>(branch) < kEarthlyBranchCount;
}

[[nodiscard]] std::optional<double>
palace_edge_on_ruler_deg(EarthlyBranch branch) noexcept {
    for (const auto& palace : detail::kShoushiPalaces) {
        if (palace.branch != branch) {
            continue;
        }
        const auto index = static_cast<std::size_t>(palace.mansion);
        return detail::kLifeRulerStartDeg[index] +
               palace.degree_du * detail::kDegreesPerAncientDegree;
    }
    return std::nullopt;
}

[[nodiscard]] std::optional<EarthlyBranch>
fly_limit_branch_at(
    EarthlyBranch life_palace,
    const std::array<LimitRange, kLimitRangeCount>& ranges,
    double age) noexcept {
    if (!valid_branch(life_palace) || !std::isfinite(age) || age < 1.0) {
        return std::nullopt;
    }
    for (const LimitRange& range : ranges) {
        if (static_cast<std::size_t>(range.house) >= kHouseCount) {
            return std::nullopt;
        }
        if (!(age >= range.start_age && age < range.end_age)) {
            continue;
        }
        const int home =
            (static_cast<int>(life_palace) -
             static_cast<int>(range.house) +
             static_cast<int>(kEarthlyBranchCount)) %
            static_cast<int>(kEarthlyBranchCount);
        const auto yin_yang = branch_yin_yang(
            static_cast<EarthlyBranch>(home));
        if (!yin_yang) {
            return std::nullopt;
        }
        const bool yang = *yin_yang == BranchYinYang::Yang;
        constexpr std::array<int, 6> kYangOffsets = {0, 0, 6, 6, 4, 8};
        constexpr std::array<int, 6> kYinOffsets = {0, 0, 6, 6, 8, 4};
        const auto& offsets = yang ? kYangOffsets : kYinOffsets;
        const double delta = age - range.start_age;
        if (!std::isfinite(delta) || delta < 0.0) {
            return std::nullopt;
        }
        const auto step = static_cast<int>(std::floor(delta + 1e-9));
        if (step < 0) {
            return std::nullopt;
        }
        const int branch =
            (home + offsets[static_cast<std::size_t>(step) %
                            offsets.size()]) %
            static_cast<int>(kEarthlyBranchCount);
        return static_cast<EarthlyBranch>(branch);
    }
    return std::nullopt;
}

}  // namespace

static_assert(std::size(detail::kLimitPalaceYears) == kLimitSegmentCount);
static_assert(kLimitRangeCount == kLimitSegmentCount + 1);

std::array<double, kLimitSegmentCount> limit_years() noexcept {
    return std::to_array(detail::kLimitPalaceYears);
}

std::expected<LimitStart, std::string>
limit_start(const LifePoint& life) {
    if (!valid_branch(life.palace)) {
        return std::unexpected("invalid limit palace");
    }
    if (!std::isfinite(life.ruler_position_deg) ||
        life.ruler_position_deg < 0.0 ||
        life.ruler_position_deg >= 360.0) {
        return std::unexpected(
            "limit ruler position must be in [0, 360)");
    }
    const auto edge = palace_edge_on_ruler_deg(life.palace);
    if (!edge) {
        return std::unexpected("missing limit palace boundary");
    }
    double inside = detail::normalize_degrees(
        life.ruler_position_deg - *edge);
    if (inside >= 360.0 - detail::kBoundaryEpsilonDeg) {
        inside = 0.0;
    }
    LimitStart result;
    result.degree_in_palace = inside;
    result.first_age =
        kLimitBaseAge +
        static_cast<int>(std::floor(inside / kLimitDegreesPerYear));
    return result;
}

std::expected<std::array<LimitRange, kLimitRangeCount>, std::string>
limit_ranges(const LimitStart& start) {
    if (start.first_age < 2) {
        return std::unexpected(
            "limit first age must be at least 2");
    }
    std::array<LimitRange, kLimitRangeCount> result{};
    const double first_age = static_cast<double>(start.first_age);
    result[0] = LimitRange{House::Life, 1.0, first_age};
    double age = first_age;
    const auto years = limit_years();
    for (std::size_t index = 0; index < kLimitSegmentCount; ++index) {
        const double end_age = age + years[index];
        result[index + 1] =
            LimitRange{kLimitHouseOrder[index], age, end_age};
        age = end_age;
    }
    return result;
}

std::optional<EarthlyBranch>
small_limit_palace(EarthlyBranch life_palace, int age) noexcept {
    if (!valid_branch(life_palace) || age < 1) {
        return std::nullopt;
    }
    const int steps =
        (age - 1) % static_cast<int>(kEarthlyBranchCount);
    int index = static_cast<int>(life_palace) - steps;
    index %= static_cast<int>(kEarthlyBranchCount);
    if (index < 0) {
        index += static_cast<int>(kEarthlyBranchCount);
    }
    return static_cast<EarthlyBranch>(index);
}

std::optional<int>
child_limit_end_age(double degree_in_palace) noexcept {
    if (!std::isfinite(degree_in_palace) || degree_in_palace < 0.0) {
        return std::nullopt;
    }
    return static_cast<int>(
        std::lround(9.0 + degree_in_palace / kLimitDegreesPerYear));
}

std::optional<EarthlyBranch>
child_limit_palace(EarthlyBranch life_palace, int age) noexcept {
    if (!valid_branch(life_palace) || age < 1) {
        return std::nullopt;
    }
    std::size_t index = static_cast<std::size_t>(age - 1);
    if (index >= kChildLimitHouses.size()) {
        index = kChildLimitHouses.size() - 1;
    }
    int branch = static_cast<int>(life_palace) -
                 static_cast<int>(kChildLimitHouses[index]);
    branch %= static_cast<int>(kEarthlyBranchCount);
    if (branch < 0) {
        branch += static_cast<int>(kEarthlyBranchCount);
    }
    return static_cast<EarthlyBranch>(branch);
}

std::optional<EarthlyBranch>
month_limit_palace(EarthlyBranch life_palace, int age,
                   int birth_lunar_month,
                   int current_lunar_month) noexcept {
    if (!valid_branch(life_palace) || age < 1 ||
        birth_lunar_month < 1 || birth_lunar_month > 12 ||
        current_lunar_month < 1 || current_lunar_month > 12) {
        return std::nullopt;
    }
    int index = current_lunar_month - birth_lunar_month;
    if (index < 0) {
        index += 12;
        index += age - 2;
    } else {
        index += age - 1;
    }
    int branch = static_cast<int>(life_palace) - index;
    branch %= static_cast<int>(kEarthlyBranchCount);
    if (branch < 0) {
        branch += static_cast<int>(kEarthlyBranchCount);
    }
    return static_cast<EarthlyBranch>(branch);
}

std::optional<FlyLimit>
fly_limit_palace(
    EarthlyBranch life_palace,
    const std::array<LimitRange, kLimitRangeCount>& ranges,
    int age) noexcept {
    if (age < 1) {
        return std::nullopt;
    }
    const auto first =
        fly_limit_branch_at(life_palace, ranges,
                            static_cast<double>(age));
    if (!first) {
        return std::nullopt;
    }
    FlyLimit result{*first, std::nullopt};
    const auto last = fly_limit_branch_at(
        life_palace, ranges,
        static_cast<double>(age) + 1.0 - 1e-6);
    if (last && *last != *first) {
        result.second = *last;
    }
    return result;
}

}  // namespace qizheng
