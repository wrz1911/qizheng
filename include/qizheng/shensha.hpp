#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>

#include "qizheng/four_pillars.hpp"
#include "qizheng/ganzhi.hpp"
#include "qizheng/life.hpp"
#include "qizheng/mansion.hpp"

namespace qizheng {

/// 八卦，按乾、坤、震、巽、坎、离、艮、兑的顺序。
enum class Trigram : std::uint8_t {
    Qian,  // 乾
    Kun,   // 坤
    Zhen,  // 震
    Xun,   // 巽
    Kan,   // 坎
    Li,    // 离
    Gen,   // 艮
    Dui,   // 兑
};

inline constexpr std::size_t kTrigramCount = 8;

/// 卦名，如“乾”“巽”；无效枚举返回空串。
[[nodiscard]] std::string_view trigram_name(Trigram trigram) noexcept;

/// 神煞表取值：地支、天干、卦名或缺失。
struct ShenshaValue {
    enum class Kind : std::uint8_t {
        None,
        Branch,
        Stem,
        Trigram,
    };

    Kind kind = Kind::None;
    std::uint8_t index = 0;

    [[nodiscard]] constexpr bool empty() const noexcept {
        return kind == Kind::None;
    }

    [[nodiscard]] std::optional<EarthlyBranch> branch() const noexcept;
    [[nodiscard]] std::optional<HeavenlyStem> stem() const noexcept;
    [[nodiscard]] std::optional<Trigram> trigram() const noexcept;
    /// 地支、天干或卦名；缺失时为空串。
    [[nodiscard]] std::string_view name() const noexcept;

    friend constexpr bool operator==(ShenshaValue,
                                     ShenshaValue) noexcept = default;
};

/// 神煞 99 张表的索引类型。
enum class ShenshaIndex : std::uint8_t {
    YearStem,
    YearBranch,
    MonthBranch,
    SixtyCycle,
    MonthBranchHourBranch,
};

inline constexpr std::size_t kShenshaTableCount = 99;
inline constexpr std::size_t kShenshaGeJiaoCount = 8;
inline constexpr std::size_t kShenshaStemRangeCount = 12;

/// 神煞落宫。
///
/// 地支值只落一宫；天干或卦名按“干神起止宿度”落在其范围经过的宫，
/// 当前数据的每段干神范围跨两宫；空值不落宫。`branches` 的顺序是授时历
/// 宿度从起度到止度经过的先后，不是地支编号顺序。
struct ShenshaPlacement {
    std::array<EarthlyBranch, 2> branches{};
    std::size_t count = 0;

    friend constexpr bool operator==(ShenshaPlacement,
                                     ShenshaPlacement) noexcept = default;
};

struct ShenshaTableEntry {
    std::string_view id;
    std::string_view name;
    ShenshaIndex index = ShenshaIndex::YearStem;
    ShenshaValue value;
    ShenshaPlacement placement;
};

/// 干神起止宿度的一段：干/卦取值、起止宿度与经过的两宫。
struct ShenshaStemRange {
    ShenshaValue value;
    MansionPosition from;
    MansionPosition to;
    ShenshaPlacement placement;

    friend constexpr bool operator==(const ShenshaStemRange& left,
                                     const ShenshaStemRange& right) noexcept {
        return left.value == right.value &&
               left.from.mansion == right.from.mansion &&
               left.from.ancient_degree == right.from.ancient_degree &&
               left.from.degree == right.from.degree &&
               left.to.mansion == right.to.mansion &&
               left.to.ancient_degree == right.to.ancient_degree &&
               left.to.degree == right.to.degree &&
               left.placement == right.placement;
    }
};

/// 十二长生阶段，按长生、沐浴、冠带、临官、帝旺、衰、病、死、墓、绝、
/// 胎、养的顺序。
enum class LongLifeStage : std::uint8_t {
    ChangSheng,
    MuYu,
    GuanDai,
    LinGuan,
    DiWang,
    Shuai,
    Bing,
    Si,
    Mu,
    Jue,
    Tai,
    Yang,
};

inline constexpr std::size_t kLongLifeStageCount = 12;

[[nodiscard]] std::string_view
long_life_stage_name(LongLifeStage stage) noexcept;

/// 四煞宫度的四个阶段，按绝、墓、死、沐浴的顺序。
enum class FourKillStage : std::uint8_t {
    Jue,
    Mu,
    Si,
    MuYu,
};

inline constexpr std::size_t kFourKillCount = 4;

[[nodiscard]] std::string_view
four_kill_stage_name(FourKillStage stage) noexcept;

struct FourKillPosition {
    FourKillStage stage = FourKillStage::Jue;
    /// 古度为数据 `degree`；`degree` 为换算后的 360 度制。
    MansionPosition position{};
};

/// 神煞输入。年柱、节气月支与时支由调用方提供；可用 `four_pillars`
/// 推算，也可由 `shensha_input`/`shensha_at` 从四柱历法层直接桥接；
/// `shensha()` 本身不换算四柱。
struct ShenshaInput {
    HeavenlyStem year_stem = HeavenlyStem::Jia;
    EarthlyBranch year_branch = EarthlyBranch::Zi;
    EarthlyBranch month_branch = EarthlyBranch::Zi;
    EarthlyBranch hour_branch = EarthlyBranch::Zi;
};

struct ShenshaResult {
    /// 99 张表，顺序与 GoodStar JSON 一致。
    std::array<ShenshaTableEntry, kShenshaTableCount> tables{};
    /// 十二长生，按十二地支索引。
    std::array<LongLifeStage, kEarthlyBranchCount> long_life{};
    /// 隔角八支。
    std::array<EarthlyBranch, kShenshaGeJiaoCount> ge_jiao{};
    /// 按年柱纳音所得绝、墓、死、沐浴四煞宫度。
    std::array<FourKillPosition, kFourKillCount> four_kill{};
    /// 年柱所在旬的旬空两支。
    std::array<EarthlyBranch, 2> kong_wang{};
    /// 空亡两支各自的对宫。
    std::array<EarthlyBranch, 2> gu_xu{};
};

/// 卦气输入。年干取卦宫，按昼生太阳或夜生太阴所在宫逆数。
struct GuaqiInput {
    HeavenlyStem year_stem = HeavenlyStem::Jia;
    /// 昼生取太阳所在宫，夜生取太阴所在宫。
    bool day_birth = true;
    EarthlyBranch sun_palace = EarthlyBranch::Zi;
    EarthlyBranch moon_palace = EarthlyBranch::Zi;
};

/// 卦气结果：起点卦宫、选定光体宫、逆数步数、推到天干与最终禄宫。
struct GuaqiResult {
    Trigram trigram = Trigram::Qian;
    EarthlyBranch trigram_palace = EarthlyBranch::Hai;
    EarthlyBranch light_palace = EarthlyBranch::Hai;
    std::size_t steps = 0;
    HeavenlyStem result_stem = HeavenlyStem::Jia;
    EarthlyBranch lu_palace = EarthlyBranch::Yin;

