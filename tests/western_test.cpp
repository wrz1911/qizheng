#include <array>
#include <cmath>
#include <cstdio>
#include <string>

#include "qizheng/geo.hpp"
#include "qizheng/sidereal.hpp"
#include "qizheng/western.hpp"

namespace {

double normalize_degrees(double degrees) {
    double normalized = std::fmod(degrees, 360.0);
    if (normalized < 0.0) {
        normalized += 360.0;
    }
    return normalized;
}

bool near_abs(double actual, double expected, double tolerance) {
    return std::abs(actual - expected) <= tolerance;
}

bool near_angle(double actual, double expected, double tolerance) {
    return near_abs(std::remainder(actual - expected, 360.0), 0.0,
                    tolerance);
}

struct OrientationReference {
    const char* label;
    double jd_ut1;
    double jd_tt;
    double gmst_deg;
    double gast_deg;
    double true_obliquity_deg;
};

// ERFA 2.0.1 gmst06/gst06a (IAU 2006/2000A) for sidereal time and
// obl06 + nut00b for true obliquity at the stated TT. qizheng uses IAU
// 2000B nutation; the GAST allowance covers the model difference and the
// omitted sub-milliarcsecond equation-of-equinoxes terms.
constexpr OrientationReference kOrientationReference[] = {
    {"J2000", 2451545.0000041095, 2451545.0007428704,
     280.462105886786333, 280.458555816781654, 23.437676824085482},
    {"2025", 2460889.0000007767, 2460889.0008007409,
     130.349899096039195, 130.350869892797391, 23.438422495570826},
};

struct HouseReference {
    const char* label;
    double jd_ut1;
    double jd_tt;
    double latitude_deg;
    double longitude_deg;
    double ascendant_deg;
    double midheaven_deg;
    std::array<double, qizheng::western::kHouseCount>
        placidus_cusps_deg;
};

// Swiss Ephemeris 2.10.03 houses_ex(..., b"P") at the stated UT1; only a
// development oracle, not a runtime dependency. Porphyry and other house
// systems are intentionally not included yet.
constexpr HouseReference kHouseReference[] = {
    {"J2000 51.5N 0E", 2451545.0000041095, 2451545.0007428704,
     51.5, 0.0, 24.290548683510, 279.612455993013,
     {24.290548683510, 61.163600965515, 82.031424032322,
      99.612455993013, 119.054962086002, 147.689668130548,
      204.290548683510, 241.163600965515, 262.031424032322,
      279.612455993013, 299.054962086002, 327.689668130548}},
    {"2025 Beijing", 2460889.0000007767, 2460889.0008007409,
     39.9042, 116.4074, 322.290970588487, 248.494214103037,
     {322.290970588487, 9.688494589898, 43.838170786767,
      68.494214103036, 89.699847025869, 112.076424987884,
      142.290970588487, 189.688494589898, 223.838170786767,
      248.494214103037, 269.699847025869, 292.076424987884}},
    {"2025 equator", 2460889.0000007767, 2460889.0008007409,
     0.0, 0.0, 222.799526854726, 127.935987094760,
     {222.799526854726, 251.861743836723, 279.513089599264,
      307.935987094760, 338.735958330358, 11.258913648270,
      42.799526854726, 71.861743836723, 99.513089599264,
      127.935987094760, 158.735958330358, 191.258913648270}},
    {"2025 60N 10W", 2460889.0000007767, 2460889.0008007409,
     60.0, -10.0, 198.842502692303, 118.246028856055,
     {198.842502692303, 223.226060914320, 256.063248943420,
      298.246028856055, 334.351723969871, 0.254846969853,
      18.842502692303, 43.226060914320, 76.063248943420,
      118.246028856055, 154.351723969871, 180.254846969853}},
    {"2025 Sydney", 2460889.0000007767, 2460889.0008007409,
     -33.8688, 151.2093, 9.753224409090, 280.628990884313,
     {9.753224409090, 37.487198161252, 68.161857264143,
      100.628990884313, 133.018576057777, 163.212050268278,
      189.753224409090, 217.487198161252, 248.161857264143,
      280.628990884313, 313.018576057777, 343.212050268278}},
    {"2025 65N 0E", 2460889.0000007767, 2460889.0008007409,
     65.0, 0.0, 202.642165597240, 127.935987094760,
     {202.642165597240, 226.170803418386, 259.400102882177,
      307.935987094760, 343.713234382999, 6.960192195192,
      22.642165597240, 46.170803418386, 79.400102882177,
      127.935987094760, 163.713234382999, 186.960192195192}},
};

template <typename T>
int expect_error(const char* label,
                 const std::expected<T, std::string>& result) {
    if (result) {
        std::fprintf(stderr, "%s: expected an error\n", label);
        return 1;
    }
    return 0;
}

}  // namespace

