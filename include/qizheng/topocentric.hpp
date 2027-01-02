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

}  // namespace qizheng
