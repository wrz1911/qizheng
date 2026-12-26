#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>

#include "qizheng/chart.hpp"
#include "qizheng/ganzhi.hpp"

namespace qizheng {

/// 命宫恩、用、仇、难四种关系，顺序为恩、用、仇、难。
enum class WuXingRelation : std::uint8_t {
    En,    // 生我
    Yong,  // 我生
    Chou,  // 我克
    Nan,   // 克我
};

inline constexpr std::size_t kWuXingRelationCount = 4;

/// 关系名称：“恩”“用”“仇”“难”；无效枚举返回空串。
[[nodiscard]] std::string_view
wuxing_relation_name(WuXingRelation relation) noexcept;

/// 五行相生：`from` 生 `to`。无效枚举报 false。
[[nodiscard]] bool wuxing_generates(WuXing from, WuXing to) noexcept;

/// 五行相克：`from` 克 `to`。无效枚举报 false。
[[nodiscard]] bool wuxing_overcomes(WuXing from, WuXing to) noexcept;

/// 命宫恩用仇难星曜集合；位 i 对应 `ChartBody(i)`。
///
/// 恩为生我、用为我生、仇为我克、难为克我。集合只含五曜四余，不含
/// 日、月，也不含同我（比和）类别。
struct WuXingRelationSet {
    std::uint16_t en = 0;
    std::uint16_t yong = 0;
    std::uint16_t chou = 0;
    std::uint16_t nan = 0;

    [[nodiscard]] constexpr std::uint16_t
    mask(WuXingRelation relation) const noexcept {
        switch (relation) {
            case WuXingRelation::En: return en;
            case WuXingRelation::Yong: return yong;
            case WuXingRelation::Chou: return chou;
            case WuXingRelation::Nan: return nan;
        }
        return 0;
    }

    [[nodiscard]] constexpr bool
    contains(WuXingRelation relation, ChartBody star) const noexcept {
        const auto index = static_cast<std::size_t>(star);
        return index < kChartBodyCount &&
               (mask(relation) &
                static_cast<std::uint16_t>(1u << index)) != 0;
    }

    [[nodiscard]] constexpr bool
    empty(WuXingRelation relation) const noexcept {
        return mask(relation) == 0;
    }

    friend constexpr bool operator==(WuXingRelationSet,
                                     WuXingRelationSet) noexcept = default;
};

/// 五曜与四余的五行：水星水、金星金、火星火、木星木、土星土；
/// 四余随正曜（罗火、计土、孛水、炁木）。日、月不参与五行生克，
/// 返回空值；无效星曜也返回空值。
[[nodiscard]] std::optional<WuXing>
chart_body_wuxing(ChartBody body) noexcept;

/// 命宫五行：子丑土、寅亥木、卯戌火、辰酉金、巳申水；午、未分别为
/// 太阳、太阴之位，不属于普通五行宫，返回空值。
[[nodiscard]] std::optional<WuXing>
life_palace_wuxing(EarthlyBranch life_palace) noexcept;

/// 命宫恩用仇难：普通十宫按宫五行与五曜四余生克求取；午宫立命按太阳
/// （恩金水、用火罗、仇土计、难木气），未宫立命按太阴（恩金、用木气、
/// 仇火罗、难土计）。无效宫支返回错误，错误带 `life palace wuxing`
/// 上下文。
[[nodiscard]] std::expected<WuXingRelationSet, std::string>
life_palace_wuxing_relations(EarthlyBranch life_palace);

}  // namespace qizheng
