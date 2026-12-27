#pragma once

// 实现、时区/夏令时规则与民用日历算术位于 tyme4cpp 1.4.0 的
// tyme::time（tyme/time/local_time.h）；本头保留 qizheng 公共 API。

#include <cstdint>
#include <expected>
#include <string>

#include "qizheng/time.hpp"

namespace qizheng {

/// 某月第几个星期几的本地时刻，用于描述每年重复的夏令时切换点。
///
/// `week` 取 1..4 为该月第 N 个星期几，取 5 为该月最后一个；`weekday`
/// 取 0=周日 … 6=周六；`minute_of_day` 为切换当天本地分钟，0..1439
/// （秒固定为 0）。
struct MonthWeekday {
    int month = 1;
    std::uint8_t week = 1;
    std::uint8_t weekday = 0;
    int minute_of_day = 0;
};

/// 显式本地时区与夏令时规则；不内置时区数据库。
///
/// `standard_offset_minutes` 与 `daylight_offset_minutes` 是本地相对 UTC
/// 的分钟偏移（UTC + 偏移 = 本地钟点；东区为正），范围 [-720, 840]。
/// 开启夏令时（`daylight_saving`）时要求夏令时偏移大于标准偏移；
/// `daylight_start` 按标准时解释，`daylight_end` 按夏令时解释；
/// 两者相同视为非法规则。切换点每年按规则重复，允许跨年（南半球）
/// 规则。
struct LocalTimeRule {
    int standard_offset_minutes = 0;
    bool daylight_saving = false;
    int daylight_offset_minutes = 0;
    MonthWeekday daylight_start{};
    MonthWeekday daylight_end{};
};

/// 重复本地时的消歧策略（夏令时结束时钟回拨，同一本地时刻出现两次）。
enum class LocalTimeAmbiguity : std::uint8_t {
    /// 返回错误。
    Reject,
    /// 取较早的 UTC 瞬时（通常仍按夏令时解释）。
    Earlier,
    /// 取较晚的 UTC 瞬时（通常按标准时解释）。
    Later,
};

/// 不存在本地时的处理策略（夏令时开始时钟前拨，跳过一段本地时刻）。
enum class LocalTimeGap : std::uint8_t {
    /// 返回错误。
    Reject,
    /// 顺延一个夏令时差值，采用夏令时解释。
    ShiftForward,
};

struct LocalTimeOptions {
    LocalTimeAmbiguity ambiguity = LocalTimeAmbiguity::Reject;
    LocalTimeGap gap = LocalTimeGap::Reject;
};

/// 一次本地/UTC 民用时换算结果。
struct LocalTimeConversion {
    CivilDateTime local{};
    CivilDateTime utc{};
    /// UTC + 偏移 = local（分钟）。
    int offset_minutes = 0;
    bool daylight_saving = false;
};

/// 把带显式规则的本地民用时换算为 UTC 民用时。
///
/// 输入 `local` 须为合法民用日期时间（年份 1..3000；1582-10-05 至
/// 1582-10-14 不存在），时、分合法且秒有限并在 [0, 60)。分别以标准时和
/// 夏令时偏移减去本地时间得到两个 UTC 候选，再按对应 UTC 瞬时是否处于
/// 夏令时判断候选是否有效：两个都有效（夏令时结束造成重复）按
/// `options.ambiguity` 处理；都无效（夏令时开始造成缺失）按 `options.gap`
/// 处理，`ShiftForward` 返回顺延后的有效本地时与对应 UTC；仅一个有效时
/// 返回该解。规则非法、输入非法或结果年份超出 1..3000 时返回错误。
///
/// 这是纯偏移/规则算术，不内置时区数据库或历史时区变更，不处理闰秒，
/// 不调用星历或系统时钟，不读取地方真/平太阳时。错误带
/// `local time` 前缀上下文。见
/// [ADR-0277](../docs/adr/0277-local-time-rule-conversion.md)。
[[nodiscard]] std::expected<LocalTimeConversion, std::string>
local_time_to_utc(const CivilDateTime& local,
                  const LocalTimeRule& rule,
                  const LocalTimeOptions& options = {});

/// 把 UTC 民用时按显式规则换算为本地民用时。
///
/// 由 `rule` 求该 UTC 瞬时采用的偏移与是否处于夏令时，再加到 UTC 上；
/// 输入与规则校验同 `local_time_to_utc`。输出 `local` 为对应本地民用时，
/// `utc` 保持输入，`offset_minutes` 为采用的偏移。
[[nodiscard]] std::expected<LocalTimeConversion, std::string>
utc_to_local_time(const CivilDateTime& utc,
                  const LocalTimeRule& rule);

}  // namespace qizheng
