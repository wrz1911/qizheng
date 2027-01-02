#include "qizheng/four_pillars.hpp"

#include "qizheng/sidereal.hpp"
#include "qizheng/western.hpp"

#include <cmath>
#include <exception>
#include <cmath>
#include <string>

#include "tyme/calendar/extra.h"
#include "tyme/calendar/lunar.h"
#include "tyme/calendar/solar.h"
#include "tyme/core/util.h"
#include "tyme/time/time.h"

namespace qizheng {
namespace {

[[nodiscard]] Pillar to_pillar(const tyme::SixtyCycle& cycle) {
    const int stem = cycle.get_heaven_stem().get_index();
    const int branch = cycle.get_earth_branch().get_index();
    return Pillar{static_cast<HeavenlyStem>(stem),
                  static_cast<EarthlyBranch>(branch)};
}

}  // namespace

std::string pillar_name(const Pillar& pillar) {
    const auto stem = heavenly_stem_name(pillar.stem);
    const auto branch = branch_name(pillar.branch);
    if (stem.empty() || branch.empty()) {
        return {};
    }
    std::string name;
    name.reserve(stem.size() + branch.size());
    name += stem;
    name += branch;
    return name;
}

std::expected<FourPillars, std::string>
four_pillars(const CivilDateTime& local_civil_time,
             FourPillarsOptions options) {
    if (local_civil_time.year < kFourPillarsMinYear ||
        local_civil_time.year > kFourPillarsMaxYear) {
        return std::unexpected(
            "four-pillar civil year is outside the supported range 2..3000");
    }
    if (!std::isfinite(local_civil_time.second) ||
        local_civil_time.second < 0.0 ||
        local_civil_time.second >= 60.0) {
        return std::unexpected(
            "four-pillar seconds must be finite and in [0, 60)");
    }

    try {
        const int second =
            static_cast<int>(std::floor(local_civil_time.second));
        const auto solar = tyme::SolarTime::from_ymd_hms(
            local_civil_time.year, local_civil_time.month,
            local_civil_time.day, local_civil_time.hour,
            local_civil_time.minute, second);
        const auto cycle_hour = solar.get_sixty_cycle_hour();
        tyme::EightChar eight_char = cycle_hour.get_eight_char();
        if (options.late_zi == LateZiRule::SameDay) {
            eight_char = tyme::EightChar(
                cycle_hour.get_year(), cycle_hour.get_month(),
                solar.get_lunar_hour()
                    .get_lunar_day()
                    .get_sixty_cycle(),
                cycle_hour.get_sixty_cycle());
        }
        return FourPillars{
            to_pillar(eight_char.get_year()),
            to_pillar(eight_char.get_month()),
            to_pillar(eight_char.get_day()),
            to_pillar(eight_char.get_hour()),
        };
    } catch (const std::exception& error) {
        return std::unexpected(
            "invalid four-pillar civil time: " +
            std::string(error.what()));
    } catch (...) {
        return std::unexpected("invalid four-pillar civil time");
    }
}

namespace {

constexpr std::string_view kFpBasisPrefix = "four-pillars time basis";

[[nodiscard]] tyme::time::CivilDateTime to_time_civil(
    const CivilDateTime& value) noexcept {
    return tyme::time::CivilDateTime{
        value.year, value.month, value.day,
        value.hour, value.minute, value.second,
    };
}

[[nodiscard]] CivilDateTime from_time_civil(
    const tyme::time::CivilDateTime& value) noexcept {
    return CivilDateTime{
        value.year, value.month, value.day,
        value.hour, value.minute, value.second,
    };
}

std::expected<double, std::string> fp_ut1_jd_from_civil(
    const CivilDateTime& c, tyme::time::CivilTimeBasis basis) {
    return tyme::time::ut1_jd_from_civil(to_time_civil(c), basis);
}

std::expected<double, std::string> fp_tt_jd_from_civil_utc(
    const CivilDateTime& c) {
    return tyme::time::tt_jd_from_civil(
        to_time_civil(c), tyme::time::CivilTimeBasis::Utc);
}

std::expected<double, std::string> fp_ut1_jd_from_tdb(double jd) {
    return tyme::time::ut1_jd_from_tdb(jd);
}

std::expected<double, std::string> fp_tt_jd_from_tdb(double jd) {
    return tyme::time::tt_jd_from_tdb(jd);
}

std::expected<CivilDateTime, std::string> fp_civil_from_ut1_jd(double jd) {
    const auto r = tyme::time::civil_from_ut1_jd(jd);
    if (!r) {
        return std::unexpected(r.error());
    }
    return from_time_civil(*r);
}

CivilDateTime shift_civil_exact_fp(const CivilDateTime& source,
                                   long long whole_seconds,
                                   double frac_seconds) {
    CivilDateTime base = source;
    const double sec_floor = std::floor(base.second);
    long long w = whole_seconds + static_cast<long long>(sec_floor);
    double f_total = (base.second - sec_floor) + frac_seconds;
    const double f_floor = std::floor(f_total);
    w += static_cast<long long>(f_floor);
    const double f = f_total - f_floor;
    base.second = 0.0;

    const auto base_jd =
        fp_ut1_jd_from_civil(base, tyme::time::CivilTimeBasis::Ut1);
    if (!base_jd) {
        return source;
    }
    const double target_jd = *base_jd + static_cast<double>(w) / 86400.0;
    const auto initial = fp_civil_from_ut1_jd(target_jd);
    if (!initial) {
        return source;
    }
    CivilDateTime cur = *initial;
    cur.second = static_cast<double>(std::llround(cur.second));
    for (int it = 0; it < 4; ++it) {
        const auto cjd =
            fp_ut1_jd_from_civil(cur, tyme::time::CivilTimeBasis::Ut1);
        if (!cjd) {
            break;
        }
        const double err_sec = (target_jd - *cjd) * 86400.0;
        if (std::abs(err_sec) < 1e-7) {
            break;
        }
        const auto next =
            fp_civil_from_ut1_jd(*cjd + std::round(err_sec) / 86400.0);
        if (!next) {
            break;
        }
        cur = *next;
        cur.second = static_cast<double>(std::llround(cur.second));
    }
    cur.second += f;
    return cur;
}

CivilDateTime truncate_civil_seconds(const CivilDateTime& c) noexcept {
    CivilDateTime out = c;
    out.second = static_cast<double>(
        static_cast<int>(std::floor(c.second)));
    return out;
}

long long civil_diff_seconds(const CivilDateTime& a,
                             const CivilDateTime& b) {
    // a - b 的整秒差（a/b 均应为整秒）。
    const auto a_jd = fp_ut1_jd_from_civil(
        a, tyme::time::CivilTimeBasis::Ut1);
    const auto b_jd = fp_ut1_jd_from_civil(
        b, tyme::time::CivilTimeBasis::Ut1);
    if (!a_jd || !b_jd) {
        return 0;
    }
    return static_cast<long long>(
        std::llround((*a_jd - *b_jd) * 86400.0));
}

std::expected<double, std::string>
equation_of_time_seconds_at(double jd_ut1, double jd_tt,
                            double longitude_deg) {
    const double t = (jd_tt - 2451545.0) / 36525.0;
    double lon_deg = tyme::util::ShouXingUtil::sa_lon(t, -1) *
                     180.0 / std::numbers::pi;
    lon_deg = std::fmod(lon_deg, 360.0);
    if (lon_deg < 0.0) {
        lon_deg += 360.0;
    }
    const auto eo = earth_orientation(jd_ut1, jd_tt);
    if (!eo) {
        return std::unexpected(eo.error());
    }
    const auto apparent = western::apparent_solar_time(
        lon_deg, 0.0, eo->true_obliquity_deg, eo->gast_deg,
        longitude_deg);
    const auto mean = western::mean_solar_time(jd_ut1, longitude_deg);
    if (!apparent || !mean) {
        return std::unexpected(
            !apparent ? apparent.error() : mean.error());
    }
    const auto eot = western::equation_of_time(mean->hours,
                                               apparent->hours);
    if (!eot) {
        return std::unexpected(eot.error());
    }
    return eot->hours * 3600.0;
}

std::expected<FourPillarsAtEpoch, std::string>
compute_four_pillars_for_epoch(
    double jd_tdb, const IanaTimeZone* zone, FourPillarsTimeBasis basis,
    double longitude_deg, FourPillarsOptions options) {
    const auto fail = [](const std::string& detail) {
        return std::unexpected(std::string(kFpBasisPrefix) + ": " + detail);
    };
    if (!std::isfinite(jd_tdb)) {
        return fail("jd_tdb must be finite");
    }
    if (!std::isfinite(longitude_deg) || longitude_deg < -180.0 ||
        longitude_deg > 180.0) {
        return fail("longitude_deg must be finite and in [-180, 180]");
    }
    switch (basis) {
        case FourPillarsTimeBasis::BeijingStandard:
        case FourPillarsTimeBasis::LocalZoneCivil:
        case FourPillarsTimeBasis::LocalMeanSolar:
        case FourPillarsTimeBasis::ApparentSolar:
            break;
        default:
            return fail("invalid time basis");
    }
    switch (options.late_zi) {
        case LateZiRule::NextDay:
        case LateZiRule::SameDay:
            break;
        default:
            return fail("invalid late_zi rule");
    }
    if (basis == FourPillarsTimeBasis::LocalZoneCivil && zone == nullptr) {
        return fail("LocalZoneCivil requires an IANA time zone handle");
    }

    const auto jd_tt_r = fp_tt_jd_from_tdb(jd_tdb);
    const auto jd_ut1_r = fp_ut1_jd_from_tdb(jd_tdb);
    if (!jd_tt_r || !jd_ut1_r) {
        return fail(!jd_tt_r ? jd_tt_r.error() : jd_ut1_r.error());
    }
    const double jd_tt = *jd_tt_r;
    const double jd_ut1 = *jd_ut1_r;

    // 精确 UT1 民用时（含小数秒）。
    const auto u0_r = fp_civil_from_ut1_jd(jd_ut1);
    if (!u0_r) {
        return fail(u0_r.error());
    }
    CivilDateTime u0_int = truncate_civil_seconds(*u0_r);
    const auto u0_jd_r =
        fp_ut1_jd_from_civil(u0_int, tyme::time::CivilTimeBasis::Ut1);
    CivilDateTime ut1_civil = u0_int;
    if (u0_jd_r) {
        const double frac = (jd_ut1 - *u0_jd_r) * 86400.0;
        ut1_civil = shift_civil_exact_fp(u0_int, 0, frac);
    }

    // 精确 UTC 民用时（>=1972 走闰秒表不动点迭代；此前 UT1 基准）。
    CivilDateTime utc_civil = ut1_civil;
    if (ut1_civil.year >= 1972) {
        CivilDateTime guess = ut1_civil;
        bool converged = false;
        for (int it = 0; it < 12; ++it) {
            auto cand_tt = fp_tt_jd_from_civil_utc(guess);
            if (!cand_tt) {
                if (it == 0) {
                    guess = CivilDateTime{1972, 1, 1, 0, 0, 0.0};
                    continue;
                }
                return fail(cand_tt.error());
            }
            const double err_sec = (jd_tt - *cand_tt) * 86400.0;
            if (std::abs(err_sec) < 1e-4) {
                converged = true;
                utc_civil = guess;
                break;
            }
            const long long w_part =
                static_cast<long long>(std::floor(err_sec));
            const double f_part =
                err_sec - static_cast<double>(w_part);
            guess = shift_civil_exact_fp(guess, w_part, f_part);
        }
        if (!converged ||
            utc_civil.year < 1972 ||
            (utc_civil.year == 1972 && utc_civil.month == 1 &&
             utc_civil.day == 1 && utc_civil.hour == 0 &&
             utc_civil.minute == 0 && utc_civil.second < 0.0)) {
            return fail("UTC inversion out of leap-second range");
        }
    }
    utc_civil = truncate_civil_seconds(utc_civil);

    // 年/月柱：东八区（UTC+8）民用时刻对 tyme 节气表判定，全球同一瞬间换柱。
    const CivilDateTime beijing_full =
        shift_civil_exact_fp(utc_civil, 8 * 3600, 0.0);
    const CivilDateTime beijing_civil =
        truncate_civil_seconds(beijing_full);

    // 日/时柱基准民用标签。
    CivilDateTime pillar_full{};
    bool dst = false;
    double eot_seconds = 0.0;
    if (basis == FourPillarsTimeBasis::BeijingStandard) {
        pillar_full = beijing_full;
    } else if (basis == FourPillarsTimeBasis::LocalZoneCivil) {
        const auto local_r = zone->utc_to_local(utc_civil);
        if (!local_r) {
            return fail(local_r.error());
        }
        pillar_full = local_r->local;
        dst = local_r->daylight_saving;
    } else {
        // 地方平太阳时基准：jd_ut1 + longitude_deg/360 天。
        const double lon_seconds = longitude_deg * 240.0;
        double lon_whole = std::floor(lon_seconds);
        const double lon_frac = lon_seconds - lon_whole;
        CivilDateTime ut1_precise_base = ut1_civil;
        pillar_full = shift_civil_exact_fp(
            ut1_precise_base,
            static_cast<long long>(lon_whole), lon_frac);
        if (basis == FourPillarsTimeBasis::ApparentSolar) {
            const auto eot_r =
                equation_of_time_seconds_at(jd_ut1, jd_tt, longitude_deg);
            if (!eot_r) {
                return fail(eot_r.error());
            }
            eot_seconds = *eot_r;
            pillar_full = shift_civil_exact_fp(pillar_full, 0, eot_seconds);
        }
    }

    const CivilDateTime pillar_civil =
        truncate_civil_seconds(pillar_full);
    if (beijing_civil.year < kFourPillarsMinYear ||
        beijing_civil.year > kFourPillarsMaxYear ||
        pillar_civil.year < kFourPillarsMinYear ||
        pillar_civil.year > kFourPillarsMaxYear) {
        return fail("civil year outside supported range 2..3000");
    }

    try {
        const auto bj_solar = tyme::SolarTime::from_ymd_hms(
            beijing_civil.year, beijing_civil.month, beijing_civil.day,
            beijing_civil.hour, beijing_civil.minute,
            static_cast<int>(beijing_civil.second));
        const auto bj_hour = bj_solar.get_sixty_cycle_hour();

        const auto p_solar = tyme::SolarTime::from_ymd_hms(
            pillar_civil.year, pillar_civil.month, pillar_civil.day,
            pillar_civil.hour, pillar_civil.minute,
            static_cast<int>(pillar_civil.second));
        const auto p_hour = p_solar.get_sixty_cycle_hour();
        const tyme::SixtyCycle p_day =
            options.late_zi == LateZiRule::SameDay
                ? p_solar.get_lunar_hour().get_lunar_day().get_sixty_cycle()
                : p_hour.get_day();

        FourPillarsAtEpoch result;
        result.pillars = FourPillars{
            to_pillar(bj_hour.get_year()),
            to_pillar(bj_hour.get_month()),
            to_pillar(p_day),
            to_pillar(p_hour.get_sixty_cycle())};
        result.basis = basis;
        result.late_zi = options.late_zi;
        result.utc_civil = utc_civil;
        result.beijing_civil = beijing_civil;
        result.pillar_civil = pillar_civil;
        result.offset_seconds_from_utc = static_cast<int>(
            civil_diff_seconds(pillar_civil, utc_civil));
        result.daylight_saving = dst;
        result.equation_of_time_seconds = eot_seconds;
        result.jd_ut1 = jd_ut1;
        result.jd_tt = jd_tt;
        result.jd_tdb = jd_tdb;
        return result;
    } catch (const std::exception& error) {
        return fail(std::string("invalid civil time: ") + error.what());
    } catch (...) {
        return fail("invalid civil time");
    }
}

}  // namespace

std::string_view four_pillars_time_basis_name(FourPillarsTimeBasis basis) noexcept {
    switch (basis) {
        case FourPillarsTimeBasis::BeijingStandard:
            return "北京时间";
        case FourPillarsTimeBasis::LocalZoneCivil:
            return "当地民用时";
        case FourPillarsTimeBasis::LocalMeanSolar:
            return "地方平太阳时";
        case FourPillarsTimeBasis::ApparentSolar:
            return "地方真太阳时";
    }
    return {};
}

std::expected<FourPillarsAtEpoch, std::string>
four_pillars_for_epoch(double jd_tdb, FourPillarsTimeBasis basis,
                       double longitude_deg, FourPillarsOptions options) {
    return compute_four_pillars_for_epoch(
        jd_tdb, nullptr, basis, longitude_deg, options);
}

std::expected<FourPillarsAtEpoch, std::string>
four_pillars_for_epoch_in_zone(
    double jd_tdb, const IanaTimeZone& zone, FourPillarsTimeBasis basis,
    double longitude_deg, FourPillarsOptions options) {
    return compute_four_pillars_for_epoch(
        jd_tdb, &zone, basis, longitude_deg, options);
}

std::expected<ZoneLocalFourPillars, std::string>
four_pillars_from_zone_local(
    const IanaTimeZone& zone, const CivilDateTime& local_civil_time,
    FourPillarsTimeBasis basis, double longitude_deg,
    LocalTimeOptions dst_options, FourPillarsOptions options) {
    const auto astro = iana_local_to_astro_time(zone, local_civil_time, dst_options);
    if (!astro) {
        return std::unexpected("four-pillars zone local: " + astro.error());
    }
    const auto fp = compute_four_pillars_for_epoch(
        astro->jd_tdb, &zone, basis, longitude_deg, options);
    if (!fp) {
        return std::unexpected("four-pillars zone local: " + fp.error());
    }
    ZoneLocalFourPillars out;
    out.four_pillars = *fp;
    out.astro = *astro;
    return out;
}

}  // namespace qizheng