int main() {
    int failures = 0;

    for (const auto& reference : kOrientationReference) {
        const auto orientation =
            qizheng::earth_orientation(reference.jd_ut1, reference.jd_tt);
        if (!orientation) {
            std::fprintf(stderr, "%s: %s\n", reference.label,
                         orientation.error().c_str());
            ++failures;
            continue;
        }
        if (!near_abs(orientation->gmst_deg, reference.gmst_deg,
                      1e-6) ||
            !near_abs(orientation->gast_deg, reference.gast_deg,
                      1e-6) ||
            !near_abs(orientation->true_obliquity_deg,
                      reference.true_obliquity_deg, 1e-6)) {
            std::fprintf(stderr,
                         "%s orientation mismatch: GMST %.12f, "
                         "GAST %.12f, obliquity %.12f\n",
                         reference.label, orientation->gmst_deg,
                         orientation->gast_deg,
                         orientation->true_obliquity_deg);
            ++failures;
        }
    }

    const auto sample =
        qizheng::earth_orientation(2460889.0000007767,
                                   2460889.0008007409);
    if (!sample) {
        std::fprintf(stderr, "sample orientation: %s\n",
                     sample.error().c_str());
        return 1;
    }
    const qizheng::GeoLocation beijing{39.9042, 116.4074};
    const double beijing_last =
        qizheng::local_apparent_sidereal_time_deg(sample->gast_deg,
                                                  beijing);
    if (!near_angle(beijing_last,
                    normalize_degrees(130.350869892797391 + 116.4074),
                    1e-5) ||
        !near_angle(
            qizheng::local_apparent_sidereal_time_deg(
                -10.0, qizheng::GeoLocation{0.0, 350.0}),
            340.0, 1e-12)) {
        std::printf("local sidereal time mismatch\n");
        ++failures;
    }

    for (const auto& reference : kHouseReference) {
        const auto orientation = qizheng::earth_orientation(
            reference.jd_ut1, reference.jd_tt);
        if (!orientation) {
            std::fprintf(stderr, "%s orientation: %s\n",
                         reference.label, orientation.error().c_str());
            ++failures;
            continue;
        }
        const qizheng::GeoLocation location{reference.latitude_deg,
                                            reference.longitude_deg};
        const double last = qizheng::local_apparent_sidereal_time_deg(
            orientation->gast_deg, location);

        const auto angles = qizheng::western::angles(
            last, orientation->true_obliquity_deg,
            reference.latitude_deg);
        if (!angles) {
            std::fprintf(stderr, "%s angles: %s\n", reference.label,
                         angles.error().c_str());
            ++failures;
        } else if (!near_angle(angles->ascendant_deg,
                               reference.ascendant_deg, 1e-4) ||
                   !near_angle(angles->midheaven_deg,
                               reference.midheaven_deg, 1e-4)) {
            std::fprintf(stderr,
                         "%s angles mismatch: asc %.12f (want %.12f), "
                         "mc %.12f (want %.12f)\n",
                         reference.label, angles->ascendant_deg,
                         reference.ascendant_deg,
                         angles->midheaven_deg,
                         reference.midheaven_deg);
            ++failures;
        }

        const auto placidus = qizheng::western::house_cusps(
            qizheng::western::HouseSystem::Placidus, last,
            orientation->true_obliquity_deg, reference.latitude_deg);
        if (!placidus) {
            std::fprintf(stderr, "%s Placidus: %s\n", reference.label,
                         placidus.error().c_str());
            ++failures;
        } else {
            for (std::size_t index = 0;
                 index < reference.placidus_cusps_deg.size(); ++index) {
                if (!near_angle(
                        placidus->cusp_longitudes_deg[index],
                        reference.placidus_cusps_deg[index], 1e-4)) {
                    std::fprintf(
                        stderr,
                        "%s Placidus cusp %zu mismatch: %.12f "
                        "(want %.12f)\n",
                        reference.label, index + 1,
                        placidus->cusp_longitudes_deg[index],
                        reference.placidus_cusps_deg[index]);
                    ++failures;
                }
            }
        }

        const auto whole_sign = qizheng::western::house_cusps(
            qizheng::western::HouseSystem::WholeSign, last,
            orientation->true_obliquity_deg, reference.latitude_deg);
        if (!whole_sign) {
            std::fprintf(stderr, "%s whole sign: %s\n",
                         reference.label, whole_sign.error().c_str());
            ++failures;
        } else {
            const double sign_start =
                std::floor(reference.ascendant_deg / 30.0) * 30.0;
            for (std::size_t index = 0; index < 12; ++index) {
                const double expected = normalize_degrees(
                    sign_start + 30.0 * static_cast<double>(index));
                if (!near_angle(
                        whole_sign->cusp_longitudes_deg[index],
                        expected, 1e-9)) {
                    std::fprintf(
                        stderr,
                        "%s whole sign cusp %zu mismatch\n",
                        reference.label, index + 1);
                    ++failures;
                }
            }
        }
    }

    failures += expect_error(
        "NaN UT1",
        qizheng::earth_orientation(std::nan(""), 2451545.0));
    failures += expect_error(
        "infinite TT",
        qizheng::earth_orientation(2451545.0, INFINITY));
    failures += expect_error(
        "obliquity zero",
        qizheng::western::angles(0.0, 0.0, 0.0));
    failures += expect_error(
        "latitude out of range",
        qizheng::western::angles(0.0, 23.4, 91.0));
    failures += expect_error(
        "latitude exactly a pole",
        qizheng::western::angles(0.0, 23.4, 90.0));
    failures += expect_error(
        "unknown house system",
        qizheng::western::house_cusps(
            static_cast<qizheng::western::HouseSystem>(99), 0.0, 23.4,
            0.0));
    failures += expect_error(
        "Placidus at 70N",
        qizheng::western::house_cusps(
            qizheng::western::HouseSystem::Placidus,
            qizheng::local_apparent_sidereal_time_deg(
                sample->gast_deg, qizheng::GeoLocation{70.0, 0.0}),
            sample->true_obliquity_deg, 70.0));

    if (failures != 0) {
        std::fprintf(stderr, "%d western foundation test(s) failed\n",
                     failures);
        return 1;
    }
    std::puts("western foundation tests passed");
    return 0;
}
