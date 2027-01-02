// qizheng IANA TZif 时区公共 API 适配层。
//
// 解析与换算位于 tyme4cpp 1.5.0 的 tyme::time（tyme/time/tzif.h）。本文件
// 只做 qizheng 公共类型与 tyme::time 的转换，不内置时区数据。

#include "qizheng/iana_time.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>

#include "tyme/time/time.h"
#include "tyme/time/tzif.h"

namespace qizheng {

struct IanaTimeZone::Impl {
    tyme::time::TzifZone zone;
};

namespace {

[[nodiscard]] tyme::time::CivilDateTime to_tyme(
    const CivilDateTime& value) noexcept {
    return tyme::time::CivilDateTime{
        value.year, value.month, value.day,
        value.hour,   value.minute, value.second,
    };
}

[[nodiscard]] CivilDateTime from_tyme(
    const tyme::time::CivilDateTime& value) noexcept {
    return CivilDateTime{
        value.year, value.month, value.day,
        value.hour, value.minute, value.second,
    };
}

// 直接调用 qizheng_core 已链接的 tyme::time（而非 qizheng_ephemeris 的
// qizheng/time.hpp 包装），保证仅链接 Qizheng::Core 时静态自包含。
[[nodiscard]] std::expected<double, std::string>
core_ut1_jd_from_civil(const CivilDateTime& c,
                       tyme::time::CivilTimeBasis basis) {
    return tyme::time::ut1_jd_from_civil(to_tyme(c), basis);
}

[[nodiscard]] std::expected<double, std::string>
core_tt_jd_from_civil_utc(const CivilDateTime& c) {
    return tyme::time::tt_jd_from_civil(
        to_tyme(c), tyme::time::CivilTimeBasis::Utc);
}

[[nodiscard]] std::expected<double, std::string>
core_tdb_jd_from_civil_utc(const CivilDateTime& c) {
    return tyme::time::tdb_jd_from_civil(
        to_tyme(c), tyme::time::CivilTimeBasis::Utc);
}

[[nodiscard]] std::expected<double, std::string>
core_tt_jd_from_ut1(double jd) {
    return tyme::time::tt_jd_from_ut1(jd);
}

[[nodiscard]] std::expected<double, std::string>
core_tdb_jd_from_ut1(double jd) {
    return tyme::time::tdb_jd_from_ut1(jd);
}

[[nodiscard]] std::expected<double, std::string>
core_ut1_jd_from_tdb(double jd) {
    return tyme::time::ut1_jd_from_tdb(jd);
}

[[nodiscard]] std::expected<double, std::string>
core_tt_jd_from_tdb(double jd) {
    return tyme::time::tt_jd_from_tdb(jd);
}

[[nodiscard]] std::expected<CivilDateTime, std::string>
core_civil_from_ut1_jd(double jd) {
    const auto r = tyme::time::civil_from_ut1_jd(jd);
    if (!r) {
        return std::unexpected(r.error());
    }
    return from_tyme(*r);
}

[[nodiscard]] tyme::time::LocalTimeAmbiguity to_tyme(
    LocalTimeAmbiguity value) noexcept {
    return static_cast<tyme::time::LocalTimeAmbiguity>(
        static_cast<std::uint8_t>(value));
}

[[nodiscard]] tyme::time::LocalTimeGap to_tyme(
    LocalTimeGap value) noexcept {
    return static_cast<tyme::time::LocalTimeGap>(
        static_cast<std::uint8_t>(value));
}

[[nodiscard]] tyme::time::LocalTimeOptions to_tyme(
    const LocalTimeOptions& value) noexcept {
    return tyme::time::LocalTimeOptions{
        to_tyme(value.ambiguity),
        to_tyme(value.gap),
    };
}

[[nodiscard]] IanaTimeConversion from_tyme(
    const tyme::time::TzifConversion& value) noexcept {
    return IanaTimeConversion{
        from_tyme(value.local),
        from_tyme(value.utc),
        value.offset_seconds,
        value.daylight_saving,
    };
}

}  // namespace

IanaTimeZone::IanaTimeZone(
    std::shared_ptr<const Impl> impl) noexcept
    : impl_(std::move(impl)) {}

std::expected<IanaTimeZone, std::string>
IanaTimeZone::load(const std::string& path) {
    auto parsed = tyme::time::load_tzif_file(path);
    if (!parsed) {
        return std::unexpected(parsed.error());
    }
    return IanaTimeZone(std::make_shared<const Impl>(
        Impl{std::move(*parsed)}));
}

std::expected<IanaTimeConversion, std::string>
IanaTimeZone::utc_to_local(
    const CivilDateTime& utc) const {
    if (!impl_) {
        return std::unexpected(
            "iana time zone is not loaded");
    }
    const auto result =
        tyme::time::tzif_utc_to_local(
            to_tyme(utc), impl_->zone);
    if (!result) {
        return std::unexpected(result.error());
    }
    return from_tyme(*result);
}

std::expected<IanaTimeConversion, std::string>
IanaTimeZone::local_to_utc(
    const CivilDateTime& local,
    const LocalTimeOptions& options) const {
    if (!impl_) {
        return std::unexpected(
            "iana time zone is not loaded");
    }
    const auto result =
        tyme::time::tzif_local_to_utc(
            to_tyme(local), impl_->zone, to_tyme(options));
    if (!result) {
        return std::unexpected(result.error());
    }
    return from_tyme(*result);
}


namespace {

constexpr std::string_view kNamePrefix = "IANA time zone name";

std::expected<void, std::string> check_path_options(
    const IanaZonePathOptions& options) {
    if (options.search_dirs.empty()) {
        return std::unexpected(std::string(kNamePrefix) +
                               ": search_dirs must not be empty");
    }
    if (options.max_name_length < 1 || options.max_name_length > 1024) {
        return std::unexpected(
            std::string(kNamePrefix) + ": max_name_length must be in [1, 1024]");
    }
    return {};
}

bool is_ascii_alnum(char ch) {
    const unsigned char u = static_cast<unsigned char>(ch);
    return (u >= 'A' && u <= 'Z') || (u >= 'a' && u <= 'z') ||
           (u >= '0' && u <= '9');
}

bool has_tzif_magic(const std::filesystem::path& file) {
    std::ifstream stream(file, std::ios::binary);
    if (!stream) {
        return false;
    }
    char magic[4] = {};
    stream.read(magic, 4);
    return stream.gcount() == 4 && magic[0] == 'T' && magic[1] == 'Z' &&
           magic[2] == 'i' && magic[3] == 'f';
}

bool is_within_base(const std::filesystem::path& canonical_base,
                    const std::filesystem::path& canonical_target) {
    if (canonical_base.empty() || canonical_target.empty()) {
        return false;
    }
    auto base_it = canonical_base.begin();
    auto target_it = canonical_target.begin();
    for (; base_it != canonical_base.end(); ++base_it, ++target_it) {
        if (target_it == canonical_target.end() || *base_it != *target_it) {
            return false;
        }
    }
    return target_it != canonical_target.end();
}

std::optional<std::string> safe_tzif_under_dir(
    const std::filesystem::path& base_dir,
    const std::filesystem::path& candidate_path) {
    std::error_code ec;
    if (!std::filesystem::is_regular_file(candidate_path, ec) || ec) {
        return std::nullopt;
    }
    const auto canonical_base =
        std::filesystem::weakly_canonical(base_dir, ec);
    if (ec || canonical_base.empty()) {
        return std::nullopt;
    }
    const auto canonical_target =
        std::filesystem::weakly_canonical(candidate_path, ec);
    if (ec || !is_within_base(canonical_base, canonical_target)) {
        return std::nullopt;
    }
    if (!has_tzif_magic(canonical_target)) {
        return std::nullopt;
    }
    return canonical_target.string();
}

CivilDateTime shift_civil_exact(const CivilDateTime& source,
                                long long whole_seconds,
                                double frac_seconds) {
    CivilDateTime base = source;
    const double sec_floor = std::floor(base.second);
    long long w = whole_seconds + static_cast<long long>(sec_floor);
    double f_total = (base.second - sec_floor) + frac_seconds;
    const double f_floor = std::floor(f_total);
    w += static_cast<long long>(f_floor);
    const double f = f_total - f_floor;  // [0, 1)
    base.second = 0.0;

    const auto base_jd = core_ut1_jd_from_civil(base, tyme::time::CivilTimeBasis::Ut1);
    if (!base_jd) {
        return source;
    }
    const double target_jd = *base_jd + static_cast<double>(w) / 86400.0;
    const auto initial = core_civil_from_ut1_jd(target_jd);
    if (!initial) {
        return source;
    }
    CivilDateTime cur = *initial;
    cur.second = static_cast<double>(std::llround(cur.second));
    for (int it = 0; it < 4; ++it) {
        const auto cjd = core_ut1_jd_from_civil(cur, tyme::time::CivilTimeBasis::Ut1);
        if (!cjd) {
            break;
        }
        const double err_sec = (target_jd - *cjd) * 86400.0;
        if (std::abs(err_sec) < 1e-7) {
            break;
        }
        const auto next =
            core_civil_from_ut1_jd(*cjd + std::round(err_sec) / 86400.0);
        if (!next) {
            break;
        }
        cur = *next;
        cur.second = static_cast<double>(std::llround(cur.second));
    }
    cur.second += f;
    return cur;
}

bool is_utc_scale_era(const CivilDateTime& c) {
    if (c.year != 1972) {
        return c.year > 1972;
    }
    if (c.month != 1 || c.day != 1) {
        return true;
    }
    return c.hour == 0 && c.minute == 0 && c.second >= 0.0;
}

}  // namespace

std::vector<std::string> default_iana_zone_search_dirs() {
    return {"/usr/share/zoneinfo", "/usr/share/lib/zoneinfo",
            "/etc/zoneinfo"};
}

std::expected<void, std::string> validate_iana_time_zone_name(
    std::string_view name, std::size_t max_name_length) {
    const auto fail = [](std::string_view detail) {
        return std::unexpected(std::string(kNamePrefix) + ": " +
                               std::string(detail));
    };
    if (max_name_length < 1 || max_name_length > 1024) {
        return fail("max_name_length must be in [1, 1024]");
    }
    if (name.empty()) {
        return fail("name must not be empty");
    }
    if (name.size() > max_name_length) {
        return fail("name exceeds max_name_length");
    }
    std::size_t segments = 0;
    std::size_t pos = 0;
    while (pos <= name.size()) {
        const std::size_t slash = name.find('/', pos);
        const std::size_t end =
            slash == std::string_view::npos ? name.size() : slash;
        const std::string_view seg = name.substr(pos, end - pos);
        ++segments;
        if (segments > 8) {
            return fail("name has more than 8 segments");
        }
        if (seg.empty() || seg.size() > 64) {
            return fail("each segment length must be in [1, 64]");
        }
        if (!is_ascii_alnum(seg.front())) {
            return fail(
                "each segment must start with an ASCII letter or digit");
        }
        for (char ch : seg) {
            if (!is_ascii_alnum(ch) && ch != '.' && ch != '_' && ch != '-' &&
                ch != '+') {
                return fail("invalid character in segment");
            }
        }
        if (slash == std::string_view::npos) {
            break;
        }
        pos = slash + 1;
    }
    return {};
}

std::expected<std::string, std::string> resolve_iana_time_zone_path(
    std::string_view name, const IanaZonePathOptions& options) {
    if (const auto checked = check_path_options(options); !checked) {
        return std::unexpected(checked.error());
    }
    if (const auto valid =
            validate_iana_time_zone_name(name, options.max_name_length);
        !valid) {
        return std::unexpected(valid.error());
    }
    const std::filesystem::path rel{std::string(name)};
    for (const auto& dir_text : options.search_dirs) {
        if (dir_text.empty()) {
            continue;
        }
        const std::filesystem::path dir{dir_text};
        std::error_code ec;
        if (!std::filesystem::is_directory(dir, ec) || ec) {
            continue;
        }
        if (auto found = safe_tzif_under_dir(dir, dir / rel)) {
            return *found;
        }
    }
    return std::unexpected("IANA time zone file not found for '" +
                           std::string(name) + "'");
}

std::expected<std::vector<std::string>, std::string>
list_iana_time_zone_names(const IanaZonePathOptions& options) {
    if (const auto checked = check_path_options(options); !checked) {
        return std::unexpected(checked.error());
    }
    std::set<std::string> names;
    bool any_dir = false;
    for (const auto& dir_text : options.search_dirs) {
        if (dir_text.empty()) {
            continue;
        }
        const std::filesystem::path dir{dir_text};
        std::error_code ec;
        if (!std::filesystem::is_directory(dir, ec) || ec) {
            continue;
        }
        any_dir = true;
        std::filesystem::recursive_directory_iterator it(
            dir, std::filesystem::directory_options::skip_permission_denied,
            ec);
        const std::filesystem::recursive_directory_iterator end;
        while (!ec && it != end) {
            const auto entry = *it;
            const std::string filename = entry.path().filename().string();
            std::error_code type_ec;
            if (entry.is_directory(type_ec) && !type_ec) {
                if (it.depth() >= 7 || filename == "posix" ||
                    filename == "right") {
                    it.disable_recursion_pending();
                }
                it.increment(ec);
                continue;
            }
            const auto rel_path = entry.path().lexically_relative(dir);
            {
                const std::string rel = rel_path.generic_string();
                if (rel != "localtime" && rel != "posixrules" &&
                    validate_iana_time_zone_name(rel,
                        options.max_name_length)) {
                    if (safe_tzif_under_dir(dir, entry.path())) {
                        names.insert(rel);
                    }
                }
            }
            it.increment(ec);
            ec.clear();
        }
    }
    if (!any_dir) {
        return std::unexpected(
            "IANA time zone directory not found in search_dirs");
    }
    return std::vector<std::string>(names.begin(), names.end());
}

std::expected<IanaTimeZone, std::string> IanaTimeZone::load_named(
    std::string_view name, const IanaZonePathOptions& options) {
    const auto path = resolve_iana_time_zone_path(name, options);
    if (!path) {
        return std::unexpected(path.error());
    }
    return load(*path);
}

std::string_view iana_julian_basis_name(IanaJulianBasis basis) noexcept {
    switch (basis) {
        case IanaJulianBasis::UtcLeapSeconds:
            return "UTC闰秒";
        case IanaJulianBasis::Ut1Approximation:
            return "UT1近似";
    }
    return "未知";
}

std::expected<IanaAstroTime, std::string> iana_local_to_astro_time(
    const IanaTimeZone& zone, const CivilDateTime& local,
    const LocalTimeOptions& options) {
    const auto fail = [](const std::string& detail) {
        return std::unexpected("IANA time zone astro: " + detail);
    };
    const auto conv = zone.local_to_utc(local, options);
    if (!conv) {
        return fail(conv.error());
    }
    IanaAstroTime out;
    out.local = conv->local;
    out.utc = conv->utc;
    out.offset_seconds = conv->offset_seconds;
    out.daylight_saving = conv->daylight_saving;
    if (conv->utc.year >= 1972) {
        out.julian_basis = IanaJulianBasis::UtcLeapSeconds;
        const auto u = core_ut1_jd_from_civil(conv->utc, tyme::time::CivilTimeBasis::Utc);
        const auto t = core_tt_jd_from_civil_utc(conv->utc);
        const auto d = core_tdb_jd_from_civil_utc(conv->utc);
        if (!u || !t || !d) {
            return fail(!u ? u.error() : (!t ? t.error() : d.error()));
        }
        out.jd_ut1 = *u;
        out.jd_tt = *t;
        out.jd_tdb = *d;
    } else {
        out.julian_basis = IanaJulianBasis::Ut1Approximation;
        const auto u = core_ut1_jd_from_civil(conv->utc, tyme::time::CivilTimeBasis::Ut1);
        if (!u) {
            return fail(u.error());
        }
        const auto t = core_tt_jd_from_ut1(*u);
        const auto d = core_tdb_jd_from_ut1(*u);
        if (!t || !d) {
            return fail(!t ? t.error() : d.error());
        }
        out.jd_ut1 = *u;
        out.jd_tt = *t;
        out.jd_tdb = *d;
    }
    return out;
}

std::expected<IanaAstroTime, std::string> iana_astro_time_from_tdb(
    double jd_tdb, const IanaTimeZone& zone) {
    const auto fail = [](const std::string& detail) {
        return std::unexpected("IANA time zone astro: " + detail);
    };
    if (!std::isfinite(jd_tdb)) {
        return fail("jd_tdb must be finite");
    }
    const auto ut1_jd = core_ut1_jd_from_tdb(jd_tdb);
    const auto tt_jd = core_tt_jd_from_tdb(jd_tdb);
    if (!ut1_jd || !tt_jd) {
        return fail(!ut1_jd ? ut1_jd.error() : tt_jd.error());
    }
    const auto u0_opt = core_civil_from_ut1_jd(*ut1_jd);
    if (!u0_opt) {
        return fail("cannot derive civil date for target instant");
    }
    CivilDateTime u0_int = *u0_opt;
    u0_int.second = std::floor(u0_int.second);
    const auto u0_jd = core_ut1_jd_from_civil(u0_int, tyme::time::CivilTimeBasis::Ut1);
    CivilDateTime u_precise = u0_int;
    if (u0_jd) {
        const double frac = (*ut1_jd - *u0_jd) * 86400.0;
        u_precise = shift_civil_exact(u0_int, 0, frac);
    }

    IanaAstroTime out;
    out.jd_ut1 = *ut1_jd;
    out.jd_tt = *tt_jd;
    out.jd_tdb = jd_tdb;

    if (u_precise.year >= 1972) {
        CivilDateTime guess = u_precise;
        bool converged = false;
        CivilDateTime utc_civil{};
        for (int it = 0; it < 12; ++it) {
            auto cand_tt = core_tt_jd_from_civil_utc(guess);
            if (!cand_tt) {
                if (it == 0) {
                    guess = CivilDateTime{1972, 1, 1, 0, 0, 0.0};
                    continue;
                }
                return fail(cand_tt.error());
            }
            const double err_sec = (*tt_jd - *cand_tt) * 86400.0;
            if (std::abs(err_sec) < 1e-4) {
                converged = true;
                utc_civil = guess;
                break;
            }
            const long long w_part =
                static_cast<long long>(std::floor(err_sec));
            const double f_part =
                err_sec - static_cast<double>(w_part);
            guess = shift_civil_exact(guess, w_part, f_part);
        }
        if (!converged || !is_utc_scale_era(utc_civil)) {
            return fail("UTC leap-second inversion did not converge");
        }
        const auto conv = zone.utc_to_local(utc_civil);
        if (!conv) {
            return fail(conv.error());
        }
        out.julian_basis = IanaJulianBasis::UtcLeapSeconds;
        out.utc = utc_civil;
        out.offset_seconds = conv->offset_seconds;
        out.daylight_saving = conv->daylight_saving;
        out.local = shift_civil_exact(
            utc_civil, conv->offset_seconds, 0.0);
        return out;
    }

    out.julian_basis = IanaJulianBasis::Ut1Approximation;
    const auto conv = zone.utc_to_local(u_precise);
    if (!conv) {
        return fail(conv.error());
    }
    out.utc = u_precise;
    out.offset_seconds = conv->offset_seconds;
    out.daylight_saving = conv->daylight_saving;
    out.local = shift_civil_exact(
        u_precise, conv->offset_seconds, 0.0);
    return out;
}

}  // namespace qizheng
