#pragma once

#include <cstdint>
#include <string_view>
#include <vector>

#include "qizheng/chart.hpp"

namespace qizheng {

/// 星格吉凶分类。只按 GoodStar 条目来源篇名中的“合格”“忌格/愚格”
/// 归纳；来源篇名不足以判定的条目为未分类，不代表中性评价。
enum class StarPatternNature : std::uint8_t {
    Auspicious,
    Inauspicious,
    Unclassified,
};

/// 分类名称：吉、忌、未分。
[[nodiscard]] std::string_view
star_pattern_nature_name(StarPatternNature nature) noexcept;

/// 一个命中的星格：名称使用 GoodStar `styles.json` 中的标准名，规则为
/// 当前实现使用的可判定条件摘要。
struct StarPatternMatch {
    std::string_view name;
    std::string_view rule;
    StarPatternNature nature = StarPatternNature::Unclassified;
};

/// 返回命盘命中的首批星格（按 `docs/STAR_PATTERNS.md` 的固定规则表顺序）。
///
/// 当前实现 52 条可由星曜所在宫支、明确点名的宿度、命/身宫或所在人事宫
/// 直接判定的条目；不判断昼夜、生月、命/身度、神煞组合、用神、庙旺加权
/// 或吉凶强弱。`nature` 仅按 GoodStar 来源篇名中的“合格”“忌格/愚格”
/// 归类，未分类不代表中性；未收录的星格与需额外输入（生月、昼夜等）的
/// 条目不在本函数范围。
[[nodiscard]] std::vector<StarPatternMatch> star_patterns(const Chart& chart);

}  // namespace qizheng
