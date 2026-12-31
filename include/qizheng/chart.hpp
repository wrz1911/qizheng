#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>

#include "qizheng/ephemeris.hpp"
#include "qizheng/dignity_types.hpp"
#include "qizheng/life.hpp"
#include "qizheng/limit.hpp"
#include "qizheng/self.hpp"
#include "qizheng/ziqi.hpp"

namespace qizheng {

/// 七政四余的十一曜。
///
/// 罗睺、计都按本项目默认口径：计都为月球升交点，罗睺为计都的对宫。
/// 月孛为月球平均远地点；紫气为传统推算点。
enum class ChartBody : std::uint8_t {
    Sun,
    Moon,
    Mercury,
    Venus,
    Mars,
    Jupiter,
    Saturn,
    LuoHou,  // 罗睺
    JiDu,    // 计都
    YueBei,  // 月孛
    ZiQi,    // 紫气（炁）
};

inline constexpr std::size_t kChartBodyCount = 11;

/// 星历/图表中的单字简称，如日、月、水、金、火、木、土、罗、计、孛、炁。
[[nodiscard]] std::string_view chart_body_name(ChartBody body) noexcept;

/// 十二宫支的主星（宫主）：按十二宫对应星座的传统守护关系返回，如
/// 子/丑为土、寅/亥为木、卯/戌为火、辰/酉为金、巳/申为水、午为日、未为月。
/// 无效宫支返回空值。
[[nodiscard]] std::optional<ChartBody>
branch_ruler(EarthlyBranch branch) noexcept;

/// 二十八宿的宿度主（如角木、亢金、房日、心月）。无效宿返回空值。
[[nodiscard]] std::optional<ChartBody>
mansion_ruler(Mansion mansion) noexcept;

/// 计都定义。默认罗睺始终是计都的对宫；`ChartOptions::swap_luohou_jidu`
/// 为真时交换罗睺与计都（罗睺取所选项、计都为其对宫）。
enum class JiduModel {
    /// 计都为月球瞬时升交点（默认）。
    TrueNode,
    /// 计都为月球平升交点。
    MeanNode,
    /// 计都取月平均远地点（与月孛同度；历史流派显式选项）。
    MeanApogee,
};

/// 月孛（月球远地点）的取法。
enum class YuebeiModel {
    /// 月球平均远地点（默认，同 ADR-0002）。
    MeanApogee,
    /// 月球瞬时（密切）远地点。
    TrueApogee,
};

struct ChartOptions {
    MansionOptions mansion{};
    JiduModel jidu_model = JiduModel::TrueNode;
    SelfPalaceModel self_palace_model = SelfPalaceModel::Moon;
    /// 罗睺/计都南北互换（默认 false：计都取 `jidu_model` 所选、罗睺为其
    /// 对宫；true：罗睺取所选、计都为其对宫）。只交换罗睺与计都，不影响
    /// 月孛与紫气。
    bool swap_luohou_jidu = false;
    /// 月孛取法；独立于 `jidu_model`（`MeanApogee` 计都模型下计都仍取
    /// 平均远地点，月孛由本字段决定）。
    YuebeiModel yuebei_model = YuebeiModel::MeanApogee;
    /// 日落/月出身宫法所需的日落/月出时支（由星历层 horizon_hour_branch 求得）；
    /// 仅当 `self_palace_model` 为 Sunset/Moonrise 时必需。
    std::optional<EarthlyBranch> self_horizon_hour_branch = std::nullopt;
};

/// 最小排盘输入。
///
/// 星历位置使用 `jd_tdb`；紫气按传统公式使用 `jd_ut1`。两者必须分开
/// 提供，不能用同一个值默认替代。时支由应用/输入层确定后显式传入。
struct ChartRequest {
    ChartRequest(double tdb_jd, double ut1_jd, EarthlyBranch hour_br,
                 ChartOptions chart_options = {})
        : jd_tdb(tdb_jd),
          jd_ut1(ut1_jd),
          hour_branch(hour_br),
          options(chart_options) {}

