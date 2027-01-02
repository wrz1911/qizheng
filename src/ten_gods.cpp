#include "qizheng/ten_gods.hpp"

#include <optional>

#include "qizheng/ganzhi.hpp"
#include "qizheng/wuxing.hpp"

namespace qizheng {
namespace {

bool valid_stem(HeavenlyStem stem) noexcept {
    return static_cast<unsigned>(stem) < kHeavenlyStemCount;
}

bool valid_branch(EarthlyBranch branch) noexcept {
    return static_cast<unsigned>(branch) < kEarthlyBranchCount;
}

std::string_view ten_god_names[static_cast<std::size_t>(kTenGodCount)] = {
    "比肩", "劫财", "食神", "伤官", "偏财",
    "正财", "七杀", "正官", "偏印", "正印",
};

}  // namespace

std::string_view ten_god_name(TenGod god) noexcept {
    const auto idx = static_cast<unsigned>(god);
    return idx < kTenGodCount ? ten_god_names[idx] : std::string_view{};
}

bool heavenly_stem_wuxing(HeavenlyStem stem, WuXing& out) noexcept {
    if (!valid_stem(stem)) {
        return false;
    }
    // 甲乙木(0,1)、丙丁火(2,3)、戊己土(4,5)、庚辛金(6,7)、壬癸水(8,9)；
    // WuXing 枚举顺序为 Wood=0, Fire=1, Earth=2, Metal=3, Water=4。
    out = static_cast<WuXing>(static_cast<int>(stem) / 2);
    return true;
}

std::expected<TenGod, std::string>
ten_god_for_stems(HeavenlyStem day_master, HeavenlyStem target) {
    WuXing dm_wx = WuXing::Wood, t_wx = WuXing::Wood;
    if (!heavenly_stem_wuxing(day_master, dm_wx) ||
        !heavenly_stem_wuxing(target, t_wx)) {
        return std::unexpected("ten gods: invalid heavenly stem");
    }
    const bool same_yy =
        (static_cast<int>(day_master) % 2) == (static_cast<int>(target) % 2);
    if (dm_wx == t_wx) {
        return same_yy ? TenGod::BiJian : TenGod::JieCai;
    }
    if (wuxing_generates(dm_wx, t_wx)) {
        return same_yy ? TenGod::ShiShen : TenGod::ShangGuan;
    }
    if (wuxing_overcomes(dm_wx, t_wx)) {
        return same_yy ? TenGod::PianCai : TenGod::ZhengCai;
    }
    if (wuxing_overcomes(t_wx, dm_wx)) {
        return same_yy ? TenGod::QiSha : TenGod::ZhengGuan;
    }
    if (wuxing_generates(t_wx, dm_wx)) {
        return same_yy ? TenGod::PianYin : TenGod::ZhengYin;
    }
    return std::unexpected("ten gods: unmatched wuxing relation");
}

std::optional<HeavenlyStem>
earthly_branch_main_qi_stem(EarthlyBranch branch) noexcept {
    if (!valid_branch(branch)) {
        return std::nullopt;
    }
    switch (branch) {
        case EarthlyBranch::Zi: return HeavenlyStem::Gui;
        case EarthlyBranch::Chou: return HeavenlyStem::Ji;
        case EarthlyBranch::Yin: return HeavenlyStem::Jia;
        case EarthlyBranch::Mao: return HeavenlyStem::Yi;
        case EarthlyBranch::Chen: return HeavenlyStem::Wu;
        case EarthlyBranch::Si: return HeavenlyStem::Bing;
        case EarthlyBranch::Wu: return HeavenlyStem::Ding;
        case EarthlyBranch::Wei: return HeavenlyStem::Ji;
        case EarthlyBranch::Shen: return HeavenlyStem::Geng;
        case EarthlyBranch::You: return HeavenlyStem::Xin;
        case EarthlyBranch::Xu: return HeavenlyStem::Wu;
        case EarthlyBranch::Hai: return HeavenlyStem::Ren;
    }
    return std::nullopt;
}

std::expected<TenGod, std::string>
earthly_branch_ten_god(HeavenlyStem day_master, EarthlyBranch branch) {
    const auto main_stem = earthly_branch_main_qi_stem(branch);
    if (!main_stem) {
        return std::unexpected("ten gods: invalid earthly branch");
    }
    return ten_god_for_stems(day_master, *main_stem);
}

std::vector<HeavenlyStem>
earthly_branch_hidden_stems(EarthlyBranch branch) {
    if (!valid_branch(branch)) {
        return {};
    }
    // 《渊海子平》歌诀原文各支所含天干集合；首项放本气，其余按天干枚举序排。
    switch (branch) {
        case EarthlyBranch::Zi:
            return {HeavenlyStem::Gui};
        case EarthlyBranch::Chou:
            // 歌诀“丑宫辛癸己土同”，本气己在前，辛(7)癸(9)按序
            return {HeavenlyStem::Ji, HeavenlyStem::Xin, HeavenlyStem::Gui};
        case EarthlyBranch::Yin:
            return {HeavenlyStem::Jia, HeavenlyStem::Bing, HeavenlyStem::Wu};
        case EarthlyBranch::Mao:
            return {HeavenlyStem::Yi};
        case EarthlyBranch::Chen:
            // 歌诀“辰藏乙戊三分癸”，本气戊在前，乙(1)癸(9)按序
            return {HeavenlyStem::Wu, HeavenlyStem::Yi, HeavenlyStem::Gui};
        case EarthlyBranch::Si:
            // 歌诀“巳中庚金丙戊丛”，本气丙在前，庚(6)戊(4)按天干序为戊(4)庚(6)
            return {HeavenlyStem::Bing, HeavenlyStem::Wu, HeavenlyStem::Geng};
        case EarthlyBranch::Wu:
            return {HeavenlyStem::Ding, HeavenlyStem::Ji};
        case EarthlyBranch::Wei:
            // 歌诀“未宫乙己丁其宗”，本气己在前，乙(1)丁(3)按序
            return {HeavenlyStem::Ji, HeavenlyStem::Yi, HeavenlyStem::Ding};
        case EarthlyBranch::Shen:
            return {HeavenlyStem::Geng, HeavenlyStem::Wu, HeavenlyStem::Ren};
        case EarthlyBranch::You:
            return {HeavenlyStem::Xin};
        case EarthlyBranch::Xu:
            // 歌诀“戌宫辛金及丁戊”，本气戊在前，辛(7)丁(3)按天干序为丁(3)辛(7)
            return {HeavenlyStem::Wu, HeavenlyStem::Ding, HeavenlyStem::Xin};
        case EarthlyBranch::Hai:
            // 歌诀“亥中壬甲是真踪”，本气壬在前，甲(0)在后
            return {HeavenlyStem::Ren, HeavenlyStem::Jia};
    }
    return {};
}

std::expected<std::vector<TenGod>, std::string>
earthly_branch_hidden_ten_gods(HeavenlyStem day_master, EarthlyBranch branch) {
    const auto stems = earthly_branch_hidden_stems(branch);
    if (stems.empty()) {
        return std::unexpected("ten gods: invalid earthly branch");
    }
    std::vector<TenGod> gods;
    gods.reserve(stems.size());
    for (const HeavenlyStem s : stems) {
        const auto g = ten_god_for_stems(day_master, s);
        if (!g) {
            return std::unexpected(g.error());
        }
        gods.push_back(*g);
    }
    return gods;
}

std::expected<FourPillarsTenGods, std::string>
four_pillars_ten_gods(const FourPillars& pillars) {
    if (!valid_stem(pillars.day.stem)) {
        return std::unexpected("ten gods: invalid day master stem");
    }
    const auto dm = pillars.day.stem;
    const auto y_s = ten_god_for_stems(dm, pillars.year.stem);
    const auto m_s = ten_god_for_stems(dm, pillars.month.stem);
    const auto h_s = ten_god_for_stems(dm, pillars.hour.stem);
    const auto y_b = earthly_branch_ten_god(dm, pillars.year.branch);
    const auto m_b = earthly_branch_ten_god(dm, pillars.month.branch);
    const auto d_b = earthly_branch_ten_god(dm, pillars.day.branch);
    const auto h_b = earthly_branch_ten_god(dm, pillars.hour.branch);
    if (!y_s || !m_s || !h_s || !y_b || !m_b || !d_b || !h_b) {
        return std::unexpected("ten gods: invalid pillar stem or branch in input");
    }
    FourPillarsTenGods out;
    out.day_master = dm;
    out.year_stem_god = *y_s;
    out.month_stem_god = *m_s;
    out.hour_stem_god = *h_s;
    out.year_branch_main_god = *y_b;
    out.month_branch_main_god = *m_b;
    out.day_branch_main_god = *d_b;
    out.hour_branch_main_god = *h_b;
    return out;
}

}  // namespace qizheng
