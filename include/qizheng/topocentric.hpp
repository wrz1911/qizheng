#pragma once

// 地面测站 Topocentric 几何视差改正（含观测者大地纬度与海拔高程）。
// 方法：精确三维向量平移法——地心视位置（日期真黄道）转至日期真赤道，减去按
// WGS84 椭球与地方恒星时（GAST + 地理经度）求得的测站位置向量，再转回日期
// 真黄道。不引入 Meeus 一阶近似，严格等价于球面精确解，不改变地心本命 `Chart`。

#include <cstdint>
#include <expected>
#include <string>
#include <vector>

#include "qizheng/astro.hpp"
#include "qizheng/ephemeris.hpp"

namespace qizheng {

/// WGS84 参考椭球赤道半长轴（km）与扁率（公开国际标准常数）。
inline constexpr double kWgs84EquatorialRadiusKm = 6378.137;
inline constexpr double kWgs84Flattening = 1.0 / 298.257223563;

/// 地面视位置（Topocentric）结果，角度均为度。
///
/// 所有位置与地心视位置同属日期真黄道/真赤道参考系（含章动真春分点）；
/// 已改正几何周日视差（地心→地面测站向量平移），不含周日光行差、大气折射
/// 与极移（对月球极移影响 < 0.01 角秒）。
struct TopocentricCoordinates {
    double longitude_deg = 0.0;         ///< 地面视黄经 [0, 360)
    double latitude_deg = 0.0;          ///< 地面视黄纬 [-90, 90]
    double right_ascension_deg = 0.0;   ///< 地面视赤经 [0, 360)
    double declination_deg = 0.0;       ///< 地面视赤纬 [-90, 90]
    double geocentric_distance_km = 0.0;
    double topocentric_distance_km = 0.0;
    /// 地面距离 / 地心距离（同一物理球体的视半径比 `s_geo / s_topo` 等于
    /// 此比值的倒数；即视半直径放大因子为 `geocentric / topocentric`）。
    double distance_ratio_topo_over_geo = 1.0;
    /// 赤道水平视差 `asin(R_eq / D_geo)`，单位度。
    double equatorial_horizontal_parallax_deg = 0.0;
    /// 地心视方向与地面视方向的夹角（视角位移），单位角秒。
    double shift_arcsec = 0.0;
    /// 地面视黄经 − 地心视黄经（归一到 `(-180, 180]`）。
    double delta_longitude_deg = 0.0;
    /// 地面视黄纬 − 地心视黄纬（度）。
    double delta_latitude_deg = 0.0;
};

/// 从地心视黄道坐标（日期真黄道）与地心距离求地面测站视位置（精确向量法）。
///
/// 参数：`geocentric_distance_km` 为地心距离（km，> 0）；`latitude_deg` 为
/// 观测站大地纬度（[-90, 90]，北纬正）；`longitude_deg` 为地理经度（[-180, 180]，
/// 东经正）；`elevation_m` 为海拔高程（**米**，WGS84 椭球面以上，允许
/// [-2000, 100000]）；`gast_deg` 为格林尼治视恒星时（度）；`true_obliquity_deg`
/// 为日期真黄赤交角（度，(0, 90)）。
/// 纯几何函数，不访问 provider、系统时钟或系统文件。错误前缀
/// `topocentric parallax: `。见 ADR-0575。
[[nodiscard]] std::expected<TopocentricCoordinates, std::string>
topocentric_parallax_from_ecliptic(
    double geocentric_longitude_deg, double geocentric_latitude_deg,
    double geocentric_distance_km, double latitude_deg,
    double longitude_deg, double elevation_m, double gast_deg,
    double true_obliquity_deg);

/// 从地心视赤道坐标（日期真赤道赤经/赤纬）求地面测站视位置（同一精确向量核）。
/// 角度单位均为度，其余参数与 `topocentric_parallax_from_ecliptic` 相同。
[[nodiscard]] std::expected<TopocentricCoordinates, std::string>
topocentric_parallax_from_equatorial(
    double geocentric_ra_deg, double geocentric_dec_deg,
    double geocentric_distance_km, double latitude_deg,
    double longitude_deg, double elevation_m, double gast_deg,
    double true_obliquity_deg);

/// 单天体星历视位置的地心→地面视差改正结果。
struct TopocentricBodyPosition {
    Body body = Body::Moon;
    EclipticPosition geocentric{};  ///< provider 原始地心视位置（黄道）
    TopocentricCoordinates topo{};  ///< 地面视位置与偏移
};

/// 一次求十曜（`Sun`..`Pluto`）地面视位置的结果集合。
struct TopocentricBodySet {
    double jd_tdb = 0.0;
    double latitude_deg = 0.0;
    double longitude_deg = 0.0;
    double elevation_m = 0.0;
    double gast_deg = 0.0;
    std::vector<TopocentricBodyPosition> positions;  ///< 固定 10 项（太阳至冥王星）
};

/// 由星历 provider 求单天体在指定地面测站的 Topocentric 视位置。
///
/// 取 `provider.apparent_geocentric_ecliptic(body, jd_tdb)` 的地心视黄经/黄纬与
/// 地心距离（已含光行时、周年光行差、岁差与章动），再以 `tyme::time` 求 UT1/TT
/// 并用 `earth_orientation` 求 GAST 与真黄赤交角，最后做精确测站向量平移。
/// 拒绝 `Body::Earth`；provider 或参数错误带 `topocentric body position` 前缀
/// 返回。本函数在 `qizheng_core` 内自包含，仅链接 `Qizheng::Core` 即可用。
[[nodiscard]] std::expected<TopocentricBodyPosition, std::string>
topocentric_body_position(const EphemerisProvider& provider, Body body,
                          double jd_tdb, double latitude_deg,
                          double longitude_deg, double elevation_m);

/// 一次求十曜（太阳、月亮、水星、金星、火星、木星、土星、天王星、海王星、冥王星，
/// 固定 10 项）在指定地面测站的 Topocentric 视位置；任一天体失败整体报错
/// （前缀 `topocentric body positions`），不静默跳过。
[[nodiscard]] std::expected<TopocentricBodySet, std::string>
topocentric_body_positions(const EphemerisProvider& provider, double jd_tdb,
                           double latitude_deg, double longitude_deg,
                           double elevation_m);


/// 地平线下折射处理模式（吸收 JPL Horizons 公开算法经验：Sæmundsson 公式在
/// h = -5.11° 处发散，Horizons 对输入公式高度钳制在 -1°）。
enum class RefractionBelowHorizonMode : std::uint8_t {
    /// 默认物理延拓：h ∈ [-1°, 90°] 按公式正常计算；h < -1° 时折射量从
    /// R(-1°) 随深度线性递减，到天底 h = -90° 处严格降为 0（函数值连续、
    /// 深度单调递减，符合地平线下无大气光通路时折射趋零的物理直觉）。
    TaperLinearlyToZero = 0,
    /// JPL Horizons 式恒值钳制：h < -1° 时恒取 h = -1° 处计算的折射量
    /// （加到原始输入高度上，函数值连续，但天底仍有 R(-1°) 抬升量）。
    ClampConstant = 1,
    /// 输入高度低于 -1° 时直接返回错误（严格公式有效域模式）。
    Error = 2,
};

/// 大气折射选项（标准大气：气压 1010 hPa、温度 10°C、黄光）。
struct RefractionOptions {
    RefractionBelowHorizonMode below_horizon =
        RefractionBelowHorizonMode::TaperLinearlyToZero;
    double pressure_hpa = 1010.0;  ///< 气压 hPa（mbar），允许 [0, 1200]；0 表示零折射
    double temperature_c = 10.0;   ///< 温度 °C，允许 (-100, 80)
};

/// Sæmundsson 公式（Meeus 16.4）：由**真高度**（不含折射的几何高度）求加到
/// 高度上的折射抬升（返回值单位角分，恒非负在有效域内）。适用于真高度 >= -1°
/// （低于 -1° 默认线性递减至天底为 0，也可选 `ClampConstant` 或 `Error`）。错误前缀 `refraction: `。
[[nodiscard]] std::expected<double, std::string>
refraction_lift_from_true_arcmin(double true_altitude_deg,
                                 const RefractionOptions& options = {});

/// Bennett 公式（Meeus 16.3）：由**视高度**（实测含折射高度）求折射量
/// （返回值单位角分，求**真高度需从视高度减去它**）。
/// 注意：参数必须是视高度 `apparent_altitude_deg`，不要直接传入真高度！
[[nodiscard]] std::expected<double, std::string>
refraction_from_apparent_arcmin(double apparent_altitude_deg,
                                const RefractionOptions& options = {});

/// 修正 Bennett 公式（Meeus p.107 修正项 `R − 0.06 sin(14.7 R + 13)`，
/// 输入视高度，返回应减去的角分；Meeus 标称精度约 0.015 角分）。
[[nodiscard]] std::expected<double, std::string>
refraction_corrected_from_apparent_arcmin(
    double apparent_altitude_deg, const RefractionOptions& options = {});

/// 天顶距正切经典公式（Meeus 16.1 视高度输入 / 16.2 真高度输入），仅适用
/// 于**高度 > 15°**（否则返回错误），返回对应折射角（单位角秒；`is_true_input`
/// 为 false 时返回从视高度减去的量，true 时返回加到真高度上的量）。
[[nodiscard]] std::expected<double, std::string>
refraction_tan_z_arcsec(double altitude_deg, bool is_true_input,
                        const RefractionOptions& options = {});

/// 赤道坐标到测站地平坐标（高度角 h ∈ [-90, 90]，方位角 A 自正北向东
/// 顺时针 [0, 360)）。使用大地纬度定义局部东/北/天顶三轴；给定 `ra_deg`、
/// `dec_deg`、`latitude_deg`、`longitude_deg`（东经正）与 `gast_deg`。
struct HorizontalCoordinates {
    double altitude_deg = 0.0;
    double azimuth_deg = 0.0;
};

[[nodiscard]] std::expected<HorizontalCoordinates, std::string>
equatorial_to_horizontal(double right_ascension_deg, double declination_deg,
                         double latitude_deg, double longitude_deg,
                         double gast_deg);

/// 周日光行差（地球自转线速度引起的光行差）常数与赤道坐标计算。
/// 地球恒星自转角速度 `7.2921150e-5 rad/s` 乘赤道半径得赤道线速度约
/// `0.4651 km/s`，光速取精确值 `299792.458 km/s`（赤道常数约 `0.320″`）。
struct EquatorialCoordinates {
    double right_ascension_deg = 0.0;
    double declination_deg = 0.0;
};

[[nodiscard]] std::expected<EquatorialCoordinates, std::string>
diurnal_aberration_equatorial(double right_ascension_deg,
                              double declination_deg, double latitude_deg,
                              double longitude_deg, double elevation_m,
                              double gast_deg);

/// 地面完整观测链的阶段坐标（均含真黄道经纬度、真赤道经纬度与地平高度/方位）。
struct ObservedStage {
    double longitude_deg = 0.0;
    double latitude_deg = 0.0;
    double right_ascension_deg = 0.0;
    double declination_deg = 0.0;
    double altitude_deg = 0.0;
    double azimuth_deg = 0.0;
};

/// 地面观测位置链选项（三阶段各自显式可开关；默认开启几何视差与周日光行差、
/// 默认关闭大气折射以保持星盘“无折射”惯例）。折射方向由真高度求视高度
/// （Sæmundsson 公式 16.4）。
struct ObservedPositionOptions {
    bool include_parallax = true;
    bool include_diurnal_aberration = true;
    bool include_refraction = false;
    RefractionOptions refraction{};
};

struct ObservedBodyPosition {
    Body body = Body::Moon;
    EclipticPosition geocentric{};  ///< provider 原始地心视位置
    ObservedStage stage{};          ///< 最终所选各阶段之后的完整位置
    ObservedStage stage_after_parallax{};      ///< 视差后（未视差则等于地心投影）
    ObservedStage stage_after_aberration{};    ///< 周日光行差后
    double refraction_lift_arcmin = 0.0;       ///< 本阶段折射抬升量（未开折射为 0）
    double delta_longitude_from_geo_deg = 0.0; ///< 最终黄经 − 地心黄经（-180,180]
};

struct ObservedBodySet {
    double jd_tdb = 0.0;
    double latitude_deg = 0.0;
    double longitude_deg = 0.0;
    double elevation_m = 0.0;
    ObservedPositionOptions options{};
    std::vector<ObservedBodyPosition> positions;  ///< 固定 10 项十曜
};

/// 单天体地面完整观测链计算（由 provider 取地心视位置）。
[[nodiscard]] std::expected<ObservedBodyPosition, std::string>
observed_body_position(const EphemerisProvider& provider, Body body,
                       double jd_tdb, double latitude_deg,
                       double longitude_deg, double elevation_m,
                       const ObservedPositionOptions& options = {});

/// 十曜地面完整观测位置（固定 10 项，任一失败整体报错）。
[[nodiscard]] std::expected<ObservedBodySet, std::string>
observed_body_positions(const EphemerisProvider& provider, double jd_tdb,
                        double latitude_deg, double longitude_deg,
                        double elevation_m,
                        const ObservedPositionOptions& options = {});

/// 纯坐标地面完整观测链结果（与 provider 无关的精确几何核）。
struct ObservedPureResult {
    ObservedStage stage{};                  ///< 最终位置
    ObservedStage stage_after_parallax{};   ///< 视差后（未开视差时为地心方向水平投影）
    ObservedStage stage_after_aberration{}; ///< 周日光行差后
    double refraction_lift_arcmin = 0.0;    ///< 折射抬升（角分）
};

/// 纯坐标地面完整观测链（精确向量法：几何视差平移 → 周日光行差叠加 →
/// 大气折射沿局部天顶抬升且方位不变）。当 `include_parallax=true` 且其余
/// 两项 false 时，最终黄经/黄纬与 ADR-0575 `topocentric_parallax_from_ecliptic`
/// 严格一致。错误前缀 `observed position: `。见 ADR-0576。
[[nodiscard]] std::expected<ObservedPureResult, std::string>
observed_position_from_ecliptic(
    double geocentric_longitude_deg, double geocentric_latitude_deg,
    double geocentric_distance_km, double latitude_deg,
    double longitude_deg, double elevation_m, double gast_deg,
    double true_obliquity_deg, const ObservedPositionOptions& options = {});

}  // namespace qizheng
