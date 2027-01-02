#pragma once

// 子平四柱神煞（《渊海子平》《三命通会》《命理探源》公版体系）。
//
// 与 `shensha.hpp` 的七政四余（果老星宗）99 神煞表**完全区分**：七政表按年干/年支/月支/时支
// 以宫位序列查表（`ShenshaInput` 无日干、日支）；本子平模块按日干/年干、节气月支、三合局
// 参考支（年支或日支）与三会方起查，全部基于干支配对，不查黄经宫度。
//
// 流派异文的显式处理原则（不暗选争议口径）：
// - 天乙贵人：口诀有“甲戊庚牛羊”与“甲戊兼牛羊”两版（显式 `TianYiVariant`）；
//   《命理探源》引曹震圭分昼贵（阳贵）与夜贵（阴贵）两套位置（显式 `TianYiDayNight`，
//   默认 `Both` 同时取阳贵与阴贵两支，与通行“甲戊庚见丑未两支”一致）。
// - 天德贵人：显式 `TiandeRule` 支持《渊海子平》四隅卦读法（坤=申、乾=亥、艮=寅、巽=巳，默认）
//   与《考原》墓库读法（坤=未、乾=戌、艮=丑、巽=辰）；且天德部分月份为天干的查天干、
//   为地支的查地支，用 `TiandePoint::is_stem` 明确区分。
// - 三合系神煞（驿马、咸池、华盖、将星、劫煞、亡神）：“传统以年支起兼查日支、今法多以日支起”，
//   基础函数显式接收参考支 `ref_branch`；四柱汇总报告除按 `reference_branch` 选项计算命中掩码外，
//   还同时给出按年支起与按日支起的目标支，供调用方对照，绝不替用户武断规定。
// - 只给确定性的目标支/干与四柱命中位置掩码，不做吉凶断语。

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

#include "qizheng/four_pillars.hpp"