    friend constexpr bool operator==(GuaqiResult,
                                     GuaqiResult) noexcept = default;
};

/// 将神煞表值解析为落宫。
///
/// 地支值直接落一宫；天干或卦名按“干神起止宿度”落在其范围经过的宫；
/// 空值或没有匹配干神范围的天干/卦名返回空落宫。
[[nodiscard]] ShenshaPlacement
shensha_palaces(ShenshaValue value) noexcept;

/// 十二段干神起止宿度，顺序与 GoodStar 数据一致：壬、癸、艮、甲、乙、
/// 巽、丙、丁、坤、庚、辛、乾。`from`/`to` 是宿度范围端点，范围沿授时历
/// 宿度向前；`placement` 是该范围经过的两宫，顺序从起度到止度。
[[nodiscard]] std::array<ShenshaStemRange, kShenshaStemRangeCount>
shensha_stem_ranges() noexcept;

/// 计算神煞表、落宫与六条规则。
///
/// 已实现 99 张表的查表与落宫，以及十二长生、隔角、四煞宫度、干神起止宿度、
/// 空亡、孤虚六条规则；第七条卦气需要昼夜与日/月宫，由独立的 `guaqi()`
/// 计算。每张表的 `placement` 由 `shensha_palaces` 按取值得出。
/// 年干与年支必须组成合法六十甲子组合，否则报错。
[[nodiscard]] std::expected<ShenshaResult, std::string>
shensha(const ShenshaInput& input);

/// 由四柱历法层结果桥接 `ShenshaInput`：取年柱天干、年柱地支、月柱地支
/// （节气月支）与时柱地支。日柱与时柱天干不参与神煞查表。
///
/// 年柱必须是合法六十甲子组合（枚举有效且干支阴阳相同），月支与时支必须
/// 是合法地支；否则返回带 `shensha bridge` 上下文的错误。晚子时 `LateZiRule`
/// 只影响日柱与时干，在 23:00–23:59 内时支均为子，故不影响本结果。
[[nodiscard]] std::expected<ShenshaInput, std::string>
shensha_input(const FourPillars& pillars);

/// 由地方民用时经四柱历法层直接计算神煞结果
/// （`four_pillars` → `shensha_input` → `shensha`）。
///
/// 时间口径与 `four_pillars` 完全一致：年柱以立春为界、月支以十二节为界、
/// 节气按 tyme4cpp 北京时间（UTC+8）口径、支持年份 2..3000、不做时区/夏令时/
/// 真太阳时换算。历法时间或干支不合法时返回错误。
[[nodiscard]] std::expected<ShenshaResult, std::string>
shensha_at(const CivilDateTime& local_civil_time,
           FourPillarsOptions options = {});

/// 计算卦气。
///
/// 年干在对应卦宫起年干，按地支逆序（亥→戌→酉…）数到昼生太阳或夜生
/// 太阴所在宫；每退一宫天干进一位，取所推天干的禄宫。该规则需要显式的
/// 昼夜与日/月宫，因此独立于 `shensha()` 的六条规则。
[[nodiscard]] std::expected<GuaqiResult, std::string>
guaqi(const GuaqiInput& input);

}  // namespace qizheng
