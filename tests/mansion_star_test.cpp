#include <cmath>
#include <cstdio>
#include <numbers>
#include <string>

#include "qizheng/mansion_star.hpp"
#include "qizheng/sidereal.hpp"
#include "qizheng/time.hpp"

namespace {

struct ExpectedStar {
    const char* label;
    qizheng::Mansion mansion;
    qizheng::MansionStarSet set;
    double jd;
    double ra_deg;
    double dec_deg;
};

// Skyfield 1.55 / DE440s astrometric positions, radec(epoch='date').
// The catalog input is the GoodStar / He Boliang ICRS J2000 star list.
constexpr ExpectedStar kReference[] = {
    {"角 1900", qizheng::Mansion::Jiao, qizheng::MansionStarSet::Standard,
     2415020.0, 199.9855281387893, -10.640964832069189},
    {"角 J2000", qizheng::Mansion::Jiao, qizheng::MansionStarSet::Standard,
     2451545.0, 201.2948846888447, -11.159300751132603},
    {"角 2025", qizheng::Mansion::Jiao, qizheng::MansionStarSet::Standard,
     2461000.5, 201.6404763435695, -11.296833879874207},
    {"娄 1900", qizheng::Mansion::Lou, qizheng::MansionStarSet::Standard,
     2415020.0, 27.283307027652185, 20.320714439060882},
    {"娄 J2000", qizheng::Mansion::Lou, qizheng::MansionStarSet::Standard,
     2451545.0, 28.656745184304143, 20.805910732161138},
    {"娄 2025", qizheng::Mansion::Lou, qizheng::MansionStarSet::Standard,
     2461000.5, 29.019059316703167, 20.93491133954668},
    {"翼 1900", qizheng::Mansion::Yi, qizheng::MansionStarSet::Standard,
     2415020.0, 163.7297261633777, -17.768228539033444},
    {"翼 J2000", qizheng::Mansion::Yi, qizheng::MansionStarSet::Standard,
     2451545.0, 164.9407013066497, -18.297709311468772},
    {"翼 2025", qizheng::Mansion::Yi, qizheng::MansionStarSet::Standard,
     2461000.5, 165.2594933894332, -18.436850349479027},
    {"觜 1900 standard", qizheng::Mansion::Zi,
     qizheng::MansionStarSet::Standard, 2415020.0, 82.41205098488523,
     9.866929144465693},
    {"觜 1900 historical", qizheng::Mansion::Zi,
     qizheng::MansionStarSet::ShoushiHistorical, 2415020.0,
     82.33706930926128, 9.42159072369106},
    {"觜 2000 standard", qizheng::Mansion::Zi,
     qizheng::MansionStarSet::Standard, 2451545.0, 83.7807029023702,
     9.93239613966686},
    {"觜 2000 historical", qizheng::Mansion::Zi,
     qizheng::MansionStarSet::ShoushiHistorical, 2451545.0,
     83.70138087115299, 9.487815066860868},
    {"觜 2025 standard", qizheng::Mansion::Zi,
     qizheng::MansionStarSet::Standard, 2461000.5, 84.142087983242,
     9.951659281209857},
    {"觜 2025 historical", qizheng::Mansion::Zi,
     qizheng::MansionStarSet::ShoushiHistorical, 2461000.5,
     84.06162240930844, 9.507284497290815},
    {"参 1900 standard", qizheng::Mansion::Shen,
     qizheng::MansionStarSet::Standard, 2415020.0, 83.9322417715567,
     -1.9958570348866604},
    {"参 1900 historical", qizheng::Mansion::Shen,
     qizheng::MansionStarSet::ShoushiHistorical, 2415020.0,
     81.72852143288624, -0.37342573684296176},
    {"参 2000 standard", qizheng::Mansion::Shen,
     qizheng::MansionStarSet::Standard, 2451545.0, 85.18619743748117,
     -1.944300608219112},
    {"参 2000 historical", qizheng::Mansion::Shen,
     qizheng::MansionStarSet::ShoushiHistorical, 2451545.0,
     82.99813005873493, -0.3008727489333274},
    {"参 2025 standard", qizheng::Mansion::Shen,
     qizheng::MansionStarSet::Standard, 2461000.5, 85.51733575140675,
     -1.9285204934625113},
    {"参 2025 historical", qizheng::Mansion::Shen,
     qizheng::MansionStarSet::ShoushiHistorical, 2461000.5,
     83.33342712411161, -0.27958535213283303},
};

bool near(double actual, double expected, double tolerance) {
    return std::abs(actual - expected) <= tolerance;
}

double ra_gap(double actual, double expected) {
    double gap = std::fmod(actual - expected, 360.0);
    if (gap > 180.0) {
        gap -= 360.0;
    }
    if (gap < -180.0) {
        gap += 360.0;
    }
    return std::abs(gap);
}

}  // namespace

