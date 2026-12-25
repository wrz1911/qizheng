#include <cmath>
#include <cstdio>
#include <string>

#include "qizheng/ziqi.hpp"

// GoodStar qizheng-data v1.0.0 (CC BY 4.0, https://goodstar.app) is the
// source for the printed Zheng-chart values and reference calculations below.

namespace {

constexpr double kDu = 360.0 / 365.2575;

struct ZiqiCase {
    const char* label;
    double jd_ut1;
    double scale_position_deg;
    qizheng::Mansion mansion;
    double degree_modern;
    double degree_ancient;
    qizheng::EarthlyBranch palace;
    qizheng::Mansion printed_mansion;
    double printed_degree;
};

constexpr ZiqiCase kCases[] = {
    {"chart 4", 2207858.24819, 350.67809305620756, qizheng::Mansion::Wei1,
     8.369721564862402, 8.491954373549248, qizheng::EarthlyBranch::Yin,
     qizheng::Mansion::Wei1, 9.0},
    {"chart 11", 2207639.66486, 342.9838894775607, qizheng::Mansion::Wei1,
     0.6755179862155387, 0.6853833634725615, qizheng::EarthlyBranch::Mao,
     qizheng::Mansion::Wei1, 0.0},
    {"chart 13", 2214048.99819, 208.59448587740695, qizheng::Mansion::Jing,
     23.647975538810215, 23.993334514908256,
     qizheng::EarthlyBranch::Wei, qizheng::Mansion::Jing, 24.0},
    {"chart 14", 2219597.08153, 43.88880539025585, qizheng::Mansion::Nv,
     4.503987830041481, 4.569764818976045, qizheng::EarthlyBranch::Zi,
     qizheng::Mansion::Nv, 4.0},
    {"chart 25", 2211736.18569, 127.18274137604925, qizheng::Mansion::Lou,
     7.365078494383567, 7.472639328228627, qizheng::EarthlyBranch::Xu,
     qizheng::Mansion::Lou, 7.0},
    {"chart 30", 2212128.99819, 141.00986782358424, qizheng::Mansion::Wei3,
     9.010114225095492, 9.141699434924492, qizheng::EarthlyBranch::You,
     qizheng::Mansion::Wei3, 8.0},
    {"chart 32", 2200626.91486, 96.13283205206845, qizheng::Mansion::Bi,
     3.133509656224419, 3.1792719534955296,
     qizheng::EarthlyBranch::Hai, qizheng::Mansion::Bi, 3.0},
    {"chart 33", 2213352.33153, 184.07159518629265, qizheng::Mansion::Shen,
     9.25711499081413, 9.392307440992479, qizheng::EarthlyBranch::Shen,
     qizheng::Mansion::Shen, 9.0},
    {"chart 37", 2211911.66486, 133.3596646473162, qizheng::Mansion::Wei3,
     1.3599110488274562, 1.379771416436374,
     qizheng::EarthlyBranch::Xu, qizheng::Mansion::Wei3, 1.0},
    {"chart 38", 2216955.49819, 310.90422148857135, qizheng::Mansion::Kang,
     5.763053956077158, 5.847218556560702, qizheng::EarthlyBranch::Chen,
     qizheng::Mansion::Kang, 5.0},
};

bool near(double actual, double expected, double tolerance) {
    return std::abs(actual - expected) <= tolerance;
}

}  // namespace

int main() {
    int failures = 0;

    for (const auto& item : kCases) {
        const auto result = qizheng::ziqi_position(item.jd_ut1);
        if (!result) {
            std::fprintf(stderr, "%s: %s\n", item.label,
                         result.error().c_str());
            ++failures;
            continue;
        }
        if (!near(result->scale_position_deg, item.scale_position_deg,
                  1e-9) ||
            result->position.mansion != item.mansion ||
            !near(result->position.degree, item.degree_modern, 1e-9) ||
            !near(result->position.ancient_degree, item.degree_ancient,
                  1e-9) ||
            result->palace != item.palace) {
            std::fprintf(stderr, "%s: Ziqi position mismatch\n", item.label);
            ++failures;
        }
        if (result->position.mansion != item.printed_mansion) {
            std::fprintf(stderr, "%s: printed Ziqi mansion differs\n",
                         item.label);
            ++failures;
        }
        // GoodStar's book check compares the scale position against the middle
        // of the printed whole degree with a two-degree tolerance.
        if (std::abs(result->position.degree -
                     (item.printed_degree + 0.5) * kDu) > 2.0) {
            std::fprintf(stderr,
                         "%s: printed Ziqi degree is more than 2 degrees away\n",
                         item.label);
            ++failures;
        }
    }

    if (qizheng::ziqi_position(std::nan(""))) {
        std::puts("expected non-finite Ziqi JD to error");
        ++failures;
    }

    if (failures != 0) {
        std::fprintf(stderr, "%d ziqi test(s) failed\n", failures);
        return 1;
    }
    std::puts("ziqi tests passed");
    return 0;
}
