#pragma once

// 天干通根与地支藏干透出结构查询（子平《子平真诠》公版体系；纯集合事实，不内置旺衰权重）。
//
// 原典依据与零异文边界：
// - 藏干集合直接复用 ADR-0577 的 `earthly_branch_hidden_stems`（《渊海子平》歌诀集合，
//   首项恒为本气天干，其余项按天干枚举序排列，不贴未统一的中/余气标签）。
// - 《子平真诠》明文以**实际藏干**判断有无根：“乙逢戌、丁逢丑不作此论，以戌中无藏木、
//   丑中无藏火也”。故本模块的“同五行根”严格判据为地支藏干集合中存在与该天干**同五行**
//   的藏干（甲见卯因藏乙而有同五行根，但乙在卯非本干字根；戌无藏木则任何木干在戌皆无根）。
// - 通根的轻重顺序（禄旺 > 墓库余气、阴长生是否作根等）在《子平真诠》原文与徐乐吾评注间
//   存在异文，因此本接口**不返回根的力量分数或综合等级**，而是给出三个正交客观布尔量
//   与具体提供根的藏干列表，由调用方按自身流派规则组合判断：
//     ① `exact_stem_root`：藏干含与本天干**字面相同**的藏干（同干字根）；
//     ② `main_qi_root`：地支首项本气藏干与该天干**五行相同**（本气同五行根）；
//     ③ `same_wuxing_root`：藏干含与该天干**同五行**的任意藏干（广义同五行根）。
//   严格逻辑包含：本干字根 ⊆ 同五行根（exact ⟹ same），本气同五行根 ⊆ 同五行根
//   （main_qi ⟹ same）——全部 10 干 × 12 支 120 组合均成立。
// - 透干（透出）定义：《子平真诠》“透干者以支中所藏之神，透于干也”——藏干天干**字面等于**
//   四柱中某柱天干即为透出（同字判定，不做五行干气透）。同时给出含全部四柱天干的
//   `exposed_mask` 与排除该地支所在柱自身天干的 `other_pillars_exposed_mask`（他柱透出掩码），
//   两种口径并列消歧。不做格局喜忌与吉凶断语。

#include <array>
#include <cstdint>
#include <expected>
#include <string>
#include <vector>

#include "qizheng/ten_gods.hpp"

namespace qizheng {

/// 四柱柱位序号（用于返回 4 元素数组的自然下标）。
enum class PillarSlot : std::uint8_t {
    Year = 0,
    Month = 1,
    Day = 2,
    Hour = 3,
};

/// 天干 `stem` 在地支 `branch` 中的通根客观状态。
struct StemRootStatus {
    HeavenlyStem stem = HeavenlyStem::Jia;
    EarthlyBranch branch = EarthlyBranch::Zi;
    bool exact_stem_root = false;   ///< 藏干含同一字天干（本干字根）
    bool main_qi_root = false;      ///< 首项本气藏干与该天干五行相同（本气同五行根）
    bool same_wuxing_root = false;  ///< 藏干含任一与该天干同五行的天干（广义同五行根）
    /// 该地支中所有与该天干同五行的藏干（按藏干原顺序，提供根的具体藏干列表；无根为空）。
    std::vector<HeavenlyStem> matching_hidden_stems;
};

/// 求天干 `stem` 在地支 `branch` 中的通根状态；非法枚举返回带 `stem roots: ` 前缀的错误。
[[nodiscard]] std::expected<StemRootStatus, std::string>
stem_root_in_branch(HeavenlyStem stem, EarthlyBranch branch);

/// 四柱中天干通根汇总：给定天干在年/月/日/时四个地支（`in_branches` 索引 0..3 对应年/月/日/时支）
/// 各自的根状态与三类根命中的柱位掩码（bit0 年、bit1 月、bit2 日、bit3 时）。
struct PillarStemRoots {
    HeavenlyStem stem = HeavenlyStem::Jia;
    std::array<StemRootStatus, 4> in_branches{};
    unsigned exact_root_mask = 0;       ///< 具备 `exact_stem_root` 的四柱位掩码
    unsigned main_qi_root_mask = 0;     ///< 具备 `main_qi_root` 的四柱位掩码
    unsigned same_wuxing_root_mask = 0; ///< 具备 `same_wuxing_root` 的四柱位掩码
};

/// 单个藏干的十神与透出详情（十神均以日主 `day_master` 为中心）。
struct HiddenStemExposureItem {
    HeavenlyStem stem = HeavenlyStem::Jia;
    bool is_main_qi = false;        ///< 是否为该支藏干列表首项（本气）
    TenGod ten_god = TenGod::BiJian; ///< 相对日主的十神
    unsigned exposed_mask = 0;        ///< 全部四柱天干中字面等于本藏干的柱位掩码（含本柱天干）
    unsigned other_pillars_exposed_mask = 0; ///< 排除本柱天干后的透出掩码（他柱透出）
    bool exposed = false;             ///< `exposed_mask != 0`
};

/// 四柱某柱地支的藏干与透出列表（`items` 顺序与 `earthly_branch_hidden_stems` 一致）。
struct BranchExposureEntry {
    PillarSlot slot = PillarSlot::Year;
    EarthlyBranch branch = EarthlyBranch::Zi;
    TenGod branch_main_god = TenGod::BiJian; ///< 该支本气天干相对日主的十神（同 `earthly_branch_ten_god`）
    std::vector<HiddenStemExposureItem> items;
};

/// 四柱天干通根与地支藏干透出的完整只读结构。
struct FourPillarsRootsExposure {
    HeavenlyStem day_master = HeavenlyStem::Jia; ///< 日主（等于 `pillars.day.stem`）
    /// 四天干各自的四支通根（索引 0..3 对应年/月/日/时干）。
    std::array<PillarStemRoots, 4> stems{};
    /// 四地支各自的藏干十神与透出（索引 0..3 对应年/月/日/时支）。
    std::array<BranchExposureEntry, 4> branches{};
};

/// 由四柱计算天干通根与地支藏干透出汇总（只要求干与支枚举各自合法，不强制六十甲子配对；
/// 十神一律以 `pillars.day.stem` 为日主）。非法枚举返回带 `stem roots: ` 前缀的错误。
[[nodiscard]] std::expected<FourPillarsRootsExposure, std::string>
four_pillars_roots_and_exposure(const FourPillars& pillars);

}  // namespace qizheng
