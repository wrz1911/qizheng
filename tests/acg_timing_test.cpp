#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <expected>
#include <numbers>
#include <string>

#include "qizheng/ephemeris.hpp"
#include "qizheng/sidereal.hpp"
#include "qizheng/time.hpp"
#include "qizheng/western.hpp"

namespace {

constexpr double kBaseJd = 2460889.0008007325;
constexpr std::array<double, 10> kLongitudes = {
    42.0, 193.0, 161.0, 94.0, 83.0,
    14.0, 81.0, 4.0, 113.0, 300.0,
};
constexpr std::array<double, 10> kSpeeds = {
    0.95, 13.2, -0.6, 1.1, 0.3,
    0.1, -0.08, -0.03, -0.02, -0.01,
};

double normalize_degrees(double degrees) {
    double value = std::fmod(degrees, 360.0);
    if (value < 0.0) {
        value += 360.0;
    }
    return value;
}

bool near_abs(double actual, double expected, double tolerance) {
    return std::abs(actual - expected) <= tolerance;
}

class LinearProvider final : public qizheng::EphemerisProvider {
public:
    bool fail_sun = false;

    std::expected<qizheng::StateVector, std::string>
    barycentric_state(qizheng::Body, double) const override {
        return std::unexpected("linear stub state is not used");
    }

    std::expected<qizheng::EclipticPosition, std::string>
    apparent_geocentric_ecliptic(qizheng::Body body,
                                 double jd_tdb) const override {
        if (fail_sun && body == qizheng::Body::Sun) {
            return std::unexpected("linear stub Sun failure");
        }
        const std::size_t index = static_cast<std::size_t>(body);
        if (index >= kLongitudes.size()) {
            return std::unexpected("linear stub body is not supported");
        }
        const double longitude = normalize_degrees(
            kLongitudes[index] + kSpeeds[index] * (jd_tdb - kBaseJd));
        return qizheng::EclipticPosition{longitude, 0.0, 1.0};
    }

    std::expected<qizheng::LunarPoints, std::string>
    lunar_points(double) const override {
        return std::unexpected("linear stub lunar points are not used");
    }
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

