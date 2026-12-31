#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "qizheng/ephemeris.hpp"
#include "qizheng/geo.hpp"
#include "qizheng/western.hpp"
#include "qizheng/self.hpp"

namespace qizheng::western {

/// 民用星期（以星期日为 0）；行星时的日主由调用方按本地民用日期提供。
enum class Weekday : std::uint8_t {
    Sunday,
    Monday,
    Tuesday,
    Wednesday,
    Thursday,
    Friday,
    Saturday,
};

/// 星期名称（星期日、星期一、……、星期六）；未知枚举值为空。
[[nodiscard]] std::string_view
weekday_name(Weekday weekday) noexcept;

/// 太阳出没与中天选项。
///
/// `sunrise_altitude_deg` 是判定日出/日落的太阳高度阈值，默认 -0.8333°
/// （约等于 -0.2667° 的太阳半径加 -0.5667° 的标准折射，作为本项目入口
/// 约定，不计算逐时折射、太阳视半径变化、地形或视差）；须为 (-90, 90) 内的有限值。
struct SolarTimesOptions {
    double sunrise_altitude_deg = -0.8333;
};

/// 一个太阳日（从一次日出到下一次日出）的关键时刻，均为 TDB 儒略日。
///
/// `sunrise_jd_tdb` 是目标时刻之前最近一次日出（目标恰在日出时取该次），
/// `sunset_jd_tdb` 是其后第一次日落，`next_sunrise_jd_tdb` 是再下一次
/// 日出；`solar_noon_jd_tdb` 是日出到日落之间太阳时角为零的上中天时刻。
/// 区间左闭右开：目标属于 `[sunrise, next_sunrise)`。
struct SolarDayTimes {
    double target_jd_tdb = 0.0;
    double sunrise_jd_tdb = 0.0;
    double sunset_jd_tdb = 0.0;
    double next_sunrise_jd_tdb = 0.0;
    double solar_noon_jd_tdb = 0.0;
};

/// 一个行星时；`index` 为太阳日内 0..23，前 12 个为昼时、后 12 个为夜时。
struct PlanetaryHour {
    std::uint8_t index = 0;
    bool day_hour = true;
    ClassicalRuler ruler = ClassicalRuler::Sun;
    double start_jd_tdb = 0.0;
    double end_jd_tdb = 0.0;
};

/// 一个太阳日的完整 24 行星时与当前所在时。
///
/// `weekday` 是太阳日起始日出所在民用日期的星期；`day_ruler` 是该星期
/// 的日主星（星期日太阳、星期一月亮、星期二火星、星期三水星、星期四
/// 木星、星期五金星、星期六土星）。`hours` 以日主星为第 0 时、按迦勒底
/// 顺序循环 24 时，除日出/日落/下一次日出恰为边界外，各时长度分别为
/// 昼长/12 与夜长/12。`active_index` 为 `target_jd_tdb` 所在时的下标。
struct PlanetaryHoursSet {
    double target_jd_tdb = 0.0;
    double sunrise_jd_tdb = 0.0;
    double sunset_jd_tdb = 0.0;
    double next_sunrise_jd_tdb = 0.0;
    double solar_noon_jd_tdb = 0.0;
    Weekday weekday = Weekday::Sunday;
    ClassicalRuler day_ruler = ClassicalRuler::Sun;
    std::uint8_t active_index = 0;
    std::vector<PlanetaryHour> hours;
};

/// 求目标时刻所在太阳日的日出、日落、下一次日出与太阳上中天。
///
/// 目标时刻、地点、选项须有效；函数在目标前后约 4.5 天的窗口内按 0.25 天
/// 采样太阳高度，捕捉阈值 `sunrise_altitude_deg` 的上下穿越并二分细化；
/// 太阳上中天在日出与日落之间对太阳时角跨零二分求得。需要太阳视位置、
/// 地球定向与时间尺度换算，因此调用 `provider`；不修改 `Chart`、不写入
/// 相位、盘种或界面。极昼/极夜、窗口内缺少完整日出-日落-日出序列或
/// provider 失败时返回错误；不计算月升落、月相时刻或其他星体中天。
///
/// 本函数位于 `qizheng_ephemeris` 目标（需要 TDB/UT1/TT 换算与地球定向），
/// 只链接 `Qizheng::Core` 的调用方不能使用；请链接 `Qizheng::Ephemeris`
/// 或 `Qizheng::Full`。
[[nodiscard]] std::expected<SolarDayTimes, std::string>
solar_day_times(const EphemerisProvider& provider,
                double target_jd_tdb,
                const GeoLocation& location,
                const SolarTimesOptions& options = {});

/// 求目标时刻所在太阳日的 24 行星时。
///
/// `day_weekday` 必须显式给出，表示该太阳日起始日出所在地的民用星期；
/// 本项目领域层不做时区/DST 换算，目标时刻之前若在日出前，所属行星日
/// 仍是上一次日出开始的那一天。`solar_day_times` 给出三个边界与太阳
/// 上中天；昼时 0..11 从日出到日落等分，夜时 12..23 从日落至下一次
/// 日出等分；各时主星从日主星起按迦勒底顺序循环。相邻区间左闭右开。
/// 非法星期/地点/选项、极昼极夜、边界非正有限或 provider 失败时返回
/// 错误；不计算月相、其他星体升落或解释文本。依赖目标同
/// `solar_day_times`（`qizheng_ephemeris`）。
[[nodiscard]] std::expected<PlanetaryHoursSet, std::string>
planetary_hours(const EphemerisProvider& provider,
                double target_jd_tdb,
                const GeoLocation& location,
                Weekday day_weekday,
                const SolarTimesOptions& options = {});

/// 星体升落与中天事件类型。
enum class RiseSetEventKind : std::uint8_t {
    Rise,          ///< 升起：高度由低于阈值转为高于阈值
    Set,           ///< 落下：高度由高于阈值转为低于阈值
    UpperTransit,  ///< 上中天：时角为零
    LowerTransit,  ///< 下中天：时角为 ±180°
};

/// 一次升落或中天事件；`jd_tdb` 为 TDB 儒略日。
struct RiseSetEvent {
    RiseSetEventKind kind = RiseSetEventKind::Rise;
    double jd_tdb = 0.0;
};

/// 星体升落与中天搜索选项。
///
/// `rise_altitude_deg` 为空时按星体采用公开惯例：太阳 -0.8333°（上缘与
/// 标准折射，与 `solar_day_times` 默认一致）；月球
/// `0.7275 × 地平视差 − 0.5667°`（上缘、标准折射与视差；地平视差由地心
/// 距离与地球赤道半径 6378.14 km 求得）；其他星体 -0.5667°（仅标准折射，
/// 不计视半径与视差）。赋有限值且位于 (-90, 90) 时覆盖判定阈值；覆盖后
/// 不再需要月球距离。
struct RiseSetOptions {
    std::optional<double> rise_altitude_deg;
};

/// 搜索窗口内高度相对升落阈值的关系。
///
/// 仅描述给定窗口的采样结果（含上下中天处的补查），不推断窗口之外的
/// 永久极昼或极夜。
enum class RiseSetWindowState : std::uint8_t {
    HasRiseOrSet,                 ///< 窗口内出现升起或落下
    AboveThresholdThroughout,     ///< 无升起/落下，采样高度均不低于阈值
    BelowThresholdThroughout,     ///< 无升起/落下，采样高度均不高于阈值
};

/// 一次星体升落与中天搜索的结果。
struct RiseSetResult {
    Body body = Body::Sun;
    double start_jd_tdb = 0.0;
    double end_jd_tdb = 0.0;
    RiseSetWindowState window_state =
        RiseSetWindowState::HasRiseOrSet;
    std::vector<RiseSetEvent> events;
};

/// 在 `[start_jd_tdb, end_jd_tdb]` 内查找星体的升起、落下、上中天与下中天。
///
/// 支持太阳、月球与水星至冥王星，不含地球。位置取自 provider 的地心视
/// 黄经/黄纬与距离，以真黄赤交角、地方视恒星时求时角与高度；默认阈值
/// 见 `RiseSetOptions`。窗口须为正且不超过 32 天；按 0.01 天步长采样并
/// 对穿越二分 60 次，另在上下中天处补查以捕捉高纬处短于采样步长的
/// 掠地升落。窗口包含起点与终点；起点恰好命中按 1e-9° 容差记录；事件
/// 按时间、再按枚举序排列，同种事件在 1e-9 天内合并。时间/地点/阈值
/// 非法、星体无效、provider 失败，或未覆盖阈值时月球距离无效，返回错误。
/// 若采样与中天补查发现两侧高度而异号却未解析出升落，也返回错误，不静默
/// 归类为始终高于或低于。`window_state` 只报告本窗口的采样关系。
/// 不实现恒星、时区/民用日划分、地形/海拔、逐时折射、行星视半径/视差
/// 修正或解释文本；不修改 `Chart`、盘种、界面或 LAP。与
/// `solar_day_times` 一样位于 `qizheng_ephemeris`，只链接
/// `Qizheng::Core` 时不能使用。
[[nodiscard]] std::expected<RiseSetResult, std::string>
rise_set_events(const EphemerisProvider& provider, Body body,
                double start_jd_tdb, double end_jd_tdb,
                const GeoLocation& location,
                const RiseSetOptions& options = {});

/// 月食在给定地点的地平线可见性（位于 `qizheng_ephemeris`）。
///
/// 对给定最大食 TDB 时刻，以 `western::lunar_eclipse_state` 确认该时刻为
/// 月食（None 时报错），以 `western::lunar_eclipse_contacts` 求 P1..P4；
/// 以与 `rise_set_events` 相同的月球视位置模型（地心视黄经/黄纬经真黄赤
/// 交角与 GAST 转为赤道坐标并求几何高度）求最大食时刻的月球几何高度
/// `maximum_altitude_deg` 与月球默认升落阈值 `threshold_deg = 0.7275 ×
/// 地平视差 − 0.5667°`；`visible_at_maximum` 为最大食时高度 > 阈值；
/// `visible_during_eclipse` 为在 P1..P4 内存在任一时刻高度 > 阈值（用
/// `rise_set_events` 查升落事件，若无升落则看 P1 是否在阈值上方）。`kind`
/// 与 `maximum_jd_tdb` 回显月食类型与最大食时刻。需要 `qizheng_ephemeris`
/// （地球定向、TT/UT1 换算与升落）；使用与 `rise_set_events` 相同的月球
/// 视差/折射近似；`options` 透传给 `lunar_eclipse_state`/
/// `lunar_eclipse_contacts` 选择地影模型（默认 `Geometric`；`Danjon` 或
/// `Chauvenet` 影响类型与接触时刻）；不含天气、地形、月面亮度/食相颜色、
/// 局部折射修正、食分可见阈值、太阳/日食可见性或应用/LAP。
struct LunarEclipseVisibility {
    LunarEclipseKind kind = LunarEclipseKind::None;
    double maximum_jd_tdb = 0.0;
    double maximum_altitude_deg = 0.0;
    double threshold_deg = 0.0;
    bool visible_at_maximum = false;
    bool visible_during_eclipse = false;
};

/// 由 provider、最大食 TDB 时刻与地点求月食可见性。
[[nodiscard]] std::expected<LunarEclipseVisibility, std::string>
lunar_eclipse_visibility(const EphemerisProvider& provider,
                         double maximum_jd_tdb,
                         const GeoLocation& location,
                         const LunarEclipseOptions& options = {});

/// 日食在给定地点的本地见食（local circumstances，位于
/// `qizheng_ephemeris`）。
///
/// 以给定地心最大食 TDB 时刻（如 `find_solar_eclipses` 的事件）与地点求：
/// 在该时刻 ±0.35 天内以 0.005 天粗扫 + 60 次黄金分割最小化日面与月面的
/// 本地视位置角距，得到本地最大食 `maximum_jd_tdb`；按本地视半径（太阳
/// 695700 km、月球 1737.4 km，经椭球地球观测者位置修正后的站心距离）判
/// 本地类型 `kind`（无日食、日偏食、日环食、日全食）；`magnitude` 为
/// `(r_s + r_m − 分离角) / (2 r_s)`（本地无食时可为负），`obscuration`
/// 为两圆交叠面积占日面面积的比例；`sun_altitude_deg` 为本地最大食时的
/// 太阳几何高度，`sun_threshold_deg` 为太阳默认升落阈值 −0.8333°；
/// `visible_at_maximum` 为本地有日食且太阳高度 > 阈值；
/// `visible_during_eclipse` 为本地 C1–C4 内太阳高于阈值（用
/// `rise_set_events` 查升落，无升落时看 C1 高度）。本地有食时求四个接触
/// 时刻：`first_contact_jd_tdb`/`fourth_contact_jd_tdb` 为外切（C1/C4），
/// 本地为日全食或日环食时再给内切 `second_contact_jd_tdb`/
/// `third_contact_jd_tdb`（C2/C3）；本地无食时四者为 `std::nullopt`。
/// 观测者按椭球地球（赤道半径 6378.14 km、扁率 1/298.257223563）与真赤道
/// 视位置求站心日月视位置（含视差）；要求给定时刻本身为地心日食、地点
/// 合法。错误带 `solar eclipse local circumstances` 上下文。不含天气、
/// 地形、气压/折射修正、月面地形或月缘修正、时区/民用历、页面或 LAP；
/// 不修改 `Chart`、既有日食/月食 API、盘种或界面。
struct SolarEclipseLocalCircumstances {
    SolarEclipseKind kind = SolarEclipseKind::None;
    /// 本地最大食（日月视位置角距最小）的 TDB 时刻。
    double maximum_jd_tdb = 0.0;
    double separation_deg = 0.0;
    double sun_radius_deg = 0.0;
    double moon_radius_deg = 0.0;
    /// 本地食分 `(r_s + r_m − 分离角) / (2 r_s)`；本地无食时可为负。
    double magnitude = 0.0;
    /// 本地遮掩率（两圆交叠面积 / 日面面积），范围 [0, 1]。
    double obscuration = 0.0;
    /// 本地最大食时的太阳几何高度，度。
    double sun_altitude_deg = 0.0;
    /// 太阳默认升落阈值，度（−0.8333）。
    double sun_threshold_deg = 0.0;
    bool visible_at_maximum = false;
    bool visible_during_eclipse = false;
    /// 本地 C1（第一外切）与 C4（第四外切）；本地无食时为 nullopt。
    std::optional<double> first_contact_jd_tdb;
    /// 本地 C2/C3（内切，本地为日全食或日环食时存在）。
    std::optional<double> second_contact_jd_tdb;
    std::optional<double> third_contact_jd_tdb;
    std::optional<double> fourth_contact_jd_tdb;
};

/// 由 provider、地心最大食 TDB 时刻与地点求本地日食见食。
[[nodiscard]] std::expected<SolarEclipseLocalCircumstances, std::string>
solar_eclipse_local_circumstances(const EphemerisProvider& provider,
                                  double maximum_jd_tdb,
                                  const GeoLocation& location);


/// 行星运动事件种类：进入星座（入座）、留顺、留逆。
enum class PlanetaryMotionEventKind : std::uint8_t {
    Ingress,
    StationDirect,
    StationRetrograde,
};

[[nodiscard]] std::string_view
planetary_motion_event_kind_name(PlanetaryMotionEventKind kind) noexcept;

/// 一次行星入座或留事件。
///
/// 入座事件记录行星地心视黄经穿过 30° 整数倍边界的时刻，`sign_index`
/// 为事件后落入的星座序号（白羊 0 .. 双鱼 11），`direct_motion` 表示
/// 穿越时运动方向（true 顺行进入下一星座、false 逆行退回上一星座）；
/// 留事件的 `kind` 区分留顺（`direct_motion = true`，速度由负转正）与
/// 留逆（`StationRetrograde`、`direct_motion = false`，速度由正转负），
/// `sign_index` 为当时所在星座。`longitude_deg` 为事件时刻的视黄经。
struct PlanetaryMotionEvent {
    Body body = Body::Mercury;
    PlanetaryMotionEventKind kind = PlanetaryMotionEventKind::Ingress;
    double jd_tdb = 0.0;
    double longitude_deg = 0.0;
    std::uint8_t sign_index = 0;
    bool direct_motion = true;
    double speed_deg_per_day = 0.0;
};

/// 在 `[start_jd_tdb, end_jd_tdb]`（TDB，跨度须 > 0 且 ≤ 800 天）内搜索
/// 一颗星体（限十曜 `kBodyOrder` 之一）的全部入座与留事件，按 `jd_tdb`
/// 升序返回。
///
/// 视黄经取 `provider.apparent_geocentric_ecliptic`；连续黄经用相邻采样
/// 差 `remainder` 累计（`sample_step_days` 须有限且在 `(0, 2]` 天内，默认
/// 0.5 天，单步累计行程远小于 180° 不回绕）；入座在子区间内二分穿过
/// 30° 整数倍的时刻，留以中心差分（基线 0.06 天）判速度过零并二分细化至
/// `≤ 1e-9` 天。不修改 `Chart`、不调用 Swiss。失败返回带
/// `planetary motion events` 上下文的错误。见
/// [ADR-0553](../../docs/adr/0553-western-planetary-motion-events.md)。
[[nodiscard]] std::expected<std::vector<PlanetaryMotionEvent>, std::string>
find_planetary_motion_events(const EphemerisProvider& provider, Body body,
                             double start_jd_tdb, double end_jd_tdb,
                             double sample_step_days = 0.5);

/// 日落/月出身宫法所需的升落时刻与地方真太阳时时支。
///
/// 取出生时刻之前 16 天窗口内最晚的一次日落（太阳落下）或月出（月亮升起）
/// 事件；`hour_branch` 为该事件时刻按当地真太阳时（太阳时角）划分的时辰
/// 地支（子初 23:00 起每时辰 30° 时角）。
struct HorizonHourBranchResult {
    double event_jd_tdb = 0.0;
    EarthlyBranch hour_branch = EarthlyBranch::You;
    double solar_hour_angle_deg = 0.0;
};

/// 由星历 provider 与地点求日落/月出身宫法的升落时刻与时支。
/// `model` 须为 `SelfPalaceModel::Sunset` 或 `SelfPalaceModel::Moonrise`；
/// 窗口内无对应升落事件（如极区极昼/极夜）或输入非法时报错，错误带
/// `horizon hour branch` 上下文，不使用近似值替代。见 ADR-0556。
[[nodiscard]] std::expected<HorizonHourBranchResult, std::string>
horizon_hour_branch(const EphemerisProvider& provider,
                    SelfPalaceModel model, double birth_jd_tdb,
                    const GeoLocation& location);

/// 一站式由星历求日落/月出身宫法对应的 `SelfPoint`（内部先求时支再调核心
/// `self_point`）；身度固定为 `moon_mansion`。见 ADR-0556。
[[nodiscard]] std::expected<SelfPoint, std::string>
self_point_at_horizon(const EphemerisProvider& provider,
                      const MansionPosition& moon_mansion,
                      EarthlyBranch moon_palace, EarthlyBranch hour_branch,
                      SelfPalaceModel model, double birth_jd_tdb,
                      const GeoLocation& location);

}  // namespace qizheng::western
