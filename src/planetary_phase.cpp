#include "qizheng/planetary_phase.hpp"

#include <algorithm>
#include <cmath>

#include "qizheng/astro.hpp"
#include "qizheng/western.hpp"

namespace qizheng {
namespace {

constexpr double kPi = 3.14159265358979323846264338327950288;
constexpr double kDegToRad = kPi / 180.0;
constexpr double kRadToDeg = 180.0 / kPi;
constexpr double kKmPerAu = 149597870.7;

double normalize360(double deg) noexcept {
    double r = std::fmod(deg, 360.0);
    if (r < 0.0) r += 360.0;
    if (r >= 360.0) r = 0.0;
    return r;
}

bool is_phase_supported_body(Body body) noexcept {
    return body != Body::Sun &&
           std::find(western::kBodyOrder.begin(), western::kBodyOrder.end(), body) !=
               western::kBodyOrder.end();
}

struct PhasePoint {
    double lon = 0.0;
    double lat = 0.0;
    double dist_km = 0.0;
};

std::expected<PhasePoint, std::string>
phase_point_at(const EphemerisProvider& provider, Body body, double jd_tdb) {
    const auto pos = provider.apparent_geocentric_ecliptic(body, jd_tdb);
    if (!pos) {
        return std::unexpected(std::string("provider position failed: ") + pos.error());
    }
    if (!std::isfinite(pos->longitude_deg) || !std::isfinite(pos->latitude_deg) ||
        !std::isfinite(pos->distance_km) || pos->distance_km <= 0.0) {
        return std::unexpected("provider returned invalid position or distance");
    }
    return PhasePoint{normalize360(pos->longitude_deg), pos->latitude_deg, pos->distance_km};
}

double spherical_sep_deg(double lon1, double lat1, double lon2, double lat2) noexcept {
    const double b1 = lat1 * kDegToRad, b2 = lat2 * kDegToRad;
    const double dl = (lon1 - lon2) * kDegToRad;
    const double c = std::sin(b1) * std::sin(b2) +
                     std::cos(b1) * std::cos(b2) * std::cos(dl);
    return std::acos(std::clamp(c, -1.0, 1.0)) * kRadToDeg;
}

}  // namespace

std::optional<double> planetary_equatorial_radius_km(Body body) noexcept {
    switch (body) {
        case Body::Sun: return 695700.0;
        case Body::Moon: return 1737.4;
        case Body::Mercury: return 2439.7;
        case Body::Venus: return 6051.8;
        case Body::Mars: return 3389.5;
        case Body::Jupiter: return 71492.0;
        case Body::Saturn: return 60268.0;
        case Body::Uranus: return 25559.0;
        case Body::Neptune: return 24764.0;
        case Body::Pluto: return 1188.3;
        default: return std::nullopt;
    }
}

std::optional<double>
planetary_apparent_diameter_arcsec(Body body, double distance_km) noexcept {
    const auto radius = planetary_equatorial_radius_km(body);
    if (!radius || !std::isfinite(distance_km) || distance_km <= *radius) {
        return std::nullopt;
    }
    const double arcsec = 2.0 * std::asin(*radius / distance_km) * kRadToDeg * 3600.0;
    if (!std::isfinite(arcsec)) return std::nullopt;
    return arcsec;
}

std::expected<PlanetaryPhaseState, std::string>
planetary_phase_at(const EphemerisProvider& provider, Body body, double jd_tdb) {
    if (!is_phase_supported_body(body)) {
        return std::unexpected("planetary phase: body 须为十曜中除太阳外的九颗星体之一");
    }
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected("planetary phase: jd_tdb 须为有限值");
    }
    const auto p = phase_point_at(provider, body, jd_tdb);
    if (!p) return std::unexpected("planetary phase: " + p.error());
    const auto s = phase_point_at(provider, Body::Sun, jd_tdb);
    if (!s) return std::unexpected("planetary phase: 太阳位置无效: " + s.error());

