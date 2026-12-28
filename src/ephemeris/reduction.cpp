#include "ephemeris/reduction.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

// IAU 2006 F-W precession angles, light-time, aberration and light-deflection
// reductions follow the standard formulations published by the IAU and
// ERFA/SOFA (BSD-3-Clause; see licenses/erfa-BSD-3-Clause.txt). Nutation is
// delegated to tyme4cpp's IAU 2000B implementation (also BSD-3-Clause).

#include "tyme/core/nutation2000b.h"

namespace qizheng::detail {
namespace {

constexpr double kPi = std::numbers::pi;
constexpr double kArcsecToRad = kPi / (180.0 * 3600.0);
constexpr double kAuKm = 149597870.7;
constexpr double kC = 299792.458;  // km/s
constexpr double kCPerDay = kC * 86400.0;
constexpr double kJ2000 = 2451545.0;
constexpr double kDaysPerCentury = 36525.0;
// DE440 地月引力常数（km^3 s^-2），见 JPL DE440 论文表 2。
constexpr double kGmEarthKm3PerSec2 = 398600.435507;
constexpr double kGmMoonKm3PerSec2 = 4902.800118;
constexpr double kSecondsPerDay = 86400.0;
// Solar Schwarzschild radius in AU, used by the standard aberration formula.
constexpr double kSrs = 1.97412574336e-8;

struct Matrix3 {
    double m[3][3] = {
        {1.0, 0.0, 0.0},
        {0.0, 1.0, 0.0},
        {0.0, 0.0, 1.0},
    };
};

[[nodiscard]] double dot(const Vec3& left, const Vec3& right) noexcept {
    return left.x * right.x + left.y * right.y + left.z * right.z;
}

[[nodiscard]] double norm(const Vec3& value) noexcept {
    return std::sqrt(dot(value, value));
}

[[nodiscard]] Vec3 scale(const Vec3& value, double factor) noexcept {
    return Vec3{value.x * factor, value.y * factor, value.z * factor};
}

[[nodiscard]] Vec3 cross(const Vec3& left, const Vec3& right) noexcept {
    return Vec3{
        left.y * right.z - left.z * right.y,
        left.z * right.x - left.x * right.z,
        left.x * right.y - left.y * right.x,
    };
}

[[nodiscard]] Vec3 add(const Vec3& left, const Vec3& right) noexcept {
    return Vec3{left.x + right.x, left.y + right.y, left.z + right.z};
}

[[nodiscard]] Vec3 subtract(const Vec3& left, const Vec3& right) noexcept {
    return Vec3{left.x - right.x, left.y - right.y, left.z - right.z};
}

[[nodiscard]] Vec3 normalize(const Vec3& value) {
    const double length = norm(value);
    return length > 0.0 ? scale(value, 1.0 / length) : Vec3{};
}

[[nodiscard]] Vec3 apply(const Matrix3& matrix, const Vec3& value) noexcept {
    return Vec3{
        matrix.m[0][0] * value.x + matrix.m[0][1] * value.y +
            matrix.m[0][2] * value.z,
        matrix.m[1][0] * value.x + matrix.m[1][1] * value.y +
            matrix.m[1][2] * value.z,
        matrix.m[2][0] * value.x + matrix.m[2][1] * value.y +
            matrix.m[2][2] * value.z,
    };
}

[[nodiscard]] Vec3 apply_transpose(const Matrix3& matrix,
                                   const Vec3& value) noexcept {
    return Vec3{
        matrix.m[0][0] * value.x + matrix.m[1][0] * value.y +
            matrix.m[2][0] * value.z,
        matrix.m[0][1] * value.x + matrix.m[1][1] * value.y +
            matrix.m[2][1] * value.z,
        matrix.m[0][2] * value.x + matrix.m[1][2] * value.y +
            matrix.m[2][2] * value.z,
    };
}

void rotate_x(Matrix3& matrix, double angle) noexcept {
    const double s = std::sin(angle);
    const double c = std::cos(angle);
    const double a10 = c * matrix.m[1][0] + s * matrix.m[2][0];
    const double a11 = c * matrix.m[1][1] + s * matrix.m[2][1];
    const double a12 = c * matrix.m[1][2] + s * matrix.m[2][2];
    const double a20 = -s * matrix.m[1][0] + c * matrix.m[2][0];
    const double a21 = -s * matrix.m[1][1] + c * matrix.m[2][1];
    const double a22 = -s * matrix.m[1][2] + c * matrix.m[2][2];
    matrix.m[1][0] = a10;
    matrix.m[1][1] = a11;
    matrix.m[1][2] = a12;
    matrix.m[2][0] = a20;
    matrix.m[2][1] = a21;
    matrix.m[2][2] = a22;
}

void rotate_z(Matrix3& matrix, double angle) noexcept {
    const double s = std::sin(angle);
    const double c = std::cos(angle);
    const double a00 = c * matrix.m[0][0] + s * matrix.m[1][0];
    const double a01 = c * matrix.m[0][1] + s * matrix.m[1][1];
    const double a02 = c * matrix.m[0][2] + s * matrix.m[1][2];
    const double a10 = -s * matrix.m[0][0] + c * matrix.m[1][0];
    const double a11 = -s * matrix.m[0][1] + c * matrix.m[1][1];
    const double a12 = -s * matrix.m[0][2] + c * matrix.m[1][2];
    matrix.m[0][0] = a00;
    matrix.m[0][1] = a01;
    matrix.m[0][2] = a02;
    matrix.m[1][0] = a10;
    matrix.m[1][1] = a11;
    matrix.m[1][2] = a12;
}

[[nodiscard]] double horner(double t, double c0, double c1, double c2,
                            double c3, double c4, double c5) noexcept {
    return c0 + t * (c1 + t * (c2 + t * (c3 + t * (c4 + t * c5))));
}

[[nodiscard]] double mean_obliquity(double t) noexcept {
    return horner(t, 84381.406, -46.836769, -0.0001831, 0.00200340,
                  -0.000000576, -0.0000000434) *
           kArcsecToRad;
}

struct PrecessionAngles {
    double gamb = 0.0;
    double phib = 0.0;
    double psib = 0.0;
    double epsa = 0.0;
};

/// IAU 2006 (P03) Fukushima-Williams bias-precession angles.
[[nodiscard]] PrecessionAngles precession_angles(double t) noexcept {
    PrecessionAngles angles;
    angles.gamb = horner(t, -0.052928, 10.556378, 0.4932044, -0.00031238,
                         -0.000002788, 0.0000000260) *
                  kArcsecToRad;
    angles.phib = horner(t, 84381.412819, -46.811016, 0.0511268, 0.00053289,
                         -0.000000440, -0.0000000176) *
                  kArcsecToRad;
    angles.psib = horner(t, -0.041775, 5038.481484, 1.5584175, -0.00018522,
                         -0.000026452, -0.0000000148) *
                  kArcsecToRad;
    angles.epsa = mean_obliquity(t);
    return angles;
}

[[nodiscard]] Matrix3 nutation_precession_matrix(double t,
                                                double& true_obliquity) noexcept {
    const auto angles = precession_angles(t);
    double dpsi = 0.0;
    double deps = 0.0;
    tyme::nutation2000b::compute(t, dpsi, deps);
    true_obliquity = angles.epsa + deps;

    Matrix3 matrix;
    rotate_z(matrix, angles.gamb);
    rotate_x(matrix, angles.phib);
    rotate_z(matrix, -(angles.psib + dpsi));
    rotate_x(matrix, -true_obliquity);
    return matrix;
}

[[nodiscard]] double normalize_degrees(double degrees) noexcept {
    double normalized = std::fmod(degrees, 360.0);
    if (normalized < 0.0) {
        normalized += 360.0;
    }
    return normalized;
}

[[nodiscard]] double mean_lunar_node_deg(double t) noexcept {
    // Meeus, Astronomical Algorithms, 2nd ed., ch. 47, eq. 47.7 variants;
    // mean ecliptic and equinox of date.
    return normalize_degrees(
        125.0445479 - 1934.1362891 * t + 0.0020754 * t * t +
        t * t * t / 467441.0 - t * t * t * t / 60616000.0);
}

[[nodiscard]] double mean_lunar_perigee_deg(double t) noexcept {
    // Meeus, Astronomical Algorithms, 2nd ed., p. 343.
    return normalize_degrees(
        83.3532465 + 4069.0137287 * t - 0.0103200 * t * t -
        t * t * t / 80053.0 + t * t * t * t / 18999000.0);
}

[[nodiscard]] double project_apogee_to_ecliptic(double apogee_deg,
                                                double node_deg) noexcept {
    constexpr double mean_inclination_deg = 5.1453964;
    const double delta = (apogee_deg - node_deg) * kPi / 180.0;
    const double inclination = mean_inclination_deg * kPi / 180.0;
    const double projected =
        std::atan2(std::sin(delta) * std::cos(inclination),
                   std::cos(delta)) * 180.0 / kPi;
    return normalize_degrees(node_deg + projected);
}

/// Standard annual aberration (plus the tiny solar-potential term).
[[nodiscard]] Vec3 aberrate(const Vec3& natural, const Vec3& observer_velocity,
                            double sun_distance_au) {
    const Vec3 velocity = scale(observer_velocity, 1.0 / kCPerDay);
    const double v2 = dot(velocity, velocity);
    const double bm1 = std::sqrt(std::max(0.0, 1.0 - v2));
    const double pdv = dot(natural, velocity);
    const double w1 = 1.0 + pdv / (1.0 + bm1);
    const double w2 = kSrs / sun_distance_au;
    Vec3 proper;
    proper.x = natural.x * bm1 + w1 * velocity.x +
               w2 * (velocity.x - pdv * natural.x);
    proper.y = natural.y * bm1 + w1 * velocity.y +
               w2 * (velocity.y - pdv * natural.y);
    proper.z = natural.z * bm1 + w1 * velocity.z +
               w2 * (velocity.z - pdv * natural.z);
    return normalize(proper);
}

/// Apply the Sun's light deflection using the standard compact formula.
[[nodiscard]] Vec3 deflect_by_sun(const Vec3& direction, const Vec3& target,
                                   const Vec3& sun, const Vec3& earth) {
    const Vec3 q = normalize(subtract(target, sun));  // Sun -> source
    const Vec3 e = normalize(subtract(earth, sun));   // Sun -> observer
    const double distance_au = norm(subtract(earth, sun)) / kAuKm;
    if (!(distance_au > 0.0) || !std::isfinite(distance_au)) {
        return direction;
    }
    const double em2 = std::max(1.0, distance_au * distance_au);
    const double dlim = 1e-6 / em2;
    const Vec3 qpe = add(q, e);
    const double qdqpe = std::max(dot(q, qpe), dlim);
    const double weight = kSrs / distance_au / qdqpe;
    const Vec3 correction = cross(direction, cross(e, q));
    return normalize(add(direction, scale(correction, weight)));
}

/// 无穷远源（固定恒星）的太阳引力偏折：取源方向本身作为太阳到源的
/// 方向，其余与 `deflect_by_sun` 相同。
[[nodiscard]] Vec3 deflect_star_by_sun(const Vec3& direction,
                                        const Vec3& sun,
                                        const Vec3& earth) {
    const Vec3 e = normalize(subtract(earth, sun));
    const double distance_au = norm(subtract(earth, sun)) / kAuKm;
    if (!(distance_au > 0.0) || !std::isfinite(distance_au)) {
        return direction;
    }
    const double em2 = std::max(1.0, distance_au * distance_au);
    const double dlim = 1e-6 / em2;
    const Vec3 q = normalize(direction);
    const Vec3 qpe = add(q, e);
    const double qdqpe = std::max(dot(q, qpe), dlim);
    const double weight = kSrs / distance_au / qdqpe;
    const Vec3 correction = cross(direction, cross(e, q));
    return normalize(add(direction, scale(correction, weight)));
}

}  // namespace

double true_obliquity_rad(double jd_tdb) noexcept {
    const double t = (jd_tdb - kJ2000) / kDaysPerCentury;
    double dpsi = 0.0;
    double deps = 0.0;
    tyme::nutation2000b::compute(t, dpsi, deps);
    return mean_obliquity(t) + deps;
}

Vec3 icrs_to_true_equator_of_date(const Vec3& direction, double jd_tdb) {
    const double t = (jd_tdb - kJ2000) / kDaysPerCentury;
    double true_obliquity = 0.0;
    const Matrix3 matrix = nutation_precession_matrix(t, true_obliquity);
    return normalize(apply(matrix, direction));
}

std::expected<ApparentStarPlace, std::string>
apparent_star_of_date(const EphemerisProvider& provider,
                      const Vec3& icrs_direction, double jd_tdb,
                      bool solar_deflection) {
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected(
            "apparent star jd_tdb must be finite");
    }
    const double direction_norm = norm(icrs_direction);
    if (!(direction_norm > 0.0) ||
        !std::isfinite(direction_norm)) {
        return std::unexpected(
            "apparent star direction is invalid");
    }
    const auto earth =
        provider.barycentric_state(Body::Earth, jd_tdb);
    if (!earth) {
        return std::unexpected(earth.error());
    }
    const auto sun =
        provider.barycentric_state(Body::Sun, jd_tdb);
    if (!sun) {
        return std::unexpected(sun.error());
    }
    const Vec3 sun_direction =
        subtract(sun->position, earth->position);
    const double sun_distance_au =
        norm(sun_direction) / kAuKm;
    if (!(sun_distance_au > 0.0) ||
        !std::isfinite(sun_distance_au)) {
        return std::unexpected(
            "invalid Sun-observer distance");
    }
    Vec3 natural = normalize(icrs_direction);
    if (solar_deflection) {
        natural = deflect_star_by_sun(
            natural, sun->position, earth->position);
    }
    const Vec3 proper =
        aberrate(natural, earth->velocity, sun_distance_au);
    const double t = (jd_tdb - kJ2000) / kDaysPerCentury;
    double true_eps = 0.0;
    const Matrix3 matrix =
        nutation_precession_matrix(t, true_eps);
    const Vec3 equatorial =
        normalize(apply(matrix, proper));
    const double cos_eps = std::cos(true_eps);
    const double sin_eps = std::sin(true_eps);
    const Vec3 ecliptic = normalize(Vec3{
        equatorial.x,
        cos_eps * equatorial.y +
            sin_eps * equatorial.z,
        -sin_eps * equatorial.y +
            cos_eps * equatorial.z,
    });
    return ApparentStarPlace{equatorial, ecliptic};
}

