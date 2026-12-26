#pragma once

#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

#include "qizheng/chart.hpp"
#include "qizheng/ganzhi.hpp"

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

/// 星格判定上下文：出生月支、昼夜、出生年柱（年干/年支）与出生时支。
/// 缺省时不判定
/// 需要相应条件的星格；月支使用调用方显式给出的月支（应用当前为
/// 四柱/节气月支），不在此处换算农历月；月相由 `Chart` 内的太阳/太阴
/// 黄经差近似；年柱用于羊刃、天狗等按年干/年支起例的神煞；时支与
/// 月支用于斗杓指禄（斗杓神煞按生月与生时定位）。
struct StarPatternContext {
    std::optional<EarthlyBranch> month_branch = std::nullopt;
    std::optional<bool> day_birth = std::nullopt;
    std::optional<HeavenlyStem> year_stem = std::nullopt;
    std::optional<EarthlyBranch> year_branch = std::nullopt;
    std::optional<EarthlyBranch> hour_branch = std::nullopt;
};

/// 返回命盘命中的星格（按 `docs/STAR_PATTERNS.md` 的固定规则表顺序）。
///
/// 当前实现 144 条命名条目，以及 GoodStar 参数化 7 组的 244 个实例：
/// 日月拱某宫、日月夹某宫 48 个（宫 24 个，某星/某主 24 个）；
/// 日月拱某神煞、日月夹某神煞 48 个（神煞落宫取显式年柱/月支/时支/
/// 昼夜上下文）；
/// 命入某宫、身居某宫 22 个（命主星、身主星分别取命宫、身宫宫支主星
/// 入宫）；
/// 财田官福妻嗣守某宫、入某宫 67 个（六宫宫主星入宫），财田官福妻嗣
/// 失躔垣、星殿垣 24 个（六宫宫主星升殿、居垣、失躔、失垣），
/// 命临某神煞、身临某神煞 35 个（命宫、身宫与神煞落宫或十二长生阶段
/// 比较）。
/// 前者可由星曜所在宫支、明确点名的宿度、命/身宫、所在人事宫、
/// 日月黄经月相、年干/年支神煞、月支/时支斗杓神煞、七政/四余黄道连续
/// 或命/身度两歧边界判定。星格强弱评价等尚未实现。不判断命/身度
/// 强弱、神煞组合、用神、庙旺加权或吉凶强弱。
/// `nature` 按 GoodStar 来源篇名中的“合格”“忌格/愚格”归类，未分类
/// 不代表中性。`context.month_branch` /
/// `context.day_birth` 存在时，才判定需要月支或昼夜的条目；缺失条件的
/// 条目不会命中。
[[nodiscard]] std::vector<StarPatternMatch> star_patterns(const Chart& chart);
[[nodiscard]] std::vector<StarPatternMatch>
star_patterns(const Chart& chart, const StarPatternContext& context);

}  // namespace qizheng
