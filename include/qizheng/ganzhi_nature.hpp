#pragma once

// 干支基础五行/阴阳属性与十干十二长生（支持两种公开显式规则口径）。
// 区分说明：地支本身的阴阳（如午为阳火支）与本气藏干的阴阳（午藏丁阴干）不同；
// 地支十神按本气干算（见 ten_gods.hpp），而支本身的五行阴阳由本文件函数给出。
// 十二长生复用 `shensha.hpp` 的 `LongLifeStage` 枚举（与神煞表的纳音长生数组用途不同：
// 本文件按天干起长生计算，不按年柱纳音）。

#include <array>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>

#include "qizheng/shensha.hpp"
#include "qizheng/wuxing.hpp"

namespace qizheng {

/// 天干阴阳属性（甲丙戊庚壬阳、乙丁己辛癸阴）；无效枚举返回 `std::nullopt`。
[[nodiscard]] std::optional<bool>
heavenly_stem_is_yang(HeavenlyStem stem) noexcept;

/// 地支五行属性（寅卯木、巳午火、申酉金、亥子水、辰戌丑未土）；无效枚举返回 false。
[[nodiscard]] bool earthly_branch_wuxing(EarthlyBranch branch, WuXing& out) noexcept;

/// 地支本身的阴阳属性（子寅辰午申戌为阳支、丑卯巳未酉亥为阴支）；无效枚举返回 `std::nullopt`。
[[nodiscard]] std::optional<bool>
earthly_branch_is_yang(EarthlyBranch branch) noexcept;

/// 十干十二长生所用规则口径（公开两派各自数学定义唯一）。
enum class LongLifeRule : std::uint8_t {
    /// 阳生阴死、阳顺阴逆（《三命通会·论天干阴阳生死》子平经典口径）：
    /// 长生支口诀 甲亥、乙午、丙戊寅、丁己酉、庚巳、辛子、壬申、癸卯；
    /// 阳干自长生支顺行十二支，阴干自长生支逆行十二支。
    YinYangSeparate = 0,
    /// 五行四长生、阴阳同生同顺行（《滴天髓》任氏所宗口径）：
    /// 木（甲乙）同生亥、火土（丙丁戊己，土从火）同生寅、金（庚辛）同生巳、
    /// 水（壬癸）同生申，十个天干一律自长生支顺行十二支。
    WuXingShared = 1,
};

/// 规则口径名称（“阳生阴死” / “五行同生”；未知枚举返回空串）。
[[nodiscard]] std::string_view long_life_rule_name(LongLifeRule rule) noexcept;

/// 求天干 `stem` 在某长生规则下的**长生起始地支**；无效参数返回 `std::nullopt`。
[[nodiscard]] std::optional<EarthlyBranch>
long_life_start_branch(HeavenlyStem stem, LongLifeRule rule = LongLifeRule::YinYangSeparate) noexcept;

/// 天干 `stem` 在地支 `branch` 上的十二长生阶段（按所选规则计算）：
/// 阶段序号 `s = ((b - start) * sign) mod 12`（`sign` 为 +1 顺行或 -1 逆行），
/// 阶段顺序与 `LongLifeStage` 一致（0 长生、1 沐浴、2 冠带、3 临官、4 帝旺、
/// 5 衰、6 病、7 死、8 墓、9 绝、10 胎、11 养）。无效参数返回 `std::nullopt`。
[[nodiscard]] std::optional<LongLifeStage>
stem_long_life_stage_at(HeavenlyStem stem, EarthlyBranch branch,
                        LongLifeRule rule = LongLifeRule::YinYangSeparate) noexcept;

/// 天干 `stem` 的指定十二长生阶段落在哪个地支（`long_life_stage_at` 的逆运算）；
/// 无效参数返回 `std::nullopt`。
[[nodiscard]] std::optional<EarthlyBranch>
stem_long_life_stage_branch(HeavenlyStem stem, LongLifeStage stage,
                            LongLifeRule rule = LongLifeRule::YinYangSeparate) noexcept;

/// 求天干 `stem` 在全部 12 地支（子至亥顺序）上的十二长生阶段表。
[[nodiscard]] std::expected<std::array<LongLifeStage, kEarthlyBranchCount>, std::string>
stem_long_life_table(HeavenlyStem stem,
                     LongLifeRule rule = LongLifeRule::YinYangSeparate);

/// 求日主 `day_master` 坐在四柱年/月/日/时四地支上各自的十二长生阶段
/// （数组顺序即 年、月、日、时 四柱）。无效参数返回 `stem longevity: ` 错误。
[[nodiscard]] std::expected<std::array<LongLifeStage, 4>, std::string>
four_pillars_day_master_longevity(
    const FourPillars& pillars, HeavenlyStem day_master,
    LongLifeRule rule = LongLifeRule::YinYangSeparate);

}  // namespace qizheng
