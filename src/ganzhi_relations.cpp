#include "qizheng/ganzhi_relations.hpp"

#include "qizheng/four_pillars.hpp"

namespace qizheng {
namespace {

bool valid_branch(EarthlyBranch b) noexcept {
    return static_cast<unsigned>(b) < kEarthlyBranchCount;
}

struct NayinPair {
    const char* common_name;
    const char* sanming_name;
};

// 按六十甲子序号 / 2 的 30 对索引顺序排列（0=甲子乙丑，29=壬戌癸亥）。
constexpr NayinPair kNayinPairs[30] = {
    {"海中金", "海中金"},   // 0 甲子乙丑
    {"炉中火", "炉中火"},   // 1 丙寅丁卯
    {"大林木", "大林木"},   // 2 戊辰己巳
    {"路旁土", "路傍土"},   // 3 庚午辛未
    {"剑锋金", "剑锋金"},   // 4 壬申癸酉
    {"山头火", "山头火"},   // 5 甲戌乙亥
    {"涧下水", "涧下水"},   // 6 丙子丁丑
    {"城头土", "城头土"},   // 7 戊寅己卯
    {"白蜡金", "白镴金"},   // 8 庚辰辛巳
    {"杨柳木", "杨柳木"},   // 9 壬午癸未
    {"泉中水", "井泉水"},   // 10 甲申乙酉
    {"屋上土", "屋上土"},   // 11 丙戌丁亥
    {"霹雳火", "霹雳火"},   // 12 戊子己丑
    {"松柏木", "松柏木"},   // 13 庚寅辛卯
    {"长流水", "长流水"},   // 14 壬辰癸巳
    {"沙中金", "砂中金"},   // 15 甲午乙未
    {"山下火", "山下火"},   // 16 丙申丁酉
    {"平地木", "平地木"},   // 17 戊戌己亥
    {"壁上土", "壁上土"},   // 18 庚子辛丑
    {"金箔金", "金箔金"},   // 19 壬寅癸卯
    {"佛灯火", "覆灯火"},   // 20 甲辰乙巳
    {"天河水", "天河水"},   // 21 丙午丁未
    {"大驿土", "大驿土"},   // 22 戊申己酉
    {"钗钏金", "钗钏金"},   // 23 庚戌辛亥
    {"桑柘木", "桑柘木"},   // 24 壬子癸丑
    {"大溪水", "大溪水"},   // 25 甲寅乙卯
    {"沙中土", "砂中土"},   // 26 丙辰丁巳
    {"天上火", "天上火"},   // 27 戊午己未
    {"石榴木", "石榴木"},   // 28 庚申辛酉
    {"大海水", "大海水"},   // 29 壬戌癸亥
};

std::expected<std::size_t, std::string>
check_pair_index(HeavenlyStem stem, EarthlyBranch branch) {
    return sixty_cycle_index(stem, branch);
}

}  // namespace

std::string nayin_name(HeavenlyStem stem, EarthlyBranch branch) {
    const auto idx = check_pair_index(stem, branch);
    if (!idx) {
        return {};
    }
    return kNayinPairs[*idx / 2].common_name;
}

std::string nayin_sanming_name(HeavenlyStem stem, EarthlyBranch branch) {
    const auto idx = check_pair_index(stem, branch);
    if (!idx) {
        return {};
    }
    return kNayinPairs[*idx / 2].sanming_name;
}

std::optional<HeavenlyStem>
heavenly_stem_combine_partner(HeavenlyStem stem) noexcept {
    if (static_cast<unsigned>(stem) >= kHeavenlyStemCount) {
        return std::nullopt;
    }
    // 甲(0)↔己(5)、乙(1)↔庚(6)、丙(2)↔辛(7)、丁(3)↔壬(8)、戊(4)↔癸(9)：±5
    const int p = (static_cast<int>(stem) + 5) % 10;
    return static_cast<HeavenlyStem>(p);
}

std::optional<EarthlyBranch>
earthly_branch_liu_he_partner(EarthlyBranch branch) noexcept {
    if (!valid_branch(branch)) {
        return std::nullopt;
    }
    // 六合六对：子丑(0,1)、寅亥(2,11)、卯戌(3,10)、辰酉(4,9)、巳申(5,8)、午未(6,7)。
    // 公式：支序 b -> (13 - b) mod 12：0->1,1->0? (13-1)%12=0 对；2->11 对；3->10 对；
    // 4->9 对；5->8 对；6->7 对；7->6 对（13-7=6）；11->2（13-11=2）！全部精确匹配。
    const int p = (13 - static_cast<int>(branch)) % 12;
    return static_cast<EarthlyBranch>(p);
}

std::optional<EarthlyBranch>
earthly_branch_clash_partner(EarthlyBranch branch) noexcept {
    if (!valid_branch(branch)) {
        return std::nullopt;
    }
    return static_cast<EarthlyBranch>((static_cast<int>(branch) + 6) % 12);
}

std::optional<EarthlyBranch>
earthly_branch_harm_partner(EarthlyBranch branch) noexcept {
    if (!valid_branch(branch)) {
        return std::nullopt;
    }
    switch (branch) {
        case EarthlyBranch::Zi: return EarthlyBranch::Wei;      // 子未
        case EarthlyBranch::Wei: return EarthlyBranch::Zi;
        case EarthlyBranch::Chou: return EarthlyBranch::Wu;     // 丑午
        case EarthlyBranch::Wu: return EarthlyBranch::Chou;
        case EarthlyBranch::Yin: return EarthlyBranch::Si;      // 寅巳
        case EarthlyBranch::Si: return EarthlyBranch::Yin;
        case EarthlyBranch::Mao: return EarthlyBranch::Chen;    // 卯辰
        case EarthlyBranch::Chen: return EarthlyBranch::Mao;
        case EarthlyBranch::Shen: return EarthlyBranch::Hai;    // 申亥
        case EarthlyBranch::Hai: return EarthlyBranch::Shen;
        case EarthlyBranch::You: return EarthlyBranch::Xu;      // 酉戌
        case EarthlyBranch::Xu: return EarthlyBranch::You;
    }
    return std::nullopt;
}

std::string_view san_he_group_name(SanHeGroup group) noexcept {
    switch (group) {
        case SanHeGroup::ShenZiChenWater: return "水局";
        case SanHeGroup::YinWuXuFire: return "火局";
        case SanHeGroup::SiYouChouMetal: return "金局";
        case SanHeGroup::HaiMaoWeiWood: return "木局";
    }
    return {};
}

WuXing san_he_group_element(SanHeGroup group) noexcept {
    switch (group) {
        case SanHeGroup::ShenZiChenWater: return WuXing::Water;
        case SanHeGroup::YinWuXuFire: return WuXing::Fire;
        case SanHeGroup::SiYouChouMetal: return WuXing::Metal;
        case SanHeGroup::HaiMaoWeiWood: return WuXing::Wood;
    }
    return WuXing::Wood;
}

std::array<EarthlyBranch, 3> san_he_group_members(SanHeGroup group) noexcept {
    switch (group) {
        case SanHeGroup::ShenZiChenWater:
            return {EarthlyBranch::Shen, EarthlyBranch::Zi, EarthlyBranch::Chen};
        case SanHeGroup::YinWuXuFire:
            return {EarthlyBranch::Yin, EarthlyBranch::Wu, EarthlyBranch::Xu};
        case SanHeGroup::SiYouChouMetal:
            return {EarthlyBranch::Si, EarthlyBranch::You, EarthlyBranch::Chou};
        case SanHeGroup::HaiMaoWeiWood:
            return {EarthlyBranch::Hai, EarthlyBranch::Mao, EarthlyBranch::Wei};
    }
    return {};
}

std::optional<SanHeGroup>
earthly_branch_san_he_group(EarthlyBranch branch) noexcept {
    if (!valid_branch(branch)) {
        return std::nullopt;
    }
    for (int g = 0; g < 4; ++g) {
        const auto grp = static_cast<SanHeGroup>(g);
        const auto members = san_he_group_members(grp);
        for (const auto m : members) {
            if (m == branch) {
                return grp;
            }
        }
    }
    return std::nullopt;
}

std::string_view san_hui_group_name(SanHuiGroup group) noexcept {
    switch (group) {
        case SanHuiGroup::HaiZiChouNorthWater: return "北方水";
        case SanHuiGroup::YinMaoChenEastWood: return "东方木";
        case SanHuiGroup::SiWuWeiSouthFire: return "南方火";
        case SanHuiGroup::ShenYouXuWestMetal: return "西方金";
    }
    return {};
}

WuXing san_hui_group_element(SanHuiGroup group) noexcept {
    switch (group) {
        case SanHuiGroup::HaiZiChouNorthWater: return WuXing::Water;
        case SanHuiGroup::YinMaoChenEastWood: return WuXing::Wood;
        case SanHuiGroup::SiWuWeiSouthFire: return WuXing::Fire;
        case SanHuiGroup::ShenYouXuWestMetal: return WuXing::Metal;
    }
    return WuXing::Wood;
}

std::array<EarthlyBranch, 3> san_hui_group_members(SanHuiGroup group) noexcept {
    switch (group) {
        case SanHuiGroup::HaiZiChouNorthWater:
            return {EarthlyBranch::Hai, EarthlyBranch::Zi, EarthlyBranch::Chou};
        case SanHuiGroup::YinMaoChenEastWood:
            return {EarthlyBranch::Yin, EarthlyBranch::Mao, EarthlyBranch::Chen};
        case SanHuiGroup::SiWuWeiSouthFire:
            return {EarthlyBranch::Si, EarthlyBranch::Wu, EarthlyBranch::Wei};
        case SanHuiGroup::ShenYouXuWestMetal:
            return {EarthlyBranch::Shen, EarthlyBranch::You, EarthlyBranch::Xu};
    }
    return {};
}

std::optional<SanHuiGroup>
earthly_branch_san_hui_group(EarthlyBranch branch) noexcept {
    if (!valid_branch(branch)) {
        return std::nullopt;
    }
    for (int g = 0; g < 4; ++g) {
        const auto grp = static_cast<SanHuiGroup>(g);
        for (const auto m : san_hui_group_members(grp)) {
            if (m == branch) {
                return grp;
            }
        }
    }
    return std::nullopt;
}

std::optional<BranchPunishmentKind>
earthly_branch_punishment_kind(EarthlyBranch branch) noexcept {
    if (!valid_branch(branch)) {
        return std::nullopt;
    }
    switch (branch) {
        case EarthlyBranch::Yin:
        case EarthlyBranch::Si:
        case EarthlyBranch::Shen:
            return BranchPunishmentKind::YinSiShen;
        case EarthlyBranch::Chou:
        case EarthlyBranch::Xu:
        case EarthlyBranch::Wei:
            return BranchPunishmentKind::ChouXuWei;
        case EarthlyBranch::Zi:
        case EarthlyBranch::Mao:
            return BranchPunishmentKind::ZiMao;
        case EarthlyBranch::Chen:
        case EarthlyBranch::Wu:
        case EarthlyBranch::You:
        case EarthlyBranch::Hai:
            return BranchPunishmentKind::Self;
    }
    return std::nullopt;
}

bool branches_punish(EarthlyBranch a, EarthlyBranch b) noexcept {
    if (!valid_branch(a) || !valid_branch(b)) {
        return false;
    }
    const auto ka = earthly_branch_punishment_kind(a);
    const auto kb = earthly_branch_punishment_kind(b);
    if (!ka || !kb || *ka != *kb) {
        return false;
    }
    if (*ka == BranchPunishmentKind::Self) {
        return a == b;  // 仅辰辰、午午、酉酉、亥亥同支自刑
    }
    if (*ka == BranchPunishmentKind::ZiMao) {
        return a != b;  // 仅子卯或卯子互刑；子子、卯卯不刑
    }
    return a != b;  // 寅巳申组、丑戌未组须为两个不同成员
}

BranchRelationFlags branch_relations(EarthlyBranch a, EarthlyBranch b) noexcept {
    BranchRelationFlags f;
    if (!valid_branch(a) || !valid_branch(b)) {
        return f;
    }
    f.liu_he = (earthly_branch_liu_he_partner(a) == b);
    f.clash = (earthly_branch_clash_partner(a) == b);
    f.harm = (earthly_branch_harm_partner(a) == b);
    f.punish = branches_punish(a, b);
    if (a != b) {
        const auto ga = earthly_branch_san_he_group(a);
        const auto gb = earthly_branch_san_he_group(b);
        f.same_san_he = ga.has_value() && gb.has_value() && *ga == *gb;
        const auto ha = earthly_branch_san_hui_group(a);
        const auto hb = earthly_branch_san_hui_group(b);
        f.same_san_hui = ha.has_value() && hb.has_value() && *ha == *hb;
    }
    return f;
}

std::vector<std::string> branch_relation_labels(EarthlyBranch a, EarthlyBranch b) {
    std::vector<std::string> out;
    if (!valid_branch(a) || !valid_branch(b)) {
        return out;
    }
    const auto f = branch_relations(a, b);
    if (f.liu_he) out.emplace_back("六合");
    if (f.clash) out.emplace_back("相冲");
    if (f.harm) out.emplace_back("六害");
    if (f.punish) {
        out.emplace_back(a == b ? "自刑" : "相刑");
    }
    if (f.same_san_he) {
        const auto g = earthly_branch_san_he_group(a);
        out.push_back("同三合局(" + std::string(san_he_group_name(*g)) + ")");
    }
    if (f.same_san_hui) {
        const auto g = earthly_branch_san_hui_group(a);
        out.push_back("同三会方(" + std::string(san_hui_group_name(*g)) + ")");
    }
    return out;
}

}  // namespace qizheng
