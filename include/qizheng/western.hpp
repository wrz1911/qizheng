#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "qizheng/ayanamsa_types.hpp"
#include "qizheng/ephemeris.hpp"
#include "qizheng/geo.hpp"
#include "qizheng/sidereal.hpp"

namespace qizheng::western {

/// 西洋占星十二宫。
inline constexpr std::size_t kHouseCount = 12;

/// 已实现的宫位制；其余宫制后续显式加入，不用未说明含义的开关。
enum class HouseSystem : std::uint8_t {
    Placidus,
    WholeSign,
    Porphyry,
    Equal,
    Alcabitius,
    Campanus,
    Regiomontanus,
    Koch,
    EqualMC,
    Morinus,
    Topocentric,
    Vehlow,
    Meridian,
    PullenSD,
    PullenSR,
    Sripati,
    Krusinski,
    SavardA,
    Carter,
    Apc,
    NaturalGradient,
    Horizontal,
    SunshineTreindl,
    SunshineMakransky,
};

/// 上升与中天的黄经。
struct Angles {
    double ascendant_deg = 0.0;
    double midheaven_deg = 0.0;
};

/// 十二宫宫头黄经，按第一宫到第十二宫排列。
///
/// 对 Placidus、Porphyry、Alcabitius、Campanus、Regiomontanus、Koch、
/// Topocentric，宫头 1 与 10 分别是上升与中天；Equal 的第 1 宫头取上升但
/// 第 10 宫头不保证与中天重合；整宫制的宫头是宫头所在星座的起点；
/// Equal(MC) 的第 10 宫头取中天而第 1 宫头不保证与上升重合；
/// Morinus 的宫头由天赤道投影得到，两者都不保证重合；Vehlow 是等宫
/// 变体，上升点落在第一宫中间（宫头 1 = 上升 − 15°），每宫 30°；
/// Meridian（Axial Rotation）把天赤道从本地恒星时起每 30° 分十二段并
/// 以时圈投影到黄道，宫头 10 取中天、宫头 1 是赤道上升点，不保证与
/// 真上升重合，且不依赖地理纬度；PullenSD 与 PullenSR 在上升/中天
/// 之间的黄道象限内按正弦宫宽律分配三宫宽度（较小象限压缩、较大
/// 象限扩张，宫宽分别为等差或等比），宫头 1/4/7/10 仍取上升、天底、
/// 下降与中天；Sripati 以 Porphyry 宫头为各宫中心、相邻 Porphyry 宫头的
/// 中点为宫头，因此宫头 1/10 不保证与上升/中天重合，而上升与中天分别
/// 落在第 1、10 宫内部；Krusinski 把过上升点与天顶的大圆（垂直圈）从
/// 上升点起每 30° 分为十二段（向天顶为正，天顶为 90°），各分点沿时圈
/// 投到黄道：宫头 1 = 上升、宫头 12/11 = 沿大圆 +30°/+60°、宫头 10 =
/// 中天（天顶投影）、宫头 2/3 = 沿大圆 −30°/−60°，其余为对宫加 180°；
/// 四角点顺序退化时返回错误；Savard-A 以卯酉圈上赤纬为纬度 2/3 与 1/3
/// 的分点为锚点（东侧与西侧镜像），过锚点与地平圈南北点的位置圈与黄道
/// 相交得宫头 11/12（东侧）与 3/2（西侧镜像），其余对宫加 180°，宫头
/// 1/10 取上升与中天，四角点顺序退化时同样返回错误；Carter
/// （Poli-Equatorial）在赤道以上升点赤经为起点按赤经每 30° 等分十二宫头，
/// 各分点沿时圈投到黄道，宫头 1 取上升、宫头 7 为其对宫，宫头 10 不一定
/// 与中天重合。
struct HouseCusps {
    std::array<double, kHouseCount> cusp_longitudes_deg{};
};

/// 西洋本命盘使用的十曜，顺序固定为日、月、水、金、火、木、土、天、海、冥。
inline constexpr std::size_t kBodyCount = 10;
inline constexpr std::array<Body, kBodyCount> kBodyOrder = {
    Body::Sun,     Body::Moon,   Body::Mercury, Body::Venus,
    Body::Mars,    Body::Jupiter, Body::Saturn,  Body::Uranus,
    Body::Neptune, Body::Pluto,
};
/// 十曜、上升与中天共 12 个通用锚点。
inline constexpr std::size_t kChartPointCount = kBodyCount + 2;

/// 热带黄道十二星座，从白羊起每 30° 一个。
enum class ZodiacSign : std::uint8_t {
    Aries,
    Taurus,
    Gemini,
    Cancer,
    Leo,
    Virgo,
    Libra,
    Scorpio,
    Sagittarius,
    Capricorn,
    Aquarius,
    Pisces,
};

inline constexpr std::size_t kZodiacSignCount = 12;

/// 某一度黄经所在的星座与星座内度数。
struct ZodiacPosition {
    ZodiacSign sign = ZodiacSign::Aries;
    /// 从该星座 0° 量起的度数，[0, 30)。
    double degree_in_sign = 0.0;
};

/// 星座的中文名（如“白羊”）与稳定 ASCII 标识（如“aries”）。
[[nodiscard]] std::string_view zodiac_sign_name(ZodiacSign sign) noexcept;
[[nodiscard]] std::string_view zodiac_sign_id(ZodiacSign sign) noexcept;

/// 把（通常为视）黄经换算为热带星座与星座内度数。
[[nodiscard]] std::expected<ZodiacPosition, std::string>
zodiac_position(double longitude_deg);

/// 西洋本命盘的相位类型。
///
/// 前五项是原有主要相位；后六项是可选次相位，默认不启用（见
/// `AspectOrbs` 中对应的可选容许度）。新增项追加在末尾，以保持既有
/// 枚举值不变。
enum class AspectKind : std::uint8_t {
    Conjunction,  // 合相 0°
    Sextile,      // 六合 60°
    Square,       // 刑相 90°
    Trine,        // 拱相 120°
    Opposition,   // 冲相 180°
    SemiSextile,  // 半六合 30°
    SemiSquare,   // 半刑 45°
    Quintile,     // 五分相 72°
    Sesquiquadrate,  // 补八分相 135°
    Biquintile,   // 补五分相 144°
    Quincunx,     // 梅花相 150°
};

[[nodiscard]] std::string_view aspect_name(AspectKind kind) noexcept;

/// 某条相位在目标时刻是入相、出相还是不趋近/不远离。
enum class AspectApplication : std::uint8_t {
    Applying,
    Separating,
    Neither,
};

/// 入相/出相名称：“入相”“出相”“无”；无效枚举返回空串。
[[nodiscard]] std::string_view
aspect_application_name(AspectApplication application) noexcept;

/// 相位的容许度（orb），单位度；由调用方显式提供，默认值只是入口选项，
/// 不是隐式全局偏好。主相位使用 double 字段，始终启用；次相位使用
/// optional 字段，默认空（不启用），赋非负值后参与匹配与相位搜索。
struct AspectOrbs {
    double conjunction_deg = 8.0;
    double sextile_deg = 6.0;
    double square_deg = 7.0;
    double trine_deg = 7.0;
    double opposition_deg = 8.0;
    std::optional<double> semi_sextile_deg;
    std::optional<double> semi_square_deg;
    std::optional<double> quintile_deg;
    std::optional<double> sesquiquadrate_deg;
    std::optional<double> biquintile_deg;
    std::optional<double> quincunx_deg;
};

/// 两颗星曜之间的一条相位；`orb_deg` 是实际角距与精确相位角的绝对差。
struct Aspect {
    Body first = Body::Sun;
    Body second = Body::Moon;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 星体容许度的组合方式：`Moiety` 取两颗星体容许度之和的一半（传统
/// moiety），`Sum` 直接取二者之和（显式扩展选项）。
enum class OrbCombination : std::uint8_t {
    Moiety,
    Sum,
};

/// 星体容许度与入相/出相分析选项。
struct PhasedAspectOptions {
    /// 每颗星体的容许度，顺序与 `kBodyOrder` 一致。默认采用 Lilly
    /// 传统的七古典星体容许度（太阳 15°、月亮 12°、水星 7°、金星 7°、
    /// 火星 8°、木星 9°、土星 9°）；三王默认 0，不参与本函数，可由
    /// 调用方显式赋正值。任一方为 0 或负值的星体不参与匹配。
    std::array<double, kBodyCount> body_orb_deg = {
        15.0, 12.0, 7.0, 7.0, 8.0,
        9.0,  9.0,  0.0, 0.0, 0.0,
    };
    /// `Moiety` 为传统通例：容许度 = (orb1 + orb2) / 2；`Sum` 为显式
    /// 扩展：容许度 = orb1 + orb2。
    OrbCombination combination = OrbCombination::Moiety;
};

/// 一条带入相/出相与星体容许度的相位。
struct PhasedAspect {
    Body first = Body::Sun;
    Body second = Body::Moon;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    /// 实际角距与精确相位角的绝对差。
    double orb_deg = 0.0;
    /// 该星体对按 `combination` 得到的容许度上限。
    double allowed_orb_deg = 0.0;
    AspectApplication application =
        AspectApplication::Neither;
};

/// 星体容许度与入相/出相分析结果。
struct PhasedAspectSet {
    OrbCombination combination = OrbCombination::Moiety;
    std::array<double, kBodyCount> body_orb_deg{};
    /// 按 `first < second` 的 `kBodyOrder` 顺序排列；每对星体至多一条
    /// 主相位。
    std::vector<PhasedAspect> aspects;
};

/// 本命盘中的星曜位置。
struct BodyPosition {
    Body body = Body::Sun;
    EclipticPosition ecliptic{};
    ZodiacPosition zodiac{};
    /// 视黄经速度（度/天），正值顺行、负值逆行；由中心差分得到。
    double longitude_speed_deg_per_day = 0.0;
    bool retrograde = false;
    /// 所在宫位，1..12。
    std::uint8_t house = 1;
};

/// 由地方视恒星时、真黄赤交角与地理纬度求上升点与中天。
///
/// 输入角度单位均为度；地方视恒星时应包含测站东经。纬度取北纬为正。
/// 上升与中天按真黄道、真春分点（日期）返回。上升点始终取黄道与东方
/// 地平线的上升交点：在极区（|φ| + ε > 90°）原公式交点位于西方地平线
/// （时角 (0°, 180°)）时加 180°；黄道与地平线在子午圈上相切的退化情形取
/// 东点（LAST + 90°）；极小角度归零。中天保持 `atan2(sin LAST,
/// cos LAST cos ε)`，不随上升点翻转。
[[nodiscard]] std::expected<Angles, std::string>
angles(double local_apparent_sidereal_time_deg,
       double true_obliquity_deg, double latitude_deg);

/// 由地方视恒星时、真黄赤交角、地理纬度与宫位制求十二宫宫头。
///
/// Placidus 按每个宫头所在黄道点的半日弧三等分迭代；在极圈附近不能定义
/// 时返回错误，不静默退化为其他宫制。整宫制以宫头所在星座的起点为宫头。
/// Porphyry 把四象限黄道弧各三等分；Equal 以精确上升点起每 30° 一宫；
/// Alcabitius 按上升点半日弧三等分后投影；Campanus 与 Regiomontanus
/// 分别把卯酉圈与天赤道分成 30° 弧再投影到黄道。这些宫制在上升/中天
/// 可定义时均可计算；根值无法落入对应半弧时返回错误。Vehlow 为等宫
/// 变体，上升点位于第一宫中间（宫头 1 = 上升 − 15°）；Meridian 从
/// 本地恒星时起按赤经每 30° 取一个黄道点，不依赖纬度，宫头 1 是赤道
/// 上升点而非真上升；PullenSD（Sinusoidal Delta）与 PullenSR
/// （Sinusoidal Ratio）按较小黄道象限压缩、较大象限扩张的正弦宫宽律
/// 分配三宫宽度，宫头 1/4/7/10 仍取上升、天底、下降与中天。
/// Horizontal（Azimuthal）把地平圈等分为十二个方位：第 1..6 宫头取黄道
/// 与过天顶/天底的垂直圈（方位角 A_h）的交点，北纬 A_h = 90° −
/// 30°(h−1)、赤道与南纬 A_h = 90° + 30°(h−1)，并取方位角等于 A_h 的
/// 交点；第 7..12 宫头为对应第 1..6 宫头加 180°，因此第 1 宫头是东点
/// （黄道与卯酉圈的交点），第 4/10 宫头为天底/中天。在低南纬
/// （−23°26′..0°）附近，Swiss Ephemeris 的 H 输出相对该几何定义整体翻转
/// 180°；本库按公开几何定义取东点。黄道经过天顶/天底（此时方位角无定义）
/// 或垂直圈与黄道重合时返回错误。
/// Sunshine 有两个解，均需要太阳视赤纬，故只用五参重载。
/// `SunshineTreindl`（Treindl 数值解）：以太阳赤纬求升差
/// AD（sin AD = tan δ⊙ · tan φ，|tan δ⊙ tan φ| ≥ 1 时取 ±(90° − 1e-10)），
/// 昼/夜半日弧为 90° ± AD，各三等分后经球面三角投影到黄道；宫头 1/10 为
/// 上升/中天，4/7 为其对宫。若 `normalize(上升 − 中天)` 落在 [180°, 360°)
/// （即上升位于中天“之前”的一侧），先把上升与中天各加 180°；若中天在地平
/// 线下（|φ − 中天赤纬| > 90°），再把 2/3/5/6/8/9/11/12 宫头各加 180°。
/// 因 c 过小（< 1e-6°）导致球面三角形退化时报错。
/// `SunshineMakransky`（Makransky 替代解，Swiss 'i'）：把昼/夜半日弧各
/// 三等分后经球面三角形求各宫家圈的 `zd`/`pole`/`q`/`w`，再按 Makransky
/// 公式投影到黄道；`normalize(上升 − 中天)` 为负时只翻转上升、中天保持
/// 不变；南半球按该解的 `180° + rah` 与宫头 `+180°` 规则处理；当
/// |tan δ⊙ · tan φ| ≥ 1 时返回错误（太阳在该纬度不升/不落）。两种解的
/// 1/10/4/7 宫头分别取上升/中天及其对宫。四参重载对两种 Sunshine 都返回
/// 错误（缺少太阳赤纬）；其余宫制忽略太阳赤纬。输入 LAST、真黄赤交角与
/// 纬度先按公共校验检查；不静默改用其他宫制。
[[nodiscard]] std::expected<HouseCusps, std::string>
house_cusps(HouseSystem system,
            double local_apparent_sidereal_time_deg,
            double true_obliquity_deg, double latitude_deg);

/// 带太阳赤纬的宫头重载。
///
/// 仅 `HouseSystem::SunshineTreindl` 与 `HouseSystem::SunshineMakransky` 使用
/// `sun_declination_deg`（太阳视赤纬，度，须有限且位于 (-90, 90)）；其余
/// 宫制忽略该参数并委托四参重载。输入
/// LAST、真黄赤交角与纬度的校验同四参重载。四参重载对 Sunshine 返回错误。
[[nodiscard]] std::expected<HouseCusps, std::string>
house_cusps(HouseSystem system,
            double local_apparent_sidereal_time_deg,
            double true_obliquity_deg, double latitude_deg,
            double sun_declination_deg);

/// 由十二宫宫头判断某黄经所在的宫位，返回 1..12。
///
/// 宫位按第一宫到第十二宫顺序取相邻宫头之间的前向黄道弧；宫头本身属于
/// 以它为起点的宫位。宫头不全或覆盖不完整时返回错误。
[[nodiscard]] std::expected<std::uint8_t, std::string>
house_of_longitude(const HouseCusps& houses, double longitude_deg);

/// 高奎林 36 扇区（Gauquelin sectors）的边界黄经。
///
/// `cusp_longitudes_deg` 按扇区 1..36 的起点顺序排列：`[0]` 为扇区 1 的
/// 起点（上升点）、`[9]` 为扇区 10 的起点（中天）、`[18]` 为扇区 19 的
/// 起点（下降点）、`[27]` 为扇区 28 的起点（天底）。扇区沿日周运动方向
///（图表顺时针、黄经递减方向）由 1 到 36 编号：扇区 s 覆盖从
/// `cusp_longitudes_deg[s-1]` 出发沿黄经递减方向到
/// `cusp_longitudes_deg[s % 36]` 的弧；起点属于该扇区，终点不属于。
struct GauquelinSectorSet {
    std::array<double, 36> cusp_longitudes_deg{};
};

/// 由地方视恒星时、真黄赤交角与地理纬度求高奎林 36 扇区边界黄经。
///
/// 扇区 1 起于上升点、扇区 10 起于中天、扇区 19 起于下降点、扇区 28
/// 起于天底；每象限按 Placidus 比例半日弧九等分（与 Placidus 宫头同一
/// 构造）：从 MC 到 ASC 取半日弧 k/9、k = 1..8；从 ASC 到 IC 取夜半弧
/// 方向的比例九分（`1 − k/9` 与偏移 `20k°`）。输入 LAST、真黄赤交角与
/// 纬度先按公共校验检查；高于 Placidus 可定义纬圈或相邻边界重合时返回
/// 错误，不静默退化为等分口径。不调用星历、不修改 `Chart`，不含扇区
/// 归属函数 `gauquelin_sector_of` 以外的页面或 LAP。
[[nodiscard]] std::expected<GauquelinSectorSet, std::string>
gauquelin_sectors(double local_apparent_sidereal_time_deg,
                  double true_obliquity_deg, double latitude_deg);

/// 某黄经所在的高奎林扇区号（1..36）；边界黄经属于以它为起点的扇区。
///
/// 扇区边界须全部有限且相邻不重合；否则返回错误。
[[nodiscard]] std::expected<std::uint8_t, std::string>
gauquelin_sector_of(const GauquelinSectorSet& sectors,
                    double longitude_deg);

/// 高奎林扇区的统计分区：正区（plus zone，扇区 1–3、10–12、19–21、
/// 28–30，即各角点起的三个扇区）或中性区（其余 24 个扇区）。
enum class GauquelinZone : std::uint8_t {
    Neutral,
    Plus,
};

/// 扇区区域名称（“中性区”“正区”）；未知枚举值为空。
[[nodiscard]] std::string_view
gauquelin_zone_name(GauquelinZone zone) noexcept;

/// 高奎林扇区（1..36）所属区域。
///
/// 正区为上升点后 1–3 扇区、中天后 10–12 扇区、下降点后 19–21 扇区、
/// 天底后 28–30 扇区（各角点起的三个扇区），其余 24 个扇区为中性区；
/// 扇区不在 1..36 时返回错误（带 `gauquelin sector zone` 上下文）。
/// 只做分类，不做统计检验、显著性判断或页面/LAP。
[[nodiscard]] std::expected<GauquelinZone, std::string>
gauquelin_sector_zone(std::uint8_t sector);

/// 一颗星体的高奎林扇区归属。
struct GauquelinBodySector {
    Body body = Body::Sun;
    /// 归一化黄经 [0, 360)。
    double longitude_deg = 0.0;
    /// 扇区 1..36（边界黄经属于以它为起点的扇区）。
    std::uint8_t sector = 1;
    GauquelinZone zone = GauquelinZone::Neutral;
};



/// 恒星黄道输出选项；默认关闭，保持热带黄道。
struct SiderealOptions {
    bool enabled = false;
    AyanamsaSystem system = AyanamsaSystem::FaganBradley;
    AyanamsaKind kind = AyanamsaKind::True;
    /// 可选用户自定义 ayanamsa 锚点（ADR-0430）。有值时优先于 `system`，
    /// 由 `sidereal_chart(chart, anchor, kind)` 的锚点重载换算；`kind` 仍
    /// 生效。`enabled=false` 时忽略。默认空，保持既有 system/kind 行为。
    std::optional<AyanamsaAnchor> anchor;
};

/// 西洋本命盘计算选项。
struct ChartOptions {
    HouseSystem house_system = HouseSystem::Placidus;
    AspectOrbs aspect_orbs{};
    /// 恒星黄道输出；默认热带（`enabled=false`）。
    SiderealOptions sidereal{};
};

/// 西洋本命盘输入。
///
/// TDB 用于星历视位置，UT1 用于恒星时，TT 用于岁差/章动与恒星时多项式；
/// 三者必须显式分别提供。地理纬度为北纬正、经度为东经正。时区/夏令时
/// 仍在输入层处理。
struct ChartRequest {
    ChartRequest(double tdb_jd, double ut1_jd, double tt_jd,
                 GeoLocation geo_location,
                 ChartOptions chart_options = {})
        : jd_tdb(tdb_jd),
          jd_ut1(ut1_jd),
          jd_tt(tt_jd),
          location(geo_location),
          options(chart_options) {}

    double jd_tdb;
    double jd_ut1;
    double jd_tt;
    GeoLocation location;
    ChartOptions options;
};

/// 西洋本命盘结果；`bodies` 顺序与 `kBodyOrder` 一致。
struct Chart {
    ChartRequest request;
    EarthOrientation orientation{};
    Angles angles{};
    HouseCusps houses{};
    std::array<BodyPosition, kBodyCount> bodies{};
    std::vector<Aspect> aspects;
};

/// 本命盘十曜的高奎林 36 扇区统计。
struct GauquelinSectorStatistics {
    GauquelinSectorSet sectors{};
    /// 按 `chart.bodies` 顺序（`kBodyOrder`）排列的十曜扇区归属。
    std::array<GauquelinBodySector, kBodyCount> bodies{};
    /// 每个扇区内的星体数（索引 0 = 扇区 1），合计 10。
    std::array<std::size_t, 36> sector_counts{};
    /// 落在正区/中性区的星体数，合计 10。
    std::size_t plus_zone_count = 0;
    std::size_t neutral_zone_count = 0;
};

/// 由本命盘求十曜的高奎林 36 扇区归属与分区统计。
///
/// 由 `chart.orientation.gast_deg` 与 `chart.request.location` 求地方视
/// 恒星时，再调用 `gauquelin_sectors` 求 36 扇区边界；十曜按
/// `chart.bodies[0..9]`（`kBodyOrder`）读取黄经，归一到 [0,360) 后经
/// `gauquelin_sector_of` 得扇区号，按 `gauquelin_sector_zone` 分类并统计
/// 每个扇区的星体数。需要 `chart.orientation.gast_deg` 有限、真黄赤交角
/// 在 (0,90)、地点经度有限且纬度在 (-90,90)、该纬圈上 Placidus 可定义
/// （高纬不可定义时按 `gauquelin_sectors` 的错误返回）、十曜黄经有限；
/// 不读 `Chart::aspects`、宫头或速度，不调用星历、不修改 `Chart`；
/// 错误带 `gauquelin sector statistics` 上下文；不包含统计检验、显著性
/// 判断、页面或 LAP。
[[nodiscard]] std::expected<GauquelinSectorStatistics, std::string>
gauquelin_sector_statistics(const Chart& chart);

/// 由星历 provider 与显式输入构建西洋本命盘。
///
/// 星体位置由 provider 的视地心黄经得到；速度采用 ±0.5 天的中心差分，
/// 仅用于逆行判断与速度显示。相位默认取主要五项，按 `AspectOrbs` 判定；
/// 若为六项次相位提供了非负容许度则一并匹配。多类相位同时落在容许度内
/// 时，取角距误差最小者。
///
/// `ChartOptions::house_system` 为 `SunshineTreindl` 或 `SunshineMakransky`
/// 时，另以 provider 的太阳视黄经、黄纬与真黄赤交角换算太阳视赤纬并调用
/// 五参 `house_cusps`；
/// provider 失败或黄经/黄纬非有限时返回带 `houses: sun declination:`
/// 上下文的错误。其他宫制仍走四参 `house_cusps`，不增加星历调用。
///
/// `ChartOptions::sidereal.enabled` 为真时，先按热带黄经建盘，再调用
/// `sidereal_chart` 把星体、星座、速度、上升/中天与宫头转换为恒星
/// 黄经；输出 `request.options.sidereal` 记录实际体系与平/真。默认关闭，
/// 保持热带输出；恒星转换失败时返回错误。
[[nodiscard]] std::expected<Chart, std::string>
build_chart(const EphemerisProvider& provider, const ChartRequest& request);

/// 本地真太阳时（apparent solar time）。
///
/// `hour_angle_deg` 为视太阳的地方时角（`GAST + 东经 − 视太阳赤经`，
/// 归一到 [0, 360)）；`hours` 为真太阳时（`(12 + hour_angle/15) mod 24`，
/// 归一到 [0, 24)）。
struct ApparentSolarTime {
    double hour_angle_deg = 0.0;
    double hours = 0.0;
};

/// 由视太阳黄经、黄纬、真黄赤交角、GAST 与东经求真太阳时。
///
/// 视太阳赤经由黄道坐标到赤道坐标换算
/// `atan2(cos β sin λ cos ε − sin β sin ε, cos β cos λ)` 求；时角
/// `H = normalize(GAST + 东经 − α)`；真太阳时
/// `hours = (12 + H/15) mod 24`。黄纬须在 [-90, 90] 度，真黄赤交角须在
/// (0, 90) 度，所有输入须有限；不做时区、夏令时、均时差或民用日期换算。
[[nodiscard]] std::expected<ApparentSolarTime, std::string>
apparent_solar_time(double sun_longitude_deg,
                    double sun_latitude_deg,
                    double true_obliquity_deg,
                    double gast_deg, double longitude_deg);

/// 由本命盘求本地真太阳时。
///
/// 读取本命太阳的视黄经/黄纬、地球定向的 GAST 与真黄赤交角、请求地点的
/// 东经并调用上面的标量入口；不调用星历、不修改 `Chart`。恒星黄道盘
/// （`ChartOptions::sidereal.enabled`）的太阳黄经已转换到恒星黄道，与
/// 热带赤道坐标不一致，返回错误；缺太阳、非有限坐标/GAST/经度或非法
/// 黄赤交角时返回错误。不包含时区、夏令时、均时差或民用日期。
[[nodiscard]] std::expected<ApparentSolarTime, std::string>
apparent_solar_time(const Chart& chart);

/// 本地平太阳时；`hours` 在 [0, 24)。
struct MeanSolarTime {
    double hours = 0.0;
};

/// 由 UT1 儒略日与东经求本地平太阳时。
///
/// UT1 视作格林尼治平太阳时：`ut1_hours = frac(jd_ut1 + 0.5) * 24`，
/// `hours = (ut1_hours + 东经/15) mod 24`。`jd_ut1` 与 `longitude_deg`
/// 须有限；不做时区、夏令时、民用日期或均时差换算。
[[nodiscard]] std::expected<MeanSolarTime, std::string>
mean_solar_time(double jd_ut1, double longitude_deg);

/// 由本命盘求本地平太阳时：读取 `ChartRequest::jd_ut1` 与请求地点的
/// 东经并调用标量入口；不调用星历、不修改 `Chart`。
[[nodiscard]] std::expected<MeanSolarTime, std::string>
mean_solar_time(const Chart& chart);

/// 均时差（真太阳时 − 平太阳时）。
///
/// `hours` 为两小时数之差按 24 小时取主值，归一到 (−12, 12]；`degrees`
/// 为 `hours × 15`，`minutes` 为 `hours × 60`。正负号约定为“真太阳时减
/// 平太阳时”。
struct EquationOfTime {
    double hours = 0.0;
    double degrees = 0.0;
    double minutes = 0.0;
};

/// 由平太阳时与真太阳时的实时数求均时差；两输入须有限。
[[nodiscard]] std::expected<EquationOfTime, std::string>
equation_of_time(double mean_solar_time_hours,
                 double apparent_solar_time_hours);

/// 由本命盘求均时差：分别调用 `apparent_solar_time(chart)` 与
/// `mean_solar_time(chart)`，再求真太阳时 − 平太阳时。恒星黄道盘或
/// 太阳/GAST/交角/经度非法时返回错误；不调用星历、不修改 `Chart`。
[[nodiscard]] std::expected<EquationOfTime, std::string>
equation_of_time(const Chart& chart);

/// 由已建本命盘的十曜黄经与速度求星体容许度下的主要相位及入相/出相。
///
/// 只考虑合、六合、刑、拱、冲五个主相位，不读取 `Chart::aspects`；
/// 每对星体的容许度由 `body_orb_deg` 按 `combination` 得到（默认 moiety
/// 取平均），任一方容许度不大于 0 时该星不参与。对每对 `first < second`
/// 的 `kBodyOrder` 星体，以该容许度匹配五个主相位中误差最小者，并按两颗
/// 星体的当前黄经速度判定入相/出相。精确相位或速度相同等不趋近/不远离
/// 情况返回 `Neither`。
///
/// 需要 `kBodyOrder` 中十颗星体位置齐全、黄经与视黄经速度有限；不要求
/// 宫头、黄纬、上升/中天、地点或地球定向，不调用星历、不修改 `Chart`，
/// 不写入既有相位表、盘种、界面或 LAP。错误带 `phased aspects` 上下文；
/// 不包含次相位、按相位分层的容许度、orb 等级、外行星默认容许度或
/// 行运/返照/推运相位。
[[nodiscard]] std::expected<PhasedAspectSet, std::string>
phased_aspects(const Chart& chart,
               const PhasedAspectOptions& options = {});

/// 十二宫头之间的一条入相/出相相位。
///
/// `first`/`second` 为宫头序号 1..12（`first < second`）；`kind`、精确角、
/// 角距与容许度来自 `AspectOrbs`（默认五主相位）；`application` 按两宫头
/// 当前黄经速度判定（精确相位或速度相同等为 `Neither`）。
struct HouseCuspPhasedAspect {
    std::uint8_t first = 1;
    std::uint8_t second = 2;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
    AspectApplication application = AspectApplication::Neither;
};

/// 十二宫头之间的入相/出相相位结果；`aspects` 按 first、second 顺序排列，
/// 每对宫头至多一条最佳相位。
struct HouseCuspPhasedAspectSet {
    AspectOrbs aspect_orbs{};
    std::vector<HouseCuspPhasedAspect> aspects;
};

/// 求十二宫头彼此之间的入相/出相相位。
///
/// 对每对 `first < second`（1..12）宫头，以 `orbs`（默认主相位五类，
/// 容许度可逐项覆盖）匹配 `match_aspect` 的最佳相位，并用宫头在
/// `chart.request.jd_ut1±0.001` 天、`chart.request.jd_tt±0.001` 天的
/// 重算宫头黄经中心差分速度判定入相/出相（`aspect_application`）。宫头
/// 速度按本命 `house_system`、地点与地球定向重算；若
/// `chart.request.options.sidereal.enabled`，再从宫头速度中减去所用
/// ayanamsa 的 ±0.001 天速率（`anchor` 有值时用锚点，否则 system/kind）。
/// 需要 UT1/TT 有限、地点经纬度有效、十二宫头有限与宫制合法；不读取
/// `Chart::aspects`，不调用星历、不修改 `Chart`；不包含星体或恒星与宫头
/// 相位、次相位、其他时间键或盘面/LAP。错误带 `house cusp phased aspects`
/// 上下文。`SunshineTreindl`/`SunshineMakransky` 需要太阳视赤纬，本无
/// provider 重载遇到它们会返回错误；需要 Sunshine 时使用下方带 provider
/// 的重载。
[[nodiscard]] std::expected<HouseCuspPhasedAspectSet, std::string>
house_cusp_phased_aspects(const Chart& chart,
                          const AspectOrbs& orbs = {});

/// 带星历 provider 的十二宫头入相/出相重载。
///
/// 与无 provider 重载相同；当 `chart.request.options.house_system` 为
/// `SunshineTreindl` 或 `SunshineMakransky` 时，在 `jd_ut1`/`jd_tt ± 0.001` 天以
/// `provider.apparent_geocentric_ecliptic(Body::Sun, jd_tdb ± 0.001)` 的太阳
/// 视黄经/黄纬与该时刻真黄赤交角求太阳赤纬，再调用五参 `house_cusps`
/// 重算宫头（宫头速度包含太阳视赤纬随时间的变化）；其他宫制不调用
/// provider，结果与错误文本与无 provider 重载一致。provider 失败、太阳
/// 黄经/黄纬非有限或其余错误均带 `house cusp phased aspects` 上下文；
/// 不修改 `Chart`、不包含星体或恒星与宫头、次相位、其他时间键或盘面/LAP。
[[nodiscard]] std::expected<HouseCuspPhasedAspectSet, std::string>
house_cusp_phased_aspects(const EphemerisProvider& provider,
                          const Chart& chart,
                          const AspectOrbs& orbs = {});

/// 由已建本命盘构建重置盘（relocation chart）。
///
/// 重置盘保持本命请求的 `jd_tdb`、`jd_ut1`、`jd_tt` 与 `ChartOptions`
/// （宫制与相位容许度），只把观测地点替换为 `new_location`，再按该地点
/// 重算上升、中天、十二宫头与星体落宫；星体位置、速度与相位由同一
/// provider 在同一时刻重建，应与本命一致。不修改 `natal`，不处理
/// 时区/DST/真太阳时、城市库、迁移地点的流年/推运/三限/返照或解释文本。
/// 新地点非法、provider 失败或新地点下排盘失败（如极区 Placidus）时返回
/// 错误。不新增盘种、界面或 LAP，调用方需自行决定如何显示与命名。
[[nodiscard]] std::expected<Chart, std::string>
build_relocation_chart(const EphemerisProvider& provider,
                       const Chart& natal,
                       const GeoLocation& new_location);

/// 福点（Part of Fortune）：日生为上升 + 月 − 日，夜生为上升 + 日 − 月，
/// 均归一到 [0, 360)。日夜按太阳几何高度是否大于 0° 判定（不计算视差、
/// 大气折射或太阳上缘）；`chart` 必须含太阳、月亮位置、上升点、真黄赤
/// 交角、恒星时与地点。
[[nodiscard]] std::expected<double, std::string>
part_of_fortune(const Chart& chart);

/// 七赫尔墨斯点（传统阿拉伯点中的七个核心点）。
enum class LotKind : std::uint8_t {
    Fortune,
    Spirit,
    Eros,
    Necessity,
    Courage,
    Victory,
    Nemesis,
};

/// 一个点的黄经、星座与按调用方宫头判定的落宫；点没有独立速度或逆行。
struct LotPosition {
    LotKind kind = LotKind::Fortune;
    double longitude_deg = 0.0;
    ZodiacPosition zodiac{};
    std::uint8_t house = 1;
};

/// 七赫尔墨斯点结果；`positions` 顺序为福点、精神点、爱欲点、必然点、
/// 勇气点、胜利点、复仇点。`day_chart` 与 `part_of_fortune` 使用同一
/// 太阳几何高度判定。
struct LotSet {
    bool day_chart = false;
    std::array<LotPosition, 7> positions{};
};

/// 由已建西洋盘计算七赫尔墨斯点，并按本命宫头判定落宫。
///
/// 福点/精神点由太阳、月亮与上升求得；爱欲点、必然点、勇气点、胜利点、
/// 复仇点再分别用金星、水星、火星、木星、土星与福点或精神点按公开的
/// 昼夜公式求得。要求日、月、水、金、火、木、土、上升点与宫头有限，
/// 真黄赤交角、地点有效，且宫头覆盖全部七个点；否则返回错误。
/// 本函数不写入 `Chart`、不参与相位，也不提供 177 项阿拉伯点全表。
[[nodiscard]] std::expected<LotSet, std::string>
hermetic_lots(const Chart& chart);

/// 点名称：福点、精神点、爱欲点、必然点、勇气点、胜利点、复仇点；
/// 未知枚举值为空。
[[nodiscard]] std::string_view lot_name(LotKind kind) noexcept;

/// 独立中点表的锚点；前十项顺序与 `kBodyOrder` 一致，随后是上升与中天。
enum class MidpointAnchor : std::uint8_t {
    Sun,
    Moon,
    Mercury,
    Venus,
    Mars,
    Jupiter,
    Saturn,
    Uranus,
    Neptune,
    Pluto,
    Ascendant,
    Midheaven,
};

/// 通用十二锚点；与 `MidpointAnchor` 为同一枚举的别名。
using ChartPoint = MidpointAnchor;

/// 自定义阿拉伯点（Lot/Part）公式中的操作数类别。
enum class LotOperandKind : std::uint8_t {
    /// 十曜、上升或中天（`ChartPoint`，即 `MidpointAnchor`）。
    ChartPoint,
    /// 七赫尔墨斯点之一（`LotKind`），由 `hermetic_lots` 求取。
    Lot,
};

/// 自定义阿拉伯点公式的一个操作数。
///
/// `kind` 选择 `ChartPoint`（使用 `point`）或 `Lot`（使用 `lot`）；另一
/// 字段被忽略。默认 `ChartPoint::Sun`。
struct LotOperand {
    LotOperandKind kind = LotOperandKind::ChartPoint;
    ChartPoint point = ChartPoint::Sun;
    LotKind lot = LotKind::Fortune;
};

/// 自定义阿拉伯点公式：日生 `first + second − third`。
///
/// `sect_flip` 为真时，夜生（太阳几何高度 ≤ 0°）改为
/// `first + third − second`；为假时昼夜同用日生公式。公式结果归一到
/// `[0, 360)`。默认 `first`/`second`/`third` 都为太阳、`sect_flip=true`。
struct CustomLotFormula {
    LotOperand first{};
    LotOperand second{};
    LotOperand third{};
    bool sect_flip = true;
};

/// 自定义阿拉伯点结果：昼夜判定、黄经（归一到 [0, 360)、星座与落宫。
struct CustomLotResult {
    bool day_chart = false;
    double longitude_deg = 0.0;
    ZodiacPosition zodiac{};
    std::uint8_t house = 1;
};

/// 由本命盘按自定义三项公式求一个阿拉伯点（Lot/Part）。
///
/// 操作数可为十曜/上升/中天（`ChartPoint`）或七赫尔墨斯点（`LotKind`，
/// 按需调用 `hermetic_lots` 并继承其前提）。`first`/`second`/`third` 的
/// 黄经须有限；`day_chart` 由太阳几何高度判定（需要太阳黄经与黄纬有限、
/// 真黄赤交角在 (0, 90)、地点有效）；结果落宫需要十二宫头有限并覆盖结果
/// 黄经。公式为日生 `first + second − third`，`sect_flip=true` 且夜生时
/// `first + third − second`；结果归一到 `[0, 360)`。不调用星历、不修改
/// `Chart`、不写入相位/盘种/界面；不提供固定 177 项表或解释文本；错误带
/// `custom lot` 上下文。
[[nodiscard]] std::expected<CustomLotResult, std::string>
custom_lot(const Chart& chart, const CustomLotFormula& formula);

/// 固定传统阿拉伯点（Al-Biruni《Book of Instruction》§476 转录 Abū Maʿshar
/// 97 表中的 28 个无条件三元式点）枚举；顺序与 `traditional_lot_specs()` 一致。
enum class TraditionalLotKind : std::uint8_t {
    Life,
    Debt,
    Treasure,
    Brothers,
    Ancestors,
    Agriculture,
    ChildrenTime,
    FemaleOffspring,
    Servants,
    MarriageMenHermes,
    MarriageWomenValens,
    MarriageTime,
    Lawsuits,
    MurderSickness,
    Wisdom,
    Tradition,
    Timidity,
    SovereignVictory,
    Armies,
    Merchants,
    Mothers,
    Hope,
    Success,
    Praise,
    BadLuck,
    Trickery,
    NecessityWish,
    DesireRealization,
};

inline constexpr std::size_t kTraditionalLotCount = 28;

/// 固定传统阿拉伯点的公式元数据：稳定 id、中文名、出处与昼/夜公式。
/// `day_formula` 与 `night_formula` 均把三元项完整展开且 `sect_flip=false`
/// （S 类昼夜两式相同；R 类夜式为昼式的正项/减项交换）。
struct TraditionalLotSpec {
    TraditionalLotKind kind = TraditionalLotKind::Life;
    std::string_view id;
    std::string_view name;
    std::string_view source_ref;
    CustomLotFormula day_formula{};
    CustomLotFormula night_formula{};
};

/// 一个传统阿拉伯点结果：类型、黄经（[0,360)）、星座度数与按本命宫头落宫。
struct TraditionalLotPosition {
    TraditionalLotKind kind = TraditionalLotKind::Life;
    double longitude_deg = 0.0;
    ZodiacPosition zodiac{};
    std::uint8_t house = 1;
};

/// 28 个传统阿拉伯点结果；`day_chart` 与 `part_of_fortune`/`custom_lot` 使用
/// 同一太阳几何高度判据（高度 > 0 为昼）。
struct TraditionalLotSet {
    bool day_chart = false;
    std::array<TraditionalLotPosition, kTraditionalLotCount> positions{};
};

/// 全部 28 条固定传统阿拉伯点元数据（只读静态表，顺序与 `TraditionalLotKind` 一致）。
[[nodiscard]] const std::array<TraditionalLotSpec, kTraditionalLotCount>&
traditional_lot_specs() noexcept;

/// 中文点名（如“生命点”“藏宝点”）；未知枚举返回空串。
[[nodiscard]] std::string_view traditional_lot_name(
    TraditionalLotKind kind) noexcept;

/// 稳定英文 id（如 `"life"`、`"treasure"`）；未知枚举返回空串。
[[nodiscard]] std::string_view traditional_lot_id(
    TraditionalLotKind kind) noexcept;

/// 按给定昼夜标志返回该点的 `CustomLotFormula`（`sect_flip=false`），可直接交给
/// `custom_lot` 计算单点；非法 `kind` 返回带 `traditional lot` 上下文的错误。
[[nodiscard]] std::expected<CustomLotFormula, std::string>
traditional_lot_formula(TraditionalLotKind kind, bool day_chart);

/// 计算全部 28 个传统阿拉伯点（Al-Biruni §476 无条件三元式子集，不含 §477
/// 日光下替换/宫主星/固定星座度等条件项，也不与既有 `hermetic_lots` 七点混名）。
///
/// 昼夜沿用太阳几何高度判据；求值直接复用 `custom_lot`（继承其输入与落宫
/// 校验；其中成功/商旅/友谊类用到福点或精神点的条目亦继承 `hermetic_lots`
/// 的前提）。不调用星历、不修改 `Chart`；失败错误带 `traditional lot` 前缀。
[[nodiscard]] std::expected<TraditionalLotSet, std::string>
traditional_lots(const Chart& chart);

/// 一对锚点的中点轴：direct 是较短弧中点，opposite 是其 180° 对点。
struct MidpointPosition {
    MidpointAnchor first = MidpointAnchor::Sun;
    MidpointAnchor second = MidpointAnchor::Moon;
    double direct_longitude_deg = 0.0;
    double opposite_longitude_deg = 0.0;
    ZodiacPosition direct_zodiac{};
    ZodiacPosition opposite_zodiac{};
    std::uint8_t direct_house = 1;
    std::uint8_t opposite_house = 1;
};

/// 独立中点表；`positions` 按 `first < second` 的 `MidpointAnchor` 枚举序
/// 排列，覆盖十曜、上升与中天的全部两两组合。
struct MidpointSet {
    std::vector<MidpointPosition> positions;
};

/// 求 `chart` 的独立中点表（十曜、上升、中天两两组合）。
///
/// `direct` 采用与组合中点盘相同的较短弧中点规则：先取两黄经归一化的
/// 算术平均，差值超过 180° 时减 180°；恰为 180° 时保留该根，`opposite`
/// 恒为 `direct + 180°`。每对返回两个极点的黄经、星座/度数与按本命宫头
/// 判定的落宫；中点没有独立速度或逆行。要求十曜、上升、中天与宫头有限，
/// 且宫头覆盖全部中点，否则返回错误。本函数不写入 `Chart`、不计算中点
/// 相位或中点与星曜的相位，也不改写组合中点盘。
[[nodiscard]] std::expected<MidpointSet, std::string>
chart_midpoints(const Chart& chart);

/// 中点锚点名称（太阳、月亮、……、上升、中天）；未知枚举值为空。
[[nodiscard]] std::string_view
midpoint_anchor_name(MidpointAnchor anchor) noexcept;

/// 通用十二锚点名称；与 `midpoint_anchor_name` 相同，未知枚举值为空。
[[nodiscard]] std::string_view
chart_point_name(ChartPoint point) noexcept;

/// 一条含上升/中天的黄经相位（十曜、上升与中天 12 个 `ChartPoint` 锚点）。
///
/// `first`/`second` 按 `ChartPoint`（`MidpointAnchor`）枚举顺序排列且
/// `first < second`；`kind`、精确相位角、角距与容许度来自 `AspectOrbs`
/// （默认五个主相位，可选次相位字段显式启用）；只按黄经最短角距匹配最佳
/// 相位，不判断入相/出相，不读取星体黄纬或速度。
struct ChartPointAspect {
    ChartPoint first = ChartPoint::Sun;
    ChartPoint second = ChartPoint::Moon;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 十曜、上升与中天之间的黄经相位结果；`aspects` 按 `first`、`second`
/// 的 `ChartPoint` 枚举顺序排列，每个锚点对至多一条最佳相位；`aspect_orbs`
/// 回显本次采用的容许度。
struct ChartPointAspectSet {
    AspectOrbs aspect_orbs{};
    std::vector<ChartPointAspect> aspects;
};

/// 求十曜、上升与中天之间的黄经相位。
///
/// 锚点为十曜（`kBodyOrder`）、上升与中天（共 12 个 `ChartPoint`），以
/// `orbs`（默认五个主相位，容许度可逐项覆盖，可选次相位字段显式启用）
/// 用与 `Chart::aspects` 相同的 `match_aspect` 规则匹配最佳相位；要求
/// `orbs` 各项有限且非负、十曜黄经及上升/中天黄经有限。不调用星历、
/// 不读取 `Chart::aspects`、星体黄纬或速度、不修改 `Chart`；不含十二宫头
/// 其余宫头、恒星、月球虚点、中点、七赫尔墨斯点、入相/出相、其他时间键、
/// 页面或 LAP；错误带 `chart point aspects` 上下文。
[[nodiscard]] std::expected<ChartPointAspectSet, std::string>
chart_point_aspects(const Chart& chart,
                    const AspectOrbs& orbs = {});

/// 含七赫尔墨斯点的扩展中点锚点。前 12 项与 `MidpointAnchor` 同序，
/// 随后是福点、精神点、爱欲点、必然点、勇气点、胜利点与复仇点。
enum class ExtendedMidpointAnchor : std::uint8_t {
    Sun,
    Moon,
    Mercury,
    Venus,
    Mars,
    Jupiter,
    Saturn,
    Uranus,
    Neptune,
    Pluto,
    Ascendant,
    Midheaven,
    Fortune,
    Spirit,
    Eros,
    Necessity,
    Courage,
    Victory,
    Nemesis,
};
inline constexpr std::size_t kExtendedMidpointAnchorCount =
    kBodyCount + 2 + 7;

/// 一对扩展锚点的中点轴；字段含义同 `MidpointPosition`。
struct ExtendedMidpointPosition {
    ExtendedMidpointAnchor first =
        ExtendedMidpointAnchor::Sun;
    ExtendedMidpointAnchor second =
        ExtendedMidpointAnchor::Moon;
    double direct_longitude_deg = 0.0;
    double opposite_longitude_deg = 0.0;
    ZodiacPosition direct_zodiac{};
    ZodiacPosition opposite_zodiac{};
    std::uint8_t direct_house = 1;
    std::uint8_t opposite_house = 1;
};

/// 含七赫尔墨斯点的扩展中点表；`positions` 按 `first < second` 的
/// `ExtendedMidpointAnchor` 枚举序排列，共 19×18/2 = 171 对。
struct ExtendedMidpointSet {
    std::vector<ExtendedMidpointPosition> positions;
};

/// 求含七赫尔墨斯点的扩展中点表。
///
/// 锚点为十曜、上升、中天与 `hermetic_lots` 的七个点（福、精神、爱欲、
/// 必然、勇气、胜利、复仇）；`direct`/`opposite` 沿用与 `chart_midpoints`
/// 相同的较短弧中点规则，每对给出两极点黄经、星座/度数与落宫。前 12 个
/// 锚点的两两组合与 `chart_midpoints` 一致，其后加入与七个赫尔墨斯点的
/// 组合。需要十曜、上升、中天与宫头有限，并满足 `hermetic_lots` 的全部
/// 输入要求（七古典行星、宫头、地球定向、真黄赤交角与地点）；
/// `hermetic_lots` 的错误原样传播，宫头不覆盖中点时返回错误。本函数不
/// 写入 `Chart`、不计算中点相位、不修改组合中点盘或既有中点表。
[[nodiscard]] std::expected<ExtendedMidpointSet, std::string>
chart_midpoints_extended(const Chart& chart);

/// 扩展中点锚点名称（太阳……中天、福点……复仇点）；未知枚举值为空。
[[nodiscard]] std::string_view
extended_midpoint_anchor_name(ExtendedMidpointAnchor anchor) noexcept;

/// 中点相位选项；五个主相位共用 `orb_deg`，默认 1.5° 是本项目的中点
/// 入口默认值，可由调用方覆盖；次相位不参与本函数。
struct MidpointAspectOptions {
    double orb_deg = 1.5;
    /// 是否在 direct 短弧中点之外，另行检查 opposite 对点的独立相位；
    /// 默认 false，保持既有 direct-only 行为。
    bool include_opposite = false;
};

/// 中点相位的被相位极点：direct 短弧中点或 opposite 对点。
enum class MidpointPole : std::uint8_t {
    Direct,
    Opposite,
};

/// 一条“第三锚点对本命中点（较短弧中点）的相位”。
///
/// `first`/`second` 组成中点并按枚举顺序排列；`trigger` 是形成相位的
/// 第三个锚点，排除组成中点的两个锚点。默认只以较短弧中点（`direct`）
/// 为基准；`include_opposite=true` 时另行检查对点并分别记录 `pole`。
/// `kind` 只取五个主相位；`midpoint_longitude_deg` 是实际被相位极点的
/// 归一化黄经，`orb_deg` 是相对精确相位的偏差。
struct MidpointAspect {
    MidpointAnchor first = MidpointAnchor::Sun;
    MidpointAnchor second = MidpointAnchor::Moon;
    MidpointAnchor trigger = MidpointAnchor::Mercury;
    AspectKind kind = AspectKind::Conjunction;
    double midpoint_longitude_deg = 0.0;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
    MidpointPole pole = MidpointPole::Direct;
};

/// 中点相位结果；`aspects` 按中点锚点对顺序、再按触发锚点顺序排列。
struct MidpointAspectSet {
    double allowed_orb_deg = 1.5;
    std::vector<MidpointAspect> aspects;
    bool include_opposite = false;
};

/// 求十二锚点所成 66 个独立中点对第三锚点的五个主相位。
///
/// 十曜、上升、中天须齐全且黄经有限；不要求宫头，也不调用星历。对每个
/// `first < second` 的中点，检查除组成锚点外的十个锚点，以较短弧中点
/// 为被相位点，按 `options.orb_deg` 匹配合/六合/刑/拱/冲五项主相位。
/// `options.include_opposite=true` 时，对同一触发锚点另行检查对点，结果
/// 依次记录 direct 与 opposite；默认 false 时只产生 direct 相位。结果按
/// 中点锚点对、触发锚点、direct 后 opposite 排序。不计算中点与中点之间
/// 的相位、宫头触发或次相位；不写入 `Chart`、不修改盘种或界面。
[[nodiscard]] std::expected<MidpointAspectSet, std::string>
midpoint_aspects(const Chart& chart,
                 const MidpointAspectOptions& options = {});

/// 一条“扩展第三锚点对扩展中点的相位”；字段含义同 `MidpointAspect`，
/// 但 `first`/`second`/`trigger` 使用 `ExtendedMidpointAnchor`。
struct ExtendedMidpointAspect {
    ExtendedMidpointAnchor first =
        ExtendedMidpointAnchor::Sun;
    ExtendedMidpointAnchor second =
        ExtendedMidpointAnchor::Moon;
    ExtendedMidpointAnchor trigger =
        ExtendedMidpointAnchor::Mercury;
    AspectKind kind = AspectKind::Conjunction;
    double midpoint_longitude_deg = 0.0;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
    MidpointPole pole = MidpointPole::Direct;
};

/// 扩展中点相位结果；`aspects` 按扩展中点锚点对顺序、再按触发锚点顺序
/// 排列，同一触发锚点下 direct 在 opposite 之前。
struct ExtendedMidpointAspectSet {
    double allowed_orb_deg = 1.5;
    std::vector<ExtendedMidpointAspect> aspects;
    bool include_opposite = false;
};

/// 求 19 个扩展锚点所成 171 个独立中点对第三锚点的五个主相位。
///
/// 锚点为十曜、上升、中天与 `hermetic_lots` 的七个点；对每个
/// `first < second` 的中点，检查除组成锚点外的十七个锚点，以较短弧中点
/// 为被相位点，按 `options.orb_deg` 匹配合/六合/刑/拱/冲五项主相位。
/// `options.include_opposite=true` 时，对同一触发锚点另行检查对点，结果
/// 依次记录 direct 与 opposite；默认 false 时只产生 direct 相位。
/// 需要十曜、上升/中天黄经有限，并满足 `hermetic_lots` 的全部输入要求
/// （七古典行星、上升、宫头覆盖七点、地球定向、真黄赤交角与地点）；
/// `hermetic_lots` 的错误原样传播；不要求速度、黄纬（太阳黄纬由
/// `hermetic_lots` 要求）或相位表；不要求宫头覆盖全部扩展中点。本函数
/// 不调用星历，不计算中点与中点之间的相位、宫头触发或次相位，不写入
/// `Chart`，也不修改既有 `midpoint_aspects`、`chart_midpoints_extended`、
/// 盘种或界面。见
/// [ADR-0246](../../docs/adr/0246-western-extended-midpoint-aspects.md)。
[[nodiscard]] std::expected<ExtendedMidpointAspectSet, std::string>
midpoint_aspects_extended(
    const Chart& chart,
    const MidpointAspectOptions& options = {});

/// 中点与中点相位选项；`orb_deg` 是两个中点之间五个主相位共用的
/// 容许度，默认 1.5°；`exclude_shared_anchors` 默认 false（包含共享
/// 组成锚点的中点对），设为 true 时仅保留四个组成锚点互不相同的两个
/// 中点。
struct MidpointToMidpointAspectOptions {
    double orb_deg = 1.5;
    bool exclude_shared_anchors = false;
    /// 是否在第一中点 direct 对第二中点 direct 之外，另检查第一中点
    /// direct 对第二中点 opposite 的独立相位；默认 false，兼容旧结果。
    bool include_opposite = false;
};

/// 两个不同中点之间的主相位。`first`/`second` 是第一个中点的组成锚点
/// （枚举序 `first < second`），`third`/`fourth` 是第二个中点的组成
/// 锚点（枚举序 `third < fourth`）；第一个中点在 66 个中点的顺序中
/// 先于第二个。`first_midpoint_longitude_deg` 与
/// `second_midpoint_longitude_deg` 是两个较短弧中点的归一化黄经；
/// `exact_angle_deg`、`separation_deg` 与 `orb_deg` 是该主相位的精确
/// 角、两中点黄道间隔与偏差；`pole` 区分第一中点的 direct 极点对第二
/// 中点的 direct（默认）或 opposite 极点。中点轴的对点是 180° 关系，
/// 默认只比较 direct 对 direct；`include_opposite=true` 时另列第一中点
/// direct 对第二中点 opposite 的独立相位，相反组合与其等价。
struct MidpointToMidpointAspect {
    MidpointAnchor first = MidpointAnchor::Sun;
    MidpointAnchor second = MidpointAnchor::Moon;
    MidpointAnchor third = MidpointAnchor::Mercury;
    MidpointAnchor fourth = MidpointAnchor::Venus;
    AspectKind kind = AspectKind::Conjunction;
    double first_midpoint_longitude_deg = 0.0;
    double second_midpoint_longitude_deg = 0.0;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
    MidpointPole pole = MidpointPole::Direct;
};

/// 中点与中点相位结果；`aspects` 按第一个中点对顺序、再按第二个中点对
/// 顺序排列（中点对顺序与 `chart_midpoints` 相同）；同一对中点 direct
/// 在 opposite 之前。
struct MidpointToMidpointAspectSet {
    double allowed_orb_deg = 1.5;
    bool exclude_shared_anchors = false;
    bool include_opposite = false;
    std::vector<MidpointToMidpointAspect> aspects;
};

/// 求 12 锚点所成 66 个独立中点之间两两的五主相位。
///
/// 每个中点使用与 `chart_midpoints` 相同的较短弧中点规则；对每两个
/// 不同的中点（中点对顺序按 `chart_midpoints`）以 `options.orb_deg`
/// 匹配相邻五主相位中误差最小的一条；`exclude_shared_anchors=true` 时
/// 仅保留四个组成锚点互不相同的组合；`include_opposite=true` 时另检查
/// 第一中点 direct 对第二中点 opposite 的独立相位，同一对中点至多有
/// direct 与 opposite 各一条（direct 先行）。
/// 只读取十曜、上升与中天的黄经；不要求宫头、黄纬、速度、地点或地球
/// 定向，不调用星历、不修改 `Chart`、既有中点表或中点相位 API。不包含
/// 中点对 opposite 极点的独立检查、次相位、宫头/虚点锚点、扩展锚点或
/// 页面/LAP。见
/// [ADR-0250](../../docs/adr/0250-western-midpoint-to-midpoint-aspects.md)。
[[nodiscard]] std::expected<MidpointToMidpointAspectSet, std::string>
midpoint_to_midpoint_aspects(
    const Chart& chart,
    const MidpointToMidpointAspectOptions& options = {});

/// 两个不同扩展中点之间的主相位。锚点为 19 个扩展锚点（十曜、上升、
/// 中天与七赫尔墨斯点）；`first`/`second` 是第一个中点的组成锚点
/// （枚举序 `first < second`），`third`/`fourth` 是第二个中点的组成
/// 锚点（枚举序 `third < fourth`），第一个中点在 171 个扩展中点的顺序
/// 中先于第二个；其余字段含义同 `MidpointToMidpointAspect`（含 `pole`）。
struct ExtendedMidpointToMidpointAspect {
    ExtendedMidpointAnchor first =
        ExtendedMidpointAnchor::Sun;
    ExtendedMidpointAnchor second =
        ExtendedMidpointAnchor::Moon;
    ExtendedMidpointAnchor third =
        ExtendedMidpointAnchor::Mercury;
    ExtendedMidpointAnchor fourth =
        ExtendedMidpointAnchor::Venus;
    AspectKind kind = AspectKind::Conjunction;
    double first_midpoint_longitude_deg = 0.0;
    double second_midpoint_longitude_deg = 0.0;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
    MidpointPole pole = MidpointPole::Direct;
};

/// 扩展中点与中点相位结果；`aspects` 按第一个扩展中点对顺序、再按第二
/// 个中点对顺序排列（中点对顺序与 `chart_midpoints_extended` 相同）；
/// 同一对中点 direct 在 opposite 之前。
struct ExtendedMidpointToMidpointAspectSet {
    double allowed_orb_deg = 1.5;
    bool exclude_shared_anchors = false;
    bool include_opposite = false;
    std::vector<ExtendedMidpointToMidpointAspect> aspects;
};

/// 求 19 个扩展锚点所成 171 个独立中点之间两两的五主相位。
///
/// 锚点为十曜、上升、中天与 `hermetic_lots` 的七个点；每个中点使用与
/// `chart_midpoints_extended` 相同的较短弧中点规则；对每两个不同的
/// 中点（中点对顺序按 `chart_midpoints_extended`）以 `options.orb_deg`
/// 匹配相邻五主相位中误差最小的一条；`exclude_shared_anchors=true` 时
/// 仅保留四个组成锚点互不相同的组合；`include_opposite=true` 时另检查
/// 第一中点 direct 对第二中点 opposite 的独立相位，同一对中点至多有
/// direct 与 opposite 各一条（direct 先行）。
/// 需要十曜、上升/中天黄经有限，并满足 `hermetic_lots` 的全部输入要求
/// （七古典行星、宫头、地球定向、真黄赤交角与地点；`hermetic_lots` 的
/// 错误原样传播）；不要求速度、相位表或宫头覆盖全部 171 个中点。不调用
/// 星历、不修改 `Chart`、既有扩展中点表、中点相位、扩展中点相位、
/// 12 锚点中点间相位、盘种、界面或 LAP。见
/// [ADR-0252](../../docs/adr/0252-western-extended-midpoint-to-midpoint-aspects.md)。
[[nodiscard]] std::expected<
    ExtendedMidpointToMidpointAspectSet, std::string>
midpoint_to_midpoint_aspects_extended(
    const Chart& chart,
    const MidpointToMidpointAspectOptions& options = {});

/// 90° 盘选项；`orb_deg` 是盘上合相（即黄道合/刑/冲）的容许度，默认
/// 1.0°。
struct Dial90Options {
    double orb_deg = 1.0;
};

/// 十二锚点在 90° 盘上的位置。
struct Dial90Position {
    ChartPoint point = ChartPoint::Sun;
    /// 归一化后的黄经，[0, 360)。
    double longitude_deg = 0.0;
    /// 黄经对 90° 取模，[0, 90)；距 90° 不足 1e-9° 时按 0° 处理。
    double dial_position_deg = 0.0;
};

/// 90° 盘上的一对锚点接触：黄道间隔落在合/刑/冲之一的 `orb_deg` 内。
struct Dial90Contact {
    ChartPoint first = ChartPoint::Sun;
    ChartPoint second = ChartPoint::Moon;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    /// 两锚点的黄道间隔，归一化到 [0, 180]。
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 中点树中的一条行星图像：焦点锚点落在另两锚点较短弧中点的 90° 盘
/// 合相容许度内。
struct Dial90MidpointPicture {
    ChartPoint focus = ChartPoint::Sun;
    ChartPoint first = ChartPoint::Moon;
    ChartPoint second = ChartPoint::Mercury;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    /// 组成中点对的较短弧中点黄经（[0, 360)）。
    double midpoint_longitude_deg = 0.0;
    /// 上述中点对 90° 取模后的位置（[0, 90)）。
    double midpoint_dial_position_deg = 0.0;
    /// 焦点黄经与较短弧中点的黄道间隔，归一化到 [0, 180]。
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 中点树中一个焦点锚点的条目。
struct Dial90TreeEntry {
    ChartPoint focus = ChartPoint::Sun;
    std::vector<Dial90MidpointPicture> pictures;
};

/// 90° 盘与中点树结果。
struct Dial90Set {
    double allowed_orb_deg = 1.0;
    std::array<Dial90Position, kChartPointCount> points{};
    /// 盘上相距不超过容许度的锚点对；按 `first < second` 排列。
    std::vector<Dial90Contact> contacts;
    /// 按 `ChartPoint` 顺序排列的 12 个焦点节点；每节点的 `pictures` 按
    /// `first < second` 排列，焦点不在生成中点的两个锚点中。
    std::array<Dial90TreeEntry, kChartPointCount> midpoint_tree{};
};

/// 求十二锚点的 90° 盘位置、硬相位接触与中点树。
///
/// 与汉堡学派的 90° 盘口径一致：黄经对 90° 取模，黄道合、刑、冲在盘上
/// 落到同一位置；45°/135° 不在本函数的合并范围内（需要 45° 盘）。对
/// `first < second` 的锚点对，若其黄道间隔落在合/刑/冲之一的
/// `options.orb_deg` 内，则记入 `contacts`，`kind` 取最近的硬相位。
///
/// 中点树对每个焦点锚点检查不含该焦点的两两锚点对：以它们的较短弧中点
/// 为被合相点，若焦点与中点的黄道间隔落在合/刑/冲之一的容许度内，即
/// 产生一条 `Dial90MidpointPicture`；焦点不会与自身组成中点对。结果按
/// 焦点、`first < second` 的锚点对顺序排列，同一条目只取最近的硬相位。
///
/// 只读取十曜、上升、中天的黄经；不要求宫头，不调用星历、不修改 `Chart`，
/// 不写入盘种、相位表、界面或 LAP。缺曜、黄经非有限、非法容许度时返回
/// 错误，错误带 `dial 90` 上下文；不包含 45°/22.5° 盘、对点独立相位、
/// 中点与中点相位、月日交点/虚点或解释文本。
[[nodiscard]] std::expected<Dial90Set, std::string>
dial90(const Chart& chart,
       const Dial90Options& options = {});

/// 扩展锚点在 90° 盘上的位置；字段含义同 `Dial90Position`。
struct ExtendedDial90Position {
    ExtendedMidpointAnchor point =
        ExtendedMidpointAnchor::Sun;
    double longitude_deg = 0.0;
    double dial_position_deg = 0.0;
};

/// 扩展 90° 盘上的锚点接触；字段含义同 `Dial90Contact`。
struct ExtendedDial90Contact {
    ExtendedMidpointAnchor first =
        ExtendedMidpointAnchor::Sun;
    ExtendedMidpointAnchor second =
        ExtendedMidpointAnchor::Moon;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 扩展中点树中的一条行星图像；字段含义同
/// `Dial90MidpointPicture`。
struct ExtendedDial90MidpointPicture {
    ExtendedMidpointAnchor focus =
        ExtendedMidpointAnchor::Sun;
    ExtendedMidpointAnchor first =
        ExtendedMidpointAnchor::Moon;
    ExtendedMidpointAnchor second =
        ExtendedMidpointAnchor::Mercury;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double midpoint_longitude_deg = 0.0;
    double midpoint_dial_position_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 扩展中点树中一个焦点锚点的条目。
struct ExtendedDial90TreeEntry {
    ExtendedMidpointAnchor focus =
        ExtendedMidpointAnchor::Sun;
    std::vector<ExtendedDial90MidpointPicture> pictures;
};

/// 扩展 90° 盘与中点树结果。
struct ExtendedDial90Set {
    double allowed_orb_deg = 1.0;
    std::array<ExtendedDial90Position,
               kExtendedMidpointAnchorCount>
        points{};
    /// 盘上相距不超过容许度的锚点对；按 `first < second` 排列。
    std::vector<ExtendedDial90Contact> contacts;
    /// 按 `ExtendedMidpointAnchor` 顺序排列的 19 个焦点节点；每节点的
    /// `pictures` 按 `first < second` 排列，焦点不在生成中点的两个
    /// 锚点中。
    std::array<ExtendedDial90TreeEntry,
               kExtendedMidpointAnchorCount>
        midpoint_tree{};
};

/// 求 19 个扩展锚点的 90° 盘位置、硬相位接触与中点树。
///
/// 锚点为十曜、上升、中天与 `hermetic_lots` 的七个赫尔墨斯点；盘面
/// 位置沿用 `dial90` 的黄经对 90° 取模规则（距 90° 不足 1e-9° 时归
/// 零），接触只认合、刑、冲硬相位，中点树对每个焦点检查不含该焦点的
/// 两两锚点对并以较短弧中点为被合相点。复用 `Dial90Options`（默认
/// 容许度 1.0°）；需要十曜、上升/中天黄经有限，并满足
/// `hermetic_lots` 的全部输入要求（七古典行星、上升、宫头覆盖七点、
/// 地球定向、真黄赤交角与地点；太阳黄纬有限），`hermetic_lots` 的
/// 错误原样传播；不要求速度、其他星体黄纬、相位表或宫头覆盖全部扩展
/// 中点。本函数不调用星历、不写入 `Chart`，也不修改 `dial90`、
/// `chart_midpoints_extended`、`midpoint_aspects_extended`、
/// `hermetic_lots`、盘种或界面。见
/// [ADR-0247](../../docs/adr/0247-western-extended-dial90-midpoint-tree.md)。
[[nodiscard]] std::expected<ExtendedDial90Set, std::string>
dial90_extended(const Chart& chart,
                const Dial90Options& options = {});

/// 45°/22.5° 折叠中点盘种类。
enum class MidpointDialKind : std::uint8_t {
    FortyFive,
    TwentyTwoPointFive,
};

/// 45°/22.5° 折叠中点盘选项；`orb_deg` 是盘上接触容许度，默认 1.0°。
struct MidpointDialOptions {
    double orb_deg = 1.0;
};

/// 十二锚点在折叠盘上的位置。
struct MidpointDialPosition {
    ChartPoint point = ChartPoint::Sun;
    /// 归一化后的黄经，[0, 360)。
    double longitude_deg = 0.0;
    /// 黄经对盘面模数取模；距模数不足 1e-9° 时按 0° 处理。
    double dial_position_deg = 0.0;
};

/// 折叠盘上的一对锚点接触；不携带 `AspectKind`，以数值精确角表达
/// 22.5° 的倍数。
struct MidpointDialContact {
    ChartPoint first = ChartPoint::Sun;
    ChartPoint second = ChartPoint::Moon;
    double exact_angle_deg = 0.0;
    /// 两锚点的黄道间隔，归一化到 [0, 180]。
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 折叠中点树中的一条行星图像：焦点落在另两锚点较短弧中点的盘上接触内。
struct MidpointDialPicture {
    ChartPoint focus = ChartPoint::Sun;
    ChartPoint first = ChartPoint::Moon;
    ChartPoint second = ChartPoint::Mercury;
    double exact_angle_deg = 0.0;
    double midpoint_longitude_deg = 0.0;
    double midpoint_dial_position_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 折叠中点树中一个焦点锚点的条目。
struct MidpointDialTreeEntry {
    ChartPoint focus = ChartPoint::Sun;
    std::vector<MidpointDialPicture> pictures;
};

/// 45°/22.5° 折叠盘与中点树结果。
struct MidpointDialSet {
    MidpointDialKind dial = MidpointDialKind::FortyFive;
    double modulus_deg = 45.0;
    double allowed_orb_deg = 1.0;
    std::array<MidpointDialPosition, kChartPointCount> points{};
    std::vector<MidpointDialContact> contacts;
    std::array<MidpointDialTreeEntry, kChartPointCount>
        midpoint_tree{};
};

/// 求十二锚点在 45° 或 22.5° 折叠盘上的位置、接触与中点树。
///
/// `FortyFive` 把黄经对 45° 取模，盘上接触对应 0/45/90/135/180 的倍数；
/// `TwentyTwoPointFive` 对 22.5° 取模，对应 0/22.5/45/…/180。对
/// `first < second` 的锚点对，取黄道间隔最近的盘面倍数；同差偏好较小的
/// 精确角，误差不超过 `options.orb_deg` 时记入 `contacts`。因为 22.5°
/// 的倍数不全是既有 `AspectKind`，本接口只用数值 `exact_angle_deg`。
///
/// 中点树对每个焦点检查不含该焦点的两两锚点对，以较短弧中点为被合相
/// 点，焦点与中点的盘上接触同样按上述规则匹配；焦点不会出现在生成中点
/// 的两个锚点中。结果按焦点、`first < second` 的顺序排列，同一条目至多
/// 一条。只读取十曜、上升、中天的黄经；不要求宫头，不调用星历、不修改
/// `Chart`，不写入相位表、盘种、界面或 LAP。缺曜、黄经非有限、非法盘种
/// 或容许度时返回错误。不包含 360°/其他模数、对点独立相位、中点与中点
/// 相位、更多锚点或解释文本。
[[nodiscard]] std::expected<MidpointDialSet, std::string>
midpoint_dial(const Chart& chart, MidpointDialKind dial,
              const MidpointDialOptions& options = {});

/// 扩展锚点在折叠盘上的位置；字段含义同 `MidpointDialPosition`。
struct ExtendedMidpointDialPosition {
    ExtendedMidpointAnchor point =
        ExtendedMidpointAnchor::Sun;
    double longitude_deg = 0.0;
    double dial_position_deg = 0.0;
};

/// 扩展折叠盘上的一对锚点接触；字段含义同
/// `MidpointDialContact`。
struct ExtendedMidpointDialContact {
    ExtendedMidpointAnchor first =
        ExtendedMidpointAnchor::Sun;
    ExtendedMidpointAnchor second =
        ExtendedMidpointAnchor::Moon;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 扩展折叠中点树中的一条行星图像；字段含义同
/// `MidpointDialPicture`。
struct ExtendedMidpointDialPicture {
    ExtendedMidpointAnchor focus =
        ExtendedMidpointAnchor::Sun;
    ExtendedMidpointAnchor first =
        ExtendedMidpointAnchor::Moon;
    ExtendedMidpointAnchor second =
        ExtendedMidpointAnchor::Mercury;
    double exact_angle_deg = 0.0;
    double midpoint_longitude_deg = 0.0;
    double midpoint_dial_position_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 扩展折叠中点树中一个焦点锚点的条目。
struct ExtendedMidpointDialTreeEntry {
    ExtendedMidpointAnchor focus =
        ExtendedMidpointAnchor::Sun;
    std::vector<ExtendedMidpointDialPicture> pictures;
};

/// 扩展 45°/22.5° 折叠盘与中点树结果。
struct ExtendedMidpointDialSet {
    MidpointDialKind dial = MidpointDialKind::FortyFive;
    double modulus_deg = 45.0;
    double allowed_orb_deg = 1.0;
    std::array<ExtendedMidpointDialPosition,
               kExtendedMidpointAnchorCount>
        points{};
    std::vector<ExtendedMidpointDialContact> contacts;
    std::array<ExtendedMidpointDialTreeEntry,
               kExtendedMidpointAnchorCount>
        midpoint_tree{};
};

/// 求 19 个扩展锚点在 45° 或 22.5° 折叠盘上的位置、接触与中点树。
///
/// 锚点为十曜、上升、中天与 `hermetic_lots` 的七个赫尔墨斯点；盘面
/// 位置、盘面倍数接触与中点树沿用 `midpoint_dial` 的规则：黄经对模数
/// 取模（距模数不足 1e-9° 时归零），接触取黄道间隔最近的盘面倍数并以
/// 数值 `exact_angle_deg` 表达（不携带 `AspectKind`），同差偏好较小精确
/// 角；焦点不参与生成中点。复用 `MidpointDialKind` 与
/// `MidpointDialOptions`（`orb_deg` 默认 1.0°）；需要十曜、上升/中天
/// 黄经有限，并满足 `hermetic_lots` 的全部输入要求（七古典行星、上升、
/// 宫头覆盖七点、地球定向、真黄赤交角与地点；太阳黄纬有限），
/// `hermetic_lots` 的错误原样传播；不要求速度、其他星体黄纬、相位表或
/// 宫头覆盖全部扩展中点。本函数不调用星历、不写入 `Chart`，也不修改
/// `midpoint_dial`、`dial90_extended`、`chart_midpoints_extended`、
/// `midpoint_aspects_extended`、`hermetic_lots`、盘种或界面。见
/// [ADR-0248](../../docs/adr/0248-western-extended-folded-midpoint-dials.md)。
[[nodiscard]] std::expected<ExtendedMidpointDialSet, std::string>
midpoint_dial_extended(
    const Chart& chart, MidpointDialKind dial,
    const MidpointDialOptions& options = {});

/// 西方相位格局类型。
enum class AspectPatternKind : std::uint8_t {
    GrandTrine,     // 大三角：三曜两两拱相
    TSquare,        // T 三角：两曜对冲，第三曜与二者皆刑
    GrandCross,     // 大十字：两组对冲、四边皆刑
    Yod,            // Yod：两曜六合，第三曜与二者皆梅花相
    Kite,           // 风筝：大三角加一曜，与大三角一顶点对冲、与另两顶点六合
    MysticRectangle,  // 神秘矩形：两组对冲，两侧为两拱两六合
    Stellium,       // 星群：同一星座内不少于 min_stellium_bodies 曜
    Cradle,         // 摇篮：四曜含一冲、两拱、三六合，四点约每 60° 沿半圆排列
    GrandSextile,   // 大六合：六曜约每 60° 一颗，闭合六条六合
    SextileChain,   // 六合链：端—中—中—端的连续三条六合，两端成冲
    MinorGrandTrine,  // 小三角：两曜拱相，第三曜与二者六合
    Wedge,          // 楔形：两曜对冲，第三曜与一曜拱相、与另一曜六合
    BoomerangYod,   // 回旋镖 Yod：Yod 加一曜冲顶点
    ThorHammer,     // 雷神之锤：两曜刑相，第三曜与二者皆补八分相
    GrandQuintile,  // 大五分相：五曜沿黄经每 72° 一颗，闭合五条五分相
    QuintileTriangle,  // 五分相三角：两曜五分相 72°，顶点与二者皆补五分相 144°
    SeptileTriangle,   // 七分相三角：三曜两两相隔 1/7、2/7、3/7 周
    Eye,               // Huber 格局 Eye：三曜两两相隔 30、30、60
    IrritationTriangle,  // Huber 格局 Irritation Triangle：30、150、180
    HardWedge,         // Huber 格局 Hard Wedge：45、135、180
    DominantTriangle,  // Huber 格局 Dominant Triangle：90、120、150
    SmallLearningTriangle,   // 小学习三角：30、60、90
    MediumLearningTriangle,  // 中学习三角：30、90、120
    LargeLearningTriangle,   // 大学习三角：60、90、150
    SearchTriangle,    // Huber 格局 Search Triangle：30、120、150
    IrritationRectangle,  // Huber 格局 Irritation Rectangle：两条 30/150/180 矩形边
    Trapeze,           // Huber 格局 Trapeze：四曜相隔 60/90/90/120/150/150
};

/// 一个检测到的相位格局。
///
/// `bodies` 是组成星曜，顺序固定以便核对：
/// - 大三角、星群：按 `Body` 枚举升序；
/// - T 三角：先列冲相两曜（枚举升序），再列与二者皆刑的顶点；
/// - 大十字、神秘矩形：两组冲相，组内按枚举升序，组间按首曜枚举升序；
/// - Yod：先列六合两曜（枚举升序），再列与二者皆梅花相的顶点；
/// - 风筝：先列与大三角一顶点对冲的第四曜（尾），再列被冲的大三角
///   顶点，最后列其余两翼（枚举升序）。
/// - 摇篮：先列对冲两曜（轴，枚举升序），再列两支撑（枚举升序）；
/// - 大六合：按 `Body` 枚举升序。
/// - 六合链：先列对冲两端（枚举较小端在前），再按链序列出两个中间星曜，
///   形成端→中→中→端的连续三条六合；不要求两条对角线拱相。
/// - 小三角：先列拱相两曜（枚举升序），再列与二者皆六合的顶点；
/// - 楔形：先列对冲两曜（枚举升序），再列与一曜拱相、与另一曜六合的顶点；
/// - 回旋镖 Yod：先列六合两曜（枚举升序），再列与二者皆梅花相的顶点，
///   最后列与该顶点对冲的第四曜；
/// - 雷神之锤：先列刑相两曜（枚举升序），再列与二者皆补八分相的顶点。
/// - 大五分相：按 `Body` 枚举升序。
/// - 五分相三角：先列五分相两曜（枚举升序），再列与二者皆补五分相的顶点；
/// - 七分相三角：按 `Body` 枚举升序。
/// - Huber 格局族（Eye、Irritation Triangle、Hard Wedge、Dominant
///   Triangle、三种 Learning Triangle、Search Triangle、Irritation
///   Rectangle、Trapeze）：无顶点，均按 `Body` 枚举升序。
/// 仅星群填写 `sign`（共同星座）；其余格局的 `sign` 为空。
struct AspectPattern {
    AspectPatternKind kind = AspectPatternKind::GrandTrine;
    std::vector<Body> bodies;
    std::optional<ZodiacSign> sign;
};

/// 相位格局的容许度与星群阈值。
///
/// 各相位类型使用各自的容许度，默认值比普通相位网格更紧，以便格局真正
/// 闭合：六合 5°、刑 6°、拱 6°、冲 6°、梅花 3°、补八分相 2°；公开教学
/// 资料给出的格局工作范围约为六合 4°–6°、刑/拱/冲 5°–7°、梅花与补八分相
/// 2°–3°。这些默认值是显式入口约定，不声称是各传统统一的唯一数值，
/// 调用方可逐项覆盖。
struct AspectPatternOptions {
    double sextile_orb_deg = 5.0;
    double square_orb_deg = 6.0;
    double trine_orb_deg = 6.0;
    double opposition_orb_deg = 6.0;
    double quincunx_orb_deg = 3.0;
    std::uint8_t min_stellium_bodies = 3;
    double sesquiquadrate_orb_deg = 2.0;
    /// 可选：大五分相（五曜沿黄经每 72° 一颗、闭合五条五分相）与五分相
    /// 三角（两曜五分相 72°）的容许度。默认空（不检测）；赋非负有限值后
    /// 启用。
    std::optional<double> quintile_orb_deg;
    /// 可选：五分相三角的补五分相（144°）容许度；默认空（不检测）。
    /// 需与 `quintile_orb_deg` 同时非空才检测五分相三角。
    std::optional<double> biquintile_orb_deg;
    /// 可选：七分相三角的容许度，同时用于 1/7、2/7、3/7 周三种角距。
    /// 默认空（不检测）；赋非负有限值后启用。
    std::optional<double> septile_orb_deg;
    /// 是否检测 Huber 格局族（Eye、Irritation Triangle、Hard Wedge、
    /// Dominant Triangle、小/中/大 Learning Triangle、Search Triangle、
    /// Irritation Rectangle、Trapeze）；默认 false，既有结果不变。
    bool include_huber_patterns = false;
    /// Huber 格局中半六合（30°）的容许度；须有限、非负。默认 2°。
    double semisextile_orb_deg = 2.0;
    /// Huber 格局中半刑（45°）的容许度；须有限、非负。默认 2°。
    double semisquare_orb_deg = 2.0;
};

/// 相位格局结果；`patterns` 按 `AspectPatternKind` 枚举序排列，同类型中
/// 星群按星座、其余按 `bodies` 字典序排列。
struct AspectPatternSet {
    AspectPatternOptions options{};
    std::size_t body_count = 0;
    std::vector<AspectPattern> patterns;
};

/// 由本命盘十曜黄经检测西方相位格局。
///
/// 使用 `Chart::bodies` 的十曜（按 `kBodyOrder`），不读取 `Chart::aspects`，
/// 不包含上升、中天、虚点、阿拉伯点或中点。按黄经差与 60°、90°、120°、
/// 135°、150°、180° 的精确角比较，差值不超过对应 `options.*_orb_deg`
/// 即计入；同一相位类型内各容许度独立。检测大三角、T 三角、大十字、
/// Yod、风筝、神秘矩形与同星座星群；后者要求同一星座（黄经每 30° 一宫，
/// 按归一化黄经判定）内至少 `min_stellium_bodies` 曜。另检测摇篮与大六合：
/// 摇篮要求四曜间恰有 1 个对冲、2 个拱相与 3 个六合（对冲两曜为轴，另两曜
/// 位于轴同侧且约每 60° 排列；即公开定义的 1 冲 + 2 拱 + 3 六合）；大
/// 六合要求六曜按黄经排序后相邻（含首尾回绕）黄经差都在 60° ± 六合
/// 容许度内，即构成闭合六条六合；不额外把隐含的拱/冲作为条件。
/// 另检测六合链：四曜形成端—中—中—端的连续三条六合，且两端成冲
/// （A 六合 B、B 六合 C、C 六合 D、A 冲 D）；不要求两条对角线拱相，
/// 因此完整 60° 排列时摇篮与六合链可以同时报告。
/// 另检测小三角（两曜拱相、第三曜与二者皆六合）、楔形（两曜对冲、第三曜
/// 与一曜拱相、与另一曜六合）、回旋镖 Yod（Yod 加一曜冲顶点）与雷神之锤
/// （两曜刑相、第三曜与二者皆补八分相）。`quintile_orb_deg` 非空时检测
/// 大五分相；`quintile_orb_deg` 与 `biquintile_orb_deg` 同时非空时检测
/// 五分相三角（两曜五分相 72°，顶点与二者皆补五分相 144°）；`septile_orb_deg`
/// 非空时检测七分相三角（三曜两两相隔 1/7、2/7、3/7 周，即约 51.43°、
/// 102.86°、154.29°）。可选容许度必须有限且非负。
/// `include_huber_patterns` 为 true 时另检测 Huber 格局族：三曜两两角距
/// 多重集分别为 30/30/60（Eye）、30/150/180（Irritation Triangle）、
/// 45/135/180（Hard Wedge）、90/120/150（Dominant Triangle）、
/// 30/60/90、30/90/120、60/90/150（小/中/大 Learning Triangle）、
/// 30/120/150（Search Triangle）；四曜六对角距多重集为两条
/// 30/150/180（Irritation Rectangle）或 60/90/90/120/150/150
/// （Trapeze）。30° 用 `semisextile_orb_deg`、45° 用
/// `semisquare_orb_deg`，其余角用既有对应容许度；默认 false，不检测
/// 该族。
/// 所有可行子格局都会返回，例如大十字中的每个 T 三角仍单独列出；同一
/// 三曜对小三角、楔形、雷神之锤、五分相三角、七分相三角及每个三曜
/// Huber 格局每类最多一条，同一四曜对摇篮、六合链、回旋镖 Yod 及两个
/// 四曜 Huber 格局每类最多一条，同一六曜只返回一条大六合。
///
/// 黄经非有限、容许度非有限或为负、`min_stellium_bodies` 不在 3..10 时
/// 返回错误。不调用星历、不修改 `Chart`；不检测 Group、未列出的次相位或
/// 谐波格局、与角点/虚点/中点相关的格局，也不输出解释文本。
[[nodiscard]] std::expected<AspectPatternSet, std::string>
aspect_patterns(const Chart& chart,
                const AspectPatternOptions& options = {});

/// 含角点的相位格局：十曜（按 `kBodyOrder`）与上升、中天共 12 个点。
struct AspectPatternWithAngles {
    AspectPatternKind kind = AspectPatternKind::GrandTrine;
    std::vector<ChartPoint> points;
    std::optional<ZodiacSign> sign;
};

/// 含角点的相位格局结果。
///
/// `point_count` 固定为 12；`patterns` 按 `AspectPatternKind` 枚举序、
/// 同类型中星群按星座、其余按 `points` 字典序排列。成员中十曜与
/// 上升/中天使用 `ChartPoint` 枚举（与 `Chart::bodies` 及
/// `Chart::angles` 对应）。
struct AspectPatternWithAnglesSet {
    AspectPatternOptions options{};
    std::size_t point_count = 0;
    std::vector<AspectPatternWithAngles> patterns;
};

/// 由本命盘十曜与上升、中天检测西方相位格局（角点参与）。
///
/// 点位与 `aspect_patterns` 相同，但把 `chart.angles.ascendant_deg` 与
/// `midheaven_deg` 作为额外两个点加入（共 12 点）；不读取 `Chart::aspects`、
/// 宫头、虚点、阿拉伯点或中点。判定沿用 `aspect_patterns` 的几何与
/// `AspectPatternOptions`（各相位容许度独立；`min_stellium_bodies` 对
/// 本入口允许 3..12，默认 3；星群按 12 个点的同星座分组）。每颗成员
/// 使用 `ChartPoint` 标识；同一组点不会重复报告；仍报告所有可行子格局。
/// 角点参与后，十曜单独可成的格局与 `aspect_patterns` 一致（成员映射
/// 为对应 `ChartPoint`）。
///
/// 任一十曜黄经、上升或中天非有限，`min_stellium_bodies` 不在 3..12，
/// 或任一容许度非有限/为负时返回错误；不调用星历、不修改 `Chart`。
/// 不包含虚点、阿拉伯点、中点、宫头或恒星参与，也不输出解释文本。
[[nodiscard]] std::expected<AspectPatternWithAnglesSet, std::string>
aspect_patterns_with_angles(const Chart& chart,
                            const AspectPatternOptions& options = {});

/// 相位格局名称（大三角、T 三角、大十字、Yod、风筝、神秘矩形、星群、
/// 摇篮、大六合、六合链、小三角、楔形、回旋镖 Yod、雷神之锤、大五分相、
/// 五分相三角、七分相三角、Eye、Irritation Triangle、Hard Wedge、
/// Dominant Triangle、三种 Learning Triangle、Search Triangle、
/// Irritation Rectangle、Trapeze）；未知枚举值为空。
[[nodiscard]] std::string_view
aspect_pattern_name(AspectPatternKind kind) noexcept;

/// 月球交点的取法；必须由调用方显式选择，不设默认偏好。
enum class NodeModel : std::uint8_t {
    TrueNode,  // 瞬时/振动升交点
    MeanNode,  // 平升交点
};

/// 西洋盘虚点类型。
///
/// `MeanLilith` 是平月球远地点（Mean Lilith），`TrueLilith` 是密切
/// 远地点（True Lilith）；`MeanPerigee`/`TruePerigee` 分别为平/真
/// 近地点，各自是对应远地点加 180°。
enum class LunarPointKind : std::uint8_t {
    NorthNode,
    SouthNode,
    MeanLilith,
    TrueLilith,
    MeanPerigee,
    TruePerigee,
};

/// 一个虚点的黄经、中心差分速度、逆行标志、星座与落宫。
struct LunarPointPosition {
    LunarPointKind kind = LunarPointKind::NorthNode;
    double longitude_deg = 0.0;
    /// 黄经速度（度/天），由 provider.lunar_points 在 TDB ±0.5 天的
    /// 中心差分得到；正值顺行、负值逆行。
    double speed_deg_per_day = 0.0;
    bool retrograde = false;
    ZodiacPosition zodiac{};
    /// 按调用方提供的宫头判定的宫位，1..12。
    std::uint8_t house = 1;
};

/// 交点、莉莉丝与近地点结果；`positions` 顺序固定为北交点、南交点、
/// 莉莉丝、真莉莉丝、近地点、真近地点。南交点为所选北交点加 180°；
/// 平莉莉丝取平远地点，真莉莉丝取 provider 的密切远地点；平/真近地点
/// 分别为对应远地点加 180°。
struct LunarPointSet {
    double jd_tdb = 0.0;
    NodeModel node_model = NodeModel::TrueNode;
    std::array<LunarPointPosition, 6> positions{};
};

/// 求指定 TDB 时刻的月球交点、莉莉丝与近地点，并按 `houses` 判定落宫。
///
/// 北/南交点采用 `node_model` 显式选择的真/平交点；平莉莉丝取
/// `provider.lunar_points` 的 `mean_apogee_deg`，真莉莉丝取其
/// `true_apogee_deg`；平/真近地点为对应远地点加 180°。
/// `provider.lunar_points` 在 `jd_tdb` 与 `jd_tdb ± 0.5` 天调用，三次
/// 调用中用于六点的黄经必须有限；速度为三点中心差分。`houses` 的宫头
/// 必须有限且覆盖六个虚点；时间、交点取法、宫头或 provider 结果非法时
/// 返回错误。
[[nodiscard]] std::expected<LunarPointSet, std::string>
lunar_point_positions(const EphemerisProvider& provider, double jd_tdb,
                      const HouseCusps& houses, NodeModel node_model);

/// 虚点名称：北交点、南交点、莉莉丝、真莉莉丝、近地点、真近地点；
/// 未知枚举值为空。
[[nodiscard]] std::string_view lunar_point_name(LunarPointKind kind) noexcept;

/// 含虚点的相位格局成员：十曜（按 `kBodyOrder`）与六个月球虚点（按
/// `LunarPointKind` 顺序：北交点、南交点、平莉莉丝、真莉莉丝、平近地点、
/// 真近地点）。
enum class AspectPatternMember : std::uint8_t {
    Sun,
    Moon,
    Mercury,
    Venus,
    Mars,
    Jupiter,
    Saturn,
    Uranus,
    Neptune,
    Pluto,
    NorthNode,
    SouthNode,
    MeanLilith,
    TrueLilith,
    MeanPerigee,
    TruePerigee,
};

/// 含虚点的相位格局；`points` 使用 `AspectPatternMember`。
struct AspectPatternWithLunarPoints {
    AspectPatternKind kind = AspectPatternKind::GrandTrine;
    std::vector<AspectPatternMember> points;
    std::optional<ZodiacSign> sign;
};

/// 含虚点的相位格局结果；`point_count` 固定为 16。
struct AspectPatternWithLunarPointsSet {
    AspectPatternOptions options{};
    NodeModel node_model = NodeModel::TrueNode;
    std::size_t point_count = 0;
    std::vector<AspectPatternWithLunarPoints> patterns;
};

/// 由本命盘十曜与六个月球虚点检测西方相位格局（虚点参与）。
///
/// 点位 = 十曜（`chart.bodies[0..9]`，`kBodyOrder`）+ 六个虚点（由
/// `lunar_point_positions(provider, chart.request.jd_tdb, chart.houses,
/// node_model)` 求得，顺序同 `LunarPointKind`），共 16 个
/// `AspectPatternMember`。几何与 `AspectPatternOptions` 沿用
/// `aspect_patterns`（各相位容许度独立；`quintile_orb_deg` 默认空不检测
/// 大五分相）；`min_stellium_bodies` 对本入口允许 3..16（默认 3），星群在
/// 全部 16 点上按归一化黄经每 30° 分组。结果每个成员组合只报告一次，按
/// 类型枚举序、星群按星座、其余按 `points` 升序排列；仍报告所有可行子
/// 格局。十曜单独可成的格局与 `aspect_patterns` 一致（成员映射为对应
/// `AspectPatternMember`）。
///
/// 需要十曜黄经有限、`min_stellium_bodies` 在 3..16、全部容许度有限且
/// 非负；虚点位置经由 `lunar_point_positions` 求得，因此需要
/// `chart.request.jd_tdb` 有限、`chart.houses` 十二宫头有限、`node_model`
/// 合法且 provider 在 `jd_tdb` 与 `jd_tdb ± 0.5` 天返回有限六点黄经。
/// 不读取 `Chart::aspects`、角点、中点、宫头或恒星参与；不调用星历
/// 内部状态、不修改 `Chart`；错误带
/// `aspect patterns with lunar points` 上下文。
[[nodiscard]] std::expected<AspectPatternWithLunarPointsSet, std::string>
aspect_patterns_with_lunar_points(
    const EphemerisProvider& provider, const Chart& chart,
    NodeModel node_model,
    const AspectPatternOptions& options = {});

/// 一条含月球虚点的黄经相位（十曜 + 六月球虚点 16 个
/// `AspectPatternMember` 锚点，与虚点参与格局共用成员枚举）。
///
/// `first`/`second` 按 `AspectPatternMember` 枚举顺序排列且
/// `first < second`；`kind`、精确相位角、角距与容许度来自 `AspectOrbs`
/// （默认五个主相位，次相位字段显式启用）；只按黄经最短角距匹配最佳相位，
/// 不判断入相/出相，不读取 `Chart::aspects`、角点、宫头或恒星。
struct LunarPointAspect {
    AspectPatternMember first = AspectPatternMember::Sun;
    AspectPatternMember second = AspectPatternMember::Moon;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 十曜与六月球虚点（16 点）之间的黄经相位结果；`aspects` 按 `first`、
/// `second` 的 `AspectPatternMember` 枚举顺序排列，每对至多一条最佳
/// 相位；`aspect_orbs` 回显本次采用的容许度，`node_model` 回显交点取法。
struct LunarPointAspectSet {
    AspectOrbs aspect_orbs{};
    NodeModel node_model = NodeModel::TrueNode;
    std::vector<LunarPointAspect> aspects;
};

/// 求十曜与六月球虚点之间的黄经相位。
///
/// 锚点为十曜（`chart.bodies[0..9]`，`kBodyOrder`）与六个月球虚点
/// （由 `lunar_point_positions(provider, chart.request.jd_tdb,
/// chart.houses, node_model)` 求得，顺序同 `LunarPointKind`），共 16 个
/// `AspectPatternMember`；对每对 `first < second` 按 `orbs` 调用
/// `match_aspect` 取最佳相位，每对至多一条，按枚举序排列。不额外加入
/// `Chart::angles` 的上升/中天、十二宫头、恒星或中点；仍不读取
/// `Chart::aspects` 或速度、不调用 `build_chart`、不修改 `Chart`。需要
/// 十曜与六虚点黄经有限、容许度合法、`node_model` 合法、`chart.request.jd_tdb`
/// 与 `chart.houses` 满足 `lunar_point_positions` 的前提，且 provider 成功；
/// 错误带 `lunar point aspects` 上下文。
[[nodiscard]] std::expected<LunarPointAspectSet, std::string>
lunar_point_aspects(const EphemerisProvider& provider, const Chart& chart,
                    NodeModel node_model,
                    const AspectOrbs& orbs = {});

/// 含宫头的相位格局成员：十曜（按 `kBodyOrder`）与十二宫头（按第 1..12 宫
/// 顺序），共 22 点。
enum class AspectPatternHouseMember : std::uint8_t {
    Sun,
    Moon,
    Mercury,
    Venus,
    Mars,
    Jupiter,
    Saturn,
    Uranus,
    Neptune,
    Pluto,
    House1,
    House2,
    House3,
    House4,
    House5,
    House6,
    House7,
    House8,
    House9,
    House10,
    House11,
    House12,
};

/// 一条含宫头的黄经相位（十曜 + 十二宫头 22 个
/// `AspectPatternHouseMember` 锚点，与宫头参与格局共用成员枚举）。
///
/// `first`/`second` 按 `AspectPatternHouseMember` 枚举顺序排列且
/// `first < second`；`kind`、精确相位角、角距与容许度来自 `AspectOrbs`
/// （默认五个主相位，次相位字段显式启用）；只按黄经最短角距匹配最佳相位，
/// 不判断入相/出相，不读取宫头速度、星体黄纬或 `Chart::aspects`。
struct HouseCuspAspect {
    AspectPatternHouseMember first =
        AspectPatternHouseMember::Sun;
    AspectPatternHouseMember second =
        AspectPatternHouseMember::Moon;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 十曜与十二宫头（22 点）之间的黄经相位结果；`aspects` 按 `first`、
/// `second` 的 `AspectPatternHouseMember` 枚举顺序排列，每对至多一条最佳
/// 相位；`aspect_orbs` 回显本次采用的容许度。
struct HouseCuspAspectSet {
    AspectOrbs aspect_orbs{};
    std::vector<HouseCuspAspect> aspects;
};

/// 求十曜与十二宫头之间的黄经相位。
///
/// 锚点为十曜（`kBodyOrder`）与十二宫头（`chart.houses.cusp_longitudes_deg`
/// 的第 1..12 宫），共 22 点；以 `orbs`（默认五个主相位，容许度逐项覆盖，
/// 次相位字段显式启用）按与 `Chart::aspects` 相同的 `match_aspect` 规则
/// 匹配最佳相位；不额外加入 `Chart::angles` 的上升/中天（通常与第 1/10
/// 宫头相同，但整宫制等宫制可能不同）。要求 `orbs` 合法、十曜黄经与十二
/// 宫头有限。不读取 `Chart::aspects`、星体黄纬或速度、不调用星历、不修改
/// `Chart`；错误带 `house cusp aspects` 上下文；不含 `Chart::angles` 的
/// 上升/中天、恒星、月球虚点、中点、七赫尔墨斯点、入相/出相、页面或 LAP。
[[nodiscard]] std::expected<HouseCuspAspectSet, std::string>
house_cusp_aspects(const Chart& chart,
                   const AspectOrbs& orbs = {});

/// 含宫头的相位格局；`points` 使用 `AspectPatternHouseMember`。
struct AspectPatternWithHouseCusps {
    AspectPatternKind kind = AspectPatternKind::GrandTrine;
    std::vector<AspectPatternHouseMember> points;
    std::optional<ZodiacSign> sign;
};

/// 含宫头的相位格局结果；`point_count` 固定为 22。
struct AspectPatternWithHouseCuspsSet {
    AspectPatternOptions options{};
    std::size_t point_count = 0;
    std::vector<AspectPatternWithHouseCusps> patterns;
};

/// 由本命盘十曜与十二宫头检测西方相位格局（宫头参与）。
///
/// 点位 = 十曜（`chart.bodies[0..9]`，`kBodyOrder`）+ 十二宫头
/// （`chart.houses.cusp_longitudes_deg[0..11]`，第 1..12 宫），共 22 点；
/// 不读取 `Chart::angles`、`Chart::aspects`、虚点、阿拉伯点、中点或恒星。
/// 判定沿用 `aspect_patterns` 的几何与 `AspectPatternOptions`（各相位
/// 容许度独立；`min_stellium_bodies` 对本入口允许 3..22，默认 3；星群按
/// 22 个点的同星座分组）；每颗成员使用 `AspectPatternHouseMember` 标识；
/// 同一组点不会重复报告；仍报告所有可行子格局。宫头取调用方给定宫头表，
/// 通常第 1 宫头为上升、第 10 宫头为中天；本入口不额外加入 `Chart::angles`，
/// 因此与 `aspect_patterns_with_angles` 的角点来源不同，结果不要求一致。
///
/// 任一十曜或十二宫头黄经非有限、`min_stellium_bodies` 不在 3..22、或任一
/// 容许度非有限/为负时返回错误；不调用星历、不修改 `Chart`；不包含宫头
/// 与上升/中天的额外关系、其他点集或解释文本。
[[nodiscard]] std::expected<AspectPatternWithHouseCuspsSet, std::string>
aspect_patterns_with_house_cusps(
    const Chart& chart,
    const AspectPatternOptions& options = {});

/// 含七赫尔墨斯点的相位格局成员：十曜（按 `kBodyOrder`）与七赫尔墨斯点
/// （按 `LotKind` 顺序：福点、精神点、爱欲点、必然点、勇气点、胜利点、
/// 复仇点），共 17 点。
enum class AspectPatternLotMember : std::uint8_t {
    Sun,
    Moon,
    Mercury,
    Venus,
    Mars,
    Jupiter,
    Saturn,
    Uranus,
    Neptune,
    Pluto,
    Fortune,
    Spirit,
    Eros,
    Necessity,
    Courage,
    Victory,
    Nemesis,
};

/// 含七赫尔墨斯点的相位格局；`points` 使用 `AspectPatternLotMember`。
struct AspectPatternWithHermeticLots {
    AspectPatternKind kind = AspectPatternKind::GrandTrine;
    std::vector<AspectPatternLotMember> points;
    std::optional<ZodiacSign> sign;
};

/// 含七赫尔墨斯点的相位格局结果；`point_count` 固定为 17。
struct AspectPatternWithHermeticLotsSet {
    AspectPatternOptions options{};
    std::size_t point_count = 0;
    bool day_chart = false;
    std::vector<AspectPatternWithHermeticLots> patterns;
};

/// 由本命盘十曜与七赫尔墨斯点检测西方相位格局（赫尔墨斯点参与）。
///
/// 点位 = 十曜（`chart.bodies[0..9]`，`kBodyOrder`）+ `hermetic_lots` 的
/// 七个点（福点、精神点、爱欲点、必然点、勇气点、胜利点、复仇点），共
/// 17 点；继承 `hermetic_lots` 的全部前提（七古典行星、上升/宫头、地球
/// 定向、真黄赤交角与地点），错误带 `aspect patterns with hermetic lots`
/// 上下文。判定沿用 `aspect_patterns` 的几何与 `AspectPatternOptions`
/// （各相位容许度独立；`min_stellium_bodies` 对本入口允许 3..17，默认 3；
/// 星群按 17 个点的同星座分组）；每颗成员使用 `AspectPatternLotMember`
/// 标识；同一组点不会重复报告；仍报告所有可行子格局；`day_chart` 回显
/// 七点计算的昼夜判定。不读取 `Chart::angles`（除 `hermetic_lots` 前提）、
/// `Chart::aspects`、虚点、中点或恒星，不调用星历、不修改 `Chart`；不
/// 包含其他阿拉伯点、宫头/辅助点/恒星参与或解释文本。
[[nodiscard]] std::expected<AspectPatternWithHermeticLotsSet, std::string>
aspect_patterns_with_hermetic_lots(
    const Chart& chart,
    const AspectPatternOptions& options = {});

/// 一条含七赫尔墨斯点的黄经相位（十曜 + 七赫尔墨斯点 17 个
/// `AspectPatternLotMember` 锚点，与赫尔墨斯点参与格局共用成员枚举）。
///
/// `first`/`second` 按 `AspectPatternLotMember` 枚举顺序排列且
/// `first < second`；`kind`、精确相位角、角距与容许度来自 `AspectOrbs`
/// （默认五个主相位，次相位字段显式启用）；只按黄经最短角距匹配最佳相位，
/// 不判断入相/出相，不读取 `Chart::aspects`、黄纬或速度、角点（除
/// `hermetic_lots` 前提）、宫头或恒星。
struct HermeticLotAspect {
    AspectPatternLotMember first =
        AspectPatternLotMember::Sun;
    AspectPatternLotMember second =
        AspectPatternLotMember::Moon;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 十曜与七赫尔墨斯点（17 点）之间的黄经相位结果；`aspects` 按 `first`、
/// `second` 的 `AspectPatternLotMember` 枚举顺序排列，每对至多一条最佳
/// 相位；`aspect_orbs` 回显本次采用的容许度，`day_chart` 回显 `hermetic_lots`
/// 的昼夜判定。
struct HermeticLotAspectSet {
    AspectOrbs aspect_orbs{};
    bool day_chart = false;
    std::vector<HermeticLotAspect> aspects;
};

/// 求十曜与七赫尔墨斯点之间的黄经相位。
///
/// 锚点为十曜（`chart.bodies[0..9]`，`kBodyOrder`）与 `hermetic_lots(chart)`
/// 的七个点（福点、精神点、爱欲点、必然点、勇气点、胜利点、复仇点），共
/// 17 个 `AspectPatternLotMember`；对每对 `first < second` 以 `orbs`（默认
/// 五个主相位，容许度逐项覆盖，次相位字段显式启用）调用 `match_aspect`
/// 取最佳相位，每对至多一条，按枚举序排列。不额外加入上升/中天、十二宫
/// 头、月球虚点、恒星或中点；仍不读取 `Chart::aspects` 或速度、不调用
/// 星历、不修改 `Chart`。需要容许度合法并满足 `hermetic_lots` 的全部前提
/// （七古典行星、上升、宫头、地球定向、真黄赤交角与地点等），`hermetic_lots`
/// 的错误原样带 `hermetic lot aspects` 上下文传播；不含入相/出相、应用
/// 视图或 LAP。
[[nodiscard]] std::expected<HermeticLotAspectSet, std::string>
hermetic_lot_aspects(const Chart& chart,
                     const AspectOrbs& orbs = {});

/// 含四辅助点的相位格局成员：十曜（按 `kBodyOrder`）与宿命点、反宿命点、
/// 东升点、西降点，共 14 点。
enum class AspectPatternAuxiliaryPointMember : std::uint8_t {
    Sun,
    Moon,
    Mercury,
    Venus,
    Mars,
    Jupiter,
    Saturn,
    Uranus,
    Neptune,
    Pluto,
    Vertex,
    AntiVertex,
    EastPoint,
    WestPoint,
};

/// 含四辅助点的相位格局；`points` 使用
/// `AspectPatternAuxiliaryPointMember`。
struct AspectPatternWithAuxiliaryPoints {
    AspectPatternKind kind = AspectPatternKind::GrandTrine;
    std::vector<AspectPatternAuxiliaryPointMember> points;
    std::optional<ZodiacSign> sign;
};

/// 含四辅助点的相位格局结果；`point_count` 固定为 14，并回显辅助点集的
/// 地方视恒星时、真黄赤交角与纬度。
struct AspectPatternWithAuxiliaryPointsSet {
    AspectPatternOptions options{};
    std::size_t point_count = 0;
    double local_sidereal_deg = 0.0;
    double true_obliquity_deg = 0.0;
    double latitude_deg = 0.0;
    std::vector<AspectPatternWithAuxiliaryPoints> patterns;
};

/// 由本命盘十曜与四辅助点检测西方相位格局（辅助点参与）。
///
/// 点位 = 十曜（`chart.bodies[0..9]`，`kBodyOrder`）+
/// `auxiliary_points` 的宿命点、反宿命点、东升点、西降点（`AuxiliaryPointKind`
/// 顺序），共 14 点；继承 `auxiliary_points` 的全部前提（GAST、真黄赤
/// 交角、地点与十二宫头）；判定沿用 `aspect_patterns` 的几何与
/// `AspectPatternOptions`（`min_stellium_bodies` 允许 3..14，默认 3；星群按
/// 14 个点的同星座分组）；每颗成员使用
/// `AspectPatternAuxiliaryPointMember` 标识；同一组点不会重复报告；结果
/// 按类型枚举序、星群按星座、其余按 `points` 字典序；回显辅助点集的
/// 地方视恒星时、真黄赤交角与纬度。不读取 `Chart::aspects`、角点、虚点、
/// 阿拉伯点、中点或恒星，不调用星历、不修改 `Chart`；不包含其他点集、
/// 宫头参与或解释文本。
[[nodiscard]] std::expected<AspectPatternWithAuxiliaryPointsSet, std::string>
aspect_patterns_with_auxiliary_points(
    const Chart& chart,
    const AspectPatternOptions& options = {});

/// 西洋辅助点：宿命点、反宿命点、东升点与西降点。
///
/// `Vertex`/`AntiVertex` 是主垂圈与黄道在西/东两侧的交点；`EastPoint` 是
/// 同一地方视恒星时下赤道处的上升点（Equatorial Ascendant），`WestPoint`
/// 为其 180° 对点（赤道下降点）。
enum class AuxiliaryPointKind : std::uint8_t {
    Vertex,
    AntiVertex,
    EastPoint,
    WestPoint,
};

/// 一个辅助点的黄经、星座与按本命宫头判定的落宫。
struct AuxiliaryPointPosition {
    AuxiliaryPointKind kind = AuxiliaryPointKind::Vertex;
    double longitude_deg = 0.0;
    ZodiacPosition zodiac{};
    std::uint8_t house = 1;
};

/// 辅助点结果；`positions` 顺序固定为宿命点、反宿命点、东升点、西降点。
struct AuxiliaryPointSet {
    double local_sidereal_deg = 0.0;
    double true_obliquity_deg = 0.0;
    double latitude_deg = 0.0;
    std::array<AuxiliaryPointPosition, 4> positions{};
};

/// 由已建西洋盘求宿命点、反宿命点、东升点与西降点。
///
/// 以 `orientation.gast_deg` 与地点求地方视恒星时：宿命点取主垂圈与黄道
/// 在西侧的交点，反宿命点为其 180° 对点；东升点取同一恒星时与真黄赤
/// 交角下赤道处的上升点（`angles(..., 0°)`），西降点为其 180° 对点。
/// 结果按本命宫头判定落宫，并保存实际采用的地方视恒星时、真黄赤交角与
/// 纬度。若主垂圈与黄道的交点恰在天顶/天底，东/西分支没有唯一值，返回
/// 错误；在地理赤道且交点不重合于天顶/天底时按西侧交点计算。
///
/// 要求 GAST 有限、真黄赤交角在 `(0, 90)`、地点纬度严格在 `(-90, 90)`、
/// 经度有限、宫头有限且覆盖四个点；不要求行星、上升/中天、速度或 GMST，
/// 不调用星历、不修改 `Chart`。不包含真莉莉丝、近地点、Vertex 以外的
/// 小行星/凯龙/地球点、相位或页面/LAP。见
/// [ADR-0215](../../docs/adr/0215-western-auxiliary-points.md)。
[[nodiscard]] std::expected<AuxiliaryPointSet, std::string>
auxiliary_points(const Chart& chart);

/// 辅助点名称：宿命点、反宿命点、东升点、西降点；未知枚举值为空。
[[nodiscard]] std::string_view
auxiliary_point_name(AuxiliaryPointKind kind) noexcept;

/// 一条含四辅助点的黄经相位（十曜 + 宿命点、反宿命点、东升点、西降点
/// 14 个 `AspectPatternAuxiliaryPointMember` 锚点，与辅助点参与格局共用
/// 成员枚举）。
///
/// `first`/`second` 按 `AspectPatternAuxiliaryPointMember` 枚举顺序排列且
/// `first < second`；`kind`、精确相位角、角距与容许度来自 `AspectOrbs`
/// （默认五个主相位，次相位字段显式启用）；只按黄经最短角距匹配最佳相位，
/// 不判断入相/出相，不读取 `Chart::aspects`、速度、恒星或中点。
struct AuxiliaryPointAspect {
    AspectPatternAuxiliaryPointMember first =
        AspectPatternAuxiliaryPointMember::Sun;
    AspectPatternAuxiliaryPointMember second =
        AspectPatternAuxiliaryPointMember::Moon;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 十曜与四辅助点（14 点）之间的黄经相位结果；`aspects` 按 `first`、
/// `second` 的 `AspectPatternAuxiliaryPointMember` 枚举顺序排列，每对至多
/// 一条最佳相位；`aspect_orbs` 回显本次采用的容许度，并回显辅助点集的
/// 地方视恒星时、真黄赤交角与纬度。
struct AuxiliaryPointAspectSet {
    AspectOrbs aspect_orbs{};
    double local_sidereal_deg = 0.0;
    double true_obliquity_deg = 0.0;
    double latitude_deg = 0.0;
    std::vector<AuxiliaryPointAspect> aspects;
};

/// 求十曜与四辅助点之间的黄经相位。
///
/// 锚点为十曜（`chart.bodies[0..9]`，`kBodyOrder`）与
/// `auxiliary_points(chart)` 的宿命点、反宿命点、东升点、西降点（共 14 个
/// `AspectPatternAuxiliaryPointMember`）；对每对 `first < second` 以 `orbs`
/// （默认五个主相位，容许度逐项覆盖，次相位字段显式启用）调用
/// `match_aspect` 取最佳相位，每对至多一条，按枚举序排列。不额外加入
/// 上升/中天、十二宫头、月球虚点、七赫尔墨斯点、恒星或中点；仍不读取
/// `Chart::aspects` 或速度、不调用星历、不修改 `Chart`。需要容许度合法并
/// 满足 `auxiliary_points` 的全部前提（GAST、真黄赤交角、地点与宫头覆盖
/// 四点等），`auxiliary_points` 的错误原样带 `auxiliary point aspects`
/// 上下文传播；不含入相/出相、应用视图或 LAP。
[[nodiscard]] std::expected<AuxiliaryPointAspectSet, std::string>
auxiliary_point_aspects(const Chart& chart,
                        const AspectOrbs& orbs = {});

/// 法达（Firdaria）主周期的统治者：七古典行星与南北交点。
enum class FirdariaRuler : std::uint8_t {
    Sun,
    Moon,
    Mercury,
    Venus,
    Mars,
    Jupiter,
    Saturn,
    NorthNode,
    SouthNode,
};

/// 夜生盘南北交点的两种传统排法。
///
/// `AfterAllPlanets`：阿布·马沙尔/比鲁尼一系，昼生与夜生都把交点放在
/// 七曜之后（70–75 岁）；`AfterMars`：博纳蒂/佐勒一系，夜生把交点放在
/// 火星之后（39–44 岁），昼生仍与前者相同。
enum class FirdariaNodePlacement : std::uint8_t {
    AfterAllPlanets,
    AfterMars,
};

/// 行星法达主周期的子周期划分方法。
///
/// `Equal`：古典七等分，每颗行星主周期分成七个等长行星子周期，从主星起
/// 沿迦勒底顺序循环；`AbProportional`：现代 AB 比例法，七曜与南北交点
/// 共九位参与者，每位按自身法达年数占 75 年的比例分得主周期年数。
enum class FirdariaSubperiodMethod : std::uint8_t {
    Equal,
    AbProportional,
};

/// 法达选项。年长默认采用 365.2422 天；节点主周期默认不细分。
struct FirdariaOptions {
    /// 一个法达年的 TDB 天数，须为正有限值。
    double year_days = 365.2422;
    /// 是否包含北/南交点主周期。
    bool include_nodes = true;
    /// 夜生盘节点位置；昼生两种排法相同。
    FirdariaNodePlacement node_placement =
        FirdariaNodePlacement::AfterAllPlanets;
    /// 完整周期的重复轮数；只接受 1（75/70 年）或 2（150/140 年）。
    std::uint8_t cycle_count = 1;
    /// 主周期的子周期划分方法；默认古典七等分。AB 比例法只接受
    /// `include_nodes=true`；节点主周期默认不细分，启用
    /// `include_node_subperiods` 时也按九位参与者比例细分。
    FirdariaSubperiodMethod subperiod_method =
        FirdariaSubperiodMethod::Equal;
    /// 是否把南北交点主周期也细分。默认 false（节点主周期没有子周期）；
    /// 设为 true 且使用 `Equal` 时，节点主周期被分成七个等长行星子周期，
    /// 从火星起沿迦勒底顺序循环；`AbProportional` 时节点主周期按九位
    /// 参与者比例分成九个子周期，从该节点主星起沿本命九位序列循环。
    bool include_node_subperiods = false;
    /// 细分层级：1 只返回主周期；2 返回主周期与 `subperiods`（默认，
    /// 与既有行为一致）；3 再为每个 L2 生成第三层 `children`；4 再为每个
    /// L3 生成第四层 `children`；5、6 继续按同一规则递归生成第五、六层
    /// `children`。每一层沿用父层的方法：`Equal` 从父周期主星起沿迦勒底
    /// 顺序分成七个等长段；`AbProportional` 从父周期主星起沿本命九位主
    /// 序列循环、以各参与者法达年数/75 的比例分成九段；末段终点对齐父
    /// 周期终点。只接受 1..6；层数越高子周期数按 7/9 倍指数增长，调用方
    /// 自行控制上限。
    std::uint8_t max_level = 2;
};

/// 法达子周期。默认行星主周期被分成七个等长的行星子周期；AB 比例法下
/// 分成七曜加南北交点共九个按年数加权的子周期；节点主周期默认没有
/// 子周期，`FirdariaOptions::include_node_subperiods=true` 时经典七等分法
/// 把节点主周期分成七个等长行星子周期，AB 比例法把它分成九个按年数
/// 加权的子周期。
struct FirdariaSubperiod {
    FirdariaRuler ruler = FirdariaRuler::Sun;
    double start_age_years = 0.0;
    double end_age_years = 0.0;
    double start_jd_tdb = 0.0;
    double end_jd_tdb = 0.0;
    /// 子周期的子周期；由父周期按其统治者与同一细分方法递归生成，
    /// 达到 `max_level` 时为空。
    std::vector<FirdariaSubperiod> children;
};

/// 法达主周期；`subperiods` 在经典法下对行星为七项、AB 比例法下为九项，
/// 对南北交点默认 0 项；经典法且 `include_node_subperiods=true` 时为七项。
struct FirdariaMajorPeriod {
    FirdariaRuler ruler = FirdariaRuler::Sun;
    double start_age_years = 0.0;
    double end_age_years = 0.0;
    double start_jd_tdb = 0.0;
    double end_jd_tdb = 0.0;
    std::vector<FirdariaSubperiod> subperiods;
};

/// 法达周期表；`majors` 按时间顺序排列。
struct FirdariaSet {
    double natal_jd_tdb = 0.0;
    double year_days = 365.2422;
    bool day_chart = false;
    bool include_nodes = true;
    FirdariaNodePlacement node_placement =
        FirdariaNodePlacement::AfterAllPlanets;
    FirdariaSubperiodMethod subperiod_method =
        FirdariaSubperiodMethod::Equal;
    bool include_node_subperiods = false;
    std::uint8_t cycle_count = 1;
    std::vector<FirdariaMajorPeriod> majors;
    /// 本次使用的细分层级（1..6），回显选项。
    std::uint8_t max_level = 2;
};

/// 指定时刻所在的法达主/子周期；节点主周期默认没有 `subperiod`，
/// `include_node_subperiods=true` 时（经典法或 AB 法）可有子周期。
/// `max_level` 为 3 时 `subsubperiod` 给出第三层子周期（若存在）；
/// `max_level` 为 4 时 `subsubsubperiod` 给出第四层子周期（若存在）。
/// `max_level` 为 5 时 `deeper_subperiods[0]` 为第五层匹配子周期，为 6
/// 时 `deeper_subperiods[1]` 为第六层匹配子周期；未达到对应层级时为空。
struct FirdariaMoment {
    double age_years = 0.0;
    FirdariaMajorPeriod major{};
    std::optional<FirdariaSubperiod> subperiod;
    std::optional<FirdariaSubperiod> subsubperiod;
    std::optional<FirdariaSubperiod> subsubsubperiod;
    std::vector<FirdariaSubperiod> deeper_subperiods;
};

/// 由本命盘求法达周期表（主周期与行星子周期）。
///
/// 昼夜沿用 `part_of_fortune` 的太阳几何高度判定（高度 `> 0°` 为昼生），
/// 因此只需本命太阳位置、真黄赤交角、GAST 与地点有限有效；不需要十曜
/// 齐全或宫头。七曜主周期按迦勒底顺序从昼生太阳/夜生月亮开始：
/// 太阳 10、金星 8、水星 13、月亮 9、土星 11、木星 12、火星 7 年；
/// 含节点时北交点 3 年、南交点 2 年；每颗行星主周期分成七个等长行星
/// 子周期，从该主周期统治者起沿迦勒底顺序循环；节点主周期默认不细分，
/// `options.include_node_subperiods=true` 时也分成七个等长行星子周期，
/// 但从火星起沿迦勒底顺序循环（火星、太阳、金星、水星、月亮、土星、
/// 木星）。`options.subperiod_method=AbProportional` 时改用现代 AB 比例
/// 法：行星主周期分成九个子周期，参与者为依本命昼夜与节点位置排定的
/// 七曜加南北交点序列，从主周期统治者起循环；每位时长为主周期年数乘
/// 该参与者自身法达年数再除以 75。AB 法要求 `include_nodes=true`；
/// 节点主周期默认不细分，`include_node_subperiods=true` 时也按同一九位
/// 比例规则分成九个子周期，从该节点主星起沿本命九位序列循环（每位时长
/// 为节点主周期年数乘该参与者法达年数再除以 75，九项之和等于节点主周期
/// 年数）。
/// `options.max_level` 为 1 时只返回主周期、不生成 L2；为 2（默认）时
/// 生成 L2 子周期；为 3 时再为每个 L2 生成第三层 `children`；为 4 时
/// 再为每个 L3 生成第四层 `children`；为 5、6 时继续按同一规则递归生成
/// 第五、六层 `children`。每一层沿用父层方法：`Equal` 从
/// 父周期主星起沿迦勒底顺序分成七个等长段；`AbProportional` 从父周期
/// 主星起沿本命九位主序列循环、以各参与者法达年数/75 的比例分成九段；
/// 各层起止年龄与 TDB 连续拼接，末段终点复用父周期终点，节点主周期
/// 同样遵循这些规则。
/// 从 `chart.request.jd_tdb` 起算，`year_days` 可由调用方覆盖；超过一轮
/// 后按同一顺序重复。要求选项有限/合法，否则返回错误。本函数不调用
/// 星历、不修改 `Chart`、不写入相位或盘项，也不接入 LAP/界面。
[[nodiscard]] std::expected<FirdariaSet, std::string>
firdaria_periods(const Chart& chart,
                 const FirdariaOptions& options = {});

/// 求目标 TDB 时刻所在的法达主/子周期。
///
/// 区间按左闭右开处理；目标早于本命或晚于本次周期表末尾时返回错误。
/// 节点主周期默认没有子周期；`max_level` 为 3 时同时返回第三层
/// `subsubperiod`（若目标落在 L3 内）；`max_level` 为 4 时同时返回第四层
/// `subsubsubperiod`（若目标落在 L4 内）；`max_level` 为 5、6 时
/// `deeper_subperiods` 依次给出第五、六层匹配子周期（若目标落在对应
/// 层级内）。其余输入、昼夜与选项规则同 `firdaria_periods`。
[[nodiscard]] std::expected<FirdariaMoment, std::string>
firdaria_at(const Chart& chart, double target_jd_tdb,
            const FirdariaOptions& options = {});

/// 法达统治者名称：太阳、月亮、水星、金星、火星、木星、土星、
/// 北交点、南交点；未知枚举值为空。
[[nodiscard]] std::string_view
firdaria_ruler_name(FirdariaRuler ruler) noexcept;

/// 小限（Profections）年主／月主的传统星座统治者（七古典行星）。
enum class ProfectionRuler : std::uint8_t {
    Sun,
    Moon,
    Mercury,
    Venus,
    Mars,
    Jupiter,
    Saturn,
};

/// 小限的计数方向。顺行是传统通例；逆行计数是显式研究选项，不作为默认。
enum class ProfectionDirection : std::uint8_t {
    Direct,
    Converse,
};

/// 小限月与日的等分口径。
///
/// `TwelveEqual` 为既有默认：每年十二等分月、每月十二等分日；
/// `ThirteenEqual` 为十三等分口径：每年十三等分月、每月十三等分日，
/// 第十三个月重复年主星座，第十三个日度段重复月主星座。两者都使用本仓库
/// 的固定回归年等分模型，不使用太阳返照或固定 28 天月。
enum class ProfectionDivision : std::uint8_t {
    TwelveEqual,
    ThirteenEqual,
};

/// 小限选项。
struct ProfectionOptions {
    /// 一个回归年的 TDB 天数，须为正有限值；默认为 365.2422。
    double year_days = 365.2422;
    /// 可选起点黄经；空值取本命上升点。起点只取所在星座，按整宫计数。
    std::optional<double> origin_longitude_deg;
    /// 从起点向前或向后计数。
    ProfectionDirection direction = ProfectionDirection::Direct;
    /// 月与日的等分口径；默认十二等分，保持既有行为。
    ProfectionDivision division = ProfectionDivision::TwelveEqual;
};

/// 一个年或月的小限结果；`house` 是自起点沿计数方向数的 1..12。
struct ProfectionPeriod {
    ZodiacSign sign = ZodiacSign::Aries;
    ProfectionRuler ruler = ProfectionRuler::Sun;
    std::uint8_t house = 1;
    double start_jd_tdb = 0.0;
    double end_jd_tdb = 0.0;
};

/// 某目标时刻的年度、月度、日度与时度小限。
struct ProfectionResult {
    double natal_jd_tdb = 0.0;
    double target_jd_tdb = 0.0;
    double year_days = 365.2422;
    double age_years = 0.0;
    std::uint64_t completed_years = 0;
    double origin_longitude_deg = 0.0;
    ZodiacPosition origin_zodiac{};
    ProfectionDirection direction =
        ProfectionDirection::Direct;
    /// 目标所在的小限月份；十二等分为 0..11，十三等分为 0..12。
    std::uint8_t month_index = 0;
    ProfectionPeriod year{};
    ProfectionPeriod month{};
    /// 月内日度小限的序号；十二等分为 0..11，十三等分为 0..12。
    std::uint8_t day_index = 0;
    /// 月内日度小限；十二等分口径为十二份，十三等分口径为十三份。
    ProfectionPeriod day{};
    /// 日内时度小限的序号；十二等分为 0..11，十三等分为 0..12。
    std::uint8_t hour_index = 0;
    /// 日内时度小限；十二等分口径为十二份，十三等分口径为十三份。
    ProfectionPeriod hour{};
    /// 本次结果采用的月/日/时等分口径。
    ProfectionDivision division =
        ProfectionDivision::TwelveEqual;
};

/// 求目标 TDB 时刻的年度、月度、日度与时度小限。
///
/// 年龄以 `chart.request.jd_tdb` 为起点，按
/// `age_years = (target_jd_tdb - natal_jd_tdb) / year_days` 计算；完成年数
/// 为年龄的整数年，年界为 `natal + n * year_days`。年龄 0（出生至第一年
/// 末）为第一宫，之后每完成一年前进一宫，每 12 年循环。起点默认为本命
/// 上升点，也可用 `origin_longitude_deg` 显式给出任意黄经；仅取起点所在
/// 星座，按整宫制从该星座起数。
///
/// 一年等分为 12 或 13 个月（由 `division` 决定），目标所在月份
/// `month_index` 相应为 0..11 或 0..12；月份从当年小限星座起，每月前进
/// 一宫，十三等分口径的第十三个月重复当年小限星座。每个月再等分为
/// 12 或 13 个日度小限，`day_index` 相应为 0..11 或 0..12，每份长度为
/// `year_days / (月数 × 日数)`；日度从该月小限星座起再每份前进一宫，
/// 十三等分口径的第十三个日度段重复当月小限星座。每个日度再等分为
/// 12 或 13 个时度小限，`hour_index` 相应为 0..11 或 0..12，每份长度为
/// `year_days / (月数 × 日数 × 时数)`；时度从该日度小限星座起再每份前进
/// 一宫，十三等分口径的第十三个时度段重复当日小限星座。`direction` 为
/// `Direct` 时按星座顺行计数，`Converse` 时按逆行计数；`house` 始终是
/// 从起点沿所选方向数的 1..12。年主／月主／日主／时主是所得星座的传统
/// 守护星：白羊/天蝎火星，金牛/天秤金星，双子/处女水星，巨蟹月亮，
/// 狮子太阳，射手/双鱼木星，摩羯/水瓶土星。
///
/// 只读取本命 TDB 与起点黄经（默认本命上升点）；不调用星历、不修改
/// `Chart`。选项非法、时间非有限、目标早于本命、起点非法、年龄过大
/// 或缺少有限上升点时返回错误。月度、日度与时度均采用固定年长的等分模型，
/// 不使用太阳返照时刻、固定 28 天月或太阳逐宫月份；十三等分口径是本仓库
/// 对公开十三等分传统的固定年长等分实现，不等同于固定 28 天月或太阳
/// 返照月界。其他历史日度法（如一日一宫）、太阳返照年界与中世纪
/// 小限不在本函数范围；连续度数小限由 `medieval_profection_at` 提供。
[[nodiscard]] std::expected<ProfectionResult, std::string>
profection_at(const Chart& chart, double target_jd_tdb,
              const ProfectionOptions& options = {});

/// 固定日长小限选项；与 `profection_at` 的年等分日、月内日度相互独立。
struct FixedDayProfectionOptions {
    /// 每宫推进天数，须为正有限值；默认为 1（一日一宫）。
    double days_per_house = 1.0;
    /// 可选起点黄经；空值取本命上升点。起点只取所在星座，按整宫计数。
    std::optional<double> origin_longitude_deg;
    /// 从起点向前或向后计数。
    ProfectionDirection direction = ProfectionDirection::Direct;
};

/// 固定日长小限结果；`day` 是自本命起连续推进的固定日。
struct FixedDayProfectionResult {
    double natal_jd_tdb = 0.0;
    double target_jd_tdb = 0.0;
    double days_per_house = 1.0;
    double origin_longitude_deg = 0.0;
    ZodiacPosition origin_zodiac{};
    ProfectionDirection direction = ProfectionDirection::Direct;
    /// 自本命起完成的完整日数。
    std::uint64_t completed_days = 0;
    /// 日序号 `completed_days % 12`，0..11。
    std::uint8_t day_index = 0;
    /// 目标所在固定日的小限日主与区间。
    ProfectionPeriod day{};
};

/// 求目标 TDB 时刻所在的固定日长小限（一日一宫）。
///
/// 自本命时刻起每 `days_per_house`（默认 1）天推进一宫：`completed_days`
/// 为完整步数、`day_index = completed_days % 12`；日主星座从起点星座
///（默认本命上升，只取所在星座）出发，按 `direction` 每步沿整宫前进
/// 一宫（逆行时后退一宫），日主为该星座的传统守护星，
/// `day.house = day_index + 1`，区间为
/// `[natal + n*days_per_house, natal + (n+1)*days_per_house)`。
/// 本函数不使用年度小限年界，也不等同于 `profection_at` 的年等分日或
/// 月内日度；只读取本命 TDB 与起点黄经（默认本命上升点），不调用星历、
/// 不修改 `Chart`。选项非法、时间非有限、目标早于本命、起点非法、缺少
/// 有限上升点或步数过大时返回错误。不包含时度小限（另见
/// `profection_at`）、其他年/月制、页面或 LAP。
[[nodiscard]] std::expected<FixedDayProfectionResult, std::string>
fixed_day_profection_at(const Chart& chart, double target_jd_tdb,
                        const FixedDayProfectionOptions& options = {});

/// 固定月长小限选项；与 `profection_at` 的年等分月相互独立。
struct FixedMonthProfectionOptions {
    /// 每月天数，须为正有限值；默认为 28。
    double days_per_month = 28.0;
    /// 可选起点黄经；空值取本命上升点。起点只取所在星座，按整宫计数。
    std::optional<double> origin_longitude_deg;
    /// 从起点向前或向后计数。
    ProfectionDirection direction = ProfectionDirection::Direct;
};

/// 固定月长小限结果；`month` 是自本命起连续推进的固定月。
struct FixedMonthProfectionResult {
    double natal_jd_tdb = 0.0;
    double target_jd_tdb = 0.0;
    double days_per_month = 28.0;
    double origin_longitude_deg = 0.0;
    ZodiacPosition origin_zodiac{};
    ProfectionDirection direction = ProfectionDirection::Direct;
    /// 自本命起完成的完整固定月数。
    std::uint64_t completed_months = 0;
    /// 月序号 `completed_months % 12`，0..11。
    std::uint8_t month_index = 0;
    /// 目标所在固定月的小限月主与区间。
    ProfectionPeriod month{};
};

/// 求目标 TDB 时刻所在的固定月长小限。
///
/// 自本命时刻起每 `days_per_month`（默认 28）天为一个固定月，月序号
/// `completed_months` 每过一个整月加一，`month_index = completed_months % 12`；
/// 月主星座从起点星座（默认本命上升，起点只取所在星座）出发，按
/// `direction` 每过一月沿整宫前进一宫（逆行时后退一宫），月主为该星座
/// 的传统守护星，`month.house = month_index + 1`，区间为
/// `[natal + n*days_per_month, natal + (n+1)*days_per_month)`。
/// 本函数不使用年度小限年界，也不等同于 `profection_at` 的年等分月或
/// 太阳返照月；只读取本命 TDB 与起点黄经（默认本命上升点），不调用
/// 星历、不修改 `Chart`。选项非法、时间非有限、目标早于本命、起点非法、
/// 缺少有限上升点或月数过大时返回错误。不包含时度小限（另见
/// `profection_at`）、固定日长日度法
///（另由 `fixed_day_profection_at` 提供）、固定 28 天以外的其他月制、
/// 页面或 LAP。
[[nodiscard]] std::expected<FixedMonthProfectionResult, std::string>
fixed_month_profection_at(const Chart& chart, double target_jd_tdb,
                          const FixedMonthProfectionOptions& options = {});

/// 太阳返照年内的月制。
enum class SolarProfectionMonthDivision : std::uint8_t {
    SunAdvance,     // 默认：太阳相对本命太阳每推进 30° 为一个月
    TwelveEqual,    // 实际太阳返照年等分为 12 个月
    ThirteenEqual,  // 实际太阳返照年等分为 13 个月
};

/// 太阳返照年与太阳 30° 月的小限选项。
struct SolarProfectionOptions {
    /// 可选起点黄经；空值取本命上升点。起点只取所在星座，按整宫计数。
    std::optional<double> origin_longitude_deg;
    /// 从起点向前或向后计数；顺行为传统通例，逆行为显式选项。
    ProfectionDirection direction = ProfectionDirection::Direct;
    /// 月制：默认 `SunAdvance`（太阳 30° 推进，太阳相对本命太阳每
    /// 30° 为一个月，`month_index` 0..11）；`TwelveEqual` 将实际太阳
    /// 返照年 `[年起点, 年终点)` 等分为 12 个月；`ThirteenEqual` 等分为
    /// 13 个月（`month_index` 0..12，第十三个月重复年主星座）。
    SolarProfectionMonthDivision month_division =
        SolarProfectionMonthDivision::SunAdvance;
};

/// 目标时刻的太阳返照年/太阳 30° 月小限结果。
struct SolarProfectionResult {
    double natal_jd_tdb = 0.0;
    double target_jd_tdb = 0.0;
    double natal_sun_longitude_deg = 0.0;
    double target_sun_longitude_deg = 0.0;
    /// 目标太阳相对本命太阳的顺行推进角，[0, 360)。
    double sun_advance_deg = 0.0;
    /// 完成的太阳返照年数；年 0 为出生至第一次太阳返照。
    std::uint64_t completed_years = 0;
    double origin_longitude_deg = 0.0;
    ZodiacPosition origin_zodiac{};
    ProfectionDirection direction =
        ProfectionDirection::Direct;
    /// 目标所在太阳月，0..11。
    std::uint8_t month_index = 0;
    ProfectionPeriod year{};
    ProfectionPeriod month{};
    /// 本次结果采用的月制（回显选项）。
    SolarProfectionMonthDivision month_division =
        SolarProfectionMonthDivision::SunAdvance;
};

/// 求目标 TDB 时刻的太阳返照年/太阳 30° 月小限。
///
/// 年 0 为 `[本命, 第一次太阳返照)`；年 n（n>=1）为
/// `[第 n 次太阳返照, 第 n+1 次太阳返照)`。太阳返照由 provider 的太阳
/// 视黄经回到本命太阳黄经的时刻求得；查找以本命 + n × 365.2422 天为
/// 估计、±3 天窗口，并按实际返照时刻校正年份，不使用民用生日或固定
/// 年界。默认 `SunAdvance` 月制下月 0 从年开始；月 m>0 为太阳相对本命
/// 太阳顺行推进 30°×m 的起点，月 11 的终点为下一年开始；`month_index`
/// 为 0..11。`TwelveEqual`/`ThirteenEqual` 将实际太阳返照年
/// `[年起点, 年终点)` 等分为 12 或 13 个月（`month_index` 相应为
/// 0..11 或 0..12），月界只由返照年起止与等份长度决定，不再用太阳
/// 推进 30° 求月界；十三等分口径的第十三个月重复年主星座，月宫序也
/// 与年相同。月星座仍按整宫从起点计数，不随月制改变。
/// `sun_advance_deg` 始终为目标太阳相对本命太阳的顺行推进角 [0, 360)。
///
/// 年、月星座沿用整宫计数、可选起点与顺/逆方向；年主/月主沿用七古典
/// 守护星。只读取 `chart.request.jd_tdb`、本命太阳黄经、可选本命上升点
/// 与 provider 的太阳视黄经；不调用宫头、黄纬、速度或相位，不修改
/// `Chart`。目标早于本命、时间/太阳黄经/起点非有限、方向非法、缺太阳
/// 或上升点、月制非法、太阳返照查找失败、年龄过大时返回错误。不包含
/// 日度、时度、固定 28 天月、其他年界/月界（如其他历史等分月制）、
/// 中世纪小限、页面或 LAP。本函数位于核心库，只需 `EphemerisProvider`，
/// 不以 `Qizheng::Ephemeris` 为链接前提。
[[nodiscard]] std::expected<SolarProfectionResult, std::string>
solar_profection_at(
    const EphemerisProvider& provider, const Chart& chart,
    double target_jd_tdb,
    const SolarProfectionOptions& options = {});

/// 中世纪连续度数小限的起点体系。
enum class MedievalProfectionOrigin : std::uint8_t {
    /// 本命上升点（默认；需有限 `chart.angles.ascendant_deg`）。
    Ascendant,
    /// 本命中天（需有限 `chart.angles.midheaven_deg`）。
    Midheaven,
    /// 七赫尔墨斯点中的福点（由 `hermetic_lots` 求取）。
    Fortune,
    /// 七赫尔墨斯点中的精神点（由 `hermetic_lots` 求取）。
    Spirit,
    /// 本命太阳黄经（需太阳位置有限）。
    Sun,
    /// 本命月亮黄经（需月亮位置有限）。
    Moon,
};

/// 起点名称：“上升点”“中天”“福点”“精神点”“太阳”“月亮”；未知枚举
/// 值为空。
[[nodiscard]] std::string_view
medieval_profection_origin_name(
    MedievalProfectionOrigin origin) noexcept;

/// 中世纪小限（连续度数小限）选项。
struct MedievalProfectionOptions {
    /// 一个回归年的 TDB 天数，须为正有限值；默认为 365.2422。
    double year_days = 365.2422;
    /// 可选起点黄经；空值按 `origin` 取起点。与整宫小限不同，这里使用
    /// 起点的完整度数，不是只取所在星座。给出时 `origin` 必须为默认
    /// `Ascendant`，否则视为冲突并报错。
    std::optional<double> origin_longitude_deg;
    /// 推进方向。公开传统通例为顺行；逆行为显式研究选项。
    ProfectionDirection direction = ProfectionDirection::Direct;
    /// 起点体系；默认 `Ascendant`。`Fortune`/`Spirit` 调用 `hermetic_lots`，
    /// 需要其全部前提（七古典星、上升、宫头与地球定向）；`Midheaven`、
    /// `Sun`、`Moon` 分别需要有限的中天、太阳或月亮黄经。
    MedievalProfectionOrigin origin =
        MedievalProfectionOrigin::Ascendant;
};

/// 目标时刻的连续度数小限结果。
struct MedievalProfectionResult {
    double natal_jd_tdb = 0.0;
    double target_jd_tdb = 0.0;
    double year_days = 365.2422;
    double age_years = 0.0;
    std::uint64_t completed_years = 0;
    double origin_longitude_deg = 0.0;
    ZodiacPosition origin_zodiac{};
    ProfectionDirection direction = ProfectionDirection::Direct;
    /// 连续推进的累计度数（未取模）：30 × age_years；逆行为负。
    double shift_deg = 0.0;
    /// 起点按连续推进后的黄经，归一到 [0, 360)。
    double progressed_longitude_deg = 0.0;
    ZodiacPosition progressed_zodiac{};
    /// 完成整年处的年主星座与守护星；年主不随年内进入下一星座而改变。
    ZodiacSign year_sign = ZodiacSign::Aries;
    ProfectionRuler year_ruler = ProfectionRuler::Sun;
    /// 本次使用的起点体系（回显 `options.origin`）。
    MedievalProfectionOrigin origin =
        MedievalProfectionOrigin::Ascendant;
};

/// 求目标 TDB 时刻的中世纪小限（连续度数小限）。
///
/// 起点由 `options.origin` 选择：默认本命上升点，也可取本命中天、福点、
/// 精神点、本命太阳或月亮；同时可给任意显式黄经
/// `origin_longitude_deg`（此时 `origin` 须为默认 `Ascendant`）。
/// `age_years = (target - natal)
/// / year_days`，以每年 30° 连续推进起点黄经：`shift_deg = 30 × age_years`
/// （`Converse` 取负），`progressed_longitude_deg` 为起点加位移后归一到
/// `[0, 360)`；距 0° 不足 `1e-9°` 的结果按 0° 处理，以吸收儒略日基点带来
/// 的浮点边界误差。与整宫小限不同，本函数使用起点的完整度数，不把起点
/// 先截到星座；也不取年度/月度/日度整宫序号。
///
/// 年主按完成整年处的整宫星座给出：`year_sign` 是起点星座按
/// `completed_years` 前进（或逆行）得到的星座，`year_ruler` 是其传统
/// 守护星。即使连续推进在年内进入下一星座，年主保持不变；这与公开的
/// 波斯-中世纪度数小限口径一致。年龄 0 对应出生时刻；年界为
/// `natal + n * year_days`，不使用太阳返照时刻。顺行为传统通例，逆行是
/// 显式研究选项。
///
/// 只读取本命 TDB、所需起点来源与 `hermetic_lots` 的前提，不调用星历、
/// 不修改 `Chart`；不计算精确推进相位时刻、整盘旋转列表、年/月/日整宫
/// 序号、太阳返照边界、上述六种以外的起点体系或界面。选项非法、时间
/// 非有限、目标早于本命、起点冲突/非法、缺少对应上升/中天/太阳/月亮或
/// 福点/精神点前提、年龄过大时返回错误，错误带 `medieval profection`
/// 上下文。
[[nodiscard]] std::expected<MedievalProfectionResult, std::string>
medieval_profection_at(
    const Chart& chart, double target_jd_tdb,
    const MedievalProfectionOptions& options = {});

/// 中世纪小限精确相位搜索选项。
///
/// `year_days` 与 `origin_longitude_deg`、`direction` 的含义与
/// `MedievalProfectionOptions` 相同；`max_age_years` 为搜索年龄上限
/// （默认 100 年，须有限、为正且不超过 10000）。
struct MedievalProfectionAspectOptions {
    double year_days = 365.2422;
    double max_age_years = 100.0;
    std::optional<double> origin_longitude_deg;
    ProfectionDirection direction = ProfectionDirection::Direct;
};

/// 一次中世纪小限精确相位。
struct MedievalProfectionAspect {
    Body body = Body::Sun;
    AspectKind aspect = AspectKind::Conjunction;
    /// 达成精确相位的年龄（年，可为 0）。
    double age_years = 0.0;
    /// 对应的 TDB 时刻。
    double jd_tdb = 0.0;
    /// 该事件处的推进黄经，归一到 [0, 360)。
    double progressed_longitude_deg = 0.0;
};

/// 求中世纪小限（连续度数小限）与本命七古典行星的精确相位时刻。
///
/// 起点默认取本命上升点（或显式 `origin_longitude_deg`），以每年 30°
/// 连续推进（`Converse` 为逆）。对每个本命七古典行星与五个托勒密主相位
/// （合、六合、刑、拱、冲；除合/冲外取正反两个方向，合/冲的两个方向
/// 相同只取一次），解析求
/// `origin ± 30 × age ≡ planet ± exact_angle (mod 360)` 的年龄与 TDB
/// 时刻；返回 `[0, max_age_years]` 内的全部事件，按 `age_years` 升序、
/// 再按 `body` 与 `aspect` 的枚举序排列。每个事件含 `body`、`aspect`、
/// `age_years`、`jd_tdb = natal_jd_tdb + age_years × year_days` 与
/// `progressed_longitude_deg`（该处的推进黄经目标）。
///
/// `year_days` 默认 365.2422 且须有限为正；`max_age_years` 默认 100，
/// 须有限、为正且不超过 10000；`origin_longitude_deg` 若给出须有限，
/// 否则需要本命上升点有限；七古典黄经须有限齐全。不要求宫头、中天、
/// 速度、相位表、地点或地球定向（除默认起点取上升外），不调用星历、
/// 不修改 `Chart`。不包含整宫小限年/月/日序号、上升/中天或其他点的
/// 相位、其他时间键、容许度非零的相位搜索或盘面/LAP。见
/// [ADR-0238](../../docs/adr/0238-western-medieval-profection-aspects.md)。
[[nodiscard]] std::expected<std::vector<MedievalProfectionAspect>, std::string>
medieval_profection_aspects(
    const Chart& chart,
    const MedievalProfectionAspectOptions& options = {});

/// 中世纪小限旋转后的一个锚点。
///
/// `point` 为本命锚点（十曜、上升、中天）；`natal_longitude_deg` 为其
/// 本命黄经；`progressed_longitude_deg` 为按当前小限推进后的黄经
/// （`normalize(natal_longitude_deg + shift_deg)`）。
struct MedievalProfectionPoint {
    ChartPoint point = ChartPoint::Sun;
    double natal_longitude_deg = 0.0;
    double progressed_longitude_deg = 0.0;
};

/// 求中世纪小限下的整盘旋转点列表。
///
/// 先按 `medieval_profection_at(chart, target_jd_tdb, options)` 求该时刻
/// 的连续度数小限位移 `shift_deg`，再把本命十曜（含天王、海王、冥王）、
/// 上升点与中天的黄经统一加 `shift_deg` 并归一到 [0, 360)，返回
/// `MedievalProfectionPoint` 列表，按 `ChartPoint` 枚举序排列（十曜与
/// `kBodyOrder` 同序，随后上升、中天）。
///
/// 时间早于本命、选项非法、起点非有限或缺少有限上升点等错误沿用
/// `medieval_profection_at`；另需十曜齐全且本命黄经、上升点与中天有限，
/// 否则返回 `medieval profection points` 上下文错误。只读取本命时刻、
/// 十曜黄经、上升/中天与选项，不读取宫头、速度、相位、地点或地球定向，
/// 不调用星历、不修改 `Chart`；不包含宫头旋转、其他锚点（福点、交点、
/// 虚点、中点）、整宫序号或盘面/LAP。见
/// [ADR-0239](../../docs/adr/0239-western-medieval-profection-points.md)。
[[nodiscard]] std::expected<std::vector<MedievalProfectionPoint>, std::string>
medieval_profection_points(
    const Chart& chart, double target_jd_tdb,
    const MedievalProfectionOptions& options = {});

/// 一次推进点与本命上升或中天的精确相位。
///
/// `point` 为被相位目标（`ChartPoint::Ascendant` 或
/// `ChartPoint::Midheaven`）；`aspect`、`age_years`、`jd_tdb` 与
/// `progressed_longitude_deg` 的含义同 `MedievalProfectionAspect`。
struct MedievalProfectionAngleAspect {
    ChartPoint point = ChartPoint::Ascendant;
    AspectKind aspect = AspectKind::Conjunction;
    double age_years = 0.0;
    double jd_tdb = 0.0;
    double progressed_longitude_deg = 0.0;
};

/// 求中世纪小限推进点与本命上升、中天的精确相位时刻。
///
/// 推进与选项口径同 `medieval_profection_aspects`（起点默认本命上升，
/// 每年 30°，`Converse` 为逆；合、六合、刑、拱、冲五个托勒密主相位，
/// 除合/冲外取正反双向），目标为本命上升点与中天。要求本命上升与中天
/// 黄经有限（两处都是目标，显式 `origin_longitude_deg` 不豁免）；不要求
/// 七古典行星、宫头、速度、黄纬、相位表、地点或地球定向，不调用星历、
/// 不修改 `Chart`。结果按 `age_years` 升序、再按 `point` 与 `aspect` 的
/// 枚举序排列；不包含星体目标、其他虚点/中点、其他时间键或盘面/LAP。
/// 见
/// [ADR-0240](../../docs/adr/0240-western-medieval-profection-angle-aspects.md)。
[[nodiscard]] std::expected<std::vector<MedievalProfectionAngleAspect>, std::string>
medieval_profection_angle_aspects(
    const Chart& chart,
    const MedievalProfectionAspectOptions& options = {});

/// 一次推进点与本命福点或精神点的精确相位。
struct MedievalProfectionLotAspect {
    LotKind lot = LotKind::Fortune;
    AspectKind aspect = AspectKind::Conjunction;
    double age_years = 0.0;
    double jd_tdb = 0.0;
    double progressed_longitude_deg = 0.0;
};

/// 求中世纪小限推进点与本命福点、精神点的精确相位时刻。
///
/// 推进与选项口径同 `medieval_profection_aspects`（起点默认本命上升、
/// 每年 30°、`Converse` 为逆、五个托勒密主相位）；目标为本命福点
/// （`part_of_fortune` 的昼夜公式）与精神点（福点关于上升点的镜像
/// `2 × 上升 − 福点`）。由于福点需要判定昼夜，需太阳/月亮位置、上升点、
/// 地球定向、真黄赤交角与地点有效；不要求其他行星、宫头、速度或相位
/// 表（太阳黄纬由 `part_of_fortune` 要求）。结果按 `age_years` 升序、
/// 再按 `lot` 与 `aspect` 的枚举序排列；不包含其他赫尔墨斯点、星体或
/// 角度目标、其他时间键或盘面/LAP。见
/// [ADR-0243](../../docs/adr/0243-western-medieval-profection-lot-aspects.md)。
[[nodiscard]] std::expected<std::vector<MedievalProfectionLotAspect>, std::string>
medieval_profection_lot_aspects(
    const Chart& chart,
    const MedievalProfectionAspectOptions& options = {});

/// 求中世纪小限推进点与本命七赫尔墨斯点的精确相位时刻。
///
/// 目标为 `hermetic_lots(chart)` 的七个点（福点、精神点、爱欲点、必然点、
/// 勇气点、胜利点、复仇点）；推进与选项口径同 `medieval_profection_aspects`
/// （复用 `MedievalProfectionAspectOptions`）。因 `hermetic_lots` 需要日、
/// 月、水、金、火、木、土七古典行星、上升点、宫头、地球定向、真黄赤交角
/// 与地点有效，本函数同样要求这些输入；不要求速度、黄纬（太阳黄纬由
/// `hermetic_lots` 要求）或相位表。结果按 `age_years` 升序、再按 `lot` 与
/// `aspect` 枚举序排列；不包含其他阿拉伯点、星体/角度目标、其他时间键或
/// 盘面/LAP。见
/// [ADR-0244](../../docs/adr/0244-western-medieval-profection-hermetic-lot-aspects.md)。
[[nodiscard]] std::expected<std::vector<MedievalProfectionLotAspect>, std::string>
medieval_profection_hermetic_lot_aspects(
    const Chart& chart,
    const MedievalProfectionAspectOptions& options = {});

/// 小限统治者名称：太阳、月亮、水星、金星、火星、木星、土星；
/// 未知枚举值为空。
[[nodiscard]] std::string_view
profection_ruler_name(ProfectionRuler ruler) noexcept;

/// 太阳返照月制名称：太阳 30° 推进、年十二等分、年十三等分；
/// 未知枚举值为空。
[[nodiscard]] std::string_view
solar_profection_month_division_name(
    SolarProfectionMonthDivision division) noexcept;

/// 古典占星的七位行星统治者；不含三王与南北交点。
enum class ClassicalRuler : std::uint8_t {
    Sun,
    Moon,
    Mercury,
    Venus,
    Mars,
    Jupiter,
    Saturn,
};

/// 三分主星体系。多罗修斯体系有昼/夜/参与三主星；托勒密体系只有昼/夜
/// 主星，且水象三分昼/夜均由火星主宰。
enum class TriplicitySystem : std::uint8_t {
    Dorothean,
    Ptolemaic,
};

/// 界（terms/bounds）体系。两种体系都只由七古典行星主宰，各星座分五段。
enum class TermSystem : std::uint8_t {
    Egyptian,
    Ptolemaic,
};

/// 界限分布（distributions through the bounds）起运起点。
enum class TermDistributionOrigin : std::uint8_t {
    Ascendant,
    Midheaven,
    Explicit,
};

/// 界限分布选项：按埃及界或托勒密界把黄经逐段分配时主与年龄。
///
/// 古典标准 1° = 1 岁（`years_per_degree` 默认 1.0）。`converse = false`
/// 沿黄经增大方向分布，`true` 沿黄经减小方向分布；两种情况下年龄与日期均
/// 从出生时刻向人生未来递增（`start_years` 非负，`start_jd_tdb` 递增），
/// `converse` 只改变沿黄道行进的方向。`max_years` 限制总输出年龄跨度
/// （须有限且在 `(0, 1200]` 岁），末段在达到该跨度处截断。`start_longitude_deg`
/// 仅在 `origin == Explicit` 时读取（须有限，任意圈数值均归一）。
struct TermDistributionOptions {
    TermSystem terms = TermSystem::Egyptian;
    TermDistributionOrigin origin = TermDistributionOrigin::Ascendant;
    double start_longitude_deg = 0.0;
    double years_per_degree = 1.0;
    double year_days = 365.2422;
    bool converse = false;
    double max_years = 80.0;
};

/// 界限分布的一段（完全落在单一星座内）。
struct TermDistributionPeriod {
    std::uint8_t sign_index = 0;
    ClassicalRuler ruler = ClassicalRuler::Jupiter;
    double start_offset_deg = 0.0;
    double end_offset_deg = 0.0;
    double start_longitude_deg = 0.0;
    double end_longitude_deg = 0.0;
    double start_years = 0.0;
    double end_years = 0.0;
    double start_jd_tdb = 0.0;
    double end_jd_tdb = 0.0;
};

struct TermDistributionSet {
    double natal_jd_tdb = 0.0;
    double origin_longitude_deg = 0.0;
    TermDistributionOptions options;
    std::vector<TermDistributionPeriod> periods;
};

/// 从起运黄经沿黄道按所选界限表依次展开各段界限主星与起止年龄/日期。
/// 不调用星历、不读取速度或 `Chart::aspects`、不修改 `Chart`；非法选项、
/// 非有限黄经、未知枚举或段非有限返回带 `term distribution` 上下文的错误。
/// 见 [ADR-0554](../../docs/adr/0554-western-term-distributions.md)。
[[nodiscard]] std::expected<TermDistributionSet, std::string>
term_distribution(const Chart& chart,
                  const TermDistributionOptions& options = {});


/// 古典尊贵选项。默认采用多罗修斯三分与埃及界；各项口径均显式给出。
struct DignityOptions {
    TriplicitySystem triplicity_system =
        TriplicitySystem::Dorothean;
    TermSystem term_system = TermSystem::Egyptian;
    /// 是否把多罗修斯三分体系的参与主星也计为三分尊贵；默认不计。
    /// 托勒密体系没有参与主星，此选项对其无效。
    bool count_participating_triplicity = false;
};

/// 某个星座的三分主星；`participating` 仅多罗修斯体系有值。
struct TriplicityRulers {
    ClassicalRuler day = ClassicalRuler::Sun;
    ClassicalRuler night = ClassicalRuler::Sun;
    std::optional<ClassicalRuler> participating;
};

/// 某古典行星在本命盘中的五项尊贵与两项失势。
///
/// 庙（domicile）、旺（exaltation）、陷（detriment）、弱（fall）按星座
/// 判定；旺与弱并非每个星座都有主星，因此对应字段为可选。三分按出生
/// 昼夜选昼主星或夜主星，`count_participating_triplicity` 为真时多罗修斯
/// 的参与主星也计；`triplicity_rulers` 同时保留全部主星。界与十度按星座
/// 内度数判定，`term_start_deg`/`term_end_deg` 为界的星座内起止度，
/// 区间左闭右开；十度采用迦勒底秩序，`face_index` 为 1..3。
///
/// 本类型不提供评分、宫神星、接纳、映点、赤纬、特殊度、夹宫或光线
/// 传递；也不把失势与尊贵合并为一个“等级”。
struct ClassicalDignity {
    Body body = Body::Sun;
    /// 归一到 [0, 360) 的黄经。
    double longitude_deg = 0.0;
    ZodiacPosition zodiac{};
    ClassicalRuler domicile_ruler = ClassicalRuler::Sun;
    std::optional<ClassicalRuler> exaltation_ruler;
    TriplicityRulers triplicity_rulers{};
    ClassicalRuler term_ruler = ClassicalRuler::Sun;
    double term_start_deg = 0.0;
    double term_end_deg = 0.0;
    ClassicalRuler face_ruler = ClassicalRuler::Sun;
    std::uint8_t face_index = 1;
    ClassicalRuler detriment_ruler = ClassicalRuler::Sun;
    std::optional<ClassicalRuler> fall_ruler;
    /// 该行星自身持有的尊贵与失势。
    bool domicile = false;
    bool exaltation = false;
    bool triplicity = false;
    bool term = false;
    bool face = false;
    bool detriment = false;
    bool fall = false;
};

/// 七古典行星的古典尊贵结果；`bodies` 顺序为日、月、水、金、火、木、土。
struct ClassicalDignitySet {
    bool day_chart = false;
    DignityOptions options{};
    std::array<ClassicalDignity, 7> bodies{};
};

/// 计算本命盘七古典行星的庙/旺/三分/界/十度与陷/弱。
///
/// 需要日、月、水、金、火、木、土七曜位置齐全且黄经有限、太阳黄纬有限；
/// 昼夜按本命太阳几何高度（大于 0° 为昼生）判定，沿用 `part_of_fortune`
/// 的几何口径，因此还要求地球定向、真黄赤交角与地点有效。旺、陷、弱
/// 按整星座判定，不要求精确的旺度；三分和界的选择由 `options` 显式给出。
/// 本函数不调用星历、不修改 `Chart`、不写入相位或宫位表，也不提供评分、
/// 宫神星、接纳、映点、赤纬、特殊度或其他古典判断。
[[nodiscard]] std::expected<ClassicalDignitySet, std::string>
classical_dignities(const Chart& chart,
                    const DignityOptions& options = {});

/// 古典七曜的中文名；未知枚举值为空。
[[nodiscard]] std::string_view
classical_ruler_name(ClassicalRuler ruler) noexcept;

/// 本命盘的昼夜宗派。
enum class ChartSect : std::uint8_t {
    Day,
    Night,
};

/// 行星自身所属的宗派；水星为共有的 `Common`。
enum class SectMembership : std::uint8_t {
    Diurnal,
    Nocturnal,
    Common,
};

/// 行星相对本命盘宗派的状态：入宗、出宗或共有星。
enum class SectStatus : std::uint8_t {
    InSect,
    OutOfSect,
    Common,
};

/// 一颗古典行星的宗派状态。
struct PlanetarySect {
    ClassicalRuler ruler = ClassicalRuler::Sun;
    SectMembership membership = SectMembership::Diurnal;
    SectStatus status = SectStatus::InSect;
};

/// 七古典行星的宗派状态；`bodies` 按日、月、水、金、火、木、土排列。
struct SectSet {
    ChartSect sect = ChartSect::Day;
    std::array<PlanetarySect, 7> bodies{};
};

/// 昼夜宗派名称：“昼”“夜”；未知枚举值为空。
[[nodiscard]] std::string_view
chart_sect_name(ChartSect sect) noexcept;

/// 行星宗派归属名称：“昼生”“夜生”“共”；未知枚举值为空。
[[nodiscard]] std::string_view
sect_membership_name(SectMembership membership) noexcept;

/// 行星宗派状态名称：“入宗”“出宗”“共”；未知枚举值为空。
[[nodiscard]] std::string_view
sect_status_name(SectStatus status) noexcept;

/// 求本命盘的昼夜宗派与七古典行星的入宗/出宗状态。
///
/// 昼夜沿用 `part_of_fortune` 的太阳几何高度判定（高度大于 0° 为昼生）；
/// 日、木、土为昼生行星，月、金、火为夜生行星，水星记为共有。同宗派
/// 为入宗，异宗派为出宗，水星始终为共（不按 oriental/occidental 细分）。
/// 需要太阳位置与黄纬有限、地球定向与真黄赤交角有效、地点有效；不要求
/// 宫头、角度、其他行星、速度或相位，不调用星历、不修改 `Chart`。
[[nodiscard]] std::expected<SectSet, std::string>
planetary_sects(const Chart& chart);

/// 行星在 halb/hayz 判定中的自身性别；水星为中性。
enum class PlanetaryGender : std::uint8_t {
    Masculine,
    Feminine,
    Neutral,
};

/// 一颗古典行星的 halb 与 hayz 状态。
///
/// 采用 al-Biruni 常见口径：昼生行星（日、木、土）在本命为昼盘时位于
/// 地平线上、夜盘时位于地平线下；夜生行星（月、金、火）相反，即昼盘
/// 位于地平线下、夜盘位于地平线上。满足该半球条件称 halb；在 halb
/// 基础上再要求所在星座的性别与行星自身性别一致（阳性星座为白羊、
/// 双子、狮子、天秤、射手、水瓶，阴性星座为金牛、巨蟹、处女、天蝎、
/// 摩羯、双鱼；太阳、火星、木星、土星为阳性，月亮、金星为阴性）称
/// hayz。水星为共，采用中性口径，不取 halb/hayz。
struct PlanetaryHayz {
    ClassicalRuler ruler = ClassicalRuler::Sun;
    SectMembership membership = SectMembership::Diurnal;
    /// 行星自身性别；太阳、火星、木星、土星为阳性，月亮、金星为阴性，
    /// 水星为中性。
    PlanetaryGender gender = PlanetaryGender::Masculine;
    /// 按本命黄经归一到 [0, 360) 后的所在星座。
    ZodiacSign sign = ZodiacSign::Aries;
    /// 行星几何高度（度），地平线上为正；不修正折射。
    double altitude_deg = 0.0;
    bool above_horizon = false;
    /// 是否在按本命昼夜与行星宗派决定的合宜半球（halb）。
    bool halb = false;
    /// 是否在 halb 且星座性别与行星自身性别相合（hayz）。
    bool hayz = false;
};

/// 七古典行星的 halb/hayz 结果；`bodies` 按日、月、水、金、火、木、土
/// 排列。
struct HayzSet {
    ChartSect sect = ChartSect::Day;
    std::array<PlanetaryHayz, 7> bodies{};
};

/// 求七古典行星的 halb 与 hayz 状态。
///
/// 昼夜沿用太阳几何高度（大于 0° 为昼生）；行星高度由视黄经/黄纬、真
/// 黄赤交角、地方视恒星时与地理纬度求几何高度，不修正折射；高度恰为
/// 0° 时视为地平线下。水星为共，采用中性口径，不取 halb/hayz（不按
/// morning/evening star 阶段补判）。需要七曜位置齐全、黄经与黄纬有限、
/// 太阳坐标有限、地球定向与真黄赤交角有效、地点有效；不读取宫头、
/// 角度、速度或相位，不调用星历、不修改 `Chart`。不并入“星盘宗派须与
/// 行星宗派一致”的变体、其他流派差异规则或解释文本、页面或 LAP。
[[nodiscard]] std::expected<HayzSet, std::string>
planetary_hayz(const Chart& chart);

/// 一颗古典行星的喜乐宫（Joy）。
struct PlanetaryJoy {
    ClassicalRuler ruler = ClassicalRuler::Sun;
    /// 传统喜乐宫号：日 9、月 3、水 1、金 5、火 6、木 11、土 12。
    std::uint8_t joy_house = 0;
    /// 该行星按本命宫头判定的实际宫位，1..12。
    std::uint8_t actual_house = 1;
    bool in_joy = false;
};

/// 七古典行星的喜乐宫状态；`bodies` 按日、月、水、金、火、木、土排列。
struct PlanetaryJoySet {
    std::array<PlanetaryJoy, 7> bodies{};
};

/// 古典行星的传统喜乐宫号；未知枚举或非古典行星返回 0。
[[nodiscard]] std::uint8_t
planetary_joy_house(ClassicalRuler ruler) noexcept;

/// 求七古典行星的传统喜乐宫与按本命宫头判定的实际落宫。
///
/// 采用传统喜乐表（日 9、月 3、水 1、金 5、火 6、木 11、土 12），
/// 不并入其他流派的差异表。实际宫位由 `Chart::houses` 与行星黄经经
/// `house_of_longitude` 判定，不直接信任 `BodyPosition::house`。
/// 需要七古典行星齐全、黄经有限，宫头有限且覆盖七曜；不读取速度、
/// 黄纬、角度、地点、地球定向或相位，不调用星历、不修改 `Chart`。
[[nodiscard]] std::expected<PlanetaryJoySet, std::string>
planetary_joys(const Chart& chart);

/// 太阳附近状态（combustion）类型。
///
/// 按星体黄经与太阳黄经的最短角距判定，阈值由上到下依次包含：
/// `Cazimi`（日核）不超过 `cazimi_orb_deg`，
/// `Combust`（焦伤）不超过 `combust_orb_deg`，
/// `UnderBeams`（光束下）不超过 `beams_orb_deg`，其余为 `Free`。
enum class SolarProximityKind : std::uint8_t {
    Cazimi,
    Combust,
    UnderBeams,
    Free,
};

/// 太阳附近状态的阈值，单位度。默认按 Lilly 口径：
/// 日核 17′、焦伤 8°30′、光束下 17°。须有限，且
/// `0 <= cazimi <= combust <= beams < 180`；边界按上一级的包含区间
/// 优先（恰在阈值处归入更近的一级）。
struct SolarProximityOptions {
    double cazimi_orb_deg = 17.0 / 60.0;
    double combust_orb_deg = 8.5;
    double beams_orb_deg = 17.0;
};

/// 一颗星体的太阳附近状态。
struct SolarProximity {
    Body body = Body::Moon;
    SolarProximityKind kind = SolarProximityKind::Free;
    /// 星体黄经，归一到 [0, 360)。
    double longitude_deg = 0.0;
    /// 与太阳的最短黄经角距，[0, 180]。
    double separation_deg = 0.0;
};

/// 九曜的太阳附近状态；`bodies` 顺序为月、水、金、火、木、土、天、海、
/// 冥（`kBodyOrder` 去掉太阳）。
struct SolarProximitySet {
    /// 太阳黄经，归一到 [0, 360)。
    double sun_longitude_deg = 0.0;
    SolarProximityOptions options{};
    std::array<SolarProximity, kBodyCount - 1> bodies{};
};

/// 太阳附近状态名称：“日核”“焦伤”“光束下”“无”；未知枚举值为空。
[[nodiscard]] std::string_view
solar_proximity_kind_name(SolarProximityKind kind) noexcept;

/// 求单颗行星相对给定太阳黄经的太阳附近状态。
///
/// 只按两条黄经的最短角距分类，不要求同星座、不读取黄纬、速度、宫头、
/// 角度、地点或地球定向，也不调用星历；太阳本身、地球或未知 `Body`
/// 返回错误。两条黄经或选项非有限/越界时返回错误。
[[nodiscard]] std::expected<SolarProximity, std::string>
solar_proximity_at(Body body, double body_longitude_deg,
                   double sun_longitude_deg,
                   const SolarProximityOptions& options = {});

/// 求本命盘九曜（月、水、金、火、木、土、天、海、冥）相对太阳的状态。
///
/// 需要 `Chart::bodies` 中太阳与九曜齐全且黄经有限；不读取速度、黄纬、
/// 宫头、角度、地点、相位、地球定向或 `Chart::aspects`，不调用星历，
/// 不修改 `Chart`。不包含交点、莉莉丝或其他虚点，也不提供尊贵评分、
/// 解释文本、盘面或 LAP；见
/// [ADR-0217](../../docs/adr/0217-western-solar-proximity.md)。
[[nodiscard]] std::expected<SolarProximitySet, std::string>
solar_proximities(const Chart& chart,
                  const SolarProximityOptions& options = {});

/// 古典行星相对太阳的黄经相位（oriental/occidental）。
///
/// 按黄经序判定：从行星黄经顺行到太阳黄经的角距小于 180°（行星先于
/// 太阳）记 Oriental（东出，晨星）；大于 180°（行星后于太阳）记
/// Occidental（西入，昏星）；恰在合（0°）或冲（180°）时无法判定，记
/// Undetermined。不按升落时刻、赤纬或纬度判定，不区分优等/劣等行星的
/// 吉凶极性或加权。太阳、月亮、外行星与虚点不参与。
enum class PlanetaryPhaseKind : std::uint8_t {
    Oriental,
    Occidental,
    Undetermined,
};

/// 一颗古典行星相对太阳的黄经相位。
struct PlanetaryPhase {
    Body body = Body::Mercury;
    PlanetaryPhaseKind kind = PlanetaryPhaseKind::Undetermined;
    /// 行星黄经归一到 [0, 360)。
    double longitude_deg = 0.0;
    /// 从行星黄经顺行到太阳黄经的角距，[0, 360)。
    double forward_separation_deg = 0.0;
};

/// 五颗古典可见行星相对太阳的黄经相位；`bodies` 顺序为水、金、火、
/// 木、土。
struct PlanetaryPhaseSet {
    /// 太阳黄经归一到 [0, 360)。
    double sun_longitude_deg = 0.0;
    std::array<PlanetaryPhase, 5> bodies{};
};

/// 相位名称：“东出”“西入”“未定”；未知枚举值为空。
[[nodiscard]] std::string_view
planetary_phase_kind_name(PlanetaryPhaseKind kind) noexcept;

/// 求单颗古典行星相对给定太阳黄经的黄经相位。
///
/// 只接受水星、金星、火星、木星、土星；太阳、月亮、地球、外行星或未知
/// `Body` 返回错误。两条黄经非有限时返回错误；合/冲边界在 1e-12 度容差
/// 内记 Undetermined。不读取黄纬、速度、宫头、角度、地点或地球定向，
/// 不调用星历。
[[nodiscard]] std::expected<PlanetaryPhase, std::string>
planetary_phase_at(Body body, double body_longitude_deg,
                   double sun_longitude_deg);

/// 求本命盘五颗古典行星（水、金、火、木、土）相对太阳的黄经相位。
///
/// 需要 `Chart::bodies` 中太阳与五曜齐全且黄经有限；不读取速度、黄纬、
/// 宫头、角度、地点、相位、地球定向或 `Chart::aspects`，不调用星历，
/// 不修改 `Chart`。不包含太阳、月亮、外行星、虚点、出入相、升落时刻、
/// 吉凶极性、解释文本、盘面或 LAP；见
/// [ADR-0222](../../docs/adr/0222-western-planetary-phases.md)。
[[nodiscard]] std::expected<PlanetaryPhaseSet, std::string>
planetary_phases(const Chart& chart);

/// 偶然尊贵评分的项目。
///
/// 覆盖宫位、顺/逆行、快/慢行、日核/焦伤/光束下/远离太阳、月盈/月亏、
/// 优等/劣等行星东出/西入，以及吉/凶星部分相成相与火土夹宫；不包含
/// 互容、交点、固定恒星与光线围攻。交点与固定恒星合相由星历层
/// `accidental_dignities_with_ephemeris` 追加。未命中的项目不加入结果的
/// 分项列表。
enum class AccidentalDignityKind : std::uint8_t {
    House,
    DirectMotion,
    RetrogradeMotion,
    SwiftMotion,
    SlowMotion,
    Cazimi,
    Combust,
    UnderBeams,
    FreeFromSun,
    MoonWaxing,
    MoonWaning,
    SuperiorOriental,
    SuperiorOccidental,
    InferiorOriental,
    InferiorOccidental,
    BeneficConjunction,
    BeneficTrine,
    BeneficSextile,
    MaleficConjunction,
    MaleficOpposition,
    MaleficSquare,
    Besieged,
    NorthNodeConjunction,
    SouthNodeConjunction,
    RegulusConjunction,
    SpicaConjunction,
    AlgolConjunction,
};

/// 一项已命中的偶然尊贵及其权重。
struct AccidentalDignityComponent {
    AccidentalDignityKind kind = AccidentalDignityKind::House;
    int weight = 0;
    /// 部分相成相的见证星（金星、木星、火星或土星）；其他分项为空。
    std::optional<Body> witness;
};

/// 一颗古典行星的偶然尊贵分项与总分。
struct AccidentalDignity {
    ClassicalRuler ruler = ClassicalRuler::Sun;
    /// 按本命宫头判定的宫位，1..12。
    std::uint8_t house = 1;
    /// 按 `AccidentalDignityKind` 枚举顺序保存的已命中项。
    std::vector<AccidentalDignityComponent> components;
    /// 各分项权重之和。
    int total_score = 0;
};

/// 偶然尊贵评分选项。
struct AccidentalDignityOptions {
    /// 太阳附近状态的阈值；默认 Lilly 口径 17′/8°30′/17°。
    SolarProximityOptions solar_proximity{};
    /// 是否计入吉/凶星部分相成相（默认计入）。
    bool include_aspects = true;
    /// 部分相成相的容许度（度，严格小于）；须有限、非负且小于 30°，
    /// 保证每颗见证星至多匹配一个成相角度。默认 1°，即 Lilly 的 partile。
    double partile_orb_deg = 1.0;
    /// 是否计入被火星与土星身体夹宫（默认计入）。
    bool include_besiegement = true;
    /// 夹宫容许度（度）；须有限、非负且小于 180°。默认 12° 沿用
    /// `BesiegementOptions` 的入口默认值，不是所有传统统一的数值。
    double besiegement_orb_deg = 12.0;
};

/// 七古典行星的偶然尊贵评分；`bodies` 按日、月、水、金、火、木、
/// 土排列。
struct AccidentalDignitySet {
    AccidentalDignityOptions options{};
    std::array<AccidentalDignity, 7> bodies{};
};

/// 偶然尊贵项目名称：宫位、顺行、逆行、快行、慢行、日核、焦伤、
/// 光束下、远离太阳、月盈、月亏、优等东出、优等西入、劣等东出、
/// 劣等西入、吉星合相、吉星拱相、吉星六合、凶星合相、凶星冲相、
/// 凶星刑相、火土夹宫、北交点合相、南交点合相、轩辕十四合相、
/// 角宿一合相、大陵五合相；未知枚举值为空。
[[nodiscard]] std::string_view
accidental_dignity_kind_name(AccidentalDignityKind kind) noexcept;

/// 求七古典行星的偶然尊贵评分。
///
/// 采用 Lilly《Christian Astrology》偶然尊贵表中的固定权重：
/// 宫位 1/10=+5、4/7/11=+4、2/5=+3、9=+2、3=+1、6/8=-2、12=-5；
/// 非日月行星顺行 +4、逆行 -5、速度为 0 时两者都不计；全部七曜相对
/// Lilly 平均日行速度（日/水/金 59′8″、月 13°10′36″、火 31′27″、
/// 木 4′59″、土 2′1″）快 +2、慢 -2，恰等不计；非太阳星按日核 +5、
/// 焦伤 -5、光束下 -4、远离太阳 +5 计分；月亮从太阳到月亮的顺行
/// 角距在 (0°,180°) 为月盈 +2、(180°,360°) 为月亏 -2，恰在朔/望
/// 不计；水星、金星西入 +2、东出 -2，火星、木星、土星东出 +2、
/// 西入 -2，合/冲不计。太阳与月亮不计顺行/逆行与东出/西入；太阳
/// 不取太阳附近项。
///
/// 默认另计吉/凶星部分相成相与被火星、土星身体夹宫：
/// - 目标与金星或木星的黄经最短角距落在合 0°、拱 120°、六合 60° 的
///   严格小于 `partile_orb_deg` 内，分别 +5/+4/+3，分项 `witness`
///   记录见证星；
/// - 目标与火星或土星的黄经最短角距落在合 0°、冲 180°、刑 90° 的
///   严格小于 `partile_orb_deg` 内，分别 -5/-4/-3；
/// - 每颗见证星排除目标自身，每个目标每颗见证星至多计一项；两档可用
///   `include_aspects` 关闭；
/// - 目标位于火星与土星之间且两者与目标的黄经间距都不超过
///   `besiegement_orb_deg` 时计火土夹宫 -5，沿用 `besiegements` 的目标
///   与边界规则；可用 `include_besiegement` 关闭；
///
/// 需要七曜位置齐全、黄经与视黄经速度有限，宫头有限且覆盖七曜，且
/// `options.solar_proximity`、`partile_orb_deg` 与
/// `besiegement_orb_deg` 合法；不读取黄纬、角度、地点、地球定向、
/// `Chart::aspects`、上升/中天或缓存宫位，不调用星历、不修改 `Chart`。
/// 不包含互容、光线围攻、喜乐/宗派、宫位/日主/时主、解释文本、盘面或
/// LAP；交点与固定恒星合相由星历层 `accidental_dignities_with_ephemeris`
/// 追加。本结果仍不是完整 Lilly 偶然尊贵总分。见
/// [ADR-0224](../../docs/adr/0224-western-accidental-aspects-besieging.md)
/// 与
/// [ADR-0223](../../docs/adr/0223-western-accidental-dignities.md)。
[[nodiscard]] std::expected<AccidentalDignitySet, std::string>
accidental_dignities(
    const Chart& chart,
    const AccidentalDignityOptions& options = {});

/// 必然尊贵、互容与偶然尊贵的合计选项。
struct DignityTotalOptions {
    /// 必然尊贵评分选项；同时用于互容的尊贵判定。
    DignityOptions essential{};
    /// 偶然尊贵评分选项（默认含部分相成相与火土夹宫）。
    AccidentalDignityOptions accidental{};
    /// 是否计入同类型双向互容（默认计入）。
    bool include_mutual_reception = true;
};

/// 一颗古典行星的尊贵合计。
struct DignityTotal {
    ClassicalRuler ruler = ClassicalRuler::Sun;
    /// 必然尊贵得分，取自 `dignity_scores`。
    int essential_score = 0;
    /// 同类型双向互容得分：庙互容每个方向 +5，旺互容每个方向 +4。
    int mutual_reception_score = 0;
    /// 偶然尊贵得分，取自 `accidental_dignities`。
    int accidental_score = 0;
    /// 上述三项之和。
    int total_score = 0;
};

/// 七古典行星的尊贵合计；`bodies` 按日、月、水、金、火、木、土排列。
struct DignityTotalSet {
    DignityTotalOptions options{};
    std::array<DignityTotal, 7> bodies{};
};

/// 求七古典行星的必然尊贵、互容与偶然尊贵合计。
///
/// 必然分项取 `dignity_scores(chart, options.essential)`，偶然分项取
/// `accidental_dignities(chart, options.accidental)`。互容只计入同类型
/// 的双向互容：双方互在对方庙宫时各 +5，双方互在对方旺宫时各 +4；
/// 混合庙/旺互容、单向接纳与三分/界/十度互容不计，互容不要求成相。
/// 互容判定沿用 `receptions` 的七古典尊贵与方向，并按
/// `options.essential` 的尊贵选项计算；`include_mutual_reception` 为假时
/// 互容分为 0。
///
/// 需要同时满足 `dignity_scores` 与 `accidental_dignities` 的输入要求
/// （七曜完整、黄经与速度有限、太阳黄纬有限、宫头有限且覆盖七曜、
/// 地球定向与真黄赤交角及地点有效等，具体取决于选项）；不读取
/// `Chart::aspects`、不调用星历、不修改 `Chart`。不包含宫位/日主/时主、
/// 中天宫神星、宫神星加重、交点/固定恒星合相、宫神星或偶然尊贵的其余
/// Lilly 项；结果不是完整 Lilly 尊贵总分。见
/// [ADR-0225](../../docs/adr/0225-western-dignity-totals.md)。
[[nodiscard]] std::expected<DignityTotalSet, std::string>
dignity_totals(const Chart& chart,
               const DignityTotalOptions& options = {});

/// 月空亡（Void of Course Moon）的参与星体范围。
///
/// `Traditional` 只考虑七古典行星（太阳、水、金、火、木、土，月亮自身
/// 除外）；`Modern` 追加天王、海王、冥王。月亮自身不参与比较。
enum class VoidOfCourseScope : std::uint8_t {
    Traditional,
    Modern,
};

/// 月空亡的判定口径；必须由调用方显式选择。
enum class VoidOfCourseModel : std::uint8_t {
    /// 月亮在离开当前星座前完成精确的托勒密入相，才算非空亡。
    Perfection,
    /// Lilly 容许度变体：月亮在星座后 12°（星座内度数 ≥18°）时，
    /// 若在 12.5° 应用容许度内对另一星座首十度的行星有应用相位，
    /// 即使精确相位发生在离开星座之后，也视为非空亡；前 18° 仍按
    /// 精确成相判断。
    LillyOrb,
    /// Lilly 分离容许度变体：在 `LillyOrb` 的基础上，月亮仍处于上一
    /// 个已过精确相位的分离容许度（默认 8.5°）内时也视为尚未完全
    /// 分离，因此不判空亡。
    LillySeparating,
    /// Lilly 半容许度变体：以每颗星体的半容许度之和（joint moiety，
    /// 默认采用 Lilly 七政容许度）判断分离与入相；月亮仍在上一个相位
    /// 的半容许度内，或在下一次相位进入容许度时仍在当前星座内，即
    /// 不判空亡。
    LillyMoiety,
};

/// 月空亡选项；范围必须由调用方显式选择。
struct VoidOfCourseOptions {
    VoidOfCourseScope scope = VoidOfCourseScope::Traditional;
    VoidOfCourseModel model = VoidOfCourseModel::Perfection;
    /// `LillyOrb` 后 12° 的应用容许度（度）；须有限、非负且 <180°。
    /// 默认 12.5°，来源页面给出的 Lilly 月亮应用容许度。
    double moon_applying_orb_deg = 12.5;
    /// `LillySeparating` 的月亮分离容许度（度）；须有限、非负且
    /// <180°。默认 8.5°，来源页面给出的 Lilly 月亮分离容许度。
    double moon_separating_orb_deg = 8.5;
    /// `LillyMoiety` 的逐星 Lilly 容许度覆盖，顺序按 `kBodyOrder`
    /// （日、月、水、金、火、木、土、天王、海王、冥王）；默认与 Lilly
    /// 七政容许度一致：日 15、月 12、水 7、金 7、火 8、木 9、土 9，
    /// 三王 0。每项须有限、非负且小于 180°；月亮或某星为 0 时不参与
    /// 该星的半数容许度匹配。只影响 `VoidOfCourseModel::LillyMoiety`。
    std::array<double, kBodyCount> lilly_body_orbs_deg = {
        15.0, 12.0, 7.0, 7.0, 8.0,
        9.0,  9.0,  0.0, 0.0, 0.0,
    };
};

/// 月亮离开本星座前仍会入相的某个托勒密相位。
struct VoidOfCourseAspect {
    Body body = Body::Sun;
    AspectKind kind = AspectKind::Conjunction;
    /// 精确相位时有向黄经差 `(body − Moon) mod 360`。
    double target_separation_deg = 0.0;
    /// 从星盘时刻起、按恒定黄经速度线性推算的精确相位时间（天）。
    double days_from_chart = 0.0;
};

/// 月空亡结果。`void_of_course` 为真时 `next_aspect` 为空；否则
/// `next_aspect` 是在所选口径下最早成立的下一个托勒密入相。
/// `Perfection` 与 `LillyOrb` 中 `void_of_course` 等于
/// `!next_aspect`；`LillySeparating` 与 `LillyMoiety` 还会在
/// `previous_aspect` 存在（月亮尚未离开上一相位的分离/半容许度）时
/// 判为非空亡，因此此时 `void_of_course` 等于
/// `!next_aspect && !previous_aspect`。
/// `next_aspect_after_sign_exit` 为真时该相位的精确时刻在月亮离开
/// 当前星座之后（仅 `LillyOrb`、`LillySeparating` 的后 12° 口径或
/// `LillyMoiety` 的入相口径可能如此）。
/// `sign_mitigation` 只标记月亮位于金牛、巨蟹、射手或双鱼，不改变
/// `void_of_course` 判定。
struct VoidOfCourseResult {
    VoidOfCourseScope scope = VoidOfCourseScope::Traditional;
    VoidOfCourseModel model = VoidOfCourseModel::Perfection;
    bool void_of_course = false;
    /// 月亮黄经，归一到 [0, 360)。
    double moon_longitude_deg = 0.0;
    double moon_speed_deg_per_day = 0.0;
    /// 按月亮当前速度到下一星座边界的线性时间（天）。
    double sign_exit_days = 0.0;
    std::optional<VoidOfCourseAspect> next_aspect;
    /// `LillySeparating`/`LillyMoiety` 下月亮仍处于上一个已过相位的
    /// 分离或半容许度内时的最近一次相位；其他模型为空。其
    /// `days_from_chart` 为负的已过精确时刻（相对星盘时刻的天数）。
    std::optional<VoidOfCourseAspect> previous_aspect;
    /// `next_aspect` 是否在离开当前星座后精确（LillyOrb 后 12° 口径）。
    bool next_aspect_after_sign_exit = false;
    /// 月亮是否位于金牛、巨蟹、射手或双鱼（Lilly 的“somewhat”
    /// 例外标记）；不改变空亡判定。
    bool sign_mitigation = false;
};

/// 月空亡范围名称：“传统”“现代”；未知枚举值为空。
[[nodiscard]] std::string_view
void_of_course_scope_name(VoidOfCourseScope scope) noexcept;

/// 月空亡口径名称：“精确成相”“Lilly 容许度”“Lilly 分离容许度”
/// “Lilly 半容许度”；未知枚举值为空。
[[nodiscard]] std::string_view
void_of_course_model_name(VoidOfCourseModel model) noexcept;

/// 求本命时刻月亮是否空亡。
///
/// 若月亮在离开当前星座前仍会对参与星体形成合/六合/刑/拱/冲任一入相，
/// 则不是空亡，并返回最早成立的一个；否则为空亡。只使用 `Chart` 中
/// 月亮与参与星体的黄经及当前黄经速度，按恒定速度线性推算精确相位；
/// 不要求上升/中天、宫头、地点、地球定向、相位表或速度以外的数据，不
/// 调用星历、不修改 `Chart`。
///
/// 默认 `Perfection` 口径只按离开星座前的精确成相判断，不读取容许度；
/// `LillyOrb` 口径在星座后 12°（星座内度数 ≥18°）按
/// `moon_applying_orb_deg`（默认 12.5°）检查对其余星座首十度行星的
/// 应用相位，精确时刻可在离开星座之后。`LillySeparating` 在
/// `LillyOrb` 基础上另以 `moon_separating_orb_deg`（默认 8.5°）判断
/// 月亮是否仍处于上一相位的分离容许度内；`LillyMoiety` 使用 Lilly
/// 七政容许度的半容许度之和判断“仍在上一相位容许度内”与“在当前
/// 星座内进入下一相位容许度”，不使用后 12° 首十度特别规则。
/// `LillySeparating` 与 `LillyMoiety` 的 `previous_aspect` 记录最近的
/// 尚未离开的已过相位；`LillyMoiety` 对容许度为零的星体（默认三王）
/// 不参与相位匹配。
/// 四星座（金牛、巨蟹、射手、双鱼）只写入 `sign_mitigation` 标记，
/// 不改变空亡判定；仍不包含次相位、交点/莉莉丝、偶然尊贵或解释文本。
///
/// 需要月亮与所选范围内的星体齐全、黄经与速度有限，月亮黄经速度必须
/// 严格大于 0；范围非法、缺星或非有限输入时返回错误。精确相位恰落在
/// 星座边界时不视为离开星座前。见
/// [ADR-0218](../../docs/adr/0218-western-void-of-course-moon.md) 与
/// [ADR-0249](../../docs/adr/0249-western-void-of-course-moiety.md)。
[[nodiscard]] std::expected<VoidOfCourseResult, std::string>
void_of_course_moon(const Chart& chart,
                    const VoidOfCourseOptions& options = {});

/// 古典特殊度数的查表结果（Lilly 度表）。
///
/// 三类为陷度（deep or pitted）、慢病（lame or deficient，亦称 Azimene）
/// 与增福（increasing fortune），源自 William Lilly《Christian Astrology》
/// 的“Two necessary tables of the signs”。原表按“Dg. 1”表示
/// 0°00'–0°59' 的 1-based 序号，本库用 `degree_index` 表示同一位置的
/// 0-based 序号（Dg. N 对应 N−1）；三类可同时命中。
struct SpecialDegreeInfo {
    /// 归一化到 [0, 360) 的源黄经。
    double longitude_deg = 0.0;
    ZodiacPosition zodiac{};
    /// 星座内整数度序号 0..29（0 表示 0°00'–0°59'）。
    std::uint8_t degree_index = 0;
    /// 是否位于陷度（deep or pitted）。
    bool deep = false;
    /// 是否位于慢病（lame or deficient，亦称 Azimene）。
    bool lame = false;
    /// 是否位于增福度（increasing fortune）。
    bool increasing_fortune = false;
};

/// 由黄经求该位置在 Lilly 特殊度数表中的三类标记。
///
/// 输入须有限，结果按 [0, 360) 归一化；只查表，不调用星历、不读取
/// `Chart`、不判断解释或吉凶。三类可以同时为真；不属于任何一类时三个
/// 布尔均为 false。黄经非有限时返回错误。
[[nodiscard]] std::expected<SpecialDegreeInfo, std::string>
special_degree_at(double longitude_deg);

/// 一个通用锚点的特殊度数。
struct SpecialDegreePosition {
    ChartPoint point = ChartPoint::Sun;
    SpecialDegreeInfo info{};
};

/// 十曜、上升与中天的特殊度数，顺序同 `AntiscionSet`。
struct SpecialDegreeSet {
    std::array<SpecialDegreePosition, kChartPointCount> positions{};
};

/// 求十曜、上升、中天的特殊度数。
///
/// 顺序为十曜（日、月、水、金、火、木、土、天、海、冥）、上升、中天；
/// 只读取这些锚点的黄经，不读取黄纬、宫头、地点、相位或地球定向，不调用
/// 星历、不修改 `Chart`。十曜须齐全且黄经有限、上升/中天黄经有限；
/// 不判断解释文本、吉凶或落宫，不包含单度主星等其他度数体系、福点/宫头
/// 等其他点或界面。
[[nodiscard]] std::expected<SpecialDegreeSet, std::string>
special_degree_positions(const Chart& chart);

/// 定位星链的终止类型。
///
/// `FinalDispositor`：链终止于位于自身庙宫的星曜；`TerminalCycle`：链进入
/// 不含自庙终点的闭环（两颗庙主互容是其二元情形）。当前七古典行星与
/// 传统庙主范围不会产生无法终止的结果。
enum class DispositorTermination : std::uint8_t {
    FinalDispositor,
    TerminalCycle,
};

/// 单颗七古典行星的定位星链。
///
/// `chain` 从 `subject` 起按“所在星座庙主 → 其所在星座庙主 → …”排列，
/// 每个星曜至多出现一次；终止为 `FinalDispositor` 时末尾即该自庙星，
/// 终止为 `TerminalCycle` 时末尾为闭环的入口，`cycle_members` 按链中
/// 从入口起的顺序列出环成员（不含再次出现的重复入口）。
/// `is_self_disposed` 表示 `subject` 位于自己的庙宫（此时 `chain` 只有
/// 该星且终止为 `FinalDispositor`）。
struct DispositorChain {
    ClassicalRuler subject = ClassicalRuler::Sun;
    std::vector<ClassicalRuler> chain;
    DispositorTermination termination =
        DispositorTermination::FinalDispositor;
    std::vector<ClassicalRuler> cycle_members;
    bool is_self_disposed = false;
};

/// 七古典行星的定位星链汇总。
///
/// `chains` 按 `ClassicalRuler` 枚举序（日、月、水、金、火、木、土）
/// 逐星给出；`final_dispositors` 是实际作为某条链终点的自庙星（去重、
/// 按枚举序）；`cycles` 是实际到达的闭环（去重；每个环成员按枚举序，
/// 环间按成员序列字典序）。`DispositorChain::cycle_members` 与 `cycles`
/// 的成员顺序约定不同：前者保留链中从入口起的遍历顺序，后者是排序后
/// 的环集合。
struct DispositorSet {
    std::array<DispositorChain, 7> chains{};
    std::vector<ClassicalRuler> final_dispositors;
    std::vector<std::vector<ClassicalRuler>> cycles;
};

/// 计算本命盘七古典行星的定位星链（dispositor chains）。
///
/// 只使用传统庙主：白羊/天蝎→火星、金牛/天秤→金星、双子/处女→水星、
/// 巨蟹→月亮、狮子→太阳、射手/双鱼→木星、摩羯/水瓶→土星；沿“所在
/// 星座庙主”反复查询成链。只读取 `Chart::bodies` 的七古典行星黄经
/// （按归一化黄经判星座），不读取外行星、交点、虚点、宫头、相位或
/// 地球定向，不调用星历；不使用旺/三分/界/十度/宫位或现代守护。
/// 自庙星终止为 `FinalDispositor`；进入闭环（含两颗庙主互容）终止为
/// `TerminalCycle`，不把环当作最终定位星。七古典行星黄经非有限时返回
/// 错误。
///
/// 不实现外行星/交点参与、庙主以外的定位体系、宫位或宫主定位、
/// unresolved 终止分类、评分或解释文本；不修改 `Chart`。
[[nodiscard]] std::expected<DispositorSet, std::string>
dispositor_chains(const Chart& chart);

/// 接纳所依据的尊贵类别。
enum class ReceptionDignity : std::uint8_t {
    Domicile,
    Exaltation,
    Triplicity,
    Term,
    Face,
};

/// 接纳选项；默认只在七古典行星之间按尊贵关系求接纳，不要求成相。
/// 部分传统作者把两星成相作为接纳成立条件，可由 `require_aspect` 显式
/// 开启；这是本项目入口口径，不是所有作者统一的硬规则。
struct ReceptionOptions {
    DignityOptions dignities{};
    bool require_aspect = false;
    AspectOrbs aspect_orbs{};
};

/// 一条有向接纳：`received` 落在 `receiver` 的某一项尊贵中。
/// `aspect` 记录两星按 `ReceptionOptions::aspect_orbs` 匹配到的最佳相位；
/// 无相位或未启用相位时为 `nullopt`。
struct Reception {
    ClassicalRuler receiver = ClassicalRuler::Sun;
    ClassicalRuler received = ClassicalRuler::Sun;
    ReceptionDignity dignity = ReceptionDignity::Domicile;
    std::optional<AspectKind> aspect;
};

/// 互惠接纳对；`first < second` 按 `ClassicalRuler` 枚举顺序排列，且两个
/// 方向都存在满足当前选项的接纳。
struct MutualReception {
    ClassicalRuler first = ClassicalRuler::Sun;
    ClassicalRuler second = ClassicalRuler::Moon;
};

/// 接纳结果；`receptions` 按接收者、被接收者、尊贵类别的顺序排列，
/// `mutual_receptions` 按 `first`、`second` 的枚举顺序排列。
struct ReceptionSet {
    bool day_chart = false;
    DignityOptions dignity_options{};
    bool require_aspect = false;
    AspectOrbs aspect_orbs{};
    std::vector<Reception> receptions;
    std::vector<MutualReception> mutual_receptions;
};

/// 求七古典行星之间的接纳关系。
///
/// 依次以庙、旺、三分、界、十度判断接收者；排除行星接纳自身。接纳只
/// 使用七曜位置与公开尊贵规则，不要求宫头；`classical_dignities` 的输入
/// 与选项校验同样适用。默认不要求成相；`options.require_aspect` 为真时，
/// 两星须按 `options.aspect_orbs` 匹配到相位才算接纳。相位直接从七曜
/// 黄经计算，不读取 `Chart::aspects`。本函数不调用星历、不修改 `Chart`、
/// 不写入现有相位表、盘种、界面或 LAP；不包含外行星、交点、上升/中天
/// 的接纳，也不提供接纳强弱评分、入相/出相或光线传递。
[[nodiscard]] std::expected<ReceptionSet, std::string>
receptions(const Chart& chart,
           const ReceptionOptions& options = {});

/// 接纳尊贵类别的中文名（庙、旺、三分、界、十度）；未知枚举值为空。
[[nodiscard]] std::string_view
reception_dignity_name(ReceptionDignity dignity) noexcept;

/// 光线传递（translation of light）事件。
///
/// `translator`（较轻）从 `source` 的相位分离后，正向 `target` 的相位
/// 入相；`source`、`target` 都比 `translator` 重且三者互异。
/// `source_aspect`/`target_aspect` 是当前按 `AspectOrbs` 匹配到的相位，
/// `source_orb_deg`/`target_orb_deg` 为实际角距与精确角的绝对差。
/// 结果按 `translator`、`source`、`target` 的 `Body` 枚举序排列。
struct TranslationOfLight {
    Body translator = Body::Moon;
    Body source = Body::Saturn;
    Body target = Body::Jupiter;
    AspectKind source_aspect = AspectKind::Conjunction;
    AspectKind target_aspect = AspectKind::Conjunction;
    double source_orb_deg = 0.0;
    double target_orb_deg = 0.0;
};

/// 光线收集（collection of light）事件。
///
/// `collector` 比 `first`、`second` 都重；`first`、`second` 都与
/// `collector` 匹配到相位且正向精确相位入相，二者彼此当前不匹配任何
/// 启用相位。`first < second` 按 `Body` 枚举序。结果按 `collector`、
/// `first`、`second` 排列。
struct CollectionOfLight {
    Body collector = Body::Saturn;
    Body first = Body::Mercury;
    Body second = Body::Venus;
    AspectKind first_aspect = AspectKind::Conjunction;
    AspectKind second_aspect = AspectKind::Conjunction;
    double first_orb_deg = 0.0;
    double second_orb_deg = 0.0;
};

/// 求七古典行星的传递光线事件。
///
/// 轻重按迦勒底序（重→轻）：土星、木星、火星、太阳、金星、水星、月亮。
/// 只读取 `Chart::bodies` 中七古典行星的黄经与视黄经速度，按 `orbs`
/// 匹配相位（默认合、六合、刑、拱、冲；六个次相位字段显式赋值时按其
/// 启用集合参与）。当前时刻 `translator` 与 `source` 在容许度内且正在
/// 分离、与 `target` 在容许度内且正在入相，且 `translator` 比两者都轻、
/// 三者互异时列入。入相/出相由双方当前速度与角距误差方向判定；误差恰
/// 为 0 或相对速度为 0 时两类都不算。`source` 与 `target` 之间是否成相
/// 不限制，也不判断象征星、宫主、问题或时间窗口。
///
/// 不读取 `Chart::aspects`、外行星、交点、虚点、宫头、角度或地球定向，
/// 不调用星历，不修改 `Chart`；七古典黄经或速度非有限、缺少七古典之一
/// 或 `orbs` 非法时返回错误。不实现入相/出相搜索、未来完美化、解释文本、
/// 盘面或 LAP。
[[nodiscard]] std::expected<std::vector<TranslationOfLight>, std::string>
translations_of_light(const Chart& chart,
                      const AspectOrbs& orbs = {});

/// 求七古典行星的收集光线事件。
///
/// `collector` 比 `first`、`second` 都重；两星均按 `orbs` 与 collector
/// 匹配到相位且正向精确相位入相，同时两星彼此当前不匹配任何启用相位。
/// `first < second` 按 `Body` 枚举序。只读取七古典行星的黄经与速度；轻重、
/// 相位集合、入相判定与错误边界同 `translations_of_light`。不判断两星
/// 历史或未来是否成相，不判断象征星或问题背景，不修改 `Chart`；不实现
/// 解释文本、盘面或 LAP。
[[nodiscard]] std::expected<std::vector<CollectionOfLight>, std::string>
collections_of_light(const Chart& chart,
                     const AspectOrbs& orbs = {});

/// 夹宫（besiegement）选项。
struct BesiegementOptions {
    /// 两颗夹持星（`besiegements` 为火星与土星，`benefic_besiegements`
    /// 为金星与木星）与目标的最大黄经间距（度），须有限、非负且小于
    /// 180°。12° 是本项目的输入默认值，不是所有传统统一的数值。
    double orb_deg = 12.0;
};

/// 一条夹宫（body besiegement）结果。
///
/// `target` 位于 `behind` 与 `ahead` 之间；`behind` 是沿黄经倒退
/// （从目标向后数）一侧的夹持星，`ahead` 是沿黄经前进（从目标向前数）
/// 一侧的夹持星；在 `besiegements` 中两者恰为火星与土星，在
/// `benefic_besiegements` 中恰为金星与木星，且间隙各自不超过
/// `BesiegementOptions::orb_deg`。`behind_gap_deg` 为
/// `(target − behind) mod 360`，`ahead_gap_deg` 为
/// `(ahead − target) mod 360`。
struct Besiegement {
    Body target = Body::Sun;
    Body behind = Body::Mars;
    Body ahead = Body::Saturn;
    double behind_gap_deg = 0.0;
    double ahead_gap_deg = 0.0;
};

/// 求七古典行星中的夹宫（body besiegement）。
///
/// 只以火星、土星为凶星，目标为其余五颗（日、月、水、金、木）。目标须
/// 位于火星与土星之间的黄经区段：火星在目标向后（沿黄经倒退）且土星
/// 在目标向前（沿黄经前进），或二者互换，且两颗凶星各自与目标的间距
/// 都不超过 `options.orb_deg`。不要求三者同星座，也不要求凶星是目标的
/// 最近邻居（其他行星可以位于目标与凶星之间）；不检查吉星解救、相位/
/// 光线围攻、Bonatus 的“分离于一颗凶星并入相另一颗”定义、偶然尊贵或
/// 其他条件。目标与某颗凶星同经（间距为 0）时不报告；外行星、交点与
/// 虚点不参与。
///
/// 只读取 `Chart::bodies` 中七古典行星的归一化黄经；不读取
/// `Chart::aspects`、速度、宫头、角度、地点或地球定向，不调用星历，不
/// 修改 `Chart`。结果按 `target` 的 `Body` 枚举序排列，每个目标最多
/// 一条；多个目标可同时满足。七古典黄经非有限、缺少七古典之一或
/// `orb_deg` 非有限/为负/不小于 180° 时返回错误。不实现光线围攻、
/// 吉凶星解救、同星座限制、外行星/交点参与、解释文本、盘面或 LAP。
[[nodiscard]] std::expected<std::vector<Besiegement>, std::string>
besiegements(const Chart& chart,
             const BesiegementOptions& options = {});

/// 求七古典行星中的吉星围合（benefic besiegement）。
///
/// 与 `besiegements` 采用相同的黄经几何与选项，但以金星与木星为夹持
/// 星，目标为其余五颗（日、月、水、火、土）。目标须位于两颗吉星之间，
/// 两侧间距都不超过 `options.orb_deg`（默认 12°）；`behind`/`ahead`
/// 分别记录沿黄经倒退/前进一侧的金星或木星与相应间距。不要求三者
/// 同星座或吉星是最近邻居；不检查相位/光线、救应/介入、其他行星、
/// 偶然尊贵或其他条件，也不评分或并入偶然尊贵。
///
/// 只读取 `Chart::bodies` 中七古典行星的归一化黄经；不读取
/// `Chart::aspects`、速度、宫头、角度、地点或地球定向，不调用星历，
/// 不修改 `Chart`。结果按 `target` 的 `Body` 枚举序排列，每目标最多
/// 一条，目标与某颗吉星同经时不报告；选项或黄经非法、缺少七古典时
/// 返回错误。外行星、交点与虚点不参与。
[[nodiscard]] std::expected<std::vector<Besiegement>, std::string>
benefic_besiegements(const Chart& chart,
                     const BesiegementOptions& options = {});

/// al-Biruni 围困的形态（《占星学入门》§500 的公开转述）。
enum class AlBiruniBesiegementKind : std::uint8_t {
    /// 三颗行星在同一星座，目标黄经严格位于两颗夹持星之间。
    SameSign,
    /// 目标位于某星座，两颗夹持星分别位于它的前后两个相邻星座。
    NeighbouringSigns,
};

/// al-Biruni 围困的夹持星对。
enum class AlBiruniBesiegementPair : std::uint8_t {
    /// 火星、土星两颗凶星。
    Malefics,
    /// 金星、木星两颗吉星。
    Benefics,
};

/// 一条 al-Biruni 围困（星座层面的身体围困）结果。
struct AlBiruniBesiegement {
    Body target = Body::Sun;
    /// 沿黄经倒退（`target` 之前）一侧的夹持星。
    Body behind = Body::Mars;
    /// 沿黄经前进（`target` 之后）一侧的夹持星。
    Body ahead = Body::Saturn;
    AlBiruniBesiegementKind kind =
        AlBiruniBesiegementKind::SameSign;
    /// `(target − behind) mod 360`。
    double behind_gap_deg = 0.0;
    /// `(ahead − target) mod 360`。
    double ahead_gap_deg = 0.0;
};

/// al-Biruni 围困选项。
struct AlBiruniBesiegementOptions {
    /// 夹持星对；默认凶星（火星、土星）。
    AlBiruniBesiegementPair pair =
        AlBiruniBesiegementPair::Malefics;
};

/// 求七古典行星中的 al-Biruni 围困（星座层面的身体围困）。
///
/// 按 al-Biruni《占星学入门》§500 的公开转述，目标不是夹持星之一，且
/// 满足以下两种情况之一：
/// - `SameSign`：三颗行星在同一星座，目标黄经严格位于两颗夹持星之间；
/// - `NeighbouringSigns`：目标位于某星座，两颗夹持星分别位于它的前一个
///   与后一个星座（可互换）。
/// 夹持星对由 `options.pair` 显式选择：默认凶星（火星、土星），可选吉星
/// （金星、木星）。`behind`/`ahead` 为沿黄经倒退/前进一侧的夹持星，
/// `behind_gap_deg`/`ahead_gap_deg` 为对应有向黄经差。
///
/// 不需要同一星座内没有其他行星，也不要求夹持星是最近邻；不检查相位/
/// 光线（al-Biruni 的光线围困另计）、救应/解除、距离容差、偶然尊贵或
/// 其他条件，不评分。只读取 `Chart::bodies` 中七古典行星的归一化黄经；
/// 不读取 `Chart::aspects`、速度、宫头、角度、地点或地球定向，不调用
/// 星历、不修改 `Chart`。结果按 `target` 的 `Body` 枚举序排列，每个
/// 目标最多一条；七古典黄经非有限、缺少七古典之一或 `pair` 非已定义
/// 枚举值时返回错误。外行星、交点与虚点不参与。见
/// [ADR-0233](../../docs/adr/0233-western-al-biruni-besiegement.md)。
[[nodiscard]] std::expected<std::vector<AlBiruniBesiegement>, std::string>
al_biruni_besiegements(
    const Chart& chart,
    const AlBiruniBesiegementOptions& options = {});

/// 光线围攻（ray besiegement，Sahl 口径）选项。
///
/// 只使用合、刑、冲三项容许度；三者均须有限且非负。默认值与
/// `AspectOrbs` 的同名默认值一致；六合、拱相与其他次相位不参与本函数。
struct RayBesiegementOptions {
    double conjunction_deg = 8.0;
    double square_deg = 7.0;
    double opposition_deg = 8.0;
};

/// 一条光线围攻（ray besiegement）结果。
///
/// 目标从 `separating_from` 所表示的凶星以合、刑或冲正在分离，并向
/// `applying_to` 所表示的凶星以合、刑或冲正在入相；两颗凶星均须当前
/// 在容许度内。`separating_orb_deg` 与 `applying_orb_deg` 分别为对应
/// 相位实际角距与精确角的绝对差。
struct RayBesiegement {
    Body target = Body::Sun;
    Body separating_from = Body::Mars;
    Body applying_to = Body::Saturn;
    AspectKind separating_aspect = AspectKind::Conjunction;
    AspectKind applying_aspect = AspectKind::Conjunction;
    double separating_orb_deg = 0.0;
    double applying_orb_deg = 0.0;
};

/// 求七古典行星中的光线围攻（ray besiegement，Sahl 口径）。
///
/// 只以火星、土星为凶星，目标为其余五颗（日、月、水、金、木）。目标
/// 当前与一颗凶星以合、刑或冲成相且正在分离，并与另一颗凶星以合、刑
/// 或冲成相且正在入相时报告一条结果；两颗凶星都须在当前容许度内。
/// 入相/出相由目标与凶星的当前视黄经速度及角距误差方向判定（口径同
/// `translations_of_light`）；误差恰为 0 或相对速度为 0 时两者都不算。
/// 六合、拱相与其他次相位不参与；不要求目标位于两凶星黄经之间，也不
/// 检查救应/介入、接纳、偶然尊贵或其他条件。
///
/// 只读取 `Chart::bodies` 中七古典行星的黄经与视黄经速度；不读取
/// `Chart::aspects`、外行星、交点、宫头、角度、地点或地球定向，不调用
/// 星历，不修改 `Chart`。结果按 `target` 的 `Body` 枚举序排列，每个
/// 目标最多一条；七古典黄经或速度非有限、缺少七古典之一，或选项容许度
/// 非有限/为负时返回错误。不实现身体围攻（由 `besiegements` 提供）、
/// Bonatus 或 Porphyry 的其他口径、未来/历史入相搜索、解释文本、盘面或
/// LAP。
[[nodiscard]] std::expected<std::vector<RayBesiegement>, std::string>
ray_besiegements(
    const Chart& chart,
    const RayBesiegementOptions& options = {});

/// al-Biruni 光线围困（"besieged by the rays"）选项。
///
/// 公开转述只使用六合（60°）与刑（90°）：目标前方与后方各有一颗夹持星
/// 以同一相位成相。容许度为实际有向黄经差与精确角的绝对差上限，须
/// 有限、非负；`sextile_deg` 须小于 60°，`square_deg` 须小于 90°。
/// 默认 6°/7° 与项目 `AspectOrbs` 的同名默认值一致，不是传统统一常数。
struct AlBiruniRayBesiegementOptions {
    /// 夹持星对；默认凶星（火星、土星），可选吉星（金星、木星）。
    AlBiruniBesiegementPair pair =
        AlBiruniBesiegementPair::Malefics;
    double sextile_deg = 6.0;
    double square_deg = 7.0;
};

/// 一条 al-Biruni 光线围困结果。
///
/// `ahead` 位于目标黄经前方、`behind` 位于目标黄经后方，两者以同一
/// `aspect`（`Sextile` 或 `Square`）与目标成相。`ahead_gap_deg` 为
/// `(ahead − target) mod 360`，`behind_gap_deg` 为
/// `(target − behind) mod 360`；`ahead_orb_deg`/`behind_orb_deg` 为对应
/// 有向差与精确角的绝对差。
struct AlBiruniRayBesiegement {
    Body target = Body::Sun;
    Body ahead = Body::Mars;
    Body behind = Body::Saturn;
    AspectKind aspect = AspectKind::Sextile;
    double ahead_gap_deg = 0.0;
    double behind_gap_deg = 0.0;
    double ahead_orb_deg = 0.0;
    double behind_orb_deg = 0.0;
};

/// 求七古典行星中的 al-Biruni 光线围困。
///
/// 按 al-Biruni《占星学入门》§500 的公开转述：目标行星的前方有一颗
/// 夹持星与它成六合或刑，后方另有一颗夹持星以同一相位与它成相，即
/// “besieged by the rays”。`options.pair` 选择夹持星对（默认火/土，
/// 可选金/木）；`options.sextile_deg` 与 `options.square_deg` 为六合、
/// 刑的容许度，须有限、非负且分别小于 60°、90°。
///
/// 前方/后方以有向黄经差判定：`(ahead − target) mod 360` 与
/// `(target − behind) mod 360` 与精确角的绝对差不超过对应容许度；
/// 夹持星可互换 ahead/behind；同一相位须前后各有一颗夹持星，两颗都在
/// 同一侧时不报告。若六合与刑同时满足，取两侧误差之和较小者（相同时
/// 按六合）；每目标最多一条结果。不要求同星座或最近邻；不检查入相/
/// 出相、身体围困（由 `al_biruni_besiegements` 提供）、Sahl 的分离—
/// 入相（由 `ray_besiegements` 提供）、合/冲相位、救应/解除、接纳、
/// 偶然尊贵，不评分。只读取 `Chart::bodies` 中七古典行星的归一化黄经；
/// 不读取 `Chart::aspects`、速度、宫头、角度、地点或地球定向，不调用
/// 星历、不修改 `Chart`。结果按 `target` 的 `Body` 枚举序排列；
/// 七古典黄经非有限、缺七古典、选项非法或 `pair` 非法时返回错误。
/// 外行星、交点与虚点不参与。见
/// [ADR-0234](../../docs/adr/0234-western-al-biruni-ray-besiegement.md)。
[[nodiscard]] std::expected<std::vector<AlBiruniRayBesiegement>, std::string>
al_biruni_ray_besiegements(
    const Chart& chart,
    const AlBiruniRayBesiegementOptions& options = {});

/// 围困干预（intervention）选项。
///
/// 第三颗星以主要相位（合/六合/刑/拱/冲）的光线落入目标两侧
/// `orb_deg`（默认 7°）区间时，按 Porphyry 传统的说法可打破对该目标的
/// 围困。`pair` 指定围困的夹持星对（默认火/土，可选金/木），这两颗星
/// 与目标自身不参与干预；`orb_deg` 须有限、非负且小于 90°。
struct EnclosureInterventionOptions {
    AlBiruniBesiegementPair pair =
        AlBiruniBesiegementPair::Malefics;
    double orb_deg = 7.0;
};

/// 一条围困干预（intervention）结果。
///
/// `intervenor` 为除目标与 `pair` 夹持星之外的古典行星；`aspect` 为其
/// 光线所成的主要相位；`point_longitude_deg` 为光线落点黄经；
/// `offset_from_target_deg` 为从目标到落点的有向黄经差（正为前方、负为
/// 后方，范围 (-180, 180]）；`orb_deg` 为落点距目标的绝对偏差。
struct EnclosureIntervention {
    Body target = Body::Sun;
    Body intervenor = Body::Mercury;
    AspectKind aspect = AspectKind::Conjunction;
    double point_longitude_deg = 0.0;
    double offset_from_target_deg = 0.0;
    double orb_deg = 0.0;
};

/// 求七古典行星中的围困干预（intervention）光线。
///
/// 按 Porphyry 传统的“第三颗星向目标中间度数投射光线”规则，对每颗
/// 目标（`pair` 夹持星之外的五颗古典行星）与每颗干预星（除目标与两颗
/// 夹持星之外的古典行星），检查其合/六合/刑/拱/冲五主要相位：若星与
/// 目标的角距与某精确相位角的绝对差不超过 `orb_deg`（默认 7°），就把
/// 该相位的光线落点（从干预星朝目标方向偏移精确相位角）记为一次干预。
/// 同一对目标/干预星取误差最小的相位（相同按相位枚举序），每对最多
/// 一条结果；结果的 `offset_from_target_deg` 落在目标 ±`orb_deg` 区间
/// 内，正为前方、负为后方、0 为恰落目标；`orb_deg` 为绝对偏差。
/// 结果按 `target` 再按 `intervenor` 的 `Body` 枚举序排列。
///
/// 不判定围困本身（由 `besiegements`、`benefic_besiegements`、
/// `ray_besiegements`、`al_biruni_besiegements`、`al_biruni_ray_besiegements`
/// 提供），也不要求目标确实被围困；不限定干预星必须是吉星（调用方可按
/// 结果自行筛选）；不检查身体距离、入相/出相、接纳或偶然尊贵，不评分。
/// 只读取 `Chart::bodies` 中七古典行星的归一化黄经；不读取
/// `Chart::aspects`、速度、宫头、角度、地点或地球定向，不调用星历、
/// 不修改 `Chart`。七古典黄经非有限、缺七古典、`pair` 非法或
/// `orb_deg` 非有限/为负/不小于 90° 时返回错误。外行星、交点与虚点不
/// 参与。见
/// [ADR-0235](../../docs/adr/0235-western-enclosure-interventions.md)。
[[nodiscard]] std::expected<std::vector<EnclosureIntervention>, std::string>
enclosure_interventions(
    const Chart& chart,
    const EnclosureInterventionOptions& options = {});

/// 一条遏制（containment，perischesis）结果。
///
/// `encloser` 以两条整宫相位光线同时落入 `target` 所在星座的前后相邻
/// 星座：`behind_sign` 为 `target_sign` 的前一个星座，`ahead_sign` 为
/// 后一个星座；`behind_aspect`/`ahead_aspect` 为照向这两个星座的相位
/// （`Sextile`/`Square`/`Trine`/`Opposition`，不含合相）。
struct Containment {
    Body target = Body::Sun;
    Body encloser = Body::Mars;
    ZodiacSign target_sign = ZodiacSign::Aries;
    ZodiacSign behind_sign = ZodiacSign::Pisces;
    ZodiacSign ahead_sign = ZodiacSign::Taurus;
    AspectKind behind_aspect = AspectKind::Trine;
    AspectKind ahead_aspect = AspectKind::Opposition;
};

/// 求七古典行星中的遏制（containment，perischesis）。
///
/// 按 Porphyry/Antiochus 传统与 Demetra George 转述：一颗行星向另一颗
/// 行星所在星座的两侧相邻星座各发一条整宫相位光线，即构成遏制。
/// 包围星的光线只取六合（±2 星座）、刑（±3）、拱（±4）与冲（6），
/// 不含合相；目标与包围星不能是自身，且须为七古典行星。对每对
/// （目标，包围星），若目标的前一星座与后一星座都在包围星的整宫光线
/// 落点上，则报告一条 `Containment`，记录两侧星座与对应相位。
///
/// 这是整宫（星座）层面的判定，不使用 `AspectOrbs`、度数容许度、速度
/// 或入相/出相；不检查第三星是否介入（另见 `enclosure_interventions`），
/// 不判定其他围攻口径，不评分、不并入偶然尊贵。只读取 `Chart::bodies`
/// 中七古典行星的归一化黄经；不读取 `Chart::aspects`、速度、宫头、
/// 角度、地点或地球定向，不调用星历、不修改 `Chart`。结果按 `target`
/// 再按 `encloser` 的 `Body` 枚举序排列；七古典黄经非有限或缺少七古典
/// 之一时返回错误。外行星、交点与虚点不参与。见
/// [ADR-0236](../../docs/adr/0236-western-containment.md)。
[[nodiscard]] std::expected<std::vector<Containment>, std::string>
containments(const Chart& chart);

/// 未被干预的身体围困（围攻虐待）选项。
///
/// `pair` 选择身体围困的夹持星对（默认火/土，可选金/木）；`body_orb_deg`
/// 为两侧黄经间距上限（默认 12°），`intervention_orb_deg` 为目标两侧
/// 被第三星光线射入的区间（默认 7°）。后两者都必须合法。
struct UnmitigatedBesiegementOptions {
    AlBiruniBesiegementPair pair =
        AlBiruniBesiegementPair::Malefics;
    double body_orb_deg = 12.0;
    double intervention_orb_deg = 7.0;
};

/// 求未被第三星光线干预的身体围困（围攻虐待）。
///
/// 先按 `pair` 调用 `besiegements`（火/土）或
/// `benefic_besiegements`（金/木）求身体围困（`body_orb_deg`），再以同一
/// `pair` 与 `intervention_orb_deg` 调用 `enclosure_interventions` 求可
/// 干预光线；目标在干预结果中出现的围困视为被缓解，不返回；其余围困
/// 原样（含 `behind`/`ahead`/两侧间距）返回。结果按 `target` 的 `Body`
/// 枚举序排列（即原身体围困结果的顺序）。
///
/// 不限定干预星为吉星（沿用 `enclosure_interventions` 口径）；不处理
/// 光线围困（`ray_besiegements`、`al_biruni_ray_besiegements`）、
/// 遏制（`containments`）或其他救应/解除；不评分、不并入偶然尊贵。
/// 只读取 `Chart::bodies` 中七古典行星的归一化黄经，不读取
/// `Chart::aspects`、速度、宫头、角度、地点或地球定向，不调用星历、
/// 不修改 `Chart`。`pair` 非法、`body_orb_deg` 或 `intervention_orb_deg`
/// 非法、七古典黄经非有限或缺七古典之一时返回错误（各校验沿用对应
/// 函数的上下文）。外行星、交点与虚点不参与。见
/// [ADR-0237](../../docs/adr/0237-western-unmitigated-besiegements.md)。
[[nodiscard]] std::expected<std::vector<Besiegement>, std::string>
unmitigated_besiegements(
    const Chart& chart,
    const UnmitigatedBesiegementOptions& options = {});

/// 出生前最近一次太阳—月亮合或冲的类型。
enum class SyzygyKind : std::uint8_t {
    NewMoon,
    FullMoon,
};

/// 出生前朔望；`jd_tdb` 为合成或冲时刻，两个黄经均归一到 [0, 360)。
/// 宫神星按本项目口径使用 `moon_longitude_deg` 作为朔望度数。
struct PrenatalSyzygy {
    SyzygyKind kind = SyzygyKind::NewMoon;
    double jd_tdb = 0.0;
    double sun_longitude_deg = 0.0;
    double moon_longitude_deg = 0.0;
};

/// 查找 `jd_tdb` 当时或之前最近一次太阳—月亮合/冲。
///
/// 在目标时刻向前搜索最多 16 天（大于半个会合月），以太阳和月亮视地心
/// 黄经判定；目标时刻恰为朔望时返回该时刻。要求 provider 成功且日月黄经
/// 有限；找不到朔望、provider 失败或目标时刻非有限时返回错误。本函数
/// 不写入星盘、不调用其他星历数据。
[[nodiscard]] std::expected<PrenatalSyzygy, std::string>
prenatal_syzygy(const EphemerisProvider& provider, double jd_tdb);

/// 一颗古典行星的尊贵总分。
///
/// `score` 采用 Lilly 权重：庙 +5、旺 +4、三分 +3、界 +2、十度 +1、
/// 陷 -5、弱 -4；若既无尊贵也无陷/弱则为游走（`peregrine=true`）并
/// 再计 -5。多项尊贵与失势同时成立时相加；三分按 `options` 的昼夜与
/// 参与主星规则计算，参与主星在本项目中按一次三分尊贵计 +3。
struct DignityScore {
    ClassicalRuler ruler = ClassicalRuler::Sun;
    int score = 0;
    bool peregrine = false;
};

/// 七古典行星的尊贵总分；`bodies` 顺序为日、月、水、金、火、木、土。
struct DignityScoreSet {
    bool day_chart = false;
    DignityOptions options{};
    std::array<DignityScore, 7> bodies{};
};

/// 求七古典行星在各自本命位置上的尊贵总分。
///
/// 尊贵类别、昼夜、三分/界体系与参与主星沿用 `classical_dignities`；
/// 需要七曜位置、太阳黄纬、地球定向与地点有效，不要求宫头。本函数
/// 不包含偶然尊贵、宫位、相位、接纳、宫神星或特殊度；不调用星历、
/// 不修改 `Chart`、不写入现有相位表或界面。
[[nodiscard]] std::expected<DignityScoreSet, std::string>
dignity_scores(const Chart& chart,
               const DignityOptions& options = {});

/// 宫神星的五个敏感位置。
enum class AlmutenPlaceKind : std::uint8_t {
    Sun,
    Moon,
    Ascendant,
    Fortune,
    Syzygy,
};

/// 宫神星某处的评分；`scores` 按日、月、水、金、火、木、土顺序保存
/// 七古典行星在该黄经上的尊贵总分，`almutens` 为该处并列最高的行星。
struct AlmutenPlace {
    AlmutenPlaceKind kind = AlmutenPlaceKind::Sun;
    double longitude_deg = 0.0;
    ZodiacPosition zodiac{};
    std::array<int, 7> scores{};
    std::vector<ClassicalRuler> almutens;
};

/// 宫神星结果；`syzygy` 保存本次采用的出生前朔望，`places` 顺序为
/// 太阳、月亮、上升、福点、朔望，`totals` 为七行星五处总分，
/// `almutens` 为总分并列最高的行星。
struct AlmutenFigurisSet {
    bool day_chart = false;
    DignityOptions options{};
    PrenatalSyzygy syzygy{};
    std::array<AlmutenPlace, 5> places{};
    std::array<int, 7> totals{};
    std::vector<ClassicalRuler> almutens;
};

/// 求本命宫神星（Almuten Figuris）。
///
/// 在太阳、月亮、上升、福点与出生前朔望五处，以 `DignityScore` 的同一
/// 权重求七古典行星各自分数并相加，总分为最高者即宫神星；并列时全部
/// 返回。朔望由 provider 按 `chart.request.jd_tdb` 搜索，评分度数取该
/// 朔望的月亮黄经；福点按 `part_of_fortune` 的昼夜公式求得。需要
/// 太阳/月亮位置、上升点、地球定向、地点与有效 provider；不要求宫头。
/// 本函数不包含偶然尊贵、宫位/日时主星或界主链；任意度数、中天与宫头
/// 宫神星另见 `almuten_of_degree`、`midheaven_almuten` 与
/// `house_almutens`。不修改 `Chart`、不写入相位表、盘种、界面或 LAP。
[[nodiscard]] std::expected<AlmutenFigurisSet, std::string>
almuten_figuris(const EphemerisProvider& provider,
                const Chart& chart,
                const DignityOptions& options = {});

/// 任意黄经处的宫神星评分。
///
/// `scores` 按日、月、水、金、火、木、土顺序给出七古典行星在该黄经
/// 处的必然尊贵总分（与 `dignity_scores` 同一权重）；`almutens` 为
/// 分数并列最高者（枚举顺序）；`day_chart` 记录用于三分尊贵的昼夜。
struct DegreeAlmuten {
    double longitude_deg = 0.0;
    bool day_chart = false;
    ZodiacPosition zodiac{};
    std::array<int, 7> scores{};
    std::vector<ClassicalRuler> almutens;
};

/// 求给定黄经处的宫神星（Almuten of a degree）。
///
/// 只按该黄经的必然尊贵权重求七古典行星分数与并列最高者；昼夜沿用
/// 太阳几何高度判定（大于 0° 为昼），需要太阳黄经/黄纬有限、地球定向
/// 与真黄赤交角有效、地点有效；不要求其他行星、宫头、角度、速度或
/// 相位，不调用星历、不修改 `Chart`。不包含偶然尊贵、互容加分、宫位/
/// 日主/时主加权或宫神星加重。
[[nodiscard]] std::expected<DegreeAlmuten, std::string>
almuten_of_degree(const Chart& chart, double longitude_deg,
                  const DignityOptions& options = {});

/// 求中天（MC）宫神星。
///
/// 使用 `Chart::angles.midheaven_deg` 调用 `almuten_of_degree`；需要 MC 有限
/// 及 `almuten_of_degree` 的输入；不要求宫头或其他行星。按宫头表求出的
/// 第 10 宫宫头（整宫制等可不同于中天）见 `house_almutens`。
[[nodiscard]] std::expected<DegreeAlmuten, std::string>
midheaven_almuten(const Chart& chart,
                  const DignityOptions& options = {});

/// 十二宫宫头的宫神星集合。
struct HouseAlmutenSet {
    bool day_chart = false;
    DignityOptions options{};
    /// 按第 1..12 宫头顺序保存；索引 0 为第 1 宫，索引 9 为第 10 宫。
    std::array<DegreeAlmuten, 12> houses{};
};

/// 求十二宫宫头的宫神星。
///
/// 以 `Chart::houses.cusp_longitudes_deg` 的 12 个宫头分别调用
/// `almuten_of_degree`；宫头须全部有限；不重新判定落宫、不要求七曜
/// 完整、不调用星历、不修改 `Chart`。第 10 宫宫头不一定等于中天
/// （整宫制等），中天宫神星请用 `midheaven_almuten`。不包含宫位/日主/
/// 时主加权、宫神星加重、偶然尊贵或其他宫神星变体。见
/// [ADR-0226](../../docs/adr/0226-western-degree-and-house-almutens.md)。
[[nodiscard]] std::expected<HouseAlmutenSet, std::string>
house_almutens(const Chart& chart,
               const DignityOptions& options = {});

/// 黄道释放的 LB（loosing of the bond）跳转目标。
enum class ZodiacalReleasingLoosingBond : std::uint8_t {
    /// 对宫（既有行为，默认）：父星座起第六宫。
    Opposite,
    /// 向三角宫位：本仓库自定取父星座起第四宫（+4 星座、黄道顺行）；
    /// 公开来源只写“向三角宫位”而未指明两个三角宫位取哪一个。
    Trine,
};

/// LB 跳转目标名称（“对宫”“三角宫位”）；未知枚举值为空。
[[nodiscard]] std::string_view zodiacal_releasing_loosing_bond_name(
    ZodiacalReleasingLoosingBond bond) noexcept;

/// 黄道释放（Zodiacal Releasing）选项。
///
/// `year_days` 为一年天数，默认 360 天的古典口径，可显式覆写；
/// `max_level` 支持 1..4，逐级嵌套子周期；默认 2；`loosing_bond` 选择
/// 子周期走完十二星座后的 LB 跳转目标，默认对宫（既有行为）。
struct ZodiacalReleasingOptions {
    double year_days = 360.0;
    std::uint8_t max_level = 2;
    ZodiacalReleasingLoosingBond loosing_bond =
        ZodiacalReleasingLoosingBond::Opposite;
};

/// 一个黄道释放周期；`children` 是该周期内的子周期。
struct ZodiacalReleasingPeriod {
    std::uint8_t level = 1;
    ZodiacSign sign = ZodiacSign::Aries;
    ClassicalRuler ruler = ClassicalRuler::Sun;
    double start_jd_tdb = 0.0;
    double end_jd_tdb = 0.0;
    /// 该周期是否由父周期内 LB（loosing of the bond）跳转而来；L1 恒为 false。
    bool is_loosing_of_the_bond = false;
    std::vector<ZodiacalReleasingPeriod> children;
    /// 是否位于福点起的四角星座（1/4/7/10）；仅由
    /// `zodiacal_releasing_from_chart` 与
    /// `zodiacal_releasing_from_chart_longitude` 标记。
    bool is_angular = false;
    /// 是否位于福点起第十宫星座；仅由两个按盘起运函数标记。部分资料把
    /// 四角统称为峰值，本库以 `is_angular` 区分；本字段只表示第十宫，
    /// 不等同于 `is_major`（第 1 与第 10 宫）。
    bool is_peak = false;
    /// 是否位于福点起第 1 或第 10 宫星座（major peak）；仅由两个按盘
    /// 起运函数标记。
    bool is_major = false;
    /// 是否位于福点起第 7 宫星座（moderate peak）；仅由两个按盘起运
    /// 函数标记。
    bool is_moderate = false;
    /// 是否位于福点起第 4 宫星座（minor peak）；仅由两个按盘起运函数
    /// 标记。
    bool is_minor = false;
};

/// 黄道释放的结果；`periods` 为 L1 主周期，子周期保存在其 `children`。
struct ZodiacalReleasingSet {
    double start_jd_tdb = 0.0;
    double end_jd_tdb = 0.0;
    double year_days = 360.0;
    std::uint8_t max_level = 2;
    ZodiacPosition start_zodiac{};
    /// 本次采用的 LB 跳转目标。
    ZodiacalReleasingLoosingBond loosing_bond =
        ZodiacalReleasingLoosingBond::Opposite;
    std::vector<ZodiacalReleasingPeriod> periods;
};

/// 从显式起运时间与黄经求黄道释放（Zodiacal Releasing）的 L1..L4 周期。
///
/// 十二星座的年限依次为白羊 15、金牛 8、双子 20、巨蟹 25、狮子 19、
/// 处女 20、天秤 8、天蝎 15、射手 12、摩羯 27、水瓶 30、双鱼 12；
/// 总计 211 个单位。L1 从起运黄经所在星座起按黄道顺序排列，每段为
/// `金牛数 × year_days`；起运黄经只决定起始星座，不按度数缩短首段。
/// L1 超过双鱼后继续从白羊循环；本函数不计算 L1 的 LB。
///
/// 每个更深的子周期都在父周期内从父星座起按黄道顺序排列：L2、L3、L4
/// 的单位长度依次为 `year_days / 12`、`year_days / 144`、
/// `year_days / 1728`，每段为该星座小年数乘该层单位。若父周期长度
/// 超过 211 个该层子单位，走完十二星座后按 `options.loosing_bond` 跳到
/// 父星座的对宫（默认，既有行为）或本仓库自定的三角宫位（父星座起第四
/// 宫，+4 星座）并继续按黄道顺序，跳转后的第一个子周期标记
/// `is_loosing_of_the_bond`；短父周期
/// 的最后子周期截断到父周期终点。L1 不产生 LB。`span_years` 为目标分析
/// 跨度，最后一个 L1 及其中所有子周期截断到
/// `start_jd_tdb + span_years × year_days`。
///
/// 只使用显式时间、黄经与选项，不读取 `Chart`、不调用星历、不修改
/// 既有相位表或盘种；不标记峰值/角宫（周期字段保持 false）、不自动
/// 起运 Fortune/Spirit、不做同宫时精神点前移或其他解释层。时间、黄经、
/// 跨度、年长非有限、跨度或年长非正、`max_level` 不在 1..4、非法
/// `loosing_bond` 时返回错误。
[[nodiscard]] std::expected<ZodiacalReleasingSet, std::string>
zodiacal_releasing(double start_jd_tdb,
                   double start_longitude_deg,
                   double span_years,
                   const ZodiacalReleasingOptions& options = {});

/// 由本命盘自动起运黄道释放（福点或精神点）。
///
/// 起运时刻取 `chart.request.jd_tdb`。`lot` 只接受 `LotKind::Fortune`
/// 或 `LotKind::Spirit`；福点由 `part_of_fortune` 求，精神点取福点关于
/// 上升点的镜像（`2 × 上升 − 福点`，等价于昼生上升+日−月、夜生
/// 上升+月−日）。按传统同宫规则，若福点与精神点同星座且 `lot` 为
/// Spirit，生效起运黄经前移 30°（下一星座、保留度数）；福点不移动。
/// 结果中的 `start_zodiac` 即生效起运星座/度数。
///
/// 每个周期（L1..L4）以福点为锚点标记：`is_angular` 表示福点起
/// 1/4/7/10 角宫，`is_peak` 表示第十宫，`is_major` 表示第 1 或第 10 宫，
/// `is_moderate` 表示第 7 宫，`is_minor` 表示第 4 宫；部分公开资料把
/// 四角统称为峰值，本库用 `is_angular` 与各细分字段区分。福点始终是
/// 标记的锚点，不随起运 lot 改变。
///
/// 任意显式起运黄经的按盘起运由下方
/// `zodiacal_releasing_from_chart_longitude` 提供；本函数只处理
/// Fortune/Spirit 与精神点同宫前移，不实现其他同宫变体、解释文本、
/// 盘面或 LAP。
/// `lot` 非法、缺日月/上升点、地球定向/地点/时间/跨度/年长/层级非法或
/// 终点溢出时返回错误；基础周期与福点错误带
/// `zodiacal releasing from chart` 上下文。
[[nodiscard]] std::expected<ZodiacalReleasingSet, std::string>
zodiacal_releasing_from_chart(
    const Chart& chart,
    LotKind lot,
    double span_years,
    const ZodiacalReleasingOptions& options = {});

/// 由本命盘按显式起运黄经求黄道释放（任意 lot 或点）。
///
/// 起运时刻取 `chart.request.jd_tdb`；起运黄经由调用方给定，不应用
/// Fortune/Spirit 同宫前移规则；周期、LB、年长与跨度等规则同
/// `zodiacal_releasing`。每个周期（L1..L4）以本命福点为锚点标记
/// `is_angular`、`is_peak`、`is_major`、`is_moderate` 与 `is_minor`
/// （含义同 `zodiacal_releasing_from_chart`）；福点由
/// `part_of_fortune` 求。不枚举 lot，不判断起运点的来历。
///
/// 起运黄经非有限、缺福点所需的日/月/上升/定向/地点、本命时间/跨度/
/// 年长/层级非法或终点溢出时返回错误，带
/// `zodiacal releasing from chart longitude` 上下文。不实现 lot 自动
/// 枚举、其他同宫变体、解释文本、盘面或 LAP；不修改 `Chart`。
[[nodiscard]] std::expected<ZodiacalReleasingSet, std::string>
zodiacal_releasing_from_chart_longitude(
    const Chart& chart,
    double start_longitude_deg,
    double span_years,
    const ZodiacalReleasingOptions& options = {});

/// 希腊十年的起算主星推导规则。
enum class DecennialsStartRule : std::uint8_t {
    /// 宗派光体：昼生太阳、夜生月亮（默认）。
    SectLight,
    /// 另一光体：昼生月亮、夜生太阳。
    OtherLight,
    /// 上升度之后第一颗七古典行星（顺行黄经弧最小且严格大于 0）。
    PlanetAfterAscendant,
    /// 上升星座的七古典守护星；整宫首年小限（年龄 0）也取上升星座，
    /// 故等价于首年小限主星。
    AscendantRuler,
    /// 采用 `DecennialsOptions::first_ruler` 显式给出的主星；仅配合
    /// 该字段使用，结果中回显为有效规则。
    ExplicitFirstRuler,
    /// 宗派光体受克时改用另一光体：按 `DecennialsOptions::affliction`
    /// 判定宗派光体是否受克；受克时取另一光体，否则取宗派光体。
    /// 结果 `sect_light_afflicted` 回显判定。
    SectLightOrOtherIfAfflicted,
};

/// 希腊十年起算规则名称（“宗派光体”“另一光体”“上升之后行星”
/// “上升主星”“显式主星”）；未知枚举值为空。
[[nodiscard]] std::string_view decennials_start_rule_name(
    DecennialsStartRule rule) noexcept;

/// 希腊十年宗派光体受克判据（供 `SectLightOrOtherIfAfflicted` 使用）。
///
/// 受克为以下任一条件成立（可用布尔开关逐项关闭）：
/// 1. 与火星或土星成合（0°）、刑（90°）或冲（180°），最小黄经角距与
///    精确角之差不超过 `malefic_aspect_orb_deg`；
/// 2. 被火星与土星两侧夹持，两者与光体的黄经间距都不超过
///    `besieged_orb_deg`（沿用 `besiegements` 的黄经几何，不要求同星座）；
/// 3. 夜生宗派光体（月亮）与太阳的最小黄经角距不超过
///    `solar_beams_orb_deg`（对太阳不适用）。
/// 只读取七曜黄经；不读宫头、黄纬、速度、相位表、地点或外行星。
struct DecennialsAfflictionOptions {
    /// 是否检查与火星/土星的合/刑/冲。
    bool malefic_aspects = true;
    /// 上述相位的容许度（度），须有限、非负且小于 45。
    double malefic_aspect_orb_deg = 3.0;
    /// 是否检查火土夹持。
    bool besieged = true;
    /// 火土夹持的最大黄经间距（度），须有限、非负且小于 180。
    double besieged_orb_deg = 12.0;
    /// 是否检查月亮与太阳的光束下（含焦伤/日核）。
    bool solar_beams = true;
    /// 月亮与太阳的最大黄经角距（度），须有限、非负且小于 180。
    double solar_beams_orb_deg = 17.0;
};

/// 希腊十年子周期的细分方式。
enum class DecennialsSubdivision : std::uint8_t {
    /// 按小年比例细分（默认）：L3/L4 标称长度 = 父周期标称长度 × 小年/129。
    Proportional,
    /// 重复 129 天周期（L3/L4）：子周期标称长度 = 各曜小年的天数（太阳 19、
    /// 月亮 25、水星 20、金星 8、火星 15、木星 12、土星 30 天，合计
    /// 129 天），从父周期主星起按同一序列循环至父周期终点，末项截断。
    DayCycle,
    /// 重复 129 天周期（L2/L3/L4）：L1 仍为 129 个月；L2 起子周期标称
    /// 长度改为各曜小年的天数并循环至父周期终点，末项截断。
    DayCycleFromL2,
    /// 重复 129 天周期（L1/L2/L3/L4）：每个 L1 主周期改为 129 天；
    /// L2 起子周期标称长度改为各曜小年的天数并循环至父周期终点，末项
    /// 截断。
    DayCycleFromL1,
};

/// 细分方式名称（“按小年比例”“129 天周期”“129 天周期（自 L2）”
/// “129 天周期（自 L1）”）；未知枚举值为空。
[[nodiscard]] std::string_view decennials_subdivision_name(
    DecennialsSubdivision subdivision) noexcept;

/// 希腊十年（Decennials）选项。
///
/// `year_days` 为分配年天数，默认 360 天的古典口径；一月为
/// `year_days / 12`，因此默认一月 30 天、一主周期 129 月 = 3870 天。
/// `max_level` 支持 1..4：1 只返回 L1 主周期；2 追加 L2 子周期；
/// 3/4 再逐级递归追加 L3/L4 子周期。
struct DecennialsOptions {
    double year_days = 360.0;
    std::uint8_t max_level = 2;
    /// 显式起算主星；`std::nullopt`（默认）按 `start_rule` 推导。
    /// 给出时以该七古典行星为序列第一位，其余六曜仍按黄经从它起的
    /// 顺行弧升序排列；可用来表达副光体、上升主星或首年小限主星等
    /// 起算约定。非法枚举值返回错误。
    std::optional<ClassicalRuler> first_ruler;
    /// 起算主星推导规则；默认 `SectLight`。给出 `first_ruler` 时有效
    /// 规则为 `ExplicitFirstRuler`，此时 `start_rule` 须为默认
    /// `SectLight` 或 `ExplicitFirstRuler`，不得与 `OtherLight`/
    /// `PlanetAfterAscendant`/`AscendantRuler` 同时使用。
    /// `PlanetAfterAscendant` 与 `AscendantRuler` 需要有限
    /// `Chart::angles.ascendant_deg`；`PlanetAfterAscendant` 只取严格
    /// 位于上升度之后（顺行弧 > 0）的七古典行星，恰在上升度上的行星
    /// 不计入。`OtherLight` 只取另一光体（是否采用由调用方决定）；
    /// `SectLightOrOtherIfAfflicted` 按 `affliction` 判定宗派光体是否
    /// 受克后自动选择宗派光体或另一光体。非法枚举值返回错误。
    DecennialsStartRule start_rule = DecennialsStartRule::SectLight;
    /// `SectLightOrOtherIfAfflicted` 的受克判据；其他起算规则不用。
    /// 选项校验始终进行（非法容许度返回错误）。
    DecennialsAfflictionOptions affliction{};
    /// 细分方式；默认 `Proportional`（按小年比例，与既有行为一致）。
    /// `DayCycle` 为 L3/L4 的重复 129 天周期变体（L1/L2 不受影响）；
    /// `DayCycleFromL2` 从 L2 起使用日周期（L1 仍为 129 个月）；
    /// `DayCycleFromL1` 从 L1 起使用日周期（每个 L1 主周期为 129 天）。
    DecennialsSubdivision subdivision =
        DecennialsSubdivision::Proportional;
};

/// 一个希腊十年周期；`children` 是该主周期内的子周期。
struct DecennialsPeriod {
    std::uint8_t level = 1;
    ClassicalRuler ruler = ClassicalRuler::Sun;
    double start_jd_tdb = 0.0;
    double end_jd_tdb = 0.0;
    std::vector<DecennialsPeriod> children;
};

/// 希腊十年周期表；`periods` 为 L1 主周期，子周期保存在其 `children`。
struct DecennialsSet {
    double natal_jd_tdb = 0.0;
    double start_jd_tdb = 0.0;
    double end_jd_tdb = 0.0;
    double year_days = 360.0;
    std::uint8_t max_level = 2;
    bool day_chart = false;
    /// 实际起算主星：由 `DecennialsOptions::first_ruler` 显式给出，
    /// 或按 `start_rule` 推导。
    ClassicalRuler first_ruler = ClassicalRuler::Sun;
    /// 由本命七曜黄经从起算主星起按黄道顺序得到的固定序列。
    std::array<ClassicalRuler, 7> sequence{};
    std::vector<DecennialsPeriod> periods;
    /// 实际采用的起算规则；`first_ruler` 给出时为 `ExplicitFirstRuler`，
    /// 否则回显 `DecennialsOptions::start_rule`。
    DecennialsStartRule start_rule =
        DecennialsStartRule::SectLight;
    /// `SectLightOrOtherIfAfflicted` 时宗派光体是否受克；其他规则恒为
    /// false。
    bool sect_light_afflicted = false;
    /// 本次采用的细分方式。
    DecennialsSubdivision subdivision =
        DecennialsSubdivision::Proportional;
};

/// 由本命盘求希腊十年（Decennials）的 L1..L4 周期（按 `max_level`）。
///
/// 昼夜沿用 `part_of_fortune` 的太阳几何高度判定（高度 `> 0°` 为昼生）；
/// 默认昼生从太阳起、夜生从月亮起，也可由 `options.start_rule` 自动
/// 推导起算主星：`OtherLight` 取另一光体，`PlanetAfterAscendant` 取上升
/// 度之后第一颗七古典行星，`AscendantRuler` 取上升星座的古典守护星
/// （整宫首年小限主星），`SectLightOrOtherIfAfflicted` 按
/// `options.affliction` 判定宗派光体是否受克（与火星/土星的合/刑/冲、
/// 火土夹持或月亮与太阳的光束下）并在受克时改用另一光体；
/// `first_ruler` 仍可显式指定起算主星，此时有效规则为
/// `ExplicitFirstRuler`。`day_chart` 始终按太阳高度判定并回显。
/// 细分方式由 `options.subdivision` 选择：`Proportional`（默认，L3/L4
/// 按小年比例）或重复 129 天周期族——`DayCycle`（L3/L4 起）、
/// `DayCycleFromL2`（L2/L3/L4 起，L1 仍 129 个月）、`DayCycleFromL1`
/// （L1 起，每个 L1 为 129 天）；日周期层的子周期标称长度为各曜小年的
/// 天数 19/25/20/8/15/12/30 天，从父周期主星起循环到父周期终点，末项
/// 截断；L4 在其 L3 内同样按此规则再分。
/// 其余六曜按本命黄经从起算主星起的顺行黄道弧升序排列，绕白羊 0°
/// 继续；起算主星始终第一。若两颗不同行星黄经完全相等而无法确定顺序，
/// 则返回错误，不私设规则。七曜为日、月、水、金、火、木、土，不取外行星。
///
/// 每个 L1 主周期固定为 129 个月（10 年 9 个月；`DayCycleFromL1` 时为
/// 129 天），七主周期共 903 个月；
/// 七颗行星按上述序列轮流主事，超过一整轮后重复。每个主周期从该主星起
/// 按同一序列分配七个 L2 子周期，长度依次为各曜小年对应的月数：太阳 19、
/// 月亮 25、水星 20、金星 8、火星 15、木星 12、土星 30，合计 129 个月。
/// `max_level >= 3` 时，每个 L2 内从该 L2 主星起按同一序列轮转，把 L2
/// 的标称长度按各曜小年/129 的比例分给七个 L3 子周期（七份之和等于 L2
/// 标称长度）；L4 在 L3 内按同样比例再分。实际子周期截断到父周期与分析
/// 终点中较早者。`span_years` 为分析跨度，`end = natal + span_years × year_days`。
///
/// 只读取本命时刻、七曜黄经、地点与地球定向以判定昼夜；按规则需要时
/// 读取 `Chart::angles.ascendant_deg`，不需要宫头或相位；不调用星历、
/// 不修改 `Chart`，不写入相位/盘项，不接入 LAP 或界面。起算主星可由
/// `first_ruler` 显式给出，或按 `start_rule` 推导为宗派光体、另一光体、
/// 上升之后行星、上升主星或受克时改用另一光体；不实现其他主星序列、
/// 超出上述三种日周期范围的变体、月制变体、
/// 其他小年表、解释文本或农历/民用历月换算。相邻周期左闭右开；时间/
/// 黄经/跨度/年长非有限、跨度或年长非正、`max_level` 不在 1..4、
/// `first_ruler` 不是七古典主星、`start_rule` 非法或与 `first_ruler`
/// 冲突、`PlanetAfterAscendant` 没有严格在上升度之后的行星、
/// 需要上升度而 `Chart::angles.ascendant_deg` 非有限、受克容许度非法、
/// 细分方式非法、终点溢出、七曜缺失或黄经未定、昼夜判定所需数据无效时
/// 返回错误。
[[nodiscard]] std::expected<DecennialsSet, std::string>
decennials(const Chart& chart,
           double span_years,
           const DecennialsOptions& options = {});

/// 映点（antiscion）与对映点（contra-antiscion）的类别。
enum class AntiscionKind : std::uint8_t {
    Antiscion,
    ContraAntiscion,
};

/// 一个通用锚点及其映点、对映点。
///
/// `longitude_deg` 与 `zodiac` 是归一化后的源黄经与星座；两个映点同样
/// 给出归一化黄经、星座及按本命宫头判定的落宫。映点以 0° Cancer 与
/// 0° Capricorn 的至点轴为镜像，对映点为其 180° 对点。
struct AntiscionPosition {
    ChartPoint point = ChartPoint::Sun;
    double longitude_deg = 0.0;
    ZodiacPosition zodiac{};
    double antiscion_longitude_deg = 0.0;
    double contra_antiscion_longitude_deg = 0.0;
    ZodiacPosition antiscion_zodiac{};
    ZodiacPosition contra_antiscion_zodiac{};
    std::uint8_t antiscion_house = 1;
    std::uint8_t contra_antiscion_house = 1;
};

/// 十二锚点的映点与对映点，顺序为十曜（日、月、水、金、火、木、土、
/// 天、海、冥）、上升、中天。
struct AntiscionSet {
    std::array<AntiscionPosition, kChartPointCount> positions{};
};

/// 由黄经求映点；输入须有限，结果归一到 [0, 360)。
[[nodiscard]] std::expected<double, std::string>
antiscion_longitude_deg(double longitude_deg);

/// 由黄经求对映点（映点的 180° 对点）；输入须有限，结果归一到 [0, 360)。
[[nodiscard]] std::expected<double, std::string>
contra_antiscion_longitude_deg(double longitude_deg);

/// 求十曜、上升、中天的映点与对映点。
///
/// 需要十曜与上升/中天黄经有限，十二宫头有限且覆盖全部映点。每点返回
/// 源黄经/星座、映点与对映点的黄经/星座/落宫。本函数不调用星历、不修改
/// `Chart`，不写入相位、盘种或界面，也不计算接触。
[[nodiscard]] std::expected<AntiscionSet, std::string>
antiscion_positions(const Chart& chart);

/// 映点接触选项；`orb_deg` 须为非负有限值，默认 1° 是本项目入口默认值，
/// 不是传统中固定的统一容许度。
struct AntiscionContactOptions {
    double orb_deg = 1.0;
};

/// 一条“第二锚点接近第一锚点的映点或对映点”的直接接触。
///
/// `first` 与 `second` 按枚举顺序排列并排除同一锚点；接触关系是对称的。
/// `reflected_longitude_deg` 为第一锚点的映点（或对映点）黄经，
/// `orb_deg` 为第二锚点到该反射点的圆周角距离。只判断直接合到反射点，
/// 不判断对反射点的六合/刑/拱/冲相位，也不检查宫头。
struct AntiscionContact {
    ChartPoint first = ChartPoint::Sun;
    ChartPoint second = ChartPoint::Moon;
    AntiscionKind kind = AntiscionKind::Antiscion;
    double reflected_longitude_deg = 0.0;
    double orb_deg = 0.0;
};

/// 映点直接接触表；`contacts` 按 first/second 顺序与接触类别排列。
struct AntiscionContactSet {
    double allowed_orb_deg = 1.0;
    std::vector<AntiscionContact> contacts;
};

/// 求十曜、上升、中天的映点直接接触。
///
/// 对每一对锚点（first < second）检查 second 是否在 first 的映点或对映点
/// 的容许度内；由于映点映射是对合，反向检查等价。只需十曜与上升/中天
/// 黄经有限，不要求宫头。选项非法、缺星曜或黄经非有限时返回错误。
[[nodiscard]] std::expected<AntiscionContactSet, std::string>
antiscion_contacts(const Chart& chart,
                   const AntiscionContactOptions& options = {});

/// 一个宫头的映点与对映点。
///
/// `house` 为 1..12；`longitude_deg` 与 `zodiac` 是归一化后的源宫头黄经
/// 与星座；两个映点同样给出归一化黄经、星座及按本命宫头判定的落宫。
/// 映点以 0° Cancer 与 0° Capricorn 的至点轴为镜像，对映点为其 180° 对点。
struct HouseCuspAntiscion {
    std::uint8_t house = 1;
    double longitude_deg = 0.0;
    ZodiacPosition zodiac{};
    double antiscion_longitude_deg = 0.0;
    double contra_antiscion_longitude_deg = 0.0;
    ZodiacPosition antiscion_zodiac{};
    ZodiacPosition contra_antiscion_zodiac{};
    std::uint8_t antiscion_house = 1;
    std::uint8_t contra_antiscion_house = 1;
};

/// 十二宫头的映点与对映点，`positions[i]` 对应第 i+1 宫头。
struct HouseCuspAntiscionSet {
    std::array<HouseCuspAntiscion, kHouseCount> positions{};
};

/// 求十二宫头的映点与对映点。
///
/// 宫头取 `Chart::houses.cusp_longitudes_deg[0..11]`（第一宫到第十二宫），
/// 映点/对映点映射与 `antiscion_positions` 相同；每宫头返回源黄经/星座、
/// 映点与对映点的黄经/星座/落宫（按本命宫头判定）。需要十二宫头有限且
/// 覆盖全部映点与对映点（`house_of_longitude` 不报未覆盖）；不调用星历、
/// 不修改 `Chart`，不写入相位、盘种或界面，也不计算接触。
[[nodiscard]] std::expected<HouseCuspAntiscionSet, std::string>
house_cusp_antiscia(const Chart& chart);

/// 映点/对映点相位选项；默认沿用 `AspectOrbs` 的主相位容许度。
struct AntiscionAspectOptions {
    AspectOrbs aspect_orbs{};
};

/// 一条锚点对反射点的相位。
///
/// `first` 是其映点/对映点被检查的锚点，`second` 是与之成相的另一锚点
/// （`first != second`）；`reflected_longitude_deg` 为 `first` 的映点或
/// 对映点黄经，`aspect` 为所有已启用相位中 `|角距 − 精确相位角|` 最小
/// 者，`exact_angle_deg`/`separation_deg`/`orb_deg` 分别对应其精确
/// 相位角、实际角距与偏差。每一 (first, second, kind) 至多返回一条；
/// 不判断与反射点的直接接触（另由 `antiscion_contacts` 提供）。
struct AntiscionAspect {
    ChartPoint first = ChartPoint::Sun;
    ChartPoint second = ChartPoint::Moon;
    AntiscionKind kind = AntiscionKind::Antiscion;
    AspectKind aspect = AspectKind::Conjunction;
    double reflected_longitude_deg = 0.0;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 映点/对映点相位结果；`aspects` 按 first、再按 second、再按
/// `AntiscionKind` 枚举序排列。
struct AntiscionAspectSet {
    AspectOrbs aspect_orbs{};
    std::vector<AntiscionAspect> aspects;
};

/// 求十曜、上升、中天对彼此映点/对映点的相位。
///
/// 对每个有序锚点对 `(first, second)`（`first != second`）、两种
/// `AntiscionKind`，取 `second` 与 `first` 的映点/对映点之间所有已启用
/// 相位中 `|角距 − 精确相位角|` 最小且不超过对应 `AspectOrbs` 容许度的
/// 一条；同差按 `AspectKind` 顺序取前者。`AspectOrbs` 的默认五项主相位
/// 始终启用，次相位仅在显式赋非负值时参与。只读取十曜与上升/中天黄经，
/// 不要求宫头；结果不含直接接触（见 `antiscion_contacts`），不判断
/// 宫头映点相位、宫头或其他相位或入相/出相。选项非法、缺锚点或黄经
/// 非有限时返回错误。
[[nodiscard]] std::expected<AntiscionAspectSet, std::string>
antiscion_aspects(const Chart& chart,
                  const AntiscionAspectOptions& options = {});

/// 宫头映点/对映点相位选项；默认沿用 `AspectOrbs` 的主相位容许度。
struct HouseCuspAntiscionAspectOptions {
    AspectOrbs aspect_orbs{};
};

/// 一条本命锚点对宫头映点/对映点的相位。
///
/// `house` 为 1..12（`point` 成相的是该宫头的映点或对映点）；`point`
/// 为本命十曜、上升或中天；`kind` 为映点/对映点；`aspect` 为已启用相位中
/// `|角距 − 精确相位角|` 最小者；`reflected_longitude_deg` 为该宫头
/// 映点/对映点黄经，`exact_angle_deg`/`separation_deg`/`orb_deg` 分别为
/// 精确相位角、实际角距与偏差。每一 (house, point, kind) 至多一条。
struct HouseCuspAntiscionAspect {
    std::uint8_t house = 1;
    ChartPoint point = ChartPoint::Sun;
    AntiscionKind kind = AntiscionKind::Antiscion;
    AspectKind aspect = AspectKind::Conjunction;
    double reflected_longitude_deg = 0.0;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 宫头映点/对映点相位结果；`aspects` 按 house、point、
/// `AntiscionKind` 枚举序排列。
struct HouseCuspAntiscionAspectSet {
    AspectOrbs aspect_orbs{};
    std::vector<HouseCuspAntiscionAspect> aspects;
};

/// 求本命锚点对十二宫头映点/对映点的相位。
///
/// 对每个宫头（1..12）、每个本命锚点（十曜、上升、中天）与两种
/// `AntiscionKind`：由宫头黄经求映点/对映点，再以 `AspectOrbs` 取锚点与
/// 反射点之间所有已启用相位中 `|角距 − 精确相位角|` 最小者；同差按
/// `AspectKind` 顺序；仅当偏差不超过对应容许度时加入；每 (house, point,
/// kind) 至多一条。默认五项主相位，次相位显式赋非负值后参与。需要十二
/// 宫头与十二锚点黄经有限；不调用星历、不修改 `Chart`；不判断宫头映点
/// 之间的相位、宫头与锚点直接相位或入相/出相。
[[nodiscard]] std::expected<HouseCuspAntiscionAspectSet, std::string>
house_cusp_antiscion_aspects(
    const Chart& chart,
    const HouseCuspAntiscionAspectOptions& options = {});

/// 一个通用锚点的赤道赤纬；`longitude_deg` 归一到 [0, 360)。
struct DeclinationPosition {
    ChartPoint point = ChartPoint::Sun;
    double longitude_deg = 0.0;
    double latitude_deg = 0.0;
    double declination_deg = 0.0;
};

/// 十二锚点的赤纬，顺序同 `AntiscionSet`；上升与中天按黄纬 0° 计算。
struct DeclinationSet {
    std::array<DeclinationPosition, kChartPointCount> positions{};
};

/// 由黄经、黄纬与真黄赤交角求赤道赤纬（度）；黄纬须在 [-90, 90]，
/// 真黄赤交角须在 (0, 90) 度，输入均须有限。
[[nodiscard]] std::expected<double, std::string>
declination_deg(double longitude_deg, double latitude_deg,
                double true_obliquity_deg);

/// 求十曜、上升、中天的赤纬。
///
/// 十曜须同时有有限黄经与黄纬；上升/中天使用黄经且黄纬取 0°；真黄赤交角
/// 须有限且位于 (0, 90) 度。不需要宫头、GAST 或地点。本函数不调用星历、
/// 不修改 `Chart`，也不写入相位或界面。
[[nodiscard]] std::expected<DeclinationSet, std::string>
declination_positions(const Chart& chart);

/// 赤纬平行（同赤纬）与反平行（相反赤纬）的类别。
enum class DeclinationAspectKind : std::uint8_t {
    Parallel,
    Contraparallel,
};

/// 赤纬平行/反平行的容许度选项；默认 1.2°（1°12′）是本项目入口默认值，
/// 可由调用方覆盖。`orb_deg` 须为非负有限值。
struct DeclinationAspectOptions {
    double orb_deg = 1.2;
};

/// 一条赤纬平行或反平行相位。
///
/// `orb_deg` 是相对精确平行/反平行的偏差：平行取 |d1-d2|，反平行取
/// |d1+d2|。只有赤纬同号（含任一为 0）才判平行；严格异号才判反平行，
/// 因此每一对锚点最多返回一条。
struct DeclinationAspect {
    ChartPoint first = ChartPoint::Sun;
    ChartPoint second = ChartPoint::Moon;
    DeclinationAspectKind kind =
        DeclinationAspectKind::Parallel;
    double first_declination_deg = 0.0;
    double second_declination_deg = 0.0;
    double orb_deg = 0.0;
};

/// 赤纬平行/反平行结果表；`aspects` 按锚点对顺序排列。
struct DeclinationAspectSet {
    double allowed_orb_deg = 1.2;
    std::vector<DeclinationAspect> aspects;
};

/// 求十曜、上升、中天之间的赤纬平行与反平行。
///
/// 仅检查每对锚点（first < second），不返回锚点自身；`orb_deg` 超出容许度
/// 的接触被排除。需要十曜黄经与黄纬、上升/中天与真黄赤交角有效；不要求
/// 宫头、GAST 或地点。
[[nodiscard]] std::expected<DeclinationAspectSet, std::string>
declination_aspects(const Chart& chart,
                    const DeclinationAspectOptions& options = {});

/// 一个宫头的黄经与赤纬；`declination_deg` 由黄经、黄纬 0° 与
/// 真黄赤交角求。
struct HouseCuspDeclination {
    std::uint8_t house = 1;
    double longitude_deg = 0.0;
    double declination_deg = 0.0;
};

/// 十二宫头赤纬；`positions` 按 1..12 宫顺序。
struct HouseCuspDeclinationSet {
    std::array<HouseCuspDeclination, kHouseCount> positions{};
};

/// 求十二宫头的赤纬。
///
/// 宫头黄纬按 0° 计算，黄经归一到 [0, 360)，用 `Chart::orientation` 的
/// 真黄赤交角代入 `declination_deg`；需要十二宫头黄经有限且真黄赤交角
/// 在 (0, 90) 度；不要求锚点、GAST 或地点。
[[nodiscard]] std::expected<HouseCuspDeclinationSet, std::string>
house_cusp_declinations(const Chart& chart);

/// 宫头赤纬相位选项；`orb_deg` 为平行/反平行偏差容许度，默认 1.2°。
struct HouseCuspDeclinationAspectOptions {
    double orb_deg = 1.2;
};

/// 一条宫头与十曜、上升或中天的赤纬平行/反平行。
///
/// `orb_deg` 是相对精确关系的偏差：平行取 |宫头 − 锚点|，反平行取
/// |宫头 + 锚点|；同号（含任一为 0）判平行，严格异号判反平行，
/// 每一 (house, point) 至多一条。
struct HouseCuspDeclinationAspect {
    std::uint8_t house = 1;
    ChartPoint point = ChartPoint::Sun;
    DeclinationAspectKind kind =
        DeclinationAspectKind::Parallel;
    double cusp_declination_deg = 0.0;
    double point_declination_deg = 0.0;
    double orb_deg = 0.0;
};

/// 宫头赤纬相位结果；`aspects` 按 house、point 枚举序排列。
struct HouseCuspDeclinationAspectSet {
    double allowed_orb_deg = 1.2;
    std::vector<HouseCuspDeclinationAspect> aspects;
};

/// 求十二宫头与十曜、上升、中天的赤纬平行与反平行。
///
/// 对每个宫头（1..12）与每个锚点，按赤纬同号/异号判定平行或反平行并
/// 计算偏差，仅保留不超过 `orb_deg` 的项；`orb_deg` 须有限且非负，
/// 宫头黄经、真黄赤交角与十二锚点坐标须有效；不要求 GAST 或地点。
[[nodiscard]] std::expected<HouseCuspDeclinationAspectSet, std::string>
house_cusp_declination_aspects(
    const Chart& chart,
    const HouseCuspDeclinationAspectOptions& options = {});

/// 映点类别名称：映点、对映点；未知枚举值为空。
[[nodiscard]] std::string_view
antiscion_kind_name(AntiscionKind kind) noexcept;

/// 赤纬相位类别名称：平行、反平行；未知枚举值为空。
[[nodiscard]] std::string_view
declination_aspect_kind_name(DeclinationAspectKind kind) noexcept;

/// 流年叠盘的显式选项。默认使用与本命盘相同的五项主要相位容许度；
/// 调用方可按流年口径显式覆盖。
struct TransitOptions {
    AspectOrbs aspect_orbs{};
};

/// 流年星体：某一流年时刻的视地心位置、速度与落入的本命宫位。
struct TransitBodyPosition {
    Body body = Body::Sun;
    EclipticPosition ecliptic{};
    ZodiacPosition zodiac{};
    double longitude_speed_deg_per_day = 0.0;
    bool retrograde = false;
    /// 相对于本命宫头的位置，1..12；不是流年时刻自身的宫位。
    std::uint8_t natal_house = 1;
};

/// 一条流年→本命相位（默认主要五项，次相位需显式启用）；`transit_body` 是流年星体，
/// `natal_body` 是本命星体。
struct TransitAspect {
    Body transit_body = Body::Sun;
    Body natal_body = Body::Sun;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 流年叠盘结果：流年十曜按 `kBodyOrder` 排列，`aspects` 只含
/// 流年十曜对本命十曜的相位，不含流年星体之间的相位。
struct TransitChart {
    double jd_tdb = 0.0;
    std::array<TransitBodyPosition, kBodyCount> bodies{};
    std::vector<TransitAspect> aspects;
};

/// 在本命盘上叠加 `transit_jd_tdb` 时刻的流年十曜与流年→本命相位。
///
/// 本命盘提供本命黄经与宫位；流年星体按同一 provider 在流年 TDB 求视地心
/// 黄经与速度，其宫位按本命宫头计算。流年时刻自身的上升/中天与宫位、
/// 流年星体之间的相位、相位搜索表均不在本函数范围。`natal` 须为有效盘；
/// 本命黄经或宫头不完整时返回错误。
[[nodiscard]] std::expected<TransitChart, std::string>
build_transit_chart(const EphemerisProvider& provider, const Chart& natal,
                    double transit_jd_tdb,
                    const TransitOptions& options = {});

/// 流年相位范围搜索选项。
///
/// `step_days` 是采样步长（默认 0.5 天，须为正且不超过 1.0 天；更小步长
/// 更可靠地捕捉逆行回摆）。`max_events` 限制返回事件数（默认 1024），
/// 超过时返回错误。`aspect_orbs` 只用于选择启用哪些相位：主相位始终
/// 启用，次相位默认空（不参与搜索）；搜索仍是精确相位搜索，不按
/// 容许度截断事件。
struct TransitSearchOptions {
    double step_days = 0.5;
    std::size_t max_events = 1024;
    AspectOrbs aspect_orbs{};
};

/// 一次流年→本命精确相位事件；`jd_tdb` 是相位精确成立的 TDB 时刻。
struct TransitAspectEvent {
    double jd_tdb = 0.0;
    Body transit_body = Body::Sun;
    Body natal_body = Body::Sun;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double transit_longitude_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 在 `[start_jd_tdb, end_jd_tdb]` 内查找单个流年星体对本命十曜的精确
/// 相位时刻。
///
/// 默认只搜索五项主要相位；`aspect_orbs` 中赋了非负值的次相位也会加入。
/// 对本命十曜的每颗星与每个已启用相位分别搜索目标黄经：0°、180° 各一个
/// 目标，其余角度各两个带符号目标；不按容许度截断，事件在精确命中时刻
/// 返回（`orb_deg` 为根求解后的残差）。只支持 `kBodyOrder` 中十曜为
/// 流年体；流年星体自身宫位/角度、流年星体之间的相位和日期以外的筛选
/// 不在本函数范围。时间或本命黄经非有限、日期倒置、选项或容许度非法
/// （含步长超过 1.0 天）、provider 失败或事件数超过 `max_events` 时返回错误。
[[nodiscard]] std::expected<std::vector<TransitAspectEvent>, std::string>
find_transit_aspects(const EphemerisProvider& provider, const Chart& natal,
                     Body transit_body, double start_jd_tdb,
                     double end_jd_tdb,
                     const TransitSearchOptions& options = {});

/// 一次流年→本命角度精确相位事件；`jd_tdb` 是相位精确成立的 TDB 时刻，
/// `angle` 只取 `ChartPoint::Ascendant` 或 `ChartPoint::Midheaven`。
struct TransitAngleAspectEvent {
    double jd_tdb = 0.0;
    Body transit_body = Body::Sun;
    ChartPoint angle = ChartPoint::Ascendant;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double transit_longitude_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 在 `[start_jd_tdb, end_jd_tdb]` 内查找单个流年星体对本命上升或中天的
/// 精确相位时刻。
///
/// 与 `find_transit_aspects` 使用相同的 `TransitSearchOptions`（步长
/// `step_days` 须为正且不超过 1.0 天、`max_events` 须为正、`aspect_orbs`
/// 默认五主相位，次相位字段显式启用）与根搜索算法；目标为本命
/// `chart.angles.ascendant_deg` 与 `midheaven_deg` 的固定黄经。只支持
/// `kBodyOrder` 中十曜为流年体；不含十二宫头其余宫头、流年星体自身
/// 角度/宫位、流年星体之间的相位或日期以外的筛选。范围/TDB/选项非法、
/// 上升或中天黄经非有限、provider 失败或事件数超过 `max_events` 时返回
/// 错误（带 `transit angle search` 上下文）。
[[nodiscard]] std::expected<std::vector<TransitAngleAspectEvent>, std::string>
find_transit_angle_aspects(const EphemerisProvider& provider,
                           const Chart& natal, Body transit_body,
                           double start_jd_tdb, double end_jd_tdb,
                           const TransitSearchOptions& options = {});

/// 一次流年→本命十二宫头的精确相位事件；`house` 为自第 1 宫起的宫头号
/// （1..12）。
struct TransitHouseCuspAspectEvent {
    double jd_tdb = 0.0;
    Body transit_body = Body::Sun;
    std::uint8_t house = 1;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double transit_longitude_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 在 `[start_jd_tdb, end_jd_tdb]` 内查找单个流年星体对本命十二宫头的
/// 精确相位时刻。
///
/// 与 `find_transit_angle_aspects` 使用相同的 `TransitSearchOptions`
/// （步长须为正且不超过 1.0 天、`max_events` 须为正、`aspect_orbs` 默认
/// 五主相位、次相位字段显式启用）与根搜索；目标为本命
/// `chart.houses.cusp_longitudes_deg[0..11]`（第 1..12 宫头）的固定黄经，
/// 事件按 `jd_tdb`→`house`→`kind` 排序，同一 `house`/`kind` 在 `1e-5`
/// 天内去重；只支持 `kBodyOrder` 十曜为流年体；十二宫头黄经须有限；
/// 错误带 `transit house cusp search` 上下文。不含 `Chart::angles` 的
/// 上升/中天、本命十曜、流年自身角度/宫位、流年星体之间的相位或按
/// 容许度筛选。
[[nodiscard]] std::expected<std::vector<TransitHouseCuspAspectEvent>, std::string>
find_transit_house_cusp_aspects(const EphemerisProvider& provider,
                                const Chart& natal, Body transit_body,
                                double start_jd_tdb, double end_jd_tdb,
                                const TransitSearchOptions& options = {});

/// 一次流年星体之间的精确相位事件；`first_body` 与 `second_body` 为
/// 两颗不同的 `kBodyOrder` 十曜。
struct TransitPairAspectEvent {
    double jd_tdb = 0.0;
    Body first_body = Body::Sun;
    Body second_body = Body::Moon;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double first_longitude_deg = 0.0;
    double second_longitude_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 在 `[start_jd_tdb, end_jd_tdb]` 内查找两颗流年星体之间的精确相位时刻。
///
/// 与 `find_transit_aspects` 共用 `TransitSearchOptions`（步长须为正且
/// 不超过 1.0 天、`max_events` 须为正、`aspect_orbs` 默认五主相位、次相位
/// 字段显式启用）与根搜索；对 `first_body - second_body` 的相对黄经按
/// 已启用相位生成目标：0°/180° 各一个目标，其余角度各两个带符号目标；
/// 不按容许度截断，`orb_deg` 为根求解残差。两颗星都只支持 `kBodyOrder`
/// 十曜且须不同；事件按 `jd_tdb`→`kind` 排序，同一 `kind` 在 `1e-5` 天内
/// 去重，逆行回摆多次过境分别列出。时间或选项非法、两颗星不受支持或
/// 相同、provider 失败、相对黄经单步达到 180° 或事件数超过 `max_events`
/// 时返回带 `transit pair search` 上下文的错误。不读取本命盘、`Chart`、
/// 角度或宫头；不含对本命星体/角点/宫头的相位、流年自身宫位、按容许度
/// 筛选、应用视图或 LAP。
[[nodiscard]] std::expected<std::vector<TransitPairAspectEvent>, std::string>
find_transit_pair_aspects(const EphemerisProvider& provider,
                          Body first_body, Body second_body,
                          double start_jd_tdb, double end_jd_tdb,
                          const TransitSearchOptions& options = {});

/// 关系盘的显式选项；默认沿用本命盘的五项主要相位容许度，调用方可按
/// 关系盘口径显式覆盖。
struct RelationshipOptions {
    AspectOrbs aspect_orbs{};
};

/// 关系盘中的一方星曜：保留该方本命位置与速度，并记录它落入对方
/// 本命宫位的宫位号。
struct RelationshipBodyPosition {
    Body body = Body::Sun;
    EclipticPosition ecliptic{};
    ZodiacPosition zodiac{};
    double longitude_speed_deg_per_day = 0.0;
    bool retrograde = false;
    /// 落入对方本命宫头的宫位，1..12；不是该方自身的本命宫位。
    std::uint8_t other_house = 1;
};

/// 一条 base → partner 的跨盘相位；默认主要五项，次相位可经 `AspectOrbs`
/// 启用。
struct RelationshipAspect {
    Body base_body = Body::Sun;
    Body partner_body = Body::Sun;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 关系盘结果：双方十曜按 `kBodyOrder` 排列，`aspects` 只含 base 十曜
/// 对 partner 十曜的跨盘相位（每条跨盘星体组合只列一次，不重复反向）。
struct RelationshipChart {
    std::array<RelationshipBodyPosition, kBodyCount> base_bodies{};
    std::array<RelationshipBodyPosition, kBodyCount> partner_bodies{};
    std::vector<RelationshipAspect> aspects;
};

/// 由两张已建西洋本命盘构建关系盘（合盘）领域结果。
///
/// base 十曜落入 partner 本命宫头、partner 十曜落入 base 本命宫头；
/// 跨盘相位按 base 十曜（外层）→ partner 十曜（内层）的 `kBodyOrder`
/// 顺序计算，并沿用 `AspectOrbs` 选误差最小的相位。函数不调用星历、
/// 不重算双方本命盘，也不含各自盘内相位、组合中点盘或比较并排盘；
/// 任意一方黄经或宫头非有限、宫头不完整或选项非法时返回错误。
[[nodiscard]] std::expected<RelationshipChart, std::string>
build_relationship_chart(const Chart& base, const Chart& partner,
                         const RelationshipOptions& options = {});

/// 组合盘由参考地点重算宫头的输入。
///
/// 参考地点只用纬度参与宫头计算；经度必须为有限值但不影响宫头。真黄赤
/// 交角取第二盘（`partner`）的 `orientation.true_obliquity_deg`，与 Java 版
/// 在第二盘时刻上按参考地点重算宫头的语义一致。
struct CompositeReferencePlace {
    GeoLocation location{};
    HouseSystem house_system = HouseSystem::Placidus;
};

/// 组合中点盘的显式选项；默认沿用本命盘的五项主要相位容许度与中点宫头法。
struct CompositeOptions {
    AspectOrbs aspect_orbs{};
    /// 有值时使用参考地点宫头法：以两盘第十宫宫头的较短弧中点为合成中天，
    /// 反推地方恒星时，再按参考地点纬度、所给宫制与第二盘真黄赤交角重新
    /// 计算十二宫头；空值保持中点宫头法。
    std::optional<CompositeReferencePlace> reference_place;
};

/// 组合中点盘中的星曜：黄经为双方对应黄经的较短弧中点，速度不参与
/// 合成。
struct CompositeBodyPosition {
    Body body = Body::Sun;
    /// 合成后的视黄经，[0,360)。
    double longitude_deg = 0.0;
    ZodiacPosition zodiac{};
    /// 按合成宫头判定的宫位，1..12。
    std::uint8_t house = 1;
};

/// 组合中点盘结果：星曜按 `kBodyOrder` 排列，宫头按 1..12 宫排列；
/// `aspects` 为合成盘内部的全部已启用相位（默认主要五项）。中点宫头法下 `angles` 的上升/
/// 中天取合成第一宫与第十宫宫头；参考地点宫头法下 `angles` 为参考地点上
/// 由合成中天反推的实际上升与中天（Placidus 与第 1/10 宫头一致，整宫制
/// 的第一宫宫头仍取上升所在星座起点）。
struct CompositeChart {
    std::array<CompositeBodyPosition, kBodyCount> bodies{};
    HouseCusps houses{};
    Angles angles{};
    std::vector<Aspect> aspects;
};

/// 由两张已建西洋本命盘构建组合中点盘（composite midpoint chart）。
///
/// 星曜黄经取两盘对应黄经的较短弧中点（两黄经角距恰为 180° 时取归一化
/// 算术平均）。默认宫头法（`options.reference_place` 为空）逐宫取较短弧
/// 中点：先把两张盘的十二宫头各自按宫序解缠成递增序列，再逐宫取平均，
/// 并用两盘中天的较短弧中点决定是否把整个宫头序列平移 180°，保证宫头仍
/// 按 1..12 宫顺序覆盖黄道。参考地点宫头法（`options.reference_place` 有值）
/// 以两盘第十宫宫头的较短弧中点为合成中天，反推地方恒星时，再按参考地点
/// 纬度、所给宫制与该盘真黄赤交角调用 `house_cusps` 重新计算十二宫头；
/// 合成星曜的宫位始终由最终合成宫头判定，合成盘内部相位按本命盘同一
/// 规则计算。
///
/// 本函数不调用星历、不修改双方盘；不计算合成星曜速度/逆行、双方盘各自
/// 的相位、跨盘相位或日期搜索。输入黄经或宫头非有限、宫头不完整/顺序
/// 不合法、容许度非法、参考地点纬度/经度或真黄赤交角非法、参考地点宫制
/// 未知或在该纬度不可用时返回错误。
[[nodiscard]] std::expected<CompositeChart, std::string>
build_composite_chart(const Chart& base, const Chart& partner,
                      const CompositeOptions& options = {});

/// 次限推运时间键选项。默认每个回归年推进 1 天（1 天 = 1 回归年）。
struct SecondaryProgressionOptions {
    double days_per_year = 1.0;
    double year_days = 365.2422;
    /// 为 true 时允许目标早于本命（逆向次限推运）；默认 false 保持拒绝。
    bool allow_converse = false;
};

/// 次限推运时间映射结果。
struct SecondaryProgressionMoment {
    double natal_jd_tdb = 0.0;
    double target_jd_tdb = 0.0;
    double progressed_jd_tdb = 0.0;
    /// target 相对 natal 的回归年数。
    double age_years = 0.0;
};

/// 把目标时刻映射为次限推运的星历时刻。
///
/// 以 TDB 天为单位：`age_years = (target - natal) / year_days`，
/// `progressed = natal + age_years * days_per_year`。本函数只做时间键映射，
/// 不生成星盘；调用方需显式把推进 TDB 换算为 UT1/TT，并以本命地点与
/// 宫制构造 `ChartRequest`。输入非有限或选项非正/非有限时返回错误；
/// 目标早于本命时，`allow_converse=false`（默认）返回错误，
/// `allow_converse=true` 时得到负年龄与早于本命的推进 TDB（逆向次限推运）。
/// 不处理主限或太阳弧。
[[nodiscard]] std::expected<SecondaryProgressionMoment, std::string>
secondary_progression_moment(
    double natal_jd_tdb, double target_jd_tdb,
    const SecondaryProgressionOptions& options = {});

/// 三限推运时间键选项（T I，“一天代表一月”）。
///
/// 默认每个回归月（`month_days = 27.321582` TDB 天）推进
/// `days_per_month = 1.0` 个星历日，对应公开资料的 Tertiary I 约定，
/// 并与次限默认采用回归年（365.2422 天）的取向一致。可用
/// `month_days` 显式改为恒星月 27.321661、朔望月 29.530588 或自定义月长；
/// 若需要“1 恒星日 = 1 恒星月”的恒星日键，可将 `days_per_month` 设为
/// 0.99726966 并配合恒星月。`allow_converse` 为 true 时允许目标早于本命
/// （逆向三限）。T II（1 个月 = 1 年）与 minor/quaternary 推运不使用本
/// 结构；本函数以 TDB 天为单位，不把民用日期、时区或 DST 纳入。
struct TertiaryProgressionOptions {
    double days_per_month = 1.0;
    double month_days = 27.321582;
    bool allow_converse = false;
};

/// 三限推运时间映射结果。
struct TertiaryProgressionMoment {
    double natal_jd_tdb = 0.0;
    double target_jd_tdb = 0.0;
    double progressed_jd_tdb = 0.0;
    /// target 相对 natal 的 T I 月数；逆向三限为负。
    double age_months = 0.0;
};

/// 把目标时刻映射为三限推运（T I）的星历时刻。
///
/// 以 TDB 天为单位：`age_months = (target - natal) / month_days`，
/// `progressed = natal + age_months * days_per_month`。只做时间键映射，
/// 不生成星盘、角度、宫位、相位或解释文本；调用方需显式把推进 TDB
/// 换算为 UT1/TT，并以本命地点与宫制构造 `ChartRequest`。输入非有限、
/// `days_per_month`/`month_days` 非正或非有限、目标早于本命且未允许
/// 逆向、结果非有限时返回错误。不处理 T II/minor 推运、次限、太阳弧、
/// 主限或盘面显示。
[[nodiscard]] std::expected<TertiaryProgressionMoment, std::string>
tertiary_progression_moment(
    double natal_jd_tdb, double target_jd_tdb,
    const TertiaryProgressionOptions& options = {});

/// T II（minor/quaternary）推运时间键选项（“一月代表一年”）。
///
/// 默认 `month_days = 29.530588`（朔望月）TDB 天、`year_days = 365.2422`
/// （回归年）TDB 天，对应 T II 常见公开口径：出生后一个太阴月象征生命
/// 一年。某些资料使用恒星月 27.321582/27.321661 天或恒星年，可用显式
/// 选项覆盖；本结构只控制时间键，不假设唯一月长。`allow_converse` 为
/// true 时允许目标早于本命（逆向推运）。本函数以 TDB 天为单位，不把
/// 民用日期、时区或 DST 纳入。
struct TertiaryIIProgressionOptions {
    double month_days = 29.530588;
    double year_days = 365.2422;
    bool allow_converse = false;
};

/// T II（minor/quaternary）推运时间映射结果。
struct TertiaryIIProgressionMoment {
    double natal_jd_tdb = 0.0;
    double target_jd_tdb = 0.0;
    double progressed_jd_tdb = 0.0;
    /// target 相对 natal 的年数；逆向推运为负。
    double age_years = 0.0;
};

/// 把目标时刻映射为 T II/minor 推运的星历时刻。
///
/// 以 TDB 天为单位：`age_years = (target - natal) / year_days`，
/// `progressed = natal + age_years * month_days`。只做时间键映射，不生成
/// 星盘、角度、宫位、相位或解释文本；调用方需显式把推进 TDB 换算为
/// UT1/TT，并以本命地点与宫制构造 `ChartRequest`。输入非有限、
/// `month_days`/`year_days` 非正或非有限、目标早于本命且未允许逆向、
/// 结果非有限时返回错误。不处理 T I、次限、太阳弧、主限或盘面显示。
[[nodiscard]] std::expected<TertiaryIIProgressionMoment, std::string>
tertiary_ii_progression_moment(
    double natal_jd_tdb, double target_jd_tdb,
    const TertiaryIIProgressionOptions& options = {});

/// 次限推运相位范围搜索选项。
///
/// `sample_days` 是目标日期的采样步长，不是推进星历日的步长；它先按
/// `progression.days_per_year / progression.year_days` 换算为推进时段，
/// 再沿用 `find_transit_aspects` 的推进星历时间搜索。换算后的推进步长
/// 必须为正且不超过 1.0 天。`progression.allow_converse` 控制是否允许
/// 目标范围早于本命。`aspect_orbs` 传入精确相位搜索，默认只启用主相位。
struct ProgressionSearchOptions {
    double sample_days = 10.0;
    std::size_t max_events = 1024;
    SecondaryProgressionOptions progression{};
    AspectOrbs aspect_orbs{};
};

/// 一次次限推运→本命精确相位事件。
struct ProgressionAspectEvent {
    /// 目标日期（相位成立的民用时对应的 TDB 日）。
    double jd_tdb = 0.0;
    /// 按次限时间键映射后的推进星历 TDB 日。
    double progressed_jd_tdb = 0.0;
    /// 目标相对本命的回归年数；逆向次限为负。
    double age_years = 0.0;
    Body progressed_body = Body::Sun;
    Body natal_body = Body::Sun;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double progressed_longitude_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 在目标日期范围 `[start_jd_tdb, end_jd_tdb]` 内查找单个次限推运星体对
/// 本命十曜的精确相位时刻；默认只搜索主要五项，`aspect_orbs` 中的次相位
/// 可显式启用。
///
/// 先用 `secondary_progression_moment` 把目标起止日期映射为推进 TDB 范围，
/// 再以换算后的推进步长复用流年精确相位搜索，最后把每个事件的推进时刻
/// 反算回目标时刻。事件按目标日期升序排列；`orb_deg` 为根求解残差。
/// 只支持 `kBodyOrder` 中十曜为推运体；目标早于本命时的允许与否由
/// `options.progression.allow_converse` 控制；不按容许度截断，也不包含
/// 主限、太阳弧或推运星体之间的相位。
[[nodiscard]] std::expected<std::vector<ProgressionAspectEvent>, std::string>
find_progression_aspects(const EphemerisProvider& provider,
                         const Chart& natal, Body progressed_body,
                         double start_jd_tdb, double end_jd_tdb,
                         const ProgressionSearchOptions& options = {});

/// 三限推运（T I）相位范围搜索选项。
///
/// `sample_days` 是目标日期采样步长；按 T I 推进率
/// `days_per_month / month_days` 换算为推进星历时段后沿用
/// `find_transit_aspects` 的精确相位搜索。换算后的推进步长必须为正且
/// 不超过 1.0 天。`progression` 复用 T I 时间键（含 `allow_converse`）；
/// `aspect_orbs` 传入精确相位搜索，默认只启用主相位，为次相位赋值后
/// 加入搜索；它不按容许度截断事件。
struct TertiaryProgressionSearchOptions {
    double sample_days = 10.0;
    std::size_t max_events = 1024;
    TertiaryProgressionOptions progression{};
    AspectOrbs aspect_orbs{};
};

/// 一次三限推运→本命精确相位事件。
struct TertiaryProgressionAspectEvent {
    /// 目标日期（相位成立的民用时对应的 TDB 日）。
    double jd_tdb = 0.0;
    /// 按 T I 时间键映射后的推进星历 TDB 日。
    double progressed_jd_tdb = 0.0;
    /// 目标相对本命的 T I 月数；逆向三限为负。
    double age_months = 0.0;
    Body progressed_body = Body::Sun;
    Body natal_body = Body::Sun;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double progressed_longitude_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 在目标日期范围 `[start_jd_tdb, end_jd_tdb]` 内查找单个三限推运（T I）
/// 星体对本命十曜的精确相位时刻；默认只搜索主要五项，`aspect_orbs` 中的
/// 次相位可显式启用。
///
/// 先用 `tertiary_progression_moment` 把目标起止日期映射为推进 TDB 范围，
/// 再以 `sample_days * days_per_month / month_days` 作为推进步长复用
/// `find_transit_aspects` 搜索精确事件，最后把每个事件按同一 T I 时间键
/// 反算回目标日期与年龄月数：
/// `age_months = (progressed − natal) / days_per_month`，
/// `target = natal + age_months * month_days`。事件按目标日期升序；
/// `orb_deg` 为根求解残差。
///
/// 只支持 `kBodyOrder` 中十曜为推运体；目标早于本命时的允许与否由
/// `options.progression.allow_converse` 控制；不按容许度截断，不包含
/// T II/minor/quaternary、推运星体之间的相位、主限、太阳弧或三限盘
/// 构建。
[[nodiscard]] std::expected<
    std::vector<TertiaryProgressionAspectEvent>, std::string>
find_tertiary_progression_aspects(
    const EphemerisProvider& provider,
    const Chart& natal,
    Body progressed_body,
    double start_jd_tdb,
    double end_jd_tdb,
    const TertiaryProgressionSearchOptions& options = {});

/// T II/minor（“一月代表一年”）相位范围搜索选项。
///
/// `sample_days` 是目标日期采样步长；按 T II 推进率
/// `month_days / year_days` 换算为推进星历时段后沿用
/// `find_transit_aspects` 的精确相位搜索。换算后的推进步长必须为正且
/// 不超过 1.0 天。`progression` 复用 T II/minor 时间键（含
/// `allow_converse`）；`aspect_orbs` 传入精确相位搜索，默认只启用主相位，
/// 为次相位赋值后加入搜索；它不按容许度截断事件。
struct TertiaryIIProgressionSearchOptions {
    double sample_days = 10.0;
    std::size_t max_events = 1024;
    TertiaryIIProgressionOptions progression{};
    AspectOrbs aspect_orbs{};
};

/// 一次 T II/minor 推运→本命精确相位事件。
struct TertiaryIIProgressionAspectEvent {
    /// 目标日期（相位成立的民用时对应的 TDB 日）。
    double jd_tdb = 0.0;
    /// 按 T II/minor 时间键映射后的推进星历 TDB 日。
    double progressed_jd_tdb = 0.0;
    /// 目标相对本命的年数；逆向推运为负。
    double age_years = 0.0;
    Body progressed_body = Body::Sun;
    Body natal_body = Body::Sun;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double progressed_longitude_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 在目标日期范围 `[start_jd_tdb, end_jd_tdb]` 内查找单个 T II/minor
/// 推运星体对本命十曜的精确相位时刻；默认只搜索主要五项，
/// `aspect_orbs` 中的次相位可显式启用。
///
/// 先用 `tertiary_ii_progression_moment` 把目标起止日期映射为推进 TDB
/// 范围，再以 `sample_days * month_days / year_days` 作为推进步长复用
/// `find_transit_aspects` 搜索精确事件，最后把每个事件按同一 T II 时间键
/// 反算回目标日期与年龄年数：
/// `age_years = (progressed − natal) / month_days`，
/// `target = natal + age_years * year_days`。事件按目标日期升序；
/// `orb_deg` 为根求解残差。
///
/// 只支持 `kBodyOrder` 中十曜为推运体；目标早于本命时的允许与否由
/// `options.progression.allow_converse` 控制；不按容许度截断，不包含
/// T I、次限、推运星体之间的相位、主限、太阳弧或 T II 盘构建。
[[nodiscard]] std::expected<
    std::vector<TertiaryIIProgressionAspectEvent>, std::string>
find_tertiary_ii_progression_aspects(
    const EphemerisProvider& provider,
    const Chart& natal,
    Body progressed_body,
    double start_jd_tdb,
    double end_jd_tdb,
    const TertiaryIIProgressionSearchOptions& options = {});

/// 太阳弧角方向盘的显式选项：推进压缩率与次限相同（默认 1 天 =
/// 1 回归年），相位容许度由调用方显式给出。
struct SolarArcOptions {
    double days_per_year = 1.0;
    double year_days = 365.2422;
    AspectOrbs aspect_orbs{};
};

/// 太阳弧方向星曜：由本命黄经统一前进太阳弧，宫位仍按本命宫头。
struct SolarArcBodyPosition {
    Body body = Body::Sun;
    /// 方向黄经，[0, 360)。
    double longitude_deg = 0.0;
    ZodiacPosition zodiac{};
    /// 相对于本命宫头的位置，1..12。
    std::uint8_t natal_house = 1;
};

/// 一条太阳弧方向→本命相位（默认主要五项，次相位需显式启用）；`directed_body` 是方向星曜，
/// `natal_body` 是本命星曜。
struct SolarArcAspect {
    Body directed_body = Body::Sun;
    Body natal_body = Body::Sun;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 太阳弧角结果：推进太阳相对本命太阳的前进弧为 `arc_deg`（[0, 360)），
/// 方向十曜按 `kBodyOrder` 排列且都等于本命黄经 + `arc_deg`；`aspects`
/// 只含方向十曜对本命十曜的相位，不含方向星体之间的相位。
struct SolarArcChart {
    /// 与次限相同压缩率的时间映射结果（本命/目标/推进 TDB 与年龄）。
    SecondaryProgressionMoment moment{};
    double arc_deg = 0.0;
    std::array<SolarArcBodyPosition, kBodyCount> bodies{};
    std::vector<SolarArcAspect> aspects;
};

/// 由本命盘与目标时刻构建太阳弧方向结果。
///
/// 先用 `secondary_progression_moment` 按与次限相同的压缩率求推进 TDB，
/// 再由同一 provider 在推进 TDB 求太阳视黄经；太阳弧为推进太阳减本命
/// 太阳（模 360°）。方向十曜黄经 = 本命黄经 + 太阳弧，按本命宫头落宫；
/// 方向星体不重算自身速度、宫位、上升/中天或宫头，也不含方向星体之间
/// 的相位或日期范围搜索。目标早于本命、输入/选项非法、星历失败或宫头
/// 不覆盖时返回错误。
[[nodiscard]] std::expected<SolarArcChart, std::string>
build_solar_arc_chart(const EphemerisProvider& provider, const Chart& natal,
                      double target_jd_tdb,
                      const SolarArcOptions& options = {});

/// 太阳弧方向相位范围搜索选项。
///
/// `sample_days` 是目标日期的采样步长；换算为太阳推进星历步长后沿用
/// 流年精确相位搜索。太阳弧搜索与 `build_solar_arc_chart` 使用相同压缩率，
/// 目标日期不得早于本命（不提供逆向太阳弧搜索）。
struct SolarArcSearchOptions {
    double sample_days = 10.0;
    std::size_t max_events = 1024;
    double days_per_year = 1.0;
    double year_days = 365.2422;
    AspectOrbs aspect_orbs{};
};

/// 一次次限太阳弧方向→本命精确相位事件。
struct SolarArcAspectEvent {
    /// 目标日期（相位成立的民用时对应的 TDB 日）。
    double jd_tdb = 0.0;
    /// 按次限压缩率映射后的推进星历 TDB 日。
    double progressed_jd_tdb = 0.0;
    /// 目标相对本命的回归年数。
    double age_years = 0.0;
    Body directed_body = Body::Sun;
    Body natal_body = Body::Sun;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double directed_longitude_deg = 0.0;
    /// 事件时刻的太阳弧（推进太阳 − 本命太阳，[0, 360)）。
    double arc_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 在目标日期范围 `[start_jd_tdb, end_jd_tdb]` 内查找单个太阳弧方向星体
/// 对本命十曜的精确相位时刻；默认只搜索主要五项，`aspect_orbs` 中的次相位
/// 可显式启用。
///
/// 对固定方向星体 k，目标本命星 i 的相位在太阳弧满足
/// `natal_i ± aspect − natal_k` 时成立；通过把目标换算为推进太阳的
/// 黄经目标，复用 `find_transit_aspects` 求精确时刻，再反算目标日期、年龄、
/// 太阳弧和方向黄经。只支持 `kBodyOrder` 十曜作为方向星体；目标日期不得
/// 早于本命；不按容许度截断，不包含主限、次限、方向星体自身宫位/角度或
/// 方向星体之间的相位。
[[nodiscard]] std::expected<std::vector<SolarArcAspectEvent>, std::string>
find_solar_arc_aspects(const EphemerisProvider& provider,
                       const Chart& natal, Body directed_body,
                       double start_jd_tdb, double end_jd_tdb,
                       const SolarArcSearchOptions& options = {});

/// 返照体：太阳返照或太阴返照。其他星体可能逆行或多次回归，尚未定义。
enum class ReturnBody : std::uint8_t {
    Sun,
    Moon,
};

/// 返照时刻：返照体视黄经回到本命黄经的时刻。
struct ReturnMoment {
    ReturnBody body = ReturnBody::Sun;
    /// 返照时刻的 TDB 儒略日。
    double jd_tdb = 0.0;
    /// 返照时刻返照体的视地心黄经（度，[0,360)）。
    double longitude_deg = 0.0;
    /// 返照时刻减目标时刻，单位天；正值表示返照在目标之后。
    double delta_days = 0.0;
};

/// 在 `target_jd_tdb ± search_span_days` 内查找返照体黄经回到
/// `natal_longitude_deg` 的最近时刻。
///
/// 只支持太阳与太阴；搜索区间以 0.25 天步长采样，用带符号的
/// `remainder(黄经 − 本命黄经, 360)` 捕捉黄经向前的零点并二分细化。
/// `search_span_days` 必须为正且不超过 30 天；目标时刻不是计时起点，
/// 区间内若有多个返照（例如太阴），取离目标最近者（等距取较早者）。
/// 本函数返回 TDB 时刻；角度/宫位所需的 UT1、TT 由时间尺度模块显式换算。
[[nodiscard]] std::expected<ReturnMoment, std::string>
find_return(const EphemerisProvider& provider, ReturnBody body,
            double natal_longitude_deg, double target_jd_tdb,
            double search_span_days);

/// 月相事件的种类：新月（日月黄经差 0°）、上弦（90°）、满月（180°）、
/// 下弦（270°）。
enum class LunarPhaseKind : std::uint8_t {
    NewMoon,
    FirstQuarter,
    FullMoon,
    LastQuarter,
};

/// 一次月相事件；`jd_tdb` 是日月黄经差抵达该相位的 TDB 时刻。
struct LunarPhaseEvent {
    LunarPhaseKind kind = LunarPhaseKind::NewMoon;
    double jd_tdb = 0.0;
};

/// 月相名称（新月、上弦、满月、下弦）；未知枚举值为空。
[[nodiscard]] std::string_view
lunar_phase_name(LunarPhaseKind kind) noexcept;

/// 在 `[start_jd_tdb, end_jd_tdb]` 内查找新月、上弦、满月与下弦时刻。
///
/// 相位角定义为 `moon.longitude - sun.longitude` 归一到 `[0, 360)`，只用
/// provider 的日月视地心黄经，不需要黄纬、宫头、地点、地球定向或 UT1/TT
/// 换算。函数按 0.25 天步长采样，捕捉四个相位角（0°、90°、180°、270°）
/// 的前向穿越并用 60 次二分细化；区间含两端，同一种相位在起点恰好命中
/// 时也会返回，重复的边界事件会合并。返回事件按时间、再按相位枚举序
/// 排列。窗口长度须为正且不超过 400 天；时间非有限、窗口倒置或 provider
/// 失败时返回错误。不计算月升落、其他天体相位、容许度或解释文本，不修改
/// `Chart`、相位表、盘种、界面或 LAP。
[[nodiscard]] std::expected<std::vector<LunarPhaseEvent>, std::string>
lunar_phase_times(const EphemerisProvider& provider,
                  double start_jd_tdb,
                  double end_jd_tdb);

/// 月相照明结果：日月视黄经差、月球相位角、月面照亮比例与日月地心视距离。
///
/// 与 `lunar_phase_times` 同源，只依赖 provider 的太阳/月球地心视位置
/// （黄经、黄纬与距离），不依赖宫头、地点、地球定向、UT1/TT 换算或
/// `Chart`。角度以度表示，距离以 km 表示。
struct MoonIllumination {
    /// 日月地心视黄经差（moon − sun）归一到 `[0, 360)`；与月相时刻搜索
    /// 使用同一口径。用于盈亏判断，不是含黄纬的球面角距。
    double elongation_deg = 0.0;
    /// 月球相位角：从月球处看太阳与地球方向的夹角，`[0, 180]`；
    /// 0° 对应满月、90° 对应上/下弦、180° 对应新月（与照亮比例同向）。
    double phase_angle_deg = 0.0;
    /// 月面照亮比例 `(1 + cos(phase_angle)) / 2`，`[0, 1]`；新月接近 0、
    /// 满月接近 1，因日月黄纬与距离变化通常不完全取到 0 或 1。
    double illuminated_fraction = 0.0;
    /// 月球地心视距离（km），由 provider 的 `apparent_geocentric_ecliptic`
    /// 给出。
    double moon_distance_km = 0.0;
    /// 太阳地心视距离（km），同上。
    double sun_distance_km = 0.0;
    /// 日月视黄经差在 `(0, 180)` 内为 true（盈月）；`[180, 360)` 与
    /// 精确的 0°、180° 为 false。
    bool waxing = false;
};

/// 由 `provider` 的太阳/月球地心视位置求月相照明。
///
/// 先取 `apparent_geocentric_ecliptic(Body::Sun/Moon, jd_tdb)`；日月黄经、
/// 黄纬与距离须有限，距离须为正，否则返回带上下文的错误。以日月视黄经差
/// 归一到 `[0, 360)` 作为 `elongation_deg`；再由球面余弦求日月对地心的
/// 角距 `cos ψ = cos βs cos βm cos(λm − λs) + sin βs sin βm`（β 为黄纬、
/// λ 为黄经），并按 Meeus《Astronomical Algorithms》第 48 章的相位角公式
/// `i = atan2(R sin ψ, Δ − R cos ψ)` 求月球相位角，其中 R 为太阳地心
/// 距离、Δ 为月球地心距离；照亮比例为 `(1 + cos i)/2`。`waxing` 按
/// `elongation_deg` 在 `(0, 180)` 内判断。
///
/// 输入 `jd_tdb` 须有限；函数不调用其他领域路径、不修改 `Chart`、不读
/// `Chart::aspects`、不依赖地点/地球定向或 UT1/TT 换算；不输出解释文本，
/// 不含食相（月食几何另见 `lunar_eclipse_state`/`find_lunar_eclipses`）、
/// 月升落、民用历换算、盘种、界面或 LAP。
[[nodiscard]] std::expected<MoonIllumination, std::string>
moon_illumination(const EphemerisProvider& provider, double jd_tdb);

/// 月食种类：无月食、半影月食（仅进入半影）、月偏食（部分进入本影但不
/// 全入）、月全食（月球完全进入本影）。
enum class LunarEclipseKind : std::uint8_t {
    None,
    Penumbral,
    Partial,
    Total,
};

/// 月食名称（无月食、半影月食、月偏食、月全食）；未知枚举值为空。
[[nodiscard]] std::string_view
lunar_eclipse_name(LunarEclipseKind kind) noexcept;

/// 给定 TDB 时刻的月食几何状态。
///
/// 由 `provider.apparent_geocentric_ecliptic` 的日月地心视位置（黄经、
/// 黄纬、距离）计算：地球本影/半影在地球到月球距离处的截面半径按球体
/// 影锥几何取 `r_u = R_e − Δ (R_s − R_e) / D_s`、
/// `r_p = R_e + Δ (R_s + R_e) / D_s`（`R_e` 地球赤道半径 6378.137 km、
/// `R_s` 太阳半径 695700 km、`Δ` 月球地心距离、`D_s` 太阳地心距离），
/// 再以 `asin(r/Δ)` 转为地心角半径；月球角半径为 `asin(R_m/Δ)`（`R_m`
/// 月球平均半径 1737.4 km）。`separation_deg` 为月球中心到地影轴（反日
/// 点方向）的地心角距，由日月地心角距 `ψ` 取 `π − ψ` 得到；`umbral_magnitude`
/// 与 `penumbral_magnitude` 分别为月面直径被本影/半影遮挡的比例
/// `(ρ_u + ρ_m − d) / (2 ρ_m)`、`(ρ_p + ρ_m − d) / (2 ρ_m)`，未进入对应
/// 影锥时可为负。
///
/// 类型判定：`d ≥ ρ_p + ρ_m` 为 `None`；否则 `d ≥ ρ_u + ρ_m` 为
/// `Penumbral`；否则 `d > ρ_u − ρ_m` 为 `Partial`；否则为 `Total`。
/// 需要 TDB、位置与距离有限且距离为正。只用日月视位置，不依赖地点、
/// 地球定向或 UT1/TT 换算；默认 `LunarEclipseOptions::shadow_model` 为
/// `Geometric`（纯几何球体口径，不含大气放大、地球椭率、月面地形或
/// 可见性），可显式改用 `Danjon` 或 `Chauvenet` 地影放大口径；不含日食、
/// 盘种、界面或 LAP；接触时刻另见 `lunar_eclipse_contacts`。
struct LunarEclipseState {
    LunarEclipseKind kind = LunarEclipseKind::None;
    /// 月球中心到地影轴的地心角距，度。
    double separation_deg = 0.0;
    /// 地球本影在该月球距离处的地心角半径，度。
    double umbral_radius_deg = 0.0;
    /// 地球半影在该月球距离处的地心角半径，度。
    double penumbral_radius_deg = 0.0;
    /// 月球地心角半径，度。
    double moon_radius_deg = 0.0;
    /// 本影食分，可为负（月面未进入本影）。
    double umbral_magnitude = 0.0;
    /// 半影食分，可为负（月面未进入半影）。
    double penumbral_magnitude = 0.0;
};

/// 月食地影半径模型：`Geometric` 为纯几何球体口径（默认，保持既有结果：
/// 本影 `R_e − Δ_m (R_s − R_e) / D_s`、半影
/// `R_e + Δ_m (R_s + R_e) / D_s`，地球赤道半径 6378.137 km）；
/// `Danjon` 为 NASA 5MCLE 目录采用的大气放大口径：
/// 本影角半径 `1.01 × Pm − Ss + Ps`、半影角半径
/// `1.01 × Pm + Ss + Ps`（弧度后转度；Pm 为月球地平视差、Ss 为太阳地心
/// 视半径、Ps 为太阳地平视差；1.01 含 1/85 放大与 1/594 扁率修正）；
/// `Chauvenet` 为传统 1/50 口径：本影 `1.02 × (0.998340 × Pm − Ss + Ps)`、
/// 半影 `1.02 × (0.998340 × Pm + Ss + Ps)`（0.998340 为 45° 纬度扁率
/// 平均修正）。`Danjon` 与 `Chauvenet` 同时作用于本影与半影半径，从而影响
/// 食分、类型与接触时刻。
enum class LunarEclipseShadowModel : std::uint8_t {
    Geometric,
    Danjon,
    Chauvenet,
};

/// 月食几何/搜索/接触时刻选项。
struct LunarEclipseOptions {
    LunarEclipseShadowModel shadow_model =
        LunarEclipseShadowModel::Geometric;
};

/// 由 provider 求给定 TDB 时刻的月食几何状态（`options` 选择地影模型）。
[[nodiscard]] std::expected<LunarEclipseState, std::string>
lunar_eclipse_state(const EphemerisProvider& provider, double jd_tdb,
                    const LunarEclipseOptions& options = {});

/// 一次月食事件（最大食时刻及该时刻的几何状态）。
struct LunarEclipseEvent {
    LunarEclipseKind kind = LunarEclipseKind::None;
    /// 月球中心到地影轴角距最小的 TDB 时刻（最大食）。
    double maximum_jd_tdb = 0.0;
    double separation_deg = 0.0;
    double umbral_radius_deg = 0.0;
    double penumbral_radius_deg = 0.0;
    double moon_radius_deg = 0.0;
    double umbral_magnitude = 0.0;
    double penumbral_magnitude = 0.0;
};

/// 在 `[start_jd_tdb, end_jd_tdb]` 内全窗口搜索月食。
///
/// 先调用 `lunar_phase_times` 取窗口内的满月（包含两端，窗口须为正且不
/// 超过 400 天），再在每个满月时刻 ±1 天内以 0.05 天粗扫并用 60 次黄金
/// 分割细化月球中心到地影轴角距的最小值，作为最大食时刻；只返回非 None
/// 事件，按最大食时刻升序。最大食时刻可略越出请求窗口（仍在对应满月
/// ±1 天内）；窗口内无满月时返回空结果；时间/窗口非法或 provider 失败
/// 返回带 `lunar eclipse search` 上下文的错误。`options` 选择地影模型
/// （默认 `Geometric`；`Danjon`/`Chauvenet` 含大气放大口径，可改变类型、
/// 食分与最大食判定）；不含日食、可见性、地球椭率、盘种、界面或 LAP；
/// 接触时刻另见 `lunar_eclipse_contacts`。
[[nodiscard]] std::expected<std::vector<LunarEclipseEvent>, std::string>
find_lunar_eclipses(const EphemerisProvider& provider,
                    double start_jd_tdb, double end_jd_tdb,
                    const LunarEclipseOptions& options = {});

/// 一次月食的六个接触时刻（TDB）：半影始 P1、本影始 U1、全食始 U2、
/// 全食终 U3、本影终 U4、半影终 P4。
///
/// `kind`/`maximum_jd_tdb` 回显输入时刻的状态与时刻；缺失的接触以
/// `std::nullopt` 表示（半影月食无 U1–U4；月偏食无 U2/U3）。
struct LunarEclipseContacts {
    LunarEclipseKind kind = LunarEclipseKind::None;
    double maximum_jd_tdb = 0.0;
    std::optional<double> p1_jd_tdb;
    std::optional<double> u1_jd_tdb;
    std::optional<double> u2_jd_tdb;
    std::optional<double> u3_jd_tdb;
    std::optional<double> u4_jd_tdb;
    std::optional<double> p4_jd_tdb;
};

/// 由最大食时刻求月食接触时刻。
///
/// `maximum_jd_tdb` 须有限且该时刻为月食（`lunar_eclipse_state` 非 None），
/// 通常是 `find_lunar_eclipses` 输出的 `maximum_jd_tdb`；函数不重新搜索
/// 最大食，按该时刻的月食类型决定存在哪些接触（半影月食仅 P1/P4，月偏食有
/// P1/U1/U4/P4，月全食全部六项）。在最大食 ±0.5 天内以 0.02 天步长先向
/// 两侧扫描，再以 60 次二分求下列接触条件的根：
/// `d(t) − (ρ_p(t) + ρ_m(t))`（P1/P4）、
/// `d(t) − (ρ_u(t) + ρ_m(t))`（U1/U4）、
/// `d(t) − (ρ_u(t) − ρ_m(t))`（U2/U3），其中各半径取当时刻的
/// `LunarEclipseState`；最大食处恰好相切时接触等于最大食时刻。未找到必要
/// 接触、输入非有限、provider 失败或输入时刻无月食时返回带
/// `lunar eclipse contacts` 上下文的错误。`options` 选择地影模型（默认
/// `Geometric`；`Danjon`/`Chauvenet` 含大气放大口径，接触半径也随之放大）；
/// 不依赖地点、地球定向或 UT1/TT，不含可见性、日食、盘种、界面或 LAP。
[[nodiscard]] std::expected<LunarEclipseContacts, std::string>
lunar_eclipse_contacts(const EphemerisProvider& provider,
                       double maximum_jd_tdb,
                       const LunarEclipseOptions& options = {});

/// 日食类型（NASA 公开分类）：无日食、日偏食、日环食、日全食、全环食。
///
/// 日偏食为只有半影扫过地球；日环食为月球较远、反本影扫过地球；日全食
/// 为月球较近、本影扫过地球；全环食（混合日食）为本影与反本影在地球
/// 不同区域都触及地表。
enum class SolarEclipseKind : std::uint8_t {
    None,
    Partial,
    Annular,
    Total,
    Hybrid,
};

/// 日食名称（无日食、日偏食、日环食、日全食、全环食）；未知枚举值为空。
[[nodiscard]] std::string_view
solar_eclipse_name(SolarEclipseKind kind) noexcept;

/// 给定 TDB 时刻的日食几何状态（地心/影轴口径）。
///
/// 取 `provider.apparent_geocentric_ecliptic` 的日月地心视位置，按球体
/// 模型（地球赤道半径 6378.137 km、太阳半径 695700 km、月球平均半径
/// 1737.4 km）计算：
/// - 影轴为过月球、背离太阳的直线（由日月位置向量确定）；
///   `axis_distance_km` 为地心到影轴的垂直距离；`gamma` 为带符号的
///   `axis_distance_km / 6378.137`，影轴过地心北侧为正（即月球黄纬高于
///   太阳时），与 NASA 目录的 gamma 同一口径；
/// - 地心到月影基本平面的轴向距离 s 处的本影/半影锥截面半径：
///   本影 `R_m − s tan f2`（可为负，表示反本影）、半影
///   `R_m + s tan f1`，其中 `sin f1 = (R_s + R_m) / 日月距离`、
///   `sin f2 = (R_s − R_m) / 日月距离`；
/// - 类型：半影不触地（`d > R_e + 半影半径`）为无日食；影轴穿地
///   （`d < R_e`）时按影轴与地表两个交点处的本影半径符号判日全食、日环食
///   或全环食（一正一负）；影轴不穿地但本影/反本影擦过地球时为日全食/
///   日环食（非中心食），否则为日偏食；`separation_deg` 为日月地心视
///   角距，`sun_radius_deg`/`moon_radius_deg` 为视半直径。
/// 只用日月视位置；要求二者有限且距离为正。不依赖地点、地球定向、
/// UT1/TT、大气折射或椭球地球，不采用月面地形、月缘修正、见食地、
/// 局部食分/持续期、接触时刻或可见性；不含月食、盘种、界面或 LAP。
struct SolarEclipseState {
    SolarEclipseKind kind = SolarEclipseKind::None;
    /// 日月地心视位置角距，度。
    double separation_deg = 0.0;
    /// 太阳视半直径，度。
    double sun_radius_deg = 0.0;
    /// 月球视半直径，度。
    double moon_radius_deg = 0.0;
    /// 带符号的影轴地心距 / 地球赤道半径（影轴过地心北侧为正）。
    double gamma = 0.0;
    /// 地心到影轴的垂直距离，km。
    double axis_distance_km = 0.0;
    /// 基本平面处本影半径，km（负值表示反本影）。
    double umbral_radius_km = 0.0;
    /// 基本平面处半影半径，km。
    double penumbral_radius_km = 0.0;
};

/// 由 provider 求给定 TDB 时刻的日食几何状态。
[[nodiscard]] std::expected<SolarEclipseState, std::string>
solar_eclipse_state(const EphemerisProvider& provider, double jd_tdb);

/// 一次日食事件（最大食时刻及该时刻的几何状态）。
struct SolarEclipseEvent {
    SolarEclipseKind kind = SolarEclipseKind::None;
    /// 地心到影轴距离最小的 TDB 时刻（最大食）。
    double maximum_jd_tdb = 0.0;
    double separation_deg = 0.0;
    double sun_radius_deg = 0.0;
    double moon_radius_deg = 0.0;
    double gamma = 0.0;
    double axis_distance_km = 0.0;
    double umbral_radius_km = 0.0;
    double penumbral_radius_km = 0.0;
};

/// 在 `[start_jd_tdb, end_jd_tdb]` 内全窗口搜索日食。
///
/// 先调用 `lunar_phase_times` 取窗口内的新月（包含两端，窗口须为正且
/// 不超过 400 天），再在每次新月 ±1 天内以 0.05 天步长粗扫并用 60 次
/// 黄金分割细化地心到影轴距离的最小值，作为最大食时刻（NASA 口径：影轴
/// 最接近地心的时刻）；只返回非 None 事件，按最大食时刻升序。最大食可
/// 略越出请求窗口（仍在对应新月 ±1 天内）；窗口内无新月时返回空；时间/
/// 窗口非法或 provider 失败返回带 `solar eclipse search` 上下文的错误。
/// 不含见食地、局部食分、接触时刻、可见性或月食、盘种、界面或 LAP。
[[nodiscard]] std::expected<std::vector<SolarEclipseEvent>, std::string>
find_solar_eclipses(const EphemerisProvider& provider,
                    double start_jd_tdb, double end_jd_tdb);

/// 一次日食的四个全局接触时刻（TDB）：半影始 P1、中央食（本影或反本影）
/// 始 U1、中央食终 U4、半影终 P4。
///
/// `kind`/`maximum_jd_tdb` 回显输入时刻的日食类型与最大食时刻；P1/P4 对
/// 所有日食存在，U1/U4 仅对日全食、日环食与全环食（中央食类型）存在，
/// 日偏食时为 `std::nullopt`。
struct SolarEclipseContacts {
    SolarEclipseKind kind = SolarEclipseKind::None;
    double maximum_jd_tdb = 0.0;
    /// 半影始 P1（地球上第一次接触）。
    std::optional<double> p1_jd_tdb;
    /// 中央食始 U1（本影/反本影第一次接触地球，仅中央食类型存在）。
    std::optional<double> u1_jd_tdb;
    /// 中央食终 U4（本影/反本影最后一次接触地球，仅中央食类型存在）。
    std::optional<double> u4_jd_tdb;
    /// 半影终 P4（地球上最后一次接触）。
    std::optional<double> p4_jd_tdb;
};

/// 由最大食时刻求日食全局接触时刻（不依赖地点）。
///
/// `maximum_jd_tdb` 须有限且该时刻为日食（`solar_eclipse_state` 非 None），
/// 通常是 `find_solar_eclipses` 输出的 `maximum_jd_tdb`；函数不重新搜索
/// 最大食。按球体影轴模型求 `d(t) = R_e + 半影半径(t)`（P1/P4）与
/// `d(t) = R_e + |本影半径(t)|`（U1/U4；本影半径负值表示反本影）的根：
/// 自最大食时刻以 0.005 天步长向两侧扫描（最多 2 天）包围符号变化，再
/// 二分 60 次；最大食处恰好相切时接触等于最大食时刻。输入非有限、provider
/// 失败、输入时刻无日食或无法包围时返回带 `solar eclipse contacts` 上下文
/// 的错误。不含见食地、局部接触、食分、可见性、应用或 LAP，也不含 U2/U3
/// 等局部全食/环食起止。
[[nodiscard]] std::expected<SolarEclipseContacts, std::string>
solar_eclipse_contacts(const EphemerisProvider& provider,
                       double maximum_jd_tdb);

/// 龙首盘（draconic chart）结果。
///
/// `chart` 为按北交点黄经整体平移后的盘：十曜、上升、中天与十二宫头都
/// 减去同一节点黄经，星座内度数随之重算；星体黄纬/速度/逆行、相位表与
/// 落宫编号保持不变。`chart.request` 与 `orientation` 仍保留本命来源，
/// 用于标识原盘请求，不代表节点平移后的新观测时刻。
struct DraconicChart {
    Chart chart;
    double node_longitude_deg = 0.0;
    NodeModel node_model = NodeModel::TrueNode;

    DraconicChart(Chart chart_value, double node_longitude,
                  NodeModel model)
        : chart(std::move(chart_value)),
          node_longitude_deg(node_longitude),
          node_model(model) {}
};

/// 由本命盘构建龙首盘。
///
/// 取 `natal.request.jd_tdb` 时 `provider.lunar_points` 的北交点
/// （`node_model` 选择真交点或平交点），从十曜、上升/中天与十二宫头
/// 黄经中整体减去该节点黄经（模 360）。相位表与落宫编号直接保留：
/// 整体平移不改变星体间角距与宫头相对关系。要求 `node_model` 为
/// `TrueNode` 或 `MeanNode`，本命时间/十曜/上升/中天/十二宫头有限且
/// 十曜齐全，节点黄经有限；provider 失败时返回错误，错误带
/// `draconic chart` 上下文。不修改 `natal`，不重算星体黄纬/速度/
/// 相位，不接入盘面、界面或 LAP；不处理南交点起盘或显式节点黄经。
[[nodiscard]] std::expected<DraconicChart, std::string>
build_draconic_chart(
    const EphemerisProvider& provider,
    const Chart& natal,
    NodeModel node_model = NodeModel::TrueNode);

/// 泛音盘选项；`aspect_orbs` 决定泛音盘中十二锚点之间的相位集合与容许度，
/// 默认沿用 `AspectOrbs` 的主要五项。
struct HarmonicChartOptions {
    AspectOrbs aspect_orbs{};
};

/// 泛音盘中的一个锚点位置。
struct HarmonicPoint {
    ChartPoint point = ChartPoint::Sun;
    double longitude_deg = 0.0;
    ZodiacPosition zodiac{};
};

/// 泛音盘中的一条相位；只由十二锚点两两匹配产生。
struct HarmonicAspect {
    ChartPoint first = ChartPoint::Sun;
    ChartPoint second = ChartPoint::Moon;
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

/// 泛音盘结果：谐波数、采用的容许度与变换后的十二锚点/相位。
///
/// `harmonic` 为大于等于 1 且不超过 360 的整数；`points` 按 `ChartPoint`
/// 枚举序保存十曜、上升与中天；`aspects` 按 `first < second` 的锚点对
/// 顺序排列，每对最多一条最佳匹配。不保存宫头或落宫，因为宫头不随谐波
/// 变换、也不参与本结果。
struct HarmonicChart {
    std::uint32_t harmonic = 1;
    AspectOrbs aspect_orbs{};
    std::array<HarmonicPoint, kChartPointCount> points{};
    std::vector<HarmonicAspect> aspects;
};

/// 由本命盘构建泛音盘（harmonic chart）。
///
/// 将十曜、上升与中天的归一化黄经乘以整数 `harmonic` 后归一到
/// `[0,360)`，重算星座内度数，并在十二锚点之间按 `options.aspect_orbs`
/// 求相位。谐波数须在 1..360；只读取十二锚点的归一化黄经，不读取宫头、
/// 黄纬、地点、相位表或地球定向，不调用星历、不修改 `Chart`。十曜、
/// 上升与中天须齐全且黄经有限，容许度或谐波数非法时返回错误；错误带
/// `harmonic chart` 上下文。不生成宫头/落宫、不解释谐波含义、不接入
/// 盘面、界面或 LAP。
[[nodiscard]] std::expected<HarmonicChart, std::string>
build_harmonic_chart(
    const Chart& chart,
    std::uint32_t harmonic,
    const HarmonicChartOptions& options = {});

/// 占星地理线的四类角点线。
enum class AstrocartographyLineKind : std::uint8_t {
    Midheaven,   ///< 中天线：星体上中天
    ImumCoeli,   ///< 天底线：星体下中天
    Ascendant,   ///< 上升线：星体正在东升
    Descendant,  ///< 下降线：星体正在西落
};

/// 占星地理线角点名称（“中天”“天底”“上升”“下降”）；未知枚举值为空。
[[nodiscard]] std::string_view astrocartography_line_kind_name(
    AstrocartographyLineKind kind) noexcept;

/// 占星地理线采样选项。
///
/// `max_abs_latitude_deg` 是南北对称的地理纬度上限，须在 `(0, 90)` 内；
/// `latitude_step_deg` 是名义采样步长，须有限且大于 0。各线在自身纬度
/// 区间内按不超过该步长的等距点采样，并始终包含区间两端。步长过小导致
/// 单条线超过 20000 个纬度样本时返回错误。
struct AstrocartographyOptions {
    double max_abs_latitude_deg = 89.0;
    double latitude_step_deg = 1.0;
};

/// 参与占星地理线的星体及其日期真赤道坐标。
struct AstrocartographyBody {
    Body body = Body::Sun;
    /// 日期真赤道/真春分点的视赤经，[0, 360)。
    double right_ascension_deg = 0.0;
    /// 日期真赤道的视赤纬，[-90, 90]。
    double declination_deg = 0.0;
    /// 星体上中天所在的地理经度，(-180, 180]。
    double midheaven_longitude_deg = 0.0;
    /// 星体下中天所在的地理经度，(-180, 180]。
    double imum_coeli_longitude_deg = 0.0;
};

/// 一条占星地理线；`points` 按地理纬度递增，经度东经为正。
struct AstrocartographyLine {
    Body body = Body::Sun;
    AstrocartographyLineKind kind =
        AstrocartographyLineKind::Midheaven;
    std::vector<GeoLocation> points;
};

/// 十曜的占星地理线结果。
///
/// `bodies` 按 `kBodyOrder` 排列；`lines` 按角点枚举顺序（中天、天底、
/// 上升、下降），每个角点内按 `kBodyOrder` 排列，固定 40 条。中天线与
/// 天底线在 `[-max_abs_latitude_deg, max_abs_latitude_deg]` 采样，经度为
/// 常数；上升线与下降线只在星体可升落的纬度范围
/// `|latitude| <= 90 - |declination|` 与采样上限的交集内取点，极圈外
/// 不生成点，交点两端包含在内。经度输出在 `(-180, 180]`；跨 ±180° 时
/// 相邻采样点会按该区间回绕，不另作展开。极轴上的星体（`|declination|
/// = 90`）没有唯一的上升/下降方位，其上升线与下降线的 `points` 为空。
struct AstrocartographySet {
    double gast_deg = 0.0;
    double true_obliquity_deg = 0.0;
    double max_abs_latitude_deg = 0.0;
    double latitude_step_deg = 0.0;
    std::array<AstrocartographyBody, kBodyCount> bodies{};
    std::vector<AstrocartographyLine> lines;
};

/// 由本命盘求十曜的 MC/IC/上升/下降占星地理线。
///
/// 以 `Chart::bodies` 的视黄经与视黄纬和 `Chart::orientation` 的日期真
/// 黄赤交角求日期真赤道视赤经/赤纬；以 `orientation.gast_deg` 为格林尼治
/// 视恒星时。对每颗星体：中天/天底线经度分别为 `RA - GAST` 与
/// `RA + 180 - GAST`；上升线在纬度 φ 处取时角 `-H`，下降线取 `+H`，
/// 其中 `cos H = -tan φ tan δ`（H ∈ [0, 180]），地理经度为
/// `RA ± H - GAST`。这是星体本身的地平/中天位置，不是星体黄经与
/// 上升/中天黄经的相等条件；因此不要求宫头、本命上升/中天、本命地点、
/// 速度或相位，不调用星历、不修改 `Chart`。需要十曜齐全、各曜黄经与
/// 黄纬有限、`orientation.gast_deg` 有限且 `true_obliquity_deg` 在
/// `(0, 90)` 内；选项非法或样本过多时返回错误，错误带
/// `astrocartography` 上下文。不包含城市沿线、地图投影、恒星/虚点/中点
/// 地理线、Parans、地方空间线、盘面或 LAP。见
/// [ADR-0201](../../docs/adr/0201-western-astrocartography-lines.md)。
[[nodiscard]] std::expected<AstrocartographySet, std::string>
astrocartography(
    const Chart& chart,
    const AstrocartographyOptions& options = {});

/// 本地成角时间窗选项（ACG 时间窗）。
///
/// `orb_deg` 是星体到角点的角距容许度（度，[0, 90)）：中天/天底用地方
/// 时角 `|H|`、`|H − 180°|`，上升/下降用几何高度 `|h|`（不修正折射）。
/// `scan_step_days` 是扫描过角点时刻的步长（TDB 天），须有限且大于 0，
/// 默认 0.02 天（28.8 分钟）；每颗星体采样数最多 50000。
struct AstrocartographyTimingOptions {
    double orb_deg = 1.0;
    double scan_step_days = 0.02;
};

/// 一颗星体到达某一本地角点的一个时间窗。
///
/// `exact_jd_tdb` 是精确成角的 TDB 时刻（中天/天底为地方时角 0°/180°，
/// 上升/下降为几何高度 0° 的升/落穿越）；`start_jd_tdb`/`end_jd_tdb` 是
/// 角距不超过 `options.orb_deg` 的区间，裁剪到请求的 `[start, end]`；
/// `orb_deg = 0` 时与 `exact_jd_tdb` 相等。
struct AstrocartographyTimeWindow {
    Body body = Body::Sun;
    AstrocartographyLineKind angle =
        AstrocartographyLineKind::Midheaven;
    double exact_jd_tdb = 0.0;
    double start_jd_tdb = 0.0;
    double end_jd_tdb = 0.0;
};

/// 本地成角时间窗结果；`windows` 按 `kBodyOrder` 排列星体，同星体内按
/// `exact_jd_tdb` 升序、同刻按角点枚举序。
struct AstrocartographyTimeWindowSet {
    GeoLocation location{};
    double start_jd_tdb = 0.0;
    double end_jd_tdb = 0.0;
    double orb_deg = 0.0;
    double scan_step_days = 0.0;
    std::vector<AstrocartographyTimeWindow> windows;
};

/// 求某地点上十曜到达四角（中天/天底/上升/下降）的时刻与容许度时间窗。
///
/// 对每颗星体在 `[start_jd_tdb, end_jd_tdb]` 上扫描：由
/// `tt_jd_from_tdb`/`ut1_jd_from_tdb` 与 `earth_orientation` 求每刻的
/// GAST 与真黄赤交角，`provider.apparent_geocentric_ecliptic` 求视黄经/
/// 黄纬，转为日期真赤道 RA/δ；中天/天底为地方时角 0°/180°、上升/下降
/// 为几何高度 0° 的升/落穿越（不使用折射）。找到精确时刻后用角距
/// （中天/天底为时角绝对值、上升/下降为高度绝对值）二分求 `orb_deg`
/// 边界并裁剪到请求区间。要求地点经度有限、纬度 `(-90,90)`、起止时刻
/// 有限且 `end > start`、`orb_deg` 在 `[0,90)`、`scan_step_days` 有限且
/// 大于 0，每颗星体采样数不超过 50000；provider/地球定向/星体位置/
/// TDB↔UT1/TT 换算失败或输入非法时返回错误，错误带
/// `astrocartography time windows` 上下文。不读 `Chart`、宫头、相位、
/// 速度或城市库，不修改既有对象；不包含极区角点退化替代、恒星/虚点
/// 地理线、Parans、页面或 LAP。
[[nodiscard]] std::expected<AstrocartographyTimeWindowSet, std::string>
astrocartography_time_windows(
    const EphemerisProvider& provider,
    const GeoLocation& location,
    double start_jd_tdb,
    double end_jd_tdb,
    const AstrocartographyTimingOptions& options = {});

/// 一个地点到最近占星地理线的球面结果。
///
/// `location` 保留输入地点；`distance_deg` 是地点到该线采样折线的
/// 最小球面角距（度，[0, 180]）；`nearest_point` 是该最近点，纬度在
/// `[-90, 90]`、经度在 `(-180, 180]`；`body` 与 `kind` 是最近线的星体
/// 与角点类型；`line_index` 是 `AstrocartographySet::lines` 的下标，
/// `segment_index` 是最近点所在 `points` 采样段的下标（单点线为 0）。
struct AstrocartographyProximity {
    GeoLocation location{};
    double distance_deg = 0.0;
    Body body = Body::Sun;
    AstrocartographyLineKind kind =
        AstrocartographyLineKind::Midheaven;
    GeoLocation nearest_point{};
    std::size_t line_index = 0;
    std::size_t segment_index = 0;
};

/// 地点到最近占星地理线的结果集合；`places` 与输入地点顺序相同，
/// `line_count` 是 `astrocartography` 生成的线条目数（含无采样点的
/// 极轴上升/下降线）。
struct AstrocartographyProximitySet {
    std::size_t line_count = 0;
    std::vector<AstrocartographyProximity> places;
};

/// 求每个输入地点到最近占星地理线的球面距离与最近点。
///
/// 地理线由 `astrocartography(chart, options)` 生成（同一选项与默认
/// 采样）；对每个地点在全部非空地理线的采样折线上求点到球面短弧的
/// 最近点，取距离最小的一条线。单点线按该点计算，空线跳过；并列时
/// 保留 `lines` 顺序中先出现的线（以及先出现的采样段）。需要地点纬度
/// 有限且在 `(-90, 90)` 内、经度有限；`places` 为空时返回空结果（仍
/// 校验 `chart` 与 `options`）；`astrocartography` 的错误原样传播。
/// 不读取城市名、不导入城市库、不做地图投影，不调用星历、不修改
/// `Chart`、既有占星地理线、地方空间线或盘种/界面/LAP。见
/// [ADR-0253](../../docs/adr/0253-western-astrocartography-place-proximities.md)。
[[nodiscard]] std::expected<AstrocartographyProximitySet, std::string>
astrocartography_proximities(
    const Chart& chart,
    const std::vector<GeoLocation>& places,
    const AstrocartographyOptions& options = {});


/// ACG 地理线交点（Crossings）选项。
///
/// 交点定义遵循 Jim Lewis 占星地理公开概念：出生时刻两颗行星同时处于星盘
/// 四角之一的精确地理经纬度点（与沿纬度环绕全球的 Parans 纬度带互补）。
/// 线的几何与 ADR-0201 `astrocartography` 完全一致（地心视位置、MC/IC 常数
/// 经线、AC/DC 几何地平高度 0 `cos H = -tan φ tan δ`，不修正折射/视差）。
struct AstrocartographyCrossingOptions {
    double max_abs_latitude_deg = 89.0;  ///< 纬度绝对值上限 (0, 90)，默认 89°
    double scan_step_deg = 0.5;          ///< 交点粗扫描纬度步长 (0.05..5] 度
    double dedup_arc_deg = 1e-5;         ///< 相邻重复交点合并阈值 (0, 0.01] 度
};

/// 一处 ACG 两线交点；`first_*` 在枚举序上恒小于 `second_*`（按线字典序配对）。
struct AstrocartographyCrossing {
    Body first_body = Body::Sun;
    AstrocartographyLineKind first_kind = AstrocartographyLineKind::Midheaven;
    Body second_body = Body::Moon;
    AstrocartographyLineKind second_kind = AstrocartographyLineKind::Midheaven;
    double latitude_deg = 0.0;   ///< 交点地理纬度（北纬正）
    double longitude_deg = 0.0;  ///< 交点地理经度（东经正，(-180, 180]）
};

/// ACG 线交点结果集：按线对字典序、同线对内按纬度升序排列（确定性顺序）。
struct AstrocartographyCrossingSet {
    double gast_deg = 0.0;
    double max_abs_latitude_deg = 0.0;
    double scan_step_deg = 0.0;
    std::size_t pair_count_checked = 0;  ///< 检查了共同纬度域非空的线对数
    std::vector<AstrocartographyCrossing> crossings;
};

/// 求十曜 40 条 ACG 地理线中**不同星体**线两两之间的全部精确交点（纯解析曲线求根，
/// 非网格折线求交；同一星体不同角线在极圈边界处的自身相切点不计入 Crossings，
/// 最多检查 C(40,2) − 10×C(4,2) = 720 对）。
///
/// 对每一对线（40 条线 C(40,2)=780 对），在公共可定义纬度域（`[-φmax, φmax]` 与
/// 两星各自可升落纬域的交集）内：以 `λ(φ)` 精确曲线公式计算经度差（归一到
/// `(-180, 180]`），按 `scan_step_deg` 粗扫描找出连续变号子区间（排除经度
/// `±180°` 回绕假变号：要求相邻差值跨度 `< 180°`），再在每个子区间二分求根至
/// 机器精度并对相邻根按 `dedup_arc_deg` 去重。每条线使用 ADR-0201 已算好的
/// 日期真赤道 RA/δ 与 GAST，结果不依赖 `latitude_step_deg` 网格。
/// 前提与 `astrocartography` 相同；不调用星历、不修改 `Chart`。错误前缀
/// `astrocartography crossings`。见 ADR-0579。
[[nodiscard]] std::expected<AstrocartographyCrossingSet, std::string>
astrocartography_crossings(
    const Chart& chart,
    const AstrocartographyCrossingOptions& options = {});

/// 地方空间线采样选项。
///
/// `line_length_deg` 是沿大圆从出生地向初始方位角前进的球面弧长，须有限
/// 且在 `(0, 360]` 内；默认 360° 为完整大圆，首末点重合。`point_step_deg`
/// 是名义最大采样间隔，须有限且大于 0；实际点在 `[0, line_length_deg]`
/// 上按不超过该步长的等距间隔采样，并始终包含两端。单条线超过 20000 个
/// 样本时返回错误。
struct LocalSpaceOptions {
    double line_length_deg = 360.0;
    double point_step_deg = 1.0;
};

/// 一条地方空间线及其在出生地的赤道/水平坐标。
///
/// `azimuth_deg` 从真北顺时针计量，范围 `[0, 360)`；`altitude_deg` 为地平
/// 高度，地平以上为正、以下为负，范围 `[-90, 90]`。星体恰在天顶或天底时
/// 方位没有唯一值，本实现记为 0°。`points` 沿大圆从出生地起按弧长递增；
/// 经度输出在 `(-180, 180]`；`line_length_deg=360` 时最后一点回到出生地。
struct LocalSpaceLine {
    Body body = Body::Sun;
    /// 日期真赤道视赤经，范围 `[0, 360)`。
    double right_ascension_deg = 0.0;
    /// 日期真赤道视赤纬，范围 `[-90, 90]`。
    double declination_deg = 0.0;
    double azimuth_deg = 0.0;
    double altitude_deg = 0.0;
    std::vector<GeoLocation> points;
};

/// 十曜的地方空间线结果；`lines` 按 `kBodyOrder` 排列。
struct LocalSpaceSet {
    double gast_deg = 0.0;
    double true_obliquity_deg = 0.0;
    double line_length_deg = 360.0;
    double point_step_deg = 1.0;
    std::vector<LocalSpaceLine> lines;
};

/// 由本命盘求十曜的地方空间线。
///
/// 用 `Chart::bodies` 的视黄经与视黄纬、`Chart::orientation` 的日期真黄赤
/// 交角，求日期真赤道视赤经/赤纬；以 `orientation.gast_deg` 与
/// `request.location` 求地方视恒星时，再把赤道坐标换算为出生地观测者的
/// 方位角与高度。每颗星体以出生地看到的方位角为大圆初始方位，按
/// `LocalSpaceOptions` 采样一条从出生地出发的球面大圆；这只定义地球为
/// 球体的几何，不处理椭球、地图投影或城市沿线。
///
/// 要求十曜齐全、各曜黄经与黄纬有限且黄纬在 `[-90, 90]`、GAST 有限、
/// 真黄赤交角在 `(0, 90)`、地点纬度有限且严格在 `(-90, 90)`、经度有限；
/// 不要求上升/中天、宫头、速度、相位或 GMST。不调用星历、不修改
/// `Chart`。不包含城市沿线、Parans、地图投影、恒星/虚点/中点线、盘面或
/// LAP。见 [ADR-0213](../../docs/adr/0213-western-local-space-lines.md)。
[[nodiscard]] std::expected<LocalSpaceSet, std::string>
local_space_lines(
    const Chart& chart,
    const LocalSpaceOptions& options = {});

/// Parans（同时成角）选项。
///
/// `max_abs_latitude_deg` 是事件地理纬度的绝对上限，须有限且在 `(0, 90)`
/// 内；默认 `89°`，与占星地理线的默认纬度上限一致。只返回
/// `|latitude| <= max_abs_latitude_deg` 的事件。
struct ParanOptions {
    double max_abs_latitude_deg = 89.0;
};

/// 一个 Parans（同时成角）事件。
///
/// `first_body` 按 `Body` 枚举顺序小于 `second_body`，`first_kind`/
/// `second_kind` 分别对应两颗星体的角型。至少一个角型是地平角
///（`Ascendant`/`Descendant`）；另一个可以是地平角或子午角
///（`Midheaven`/`ImumCoeli`）。`latitude_deg` 在 `(-90, 90)`，
/// `longitude_deg` 在东经为正的 `(-180, 180]`。
struct Paran {
    Body first_body = Body::Sun;
    AstrocartographyLineKind first_kind =
        AstrocartographyLineKind::Ascendant;
    Body second_body = Body::Moon;
    AstrocartographyLineKind second_kind =
        AstrocartographyLineKind::Descendant;
    double latitude_deg = 0.0;
    double longitude_deg = 0.0;
};

/// 十曜 Parans 结果；`parans` 按纬度、经度、星体枚举、角型枚举顺序排列。
struct ParanSet {
    double gast_deg = 0.0;
    double true_obliquity_deg = 0.0;
    double max_abs_latitude_deg = 0.0;
    std::vector<Paran> parans;
};

/// 由本命盘求十曜在给定时刻的 Parans（同时成角）地点。
///
/// 以 `Chart::bodies` 的视黄经/黄纬与真黄赤交角求日期真赤道视 RA/δ，再用
/// GAST 求地球固定坐标下的子午圈/地平圈。对两颗不同星体，求：
/// - 地平角（上升/下降）与另一星子午角（中天/天底）的交点；
/// - 两颗星体地平角（同时在地平线上）的交点。
///
/// 地平角采用几何地平高度 0°，不处理折射；事件按 `Body` 枚举对
/// `first_body < second_body` 规范化，并至少包含一个地平角。结果只保留
/// 纬度绝对值不超过 `options.max_abs_latitude_deg` 的事件，并按纬度、经度、
/// 星体与角型顺序排列。相同/对跖星体、天球极（`|δ| = 90`）以及地平体恰在
/// 子午圈（`H = 0°` 或 `180°`）的退化情形不产生事件。
///
/// 要求十曜齐全、黄经/黄纬有限且黄纬在 `[-90, 90]`、`orientation.gast_deg`
/// 有限、真黄赤交角在 `(0, 90)`；不要求本命地点、上升/中天、宫头、速度
/// 或 GMST，不调用星历、不修改 `Chart`；不包含城市沿线、地图投影、页面或
/// LAP。见
/// [ADR-0214](../../docs/adr/0214-western-parans.md)。
[[nodiscard]] std::expected<ParanSet, std::string>
parans(const Chart& chart,
       const ParanOptions& options = {});

/// 一个与经度无关的 Parans 纬度带（整条纬线）。
///
/// 以本命时刻十曜的日期真赤道视 RA/δ 为固定星位，在某个地方视恒星时
/// 下两星同时位于各自角型时，适合的地理纬度；经度（地方视恒星时）被
/// 消去，因此该纬度表示整圈经度上的一条纬线，与 GAST/经度无关。
/// `first_body` 按 `Body` 枚举顺序小于 `second_body`；`first_kind`/
/// `second_kind` 分别对应两颗星体，至少一个角型是地平角
///（`Ascendant`/`Descendant`）；`latitude_deg` 在 `(-90, 90)` 且
/// `|latitude_deg| <= max_abs_latitude_deg`。
struct ParanLatitudeBand {
    Body first_body = Body::Sun;
    AstrocartographyLineKind first_kind =
        AstrocartographyLineKind::Ascendant;
    Body second_body = Body::Moon;
    AstrocartographyLineKind second_kind =
        AstrocartographyLineKind::Descendant;
    double latitude_deg = 0.0;
};

/// 十曜 Parans 纬度带结果；`bands` 按纬度、星体枚举、角型枚举顺序排列。
struct ParanLatitudeBandSet {
    double true_obliquity_deg = 0.0;
    double max_abs_latitude_deg = 0.0;
    std::vector<ParanLatitudeBand> bands;
};

/// 由本命盘求与经度无关的十曜 Parans 纬度带。
///
/// 只读取 `Chart::bodies` 的视黄经/黄纬与真黄赤交角求真赤道视 RA/δ；
/// 不读取 GAST、地点、上升/中天、宫头、速度或 GMST，也不返回经度。
/// 角型组合与求法与 `parans` 相同：地平角×子午角与地平角×地平角两类，
/// 至少含一个地平角，`first_body < second_body` 按 `Body` 枚举规范化；
/// 地平高度固定为几何 0°，不处理折射。纬度只由赤经差与赤纬决定，
/// 因而对整圈经度成立：同一纬度上存在某个地方视恒星时使两星同时成角；
/// 这与 `parans` 固定本命时刻得到的 (纬度, 经度) 交点不同，但两者纬度
/// 集合一致。
///
/// 相同/对跖星体、天球极（`|δ| = 90`）以及地平体恰在子午圈（`H = 0°`
/// 或 `180°`）的退化情形不产生纬度带；选项、缺曜、非有限黄经/黄纬、
/// 黄纬越界或非法真黄赤交角返回带 `paran latitude bands` 上下文的错误。
/// 要求十曜齐全、黄经/黄纬有限且黄纬在 `[-90, 90]`、真黄赤交角在
/// `(0, 90)`；不要求 `orientation.gast_deg` 有限。不调用星历、不修改
/// `Chart`；不包含城市沿线、地图投影、出生地邻域/时间窗筛选、页面或
/// LAP。见
/// [ADR-0261](../../docs/adr/0261-western-parans-latitude-bands.md)。
[[nodiscard]] std::expected<ParanLatitudeBandSet, std::string>
paran_latitude_bands(const Chart& chart,
                     const ParanOptions& options = {});

/// Parans 纬度带出生地筛选选项。
///
/// `bands` 与 `paran_latitude_bands` 的选项相同（`max_abs_latitude_deg`
/// 默认 89°）。`orb_deg` 是地点纬度到各纬度带的容许差，默认 1.0°
/// （Parans 常见的近似纬度带宽度），须有限且在 `[0, 180)` 内；只匹配
/// `|band.latitude_deg - place.latitude_deg| <= orb_deg` 的带。
struct ParanLatitudeProximityOptions {
    ParanOptions bands{};
    double orb_deg = 1.0;
};

/// 一个地点到一条 Parans 纬度带的匹配。
///
/// `band` 是命中的纬度带；`distance_deg` 是地点到整条纬线的最小
/// 球面角距，等于 `|band.latitude_deg - location.latitude_deg|`（沿
/// 子午线）；`nearest_point` 是纬线上距地点最近的点（纬度取带纬度、
/// 经度取地点经度）；`band_index` 是 `paran_latitude_bands` 结果中
/// 该带的下标。
struct ParanLatitudeProximity {
    ParanLatitudeBand band{};
    double distance_deg = 0.0;
    GeoLocation nearest_point{};
    std::size_t band_index = 0;
};

/// 单个地点的 Parans 纬度带匹配结果。
struct ParanLatitudePlaceProximity {
    GeoLocation location{};
    std::vector<ParanLatitudeProximity> matches;
};

/// Parans 纬度带出生地筛选结果。
///
/// `places` 与输入地点顺序相同；每个地点的 `matches` 按距离升序，距离
/// 相同时保持 `paran_latitude_bands` 的纬度/星体/角型顺序。
/// `true_obliquity_deg`、`max_abs_latitude_deg` 与 `orb_deg` 回显本次
/// 采用的参数；`band_count` 是参与匹配的纬度带总数。
struct ParanLatitudeProximitySet {
    double true_obliquity_deg = 0.0;
    double max_abs_latitude_deg = 0.0;
    double orb_deg = 0.0;
    std::size_t band_count = 0;
    std::vector<ParanLatitudePlaceProximity> places;
};

/// 对调用方给出的地点列表，筛选其纬度容差内的 Parans 纬度带。
///
/// 纬度带由 `paran_latitude_bands(chart, options.bands)` 生成；不读取
/// GAST、星历或 `Chart` 的地方/时间/角度/宫头/速度，不修改 `Chart`；
/// 不要求 `orientation.gast_deg` 有限。地点纬度须有限且严格在
/// `(-90, 90)`、经度须有限；`places` 为空时仍校验 `Chart` 与选项并
/// 返回空 `places`（`band_count` 仍为纬度带总数）。距离按球面纬线的
/// 最短角距计算，等于两纬度之差的绝对值；`nearest_point` 取地点同
/// 经度的带纬度点。选项非法、缺曜、黄经/黄纬非有限、黄纬越界、真黄
/// 赤交角非法或地点无效时返回带 `paran latitude proximities` 上下文的
/// 错误。不包含城市名/库、地图投影、时间窗、恒星/虚点/中点参与、
/// 页面或 LAP。见
/// [ADR-0263](../../docs/adr/0263-western-paran-latitude-proximities.md)。
[[nodiscard]] std::expected<ParanLatitudeProximitySet, std::string>
paran_latitude_proximities(
    const Chart& chart,
    const std::vector<GeoLocation>& places,
    const ParanLatitudeProximityOptions& options = {});

/// 主限（primary directions）的目标角点。
enum class PrimaryDirectionTarget : std::uint8_t {
    Midheaven,   ///< 中天
    ImumCoeli,   ///< 天底
    Ascendant,   ///< 上升
    Descendant,  ///< 下降
};

/// 主限角点名称（“中天”“天底”“上升”“下降”）；未知枚举值为空。
[[nodiscard]] std::string_view primary_direction_target_name(
    PrimaryDirectionTarget target) noexcept;

/// 主限使用的星体坐标。
enum class PrimaryDirectionFrame : std::uint8_t {
    /// 星体实际视黄经与视黄纬（in mundo，默认）。
    InMundo,
    /// 星体视黄经投影到黄道，黄纬视为 0（in zodiaco）。
    InZodiaco,
};

/// 主限坐标名称（“实际位置”“黄道投影”）；未知枚举值为空。
[[nodiscard]] std::string_view primary_direction_frame_name(
    PrimaryDirectionFrame frame) noexcept;

/// 主限弧/年换算的时间键。
enum class PrimaryDirectionTimeKey : std::uint8_t {
    /// Ptolemy 键：1° 弧 = 1 年。
    Ptolemy,
    /// Naibod 键：1 年 = 太阳平均日运动（按 365.2422 天的回归年，
    /// 360°/365.2422 天 ≈ 0.9856473°，即 59′08.33″）。
    Naibod,
    /// Cardan 键：1 年 = 59′12″ 弧（0.986666…°，即 74/75°）。
    Cardan,
};

/// 主限时间键名称（“Ptolemy 键”“Naibod 键”“Cardan 键”）；未知枚举值为空。
[[nodiscard]] std::string_view primary_direction_time_key_name(
    PrimaryDirectionTimeKey key) noexcept;

/// 主限时间键对应的每年弧长（度）：Ptolemy 为 `1.0`，Naibod 为
/// `360 / 365.2422`（约 `0.9856473`，59′08.33″），Cardan 为 `59′12″`
/// （`0.986666…`，即 74/75）；未知枚举值返回 `0.0`。
[[nodiscard]] double primary_direction_arc_deg_per_year(
    PrimaryDirectionTimeKey key) noexcept;

/// 主限弧方向选项。
///
/// `arc_deg_per_year` 是每年对应的赤道弧长，须有限且大于 0。默认 `1.0`
/// 是 Ptolemy 键（1° = 1 年）；Naibod 键通常用 `0.9856`（约 59′08″ = 1 年），
/// Cardan 键用 `59′12″`（约 `0.9867` = 1 年），也可显式传入其他正数。
/// `year_days` 是符号年龄换算为 TDB 天的回归年
/// 长度，须有限且大于 0，默认 `365.2422`。`frame` 选择星体坐标：默认
/// `InMundo` 使用视黄经与视黄纬；`InZodiaco` 只用视黄经（黄纬视为 0），
/// 求该黄道投影点到四角点的弧。本函数不做星历时刻搜索，返回的 `jd_tdb`
/// 是两个时间键算术映射结果，不是实际天象时刻。
struct PrimaryDirectionOptions {
    double arc_deg_per_year = 1.0;
    double year_days = 365.2422;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
};

/// 按时间键构造主限选项：`arc_deg_per_year` 取该键速率，`year_days` 与
/// `frame` 保持默认（365.2422、`InMundo`）；调用方仍可覆盖各字段。未知
/// 枚举值得到速率 `0.0`，交由各主限 API 校验报错。不读取星历、不修改
/// 任何输入。
[[nodiscard]] PrimaryDirectionOptions
primary_direction_options_for_time_key(
    PrimaryDirectionTimeKey key) noexcept;

/// 界限绕行（circumambulations through the bounds）起推点（释放点）。
enum class CircumambulationOrigin : std::uint8_t {
    Ascendant,
    Midheaven,
    Explicit,
};

/// 界限绕行的赤道推进坐标量度方式（in zodiaco，界边界黄纬取 0）。
enum class CircumambulationMeasure : std::uint8_t {
    /// 斜升 OA = RA − asin(tan φ · tan δ)：Ascendant/Explicit 起点，
    /// 对应东方地平线依次升起各界边界（黄道顺序升度）。
    ObliqueAscension,
    /// 赤经 RA：Midheaven 起点，按过中天恒星时量度（与地理纬度无关）。
    RightAscension,
};

/// 界限绕行选项：把释放点通过各界限推进的赤道弧按主限时间键折为年龄区间。
///
/// 与 `term_distribution` 的纯黄经线性分布不同，本函数按周日运动下黄道
/// 各度依次升起（斜升 OA）或过中天（赤经 RA）的赤道时间量度：同一黄道宽
/// 度的界在不同位置可对应更多或更少的年数。所有推进事件 in zodiaco 计算
/// （黄纬 β=0）。时间键默认 Ptolemy（1° = 1 年），Naibod/Cardan 及自定义
/// `arc_deg_per_year`（非空时覆盖 `time_key`）均可；`year_days` 用于把年龄
/// 折算为 TDB 天（算术映射，不是星历时刻搜索）。`max_years` 默认 80 岁，
/// 须在 `(0, 1200]` 内，末段在该年龄精确截断。`converse = true` 沿反向周日
/// 运动方向量度，但年龄与日期仍从出生向人生未来递增。
struct CircumambulationOptions {
    TermSystem terms = TermSystem::Egyptian;
    CircumambulationOrigin origin = CircumambulationOrigin::Ascendant;
    double start_longitude_deg = 0.0;
    PrimaryDirectionTimeKey time_key = PrimaryDirectionTimeKey::Ptolemy;
    std::optional<double> arc_deg_per_year = std::nullopt;
    double year_days = 365.2422;
    bool converse = false;
    double max_years = 80.0;
};

/// 界限绕行的一段时主区间；相邻段首尾年龄、累计赤道弧与黄经端点严格衔接。
struct CircumambulationPeriod {
    std::uint8_t sign_index = 0;
    ClassicalRuler ruler = ClassicalRuler::Jupiter;
    /// 本段相对出生推进的累计赤道弧（度），跨圈可大于 360。
    double start_arc_deg = 0.0;
    double end_arc_deg = 0.0;
    /// 本段起始与结束推进位置的黄经（度，[0,360)）；非末段端点为界边界黄经，
    /// 首段起点为起推点黄经，末段终点按累计弧在黄道推进方向精确反解。
    double start_longitude_deg = 0.0;
    double end_longitude_deg = 0.0;
    double start_years = 0.0;
    double end_years = 0.0;
    double start_jd_tdb = 0.0;
    double end_jd_tdb = 0.0;
};

struct CircumambulationSet {
    double natal_jd_tdb = 0.0;
    double origin_longitude_deg = 0.0;
    CircumambulationMeasure measure =
        CircumambulationMeasure::ObliqueAscension;
    /// 起推点在推进坐标中的位置（OA 或 RA，归一 [0,360)）。
    double origin_coordinate_deg = 0.0;
    CircumambulationOptions options;
    std::vector<CircumambulationPeriod> periods;
};

/// 计算界限绕行（circumambulations through the bounds）时主区间。
///
/// 取 12 星座 × 5 段共 60 段界（`TermSystem`）：direct 时第 i 段的进入边界
/// 为该段起点黄经 `lo`，converse 时为该段终点黄经 `hi`（使越过该边界后进入
/// 黄经减小方向的段 i）。出生时首段主星取起推点黄经所在段（左闭右开
/// `[lo, hi)`），随后每命中一个推进顺序在前的可升进入边界（相对起推点
/// 赤道弧非零）切换为该边界对应段主星；极圈内不升起（|tan φ tan δ| > 1）
/// 的边界不产生独立升起事件而自然并入相邻区间。起推点本身无法求推进坐标
/// 或全部边界不可升时报错。
/// 不调用星历、不修改 `Chart`；非法参数返回带 `circumambulation` 前缀的错误。
/// 见 [ADR-0560](../../docs/adr/0560-western-circumambulations-through-bounds.md)。
[[nodiscard]] std::expected<CircumambulationSet, std::string>
circumambulations(const Chart& chart,
                  const CircumambulationOptions& options = {});

/// 一颗星体到四角点之一的主限弧方向。
///
/// `direct_arc_deg` 为沿日周运动方向（地方视恒星时增加方向）的弧，
/// `converse_arc_deg` 为反方向的弧；两者均在 `[0, 360)`。除出生时精确
/// 成相（两条弧均为 0）外，二者之和为 360°。1e-9° 内的弧视为出生时
/// 精确。`direct_years` 非负、`converse_years` 非正（精确时均为 0）；
/// `direct_jd_tdb` /
/// `converse_jd_tdb` 以 `options.arc_deg_per_year` 与 `options.year_days`
/// 映射，逆向方向可早于本命。
struct PrimaryDirection {
    Body body = Body::Sun;
    PrimaryDirectionTarget target =
        PrimaryDirectionTarget::Midheaven;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 主限结果：本命时刻、RAMC、采用的时间键参数与 40 条星体→角点弧。
struct PrimaryDirectionSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    std::vector<PrimaryDirection> directions;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
};

/// 本命盘的十曜至四角点主限结果。
///
/// `directions` 按 `kBodyOrder` 排列星体，每个星体内按
/// `PrimaryDirectionTarget` 枚举顺序排列，固定 40 条；`ramc_deg` 是地方
/// 视恒星时（RAMC，[0,360)）；`frame` 回显采用的坐标。`direct_arc_deg`
/// 的定义是：
/// - 中天：`RA - RAMC`；
/// - 天底：`RA - (RAMC + 180°)`；
/// - 上升：`OA - (RAMC + 90°)`；
/// - 下降：`OD - (RAMC + 270°)`；
/// 其中 `RA`/`δ` 由星体视黄经、视黄纬与日期真黄赤交角求日期真赤道坐标，
/// `AD = asin(tan φ tan δ)`（φ 为本命地理纬度），`OA = RA - AD`、
/// `OD = RA + AD`。`options.frame` 为 `InMundo`（默认）时使用星体实际
/// 视黄纬，得到星体本身到达四角点的 in-mundo 日周弧；为 `InZodiaco` 时
/// 只用视黄经（黄纬视为 0），得到黄道投影点到四角点的 in-zodiaco 弧。
/// 不要求本命宫头或上升/中天，不调用星历、不修改 `Chart`。
/// `InMundo` 需要十曜齐全且黄经/黄纬有限；`InZodiaco` 只读取视黄经
/// （黄纬可为非有限值而不影响结果）。两种模式都要求本命时刻与地理经度
/// 有限、地理纬度在 `(-90,90)`、GAST 有限、真黄赤交角在 `(0,90)`；
/// 每颗星体的 `tan φ tan δ` 须落在 `[-1,1]`（否则该星体不能在本命纬度
/// 升落）。选项、坐标、极圈或结果溢出时返回错误，错误带
/// `primary directions` 上下文。不包含行星至行星主限（另由
/// `primary_directions_between_bodies` 提供 Placidus 比例半日弧）、
/// 平行/反平行、半日弧/极球法的其他体系、其他主限时间键、解释文本、
/// 页面或 LAP。见
/// [ADR-0255](../../docs/adr/0255-western-primary-direction-in-zodiaco.md)。
[[nodiscard]] std::expected<PrimaryDirectionSet, std::string>
primary_directions(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// 一颗星体至另一颗星体的 Placidus 比例半日弧主限弧。
///
/// `significator`（推动星）与 `promissor`（受推星）均为十曜之一且互不
/// 相同。每颗星先按本命时刻求赤道 RA/δ、斜升差
/// `AD = asin(tan φ tan δ)`、日半弧 `DSA = 90° + AD` 与夜半弧
/// `NSA = 90° − AD`，再以 `H = RAMC − RA` 判定其所在半天：`|H| < DSA`
/// 为地平线上（取 `SA = DSA`、子午距 `MD = |H|`，即到上中天的赤道
/// 距离），否则地平线下（取 `SA = NSA`、`MD = 180° − |H|`，即到下中天
/// 的赤道距离）。正向弧采用 Placidus 比例半日弧公式：
/// `SA(significator) : MD(significator) = SA(promissor) : second`，
/// `second = SA(promissor) × MD(significator) / SA(significator)`，
/// `direct_arc_deg = |second − MD(promissor)|`；逆向弧交换两星：
/// `converse_arc_deg = |MD(significator) − SA(significator) ×
/// MD(promissor) / SA(promissor)|`，也等于 `promissor` 至
/// `significator` 的正向弧。两条弧均在 `[0, 180]` 度；除退化情形外
/// 二者不互补（与星体至角点的日周弧不同）。
/// `direct_years` 非负、`converse_years` 非正（精确时均为 0），
/// `direct_jd_tdb`/`converse_jd_tdb` 以 `options.arc_deg_per_year` 与
/// `options.year_days` 映射，逆向方向可早于本命。
struct PrimaryDirectionBetween {
    Body significator = Body::Sun;
    Body promissor = Body::Moon;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 十曜两两主限结果。
///
/// `directions` 按 `kBodyOrder` 排列 significator、再按 `kBodyOrder`
/// 排列 promissor 并跳过同一星体，固定 90 条；`ramc_deg` 是地方视恒星时
/// （`[0,360)`）；`frame` 回显采用的坐标。
struct PrimaryDirectionBetweenSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionBetween> directions;
};

/// 由本命盘求十曜之间的 Placidus 比例半日弧主限弧。
///
/// 采用与 `primary_directions` 相同的时间键选项（默认 1°/年、365.2422
/// 天/年）与坐标选项：`options.frame` 为 `InMundo`（默认）时使用星体
/// 实际视黄纬，为 `InZodiaco` 时只用视黄经（黄纬视为 0，即黄道投影下的
/// 比例半日弧主限）。公式、半弧与子午距定义见
/// `PrimaryDirectionBetween`；`direct_arc_deg(significator, promissor)`
/// 与 `converse_arc_deg` 分别按上面的正向与交换规则计算，全部弧保持在
/// `[0,180]`。1e-9° 内的弧视为 0（年与日期同样为 0）。
///
/// 不要求本命宫头或上升/中天，不调用星历、不修改 `Chart`、不写入相位
/// 或盘项。需要本命时刻、GAST 与地理经度有限、地理纬度在 `(-90,90)`、
/// 真黄赤交角在 `(0,90)`；十曜齐全；`InMundo` 需要黄经与黄纬有限且
/// 黄纬在 `[-90,90]`，`InZodiaco` 只读取视黄经（黄纬可为非有限值）。
/// 每颗星体的 `tan φ tan δ` 须落在 `[-1,1]`，天球极（`|δ| = 90`）与
/// 不能在本命纬度升落的星体返回错误；选项、坐标、缺曜、极圈或时间键
/// 映射溢出也返回错误，错误带 `primary directions between bodies`
/// 上下文。不包含星体至角点（见 `primary_directions`）、平行/反平行、
/// 半日弧/极球法的其他体系或方向点、其他主限时间键、解释文本、页面
/// 或 LAP。见
/// [ADR-0264](../../docs/adr/0264-western-primary-direction-between-bodies.md)。
[[nodiscard]] std::expected<PrimaryDirectionBetweenSet, std::string>
primary_directions_between_bodies(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// 一颗星体至另一颗星体的 Regiomontanus 极球法主限弧。
///
/// 与 `PrimaryDirectionBetween` 的 Placidus 比例半日弧不同，Regiomontanus
/// 极球法先在每颗星所在的位置圈（经过该星与南北地平点的大圆）上取该圈的
/// 带符号极高度 `P`：把南地平点（赤经等于本命 RAMC、赤纬为 `φ−90°`）与
/// 该星的赤道单位向量叉乘，所得向量归一化后其 Z 分量的反正弦即 `P`。
/// 再以同一 `P` 求两星的斜升坐标
/// `W_P(x) = RA_x − asin(tan P · tan δ_x)`（归一到 `[0,360)`）。直接弧为
/// `normalize(W_{P_sig}(promissor) − W_{P_sig}(significator))`，逆向弧交换
/// 两星角色。两条弧均在 `[0,360)` 度，1e-9° 内视为 0；与
/// `PrimaryDirectionBetween` 不同，二者不必互补，也不折叠到 `[0,180]`。
/// `direct_years` 非负、`converse_years` 非正（精确时均为 0）；
/// `direct_jd_tdb`/`converse_jd_tdb` 以 `options.arc_deg_per_year` 与
/// `options.year_days` 映射，逆向方向可早于本命。
struct PrimaryDirectionRegiomontanusBetween {
    Body significator = Body::Sun;
    Body promissor = Body::Moon;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// Regiomontanus 极球法星体间主限结果。
///
/// `directions` 按 `kBodyOrder` 排列 significator、再按 `kBodyOrder`
/// 排列 promissor 并跳过同一星体，固定 90 条；`ramc_deg` 是地方视恒星时
/// （`[0,360)`）；`frame` 回显采用的坐标。
struct PrimaryDirectionRegiomontanusSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionRegiomontanusBetween> directions;
};

/// 由本命盘求十曜之间的 Regiomontanus 极球法主限弧。
///
/// 采用与 `primary_directions_between_bodies` 相同的时间键与坐标选项：
/// `frame` 为 `InMundo`（默认）时使用星体实际视黄纬，为 `InZodiaco` 时
/// 只用视黄经（黄纬视为 0）。公式、极高度与范围见
/// `PrimaryDirectionRegiomontanusBetween`。
///
/// 不要求本命宫头或上升/中天，不调用星历、不修改 `Chart`。需要本命时刻、
/// GAST 与地理经度有限、地理纬度在 `(-90,90)`、真黄赤交角在 `(0,90)`；
/// 十曜齐全；`InMundo` 需要黄经与黄纬有限且黄纬在 `[-90,90]`，
/// `InZodiaco` 只读取视黄经（黄纬可为非有限值）。每颗星不得位于南北
/// 地平点上（否则其位置圈不唯一）；对每个相关极高度，两星的
/// `tan P · tan δ` 须落在 `[-1,1]`，否则返回错误。选项、坐标、缺曜、
/// 极圈或时间键映射溢出也返回错误，错误带
/// `Regiomontanus primary directions between bodies` 上下文。不包含星体至
/// 角点（见 `primary_directions`）、宫头、方向点、半日弧的其他体系、
/// 解释文本、页面或 LAP。见
/// [ADR-0522](../../docs/adr/0522-western-regiomontanus-primary-directions.md)。
[[nodiscard]] std::expected<PrimaryDirectionRegiomontanusSet, std::string>
primary_directions_between_bodies_regiomontanus(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// Meridian（子午法）十曜之间的一条主限弧。
///
/// 位置圈为时圈（hour circle，过南北天极），两星同位置当且仅当赤经
/// 相同。字段含义与 `PrimaryDirectionRegiomontanusBetween` 相同，但
/// Meridian 的直接/逆向弧分别为 `normalize(RA_p − RA_s)` 与
/// `normalize(RA_s − RA_p)`（除精确重合为 0 外互补为 360°）。
struct PrimaryDirectionMeridianBetween {
    Body significator = Body::Sun;
    Body promissor = Body::Moon;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// Meridian（子午法）星体间主限结果；字段与排列顺序同
/// `PrimaryDirectionRegiomontanusSet`（固定 90 条）。
struct PrimaryDirectionMeridianSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionMeridianBetween> directions;
};

/// 求十曜之间的 Meridian（子午法）主限弧。
///
/// 位置点即赤经 RA；`InMundo` 用实际视黄纬、`InZodiaco` 黄纬视为 0；
/// 时间键与 TDB 映射复用 `PrimaryDirectionOptions`。不读取宫头/角度、
/// 不调用星历、不修改 `Chart`。需要十曜黄经（`InMundo` 还需黄纬）有限、
/// 地理纬度在 `(-90,90)`、本命 TDB/GAST/经度有限、真黄赤交角在 `(0,90)`；
/// 不做半天弧检查，高纬与极圈仍可计算（天球极点除外）。失败返回带
/// `Meridian primary directions between bodies` 上下文的错误。不含
/// 其他方向点、其他体系、页面或 LAP。见
/// [ADR-0551](../../docs/adr/0551-western-meridian-topocentric-koch-directions.md)。
[[nodiscard]] std::expected<PrimaryDirectionMeridianSet, std::string>
primary_directions_between_bodies_meridian(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// Topocentric（可变斜升圈法）十曜之间的一条主限弧；字段含义与
/// `PrimaryDirectionRegiomontanusBetween` 相同。
struct PrimaryDirectionTopocentricBetween {
    Body significator = Body::Sun;
    Body promissor = Body::Moon;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// Topocentric 星体间主限结果；字段与排列顺序同
/// `PrimaryDirectionRegiomontanusSet`（固定 90 条）。
struct PrimaryDirectionTopocentricSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionTopocentricBetween> directions;
};

/// 求十曜之间的 Topocentric（可变斜升圈）主限弧。
///
/// 位置圈为可变斜升圈，极高度 `P_s` 满足
/// `tan P_s = sgn · tan φ · (MD_s / SA_s)`，其中 `r = MD/SA` 按地平线上下
/// 分别取 `|H|/DSA` 与 `(180°−|H|)/NSA`（与 Placidus 相同，取 `0..1`），
/// `sgn` 在 `sin(RA_s − RAMC) ≥ 0`（东侧）取 `+1`、否则 `-1`；斜升坐标
/// `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`，直接弧为
/// `normalize(W_{P_s}(promissor) − W_{P_s}(significator))`，逆向弧交换
/// 角色；两弧均在 `[0,360)`，不必互补。需要与 Placidus 相同的半天弧前提
/// （每颗星在本命纬度可升落，`tan φ tan δ ∈ [-1,1]`，半弧非退化）以及
/// 所有相关极下的 `tan P · tan δ ∈ [-1,1]`。错误带
/// `Topocentric primary directions between bodies` 上下文。不含其他
/// 方向点、其他体系、页面或 LAP。见
/// [ADR-0551](../../docs/adr/0551-western-meridian-topocentric-koch-directions.md)。
[[nodiscard]] std::expected<PrimaryDirectionTopocentricSet, std::string>
primary_directions_between_bodies_topocentric(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// Koch（出生地法）十曜之间的一条主限弧；字段含义与
/// `PrimaryDirectionRegiomontanusBetween` 相同。
struct PrimaryDirectionKochBetween {
    Body significator = Body::Sun;
    Body promissor = Body::Moon;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// Koch 星体间主限结果；字段与排列顺序同
/// `PrimaryDirectionRegiomontanusSet`（固定 90 条）。
struct PrimaryDirectionKochSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionKochBetween> directions;
};

/// 求十曜之间的 Koch（斜升圈/斜降圈）主限弧。
///
/// 位置圈极高度 `P_s = φ`（东侧 significator，`sin(RA_s − RAMC) ≥ 0`）
/// 或 `P_s = −φ`（西侧 significator）；斜升坐标
/// `W_{P_s}(x) = RA_x − asin(tan P_s · tan δ_x)`，东侧即斜升 OA、西侧即
/// 斜降 OD。直接弧为 `normalize(W_{P_s}(promissor) − W_{P_s}(significator))`
/// （东侧 `normalize(OA_p − OA_s)`、西侧 `normalize(OD_p − OD_s)`），逆向弧
/// 交换角色；两弧均在 `[0,360)`。要求每颗星在本命纬度可升落
/// （`tan φ tan δ ∈ [-1,1]`）。错误带
/// `Koch primary directions between bodies` 上下文。不含其他方向点、
/// 其他体系、页面或 LAP。见
/// [ADR-0551](../../docs/adr/0551-western-meridian-topocentric-koch-directions.md)。
[[nodiscard]] std::expected<PrimaryDirectionKochSet, std::string>
primary_directions_between_bodies_koch(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// Meridian 十曜至十二宫头主限条目（宫头方向点取宫头黄经、黄纬 0，不设
/// 角宫特例）；字段含义同 `PrimaryDirectionCusp`。
struct PrimaryDirectionMeridianCusp {
    Body body = Body::Sun;
    std::uint8_t cusp = 1;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

struct PrimaryDirectionMeridianCuspSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionMeridianCusp> directions;
};

/// Topocentric 十曜至十二宫头条目与结果；规则同上。
struct PrimaryDirectionTopocentricCusp {
    Body body = Body::Sun;
    std::uint8_t cusp = 1;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

struct PrimaryDirectionTopocentricCuspSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionTopocentricCusp> directions;
};

/// Koch 十曜至十二宫头条目与结果；规则同上。
struct PrimaryDirectionKochCusp {
    Body body = Body::Sun;
    std::uint8_t cusp = 1;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

struct PrimaryDirectionKochCuspSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionKochCusp> directions;
};

/// 十曜至十二宫头的 Meridian 主限：宫头方向点取
/// `chart.houses.cusp_longitudes_deg[cusp-1]`（黄纬 0，须 12 个均有限），
/// significator 为十曜；direct 为 `normalize(RA_cusp − RA_s)`、converse 为
/// `normalize(RA_s − RA_cusp)`。固定 120 条（`kBodyOrder` 外循环、cusp
/// 1..12 内循环）；错误前缀 `Meridian primary directions to house cusps`。
[[nodiscard]] std::expected<PrimaryDirectionMeridianCuspSet, std::string>
primary_directions_to_house_cusps_meridian(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// 十曜至十二宫头的 Topocentric 主限：significator 极 `P_s` 与星体间相同，
/// 宫头点 `(RA_c, δ_c)`（黄纬 0）在该极下求 `W`；direct 为
/// `normalize(W_{P_s}(cusp) − W_{P_s}(s))`，converse 在宫头位置点自身极
/// `P_c` 下为 `normalize(W_{P_c}(s) − W_{P_c}(cusp))`。错误前缀
/// `Topocentric primary directions to house cusps`。
[[nodiscard]] std::expected<PrimaryDirectionTopocentricCuspSet, std::string>
primary_directions_to_house_cusps_topocentric(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// 十曜至十二宫头的 Koch 主限：significator 与宫头的位置圈极均按各自
/// 东西侧取 `±φ`（东侧 φ、西侧 −φ），对应 `OA`/`OD` 坐标求正逆弧；宫头
/// 与星体一样须 `tan P · tan δ ∈ [-1,1]`。错误前缀
/// `Koch primary directions to house cusps`。
[[nodiscard]] std::expected<PrimaryDirectionKochCuspSet, std::string>
primary_directions_to_house_cusps_koch(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// Meridian/Topocentric/Koch 十曜至七赫尔墨斯点主限条目：星体为 significator、
/// 七赫尔墨斯点为方向点（黄经取 `hermetic_lots`，黄纬一律视为 0，不设特例）。
/// 几何规则与 `primary_directions_to_house_cusps_meridian`/`_topocentric`/`_koch`
/// 完全一致，仅把 12 个宫头目标换成 7 个赫尔墨斯点。见 ADR-0563。
struct PrimaryDirectionMeridianLot {
    Body body = Body::Sun;
    LotKind lot = LotKind::Fortune;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

struct PrimaryDirectionMeridianLotSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionMeridianLot> directions;
};

struct PrimaryDirectionTopocentricLot {
    Body body = Body::Sun;
    LotKind lot = LotKind::Fortune;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

struct PrimaryDirectionTopocentricLotSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionTopocentricLot> directions;
};

struct PrimaryDirectionKochLot {
    Body body = Body::Sun;
    LotKind lot = LotKind::Fortune;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

struct PrimaryDirectionKochLotSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionKochLot> directions;
};

/// 十曜至七赫尔墨斯点的 Meridian 主限：direct = normalize(RA_lot − RA_s)、
/// converse = normalize(RA_s − RA_lot)，固定 70 条（`kBodyOrder` 外循环、
/// `LotKind` 福/精神/爱欲/必然/勇气/胜利/复仇内循环）；错误前缀
/// `Meridian primary directions to hermetic lots`。
[[nodiscard]] std::expected<PrimaryDirectionMeridianLotSet, std::string>
primary_directions_to_hermetic_lots_meridian(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// 十曜至七赫尔墨斯点的 Topocentric 主限：direct 在 significator 极 `P_s` 下
/// 取 `normalize(W_{P_s}(lot) − W_{P_s}(s))`，converse 在点自身极 `P_lot` 下取
/// `normalize(W_{P_lot}(s) − W_{P_lot}(lot))`；错误前缀
/// `Topocentric primary directions to hermetic lots`。
[[nodiscard]] std::expected<PrimaryDirectionTopocentricLotSet, std::string>
primary_directions_to_hermetic_lots_topocentric(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// 十曜至七赫尔墨斯点的 Koch 主限：星体与方向点位置圈极均按各自东西侧取
/// `±φ`，对应 `OA`/`OD` 求正逆弧，规则与宫头版同源；错误前缀
/// `Koch primary directions to hermetic lots`。
[[nodiscard]] std::expected<PrimaryDirectionKochLotSet, std::string>
primary_directions_to_hermetic_lots_koch(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// Meridian/Topocentric/Koch 十曜至四辅助点主限条目：方向点取
/// `auxiliary_points(chart)`（宿命点、反宿命点、东升点=赤道上升点、西降点，
/// 黄纬一律视为 0），几何规则与 ADR-0555 宫头版及 ADR-0563 七点版一致。
struct PrimaryDirectionMeridianAuxiliaryPoint {
    Body body = Body::Sun;
    AuxiliaryPointKind point = AuxiliaryPointKind::Vertex;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

struct PrimaryDirectionMeridianAuxiliaryPointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionMeridianAuxiliaryPoint> directions;
};

struct PrimaryDirectionTopocentricAuxiliaryPoint {
    Body body = Body::Sun;
    AuxiliaryPointKind point = AuxiliaryPointKind::Vertex;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

struct PrimaryDirectionTopocentricAuxiliaryPointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionTopocentricAuxiliaryPoint> directions;
};

struct PrimaryDirectionKochAuxiliaryPoint {
    Body body = Body::Sun;
    AuxiliaryPointKind point = AuxiliaryPointKind::Vertex;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

struct PrimaryDirectionKochAuxiliaryPointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionKochAuxiliaryPoint> directions;
};

/// 十曜至四辅助点的 Meridian 主限：固定 40 条（`kBodyOrder` 外循环、
/// `AuxiliaryPointKind` 顺序内循环）；错误前缀
/// `Meridian primary directions to auxiliary points`。
[[nodiscard]] std::expected<PrimaryDirectionMeridianAuxiliaryPointSet, std::string>
primary_directions_to_auxiliary_points_meridian(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// 十曜至四辅助点的 Topocentric 主限；错误前缀
/// `Topocentric primary directions to auxiliary points`。
[[nodiscard]] std::expected<PrimaryDirectionTopocentricAuxiliaryPointSet, std::string>
primary_directions_to_auxiliary_points_topocentric(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// 十曜至四辅助点的 Koch 主限；错误前缀
/// `Koch primary directions to auxiliary points`。
[[nodiscard]] std::expected<PrimaryDirectionKochAuxiliaryPointSet, std::string>
primary_directions_to_auxiliary_points_koch(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// Meridian/Topocentric/Koch 十曜至十曜映点与对映点主限：方向点取
/// `antiscion_positions(chart)` 前 10 项（十曜来源，不含 Asc/MC）的映点与对映点黄经，
/// 黄纬恒为 0；固定 200 条（`body` 按 `kBodyOrder`、`source` 按 `kBodyOrder`、
/// `kind` 按映点/对映点内循环），几何与 ADR-0555/0563/0564 同源。见 ADR-0565。
struct PrimaryDirectionMeridianAntiscionPoint {
    Body body = Body::Sun;
    Body source = Body::Sun;
    AntiscionKind kind = AntiscionKind::Antiscion;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

struct PrimaryDirectionMeridianAntiscionPointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionMeridianAntiscionPoint> directions;
};

struct PrimaryDirectionTopocentricAntiscionPoint {
    Body body = Body::Sun;
    Body source = Body::Sun;
    AntiscionKind kind = AntiscionKind::Antiscion;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

struct PrimaryDirectionTopocentricAntiscionPointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionTopocentricAntiscionPoint> directions;
};

struct PrimaryDirectionKochAntiscionPoint {
    Body body = Body::Sun;
    Body source = Body::Sun;
    AntiscionKind kind = AntiscionKind::Antiscion;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

struct PrimaryDirectionKochAntiscionPointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionKochAntiscionPoint> directions;
};


/// 十曜至十曜映点与对映点的 Meridian 主限（赤经差，高纬可算）；固定 200 条，含星体到
/// 自身映点与对映点的方向；错误前缀 `Meridian primary directions to antiscia`。
[[nodiscard]] std::expected<PrimaryDirectionMeridianAntiscionPointSet, std::string>
primary_directions_to_antiscia_meridian(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// 十曜至十曜映点与对映点的 Topocentric 主限（significator 极与点自身极下 `W` 求正逆弧）；固定 200 条，含星体到
/// 自身映点与对映点的方向；错误前缀 `Topocentric primary directions to antiscia`。
[[nodiscard]] std::expected<PrimaryDirectionTopocentricAntiscionPointSet, std::string>
primary_directions_to_antiscia_topocentric(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// 十曜至十曜映点与对映点的 Koch 主限（东西侧 `±φ` 极下 `W` 求正逆弧）；固定 200 条，含星体到
/// 自身映点与对映点的方向；错误前缀 `Koch primary directions to antiscia`。
[[nodiscard]] std::expected<PrimaryDirectionKochAntiscionPointSet, std::string>
primary_directions_to_antiscia_koch(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// Meridian/Topocentric/Koch 十曜至本命中点主限（66 对 × direct/opposite 共 132 个
/// 方向点，固定 1320 条，排序 body → 中点对（chart_midpoints 顺序）→ direct/opposite）。
struct PrimaryDirectionMeridianMidpoint {
    Body body = Body::Sun;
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

struct PrimaryDirectionMeridianMidpointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionMeridianMidpoint> directions;
};

struct PrimaryDirectionTopocentricMidpoint {
    Body body = Body::Sun;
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

struct PrimaryDirectionTopocentricMidpointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionTopocentricMidpoint> directions;
};

struct PrimaryDirectionKochMidpoint {
    Body body = Body::Sun;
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

struct PrimaryDirectionKochMidpointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionKochMidpoint> directions;
};

/// 三体系十曜至本命中点主限：方向点取 `chart_midpoints` 的 direct/opposite
/// 黄经（黄纬恒 0），继承 `chart_midpoints` 前提；任一中点方向点或星体在
/// 对应主限极/斜升坐标下无定义时整体报错（不静默跳过）。见 ADR-0566。
[[nodiscard]] std::expected<PrimaryDirectionMeridianMidpointSet, std::string>
primary_directions_to_midpoints_meridian(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

[[nodiscard]] std::expected<PrimaryDirectionTopocentricMidpointSet, std::string>
primary_directions_to_midpoints_topocentric(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

[[nodiscard]] std::expected<PrimaryDirectionKochMidpointSet, std::string>
primary_directions_to_midpoints_koch(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// Meridian/Topocentric/Koch 十曜至十二宫头映点与对映点主限（24 个方向点，
/// 固定 240 条，排序 body → house(1..12) → kind（映点/对映点））。见 ADR-0567。
struct PrimaryDirectionMeridianHouseCuspAntiscion {
    Body body = Body::Sun;
    std::uint8_t house = 1;
    AntiscionKind kind = AntiscionKind::Antiscion;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

struct PrimaryDirectionMeridianHouseCuspAntiscionSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionMeridianHouseCuspAntiscion> directions;
};

struct PrimaryDirectionTopocentricHouseCuspAntiscion {
    Body body = Body::Sun;
    std::uint8_t house = 1;
    AntiscionKind kind = AntiscionKind::Antiscion;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

struct PrimaryDirectionTopocentricHouseCuspAntiscionSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionTopocentricHouseCuspAntiscion> directions;
};

struct PrimaryDirectionKochHouseCuspAntiscion {
    Body body = Body::Sun;
    std::uint8_t house = 1;
    AntiscionKind kind = AntiscionKind::Antiscion;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

struct PrimaryDirectionKochHouseCuspAntiscionSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionKochHouseCuspAntiscion> directions;
};

/// 方向点取 `house_cusp_antiscia` 十二宫头的映点/对映点黄经（黄纬 0），几何与
/// 宫头/映点版一致；含宫头 1（上升）与 10（中天）映点（按宫头来源报告）。
[[nodiscard]] std::expected<PrimaryDirectionMeridianHouseCuspAntiscionSet, std::string>
primary_directions_to_house_cusp_antiscia_meridian(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

[[nodiscard]] std::expected<PrimaryDirectionTopocentricHouseCuspAntiscionSet, std::string>
primary_directions_to_house_cusp_antiscia_topocentric(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

[[nodiscard]] std::expected<PrimaryDirectionKochHouseCuspAntiscionSet, std::string>
primary_directions_to_house_cusp_antiscia_koch(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// Meridian/Topocentric/Koch 十曜至扩展中点主限（含七赫尔墨斯点的 19 锚点 171 对，
/// direct/opposite 共 342 个方向点，固定 3420 条）。见 ADR-0568。
struct PrimaryDirectionMeridianExtendedMidpoint {
    Body body = Body::Sun;
    ExtendedMidpointAnchor first = ExtendedMidpointAnchor::Sun;
    ExtendedMidpointAnchor second = ExtendedMidpointAnchor::Moon;
    bool opposite = false;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

struct PrimaryDirectionMeridianExtendedMidpointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionMeridianExtendedMidpoint> directions;
};

struct PrimaryDirectionTopocentricExtendedMidpoint {
    Body body = Body::Sun;
    ExtendedMidpointAnchor first = ExtendedMidpointAnchor::Sun;
    ExtendedMidpointAnchor second = ExtendedMidpointAnchor::Moon;
    bool opposite = false;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

struct PrimaryDirectionTopocentricExtendedMidpointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionTopocentricExtendedMidpoint> directions;
};

struct PrimaryDirectionKochExtendedMidpoint {
    Body body = Body::Sun;
    ExtendedMidpointAnchor first = ExtendedMidpointAnchor::Sun;
    ExtendedMidpointAnchor second = ExtendedMidpointAnchor::Moon;
    bool opposite = false;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

struct PrimaryDirectionKochExtendedMidpointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionKochExtendedMidpoint> directions;
};

/// 方向点取 `chart_midpoints_extended` 的 direct/opposite 黄经（黄纬恒 0），排序
/// `body` → 中点对顺序 → direct/opposite；几何与三体系宫头版一致。
[[nodiscard]] std::expected<PrimaryDirectionMeridianExtendedMidpointSet, std::string>
primary_directions_to_extended_midpoints_meridian(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

[[nodiscard]] std::expected<PrimaryDirectionTopocentricExtendedMidpointSet, std::string>
primary_directions_to_extended_midpoints_topocentric(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

[[nodiscard]] std::expected<PrimaryDirectionKochExtendedMidpointSet, std::string>
primary_directions_to_extended_midpoints_koch(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// Meridian/Topocentric/Koch 十曜至六月球虚点主限（方向点取 `lunar_point_positions`
/// 六点黄经且黄纬 0，固定 60 条，回显 `node_model`）。见 ADR-0569。
struct PrimaryDirectionMeridianLunarPoint {
    Body body = Body::Sun;
    LunarPointKind point = LunarPointKind::NorthNode;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

struct PrimaryDirectionMeridianLunarPointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    NodeModel node_model = NodeModel::TrueNode;
    std::vector<PrimaryDirectionMeridianLunarPoint> directions;
};

struct PrimaryDirectionTopocentricLunarPoint {
    Body body = Body::Sun;
    LunarPointKind point = LunarPointKind::NorthNode;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

struct PrimaryDirectionTopocentricLunarPointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    NodeModel node_model = NodeModel::TrueNode;
    std::vector<PrimaryDirectionTopocentricLunarPoint> directions;
};

struct PrimaryDirectionKochLunarPoint {
    Body body = Body::Sun;
    LunarPointKind point = LunarPointKind::NorthNode;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

struct PrimaryDirectionKochLunarPointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    NodeModel node_model = NodeModel::TrueNode;
    std::vector<PrimaryDirectionKochLunarPoint> directions;
};

/// 方向点取 `lunar_point_positions(provider, jd_tdb, houses, node_model)` 六点黄经（北交点、
/// 南交点、平莉莉丝、真莉莉丝、平近地点、真近地点），黄纬恒为 0；仅求虚点时调用 provider。
[[nodiscard]] std::expected<PrimaryDirectionMeridianLunarPointSet, std::string>
primary_directions_to_lunar_points_meridian(
    const EphemerisProvider& provider,
    const Chart& chart,
    NodeModel node_model,
    const PrimaryDirectionOptions& options = {});

[[nodiscard]] std::expected<PrimaryDirectionTopocentricLunarPointSet, std::string>
primary_directions_to_lunar_points_topocentric(
    const EphemerisProvider& provider,
    const Chart& chart,
    NodeModel node_model,
    const PrimaryDirectionOptions& options = {});

[[nodiscard]] std::expected<PrimaryDirectionKochLunarPointSet, std::string>
primary_directions_to_lunar_points_koch(
    const EphemerisProvider& provider,
    const Chart& chart,
    NodeModel node_model,
    const PrimaryDirectionOptions& options = {});

/// 主限黄道平行族的类型。
enum class PrimaryDirectionParallelKind : std::uint8_t {
    /// 平行：等效黄道度数取源星赤纬（同号）。
    Parallel,
    /// 反平行：等效黄道度数取源星赤纬的相反数。
    ContraParallel,
};

/// 主限黄道平行族名称（“平行”“反平行”）；未知枚举值为空。
[[nodiscard]] std::string_view
primary_direction_parallel_kind_name(
    PrimaryDirectionParallelKind kind) noexcept;

/// 一颗星体向另一颗星体的黄道平行/反平行点的一条主限弧。
///
/// `significator` 为被推动星，`promissor` 为提供赤纬的源星，`kind` 为
/// 平行或反平行；`target_longitude_deg` 是满足
/// `sin δ = sin ε · sin λ`（黄纬视为 0，ε 为本命日期真黄赤交角）的等效
/// 黄道度数，`target_declination_deg` 为该黄道度数按日期真赤道坐标求得
/// 的赤纬。每个源赤纬可能有两个等效黄道度数（至点处合并为一个），
/// 每条记录对应一个度数解。弧把该黄道度数作为受推点，按与
/// `PrimaryDirectionBetween` 相同的 Placidus 比例半日弧求法计算：
/// 被推动星与受推点各自求 `AD = asin(tan φ tan δ)`、日/夜半弧
/// `DSA = 90° + AD`/`NSA = 90° − AD` 与到所在半天子午线的子午距
/// `MD`，再取
/// `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
/// `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；两条弧均在
/// `[0, 180]`，`direct_years` 非负、`converse_years` 非正（精确时均为
/// 0），日期按同一时间键映射。
struct PrimaryDirectionParallel {
    Body significator = Body::Sun;
    Body promissor = Body::Moon;
    PrimaryDirectionParallelKind kind =
        PrimaryDirectionParallelKind::Parallel;
    double target_longitude_deg = 0.0;
    double target_declination_deg = 0.0;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 十曜两两黄道平行/反平行主限结果。
///
/// `directions` 按 `kBodyOrder` 排列 `significator`、再按 `kBodyOrder`
/// 排列 `promissor` 并跳过同一星体，再按 `Parallel`、`ContraParallel`
/// 枚举序，最后按 `target_longitude_deg` 升序；每个有序对与类型最多
/// 两条（等效黄道度数的两个解）。`ramc_deg` 为地方视恒星时，`frame`
/// 回显采用的坐标口径。
struct PrimaryDirectionParallelSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionParallel> directions;
};

/// 由本命盘求十曜两两之间的黄道平行/反平行主限弧。
///
/// 采用 `PrimaryDirectionOptions` 的时间键与坐标选项（默认 1°/年、
/// 365.2422 天/年、`InMundo`）。`options.frame = InMundo`（默认）时，
/// 源星赤纬由十曜实际视黄经与视黄纬求得的日期真赤道坐标给出，被推动
/// 星用其实际黄纬求半日弧；`options.frame = InZodiaco` 时，源星与被
/// 推动星都把黄纬视为 0，只用视黄经。无论哪种口径，等效黄道度数都按
/// `sin δ_目标 = sin ε · sin λ`（目标黄纬为 0）求：平行取
/// `δ_目标 = +δ_源`、反平行取 `δ_目标 = −δ_源`，通常得到两个黄道度数
/// （至点处合并为一个），并分别以该黄道度数作为受推点用 Placidus
/// 比例半日弧求正向/逆向弧。
///
/// 源星 `|δ_源|` 大于黄赤交角时没有等赤纬黄道度数，该条目跳过；某等效
/// 黄道度数在本命纬度不能升落或半天弧退化时，该解跳过。其余校验与
/// `primary_directions_between_bodies` 相同：选项（速率、年长、`frame`）、
/// 本命时刻、GAST、真黄赤交角、地理位置非法，十曜缺失，必要黄经/
/// 黄纬非有限、黄纬越界，或任一颗星体（作为被推动星的候选）的半日弧
/// 无法计算时返回带 `primary directions zodiacal parallels` 上下文的
/// 错误。不包含世界平行（Placidian mundane parallel）、rapt parallel、
/// Regiomontanus 等其他半日弧体系、恒星或虚点作为源星/被推动星、
/// 其他时间键、解释文本、页面或 LAP；不修改 `Chart`、既有主限 API、
/// 盘种或界面。见
/// [ADR-0309](../../docs/adr/0309-western-primary-direction-zodiacal-parallels.md)。
[[nodiscard]] std::expected<PrimaryDirectionParallelSet, std::string>
primary_directions_zodiacal_parallels(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// 一颗星体至一个宫头的主限弧。
///
/// `cusp` 为宫头编号 1..12（1 = 上升、4 = 天底、7 = 下降、10 = 中天）。
/// 四角宫头沿用 `primary_directions` 的 RA/OA/OD 目标法，结果与
/// `primary_directions` 同一星体同一角点一致；其余八个宫头
/// （2、3、5、6、8、9、11、12）按
/// `chart.houses.cusp_longitudes_deg[cusp-1]`（黄纬视为 0）作为受推点，
/// 用与 `PrimaryDirectionBetween` 相同的 Placidus 比例半日弧求
/// `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
/// `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`。四角宫头的弧在
/// `[0,360)`，非零时 `direct + converse = 360°`；其余宫头的正逆弧在
/// `[0,180]` 且通常不互补。1e-9° 内的弧视为 0；`direct_years` 非负、
/// `converse_years` 非正（精确时均为 0），日期按同一时间键映射。
struct PrimaryDirectionCusp {
    Body body = Body::Sun;
    /// 宫头编号 1..12。
    std::uint8_t cusp = 1;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 十曜至十二宫头的主限结果。
///
/// `directions` 按 `kBodyOrder` 排列星体、每个星体内按宫头编号 1..12
/// 排列，固定 120 条；`ramc_deg` 为地方视恒星时；`frame` 回显采用的
/// 坐标口径。
struct PrimaryDirectionCuspSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionCusp> directions;
};

/// 由本命盘求十曜至十二宫头的主限弧。
///
/// 四角宫头（1/4/7/10）直接沿用 `primary_directions` 的对应结果
/// （1=上升、4=天底、7=下降、10=中天），不读取 `houses` 中这四个宫头的
/// 黄经；其余八个宫头读取 `houses.cusp_longitudes_deg` 的黄经并视为
/// 黄纬 0，按 Placidus 比例半日弧求正逆弧。`options.frame` 决定星体自身
/// 坐标的口径（`InMundo` 用视黄纬、`InZodiaco` 黄纬视为 0），宫头坐标
/// 始终是黄道上的度数。
///
/// 需要 `primary_directions` 的全部前提（选项、本命时刻、GAST、真黄赤
/// 交角、地理位置、十曜坐标与可升落条件等）；八个非角宫头的黄经须
/// 有限且其半天弧/子午距可计算；任一条不满足时返回带
/// `primary directions to house cusps` 上下文的错误。四角宫头以外的
/// 宫头黄经非有限、非有限结果同样报错。不包含行星至行星、平行/反平行、
/// 其他方向点（恒星、虚点、中点、阿拉伯点）、其他时间键、解释文本、
/// 页面或 LAP；不调用星历、不修改 `Chart`、既有主限 API、盘种或界面。
/// 见 [ADR-0310](../../docs/adr/0310-western-primary-direction-house-cusps.md)。
[[nodiscard]] std::expected<PrimaryDirectionCuspSet, std::string>
primary_directions_to_house_cusps(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// 一颗星体至一个宫头的 Regiomontanus 极球法主限弧。
///
/// 四角宫头（1/4/7/10）沿用 `primary_directions` 的 RA/OA/OD 目标法，
/// 结果与 `primary_directions` 同一星体同一角点一致；其余八个宫头
/// （2、3、5、6、8、9、11、12）以 `chart.houses.cusp_longitudes_deg[cusp-1]`
/// （黄纬视为 0）为 promissor、星体为 significator，按 Regiomontanus
/// 极球法求弧：星体与宫头各自先求位置圈的带符号极高度
/// `P = asin(Q_z/|Q|)`，再以
/// `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`，直接弧为
/// `normalize(W_{P_body}(cusp) − W_{P_body}(body))`，逆向弧为
/// `normalize(W_{P_cusp}(body) − W_{P_cusp}(cusp))`。两弧均在 `[0,360)`，
/// 不必互补；四角宫头的弧在 `[0,360)`，非零时正逆互补为 360°。
/// 1e-9° 内的弧视为 0；`direct_years` 非负、`converse_years` 非正
/// （精确时均为 0），日期按同一时间键映射。
struct PrimaryDirectionRegiomontanusCusp {
    Body body = Body::Sun;
    /// 宫头编号 1..12。
    std::uint8_t cusp = 1;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 十曜至十二宫头的 Regiomontanus 极球法主限结果。
///
/// `directions` 按 `kBodyOrder` 排列星体、每个星体内按宫头编号 1..12
/// 排列，固定 120 条；`ramc_deg` 为地方视恒星时；`frame` 回显采用的
/// 坐标口径。
struct PrimaryDirectionRegiomontanusCuspSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionRegiomontanusCusp> directions;
};

/// 由本命盘求十曜至十二宫头的 Regiomontanus 极球法主限弧。
///
/// 采用与 `primary_directions_to_house_cusps` 相同的时间键与坐标选项：
/// `frame` 决定星体坐标口径（`InMundo` 用视黄纬，`InZodiaco` 黄纬视为 0），
/// 宫头始终是黄道上的点。四角宫头直接沿用 `primary_directions` 的对应
/// 结果，不读取 `houses` 中这四个宫头的黄经；其余八个宫头读取
/// `chart.houses.cusp_longitudes_deg` 的黄经并视为黄纬 0。
///
/// 需要 `primary_directions` 的全部前提（选项、本命时刻、GAST、真黄赤
/// 交角、地理位置、十曜坐标与可升落条件等）；非角宫头黄经须有限；
/// 十曜与非角宫头的位置圈极及其对相关星体/宫头的斜升坐标须有定义，
/// 任一不满足时返回错误，错误带
/// `Regiomontanus primary directions to house cusps` 上下文。
/// 不读取速度、`Chart::aspects` 或 GMST；不调用星历、不修改 `Chart`、
/// 既有主限 API、盘种或界面。不包含行星至行星、平行/反平行、其他方向点
/// （恒星、虚点、中点、阿拉伯点）、其他时间键、解释文本、页面或 LAP。见
/// [ADR-0523](../../docs/adr/0523-western-regiomontanus-house-cusps.md)。
[[nodiscard]] std::expected<PrimaryDirectionRegiomontanusCuspSet, std::string>
primary_directions_to_house_cusps_regiomontanus(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// 一颗星体（受推星）到另一颗星体（参照星）的 Placidian rapt parallel 弧。
///
/// `promissor` 是公开公式中的 “planet applying to the angle”，即被推动
/// 接近子午圈的星；`significator` 是取作固定参照的星；两者互不相同。
/// 本结构不是赤纬平行（另见 `primary_directions_zodiacal_parallels`），
/// 也不是世界平行（mundane parallel）；它按两星半日弧联合运动的
/// rapt parallel 口径计算：
/// - 直接弧：取两星各自的当前半天弧 `SA`（地平线上 `DSA = 90° + AD`、
///   地平线下 `NSA = 90° − AD`）与 `promissor` 到所在半天子午线的
///   子午距 `MD`；若两星分处地平线上下，先把 `significator` 的赤经移到
///   对宫；`ΔRA` 为 `promissor` 赤经与该处理后赤经的最小角距，
///   `secondary = ΔRA × SA_p / (SA_p + SA_s)`，弧为
///   `|MD_p − secondary|`；
/// - 逆向弧：`promissor` 取相反半天弧（地平线上用 `NSA`、下方用 `DSA`）
///   与 `180° − MD_p`；`ΔRA` 取顺行差 `(RA_s − RA_p) mod 360`（不做
///   对宫调整）；`secondary' = ΔRA × SA'_p / (SA'_p + SA_s)`，弧为
///   `|(180° − MD_p) − secondary'|`；`significator` 仍用其当前半天弧；
/// 两条弧均在 `[0,180]`，1e-9° 内视为 0；`direct_years` 非负、
/// `converse_years` 非正（精确时均为 0），日期按同一时间键映射。
struct PrimaryDirectionRaptParallel {
    Body promissor = Body::Sun;
    Body significator = Body::Moon;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 十曜两两 rapt parallel 主限结果。
///
/// `directions` 按 `kBodyOrder` 排列 `promissor`、再按 `kBodyOrder`
/// 排列 `significator` 并跳过同一星体，固定 90 条；`ramc_deg` 为地方
/// 视恒星时；`frame` 回显采用的坐标口径。
struct PrimaryDirectionRaptParallelSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionRaptParallel> directions;
};

/// 由本命盘求十曜两两之间的 Placidian rapt parallel 主限弧。
///
/// 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）。
/// `options.frame` 决定十曜坐标：`InMundo` 用实际视黄经与视黄纬，
/// `InZodiaco` 只用视黄经（黄纬视为 0）。`directions` 按 `promissor`
/// （`kBodyOrder`）、`significator`（`kBodyOrder`，跳过同一星体）排列，
/// 固定 90 条；每条的 `promissor` 与 `significator` 语义、`SA`/`MD`、
/// 地平线上下对赤经的对宫处理、逆向弧的相反半天弧与顺行差定义见
/// `PrimaryDirectionRaptParallel`。要求十曜齐全、本命时刻与地理经度有限、
/// 地理纬度在 `(-90,90)`、GAST 有限、真黄赤交角在 `(0,90)`；`InMundo`
/// 需要黄经/黄纬有限且黄纬在 `[-90,90]`；每颗星的 `tan φ tan δ` 须在
/// `[-1,1]`，天球极、不能升落、半天弧退化或 `MD` 越界时返回错误；
/// 选项非法、缺曜、非有限坐标或结果溢出同样返回带
/// `primary directions rapt parallels` 上下文的错误。不读取宫头、本命
/// 上升/中天、速度、`Chart::aspects` 或 GMST，不调用星历、不修改
/// `Chart`、既有主限 API、盘种或界面。不包含赤纬平行/反平行
/// （另见 `primary_directions_zodiacal_parallels`）、世界平行
/// （Placidian mundane parallel）、Regiomontanus 等其他体系、其他时间键、
/// 解释文本、页面或 LAP。见
/// [ADR-0312](../../docs/adr/0312-western-primary-direction-rapt-parallels.md)。
[[nodiscard]] std::expected<PrimaryDirectionRaptParallelSet, std::string>
primary_directions_rapt_parallels(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// 一颗星（被推动星）到另一颗星（固定参照星）所在子午圈镜像位置的
/// Placidian mundane parallel 直接/逆向弧。
///
/// `promissor` 是沿日周运动被推动的星，`significator` 固定在本命位置；
/// 两者互不相同。本结构不是赤纬平行/黄道平行（另见
/// `primary_directions_zodiacal_parallels`），也不是 rapt parallel
/// （另见 `primary_directions_rapt_parallels`）或世界反平行
/// （mundane contra-parallel）；它按公开的 Placidus 世界平行口径：
/// 两星到子午圈的归一化距离（该距离与各自半天弧之比）相等且位于
/// 子午圈两侧。以 `H = RAMC − RA`（有符号，落于 `(-180,180]`）、
/// 地平线上 `DSA = 90° + AD`、地平线下 `NSA = 90° − AD`：
/// - 归一化带符号子午比例 `f = sign(H) × MD / SA`，其中地平线上
///   `MD = |H|`、`SA = DSA`，地平线下 `MD = 180° − |H|`、
///   `SA = NSA`；`f ∈ [-1,1]`，东侧为负、西侧为正，`0` 在子午圈，
///   `±1` 在地平线；
/// - 参照星的 `t = −f_significator`；被推动星的平行位置为
///   `f_promissor = t`，在一个日周内有两个解：
///   `H_upper = t × DSA_promissor`（地平线上）与
///   `H_lower = signed(180° − t × NSA_promissor)`（地平线下）；
/// - 直接弧取沿 `H` 增加方向（日周顺行）到两个解的最小非负弧，逆向弧
///   取沿 `H` 减少方向到两个解的最小非负弧；两者各在 `[0,360)`，
///   1e-9° 内视为 0（通常至多 180°，仅参照星恰在地平线而两解合一
///   时可接近 360°）；`direct_years` 非负、`converse_years` 非正；
///   日期按同一时间键映射。
struct PrimaryDirectionMundaneParallel {
    Body promissor = Body::Sun;
    Body significator = Body::Moon;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 十曜两两 mundane parallel 主限结果。
///
/// `directions` 按 `kBodyOrder` 排列 `promissor`、再按 `kBodyOrder`
/// 排列 `significator` 并跳过同一星体，固定 90 条；`ramc_deg` 为地方
/// 视恒星时；`frame` 回显采用的坐标口径。
struct PrimaryDirectionMundaneParallelSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionMundaneParallel> directions;
};

/// 由本命盘求十曜两两之间的 Placidian mundane parallel 主限弧。
///
/// 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）。
/// `options.frame` 决定十曜坐标：`InMundo` 用实际视黄经与视黄纬，
/// `InZodiaco` 只用视黄经（黄纬视为 0）。`directions` 按 `promissor`
/// （`kBodyOrder`）、`significator`（`kBodyOrder`，跳过同一星体）排列，
/// 固定 90 条；每条的直接/逆向弧、归一化带符号子午比例与两种方位解见
/// `PrimaryDirectionMundaneParallel`。要求十曜齐全、本命时刻与地理经度
/// 有限、地理纬度在 `(-90,90)`、GAST 有限、真黄赤交角在 `(0,90)`；
/// `InMundo` 需要黄经/黄纬有限且黄纬在 `[-90,90]`；每颗星的
/// `tan φ tan δ` 须在 `[-1,1]`，天球极、不能升落、半天弧退化时返回
/// 错误；选项非法、缺曜、非有限坐标或结果非有限同样返回带
/// `primary directions mundane parallels` 上下文的错误。不读取宫头、
/// 本命上升/中天、速度、`Chart::aspects` 或 GMST，不调用星历、不修改
/// `Chart`、既有主限 API、盘种或界面。不包含世界反平行
/// （mundane contra-parallel）、rapt parallel（另见
/// `primary_directions_rapt_parallels`）、黄道平行/反平行
/// （另见 `primary_directions_zodiacal_parallels`）、Regiomontanus
/// 等其他体系、其他方向点（恒星、虚点、中点、阿拉伯点）、其他时间键、
/// 解释文本、页面或 LAP。见
/// [ADR-0313](../../docs/adr/0313-western-primary-direction-mundane-parallels.md)。
[[nodiscard]] std::expected<PrimaryDirectionMundaneParallelSet, std::string>
primary_directions_mundane_parallels(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// 一颗星（被推动星）到另一颗星（固定参照星）所在 Placidian mundane
/// contra-parallel（世界反平行）位置的直接/逆向主限弧。
///
/// 公开 Placidus 定义（Makransky 等）：两星位于子午圈同侧、地平线异侧，
/// 且各自到子午圈的距离与半天弧的比值 MD/SA 相等；与
/// `PrimaryDirectionMundaneParallel`（子午圈异侧、地平线同侧）相对。
/// 按 `H = RAMC − RA`（有符号，`(-180,180]`）、`DSA = 90° + AD`、
/// `NSA = 90° − AD`，归一化带符号比例 `f = sign(H) × MD / SA`（上方
/// MD=|H|、SA=DSA；下方 MD=180°−|H|、SA=NSA；f∈[-1,1]，东侧负、西侧
/// 正）。目标取 `f_promissor = f_significator`，并位于与参照星相反的地平
/// 线侧：参照星在上方时目标取下方解 `H_target = signed(180° −
/// f_significator × NSA_promissor)`；参照星在下方时取上方解
/// `H_target = f_significator × DSA_promissor`。直接弧为沿 H 增加方向到
/// 目标的最小非负弧，逆向弧为沿 H 减少方向的最小非负弧；`direct_years`
/// 非负、`converse_years` 非正，日期按同一时间键映射。不读取宫头、上升/
/// 中天、速度、`Chart::aspects` 或 GMST，不调用星历、不修改 `Chart`、
/// 既有主限 API、盘种或界面；不含 rapt parallel、mundane parallel（另见
/// `primary_directions_mundane_parallels`）、黄道平行/反平行、其他半日弧
/// 体系、其他方向点、其他时间键、解释文本、页面或 LAP。见 ADR-0415。
struct PrimaryDirectionMundaneContraParallel {
    Body promissor = Body::Sun;
    Body significator = Body::Moon;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 十曜两两 mundane contra-parallel 主限结果。
///
/// `directions` 按 `promissor` 的 `kBodyOrder`，再按 `significator` 的
/// `kBodyOrder` 并跳过同一星体排列，固定 90 条；`ramc_deg` 为地方视恒星
/// 时；`frame` 回显采用的坐标口径。
struct PrimaryDirectionMundaneContraParallelSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionMundaneContraParallel> directions;
};

/// 由本命盘求十曜两两之间的 Placidian mundane contra-parallel（世界反平行）
/// 主限弧。
///
/// 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）。
/// 校验、十曜齐全、`InMundo`/`InZodiaco` 坐标口径、半天弧退化与非有限
/// 结果处理与 `primary_directions_mundane_parallels` 相同；错误带
/// `primary directions mundane contra parallels` 上下文。`directions`
/// 固定 90 条，按 `promissor`（`kBodyOrder`）→`significator`
/// （`kBodyOrder`，跳过同一星体）排列；每条的直接/逆向弧、目标比例与
/// 半球规则见 `PrimaryDirectionMundaneContraParallel`。不读取宫头、上升/
/// 中天、速度、`Chart::aspects` 或 GMST，不调用星历、不修改 `Chart`、
/// 既有主限 API、盘种或界面。不包含 mundane parallel（另见
/// `primary_directions_mundane_parallels`）、rapt parallel、黄道平行/反
/// 平行、其他半日弧体系、其他方向点、其他时间键、解释文本、页面或 LAP。
/// 见 ADR-0415。
[[nodiscard]] std::expected<PrimaryDirectionMundaneContraParallelSet, std::string>
primary_directions_mundane_contra_parallels(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// 一颗星体至一个七赫尔墨斯点（含福点、精神点等）的主限弧。
///
/// 方向点取 `hermetic_lots(chart)` 的七个黄经，视为黄纬 0；星体与点的
/// 半天弧与子午距按 `PrimaryDirectionOptions::frame` 计算（`InMundo` 用
/// 星体实际视黄纬，`InZodiaco` 把星体黄纬视为 0；方向点始终黄纬 0）。
/// 与 `PrimaryDirectionCusp` 的非角宫头相同，按 Placidus 比例半日弧：
/// `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
/// `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；两条弧在
/// `[0,180]`，通常不互补，1e-9° 内视为 0；`direct_years` 非负、
/// `converse_years` 非正（精确时均为 0），日期按同一时间键映射。
struct PrimaryDirectionLot {
    Body body = Body::Sun;
    LotKind lot = LotKind::Fortune;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 十曜至七赫尔墨斯点的主限结果。
///
/// `directions` 按 `kBodyOrder` 排列星体、每个星体内按 `LotKind` 顺序
/// （福、精神、爱欲、必然、勇气、胜利、复仇）排列，固定 70 条；
/// `ramc_deg` 为地方视恒星时；`frame` 回显采用的坐标口径。
struct PrimaryDirectionLotSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionLot> directions;
};

/// 由本命盘求十曜至七赫尔墨斯点的主限弧。
///
/// 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）。
/// 需要 `primary_directions` 的全部前提（选项、本命时刻、GAST、真黄赤
/// 交角、地理位置、十曜坐标与可升落条件等）与 `hermetic_lots` 的全部
/// 前提（七古典行星、上升、宫头、地球定向、地点），二者错误原样带
/// `primary directions to hermetic lots` 上下文返回；七个方向点的半天弧/
/// 子午距与十曜的半天弧须可计算，否则带星体/点名报错。`directions` 按
/// `body`（`kBodyOrder`）、`lot`（`LotKind` 顺序）排列，固定 70 条。
/// 不读取速度、`Chart::aspects` 或 GMST，不调用星历、不修改 `Chart`、
/// 既有主限 API、盘种或界面。不包含恒星、虚点（交点/莉莉丝/近地点）、
/// 中点或其他阿拉伯点作为方向点、其他时间键、解释文本、页面或 LAP。
/// 见 [ADR-0314](../../docs/adr/0314-western-primary-direction-hermetic-lots.md)。
[[nodiscard]] std::expected<PrimaryDirectionLotSet, std::string>
primary_directions_to_hermetic_lots(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// 一颗星体至一个七赫尔墨斯点的 Regiomontanus 极球法主限弧。
///
/// 方向点取 `hermetic_lots(chart)` 的七个黄经，视为黄纬 0；星体为
/// significator、点为 promissor。星体与点各自先求位置圈的带符号极高度
/// `P = asin(Q_z/|Q|)`，再以
/// `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`，直接弧为
/// `normalize(W_{P_body}(lot) − W_{P_body}(body))`，逆向弧为
/// `normalize(W_{P_lot}(body) − W_{P_lot}(lot))`。两弧均在 `[0,360)`，
/// 不必互补；1e-9° 内的弧视为 0；`direct_years` 非负、`converse_years`
/// 非正（精确时均为 0），日期按同一时间键映射。
struct PrimaryDirectionRegiomontanusLot {
    Body body = Body::Sun;
    LotKind lot = LotKind::Fortune;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 十曜至七赫尔墨斯点的 Regiomontanus 极球法主限结果。
///
/// `directions` 按 `kBodyOrder` 排列星体、每个星体内按 `LotKind` 顺序
/// （福、精神、爱欲、必然、勇气、胜利、复仇）排列，固定 70 条；
/// `ramc_deg` 为地方视恒星时；`frame` 回显采用的坐标口径。
struct PrimaryDirectionRegiomontanusLotSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionRegiomontanusLot> directions;
};

/// 由本命盘求十曜至七赫尔墨斯点的 Regiomontanus 极球法主限弧。
///
/// 采用与 `primary_directions_to_hermetic_lots` 相同的时间键与坐标选项：
/// `frame` 决定星体坐标口径（`InMundo` 用视黄纬，`InZodiaco` 黄纬视为 0），
/// 方向点始终是黄道上的点（黄纬 0）。
///
/// 需要 `primary_directions` 的全部前提与 `hermetic_lots` 的全部前提
/// （七古典行星、上升点、宫头、地球定向、地点）；七点黄经须有限；十曜
/// 与七点的位置圈极及对相关星体/点的斜升坐标须有定义，任一不满足时
/// 返回带 `Regiomontanus primary directions to hermetic lots` 上下文的
/// 错误。不读取速度、`Chart::aspects` 或 GMST；不调用星历、不修改
/// `Chart`、既有主限 API、盘种或界面。不包含恒星、虚点、中点或其他
/// 阿拉伯点作为方向点、其他半日弧体系、其他时间键、解释文本、页面或
/// LAP。见
/// [ADR-0525](../../docs/adr/0525-western-regiomontanus-hermetic-lots.md)。
[[nodiscard]] std::expected<PrimaryDirectionRegiomontanusLotSet, std::string>
primary_directions_to_hermetic_lots_regiomontanus(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// 一颗星体至一个辅助点（宿命点、反宿命点、东升点、西降点）的主限弧。
///
/// 方向点取 `auxiliary_points(chart)` 的四个黄经，视为黄纬 0；星体与
/// 点的半天弧与子午距按 `PrimaryDirectionOptions::frame` 计算（`InMundo`
/// 用星体实际视黄纬，`InZodiaco` 把星体黄纬视为 0；方向点始终黄纬 0）。
/// 与 `PrimaryDirectionCusp` 的非角宫头、`PrimaryDirectionLot` 相同，
/// 按 Placidus 比例半日弧：
/// `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
/// `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；两条弧在
/// `[0,180]`，通常不互补，1e-9° 内视为 0；`direct_years` 非负、
/// `converse_years` 非正（精确时均为 0），日期按同一时间键映射。
struct PrimaryDirectionAuxiliaryPoint {
    Body body = Body::Sun;
    AuxiliaryPointKind point = AuxiliaryPointKind::Vertex;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 十曜至四辅助点的主限结果。
///
/// `directions` 按 `kBodyOrder` 排列星体、每个星体内按 `AuxiliaryPointKind`
/// 顺序（宿命点、反宿命点、东升点、西降点）排列，固定 40 条；
/// `ramc_deg` 为地方视恒星时；`frame` 回显采用的坐标口径。
struct PrimaryDirectionAuxiliaryPointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionAuxiliaryPoint> directions;
};

/// 由本命盘求十曜至四辅助点的主限弧。
///
/// 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）。
/// 需要 `primary_directions` 的全部前提与 `auxiliary_points` 的全部前提
/// （GAST、真黄赤交角、地点与有限宫头；宿命点在主垂圈交点恰落天顶/天底
/// 时报错），二者错误原样带 `primary directions to auxiliary points`
/// 上下文返回；四个方向点的半天弧/子午距与十曜的半天弧须可计算，否则
/// 带星体/点名报错。`directions` 按 `body`（`kBodyOrder`）、`point`
/// （`AuxiliaryPointKind` 顺序）排列，固定 40 条。不读取速度、
/// `Chart::aspects` 或 GMST，不调用星历、不修改 `Chart`、既有主限 API、
/// 盘种或界面。不包含恒星、月球交点/莉莉丝/近地点、七赫尔墨斯点、
/// 中点或其他阿拉伯点作为方向点、其他时间键、解释文本、页面或 LAP。
/// 见 [ADR-0315](../../docs/adr/0315-western-primary-direction-auxiliary-points.md)。
[[nodiscard]] std::expected<PrimaryDirectionAuxiliaryPointSet, std::string>
primary_directions_to_auxiliary_points(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// 一颗星体至一个四辅助点的 Regiomontanus 极球法主限弧。
///
/// 方向点取 `auxiliary_points(chart)` 的四个黄经（宿命点、反宿命点、
/// 东升点、西降点），视为黄纬 0；星体为 significator、点为 promissor。
/// 星体与点各自先求位置圈的带符号极高度 `P = asin(Q_z/|Q|)`，再以
/// `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`，直接弧为
/// `normalize(W_{P_body}(point) − W_{P_body}(body))`，逆向弧为
/// `normalize(W_{P_point}(body) − W_{P_point}(point))`。两弧均在
/// `[0,360)`，不必互补；1e-9° 内的弧视为 0；`direct_years` 非负、
/// `converse_years` 非正（精确时均为 0），日期按同一时间键映射。
struct PrimaryDirectionRegiomontanusAuxiliaryPoint {
    Body body = Body::Sun;
    AuxiliaryPointKind point = AuxiliaryPointKind::Vertex;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 十曜至四辅助点的 Regiomontanus 极球法主限结果。
///
/// `directions` 按 `kBodyOrder` 排列星体、每个星体内按
/// `AuxiliaryPointKind` 顺序（宿命点、反宿命点、东升点、西降点）排列，
/// 固定 40 条；`ramc_deg` 为地方视恒星时；`frame` 回显采用的坐标口径。
struct PrimaryDirectionRegiomontanusAuxiliaryPointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionRegiomontanusAuxiliaryPoint> directions;
};

/// 由本命盘求十曜至四辅助点的 Regiomontanus 极球法主限弧。
///
/// 采用与 `primary_directions_to_auxiliary_points` 相同的时间键与坐标
/// 选项：`frame` 决定星体坐标口径（`InMundo` 用视黄纬，`InZodiaco`
/// 黄纬视为 0），方向点始终是黄道上的点（黄纬 0）。
///
/// 需要 `primary_directions` 的全部前提与 `auxiliary_points` 的全部前提
/// （GAST、真黄赤交角、地点与有限宫头；宿命点在主垂圈交点恰落天顶/天底
/// 时报错）；四辅助点黄经须有限；十曜与四点的位置圈极及对相关星体/点
/// 的斜升坐标须有定义，任一不满足时返回带
/// `Regiomontanus primary directions to auxiliary points` 上下文的错误。
/// 不读取速度、`Chart::aspects` 或 GMST；不调用星历、不修改 `Chart`、
/// 既有主限 API、盘种或界面。不包含恒星、虚点、中点、七赫尔墨斯点、
/// 其他阿拉伯点或方向点、其他半日弧体系、其他时间键、解释文本、页面或
/// LAP。见
/// [ADR-0526](../../docs/adr/0526-western-regiomontanus-auxiliary-points.md)。
[[nodiscard]] std::expected<
    PrimaryDirectionRegiomontanusAuxiliaryPointSet, std::string>
primary_directions_to_auxiliary_points_regiomontanus(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// 一颗星体至一个映点或对映点的主限弧。
///
/// 方向点取 `antiscion_positions(chart)` 中十曜的映点与对映点黄经，视为
/// 黄纬 0；`body` 为目标星体（significator），`source` 为映点来源星，
/// `kind` 区分映点与对映点。星体与方向点的半天弧与子午距按
/// `PrimaryDirectionOptions::frame` 计算（`InMundo` 用星体实际视黄纬，
/// `InZodiaco` 把星体黄纬视为 0；方向点始终黄纬 0），与
/// `PrimaryDirectionCusp` 的非角宫头、`PrimaryDirectionLot` 与
/// `PrimaryDirectionAuxiliaryPoint` 相同，按 Placidus 比例半日弧：
/// `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
/// `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；两条弧在
/// `[0,180]`，通常不互补，1e-9° 内视为 0；`direct_years` 非负、
/// `converse_years` 非正（精确时均为 0），日期按同一时间键映射。
struct PrimaryDirectionAntiscionPoint {
    Body body = Body::Sun;
    Body source = Body::Sun;
    AntiscionKind kind = AntiscionKind::Antiscion;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 十曜至十曜映点与对映点的主限结果。
///
/// `directions` 按 `body`（`kBodyOrder`）、`source`（`kBodyOrder`）、
/// `kind`（映点、对映点）排列，固定 200 条（含星体到自身映点与对映点的
/// 方向）；`ramc_deg` 为地方视恒星时；`frame` 回显采用的坐标口径。
struct PrimaryDirectionAntiscionPointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionAntiscionPoint> directions;
};

/// 由本命盘求十曜至十曜映点与对映点的主限弧。
///
/// 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）。
/// 需要 `primary_directions` 的全部前提与 `antiscion_positions` 的全部前提
/// （十曜与上升/中天黄经有限、十二宫头有限）；二者错误原样带
/// `primary directions to antiscia` 上下文返回；方向点半天弧/子午距与
/// 十曜半天弧须可计算，否则带星体名报错。`directions` 按 `body`、
/// `source`、`kind` 排列，固定 200 条，含星体到自身映点与对映点的方向。
/// 不读取速度、`Chart::aspects` 或 GMST，不调用星历、不修改 `Chart`、
/// 既有主限 API、盘种或界面。不包含上升/中天映点、恒星、月球虚点、
/// 七赫尔墨斯点、中点或其他阿拉伯点作为方向点、其他时间键、解释文本、
/// 页面或 LAP。
/// 见 [ADR-0426](../../docs/adr/0426-western-primary-direction-antiscia.md)。
[[nodiscard]] std::expected<PrimaryDirectionAntiscionPointSet, std::string>
primary_directions_to_antiscia(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// 一颗星体至一个映点或对映点的 Regiomontanus 极球法主限弧。
///
/// 方向点取 `antiscion_positions(chart)` 中十曜的映点与对映点黄经，视为
/// 黄纬 0；`body` 为目标星体（significator），`source` 为映点来源星，
/// `kind` 区分映点与对映点。星体为 significator、方向点为 promissor：
/// 星体与点各自先求位置圈的带符号极高度 `P = asin(Q_z/|Q|)`，再以
/// `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`，直接弧为
/// `normalize(W_{P_body}(point) − W_{P_body}(body))`，逆向弧为
/// `normalize(W_{P_point}(body) − W_{P_point}(point))`。两弧均在
/// `[0,360)`，不必互补；1e-9° 内的弧视为 0；`direct_years` 非负、
/// `converse_years` 非正（精确时均为 0），日期按同一时间键映射。
struct PrimaryDirectionRegiomontanusAntiscionPoint {
    Body body = Body::Sun;
    Body source = Body::Sun;
    AntiscionKind kind = AntiscionKind::Antiscion;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 十曜至十曜映点与对映点的 Regiomontanus 极球法主限结果。
///
/// `directions` 按 `body`（`kBodyOrder`）、`source`（`kBodyOrder`）、
/// `kind`（映点、对映点）排列，固定 200 条（含星体到自身映点与对映点的
/// 方向）；`ramc_deg` 为地方视恒星时；`frame` 回显采用的坐标口径。
struct PrimaryDirectionRegiomontanusAntiscionPointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionRegiomontanusAntiscionPoint> directions;
};

/// 由本命盘求十曜至十曜映点与对映点的 Regiomontanus 极球法主限弧。
///
/// 采用与 `primary_directions_to_antiscia` 相同的时间键与坐标选项：
/// `frame` 决定星体坐标口径（`InMundo` 用视黄纬，`InZodiaco` 黄纬视为 0），
/// 方向点始终是黄道上的点（黄纬 0）。
///
/// 需要 `primary_directions` 的全部前提与 `antiscion_positions` 的全部
/// 前提；20 个方向点黄经须有限；十曜与 20 个点的位置圈极及对相关星体/点
/// 的斜升坐标须有定义，任一不满足时返回带
/// `Regiomontanus primary directions to antiscia` 上下文的错误。
/// 不读取速度、`Chart::aspects` 或 GMST；不调用星历、不修改 `Chart`、
/// 既有主限 API、盘种或界面。不包含上升/中天映点、恒星、月球虚点、
/// 七赫尔墨斯点、中点或其他阿拉伯点作为方向点、其他半日弧体系、其他
/// 时间键、解释文本、页面或 LAP。见
/// [ADR-0527](../../docs/adr/0527-western-regiomontanus-antiscia.md)。
[[nodiscard]] std::expected<
    PrimaryDirectionRegiomontanusAntiscionPointSet, std::string>
primary_directions_to_antiscia_regiomontanus(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// 一颗星体至一个宫头映点或对映点的主限弧。
///
/// 方向点取 `house_cusp_antiscia(chart)` 的十二宫头（1..12）映点与对映点
/// 黄经，视为黄纬 0；`body` 为目标星体，`house` 为来源宫头（1..12），
/// `kind` 区分映点与对映点。星体与方向点的半天弧与子午距按
/// `PrimaryDirectionOptions::frame` 计算（`InMundo` 用星体实际视黄纬，
/// `InZodiaco` 把星体黄纬视为 0；方向点始终黄纬 0），与
/// `PrimaryDirectionCusp` 的非角宫头、`PrimaryDirectionLot` 与
/// `PrimaryDirectionAntiscionPoint` 相同，按 Placidus 比例半日弧：
/// `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
/// `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；两条弧在
/// `[0,180]`，通常不互补，1e-9° 内视为 0；`direct_years` 非负、
/// `converse_years` 非正（精确时均为 0），日期按同一时间键映射。
struct PrimaryDirectionHouseCuspAntiscion {
    Body body = Body::Sun;
    std::uint8_t house = 1;
    AntiscionKind kind = AntiscionKind::Antiscion;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 十曜至十二宫头映点与对映点的主限结果。
///
/// `directions` 按 `body`（`kBodyOrder`）→`house`（1..12）→`kind`（映点、
/// 对映点）排列，固定 240 条（10 × 12 × 2）；`ramc_deg` 为地方视恒星时；
/// `frame` 回显采用的坐标口径。
struct PrimaryDirectionHouseCuspAntiscionSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionHouseCuspAntiscion> directions;
};

/// 由本命盘求十曜至十二宫头映点与对映点的主限弧。
///
/// 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）。
/// 需要 `primary_directions` 的全部前提与 `house_cusp_antiscia` 的全部
/// 前提（十二宫头有限并覆盖全部映点/对映点）；二者错误原样带
/// `primary directions to house cusp antiscia` 上下文返回；十曜与 24 个
/// 方向点（12 宫头 × 2 类）的半天弧须可计算，否则带宫头号报错。固定
/// 240 条，含宫头 1（上升）与 10（中天）的映点/对映点（`antiscion` 族
/// 在相同黄经上的条目按该族的来源分别报告，本函数按宫头来源报告）。
/// 不读取速度、`Chart::aspects` 或 GMST，不调用星历、不修改 `Chart`、
/// 既有主限 API、盘种或界面。不包含宫头直接黄经（另见
/// `primary_directions_to_house_cusps`）、上升/中天映点（另见
/// `primary_directions_to_antiscia`）、恒星、月球虚点、七赫尔墨斯点、
/// 中点、其他阿拉伯点、其他时间键、解释文本、页面或 LAP。
/// 见 [ADR-0433](../../docs/adr/0433-western-primary-direction-house-cusp-antiscia.md)。
[[nodiscard]] std::expected<PrimaryDirectionHouseCuspAntiscionSet, std::string>
primary_directions_to_house_cusp_antiscia(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// 一颗星体至一个宫头映点或对映点的 Regiomontanus 极球法主限弧。
///
/// 方向点取 `house_cusp_antiscia(chart)` 的十二宫头（1..12）映点与对映点
/// 黄经，视为黄纬 0；`body` 为目标星体，`house` 为来源宫头（1..12），
/// `kind` 区分映点与对映点。星体为 significator、方向点为 promissor：
/// 星体与点各自先求位置圈的带符号极高度 `P = asin(Q_z/|Q|)`，再以
/// `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`，直接弧为
/// `normalize(W_{P_body}(point) − W_{P_body}(body))`，逆向弧为
/// `normalize(W_{P_point}(body) − W_{P_point}(point))`。两弧均在
/// `[0,360)`，不必互补；1e-9° 内的弧视为 0；`direct_years` 非负、
/// `converse_years` 非正（精确时均为 0），日期按同一时间键映射。
struct PrimaryDirectionRegiomontanusHouseCuspAntiscion {
    Body body = Body::Sun;
    std::uint8_t house = 1;
    AntiscionKind kind = AntiscionKind::Antiscion;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 十曜至十二宫头映点与对映点的 Regiomontanus 极球法主限结果。
///
/// `directions` 按 `body`（`kBodyOrder`）→`house`（1..12）→`kind`
/// （映点、对映点）排列，固定 240 条（10 × 12 × 2）；`ramc_deg` 为地方
/// 视恒星时；`frame` 回显采用的坐标口径。
struct PrimaryDirectionRegiomontanusHouseCuspAntiscionSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionRegiomontanusHouseCuspAntiscion>
        directions;
};

/// 由本命盘求十曜至十二宫头映点与对映点的 Regiomontanus 极球法主限弧。
///
/// 采用与 `primary_directions_to_house_cusp_antiscia` 相同的时间键与坐标
/// 选项：`frame` 决定星体坐标口径（`InMundo` 用视黄纬，`InZodiaco`
/// 黄纬视为 0），方向点始终是黄道上的点（黄纬 0）。
///
/// 需要 `primary_directions` 的全部前提与 `house_cusp_antiscia` 的全部
/// 前提（十二宫头有限并覆盖全部映点/对映点）；24 个方向点黄经须有限；
/// 十曜与 24 个点的位置圈极及对相关星体/点的斜升坐标须有定义，任一不
/// 满足时返回带
/// `Regiomontanus primary directions to house cusp antiscia` 上下文的错误。
/// 不读取速度、`Chart::aspects` 或 GMST；不调用星历、不修改 `Chart`、
/// 既有主限 API、盘种或界面。不包含宫头直接黄经、上升/中天映点、恒星、
/// 月球虚点、七赫尔墨斯点、中点、其他阿拉伯点、其他半日弧体系、其他
/// 时间键、解释文本、页面或 LAP。见
/// [ADR-0528](../../docs/adr/0528-western-regiomontanus-house-cusp-antiscia.md)。
[[nodiscard]] std::expected<
    PrimaryDirectionRegiomontanusHouseCuspAntiscionSet, std::string>
primary_directions_to_house_cusp_antiscia_regiomontanus(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// 一颗星体至一个月球虚点（交点、莉莉丝、近地点）的主限弧。
///
/// 方向点取 `lunar_point_positions(provider, chart.request.jd_tdb,
/// chart.houses, node_model)` 的六个黄经并视为黄纬 0；星体与点的半天弧
/// 与子午距按 `PrimaryDirectionOptions::frame` 计算（`InMundo` 用星体
/// 实际视黄纬，`InZodiaco` 把星体黄纬视为 0；方向点始终黄纬 0）。与
/// `PrimaryDirectionCusp` 的非角宫头、`PrimaryDirectionLot` 与
/// `PrimaryDirectionAuxiliaryPoint` 相同，按 Placidus 比例半日弧：
/// `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
/// `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；两条弧在
/// `[0,180]`，通常不互补，1e-9° 内视为 0；`direct_years` 非负、
/// `converse_years` 非正（精确时均为 0），日期按同一时间键映射。
struct PrimaryDirectionLunarPoint {
    Body body = Body::Sun;
    LunarPointKind point = LunarPointKind::NorthNode;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 十曜至六月球虚点的主限结果。
///
/// `directions` 按 `kBodyOrder` 排列星体、每个星体内按 `LunarPointKind`
/// 顺序（北交点、南交点、平莉莉丝、真莉莉丝、平近地点、真近地点）排列，
/// 固定 60 条；`ramc_deg` 为地方视恒星时；`frame` 与 `node_model` 回显
/// 采用的坐标口径与交点取法。
struct PrimaryDirectionLunarPointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    NodeModel node_model = NodeModel::TrueNode;
    std::vector<PrimaryDirectionLunarPoint> directions;
};

/// 由本命盘与星历提供器求十曜至六月球虚点的主限弧。
///
/// 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）。
/// 需要 `primary_directions` 的全部前提与 `lunar_point_positions` 的全部
/// 前提（`chart.request.jd_tdb` 有限、`chart.houses` 十二宫头有限且覆盖
/// 六点、`node_model` 合法、provider 在 `jd_tdb` 与 `jd_tdb ± 0.5` 天
/// 成功返回有限六点黄经），二者错误原样带
/// `primary directions to lunar points` 上下文返回；十曜与六个方向点的
/// 半天弧/子午距须可计算，否则带星名/点名报错。`directions` 按
/// `body`（`kBodyOrder`）、`point`（`LunarPointKind` 顺序）排列，固定
/// 60 条。不读取速度、`Chart::aspects` 或 GMST，不修改 `Chart`、既有
/// 主限 API、盘种或界面；本函数只在求虚点位置时调用 provider，不在
/// 本函数内做星历归算。不包含恒星、七赫尔墨斯点、四辅助点、中点或
/// 其他阿拉伯点作为方向点、其他时间键、解释文本、页面或 LAP。见
/// [ADR-0316](../../docs/adr/0316-western-primary-direction-lunar-points.md)。
[[nodiscard]] std::expected<PrimaryDirectionLunarPointSet, std::string>
primary_directions_to_lunar_points(
    const EphemerisProvider& provider,
    const Chart& chart,
    NodeModel node_model,
    const PrimaryDirectionOptions& options = {});

/// 一颗星体至一个月球虚点的 Regiomontanus 极球法主限弧。
///
/// 方向点取 `lunar_point_positions(provider, chart.request.jd_tdb,
/// chart.houses, node_model)` 的六个黄经并视为黄纬 0；星体为 significator、
/// 点为 promissor。星体与点各自先求位置圈的带符号极高度
/// `P = asin(Q_z/|Q|)`，再以
/// `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`，直接弧为
/// `normalize(W_{P_body}(point) − W_{P_body}(body))`，逆向弧为
/// `normalize(W_{P_point}(body) − W_{P_point}(point))`。两弧均在
/// `[0,360)`，不必互补；1e-9° 内的弧视为 0；`direct_years` 非负、
/// `converse_years` 非正（精确时均为 0），日期按同一时间键映射。
struct PrimaryDirectionRegiomontanusLunarPoint {
    Body body = Body::Sun;
    LunarPointKind point = LunarPointKind::NorthNode;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 十曜至六月球虚点的 Regiomontanus 极球法主限结果。
///
/// `directions` 按 `kBodyOrder` 排列星体、每个星体内按 `LunarPointKind`
/// 顺序（北交点、南交点、平莉莉丝、真莉莉丝、平近地点、真近地点）排列，
/// 固定 60 条；`ramc_deg` 为地方视恒星时；`frame` 与 `node_model` 回显
/// 采用的坐标口径与交点取法。
struct PrimaryDirectionRegiomontanusLunarPointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    NodeModel node_model = NodeModel::TrueNode;
    std::vector<PrimaryDirectionRegiomontanusLunarPoint> directions;
};

/// 由星历 provider 与本命盘求十曜至六月球虚点的 Regiomontanus 极球法
/// 主限弧。
///
/// 采用与 `primary_directions_to_lunar_points` 相同的时间键与坐标选项：
/// `frame` 决定星体坐标口径（`InMundo` 用视黄纬，`InZodiaco` 黄纬视为 0），
/// 方向点始终是黄道上的点（黄纬 0）；`node_model` 决定真/平交点。
///
/// 需要 `primary_directions` 的全部前提与 `lunar_point_positions` 的全部
/// 前提（provider 可求虚点位置，交点取法有效，宫头有限并覆盖全部虚点）；
/// 六个虚点黄经须有限；十曜与六点的位置圈极及对相关星体/点的斜升坐标
/// 须有定义，任一不满足时返回带
/// `Regiomontanus primary directions to lunar points` 上下文的错误。
/// 不读取速度、`Chart::aspects` 或 GMST；不修改 `Chart`、既有主限 API、
/// 盘种或界面；只在求虚点位置时调用 provider。不包含恒星、七赫尔墨斯点、
/// 四辅助点、中点或其他阿拉伯点作为方向点、其他半日弧体系、其他时间键、
/// 解释文本、页面或 LAP。见
/// [ADR-0529](../../docs/adr/0529-western-regiomontanus-lunar-points.md)。
[[nodiscard]] std::expected<
    PrimaryDirectionRegiomontanusLunarPointSet, std::string>
primary_directions_to_lunar_points_regiomontanus(
    const EphemerisProvider& provider,
    const Chart& chart,
    NodeModel node_model,
    const PrimaryDirectionOptions& options = {});

/// 一颗星体至一个本命中点极点（direct 或 opposite）的主限弧。
///
/// 方向点取 `chart_midpoints(chart)` 的 66 对中点：每个中点对取
/// `direct_longitude_deg`（`opposite=false`）与
/// `opposite_longitude_deg`（`opposite=true`），均视为黄纬 0；星体与
/// 点的半天弧与子午距按 `PrimaryDirectionOptions::frame` 计算
/// （`InMundo` 用星体实际视黄纬，`InZodiaco` 把星体黄纬视为 0；方向点
/// 始终黄纬 0）。与 `PrimaryDirectionLot`、`PrimaryDirectionAuxiliaryPoint`
/// 等相同，按 Placidus 比例半日弧：
/// `direct_arc_deg = |MD_点 − SA_点 × MD_星 / SA_星|`、
/// `converse_arc_deg = |MD_星 − SA_星 × MD_点 / SA_点|`；两条弧在
/// `[0,180]`，通常不互补，1e-9° 内视为 0；`direct_years` 非负、
/// `converse_years` 非正（精确时均为 0），日期按同一时间键映射。
struct PrimaryDirectionMidpoint {
    Body body = Body::Sun;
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

/// 十曜至本命中点的主限结果。
///
/// `directions` 按 `kBodyOrder` 排列星体、每个星体内按 `chart_midpoints`
/// 的中点对顺序（`first < second`）、每对先 `direct` 后 `opposite` 排列，
/// 固定 10 × 66 × 2 = 1320 条；`ramc_deg` 为地方视恒星时；`frame` 回显
/// 采用的坐标口径。
struct PrimaryDirectionMidpointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionMidpoint> directions;
};

/// 由本命盘求十曜至本命中点（含对点）的主限弧。
///
/// 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）。
/// 需要 `primary_directions` 的全部前提与 `chart_midpoints` 的全部前提
/// （十曜黄经有限、上升与中天有限、十二宫头有限且覆盖全部 132 个中点
/// 极点），二者错误原样带 `primary directions to midpoints` 上下文返回；
/// 十曜与 132 个方向点的半天弧/子午距须可计算，否则带星名/点名报错。
/// `directions` 按 `body`（`kBodyOrder`）→ 中点对（`chart_midpoints`
/// 顺序）→ 极点（direct、opposite）排列，固定 1320 条。不读取速度、
/// `Chart::aspects` 或 GMST，不调用星历、不修改 `Chart`、既有主限 API、
/// 盘种或界面。不包含扩展中点（含七赫尔墨斯点的 171 对）、恒星、
/// 七赫尔墨斯点、四辅助点、月球虚点、其他阿拉伯点作为方向点、其他时间
/// 键、解释文本、页面或 LAP。见
/// [ADR-0318](../../docs/adr/0318-western-primary-direction-midpoints.md)。
[[nodiscard]] std::expected<PrimaryDirectionMidpointSet, std::string>
primary_directions_to_midpoints(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// 一颗星体至一个本命中点极点的 Regiomontanus 极球法主限弧。
///
/// 方向点取 `chart_midpoints(chart)` 每对中点的
/// `direct_longitude_deg`（`opposite=false`）与
/// `opposite_longitude_deg`（`opposite=true`），视为黄纬 0；`body` 为
/// 目标星体，`first`/`second` 为中点锚点。星体为 significator、方向点
/// 为 promissor：星体与点各自先求位置圈的带符号极高度
/// `P = asin(Q_z/|Q|)`，再以
/// `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`，直接弧为
/// `normalize(W_{P_body}(point) − W_{P_body}(body))`，逆向弧为
/// `normalize(W_{P_point}(body) − W_{P_point}(point))`。两弧在
/// `[0,360)`，不必互补；1e-9° 内的弧视为 0；`direct_years` 非负、
/// `converse_years` 非正（精确时均为 0），日期按同一时间键映射。
struct PrimaryDirectionRegiomontanusMidpoint {
    Body body = Body::Sun;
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

/// 十曜至本命中点的 Regiomontanus 极球法主限结果。
///
/// `directions` 按 `body`（`kBodyOrder`）、`chart_midpoints` 的中点对
/// 顺序（`first < second`）、每对先 `direct` 后 `opposite` 排列，固定
/// 1320 条（10 × 66 × 2）；`ramc_deg` 为地方视恒星时；`frame` 回显
/// 采用的坐标口径。
struct PrimaryDirectionRegiomontanusMidpointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionRegiomontanusMidpoint> directions;
};

/// 由本命盘求十曜至本命中点（含对点）的 Regiomontanus 极球法主限弧。
///
/// 采用与 `primary_directions_to_midpoints` 相同的时间键与坐标选项：
/// `frame` 决定星体坐标口径（`InMundo` 用视黄纬，`InZodiaco` 黄纬视为 0），
/// 方向点始终是黄道上的点（黄纬 0）。
///
/// 需要 `primary_directions` 的全部前提与 `chart_midpoints` 的全部前提
/// （十曜黄经有限、上升与中天有限、十二宫头有限且覆盖全部 132 个中点
/// 极点）；132 个方向点黄经须有限；十曜与 132 个点的位置圈极及对相关
/// 星体/点的斜升坐标须有定义，否则返回带
/// `Regiomontanus primary directions to midpoints` 上下文的错误。
/// 不读取速度、`Chart::aspects` 或 GMST；不调用星历、不修改 `Chart`、
/// 既有主限 API、盘种或界面。不包含扩展中点（含七赫尔墨斯点的 171 对）、
/// 恒星、七赫尔墨斯点、四辅助点、月球虚点、其他阿拉伯点作为方向点、
/// 其他半日弧体系、其他时间键、解释文本、页面或 LAP。见
/// [ADR-0530](../../docs/adr/0530-western-regiomontanus-midpoints.md)。
[[nodiscard]] std::expected<
    PrimaryDirectionRegiomontanusMidpointSet, std::string>
primary_directions_to_midpoints_regiomontanus(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// 十曜至一个扩展中点（含七赫尔墨斯点的 19 锚点中点）的主限弧。
///
/// 方向点取 `chart_midpoints_extended(chart)` 每对中点的
/// `direct_longitude_deg`（`opposite=false`）与
/// `opposite_longitude_deg`（`opposite=true`），均视为黄纬 0；锚点
/// `first`/`second` 为 `ExtendedMidpointAnchor`（十曜、上升、中天与
/// 七个赫尔墨斯点）。星体与点的半天弧/子午距与
/// `PrimaryDirectionMidpoint` 相同（`options.frame` 决定星体黄纬，方向点
/// 黄纬 0），按 Placidus 比例半日弧求直接/逆向弧；两条弧在 `[0,180]`，
/// 1e-9° 内视为 0；`direct_years` 非负、`converse_years` 非正（精确时
/// 均为 0），日期按同一时间键映射。
struct PrimaryDirectionExtendedMidpoint {
    Body body = Body::Sun;
    ExtendedMidpointAnchor first =
        ExtendedMidpointAnchor::Sun;
    ExtendedMidpointAnchor second =
        ExtendedMidpointAnchor::Moon;
    bool opposite = false;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 十曜至扩展中点的主限结果。
///
/// `directions` 按 `kBodyOrder` 排列星体、每个星体内按
/// `chart_midpoints_extended` 的中点对顺序（`first < second`）、每对先
/// `direct` 后 `opposite` 排列，固定 10 × 171 × 2 = 3420 条；
/// `ramc_deg` 为地方视恒星时；`frame` 回显采用的坐标口径。
struct PrimaryDirectionExtendedMidpointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionExtendedMidpoint> directions;
};

/// 由本命盘求十曜至扩展中点（含七赫尔墨斯点的 171 对，含对点）的主限弧。
///
/// 复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）。
/// 需要 `primary_directions` 的全部前提与 `chart_midpoints_extended` 的
/// 全部前提（十曜、上升、中天、十二宫头有限，以及 `hermetic_lots` 的
/// 七古典行星、地球定向、真黄赤交角与地点等前提），二者错误原样带
/// `primary directions to extended midpoints` 上下文返回；十曜与 342 个
/// 方向点的半天弧/子午距须可计算，否则带星名/点名报错。`directions`
/// 按 `body`（`kBodyOrder`）→ 中点对（`chart_midpoints_extended` 顺序）
/// → 极点（direct、opposite）排列，固定 3420 条。不读取速度、
/// `Chart::aspects` 或 GMST，不调用星历、不修改 `Chart`、既有主限 API、
/// 盘种或界面。不包含其他方向点、其他时间键、解释文本、页面或 LAP。
[[nodiscard]] std::expected<PrimaryDirectionExtendedMidpointSet, std::string>
primary_directions_to_extended_midpoints(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

/// 一颗星体至一个扩展中点极点的 Regiomontanus 极球法主限弧。
///
/// 方向点取 `chart_midpoints_extended(chart)` 每对中点的
/// `direct_longitude_deg`（`opposite=false`）与
/// `opposite_longitude_deg`（`opposite=true`），视为黄纬 0；锚点
/// `first`/`second` 为 `ExtendedMidpointAnchor`（十曜、上升、中天与
/// 七个赫尔墨斯点）。星体为 significator、方向点为 promissor：星体与点
/// 各自先求位置圈的带符号极高度 `P = asin(Q_z/|Q|)`，再以
/// `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`，直接弧为
/// `normalize(W_{P_body}(point) − W_{P_body}(body))`，逆向弧为
/// `normalize(W_{P_point}(body) − W_{P_point}(point))`。两弧在
/// `[0,360)`，不必互补；1e-9° 内的弧视为 0；`direct_years` 非负、
/// `converse_years` 非正（精确时均为 0），日期按同一时间键映射。
struct PrimaryDirectionRegiomontanusExtendedMidpoint {
    Body body = Body::Sun;
    ExtendedMidpointAnchor first =
        ExtendedMidpointAnchor::Sun;
    ExtendedMidpointAnchor second =
        ExtendedMidpointAnchor::Moon;
    bool opposite = false;
    double direct_arc_deg = 0.0;
    double converse_arc_deg = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd_tdb = 0.0;
    double converse_jd_tdb = 0.0;
};

/// 十曜至扩展中点的 Regiomontanus 极球法主限结果。
///
/// `directions` 按 `body`（`kBodyOrder`）、`chart_midpoints_extended` 的
/// 中点对顺序（`first < second`）、每对先 `direct` 后 `opposite` 排列，
/// 固定 3420 条（10 × 171 × 2）；`ramc_deg` 为地方视恒星时；`frame` 回显
/// 采用的坐标口径。
struct PrimaryDirectionRegiomontanusExtendedMidpointSet {
    double natal_jd_tdb = 0.0;
    double ramc_deg = 0.0;
    double arc_deg_per_year = 0.0;
    double year_days = 0.0;
    PrimaryDirectionFrame frame = PrimaryDirectionFrame::InMundo;
    std::vector<PrimaryDirectionRegiomontanusExtendedMidpoint> directions;
};

/// 由本命盘求十曜至扩展中点（含七赫尔墨斯点的 171 对，含对点）的
/// Regiomontanus 极球法主限弧。
///
/// 采用与 `primary_directions_to_extended_midpoints` 相同的时间键与坐标
/// 选项：`frame` 决定星体坐标口径（`InMundo` 用视黄纬，`InZodiaco`
/// 黄纬视为 0），方向点始终是黄道上的点（黄纬 0）。
///
/// 需要 `primary_directions` 的全部前提与 `chart_midpoints_extended` 的
/// 全部前提（十曜、上升、中天、十二宫头有限，以及 `hermetic_lots` 的
/// 七古典行星、地球定向、真黄赤交角与地点等前提）；342 个方向点黄经
/// 须有限；十曜与 342 个点的位置圈极及对相关星体/点的斜升坐标须有
/// 定义，否则返回带
/// `Regiomontanus primary directions to extended midpoints` 上下文的错误。
/// 不读取速度、`Chart::aspects` 或 GMST；不调用星历、不修改 `Chart`、
/// 既有主限 API、盘种或界面。不包含其他方向点、其他半日弧体系、其他
/// 时间键、解释文本、页面或 LAP。见
/// [ADR-0531](../../docs/adr/0531-western-regiomontanus-extended-midpoints.md)。
[[nodiscard]] std::expected<
    PrimaryDirectionRegiomontanusExtendedMidpointSet, std::string>
primary_directions_to_extended_midpoints_regiomontanus(
    const Chart& chart,
    const PrimaryDirectionOptions& options = {});

}  // namespace qizheng::western
