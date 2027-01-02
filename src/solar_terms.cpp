#include "qizheng/solar_terms.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <vector>

#include "tyme/time/time.h"

namespace qizheng {
namespace {

constexpr double kPi = std::numbers::pi;

struct TermSpec {
    double longitude_deg = 0.0;
    bool is_jie = false;
    int approx_month = 1;
    int approx_day = 1;
    std::string_view name;
};

constexpr std::array<TermSpec, kSolarTermCount> kSpecs{{
    {285.0, true, 1, 5, "小寒"},
    {300.0, false, 1, 20, "大寒"},
    {315.0, true, 2, 4, "立春"},
    {330.0, false, 2, 19, "雨水"},
    {345.0, true, 3, 6, "惊蛰"},
    {0.0, false, 3, 20, "春分"},
    {15.0, true, 4, 5, "清明"},
    {30.0, false, 4, 20, "谷雨"},
    {45.0, true, 5, 5, "立夏"},
    {60.0, false, 5, 21, "小满"},
    {75.0, true, 6, 5, "芒种"},
    {90.0, false, 6, 21, "夏至"},
    {105.0, true, 7, 7, "小暑"},
    {120.0, false, 7, 23, "大暑"},
    {135.0, true, 8, 7, "立秋"},
    {150.0, false, 8, 23, "处暑"},
    {165.0, true, 9, 7, "白露"},
    {180.0, false, 9, 23, "秋分"},
    {195.0, true, 10, 8, "寒露"},
    {210.0, false, 10, 23, "霜降"},
    {225.0, true, 11, 7, "立冬"},
    {240.0, false, 11, 22, "小雪"},
    {255.0, true, 12, 7, "大雪"},
    {270.0, false, 12, 22, "冬至"},
}};

bool valid_kind(SolarTermKind kind) noexcept {
    const int v = static_cast<int>(kind);
    return v >= 0 && v < static_cast<int>(kSolarTermCount);
}

// Howard Hinnant days_from_civil（格里历日期 → 相对 1970-01-01 的整数天）。
long long days_from_civil(int y, int m, int d) noexcept {
    y -= m <= 2 ? 1 : 0;
    const long long era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy =
        static_cast<unsigned>((153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1);
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097LL + static_cast<long long>(doe) - 719468LL;
}

double angle_diff_deg(double lon_deg, double target_deg) noexcept {
    double d = std::fmod(lon_deg - target_deg, 360.0);
    if (d > 180.0) {
        d -= 360.0;
    } else if (d <= -180.0) {
        d += 360.0;
    }
    return d;
}

std::expected<double, std::string>
eval_angle_error(const EphemerisProvider& provider, double jd_tdb,
                 double target_deg) {
    const auto pos =
        provider.apparent_geocentric_ecliptic(Body::Sun, jd_tdb);
    if (!pos) {
        return std::unexpected(pos.error());
    }
    if (!std::isfinite(pos->longitude_deg)) {
        return std::unexpected("solar longitude is not finite");
    }
    return angle_diff_deg(pos->longitude_deg, target_deg);
}

std::expected<double, std::string>
solve_solar_term_jd(const EphemerisProvider& provider, int year,
                    SolarTermKind kind) {
    const auto idx = static_cast<std::size_t>(kind);
    const TermSpec& spec = kSpecs[idx];
    const long long days = days_from_civil(year, spec.approx_month, spec.approx_day);
    const double jd_guess = 2440587.5 + static_cast<double>(days);

    for (double half_width : {6.0, 9.0}) {
        double lo = jd_guess - half_width;
        double hi = jd_guess + half_width;
        auto f_lo_r = eval_angle_error(provider, lo, spec.longitude_deg);
        if (!f_lo_r) {
            return std::unexpected(f_lo_r.error());
        }
        auto f_hi_r = eval_angle_error(provider, hi, spec.longitude_deg);
        if (!f_hi_r) {
            return std::unexpected(f_hi_r.error());
        }
        double f_lo = *f_lo_r;
        double f_hi = *f_hi_r;
        if (std::abs(f_lo) < 1e-12) {
            return lo;
        }
        if (std::abs(f_hi) < 1e-12) {
            return hi;
        }
        if (f_lo < 0.0 && f_hi > 0.0) {
            double root = 0.5 * (lo + hi);
            bool converged = false;
            for (int it = 0; it < 60; ++it) {
                const double width = hi - lo;
                if (width < 2e-9) {
                    root = 0.5 * (lo + hi);
                    converged = true;
                    break;
                }
                // 割线候选（仅当落在内部 1/8 保护区间时采用，防贴边退化）。
                double candidate = root;
                if (std::abs(f_hi - f_lo) > 1e-14) {
                    const double secant = lo + width * (-f_lo) / (f_hi - f_lo);
                    const double margin = width * 0.125;
                    if (secant > lo + margin && secant < hi - margin) {
                        candidate = secant;
                    }
                } else {
                    candidate = 0.5 * (lo + hi);
                }
                if (!(candidate > lo && candidate < hi)) {
                    candidate = 0.5 * (lo + hi);
                }
                auto fm_r = eval_angle_error(provider, candidate, spec.longitude_deg);
                if (!fm_r) {
                    return std::unexpected(fm_r.error());
                }
                const double fm = *fm_r;
                root = candidate;
                if (std::abs(fm) < 1e-9) {
                    converged = true;
                    break;
                }
                if (fm < 0.0) {
                    lo = candidate;
                    f_lo = fm;
                } else {
                    hi = candidate;
                    f_hi = fm;
                }
            }
            const auto residual =
                eval_angle_error(provider, root, spec.longitude_deg);
            if (!residual) {
                return std::unexpected(residual.error());
            }
            if (!converged && std::abs(*residual) > 1e-6) {
                return std::unexpected("root iteration did not converge");
            }
            if (std::abs(*residual) > 1e-6) {
                return std::unexpected("root residual exceeds tolerance");
            }
            return root;
        }
    }
    return std::unexpected("failed to bracket solar term in monotonic window");
}

int ut1_year_at(const EphemerisProvider& provider, double jd_tdb) {
    (void)provider;
    const auto u = tyme::time::ut1_jd_from_tdb(jd_tdb);
    if (!u) {
        return -1;
    }
    const auto c = tyme::time::civil_from_ut1_jd(*u);
    return c ? c->year : -1;
}

}  // namespace

std::string_view solar_term_name(SolarTermKind kind) noexcept {
    return valid_kind(kind) ? kSpecs[static_cast<std::size_t>(kind)].name
                            : std::string_view{};
}

double solar_term_longitude_deg(SolarTermKind kind) noexcept {
    return valid_kind(kind)
               ? kSpecs[static_cast<std::size_t>(kind)].longitude_deg
               : std::numeric_limits<double>::quiet_NaN();
}

bool solar_term_is_jie(SolarTermKind kind) noexcept {
    return valid_kind(kind) && kSpecs[static_cast<std::size_t>(kind)].is_jie;
}

std::optional<EarthlyBranch>
solar_term_jie_month_branch(SolarTermKind kind) noexcept {
    if (!valid_kind(kind) || !kSpecs[static_cast<std::size_t>(kind)].is_jie) {
        return std::nullopt;
    }
    switch (kind) {
        case SolarTermKind::LiChun: return EarthlyBranch::Yin;
        case SolarTermKind::JingZhe: return EarthlyBranch::Mao;
        case SolarTermKind::QingMing: return EarthlyBranch::Chen;
        case SolarTermKind::LiXia: return EarthlyBranch::Si;
        case SolarTermKind::MangZhong: return EarthlyBranch::Wu;
        case SolarTermKind::XiaoShu: return EarthlyBranch::Wei;
        case SolarTermKind::LiQiu: return EarthlyBranch::Shen;
        case SolarTermKind::BaiLu: return EarthlyBranch::You;
        case SolarTermKind::HanLu: return EarthlyBranch::Xu;
        case SolarTermKind::LiDong: return EarthlyBranch::Hai;
        case SolarTermKind::DaXue: return EarthlyBranch::Zi;
        case SolarTermKind::XiaoHan: return EarthlyBranch::Chou;
        default: return std::nullopt;
    }
}

std::expected<SolarTermMoment, std::string>
solar_term_moment(const EphemerisProvider& provider, int year,
                  SolarTermKind kind) {
    const auto fail = [&](const std::string& detail) {
        return std::unexpected("solar term: " + detail);
    };
    if (!valid_kind(kind)) {
        return fail("invalid SolarTermKind");
    }
    if (year < kSolarTermMinYear || year > kSolarTermMaxYear) {
        return fail("year must be in [1583, 3000]");
    }
    const auto jd = solve_solar_term_jd(provider, year, kind);
    if (!jd) {
        return fail(std::string(solar_term_name(kind)) + ": " + jd.error());
    }
    const int y_at = ut1_year_at(provider, *jd);
    if (y_at != year) {
        return fail(std::string(solar_term_name(kind)) +
                    ": root does not fall in the requested Gregorian year");
    }
    SolarTermMoment m;
    m.kind = kind;
    m.target_longitude_deg = kSpecs[static_cast<std::size_t>(kind)].longitude_deg;
    m.jd_tdb = *jd;
    return m;
}

std::expected<std::array<SolarTermMoment, kSolarTermCount>, std::string>
year_solar_terms(const EphemerisProvider& provider, int year) {
    if (year < kSolarTermMinYear || year > kSolarTermMaxYear) {
        return std::unexpected("solar term: year must be in [1583, 3000]");
    }
    std::array<SolarTermMoment, kSolarTermCount> out{};
    for (std::size_t i = 0; i < kSolarTermCount; ++i) {
        const auto m = solar_term_moment(
            provider, year, static_cast<SolarTermKind>(i));
        if (!m) {
            return std::unexpected(m.error());
        }
        out[i] = *m;
        if (i > 0) {
            const double gap = out[i].jd_tdb - out[i - 1].jd_tdb;
            if (gap < 13.5 || gap > 16.5) {
                return std::unexpected("solar term: adjacent solar term gap out of range");
            }
        }
    }
    return out;
}

std::expected<SolarTermInterval, std::string>
solar_term_interval_at(const EphemerisProvider& provider, double jd_tdb) {
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected("solar term: jd_tdb must be finite");
    }
    const auto u = tyme::time::ut1_jd_from_tdb(jd_tdb);
    if (!u) {
        return std::unexpected("solar term: " + u.error());
    }
    const auto civil = tyme::time::civil_from_ut1_jd(*u);
    if (!civil) {
        return std::unexpected("solar term: " + civil.error());
    }
    const int year = civil->year;
    if (year < kSolarTermMinYear || year > kSolarTermMaxYear) {
        return std::unexpected("solar term: year must be in [1583, 3000]");
    }
    const auto terms = year_solar_terms(provider, year);
    if (!terms) {
        return std::unexpected(terms.error());
    }
    std::vector<SolarTermMoment> pool(terms->begin(), terms->end());
    const bool before_first = jd_tdb < pool.front().jd_tdb;
    const bool after_last = jd_tdb >= pool.back().jd_tdb;
    if (before_first) {
        const auto prev_xue = solar_term_moment(
            provider, year - 1, SolarTermKind::DaXue);
        const auto prev_zhi = solar_term_moment(
            provider, year - 1, SolarTermKind::DongZhi);
        if (!prev_xue || !prev_zhi) {
            return std::unexpected(!prev_xue ? prev_xue.error() : prev_zhi.error());
        }
        pool.insert(pool.begin(), {*prev_xue, *prev_zhi});
    } else if (after_last) {
        const auto next_han = solar_term_moment(
            provider, year + 1, SolarTermKind::XiaoHan);
        if (!next_han) {
            return std::unexpected(next_han.error());
        }
        pool.push_back(*next_han);
    }