    const double sep_deg = spherical_sep_deg(p->lon, p->lat, s->lon, s->lat);
    const double sep_rad = sep_deg * kDegToRad;
    const double delta_km = p->dist_km;
    const double sun_km = s->dist_km;
    // r^2 = Δ² + R² − 2ΔR cos(sep)，用 (Δ−R)² + 2ΔR(1−cos) 保持近零角数值稳定
    const double r_sq = (delta_km - sun_km) * (delta_km - sun_km) +
                        2.0 * delta_km * sun_km * (1.0 - std::cos(sep_rad));
    const double r_km = std::sqrt(std::max(0.0, r_sq));
    double cos_i = 0.0;
    if (r_km > 0.0) {
        cos_i = (r_km * r_km + delta_km * delta_km - sun_km * sun_km) /
                (2.0 * r_km * delta_km);
    } else {
        // 极端退化（行星与太阳完全同位置，距离相等）：按满照亮处理，实践中不会发生
        cos_i = 1.0;
    }
    cos_i = std::clamp(cos_i, -1.0, 1.0);
    const double i_deg = std::acos(cos_i) * kRadToDeg;
    const double diameter = planetary_apparent_diameter_arcsec(body, delta_km).value_or(0.0);

    return PlanetaryPhaseState{
        body,
        jd_tdb,
        std::remainder(p->lon - s->lon, 360.0),
        sep_deg,
        i_deg,
        std::clamp(0.5 * (1.0 + std::cos(i_deg * kDegToRad)), 0.0, 1.0),
        diameter,
        delta_km / kKmPerAu,
        sun_km / kKmPerAu,
        r_km / kKmPerAu};
}

std::string_view greatest_elongation_kind_name(GreatestElongationKind kind) noexcept {
    switch (kind) {
        case GreatestElongationKind::Eastern: return "东大距";
        case GreatestElongationKind::Western: return "西大距";
    }
    return {};
}

