#pragma once

#include <array>
#include <cstddef>
#include <expected>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "qizheng/chart.hpp"
#include "qizheng/ephemeris.hpp"
#include "qizheng/four_pillars.hpp"
#include "qizheng/ganzhi.hpp"
#include "qizheng/huayao.hpp"
#include "qizheng/iana_time.hpp"
#include "qizheng/life.hpp"
#include "qizheng/mansion.hpp"
#include "qizheng/shensha.hpp"
#include "qizheng/solar_terms.hpp"
#include "qizheng/dayun.hpp"
#include "qizheng/topocentric.hpp"
#include "qizheng/ten_gods.hpp"
#include "qizheng/ganzhi_relations.hpp"
#include "qizheng/ganzhi_nature.hpp"
#include "qizheng/suyao.hpp"
#include "qizheng/planetary_sun.hpp"
#include "qizheng/planetary_phase.hpp"
#include "qizheng/ziping_shensha.hpp"
#include "qizheng/stem_roots.hpp"
#include "qizheng/star_pattern.hpp"

namespace qizheng::app {

inline constexpr std::size_t kRuleShenshaRuleCount = 3;
inline constexpr std::size_t kRuleShenshaTableCount =
    qizheng::kShenshaTableCount;

/// 应用活动规则输入：年柱与节气月支默认显式，也可由四柱用时驱动；
/// 不由星盘时刻换算。
struct RuleInput {
    HeavenlyStem year_stem;
    EarthlyBranch year_branch;
    EarthlyBranch month_branch;
};

/// 规则摘要中的一行；字段已按界面需要格式化。
struct RuleRow {
    std::string label;
    std::string value;
    /// 年干化曜行中由 GoodStar `xiong` 标为四凶的行。
    bool alert = false;
};

/// 十一曜表格中的一行。字符串字段已经按盘面展示需要格式化。
struct BodyRow {
    ChartBody body = ChartBody::Sun;
    std::string name;
    std::string house;
    std::string branch;
    std::string mansion;
    /// 黄经（度）或“—”；紫气没有实测黄经。
    std::string longitude;
    /// 授时历宿度中的入宿度（古度），两位小数。
    std::string mansion_degree;
    /// 本宫全部庙旺状态，按垣、庙、旺、乐、喜、怒的顺序用“·”连接；
    /// 无匹配时为“—”。
    std::string dignity;
    /// 命盘环上的黄经位置。紫气没有实测黄经，用所在宿的起点
    /// 加授时历入宿度还原到黄道上。
    double wheel_longitude_deg = 0.0;
};

/// 星盘同一 TDB 瞬间按指定地方时间基准折算的四柱语义视图（只读对照，不改视觉）。
struct FourPillarsBasisViewModel {
    FourPillars pillars{};
    FourPillarsTimeBasis basis = FourPillarsTimeBasis::BeijingStandard;
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 由 TDB 儒略日、基准、经度（东经）与 IANA 时区名（仅 `LocalZoneCivil` 使用）
/// 构建四柱对照视图；失败带 `four pillars basis view` 前缀错误。见 ADR-0572。
[[nodiscard]] std::expected<FourPillarsBasisViewModel, std::string>
make_four_pillars_basis_view_model(
    double jd_tdb, FourPillarsTimeBasis basis,
    double longitude_deg = 120.0,
    std::string_view zone_name = "Asia/Shanghai",
    FourPillarsOptions options = {});

/// 天干通根与藏干透出视图（只读文本，不改视觉；固定 8 条：前 4 条四天干通根、后 4 条四地支藏干透出）。
struct StemRootsExposureViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 由四柱构建天干通根与藏干透出视图：调用 `four_pillars_roots_and_exposure`，输出三个正交
/// 通根事实（本干字根/本气同五行根/同五行根，含匹配藏干）与藏干透出（十神、本气标记、全四柱
/// 透出柱位），不含强弱打分或吉凶断语，条目内不含 `" · "`。失败前缀 `stem roots view`。
/// 见 ADR-0585。
[[nodiscard]] std::expected<StemRootsExposureViewModel, std::string>
make_stem_roots_exposure_view_model(const FourPillars& pillars);

/// 子平神煞视图选项（只读文本，不改视觉；与七政 99 神煞表区分）。
struct ZipingShenshaViewOptions {
    ZipingShenshaOptions shensha{};  ///< 起例规则与天乙/天德版本、三合系参考支选项
};

/// 子平神煞汇总视图（固定 16 条，条目内不含 `" · "`）。
struct ZipingShenshaViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 由四柱（通常取 `four_pillars_basis->pillars`）构建子平神煞视图：固定 16 条
/// （年干天乙、日干天乙、文昌、禄神、天德、月德、驿马、咸池、华盖、将星、劫煞、亡神、
/// 红鸾、天喜、孤辰、寡宿），每条列出目标干支与命中柱位，不含吉凶断语。
/// 失败前缀 `ziping shensha view`。见 ADR-0584。
[[nodiscard]] std::expected<ZipingShenshaViewModel, std::string>
make_ziping_shensha_view_model(const FourPillars& pillars,
                               const ZipingShenshaViewOptions& options = {});

/// 行星距角/相位与内行星大距视图选项（只读文本，不改视觉）。
struct PlanetaryPhaseViewOptions {
    ElongationMeasure measure = ElongationMeasure::LongitudeDifference;  ///< 大距极值口径
    double half_window_days = 120.0;  ///< 大距搜索半窗宽（天），默认盘时刻前后各 120 天
};

/// 行星距角/相位与大距视图。
struct PlanetaryPhaseViewModel {
    std::string summary;                          ///< 总体摘要
    std::vector<std::string> entries;             ///< 固定 9 条：九颗非太阳星体瞬时相位/距角/照亮/视径
    std::string entries_text;
    std::vector<std::string> elongation_events;   ///< 水星与金星窗口内大距事件（时间升序）
    std::string elongation_events_text;           ///< 大距条目以 ` · ` 连接
    std::string elongation_summary;               ///< 大距小计摘要
};

/// 构建行星距角/相位与大距视图：瞬时部分对月、水、金、火、木、土、天、海、冥依次调用
/// `planetary_phase_at`（固定 9 条）；大距部分在 `jd_tdb` 前后各 `half_window_days` 内分别搜索
/// 水星与金星大距并按时间合并排序。失败前缀 `planetary phase view`。见 ADR-0583。
[[nodiscard]] std::expected<PlanetaryPhaseViewModel, std::string>
make_planetary_phase_view_model(const EphemerisProvider& provider, double jd_tdb,
                                const PlanetaryPhaseViewOptions& options = {});

/// 行星合日/冲日与内行星上合/下合视图选项（只读文本，不改视觉）。
struct SunElongationViewOptions {
    Body body = Body::Mercury;                  ///< 搜索星体（除太阳外的九颗星体，默认水星）
    SunElongationFrame frame = SunElongationFrame::EclipticLongitude;  ///< 黄经或赤经口径
    double half_window_days = 90.0;             ///< 盘时刻前后各搜索天数，默认 ±90 天
};

/// 行星合冲事件视图（entries 为窗口内全部事件，按时间升序）。
struct SunElongationViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 构建行星合冲视图：以 `jd_tdb` 为中心前后各 `half_window_days` 天内调用
/// `find_sun_elongation_events`（时刻格式化为 UT1 文本），每条不含 `" · "`。
/// 失败前缀 `sun elongation view`。见 ADR-0582。
[[nodiscard]] std::expected<SunElongationViewModel, std::string>
make_sun_elongation_view_model(const EphemerisProvider& provider, double jd_tdb,
                               const SunElongationViewOptions& options = {});

/// 十干十二长生表与日主坐支十二运视图（只读文本，不改视觉）。
struct StemLongevityViewModel {
    LongLifeRule rule = LongLifeRule::YinYangSeparate;
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 构建十干十二长生视图：固定 11 条（前 10 条为十天干各自的关键五阶段地支：
/// `<干>：长生<X> 临官<Y> 帝旺<Z> 墓<W> 死<V>`，末条为日主坐年/月/日/时支四阶段），
/// 条目内不含列表连接符 `" · "`。失败前缀 `stem longevity view`。见 ADR-0580。
[[nodiscard]] std::expected<StemLongevityViewModel, std::string>
make_stem_longevity_view_model(
    const FourPillars& pillars,
    LongLifeRule rule = LongLifeRule::YinYangSeparate);

/// 宿曜经二十七宿本命宿与三九关系视图选项（只读文本，不改视觉）。
struct SuyaoViewOptions {
    /// 显式指定本命宿索引（0=角…26=轸）；无值时按 `birth_civil` 的农历生日自动计算。
    std::optional<int> natal_mansion;
};

/// 宿曜经本命宿与三九关系视图。
struct SuyaoViewModel {
    int natal_mansion = 0;                  ///< 本命宿索引 0..26
    std::string natal_mansion_name;         ///< 本命宿单字名
    int lunar_month = 1;                    ///< 农历月 1..12（供对照）
    int lunar_day = 1;                      ///< 农历日 1..30（供对照）
    int day_mansion = 0;                    ///< 该农历日值日宿索引
    SuyaoRelation day_relation = SuyaoRelation::Ming;  ///< 当日值日宿相对本命宿的三九关系
    std::string summary;
    std::vector<std::string> entries;       ///< 固定 11 条（命/业/胎/荣/衰/安/危/成/坏/友/亲）
    std::string entries_text;
};

/// 构建宿曜三九视图：由 `birth_civil` 求农历月日（默认据此定本命宿；若闰月且未显式指定
/// `options.natal_mansion` 则返回带 `suyao view` 前缀的错误），固定输出 11 条各关系类别
/// 对应的星宿列表，条目内不含 `" · "`。见 ADR-0581。
[[nodiscard]] std::expected<SuyaoViewModel, std::string>
make_suyao_view_model(const CivilDateTime& birth_civil,
                      const SuyaoViewOptions& options = {});

/// 四柱纳音与柱间干支合冲害刑关系视图（只读文本，不改视觉）。
struct GanZhiRelationsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 由四柱结构构建干支关系视图：固定 10 条（前 4 条为四柱干支纳音专名，后 6 条为
/// 四柱地支两两组合 C(4,2)=6 的六合/六冲/六害/相刑/同三合/同三会关系标签）；
/// 所有条目内部均不含列表连接符 `" · "`。失败前缀 `ganzhi relations view`。
/// 见 ADR-0578。
[[nodiscard]] std::expected<GanZhiRelationsViewModel, std::string>
make_ganzhi_relations_view_model(const FourPillars& pillars);

/// 四柱十神与十二地支藏干十神语义视图（只读文本，不改视觉）。
struct TenGodsViewModel {
    HeavenlyStem day_master = HeavenlyStem::Jia;
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 由四柱结构构建十神视图：前 4 条为年/月/日/时天干十神（日干位标“日主”），
/// 次 4 条为四柱地支本气藏干与十神，后 12 条为子至亥十二地支藏干及对应日主十神
/// （固定 20 条）。失败前缀 `ten gods view`。见 ADR-0577。
[[nodiscard]] std::expected<TenGodsViewModel, std::string>
make_ten_gods_view_model(const FourPillars& pillars);

/// 地面完整观测位置（视差 + 周日光行差 + 可选折射）十曜视图（只读对照，不改地心盘与视觉）。
struct ObservedPositionsViewModel {
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 构建十曜地面完整观测位置视图：条目含地面视高度、方位角与最终视黄经偏移；
/// 失败前缀 `observed view`。见 ADR-0576。
[[nodiscard]] std::expected<ObservedPositionsViewModel, std::string>
make_observed_positions_view_model(
    const EphemerisProvider& provider, double jd_tdb, double latitude_deg,
    double longitude_deg, double elevation_m = 0.0,
    const ObservedPositionOptions& options = {});

/// 地面测站 Topocentric 十曜视位置与视差偏移视图（只读语义文本，不改本命盘与视觉）。
struct TopocentricPositionsViewModel {
    double elevation_m = 0.0;
    double max_longitude_shift_deg = 0.0;
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 由 provider 与测站经纬度（度，东经正）及海拔高程（米）构建十曜地面视位置对照视图。
/// 条目（10 条）为 `<中文星名> 地面 <黄经>° 偏移 <带符号黄经差>° 最大视差角 <角秒>"`；
/// 摘要含十曜中绝对黄经偏移最大者。失败前缀 `topocentric view`。见 ADR-0575。
[[nodiscard]] std::expected<TopocentricPositionsViewModel, std::string>
make_topocentric_positions_view_model(
    const EphemerisProvider& provider, double jd_tdb, double latitude_deg,
    double longitude_deg, double elevation_m = 0.0);

/// 八字大运起运与序列视图选项（与七政大限是不同体系）。
struct DayunViewOptions {
    FourPillarsTimeBasis pillar_basis = FourPillarsTimeBasis::BeijingStandard;
    double longitude_deg = 120.0;
    std::string pillar_zone_name = "Asia/Shanghai";
    FourPillarsOptions four_pillars{};
    DaYunGender gender = DaYunGender::Male;
    double year_days = 365.2422;
    std::size_t step_count = 8;
    std::string display_zone_name = "Asia/Shanghai";
};

/// 八字大运语义视图（只读文本，不改视觉）。
struct DayunViewModel {
    DaYunGender gender = DaYunGender::Male;
    DaYunDirection direction = DaYunDirection::Forward;
    Pillar month_pillar{};
    double folded_years = 0.0;
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 按四柱时间基准求当前 `jd_tdb` 的年干与月柱，再求八字大运并格式化视图。
/// 交运参考日期按 `year_days` 线性比例映射到 TDB 后转为 `display_zone_name`
/// 的当地日期（若超出民用年份范围则该条仅显示折算起运岁）。失败前缀
/// `dayun view`。见 ADR-0574。
[[nodiscard]] std::expected<DayunViewModel, std::string>
make_dayun_view_model(const EphemerisProvider& provider, double jd_tdb,
                      const DayunViewOptions& options = {});

/// 二十四节气精确时刻表语义视图（星历视黄经驱动，只读文本不改视觉）。
struct SolarTermsViewModel {
    int year = 0;
    std::string zone_name;
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 由星历 provider 与当前 TDB 时刻构建 `zone_name`（IANA 时区名，默认
/// `Asia/Shanghai`）本地年份的 24 节气表与当前上一节/下一节摘要。
/// 条目为 `<名称> YYYY-MM-DD HH:MM:SS <节|中气>`（共 24 条）；错误前缀
/// `solar terms view`。见 ADR-0573。
[[nodiscard]] std::expected<SolarTermsViewModel, std::string>
make_solar_terms_view_model(const EphemerisProvider& provider,
                            double jd_tdb,
                            std::string_view zone_name = "Asia/Shanghai");

/// 默认 IANA 时区对照列表（常用公开时区名）。
[[nodiscard]] std::vector<std::string>
default_time_zone_astro_names();

/// IANA 时区本命时刻对照视图（纯语义文本，不改视觉）。
struct TimeZoneAstroViewModel {
    std::vector<std::string> zone_names;
    std::string summary;
    std::vector<std::string> entries;
    std::string entries_text;
};

/// 由 TDB 儒略日与 IANA 时区名称列表构建各时区本地民用时对照视图。
/// `zone_names` 必须非空；每个名称独立经 `IanaTimeZone::load_named` 与
/// `iana_astro_time_from_tdb` 换算，任一失败整体返回错误（前缀
/// `time zone astro view`），不静默跳过。见 ADR-0571。
[[nodiscard]] std::expected<TimeZoneAstroViewModel, std::string>
make_time_zone_astro_view_model(
    double jd_tdb, const std::vector<std::string>& zone_names,
    const qizheng::IanaZonePathOptions& path_options = {});

/// 应用首版的纯视图数据。不依赖 libliui，可在无窗口环境中测试。
struct ChartViewModel {
    explicit ChartViewModel(Chart chart_value)
        : chart(std::move(chart_value)) {}

