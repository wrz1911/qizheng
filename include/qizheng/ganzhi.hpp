#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>

#include "qizheng/life.hpp"

namespace qizheng {

/// 十天干，按甲、乙、丙、丁、戊、己、庚、辛、壬、癸的顺序。
enum class HeavenlyStem : std::uint8_t {
    Jia,   // 甲
    Yi,    // 乙
    Bing,  // 丙
    Ding,  // 丁
    Wu,    // 戊
    Ji,    // 己
    Geng,  // 庚
    Xin,   // 辛
    Ren,   // 壬
    Gui,   // 癸
};

inline constexpr std::size_t kHeavenlyStemCount = 10;

/// 天干名称，如“甲”“癸”；无效枚举返回空串。
[[nodiscard]] std::string_view heavenly_stem_name(HeavenlyStem stem) noexcept;

/// 五行，按木、火、土、金、水的顺序。
enum class WuXing : std::uint8_t {
    Wood,   // 木
    Fire,   // 火
    Earth,  // 土
    Metal,  // 金
    Water,  // 水
};

inline constexpr std::size_t kWuXingCount = 5;

/// 五行名称，如“木”“水”；无效枚举返回空串。
[[nodiscard]] std::string_view wuxing_name(WuXing element) noexcept;

/// 六十甲子序号：甲子为 0、乙丑为 1、……、癸亥为 59。
///
/// 天干与地支的阴阳必须相同；无效枚举报错。
[[nodiscard]] std::expected<std::size_t, std::string>
sixty_cycle_index(HeavenlyStem stem, EarthlyBranch branch);

/// 年柱纳音五行。
///
/// 天干与地支的阴阳必须相同（甲子、乙丑等六十甲子组合）；否则返回错误。
/// 六十甲子纳音表在实现内部通过 tyme4cpp 取得，公共接口不暴露其类型。
[[nodiscard]] std::expected<WuXing, std::string>
nayin_element(HeavenlyStem stem, EarthlyBranch branch);

}  // namespace qizheng
