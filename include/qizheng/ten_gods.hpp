#pragma once

// 八字十神（以日主为中心的十干生克阴阳关系）与地支藏干/本气十神查询。
// 十神规则：以日主五行与阴阳为基准，同我（比肩/劫财）、我生（食神/伤官）、
// 我克（偏财/正财）、克我（七杀/正官）、生我（偏印/正印），阳干索引偶数（甲0…癸9），
// 阴阳相同为“同”类、相异为“正/异”类（详见各函数注释）。
// 地支藏干集合明确采用《渊海子平》通行藏干歌诀逐字对应集合，首项恒为各派一致的
// 本气天干；不强行给其余藏干贴未统一的中/余气权重，也不混入《三命通会》司事异文。

#include <cstdint>
#include <expected>
#include <string>
#include <vector>

#include "qizheng/four_pillars.hpp"

namespace qizheng {

/// 十神枚举（10 项固定顺序）。
enum class TenGod : std::uint8_t {
    BiJian = 0,   // 比肩：同我、同阴阳
    JieCai,       // 劫财：同我、异阴阳
    ShiShen,      // 食神：我生、同阴阳
    ShangGuan,    // 伤官：我生、异阴阳
    PianCai,      // 偏财：我克、同阴阳
    ZhengCai,     // 正财：我克、异阴阳
    QiSha,        // 七杀（偏官）：克我、同阴阳
    ZhengGuan,    // 正官：克我、异阴阳
    PianYin,      // 偏印（枭神）：生我、同阴阳
    ZhengYin,     // 正印：生我、异阴阳
};

inline constexpr std::size_t kTenGodCount = 10;

/// 十神标准中文名称（“比肩”“劫财”“食神”“伤官”“偏财”“正财”“七杀”
/// “正官”“偏印”“正印”）；未知枚举返回空串。
[[nodiscard]] std::string_view ten_god_name(TenGod god) noexcept;

/// 天干对应的五行（甲/乙木、丙/丁火、戊/己土、庚/辛金、壬/癸水）；无效枚举返回 false。
[[nodiscard]] bool heavenly_stem_wuxing(HeavenlyStem stem, WuXing& out) noexcept;

/// 以 `day_master` 为日主求目标天干 `target` 的十神。
/// 例：甲日主见甲比肩、乙劫财、丙食神、丁伤官、戊偏财、己正财、庚七杀、
/// 辛正官、壬偏印、癸正印。无效天干枚举返回错误（前缀 `ten gods: `）。
[[nodiscard]] std::expected<TenGod, std::string>
ten_god_for_stems(HeavenlyStem day_master, HeavenlyStem target);

/// 地支本气（主气）天干（各派一致：子癸、丑己、寅甲、卯乙、辰戊、巳丙、
/// 午丁、未己、申庚、酉辛、戌戊、亥壬）；无效枚举返回 `std::nullopt`。
[[nodiscard]] std::optional<HeavenlyStem>
earthly_branch_main_qi_stem(EarthlyBranch branch) noexcept;

/// 地支十神：按地支**本气天干**对日主求十神（八字通例“地支以本气论十神”，
/// 如甲日主见子（藏癸）为正印、见亥（藏壬）为偏印）。错误前缀 `ten gods: `。
[[nodiscard]] std::expected<TenGod, std::string>
earthly_branch_ten_god(HeavenlyStem day_master, EarthlyBranch branch);

/// 地支藏干列表（《渊海子平》通行歌诀集合）：
/// 子{癸}、丑{己,辛,癸}、寅{甲,丙,戊}、卯{乙}、辰{戊,乙,癸}、巳{丙,庚,戊}、
/// 午{丁,己}、未{己,丁,乙}、申{庚,壬,戊}、酉{辛}、戌{戊,辛,丁}、亥{壬,甲}。
/// **数组首项恒为本气天干**，其余项按天干枚举序稳定排列（不表示中/余气等级，
/// 各书对中气/余气/墓气划分不一，本接口以集合与首项本气消歧）。无效枚举返回空 vector。
[[nodiscard]] std::vector<HeavenlyStem>
earthly_branch_hidden_stems(EarthlyBranch branch);

/// 地支全部藏干对应的十神列表（顺序与 `earthly_branch_hidden_stems` 一一对应）；
/// 日主无效枚举返回错误（前缀 `ten gods: `）。
[[nodiscard]] std::expected<std::vector<TenGod>, std::string>
earthly_branch_hidden_ten_gods(HeavenlyStem day_master, EarthlyBranch branch);

/// 四柱干支十神汇总结构（日干为日主自身）。
struct FourPillarsTenGods {
    HeavenlyStem day_master = HeavenlyStem::Jia;
    TenGod year_stem_god = TenGod::BiJian;
    TenGod month_stem_god = TenGod::BiJian;
    TenGod hour_stem_god = TenGod::BiJian;
    TenGod year_branch_main_god = TenGod::BiJian;
    TenGod month_branch_main_god = TenGod::BiJian;
    TenGod day_branch_main_god = TenGod::BiJian;
    TenGod hour_branch_main_god = TenGod::BiJian;
};

/// 由四柱结构求十神汇总：日主取 `pillars.day.stem`，年/月/时柱天干求相对日主
/// 十神，四柱地支取各自本气天干的十神。若四柱干支自身不是合法六十甲子配对
/// 仍照常按干支独立计算（只要求干与支枚举各自合法）；无效枚举返回 `ten gods: ` 错误。
[[nodiscard]] std::expected<FourPillarsTenGods, std::string>
four_pillars_ten_gods(const FourPillars& pillars);

}  // namespace qizheng
