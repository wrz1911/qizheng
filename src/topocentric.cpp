#include "qizheng/topocentric.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

#include "qizheng/sidereal.hpp"
#include "tyme/time/time.h"

namespace qizheng {
namespace {

constexpr double kPi = std::numbers::pi;

double norm360(double deg) noexcept {
    double r = std::fmod(deg, 360.0);
    if (r < 0.0) {
        r += 360.0;
    }
    return r;
}

double norm180(double deg) noexcept {
    double d = std::fmod(deg, 360.0);
    if (d > 180.0) {
        d -= 360.0;
    } else if (d <= -180.0) {
        d += 360.0;
    }
    return d;
}

struct EqVec {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

std::expected<TopocentricCoordinates, std::string>
compute_topo_from_eq_unit(double ux, double uy, double uz,
                          double geocentric_distance_km, double latitude_deg,
                          double longitude_deg, double elevation_m,
                          double gast_deg, double true_obliquity_deg) {
    const auto fail = [](const std::string& detail) {
        return std::unexpected("topocentric parallax: " + detail);
    };
    if (!std::isfinite(geocentric_distance_km) || geocentric_distance_km <= 0.0) {
        return fail("geocentric_distance_km must be finite and greater than zero");
    }
    if (!std::isfinite(latitude_deg) || latitude_deg < -90.0 || latitude_deg > 90.0) {
        return fail("latitude_deg must be finite and in [-90, 90]");
    }
    if (!std::isfinite(longitude_deg) || longitude_deg < -180.0 || longitude_deg > 180.0) {
        return fail("longitude_deg must be finite and in [-180, 180]");
    }
    if (!std::isfinite(elevation_m) || elevation_m < -2000.0 || elevation_m > 100000.0) {
        return fail("elevation_m must be finite and in [-2000, 100000] meters");
    }
    if (!std::isfinite(gast_deg)) {
        return fail("gast_deg must be finite");
    }
    if (!std::isfinite(true_obliquity_deg) || true_obliquity_deg <= 0.0 ||
        true_obliquity_deg >= 90.0) {
        return fail("true_obliquity_deg must be finite and in (0, 90)");
    }

    const double d_geo = geocentric_distance_km;
    const EqVec geo{ux * d_geo, uy * d_geo, uz * d_geo};

    // WGS84 椭球测站在日期真赤道系中的位置（LAST = GAST + 地理经度）。
    const double a = kWgs84EquatorialRadiusKm;
    const double f = kWgs84Flattening;
    const double e2 = f * (2.0 - f);
    const double phi = latitude_deg * kPi / 180.0;
    const double h_km = elevation_m / 1000.0;
    const double sin_phi = std::sin(phi);
    const double cos_phi = std::cos(phi);
    const double n_rad = a / std::sqrt(1.0 - e2 * sin_phi * sin_phi);
    const double r_cyl = (n_rad + h_km) * cos_phi;
    const double z_site = (n_rad * (1.0 - e2) + h_km) * sin_phi;
    const double last_rad =
        norm360(gast_deg + longitude_deg) * kPi / 180.0;
    const EqVec obs{r_cyl * std::cos(last_rad), r_cyl * std::sin(last_rad), z_site};

    const EqVec top{geo.x - obs.x, geo.y - obs.y, geo.z - obs.z};
    const double d_topo =
        std::sqrt(top.x * top.x + top.y * top.y + top.z * top.z);
    if (!std::isfinite(d_topo) || d_topo <= 0.0) {
        return fail("degenerate topocentric position vector");
    }

    const double ra_deg = norm360(std::atan2(top.y, top.x) * 180.0 / kPi);
    const double dec_deg =
        std::asin(std::clamp(top.z / d_topo, -1.0, 1.0)) * 180.0 / kPi;

    // 日期真赤道转日期真黄道（绕 x 轴旋转 -eps）。
    const double eps = true_obliquity_deg * kPi / 180.0;
    const double cos_eps = std::cos(eps);
    const double sin_eps = std::sin(eps);
    const double xe = top.x;
    const double ye = cos_eps * top.y + sin_eps * top.z;
    const double ze = -sin_eps * top.y + cos_eps * top.z;
    const double lon_topo = norm360(std::atan2(ye, xe) * 180.0 / kPi);
    const double lat_topo =
        std::asin(std::clamp(ze / d_topo, -1.0, 1.0)) * 180.0 / kPi;

    // 地心方向与地面方向的夹角用 atan2(|cross|, dot) 计算，在小角度下精度最佳。
    const double g_len =
        std::sqrt(geo.x * geo.x + geo.y * geo.y + geo.z * geo.z);
    const double gx = geo.x / g_len, gy = geo.y / g_len, gz = geo.z / g_len;
    const double tx = top.x / d_topo, ty = top.y / d_topo, tz = top.z / d_topo;
    const double cx = gy * tz - gz * ty;
    const double cy = gz * tx - gx * tz;
    const double cz = gx * ty - gy * tx;
    const double cross_norm = std::sqrt(cx * cx + cy * cy + cz * cz);
    const double dot = std::clamp(gx * tx + gy * ty + gz * tz, -1.0, 1.0);
    const double shift_rad = std::atan2(cross_norm, dot);

    TopocentricCoordinates out;
    out.longitude_deg = lon_topo;
    out.latitude_deg = lat_topo;
    out.right_ascension_deg = ra_deg;
    out.declination_deg = dec_deg;
    out.geocentric_distance_km = d_geo;
    out.topocentric_distance_km = d_topo;
    out.distance_ratio_topo_over_geo = d_topo / d_geo;
    out.equatorial_horizontal_parallax_deg =
        std::asin(std::clamp(a / d_geo, -1.0, 1.0)) * 180.0 / kPi;
    out.shift_arcsec = shift_rad * 180.0 / kPi * 3600.0;
    out.delta_longitude_deg = 0.0;  // 由公开入口按对应参考系填入
    out.delta_latitude_deg = 0.0;
    return out;
}

}  // namespace

std::expected<TopocentricCoordinates, std::string>
topocentric_parallax_from_ecliptic(
    double geocentric_longitude_deg, double geocentric_latitude_deg,
    double geocentric_distance_km, double latitude_deg,
    double longitude_deg, double elevation_m, double gast_deg,
    double true_obliquity_deg) {
    if (!std::isfinite(geocentric_longitude_deg) ||
        !std::isfinite(geocentric_latitude_deg) ||
        std::abs(geocentric_latitude_deg) > 90.0) {
        return std::unexpected(
            "topocentric parallax: invalid geocentric longitude/latitude");
    }
    const double lon = geocentric_longitude_deg * kPi / 180.0;
    const double lat = geocentric_latitude_deg * kPi / 180.0;
    const double eps = true_obliquity_deg * kPi / 180.0;
    const double cos_lat = std::cos(lat);
    // 黄道 -> 真赤道单位向量（R_x(+eps)）。
    const double ux = cos_lat * std::cos(lon);
    const double uy = cos_lat * std::sin(lon) * std::cos(eps) -
                      std::sin(lat) * std::sin(eps);
    const double uz = cos_lat * std::sin(lon) * std::sin(eps) +
                      std::sin(lat) * std::cos(eps);
    auto out = compute_topo_from_eq_unit(
        ux, uy, uz, geocentric_distance_km, latitude_deg, longitude_deg,
        elevation_m, gast_deg, true_obliquity_deg);
    if (!out) {
        return out;
    }
    out->delta_longitude_deg = norm180(out->longitude_deg - geocentric_longitude_deg);
    out->delta_latitude_deg = out->latitude_deg - geocentric_latitude_deg;
    return out;
}

std::expected<TopocentricCoordinates, std::string>
topocentric_parallax_from_equatorial(
    double geocentric_ra_deg, double geocentric_dec_deg,
    double geocentric_distance_km, double latitude_deg,
    double longitude_deg, double elevation_m, double gast_deg,
    double true_obliquity_deg) {
    if (!std::isfinite(geocentric_ra_deg) || !std::isfinite(geocentric_dec_deg) ||
        std::abs(geocentric_dec_deg) > 90.0) {
        return std::unexpected(
            "topocentric parallax: invalid geocentric RA/Dec");
    }
    const double ra = geocentric_ra_deg * kPi / 180.0;
    const double dec = geocentric_dec_deg * kPi / 180.0;
    const double cos_dec = std::cos(dec);
    const double ux = cos_dec * std::cos(ra);
    const double uy = cos_dec * std::sin(ra);
    const double uz = std::sin(dec);
    auto out = compute_topo_from_eq_unit(
        ux, uy, uz, geocentric_distance_km, latitude_deg, longitude_deg,
        elevation_m, gast_deg, true_obliquity_deg);
    if (!out) {
        return out;
    }
    // 赤道入口的 delta_longitude/latitude 回显相对地面赤道投影的对应差值：
    // 黄经差由地心方向转黄道计算。
    const double eps = true_obliquity_deg * kPi / 180.0;
    const double cos_eps = std::cos(eps);
    const double sin_eps = std::sin(eps);
    const double y_geo_ecl = cos_eps * uy + sin_eps * uz;
    const double z_geo_ecl = -sin_eps * uy + cos_eps * uz;
    const double geo_lon_deg = norm360(std::atan2(y_geo_ecl, ux) * 180.0 / kPi);
    const double geo_lat_deg =
        std::asin(std::clamp(z_geo_ecl, -1.0, 1.0)) * 180.0 / kPi;
    out->delta_longitude_deg = norm180(out->longitude_deg - geo_lon_deg);
    out->delta_latitude_deg = out->latitude_deg - geo_lat_deg;
    return out;
}

std::expected<TopocentricBodyPosition, std::string>
topocentric_body_position(const EphemerisProvider& provider, Body body,
                          double jd_tdb, double latitude_deg,
                          double longitude_deg, double elevation_m) {
    const auto fail = [](const std::string& detail) {
        return std::unexpected("topocentric body position: " + detail);
    };
    if (body == Body::Earth || static_cast<unsigned>(body) >= 10u) {
        return fail("body must be one of the ten planets/luminaries (not Earth)");
    }
    if (!std::isfinite(jd_tdb)) {
        return fail("jd_tdb must be finite");
    }
    const auto geo = provider.apparent_geocentric_ecliptic(body, jd_tdb);
    if (!geo) {
        return fail(std::string(body_name(body)) + ": " + geo.error());
    }
    const auto ut1_jd = tyme::time::ut1_jd_from_tdb(jd_tdb);
    const auto tt_jd = tyme::time::tt_jd_from_tdb(jd_tdb);
    if (!ut1_jd || !tt_jd) {
        return fail(!ut1_jd ? ut1_jd.error() : tt_jd.error());
    }
    const auto eo = earth_orientation(*ut1_jd, *tt_jd);
    if (!eo) {
        return fail(eo.error());
    }
    const auto topo = topocentric_parallax_from_ecliptic(
        geo->longitude_deg, geo->latitude_deg, geo->distance_km, latitude_deg,
        longitude_deg, elevation_m, eo->gast_deg, eo->true_obliquity_deg);
    if (!topo) {
        return fail(topo.error());
    }
    TopocentricBodyPosition out;
    out.body = body;
    out.geocentric = *geo;
    out.topo = *topo;
    return out;
}

std::expected<TopocentricBodySet, std::string>
topocentric_body_positions(const EphemerisProvider& provider, double jd_tdb,
                           double latitude_deg, double longitude_deg,
                           double elevation_m) {
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected("topocentric body positions: jd_tdb must be finite");
    }
    TopocentricBodySet out;
    out.jd_tdb = jd_tdb;
    out.latitude_deg = latitude_deg;
    out.longitude_deg = longitude_deg;
    out.elevation_m = elevation_m;
    out.positions.reserve(10);
    for (int i = 0; i < 10; ++i) {
        const auto one = topocentric_body_position(
            provider, static_cast<Body>(i), jd_tdb, latitude_deg, longitude_deg,
            elevation_m);
        if (!one) {
            return std::unexpected(
                "topocentric body positions: " + one.error());
        }
        out.positions.push_back(*one);
    }
    const auto ut1_jd = tyme::time::ut1_jd_from_tdb(jd_tdb);
    const auto tt_jd = tyme::time::tt_jd_from_tdb(jd_tdb);
    if (ut1_jd && tt_jd) {
        const auto eo = earth_orientation(*ut1_jd, *tt_jd);
        if (eo) {
            out.gast_deg = eo->gast_deg;
        }
    }
    return out;
}


namespace {

constexpr double kSpeedOfLightKmPerSec = 299792.458;
constexpr double kEarthSiderealOmegaRadPerSec = 7.2921150e-5;

double eq_norm360(double deg) noexcept {
    double r = std::fmod(deg, 360.0);
    return r < 0.0 ? r + 360.0 : r;
}

double eq_norm180(double deg) noexcept {
    double d = std::fmod(deg, 360.0);
    if (d > 180.0) d -= 360.0;
    else if (d <= -180.0) d += 360.0;
    return d;
}

struct Vec3D {
    double x = 0.0, y = 0.0, z = 0.0;
};

Vec3D eq_eq_to_ecl(double x, double y, double z, double eps_deg) {
    const double eps = eps_deg * kPi / 180.0;
    const double c = std::cos(eps), s = std::sin(eps);
    return Vec3D{x, c * y + s * z, -s * y + c * z};
}

ObservedStage make_stage_from_eq_unit(double ux, double uy, double uz,
                                      double latitude_deg, double longitude_deg,
                                      double gast_deg, double eps_deg) {
    const double norm = std::sqrt(ux * ux + uy * uy + uz * uz);
    const double x = ux / norm, y = uy / norm, z = uz / norm;
    const double ra = eq_norm360(std::atan2(y, x) * 180.0 / kPi);
    const double dec =
        std::atan2(z, std::sqrt(x * x + y * y)) * 180.0 / kPi;

    const Vec3D e = eq_eq_to_ecl(x, y, z, eps_deg);
    const double lon = eq_norm360(std::atan2(e.y, e.x) * 180.0 / kPi);
    const double lat =
        std::atan2(e.z, std::sqrt(e.x * e.x + e.y * e.y)) * 180.0 / kPi;

    // 局部东/北/天顶三轴（大地纬度）。
    const double phi = latitude_deg * kPi / 180.0;
    const double last = eq_norm360(gast_deg + longitude_deg) * kPi / 180.0;
    const double eE_x = -std::sin(last), eE_y = std::cos(last);
    const double eN_x = -std::sin(phi) * std::cos(last);
    const double eN_y = -std::sin(phi) * std::sin(last);
    const double eN_z = std::cos(phi);
    const double eZ_x = std::cos(phi) * std::cos(last);
    const double eZ_y = std::cos(phi) * std::sin(last);
    const double eZ_z = std::sin(phi);
    const double sE = x * eE_x + y * eE_y;
    const double sN = x * eN_x + y * eN_y + z * eN_z;
    const double sZ = x * eZ_x + y * eZ_y + z * eZ_z;

    ObservedStage st;
    st.longitude_deg = lon;
    st.latitude_deg = lat;
    st.right_ascension_deg = ra;
    st.declination_deg = dec;
    st.altitude_deg =
        std::atan2(sZ, std::sqrt(sE * sE + sN * sN)) * 180.0 / kPi;
    st.azimuth_deg = eq_norm360(std::atan2(sE, sN) * 180.0 / kPi);
    return st;
}

std::expected<double, std::string> ref_pressure_temp_factor(
    const RefractionOptions& options) {
    if (!std::isfinite(options.pressure_hpa) || options.pressure_hpa < 0.0 ||
        options.pressure_hpa > 1200.0) {
        return std::unexpected("refraction: pressure_hpa must be in [0, 1200]");
    }
    if (!std::isfinite(options.temperature_c) || options.temperature_c <= -100.0 ||
        options.temperature_c >= 80.0) {
        return std::unexpected("refraction: temperature_c must be in (-100, 80)");
    }
    return (options.pressure_hpa / 1010.0) *
           (283.0 / (273.0 + options.temperature_c));
}

}  // namespace

std::expected<double, std::string>
refraction_lift_from_true_arcmin(double true_altitude_deg,
                                 const RefractionOptions& options) {
    const auto factor = ref_pressure_temp_factor(options);
    if (!factor) return std::unexpected(factor.error());
    if (!std::isfinite(true_altitude_deg) || true_altitude_deg < -90.0 ||
        true_altitude_deg > 90.0) {
        return std::unexpected("refraction: true_altitude_deg must be in [-90, 90]");
    }
    const auto formula_at = [](double h) {
        const double angle = (h + 10.3 / (h + 5.11)) * kPi / 180.0;
        return 1.02 / std::tan(angle);
    };
    double r_std = formula_at(std::max(true_altitude_deg, -1.0));
    if (true_altitude_deg < -1.0) {
        if (options.below_horizon == RefractionBelowHorizonMode::Error) {
            return std::unexpected("refraction: true altitude below -1 deg rejected");
        }
        if (options.below_horizon == RefractionBelowHorizonMode::TaperLinearlyToZero) {
            // 天底 (-90°) 为 0，-1° 处为 R(-1°) 的线性衰减因子
            const double t = std::clamp((true_altitude_deg + 90.0) / 89.0, 0.0, 1.0);
            r_std *= t;
        } else if (options.below_horizon != RefractionBelowHorizonMode::ClampConstant) {
            return std::unexpected("refraction: invalid below_horizon mode");
        }
    }
    return (*factor) * r_std;
}

std::expected<double, std::string>
refraction_from_apparent_arcmin(double apparent_altitude_deg,
                                const RefractionOptions& options) {
    const auto factor = ref_pressure_temp_factor(options);
    if (!factor) return std::unexpected(factor.error());
    if (!std::isfinite(apparent_altitude_deg) || apparent_altitude_deg < -90.0 ||
        apparent_altitude_deg > 90.0) {
        return std::unexpected("refraction: apparent_altitude_deg must be in [-90, 90]");
    }
    const auto formula_at = [](double h) {
        const double angle = (h + 7.31 / (h + 4.4)) * kPi / 180.0;
        return 1.0 / std::tan(angle);
    };
    double r_std = formula_at(std::max(apparent_altitude_deg, -1.0));
    if (apparent_altitude_deg < -1.0) {
        if (options.below_horizon == RefractionBelowHorizonMode::Error) {
            return std::unexpected("refraction: apparent altitude below -1 deg rejected");
        }
        if (options.below_horizon == RefractionBelowHorizonMode::TaperLinearlyToZero) {
            const double t = std::clamp((apparent_altitude_deg + 90.0) / 89.0, 0.0, 1.0);
            r_std *= t;
        } else if (options.below_horizon != RefractionBelowHorizonMode::ClampConstant) {
            return std::unexpected("refraction: invalid below_horizon mode");
        }
    }
    return (*factor) * r_std;
}

std::expected<double, std::string>
refraction_corrected_from_apparent_arcmin(
    double apparent_altitude_deg, const RefractionOptions& options) {
    const auto base =
        refraction_from_apparent_arcmin(apparent_altitude_deg, options);
    if (!base) return base;
    // 注意：修正项作用于未乘气压温度因子的原始 Bennett R（Meeus 原式 R 为
    // 标准大气折射分；气候因子只缩放角度整体）。
    const auto factor = ref_pressure_temp_factor(options);
    const double raw_h = std::max(apparent_altitude_deg, -1.0);
    const double raw_angle = (raw_h + 7.31 / (raw_h + 4.4)) * kPi / 180.0;
    double r_raw = 1.0 / std::tan(raw_angle);
    if (apparent_altitude_deg < -1.0 &&
        options.below_horizon == RefractionBelowHorizonMode::TaperLinearlyToZero) {
        r_raw *= std::clamp((apparent_altitude_deg + 90.0) / 89.0, 0.0, 1.0);
    }
    const double corrected =
        r_raw - 0.06 * std::sin((14.7 * r_raw + 13.0) * kPi / 180.0);
    (void)base;
    return (*factor) * corrected;
}

std::expected<double, std::string>
refraction_tan_z_arcsec(double altitude_deg, bool is_true_input,
                        const RefractionOptions& options) {
    const auto factor = ref_pressure_temp_factor(options);
    if (!factor) return std::unexpected(factor.error());
    if (!std::isfinite(altitude_deg) || altitude_deg <= 15.0 || altitude_deg > 90.0) {
        return std::unexpected("refraction: tan-z formula requires altitude in (15, 90]");
    }
    const double z = (90.0 - altitude_deg) * kPi / 180.0;
    const double t = std::tan(z);
    const double r_sec = is_true_input ? (58.276 * t - 0.0824 * t * t * t)
                                       : (58.294 * t - 0.0668 * t * t * t);
    return (*factor) * r_sec;
}

std::expected<HorizontalCoordinates, std::string>
equatorial_to_horizontal(double right_ascension_deg, double declination_deg,
                         double latitude_deg, double longitude_deg,
                         double gast_deg) {
    if (!std::isfinite(right_ascension_deg) || !std::isfinite(declination_deg) ||
        std::abs(declination_deg) > 90.0 || !std::isfinite(latitude_deg) ||
        latitude_deg < -90.0 || latitude_deg > 90.0 ||
        !std::isfinite(longitude_deg) || longitude_deg < -180.0 ||
        longitude_deg > 180.0 || !std::isfinite(gast_deg)) {
        return std::unexpected("horizontal coordinates: invalid input");
    }
    const double ra = right_ascension_deg * kPi / 180.0;
    const double dec = declination_deg * kPi / 180.0;
    const double ux = std::cos(dec) * std::cos(ra);
    const double uy = std::cos(dec) * std::sin(ra);
    const double uz = std::sin(dec);
    const double phi = latitude_deg * kPi / 180.0;
    const double last = eq_norm360(gast_deg + longitude_deg) * kPi / 180.0;
    const double sE = ux * (-std::sin(last)) + uy * std::cos(last);
    const double sN = ux * (-std::sin(phi) * std::cos(last)) +
                      uy * (-std::sin(phi) * std::sin(last)) + uz * std::cos(phi);
    const double sZ = ux * (std::cos(phi) * std::cos(last)) +
                      uy * (std::cos(phi) * std::sin(last)) + uz * std::sin(phi);
    HorizontalCoordinates out;
    out.altitude_deg =
        std::atan2(sZ, std::sqrt(sE * sE + sN * sN)) * 180.0 / kPi;
    out.azimuth_deg = eq_norm360(std::atan2(sE, sN) * 180.0 / kPi);
    return out;
}

std::expected<EquatorialCoordinates, std::string>
diurnal_aberration_equatorial(double right_ascension_deg,
                              double declination_deg, double latitude_deg,
                              double longitude_deg, double elevation_m,
                              double gast_deg) {
    // 用与完整观测链相同的精确向量逻辑独立实现
    if (!std::isfinite(right_ascension_deg) || !std::isfinite(declination_deg) ||
        std::abs(declination_deg) > 90.0 || !std::isfinite(latitude_deg) ||
        latitude_deg < -90.0 || latitude_deg > 90.0 || !std::isfinite(gast_deg) ||
        !std::isfinite(longitude_deg) || !std::isfinite(elevation_m)) {
        return std::unexpected("diurnal aberration: invalid input");
    }
    const double ra = right_ascension_deg * kPi / 180.0;
    const double dec = declination_deg * kPi / 180.0;
    const double ux = std::cos(dec) * std::cos(ra);
    const double uy = std::cos(dec) * std::sin(ra);
    const double uz = std::sin(dec);
    // 仅需要测站速度向量：与纬度经度高程有关
    const double phi = latitude_deg * kPi / 180.0;
    const double last = eq_norm360(gast_deg + longitude_deg) * kPi / 180.0;
    const double r_cyl_km =
        (kWgs84EquatorialRadiusKm + elevation_m / 1000.0) * std::cos(phi);
    // v = Ω × r_obs（在局部坐标轴下），x_obs = r cos(last), y_obs = r sin(last)
    const double ox = r_cyl_km * std::cos(last), oy = r_cyl_km * std::sin(last);
    const double vx = -kEarthSiderealOmegaRadPerSec * oy;
    const double vy = kEarthSiderealOmegaRadPerSec * ox;
    const double ax = ux + vx / kSpeedOfLightKmPerSec;
    const double ay = uy + vy / kSpeedOfLightKmPerSec;
    const double az = uz;
    EquatorialCoordinates out;
    out.right_ascension_deg = eq_norm360(std::atan2(ay, ax) * 180.0 / kPi);
    out.declination_deg = std::atan2(az, std::sqrt(ax * ax + ay * ay)) * 180.0 / kPi;
    return out;
}

std::expected<ObservedPureResult, std::string>
observed_position_from_ecliptic(
    double geocentric_longitude_deg, double geocentric_latitude_deg,
    double geocentric_distance_km, double latitude_deg,
    double longitude_deg, double elevation_m, double gast_deg,
    double true_obliquity_deg, const ObservedPositionOptions& options) {
    const auto fail = [](const std::string& detail) {
        return std::unexpected("observed position: " + detail);
    };
    if (!std::isfinite(geocentric_longitude_deg) ||
        !std::isfinite(geocentric_latitude_deg) ||
        std::abs(geocentric_latitude_deg) > 90.0 ||
        !std::isfinite(geocentric_distance_km) || geocentric_distance_km <= 0.0 ||
        !std::isfinite(latitude_deg) || latitude_deg < -90.0 || latitude_deg > 90.0 ||
        !std::isfinite(longitude_deg) || longitude_deg < -180.0 || longitude_deg > 180.0 ||
        !std::isfinite(elevation_m) || elevation_m < -2000.0 || elevation_m > 100000.0 ||
        !std::isfinite(gast_deg) || !std::isfinite(true_obliquity_deg) ||
        true_obliquity_deg <= 0.0 || true_obliquity_deg >= 90.0) {
        return fail("invalid input coordinate, site, or obliquity parameters");
    }
    // 校验折射选项合法（即使未开折射也保证参数值合法，提前暴露配置错误）
    if (const auto chk = ref_pressure_temp_factor(options.refraction); !chk) {
        return fail(chk.error());
    }

    // 初始赤道单位向量（地心视方向）。
    const double lon0 = geocentric_longitude_deg * kPi / 180.0;
    const double lat0 = geocentric_latitude_deg * kPi / 180.0;
    const double eps = true_obliquity_deg * kPi / 180.0;
    const double cb = std::cos(lat0);
    double ux = cb * std::cos(lon0);
    double uy = cb * std::sin(lon0) * std::cos(eps) - std::sin(lat0) * std::sin(eps);
    double uz = cb * std::sin(lon0) * std::sin(eps) + std::sin(lat0) * std::cos(eps);
    double dir_x = ux, dir_y = uy, dir_z = uz;

    const double phi = latitude_deg * kPi / 180.0;
    const double last = eq_norm360(gast_deg + longitude_deg) * kPi / 180.0;

    // 1) 几何周日视差（测站向量平移）
    if (options.include_parallax) {
        const double f = kWgs84Flattening;
        const double e2 = f * (2.0 - f);
        const double n_rad = kWgs84EquatorialRadiusKm /
            std::sqrt(1.0 - e2 * std::sin(phi) * std::sin(phi));
        const double h_km = elevation_m / 1000.0;
        const double r_cyl = (n_rad + h_km) * std::cos(phi);
        const double z_site = (n_rad * (1.0 - e2) + h_km) * std::sin(phi);
        const double gx = ux * geocentric_distance_km - r_cyl * std::cos(last);
        const double gy = uy * geocentric_distance_km - r_cyl * std::sin(last);
        const double gz = uz * geocentric_distance_km - z_site;
        const double gn = std::sqrt(gx * gx + gy * gy + gz * gz);
        dir_x = gx / gn; dir_y = gy / gn; dir_z = gz / gn;
    }
    ObservedPureResult out;
    out.stage_after_parallax = make_stage_from_eq_unit(
        dir_x, dir_y, dir_z, latitude_deg, longitude_deg, gast_deg,
        true_obliquity_deg);

    // 2) 周日光行差（叠加测站自转速度向量方向）
    if (options.include_diurnal_aberration) {
        // 测站自转线速度（km/s）：v = Ω × r_obs，采用与视差一致的椭球 r_cyl
        const double f = kWgs84Flattening;
        const double e2 = f * (2.0 - f);
        const double n_rad = kWgs84EquatorialRadiusKm /
            std::sqrt(1.0 - e2 * std::sin(phi) * std::sin(phi));
        const double r_cyl = (n_rad + elevation_m / 1000.0) * std::cos(phi);
        const double ox = r_cyl * std::cos(last), oy = r_cyl * std::sin(last);
        const double vx = -kEarthSiderealOmegaRadPerSec * oy;
        const double vy = kEarthSiderealOmegaRadPerSec * ox;
        dir_x += vx / kSpeedOfLightKmPerSec;
        dir_y += vy / kSpeedOfLightKmPerSec;
        const double dn = std::sqrt(dir_x * dir_x + dir_y * dir_y + dir_z * dir_z);
        dir_x /= dn; dir_y /= dn; dir_z /= dn;
    }
    out.stage_after_aberration = make_stage_from_eq_unit(
        dir_x, dir_y, dir_z, latitude_deg, longitude_deg, gast_deg,
        true_obliquity_deg);

    // 3) 大气折射（沿局部东/北/天顶三轴抬升高度、保持方位角不变，向量重构）
    out.refraction_lift_arcmin = 0.0;
    if (options.include_refraction) {
        const double h_true_deg = out.stage_after_aberration.altitude_deg;
        const auto lift = refraction_lift_from_true_arcmin(h_true_deg, options.refraction);
        if (!lift) {
            return fail(lift.error());
        }
        out.refraction_lift_arcmin = *lift;
        // 若输入低于 -1° 钳制模式，折射量加到实际高度（而非 -1°）上保持连续。
        const double h_app_deg =
            h_true_deg + (*lift) / 60.0;
        const double h_app_rad = h_app_deg * kPi / 180.0;
        const double az_rad = out.stage_after_aberration.azimuth_deg * kPi / 180.0;
        const double sE = std::sin(az_rad) * std::cos(h_app_rad);
        const double sN = std::cos(az_rad) * std::cos(h_app_rad);
        const double sZ = std::sin(h_app_rad);
        const double eE_x = -std::sin(last), eE_y = std::cos(last);
        const double eN_x = -std::sin(phi) * std::cos(last);
        const double eN_y = -std::sin(phi) * std::sin(last), eN_z = std::cos(phi);
        const double eZ_x = std::cos(phi) * std::cos(last);
        const double eZ_y = std::cos(phi) * std::sin(last), eZ_z = std::sin(phi);
        dir_x = sE * eE_x + sN * eN_x + sZ * eZ_x;
        dir_y = sE * eE_y + sN * eN_y + sZ * eZ_y;
        dir_z = sN * eN_z + sZ * eZ_z;
        const double rn = std::sqrt(dir_x * dir_x + dir_y * dir_y + dir_z * dir_z);
        dir_x /= rn; dir_y /= rn; dir_z /= rn;
    }
    out.stage = make_stage_from_eq_unit(
        dir_x, dir_y, dir_z, latitude_deg, longitude_deg, gast_deg,
        true_obliquity_deg);
    return out;
}

std::expected<ObservedBodyPosition, std::string>
observed_body_position(const EphemerisProvider& provider, Body body,
                       double jd_tdb, double latitude_deg,
                       double longitude_deg, double elevation_m,
                       const ObservedPositionOptions& options) {
    if (body == Body::Earth || static_cast<unsigned>(body) >= 10u) {
        return std::unexpected("observed body position: invalid body (not Earth)");
    }
    const auto geo = provider.apparent_geocentric_ecliptic(body, jd_tdb);
    if (!geo) {
        return std::unexpected("observed body position: " + geo.error());
    }
    const auto ut1_jd = tyme::time::ut1_jd_from_tdb(jd_tdb);
    const auto tt_jd = tyme::time::tt_jd_from_tdb(jd_tdb);
    if (!ut1_jd || !tt_jd) {
        return std::unexpected("observed body position: cannot convert TDB to UT1/TT");
    }
    const auto eo = earth_orientation(*ut1_jd, *tt_jd);
    if (!eo) {
        return std::unexpected("observed body position: " + eo.error());
    }
    const auto pure = observed_position_from_ecliptic(
        geo->longitude_deg, geo->latitude_deg, geo->distance_km, latitude_deg,
        longitude_deg, elevation_m, eo->gast_deg, eo->true_obliquity_deg, options);
    if (!pure) {
        return std::unexpected("observed body position: " + pure.error());
    }
    ObservedBodyPosition out;
    out.body = body;
    out.geocentric = *geo;
    out.stage = pure->stage;
    out.stage_after_parallax = pure->stage_after_parallax;
    out.stage_after_aberration = pure->stage_after_aberration;
    out.refraction_lift_arcmin = pure->refraction_lift_arcmin;
    out.delta_longitude_from_geo_deg = eq_norm180(
        pure->stage.longitude_deg - geo->longitude_deg);
    return out;
}

std::expected<ObservedBodySet, std::string>
observed_body_positions(const EphemerisProvider& provider, double jd_tdb,
                        double latitude_deg, double longitude_deg,
                        double elevation_m,
                        const ObservedPositionOptions& options) {
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected("observed body positions: jd_tdb must be finite");
    }
    ObservedBodySet out;
    out.jd_tdb = jd_tdb;
    out.latitude_deg = latitude_deg;
    out.longitude_deg = longitude_deg;
    out.elevation_m = elevation_m;
    out.options = options;
    out.positions.reserve(10);
    for (int i = 0; i < 10; ++i) {
        const auto one = observed_body_position(
            provider, static_cast<Body>(i), jd_tdb, latitude_deg, longitude_deg,
            elevation_m, options);
        if (!one) {
            return std::unexpected("observed body positions: " + one.error());
        }
        out.positions.push_back(*one);
    }
    return out;
}

}  // namespace qizheng
