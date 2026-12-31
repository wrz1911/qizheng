#include <cmath>
#include <cstdio>
#include <string>

#include "qizheng/mansion.hpp"

namespace {

constexpr double kEpochJd = 2188925.23667;
constexpr double kDu = 360.0 / 365.2575;

struct ExpectedMansion {
    const char* label;
    double jd;
    double longitude_deg;
    qizheng::Mansion mansion;
    double degree;
};

// Independent GoodStar example/reference calculations using the Shoushi
// ecliptic scale (examples/forty_charts.py and shoushi-mansions.json).
constexpr ExpectedMansion kReference[] = {
    {"epoch winter solstice", kEpochJd, 270.0, qizheng::Mansion::Ji,
     9.088963265641363},
    {"J2000 Sun", 2451545.0, 280.3681652853225, qizheng::Mansion::Ji,
     9.429162255957703},
    {"2025 Sun", 2461000.5, 238.92189723742902, qizheng::Mansion::Di,
     13.057689502354151},
    {"2025 lambda 0", 2461000.5, 0.0, qizheng::Mansion::Shi,
     13.75633393758072},
};

bool near(double actual, double expected, double tolerance) {
    return std::abs(actual - expected) <= tolerance;
}

}  // namespace

int main() {
    int failures = 0;

    if (qizheng::mansion_name(qizheng::Mansion::Jiao) != "角" ||
        qizheng::mansion_name(qizheng::Mansion::Ji) != "箕" ||
        qizheng::mansion_name(qizheng::Mansion::Zhen) != "轸") {
        std::puts("mansion names mismatch");
        ++failures;
    }
    if (qizheng::mansion_id(qizheng::Mansion::Wei1) != "wei1" ||
        qizheng::mansion_id(qizheng::Mansion::Wei2) != "wei2" ||
        qizheng::mansion_id(qizheng::Mansion::Wei3) != "wei3" ||
        qizheng::mansion_id(qizheng::Mansion::Bi) != "bi" ||
        qizheng::mansion_id(qizheng::Mansion::Bi3) != "bi3") {
        std::puts("mansion ids mismatch");
        ++failures;
    }

    for (const auto& expected : kReference) {
        const auto position = qizheng::locate_mansion(
            expected.longitude_deg, expected.jd);
        if (!position) {
            std::fprintf(stderr, "%s: %s\n", expected.label,
                         position.error().c_str());
            ++failures;
            continue;
        }
        if (position->mansion != expected.mansion ||
            !near(position->degree, expected.degree, 1e-9) ||
            !near(position->ancient_degree, expected.degree / kDu, 1e-8)) {
            std::fprintf(stderr,
                         "%s: got mansion %u, degree %.12f "
                         "(ancient %.12f), expected mansion %u, degree %.12f\n",
                         expected.label,
                         static_cast<unsigned>(position->mansion),
                         position->degree, position->ancient_degree,
                         static_cast<unsigned>(expected.mansion),
                         expected.degree);
            ++failures;
        }
    }

    // Also pin the epoch's 箕 boundary and the Shoushi palace scale at 2025.
    const auto epoch_starts =
        qizheng::mansion_start_longitudes_deg(kEpochJd);
    if (!epoch_starts ||
        !near((*epoch_starts)[static_cast<std::size_t>(qizheng::Mansion::Ji)],
              260.9110367343586, 1e-10)) {
        std::puts("epoch 箕 boundary mismatch");
        ++failures;
    }
    const auto start_2025 =
        qizheng::mansion_start_longitudes_deg(2461000.5);
    if (!start_2025 ||
        !near((*start_2025)[static_cast<std::size_t>(qizheng::Mansion::Jiao)],
              203.7570641445941, 1e-10) ||
        !near((*start_2025)[static_cast<std::size_t>(qizheng::Mansion::Ji)],
              271.30064641189875, 1e-10)) {
        std::puts("2025 start boundaries mismatch");
        ++failures;
    }

    // A point just before the 箕 boundary belongs to the preceding 尾.
    const auto before =
        qizheng::locate_mansion(260.9110367343586 - 0.5, kEpochJd);
    if (!before || before->mansion != qizheng::Mansion::Wei1 ||
        !near(before->degree, 17.191628508654844, 1e-9)) {
        std::puts("boundary rounding mismatch");
        ++failures;
    }

    // Every start longitude must map back to its mansion with zero degree.
    if (start_2025) {
        for (std::size_t index = 0; index < qizheng::kMansionCount; ++index) {
            const auto position =
                qizheng::locate_mansion((*start_2025)[index], 2461000.5);
            if (!position ||
                static_cast<std::size_t>(position->mansion) != index ||
                !near(position->degree, 0.0, 1e-9)) {
                std::fprintf(stderr,
                             "start boundary %zu did not round-trip\n",
                             index);
                ++failures;
            }
        }
    }

    if (qizheng::locate_mansion(0.0, 2451545.0,
                                {static_cast<qizheng::MansionScheme>(99)})) {
        std::puts("expected unsupported scheme to error");
        ++failures;
    }
    if (qizheng::locate_mansion(std::nan(""), 2451545.0) ||
        qizheng::mansion_start_longitudes_deg(std::nan(""))) {
        std::puts("expected non-finite inputs to error");
        ++failures;
    }

    if (failures != 0) {
        std::fprintf(stderr, "%d mansion test(s) failed\n", failures);
        return 1;
    }
    std::puts("mansion tests passed");
    {
        using namespace qizheng;
        const double eps = 1e-9;
        auto w_jiao = mansion_equatorial_width_du(Mansion::Jiao);
        if (!w_jiao || std::abs(*w_jiao - 12.1) > eps) {
            std::puts("equatorial Jiao width mismatch");
            ++failures;
        }
        if (!mansion_equatorial_width_deg(Mansion::Jiao) ||
            std::abs(*mansion_equatorial_width_deg(Mansion::Jiao) - 12.1 * 360.0 / 365.2575) > eps) {
            std::puts("equatorial Jiao deg width mismatch");
            ++failures;
        }
        double sum_du = 0.0, sum_deg = 0.0;
        bool all_ok = true;
        for (int i = 0; i < 28; ++i) {
            const Mansion m = static_cast<Mansion>(i);
            const auto wd = mansion_equatorial_width_du(m);
            const auto ww = mansion_equatorial_width_deg(m);
            const auto st_du = mansion_equatorial_start_du(m);
            if (!wd || !ww || !st_du) { all_ok = false; break; }
            sum_du += *wd;
            sum_deg += *ww;
            if (i > 0) {
                const auto prev_st = mansion_equatorial_start_du(static_cast<Mansion>(i - 1));
                if (std::abs(*st_du - (*prev_st + *mansion_equatorial_width_du(static_cast<Mansion>(i - 1)))) > eps) all_ok = false;
            }
        }
        if (!all_ok || std::abs(sum_du - shoushi_equatorial_circle_du()) > 1e-9 ||
            std::abs(sum_du - 365.2575) > 1e-9 || std::abs(sum_deg - 360.0) > 1e-9) {
            std::puts("equatorial widths sum mismatch");
            ++failures;
        }
        // Cumulative start of Ji (index 6): 12.1+9.2+16.3+5.6+6.5+19.1 = 68.8 du
        const auto st_ji = mansion_equatorial_start_du(Mansion::Ji);
        if (!st_ji || std::abs(*st_ji - 68.8) > eps ||
            std::abs(*mansion_equatorial_start_du(Mansion::Jiao)) > eps) {
            std::puts("equatorial Ji start du mismatch");
            ++failures;
        }
        if (mansion_equatorial_width_du(static_cast<Mansion>(99)) ||
            mansion_equatorial_start_deg(static_cast<Mansion>(99)) ||
            mansion_equatorial_width_deg(static_cast<Mansion>(99))) {
            std::puts("equatorial accepted invalid mansion");
            ++failures;
        }

    }
    return 0;
}
