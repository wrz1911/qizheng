#include "qizheng/sidereal.hpp"

#include <cmath>
#include <numbers>
#include <string>

// IAU 2006 precession/ERA-based sidereal time (IERS Conventions, table 5.2e)
// and IAU 2000B nutation via the same tyme4cpp implementation used by the
// ephemeris reduction. The small complementary equation-of-equinoxes terms
// use the standard Ω series; the omitted terms are below 0.001 arcsec.
#include "tyme/core/nutation2000b.h"

namespace qizheng {
namespace {

constexpr double kJ2000 = 2451545.0;
constexpr double kDaysPerCentury = 36525.0;
constexpr double kPi = std::numbers::pi;
constexpr double kArcsecToRad = kPi / (180.0 * 3600.0);

[[nodiscard]] double normalize_degrees(double degrees) noexcept {
    double normalized = std::fmod(degrees, 360.0);
    if (normalized < 0.0) {
        normalized += 360.0;
    }
    return normalized;
}

[[nodiscard]] double mean_obliquity_radians(double t) noexcept {
    const double arcsec =
        84381.406 +
        t * (-46.836769 +
             t * (-0.0001831 +
                  t * (0.00200340 +
                       t * (-0.000000576 + t * (-0.0000000434)))));
    return arcsec * kArcsecToRad;
}

}  // namespace

std::expected<EarthOrientation, std::string>
earth_orientation(double jd_ut1, double jd_tt) {
    if (!std::isfinite(jd_ut1) || !std::isfinite(jd_tt)) {
        return std::unexpected("jd_ut1 and jd_tt must be finite");
    }

    const double t = (jd_tt - kJ2000) / kDaysPerCentury;

    // Earth Rotation Angle in degrees; the IERS polynomial is in turns.
    double era_turns = std::fmod(
        0.7790572732640 +
            1.00273781191135448 * (jd_ut1 - kJ2000),
        1.0);
    if (era_turns < 0.0) {
        era_turns += 1.0;
    }
    const double era_deg = 360.0 * era_turns;

    // ERA-based GMST expression from IERS Conventions (2010), chapter 5.
    const double gmst_poly_arcsec =
        0.014506 +
        t * (4612.156534 +
             t * (1.3915817 +
                  t * (-0.00000044 +
                       t * (-0.000029956 + t * (-0.0000000368)))));
    const double gmst_deg =
        normalize_degrees(era_deg + gmst_poly_arcsec / 3600.0);

    double dpsi = 0.0;
    double deps = 0.0;
    tyme::nutation2000b::compute(t, dpsi, deps);
    const double true_obliquity =
        mean_obliquity_radians(t) + deps;

    // Equation of the equinoxes: Δψ cos ε plus the dominant complementary
    // terms. Ω is the mean longitude of the lunar ascending node.
    const double omega_deg =
        125.04452 - 1934.136261 * t + 0.0020708 * t * t +
        t * t * t / 450000.0;
    const double omega = omega_deg * kPi / 180.0;
    const double eqeq_rad =
        dpsi * std::cos(true_obliquity) +
        (0.00264096 * std::sin(omega) +
         0.00006352 * std::sin(2.0 * omega)) *
            kArcsecToRad;
    const double gast_deg =
        normalize_degrees(gmst_deg + eqeq_rad * 180.0 / kPi);

    return EarthOrientation{
        gmst_deg,
        gast_deg,
        true_obliquity * 180.0 / kPi,
    };
}

double local_apparent_sidereal_time_deg(
    double gast_deg, const GeoLocation& location) noexcept {
    return normalize_degrees(gast_deg + location.longitude_deg);
}

}  // namespace qizheng