std::expected<std::vector<GreatestElongationEvent>, std::string>
find_greatest_elongation_events(const EphemerisProvider& provider, Body body,
                                double start_jd_tdb, double end_jd_tdb,
                                const GreatestElongationOptions& options) {
    if (body != Body::Mercury && body != Body::Venus) {
        return std::unexpected("greatest elongation search: 大距仅适用于内行星水星或金星");
    }
    if (!std::isfinite(start_jd_tdb) || !std::isfinite(end_jd_tdb) ||
        end_jd_tdb <= start_jd_tdb || end_jd_tdb - start_jd_tdb > 3660.0) {
        return std::unexpected("greatest elongation search: 起止时刻须有限、严格递增且窗口长度不超过 3660 天");
    }
    if (!std::isfinite(options.step_days) || options.step_days <= 0.0 ||
        options.step_days > 1.0) {
        return std::unexpected("greatest elongation search: step_days 须在 (0, 1] 天范围内");
    }
    if (options.max_events == 0) {
        return std::unexpected("greatest elongation search: max_events 须为正整数");
    }
    if (static_cast<unsigned>(options.measure) > 1u) {
        return std::unexpected("greatest elongation search: measure 枚举非法");
    }
    if (!options.include_east && !options.include_west) {
        return std::unexpected("greatest elongation search: 须至少启用东大距或西大距之一");
    }

    struct Sample {
        double t = 0.0;
        double lon_diff = 0.0;
        double sep = 0.0;
    };
    const double span = end_jd_tdb - start_jd_tdb;
    const std::size_t steps = static_cast<std::size_t>(std::ceil(span / options.step_days));
    std::vector<Sample> samples;
    samples.reserve(steps + 1);
    for (std::size_t i = 0; i <= steps; ++i) {
        const double t = (i == steps) ? end_jd_tdb
                                      : std::min(end_jd_tdb, start_jd_tdb + static_cast<double>(i) * options.step_days);
        const auto pp = phase_point_at(provider, body, t);
        if (!pp) return std::unexpected("greatest elongation search: " + pp.error());
        const auto sp = phase_point_at(provider, Body::Sun, t);
        if (!sp) return std::unexpected("greatest elongation search: " + sp.error());
        samples.push_back(Sample{t, std::remainder(pp->lon - sp->lon, 360.0),
                                 spherical_sep_deg(pp->lon, pp->lat, sp->lon, sp->lat)});
    }

    const bool use_lon = options.measure == ElongationMeasure::LongitudeDifference;
    // 目标最大化函数：东大距最大化 lon_diff(黄经) 或 sep(球面)；西大距最大化 -lon_diff 或 sep
    const auto score_at = [&](double t, bool is_east) -> std::expected<double, std::string> {
        const auto pp = phase_point_at(provider, body, t);
        if (!pp) return std::unexpected(pp.error());
        const auto sp = phase_point_at(provider, Body::Sun, t);
        if (!sp) return std::unexpected(sp.error());
        const double ld = std::remainder(pp->lon - sp->lon, 360.0);
        if (use_lon) {
            return is_east ? ld : -ld;
        }
        return spherical_sep_deg(pp->lon, pp->lat, sp->lon, sp->lat);
    };

    std::vector<GreatestElongationEvent> events;
    for (bool is_east : {true, false}) {
        if (is_east && !options.include_east) continue;
        if (!is_east && !options.include_west) continue;
        for (std::size_t k = 1; k + 1 < samples.size(); ++k) {
            const double center_ld = samples[k].lon_diff;
            if (is_east && center_ld <= 0.0) continue;
            if (!is_east && center_ld >= 0.0) continue;

            const auto value_of = [&](const Sample& sm) {
                if (use_lon) return is_east ? sm.lon_diff : -sm.lon_diff;
                return sm.sep;
            };
            const double vl = value_of(samples[k - 1]);
            const double vc = value_of(samples[k]);
            const double vr = value_of(samples[k + 1]);
            if (!(vc >= vl && vc >= vr && (vc > vl || vc > vr))) continue;

            // 在已确认局部峰的粗采样单峰区间 [t_{k-1}, t_{k+1}] 上做中心差分导数二分。
            // 相比纯函数值黄金分割（受 f 的 ulp 限制收敛精度为 sqrt(ε) ≈ 1e-7 天），
            // 对称差分在真极值点处严格为 0，二分直接收敛到 f 斜率极限精度（< 1e-11 天）。
            double da = samples[k - 1].t, db = samples[k + 1].t;
            constexpr double h_diff = 1e-3;  // 中心差分步长 0.001 天（86.4 秒）
            const auto deriv = [&](double t, double& out) -> bool {
                const auto fp = score_at(t + h_diff, is_east);
                const auto fm = score_at(t - h_diff, is_east);
                if (!fp || !fm) return false;
                out = (*fp - *fm) / (2.0 * h_diff);
                return true;
            };
            double ga_val = 0.0, gb_val = 0.0;
            if (!deriv(da, ga_val) || !deriv(db, gb_val)) {
                return std::unexpected("greatest elongation search: derivative evaluation failed");
            }
            if (!(ga_val >= 0.0 && gb_val <= 0.0)) {
                continue;  // 非真正单峰内区间（如跨半平面过零或病态 provider）则不报告
            }
            for (int it = 0; it < 50; ++it) {
                const double mid = 0.5 * (da + db);
                double gm = 0.0;
                if (!deriv(mid, gm)) {
                    return std::unexpected("greatest elongation search: derivative bisection failed");
                }
                if (gm >= 0.0) da = mid;
                else db = mid;
            }
            const double t_best = 0.5 * (da + db);

            bool duplicate = false;
            for (const auto& existing : events) {
                if (std::abs(existing.jd_tdb - t_best) <= 1e-4) {
                    duplicate = true;
                    break;
                }
            }
            if (duplicate) continue;

            const auto st = planetary_phase_at(provider, body, t_best);
            if (!st) return std::unexpected("greatest elongation search: " + st.error());
            if ((is_east && st->longitude_elongation_deg <= 0.0) ||
                (!is_east && st->longitude_elongation_deg >= 0.0)) {
                continue;  // 黄金分割收敛在邻域内非目标半平面的极端边界退化点则跳过
            }
            events.push_back(GreatestElongationEvent{
                body, is_east ? GreatestElongationKind::Eastern : GreatestElongationKind::Western,
                options.measure, t_best,
                st->longitude_elongation_deg, st->angular_separation_deg,
                st->phase_angle_deg, st->illuminated_fraction,
                st->apparent_diameter_arcsec, st->distance_au});
            if (events.size() > options.max_events) {
                return std::unexpected("greatest elongation search: 事件数量超过 max_events");
            }
        }
    }

    std::sort(events.begin(), events.end(),
              [](const GreatestElongationEvent& a, const GreatestElongationEvent& b) {
                  return a.jd_tdb < b.jd_tdb;
              });
    return events;
}

}  // namespace qizheng
