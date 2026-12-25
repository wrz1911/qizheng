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

}  // namespace qizheng
