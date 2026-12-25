#pragma once

#include <string_view>
#include <vector>

#include "qizheng/chart.hpp"

namespace qizheng {

/// 一个命中的星格：名称使用 GoodStar `styles.json` 中的标准名，规则为
/// 当前实现使用的可判定条件摘要。
struct StarPatternMatch {
    std::string_view name;
    std::string_view rule;
};

/// 返回命盘命中的首批星格（按 `docs/STAR_PATTERNS.md` 的固定规则表顺序）。
///
/// 当前实现 52 条可由星曜所在宫支、明确点名的宿度、命/身宫或所在人事宫
/// 直接判定的条目；不判断昼夜、生月、命/身度、神煞组合、用神、庙旺加权
/// 或吉凶等级。未收录的星格与需额外输入（生月、昼夜等）的条目不在本函数
/// 范围。
[[nodiscard]] std::vector<StarPatternMatch> star_patterns(const Chart& chart);

}  // namespace qizheng