std::expected<EclipticPosition, std::string>
apparent_geocentric_ecliptic(const EphemerisProvider& provider, Body body,
                             double jd_tdb) {
    if (body == Body::Earth) {
        return std::unexpected("geocentric apparent position of Earth is undefined");
    }
    const auto earth = provider.barycentric_state(Body::Earth, jd_tdb);
    if (!earth) {
        return std::unexpected(earth.error());
    }
    const auto sun = provider.barycentric_state(Body::Sun, jd_tdb);
    if (!sun) {
        return std::unexpected(sun.error());
    }

    double light_time_days = 0.0;
    Vec3 geocentric;
    double distance_km = 0.0;
    StateVector target_state;
    for (int iteration = 0; iteration < 4; ++iteration) {
        const auto target =
            provider.barycentric_state(body, jd_tdb - light_time_days);
        if (!target) {
            return std::unexpected(target.error());
        }
        geocentric = subtract(target->position, earth->position);
        distance_km = norm(geocentric);
        if (!(distance_km > 0.0) || !std::isfinite(distance_km)) {
            return std::unexpected("invalid geocentric distance");
        }
        target_state = *target;
        light_time_days = distance_km / kCPerDay;
    }

    const Vec3 natural = normalize(geocentric);
    const Vec3 sun_direction = subtract(sun->position, earth->position);
    const double sun_distance_au = norm(sun_direction) / kAuKm;
    if (!(sun_distance_au > 0.0) || !std::isfinite(sun_distance_au)) {
        return std::unexpected("invalid Sun-observer distance");
    }
    Vec3 deflected = natural;
    if (body != Body::Sun) {
        deflected = deflect_by_sun(natural, target_state.position,
                                   sun->position, earth->position);
    }
    const Vec3 proper = aberrate(deflected, earth->velocity, sun_distance_au);

    const double t = (jd_tdb - kJ2000) / kDaysPerCentury;
    double true_eps = 0.0;
    const Matrix3 matrix = nutation_precession_matrix(t, true_eps);
    const Vec3 apparent_equatorial = apply(matrix, proper);
    const double cos_eps = std::cos(true_eps);
    const double sin_eps = std::sin(true_eps);
    const double x = apparent_equatorial.x;
    const double y =
        cos_eps * apparent_equatorial.y + sin_eps * apparent_equatorial.z;
    const double z =
        -sin_eps * apparent_equatorial.y + cos_eps * apparent_equatorial.z;

    EclipticPosition result;
    result.longitude_deg =
        std::fmod(std::atan2(y, x) * 180.0 / kPi + 360.0, 360.0);
    result.latitude_deg =
        std::asin(std::clamp(z, -1.0, 1.0)) * 180.0 / kPi;
    result.distance_km = distance_km;
    return result;
}

