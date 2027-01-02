#include "qizheng/ganzhi_nature.hpp"

namespace qizheng {
namespace {

bool valid_stem(HeavenlyStem stem) noexcept {
    return static_cast<unsigned>(stem) < kHeavenlyStemCount;
}

bool valid_branch(EarthlyBranch branch) noexcept {
    return static_cast<unsigned>(branch) < kEarthlyBranchCount;
}

bool valid_rule(LongLifeRule rule) noexcept {
    return rule == LongLifeRule::YinYangSeparate || rule == LongLifeRule::WuXingShared;
}

bool valid_stage(LongLifeStage stage) noexcept {
    return static_cast<unsigned>(stage) < kLongLifeStageCount;
}

}  // namespace

std::optional<bool> heavenly_stem_is_yang(HeavenlyStem stem) noexcept {
    if (!valid_stem(stem)) {
        return std::nullopt;
    }
    return (static_cast<int>(stem) % 2) == 0;
}

bool earthly_branch_wuxing(EarthlyBranch branch, WuXing& out) noexcept {
    if (!valid_branch(branch)) {
        return false;
    }
    switch (branch) {
        case EarthlyBranch::Yin:
        case EarthlyBranch::Mao:
            out = WuXing::Wood;
            return true;
        case EarthlyBranch::Si:
        case EarthlyBranch::Wu:
            out = WuXing::Fire;
            return true;
        case EarthlyBranch::Shen:
        case EarthlyBranch::You:
            out = WuXing::Metal;
            return true;
        case EarthlyBranch::Hai:
        case EarthlyBranch::Zi:
            out = WuXing::Water;
            return true;
        case EarthlyBranch::Chen:
        case EarthlyBranch::Xu:
        case EarthlyBranch::Chou:
        case EarthlyBranch::Wei:
            out = WuXing::Earth;
            return true;
    }
    return false;
}

std::optional<bool> earthly_branch_is_yang(EarthlyBranch branch) noexcept {
    if (!valid_branch(branch)) {
        return std::nullopt;
    }
    return (static_cast<int>(branch) % 2) == 0;
}

std::string_view long_life_rule_name(LongLifeRule rule) noexcept {
    switch (rule) {
        case LongLifeRule::YinYangSeparate:
            return "阳生阴死";
        case LongLifeRule::WuXingShared:
            return "五行同生";
    }
    return {};
}

std::optional<EarthlyBranch>
long_life_start_branch(HeavenlyStem stem, LongLifeRule rule) noexcept {
    if (!valid_stem(stem) || !valid_rule(rule)) {
        return std::nullopt;
    }
    const int s = static_cast<int>(stem);
    if (rule == LongLifeRule::YinYangSeparate) {
        // 口诀：甲亥 乙午 丙戊寅 丁己酉 庚巳 辛子 壬申 癸卯
        static const EarthlyBranch start[10] = {
            EarthlyBranch::Hai, EarthlyBranch::Wu,   EarthlyBranch::Yin,
            EarthlyBranch::You, EarthlyBranch::Yin,  EarthlyBranch::You,
            EarthlyBranch::Si,  EarthlyBranch::Zi,   EarthlyBranch::Shen,
            EarthlyBranch::Mao,
        };
        return start[s];
    }
    // WuXingShared：木（甲乙）亥、火土（丙丁戊己）寅、金（庚辛）巳、水（壬癸）申。
    static const EarthlyBranch start_shared[10] = {
        EarthlyBranch::Hai,  EarthlyBranch::Hai,  EarthlyBranch::Yin,
        EarthlyBranch::Yin,  EarthlyBranch::Yin,  EarthlyBranch::Yin,
        EarthlyBranch::Si,   EarthlyBranch::Si,   EarthlyBranch::Shen,
        EarthlyBranch::Shen,
    };
    return start_shared[s];
}

std::optional<LongLifeStage>
stem_long_life_stage_at(HeavenlyStem stem, EarthlyBranch branch,
                        LongLifeRule rule) noexcept {
    const auto start = long_life_start_branch(stem, rule);
    if (!start || !valid_branch(branch)) {
        return std::nullopt;
    }
    const bool is_yang = (static_cast<int>(stem) % 2) == 0;
    const int sign = (rule == LongLifeRule::WuXingShared || is_yang) ? 1 : -1;
    int s = ((static_cast<int>(branch) - static_cast<int>(*start)) * sign) % 12;
    if (s < 0) {
        s += 12;
    }
    return static_cast<LongLifeStage>(s);
}

std::optional<EarthlyBranch>
stem_long_life_stage_branch(HeavenlyStem stem, LongLifeStage stage,
                            LongLifeRule rule) noexcept {
    const auto start = long_life_start_branch(stem, rule);
    if (!start || !valid_stage(stage)) {
        return std::nullopt;
    }
    const bool is_yang = (static_cast<int>(stem) % 2) == 0;
    const int sign = (rule == LongLifeRule::WuXingShared || is_yang) ? 1 : -1;
    int b = (static_cast<int>(*start) +
             sign * static_cast<int>(stage)) % 12;
    if (b < 0) {
        b += 12;
    }
    return static_cast<EarthlyBranch>(b);
}

std::expected<std::array<LongLifeStage, kEarthlyBranchCount>, std::string>
stem_long_life_table(HeavenlyStem stem, LongLifeRule rule) {
    if (!valid_stem(stem) || !valid_rule(rule)) {
        return std::unexpected("stem longevity: invalid stem or rule");
    }
    std::array<LongLifeStage, kEarthlyBranchCount> out{};
    for (std::size_t b = 0; b < kEarthlyBranchCount; ++b) {
        const auto st = stem_long_life_stage_at(
            stem, static_cast<EarthlyBranch>(b), rule);
        if (!st) {
            return std::unexpected("stem longevity: stage computation failed");
        }
        out[static_cast<std::size_t>(b)] = *st;
    }
    return out;
}

std::expected<std::array<LongLifeStage, 4>, std::string>
four_pillars_day_master_longevity(const FourPillars& pillars,
                                  HeavenlyStem day_master, LongLifeRule rule) {
    if (!valid_stem(day_master) || !valid_rule(rule)) {
        return std::unexpected("stem longevity: invalid day master or rule");
    }
    const std::array<EarthlyBranch, 4> bs{{
        pillars.year.branch, pillars.month.branch,
        pillars.day.branch, pillars.hour.branch}};
    std::array<LongLifeStage, 4> out{};
    for (std::size_t i = 0; i < 4; ++i) {
        const auto st = stem_long_life_stage_at(day_master, bs[i], rule);
        if (!st) {
            return std::unexpected("stem longevity: invalid pillar branch");
        }
        out[i] = *st;
    }
    return out;
}

}  // namespace qizheng
