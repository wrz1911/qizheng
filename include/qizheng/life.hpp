#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>

#include "qizheng/mansion.hpp"

namespace qizheng {

/// 十二地支，按子、丑、寅、…、亥的顺序；也是十二宫的宫支。
enum class EarthlyBranch : std::uint8_t {
    Zi,    // 子
    Chou,  // 丑
    Yin,   // 寅
    Mao,   // 卯
    Chen,  // 辰
    Si,    // 巳
    Wu,    // 午
    Wei,   // 未
    Shen,  // 申
    You,   // 酉
    Xu,    // 戌
    Hai,   // 亥
};

inline constexpr std::size_t kEarthlyBranchCount = 12;

[[nodiscard]] std::string_view branch_name(EarthlyBranch branch) noexcept;

/// 十二宫支所属的后天八卦卦名（坎、艮、震、巽、离、坤、兑、乾）。
/// 子坎，丑寅艮，卯震，辰巳巽，午离，未申坤，酉兑，戌亥乾；无效宫支返回空。
[[nodiscard]] std::string_view branch_trigram(EarthlyBranch branch) noexcept;

/// 宫支阴阳：子、寅、辰、午、申、戌为阳，丑、卯、巳、未、酉、亥为阴。
///
/// 与洞微飞限的阳宫/阴宫口径一致；这里只表示宫支本身的阴阳，不由年干
/// 或昼夜另行推算。
enum class BranchYinYang : std::uint8_t {
    Yin,
    Yang,
};

/// 宫支阴阳；无效宫支返回空值。
[[nodiscard]] std::optional<BranchYinYang>
branch_yin_yang(EarthlyBranch branch) noexcept;

/// 阴阳名称：“阴”或“阳”；无效枚举返回空串。
[[nodiscard]] std::string_view
branch_yin_yang_name(BranchYinYang value) noexcept;

/// 十二人事宫，顺序为命宫、财帛、兄弟、田宅、男女、奴仆、夫妻、疾厄、
/// 迁移、官禄、福德、相貌。
///
/// 十二宫自命宫起，沿宫支序号递减的方向排列：命宫在寅，则财帛在丑、
/// 兄弟在子、……、相貌在卯。详见 docs/HOUSES.md。
enum class House : std::uint8_t {
    Life,       // 命宫
    Wealth,     // 财帛
    Siblings,   // 兄弟
    Property,   // 田宅
    Children,   // 男女
    Servants,   // 奴仆
    Spouse,     // 夫妻
    Health,     // 疾厄
    Travel,     // 迁移
    Career,     // 官禄
    Fortune,    // 福德
    Appearance, // 相貌
};

inline constexpr std::size_t kHouseCount = 12;

/// 人事宫名称，如“命宫”“财帛”“相貌”。
[[nodiscard]] std::string_view house_name(House house) noexcept;

/// 给定命宫时，某宫支对应的人事宫。
///
/// 宫序从命宫起、宫支序号递减：`house_index =
/// (life_palace_index - branch_index + 12) mod 12`。
[[nodiscard]] std::expected<House, std::string>
house_of(EarthlyBranch branch, EarthlyBranch life_palace);

/// 给定命宫时，某人事宫所在的宫支。
///
/// 与 `house_of` 互为反函数：`branch_index =
/// (life_palace_index - house_index + 12) mod 12`。
[[nodiscard]] std::expected<EarthlyBranch, std::string>
branch_of_house(House house, EarthlyBranch life_palace);

/// 十二宫过宫：由日期的地心视黄经求所在宫支（授时历十二宫界）。
///
/// 输入与 `locate_mansion` 相同：真黄道、真春分点（日期）下的视黄经，
/// 时间为 TDB 儒略日。
[[nodiscard]] std::expected<EarthlyBranch, std::string>
palace_of_longitude(double apparent_ecliptic_longitude_deg, double jd_tdb,
                    MansionOptions options = {});

/// 十二宫各宫支起点在日期真黄道上的视黄经，索引与 `EarthlyBranch` 一致。
[[nodiscard]] std::expected<std::array<double, kEarthlyBranchCount>, std::string>
palace_start_longitudes_deg(double jd_tdb, MansionOptions options = {});

/// 命宫：由太阳所在宫支与时支求命宫支。
///
/// 口径：命宫支序号 = 太阳宫支序号 + 3 − 时支序号（模 12，子为 0）。
[[nodiscard]] std::expected<EarthlyBranch, std::string>
life_palace(EarthlyBranch sun_palace, EarthlyBranch hour_branch);

/// 命宫与命度结果。
struct LifePoint {
    EarthlyBranch palace = EarthlyBranch::Zi;
    /// 命度：量天尺（赤道宿度制）上的宿与入宿度；`degree` 为 360 度制，
    /// `ancient_degree` 为古度。
    MansionPosition position;
    /// 命度在量天尺上的位置，从角宿初度量起，范围 [0, 360)。
    double ruler_position_deg = 0.0;
};

/// 命度：由太阳的黄道宿度、太阳宫支与时支，按量天尺求命度。
///
/// `sun_mansion` 是太阳在授时历黄道宿度中的位置（`locate_mansion` 的结果）；
/// 命度本身则落在 GoodStar 定义量天尺的赤道宿度上。
[[nodiscard]] std::expected<LifePoint, std::string>
life_degree(const MansionPosition& sun_mansion,
            EarthlyBranch sun_palace, EarthlyBranch hour_branch);

/// 命宫与命度的一站式计算：由太阳视黄经、TDB 儒略日与时支直接求取。
[[nodiscard]] std::expected<LifePoint, std::string>
life_point(double sun_apparent_ecliptic_longitude_deg, double jd_tdb,
           EarthlyBranch hour_branch, MansionOptions options = {});

}  // namespace qizheng
