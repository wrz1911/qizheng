#include "qizheng/life.hpp"

#include <array>
#include <cmath>
#include <expected>
#include <limits>
#include <string>
#include <string_view>

#include "goodstar_life_ruler.inc"
#include "mansion_internal.hpp"

namespace qizheng {
namespace {

constexpr std::array<std::string_view, kEarthlyBranchCount> kBranchNames = {
    "子", "丑", "寅", "卯", "辰", "巳",
    "午", "未", "申", "酉", "戌", "亥",
};

static_assert(detail::kLifeRulerMansionCount == kMansionCount);
static_assert(detail::kShoushiPalaceCount == kEarthlyBranchCount);

[[nodiscard]] bool valid_branch(EarthlyBranch branch) noexcept {
    return static_cast<std::size_t>(branch) < kEarthlyBranchCount;
}

[[nodiscard]] bool valid_mansion(Mansion mansion) noexcept {
    return static_cast<std::size_t>(mansion) < kMansionCount;
}

[[nodiscard]] std::expected<void, std::string>
validate_branch(EarthlyBranch branch) {
    if (!valid_branch(branch)) {
        return std::unexpected("invalid earthly branch");
    }
    return {};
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

[[nodiscard]] int life_steps(EarthlyBranch hour_branch) noexcept {
    int steps = (3 - branch_index(hour_branch)) %
                static_cast<int>(kEarthlyBranchCount);
    if (steps < 0) {
        steps += static_cast<int>(kEarthlyBranchCount);
    }
    return steps;
}

}  // namespace

std::string_view branch_name(EarthlyBranch branch) noexcept {
    const auto index = static_cast<std::size_t>(branch);
    return index < kEarthlyBranchCount ? kBranchNames[index]
                                       : std::string_view{};
}

std::expected<EarthlyBranch, std::string>
palace_of_longitude(double apparent_ecliptic_longitude_deg, double jd_tdb,
                    MansionOptions options) {
    if (const auto valid = detail::validate_mansion_options(options); !valid) {
        return std::unexpected(valid.error());
    }
    if (!std::isfinite(apparent_ecliptic_longitude_deg) ||
        !std::isfinite(jd_tdb)) {
        return std::unexpected("longitude and jd_tdb must be finite");
    }

    const double x = detail::shoushi_scale_x(apparent_ecliptic_longitude_deg,
                                             jd_tdb);
    double best_past = std::numeric_limits<double>::max();
    EarthlyBranch best = EarthlyBranch::Zi;
    for (const auto& palace : detail::kShoushiPalaces) {
        if (!valid_branch(palace.branch) || !valid_mansion(palace.mansion)) {
            return std::unexpected("invalid palace data");
        }
        double boundary =
            detail::shoushi_mansion_start_from_ji_deg(palace.mansion) +
            palace.degree_du * detail::kDegreesPerAncientDegree;
        boundary = detail::normalize_degrees(boundary);
        double past = detail::normalize_degrees(x - boundary);
        if (past > 360.0 - detail::kBoundaryEpsilonDeg) {
            past = 0.0;
        }
        if (past < best_past) {
            best_past = past;
            best = palace.branch;
        }
    }
    return best;
}

std::expected<std::array<double, kEarthlyBranchCount>, std::string>
palace_start_longitudes_deg(double jd_tdb, MansionOptions options) {
    if (const auto valid = detail::validate_mansion_options(options); !valid) {
        return std::unexpected(valid.error());
    }
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected("jd_tdb must be finite");
    }

    std::array<double, kEarthlyBranchCount> result{};
    for (const auto& palace : detail::kShoushiPalaces) {
        if (!valid_branch(palace.branch) || !valid_mansion(palace.mansion)) {
            return std::unexpected("invalid palace data");
        }
        double boundary =
            detail::shoushi_mansion_start_from_ji_deg(palace.mansion) +
            palace.degree_du * detail::kDegreesPerAncientDegree;
        result[static_cast<std::size_t>(palace.branch)] =
            detail::shoushi_longitude_from_x(boundary, jd_tdb);
    }
    return result;
}

std::expected<EarthlyBranch, std::string>
life_palace(EarthlyBranch sun_palace, EarthlyBranch hour_branch) {
    if (const auto valid = validate_branch(sun_palace); !valid) {
        return std::unexpected(valid.error());
    }
    if (const auto valid = validate_branch(hour_branch); !valid) {
        return std::unexpected(valid.error());
    }
    const int steps = life_steps(hour_branch);
    return branch_from_index(branch_index(sun_palace) + steps);
}

std::expected<LifePoint, std::string>
life_degree(const MansionPosition& sun_mansion,
            EarthlyBranch sun_palace, EarthlyBranch hour_branch) {
    if (!valid_mansion(sun_mansion.mansion)) {
        return std::unexpected("invalid sun mansion");
    }
    if (!std::isfinite(sun_mansion.degree) || sun_mansion.degree < 0.0 ||
        sun_mansion.degree >= 360.0) {
        return std::unexpected("sun mansion degree must be in [0, 360)");
    }
    if (const auto valid = validate_branch(sun_palace); !valid) {
        return std::unexpected(valid.error());
    }
    if (const auto valid = validate_branch(hour_branch); !valid) {
        return std::unexpected(valid.error());
    }

    const int steps = life_steps(hour_branch);
    const auto sun_index = static_cast<std::size_t>(sun_mansion.mansion);
    double ruler_position = detail::normalize_degrees(
        detail::kLifeRulerStartDeg[sun_index] + sun_mansion.degree -
        30.0 * static_cast<double>(steps));
    if (ruler_position >= 360.0 - detail::kBoundaryEpsilonDeg) {
        ruler_position = 0.0;
    }

    Mansion matched = Mansion::Jiao;
    double matched_start = 0.0;
    for (std::size_t index = 0; index < kMansionCount; ++index) {
        const double start = detail::kLifeRulerStartDeg[index];
        if (start > ruler_position + detail::kBoundaryEpsilonDeg) {
            break;
        }
        matched = static_cast<Mansion>(index);
        matched_start = start;
    }

    double degree = ruler_position - matched_start;
    if (degree < 0.0) {
        degree = 0.0;
    }

    LifePoint result;
    result.palace =
        branch_from_index(branch_index(sun_palace) + steps);
    result.position.mansion = matched;
    result.position.degree = degree;
    result.position.ancient_degree =
        degree / detail::kDegreesPerAncientDegree;
    result.ruler_position_deg = ruler_position;
    return result;
}

std::expected<LifePoint, std::string>
life_point(double sun_apparent_ecliptic_longitude_deg, double jd_tdb,
           EarthlyBranch hour_branch, MansionOptions options) {
    if (const auto valid = validate_branch(hour_branch); !valid) {
        return std::unexpected(valid.error());
    }
    const auto sun_mansion = locate_mansion(
        sun_apparent_ecliptic_longitude_deg, jd_tdb, options);
    if (!sun_mansion) {
        return std::unexpected(sun_mansion.error());
    }
    const auto sun_palace = palace_of_longitude(
        sun_apparent_ecliptic_longitude_deg, jd_tdb, options);
    if (!sun_palace) {
        return std::unexpected(sun_palace.error());
    }
    return life_degree(*sun_mansion, *sun_palace, hour_branch);
}

}  // namespace qizheng
