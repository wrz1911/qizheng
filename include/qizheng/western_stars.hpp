#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "qizheng/ephemeris.hpp"
#include "qizheng/planetary_hours.hpp"
#include "qizheng/western.hpp"

namespace qizheng::western {

/// 本头文件的函数实现均属于 `qizheng_ephemeris`；仅链接 `Qizheng::Core`
/// 时不可用。星表数据本身不需要星历，但位置与接触函数需要天文归约。

/// 本库采用的固定恒星（BSC5 子集，按英文名排序）。
enum class FixedStar : std::uint8_t {
    Achernar,
    Acubens,
    Adhara,
    Alcyone,
    Aldebaran,
    Algenib,
    Algol,
    Alhena,
    Alioth,
    Alkaid,
    Alphard,
    Alpheratz,
    Altair,
    Aludra,
    Antares,
    Arcturus,
    Bellatrix,
    Betelgeuse,
    Canopus,
    Capella,
    Caph,
    Deneb,
    DenebAlgedi,
    DenebKaitos,
    Denebola,
    Dubhe,
    Elnath,
    Fomalhaut,
    Gomeisa,
    Hamal,
    KausAustralis,
    Kochab,
    Megrez,
    Menkar,
    Merak,
    Mirach,
    Mirfak,
    Mirzam,
    Nashira,
    Nunki,
    Phecda,
    Polaris,
    Pollux,
    Procyon,
    Regulus,
    Rigel,
    Sadalmelik,
    Sadalsuud,
    Saiph,
    Scheat,
    Schedar,
    Shaula,
    Sheratan,
    Sirius,
    Spica,
    Vega,
    Vindemiatrix,
    Wezen,
    Zosma,
    Zubeneschamali,
    Count,
};

/// 固定恒星数量（不含枚举哨兵 `Count`）。
inline constexpr std::size_t kFixedStarCount =
    static_cast<std::size_t>(FixedStar::Count);

/// 一颗固定恒星的星表记录。
///
/// `ra_j2000_deg`/`dec_j2000_deg` 为 BSC5 的 J2000 赤道坐标（度）；
/// `pm_ra_arcsec_per_year` 与 `pm_dec_arcsec_per_year` 为角秒/年的自行
/// （RA 分量采用已包含 cos δ 的 μα*）；`designation` 为去掉 Flamsteed
/// 前缀后的 BSC5 Bayer 缩写（如 `Alp Leo`）。`hr_number` 为 Yale
/// Bright Star Catalogue 的 HR 编号。
struct FixedStarDefinition {
    FixedStar star = FixedStar::Sirius;
    std::string_view name;
    std::string_view designation;
    std::uint16_t hr_number = 0;
    double ra_j2000_deg = 0.0;
    double dec_j2000_deg = 0.0;
    double pm_ra_arcsec_per_year = 0.0;
    double pm_dec_arcsec_per_year = 0.0;
    double visual_magnitude = 0.0;
};

/// 固定恒星目录（60 项，顺序与 `FixedStar` 枚举一致）。
///
/// 数据来自公开的 Yale Bright Star Catalogue, 5th Revised Ed.（BSC5）；
/// 只含 J2000 坐标、自行与视星等，不含星历计算。未知枚举值不在此目录。
[[nodiscard]] std::span<const FixedStarDefinition>
fixed_star_catalog() noexcept;

/// 恒星英文常用名；未知枚举值为空。
[[nodiscard]] std::string_view fixed_star_name(FixedStar star) noexcept;

/// 恒星 BSC5 Bayer 缩写；未知枚举值为空。
[[nodiscard]] std::string_view
fixed_star_designation(FixedStar star) noexcept;

/// 固定恒星在目标时刻的视位置。
///
/// `right_ascension_deg`/`declination_deg` 为日期真赤道/真春分点坐标；
/// `ecliptic_longitude_deg`/`ecliptic_latitude_deg` 为日期真黄道/真春分点
/// 坐标（热带黄道口径）。两者均含周年光行差与岁差/章动。
struct FixedStarPosition {
    FixedStar star = FixedStar::Sirius;
    double right_ascension_deg = 0.0;
    double declination_deg = 0.0;
    double ecliptic_longitude_deg = 0.0;
    double ecliptic_latitude_deg = 0.0;
};

/// 固定恒星视位置选项。
struct FixedStarPositionOptions {
    /// 是否计入太阳引力偏折（默认开启）。关闭后与旧口径（不含偏折）一致。
    bool solar_deflection = true;
};

/// 由 provider 求固定恒星在 `jd_tdb` 的视位置。
///
/// 从 BSC5 的 J2000 位置出发，按线性自行运动到目标时刻，先按无穷远源
/// 口径应用太阳引力偏折（与行星视位置同一紧凑公式，取源方向作为太阳
/// 到源的方向），再应用周年光行差（使用 provider 的地球速度与日地
/// 距离）、IAU 2006 岁差与 IAU 2000B 章动，换算到日期真赤道/真黄道。
/// 偏折可由 `options.solar_deflection` 关闭；恒星视为无穷远，不做光行
/// 时或周年视差（目录无距离/视差数据），自行运动为线性，不含径向速度
/// 引起的透视加速。`star` 非法、`jd_tdb` 非有限、provider 状态失败或
/// 方向退化时返回错误。需要 `Qizheng::Ephemeris`；只链接
/// `Qizheng::Core` 时不可用。
[[nodiscard]] std::expected<FixedStarPosition, std::string>
fixed_star_position(const EphemerisProvider& provider,
                    FixedStar star, double jd_tdb,
                    const FixedStarPositionOptions& options = {});

/// 角宿一（Spica）定义的动态 ayanamsa：`normalize(Spica 视黄经 − 180°)`。
///
/// 以本库固定恒星表中的 Spica 在 `jd_tdb` 的视黄经（含自行、太阳引力
/// 偏折、周年光行差、岁差与章动）减去 180°，使 Spica 的恒星黄经恒为
/// 180°（天秤 0°）。要求 `jd_tdb` 有限且 `fixed_star_position` 成功；
/// 错误带 `spica ayanamsa` 上下文。不调用 `ChartOptions::sidereal`、
/// 不修改 `Chart`。
[[nodiscard]] std::expected<double, std::string>
spica_ayanamsa_deg(const EphemerisProvider& provider,
                   double jd_tdb);

/// 真 Citra（True Citra）动态 ayanamsa：Spica 视黄经恒为 180°（天秤 0°）。
///
/// 等价于 `spica_ayanamsa_deg`，即 `normalize(Spica 视黄经 − 180°)`，作为
/// Swiss Ephemeris `True Citra` 命名口径的显式入口。要求 `jd_tdb` 有限且
/// `fixed_star_position` 成功；错误带 `true citra ayanamsa` 上下文；
/// 不修改 `Chart`。
[[nodiscard]] std::expected<double, std::string>
true_citra_ayanamsa_deg(const EphemerisProvider& provider,
                        double jd_tdb);

/// 真 Mula（True Mula，K. Chandra Hari）动态 ayanamsa：Shaula（λ Sco）
/// 视黄经恒为 240°（射手 0°）。
///
/// 即 `normalize(Shaula 视黄经 − 240°)`，与
/// `star_ayanamsa_deg(provider, FixedStar::Shaula, 240.0, jd_tdb)` 等价；
/// 随 Shaula 的自行与视位置逐日变化。要求 `jd_tdb` 有限且
/// `fixed_star_position` 成功；错误带 `true mula ayanamsa` 上下文；
/// 不修改 `Chart`。
[[nodiscard]] std::expected<double, std::string>
true_mula_ayanamsa_deg(const EphemerisProvider& provider,
                       double jd_tdb);

/// 真 Revati（True Revati）动态 ayanamsa：ζ Psc 视黄经恒为 359°50′
/// （双鱼 29°50′）。
///
/// 即 `normalize(ζ Psc 视黄经 − 359°50′)`；ζ Psc 使用本库内部 BSC5 记录
/// （HR 361：01h13m43.9s +07°34′31″，自行 +0.144/−0.056 角秒/年），不
/// 加入公开的 60 颗固定恒星目录；视黄经由自行、太阳引力偏折、周年光行差、
/// 岁差与章动给出。要求 `jd_tdb` 有限且星位成功；错误带
/// `true revati ayanamsa` 上下文；不修改 `Chart`。
[[nodiscard]] std::expected<double, std::string>
true_revati_ayanamsa_deg(const EphemerisProvider& provider,
                         double jd_tdb);

/// 真 Pushya（True Pushya，PVRN Rao）动态 ayanamsa：δ Cnc 视黄经恒为
/// 106°（巨蟹 16°）。
///
/// 即 `normalize(δ Cnc 视黄经 − 106°)`；δ Cnc 使用本库内部 BSC5 记录
/// （HR 3461：08h44m41.1s +18°09′15″，自行 −0.018/−0.228 角秒/年），不
/// 加入公开的 60 颗固定恒星目录。要求 `jd_tdb` 有限且星位成功；错误带
/// `true pushya ayanamsa` 上下文；不修改 `Chart`。
[[nodiscard]] std::expected<double, std::string>
true_pushya_ayanamsa_deg(const EphemerisProvider& provider,
                         double jd_tdb);

/// 银心体系（Swiss Ephemeris 公开文档 17/40/30/36）：Sgr A* 在 `jd_tdb` 的
/// 日期视位置（自行按 0 处理）与四个命名口径。
///
/// `galactic_center_0_sagittarius_ayanamsa_deg`：`normalize(λ_SgrA* − 240°)`
/// （银心在射手 0°）；`galactic_center_0_capricorn_ayanamsa_deg`：
/// `normalize(λ_SgrA* − 270°)`（Cochrane，银心在摩羯 0°）；
/// `galactic_center_gil_brand_ayanamsa_deg`：`normalize(λ_SgrA* −
/// (210° + 90° × 0.3819660113))`（Gil Brand，天蝎 0° 与水瓶 0° 间黄金分割
/// 点）；`dhruva_galactic_center_ayanamsa_deg`：先沿日期真赤道时圈把银心
/// 投影到黄道（`polar_longitude_deg`），再 `normalize(投影 − 246.6667°)`
/// （Wilhelm，Dhruva/Mula 中段 = 射手 6°40′）。Sgr A* 使用公开 ICRS 坐标
/// （RA 266.4168371°、Dec −29.0078106°）与 0 自行，视位置链含自行、太阳
/// 引力偏折、周年光行差、岁差与章动；要求 `jd_tdb` 有限且星位成功，错误
/// 带 `galactic center ayanamsa` 上下文；不修改 `Chart`、`AyanamsaSystem`。
[[nodiscard]] std::expected<double, std::string>
galactic_center_0_sagittarius_ayanamsa_deg(
    const EphemerisProvider& provider, double jd_tdb);
[[nodiscard]] std::expected<double, std::string>
galactic_center_0_capricorn_ayanamsa_deg(
    const EphemerisProvider& provider, double jd_tdb);
[[nodiscard]] std::expected<double, std::string>
galactic_center_gil_brand_ayanamsa_deg(
    const EphemerisProvider& provider, double jd_tdb);
[[nodiscard]] std::expected<double, std::string>
dhruva_galactic_center_ayanamsa_deg(
    const EphemerisProvider& provider, double jd_tdb);

/// 真 Sheoran（True Sheoran，Sunil Sheoran, "The Science of Time and
/// Timeline of World History", 2017）动态 ayanamsa：δ Cnc 视黄经恒为
/// 103.49264221625°。
///
/// 即 `normalize(δ Cnc 视黄经 − 103.49264221625°)`；δ Cnc 使用与
/// `true_pushya_ayanamsa_deg` 相同的内部 BSC5 记录（HR 3461），不进入
/// 公开的 60 颗固定恒星目录；视位置链含自行、太阳引力偏折、周年光行差、
/// 岁差与章动。要求 `jd_tdb` 有限且星位成功；错误带
/// `true sheoran ayanamsa` 上下文；不修改 `Chart`、`AyanamsaSystem`。
[[nodiscard]] std::expected<double, std::string>
true_sheoran_ayanamsa_deg(const EphemerisProvider& provider,
                          double jd_tdb);

/// 命名动态 ayanamsa 体系（Swiss Ephemeris 公开表 27/28/29/35/39/17/40/
/// 30/36/31/32/33）：五个真星口径（True Citra/Revati/Pushya/Mula/
/// Sheoran）、四个银心口径（0 Sag/0 Cap/Gil Brand/Dhruva）与三个银道面
/// 口径（IAU 1958/2010 银极、mid-Mula）。每个值对应上方同名独立函数。
enum class NamedDynamicAyanamsa : std::uint8_t {
    TrueCitra,
    TrueRevati,
    TruePushya,
    TrueMula,
    TrueSheoran,
    GalacticCenter0Sagittarius,
    GalacticCenter0Capricorn,
    GalacticCenterGilBrand,
    DhruvaGalacticCenter,
    GalacticEquatorIAU1958,
    GalacticEquator,
    GalacticEquatorMula,
};

/// 命名动态 ayanamsa 名称："True Citra"、"True Revati"、
/// "True Pushya (PVRN Rao)"、"True Mula (Chandra Hari)"、"Vedic/Sheoran"、
/// "Galactic Center 0 Sagittarius"、"Galactic Center 0 Capricorn"、
/// "Galactic Center (Gil Brand)"、"Dhruva Galactic Center (Wilhelm)"、
/// "Galactic Equator (IAU 1958)"、"Galactic Equator"、"Galactic Equator
/// mid-Mula"；未知枚举值为空。
[[nodiscard]] std::string_view
named_dynamic_ayanamsa_name(NamedDynamicAyanamsa ayanamsa) noexcept;

/// 按命名动态 ayanamsa 体系求目标时刻的 ayanamsa（度，归一到 [0,360)）。
///
/// 转发到对应独立函数的实现（错误上下文保持该函数的上下文，如
/// `true citra ayanamsa`、`galactic center ayanamsa`、`galactic equator
/// ayanamsa`）；未知枚举值返回 `named dynamic ayanamsa: invalid
/// ayanamsa`；不修改 `Chart`。
[[nodiscard]] std::expected<double, std::string>
named_dynamic_ayanamsa_deg(const EphemerisProvider& provider,
                           NamedDynamicAyanamsa ayanamsa,
                           double jd_tdb);

/// 由命名动态 ayanamsa 得到的恒星黄道盘。
///
/// `chart` 的十曜视黄经/星座/度数/视黄经速度/逆行、上升/中天与十二宫
/// 宫头已按 `normalize(longitude − ayanamsa)` 换算；`ayanamsa_deg` 为
/// `chart.request.jd_tdb` 处的值，`ayanamsa_speed_deg_per_day` 为 TDB ±0.5
/// 天中心差分速率；`request.options.sidereal` 保持关闭（不写入
/// `ChartOptions::sidereal`），黄纬、落宫、`Chart::orientation` 与
/// `Chart::aspects` 不变。输入已标记恒星黄道时返回错误；错误带
/// `named dynamic sidereal chart` 上下文；不修改传入 `Chart`。
struct NamedDynamicSiderealChart {
    Chart chart;
    NamedDynamicAyanamsa ayanamsa = NamedDynamicAyanamsa::TrueCitra;
    double ayanamsa_deg = 0.0;
    double ayanamsa_speed_deg_per_day = 0.0;
};

/// 以命名动态 ayanamsa 将热带 `Chart` 转换为恒星黄道盘。
[[nodiscard]] std::expected<NamedDynamicSiderealChart, std::string>
named_dynamic_sidereal_chart(const EphemerisProvider& provider,
                             const Chart& chart,
                             NamedDynamicAyanamsa ayanamsa);

/// 银道面口径（Swiss Ephemeris 公开文档 31/32/33）：以银极方向与黄道
/// 交点定义动态 ayanamsa，仅需 TT 儒略日（不调用星历）。
///
/// 银极方向只做 ICRS→日期真赤道（岁差、章动与框架偏差），不含周年光行差
/// 与太阳引力偏折。`galactic_equator_iau1958_ayanamsa_deg`：
/// `normalize(λ_银极(IAU 1958) − 150°)`，对应银道面节点位于恒星黄经
/// 240°（射手 0°；IAU 1958 银极 ICRS RA 192.85948°、Dec +27.12825°）；
/// `galactic_equator_ayanamsa_deg`：同一构造但使用 Liu/Zhu/Zhang 2010
/// 现代银极（ICRS RA 192.9029799°、Dec +27.1031092°）；
/// `galactic_equator_mula_ayanamsa_deg`：现代银极再减 6°40′（Ardra：
/// 银道面把黄道割在 Mula 中段 = 射手 6°40′）。要求 `jd_tdb` 有限；错误
/// 带 `galactic equator ayanamsa` 上下文；不修改 `Chart`、`AyanamsaSystem`。
[[nodiscard]] std::expected<double, std::string>
galactic_equator_iau1958_ayanamsa_deg(double jd_tdb);
[[nodiscard]] std::expected<double, std::string>
galactic_equator_ayanamsa_deg(double jd_tdb);
[[nodiscard]] std::expected<double, std::string>
galactic_equator_mula_ayanamsa_deg(double jd_tdb);

/// 由 Spica 定义 ayanamsa 得到的恒星黄道盘。
///
/// `chart` 的星体视黄经、星座/度数、视黄经速度、上升/中天与十二宫宫头
/// 均已按 `normalize(longitude − ayanamsa)` 换算；`ayanamsa_deg` 为
/// `chart.request.jd_tdb` 处的 Spica ayanamsa，
/// `ayanamsa_speed_deg_per_day` 为其 ±0.5 天中心差分速率。`Chart` 的
/// 其他字段与 `aspects` 不变；`chart.request.options.sidereal` 保持关闭
/// （Spica 模式不以 `SiderealOptions` 记录）。输入 `Chart` 若已被标记为
/// 恒星黄道（`enabled=true`）则返回错误。错误带
/// `spica sidereal chart` 上下文。
struct SpicaSiderealChart {
    Chart chart;
    double ayanamsa_deg = 0.0;
    double ayanamsa_speed_deg_per_day = 0.0;
};

/// 以任意固定恒星定义动态 ayanamsa：`normalize(star 视黄经 −
/// sidereal_longitude_deg)`。
///
/// `star` 须在固定恒星目录（`FixedStar`）内；`jd_tdb` 与
/// `sidereal_longitude_deg` 须有限；视黄经由 `fixed_star_position` 给出
/// （自行、太阳引力偏折、周年光行差、岁差与章动）。例如
/// `star_ayanamsa_deg(provider, FixedStar::Spica, 180.0, jd_tdb)` 等价于
/// `spica_ayanamsa_deg(provider, jd_tdb)`。错误带 `star ayanamsa` 上下文；
/// 不调用 `ChartOptions::sidereal`、不修改 `Chart`。
[[nodiscard]] std::expected<double, std::string>
star_ayanamsa_deg(const EphemerisProvider& provider,
                  FixedStar star,
                  double sidereal_longitude_deg,
                  double jd_tdb);

/// 由任意恒星定义 ayanamsa 得到的恒星黄道盘。
///
/// `chart` 的星体视黄经、星座/度数、视黄经速度、上升/中天与十二宫宫头
/// 均已按 `normalize(longitude − ayanamsa)` 换算；`star` 与
/// `sidereal_longitude_deg` 回显所用定义，`ayanamsa_deg` 为
/// `chart.request.jd_tdb` 处的值，`ayanamsa_speed_deg_per_day` 为其 ±0.5 天
/// 中心差分速率；`Chart` 其他字段与 `aspects` 不变，
/// `chart.request.options.sidereal` 保持关闭（不以 `SiderealOptions` 记录）。
/// 输入 `Chart` 若已标记恒星黄道则返回错误；错误带
/// `star sidereal chart` 上下文。
struct StarDefinedSiderealChart {
    Chart chart;
    FixedStar star = FixedStar::Spica;
    double sidereal_longitude_deg = 0.0;
    double ayanamsa_deg = 0.0;
    double ayanamsa_speed_deg_per_day = 0.0;
};

/// 将热带 `Chart` 转换为任意恒星定义的恒星黄道盘。
///
/// 在 `chart.request.jd_tdb` 以 `star_ayanamsa_deg` 求 ayanamsa，并按与
/// `sidereal_chart` 相同规则换算十曜、上升/中天与十二宫宫头；需要十曜
/// 黄经与速度、上升/中天及十二宫宫头有限，输入未标记恒星黄道。不修改
/// 传入 `Chart`；需要 `Qizheng::Ephemeris`。
[[nodiscard]] std::expected<StarDefinedSiderealChart, std::string>
star_sidereal_chart(const EphemerisProvider& provider,
                    FixedStar star,
                    double sidereal_longitude_deg,
                    const Chart& chart);

/// 将热带 `Chart` 转换为 Spica 定义的恒星黄道盘。
///
/// 在 `chart.request.jd_tdb` 调用 `spica_ayanamsa_deg`，并按
/// `sidereal_chart` 相同规则换算十曜、上升/中天与十二宫宫头；需要
/// 十曜黄经与速度、上升/中天及十二宫宫头有限，且输入未标记恒星黄道。
/// 不调用星历 provider 以外的状态、不修改传入的 `Chart`。需要
/// `Qizheng::Ephemeris`；只链接 `Qizheng::Core` 时不可用。
[[nodiscard]] std::expected<SpicaSiderealChart, std::string>
spica_sidereal_chart(const EphemerisProvider& provider,
                     const Chart& chart);

/// 固定恒星合相接触选项。
///
/// `orb_deg` 为黄经合相的最大角距，须有限且非负；默认 1° 是本项目
/// 入口约定，不是传统统一常数。
struct FixedStarContactOptions {
    double orb_deg = 1.0;
};

/// 一颗固定恒星与一个本命锚点的黄经合相接触。
///
/// `orb_deg` 为恒星视黄经与锚点黄经的圆周角距离；只判断黄经合相，
/// 不判断其他相位、黄纬、落宫或恒星之间的相位。
struct FixedStarContact {
    FixedStar star = FixedStar::Sirius;
    ChartPoint point = ChartPoint::Sun;
    double orb_deg = 0.0;
};

/// 固定恒星合相接触结果；`contacts` 按恒星枚举序、再按锚点枚举序排列。
struct FixedStarContactSet {
    double allowed_orb_deg = 1.0;
    std::vector<FixedStarContact> contacts;
};

/// 求固定恒星与十曜、上升、中天的黄经合相接触。
///
/// 恒星位置取 `chart.request.jd_tdb` 的视黄经；锚点为十曜（日、月、水、
/// 金、火、木、土、天、海、冥）、上升与中天。只读取 `Chart::request.jd_tdb`、
/// 十曜黄经与上升/中天黄经；不读取黄纬、宫头、地点、相位或地球定向，
/// 不修改 `Chart`。锚点要求十曜齐全且黄经有限、上升/中天黄经有限；
/// `orb_deg` 非有限/为负、本命时刻非有限或 provider 失败时返回错误。
/// 本函数需要 `Qizheng::Ephemeris`；只链接 `Qizheng::Core` 时不可用。
[[nodiscard]] std::expected<FixedStarContactSet, std::string>
fixed_star_contacts(const EphemerisProvider& provider,
                    const Chart& chart,
                    const FixedStarContactOptions& options = {});

/// 偶然尊贵星历扩展选项（节点与固定恒星合相）。
struct EphemerisAccidentalDignityOptions {
    /// 基础偶然尊贵选项（宫位、运动、太阳距离、成相、火土夹宫等）。
    AccidentalDignityOptions accidental{};
    /// 与北/南交点合相的容许度（度，严格小于）；须有限、非负且 <180°。
    /// 默认 1°，沿用 Lilly 的 partile 口径。
    double node_orb_deg = 1.0;
    /// 与 Regulus 合相的容许度（度，包含等号）；须有限、非负且 <180°。
    /// 默认 6°，Lilly 偶然尊贵表口径。
    double regulus_orb_deg = 6.0;
    /// 与 Spica 合相的容许度（度，包含等号）；默认 5°，Lilly 表口径。
    double spica_orb_deg = 5.0;
    /// 与 Algol 合相的容许度（度，包含等号）；默认 5°，Lilly 表口径。
    double algol_orb_deg = 5.0;
};

/// 含节点与固定恒星合相的偶然尊贵结果。
struct EphemerisAccidentalDignitySet {
    EphemerisAccidentalDignityOptions options{};
    NodeModel node_model = NodeModel::TrueNode;
    double north_node_longitude_deg = 0.0;
    double south_node_longitude_deg = 0.0;
    double regulus_longitude_deg = 0.0;
    double spica_longitude_deg = 0.0;
    double algol_longitude_deg = 0.0;
    /// 按日、月、水、金、火、木、土排列。
    std::array<AccidentalDignity, 7> bodies{};
};

/// 求七古典行星的偶然尊贵，并追加月球交点与 Regulus、Spica、Algol 的
/// 黄经合相项。
///
/// 先以 `accidental_dignities(chart, options.accidental)` 求基础结果；
/// 再以显式 `node_model` 从 `provider.lunar_points(chart.request.jd_tdb)`
/// 取北交点黄经（南交点为北交点加 180°），并以 `fixed_star_position`
/// 取三颗恒星在本命 TDB 的日期真黄道/真春分点视黄经：
/// - 行星与北交点、南交点的最短黄经角距严格小于 `node_orb_deg` 时
///   分别计 +4/-4；
/// - 与 Regulus、Spica、Algol 的最短黄经角距分别不超过
///   `regulus_orb_deg`、`spica_orb_deg`、`algol_orb_deg` 时计 +6/+5/-5；
///
/// 命中项按 `AccidentalDignityKind` 枚举顺序追加到对应行星的
/// `components` 并重算 `total_score`；节点与恒星不写入 `witness`。
///
/// 需要 `accidental_dignities` 的输入要求、本命 TDB 有限且 provider 的
/// 交点与恒星位置计算成功；四个容许度须有限、非负且 <180°。`node_model`
/// 必须由调用方显式选择（不设默认）。不判断黄纬、入相/出相、宫位、
/// 其他恒星或恒星之间相位，不修改 `Chart`。需要 `Qizheng::Ephemeris`，
/// 仅链接 `Qizheng::Core` 时不可用。见
/// [ADR-0227](../../docs/adr/0227-western-ephemeris-accidental-dignities.md)。
[[nodiscard]] std::expected<EphemerisAccidentalDignitySet, std::string>
accidental_dignities_with_ephemeris(
    const EphemerisProvider& provider, const Chart& chart,
    NodeModel node_model,
    const EphemerisAccidentalDignityOptions& options = {});

/// 星历层尊贵合计选项。
struct EphemerisDignityTotalOptions {
    /// 必然、互容与基础偶然选项；其中的 `accidental` 同时传给星历偶然
    /// 扩展作为基础偶然选项。
    DignityTotalOptions total{};
    /// 与北/南交点合相的容许度（度，严格小于）；须有限、非负且
    /// <180°。默认 1°。
    double node_orb_deg = 1.0;
    /// 与 Regulus 合相的容许度（度，包含等号）；须有限、非负且 <180°。
    /// 默认 6°。
    double regulus_orb_deg = 6.0;
    /// 与 Spica 合相的容许度（度，包含等号）；默认 5°。
    double spica_orb_deg = 5.0;
    /// 与 Algol 合相的容许度（度，包含等号）；默认 5°。
    double algol_orb_deg = 5.0;
};

/// 星历层尊贵合计结果。
struct EphemerisDignityTotalSet {
    EphemerisDignityTotalOptions options{};
    NodeModel node_model = NodeModel::TrueNode;
    /// 按日、月、水、金、火、木、土排列；偶然分含节点与固定恒星项。
    std::array<DignityTotal, 7> bodies{};
    /// 星历偶然明细，含节点/恒星黄经与分项。
    EphemerisAccidentalDignitySet accidental{};
};

/// 求七古典行星的必然、互容与星历偶然尊贵合计。
///
/// 必然分与互容分取 `dignity_totals(chart, options.total)`（其核心
/// 偶然分被替换）；偶然分取
/// `accidental_dignities_with_ephemeris(provider, chart, node_model,
/// ...)` 的总分，其中基础偶然选项为 `options.total.accidental`，四个
/// 阈值取本选项。每颗行星的 `total_score` 为必然、互容与星历偶然之和。
/// `accidental` 保存完整星历偶然明细；`options` 与 `node_model` 回显
/// 实际使用的值。
///
/// 需要同时满足 `dignity_totals` 与 `accidental_dignities_with_ephemeris`
/// 的输入要求，`node_model` 须由调用方显式选择。不读取 `Chart::aspects`、
/// 不修改 `Chart`、既有合计或星历偶然 API；不包含宫位/日主/时主、宫神星
/// 加重、中天宫神星、光线围攻、互容之外的其他尊贵加权或交点/恒星之外的
/// 其他 Lilly 项，结果不是完整 Lilly 尊贵总分。需要 `Qizheng::Ephemeris`，
/// 仅链接 `Qizheng::Core` 时不可用。见
/// [ADR-0229](../../docs/adr/0229-western-ephemeris-dignity-totals.md)。
[[nodiscard]] std::expected<EphemerisDignityTotalSet, std::string>
dignity_totals_with_ephemeris(
    const EphemerisProvider& provider, const Chart& chart,
    NodeModel node_model,
    const EphemerisDignityTotalOptions& options = {});

/// 固定恒星相位选项；默认沿用 `AspectOrbs` 的主相位容许度。
struct FixedStarAspectOptions {
    AspectOrbs aspect_orbs{};
};

/// 一颗固定恒星与一个本命锚点的最佳黄经相位。
struct FixedStarAspect {
    FixedStar star = FixedStar::Sirius;
    ChartPoint point = ChartPoint::Sun;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 固定恒星相位结果；`aspects` 按恒星枚举序、再按锚点枚举序排列。
struct FixedStarAspectSet {
    AspectOrbs aspect_orbs{};
    std::vector<FixedStarAspect> aspects;
};

/// 求固定恒星与十曜、上升、中天的黄经相位（含合相，默认主相位）。
///
/// 恒星位置取 `chart.request.jd_tdb` 的视黄经；锚点为十曜（日、月、水、
/// 金、火、木、土、天、海、冥）、上升与中天。对每颗恒星与每个锚点，
/// 在所有已启用相位中取 `|实际角距 − 精确相位角|` 最小的一条，并须
/// 不超过对应 `AspectOrbs` 容许度；同差时按 `AspectKind` 的顺序取前者。
/// 默认 `AspectOrbs` 的五项主相位始终启用，次相位仅在显式赋非负值时
/// 参与。只判断黄经相位，不判断黄纬、落宫、恒星之间相位或入相/出相；
/// 不修改 `Chart`。
///
/// 只读取本命 TDB、十曜黄经与上升/中天黄经；锚点缺失或黄经非有限、
/// 本命时刻非有限、`aspect_orbs` 非法或 provider 失败时返回错误。本函数
/// 需要 `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。
[[nodiscard]] std::expected<FixedStarAspectSet, std::string>
fixed_star_aspects(const EphemerisProvider& provider,
                   const Chart& chart,
                   const FixedStarAspectOptions& options = {});

/// 固定恒星与十曜入相/出相相位选项。
///
/// 容许度沿用 `fixed_star_aspects` 的 `AspectOrbs`（恒星—星体），不是
/// `phased_aspects` 的星体容许度/ moiety 口径。
struct FixedStarPhasedAspectOptions {
    AspectOrbs aspect_orbs{};
};

/// 一颗固定恒星与一颗本命星体的入相/出相相位。
struct FixedStarPhasedAspect {
    FixedStar star = FixedStar::Sirius;
    Body body = Body::Sun;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
    AspectApplication application =
        AspectApplication::Neither;
};

/// 固定恒星与十曜入相/出相结果；`aspects` 按恒星枚举序、再按
/// `kBodyOrder` 排列；每颗恒星与每颗星体至多一条最佳相位。
struct FixedStarPhasedAspectSet {
    AspectOrbs aspect_orbs{};
    std::vector<FixedStarPhasedAspect> aspects;
};

/// 求固定恒星与十曜的入相/出相相位。
///
/// 相位匹配与容许度沿用 `fixed_star_aspects`（匹配对象为十曜，不含
/// 上升/中天；`AspectOrbs` 的默认五项主相位始终启用，次相位仅在显式
/// 赋非负值时参与，每对取角距误差最小者）。恒星视黄经取
/// `fixed_star_position` 在 `chart.request.jd_tdb` 的值；恒星视黄经
/// 速度由 `fixed_star_position` 在 `jd_tdb ± 0.5` 天的中心差分
/// `remainder(λ₊ − λ₋, 360)` 得到（与行星速度同口径），星体速度取
/// `BodyPosition::longitude_speed_deg_per_day`；入相/出相与
/// `phased_aspects` 共用同一判定：实际角距减精确相位角的残差在
/// 1e-12° 内或相对速度为零时为 `Neither`。
///
/// 只读取本命 TDB、十曜黄经与速度；十曜须齐全且黄经与速度有限、
/// 本命时刻有限、`aspect_orbs` 合法、provider 失败时返回错误，错误带
/// `fixed star phased aspects` 上下文。不读取上升/中天、宫头、黄纬、
/// 地点或地球定向；不调用星历（除 provider 恒星位置外）、不修改
/// `Chart`、既有 `fixed_star_aspects`、盘种、界面或 LAP。需要
/// `Qizheng::Ephemeris`；仅链接 `Qizheng::Core` 时不可用。
[[nodiscard]] std::expected<FixedStarPhasedAspectSet, std::string>
fixed_star_phased_aspects(
    const EphemerisProvider& provider, const Chart& chart,
    const FixedStarPhasedAspectOptions& options = {});

/// 固定恒星与上升/中天入相/出相相位选项。
///
/// 容许度沿用 `fixed_star_aspects` 的 `AspectOrbs`（恒星—角点），不是
/// `phased_aspects` 的星体容许度/ moiety 口径。
struct FixedStarAnglePhasedAspectOptions {
    AspectOrbs aspect_orbs{};
};

/// 一颗固定恒星与上升点或中天的入相/出相相位。
struct FixedStarAnglePhasedAspect {
    FixedStar star = FixedStar::Sirius;
    ChartPoint point = ChartPoint::Ascendant;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
    AspectApplication application =
        AspectApplication::Neither;
};

/// 固定恒星与上升/中天入相/出相结果；`aspects` 按恒星枚举序、再按
/// `{Ascendant, Midheaven}` 排列；每颗恒星与每个角点至多一条最佳相位。
struct FixedStarAnglePhasedAspectSet {
    AspectOrbs aspect_orbs{};
    std::vector<FixedStarAnglePhasedAspect> aspects;
};

/// 求固定恒星与上升点、中天的入相/出相相位。
///
/// 相位匹配与容许度沿用 `fixed_star_aspects` 的 `AspectOrbs`（默认五项
/// 主相位，次相位仅在显式赋非负值时参与，每对取角距误差最小者）；
/// 锚点黄经取 `chart.angles.ascendant_deg` / `midheaven_deg`。恒星视
/// 黄经取 `fixed_star_position` 在 `chart.request.jd_tdb` 的值，恒星
/// 视黄经速度由 `fixed_star_position` 在 `jd_tdb ± 0.5` 天中心差分
/// `remainder(λ₊ − λ₋, 360)` 得到（与 `fixed_star_phased_aspects`
/// 相同）。上升/中天速度由重算地球定向与地方视恒星时得到：在
/// `chart.request.jd_ut1` / `jd_tt ± 0.001` 天分别调用
/// `earth_orientation`、`local_apparent_sidereal_time_deg` 与
/// `angles`，对所得黄经做中心差分并除以 0.002 天；若
/// `chart.request.options.sidereal.enabled`，再按该体系/平真扣除
/// ayanamsa 在 `jd_tt ± 0.001` 天的差分速率（与 `sidereal_chart`
/// 的速度口径一致）。入相/出相与 `phased_aspects` 共用
/// `aspect_core::aspect_application`：残差在 1e-12° 内或相对速度为零
/// 时为 `Neither`，角距减小为 `Applying`、增大为 `Separating`。
///
/// 需要 `chart.request.jd_tdb`、`jd_ut1`、`jd_tt` 有限，地点经度有限
/// 且纬度在 (-90, 90)，`chart.angles` 的上升/中天有限，`aspect_orbs`
/// 合法；provider 恒星位置、地球定向、`angles` 或 ayanamsa 失败时返回
/// 错误，错误带 `fixed star angle phased aspects` 上下文。只匹配上升
/// 与中天，不包含十曜锚点（另由 `fixed_star_phased_aspects` 提供）、
/// 宫头、黄纬、落宫或恒星之间相位；不修改 `Chart`、既有 API、盘种、
/// 界面或 LAP。需要 `Qizheng::Ephemeris`；仅链接 `Qizheng::Core` 时
/// 不可用。
[[nodiscard]] std::expected<FixedStarAnglePhasedAspectSet, std::string>
fixed_star_angle_phased_aspects(
    const EphemerisProvider& provider, const Chart& chart,
    const FixedStarAnglePhasedAspectOptions& options = {});

/// 固定恒星与十二宫宫头入相/出相相位选项。
///
/// 容许度沿用 `fixed_star_aspects` 的 `AspectOrbs`（恒星—宫头），不是
/// `phased_aspects` 的星体容许度/ moiety 口径。
struct FixedStarCuspPhasedAspectOptions {
    AspectOrbs aspect_orbs{};
};

/// 一颗固定恒星与一个宫头（1..12）的入相/出相相位。
struct FixedStarCuspPhasedAspect {
    FixedStar star = FixedStar::Sirius;
    /// 宫头序号 1..12（与 `HouseCusps::cusp_longitudes_deg[house-1]` 对应）。
    std::uint8_t house = 1;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
    AspectApplication application =
        AspectApplication::Neither;
};

/// 固定恒星与十二宫宫头入相/出相结果；`aspects` 按恒星枚举序、再按
/// 宫头 1..12 排列；每颗恒星与每个宫头至多一条最佳相位。
struct FixedStarCuspPhasedAspectSet {
    AspectOrbs aspect_orbs{};
    std::vector<FixedStarCuspPhasedAspect> aspects;
};

/// 求固定恒星与十二宫宫头的入相/出相相位。
///
/// 相位匹配与容许度沿用 `fixed_star_aspects` 的 `AspectOrbs`；锚点黄经
/// 取 `chart.houses.cusp_longitudes_deg[0..11]`（宫头 1..12）。恒星视
/// 黄经取 `fixed_star_position` 在 `chart.request.jd_tdb` 的值，恒星视
/// 黄经速度由 `fixed_star_position` 在 `jd_tdb ± 0.5` 天中心差分
/// `remainder(λ₊ − λ₋, 360)` 得到（同 `fixed_star_phased_aspects`）。
/// 宫头速度按 `ChartOptions::house_system` 重算宫头得到：在
/// `chart.request.jd_ut1`/`jd_tt ± 0.001` 天调用 `earth_orientation`、
/// `local_apparent_sidereal_time_deg` 与 `house_cusps(system, ...)`，对
/// 12 个宫头黄经作中心差分并除以 0.002 天；若
/// `chart.request.options.sidereal.enabled`，再按该体系/平真扣除
/// `ayanamsa_deg` 在 `jd_tt ± 0.001` 天的差分速率（同 `sidereal_chart`
/// 口径）。入相/出相与 `phased_aspects` 共用
/// `aspect_core::aspect_application`：残差在 1e-12° 内或相对速度为零为
/// `Neither`，角距减小为 `Applying`、增大为 `Separating`。
///
/// 需要 `chart.request.jd_tdb`/`jd_ut1`/`jd_tt` 有限，地点经度有限且
/// 纬度在 `(-90, 90)`，12 个宫头黄经有限，`aspect_orbs` 合法；
/// provider 恒星位置、地球定向、`house_cusps`（如高纬 Placidus 不可
/// 定义）或 ayanamsa 失败时返回错误，错误带
/// `fixed star cusp phased aspects` 上下文。`HouseSystem::SunshineTreindl`
/// 或 `SunshineMakransky` 时另以 provider 的太阳视黄经/黄纬在
/// `jd_tdb ± 0.001` 天与该时刻真黄赤交角求太阳视赤纬并调用五参
/// `house_cusps`（宫头速度包含太阳视赤纬随时间的变化）；其他宫制不增加
/// 星历调用。宫头按调用方所选宫制重算，
/// 不读取十曜锚点、上升/中天条目（另由 `fixed_star_angle_phased_aspects`
/// 提供）、黄纬、落宫或恒星之间相位；不修改 `Chart`、既有 API、盘种、
/// 界面或 LAP。需要 `Qizheng::Ephemeris`；仅链接 `Qizheng::Core` 时
/// 不可用。
[[nodiscard]] std::expected<FixedStarCuspPhasedAspectSet, std::string>
fixed_star_cusp_phased_aspects(
    const EphemerisProvider& provider, const Chart& chart,
    const FixedStarCuspPhasedAspectOptions& options = {});

/// 固定恒星与本命锚点的赤纬平行/反平行选项。
///
/// `orb_deg` 是相对精确平行/反平行的偏差：平行取
/// `|d_star − d_point|`，反平行取 `|d_star + d_point|`。默认 1.2°
/// （1°12′）是本项目入口默认值，可由调用方覆盖；须为非负有限值。
struct FixedStarDeclinationAspectOptions {
    double orb_deg = 1.2;
};

/// 一颗固定恒星与一个本命锚点的赤纬平行/反平行相位。
///
/// 只有赤纬同号（含任一为 0）才判平行；严格异号才判反平行，因此每一
/// 恒星-锚点对最多返回一条。
struct FixedStarDeclinationAspect {
    FixedStar star = FixedStar::Sirius;
    ChartPoint point = ChartPoint::Sun;
    DeclinationAspectKind kind =
        DeclinationAspectKind::Parallel;
    double star_declination_deg = 0.0;
    double point_declination_deg = 0.0;
    double orb_deg = 0.0;
};

/// 固定恒星与本命锚点赤纬相位结果；`aspects` 按恒星枚举序、再按锚点
/// 枚举序排列。
struct FixedStarDeclinationAspectSet {
    double allowed_orb_deg = 1.2;
    std::vector<FixedStarDeclinationAspect> aspects;
};

/// 求固定恒星与十曜、上升、中天的赤纬平行/反平行。
///
/// 恒星位置取 `fixed_star_position` 在 `chart.request.jd_tdb` 的日期
/// 真赤道赤纬；本命锚点赤纬取 `declination_positions`。对每颗恒星与
/// 每个锚点按赤纬同号（含任一为 0）判平行、严格异号判反平行，偏差
/// 不超过 `orb_deg` 时返回一条；结果按恒星、锚点枚举序排列。只判断
/// 赤纬平行/反平行，不判断黄经相位、黄纬、落宫或恒星之间赤纬相位；
/// 不修改 `Chart`。
///
/// 需要 `Chart` 的十曜黄经与黄纬、上升/中天黄经与真黄赤交角有效；
/// `orb_deg` 须非负有限；本命时刻有限；provider 的恒星位置计算成功。
/// 需要 `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。
[[nodiscard]] std::expected<FixedStarDeclinationAspectSet, std::string>
fixed_star_declination_aspects(
    const EphemerisProvider& provider, const Chart& chart,
    const FixedStarDeclinationAspectOptions& options = {});

/// 黄纬平行/反平行类别；语义与赤纬平行/反平行相同。
enum class LatitudeAspectKind : std::uint8_t {
    Parallel,
    Contraparallel,
};

/// 黄纬类别名称：“平行”“反平行”；未知枚举值为空。
[[nodiscard]] std::string_view
latitude_aspect_kind_name(LatitudeAspectKind kind) noexcept;

/// 固定恒星与本命锚点黄纬平行/反平行选项。
///
/// `orb_deg` 是相对精确平行/反平行的偏差：平行取
/// `|β_star − β_point|`，反平行取 `|β_star + β_point|`。默认 1.2°
/// （1°12′）是本项目入口默认值，可由调用方覆盖；须为非负有限值。
struct FixedStarLatitudeAspectOptions {
    double orb_deg = 1.2;
};

/// 一颗固定恒星与一个本命锚点的黄纬平行/反平行相位。
///
/// 只有黄纬同号（含任一为 0）才判平行；严格异号才判反平行，因此
/// 每一恒星-锚点对最多返回一条。
struct FixedStarLatitudeAspect {
    FixedStar star = FixedStar::Sirius;
    ChartPoint point = ChartPoint::Sun;
    LatitudeAspectKind kind = LatitudeAspectKind::Parallel;
    double star_latitude_deg = 0.0;
    double point_latitude_deg = 0.0;
    double orb_deg = 0.0;
};

/// 固定恒星与本命锚点黄纬相位结果；`aspects` 按恒星枚举序、再按锚点
/// 枚举序排列。
struct FixedStarLatitudeAspectSet {
    double allowed_orb_deg = 1.2;
    std::vector<FixedStarLatitudeAspect> aspects;
};

/// 求固定恒星与十曜、上升、中天的黄纬平行/反平行。
///
/// 恒星位置取 `fixed_star_position` 在 `chart.request.jd_tdb` 的日期
/// 真黄道黄纬；本命锚点为十曜的实际视黄纬，上升与中天按黄纬 0°。
/// 对每颗恒星与每个锚点按黄纬同号（含任一为 0）判平行、偏差
/// `|β_star − β_point|`，严格异号判反平行、偏差 `|β_star + β_point|`；
/// 偏差不超过 `orb_deg` 时返回一条。结果按恒星、锚点枚举序排列。
/// 只判断黄纬平行/反平行，不判断黄经相位、赤纬、落宫或恒星之间黄纬
/// 相位；不修改 `Chart`。
///
/// 需要 `Chart` 的十曜黄经与黄纬（黄纬须在 [-90, 90]）、上升/中天
/// 黄经有效；`orb_deg` 须非负有限；本命时刻有限；provider 的恒星位置
/// 计算成功。需要 `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。
[[nodiscard]] std::expected<FixedStarLatitudeAspectSet, std::string>
fixed_star_latitude_aspects(
    const EphemerisProvider& provider, const Chart& chart,
    const FixedStarLatitudeAspectOptions& options = {});

/// 固定恒星之间相位选项；默认沿用 `AspectOrbs` 的主相位容许度。
struct FixedStarPairAspectOptions {
    AspectOrbs aspect_orbs{};
};

/// 两颗固定恒星之间的最佳黄经相位；`first < second`（枚举序）。
struct FixedStarPairAspect {
    FixedStar first = FixedStar::Sirius;
    FixedStar second = FixedStar::Spica;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 固定恒星之间相位结果；`aspects` 按 first、再按 second 枚举序排列。
struct FixedStarPairAspectSet {
    AspectOrbs aspect_orbs{};
    std::vector<FixedStarPairAspect> aspects;
};

/// 求固定恒星两两之间的黄经相位（含合相，默认主相位）。
///
/// 在 `jd_tdb` 求全部 60 颗恒星的视黄经，对 `first < second` 的每一对，
/// 在所有已启用相位中取 `|实际角距 − 精确相位角|` 最小的一条，且不超过
/// 对应 `AspectOrbs` 容许度；同差按 `AspectKind` 顺序取前者。默认
/// `AspectOrbs` 的五项主相位始终启用，次相位仅在显式赋非负值时参与。
/// 只判断恒星之间的黄经相位，不判断黄纬、落宫、恒星与盘点的相位或
/// 入相/出相；不修改 `Chart`。
///
/// 时间非有限、`aspect_orbs` 非法或 provider 失败时返回错误。结果按
/// first、再按 second 的枚举序排列，每对至多一条。本函数需要
/// `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。
[[nodiscard]] std::expected<FixedStarPairAspectSet, std::string>
fixed_star_pair_aspects(
    const EphemerisProvider& provider, double jd_tdb,
    const FixedStarPairAspectOptions& options = {});

/// 固定恒星两两入相/出相相位选项（`AspectOrbs` 同 `fixed_star_pair_aspects`）。
struct FixedStarPairPhasedAspectOptions {
    AspectOrbs aspect_orbs{};
};

/// 两颗固定恒星之间的最佳黄经相位及入相/出相；`first < second`（枚举序）。
struct FixedStarPairPhasedAspect {
    FixedStar first = FixedStar::Sirius;
    FixedStar second = FixedStar::Spica;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
    AspectApplication application =
        AspectApplication::Neither;
};

/// 固定恒星之间入相/出相结果；`aspects` 按 first、再按 second 枚举序排列。
struct FixedStarPairPhasedAspectSet {
    AspectOrbs aspect_orbs{};
    std::vector<FixedStarPairPhasedAspect> aspects;
};

/// 求两颗固定恒星之间的入相/出相相位。
///
/// 相位匹配与 `AspectOrbs` 沿用 `fixed_star_pair_aspects`（对 `first <
/// second` 的每对恒星取角距误差最小的启用相位；默认五项主相位含合相，
/// 次相位仅在显式赋非负值时参与）。每颗恒星的视黄经与速度由
/// `fixed_star_position` 在 `jd_tdb` 与 `jd_tdb ± 0.5` 天求得，速度取
/// `remainder(λ₊ − λ₋, 360)`（度/天，同 `fixed_star_phased_aspects`）；
/// 入相/出相与 `phased_aspects` 共用 `aspect_core::aspect_application`
///（first − second 的残差方向与相对速度判定；残差在 1e-12° 内或相对
/// 速度为零为 `Neither`）。结果按 first、再按 second 枚举序，每对至多
/// 一条最佳相位；无 `Chart`、不读取地点/地球定向/宫头/宫位，不调用
/// 星历、不修改既有 API、盘种、界面或 LAP。需要 `Qizheng::Ephemeris`；
/// 仅链接 `Qizheng::Core` 时不可用。
[[nodiscard]] std::expected<FixedStarPairPhasedAspectSet, std::string>
fixed_star_pair_phased_aspects(
    const EphemerisProvider& provider, double jd_tdb,
    const FixedStarPairPhasedAspectOptions& options = {});

/// 固定恒星之间赤纬平行/反平行选项。
///
/// `orb_deg` 是相对精确平行/反平行的偏差：平行取
/// `|d_first − d_second|`，反平行取 `|d_first + d_second|`。默认 1.2°
/// （1°12′）是本项目入口默认值，可由调用方覆盖；须为非负有限值。
struct FixedStarPairDeclinationAspectOptions {
    double orb_deg = 1.2;
};

/// 两颗固定恒星之间的赤纬平行/反平行相位；`first < second`（枚举序）。
///
/// 只有赤纬同号（含任一为 0）才判平行；严格异号才判反平行，因此每一
/// 恒星对最多返回一条。
struct FixedStarPairDeclinationAspect {
    FixedStar first = FixedStar::Sirius;
    FixedStar second = FixedStar::Spica;
    DeclinationAspectKind kind =
        DeclinationAspectKind::Parallel;
    double first_declination_deg = 0.0;
    double second_declination_deg = 0.0;
    double orb_deg = 0.0;
};

/// 固定恒星之间赤纬相位结果；`aspects` 按 first、再按 second 枚举序。
struct FixedStarPairDeclinationAspectSet {
    double allowed_orb_deg = 1.2;
    std::vector<FixedStarPairDeclinationAspect> aspects;
};

/// 求固定恒星两两之间的赤纬平行/反平行。
///
/// 在 `jd_tdb` 求全部 60 颗恒星的日期真赤道赤纬；对 `first < second`
/// 的每一对按赤纬同号（含任一为 0）判平行、偏差 `|d_first − d_second|`，
/// 严格异号判反平行、偏差 `|d_first + d_second|`；偏差不超过 `orb_deg`
/// 时返回一条。结果按 first、再按 second 枚举序排列，每对至多一条。
/// 只判断赤纬平行/反平行，不判断黄经相位、黄纬、落宫或与盘点的赤纬
/// 相位；不修改 `Chart`。
///
/// 时间非有限、`orb_deg` 非有限或为负、provider 失败时返回错误。需要
/// `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。
[[nodiscard]] std::expected<FixedStarPairDeclinationAspectSet, std::string>
fixed_star_pair_declination_aspects(
    const EphemerisProvider& provider, double jd_tdb,
    const FixedStarPairDeclinationAspectOptions& options = {});

/// 固定恒星之间黄纬平行/反平行选项。
///
/// `orb_deg` 是相对精确平行/反平行的偏差：平行取
/// `|β_first − β_second|`，反平行取 `|β_first + β_second|`。默认 1.2°
/// （1°12′），须为非负有限值。
struct FixedStarPairLatitudeAspectOptions {
    double orb_deg = 1.2;
};

/// 两颗固定恒星之间的黄纬平行/反平行相位；`first < second`（枚举序）。
///
/// 只有黄纬同号（含任一为 0）才判平行；严格异号才判反平行，因此每一
/// 恒星对最多返回一条。
struct FixedStarPairLatitudeAspect {
    FixedStar first = FixedStar::Sirius;
    FixedStar second = FixedStar::Spica;
    LatitudeAspectKind kind = LatitudeAspectKind::Parallel;
    double first_latitude_deg = 0.0;
    double second_latitude_deg = 0.0;
    double orb_deg = 0.0;
};

/// 固定恒星之间黄纬相位结果；`aspects` 按 first、再按 second 枚举序。
struct FixedStarPairLatitudeAspectSet {
    double allowed_orb_deg = 1.2;
    std::vector<FixedStarPairLatitudeAspect> aspects;
};

/// 求固定恒星两两之间的黄纬平行/反平行。
///
/// 在 `jd_tdb` 求全部 60 颗恒星的日期真黄道黄纬；对 `first < second`
/// 的每一对按黄纬同号（含任一为 0）判平行、偏差 `|β_first − β_second|`，
/// 严格异号判反平行、偏差 `|β_first + β_second|`；偏差不超过 `orb_deg`
/// 时返回一条。结果按 first、再按 second 枚举序排列，每对至多一条。
/// 只判断黄纬平行/反平行，不判断黄经相位、赤纬、落宫或与盘点的黄纬
/// 相位；不修改 `Chart`。
///
/// 时间非有限、`orb_deg` 非有限或为负、provider 失败时返回错误。需要
/// `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。
[[nodiscard]] std::expected<FixedStarPairLatitudeAspectSet, std::string>
fixed_star_pair_latitude_aspects(
    const EphemerisProvider& provider, double jd_tdb,
    const FixedStarPairLatitudeAspectOptions& options = {});

/// 固定恒星每日升落与中天的结果。
struct FixedStarRiseSetResult {
    FixedStar star = FixedStar::Sirius;
    double start_jd_tdb = 0.0;
    double end_jd_tdb = 0.0;
    RiseSetWindowState window_state =
        RiseSetWindowState::HasRiseOrSet;
    std::vector<RiseSetEvent> events;
};

/// 在 `[start_jd_tdb, end_jd_tdb]` 内查找固定恒星的升起、落下、上中天与
/// 下中天。
///
/// 恒星位置取 `fixed_star_position` 的日期真赤道 RA/Dec；恒星视为无穷远，
/// 不做视差、光行时或视半径（恒星位置已含太阳引力偏折）。地方视恒星时与高度沿用
/// `rise_set_events` 的口径；默认升落阈值 -0.5667°（仅标准折射，与太阳、
/// 月球之外的其他星体一致），可用 `RiseSetOptions::rise_altitude_deg` 覆盖。
/// 窗口须为正且不超过 32 天；采样 0.01 天、二分 60 次、上下中天补查、
/// 排序/去重与 `RiseSetWindowState` 语义同 `rise_set_events`。
///
/// 只实现每日升落与中天；不包含偕日升落/偕日合、恒星环、页面或 LAP；
/// 不修改 `Chart`。非法恒星、时间/地点/阈值、窗口倒置或超长、provider
/// 失败，或两侧采样与中天高度异号却未解析出升落时返回错误。本函数需要
/// 星历与地球定向，位于 `qizheng_ephemeris`；仅链接 `Qizheng::Core` 时
/// 不可用。
[[nodiscard]] std::expected<FixedStarRiseSetResult, std::string>
fixed_star_rise_set_events(
    const EphemerisProvider& provider, FixedStar star,
    double start_jd_tdb, double end_jd_tdb,
    const GeoLocation& location,
    const RiseSetOptions& options = {});

/// 偕日升落事件类型。
enum class HeliacalEventKind : std::uint8_t {
    /// 偕日升：晨见可见性由不可见转可见的升起。
    HeliacalRising,
    /// 偕日没：昏见可见性由可见转不可见的落下。
    HeliacalSetting,
};

/// 偕日升落可见性选项。
///
/// `sun_altitude_deg` 是太阳中心几何高度阈值，默认 -6°（民用昏影）；
/// 须有限且 (-90, 90)。`star_altitude_deg` 是恒星升落高度阈值；空值
/// 沿用 `RiseSetOptions` 的星体默认值（-0.5667°，仅标准折射）；须有限
/// 且 (-90, 90)。
struct HeliacalOptions {
    double sun_altitude_deg = -6.0;
    std::optional<double> star_altitude_deg;
};

/// 一次偕日升落事件；`jd_tdb` 为 TDB 儒略日。
struct HeliacalEvent {
    FixedStar star = FixedStar::Sirius;
    HeliacalEventKind kind = HeliacalEventKind::HeliacalRising;
    double jd_tdb = 0.0;
    double sun_altitude_deg = 0.0;
    /// 太阳地方时角（度），归一到 (-180, 180]。负值为上午侧，正值为下午侧。
    double sun_hour_angle_deg = 0.0;
};

/// 偕日升落结果；`events` 按 `jd_tdb` 升序。
struct HeliacalEventSet {
    FixedStar star = FixedStar::Sirius;
    double start_jd_tdb = 0.0;
    double end_jd_tdb = 0.0;
    std::vector<HeliacalEvent> events;
};

/// 求窗口内固定恒星的偕日升与偕日没。
///
/// 以 `fixed_star_rise_set_events` 按恒星高度阈值求窗口内升起/落下
/// 事件（每块不超过 32 天，块间重叠 1 天去重）；对每个事件由 provider
/// 的太阳视黄经/黄纬、`earth_orientation` 的 GAST 与真黄赤交角、请求
/// 地点求太阳几何高度与地方时角（不修正折射/视差）。晨见判据：升起时
/// 太阳高度 ≤ `sun_altitude_deg` 且太阳时角在 (-180°, 0°)；昏见判据：
/// 落下时太阳高度 ≤ 阈值且太阳时角在 (0°, 180°)。升起序列的晨见
/// 可见性由不可见转可见处报告偕日升（前一升起不在窗口内则不报告）；
/// 落下序列的昏见可见性由可见转不可见处报告偕日没（后一落下不在窗口
/// 内则不报告）。窗口不含对应转变时 `events` 为空。
///
/// 窗口须正且不超过 366 天；恒星非法、时间非有限、窗口倒置/超长、
/// 地点无效（纬度须在 (-90, 90)、经度有限）、阈值越界、provider 或
/// 地球定向失败时返回错误。不修改 `Chart`，不判断黄经相位，不做页面或
/// LAP；需要 `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。
[[nodiscard]] std::expected<HeliacalEventSet, std::string>
heliacal_events(const EphemerisProvider& provider,
                FixedStar star, double start_jd_tdb,
                double end_jd_tdb,
                const GeoLocation& location,
                const HeliacalOptions& options = {});

/// 一次偕日合（固定恒星与太阳的视黄经相等）。
struct HeliacalConjunction {
    FixedStar star = FixedStar::Sirius;
    double jd_tdb = 0.0;
    /// 合时恒星（与太阳）的黄经，[0, 360)。
    double longitude_deg = 0.0;
    /// 合时恒星减太阳的归一角距（近 0）。
    double separation_deg = 0.0;
};

/// 偕日合结果；`events` 按 `jd_tdb` 升序。
struct HeliacalConjunctionSet {
    FixedStar star = FixedStar::Sirius;
    double start_jd_tdb = 0.0;
    double end_jd_tdb = 0.0;
    std::vector<HeliacalConjunction> events;
};

/// 求窗口内固定恒星与太阳的偕日合（视黄经相等的时刻）。
///
/// 恒星视黄经取 `fixed_star_position`（日期真黄道、含自行/光行差/岁差
/// 章动），太阳视黄经取 provider 的 `apparent_geocentric_ecliptic`；二者
/// 都以黄经为比较量（黄纬不同不影响本函数）。以 1 天采样并按
/// `remainder(star − sun, 360)` 的过零区间做 60 次二分，结果按 `jd_tdb`
/// 升序；每过零点至多一条。窗口须正且不超过 366 天；恒星非法、时间
/// 非有限、窗口倒置/超长或 provider 失败返回错误。不修改 `Chart`，
/// 不需要地点、地球定向、宫头或相位表，不做页面或 LAP；需要
/// `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。
[[nodiscard]] std::expected<HeliacalConjunctionSet, std::string>
heliacal_conjunctions(const EphemerisProvider& provider,
                      FixedStar star, double start_jd_tdb,
                      double end_jd_tdb);

/// 一颗星体至一颗固定恒星的主限弧。
///
/// 方向点取 `fixed_star_position(provider, star, chart.request.jd_tdb,
/// star_options)` 的日期真黄道/真赤道位置：`InMundo` 用恒星的视黄经与
/// 视黄纬，`InZodiaco` 只用视黄经（黄纬视为 0）；星体按
/// `PrimaryDirectionOptions::frame` 取实际视黄纬或 0。与
/// `PrimaryDirectionLot` 等相同，按 Placidus 比例半日弧：
/// `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
/// `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；两条弧在
/// `[0,180]`，通常不互补，1e-9° 内视为 0；`direct_years` 非负、
/// `converse_years` 非正（精确时均为 0），日期按同一时间键映射。
struct PrimaryDirectionStar {
    Body body = Body::Sun;
    FixedStar star = FixedStar::Sirius;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 十曜至六十固定恒星的主限结果。
///
/// `directions` 按 `kBodyOrder` 排列星体、每个星体内按 `FixedStar` 目录
/// 顺序排列，最多 600 条（在本命纬度不能升落的恒星不产生条目）；
/// `ramc_deg` 为地方视恒星时；`frame` 回显采用的坐标口径。
struct PrimaryDirectionStarSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionStar> directions;
};

/// 由本命盘与星历提供器求十曜至六十固定恒星的主限弧。
///
/// 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）
/// 与 `FixedStarPositionOptions`（默认计入太阳引力偏折）。需要
/// `primary_directions` 的全部前提与每颗恒星的 `fixed_star_position`
/// 成功返回（恒星视为无穷远，含自行/光行差/岁差章动，不含光行时、
/// 周年视差或透视加速）；二者错误带
/// `primary directions to fixed stars` 上下文返回。十曜的半天弧/子午距
/// 不可计算时带星名报错；在本命纬度不能升落或半天弧退化的恒星
/// （`tan φ tan δ` 超出 `[-1,1]` 或半弧退化）跳过，不产生条目。结果按
/// `body`（`kBodyOrder`）→`star`（`FixedStar` 目录顺序）排列，最多
/// 600 条（`kBodyCount × 可升落恒星数`）。不读取速度、`Chart::aspects`
/// 或 GMST，不修改 `Chart`、既有主限 API、盘种或界面。不包含中点、
/// 阿拉伯点、七赫尔墨斯点、辅助点、交点/莉莉丝/近地点作为方向点、
/// 其他时间键、解释文本、页面或 LAP。需要 `Qizheng::Ephemeris`，仅链接
/// `Qizheng::Core` 时不可用。见
/// [ADR-0317](../../docs/adr/0317-western-primary-direction-fixed-stars.md)。
[[nodiscard]] std::expected<PrimaryDirectionStarSet, std::string>
primary_directions_to_fixed_stars(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options = {},
    const FixedStarPositionOptions& star_options = {});

/// 一颗星体至一颗固定恒星的 Regiomontanus 极球法主限弧。
///
/// 方向点取 `fixed_star_position(provider, star, chart.request.jd_tdb,
/// star_options)` 的日期真黄道/真赤道位置：`InMundo` 用恒星的视黄经与
/// 视黄纬，`InZodiaco` 只用视黄经（黄纬视为 0）；星体为 significator、
/// 方向点为 promissor。星体与点各自先求位置圈的带符号极高度
/// `P = asin(Q_z/|Q|)`，再以
/// `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`，直接弧为
/// `normalize(W_{P_body}(point) − W_{P_body}(body))`，逆向弧为
/// `normalize(W_{P_point}(body) − W_{P_point}(point))`。两弧均在
/// `[0,360)`，不必互补；1e-9° 内的弧视为 0；`direct_years` 非负、
/// `converse_years` 非正（精确时均为 0），日期按同一时间键映射。
struct PrimaryDirectionRegiomontanusStar {
    Body body = Body::Sun;
    FixedStar star = FixedStar::Sirius;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 十曜至六十固定恒星的 Regiomontanus 极球法主限结果。
///
/// `directions` 按 `kBodyOrder` 排列星体、每个星体内按 `FixedStar` 目录
/// 顺序排列，最多 600 条（位置圈极或斜升坐标无定义、或在本命极下不能
/// 升落的恒星/星对被跳过，不产生条目）；`ramc_deg` 为地方视恒星时；
/// `frame` 回显采用的坐标口径。
struct PrimaryDirectionRegiomontanusStarSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionRegiomontanusStar> directions;
};

/// 由本命盘与星历提供器求十曜至六十固定恒星的 Regiomontanus 极球法主限弧。
///
/// 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）
/// 与 `FixedStarPositionOptions`（默认计入太阳引力偏折）。需要
/// `primary_directions` 的全部前提与每颗恒星的 `fixed_star_position`
/// 成功返回；二者错误带
/// `Regiomontanus primary directions to fixed stars` 上下文返回。十曜的
/// 位置圈极与自身斜升坐标须有定义，否则带星名报错；恒星的位置圈极或
/// 自身斜升坐标无定义、或十曜与恒星的交叉斜升坐标无定义时，该恒星/星对
/// 跳过，不产生条目。结果按 `body`（`kBodyOrder`）→`star`（`FixedStar`
/// 目录顺序）排列，最多 600 条。不读取速度、`Chart::aspects` 或 GMST，
/// 不修改 `Chart`、既有主限 API、盘种或界面。不包含其他方向点、其他
/// 半日弧体系、其他时间键、解释文本、页面或 LAP。需要
/// `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。见
/// [ADR-0539](../../docs/adr/0539-western-regiomontanus-fixed-stars.md)。
[[nodiscard]] std::expected<PrimaryDirectionRegiomontanusStarSet, std::string>
primary_directions_to_fixed_stars_regiomontanus(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options = {},
    const FixedStarPositionOptions& star_options = {});

/// 十曜至六十固定恒星的 Meridian 主限弧（方向点黄纬在 InMundo 下取视黄纬、
/// InZodiaco 下取 0， Mundane Position 为赤经 RA）。见 ADR-0570。
struct PrimaryDirectionMeridianStar {
    Body body = Body::Sun;
    FixedStar star = FixedStar::Sirius;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

struct PrimaryDirectionMeridianStarSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionMeridianStar> directions;
};

struct PrimaryDirectionTopocentricStar {
    Body body = Body::Sun;
    FixedStar star = FixedStar::Sirius;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

struct PrimaryDirectionTopocentricStarSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionTopocentricStar> directions;
};

struct PrimaryDirectionKochStar {
    Body body = Body::Sun;
    FixedStar star = FixedStar::Sirius;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

struct PrimaryDirectionKochStarSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionKochStar> directions;
};

/// 由本命盘与星历提供器求十曜至六十固定恒星的 Meridian、Topocentric 或 Koch 主限弧。
///
/// 方向点取 `fixed_star_position(provider, star, chart.request.jd_tdb, star_options)`
/// 的视黄经与视黄纬（`InZodiaco` 黄纬置 0）：与 ADR-0551 星体间主限共用同一套位置圈
/// 几何——Meridian 直接 `normalize(RA_star − RA_body)`、逆向 `normalize(RA_body − RA_star)`；
/// Topocentric 极 `tan P = sgn · tan φ · (MD/SA)`（东西侧由 `sin(RA − RAMC) >= 0` 定），
/// Koch 极 `P = ±φ`（同东西侧），斜升 `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`，
/// `direct = normalize(W_{P_body}(star) − W_{P_body}(body))`、`converse = normalize(W_{P_star}(body) − W_{P_star}(star))`。
/// 复用 `PrimaryDirectionOptions` 与 `FixedStarPositionOptions`（默认开启太阳引力偏折）。
/// 星体侧无定义/不可升落/半日弧退化或 `fixed_star_position` 失败时报错（前缀分别为
/// `Meridian/Topocentric/Koch primary directions to fixed stars`）；单颗恒星位置圈极
/// 或自身/交叉斜升坐标无定义时跳过该恒星/星对，不产生条目。结果按 `body`（`kBodyOrder`）
/// → `star`（`FixedStar` 目录顺序）排列，最多 600 条；两弧均在 `[0,360)`（1e-9° 内归零），
/// 不互补，`direct_years ≥ 0`、`converse_years ≤ 0`。不读取速度、`Chart::aspects` 或 GMST，
/// 不修改 `Chart`。需要 `Qizheng::Ephemeris`；仅链接 `Qizheng::Core` 时不可用。见
/// [ADR-0570](../../docs/adr/0570-western-meridian-topocentric-koch-fixed-star-directions.md)。
[[nodiscard]] std::expected<PrimaryDirectionMeridianStarSet, std::string>
primary_directions_to_fixed_stars_meridian(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options = {},
    const FixedStarPositionOptions& star_options = {});

[[nodiscard]] std::expected<PrimaryDirectionTopocentricStarSet, std::string>
primary_directions_to_fixed_stars_topocentric(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options = {},
    const FixedStarPositionOptions& star_options = {});

[[nodiscard]] std::expected<PrimaryDirectionKochStarSet, std::string>
primary_directions_to_fixed_stars_koch(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options = {},
    const FixedStarPositionOptions& star_options = {});

/// 一颗固定恒星至四角点之一的主限弧。
///
/// 恒星位置取 `fixed_star_position(provider, star, chart.request.jd_tdb,
/// star_options)` 的日期真黄道/真赤道位置：`InMundo` 用视黄经与视黄纬，
/// `InZodiaco` 只用视黄经（黄纬视为 0）；由日期真赤道 RA/δ 与真黄赤交角
/// 求斜升差 `AD = asin(tan φ tan δ)`、`OA = RA − AD`、`OD = RA + AD`，
/// 方向弧与 `primary_directions` 相同：中天 `RA − RAMC`、天底
/// `RA − (RAMC + 180°)`、上升 `OA − (RAMC + 90°)`、下降
/// `OD − (RAMC + 270°)`，归一到 `[0,360)`，`1e-9°` 内视为 0；直接/逆向
/// 非精确时互补为 360°。年与日期按 `PrimaryDirectionOptions` 的时间键与
/// `year_days` 映射。
struct PrimaryDirectionFromStar {
    FixedStar star = FixedStar::Sirius;
    PrimaryDirectionTarget target = PrimaryDirectionTarget::Midheaven;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 固定恒星至四角点的主限结果。
///
/// `directions` 按 `FixedStar` 目录顺序排列恒星、每个恒星内按目标枚举
/// 顺序（中天、天底、上升、下降）排列，最多 240 条（在本命纬度不能升落
/// 或半天弧退化的恒星跳过，不产生条目）；`ramc_deg` 为地方视恒星时；
/// `frame` 回显采用的坐标口径。
struct PrimaryDirectionFromStarSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionFromStar> directions;
};

/// 由星历 provider 求六十固定恒星至四角点的主限弧。
///
/// 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）
/// 与 `FixedStarPositionOptions`（默认计入太阳引力偏折）。只读取本命
/// TDB、地球定向的 GAST 与真黄赤交角、地理经纬度与各恒星的
/// `fixed_star_position`，不读取十曜、宫头、速度或 `Chart::aspects`，不
/// 调用 `primary_directions`、不修改 `Chart`。选项、本命 TDB、地球定向、
/// 地点、恒星坐标非有限，或 `fixed_star_position` 失败时返回带
/// `primary directions from fixed stars` 上下文的错误；在本命纬度不能
/// 升落（`tan φ tan δ` 超出 `[-1,1]`) 或天球极/半天弧退化的恒星跳过。
/// 只含恒星至四角点，不含十曜至恒星（另由 `primary_directions_to_fixed_stars`
/// 提供）、恒星之间、恒星至其他方向点、解释文本、页面或 LAP。需要
/// `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。
[[nodiscard]] std::expected<PrimaryDirectionFromStarSet, std::string>
primary_directions_from_fixed_stars(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options = {},
    const FixedStarPositionOptions& star_options = {});

/// 两颗固定恒星之间的一条主限弧。
///
/// `significator` 与 `promissor` 均为 `FixedStar`（按枚举顺序给出，不要求
/// `significator < promissor`）；弧按 Placidus 比例半日弧（与
/// `primary_directions_between_bodies` 相同）：
/// `direct_arc_deg = |MD_p − SA_p × MD_s / SA_s|`、
/// `converse_arc_deg = |MD_s − SA_s × MD_p / SA_p|`，两弧在 `[0,180]`，
/// `1e-9°` 内视为 0；`direct_years` 非负、`converse_years` 非正，日期按
/// `PrimaryDirectionOptions` 的时间键与 `year_days` 映射。
struct PrimaryDirectionStarPair {
    FixedStar significator = FixedStar::Sirius;
    FixedStar promissor = FixedStar::Sirius;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 固定恒星两两之间的主限结果。
///
/// `directions` 按 `FixedStar` 目录顺序排列 significator、再按目录顺序排列
/// promissor 并跳过同一恒星，最多 3540 条（60 × 59；在本命纬度不能升落或
/// 半天弧退化的恒星不参与其任一配对）；`ramc_deg` 为地方视恒星时；
/// `frame` 回显采用的坐标口径。
struct PrimaryDirectionStarPairSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionStarPair> directions;
};

/// 由星历 provider 求六十固定恒星两两之间的主限弧。
///
/// 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）
/// 与 `FixedStarPositionOptions`（默认计入太阳引力偏折）。对每颗恒星取
/// `fixed_star_position`：`InMundo` 直接使用位置的真赤道 RA/δ，
/// `InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算；按
/// `AD = asin(tan φ tan δ)`、日/夜半弧与子午距求 Placidus 比例半日弧，
/// 对每对有序 `(significator, promissor)`（`significator != promissor`）
/// 给出正逆弧、年数与符号 TDB。只读取本命 TDB、GAST、真黄赤交角、地理
/// 经纬度与各恒星的 `fixed_star_position`，不读取十曜、宫头、速度或
/// `Chart::aspects`，不调用其他主限 API、不修改 `Chart`。选项非法、本命
/// TDB/GAST/交角/地点或恒星坐标非有限、`fixed_star_position` 失败时返回
/// 带 `primary directions between fixed stars` 上下文的错误；在本命纬度
/// 不能升落（`tan φ tan δ` 超出 `[-1,1]`）或半天弧退化的恒星跳过，其
/// 任何配对不产生条目。只含恒星之间，不含十曜至恒星、恒星至四角点
/// （另由 `primary_directions_from_fixed_stars` 提供）或其他方向点、
/// 解释文本、页面或 LAP。需要 `Qizheng::Ephemeris`，仅链接
/// `Qizheng::Core` 时不可用。
[[nodiscard]] std::expected<PrimaryDirectionStarPairSet, std::string>
primary_directions_between_fixed_stars(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options = {},
    const FixedStarPositionOptions& star_options = {});

/// 一颗固定恒星至一个宫头（1..12）的一条主限弧。
///
/// `house` 为宫头序号 1..12（与 `HouseCusps::cusp_longitudes_deg[house-1]`
/// 对应）；角宫头（1/4/7/10）沿用四角点弧（上升/天底/下降/中天），其余
/// 宫头按 Placidus 比例半日弧（宫头黄纬视为 0，公式同
/// `primary_directions_to_house_cusps`）：`direct_arc_deg = |MD_宫 − SA_宫 ×
/// MD_星 / SA_星|`、`converse_arc_deg = |MD_星 − SA_星 × MD_宫 / SA_宫|`；
/// 弧在 `[0,180]`（角宫头按四角弧为 `[0,360)`），`1e-9°` 内视为 0；
/// `direct_years` 非负、`converse_years` 非正，日期按
/// `PrimaryDirectionOptions` 的时间键与 `year_days` 映射。
struct PrimaryDirectionStarCusp {
    FixedStar star = FixedStar::Sirius;
    std::uint8_t house = 1;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 固定恒星至十二宫头的主限结果。
///
/// `directions` 按 `FixedStar` 目录顺序排列恒星、每个恒星内按宫头 1..12
/// 排列，最多 720 条（在本命纬度不能升落或半天弧/子午距退化的恒星跳过，
/// 不产生条目）；`ramc_deg` 为地方视恒星时；`frame` 回显采用的坐标口径。
struct PrimaryDirectionStarCuspSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionStarCusp> directions;
};

/// 由星历 provider 求六十固定恒星至十二宫头的主限弧。
///
/// 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）
/// 与 `FixedStarPositionOptions`（默认计入太阳引力偏折）。恒星取
/// `fixed_star_position`：`InMundo` 直接使用位置的真赤道 RA/δ，
/// `InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算；角宫头
/// （1/4/7/10）沿用四角点弧（与 `primary_directions_from_fixed_stars`
/// 相同），其余宫头取 `chart.houses.cusp_longitudes_deg` 并把黄纬视为 0 后
/// 按 Placidus 比例半日弧求弧（同 `primary_directions_to_house_cusps`）。
/// 只读取本命 TDB、GAST、真黄赤交角、地理经纬度、本命宫头与各恒星的
/// `fixed_star_position`，不读取十曜、速度或 `Chart::aspects`，不调用
/// 其他主限 API、不修改 `Chart`。选项非法、本命 TDB/GAST/交角/地点非法、
/// 宫头黄经非有限（非角宫头）、恒星坐标非有限或 `fixed_star_position`
/// 失败时返回带 `primary directions from fixed stars to house cusps`
/// 上下文的错误；在本命纬度不能升落/半天弧退化或不能计算非角宫头弧的
/// 恒星跳过；非角宫头本身不能计算时返回错误。只含恒星至宫头，不含
/// 十曜至恒星、恒星至四角点、恒星之间、其他方向点、解释文本、页面或
/// LAP。需要 `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。
[[nodiscard]] std::expected<PrimaryDirectionStarCuspSet, std::string>
primary_directions_from_fixed_stars_to_house_cusps(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options = {},
    const FixedStarPositionOptions& star_options = {});

/// 一颗固定恒星至一个七赫尔墨斯点（Lot）的一条主限弧。
///
/// `lot` 为七点之一（福、精神、爱欲、必然、勇气、胜利、复仇）；方向点取
/// `hermetic_lots(chart)` 的黄经（黄纬视为 0），按 Placidus 比例半日弧：
/// `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
/// `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；弧在 `[0,180]`，
/// `1e-9°` 内视为 0；`direct_years` 非负、`converse_years` 非正，日期按
/// `PrimaryDirectionOptions` 的时间键与 `year_days` 映射。
struct PrimaryDirectionStarLot {
    FixedStar star = FixedStar::Sirius;
    LotKind lot = LotKind::Fortune;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 固定恒星至七赫尔墨斯点的主限结果。
///
/// `directions` 按 `FixedStar` 目录顺序排列恒星、每个恒星内按 `LotKind`
/// 顺序（福、精神、爱欲、必然、勇气、胜利、复仇）排列，最多 420 条（在本命
/// 纬度不能升落或半天弧/子午距退化的恒星跳过，不产生条目）；`ramc_deg`
/// 为地方视恒星时；`frame` 回显采用的坐标口径。
struct PrimaryDirectionStarLotSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionStarLot> directions;
};

/// 由星历 provider 求六十固定恒星至七赫尔墨斯点的主限弧。
///
/// 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）
/// 与 `FixedStarPositionOptions`（默认计入太阳引力偏折）。恒星取
/// `fixed_star_position`：`InMundo` 直接使用位置的真赤道 RA/δ，
/// `InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算；方向点取
/// `hermetic_lots(chart)` 的七个黄经（黄纬视为 0），按 Placidus 比例半日弧
/// （同 `primary_directions_to_hermetic_lots`）。需要 `hermetic_lots` 的全部
/// 前提（日月水金火木土七古典、上升、宫头、地球定向、地点等）与恒星/
/// 选项校验；`hermetic_lots`、选项、本命 TDB、地球定向、地点、恒星坐标、
/// 恒星位置或七点黄经/半日弧非法时带
/// `primary directions from fixed stars to hermetic lots` 上下文报错；在本命
/// 纬度不能升落或半天弧退化的恒星跳过。只读取本命 TDB、GAST、真黄赤交角、
/// 地理经纬度、七赫尔墨斯点与各恒星的 `fixed_star_position`，不读取十曜
/// 黄纬或速度（`hermetic_lots` 所需的日、月等黄经除外）、不修改 `Chart`。
/// 只含恒星至七点，不含十曜至恒星/七点、恒星至四角点/宫头、恒星之间、
/// 其他方向点、解释文本、页面或 LAP。需要 `Qizheng::Ephemeris`，仅链接
/// `Qizheng::Core` 时不可用。
[[nodiscard]] std::expected<PrimaryDirectionStarLotSet, std::string>
primary_directions_from_fixed_stars_to_hermetic_lots(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options = {},
    const FixedStarPositionOptions& star_options = {});

/// 一颗固定恒星至一个七赫尔墨斯点的 Regiomontanus 极球法主限弧。
///
/// 方向点取 `hermetic_lots(chart)` 的七个黄经并视为黄纬 0；恒星为
/// significator、七点为 promissor。恒星与点各自先求位置圈的带符号极
/// 高度 `P = asin(Q_z/|Q|)`，再以
/// `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`，直接弧为
/// `normalize(W_{P_star}(lot) − W_{P_star}(star))`，逆向弧为
/// `normalize(W_{P_lot}(star) − W_{P_lot}(lot))`。两弧均在 `[0,360)`，
/// 不必互补；1e-9° 内的弧视为 0；`direct_years` 非负、
/// `converse_years` 非正（精确时均为 0），日期按同一时间键映射。
struct PrimaryDirectionRegiomontanusStarLot {
    FixedStar star = FixedStar::Sirius;
    LotKind lot = LotKind::Fortune;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 固定恒星至七赫尔墨斯点的 Regiomontanus 极球法主限结果。
///
/// `directions` 按 `FixedStar` 目录顺序排列恒星、每个恒星内按 `LotKind`
/// 顺序（福、精神、爱欲、必然、勇气、胜利、复仇）排列，最多 420 条
/// （位置圈极或斜升坐标无定义的恒星/星对被跳过，不产生条目）；
/// `ramc_deg` 为地方视恒星时；`frame` 回显采用的坐标口径。
struct PrimaryDirectionRegiomontanusStarLotSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionRegiomontanusStarLot> directions;
};

/// 由星历 provider 求六十固定恒星至七赫尔墨斯点的 Regiomontanus 极球法
/// 主限弧。
///
/// 恒星位置取 `fixed_star_position(provider, star, chart.request.jd_tdb,
/// star_options)`；`InMundo` 使用恒星视黄经与视黄纬，`InZodiaco` 只用
/// 视黄经（黄纬视为 0）；方向点取 `hermetic_lots(chart)` 的七个黄经并
/// 视为黄纬 0。需要 `primary_directions` 的全部前提与 `hermetic_lots`
/// 的全部前提（含太阳黄纬须有限）；七点位置圈极或自身斜升坐标无定义时
/// 带点名报错；恒星的位置圈极或自身斜升坐标无定义时跳过，恒星与七点的
/// 交叉斜升坐标无定义时跳过该星对；结果按 `star`（`FixedStar` 目录
/// 顺序）→`lot`（`LotKind` 顺序）排列，最多 420 条。不读取速度、
/// `Chart::aspects` 或 GMST，不修改 `Chart`、既有主限 API、盘种或界面。
/// 不包含其他方向点、其他半日弧体系、其他时间键、解释文本、页面或 LAP。
/// 需要 `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。见
/// [ADR-0540](../../docs/adr/0540-western-regiomontanus-fixed-stars-to-lots.md)。
[[nodiscard]] std::expected<PrimaryDirectionRegiomontanusStarLotSet, std::string>
primary_directions_from_fixed_stars_to_hermetic_lots_regiomontanus(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options = {},
    const FixedStarPositionOptions& star_options = {});

/// 一颗固定恒星至一个辅助点的 Regiomontanus 极球法主限弧。
///
/// 方向点取 `auxiliary_points(chart)` 的四个黄经（宿命点、反宿命点、
/// 东升点、西降点）并视为黄纬 0；恒星为 significator、辅助点为
/// promissor。恒星与点各自先求位置圈的带符号极高度
/// `P = asin(Q_z/|Q|)`，再以
/// `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`，直接弧为
/// `normalize(W_{P_star}(point) − W_{P_star}(star))`，逆向弧为
/// `normalize(W_{P_point}(star) − W_{P_point}(point))`。两弧均在
/// `[0,360)`，不必互补；1e-9° 内的弧视为 0；`direct_years` 非负、
/// `converse_years` 非正（精确时均为 0），日期按同一时间键映射。
struct PrimaryDirectionRegiomontanusStarAuxiliaryPoint {
    FixedStar star = FixedStar::Sirius;
    AuxiliaryPointKind point = AuxiliaryPointKind::Vertex;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 固定恒星至四辅助点的 Regiomontanus 极球法主限结果。
///
/// `directions` 按 `FixedStar` 目录顺序排列恒星、每个恒星内按
/// `AuxiliaryPointKind` 顺序（宿命点、反宿命点、东升点、西降点）排列，
/// 最多 240 条（位置圈极或斜升坐标无定义的恒星/星对被跳过，不产生条目）；
/// `ramc_deg` 为地方视恒星时；`frame` 回显采用的坐标口径。
struct PrimaryDirectionRegiomontanusStarAuxiliaryPointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionRegiomontanusStarAuxiliaryPoint>
        directions;
};

/// 由星历 provider 求六十固定恒星至四辅助点的 Regiomontanus 极球法主限弧。
///
/// 恒星位置取 `fixed_star_position(provider, star, chart.request.jd_tdb,
/// star_options)`；`InMundo` 使用恒星视黄经与视黄纬，`InZodiaco` 只用
/// 视黄经（黄纬视为 0）；方向点取 `auxiliary_points(chart)` 的四个黄经并
/// 视为黄纬 0。需要 `primary_directions` 的全部前提与 `auxiliary_points`
/// 的全部前提；辅助点的位置圈极或自身斜升坐标无定义时带点名报错；
/// 恒星的位置圈极或自身斜升坐标无定义时跳过，恒星与辅助点的交叉斜升
/// 坐标无定义时跳过该星对；结果按 `star`（`FixedStar` 目录顺序）→`point`
/// （`AuxiliaryPointKind` 顺序）排列，最多 240 条。不读取速度、
/// `Chart::aspects` 或 GMST，不修改 `Chart`、既有主限 API、盘种或界面。
/// 不包含其他方向点、其他半日弧体系、其他时间键、解释文本、页面或 LAP。
/// 需要 `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。见
/// [ADR-0541](../../docs/adr/0541-western-regiomontanus-fixed-stars-to-auxiliary-points.md)。
[[nodiscard]] std::expected<
    PrimaryDirectionRegiomontanusStarAuxiliaryPointSet, std::string>
primary_directions_from_fixed_stars_to_auxiliary_points_regiomontanus(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options = {},
    const FixedStarPositionOptions& star_options = {});

/// 一颗固定恒星至一个辅助点（宿命点/反宿命点/东升点/西降点）的主限弧。
///
/// `point` 为 `AuxiliaryPointKind` 之一；方向点取 `auxiliary_points(chart)`
/// 的黄经（黄纬视为 0），按 Placidus 比例半日弧：
/// `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
/// `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；弧在 `[0,180]`，
/// `1e-9°` 内视为 0；`direct_years` 非负、`converse_years` 非正，日期按
/// `PrimaryDirectionOptions` 的时间键与 `year_days` 映射。
struct PrimaryDirectionStarAuxiliaryPoint {
    FixedStar star = FixedStar::Sirius;
    AuxiliaryPointKind point = AuxiliaryPointKind::Vertex;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 固定恒星至四辅助点的主限结果。
///
/// `directions` 按 `FixedStar` 目录顺序排列恒星、每个恒星内按
/// `AuxiliaryPointKind` 顺序（宿命点、反宿命点、东升点、西降点）排列，
/// 最多 240 条（在本命纬度不能升落或半天弧/子午距退化的恒星跳过，不产生
/// 条目）；`ramc_deg` 为地方视恒星时；`frame` 回显采用的坐标口径。
struct PrimaryDirectionStarAuxiliaryPointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionStarAuxiliaryPoint> directions;
};

/// 由星历 provider 求六十固定恒星至四辅助点的主限弧。
///
/// 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）
/// 与 `FixedStarPositionOptions`（默认计入太阳引力偏折）。恒星取
/// `fixed_star_position`：`InMundo` 直接使用位置的真赤道 RA/δ，
/// `InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算；方向点取
/// `auxiliary_points(chart)` 的四个黄经（黄纬视为 0），按 Placidus 比例
/// 半日弧（同 `primary_directions_to_auxiliary_points`）。需要
/// `auxiliary_points` 的全部前提（GAST、真黄赤交角、地点、宫头等）与
/// 恒星/选项校验；`auxiliary_points`、选项、本命 TDB、地球定向、地点、
/// 恒星坐标、恒星位置或辅助点黄经/半日弧非法时带
/// `primary directions from fixed stars to auxiliary points` 上下文报错；
/// 在本命纬度不能升落或半天弧退化的恒星跳过。只读取本命 TDB、GAST、
/// 真黄赤交角、地理经纬度、四辅助点与各恒星的 `fixed_star_position`，
/// 不读取十曜黄纬或速度（`auxiliary_points` 所需的上升/中天等除外）、
/// 不修改 `Chart`。只含恒星至四辅助点，不含十曜至恒星/辅助点、恒星至
/// 四角点/宫头/七赫尔墨斯点、恒星之间、其他方向点、解释文本、页面或
/// LAP。需要 `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。
[[nodiscard]] std::expected<PrimaryDirectionStarAuxiliaryPointSet, std::string>
primary_directions_from_fixed_stars_to_auxiliary_points(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options = {},
    const FixedStarPositionOptions& star_options = {});

/// 一颗固定恒星至一个本命中点（含对点）的主限弧。
///
/// `first`/`second` 为 `MidpointAnchor` 中点对（`first < second`）；
/// `opposite` 为 false 时方向点取 `chart_midpoints` 的
/// `direct_longitude_deg`，true 时取 `opposite_longitude_deg`（黄纬均视为
/// 0）；按 Placidus 比例半日弧：`direct_arc_deg = |MD_点 − SA_点 × MD_星 /
/// SA_星|`、`converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；弧在
/// `[0,180]`，`1e-9°` 内视为 0；`direct_years` 非负、`converse_years` 非正，
/// 日期按 `PrimaryDirectionOptions` 的时间键与 `year_days` 映射。
struct PrimaryDirectionStarMidpoint {
    FixedStar star = FixedStar::Sirius;
    MidpointAnchor first = MidpointAnchor::Sun;
    MidpointAnchor second = MidpointAnchor::Moon;
    bool opposite = false;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 固定恒星至本命中点（含对点）的主限结果。
///
/// `directions` 按 `FixedStar` 目录顺序排列恒星、每个恒星内按
/// `chart_midpoints` 中点对顺序（`first < second`）、每对先 `direct` 后
/// `opposite` 排列，最多 `60 × 66 × 2 = 7920` 条（在本命纬度不能升落或
/// 半天弧/子午距退化的恒星跳过，不产生条目）；`ramc_deg` 为地方视恒星时；
/// `frame` 回显采用的坐标口径。
struct PrimaryDirectionStarMidpointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionStarMidpoint> directions;
};

/// 由星历 provider 求六十固定恒星至本命中点（含对点）的主限弧。
///
/// 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）
/// 与 `FixedStarPositionOptions`（默认计入太阳引力偏折）。恒星取
/// `fixed_star_position`：`InMundo` 直接使用位置的真赤道 RA/δ，
/// `InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算；方向点取
/// `chart_midpoints(chart)` 的 66 对中点正点与对点（黄纬视为 0），按
/// Placidus 比例半日弧（同 `primary_directions_to_midpoints`）。需要
/// `chart_midpoints` 的全部前提（十曜黄经、上升、中天与宫头有限等）与
/// 恒星/选项校验；`chart_midpoints`、选项、本命 TDB、地球定向、地点、
/// 恒星坐标、恒星位置或中点黄经/半日弧非法时带
/// `primary directions from fixed stars to midpoints` 上下文报错；在本命
/// 纬度不能升落或半天弧/子午距退化的恒星跳过。只读取本命 TDB、GAST、
/// 真黄赤交角、地理经纬度、本命中点与各恒星的 `fixed_star_position`，
/// 不读取十曜黄纬或速度（`chart_midpoints` 所需的十曜黄经/上升/中天除外）、
/// 不修改 `Chart`。只含恒星至本命中点（含对点），不含十曜至恒星/中点、
/// 恒星至四角点/宫头/七赫尔墨斯点/四辅助点、恒星之间、其他方向点、
/// 解释文本、页面或 LAP。需要 `Qizheng::Ephemeris`，仅链接
/// `Qizheng::Core` 时不可用。
[[nodiscard]] std::expected<PrimaryDirectionStarMidpointSet, std::string>
primary_directions_from_fixed_stars_to_midpoints(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options = {},
    const FixedStarPositionOptions& star_options = {});

/// 一颗固定恒星至一个映点或对映点的 Regiomontanus 极球法主限弧。
///
/// 方向点取 `antiscion_positions(chart)` 中十曜的
/// `antiscion_longitude_deg` 与 `contra_antiscion_longitude_deg`（黄纬视为
/// 0），不含上升/中天映点；`source` 为映点来源星、`kind` 区分映点与
/// 对映点，恒星为 significator、方向点为 promissor。恒星与点各自先求
/// 位置圈的带符号极高度 `P = asin(Q_z/|Q|)`，再以
/// `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`，直接弧为
/// `normalize(W_{P_star}(point) − W_{P_star}(star))`，逆向弧为
/// `normalize(W_{P_point}(star) − W_{P_point}(point))`。两弧均在
/// `[0,360)`，不必互补；1e-9° 内的弧视为 0；`direct_years` 非负、
/// `converse_years` 非正（精确时均为 0），日期按同一时间键映射。
struct PrimaryDirectionRegiomontanusStarAntiscion {
    FixedStar star = FixedStar::Sirius;
    Body source = Body::Sun;
    AntiscionKind kind = AntiscionKind::Antiscion;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 固定恒星至十曜映点与对映点的 Regiomontanus 极球法主限结果。
///
/// `directions` 按 `FixedStar` 目录顺序排列恒星、每个恒星内按 `source`
/// （`kBodyOrder`）、`kind`（映点、对映点）排列，最多 60 × 10 × 2 =
/// 1200 条（位置圈极或斜升坐标无定义的恒星/星对被跳过，不产生条目）；
/// `ramc_deg` 为地方视恒星时；`frame` 回显采用的坐标口径。
struct PrimaryDirectionRegiomontanusStarAntiscionSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionRegiomontanusStarAntiscion> directions;
};

/// 由星历 provider 求六十固定恒星至十曜映点与对映点的 Regiomontanus
/// 极球法主限弧。
///
/// 恒星位置取 `fixed_star_position(provider, star, chart.request.jd_tdb,
/// star_options)`；`InMundo` 使用恒星视黄经与视黄纬，`InZodiaco` 只用
/// 视黄经（黄纬视为 0）；方向点取 `antiscion_positions(chart)` 中十曜的
/// 映点与对映点黄经并视为黄纬 0。需要 `primary_directions` 的全部前提与
/// `antiscion_positions` 的全部前提；映点/对映点的位置圈极或自身斜升
/// 坐标无定义时带来源与类型报错；恒星的位置圈极或自身斜升坐标无定义时
/// 跳过，恒星与方向的交叉斜升坐标无定义时跳过该星对；结果按 `star`→
/// `source`→`kind` 排列，最多 1200 条。不读取速度、`Chart::aspects` 或
/// GMST，不修改 `Chart`、既有主限 API、盘种或界面。不包含其他方向点、
/// 其他半日弧体系、其他时间键、解释文本、页面或 LAP。需要
/// `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。见
/// [ADR-0542](../../docs/adr/0542-western-regiomontanus-fixed-stars-to-antiscia.md)。
[[nodiscard]] std::expected<
    PrimaryDirectionRegiomontanusStarAntiscionSet, std::string>
primary_directions_from_fixed_stars_to_antiscia_regiomontanus(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options = {},
    const FixedStarPositionOptions& star_options = {});

/// 一颗固定恒星至一个映点或对映点的主限弧。
///
/// 方向点取 `antiscion_positions(chart)` 中十曜的映点与对映点黄经，视为
/// 黄纬 0；`source` 为映点来源星，`kind` 区分映点与对映点。恒星取
/// `fixed_star_position`：`InMundo` 直接使用位置的真赤道 RA/δ，
/// `InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算；按
/// Placidus 比例半日弧：`direct_arc_deg = |MD_点 − SA_点 × MD_星 /
/// SA_星|`、`converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；弧在
/// `[0,180]`，`1e-9°` 内视为 0；`direct_years` 非负、`converse_years` 非正，
/// 日期按 `PrimaryDirectionOptions` 的时间键与 `year_days` 映射。
struct PrimaryDirectionStarAntiscion {
    FixedStar star = FixedStar::Sirius;
    Body source = Body::Sun;
    AntiscionKind kind = AntiscionKind::Antiscion;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 固定恒星至十曜映点与对映点的主限结果。
///
/// `directions` 按 `FixedStar` 目录顺序、每个恒星内按 `source`
/// （`kBodyOrder`）、`kind`（映点、对映点）排列，最多
/// 60 × 10 × 2 = 1200 条；`ramc_deg` 为地方视恒星时；`frame` 回显采用的
/// 坐标口径。
struct PrimaryDirectionStarAntiscionSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionStarAntiscion> directions;
};

/// 由星历 provider 求六十固定恒星至十曜映点与对映点（含对点）的主限弧。
///
/// 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）
/// 与 `FixedStarPositionOptions`（默认计入太阳引力偏折）。方向点取
/// `antiscion_positions(chart)` 中十曜的 `antiscion_longitude_deg` 与
/// `contra_antiscion_longitude_deg`（黄纬视为 0），不含上升/中天映点；
/// 需要 `antiscion_positions` 的全部前提（十曜与上升/中天黄经有限、宫头
/// 覆盖映点与对映点）以及恒星位置前提；`antiscion_positions`、选项、TDB、
/// GAST、交角、地点、恒星坐标或映点半日弧非法时带
/// `primary directions from fixed stars to antiscia` 上下文报错；在本命
/// 纬度不能升落或半天弧/子午距退化的恒星跳过。只读取本命 TDB、GAST、
/// 真黄赤交角、地理经纬度、十曜映点与各恒星的 `fixed_star_position`，
/// 不读取十曜黄纬或速度（`antiscion_positions` 所需的黄经与宫头除外）、
/// 不修改 `Chart`。只含恒星至十曜映点与对映点，不含上升/中天或宫头映点、
/// 十曜至恒星/映点、恒星至四角点/宫头/七赫尔墨斯点/四辅助点/中点、
/// 恒星之间、其他方向点、解释文本、页面或 LAP。需要
/// `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。
[[nodiscard]] std::expected<PrimaryDirectionStarAntiscionSet, std::string>
primary_directions_from_fixed_stars_to_antiscia(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options = {},
    const FixedStarPositionOptions& star_options = {});

/// 一颗固定恒星至一个宫头映点或对映点的 Regiomontanus 极球法主限弧。
///
/// 方向点取 `house_cusp_antiscia(chart)` 的十二宫头（1..12）映点与对映点
/// 黄经并视为黄纬 0；`house` 为来源宫头（1..12），`kind` 区分映点与
/// 对映点，恒星为 significator、方向点为 promissor。恒星与点各自先求
/// 位置圈的带符号极高度 `P = asin(Q_z/|Q|)`，再以
/// `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`，直接弧为
/// `normalize(W_{P_star}(point) − W_{P_star}(star))`，逆向弧为
/// `normalize(W_{P_point}(star) − W_{P_point}(point))`。两弧均在
/// `[0,360)`，不必互补；1e-9° 内的弧视为 0；`direct_years` 非负、
/// `converse_years` 非正（精确时均为 0），日期按同一时间键映射。
struct PrimaryDirectionRegiomontanusStarHouseCuspAntiscion {
    FixedStar star = FixedStar::Sirius;
    std::uint8_t house = 1;
    AntiscionKind kind = AntiscionKind::Antiscion;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 固定恒星至十二宫头映点与对映点的 Regiomontanus 极球法主限结果。
///
/// `directions` 按 `FixedStar` 目录顺序排列恒星、每个恒星内按 `house`
/// （1..12）、`kind`（映点、对映点）排列，最多 60 × 12 × 2 = 1440 条
/// （位置圈极或斜升坐标无定义的恒星/星对被跳过，不产生条目）；`ramc_deg`
/// 为地方视恒星时；`frame` 回显采用的坐标口径。
struct PrimaryDirectionRegiomontanusStarHouseCuspAntiscionSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionRegiomontanusStarHouseCuspAntiscion>
        directions;
};

/// 由星历 provider 求六十固定恒星至十二宫头映点与对映点的 Regiomontanus
/// 极球法主限弧。
///
/// 恒星位置取 `fixed_star_position(provider, star, chart.request.jd_tdb,
/// star_options)`；`InMundo` 使用恒星视黄经与视黄纬，`InZodiaco` 只用
/// 视黄经（黄纬视为 0）；方向点取 `house_cusp_antiscia(chart)` 的十二宫头
/// 映点与对映点黄经并视为黄纬 0。需要 `primary_directions` 的全部前提与
/// `house_cusp_antiscia` 的全部前提；宫头映点/对映点的位置圈极或自身斜升
/// 坐标无定义时带宫头号与类型报错；恒星的位置圈极或自身斜升坐标无定义时
/// 跳过，恒星与方向的交叉斜升坐标无定义时跳过该星对；结果按 `star`→
/// `house`→`kind` 排列，最多 1440 条。不读取速度、`Chart::aspects` 或
/// GMST，不修改 `Chart`、既有主限 API、盘种或界面。不包含其他方向点、
/// 其他半日弧体系、其他时间键、解释文本、页面或 LAP。需要
/// `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。见
/// [ADR-0543](../../docs/adr/0543-western-regiomontanus-fixed-stars-to-house-cusp-antiscia.md)。
[[nodiscard]] std::expected<
    PrimaryDirectionRegiomontanusStarHouseCuspAntiscionSet, std::string>
primary_directions_from_fixed_stars_to_house_cusp_antiscia_regiomontanus(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options = {},
    const FixedStarPositionOptions& star_options = {});

/// 一颗固定恒星至一个宫头映点或对映点的主限弧。
///
/// 方向点取 `house_cusp_antiscia(chart)` 的十二宫头（1..12）映点与对映点
/// 黄经，视为黄纬 0；`house` 为来源宫头（1..12），`kind` 区分映点与对映点。
/// 恒星取 `fixed_star_position`：`InMundo` 直接使用位置的真赤道 RA/δ，
/// `InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算；按
/// Placidus 比例半日弧：`direct_arc_deg = |MD_点 − SA_点 × MD_星 /
/// SA_星|`、`converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；弧在
/// `[0,180]`，`1e-9°` 内视为 0；`direct_years` 非负、`converse_years` 非正，
/// 日期按 `PrimaryDirectionOptions` 的时间键与 `year_days` 映射。
struct PrimaryDirectionStarHouseCuspAntiscion {
    FixedStar star = FixedStar::Sirius;
    std::uint8_t house = 1;
    AntiscionKind kind = AntiscionKind::Antiscion;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 固定恒星至十二宫头映点与对映点的主限结果。
///
/// `directions` 按 `FixedStar` 目录顺序、每个恒星内按 `house`（1..12）、
/// `kind`（映点、对映点）排列，最多 60 × 12 × 2 = 1440 条；`ramc_deg` 为
/// 地方视恒星时；`frame` 回显采用的坐标口径。
struct PrimaryDirectionStarHouseCuspAntiscionSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionStarHouseCuspAntiscion> directions;
};

/// 由星历 provider 求六十固定恒星至十二宫头映点与对映点的主限弧。
///
/// 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）
/// 与 `FixedStarPositionOptions`（默认计入太阳引力偏折）。方向点取
/// `house_cusp_antiscia(chart)` 的 `antiscion_longitude_deg` 与
/// `contra_antiscion_longitude_deg`（黄纬视为 0）；需要
/// `house_cusp_antiscia` 的全部前提（十二宫头有限并覆盖全部映点/对映点）
/// 以及恒星位置前提；`house_cusp_antiscia`、选项、TDB、GAST、交角、地点、
/// 恒星坐标或宫头映点半日弧非法时带
/// `primary directions from fixed stars to house cusp antiscia` 上下文
/// 报错；在本命纬度不能升落或半天弧/子午距退化的恒星跳过。只读取本命
/// TDB、GAST、真黄赤交角、地理经纬度、宫头映点与各恒星的
/// `fixed_star_position`，不读取十曜黄纬或速度（`house_cusp_antiscia`
/// 所需的宫头除外）、不修改 `Chart`。只含恒星至十二宫头映点与对映点，不含
/// 十曜至恒星/宫头映点、恒星至四角点/宫头/七赫尔墨斯点/四辅助点/中点/
/// 十曜映点、恒星之间、其他方向点、解释文本、页面或 LAP。需要
/// `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。
[[nodiscard]] std::expected<PrimaryDirectionStarHouseCuspAntiscionSet, std::string>
primary_directions_from_fixed_stars_to_house_cusp_antiscia(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options = {},
    const FixedStarPositionOptions& star_options = {});

/// 一颗固定恒星至一个月球虚点（交点、莉莉丝、近地点）的主限弧。
///
/// 方向点取 `lunar_point_positions(provider, chart.request.jd_tdb,
/// chart.houses, node_model)` 的六个黄经并视为黄纬 0；`point` 区分北交点、
/// 南交点、平莉莉丝、真莉莉丝、平近地点与真近地点。恒星取
/// `fixed_star_position`：`InMundo` 直接使用位置的真赤道 RA/δ，
/// `InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算；按
/// Placidus 比例半日弧：`direct_arc_deg = |MD_点 − SA_点 × MD_星 /
/// SA_星|`、`converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；弧在
/// `[0,180]`，`1e-9°` 内视为 0；`direct_years` 非负、`converse_years` 非正，
/// 日期按 `PrimaryDirectionOptions` 的时间键与 `year_days` 映射。
struct PrimaryDirectionStarLunarPoint {
    FixedStar star = FixedStar::Sirius;
    LunarPointKind point = LunarPointKind::NorthNode;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 固定恒星至六月球虚点的主限结果。
///
/// `directions` 按 `FixedStar` 目录顺序、每个恒星内按 `LunarPointKind` 顺序
/// （北交点、南交点、平莉莉丝、真莉莉丝、平近地点、真近地点）排列，最多
/// 60 × 6 = 360 条；`ramc_deg` 为地方视恒星时；`frame` 与 `node_model` 回显
/// 采用的坐标口径与交点取法。
struct PrimaryDirectionStarLunarPointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    NodeModel node_model = NodeModel::TrueNode;
    std::vector<PrimaryDirectionStarLunarPoint> directions;
};

/// 由星历 provider 求六十固定恒星至六月球虚点的主限弧。
///
/// 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）
/// 与 `FixedStarPositionOptions`（默认计入太阳引力偏折）。方向点取
/// `lunar_point_positions(provider, chart.request.jd_tdb, chart.houses,
/// node_model)` 的北/南交点、平/真莉莉丝与平/真近地点黄经（黄纬视为 0），
/// `node_model` 显式选择真/平交点；需要 `lunar_point_positions` 的全部前提
/// （provider 在 TDB 与 TDB ± 0.5 天三次调用、六点黄经与宫头有限并覆盖六点、
/// `node_model` 合法）以及恒星位置前提；`lunar_point_positions`、选项、
/// TDB、GAST、交角、地点、恒星坐标或虚点半日弧非法时带
/// `primary directions from fixed stars to lunar points` 上下文报错；在本命
/// 纬度不能升落或半天弧/子午距退化的恒星跳过。只读取本命 TDB、GAST、
/// 真黄赤交角、地理经纬度、六月球虚点与各恒星的 `fixed_star_position`，
/// 不读取十曜黄纬或速度、不修改 `Chart`。只含恒星至六月球虚点，不含十曜
/// 至恒星/虚点、恒星至四角点/宫头/七赫尔墨斯点/四辅助点/中点/十曜映点/
/// 宫头映点、恒星之间、其他方向点、解释文本、页面或 LAP。需要
/// `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。
[[nodiscard]] std::expected<PrimaryDirectionStarLunarPointSet, std::string>
primary_directions_from_fixed_stars_to_lunar_points(
    const EphemerisProvider& provider,
    const Chart& chart,
    NodeModel node_model,
    const PrimaryDirectionOptions& options = {},
    const FixedStarPositionOptions& star_options = {});

/// 一颗固定恒星至一个月球虚点的 Regiomontanus 极球法主限弧。
///
/// 方向点取 `lunar_point_positions(provider, chart.request.jd_tdb,
/// chart.houses, node_model)` 的六个黄经（北交点、南交点、平莉莉丝、
/// 真莉莉丝、平近地点、真近地点）并视为黄纬 0；恒星为 significator、
/// 虚点为 promissor。恒星与点各自先求位置圈的带符号极高度
/// `P = asin(Q_z/|Q|)`，再以
/// `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`，直接弧为
/// `normalize(W_{P_star}(point) − W_{P_star}(star))`，逆向弧为
/// `normalize(W_{P_point}(star) − W_{P_point}(point))`。两弧均在
/// `[0,360)`，不必互补；1e-9° 内的弧视为 0；`direct_years` 非负、
/// `converse_years` 非正（精确时均为 0），日期按同一时间键映射。
struct PrimaryDirectionRegiomontanusStarLunarPoint {
    FixedStar star = FixedStar::Sirius;
    LunarPointKind point = LunarPointKind::NorthNode;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 固定恒星至六月球虚点的 Regiomontanus 极球法主限结果。
///
/// `directions` 按 `FixedStar` 目录顺序排列恒星、每个恒星内按
/// `LunarPointKind` 顺序（北交点、南交点、平莉莉丝、真莉莉丝、平近地点、
/// 真近地点）排列，最多 60 × 6 = 360 条（位置圈极或斜升坐标无定义的
/// 恒星/星对被跳过，不产生条目）；`ramc_deg` 为地方视恒星时；`frame` 与
/// `node_model` 回显采用的坐标口径与交点取法。
struct PrimaryDirectionRegiomontanusStarLunarPointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    NodeModel node_model = NodeModel::TrueNode;
    std::vector<PrimaryDirectionRegiomontanusStarLunarPoint> directions;
};

/// 由星历 provider 求六十固定恒星至六月球虚点的 Regiomontanus 极球法
/// 主限弧。
///
/// 恒星位置取 `fixed_star_position(provider, star, chart.request.jd_tdb,
/// star_options)`；`InMundo` 使用恒星视黄经与视黄纬，`InZodiaco` 只用
/// 视黄经（黄纬视为 0）；方向点取 `lunar_point_positions(provider,
/// chart.request.jd_tdb, chart.houses, node_model)` 的六个黄经并视为黄纬 0；
/// `node_model` 显式选择真/平交点。需要 `primary_directions` 的全部前提与
/// `lunar_point_positions` 的全部前提（provider 在 TDB 与 TDB ± 0.5 天三次
/// 调用、六点黄经与宫头有限并覆盖六点、`node_model` 合法）；六点的位置圈
/// 极或自身斜升坐标无定义时带点名报错；恒星的位置圈极或自身斜升坐标无
/// 定义时跳过，恒星与虚点的交叉斜升坐标无定义时跳过该星对；结果按
/// `star`→`point` 排列，最多 360 条。不读取速度、`Chart::aspects` 或
/// GMST，不修改 `Chart`、既有主限 API、盘种或界面。不包含其他方向点、
/// 其他半日弧体系、其他时间键、解释文本、页面或 LAP。需要
/// `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。见
/// [ADR-0544](../../docs/adr/0544-western-regiomontanus-fixed-stars-to-lunar-points.md)。
[[nodiscard]] std::expected<
    PrimaryDirectionRegiomontanusStarLunarPointSet, std::string>
primary_directions_from_fixed_stars_to_lunar_points_regiomontanus(
    const EphemerisProvider& provider,
    const Chart& chart,
    NodeModel node_model,
    const PrimaryDirectionOptions& options = {},
    const FixedStarPositionOptions& star_options = {});

/// 一颗固定恒星至一个本命中点极点的 Regiomontanus 极球法主限弧。
///
/// 方向点取 `chart_midpoints(chart)` 的 66 对中点：每个中点对取
/// `direct_longitude_deg`（`opposite=false`）与
/// `opposite_longitude_deg`（`opposite=true`），均视为黄纬 0；`first`/
/// `second` 为中点锚点，恒星为 significator、方向点为 promissor。恒星与
/// 点各自先求位置圈的带符号极高度 `P = asin(Q_z/|Q|)`，再以
/// `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`，直接弧为
/// `normalize(W_{P_star}(point) − W_{P_star}(star))`，逆向弧为
/// `normalize(W_{P_point}(star) − W_{P_point}(point))`。两弧均在
/// `[0,360)`，不必互补；1e-9° 内的弧视为 0；`direct_years` 非负、
/// `converse_years` 非正（精确时均为 0），日期按同一时间键映射。
struct PrimaryDirectionRegiomontanusStarMidpoint {
    FixedStar star = FixedStar::Sirius;
    MidpointAnchor first = MidpointAnchor::Sun;
    MidpointAnchor second = MidpointAnchor::Moon;
    bool opposite = false;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 固定恒星至本命中点的 Regiomontanus 极球法主限结果。
///
/// `directions` 按 `FixedStar` 目录顺序排列恒星、每个恒星内按
/// `chart_midpoints` 的中点对顺序（`first < second`）、每对先 `direct` 后
/// `opposite` 排列，最多 60 × 66 × 2 = 7920 条（位置圈极或斜升坐标无定义
/// 的恒星/星对被跳过，不产生条目）；`ramc_deg` 为地方视恒星时；`frame`
/// 回显采用的坐标口径。
struct PrimaryDirectionRegiomontanusStarMidpointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionRegiomontanusStarMidpoint> directions;
};

/// 由星历 provider 求六十固定恒星至本命中点（含对点）的 Regiomontanus
/// 极球法主限弧。
///
/// 恒星位置取 `fixed_star_position(provider, star, chart.request.jd_tdb,
/// star_options)`；`InMundo` 使用恒星视黄经与视黄纬，`InZodiaco` 只用
/// 视黄经（黄纬视为 0）；方向点取 `chart_midpoints(chart)` 的 66 对中点
/// 正点与对点黄经并视为黄纬 0。需要 `primary_directions` 的全部前提与
/// `chart_midpoints` 的全部前提；中点方向点的位置圈极或自身斜升坐标无
/// 定义时带锚点对报错；恒星的位置圈极或自身斜升坐标无定义时跳过，恒星与
/// 方向的交叉斜升坐标无定义时跳过该星对；结果按 `star`→中点对→极点排列，
/// 最多 7920 条。不读取速度、`Chart::aspects` 或 GMST，不修改 `Chart`、
/// 既有主限 API、盘种或界面。不包含扩展中点、其他方向点、其他半日弧
/// 体系、其他时间键、解释文本、页面或 LAP。需要 `Qizheng::Ephemeris`，
/// 仅链接 `Qizheng::Core` 时不可用。见
/// [ADR-0545](../../docs/adr/0545-western-regiomontanus-fixed-stars-to-midpoints.md)。
[[nodiscard]] std::expected<
    PrimaryDirectionRegiomontanusStarMidpointSet, std::string>
primary_directions_from_fixed_stars_to_midpoints_regiomontanus(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options = {},
    const FixedStarPositionOptions& star_options = {});

/// 两颗固定恒星之间的一条 Regiomontanus 极球法主限弧。
///
/// `significator` 与 `promissor` 均为 `FixedStar`（按枚举顺序给出，不要求
/// `significator < promissor`）；significator 为被推动星、promissor 为
/// 方向点。两星各自先求位置圈的带符号极高度 `P = asin(Q_z/|Q|)`，再以
/// `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`，直接弧为
/// `normalize(W_{P_significator}(promissor) − W_{P_significator}(significator))`，
/// 逆向弧为
/// `normalize(W_{P_promissor}(significator) − W_{P_promissor}(promissor))`。
/// 两弧均在 `[0,360)`，不必互补；1e-9° 内的弧视为 0；`direct_years` 非负、
/// `converse_years` 非正（精确时均为 0），日期按同一时间键映射。
struct PrimaryDirectionRegiomontanusStarPair {
    FixedStar significator = FixedStar::Sirius;
    FixedStar promissor = FixedStar::Sirius;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 固定恒星两两之间的 Regiomontanus 极球法主限结果。
///
/// `directions` 按 `FixedStar` 目录顺序排列 significator、再按目录顺序排列
/// promissor 并跳过同一恒星，最多 3540 条（60 × 59；位置圈极或斜升坐标
/// 无定义的星对跳过，不产生条目）；`ramc_deg` 为地方视恒星时；`frame`
/// 回显采用的坐标口径。
struct PrimaryDirectionRegiomontanusStarPairSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionRegiomontanusStarPair> directions;
};

/// 由星历 provider 求六十固定恒星两两之间的 Regiomontanus 极球法主限弧。
///
/// 恒星位置取 `fixed_star_position(provider, star, chart.request.jd_tdb,
/// star_options)`；`InMundo` 使用恒星视黄经与视黄纬，`InZodiaco` 只用
/// 视黄经（黄纬视为 0）；对每对有序 `(significator, promissor)`
/// （`significator != promissor`）求正逆弧、年数与符号 TDB。需要
/// `primary_directions` 的全部前提与每颗恒星的 `fixed_star_position`
/// 成功返回；恒星的位置圈极或自身斜升坐标无定义时跳过该恒星，两星交叉
/// 斜升坐标无定义时跳过该星对；结果按 significator→promissor 排列，最多
/// 3540 条。不读取速度、`Chart::aspects` 或 GMST，不修改 `Chart`、既有
/// 主限 API、盘种或界面。不包含十曜至恒星、恒星至其他方向点、其他半日弧
/// 体系、其他时间键、解释文本、页面或 LAP。需要 `Qizheng::Ephemeris`，
/// 仅链接 `Qizheng::Core` 时不可用。见
/// [ADR-0546](../../docs/adr/0546-western-regiomontanus-fixed-stars-between.md)。
[[nodiscard]] std::expected<
    PrimaryDirectionRegiomontanusStarPairSet, std::string>
primary_directions_between_fixed_stars_regiomontanus(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options = {},
    const FixedStarPositionOptions& star_options = {});

/// 一颗固定恒星至一个宫头的 Regiomontanus 极球法主限弧。
///
/// 角宫头（1 上升、4 天底、7 下降、10 中天）沿用与
/// `primary_directions_from_fixed_stars` 相同的角点弧（恒星以真赤道 RA/δ
/// 与斜升/斜降坐标求弧，直接/逆向非精确时互补 360°）；其余八个宫头取
/// `HouseCusps::cusp_longitudes_deg[house-1]` 的黄经并视为黄纬 0，按
/// Regiomontanus 极球法求弧（与 `primary_directions_to_house_cusps_regiomontanus`
/// 相同）。恒星为 significator、宫头为 promissor，直接/逆向弧均在
/// `[0,360)` 且不必互补（角宫头除外），1e-9° 内视为 0；`direct_years` 非负、
/// `converse_years` 非正（精确时均为 0），日期按同一时间键映射。
struct PrimaryDirectionRegiomontanusStarCusp {
    FixedStar star = FixedStar::Sirius;
    std::uint8_t house = 1;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 固定恒星至十二宫头的 Regiomontanus 极球法主限结果。
///
/// `directions` 按 `FixedStar` 目录顺序排列恒星、每个恒星内按宫头 1..12
/// 排列，最多 720 条（位置圈极或斜升坐标无定义的恒星/星对被跳过，不产生
/// 条目）；`ramc_deg` 为地方视恒星时；`frame` 回显采用的坐标口径。
struct PrimaryDirectionRegiomontanusStarCuspSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionRegiomontanusStarCusp> directions;
};

/// 由星历 provider 求六十固定恒星至十二宫头的 Regiomontanus 极球法主限弧。
///
/// 恒星位置取 `fixed_star_position(provider, star, chart.request.jd_tdb,
/// star_options)`；`InMundo` 使用恒星视黄经与视黄纬，`InZodiaco` 只用
/// 视黄经（黄纬视为 0）。角度弧由恒星真赤道 RA/δ 与真黄赤交角求
/// `AD = asin(tan φ tan δ)`、`OA = RA − AD`、`OD = RA + AD`；非角宫头以
/// 黄经点求位置圈极与斜升坐标。需要 `primary_directions` 的全部前提与
/// 每颗恒星的 `fixed_star_position` 成功返回；非角宫头的位置圈极或自身
/// 斜升坐标无定义时带宫头号报错；恒星的位置圈极/自身斜升坐标或 AD 无
/// 定义时跳过该恒星，非角宫头的交叉斜升坐标无定义时跳过该宫头；结果按
/// `star`→`house` 排列，最多 720 条。不读取速度、`Chart::aspects` 或
/// GMST，不修改 `Chart`、既有主限 API、盘种或界面。不包含其他方向点、
/// 其他半日弧体系、其他时间键、解释文本、页面或 LAP。需要
/// `Qizheng::Ephemeris`，仅链接 `Qizheng::Core` 时不可用。见
/// [ADR-0547](../../docs/adr/0547-western-regiomontanus-fixed-stars-to-house-cusps.md)。
[[nodiscard]] std::expected<
    PrimaryDirectionRegiomontanusStarCuspSet, std::string>
primary_directions_from_fixed_stars_to_house_cusps_regiomontanus(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options = {},
    const FixedStarPositionOptions& star_options = {});

}  // namespace qizheng::western
