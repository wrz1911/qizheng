#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>

#include "qizheng/chart.hpp"
#include "qizheng/ganzhi.hpp"
#include "qizheng/life.hpp"

namespace qizheng {

inline constexpr std::size_t kHuayaoRowCount = 18;
inline constexpr std::size_t kHuayaoTableCount = 24;
inline constexpr std::size_t kHuayaoRuleCount = 4;

/// 一组星曜，位序与 `ChartBody` 一致。
struct ChartBodySet {
    std::uint16_t bits = 0;

    [[nodiscard]] constexpr bool contains(ChartBody body) const noexcept {
        const auto index = static_cast<std::size_t>(body);
        return index < kChartBodyCount &&
               (bits & static_cast<std::uint16_t>(1u << index)) != 0;
    }

    [[nodiscard]] constexpr bool empty() const noexcept {
        return bits == 0;
    }

    [[nodiscard]] constexpr std::uint16_t mask() const noexcept {
        return bits;
    }

    friend constexpr bool operator==(ChartBodySet,
                                     ChartBodySet) noexcept = default;
};

/// 年干化曜的一行。
struct HuayaoRowEntry {
    std::string_view name;
    ChartBodySet stars;
    /// 数据把此行列在 `xiong` 中；false 只表示未被该表列为四凶之一。
    bool inauspicious = false;
};

/// 其余按表或按规则所得的化曜。
struct HuayaoEntry {
    std::string_view name;
    ChartBodySet stars;
};

/// 化曜结果：十八个年干化曜、二十四张表与四条规则。
struct HuayaoResult {
    std::array<HuayaoRowEntry, kHuayaoRowCount> rows{};
    std::array<HuayaoEntry, kHuayaoTableCount> tables{};
    std::array<HuayaoEntry, kHuayaoRuleCount> rules{};
};

/// 化曜输入。年柱与节气月支由调用方提供；可用 `four_pillars` 推算，
/// 本函数不换算四柱。
struct HuayaoInput {
    HeavenlyStem year_stem = HeavenlyStem::Jia;
    EarthlyBranch year_branch = EarthlyBranch::Zi;
    /// 节气月的月支，不是农历月支。
    EarthlyBranch month_branch = EarthlyBranch::Zi;
    /// 命宫地支。
    EarthlyBranch life_branch = EarthlyBranch::Zi;
};

/// 计算化曜表。
///
/// 年干化曜按 `year_stem`；其余表按年干、年支、节气月支、命宫地支或
/// 年干 × 命宫地支取；科甲、寿元、禄元、马元按数据中的规则计算。
/// 无效干支组合或无效枚举报错；原表多星值（如“木孛”）保留为星曜集合。
[[nodiscard]] std::expected<HuayaoResult, std::string>
huayao(const HuayaoInput& input);

}  // namespace qizheng
