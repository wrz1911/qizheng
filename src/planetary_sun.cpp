#include "qizheng/planetary_sun.hpp"

#include <algorithm>
#include <cmath>

#include "qizheng/astro.hpp"
#include "qizheng/sidereal.hpp"
#include "qizheng/western.hpp"
#include "tyme/time/time.h"

namespace qizheng {
namespace {

constexpr double kPi = 3.14159265358979323846264338327950288;
constexpr double kRadToDeg = 180.0 / kPi;
constexpr double kDegToRad = kPi / 180.0;
constexpr double kKmPerAu = 149597870.7;

double normalize360(double deg) noexcept {
    double r = std::fmod(deg, 360.0);
    if (r < 0.0) r += 360.0;
    if (r >= 360.0) r = 0.0;
    return r;
}

bool is_supported_body(Body body) noexcept {
    return body != Body::Sun &&
           std::find(western::kBodyOrder.begin(), western::kBodyOrder.end(), body) !=
               western::kBodyOrder.end();
}

bool is_inner_planet(Body body) noexcept {
    return body == Body::Mercury || body == Body::Venus;
}

struct RawCoords {
    double lon = 0.0;
    double lat = 0.0;
    double ra = 0.0;
    double dec = 0.0;
    double distance_km = 0.0;
};

std::expected<RawCoords, std::string>
raw_coords_at(const EphemerisProvider& provider, Body body, double jd_tdb,
              bool need_ra) {
    const auto pos = provider.apparent_geocentric_ecliptic(body, jd_tdb);
    if (!pos) {
        return std::unexpected("provider position failed for body: " +
                               pos.error());
    }
    if (!std::isfinite(pos->longitude_deg) ||
        !std::isfinite(pos->latitude_deg) ||
        !std::isfinite(pos->distance_km)) {
        return std::unexpected("provider returned non-finite position");
    }
    RawCoords out;
    out.lon = normalize360(pos->longitude_deg);
    out.lat = pos->latitude_deg;
    out.distance_km = pos->distance_km;
    if (need_ra) {
        const auto tt = tyme::time::tt_jd_from_tdb(jd_tdb);
        const auto ut1 = tyme::time::ut1_jd_from_tdb(jd_tdb);
        if (!tt || !ut1) {
            return std::unexpected("TT/UT1 conversion failed");
        }
        const auto orientation = earth_orientation(*ut1, *tt);
        if (!orientation || !std::isfinite(orientation->true_obliquity_deg)) {
            return std::unexpected("earth orientation failed");
        }
        const double eps = orientation->true_obliquity_deg * kDegToRad;
        const double lam = out.lon * kDegToRad;
        const double beta = out.lat * kDegToRad;
        const double ra_rad = std::atan2(std::sin(lam) * std::cos(eps) -
                                             std::tan(beta) * std::sin(eps),
                                         std::cos(lam));
        out.ra = normalize360(ra_rad * kRadToDeg);
        const double dec_sin = std::sin(beta) * std::cos(eps) +
                               std::cos(beta) * std::sin(eps) * std::sin(lam);
        out.dec = std::asin(std::clamp(dec_sin, -1.0, 1.0)) * kRadToDeg;
    } else {
        out.ra = 0.0;
        out.dec = 0.0;
    }
    return out;
}

double diff_for_frame(const RawCoords& p, const RawCoords& s,
                      SunElongationFrame frame) noexcept {
    return frame == SunElongationFrame::EclipticLongitude ? (p.lon - s.lon)
                                                          : (p.ra - s.ra);
}

double spherical_separation_deg(const RawCoords& p,
                                const RawCoords& s) noexcept {
    const double b1 = p.lat * kDegToRad;
    const double b2 = s.lat * kDegToRad;
    const double dl = (p.lon - s.lon) * kDegToRad;
    const double c = std::sin(b1) * std::sin(b2) +
                     std::cos(b1) * std::cos(b2) * std::cos(dl);
    return std::acos(std::clamp(c, -1.0, 1.0)) * kRadToDeg;
}

}  // namespace

std::string_view
sun_elongation_event_kind_name(SunElongationEventKind kind) noexcept {
    switch (kind) {
        case SunElongationEventKind::SuperiorConjunction: return "上合";
        case SunElongationEventKind::InferiorConjunction: return "下合";
        case SunElongationEventKind::Conjunction: return "合日";
        case SunElongationEventKind::Opposition: return "冲日";
    }
    return {};
}

std::string sun_elongation_event_label(Body body,
                                       SunElongationEventKind kind) {
    if (body == Body::Mercury || body == Body::Venus) {
        if (kind == SunElongationEventKind::SuperiorConjunction) return "上合";
        if (kind == SunElongationEventKind::InferiorConjunction) return "下合";
        return "";
    }
    if (body == Body::Moon) {
        if (kind == SunElongationEventKind::Conjunction) return "朔(日月合)";
        if (kind == SunElongationEventKind::Opposition) return "望(日月冲)";
        return "";
    }
    if (kind == SunElongationEventKind::Conjunction) return "合日";
    if (kind == SunElongationEventKind::Opposition) return "冲日";
    return "";
}

std::expected<std::vector<SunElongationEvent>, std::string>
find_sun_elongation_events(const EphemerisProvider& provider, Body body,
                           double start_jd_tdb, double end_jd_tdb,
                           const SunElongationOptions& options) {
    if (!is_supported_body(body)) {
        return std::unexpected("sun elongation search: body 须为十曜中除太阳外的九颗星体之一");
    }
    if (!std::isfinite(start_jd_tdb) || !std::isfinite(end_jd_tdb) ||
        end_jd_tdb <= start_jd_tdb || end_jd_tdb - start_jd_tdb > 3660.0) {
        return std::unexpected("sun elongation search: 起止时刻须有限、严格递增且窗口长度不超过 3660 天");
    }
    if (!std::isfinite(options.step_days) || options.step_days <= 0.0 ||
        options.step_days > 1.0) {
        return std::unexpected("sun elongation search: step_days 须在 (0, 1] 天范围内");
    }
    if (options.max_events == 0) {
        return std::unexpected("sun elongation search: max_events 须为正整数");
    }
    if (static_cast<unsigned>(options.frame) > 1u) {
        return std::unexpected("sun elongation search: frame 枚举非法");
    }
    if (!options.include_conjunctions && !options.include_oppositions) {
        return std::unexpected("sun elongation search: 须至少启用合类或冲类事件之一");
    }
    const bool need_ra = options.frame == SunElongationFrame::RightAscension;
    const auto diff_at =
        [&](double jd_tdb) -> std::expected<double, std::string> {
        const auto p = raw_coords_at(provider, body, jd_tdb, need_ra);
        if (!p) return std::unexpected(p.error());
        const auto s = raw_coords_at(provider, Body::Sun, jd_tdb, need_ra);
        if (!s) return std::unexpected(s.error());
        return diff_for_frame(*p, *s, options.frame);
    };

    struct GridPoint {
        double jd = 0.0;
        double unwrapped = 0.0;
        double raw_diff = 0.0;
    };
    std::vector<GridPoint> grid;
    const double span = end_jd_tdb - start_jd_tdb;
    const std::size_t steps = static_cast<std::size_t>(std::ceil(span / options.step_days));
    grid.reserve(steps + 1);
    {
        const auto d0 = diff_at(start_jd_tdb);
        if (!d0) return std::unexpected("sun elongation search: " + d0.error());
        grid.push_back(GridPoint{start_jd_tdb, *d0, *d0});
    }
    for (std::size_t i = 1; i <= steps; ++i) {
        const double tj = (i == steps) ? end_jd_tdb
                                       : std::min(end_jd_tdb, start_jd_tdb + i * options.step_days);
        const auto d = diff_at(tj);
        if (!d) return std::unexpected("sun elongation search: " + d.error());
        const double prev = grid.back().unwrapped;
        const double prev_raw = grid.back().raw_diff;
        const double step_delta = std::remainder(*d - prev_raw, 360.0);
        // 防御单步跨越 180°（step_days<=1 时相对角速度远低于此，仅作病态 provider 保护）。
        if (std::abs(step_delta) >= 180.0) {
            return std::unexpected("sun elongation search: 单步相对坐标变化过大，请减小 step_days");
        }
        grid.push_back(GridPoint{tj, prev + step_delta, *d});
    }

    struct TargetSpec {
        int mod_deg;  ///< 0 = 合类目标，180 = 冲类目标
    };
    std::vector<TargetSpec> target_specs;
    if (options.include_conjunctions) target_specs.push_back(TargetSpec{0});
    if (options.include_oppositions && !is_inner_planet(body)) {
        target_specs.push_back(TargetSpec{180});
    }

    std::vector<SunElongationEvent> events;
    for (std::size_t seg = 1; seg < grid.size(); ++seg) {
        const double t0 = grid[seg - 1].jd;
        const double t1 = grid[seg].jd;
        const double u0 = grid[seg - 1].unwrapped;
        const double u1 = grid[seg].unwrapped;
        const double raw0 = grid[seg - 1].raw_diff;
        const double lo = std::min(u0, u1);
        const double hi = std::max(u0, u1);
        for (const TargetSpec& ts : target_specs) {
            // 找出 [lo, hi] 内满足 target = ts.mod_deg + 360*k 的所有整数 k。
            const long long k_min = static_cast<long long>(std::ceil((lo - ts.mod_deg) / 360.0 - 1e-13));
            const long long k_max = static_cast<long long>(std::floor((hi - ts.mod_deg) / 360.0 + 1e-13));
            for (long long k = k_min; k <= k_max; ++k) {
                const double target = static_cast<double>(ts.mod_deg) + 360.0 * static_cast<double>(k);
                const auto F = [&](double tj) -> std::expected<double, std::string> {
                    const auto d = diff_at(tj);
                    if (!d) return std::unexpected(d.error());
                    const double u = u0 + std::remainder(*d - raw0, 360.0);
                    return u - target;
                };
                const auto fa_res = F(t0);
                const auto fb_res = F(t1);
                if (!fa_res || !fb_res) {
                    return std::unexpected("sun elongation search: root bracket evaluation failed");
                }
                double fa = *fa_res;
                double fb = *fb_res;
                double a = t0, b = t1;
                double root = 0.0;
                bool found = false;
                if (std::abs(fa) <= 1e-12) {
                    root = t0;
                    found = true;
                } else if (std::abs(fb) <= 1e-12) {
                    root = t1;
                    found = true;
                } else if (fa * fb < 0.0) {
                    for (int it = 0; it < 60; ++it) {
                        const double mid = 0.5 * (a + b);
                        const auto fm_res = F(mid);
                        if (!fm_res) {
                            return std::unexpected("sun elongation search: bisection failed");
                        }
                        const double fm = *fm_res;
                        if (fa * fm <= 0.0) {
                            b = mid;
                            fb = fm;
                        } else {
                            a = mid;
                            fa = fm;
                        }
                    }
                    (void)fb;
                    root = 0.5 * (a + b);
                    found = true;
                }
                if (!found) continue;

                // 去重（相邻区间共享端点或同刻多目标）
                bool duplicate = false;
                for (const auto& existing : events) {
                    if (std::abs(existing.jd_tdb - root) <= 1e-5) {
                        duplicate = true;
                        break;
                    }
                }
                if (duplicate) continue;

                const auto pr = raw_coords_at(provider, body, root, true);
                if (!pr) return std::unexpected("sun elongation search: " + pr.error());
                const auto sr = raw_coords_at(provider, Body::Sun, root, true);
                if (!sr) return std::unexpected("sun elongation search: " + sr.error());

                constexpr double h = 1e-3;  // 中心差分步长 0.001 天
                const auto pl_plus = raw_coords_at(provider, body, root + h, false);
                const auto pl_minus = raw_coords_at(provider, body, root - h, false);
                const auto sl_plus = raw_coords_at(provider, Body::Sun, root + h, false);
                const auto sl_minus = raw_coords_at(provider, Body::Sun, root - h, false);
                if (!pl_plus || !pl_minus || !sl_plus || !sl_minus) {
                    return std::unexpected("sun elongation search: derivative position evaluation failed");
                }
                const double omega_lon = std::remainder((pl_plus->lon - sl_plus->lon) -
                                                            (pl_minus->lon - sl_minus->lon), 360.0) /
                                         (2.0 * h);

                double omega_frame = 0.0;
                if (need_ra) {
                    const auto pp_p = raw_coords_at(provider, body, root + h, true);
                    const auto pp_m = raw_coords_at(provider, body, root - h, true);
                    const auto sp_p = raw_coords_at(provider, Body::Sun, root + h, true);
                    const auto sp_m = raw_coords_at(provider, Body::Sun, root - h, true);
                    if (!pp_p || !pp_m || !sp_p || !sp_m) {
                        return std::unexpected("sun elongation search: RA derivative evaluation failed");
                    }
                    omega_frame = std::remainder((pp_p->ra - sp_p->ra) - (pp_m->ra - sp_m->ra), 360.0) / (2.0 * h);
                } else {
                    omega_frame = omega_lon;
                }

                SunElongationEventKind kind = SunElongationEventKind::Conjunction;
                if (ts.mod_deg == 0) {
                    if (body == Body::Moon) {
                        kind = SunElongationEventKind::Conjunction;
                    } else if (is_inner_planet(body)) {
                        kind = omega_lon >= 0.0 ? SunElongationEventKind::SuperiorConjunction
                                                : SunElongationEventKind::InferiorConjunction;
                    } else {
                        kind = SunElongationEventKind::Conjunction;
                    }
                } else {
                    kind = SunElongationEventKind::Opposition;
                }

                events.push_back(SunElongationEvent{
                    body, kind, options.frame, root,
                    pr->lon, sr->lon, pr->ra, sr->ra,
                    spherical_separation_deg(*pr, *sr),
                    omega_frame,
                    pr->distance_km / kKmPerAu});
                if (events.size() > options.max_events) {
                    return std::unexpected("sun elongation search: 事件数量超过 max_events");
                }
            }
        }
    }

    std::sort(events.begin(), events.end(),
              [](const SunElongationEvent& a, const SunElongationEvent& b) {
                  return a.jd_tdb < b.jd_tdb;
              });
    return events;
}

}  // namespace qizheng
