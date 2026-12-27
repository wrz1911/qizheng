#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <string>

#include "qizheng/ephemeris/jpl.hpp"

namespace {

struct ExpectedState {
    const char* label;
    double jd;
    qizheng::Body body;
    double px, py, pz;
    double vx, vy, vz;
};

struct ExpectedEcliptic {
    const char* label;
    double jd;
    qizheng::Body body;
    double longitude_deg;
    double latitude_deg;
};

// Reference values computed independently with jplephem 2.24 against the
// same DE440s kernel (TDB; positions km, velocities km/day).
constexpr ExpectedState kReference[] = {
    {"J2000 Sun", 2451545.0, qizheng::Body::Sun,
     -1067706.8053809535, -396036.18479594623, -138065.18428688092,
     804.6062144513687, -1011.0101294745541, -453.7094001293108},
    {"J2000 Moon", 2451545.0, qizheng::Body::Moon,
     -27858348.86743948, 132094664.32014929, 57342550.79915141,
     -2517818.3519710824, -492120.7055141115, -214442.27487482195},
    {"J2000 Earth", 2451545.0, qizheng::Body::Earth,
     -27566740.482806046, 132361381.15354352, 57418653.286251314,
     -2573419.4638700066, -434570.7296085946, -188407.73396435354},
    {"J2000 Jupiter", 2451545.0, qizheng::Body::Jupiter,
     597499876.792548, 408990313.93175864, 160756281.9387201,
     -682605.3700777626, 878843.2011181553, 393333.21681951656},
    {"2025 Sun", 2461000.5, qizheng::Body::Sun,
     -503220.89542956353, -767539.4370043159, -310387.7724509639,
     1090.243051126818, -22.46204528932534, -32.112068964857365},
    {"2025 Moon", 2461000.5, qizheng::Body::Moon,
     76418036.65374774, 114613651.27731267, 49667122.839245394,
     -2160488.554685684, 1193065.0429084601, 516045.5226515059},
    {"2025 Earth", 2461000.5, qizheng::Body::Earth,
     76580546.36319202, 114940001.24123253, 49846787.400708415,
     -2237644.3255033223, 1223006.0971863226, 530155.6202831682},
    {"2025 Jupiter", 2461000.5, qizheng::Body::Jupiter,
     -209152707.65151805, 685745354.8755347, 299026608.90522015,
     -1100502.0317970335, -239927.84354182443, -76047.55370649527},
};

// Independent Skyfield 1.55 / DE440s apparent geocentric ecliptic positions.
constexpr ExpectedEcliptic kEclipticReference[] = {
    {"J2000 Sun", 2451545.0, qizheng::Body::Sun,
     280.3681652853225, 0.00022740711772963038},
    {"J2000 Moon", 2451545.0, qizheng::Body::Moon,
     223.3148700282849, 5.1708719108530365},
    {"J2000 Mercury", 2451545.0, qizheng::Body::Mercury,
     271.88812709875856, -0.9947565627552094},
    {"J2000 Venus", 2451545.0, qizheng::Body::Venus,
     241.56489494592455, 2.0663698431933857},
    {"J2000 Mars", 2451545.0, qizheng::Body::Mars,
     327.9627293492576, -1.067794584507288},
    {"J2000 Jupiter", 2451545.0, qizheng::Body::Jupiter,
     25.253056925613908, -1.2621917169171974},
    {"J2000 Saturn", 2451545.0, qizheng::Body::Saturn,
     40.39567789657947, -2.4448581685933517},
    {"J2000 Uranus", 2451545.0, qizheng::Body::Uranus,
     314.809150407013, -0.658335040525},
    {"J2000 Neptune", 2451545.0, qizheng::Body::Neptune,
     303.192986851272, 0.234992013720},
    {"J2000 Pluto", 2451545.0, qizheng::Body::Pluto,
     251.454753251248, 10.855230539537},
    {"2025 Sun", 2461000.5, qizheng::Body::Sun,
     238.92189723742902, -0.0001255256016998211},
    {"2025 Moon", 2461000.5, qizheng::Body::Moon,
     246.70085386380748, -4.946737842334359},
    {"2025 Mercury", 2461000.5, qizheng::Body::Mercury,
     237.48469101801797, 0.7452108018536344},
    {"2025 Venus", 2461000.5, qizheng::Body::Venus,
     227.6290791220565, 1.0389952638849091},
    {"2025 Mars", 2461000.5, qizheng::Body::Mars,
     251.92231464532395, -0.5778963371290268},
    {"2025 Jupiter", 2461000.5, qizheng::Body::Jupiter,
     115.00767020241071, 0.133706215216122},
    {"2025 Saturn", 2461000.5, qizheng::Body::Saturn,
     355.2033618354534, -2.403096364158596},
    {"2025 Uranus", 2461000.5, qizheng::Body::Uranus,
     59.467297831676, -0.206732601389},
    {"2025 Neptune", 2461000.5, qizheng::Body::Neptune,
     359.479450195749, -1.358494690604},
    {"2025 Pluto", 2461000.5, qizheng::Body::Pluto,
     301.706532956562, -3.764257403011},
};

struct ExpectedLunarPoints {
    double jd;
    double true_node_deg;
    double mean_node_deg;
    double mean_apogee_deg;
};

// Swiss Ephemeris 2.10.03 reference (default flags: true equinox/ecliptic
// of date). It is used only as a development oracle.
constexpr ExpectedLunarPoints kLunarReference[] = {
    {2451545.0, 123.95406327630897, 125.04068517530861,
     263.4642504790729},
    {2461000.5, 345.2702251557569, 344.34121337076607,
     236.662567000886},
};

bool near(double actual, double expected, double tolerance) {
    return std::abs(actual - expected) <= tolerance;
}

}  // namespace

