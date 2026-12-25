#pragma once

#include <array>
#include <cstddef>
#include <expected>
#include <string>

#include "qizheng/life.hpp"

namespace qizheng {

/// 命宫以后十一段大限的段数。
inline constexpr std::size_t kLimitSegmentCount = kHouseCount - 1;

/// 命宫以后各段的顺序：相貌、福德、官禄、迁移、疾厄、夫妻、
/// 奴仆、男女、田宅、兄弟、财帛。
inline constexpr std::array<House, kLimitSegmentCount> kLimitHouseOrder = {
    House::Appearance, House::Fortune,  House::Career,
    House::Travel,     House::Health,   House::Spouse,
    House::Servants,   House::Children, House::Property,
    House::Siblings,   House::Wealth,
};

/// 大限起岁与命宫段内度数。
struct LimitStart {
    /// 命度在命宫内的度数：量天尺 360 度制，从命宫宫界量到命度。
    double degree_in_palace = 0.0;
    /// 走完命宫、进入相貌宫的虚岁。
    int first_age = 11;

    friend constexpr bool operator==(LimitStart,
                                     LimitStart) noexcept = default;
};

/// 命宫以后各段的大限年数，顺序与 `kLimitHouseOrder` 一致。
[[nodiscard]] std::array<double, kLimitSegmentCount>
limit_years() noexcept;

/// 由命宫与命度求大限起岁。
///
/// 命度在命宫内的度数从 `shoushi-mansions` 的过宫度数在量天尺上的位置
/// 量起；起岁按 `11 + floor(度数 / 3)` 计算。这里的命度是量天尺上的
/// 连续位置，不使用古籍印刷盘“整数度取该古度正中”的读数约定。
/// 命度必须来自量天尺（`LifePoint::ruler_position_deg`）。
[[nodiscard]] std::expected<LimitStart, std::string>
limit_start(const LifePoint& life);

}  // namespace qizheng