std::expected<LunarPoints, std::string>
lunar_points(const EphemerisProvider& provider, double jd_tdb) {
    const auto moon = provider.barycentric_state(Body::Moon, jd_tdb);
    if (!moon) {
        return std::unexpected(moon.error());
    }
    const auto earth = provider.barycentric_state(Body::Earth, jd_tdb);
    if (!earth) {
        return std::unexpected(earth.error());
    }

    const double t = (jd_tdb - kJ2000) / kDaysPerCentury;
    double dpsi = 0.0;
    double deps = 0.0;
    tyme::nutation2000b::compute(t, dpsi, deps);
    const double nutation_deg = dpsi * 180.0 / kPi;

    const double mean_node_mean_equinox = mean_lunar_node_deg(t);
    const double mean_perigee = mean_lunar_perigee_deg(t);
    const double projected_apogee = project_apogee_to_ecliptic(
        normalize_degrees(mean_perigee + 180.0), mean_node_mean_equinox);

    LunarPoints result;
    result.mean_node_deg = normalize_degrees(mean_node_mean_equinox +
                                             nutation_deg);
    result.mean_apogee_deg =
        normalize_degrees(projected_apogee + nutation_deg);

    // Osculating ascending node from the geocentric lunar state.  The
    // ecliptic pole of J2000 and the geocentric position/velocity define the
    // instantaneous orbital plane.
    const Vec3 relative_position =
        subtract(moon->position, earth->position);
    const Vec3 relative_velocity =
        subtract(moon->velocity, earth->velocity);
    const Vec3 angular_momentum = cross(relative_position, relative_velocity);
    double true_eps = 0.0;
    const Matrix3 matrix = nutation_precession_matrix(t, true_eps);
    // The ecliptic plane precesses; the node must be taken against the
    // ecliptic of date, not against the J2000 ecliptic.
    const Vec3 ecliptic_pole_true_equatorial{
        0.0, -std::sin(true_eps), std::cos(true_eps)};
    const Vec3 ecliptic_pole_icrs =
        apply_transpose(matrix, ecliptic_pole_true_equatorial);
    const Vec3 node_vector = cross(ecliptic_pole_icrs, angular_momentum);
    if (!(norm(node_vector) > 0.0)) {
        return std::unexpected("degenerate lunar orbit");
    }
    const Vec3 node_equatorial = apply(matrix, normalize(node_vector));
    const double cos_eps = std::cos(true_eps);
    const double sin_eps = std::sin(true_eps);
    const double x = node_equatorial.x;
    const double y = cos_eps * node_equatorial.y +
                     sin_eps * node_equatorial.z;
    const double z = -sin_eps * node_equatorial.y +
                     cos_eps * node_equatorial.z;
    result.true_node_deg =
        normalize_degrees(std::atan2(y, x) * 180.0 / kPi);
    // The node is constructed on the ecliptic, so z is a useful consistency
    // check during development; it is not part of the public lunar points.
    (void)z;
    // Osculating apogee from the same geocentric state.  The eccentricity
    // vector points to perigee; the opposite unit vector is the osculating
    // apogee (true Lilith).  G(M_Earth + G_Moon) is the DE440 two-body
    // parameter, converted from km^3/s^2 to km^3/day^2.
    const double position_norm = norm(relative_position);
    if (!(position_norm > 0.0)) {
        return std::unexpected("degenerate lunar orbit");
    }
    const double mu =
        (kGmEarthKm3PerSec2 + kGmMoonKm3PerSec2) *
        kSecondsPerDay * kSecondsPerDay;
    const Vec3 eccentricity_vector = subtract(
        scale(cross(relative_velocity, angular_momentum), 1.0 / mu),
        scale(relative_position, 1.0 / position_norm));
    const double eccentricity = norm(eccentricity_vector);
    if (!(eccentricity > 0.0)) {
        return std::unexpected("degenerate lunar apogee");
    }
    const Vec3 apogee_icrs =
        normalize(scale(eccentricity_vector, -1.0));
    const Vec3 apogee_equatorial = apply(matrix, apogee_icrs);
    const double apogee_x = apogee_equatorial.x;
    const double apogee_y =
        cos_eps * apogee_equatorial.y +
        sin_eps * apogee_equatorial.z;
    result.true_apogee_deg = normalize_degrees(
        std::atan2(apogee_y, apogee_x) * 180.0 / kPi);
    return result;
}

}  // namespace qizheng::detail
