#pragma once

#include <cstdint>
#include <expected>
#include <string>

#include "qizheng/ganzhi.hpp"
#include "qizheng/time.hpp"

namespace qizheng {

/// 四柱历法支持的民用年份范围。
///
/// time 层的 `CivilDateTime` 支持 1..3000；四柱层从公元 2 年开始公开
/// 支持。tyme4cpp 在公元 1 年 1 月 1–8 日会因内部太阳年 0 报错；公元
/// 1 年 1 月 9 日以后底层可运行，但本层不从公元 1 年开始作承诺。
inline constexpr int kFourPillarsMinYear = 2;
inline constexpr int kFourPillarsMaxYear = 3000;

/// 晚子时（23:00–23:59）的日柱换日规则。
enum class LateZiRule : std::uint8_t {
    /// 子初换日：23:00 起日柱进为次日，时干按次日日干起。
    NextDay,
    /// 早晚子时：日柱仍为当日，时干按次日日干起；24:00 才换日柱。
    SameDay,
};

/// 四柱历法选项。
struct FourPillarsOptions {
    LateZiRule late_zi = LateZiRule::NextDay;
};

/// 一柱的干支。
struct Pillar {
    HeavenlyStem stem{};
    EarthlyBranch branch{};
};

/// 年、月、日、时四柱；月柱地支即节气月支。
struct FourPillars {
    Pillar year{};
    Pillar month{};
    Pillar day{};
    Pillar hour{};
};

/// 干支名称，如“甲子”；任一枚举无效时返回空串。
[[nodiscard]] std::string pillar_name(const Pillar& pillar);

/// 由地方民用时推算四柱（含节气月）。
///
/// - 输入为不带时区的民用日期时间；支持年份 2..3000；
/// - 年柱以立春为界，月柱以十二节（不是中气）为界；
/// - 节气时刻来自 tyme4cpp，沿用该库的北京时间（UTC+8）口径；本函数不做
///   时区、夏令时或真太阳时换算，调用方须给出用于四柱的地方民用时；
/// - 秒以下截断，闰秒（second ≥ 60）不接受；
/// - 日柱与时柱的晚子时口径由 `FourPillarsOptions::late_zi` 决定。
[[nodiscard]] std::expected<FourPillars, std::string>
four_pillars(const CivilDateTime& local_civil_time,
             FourPillarsOptions options = {});

}  // namespace qizheng