    double jd_tdb;
    double jd_ut1;
    EarthlyBranch hour_branch;
    ChartOptions options;
};

struct ChartBodyPosition {
    ChartBody body = ChartBody::Sun;
    /// 七政与可计算月球交点的黄经；紫气没有对应的实测黄经，此字段为空。
    std::optional<double> ecliptic_longitude_deg;
    MansionPosition mansion;
    EarthlyBranch palace = EarthlyBranch::Zi;
    /// 星曜所在的人事宫；由 `palace` 与命宫按 `house_of` 求得。
    House house = House::Life;
    /// 星曜在本宫的庙旺状态集合；同宫可能有多个状态。
    DignitySet dignities;
};

struct Chart {
    ChartRequest request;
    std::array<ChartBodyPosition, kChartBodyCount> bodies{};
    LifePoint life;
    SelfPoint self;
    LimitStart limit;
};

/// 命宫或身宫的宫度摘要。
///
/// 宫主 `palace_ruler` 取宫支主星：命宫时即命主，身宫时即身主。
/// `position` 为命度/身度的宿与入宿度，`degree_ruler` 为该宿的度主。
/// 宫支阴阳仅表示宫支奇偶，不涉及年干阴阳或昼夜。
struct PalaceDegree {
    EarthlyBranch palace = EarthlyBranch::Zi;
    BranchYinYang yin_yang = BranchYinYang::Yin;
    ChartBody palace_ruler = ChartBody::Sun;
    MansionPosition position;
    ChartBody degree_ruler = ChartBody::Sun;
};

/// 命宫与身宫的独立宫度摘要。
struct LifeSelfSummary {
    PalaceDegree life;
    PalaceDegree self;
};

/// 汇总命宫与身宫的宫度、宫主、度主与宫支阴阳。
///
/// `life` 取 `chart.life` 的命宫与量天尺命度，`self` 取 `chart.self`
/// 的身宫与太阴宿度（身度），不重新排盘，也不改变身宫取法。命宫与
/// 身宫宫支、宿、入宿度必须有效；查表缺少宫主或度主时返回错误，错误
/// 带 `life self summary` 上下文。
[[nodiscard]] std::expected<LifeSelfSummary, std::string>
life_self_summary(const Chart& chart);

/// 由星历 provider、TDB/UT1 儒略日与时支生成最小排盘结果。
[[nodiscard]] std::expected<Chart, std::string>
build_chart(const EphemerisProvider& provider, const ChartRequest& request);


/// 十二人事宫某一宫主的派生信息：本宫宫支、宫主星及其在命盘中的落宫。
struct HouseLordInfo {
    House house = House::Life;
    EarthlyBranch palace_branch = EarthlyBranch::Zi;
    ChartBody lord = ChartBody::Sun;
    EarthlyBranch lord_branch = EarthlyBranch::Zi;
    House lord_house = House::Life;
};

/// 由人事宫与命宫支求宫主星：宫主为该宫所在宫支的 `branch_ruler`。
/// 无效 `House` 或地支返回错误（前缀 `house lord`）。与 `star_patterns`
/// 内部宫主取法（`branch_ruler`）一致。见 ADR-0557。
[[nodiscard]] std::expected<ChartBody, std::string>
house_lord_branch(House house, EarthlyBranch life_palace);

/// 由整张七政盘求十二人事宫宫主及宫主飞入宫（按 `House` 枚举 0..11 顺序，
/// 长度 `kHouseCount` = 12：命宫主、财帛主、兄弟主、田宅主、男女主、奴仆主、
/// 夫妻主、疾厄主、迁移主、官禄主、福德主、相貌主）。
///
/// 每项 `lord_branch` 取 `Chart::bodies` 中对应 `ChartBody` 的 `palace`，
/// `lord_house` 由 `house_of(lord_branch, chart.life.palace)` 求得；纯查表与
/// 落宫计算，不调用星历、不修改 `Chart`、不含强弱评分。`chart.life.palace`、
/// 宫支或宫主落宫无效时返回带 `house lords` 上下文的错误。见 ADR-0557。
[[nodiscard]] std::expected<std::array<HouseLordInfo, kHouseCount>, std::string>
house_lords(const Chart& chart);

}  // namespace qizheng
