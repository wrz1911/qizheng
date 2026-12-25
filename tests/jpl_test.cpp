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