namespace qizheng {

/// 地支目标集合（最多 2 个：天乙贵人通查/单查为 1 或 2 个，其余神煞为 1 个）。
struct BranchTargets {
    std::array<EarthlyBranch, 2> branches{};
    std::size_t count = 0;
};

[[nodiscard]] bool targets_contain(const BranchTargets& targets,
                                   EarthlyBranch branch) noexcept;

/// 天乙贵人天干配对版本：经典“甲戊庚牛羊”（默认）或“甲戊兼牛羊”。
enum class TianYiVariant : std::uint8_t {
    ClassicJiaWuGeng = 0,  ///< 甲戊庚→丑未，乙己→子申，丙丁→亥酉，壬癸→卯巳，辛→寅午
    JiaWuJian,             ///< 甲戊→丑未（庚改寅午），乙己→子申，丙丁→亥酉，壬癸→卯巳，庚辛→寅午
};

/// 天乙贵人昼夜口径（依《命理探源》引曹震圭阳贵/阴贵序列）。
enum class TianYiDayNight : std::uint8_t {
    Both = 0,  ///< 同时给阳贵（昼贵）与阴贵（夜贵）两支（经典 10 干通查丑未/子申…口径）
    Day,       ///< 仅昼贵（阳贵）支：甲戊未、乙申、丙酉、丁亥、己子、庚丑、辛寅、壬卯、癸巳
    Night,     ///< 仅夜贵（阴贵）支：甲戊丑、乙子、丙亥、丁酉、己申、庚未、辛午、壬巳、癸卯
};

/// 天乙贵人目标支集合；无效 stem 或非法枚举参数返回空集合（`count == 0`）。
[[nodiscard]] BranchTargets tian_yi_branches(
    HeavenlyStem stem, TianYiVariant variant = TianYiVariant::ClassicJiaWuGeng,
    TianYiDayNight mode = TianYiDayNight::Both) noexcept;

/// 文昌贵人（按天干起：甲巳、乙午、丙戊申、丁己酉、庚亥、辛子、壬寅、癸卯）；无效干返回空。
[[nodiscard]] std::optional<EarthlyBranch>
wenchang_branch(HeavenlyStem stem) noexcept;

/// 禄神（按天干起：甲寅、乙卯、丙戊巳、丁己午、庚申、辛酉、壬亥、癸子）；无效干返回空。
[[nodiscard]] std::optional<EarthlyBranch>
lu_shen_branch(HeavenlyStem stem) noexcept;

/// 月德贵人（按月支所属三合局取阳干：寅午戌月丙、申子辰月壬、巳酉丑月庚、亥卯未月甲）；无效支返回空。
[[nodiscard]] std::optional<HeavenlyStem>
yuede_stem(EarthlyBranch month_branch) noexcept;

/// 天德贵人规则版本。
enum class TiandeRule : std::uint8_t {
    YuanHaiZiping = 0,  ///< 《渊海子平》读法：坤=申、乾=亥、艮=寅、巽=巳（默认）
    KaoYuanTombs,       ///< 《考原》四墓库读法：四仲月取墓库（卯未、午戌、酉丑、子辰）
};

/// 天德贵人位置：`is_stem == true` 时为天干的查四柱天干（`stem` 有效），否则为地支的查地支（`branch` 有效）。
struct TiandePoint {
    bool is_stem = true;
    HeavenlyStem stem = HeavenlyStem::Jia;
    EarthlyBranch branch = EarthlyBranch::Zi;
};

[[nodiscard]] std::optional<TiandePoint>
tiande_point(EarthlyBranch month_branch,
             TiandeRule rule = TiandeRule::YuanHaiZiping) noexcept;

/// 驿马：以 `ref_branch` 所属三合局起（申子辰寅、寅午戌申、巳酉丑亥、亥卯未巳）；无效支返回空。
[[nodiscard]] std::optional<EarthlyBranch> yima_branch(EarthlyBranch ref_branch) noexcept;

/// 咸池（桃花）：三合局沐浴位（申子辰酉、寅午戌卯、巳酉丑午、亥卯未子）。
[[nodiscard]] std::optional<EarthlyBranch> xianchi_branch(EarthlyBranch ref_branch) noexcept;

/// 华盖：三合局墓库位（申子辰辰、寅午戌戌、巳酉丑丑、亥卯未未）。
[[nodiscard]] std::optional<EarthlyBranch> huagai_branch(EarthlyBranch ref_branch) noexcept;

/// 将星：三合局帝旺中神位（申子辰子、寅午戌午、巳酉丑酉、亥卯未卯）。
[[nodiscard]] std::optional<EarthlyBranch> jiangxing_branch(EarthlyBranch ref_branch) noexcept;

/// 劫煞：三合局绝位（申子辰巳、寅午戌亥、巳酉丑寅、亥卯未申）。
[[nodiscard]] std::optional<EarthlyBranch> jiesha_branch(EarthlyBranch ref_branch) noexcept;

/// 亡神：三合局临官位（申子辰亥、寅午戌巳、巳酉丑申、亥卯未寅）。
[[nodiscard]] std::optional<EarthlyBranch> wangshen_branch(EarthlyBranch ref_branch) noexcept;

/// 红鸾（按年支起：“卯上起子倒着排”：子卯、丑寅、寅丑、卯子…）。
[[nodiscard]] std::optional<EarthlyBranch> hongluan_branch(EarthlyBranch year_branch) noexcept;

/// 天喜（红鸾对冲位：子酉、丑申、寅未…）。
[[nodiscard]] std::optional<EarthlyBranch> tianxi_branch(EarthlyBranch year_branch) noexcept;

/// 孤辰（三会方前一辰：亥子丑寅、寅卯辰巳、巳午未申、申酉戌亥）。
[[nodiscard]] std::optional<EarthlyBranch> guchen_branch(EarthlyBranch year_branch) noexcept;

/// 寡宿（三会方后一辰：亥子丑戌、寅卯辰丑、巳午未辰、申酉戌未）。
[[nodiscard]] std::optional<EarthlyBranch> guasu_branch(EarthlyBranch year_branch) noexcept;

/// 四柱命中掩码位：年柱 bit0、月柱 bit1、日柱 bit2、时柱 bit3。
inline constexpr unsigned kShenshaHitYear = 1u;
inline constexpr unsigned kShenshaHitMonth = 2u;
inline constexpr unsigned kShenshaHitDay = 4u;
inline constexpr unsigned kShenshaHitHour = 8u;

/// 把 4 位掩码格式化为命中的柱名（如“年、日”）；无命中返回“无”。
[[nodiscard]] std::string shensha_hit_labels(unsigned mask) noexcept;

/// 子平神煞汇总选项。
struct ZipingShenshaOptions {
    TianYiVariant tian_yi_variant = TianYiVariant::ClassicJiaWuGeng;
    TianYiDayNight tian_yi_mode = TianYiDayNight::Both;
    TiandeRule tiande_rule = TiandeRule::YuanHaiZiping;
    /// 三合系神煞计算命中掩码所用的参考支：`false`（默认）按年支起（传统主流），`true` 按日支起（今法）。
    /// 报告中同时给出按年支起与按日支起的两组目标支字段供对照。
    bool sanhe_ref_by_day_branch = false;
};

/// 子平神煞汇总结果：`*_branch` / `*_stem` / `tiande` 为本次选定起法的神煞目标位置，
/// `*_hits` 为对应的四柱命中掩码（地支神煞查四支；月德查四干；天德按 `is_stem` 自动查四干或四支）。
/// 所有字段只给位置与命中事实，不含吉凶断语。
struct ZipingShenshaReport {
    // 年干天乙（查四支）
    BranchTargets year_tian_yi_targets{};
    unsigned year_tian_yi_hits = 0;
    // 日干天乙（查四支）
    BranchTargets day_tian_yi_targets{};
    unsigned day_tian_yi_hits = 0;
    // 日干文昌、日干禄神（查四支）
    EarthlyBranch wenchang{};
    unsigned wenchang_hits = 0;
    EarthlyBranch lu_shen{};
    unsigned lu_shen_hits = 0;
    // 天德与月德
    TiandePoint tiande{};
    unsigned tiande_hits = 0;
    HeavenlyStem yuede{};
    unsigned yuede_hits = 0;

