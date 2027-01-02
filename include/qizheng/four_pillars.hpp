#pragma once

#include <cstdint>
#include <expected>
#include <string>
#include <string_view>

#include "qizheng/ganzhi.hpp"
#include "qizheng/iana_time.hpp"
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

/// 四柱日/时柱采用的时间基准（年/月柱恒按绝对天文瞬时对应的节气时刻判定，
/// 不按经度或真太阳时平移节气边界）。
enum class FourPillarsTimeBasis : std::uint8_t {
    /// 北京时间（东八区 UTC+8，不含夏令时），与既有 `four_pillars` 完全一致。
    BeijingStandard,
    /// 指定 IANA 时区的当地法定民用时（含 TZif 历史夏令时/DST）。
    LocalZoneCivil,
    /// 地方平太阳时（UT1 加地理经度对应的时间，东经为正）。
    LocalMeanSolar,
    /// 地方真太阳时（地方平太阳时 + 均时差 E = 真太阳时 − 平太阳时）。
    ApparentSolar,
};

/// 时间基准中文名称（未知枚举返回空串）。
[[nodiscard]] std::string_view
four_pillars_time_basis_name(FourPillarsTimeBasis basis) noexcept;

/// 按指定时间基准与晚子时规则求得的四柱及基准回显。
struct FourPillarsAtEpoch {
    FourPillars pillars{};
    FourPillarsTimeBasis basis = FourPillarsTimeBasis::BeijingStandard;
    LateZiRule late_zi = LateZiRule::NextDay;
    /// 绝对瞬时对应的 UTC 民用时（1972 起精确含闰秒；1972 前为 UT1 基准近似）。
    CivilDateTime utc_civil{};
    /// 绝对瞬时对应的东八区（UTC+8）民用时，年/月柱节气判定基准。
    CivilDateTime beijing_civil{};
    /// 日/时柱判定所用的基准民用日期时间（秒以下截断，与 `four_pillars` 一致）。
    CivilDateTime pillar_civil{};
    /// `pillar_civil` 相对 `utc_civil` 的整秒偏移秒。
    int offset_seconds_from_utc = 28800;
    bool daylight_saving = false;
    /// 均时差（真太阳时 − 平太阳时）秒数；仅 `ApparentSolar` 下非零。
    double equation_of_time_seconds = 0.0;
    double jd_ut1 = 0.0;
    double jd_tt = 0.0;
    double jd_tdb = 0.0;
};

/// 由本命/目标 TDB 儒略日按 `BeijingStandard`、`LocalMeanSolar` 或
/// `ApparentSolar` 基准求四柱；`LocalZoneCivil` 需用
/// `four_pillars_for_epoch_in_zone` 或 `four_pillars_from_zone_local`。
/// `longitude_deg` 为东经（-180..180），太阳时基准使用，默认 120°。
/// 年/月柱用 `beijing_civil` 对 tyme 东八区节气表判定（全球同一瞬间换年月柱），
/// 日/时柱用 `pillar_civil` 与 `options.late_zi` 判定；全部计算仅在
/// `qizheng_core` 内完成，不调用星历 provider。错误前缀 `four-pillars time basis`。
/// 见 ADR-0572。
[[nodiscard]] std::expected<FourPillarsAtEpoch, std::string>
four_pillars_for_epoch(double jd_tdb, FourPillarsTimeBasis basis,
                       double longitude_deg = 120.0,
                       FourPillarsOptions options = {});

/// 同 `four_pillars_for_epoch`，并提供 IANA 时区句柄以支持 `LocalZoneCivil`
/// （默认基准为 `LocalZoneCivil`；也可传其他基准）。
[[nodiscard]] std::expected<FourPillarsAtEpoch, std::string>
four_pillars_for_epoch_in_zone(
    double jd_tdb, const IanaTimeZone& zone,
    FourPillarsTimeBasis basis = FourPillarsTimeBasis::LocalZoneCivil,
    double longitude_deg = 120.0,
    FourPillarsOptions options = {});

/// 本地民用时经 IANA 时区消歧换算与四柱计算的联合结果：同一个物理瞬间
/// 的 `astro.jd_tdb` 可直接用于星盘建盘，`four_pillars` 为所选基准四柱。
struct ZoneLocalFourPillars {
    FourPillarsAtEpoch four_pillars{};
    IanaAstroTime astro{};
};

/// 由 IANA 时区本地民用时间（含 DST 消歧选项 `dst_options`）直接求对应绝对
/// 天文时刻（TDB/UT1/TT）与所选时间基准下的四柱，一次打通“当地出生钟表
/// 时间 → 星盘儒略日 → 四柱”输入链。`basis` 默认 `ApparentSolar`（可显式改
/// `LocalZoneCivil` 或 `BeijingStandard`）。错误前缀 `four-pillars zone local`。
/// 见 ADR-0572。
[[nodiscard]] std::expected<ZoneLocalFourPillars, std::string>
four_pillars_from_zone_local(
    const IanaTimeZone& zone, const CivilDateTime& local_civil_time,
    FourPillarsTimeBasis basis = FourPillarsTimeBasis::ApparentSolar,
    double longitude_deg = 120.0, LocalTimeOptions dst_options = {},
    FourPillarsOptions options = {});

}  // namespace qizheng