int main() {
    const std::filesystem::path kernel =
        std::filesystem::path(QIZHENG_SOURCE_DIR) / "data" / "de440s.bsp";
    if (!std::filesystem::exists(kernel)) {
        std::puts("SKIP: data/de440s.bsp is not present");
        return 77;
    }

    const auto ephemeris = qizheng::ephemeris::JplEphemeris::open(
        kernel.string());
    if (!ephemeris) {
        std::fprintf(stderr, "open failed: %s\n", ephemeris.error().c_str());
        return 1;
    }

    for (const auto& expected : kReference) {
        const auto state =
            ephemeris->barycentric_state(expected.body, expected.jd);
        if (!state) {
            std::fprintf(stderr, "%s: %s\n", expected.label,
                         state.error().c_str());
            return 1;
        }
        const double position_error = std::max({
            std::abs(state->position.x - expected.px),
            std::abs(state->position.y - expected.py),
            std::abs(state->position.z - expected.pz),
        });
        const double velocity_error = std::max({
            std::abs(state->velocity.x - expected.vx),
            std::abs(state->velocity.y - expected.vy),
            std::abs(state->velocity.z - expected.vz),
        });
        if (!near(position_error, 0.0, 1e-3) ||
            !near(velocity_error, 0.0, 1e-3)) {
            std::fprintf(stderr,
                         "%s mismatch: position error %.9g km, "
                         "velocity error %.9g km/day\n",
                         expected.label, position_error, velocity_error);
            return 1;
        }
    }

    for (const auto& expected : kEclipticReference) {
        const auto position =
            ephemeris->apparent_geocentric_ecliptic(expected.body,
                                                    expected.jd);
        if (!position) {
            std::fprintf(stderr, "%s: %s\n", expected.label,
                         position.error().c_str());
            return 1;
        }
        const double longitude_error =
            std::abs(position->longitude_deg - expected.longitude_deg);
        const double latitude_error =
            std::abs(position->latitude_deg - expected.latitude_deg);
        if (!near(longitude_error, 0.0, 2e-6) ||
            !near(latitude_error, 0.0, 2e-6)) {
            std::fprintf(stderr,
                         "%s mismatch: longitude error %.9g deg, "
                         "latitude error %.9g deg\n",
                         expected.label, longitude_error, latitude_error);
            return 1;
        }
    }

    for (const auto& expected : kLunarReference) {
        const auto lunar = ephemeris->lunar_points(expected.jd);
        if (!lunar) {
            std::fprintf(stderr, "lunar points: %s\n",
                         lunar.error().c_str());
            return 1;
        }
        const double true_error =
            std::abs(lunar->true_node_deg - expected.true_node_deg);
        const double mean_node_error =
            std::abs(lunar->mean_node_deg - expected.mean_node_deg);
        const double apogee_error =
            std::abs(lunar->mean_apogee_deg - expected.mean_apogee_deg);
        if (!near(true_error, 0.0, 1e-4) ||
            !near(mean_node_error, 0.0, 1e-4) ||
            !near(apogee_error, 0.0, 1e-4)) {
            std::fprintf(stderr,
                         "lunar points mismatch at %.1f: true %.9g, "
                         "mean node %.9g, apogee %.9g deg\n",
                         expected.jd, true_error, mean_node_error,
                         apogee_error);
            return 1;
        }
    }

    {
        constexpr double kJ2000 = 2451545.0;
        const auto moon_geocentric = qizheng::geocentric_state(
            *ephemeris, qizheng::Body::Moon, kJ2000);
        const auto lunar_apogee =
            ephemeris->lunar_points(kJ2000);
        if (!moon_geocentric || !lunar_apogee) {
            std::fputs(
                "osculating apogee reference inputs failed\n",
                stderr);
            return 1;
        }
        const double rx = moon_geocentric->position.x;
        const double ry = moon_geocentric->position.y;
        const double rz = moon_geocentric->position.z;
        const double vx = moon_geocentric->velocity.x;
        const double vy = moon_geocentric->velocity.y;
        const double vz = moon_geocentric->velocity.z;
        const double hx = ry * vz - rz * vy;
        const double hy = rz * vx - rx * vz;
        const double hz = rx * vy - ry * vx;
        const double vxh_x = vy * hz - vz * hy;
        const double vxh_y = vz * hx - vx * hz;
        const double vxh_z = vx * hy - vy * hx;
        constexpr double kGm =
            (398600.435507 + 4902.800118) *
            86400.0 * 86400.0;
        const double r_norm =
            std::sqrt(rx * rx + ry * ry + rz * rz);
        const double ex = vxh_x / kGm - rx / r_norm;
        const double ey = vxh_y / kGm - ry / r_norm;
        const double ez = vxh_z / kGm - rz / r_norm;
        const double e_norm =
            std::sqrt(ex * ex + ey * ey + ez * ez);
        const double ax = -ex / e_norm;
        const double ay = -ey / e_norm;
        const double az = -ez / e_norm;
        constexpr double kEps =
            23.4392911 * 3.14159265358979323846 /
            180.0;
        const double ecliptic_y =
            ay * std::cos(kEps) + az * std::sin(kEps);
        double lambda =
            std::atan2(ecliptic_y, ax) *
            180.0 / 3.14159265358979323846;
        if (lambda < 0.0) {
            lambda += 360.0;
        }
        const double difference = std::remainder(
            lambda - lunar_apogee->true_apogee_deg, 360.0);
        if (!near(difference, 0.0, 0.2)) {
            std::fprintf(
                stderr,
                "osculating apogee mismatch: independent %.9g, "
                "provider %.9g deg\n",
                lambda, lunar_apogee->true_apogee_deg);
            return 1;
        }
    }

    const auto sun = ephemeris->barycentric_state(qizheng::Body::Sun,
                                                   2451545.0);
    const auto earth = ephemeris->barycentric_state(qizheng::Body::Earth,
                                                     2451545.0);
    const auto geocentric =
        qizheng::geocentric_state(*ephemeris, qizheng::Body::Sun, 2451545.0);
    if (!sun || !earth || !geocentric ||
        !near(geocentric->position.x, sun->position.x - earth->position.x, 1e-9) ||
        !near(geocentric->position.y, sun->position.y - earth->position.y, 1e-9) ||
        !near(geocentric->position.z, sun->position.z - earth->position.z, 1e-9)) {
        std::fputs("geocentric helper mismatch\n", stderr);
        return 1;
    }

    const auto missing =
        qizheng::ephemeris::JplEphemeris::open("/nonexistent/qizheng.bsp");
    if (missing) {
        std::fputs("missing file unexpectedly opened\n", stderr);
        return 1;
    }

    std::puts("JPL DE SPK reader test passed");
    return 0;
}