    {
        using qizheng::Body;
        using qizheng::western::AstrocartographyLineKind;
        using qizheng::western::AstrocartographyTimingOptions;

        LinearProvider acg_provider;
        const qizheng::GeoLocation acg_place{0.0, 0.0};
        const double acg_start = kBaseJd;
        const double acg_end = kBaseJd + 1.0;
        AstrocartographyTimingOptions acg_options;
        acg_options.orb_deg = 1.0;
        acg_options.scan_step_days = 0.02;
        const auto acg_windows =
            qizheng::western::astrocartography_time_windows(
                acg_provider, acg_place, acg_start, acg_end,
                acg_options);
        constexpr double kPi = std::numbers::pi;
        struct TestAcgState {
            double hour_angle_deg = 0.0;
            double altitude_deg = 0.0;
        };
        bool eval_ok = true;
        const auto state_at =
            [&](Body body, double t) -> TestAcgState {
            TestAcgState out{};
            const auto ut1 = qizheng::ut1_jd_from_tdb(t);
            const auto tt = qizheng::tt_jd_from_tdb(t);
            if (!ut1 || !tt) {
                eval_ok = false;
                return out;
            }
            const auto orientation =
                qizheng::earth_orientation(*ut1, *tt);
            if (!orientation) {
                eval_ok = false;
                return out;
            }
            const std::size_t index =
                static_cast<std::size_t>(body);
            const double longitude =
                normalize_degrees(
                    kLongitudes[index] +
                    kSpeeds[index] *
                        (t - kBaseJd)) *
                kPi / 180.0;
            const double eps =
                orientation->true_obliquity_deg * kPi / 180.0;
            const double ra =
                std::atan2(std::sin(longitude) * std::cos(eps),
                           std::cos(longitude)) *
                180.0 / kPi;
            const double dec =
                std::asin(std::sin(eps) * std::sin(longitude));
            out.hour_angle_deg = normalize_degrees(
                orientation->gast_deg +
                acg_place.longitude_deg - ra);
            const double phi =
                acg_place.latitude_deg * kPi / 180.0;
            out.altitude_deg =
                std::asin(std::sin(phi) * std::sin(dec) +
                          std::cos(phi) * std::cos(dec) *
                              std::cos(out.hour_angle_deg *
                                       kPi / 180.0)) *
                180.0 / kPi;
            return out;
        };
        const auto wrap_half_turn = [](double degrees) {
            double value = std::fmod(degrees + 180.0, 360.0);
            if (value < 0.0) {
                value += 360.0;
            }
            return value - 180.0;
        };
        const auto distance_of =
            [&](const TestAcgState& state,
                AstrocartographyLineKind angle) {
                switch (angle) {
                    case AstrocartographyLineKind::Midheaven:
                        return std::abs(wrap_half_turn(
                            state.hour_angle_deg));
                    case AstrocartographyLineKind::ImumCoeli:
                        return std::abs(wrap_half_turn(
                            state.hour_angle_deg - 180.0));
                    case AstrocartographyLineKind::Ascendant:
                    case AstrocartographyLineKind::Descendant:
                        return std::abs(state.altitude_deg);
                }
                return 0.0;
            };
        if (!acg_windows) {
            std::fprintf(stderr,
                         "ACG time windows: %s\n",
                         acg_windows.error().c_str());
            ++failures;
        } else {
            bool acg_ok = eval_ok;
            if (acg_windows->location.latitude_deg !=
                    acg_place.latitude_deg ||
                acg_windows->location.longitude_deg !=
                    acg_place.longitude_deg ||
                acg_windows->start_jd_tdb != acg_start ||
                acg_windows->end_jd_tdb != acg_end ||
                acg_windows->orb_deg != acg_options.orb_deg ||
                acg_windows->scan_step_days !=
                    acg_options.scan_step_days ||
                acg_windows->windows.empty()) {
                acg_ok = false;
            }
            for (std::size_t index = 0;
                 index < acg_windows->windows.size();
                 ++index) {
                const auto& window =
                    acg_windows->windows[index];
                if (window.exact_jd_tdb < acg_start ||
                    window.exact_jd_tdb > acg_end ||
                    window.start_jd_tdb < acg_start ||
                    window.end_jd_tdb > acg_end ||
                    window.start_jd_tdb >
                        window.exact_jd_tdb ||
                    window.exact_jd_tdb >
                        window.end_jd_tdb) {
                    acg_ok = false;
                }
                const auto exact_state =
                    state_at(window.body,
                             window.exact_jd_tdb);
                if (distance_of(exact_state,
                                window.angle) > 1e-5) {
                    acg_ok = false;
                }
                const auto after =
                    state_at(window.body,
                             window.exact_jd_tdb + 0.001);
                if (window.angle ==
                        AstrocartographyLineKind::Ascendant &&
                    !(after.altitude_deg > 0.0)) {
                    acg_ok = false;
                }
                if (window.angle ==
                        AstrocartographyLineKind::Descendant &&
                    !(after.altitude_deg < 0.0)) {
                    acg_ok = false;
                }
                if (window.start_jd_tdb >
                    acg_start + 1e-9) {
                    const double start_distance =
                        distance_of(
                            state_at(window.body,
                                     window.start_jd_tdb),
                            window.angle);
                    if (!near_abs(start_distance,
                                  acg_options.orb_deg,
                                  1e-3)) {
                        acg_ok = false;
                    }
                }
                if (window.end_jd_tdb <
                    acg_end - 1e-9) {
                    const double end_distance =
                        distance_of(
                            state_at(window.body,
                                     window.end_jd_tdb),
                            window.angle);
                    if (!near_abs(end_distance,
                                  acg_options.orb_deg,
                                  1e-3)) {
                        acg_ok = false;
                    }
                }
                if (index > 0) {
                    const auto& previous =
                        acg_windows->windows[index - 1];
                    if (static_cast<unsigned>(
                            window.body) <
                            static_cast<unsigned>(
                                previous.body) ||
                        (window.body == previous.body &&
                         window.exact_jd_tdb <
                             previous.exact_jd_tdb) ||
                        (window.body == previous.body &&
                         window.exact_jd_tdb ==
                             previous.exact_jd_tdb &&
                         static_cast<unsigned>(
                             window.angle) <
                             static_cast<unsigned>(
                                 previous.angle))) {
                        acg_ok = false;
                    }
                }
            }
            // 独立粗扫描计数：每颗星体 4 角各多少次。
            constexpr double kFine = 0.002;
            const std::size_t fine_steps =
                static_cast<std::size_t>(std::ceil(
                    (acg_end - acg_start) / kFine));
            std::array<std::array<std::size_t, 4>, 10>
                expected_counts{};
            for (std::size_t body_index = 0;
                 body_index < 10; ++body_index) {
                const Body body =
                    static_cast<Body>(body_index);
                auto previous =
                    state_at(body, acg_start);
                for (std::size_t step = 1;
                     step <= fine_steps; ++step) {
                    const double t =
                        acg_start +
                        (acg_end - acg_start) *
                            static_cast<double>(step) /
                            static_cast<double>(fine_steps);
                    const auto current =
                        state_at(body, t);
                    const double g_mc_prev =
                        wrap_half_turn(
                            previous.hour_angle_deg);
                    const double g_mc_cur =
                        wrap_half_turn(
                            current.hour_angle_deg);
                    if (g_mc_prev < 0.0 &&
                        g_mc_cur >= 0.0) {
                        ++expected_counts[body_index][0];
                    }
                    const double g_ic_prev =
                        wrap_half_turn(
                            previous.hour_angle_deg -
                            180.0);
                    const double g_ic_cur =
                        wrap_half_turn(
                            current.hour_angle_deg -
                            180.0);
                    if (g_ic_prev < 0.0 &&
                        g_ic_cur >= 0.0) {
                        ++expected_counts[body_index][1];
                    }
                    if (previous.altitude_deg < 0.0 &&
                        current.altitude_deg >= 0.0) {
                        ++expected_counts[body_index][2];
                    }
                    if (previous.altitude_deg > 0.0 &&
                        current.altitude_deg <= 0.0) {
                        ++expected_counts[body_index][3];
                    }
                    previous = current;
                }
            }
            std::array<std::array<std::size_t, 4>, 10>
                actual_counts{};
            for (const auto& window :
                 acg_windows->windows) {
                const std::size_t body_index =
                    static_cast<std::size_t>(
                        window.body);
                const std::size_t angle_index =
                    static_cast<std::size_t>(
                        window.angle);
                if (body_index < 10 &&
                    angle_index < 4) {
                    ++actual_counts[body_index][angle_index];
                } else {
                    acg_ok = false;
                }
            }
            if (actual_counts != expected_counts) {
                std::puts(
                    "ACG time windows count mismatch");
                ++failures;
            }
            if (!acg_ok) {
                std::puts("ACG time windows mismatch");
                ++failures;
            }
        }

        AstrocartographyTimingOptions zero_orb = acg_options;
        zero_orb.orb_deg = 0.0;
        const auto zero_windows =
            qizheng::western::astrocartography_time_windows(
                acg_provider, acg_place, acg_start, acg_end,
                zero_orb);
        if (!zero_windows ||
            zero_windows->windows.empty()) {
            std::fprintf(stderr,
                         "ACG zero orb windows: %s\n",
                         zero_windows
                             ? "empty"
                             : zero_windows.error().c_str());
            ++failures;
        } else {
            for (const auto& window :
                 zero_windows->windows) {
                if (window.start_jd_tdb !=
                        window.exact_jd_tdb ||
                    window.end_jd_tdb !=
                        window.exact_jd_tdb) {
                    std::puts(
                        "ACG zero orb window not exact");
                    ++failures;
                    break;
                }
            }
        }

        failures += expect_error(
            "ACG timing invalid latitude",
            qizheng::western::
                astrocartography_time_windows(
                    acg_provider,
                    qizheng::GeoLocation{90.0, 0.0},
                    acg_start, acg_end, acg_options));
        failures += expect_error(
            "ACG timing non-finite longitude",
            qizheng::western::
                astrocartography_time_windows(
                    acg_provider,
                    qizheng::GeoLocation{
                        0.0, std::nan("")},
                    acg_start, acg_end, acg_options));
        failures += expect_error(
            "ACG timing non-finite start",
            qizheng::western::
                astrocartography_time_windows(
                    acg_provider, acg_place,
                    std::nan(""), acg_end, acg_options));
        failures += expect_error(
            "ACG timing non-finite end",
            qizheng::western::
                astrocartography_time_windows(
                    acg_provider, acg_place,
                    acg_start, std::nan(""),
                    acg_options));
        failures += expect_error(
            "ACG timing empty range",
            qizheng::western::
                astrocartography_time_windows(
                    acg_provider, acg_place,
                    acg_start, acg_start,
                    acg_options));
        failures += expect_error(
            "ACG timing reversed range",
            qizheng::western::
                astrocartography_time_windows(
                    acg_provider, acg_place,
                    acg_end, acg_start,
                    acg_options));
        for (const double bad_orb :
             {-1.0, 90.0, std::nan("")}) {
            AstrocartographyTimingOptions bad = acg_options;
            bad.orb_deg = bad_orb;
            failures += expect_error(
                "ACG timing invalid orb",
                qizheng::western::
                    astrocartography_time_windows(
                        acg_provider, acg_place,
                        acg_start, acg_end, bad));
        }
        for (const double bad_step :
             {0.0, -0.01, std::nan("")}) {
            AstrocartographyTimingOptions bad = acg_options;
            bad.scan_step_days = bad_step;
            failures += expect_error(
                "ACG timing invalid step",
                qizheng::western::
                    astrocartography_time_windows(
                        acg_provider, acg_place,
                        acg_start, acg_end, bad));
        }
        failures += expect_error(
            "ACG timing too many samples",
            qizheng::western::
                astrocartography_time_windows(
                    acg_provider, acg_place,
                    acg_start, acg_start + 2000.0,
                    acg_options));
        LinearProvider failing_acg_provider;
        failing_acg_provider.fail_sun = true;
        failures += expect_error(
            "ACG timing provider failure",
            qizheng::western::
                astrocartography_time_windows(
                    failing_acg_provider, acg_place,
                    acg_start, acg_end, acg_options));
    }

    if (failures != 0) {
        std::fprintf(stderr, "%d ACG timing test(s) failed\n",
                     failures);
        return 1;
    }
    std::puts("ACG timing tests passed");
    return 0;
}
