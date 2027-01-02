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

}  // namespace qizheng