    Chart chart;
    std::array<double, kEarthlyBranchCount> palace_start_longitudes_deg{};
    std::array<double, kMansionCount> mansion_start_longitudes_deg{};
    /// 现代 360° 宿度（星历层、标准今距星）的 28 宿起点；计算失败时全 0
    /// 且 `modern_mansions_available` 为 false。当前盘面仍按授时历宿度绘制。
    std::array<double, kMansionCount> modern_mansion_start_longitudes_deg{};
    /// 现代 360° 宿度是否成功计算（星历/地球定向失败时为 false）。
    bool modern_mansions_available = false;
    /// 十一曜现代 360° 宿度文本（宿名 + 360 度制入宿度，两位小数，如
    /// “角 1.23”）；紫气无实测黄经或计算失败时为空。
    std::array<std::string, kChartBodyCount> modern_mansion_degrees{};
    std::array<BodyRow, kChartBodyCount> rows{};
    std::string title = "七政四余";
    std::string subtitle;
    std::string footer;
    std::string life_palace;
    std::string life_degree;
    std::string self_palace;
    std::string self_degree;
    /// 大限起岁，格式如“起限 15 岁”。
    std::string limit_age;
    /// 卦气摘要，格式如“昼生 · 乾·亥 → 日宫卯 → 逆8步 → 壬 → 禄亥”。
    std::string guaqi;
    /// 当前流年虚岁；未选择时为空。
    std::optional<int> flow_age;
    /// 当前流年年柱（如“戊寅”）；仅在 `flow_age` 存在时非空。
    std::string flow_year;
    /// 当前流年虚岁所在的大限宫名（如“相貌”）；仅在 `flow_age` 存在时非空。
    std::string flow_limit_house;
    /// 当前流年虚岁的童限宫（如“童限 戌”）；仅在 `flow_age` 存在且
    /// 虚岁不超过童限止岁时非空。
    std::string flow_child_limit;
    /// 当前流年虚岁的小限宫（如“小限 午”）；仅在 `flow_age` 存在时非空。
    std::string flow_small_limit;
    /// 当前流年虚岁等于当前虚岁时，按当前农历月与出生农历月求得的
    /// 月限宫（如“月限 午”）；其他虚岁或无法换算时为空。
    std::string flow_month_limit;
    /// 当前流年虚岁的飞限宫（如“飞限 酉”或“飞限 酉、戌 各半年”）；
    /// 仅在 `flow_age` 存在且落在飞限区间内时非空。
    std::string flow_fly_limit;
    /// 流年十二神煞，按宫支索引；仅在 `flow_age` 存在时非空。
    std::array<std::string, kEarthlyBranchCount> flow_shensha_labels{};
    /// 流年驾后七神煞（红鸾、天喜、血刃、浮沉、解神、天哭、披头），
    /// 按宫支归组；仅在 `flow_age` 存在时非空。
    std::array<std::vector<std::string>, kEarthlyBranchCount>
        flow_after_shensha_labels{};
    /// 流年补全年支神煞，按宫支归组；仅在 `flow_age` 存在时非空。
    /// 19 个代表补足 GoodStar 年支表的 36 个落宫类（现有驾前/驾后 19 个
    /// 标签覆盖其中 17 类，血刃/浮沉/解神同类）。
    std::array<std::vector<std::string>, kEarthlyBranchCount>
        flow_extra_shensha_labels{};
    /// 流年补入的年干/甲子索引六项（天厨、禄勋、羊刃、游奕、擎天、天乙），
    /// 按宫支归组；仅在 `flow_age` 存在时非空。
    std::array<std::vector<std::string>, kEarthlyBranchCount>
        flow_aux_shensha_labels{};
    /// 与流年神煞环实际绘制顺序（驾前、驾后、补全年支、年干/甲子）
    /// 对齐的点击提示文本，按宫支归组并在组间按名称去重。
    std::array<std::vector<std::string>, kEarthlyBranchCount>
        flow_shensha_tips{};
    /// 大限各宫起岁（虚岁，已格式化，如“1”“81.5”），按 House 枚举顺序。
    std::array<std::string, kHouseCount> limit_start_ages{};
    /// 星盘时刻的 UT1 民用年份；用于把大限虚岁换算为公历年份。
    /// 时刻无法换算为 1..3000 民用日历时为空。
    std::optional<int> birth_year;
    /// 星盘时刻的 UT1 民用日期时间，格式如“2025-11-21 00:00:00”；
    /// 无法换算民用日期时为空。用于中心提示的时间依据。
    std::string birth_civil_text;
    /// 按星盘 UT1 民用日期换算的农历日期，如“农历乙巳年十月初二”；
    /// 无法换算时为空。
    std::string birth_lunar_text;
    /// 运行时的本机本地日期，格式如“2026-12-26”；用于左栏“今日”行。
    /// 未提供当前本地日期时为空；不改变出生日期或流年虚岁。
    std::string current_date_text;
    /// 当前本地日期对应的农历文本，如“农历丙午年十一月十八”；
    /// 未提供当前日期或转换失败时为空。
    std::string current_lunar_text;
    /// 按当前本地日期由四柱求得的年柱，如“丙午”；年柱以立春为界，
    /// 可能与农历年不同。未提供当前日期或四柱计算失败时为空。
    std::string current_year_pillar;
    /// 当前本地日期对应的农历月日文本，如“十一月十八”（不含“农历”与
    /// 年）；未提供当前日期或转换失败时为空。
    std::string current_lunar_month_day_text;
    /// 运行时当前虚岁（当前本地年份 − 星盘 UT1 出生年份 + 1）；
    /// 当前日期或出生年份缺失、或结果小于 1 时为空。
    std::optional<int> current_age;
    /// 当前虚岁的童限、小限、月限、飞限文本；与已选流年虚岁独立，
    /// 各项无法计算时为空。
    std::string current_child_limit;
    std::string current_small_limit;
    std::string current_month_limit;
    std::string current_fly_limit;
    /// 活动年柱的六十甲子序号（甲子为 0）；用于按虚岁推进年格年柱。
    std::optional<int> rule_year_cycle;
    /// 规则输入摘要，格式如“显式 甲子年 · 寅月 · 戌时”或“四柱 …”。
    std::string rule_subtitle;
    /// 当前四柱是否由“四柱用时”驱动；页面据此标注被暂停的快捷键。
    bool four_pillars_active = false;
    /// 十八个年干化曜。
    std::array<RuleRow, kHuayaoRowCount> huayao_rows{};
    /// 科甲、寿元、禄元、马元。
    std::array<RuleRow, kHuayaoRuleCount> huayao_rules{};
    /// 其余二十四张化曜表，顺序与 GoodStar 数据一致；字段已格式化。
    std::array<RuleRow, kHuayaoTableCount> huayao_tables{};
    /// 空亡、孤虚、四煞。
    std::array<RuleRow, kRuleShenshaRuleCount> shensha_rules{};
    /// 全部 99 张神煞表的格式化表值；长名/干卦表保留落宫。
    std::array<RuleRow, kRuleShenshaTableCount> shensha_tables{};
    /// 盘圈神煞环标签，按十二宫支归组：每宫先列该支十二长生阶段，
    /// 再列 99 张表中落于该支的表名，最后列空亡/孤虚标记；同一神煞落
    /// 两宫时在两个分支各出现一次，同一分支内按上述顺序保留。
    std::array<std::vector<std::string>, kEarthlyBranchCount>
        shensha_ring_labels{};
    /// 与 `shensha_ring_labels` 对齐的点击提示文本。
    std::array<std::vector<std::string>, kEarthlyBranchCount>
        shensha_ring_tips{};
    /// 十二长生两行（每行 6 支，按子至亥顺序），如“子死 丑墓 …”。
    std::array<std::string, 2> shensha_long_life{};
    /// 隔角八支，如“未 申 戌 亥 丑 寅 辰 巳”。
    std::string shensha_ge_jiao;
    /// 干神起止宿度三行（每行 4 项），每项为“干神 + 起宿度 → 止宿度”。
    std::array<std::string, 3> shensha_stem_ranges{};
    /// 命中的首批星格名（按规则表顺序）；未命中时为空。
    std::vector<std::string> star_pattern_names;
    /// 与 `star_pattern_names` 对齐的吉/忌/未分分类。
    std::vector<StarPatternNature> star_pattern_natures;
    /// 与 `star_pattern_names` 对齐的规则摘要（当前实现的判定条件）。
    std::vector<std::string> star_pattern_rules;
    /// 左栏星格块的分组摘要（吉/忌/未分）；无命中时仅第一行有文本。
    /// 最多八行，超出容量的名称截断并以“…”结尾。
    std::array<std::string, 8> star_pattern_lines{};
    /// 命宫与身宫宫度摘要（`life_self_summary`），如
    /// `命宫 子 · 宫主 土 · 度主 木 · 身宫 午 · 宫主 火 · 度主 日`；
    /// 计算失败时为空（不回退影响排盘）。
    std::string life_self_summary;
    /// 命宫、身宫两条完整文本（命宫、身宫各一条），如
    /// `命宫 子 阳 宫主 土 度主 木 角 1.23 古度`；计算失败时为空。
    std::array<std::string, 2> life_self_lines{};
    /// 两条 `life_self_lines` 以 ` · ` 连接；计算失败时为空。
    std::string life_self_text;
    /// 命宫五行与恩用仇难摘要，如
    /// `命宫 申 水 · 恩 金 · 用 木、炁 · 仇 火、罗 · 难 土、计`；
    /// 午/未命宫分别记作 `太阳`/`太阴`；计算失败时为空。
    std::string wuxing_summary;
    /// 恩、用、仇、难四条完整文本（按 `WuXingRelation` 顺序，星曜按
    /// `ChartBody` 顺序以 `、` 连接，如 `恩 金`）；计算失败时为空。
    std::array<std::string, 4> wuxing_relations{};
    /// 四条 `wuxing_relations` 以 ` · ` 连接；计算失败时为空。
    std::string wuxing_text;
    /// 十二宫主落宫摘要（如 `十二宫主 · 命主木入官禄`）；计算失败时为空。
    std::string house_lords_summary;
    /// 十二条 `<宫名> <宫支> 主<星字> 入<落宫名>` 文本；计算失败时为空。
    std::array<std::string, 12> house_lords_lines{};
    /// 十二条 `house_lords_lines` 以 ` · ` 连接；计算失败时为空。
    std::string house_lords_text;
    /// 赤道宿度摘要（`古赤道宿度 · 28 宿 · 满周 365.2575 古度`）。
    std::string equatorial_mansions_summary;
    /// 28 条 `<宿名> 赤道 <古度> 古度 / <360°制>°` 文本；失败为空。
    std::vector<std::string> equatorial_mansions_lines;
    std::string equatorial_mansions_text;
    /// 升殿摘要，如 `升殿 2 曜`；无升殿为 `无升殿`；计算失败时为空。
    std::string dian_summary;
    /// 升殿条目（星曜单字名、空格、宿名，如 `金 亢`），按
    /// `ChartBody` 顺序；无升殿或计算失败时为空。
    std::vector<std::string> dian_bodies;
    /// `dian_bodies` 以 ` · ` 连接；无升殿或计算失败时为空。
    std::string dian_text;
    /// 四柱历法层桥接的神煞摘要；仅当四柱用时启用且桥接成功时非空。
    std::string pillars_shensha_summary;
    /// 6 条四柱神煞桥接文本（桥接输入、空亡孤虚、四煞、隔角、十二长生
    /// 两行）；未启用四柱用时或桥接失败时为空。
    std::vector<std::string> pillars_shensha_lines;
    /// `pillars_shensha_lines` 以 ` · ` 连接；未启用或失败时为空。
    std::string pillars_shensha_text;
    /// 四柱历法层桥接的化曜摘要（命宫支取命盘 `life.palace`）；仅当四柱
    /// 用时启用且桥接成功时非空。
    std::string pillars_huayao_summary;
    /// 5 条四柱化曜桥接文本（桥接输入与科甲、寿元、禄元、马元四规则）；
    /// 未启用四柱用时或桥接失败时为空。
    std::vector<std::string> pillars_huayao_lines;
    /// `pillars_huayao_lines` 以 ` · ` 连接；未启用或失败时为空。
    std::optional<TimeZoneAstroViewModel> time_zone_astro;
    std::optional<FourPillarsBasisViewModel> four_pillars_basis;
    std::optional<SolarTermsViewModel> solar_terms;
    std::optional<DayunViewModel> dayun;
    std::optional<TopocentricPositionsViewModel> topocentric_positions;
    std::optional<ObservedPositionsViewModel> observed_positions;
    std::optional<TenGodsViewModel> ten_gods;
    std::optional<GanZhiRelationsViewModel> ganzhi_relations;
    std::optional<StemLongevityViewModel> stem_longevity;
    std::optional<SuyaoViewModel> suyao;
    std::optional<SunElongationViewModel> sun_elongation;
    std::optional<PlanetaryPhaseViewModel> planet_disk_phase;
    std::optional<ZipingShenshaViewModel> ziping_shensha;
    std::optional<StemRootsExposureViewModel> stem_roots_exposure;
    std::string pillars_huayao_text;
};

/// 从星历 provider、排盘请求与年柱/月支生成视图数据。
///
/// 除命盘外，还计算十八个年干化曜、其余二十四张化曜表、化曜四规则，
/// 以及空亡/孤虚/四煞与全部 99 张神煞表；卦气按 `day_birth` 取命盘中的
/// 太阳或太阴宫支；流年虚岁按 `flow_age` 校验并推流年年柱。命宫支取自
/// 命盘，时支取自排盘请求。
[[nodiscard]] std::expected<ChartViewModel, std::string>
make_chart_view_model(const EphemerisProvider& provider,
                      const ChartRequest& request,
                      const RuleInput& rule_input,
                      bool day_birth = true,
                      std::optional<int> flow_age = std::nullopt,
                      std::optional<qizheng::CivilDateTime> now_local =
                          std::nullopt);

/// 用四柱历法层结果填充 `view` 的四柱神煞/化曜桥接字段。
///
/// 神煞走领域 `shensha_input` + `shensha`；化曜命宫支取 `view.chart.life.palace`，
/// 走领域 `huayao_input` + `huayao`。`pillars` 为空或桥接失败时清空这六个字段，
/// 不改动 `view` 的其他字段（特别是既有按活动规则填充的神煞/化曜面板字段）。
void fill_pillars_bridge_fields(
    ChartViewModel& view,
    const std::optional<qizheng::FourPillars>& pillars);

/// 七政左栏“今日”行：如“今日 2026-12-26 · 农历丙午年十一月十八”。
/// 当前公历日期或农历日期缺失时按可用部分拼接；两者都为空时为空。
[[nodiscard]] std::string current_date_line(const ChartViewModel& view);

/// 当前虚岁的限文本：按“童限、小限、月限、飞限”顺序以“ · ”连接；
/// 缺项省略，全部为空时为空。与已选流年虚岁的 `flow_*` 字段独立。
[[nodiscard]] std::string current_limits_line(const ChartViewModel& view);

/// 某虚岁年的飞限宫文本，如“飞限 酉”或“飞限 酉、戌 各半年”；
/// 年龄不在大限区间或无法计算时为空。
[[nodiscard]] std::string fly_limit_text(const ChartViewModel& view,
                                         int age);

/// 某虚岁年的童限宫文本，如“童限 戌”；虚岁不在童限范围内或无法计算
/// 时为空。
[[nodiscard]] std::string child_limit_text(const ChartViewModel& view,
                                           int age);

/// 按年干、昼夜与日月宫支计算并格式化卦气摘要。
[[nodiscard]] std::expected<std::string, std::string>
guaqi_text(HeavenlyStem year_stem, bool day_birth,
           EarthlyBranch sun_palace, EarthlyBranch moon_palace);

/// 把完整四柱格式化为页头的“四柱 …”规则摘要。
[[nodiscard]] std::string
four_pillars_subtitle(const qizheng::FourPillars& pillars);

}  // namespace qizheng::app