    // 三合系参考支与选定目标（含目标起法回显）
    EarthlyBranch sanhe_ref_branch{};      ///< 选定参考支（年支或日支）
    EarthlyBranch yima{}, xianchi{}, huagai{}, jiangxing{}, jiesha{}, wangshen{};
    unsigned yima_hits = 0, xianchi_hits = 0, huagai_hits = 0,
             jiangxing_hits = 0, jiesha_hits = 0, wangshen_hits = 0;

    // 按年支起与按日支起的三合系目标支（不受 `sanhe_ref_by_day_branch` 影响，供对照）
    EarthlyBranch year_ref_yima{}, year_ref_xianchi{}, year_ref_huagai{},
                  year_ref_jiangxing{}, year_ref_jiesha{}, year_ref_wangshen{};
    EarthlyBranch day_ref_yima{}, day_ref_xianchi{}, day_ref_huagai{},
                  day_ref_jiangxing{}, day_ref_jiesha{}, day_ref_wangshen{};

    // 年支系（红鸾、天喜、孤辰、寡宿，专取年支查四支）
    EarthlyBranch hongluan{}, tianxi{}, guchen{}, guasu{};
    unsigned hongluan_hits = 0, tianxi_hits = 0, guchen_hits = 0, guasu_hits = 0;
};

/// 计算四柱的子平神煞汇总报告。若 `pillars` 内含非法干支枚举或 `options` 枚举越界，
/// 返回带 `ziping shensha: ` 前缀的错误。
[[nodiscard]] std::expected<ZipingShenshaReport, std::string>
ziping_shensha_report(const FourPillars& pillars,
                      const ZipingShenshaOptions& options = {});

}  // namespace qizheng
