#pragma once

// 干支基础关系（天干五合配对、地支六合/六冲/六害/三合局/三会方/无方向相刑）
// 与六十甲子三十纳音专名查询（现代通行名与《三命通会》原书字形名并存）。
// 严守无争议范围：不实现六破、天干相冲（戊己冲有异说）、不判半合强弱或合化成败。

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
#include <string_view>

#include "qizheng/ganzhi.hpp"

namespace qizheng {

/// 现代通行三十纳音名称（如甲子乙丑“海中金”、庚午辛未“路旁土”、甲申乙酉
/// “泉中水”、甲辰乙巳“佛灯火”）。需输入合法六十甲子干支配对，否则返回空串。
[[nodiscard]] std::string
nayin_name(HeavenlyStem stem, EarthlyBranch branch);

/// 《三命通会》原书三十纳音条目名称（依《古今图书集成》艺术典卷595 目录与正文
/// 字形：庚午辛未“路傍土”、庚辰辛巳“白镴金”、甲申乙酉“井泉水”、甲午乙未
/// “砂中金”、甲辰乙巳“覆灯火”、丙辰丁巳“砂中土”；其余与通行名相同）。
/// 非六十甲子合法配对返回空串。
[[nodiscard]] std::string
nayin_sanming_name(HeavenlyStem stem, EarthlyBranch branch);

/// 天干五合配对（甲己、乙庚、丙辛、丁壬、戊癸）；无效天干返回 `std::nullopt`。
/// 只给相合配对，不做合化五行成败判断。
[[nodiscard]] std::optional<HeavenlyStem>
heavenly_stem_combine_partner(HeavenlyStem stem) noexcept;

/// 地支六合配对（子丑、寅亥、卯戌、辰酉、巳申、午未）；只给配对支。
[[nodiscard]] std::optional<EarthlyBranch>
earthly_branch_liu_he_partner(EarthlyBranch branch) noexcept;

/// 地支六冲配对（子午、丑未、寅申、卯酉、辰戌、巳亥，即支序 ±6）。
[[nodiscard]] std::optional<EarthlyBranch>
earthly_branch_clash_partner(EarthlyBranch branch) noexcept;

/// 地支六害配对（子未、丑午、寅巳、卯辰、申亥、酉戌）。
[[nodiscard]] std::optional<EarthlyBranch>
earthly_branch_harm_partner(EarthlyBranch branch) noexcept;

/// 三合局枚举（4 组：水、火、金、木局）。
enum class SanHeGroup : std::uint8_t {
    ShenZiChenWater = 0,  // 申子辰合水局
    YinWuXuFire,          // 寅午戌合火局
    SiYouChouMetal,       // 巳酉丑合金局
    HaiMaoWeiWood,        // 亥卯未合木局
};

[[nodiscard]] std::string_view san_he_group_name(SanHeGroup group) noexcept;
[[nodiscard]] WuXing san_he_group_element(SanHeGroup group) noexcept;
[[nodiscard]] std::array<EarthlyBranch, 3>
san_he_group_members(SanHeGroup group) noexcept;

/// 某地支所属的三合局（每组含 3 支，12 支恰好分属 4 组）；无效支返回 `std::nullopt`。
[[nodiscard]] std::optional<SanHeGroup>
earthly_branch_san_he_group(EarthlyBranch branch) noexcept;

/// 三会方枚举（4 方：北方水、东方木、南方火、西方金）。
enum class SanHuiGroup : std::uint8_t {
    HaiZiChouNorthWater = 0,  // 亥子丑会北方水
    YinMaoChenEastWood,       // 寅卯辰会东方木
    SiWuWeiSouthFire,         // 巳午未会南方火
    ShenYouXuWestMetal,       // 申酉戌会西方金
};

[[nodiscard]] std::string_view san_hui_group_name(SanHuiGroup group) noexcept;
[[nodiscard]] WuXing san_hui_group_element(SanHuiGroup group) noexcept;
[[nodiscard]] std::array<EarthlyBranch, 3>
san_hui_group_members(SanHuiGroup group) noexcept;

[[nodiscard]] std::optional<SanHuiGroup>
earthly_branch_san_hui_group(EarthlyBranch branch) noexcept;

/// 地支相刑归属类别（用中性组合名，避免《三命通会》正文与注文对“恃势/无恩”
/// 称号互异的分歧）：寅巳申组（寅巳申）、丑戌未组（丑戌未）、子卯组（子卯相刑）、
/// 自刑组（辰、午、酉、亥 各自同支自刑）。12 支全覆盖。
enum class BranchPunishmentKind : std::uint8_t {
    YinSiShen = 0,  // 寅巳申互刑组
    ChouXuWei,      // 丑戌未互刑组
    ZiMao,          // 子卯相刑组
    Self,           // 辰午酉亥同支自刑
};

[[nodiscard]] std::optional<BranchPunishmentKind>
earthly_branch_punishment_kind(EarthlyBranch branch) noexcept;

/// 无方向相刑判定（两支是否构成相刑关系）：
/// 寅巳申三者中任意两个不同支相刑、丑戌未三者中任意两个不同支相刑、
/// 子与卯互刑，以及辰辰、午午、酉酉、亥亥同支自刑；其余返回 false。
[[nodiscard]] bool branches_punish(EarthlyBranch a, EarthlyBranch b) noexcept;

/// 两支地支基础关系标志汇总（六合、六冲、六害、相刑、同三合局成员、同三会方成员）。
/// 不判定半合/半会力度，因此 `same_san_he` 只表示同属一个三合局（含三支全同）；
/// 当 a == b 时除自刑检查外，same_san_he/same_san_hui 仍可表示所属局归属，
/// 由调用方按需解释（视图层仅查询四柱内不同柱位）。
struct BranchRelationFlags {
    bool liu_he = false;
    bool clash = false;
    bool harm = false;
    bool punish = false;
    bool same_san_he = false;
    bool same_san_hui = false;
};

[[nodiscard]] BranchRelationFlags
branch_relations(EarthlyBranch a, EarthlyBranch b) noexcept;

/// 两个地支关系的可读中文标签列表（按固定顺序输出命中项，无命中时为空 vector）：
/// 依次检查“六合”“相冲”“六害”“相刑”（同支时刑标签写作“自刑”）、
/// “同三合局（<局名>）”“同三会方（<方名>）”——`same_san_he` 与同支六合等可同时出现，
/// 标签之间由调用方用顿号连接（绝不使用 `" · "` 以保持 LAP 列表切分）。
[[nodiscard]] std::vector<std::string>
branch_relation_labels(EarthlyBranch a, EarthlyBranch b);

}  // namespace qizheng
