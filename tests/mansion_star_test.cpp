#include <cmath>
#include <cstdio>
#include <string>

#include "qizheng/mansion_star.hpp"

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
