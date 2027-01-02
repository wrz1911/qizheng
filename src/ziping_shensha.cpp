#include "qizheng/ziping_shensha.hpp"

#include <expected>

#include "qizheng/ganzhi_relations.hpp"
#include "qizheng/life.hpp"

namespace qizheng {
namespace {

constexpr std::size_t kStems = 10;
constexpr std::size_t kBranches = 12;

bool valid_stem(HeavenlyStem s) noexcept {
    return static_cast<unsigned>(s) < static_cast<unsigned>(kStems);
}

bool valid_branch(EarthlyBranch b) noexcept {
    return static_cast<unsigned>(b) < static_cast<unsigned>(kBranches);
}

bool valid_pillar(const Pillar& p) noexcept {
    return valid_stem(p.stem) && valid_branch(p.branch);
}

unsigned mask_for_branch(const FourPillars& p, EarthlyBranch b) noexcept {
    unsigned m = 0;
    if (p.year.branch == b) m |= kShenshaHitYear;
    if (p.month.branch == b) m |= kShenshaHitMonth;
    if (p.day.branch == b) m |= kShenshaHitDay;
    if (p.hour.branch == b) m |= kShenshaHitHour;
    return m;
}

unsigned mask_for_targets(const FourPillars& p, const BranchTargets& t) noexcept {
    unsigned m = 0;
    for (std::size_t i = 0; i < t.count; ++i) m |= mask_for_branch(p, t.branches[i]);
    return m;
}

unsigned mask_for_stem(const FourPillars& p, HeavenlyStem s) noexcept {
    unsigned m = 0;
    if (p.year.stem == s) m |= kShenshaHitYear;
    if (p.month.stem == s) m |= kShenshaHitMonth;
    if (p.day.stem == s) m |= kShenshaHitDay;
    if (p.hour.stem == s) m |= kShenshaHitHour;
    return m;
}


}  // namespace

bool targets_contain(const BranchTargets& targets, EarthlyBranch branch) noexcept {
    if (!valid_branch(branch)) return false;
    for (std::size_t i = 0; i < targets.count && i < 2; ++i) {
        if (targets.branches[i] == branch) return true;
    }
    return false;
}

BranchTargets tian_yi_branches(HeavenlyStem stem, TianYiVariant variant,
                               TianYiDayNight mode) noexcept {
    if (!valid_stem(stem) || static_cast<unsigned>(variant) > 1u ||
        static_cast<unsigned>(mode) > 2u) {
        return BranchTargets{};
    }
    // 《命理探源》引曹震圭原书阳贵（昼贵）序列（十干索引 0=甲…9=癸）：
    // “甲得未，乙得申，丙得酉，丁得亥，己得子，庚得丑，辛得寅，壬得卯，癸得巳；戊以阳土助甲成功，故亦得丑未”。
    // 戊在阳贵助甲得未(7)。注意“甲戊庚牛羊”通查两支与本昼/夜两支并集在经典版下完全一致。
    constexpr std::array<EarthlyBranch, 10> kDayNoble{{
        EarthlyBranch::Wei,    // 甲 → 未(7)
        EarthlyBranch::Shen,   // 乙 → 申(8)
        EarthlyBranch::You,    // 丙 → 酉(9)
        EarthlyBranch::Hai,    // 丁 → 亥(11)
        EarthlyBranch::Wei,    // 戊 → 未(7)（阳贵助甲在未）
        EarthlyBranch::Zi,     // 己 → 子(0)
        EarthlyBranch::Chou,   // 庚 → 丑(1)
        EarthlyBranch::Yin,    // 辛 → 寅(2)
        EarthlyBranch::Mao,    // 壬 → 卯(3)
        EarthlyBranch::Si,     // 癸 → 巳(5)
    }};
    constexpr std::array<EarthlyBranch, 10> kNightNoble{{
        EarthlyBranch::Chou,   // 甲 → 丑(1)
        EarthlyBranch::Zi,     // 乙 → 子(0)
        EarthlyBranch::Hai,    // 丙 → 亥(11)
        EarthlyBranch::You,    // 丁 → 酉(9)
        EarthlyBranch::Chou,   // 戊 → 丑(1)（夜贵助甲在丑）
        EarthlyBranch::Shen,   // 己 → 申(8)
        EarthlyBranch::Wei,    // 庚 → 未(7)
        EarthlyBranch::Wu,     // 辛 → 午(6)
        EarthlyBranch::Si,     // 壬 → 巳(5)
        EarthlyBranch::Mao,    // 癸 → 卯(3)
    }};

    // 通查（Both）按通行歌诀配对，使“甲戊庚牛羊”与曹震圭阴阳两支并集一致：
    // 经典版通查：甲戊庚→丑未，乙己→子申，丙丁→亥酉，壬癸→卯巳，辛→寅午。
    // 检查与上表的并集：乙昼申夜子={申,子}={子申}；丙昼酉夜亥={酉,亥}={亥酉}；辛昼寅夜午={寅午}；
    // 壬昼卯夜巳={卯巳}；癸昼巳夜卯={巳卯}——完全吻合！
    // 变体 JiaWuJian（“甲戊兼牛羊，庚辛逢马虎”）：甲戊→丑未，庚辛→寅午。
    if (mode == TianYiDayNight::Both) {
        switch (stem) {
            case HeavenlyStem::Jia:
            case HeavenlyStem::Wu:
                return BranchTargets{{EarthlyBranch::Chou, EarthlyBranch::Wei}, 2};
            case HeavenlyStem::Geng:
                if (variant == TianYiVariant::ClassicJiaWuGeng) {
                    return BranchTargets{{EarthlyBranch::Chou, EarthlyBranch::Wei}, 2};
                }
                return BranchTargets{{EarthlyBranch::Yin, EarthlyBranch::Wu}, 2};
            case HeavenlyStem::Yi:
            case HeavenlyStem::Ji:
                return BranchTargets{{EarthlyBranch::Zi, EarthlyBranch::Shen}, 2};
            case HeavenlyStem::Bing:
            case HeavenlyStem::Ding:
                return BranchTargets{{EarthlyBranch::Hai, EarthlyBranch::You}, 2};
            case HeavenlyStem::Ren:
            case HeavenlyStem::Gui:
                return BranchTargets{{EarthlyBranch::Mao, EarthlyBranch::Si}, 2};
            case HeavenlyStem::Xin:
                return BranchTargets{{EarthlyBranch::Yin, EarthlyBranch::Wu}, 2};
            default:
                return BranchTargets{};
        }
    }
    if (variant == TianYiVariant::JiaWuJian) {
        // 兼牛羊变体下的昼夜归属：甲戊昼未夜丑；庚在兼牛羊派归寅午（昼寅夜午）。
        if (stem == HeavenlyStem::Geng) {
            return mode == TianYiDayNight::Day
                       ? BranchTargets{{EarthlyBranch::Yin, EarthlyBranch::Yin}, 1}
                       : BranchTargets{{EarthlyBranch::Wu, EarthlyBranch::Wu}, 1};
        }
    }
    const EarthlyBranch b = (mode == TianYiDayNight::Day)
                                ? kDayNoble[static_cast<std::size_t>(stem)]
                                : kNightNoble[static_cast<std::size_t>(stem)];
    return BranchTargets{{b, b}, 1};
}

std::optional<EarthlyBranch> wenchang_branch(HeavenlyStem stem) noexcept {
    if (!valid_stem(stem)) return std::nullopt;
    constexpr std::array<EarthlyBranch, 10> kWenChang{{
        EarthlyBranch::Si,     // 甲 → 巳
        EarthlyBranch::Wu,     // 乙 → 午
        EarthlyBranch::Shen,   // 丙 → 申
        EarthlyBranch::You,    // 丁 → 酉
        EarthlyBranch::Shen,   // 戊 → 申
        EarthlyBranch::You,    // 己 → 酉
        EarthlyBranch::Hai,    // 庚 → 亥
        EarthlyBranch::Zi,     // 辛 → 子
        EarthlyBranch::Yin,    // 壬 → 寅
        EarthlyBranch::Mao,    // 癸 → 卯
    }};
    return kWenChang[static_cast<std::size_t>(stem)];
}

std::optional<EarthlyBranch> lu_shen_branch(HeavenlyStem stem) noexcept {
    if (!valid_stem(stem)) return std::nullopt;
    constexpr std::array<EarthlyBranch, 10> kLuShen{{
        EarthlyBranch::Yin,    // 甲禄寅
        EarthlyBranch::Mao,    // 乙禄卯
        EarthlyBranch::Si,     // 丙禄巳
        EarthlyBranch::Wu,     // 丁禄午
        EarthlyBranch::Si,     // 戊禄巳
        EarthlyBranch::Wu,     // 己禄午
        EarthlyBranch::Shen,   // 庚禄申
        EarthlyBranch::You,    // 辛禄酉
        EarthlyBranch::Hai,    // 壬禄亥
        EarthlyBranch::Zi,     // 癸禄子
    }};
    return kLuShen[static_cast<std::size_t>(stem)];
}

std::optional<HeavenlyStem> yuede_stem(EarthlyBranch month_branch) noexcept {
    const auto group = earthly_branch_san_he_group(month_branch);
    if (!group) return std::nullopt;
    switch (*group) {
        case SanHeGroup::YinWuXuFire: return HeavenlyStem::Bing;   // 寅午戌火局丙
        case SanHeGroup::ShenZiChenWater: return HeavenlyStem::Ren;  // 申子辰水局壬
        case SanHeGroup::SiYouChouMetal: return HeavenlyStem::Geng;  // 巳酉丑金局庚
        case SanHeGroup::HaiMaoWeiWood: return HeavenlyStem::Jia;   // 亥卯未木局甲
    }
    return std::nullopt;
}

std::optional<TiandePoint> tiande_point(EarthlyBranch month_branch,
                                        TiandeRule rule) noexcept {
    if (!valid_branch(month_branch) || static_cast<unsigned>(rule) > 1u) {
        return std::nullopt;
    }
    // 地支下标 0=子…11=亥。《渊海子平》十二项：
    // 正(寅)丁、二(卯)坤(申)、三(辰)壬、四(巳)辛、五(午)乾(亥)、六(未)甲、
    // 七(申)癸、八(酉)艮(寅)、九(戌)丙、十(亥)乙、子(子)巽(巳)、丑(丑)庚。
    auto stem_p = [](HeavenlyStem s) {
        TiandePoint p; p.is_stem = true; p.stem = s; return p;
    };
    auto branch_p = [](EarthlyBranch b) {
        TiandePoint p; p.is_stem = false; p.branch = b; return p;
    };
    switch (month_branch) {
        case EarthlyBranch::Yin: return stem_p(HeavenlyStem::Ding);      // 寅月丁
        case EarthlyBranch::Mao: return branch_p(rule == TiandeRule::YuanHaiZiping ? EarthlyBranch::Shen : EarthlyBranch::Wei); // 卯月申(坤) 或 未(考原)
        case EarthlyBranch::Chen: return stem_p(HeavenlyStem::Ren);     // 辰月壬
        case EarthlyBranch::Si: return stem_p(HeavenlyStem::Xin);       // 巳月辛
        case EarthlyBranch::Wu: return branch_p(rule == TiandeRule::YuanHaiZiping ? EarthlyBranch::Hai : EarthlyBranch::Xu); // 午月亥(乾) 或 戌(考原)
        case EarthlyBranch::Wei: return stem_p(HeavenlyStem::Jia);      // 未月甲
        case EarthlyBranch::Shen: return stem_p(HeavenlyStem::Gui);     // 申月癸
        case EarthlyBranch::You: return branch_p(rule == TiandeRule::YuanHaiZiping ? EarthlyBranch::Yin : EarthlyBranch::Chou); // 酉月寅(艮) 或 丑(考原)
        case EarthlyBranch::Xu: return stem_p(HeavenlyStem::Bing);      // 戌月丙
        case EarthlyBranch::Hai: return stem_p(HeavenlyStem::Yi);       // 亥月乙
        case EarthlyBranch::Zi: return branch_p(rule == TiandeRule::YuanHaiZiping ? EarthlyBranch::Si : EarthlyBranch::Chen); // 子月巳(巽) 或 辰(考原)
        case EarthlyBranch::Chou: return stem_p(HeavenlyStem::Geng);    // 丑月庚
    }
    return std::nullopt;
}

namespace {

template <std::size_t N>
std::optional<EarthlyBranch>
group_branch_lookup(EarthlyBranch ref_branch,
                    const std::array<EarthlyBranch, N>& table) noexcept {
    const auto group = earthly_branch_san_he_group(ref_branch);
    if (!group) return std::nullopt;
    return table[static_cast<std::size_t>(*group)];
}

// 三合组序：0 申子辰水、1 寅午戌火、2 巳酉丑金、3 亥卯未木。
constexpr std::array<EarthlyBranch, 4> kYima{{
    EarthlyBranch::Yin, EarthlyBranch::Shen, EarthlyBranch::Hai, EarthlyBranch::Si}};
constexpr std::array<EarthlyBranch, 4> kXianchi{{
    EarthlyBranch::You, EarthlyBranch::Mao, EarthlyBranch::Wu, EarthlyBranch::Zi}};
constexpr std::array<EarthlyBranch, 4> kHuagai{{
    EarthlyBranch::Chen, EarthlyBranch::Xu, EarthlyBranch::Chou, EarthlyBranch::Wei}};
constexpr std::array<EarthlyBranch, 4> kJiangxing{{
    EarthlyBranch::Zi, EarthlyBranch::Wu, EarthlyBranch::You, EarthlyBranch::Mao}};
constexpr std::array<EarthlyBranch, 4> kJiesha{{
    EarthlyBranch::Si, EarthlyBranch::Hai, EarthlyBranch::Yin, EarthlyBranch::Shen}};
constexpr std::array<EarthlyBranch, 4> kWangshen{{
    EarthlyBranch::Hai, EarthlyBranch::Si, EarthlyBranch::Shen, EarthlyBranch::Yin}};

}  // namespace

std::optional<EarthlyBranch> yima_branch(EarthlyBranch r) noexcept { return group_branch_lookup(r, kYima); }
std::optional<EarthlyBranch> xianchi_branch(EarthlyBranch r) noexcept { return group_branch_lookup(r, kXianchi); }
std::optional<EarthlyBranch> huagai_branch(EarthlyBranch r) noexcept { return group_branch_lookup(r, kHuagai); }
std::optional<EarthlyBranch> jiangxing_branch(EarthlyBranch r) noexcept { return group_branch_lookup(r, kJiangxing); }
std::optional<EarthlyBranch> jiesha_branch(EarthlyBranch r) noexcept { return group_branch_lookup(r, kJiesha); }
std::optional<EarthlyBranch> wangshen_branch(EarthlyBranch r) noexcept { return group_branch_lookup(r, kWangshen); }

std::optional<EarthlyBranch> hongluan_branch(EarthlyBranch year_branch) noexcept {
    if (!valid_branch(year_branch)) return std::nullopt;
    // “卯上起子倒着排”：子年(0)见卯(3)，每年逆数一支。
    const int v = (3 - static_cast<int>(year_branch)) % 12;
    return static_cast<EarthlyBranch>(v < 0 ? v + 12 : v);
}

std::optional<EarthlyBranch> tianxi_branch(EarthlyBranch year_branch) noexcept {
    const auto hl = hongluan_branch(year_branch);
    if (!hl) return std::nullopt;
    return earthly_branch_clash_partner(*hl);
}

std::optional<EarthlyBranch> guchen_branch(EarthlyBranch year_branch) noexcept {
    if (!valid_branch(year_branch)) return std::nullopt;
    const auto hui = earthly_branch_san_hui_group(year_branch);
    if (!hui) return std::nullopt;
    // 三会方组序核对：HaiZiChouNorthWater=0, YinMaoChenEastWood=1, SiWuWeiSouthFire=2, ShenYouXuWestMetal=3（见下防御）
    constexpr std::array<EarthlyBranch, 4> kGuChen{{
        EarthlyBranch::Yin, EarthlyBranch::Si, EarthlyBranch::Shen, EarthlyBranch::Hai}};
    return kGuChen[static_cast<std::size_t>(*hui)];
}

std::optional<EarthlyBranch> guasu_branch(EarthlyBranch year_branch) noexcept {
    if (!valid_branch(year_branch)) return std::nullopt;
    const auto hui = earthly_branch_san_hui_group(year_branch);
    if (!hui) return std::nullopt;
    constexpr std::array<EarthlyBranch, 4> kGuaSu{{
        EarthlyBranch::Xu, EarthlyBranch::Chou, EarthlyBranch::Chen, EarthlyBranch::Wei}};
    return kGuaSu[static_cast<std::size_t>(*hui)];
}

std::string shensha_hit_labels(unsigned mask) noexcept {
    std::string out;
    const std::array<std::pair<unsigned, const char*>, 4> bits{{
        {kShenshaHitYear, "年"}, {kShenshaHitMonth, "月"},
        {kShenshaHitDay, "日"}, {kShenshaHitHour, "时"}}};
    for (const auto& [bit, name] : bits) {
        if (mask & bit) {
            if (!out.empty()) out += "、";
            out += name;
        }
    }
    if (out.empty()) out = "无";
    return out;
}

std::expected<ZipingShenshaReport, std::string>
ziping_shensha_report(const FourPillars& pillars,
                      const ZipingShenshaOptions& options) {
    if (!valid_pillar(pillars.year) || !valid_pillar(pillars.month) ||
        !valid_pillar(pillars.day) || !valid_pillar(pillars.hour)) {
        return std::unexpected("ziping shensha: 四柱干支枚举非法");
    }
    if (static_cast<unsigned>(options.tian_yi_variant) > 1u ||
        static_cast<unsigned>(options.tian_yi_mode) > 2u ||
        static_cast<unsigned>(options.tiande_rule) > 1u) {
        return std::unexpected("ziping shensha: 选项枚举非法");
    }

    ZipingShenshaReport r;
    r.year_tian_yi_targets = tian_yi_branches(pillars.year.stem, options.tian_yi_variant, options.tian_yi_mode);
    r.day_tian_yi_targets = tian_yi_branches(pillars.day.stem, options.tian_yi_variant, options.tian_yi_mode);
    r.year_tian_yi_hits = mask_for_targets(pillars, r.year_tian_yi_targets);
    r.day_tian_yi_hits = mask_for_targets(pillars, r.day_tian_yi_targets);

    r.wenchang = wenchang_branch(pillars.day.stem).value();
    r.wenchang_hits = mask_for_branch(pillars, r.wenchang);
    r.lu_shen = lu_shen_branch(pillars.day.stem).value();
    r.lu_shen_hits = mask_for_branch(pillars, r.lu_shen);

    r.tiande = tiande_point(pillars.month.branch, options.tiande_rule).value();
    r.tiande_hits = r.tiande.is_stem
                        ? mask_for_stem(pillars, r.tiande.stem)
                        : mask_for_branch(pillars, r.tiande.branch);
    r.yuede = yuede_stem(pillars.month.branch).value();
    r.yuede_hits = mask_for_stem(pillars, r.yuede);

    r.sanhe_ref_branch = options.sanhe_ref_by_day_branch ? pillars.day.branch : pillars.year.branch;
    r.yima = yima_branch(r.sanhe_ref_branch).value();
    r.xianchi = xianchi_branch(r.sanhe_ref_branch).value();
    r.huagai = huagai_branch(r.sanhe_ref_branch).value();
    r.jiangxing = jiangxing_branch(r.sanhe_ref_branch).value();
    r.jiesha = jiesha_branch(r.sanhe_ref_branch).value();
    r.wangshen = wangshen_branch(r.sanhe_ref_branch).value();
    r.yima_hits = mask_for_branch(pillars, r.yima);
    r.xianchi_hits = mask_for_branch(pillars, r.xianchi);
    r.huagai_hits = mask_for_branch(pillars, r.huagai);
    r.jiangxing_hits = mask_for_branch(pillars, r.jiangxing);
    r.jiesha_hits = mask_for_branch(pillars, r.jiesha);
    r.wangshen_hits = mask_for_branch(pillars, r.wangshen);

    r.year_ref_yima = yima_branch(pillars.year.branch).value();
    r.year_ref_xianchi = xianchi_branch(pillars.year.branch).value();
    r.year_ref_huagai = huagai_branch(pillars.year.branch).value();
    r.year_ref_jiangxing = jiangxing_branch(pillars.year.branch).value();
    r.year_ref_jiesha = jiesha_branch(pillars.year.branch).value();
    r.year_ref_wangshen = wangshen_branch(pillars.year.branch).value();

    r.day_ref_yima = yima_branch(pillars.day.branch).value();
    r.day_ref_xianchi = xianchi_branch(pillars.day.branch).value();
    r.day_ref_huagai = huagai_branch(pillars.day.branch).value();
    r.day_ref_jiangxing = jiangxing_branch(pillars.day.branch).value();
    r.day_ref_jiesha = jiesha_branch(pillars.day.branch).value();
    r.day_ref_wangshen = wangshen_branch(pillars.day.branch).value();

    r.hongluan = hongluan_branch(pillars.year.branch).value();
    r.tianxi = tianxi_branch(pillars.year.branch).value();
    r.guchen = guchen_branch(pillars.year.branch).value();
    r.guasu = guasu_branch(pillars.year.branch).value();
    r.hongluan_hits = mask_for_branch(pillars, r.hongluan);
    r.tianxi_hits = mask_for_branch(pillars, r.tianxi);
    r.guchen_hits = mask_for_branch(pillars, r.guchen);
    r.guasu_hits = mask_for_branch(pillars, r.guasu);

    return r;
}

}  // namespace qizheng