    // 左闭右开：upper_bound 找第一个 jd > jd_tdb 的位置。
    auto it = std::upper_bound(
        pool.begin(), pool.end(), jd_tdb,
        [](double value, const SolarTermMoment& m) { return value < m.jd_tdb; });
    if (it == pool.begin() || it == pool.end()) {
        return std::unexpected("solar term: failed to bracket instant in interval");
    }
    const SolarTermMoment prev_term = *(it - 1);
    const SolarTermMoment next_term = *it;

    SolarTermMoment prev_jie{};
    bool have_prev_jie = false;
    for (auto p = it; p != pool.begin();) {
        --p;
        if (solar_term_is_jie(p->kind)) {
            prev_jie = *p;
            have_prev_jie = true;
            break;
        }
    }
    SolarTermMoment next_jie{};
    bool have_next_jie = false;
    for (auto p = it; p != pool.end(); ++p) {
        if (solar_term_is_jie(p->kind)) {
            next_jie = *p;
            have_next_jie = true;
            break;
        }
    }
    if (!have_prev_jie || !have_next_jie) {
        return std::unexpected("solar term: jie terms missing in local pool");
    }
    const auto mb = solar_term_jie_month_branch(prev_jie.kind);
    if (!mb) {
        return std::unexpected("solar term: invalid jie month branch");
    }
    SolarTermInterval out;
    out.jd_tdb = jd_tdb;
    out.previous_term = prev_term;
    out.next_term = next_term;
    out.previous_jie = prev_jie;
    out.next_jie = next_jie;
    out.jie_month_branch = *mb;
    out.days_since_previous_jie = jd_tdb - prev_jie.jd_tdb;
    out.days_to_next_jie = next_jie.jd_tdb - jd_tdb;
    return out;
}

}  // namespace qizheng