int main() {
    int failures = 0;
    constexpr double kToleranceDeg = 1e-6;  // about 3.6 mas

    for (const auto& expected : kReference) {
        const auto position = qizheng::mansion_star_position(
            expected.mansion, expected.jd, expected.set);
        if (!position) {
            std::fprintf(stderr, "%s: %s\n", expected.label,
                         position.error().c_str());
            ++failures;
            continue;
        }
        if (!near(position->right_ascension_deg, expected.ra_deg,
                  kToleranceDeg) ||
            !near(position->declination_deg, expected.dec_deg,
                  kToleranceDeg)) {
            std::fprintf(stderr,
                         "%s: got RA %.12f Dec %.12f, expected "
                         "RA %.12f Dec %.12f (RA gap %.3g deg)\n",
                         expected.label, position->right_ascension_deg,
                         position->declination_deg, expected.ra_deg,
                         expected.dec_deg,
                         ra_gap(position->right_ascension_deg,
                                expected.ra_deg));
            ++failures;
        }
    }

    const auto standard =
        qizheng::mansion_star_position(qizheng::Mansion::Jiao, 2461000.5);
    const auto historical = qizheng::mansion_star_position(
        qizheng::Mansion::Jiao, 2461000.5,
        qizheng::MansionStarSet::ShoushiHistorical);
    if (!standard || !historical ||
        !near(standard->right_ascension_deg,
              historical->right_ascension_deg, 1e-12) ||
        !near(standard->declination_deg, historical->declination_deg, 1e-12)) {
        std::puts("historical set changed a non-觜/参 star");
        ++failures;
    }


    {
        constexpr double kModernJd = 2461000.5;
        const auto norm = [](double degrees) {
            double value = std::fmod(degrees, 360.0);
            if (value < 0.0) {
                value += 360.0;
            }
            return value;
        };
        const auto expected_start =
            [&](qizheng::Mansion mansion,
                qizheng::MansionStarSet set,
                double jd) -> double {
                const auto position =
                    qizheng::mansion_star_position(
                        mansion, jd, set);
                const auto orientation =
                    qizheng::earth_orientation(
                        *qizheng::ut1_jd_from_tdb(jd),
                        *qizheng::tt_jd_from_tdb(jd));
                if (!position || !orientation) {
                    return std::nan("");
                }
                constexpr double kPi =
                    std::numbers::pi;
                const double eps =
                    orientation->true_obliquity_deg *
                    kPi / 180.0;
                const double ra =
                    position->right_ascension_deg *
                    kPi / 180.0;
                const double dec =
                    position->declination_deg *
                    kPi / 180.0;
                const double x =
                    std::cos(dec) * std::cos(ra);
                const double y =
                    std::cos(dec) * std::sin(ra) *
                        std::cos(eps) +
                    std::sin(dec) * std::sin(eps);
                return norm(std::atan2(y, x) * 180.0 / kPi);
            };
        bool modern_ok = true;
        for (const double jd :
             {2415020.0, 2451545.0, 2461000.5}) {
            const auto starts =
                qizheng::modern_mansion_start_longitudes_deg(
                    jd);
            if (!starts) {
                modern_ok = false;
                continue;
            }
            double total = 0.0;
            for (std::size_t index = 0;
                 index < qizheng::kMansionCount;
                 ++index) {
                const double start = (*starts)[index];
                const double next =
                    (*starts)[(index + 1) %
                              qizheng::kMansionCount];
                const double width = norm(next - start);
                if (!near(start, norm(start), 1e-12) ||
                    !(width > 0.0)) {
                    modern_ok = false;
                }
                total += width;
                const double expected = expected_start(
                    static_cast<qizheng::Mansion>(index),
                    qizheng::MansionStarSet::Standard, jd);
                if (!near(start, expected, 1e-10)) {
                    modern_ok = false;
                }
            }
            if (!near(total, 360.0, 1e-9)) {
                modern_ok = false;
            }
        }
        if (!modern_ok) {
            std::puts(
                "modern mansion start longitudes mismatch");
            ++failures;
        }

        const auto starts =
            qizheng::modern_mansion_start_longitudes_deg(
                kModernJd);
        if (!starts) {
            std::fprintf(stderr,
                         "modern mansion starts: %s\n",
                         starts.error().c_str());
            ++failures;
        } else {
            bool locate_ok = true;
            for (std::size_t index = 0;
                 index < qizheng::kMansionCount;
                 ++index) {
                const auto mansion =
                    static_cast<qizheng::Mansion>(index);
                const double start = (*starts)[index];
                const double next =
                    (*starts)[(index + 1) %
                              qizheng::kMansionCount];
                const double width = norm(next - start);
                const auto at_start =
                    qizheng::locate_modern_mansion(
                        start, kModernJd);
                const auto at_mid =
                    qizheng::locate_modern_mansion(
                        norm(start + 0.5 * width),
                        kModernJd);
                const auto before_next =
                    qizheng::locate_modern_mansion(
                        norm(next - 1e-6), kModernJd);
                const auto after_next =
                    qizheng::locate_modern_mansion(
                        norm(next + 1e-6), kModernJd);
                if (!at_start ||
                    at_start->mansion != mansion ||
                    !near(at_start->degree, 0.0, 1e-12) ||
                    !near(at_start->ancient_degree, 0.0,
                          1e-12) ||
                    !at_mid ||
                    at_mid->mansion != mansion ||
                    !near(at_mid->degree, 0.5 * width,
                          1e-9) ||
                    !near(at_mid->ancient_degree,
                          at_mid->degree * 365.2575 / 360.0,
                          1e-12) ||
                    !before_next ||
                    before_next->mansion != mansion ||
                    !near(before_next->degree,
                          width - 1e-6, 1e-9) ||
                    !after_next ||
                    after_next->mansion !=
                        static_cast<qizheng::Mansion>(
                            (index + 1) %
                            qizheng::kMansionCount) ||
                    !near(after_next->degree, 1e-6, 1e-9)) {
                    locate_ok = false;
                }
            }
            if (!locate_ok) {
                std::puts(
                    "modern mansion locate mismatch");
                ++failures;
            }
            const auto wrapped =
                qizheng::locate_modern_mansion(
                    (*starts)[5] + 360.0, kModernJd);
            if (!wrapped || wrapped->mansion !=
                                static_cast<qizheng::Mansion>(5) ||
                !near(wrapped->degree, 0.0, 1e-12)) {
                std::puts(
                    "modern mansion wrap mismatch");
                ++failures;
            }
        }

        if (qizheng::modern_mansion_start_longitudes_deg(
                std::nan("")) ||
            qizheng::locate_modern_mansion(
                std::nan(""), kModernJd) ||
            qizheng::locate_modern_mansion(
                (*starts)[0], std::nan(""))) {
            std::puts(
                "modern mansion invalid input accepted");
            ++failures;
        }
    }

    if (qizheng::mansion_star_position(qizheng::Mansion::Jiao,
                                       std::nan("")) ||
        qizheng::mansion_star_position(
            static_cast<qizheng::Mansion>(99), 2451545.0,
            qizheng::MansionStarSet::Standard) ||
        qizheng::mansion_star_position(
            qizheng::Mansion::Jiao, 2451545.0,
            static_cast<qizheng::MansionStarSet>(99))) {
        std::puts("expected invalid star inputs to error");
        ++failures;
    }

    if (failures != 0) {
        std::fprintf(stderr, "%d star test(s) failed\n", failures);
        return 1;
    }
    std::puts("mansion star tests passed");
    return 0;
}
