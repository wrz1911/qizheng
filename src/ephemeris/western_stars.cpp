#include "qizheng/western_stars.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "ephemeris/reduction.hpp"
#include "qizheng/ayanamsa.hpp"
#include "qizheng/sidereal.hpp"
#include "qizheng/time.hpp"
#include "rise_set_core.hpp"
#include "western_aspect_core.hpp"

namespace qizheng::western {
namespace {

constexpr double kPi = std::numbers::pi;
constexpr double kJ2000 = 2451545.0;
constexpr double kDaysPerYear = 365.25;
constexpr double kArcsecToRad = kPi / (180.0 * 3600.0);

constexpr std::array<FixedStarDefinition, kFixedStarCount>
    kFixedStarTable = {{
#include "fixed_stars.inc"
    }};

static_assert(kFixedStarTable.size() == kFixedStarCount);

[[nodiscard]] double
normalize_degrees(double degrees) noexcept {
    double normalized = std::fmod(degrees, 360.0);
    if (normalized < 0.0) {
        normalized += 360.0;
    }
    return normalized;
}

[[nodiscard]] bool valid_latitude(double latitude_deg) noexcept {
    return std::isfinite(latitude_deg) && latitude_deg > -90.0 &&
           latitude_deg < 90.0;
}

[[nodiscard]] Vec3 normalize(const Vec3& value) noexcept {
    const double length = std::sqrt(
        value.x * value.x + value.y * value.y +
        value.z * value.z);
    if (!(length > 0.0)) {
        return Vec3{};
    }
    return Vec3{value.x / length, value.y / length,
                value.z / length};
}

[[nodiscard]] std::expected<
    std::array<double, kChartPointCount>, std::string>
chart_point_longitudes(const Chart& chart) {
    std::array<double, kChartPointCount> result{};
    for (std::size_t index = 0;
         index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* found = nullptr;
        for (const auto& position : chart.bodies) {
            if (position.body == body) {
                found = &position;
                break;
            }
        }
        if (found == nullptr) {
            return std::unexpected(
                "fixed star anchors require all ten "
                "body positions");
        }
        if (!std::isfinite(
                found->ecliptic.longitude_deg)) {
            return std::unexpected(
                "fixed star anchors require finite "
                "body longitudes");
        }
        result[index] =
            found->ecliptic.longitude_deg;
    }
    if (!std::isfinite(chart.angles.ascendant_deg) ||
        !std::isfinite(
            chart.angles.midheaven_deg)) {
        return std::unexpected(
            "fixed star anchors require finite "
            "ascendant and midheaven");
    }
    result[kBodyCount] =
        chart.angles.ascendant_deg;
    result[kBodyCount + 1] =
        chart.angles.midheaven_deg;
    return result;
}

[[nodiscard]] std::expected<std::array<double, kChartPointCount>,
                            std::string>
chart_point_latitudes(const Chart& chart) {
    std::array<double, kChartPointCount> result{};
    for (std::size_t index = 0;
         index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* found = nullptr;
        for (const auto& position : chart.bodies) {
            if (position.body == body) {
                found = &position;
                break;
            }
        }
        if (found == nullptr) {
            return std::unexpected(
                "fixed star latitude anchors require all ten "
                "body positions");
        }
        if (!std::isfinite(
                found->ecliptic.longitude_deg)) {
            return std::unexpected(
                "fixed star latitude anchors require finite "
                "body longitudes");
        }
        const double latitude =
            found->ecliptic.latitude_deg;
        if (!std::isfinite(latitude) ||
            latitude < -90.0 || latitude > 90.0) {
            return std::unexpected(
                "fixed star latitude anchors require finite "
                "ecliptic latitudes in [-90, 90]");
        }
        result[index] = latitude;
    }
    if (!std::isfinite(chart.angles.ascendant_deg) ||
        !std::isfinite(
            chart.angles.midheaven_deg)) {
        return std::unexpected(
            "fixed star latitude anchors require finite "
            "ascendant and midheaven");
    }
    result[kBodyCount] = 0.0;
    result[kBodyCount + 1] = 0.0;
    return result;
}

}  // namespace

std::span<const FixedStarDefinition>
fixed_star_catalog() noexcept {
    return kFixedStarTable;
}

std::string_view
fixed_star_name(FixedStar star) noexcept {
    const std::size_t index =
        static_cast<std::size_t>(star);
    return index < kFixedStarTable.size()
               ? kFixedStarTable[index].name
               : std::string_view{};
}

std::string_view
latitude_aspect_kind_name(LatitudeAspectKind kind) noexcept {
    static constexpr std::array<std::string_view, 2>
        kNames = {"平行", "反平行"};
    const std::size_t index =
        static_cast<std::size_t>(kind);
    return index < kNames.size() ? kNames[index]
                                 : std::string_view{};
}

std::string_view
fixed_star_designation(FixedStar star) noexcept {
    const std::size_t index =
        static_cast<std::size_t>(star);
    return index < kFixedStarTable.size()
               ? kFixedStarTable[index].designation
               : std::string_view{};
}

namespace {

/// 动态星位 ayanamsa 专用星记录（BSC5 J2000 坐标与自行；RA 自行为
/// μ_α cos δ，角秒/年）。
struct DynamicStarRecord {
    double ra_j2000_deg = 0.0;
    double dec_j2000_deg = 0.0;
    double pm_ra_arcsec_per_year = 0.0;
    double pm_dec_arcsec_per_year = 0.0;
};

/// ζ Psc（Revati，HR 361：01h13m43.9s +07°34′31″，pm +0.144/−0.056）
/// 与 δ Cnc（Asellus Australis，HR 3461：08h44m41.1s +18°09′15″，
/// pm −0.018/−0.228）的 BSC5 记录；仅供命名动态 ayanamsa 使用，不加入
/// 公开的 60 颗固定恒星目录，故既有固定恒星视图与 LAP 计数不变。
constexpr DynamicStarRecord kRevatiDynamicStar{
    18.432916666666667, 7.575277777777778, 0.144, -0.056};
constexpr DynamicStarRecord kPushyaDynamicStar{
    131.17125, 18.154166666666667, -0.018, -0.228};

/// 银心 Sgr A* 的公开 ICRS（J2000）坐标：RA 17h45m40.0409s = 266.4168371°、
/// Dec −29°00′28.118″ = −29.0078106°（射电/近红外天体测量，如
/// Reid & Brunthaler 2020）；银心体系使用 0 自行（银心相对银道坐标的
/// 视运动在角分/世纪以下，本库忽略）。
constexpr DynamicStarRecord kGalacticCenterDynamicStar{
    266.4168370833333, -29.0078105555556, 0.0, 0.0};

/// 单颗恒星的日期视位置（赤道与黄道坐标，度）。
struct RecordedStarPosition {
    double right_ascension_deg = 0.0;
    double declination_deg = 0.0;
    double ecliptic_longitude_deg = 0.0;
    double ecliptic_latitude_deg = 0.0;
    /// 沿日期真赤道时圈（过天极）把恒星投影到黄道的黄经（度）。
    double polar_longitude_deg = 0.0;
};

[[nodiscard]] std::expected<RecordedStarPosition, std::string>
star_position_from_record(
    const EphemerisProvider& provider,
    const DynamicStarRecord& entry, double jd_tdb,
    const FixedStarPositionOptions& options) {
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected(
            "jd_tdb must be finite");
    }
    const double ra = entry.ra_j2000_deg * kPi / 180.0;
    const double dec = entry.dec_j2000_deg * kPi / 180.0;
    const double cos_ra = std::cos(ra);
    const double sin_ra = std::sin(ra);
    const double cos_dec = std::cos(dec);
    const double sin_dec = std::sin(dec);
    const Vec3 position0{
        cos_dec * cos_ra, cos_dec * sin_ra,
        sin_dec};
    const Vec3 east{-sin_ra, cos_ra, 0.0};
    const Vec3 north{
        -cos_ra * sin_dec, -sin_ra * sin_dec,
        cos_dec};
    const double years =
        (jd_tdb - kJ2000) / kDaysPerYear;
    const double pm_ra =
        entry.pm_ra_arcsec_per_year * kArcsecToRad;
    const double pm_dec =
        entry.pm_dec_arcsec_per_year * kArcsecToRad;
    const Vec3 icrs = normalize(Vec3{
        position0.x + east.x * pm_ra * years +
            north.x * pm_dec * years,
        position0.y + east.y * pm_ra * years +
            north.y * pm_dec * years,
        position0.z + east.z * pm_ra * years +
            north.z * pm_dec * years,
    });
    const auto place =
        detail::apparent_star_of_date(
            provider, icrs, jd_tdb,
            options.solar_deflection);
    if (!place) {
        return std::unexpected(place.error());
    }
    const Vec3& eq = place->equatorial;
    const Vec3& ecl = place->ecliptic;
    RecordedStarPosition result;
    result.right_ascension_deg =
        normalize_degrees(
            std::atan2(eq.y, eq.x) * 180.0 / kPi);
    result.declination_deg =
        std::asin(std::clamp(eq.z, -1.0, 1.0)) *
        180.0 / kPi;
    result.ecliptic_longitude_deg =
        normalize_degrees(
            std::atan2(ecl.y, ecl.x) * 180.0 / kPi);
    result.ecliptic_latitude_deg =
        std::asin(std::clamp(ecl.z, -1.0, 1.0)) *
        180.0 / kPi;
    // 极投影：同一时圈上的黄道点，sin α = y/√(x²+y²)、
    // cos α = x/√(x²+y²)，故 λ = atan2(y, x·cosε)。cosε/sinε 由
    // 同一恒星的赤道与黄道单位向量的 x 轴旋转关系求得。
    const double yz = eq.y * eq.y + eq.z * eq.z;
    if (yz > 0.0) {
        const double cos_eps = std::clamp(
            (eq.y * ecl.y + eq.z * ecl.z) / yz,
            -1.0, 1.0);
        result.polar_longitude_deg =
            normalize_degrees(
                std::atan2(eq.y, eq.x * cos_eps) *
                180.0 / kPi);
    }
    return result;
}

}  // namespace

/// 由太阳视黄经/黄纬与真黄赤交角求太阳视赤纬（度）。
/// Sunshine 宫头速度需要 jd_tdb ± 0.001 天的赤纬。
[[nodiscard]] std::expected<double, std::string>
sun_declination_for_cusps(
    const EphemerisProvider& provider, double jd_tdb,
    double true_obliquity_deg) {
    const auto sun = provider.apparent_geocentric_ecliptic(
        Body::Sun, jd_tdb);
    if (!sun) {
        return std::unexpected(
            "sun declination: " + sun.error());
    }
    if (!std::isfinite(sun->longitude_deg) ||
        !std::isfinite(sun->latitude_deg)) {
        return std::unexpected(
            "sun declination: require finite ecliptic longitude "
            "and latitude");
    }
    if (!std::isfinite(true_obliquity_deg) ||
        !(true_obliquity_deg > 0.0 &&
          true_obliquity_deg < 90.0)) {
        return std::unexpected(
            "sun declination: true obliquity must be in (0, 90) "
            "degrees");
    }
    const double obliquity =
        true_obliquity_deg * kPi / 180.0;
    const double longitude =
        sun->longitude_deg * kPi / 180.0;
    const double latitude =
        sun->latitude_deg * kPi / 180.0;
    const double sin_declination =
        std::sin(latitude) * std::cos(obliquity) +
        std::cos(latitude) * std::sin(obliquity) *
            std::sin(longitude);
    return std::asin(
               std::clamp(sin_declination, -1.0, 1.0)) *
           180.0 / kPi;
}

std::expected<FixedStarPosition, std::string>
fixed_star_position(const EphemerisProvider& provider,
                    FixedStar star, double jd_tdb,
                    const FixedStarPositionOptions& options) {
    const std::size_t index =
        static_cast<std::size_t>(star);
    if (index >= kFixedStarTable.size()) {
        return std::unexpected(
            "fixed star position: invalid star");
    }
    const FixedStarDefinition& definition =
        kFixedStarTable[index];
    const DynamicStarRecord record{
        definition.ra_j2000_deg,
        definition.dec_j2000_deg,
        definition.pm_ra_arcsec_per_year,
        definition.pm_dec_arcsec_per_year};
    const auto core = star_position_from_record(
        provider, record, jd_tdb, options);
    if (!core) {
        return std::unexpected(
            "fixed star position: " + core.error());
    }
    FixedStarPosition result;
    result.star = star;
    result.right_ascension_deg =
        core->right_ascension_deg;
    result.declination_deg = core->declination_deg;
    result.ecliptic_longitude_deg =
        core->ecliptic_longitude_deg;
    result.ecliptic_latitude_deg =
        core->ecliptic_latitude_deg;
    return result;
}

std::expected<double, std::string>
spica_ayanamsa_deg(const EphemerisProvider& provider,
                   double jd_tdb) {
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected(
            "spica ayanamsa: jd_tdb must be finite");
    }
    const auto position = fixed_star_position(
        provider, FixedStar::Spica, jd_tdb);
    if (!position) {
        return std::unexpected(
            "spica ayanamsa: " + position.error());
    }
    if (!std::isfinite(
            position->ecliptic_longitude_deg)) {
        return std::unexpected(
            "spica ayanamsa: longitude must be finite");
    }
    return normalize_degrees(
        position->ecliptic_longitude_deg - 180.0);
}

std::expected<double, std::string>
true_citra_ayanamsa_deg(const EphemerisProvider& provider,
                        double jd_tdb) {
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected(
            "true citra ayanamsa: jd_tdb must be finite");
    }
    const auto position = fixed_star_position(
        provider, FixedStar::Spica, jd_tdb);
    if (!position) {
        return std::unexpected(
            "true citra ayanamsa: " + position.error());
    }
    if (!std::isfinite(
            position->ecliptic_longitude_deg)) {
        return std::unexpected(
            "true citra ayanamsa: longitude must be finite");
    }
    return normalize_degrees(
        position->ecliptic_longitude_deg - 180.0);
}

std::expected<double, std::string>
true_mula_ayanamsa_deg(const EphemerisProvider& provider,
                       double jd_tdb) {
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected(
            "true mula ayanamsa: jd_tdb must be finite");
    }
    const auto position = fixed_star_position(
        provider, FixedStar::Shaula, jd_tdb);
    if (!position) {
        return std::unexpected(
            "true mula ayanamsa: " + position.error());
    }
    if (!std::isfinite(
            position->ecliptic_longitude_deg)) {
        return std::unexpected(
            "true mula ayanamsa: longitude must be finite");
    }
    return normalize_degrees(
        position->ecliptic_longitude_deg - 240.0);
}

std::expected<double, std::string>
true_sheoran_ayanamsa_deg(const EphemerisProvider& provider,
                          double jd_tdb) {
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected(
            "true sheoran ayanamsa: jd_tdb must be finite");
    }
    const auto position = star_position_from_record(
        provider, kPushyaDynamicStar, jd_tdb,
        FixedStarPositionOptions{});
    if (!position) {
        return std::unexpected(
            "true sheoran ayanamsa: " + position.error());
    }
    if (!std::isfinite(
            position->ecliptic_longitude_deg)) {
        return std::unexpected(
            "true sheoran ayanamsa: longitude must be finite");
    }
    return normalize_degrees(
        position->ecliptic_longitude_deg -
        103.49264221625);
}

std::expected<double, std::string>
true_revati_ayanamsa_deg(const EphemerisProvider& provider,
                         double jd_tdb) {
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected(
            "true revati ayanamsa: jd_tdb must be finite");
    }
    const auto position = star_position_from_record(
        provider, kRevatiDynamicStar, jd_tdb,
        FixedStarPositionOptions{});
    if (!position) {
        return std::unexpected(
            "true revati ayanamsa: " + position.error());
    }
    if (!std::isfinite(
            position->ecliptic_longitude_deg)) {
        return std::unexpected(
            "true revati ayanamsa: longitude must be finite");
    }
    return normalize_degrees(
        position->ecliptic_longitude_deg -
        (359.0 + 50.0 / 60.0));
}

std::expected<double, std::string>
true_pushya_ayanamsa_deg(const EphemerisProvider& provider,
                         double jd_tdb) {
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected(
            "true pushya ayanamsa: jd_tdb must be finite");
    }
    const auto position = star_position_from_record(
        provider, kPushyaDynamicStar, jd_tdb,
        FixedStarPositionOptions{});
    if (!position) {
        return std::unexpected(
            "true pushya ayanamsa: " + position.error());
    }
    if (!std::isfinite(
            position->ecliptic_longitude_deg)) {
        return std::unexpected(
            "true pushya ayanamsa: longitude must be finite");
    }
    return normalize_degrees(
        position->ecliptic_longitude_deg - 106.0);
}

namespace {

/// 银心（Sgr A*）在 jd_tdb 的日期视位置；错误上下文由调用方决定。
[[nodiscard]] std::expected<RecordedStarPosition, std::string>
galactic_center_position(
    const EphemerisProvider& provider, double jd_tdb) {
    return star_position_from_record(
        provider, kGalacticCenterDynamicStar, jd_tdb,
        FixedStarPositionOptions{});
}

}  // namespace

std::expected<double, std::string>
galactic_center_0_sagittarius_ayanamsa_deg(
    const EphemerisProvider& provider, double jd_tdb) {
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected(
            "galactic center ayanamsa: jd_tdb must be finite");
    }
    const auto position =
        galactic_center_position(provider, jd_tdb);
    if (!position) {
        return std::unexpected(
            "galactic center ayanamsa: " + position.error());
    }
    if (!std::isfinite(
            position->ecliptic_longitude_deg)) {
        return std::unexpected(
            "galactic center ayanamsa: longitude must be finite");
    }
    return normalize_degrees(
        position->ecliptic_longitude_deg - 240.0);
}

std::expected<double, std::string>
galactic_center_0_capricorn_ayanamsa_deg(
    const EphemerisProvider& provider, double jd_tdb) {
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected(
            "galactic center ayanamsa: jd_tdb must be finite");
    }
    const auto position =
        galactic_center_position(provider, jd_tdb);
    if (!position) {
        return std::unexpected(
            "galactic center ayanamsa: " + position.error());
    }
    if (!std::isfinite(
            position->ecliptic_longitude_deg)) {
        return std::unexpected(
            "galactic center ayanamsa: longitude must be finite");
    }
    return normalize_degrees(
        position->ecliptic_longitude_deg - 270.0);
}

std::expected<double, std::string>
galactic_center_gil_brand_ayanamsa_deg(
    const EphemerisProvider& provider, double jd_tdb) {
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected(
            "galactic center ayanamsa: jd_tdb must be finite");
    }
    const auto position =
        galactic_center_position(provider, jd_tdb);
    if (!position) {
        return std::unexpected(
            "galactic center ayanamsa: " + position.error());
    }
    if (!std::isfinite(
            position->ecliptic_longitude_deg)) {
        return std::unexpected(
            "galactic center ayanamsa: longitude must be finite");
    }
    // Gil Brand：银心位于天蝎 0°（210°）与水瓶 0°（300°）之间的黄金分割点：
    // 210° + 90° × (1 − 1/φ) = 210° + 90° × 0.3819660113。
    return normalize_degrees(
        position->ecliptic_longitude_deg -
        (210.0 + 90.0 * 0.3819660113));
}

std::expected<double, std::string>
dhruva_galactic_center_ayanamsa_deg(
    const EphemerisProvider& provider, double jd_tdb) {
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected(
            "galactic center ayanamsa: jd_tdb must be finite");
    }
    const auto position =
        galactic_center_position(provider, jd_tdb);
    if (!position) {
        return std::unexpected(
            "galactic center ayanamsa: " + position.error());
    }
    if (!std::isfinite(position->polar_longitude_deg)) {
        return std::unexpected(
            "galactic center ayanamsa: longitude must be finite");
    }
    // Wilhelm：沿日期天极（Dhruva）时圈把银心投影到黄道，令该点为
    // Mula 中段 = 射手 6°40′ = 246.6667°。
    return normalize_degrees(
        position->polar_longitude_deg - 246.6666666667);
}

namespace {

/// 银极方向（ICRS 赤经/赤纬，度）。
struct GalacticPoleRecord {
    double ra_deg = 0.0;
    double dec_deg = 0.0;
};

/// IAU 1958 银极在 ICRS 中的方向：RA 192.85948°、Dec +27.12825°
/// （Hipparcos 定义；由 B1950 的 192.25°/+27.4° 岁差到 J2000）。
constexpr GalacticPoleRecord kGalacticPoleIau1958{
    192.85948, 27.12825};

/// Liu/Zhu/Zhang 2010（A&A，doi:10.1051/0004-6361/201014961）给出的现代
/// 银极在 ICRS 中的方向：RA 12h51m36.7151981s = 192.9029799°、
/// Dec +27°06′11.193172″ = 27.1031092°。
constexpr GalacticPoleRecord kGalacticPoleModern{
    192.9029799167, 27.1031092144};

/// 日期真黄经（度）下的银极方向：仅做 ICRS→日期真赤道（岁差、章动、
/// 框架偏差），不含周年光行差与太阳引力偏折（银极是固定方向，不是光）。
[[nodiscard]] std::expected<double, std::string>
galactic_pole_longitude_deg(const GalacticPoleRecord& pole,
                            double jd_tdb) {
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected("jd_tdb must be finite");
    }
    const double ra = pole.ra_deg * kPi / 180.0;
    const double dec = pole.dec_deg * kPi / 180.0;
    const Vec3 icrs{
        std::cos(dec) * std::cos(ra),
        std::cos(dec) * std::sin(ra),
        std::sin(dec)};
    const Vec3 eq =
        detail::icrs_to_true_equator_of_date(icrs, jd_tdb);
    const double eps = detail::true_obliquity_rad(jd_tdb);
    const double ye = eq.y * std::cos(eps) + eq.z * std::sin(eps);
    return normalize_degrees(
        std::atan2(ye, eq.x) * 180.0 / kPi);
}

}  // namespace

std::expected<double, std::string>
galactic_equator_iau1958_ayanamsa_deg(double jd_tdb) {
    const auto longitude = galactic_pole_longitude_deg(
        kGalacticPoleIau1958, jd_tdb);
    if (!longitude) {
        return std::unexpected(
            "galactic equator ayanamsa: " +
            longitude.error());
    }
    // IAU 1958 银极黄经在日期真黄经下约 180°，银道面与黄道的节点在其
    // +90°；令节点位于恒星黄经 240°（射手 0°），即银极黄经 − 150°。
    return normalize_degrees(*longitude - 150.0);
}

std::expected<double, std::string>
galactic_equator_ayanamsa_deg(double jd_tdb) {
    const auto longitude = galactic_pole_longitude_deg(
        kGalacticPoleModern, jd_tdb);
    if (!longitude) {
        return std::unexpected(
            "galactic equator ayanamsa: " +
            longitude.error());
    }
    return normalize_degrees(*longitude - 150.0);
}

std::expected<double, std::string>
galactic_equator_mula_ayanamsa_deg(double jd_tdb) {
    const auto longitude = galactic_pole_longitude_deg(
        kGalacticPoleModern, jd_tdb);
    if (!longitude) {
        return std::unexpected(
            "galactic equator ayanamsa: " +
            longitude.error());
    }
    // 银道面把黄道割在 Mula 中段（射手 6°40′ = 246.6667°），即比
    // 「节点在射手 0°」再减去 6°40′。
    return normalize_degrees(*longitude - 150.0 - 6.6666666667);
}

namespace {

/// 恒星黄道整盘换算（与 sidereal_chart 相同规则）：十曜黄经/速度/星座/
/// 逆行、上升/中天与十二宫宫头；不改 request.options.sidereal、黄纬、
/// 落宫、orientation 与 aspects。
[[nodiscard]] std::expected<void, std::string>
convert_sidereal_chart(
    Chart& chart, double ayanamsa_deg,
    double ayanamsa_speed_deg_per_day,
    std::string_view context) {
    for (auto& body : chart.bodies) {
        if (!std::isfinite(
                body.ecliptic.longitude_deg)) {
            return std::unexpected(
                std::string{context} +
                ": body longitude must be finite");
        }
        if (!std::isfinite(
                body.longitude_speed_deg_per_day)) {
            return std::unexpected(
                std::string{context} +
                ": body speed must be finite");
        }
        body.ecliptic.longitude_deg = normalize_degrees(
            body.ecliptic.longitude_deg - ayanamsa_deg);
        const auto zodiac =
            zodiac_position(body.ecliptic.longitude_deg);
        if (!zodiac) {
            return std::unexpected(
                std::string{context} + ": " + zodiac.error());
        }
        body.zodiac = *zodiac;
        body.longitude_speed_deg_per_day -=
            ayanamsa_speed_deg_per_day;
        body.retrograde =
            body.longitude_speed_deg_per_day < 0.0;
    }
    if (!std::isfinite(chart.angles.ascendant_deg) ||
        !std::isfinite(chart.angles.midheaven_deg)) {
        return std::unexpected(
            std::string{context} + ": angles must be finite");
    }
    chart.angles.ascendant_deg = normalize_degrees(
        chart.angles.ascendant_deg - ayanamsa_deg);
    chart.angles.midheaven_deg = normalize_degrees(
        chart.angles.midheaven_deg - ayanamsa_deg);
    for (double& cusp : chart.houses.cusp_longitudes_deg) {
        if (!std::isfinite(cusp)) {
            return std::unexpected(
                std::string{context} +
                ": house cusps must be finite");
        }
        cusp = normalize_degrees(cusp - ayanamsa_deg);
    }
    return {};
}

}  // namespace

std::string_view
named_dynamic_ayanamsa_name(
    NamedDynamicAyanamsa ayanamsa) noexcept {
    switch (ayanamsa) {
        case NamedDynamicAyanamsa::TrueCitra:
            return "True Citra";
        case NamedDynamicAyanamsa::TrueRevati:
            return "True Revati";
        case NamedDynamicAyanamsa::TruePushya:
            return "True Pushya (PVRN Rao)";
        case NamedDynamicAyanamsa::TrueMula:
            return "True Mula (Chandra Hari)";
        case NamedDynamicAyanamsa::TrueSheoran:
            return "Vedic/Sheoran";
        case NamedDynamicAyanamsa::GalacticCenter0Sagittarius:
            return "Galactic Center 0 Sagittarius";
        case NamedDynamicAyanamsa::GalacticCenter0Capricorn:
            return "Galactic Center 0 Capricorn";
        case NamedDynamicAyanamsa::GalacticCenterGilBrand:
            return "Galactic Center (Gil Brand)";
        case NamedDynamicAyanamsa::DhruvaGalacticCenter:
            return "Dhruva Galactic Center (Wilhelm)";
        case NamedDynamicAyanamsa::GalacticEquatorIAU1958:
            return "Galactic Equator (IAU 1958)";
        case NamedDynamicAyanamsa::GalacticEquator:
            return "Galactic Equator";
        case NamedDynamicAyanamsa::GalacticEquatorMula:
            return "Galactic Equator mid-Mula";
    }
    return {};
}

std::expected<double, std::string>
named_dynamic_ayanamsa_deg(const EphemerisProvider& provider,
                           NamedDynamicAyanamsa ayanamsa,
                           double jd_tdb) {
    switch (ayanamsa) {
        case NamedDynamicAyanamsa::TrueCitra:
            return true_citra_ayanamsa_deg(provider, jd_tdb);
        case NamedDynamicAyanamsa::TrueRevati:
            return true_revati_ayanamsa_deg(provider, jd_tdb);
        case NamedDynamicAyanamsa::TruePushya:
            return true_pushya_ayanamsa_deg(provider, jd_tdb);
        case NamedDynamicAyanamsa::TrueMula:
            return true_mula_ayanamsa_deg(provider, jd_tdb);
        case NamedDynamicAyanamsa::TrueSheoran:
            return true_sheoran_ayanamsa_deg(provider, jd_tdb);
        case NamedDynamicAyanamsa::GalacticCenter0Sagittarius:
            return galactic_center_0_sagittarius_ayanamsa_deg(
                provider, jd_tdb);
        case NamedDynamicAyanamsa::GalacticCenter0Capricorn:
            return galactic_center_0_capricorn_ayanamsa_deg(
                provider, jd_tdb);
        case NamedDynamicAyanamsa::GalacticCenterGilBrand:
            return galactic_center_gil_brand_ayanamsa_deg(
                provider, jd_tdb);
        case NamedDynamicAyanamsa::DhruvaGalacticCenter:
            return dhruva_galactic_center_ayanamsa_deg(
                provider, jd_tdb);
        case NamedDynamicAyanamsa::GalacticEquatorIAU1958:
            return galactic_equator_iau1958_ayanamsa_deg(jd_tdb);
        case NamedDynamicAyanamsa::GalacticEquator:
            return galactic_equator_ayanamsa_deg(jd_tdb);
        case NamedDynamicAyanamsa::GalacticEquatorMula:
            return galactic_equator_mula_ayanamsa_deg(jd_tdb);
    }
    return std::unexpected(
        "named dynamic ayanamsa: invalid ayanamsa");
}

std::expected<NamedDynamicSiderealChart, std::string>
named_dynamic_sidereal_chart(
    const EphemerisProvider& provider, const Chart& chart,
    NamedDynamicAyanamsa ayanamsa) {
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            "named dynamic sidereal chart: jd_tdb must be "
            "finite");
    }
    if (chart.request.options.sidereal.enabled) {
        return std::unexpected(
            "named dynamic sidereal chart: input Chart is "
            "already marked sidereal");
    }
    const auto offset = named_dynamic_ayanamsa_deg(
        provider, ayanamsa, chart.request.jd_tdb);
    if (!offset) {
        return std::unexpected(
            "named dynamic sidereal chart: " + offset.error());
    }
    const auto before = named_dynamic_ayanamsa_deg(
        provider, ayanamsa, chart.request.jd_tdb - 0.5);
    if (!before) {
        return std::unexpected(
            "named dynamic sidereal chart: " + before.error());
    }
    const auto after = named_dynamic_ayanamsa_deg(
        provider, ayanamsa, chart.request.jd_tdb + 0.5);
    if (!after) {
        return std::unexpected(
            "named dynamic sidereal chart: " + after.error());
    }
    const double ayanamsa_speed =
        std::remainder(*after - *before, 360.0);
    NamedDynamicSiderealChart result{
        chart, ayanamsa, *offset, ayanamsa_speed};
    const auto converted = convert_sidereal_chart(
        result.chart, *offset, ayanamsa_speed,
        "named dynamic sidereal chart");
    if (!converted) {
        return std::unexpected(converted.error());
    }
    return result;
}

std::expected<SpicaSiderealChart, std::string>
spica_sidereal_chart(const EphemerisProvider& provider,
                     const Chart& chart) {
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            "spica sidereal chart: jd_tdb must be finite");
    }
    if (chart.request.options.sidereal.enabled) {
        return std::unexpected(
            "spica sidereal chart: input Chart is already "
            "marked sidereal");
    }
    const auto offset = spica_ayanamsa_deg(
        provider, chart.request.jd_tdb);
    if (!offset) {
        return std::unexpected(
            "spica sidereal chart: " + offset.error());
    }
    const auto before = spica_ayanamsa_deg(
        provider, chart.request.jd_tdb - 0.5);
    if (!before) {
        return std::unexpected(
            "spica sidereal chart: " + before.error());
    }
    const auto after = spica_ayanamsa_deg(
        provider, chart.request.jd_tdb + 0.5);
    if (!after) {
        return std::unexpected(
            "spica sidereal chart: " + after.error());
    }
    const double ayanamsa_speed =
        std::remainder(*after - *before, 360.0);
    SpicaSiderealChart result{
        chart, *offset, ayanamsa_speed};
    const auto converted = convert_sidereal_chart(
        result.chart, *offset, ayanamsa_speed,
        "spica sidereal chart");
    if (!converted) {
        return std::unexpected(converted.error());
    }
    return result;
}

std::expected<double, std::string>
star_ayanamsa_deg(const EphemerisProvider& provider,
                  FixedStar star,
                  double sidereal_longitude_deg,
                  double jd_tdb) {
    if (!std::isfinite(jd_tdb) ||
        !std::isfinite(sidereal_longitude_deg)) {
        return std::unexpected(
            "star ayanamsa: jd_tdb and sidereal longitude "
            "must be finite");
    }
    const auto position =
        fixed_star_position(provider, star, jd_tdb);
    if (!position) {
        return std::unexpected(
            "star ayanamsa: " + position.error());
    }
    if (!std::isfinite(
            position->ecliptic_longitude_deg)) {
        return std::unexpected(
            "star ayanamsa: longitude must be finite");
    }
    return normalize_degrees(
        position->ecliptic_longitude_deg -
        sidereal_longitude_deg);
}

std::expected<StarDefinedSiderealChart, std::string>
star_sidereal_chart(const EphemerisProvider& provider,
                    FixedStar star,
                    double sidereal_longitude_deg,
                    const Chart& chart) {
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            "star sidereal chart: jd_tdb must be finite");
    }
    if (chart.request.options.sidereal.enabled) {
        return std::unexpected(
            "star sidereal chart: input Chart is already "
            "marked sidereal");
    }
    const auto offset = star_ayanamsa_deg(
        provider, star, sidereal_longitude_deg,
        chart.request.jd_tdb);
    if (!offset) {
        return std::unexpected(
            "star sidereal chart: " + offset.error());
    }
    const auto before = star_ayanamsa_deg(
        provider, star, sidereal_longitude_deg,
        chart.request.jd_tdb - 0.5);
    if (!before) {
        return std::unexpected(
            "star sidereal chart: " + before.error());
    }
    const auto after = star_ayanamsa_deg(
        provider, star, sidereal_longitude_deg,
        chart.request.jd_tdb + 0.5);
    if (!after) {
        return std::unexpected(
            "star sidereal chart: " + after.error());
    }
    const double ayanamsa_speed =
        std::remainder(*after - *before, 360.0);
    StarDefinedSiderealChart result{
        chart, star, sidereal_longitude_deg,
        *offset, ayanamsa_speed};
    const auto converted = convert_sidereal_chart(
        result.chart, *offset, ayanamsa_speed,
        "star sidereal chart");
    if (!converted) {
        return std::unexpected(converted.error());
    }
    return result;
}

std::expected<FixedStarContactSet, std::string>
fixed_star_contacts(
    const EphemerisProvider& provider,
    const Chart& chart,
    const FixedStarContactOptions& options) {
    if (!std::isfinite(options.orb_deg) ||
        options.orb_deg < 0.0) {
        return std::unexpected(
            "fixed star contacts: orb must be finite "
            "and non-negative");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            "fixed star contacts: natal jd_tdb must be "
            "finite");
    }
    const auto longitudes =
        chart_point_longitudes(chart);
    if (!longitudes) {
        return std::unexpected(
            "fixed star contacts: " +
            longitudes.error());
    }
    FixedStarContactSet result;
    result.allowed_orb_deg = options.orb_deg;
    for (std::size_t star_index = 0;
         star_index < kFixedStarCount;
         ++star_index) {
        const FixedStar star =
            static_cast<FixedStar>(star_index);
        const auto position =
            fixed_star_position(
                provider, star,
                chart.request.jd_tdb);
        if (!position) {
            return std::unexpected(
                "fixed star contacts: " +
                position.error());
        }
        for (std::size_t point_index = 0;
             point_index < kChartPointCount;
             ++point_index) {
            const double orb = std::abs(
                std::remainder(
                    position
                            ->ecliptic_longitude_deg -
                        (*longitudes)[point_index],
                    360.0));
            if (orb <= options.orb_deg) {
                result.contacts.push_back(
                    FixedStarContact{
                        star,
                        static_cast<ChartPoint>(
                            point_index),
                        orb});
            }
        }
    }
    return result;
}

std::expected<EphemerisAccidentalDignitySet, std::string>
accidental_dignities_with_ephemeris(
    const EphemerisProvider& provider, const Chart& chart,
    NodeModel node_model,
    const EphemerisAccidentalDignityOptions& options) {
    const auto valid_orb = [](double value) {
        return std::isfinite(value) &&
               value >= 0.0 && value < 180.0;
    };
    if (!valid_orb(options.node_orb_deg) ||
        !valid_orb(options.regulus_orb_deg) ||
        !valid_orb(options.spica_orb_deg) ||
        !valid_orb(options.algol_orb_deg)) {
        return std::unexpected(
            "accidental dignities with ephemeris: orbs must "
            "be finite, non-negative and less than 180 "
            "degrees");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            "accidental dignities with ephemeris: natal "
            "jd_tdb must be finite");
    }
    if (node_model != NodeModel::TrueNode &&
        node_model != NodeModel::MeanNode) {
        return std::unexpected(
            "accidental dignities with ephemeris: node "
            "model is invalid");
    }
    auto base = accidental_dignities(
        chart, options.accidental);
    if (!base) {
        return std::unexpected(
            "accidental dignities with ephemeris: " +
            base.error());
    }
    const auto lunar =
        provider.lunar_points(chart.request.jd_tdb);
    if (!lunar) {
        return std::unexpected(
            "accidental dignities with ephemeris lunar "
            "points: " + lunar.error());
    }
    const double node =
        node_model == NodeModel::TrueNode
            ? lunar->true_node_deg
            : lunar->mean_node_deg;
    if (!std::isfinite(node)) {
        return std::unexpected(
            "accidental dignities with ephemeris: lunar "
            "node longitude must be finite");
    }
    const auto star_position =
        [&](FixedStar star, const char* label)
        -> std::expected<double, std::string> {
        const auto position = fixed_star_position(
            provider, star, chart.request.jd_tdb);
        if (!position) {
            return std::unexpected(
                std::string("accidental dignities with "
                            "ephemeris ") +
                label + ": " + position.error());
        }
        if (!std::isfinite(
                position->ecliptic_longitude_deg)) {
            return std::unexpected(
                std::string("accidental dignities with "
                            "ephemeris ") +
                label + ": longitude must be finite");
        }
        return normalize_degrees(
            position->ecliptic_longitude_deg);
    };
    const auto regulus =
        star_position(FixedStar::Regulus, "Regulus");
    if (!regulus) {
        return std::unexpected(regulus.error());
    }
    const auto spica =
        star_position(FixedStar::Spica, "Spica");
    if (!spica) {
        return std::unexpected(spica.error());
    }
    const auto algol =
        star_position(FixedStar::Algol, "Algol");
    if (!algol) {
        return std::unexpected(algol.error());
    }
    EphemerisAccidentalDignitySet result;
    result.options = options;
    result.node_model = node_model;
    result.north_node_longitude_deg =
        normalize_degrees(node);
    result.south_node_longitude_deg =
        normalize_degrees(node + 180.0);
    result.regulus_longitude_deg = *regulus;
    result.spica_longitude_deg = *spica;
    result.algol_longitude_deg = *algol;
    result.bodies = base->bodies;
    constexpr std::array<Body, 7> kRulerBodies = {
        Body::Sun,     Body::Moon,   Body::Mercury,
        Body::Venus,   Body::Mars,   Body::Jupiter,
        Body::Saturn};
    const auto separation = [](double left,
                               double right) {
        return std::abs(
            std::remainder(left - right, 360.0));
    };
    const auto add =
        [](AccidentalDignity& body,
           AccidentalDignityKind kind,
           int weight) {
            body.components.push_back(
                AccidentalDignityComponent{
                    kind, weight, std::nullopt});
            body.total_score += weight;
        };
    for (std::size_t index = 0;
         index < result.bodies.size(); ++index) {
        const BodyPosition* position = nullptr;
        for (const auto& candidate : chart.bodies) {
            if (candidate.body ==
                kRulerBodies[index]) {
                position = &candidate;
                break;
            }
        }
        if (position == nullptr ||
            !std::isfinite(
                position->ecliptic
                    .longitude_deg)) {
            return std::unexpected(
                "accidental dignities with ephemeris: "
                "missing or non-finite classical planet "
                "longitude");
        }
        const double longitude =
            normalize_degrees(
                position->ecliptic.longitude_deg);
        auto& body = result.bodies[index];
        if (separation(longitude, node) <
            options.node_orb_deg) {
            add(body,
                AccidentalDignityKind::
                    NorthNodeConjunction,
                4);
        }
        if (separation(
                longitude,
                result.south_node_longitude_deg) <
            options.node_orb_deg) {
            add(body,
                AccidentalDignityKind::
                    SouthNodeConjunction,
                -4);
        }
        if (separation(longitude, *regulus) <=
            options.regulus_orb_deg) {
            add(body,
                AccidentalDignityKind::
                    RegulusConjunction,
                6);
        }
        if (separation(longitude, *spica) <=
            options.spica_orb_deg) {
            add(body,
                AccidentalDignityKind::
                    SpicaConjunction,
                5);
        }
        if (separation(longitude, *algol) <=
            options.algol_orb_deg) {
            add(body,
                AccidentalDignityKind::
                    AlgolConjunction,
                -5);
        }
    }
    return result;
}

std::expected<EphemerisDignityTotalSet, std::string>
dignity_totals_with_ephemeris(
    const EphemerisProvider& provider, const Chart& chart,
    NodeModel node_model,
    const EphemerisDignityTotalOptions& options) {
    const auto totals =
        dignity_totals(chart, options.total);
    if (!totals) {
        return std::unexpected(
            "dignity totals with ephemeris: " +
            totals.error());
    }
    EphemerisAccidentalDignityOptions accidental_options;
    accidental_options.accidental =
        options.total.accidental;
    accidental_options.node_orb_deg =
        options.node_orb_deg;
    accidental_options.regulus_orb_deg =
        options.regulus_orb_deg;
    accidental_options.spica_orb_deg =
        options.spica_orb_deg;
    accidental_options.algol_orb_deg =
        options.algol_orb_deg;
    const auto accidental =
        accidental_dignities_with_ephemeris(
            provider, chart, node_model,
            accidental_options);
    if (!accidental) {
        return std::unexpected(
            "dignity totals with ephemeris: " +
            accidental.error());
    }
    EphemerisDignityTotalSet result;
    result.options = options;
    result.node_model = node_model;
    result.accidental = *accidental;
    for (std::size_t index = 0;
         index < result.bodies.size(); ++index) {
        const int essential =
            totals->bodies[index].essential_score;
        const int mutual =
            totals->bodies[index]
                .mutual_reception_score;
        const int accidental_score =
            accidental->bodies[index].total_score;
        result.bodies[index] = DignityTotal{
            static_cast<ClassicalRuler>(index),
            essential,
            mutual,
            accidental_score,
            essential + mutual + accidental_score,
        };
    }
    return result;
}

std::expected<FixedStarAspectSet, std::string>
fixed_star_aspects(const EphemerisProvider& provider,
                   const Chart& chart,
                   const FixedStarAspectOptions& options) {
    if (const auto valid =
            aspect_core::validate_aspect_orbs(
                options.aspect_orbs);
        !valid) {
        return std::unexpected(
            "fixed star aspects: " + valid.error());
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            "fixed star aspects: natal jd_tdb must be "
            "finite");
    }
    const auto longitudes =
        chart_point_longitudes(chart);
    if (!longitudes) {
        return std::unexpected(
            "fixed star aspects: " +
            longitudes.error());
    }
    FixedStarAspectSet result;
    result.aspect_orbs = options.aspect_orbs;
    for (std::size_t star_index = 0;
         star_index < kFixedStarCount; ++star_index) {
        const FixedStar star =
            static_cast<FixedStar>(star_index);
        const auto position =
            fixed_star_position(
                provider, star,
                chart.request.jd_tdb);
        if (!position) {
            return std::unexpected(
                "fixed star aspects: " +
                position.error());
        }
        for (std::size_t point_index = 0;
             point_index < kChartPointCount;
             ++point_index) {
            const auto match =
                aspect_core::match_aspect(
                    position->ecliptic_longitude_deg,
                    (*longitudes)[point_index],
                    options.aspect_orbs);
            if (!match) {
                continue;
            }
            result.aspects.push_back(FixedStarAspect{
                star,
                static_cast<ChartPoint>(point_index),
                match->kind,
                match->exact_angle_deg,
                match->separation_deg,
                match->orb_deg});
        }
    }
    return result;
}

std::expected<FixedStarPhasedAspectSet, std::string>
fixed_star_phased_aspects(
    const EphemerisProvider& provider, const Chart& chart,
    const FixedStarPhasedAspectOptions& options) {
    if (const auto valid =
            aspect_core::validate_aspect_orbs(
                options.aspect_orbs);
        !valid) {
        return std::unexpected(
            "fixed star phased aspects: " +
            valid.error());
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            "fixed star phased aspects: natal jd_tdb "
            "must be finite");
    }
    std::array<double, kBodyCount> longitudes{};
    std::array<double, kBodyCount> speeds{};
    for (std::size_t index = 0; index < kBodyCount;
         ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* found = nullptr;
        for (const auto& position : chart.bodies) {
            if (position.body == body) {
                found = &position;
                break;
            }
        }
        if (found == nullptr) {
            return std::unexpected(
                "fixed star phased aspects: requires "
                "all ten body positions");
        }
        if (!std::isfinite(
                found->ecliptic.longitude_deg) ||
            !std::isfinite(
                found->longitude_speed_deg_per_day)) {
            return std::unexpected(
                "fixed star phased aspects: requires "
                "finite body longitudes and speeds");
        }
        longitudes[index] =
            found->ecliptic.longitude_deg;
        speeds[index] =
            found->longitude_speed_deg_per_day;
    }
    FixedStarPhasedAspectSet result;
    result.aspect_orbs = options.aspect_orbs;
    for (std::size_t star_index = 0;
         star_index < kFixedStarCount; ++star_index) {
        const FixedStar star =
            static_cast<FixedStar>(star_index);
        const auto position =
            fixed_star_position(
                provider, star,
                chart.request.jd_tdb);
        if (!position) {
            return std::unexpected(
                "fixed star phased aspects: " +
                position.error());
        }
        const auto before =
            fixed_star_position(
                provider, star,
                chart.request.jd_tdb - 0.5);
        if (!before) {
            return std::unexpected(
                "fixed star phased aspects: " +
                before.error());
        }
        const auto after =
            fixed_star_position(
                provider, star,
                chart.request.jd_tdb + 0.5);
        if (!after) {
            return std::unexpected(
                "fixed star phased aspects: " +
                after.error());
        }
        const double speed = std::remainder(
            after->ecliptic_longitude_deg -
                before->ecliptic_longitude_deg,
            360.0);
        for (std::size_t point_index = 0;
             point_index < kBodyCount; ++point_index) {
            const auto match =
                aspect_core::match_aspect(
                    position->ecliptic_longitude_deg,
                    longitudes[point_index],
                    options.aspect_orbs);
            if (!match) {
                continue;
            }
            result.aspects.push_back(
                FixedStarPhasedAspect{
                    star,
                    kBodyOrder[point_index],
                    match->kind,
                    match->exact_angle_deg,
                    match->separation_deg,
                    match->orb_deg,
                    aspect_core::aspect_application(
                        position->ecliptic_longitude_deg,
                        speed,
                        longitudes[point_index],
                        speeds[point_index],
                        *match)});
        }
    }
    return result;
}

std::expected<FixedStarAnglePhasedAspectSet, std::string>
fixed_star_angle_phased_aspects(
    const EphemerisProvider& provider, const Chart& chart,
    const FixedStarAnglePhasedAspectOptions& options) {
    if (const auto valid =
            aspect_core::validate_aspect_orbs(
                options.aspect_orbs);
        !valid) {
        return std::unexpected(
            "fixed star angle phased aspects: " +
            valid.error());
    }
    if (!std::isfinite(chart.request.jd_tdb) ||
        !std::isfinite(chart.request.jd_ut1) ||
        !std::isfinite(chart.request.jd_tt)) {
        return std::unexpected(
            "fixed star angle phased aspects: natal "
            "TDB, UT1 and TT must be finite");
    }
    if (!std::isfinite(
            chart.request.location.longitude_deg) ||
        !valid_latitude(
            chart.request.location.latitude_deg)) {
        return std::unexpected(
            "fixed star angle phased aspects: location "
            "must have finite longitude and latitude in "
            "(-90, 90)");
    }
    if (!std::isfinite(
            chart.angles.ascendant_deg) ||
        !std::isfinite(
            chart.angles.midheaven_deg)) {
        return std::unexpected(
            "fixed star angle phased aspects: require "
            "finite ascendant and midheaven");
    }
    constexpr double kAngleSpeedStepDays = 0.001;
    const auto angles_at =
        [&](double delta)
        -> std::expected<Angles, std::string> {
        const auto orientation =
            qizheng::earth_orientation(
                chart.request.jd_ut1 + delta,
                chart.request.jd_tt + delta);
        if (!orientation) {
            return std::unexpected(
                orientation.error());
        }
        const double last =
            qizheng::local_apparent_sidereal_time_deg(
                orientation->gast_deg,
                chart.request.location);
        return qizheng::western::angles(
            last, orientation->true_obliquity_deg,
            chart.request.location.latitude_deg);
    };
    const auto before_angles =
        angles_at(-kAngleSpeedStepDays);
    if (!before_angles) {
        return std::unexpected(
            "fixed star angle phased aspects: " +
            before_angles.error());
    }
    const auto after_angles =
        angles_at(kAngleSpeedStepDays);
    if (!after_angles) {
        return std::unexpected(
            "fixed star angle phased aspects: " +
            after_angles.error());
    }
    const double step_span =
        2.0 * kAngleSpeedStepDays;
    double ascendant_speed = std::remainder(
        after_angles->ascendant_deg -
            before_angles->ascendant_deg,
        360.0) /
        step_span;
    double midheaven_speed = std::remainder(
        after_angles->midheaven_deg -
            before_angles->midheaven_deg,
        360.0) /
        step_span;
    if (chart.request.options.sidereal.enabled) {
        const auto ayanamsa_before =
            qizheng::ayanamsa_deg(
                chart.request.jd_tt -
                    kAngleSpeedStepDays,
                chart.request.options.sidereal.system,
                chart.request.options.sidereal.kind);
        if (!ayanamsa_before) {
            return std::unexpected(
                "fixed star angle phased aspects: " +
                ayanamsa_before.error());
        }
        const auto ayanamsa_after =
            qizheng::ayanamsa_deg(
                chart.request.jd_tt +
                    kAngleSpeedStepDays,
                chart.request.options.sidereal.system,
                chart.request.options.sidereal.kind);
        if (!ayanamsa_after) {
            return std::unexpected(
                "fixed star angle phased aspects: " +
                ayanamsa_after.error());
        }
        const double ayanamsa_speed =
            std::remainder(
                *ayanamsa_after - *ayanamsa_before,
                360.0) /
            step_span;
        ascendant_speed -= ayanamsa_speed;
        midheaven_speed -= ayanamsa_speed;
    }
    constexpr std::array<ChartPoint, 2>
        kAnglePoints = {
            ChartPoint::Ascendant,
            ChartPoint::Midheaven,
        };
    const std::array<double, 2> angle_longitudes = {
        chart.angles.ascendant_deg,
        chart.angles.midheaven_deg,
    };
    const std::array<double, 2> angle_speeds = {
        ascendant_speed,
        midheaven_speed,
    };
    FixedStarAnglePhasedAspectSet result;
    result.aspect_orbs = options.aspect_orbs;
    for (std::size_t star_index = 0;
         star_index < kFixedStarCount; ++star_index) {
        const FixedStar star =
            static_cast<FixedStar>(star_index);
        const auto position = fixed_star_position(
            provider, star,
            chart.request.jd_tdb);
        if (!position) {
            return std::unexpected(
                "fixed star angle phased aspects: " +
                position.error());
        }
        const auto star_before =
            fixed_star_position(
                provider, star,
                chart.request.jd_tdb - 0.5);
        if (!star_before) {
            return std::unexpected(
                "fixed star angle phased aspects: " +
                star_before.error());
        }
        const auto star_after =
            fixed_star_position(
                provider, star,
                chart.request.jd_tdb + 0.5);
        if (!star_after) {
            return std::unexpected(
                "fixed star angle phased aspects: " +
                star_after.error());
        }
        const double star_speed =
            std::remainder(
                star_after->ecliptic_longitude_deg -
                    star_before
                        ->ecliptic_longitude_deg,
                360.0);
        for (std::size_t point_index = 0;
             point_index < kAnglePoints.size();
             ++point_index) {
            const auto match =
                aspect_core::match_aspect(
                    position->ecliptic_longitude_deg,
                    angle_longitudes[point_index],
                    options.aspect_orbs);
            if (!match) {
                continue;
            }
            result.aspects.push_back(
                FixedStarAnglePhasedAspect{
                    star,
                    kAnglePoints[point_index],
                    match->kind,
                    match->exact_angle_deg,
                    match->separation_deg,
                    match->orb_deg,
                    aspect_core::aspect_application(
                        position
                            ->ecliptic_longitude_deg,
                        star_speed,
                        angle_longitudes[point_index],
                        angle_speeds[point_index],
                        *match)});
        }
    }
    return result;
}

std::expected<FixedStarCuspPhasedAspectSet, std::string>
fixed_star_cusp_phased_aspects(
    const EphemerisProvider& provider, const Chart& chart,
    const FixedStarCuspPhasedAspectOptions& options) {
    if (const auto valid =
            aspect_core::validate_aspect_orbs(
                options.aspect_orbs);
        !valid) {
        return std::unexpected(
            "fixed star cusp phased aspects: " +
            valid.error());
    }
    if (!std::isfinite(chart.request.jd_tdb) ||
        !std::isfinite(chart.request.jd_ut1) ||
        !std::isfinite(chart.request.jd_tt)) {
        return std::unexpected(
            "fixed star cusp phased aspects: natal "
            "TDB, UT1 and TT must be finite");
    }
    if (!std::isfinite(
            chart.request.location.longitude_deg) ||
        !valid_latitude(
            chart.request.location.latitude_deg)) {
        return std::unexpected(
            "fixed star cusp phased aspects: location "
            "must have finite longitude and latitude in "
            "(-90, 90)");
    }
    for (const double cusp :
         chart.houses.cusp_longitudes_deg) {
        if (!std::isfinite(cusp)) {
            return std::unexpected(
                "fixed star cusp phased aspects: "
                "require finite house cusps");
        }
    }
    constexpr double kCuspSpeedStepDays = 0.001;
    const auto cusps_at =
        [&](double delta)
        -> std::expected<HouseCusps, std::string> {
        const auto orientation =
            qizheng::earth_orientation(
                chart.request.jd_ut1 + delta,
                chart.request.jd_tt + delta);
        if (!orientation) {
            return std::unexpected(
                orientation.error());
        }
        const double last =
            qizheng::local_apparent_sidereal_time_deg(
                orientation->gast_deg,
                chart.request.location);
        const bool sunshine_house_system =
            chart.request.options.house_system ==
                qizheng::western::HouseSystem::SunshineTreindl ||
            chart.request.options.house_system ==
                qizheng::western::HouseSystem::SunshineMakransky;
        if (!sunshine_house_system) {
            return qizheng::western::house_cusps(
                chart.request.options.house_system,
                last, orientation->true_obliquity_deg,
                chart.request.location.latitude_deg);
        }
        const auto sun_declination =
            sun_declination_for_cusps(
                provider, chart.request.jd_tdb + delta,
                orientation->true_obliquity_deg);
        if (!sun_declination) {
            return std::unexpected(sun_declination.error());
        }
        return qizheng::western::house_cusps(
            chart.request.options.house_system,
            last, orientation->true_obliquity_deg,
            chart.request.location.latitude_deg,
            *sun_declination);
    };
    const auto before_cusps =
        cusps_at(-kCuspSpeedStepDays);
    if (!before_cusps) {
        return std::unexpected(
            "fixed star cusp phased aspects: " +
            before_cusps.error());
    }
    const auto after_cusps =
        cusps_at(kCuspSpeedStepDays);
    if (!after_cusps) {
        return std::unexpected(
            "fixed star cusp phased aspects: " +
            after_cusps.error());
    }
    const double step_span =
        2.0 * kCuspSpeedStepDays;
    std::array<double, kHouseCount> cusp_speeds{};
    for (std::size_t index = 0;
         index < kHouseCount; ++index) {
        cusp_speeds[index] = std::remainder(
            after_cusps
                    ->cusp_longitudes_deg[index] -
                before_cusps
                    ->cusp_longitudes_deg[index],
            360.0) /
            step_span;
    }
    if (chart.request.options.sidereal.enabled) {
        const auto ayanamsa_before =
            qizheng::ayanamsa_deg(
                chart.request.jd_tt -
                    kCuspSpeedStepDays,
                chart.request.options.sidereal.system,
                chart.request.options.sidereal.kind);
        if (!ayanamsa_before) {
            return std::unexpected(
                "fixed star cusp phased aspects: " +
                ayanamsa_before.error());
        }
        const auto ayanamsa_after =
            qizheng::ayanamsa_deg(
                chart.request.jd_tt +
                    kCuspSpeedStepDays,
                chart.request.options.sidereal.system,
                chart.request.options.sidereal.kind);
        if (!ayanamsa_after) {
            return std::unexpected(
                "fixed star cusp phased aspects: " +
                ayanamsa_after.error());
        }
        const double ayanamsa_speed =
            std::remainder(
                *ayanamsa_after - *ayanamsa_before,
                360.0) /
            step_span;
        for (double& speed : cusp_speeds) {
            speed -= ayanamsa_speed;
        }
    }
    const std::array<double, kHouseCount>
        cusp_longitudes =
            chart.houses.cusp_longitudes_deg;
    FixedStarCuspPhasedAspectSet result;
    result.aspect_orbs = options.aspect_orbs;
    for (std::size_t star_index = 0;
         star_index < kFixedStarCount; ++star_index) {
        const FixedStar star =
            static_cast<FixedStar>(star_index);
        const auto position = fixed_star_position(
            provider, star,
            chart.request.jd_tdb);
        if (!position) {
            return std::unexpected(
                "fixed star cusp phased aspects: " +
                position.error());
        }
        const auto star_before =
            fixed_star_position(
                provider, star,
                chart.request.jd_tdb - 0.5);
        if (!star_before) {
            return std::unexpected(
                "fixed star cusp phased aspects: " +
                star_before.error());
        }
        const auto star_after =
            fixed_star_position(
                provider, star,
                chart.request.jd_tdb + 0.5);
        if (!star_after) {
            return std::unexpected(
                "fixed star cusp phased aspects: " +
                star_after.error());
        }
        const double star_speed =
            std::remainder(
                star_after->ecliptic_longitude_deg -
                    star_before
                        ->ecliptic_longitude_deg,
                360.0);
        for (std::size_t index = 0;
             index < kHouseCount; ++index) {
            const auto match =
                aspect_core::match_aspect(
                    position->ecliptic_longitude_deg,
                    cusp_longitudes[index],
                    options.aspect_orbs);
            if (!match) {
                continue;
            }
            result.aspects.push_back(
                FixedStarCuspPhasedAspect{
                    star,
                    static_cast<std::uint8_t>(
                        index + 1),
                    match->kind,
                    match->exact_angle_deg,
                    match->separation_deg,
                    match->orb_deg,
                    aspect_core::aspect_application(
                        position
                            ->ecliptic_longitude_deg,
                        star_speed,
                        cusp_longitudes[index],
                        cusp_speeds[index],
                        *match)});
        }
    }
    return result;
}

std::expected<FixedStarDeclinationAspectSet, std::string>
fixed_star_declination_aspects(
    const EphemerisProvider& provider, const Chart& chart,
    const FixedStarDeclinationAspectOptions& options) {
    if (!std::isfinite(options.orb_deg) ||
        options.orb_deg < 0.0) {
        return std::unexpected(
            "fixed star declination aspects: orb must be "
            "finite and non-negative");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            "fixed star declination aspects: natal jd_tdb "
            "must be finite");
    }
    const auto positions = declination_positions(chart);
    if (!positions) {
        return std::unexpected(
            "fixed star declination aspects: " +
            positions.error());
    }
    FixedStarDeclinationAspectSet result;
    result.allowed_orb_deg = options.orb_deg;
    for (std::size_t star_index = 0;
         star_index < kFixedStarCount; ++star_index) {
        const FixedStar star =
            static_cast<FixedStar>(star_index);
        const auto position =
            fixed_star_position(
                provider, star,
                chart.request.jd_tdb);
        if (!position) {
            return std::unexpected(
                "fixed star declination aspects: " +
                position.error());
        }
        for (std::size_t point_index = 0;
             point_index < kChartPointCount;
             ++point_index) {
            const DeclinationPosition& point_position =
                positions->positions[point_index];
            const double star_declination =
                position->declination_deg;
            const double point_declination =
                point_position.declination_deg;
            const bool same_hemisphere =
                star_declination * point_declination >= 0.0;
            const DeclinationAspectKind kind =
                same_hemisphere
                    ? DeclinationAspectKind::Parallel
                    : DeclinationAspectKind::
                          Contraparallel;
            const double deviation =
                same_hemisphere
                    ? std::abs(
                          star_declination -
                          point_declination)
                    : std::abs(
                          star_declination +
                          point_declination);
            if (deviation <= options.orb_deg) {
                result.aspects.push_back(
                    FixedStarDeclinationAspect{
                        star,
                        point_position.point,
                        kind,
                        star_declination,
                        point_declination,
                        deviation,
                    });
            }
        }
    }
    return result;
}

std::expected<FixedStarLatitudeAspectSet, std::string>
fixed_star_latitude_aspects(
    const EphemerisProvider& provider, const Chart& chart,
    const FixedStarLatitudeAspectOptions& options) {
    if (!std::isfinite(options.orb_deg) ||
        options.orb_deg < 0.0) {
        return std::unexpected(
            "fixed star latitude aspects: orb must be "
            "finite and non-negative");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            "fixed star latitude aspects: natal jd_tdb "
            "must be finite");
    }
    const auto latitudes = chart_point_latitudes(chart);
    if (!latitudes) {
        return std::unexpected(
            "fixed star latitude aspects: " +
            latitudes.error());
    }
    FixedStarLatitudeAspectSet result;
    result.allowed_orb_deg = options.orb_deg;
    for (std::size_t star_index = 0;
         star_index < kFixedStarCount; ++star_index) {
        const FixedStar star =
            static_cast<FixedStar>(star_index);
        const auto position =
            fixed_star_position(
                provider, star,
                chart.request.jd_tdb);
        if (!position) {
            return std::unexpected(
                "fixed star latitude aspects: " +
                position.error());
        }
        for (std::size_t point_index = 0;
             point_index < kChartPointCount;
             ++point_index) {
            const double star_latitude =
                position->ecliptic_latitude_deg;
            const double point_latitude =
                (*latitudes)[point_index];
            const bool same_hemisphere =
                star_latitude * point_latitude >= 0.0;
            const LatitudeAspectKind kind =
                same_hemisphere
                    ? LatitudeAspectKind::Parallel
                    : LatitudeAspectKind::
                          Contraparallel;
            const double deviation =
                same_hemisphere
                    ? std::abs(
                          star_latitude -
                          point_latitude)
                    : std::abs(
                          star_latitude +
                          point_latitude);
            if (deviation <= options.orb_deg) {
                result.aspects.push_back(
                    FixedStarLatitudeAspect{
                        star,
                        static_cast<ChartPoint>(point_index),
                        kind,
                        star_latitude,
                        point_latitude,
                        deviation,
                    });
            }
        }
    }
    return result;
}

std::expected<FixedStarPairAspectSet, std::string>
fixed_star_pair_aspects(
    const EphemerisProvider& provider, double jd_tdb,
    const FixedStarPairAspectOptions& options) {
    if (const auto valid =
            aspect_core::validate_aspect_orbs(
                options.aspect_orbs);
        !valid) {
        return std::unexpected(
            "fixed star pair aspects: " + valid.error());
    }
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected(
            "fixed star pair aspects: jd_tdb must be "
            "finite");
    }
    std::array<double, kFixedStarCount> longitudes{};
    for (std::size_t index = 0;
         index < kFixedStarCount; ++index) {
        const auto position =
            fixed_star_position(
                provider,
                static_cast<FixedStar>(index),
                jd_tdb);
        if (!position) {
            return std::unexpected(
                "fixed star pair aspects: " +
                position.error());
        }
        longitudes[index] =
            position->ecliptic_longitude_deg;
    }
    FixedStarPairAspectSet result;
    result.aspect_orbs = options.aspect_orbs;
    for (std::size_t first = 0;
         first < kFixedStarCount; ++first) {
        for (std::size_t second = first + 1;
             second < kFixedStarCount; ++second) {
            const auto match =
                aspect_core::match_aspect(
                    longitudes[first],
                    longitudes[second],
                    options.aspect_orbs);
            if (!match) {
                continue;
            }
            result.aspects.push_back(
                FixedStarPairAspect{
                    static_cast<FixedStar>(first),
                    static_cast<FixedStar>(second),
                    match->kind,
                    match->exact_angle_deg,
                    match->separation_deg,
                    match->orb_deg});
        }
    }
    return result;
}

std::expected<FixedStarPairPhasedAspectSet, std::string>
fixed_star_pair_phased_aspects(
    const EphemerisProvider& provider, double jd_tdb,
    const FixedStarPairPhasedAspectOptions& options) {
    if (const auto valid =
            aspect_core::validate_aspect_orbs(
                options.aspect_orbs);
        !valid) {
        return std::unexpected(
            "fixed star pair phased aspects: " +
            valid.error());
    }
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected(
            "fixed star pair phased aspects: jd_tdb "
            "must be finite");
    }
    std::array<double, kFixedStarCount> longitudes{};
    std::array<double, kFixedStarCount> speeds{};
    for (std::size_t index = 0;
         index < kFixedStarCount; ++index) {
        const FixedStar star =
            static_cast<FixedStar>(index);
        const auto position =
            fixed_star_position(provider, star,
                                jd_tdb);
        if (!position) {
            return std::unexpected(
                "fixed star pair phased aspects: " +
                position.error());
        }
        const auto before =
            fixed_star_position(provider, star,
                                jd_tdb - 0.5);
        if (!before) {
            return std::unexpected(
                "fixed star pair phased aspects: " +
                before.error());
        }
        const auto after =
            fixed_star_position(provider, star,
                                jd_tdb + 0.5);
        if (!after) {
            return std::unexpected(
                "fixed star pair phased aspects: " +
                after.error());
        }
        longitudes[index] =
            position->ecliptic_longitude_deg;
        speeds[index] = std::remainder(
            after->ecliptic_longitude_deg -
                before->ecliptic_longitude_deg,
            360.0);
    }
    FixedStarPairPhasedAspectSet result;
    result.aspect_orbs = options.aspect_orbs;
    for (std::size_t first = 0;
         first < kFixedStarCount; ++first) {
        for (std::size_t second = first + 1;
             second < kFixedStarCount; ++second) {
            const auto match =
                aspect_core::match_aspect(
                    longitudes[first], longitudes[second],
                    options.aspect_orbs);
            if (!match) {
                continue;
            }
            result.aspects.push_back(
                FixedStarPairPhasedAspect{
                    static_cast<FixedStar>(first),
                    static_cast<FixedStar>(second),
                    match->kind,
                    match->exact_angle_deg,
                    match->separation_deg,
                    match->orb_deg,
                    aspect_core::aspect_application(
                        longitudes[first], speeds[first],
                        longitudes[second],
                        speeds[second], *match)});
        }
    }
    return result;
}

std::expected<FixedStarPairDeclinationAspectSet, std::string>
fixed_star_pair_declination_aspects(
    const EphemerisProvider& provider, double jd_tdb,
    const FixedStarPairDeclinationAspectOptions& options) {
    if (!std::isfinite(options.orb_deg) ||
        options.orb_deg < 0.0) {
        return std::unexpected(
            "fixed star pair declination aspects: orb "
            "must be finite and non-negative");
    }
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected(
            "fixed star pair declination aspects: jd_tdb "
            "must be finite");
    }
    std::array<double, kFixedStarCount> declinations{};
    for (std::size_t index = 0;
         index < kFixedStarCount; ++index) {
        const auto position =
            fixed_star_position(
                provider,
                static_cast<FixedStar>(index),
                jd_tdb);
        if (!position) {
            return std::unexpected(
                "fixed star pair declination aspects: " +
                position.error());
        }
        declinations[index] =
            position->declination_deg;
    }
    FixedStarPairDeclinationAspectSet result;
    result.allowed_orb_deg = options.orb_deg;
    for (std::size_t first = 0;
         first < kFixedStarCount; ++first) {
        for (std::size_t second = first + 1;
             second < kFixedStarCount; ++second) {
            const double first_declination =
                declinations[first];
            const double second_declination =
                declinations[second];
            const bool same_hemisphere =
                first_declination *
                    second_declination >=
                0.0;
            const DeclinationAspectKind kind =
                same_hemisphere
                    ? DeclinationAspectKind::Parallel
                    : DeclinationAspectKind::
                          Contraparallel;
            const double deviation =
                same_hemisphere
                    ? std::abs(
                          first_declination -
                          second_declination)
                    : std::abs(
                          first_declination +
                          second_declination);
            if (deviation <= options.orb_deg) {
                result.aspects.push_back(
                    FixedStarPairDeclinationAspect{
                        static_cast<FixedStar>(first),
                        static_cast<FixedStar>(second),
                        kind,
                        first_declination,
                        second_declination,
                        deviation,
                    });
            }
        }
    }
    return result;
}

std::expected<FixedStarPairLatitudeAspectSet, std::string>
fixed_star_pair_latitude_aspects(
    const EphemerisProvider& provider, double jd_tdb,
    const FixedStarPairLatitudeAspectOptions& options) {
    if (!std::isfinite(options.orb_deg) ||
        options.orb_deg < 0.0) {
        return std::unexpected(
            "fixed star pair latitude aspects: orb must "
            "be finite and non-negative");
    }
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected(
            "fixed star pair latitude aspects: jd_tdb "
            "must be finite");
    }
    std::array<double, kFixedStarCount> latitudes{};
    for (std::size_t index = 0;
         index < kFixedStarCount; ++index) {
        const auto position =
            fixed_star_position(
                provider,
                static_cast<FixedStar>(index),
                jd_tdb);
        if (!position) {
            return std::unexpected(
                "fixed star pair latitude aspects: " +
                position.error());
        }
        latitudes[index] =
            position->ecliptic_latitude_deg;
    }
    FixedStarPairLatitudeAspectSet result;
    result.allowed_orb_deg = options.orb_deg;
    for (std::size_t first = 0;
         first < kFixedStarCount; ++first) {
        for (std::size_t second = first + 1;
             second < kFixedStarCount; ++second) {
            const double first_latitude =
                latitudes[first];
            const double second_latitude =
                latitudes[second];
            const bool same_hemisphere =
                first_latitude *
                    second_latitude >=
                0.0;
            const LatitudeAspectKind kind =
                same_hemisphere
                    ? LatitudeAspectKind::Parallel
                    : LatitudeAspectKind::
                          Contraparallel;
            const double deviation =
                same_hemisphere
                    ? std::abs(
                          first_latitude -
                          second_latitude)
                    : std::abs(
                          first_latitude +
                          second_latitude);
            if (deviation <= options.orb_deg) {
                result.aspects.push_back(
                    FixedStarPairLatitudeAspect{
                        static_cast<FixedStar>(first),
                        static_cast<FixedStar>(second),
                        kind,
                        first_latitude,
                        second_latitude,
                        deviation,
                    });
            }
        }
    }
    return result;
}

std::expected<FixedStarRiseSetResult, std::string>
fixed_star_rise_set_events(
    const EphemerisProvider& provider, FixedStar star,
    double start_jd_tdb, double end_jd_tdb,
    const GeoLocation& location,
    const RiseSetOptions& options) {
    const std::size_t index =
        static_cast<std::size_t>(star);
    if (index >= kFixedStarTable.size()) {
        return std::unexpected(
            "fixed star rise/set: invalid star");
    }
    if (!std::isfinite(start_jd_tdb) ||
        !std::isfinite(end_jd_tdb)) {
        return std::unexpected(
            "fixed star rise/set search requires finite "
            "start and end");
    }
    if (!(start_jd_tdb < end_jd_tdb)) {
        return std::unexpected(
            "fixed star rise/set search end must be after "
            "start");
    }
    constexpr double kMaxWindowDays = 32.0;
    if (end_jd_tdb - start_jd_tdb > kMaxWindowDays) {
        return std::unexpected(
            "fixed star rise/set search window must be at "
            "most 32 days");
    }
    if (!std::isfinite(location.longitude_deg) ||
        !valid_latitude(location.latitude_deg)) {
        return std::unexpected(
            "fixed star rise/set search requires a valid "
            "geographic location");
    }
    if (options.rise_altitude_deg) {
        const double altitude = *options.rise_altitude_deg;
        if (!std::isfinite(altitude) || altitude <= -90.0 ||
            altitude >= 90.0) {
            return std::unexpected(
                "fixed star rise/set altitude must be finite "
                "and between -90 and 90 degrees");
        }
    }
    constexpr double kStandardRefractionDeg = 0.5667;
    const double threshold_deg =
        options.rise_altitude_deg.value_or(
            -kStandardRefractionDeg);
    const auto sample_at =
        [&](double jd_tdb)
        -> std::expected<rise_set_core::RiseSetSample,
                         std::string> {
        const auto position =
            fixed_star_position(provider, star, jd_tdb);
        if (!position) {
            return std::unexpected(
                "fixed star rise/set position: " +
                position.error());
        }
        const auto tt = tt_jd_from_tdb(jd_tdb);
        if (!tt) {
            return std::unexpected(
                "fixed star rise/set time: " + tt.error());
        }
        const auto ut1 = ut1_jd_from_tdb(jd_tdb);
        if (!ut1) {
            return std::unexpected(
                "fixed star rise/set time: " + ut1.error());
        }
        const auto orientation =
            earth_orientation(*ut1, *tt);
        if (!orientation) {
            return std::unexpected(
                "fixed star rise/set orientation: " +
                orientation.error());
        }
        const double local_sidereal =
            local_apparent_sidereal_time_deg(
                orientation->gast_deg, location);
        const double hour_angle = std::remainder(
            local_sidereal -
                position->right_ascension_deg,
            360.0);
        const double hour_angle_rad =
            hour_angle * kPi / 180.0;
        const double latitude_rad =
            location.latitude_deg * kPi / 180.0;
        const double declination_rad =
            position->declination_deg * kPi / 180.0;
        const double altitude = std::asin(std::clamp(
            std::sin(latitude_rad) *
                    std::sin(declination_rad) +
                std::cos(latitude_rad) *
                    std::cos(declination_rad) *
                    std::cos(hour_angle_rad),
            -1.0, 1.0)) *
            180.0 / kPi;
        return rise_set_core::RiseSetSample{
            altitude,
            threshold_deg,
            hour_angle,
            std::remainder(hour_angle - 180.0, 360.0)};
    };
    const auto search =
        rise_set_core::search_rise_set_events(
            start_jd_tdb, end_jd_tdb, sample_at);
    if (!search) {
        return std::unexpected(search.error());
    }
    FixedStarRiseSetResult result;
    result.star = star;
    result.start_jd_tdb = start_jd_tdb;
    result.end_jd_tdb = end_jd_tdb;
    result.window_state = search->window_state;
    result.events = std::move(search->events);
    return result;
}

namespace {

struct HeliacalSunSample {
    double altitude_deg = 0.0;
    double hour_angle_deg = 0.0;
};

[[nodiscard]] std::expected<HeliacalSunSample, std::string>
heliacal_sun_sample(const EphemerisProvider& provider,
                    double jd_tdb,
                    const GeoLocation& location) {
    const auto tt = qizheng::tt_jd_from_tdb(jd_tdb);
    if (!tt) {
        return std::unexpected(
            "heliacal events: " + tt.error());
    }
    const auto ut1 = qizheng::ut1_jd_from_tdb(jd_tdb);
    if (!ut1) {
        return std::unexpected(
            "heliacal events: " + ut1.error());
    }
    const auto orientation =
        qizheng::earth_orientation(*ut1, *tt);
    if (!orientation) {
        return std::unexpected(
            "heliacal events: " + orientation.error());
    }
    if (!std::isfinite(orientation->gast_deg) ||
        !std::isfinite(
            orientation->true_obliquity_deg) ||
        orientation->true_obliquity_deg <= 0.0 ||
        orientation->true_obliquity_deg >= 90.0) {
        return std::unexpected(
            "heliacal events: invalid earth orientation");
    }
    const auto sun =
        provider.apparent_geocentric_ecliptic(
            Body::Sun, jd_tdb);
    if (!sun) {
        return std::unexpected(
            "heliacal events: " + sun.error());
    }
    if (!std::isfinite(sun->longitude_deg) ||
        !std::isfinite(sun->latitude_deg)) {
        return std::unexpected(
            "heliacal events: non-finite sun coordinates");
    }
    const double eps =
        orientation->true_obliquity_deg * kPi / 180.0;
    const double lon = sun->longitude_deg * kPi / 180.0;
    const double lat = sun->latitude_deg * kPi / 180.0;
    const double ra = std::atan2(
        std::sin(lon) * std::cos(eps) -
            std::tan(lat) * std::sin(eps),
        std::cos(lon));
    const double dec = std::asin(std::clamp(
        std::sin(lat) * std::cos(eps) +
            std::cos(lat) * std::sin(eps) *
                std::sin(lon),
        -1.0, 1.0));
    const double last =
        qizheng::local_apparent_sidereal_time_deg(
            orientation->gast_deg, location);
    double hour_angle =
        std::remainder(last - ra * 180.0 / kPi, 360.0);
    if (hour_angle <= -180.0) {
        hour_angle += 360.0;
    }
    const double latitude =
        location.latitude_deg * kPi / 180.0;
    const double altitude = std::asin(std::clamp(
        std::sin(latitude) * std::sin(dec) +
            std::cos(latitude) * std::cos(dec) *
                std::cos(hour_angle * kPi / 180.0),
        -1.0, 1.0)) * 180.0 / kPi;
    return HeliacalSunSample{altitude, hour_angle};
}

}  // namespace

std::expected<HeliacalEventSet, std::string>
heliacal_events(const EphemerisProvider& provider,
                FixedStar star, double start_jd_tdb,
                double end_jd_tdb,
                const GeoLocation& location,
                const HeliacalOptions& options) {
    constexpr std::string_view kContext = "heliacal events";
    if (!std::isfinite(start_jd_tdb) ||
        !std::isfinite(end_jd_tdb)) {
        return std::unexpected(
            std::string(kContext) +
            ": start and end jd_tdb must be finite");
    }
    if (!(start_jd_tdb < end_jd_tdb)) {
        return std::unexpected(
            std::string(kContext) +
            ": end jd_tdb must be after start");
    }
    if (end_jd_tdb - start_jd_tdb > 366.0) {
        return std::unexpected(
            std::string(kContext) +
            ": window must be at most 366 days");
    }
    const std::size_t star_index =
        static_cast<std::size_t>(star);
    if (star_index >= kFixedStarTable.size()) {
        return std::unexpected(
            std::string(kContext) + ": invalid star");
    }
    if (!valid_latitude(location.latitude_deg) ||
        !std::isfinite(location.longitude_deg)) {
        return std::unexpected(
            std::string(kContext) +
            ": invalid geographic location");
    }
    if (!std::isfinite(options.sun_altitude_deg) ||
        options.sun_altitude_deg <= -90.0 ||
        options.sun_altitude_deg >= 90.0) {
        return std::unexpected(
            std::string(kContext) +
            ": sun altitude must be finite and in "
            "(-90, 90)");
    }
    RiseSetOptions rise_options;
    if (options.star_altitude_deg) {
        if (!std::isfinite(
                *options.star_altitude_deg) ||
            *options.star_altitude_deg <= -90.0 ||
            *options.star_altitude_deg >= 90.0) {
            return std::unexpected(
                std::string(kContext) +
                ": star altitude must be finite and in "
                "(-90, 90)");
        }
        rise_options.rise_altitude_deg =
            *options.star_altitude_deg;
    }
    std::vector<RiseSetEvent> rises;
    std::vector<RiseSetEvent> sets;
    double chunk_start = start_jd_tdb;
    while (chunk_start < end_jd_tdb) {
        const double chunk_end =
            std::min(end_jd_tdb, chunk_start + 31.0);
        const auto chunk =
            fixed_star_rise_set_events(
                provider, star, chunk_start,
                chunk_end, location, rise_options);
        if (!chunk) {
            return std::unexpected(
                std::string(kContext) + ": " +
                chunk.error());
        }
        for (const auto& event : chunk->events) {
            if (event.kind == RiseSetEventKind::Rise) {
                rises.push_back(event);
            } else if (event.kind ==
                       RiseSetEventKind::Set) {
                sets.push_back(event);
            }
        }
        if (chunk_end >= end_jd_tdb) {
            break;
        }
        chunk_start = chunk_end - 1.0;
    }
    const auto normalize_events =
        [](std::vector<RiseSetEvent>& events) {
            std::sort(
                events.begin(), events.end(),
                [](const RiseSetEvent& left,
                   const RiseSetEvent& right) {
                    return left.jd_tdb < right.jd_tdb;
                });
            std::vector<RiseSetEvent> unique;
            unique.reserve(events.size());
            for (const auto& event : events) {
                if (unique.empty() ||
                    std::abs(
                        event.jd_tdb -
                        unique.back().jd_tdb) > 1e-5) {
                    unique.push_back(event);
                }
            }
            events = std::move(unique);
        };
    normalize_events(rises);
    normalize_events(sets);
    std::vector<HeliacalSunSample> rise_samples;
    rise_samples.reserve(rises.size());
    for (const auto& event : rises) {
        const auto sample = heliacal_sun_sample(
            provider, event.jd_tdb, location);
        if (!sample) {
            return std::unexpected(sample.error());
        }
        rise_samples.push_back(*sample);
    }
    std::vector<HeliacalSunSample> set_samples;
    set_samples.reserve(sets.size());
    for (const auto& event : sets) {
        const auto sample = heliacal_sun_sample(
            provider, event.jd_tdb, location);
        if (!sample) {
            return std::unexpected(sample.error());
        }
        set_samples.push_back(*sample);
    }
    const auto visible =
        [&](const HeliacalSunSample& sample,
            bool morning) {
            if (sample.altitude_deg >
                options.sun_altitude_deg) {
                return false;
            }
            return morning
                       ? sample.hour_angle_deg < 0.0
                       : sample.hour_angle_deg > 0.0;
        };
    std::vector<HeliacalEvent> events;
    bool have_previous = false;
    bool previous_visible = false;
    for (std::size_t index = 0;
         index < rises.size(); ++index) {
        const bool current =
            visible(rise_samples[index], true);
        if (have_previous && !previous_visible &&
            current) {
            events.push_back(HeliacalEvent{
                star,
                HeliacalEventKind::HeliacalRising,
                rises[index].jd_tdb,
                rise_samples[index].altitude_deg,
                rise_samples[index].hour_angle_deg,
            });
        }
        previous_visible = current;
        have_previous = true;
    }
    for (std::size_t index = 0;
         index < sets.size(); ++index) {
        const bool current =
            visible(set_samples[index], false);
        if (index + 1 < sets.size()) {
            const bool next = visible(
                set_samples[index + 1], false);
            if (current && !next) {
                events.push_back(HeliacalEvent{
                    star,
                    HeliacalEventKind::HeliacalSetting,
                    sets[index].jd_tdb,
                    set_samples[index].altitude_deg,
                    set_samples[index].hour_angle_deg,
                });
            }
        }
    }
    std::sort(
        events.begin(), events.end(),
        [](const HeliacalEvent& left,
           const HeliacalEvent& right) {
            return left.jd_tdb < right.jd_tdb;
        });
    HeliacalEventSet result;
    result.star = star;
    result.start_jd_tdb = start_jd_tdb;
    result.end_jd_tdb = end_jd_tdb;
    result.events = std::move(events);
    return result;
}

namespace {

[[nodiscard]] std::expected<double, std::string>
heliacal_longitude_difference(
    const EphemerisProvider& provider, FixedStar star,
    double jd_tdb) {
    const auto star_position =
        fixed_star_position(provider, star, jd_tdb);
    if (!star_position) {
        return std::unexpected(
            "heliacal conjunction: " +
            star_position.error());
    }
    const auto sun =
        provider.apparent_geocentric_ecliptic(
            Body::Sun, jd_tdb);
    if (!sun) {
        return std::unexpected(
            "heliacal conjunction: " + sun.error());
    }
    if (!std::isfinite(
            star_position->ecliptic_longitude_deg) ||
        !std::isfinite(sun->longitude_deg)) {
        return std::unexpected(
            "heliacal conjunction: non-finite longitude");
    }
    return std::remainder(
        star_position->ecliptic_longitude_deg -
            sun->longitude_deg,
        360.0);
}

}  // namespace

std::expected<HeliacalConjunctionSet, std::string>
heliacal_conjunctions(const EphemerisProvider& provider,
                      FixedStar star, double start_jd_tdb,
                      double end_jd_tdb) {
    constexpr std::string_view kContext =
        "heliacal conjunction";
    if (!std::isfinite(start_jd_tdb) ||
        !std::isfinite(end_jd_tdb)) {
        return std::unexpected(
            std::string(kContext) +
            ": start and end jd_tdb must be finite");
    }
    if (!(start_jd_tdb < end_jd_tdb)) {
        return std::unexpected(
            std::string(kContext) +
            ": end jd_tdb must be after start");
    }
    if (end_jd_tdb - start_jd_tdb > 366.0) {
        return std::unexpected(
            std::string(kContext) +
            ": window must be at most 366 days");
    }
    if (static_cast<std::size_t>(star) >=
        kFixedStarTable.size()) {
        return std::unexpected(
            std::string(kContext) + ": invalid star");
    }
    HeliacalConjunctionSet result;
    result.star = star;
    result.start_jd_tdb = start_jd_tdb;
    result.end_jd_tdb = end_jd_tdb;
    double previous_jd = start_jd_tdb;
    auto previous = heliacal_longitude_difference(
        provider, star, previous_jd);
    if (!previous) {
        return std::unexpected(previous.error());
    }
    double current_jd = start_jd_tdb;
    while (current_jd < end_jd_tdb) {
        const double next_jd =
            std::min(end_jd_tdb, current_jd + 1.0);
        const auto next =
            heliacal_longitude_difference(
                provider, star, next_jd);
        if (!next) {
            return std::unexpected(next.error());
        }
        const bool near_zero =
            std::abs(*previous) < 90.0 &&
            std::abs(*next) < 90.0;
        bool found = false;
        double root = 0.0;
        if (*previous == 0.0) {
            root = previous_jd;
            found = true;
        } else if (*previous > 0.0 &&
                   *next <= 0.0 && near_zero) {
            double left = previous_jd;
            double right = next_jd;
            for (int iteration = 0;
                 iteration < 60; ++iteration) {
                const double middle =
                    0.5 * (left + right);
                const auto value =
                    heliacal_longitude_difference(
                        provider, star, middle);
                if (!value) {
                    return std::unexpected(
                        value.error());
                }
                if (*value > 0.0) {
                    left = middle;
                } else {
                    right = middle;
                }
            }
            root = 0.5 * (left + right);
            found = true;
        }
        if (found) {
            const auto star_position =
                fixed_star_position(
                    provider, star, root);
            if (!star_position) {
                return std::unexpected(
                    std::string(kContext) + ": " +
                    star_position.error());
            }
            const auto separation =
                heliacal_longitude_difference(
                    provider, star, root);
            if (!separation) {
                return std::unexpected(
                    separation.error());
            }
            result.events.push_back(
                HeliacalConjunction{
                    star,
                    root,
                    normalize_degrees(
                        star_position
                            ->ecliptic_longitude_deg),
                    *separation,
                });
        }
        previous_jd = next_jd;
        previous = next;
        current_jd = next_jd;
    }
    return result;
}

std::expected<PrimaryDirectionStarSet, std::string>
primary_directions_to_fixed_stars(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options,
    const FixedStarPositionOptions& star_options) {
    constexpr std::string_view kFeature =
        "primary directions to fixed stars";
    const auto angles = primary_directions(chart, options);
    if (!angles) {
        return std::unexpected(
            std::string(kFeature) + ": " + angles.error());
    }
    const double ramc = angles->ramc_deg;
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    const double latitude_radians =
        chart.request.location.latitude_deg * kPi / 180.0;
    const double tan_latitude = std::tan(latitude_radians);
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;

    struct SemiArc {
        double semi_arc = 0.0;
        double meridian_distance = 0.0;
    };
    const auto semi_arc_for =
        [&](double longitude_deg, double latitude_deg)
        -> std::expected<SemiArc, std::string> {
        const double longitude_rad =
            longitude_deg * kPi / 180.0;
        const double latitude_rad =
            latitude_deg * kPi / 180.0;
        const double obliquity_rad =
            obliquity * kPi / 180.0;
        const double cos_latitude = std::cos(latitude_rad);
        const double sin_latitude = std::sin(latitude_rad);
        const double x =
            cos_latitude * std::cos(longitude_rad);
        const double y =
            cos_latitude * std::sin(longitude_rad) *
                std::cos(obliquity_rad) -
            sin_latitude * std::sin(obliquity_rad);
        const double z =
            cos_latitude * std::sin(longitude_rad) *
                std::sin(obliquity_rad) +
            sin_latitude * std::cos(obliquity_rad);
        const double right_ascension =
            normalize_degrees(
                std::atan2(y, x) * 180.0 / kPi);
        const double declination_deg =
            std::asin(std::clamp(z, -1.0, 1.0)) *
            180.0 / kPi;
        if (std::abs(declination_deg) >=
            90.0 - 1e-12) {
            return std::unexpected(
                "cannot compute an ascensional difference at "
                "a celestial pole");
        }
        const double declination_radians =
            declination_deg * kPi / 180.0;
        const double argument =
            tan_latitude * std::tan(declination_radians);
        if (!std::isfinite(argument) ||
            argument < -1.0 - 1e-12 ||
            argument > 1.0 + 1e-12) {
            return std::unexpected(
                "cannot compute an ascensional difference at "
                "the natal latitude");
        }
        const double ascensional_difference =
            std::asin(std::clamp(argument, -1.0, 1.0)) *
            180.0 / kPi;
        const double diurnal_semi_arc =
            90.0 + ascensional_difference;
        const double nocturnal_semi_arc =
            90.0 - ascensional_difference;
        double hour_angle =
            std::fmod(ramc - right_ascension, 360.0);
        if (hour_angle < 0.0) {
            hour_angle += 360.0;
        }
        if (hour_angle > 180.0) {
            hour_angle -= 360.0;
        }
        const bool upper =
            std::abs(hour_angle) < diurnal_semi_arc;
        const double semi_arc =
            upper ? diurnal_semi_arc : nocturnal_semi_arc;
        double meridian_distance =
            upper ? std::abs(hour_angle)
                  : 180.0 - std::abs(hour_angle);
        if (!(semi_arc > 1e-9) ||
            !std::isfinite(semi_arc) ||
            !std::isfinite(meridian_distance) ||
            meridian_distance < -1e-9 ||
            meridian_distance > semi_arc + 1e-9) {
            return std::unexpected(
                "cannot compute a proportional semi-arc at the "
                "natal latitude");
        }
        if (meridian_distance < 0.0) {
            meridian_distance = 0.0;
        }
        if (meridian_distance > semi_arc) {
            meridian_distance = semi_arc;
        }
        return SemiArc{semi_arc, meridian_distance};
    };

    std::array<SemiArc, kBodyCount> body_arcs{};
    const auto find_body =
        [&chart](Body body) -> const BodyPosition* {
        for (const BodyPosition& position : chart.bodies) {
            if (position.body == body) {
                return &position;
            }
        }
        return nullptr;
    };
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position =
            find_body(body);
        if (position == nullptr) {
            return std::unexpected(
                std::string(kFeature) +
                " requires all ten body positions");
        }
        const double latitude =
            in_zodiaco
                ? 0.0
                : position->ecliptic.latitude_deg;
        const auto derived = semi_arc_for(
            position->ecliptic.longitude_deg, latitude);
        if (!derived) {
            return std::unexpected(
                std::string(kFeature) + " for " +
                std::string(qizheng::body_name(body)) + ": " +
                derived.error());
        }
        body_arcs[index] = *derived;
    }

    struct StarArc {
        FixedStar star = FixedStar::Sirius;
        SemiArc arc{};
    };
    std::vector<StarArc> star_arcs;
    star_arcs.reserve(kFixedStarCount);
    for (std::size_t index = 0;
         index < kFixedStarCount; ++index) {
        const FixedStar star =
            static_cast<FixedStar>(index);
        const auto position = fixed_star_position(
            provider, star, chart.request.jd_tdb,
            star_options);
        if (!position) {
            return std::unexpected(
                std::string(kFeature) + " for " +
                std::string(fixed_star_name(star)) + ": " +
                position.error());
        }
        const double longitude =
            position->ecliptic_longitude_deg;
        const double latitude =
            in_zodiaco
                ? 0.0
                : position->ecliptic_latitude_deg;
        if (!std::isfinite(longitude) ||
            !std::isfinite(latitude) ||
            latitude < -90.0 || latitude > 90.0) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite ecliptic coordinates for " +
                std::string(fixed_star_name(star)));
        }
        const auto derived =
            semi_arc_for(longitude, latitude);
        if (!derived) {
            // A star that cannot rise/set at the natal latitude (for
            // example a far-southern star at a northern location) has
            // no proportional semi-arc and is not a direction point.
            continue;
        }
        star_arcs.push_back(StarArc{star, *derived});
    }

    const auto clean_arc = [](double arc) {
        if (arc < 1e-9 || arc > 360.0 - 1e-9) {
            return 0.0;
        }
        return arc;
    };

    PrimaryDirectionStarSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(kBodyCount * kFixedStarCount);
    for (std::size_t body_index = 0;
         body_index < kBodyCount; ++body_index) {
        const SemiArc& body_arc = body_arcs[body_index];
        const Body body = kBodyOrder[body_index];
        for (const StarArc& star_entry : star_arcs) {
            const SemiArc& star_arc = star_entry.arc;
            double direct_arc = clean_arc(std::abs(
                star_arc.meridian_distance -
                star_arc.semi_arc *
                    (body_arc.meridian_distance /
                     body_arc.semi_arc)));
            double converse_arc = clean_arc(std::abs(
                body_arc.meridian_distance -
                body_arc.semi_arc *
                    (star_arc.meridian_distance /
                     star_arc.semi_arc)));
            const double direct_years =
                direct_arc / options.arc_deg_per_year;
            const double converse_years =
                converse_arc == 0.0
                    ? 0.0
                    : -converse_arc /
                          options.arc_deg_per_year;
            const double direct_jd =
                chart.request.jd_tdb +
                direct_years * options.year_days;
            const double converse_jd =
                chart.request.jd_tdb +
                converse_years * options.year_days;
            if (!std::isfinite(direct_arc) ||
                !std::isfinite(converse_arc) ||
                !std::isfinite(direct_years) ||
                !std::isfinite(converse_years) ||
                !std::isfinite(direct_jd) ||
                !std::isfinite(converse_jd)) {
                return std::unexpected(
                    std::string(kFeature) +
                    " produces a non-finite direction or date");
            }
            result.directions.push_back(
                PrimaryDirectionStar{
                    body,
                    star_entry.star,
                    direct_arc,
                    converse_arc,
                    direct_years,
                    converse_years,
                    direct_jd,
                    converse_jd,
                });
        }
    }
    return result;
}

std::expected<PrimaryDirectionRegiomontanusStarSet, std::string>
primary_directions_to_fixed_stars_regiomontanus(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options,
    const FixedStarPositionOptions& star_options) {
    constexpr std::string_view kFeature =
        "Regiomontanus primary directions to fixed stars";
    const auto message = [&](const std::string& detail) {
        return std::string(kFeature) + " " + detail;
    };
    const auto angles = primary_directions(chart, options);
    if (!angles) {
        return std::unexpected(message(angles.error()));
    }
    const double ramc = angles->ramc_deg;
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    const double geographic_latitude =
        chart.request.location.latitude_deg;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;

    struct RegiomontanusStarPoint {
        double right_ascension_deg = 0.0;
        double declination_deg = 0.0;
        double pole_deg = 0.0;
    };
    const auto point_from_ecliptic =
        [&](double longitude_deg, double latitude_deg)
        -> std::optional<RegiomontanusStarPoint> {
        const double longitude =
            longitude_deg * kPi / 180.0;
        const double latitude =
            latitude_deg * kPi / 180.0;
        const double epsilon =
            obliquity * kPi / 180.0;
        const double cos_latitude = std::cos(latitude);
        const double sin_latitude = std::sin(latitude);
        const double x =
            cos_latitude * std::cos(longitude);
        const double y =
            cos_latitude * std::sin(longitude) *
                std::cos(epsilon) -
            sin_latitude * std::sin(epsilon);
        const double z =
            cos_latitude * std::sin(longitude) *
                std::sin(epsilon) +
            sin_latitude * std::cos(epsilon);
        const double right_ascension =
            normalize_degrees(
                std::atan2(y, x) * 180.0 / kPi);
        const double declination =
            std::asin(std::clamp(z, -1.0, 1.0)) *
            180.0 / kPi;
        if (std::abs(declination) >=
            90.0 - 1e-12) {
            return std::nullopt;
        }
        const double phi =
            geographic_latitude * kPi / 180.0;
        const double theta = ramc * kPi / 180.0;
        const double alpha =
            right_ascension * kPi / 180.0;
        const double delta =
            declination * kPi / 180.0;
        const double sx = std::sin(phi) * std::cos(theta);
        const double sy = std::sin(phi) * std::sin(theta);
        const double sz = -std::cos(phi);
        const double px = std::cos(delta) * std::cos(alpha);
        const double py = std::cos(delta) * std::sin(alpha);
        const double pz = std::sin(delta);
        const double qx = sy * pz - sz * py;
        const double qy = sz * px - sx * pz;
        const double qz = sx * py - sy * px;
        const double norm =
            std::sqrt(qx * qx + qy * qy + qz * qz);
        if (!std::isfinite(norm) || norm <= 1e-12) {
            return std::nullopt;
        }
        const double pole =
            std::asin(std::clamp(qz / norm, -1.0, 1.0)) *
            180.0 / kPi;
        if (!std::isfinite(pole)) {
            return std::nullopt;
        }
        return RegiomontanusStarPoint{
            right_ascension, declination, pole};
    };
    const auto oblique_ascension =
        [&](const RegiomontanusStarPoint& point,
            double pole_deg) -> std::optional<double> {
        const double argument =
            std::tan(pole_deg * kPi / 180.0) *
            std::tan(point.declination_deg * kPi / 180.0);
        if (!std::isfinite(argument) ||
            argument < -1.0 - 1e-12 ||
            argument > 1.0 + 1e-12) {
            return std::nullopt;
        }
        const double ascensional_difference =
            std::asin(std::clamp(argument, -1.0, 1.0)) *
            180.0 / kPi;
        return normalize_degrees(
            point.right_ascension_deg -
            ascensional_difference);
    };

    std::array<RegiomontanusStarPoint, kBodyCount> bodies{};
    std::array<double, kBodyCount> body_self_w{};
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position = nullptr;
        for (const BodyPosition& candidate : chart.bodies) {
            if (candidate.body == body) {
                position = &candidate;
                break;
            }
        }
        if (position == nullptr) {
            return std::unexpected(message(
                "requires all ten body positions"));
        }
        const double longitude =
            position->ecliptic.longitude_deg;
        const double latitude =
            in_zodiaco
                ? 0.0
                : position->ecliptic.latitude_deg;
        if (!std::isfinite(longitude) ||
            (!in_zodiaco && !std::isfinite(latitude))) {
            return std::unexpected(message(
                "requires finite ecliptic coordinates for all ten "
                "bodies"));
        }
        const auto point = point_from_ecliptic(
            longitude, latitude);
        if (!point) {
            return std::unexpected(message(
                "cannot define a Regiomontanus position circle for " +
                std::string(qizheng::body_name(body))));
        }
        bodies[index] = *point;
        const auto self_w = oblique_ascension(
            *point, point->pole_deg);
        if (!self_w) {
            return std::unexpected(message(
                "cannot compute an oblique ascension for " +
                std::string(qizheng::body_name(body)) +
                " under the Regiomontanus pole of " +
                std::string(qizheng::body_name(body))));
        }
        body_self_w[index] = *self_w;
    }

    struct StarEntry {
        FixedStar star = FixedStar::Sirius;
        RegiomontanusStarPoint point{};
        double self_w = 0.0;
    };
    std::vector<StarEntry> stars;
    stars.reserve(kFixedStarCount);
    for (std::size_t index = 0;
         index < kFixedStarCount; ++index) {
        const FixedStar star =
            static_cast<FixedStar>(index);
        const auto position = fixed_star_position(
            provider, star, chart.request.jd_tdb,
            star_options);
        if (!position) {
            return std::unexpected(message(
                "for " + std::string(fixed_star_name(star)) +
                ": " + position.error()));
        }
        const double longitude =
            position->ecliptic_longitude_deg;
        const double latitude =
            in_zodiaco
                ? 0.0
                : position->ecliptic_latitude_deg;
        if (!std::isfinite(longitude) ||
            !std::isfinite(latitude) ||
            latitude < -90.0 || latitude > 90.0) {
            return std::unexpected(message(
                "requires finite ecliptic coordinates for " +
                std::string(fixed_star_name(star))));
        }
        const auto point =
            point_from_ecliptic(longitude, latitude);
        if (!point) {
            continue;
        }
        const auto self_w = oblique_ascension(
            *point, point->pole_deg);
        if (!self_w) {
            continue;
        }
        stars.push_back(
            StarEntry{star, *point, *self_w});
    }

    PrimaryDirectionRegiomontanusStarSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(
        kBodyCount * stars.size());
    for (std::size_t body_index = 0;
         body_index < kBodyCount; ++body_index) {
        const Body body = kBodyOrder[body_index];
        for (const StarEntry& star_entry : stars) {
            const auto w_star_under_body = oblique_ascension(
                star_entry.point,
                bodies[body_index].pole_deg);
            if (!w_star_under_body) {
                continue;
            }
            const auto w_body_under_star = oblique_ascension(
                bodies[body_index],
                star_entry.point.pole_deg);
            if (!w_body_under_star) {
                continue;
            }
            double direct_arc = normalize_degrees(
                *w_star_under_body -
                body_self_w[body_index]);
            if (direct_arc < 1e-9 ||
                direct_arc > 360.0 - 1e-9) {
                direct_arc = 0.0;
            }
            double converse_arc = normalize_degrees(
                *w_body_under_star -
                star_entry.self_w);
            if (converse_arc < 1e-9 ||
                converse_arc > 360.0 - 1e-9) {
                converse_arc = 0.0;
            }
            const double direct_years =
                direct_arc / options.arc_deg_per_year;
            const double converse_years =
                converse_arc == 0.0
                    ? 0.0
                    : -converse_arc /
                          options.arc_deg_per_year;
            const double direct_jd =
                chart.request.jd_tdb +
                direct_years * options.year_days;
            const double converse_jd =
                chart.request.jd_tdb +
                converse_years * options.year_days;
            if (!std::isfinite(direct_arc) ||
                !std::isfinite(converse_arc) ||
                !std::isfinite(direct_years) ||
                !std::isfinite(converse_years) ||
                !std::isfinite(direct_jd) ||
                !std::isfinite(converse_jd)) {
                return std::unexpected(message(
                    "produces a non-finite direction or date"));
            }
            result.directions.push_back(
                PrimaryDirectionRegiomontanusStar{
                    body,
                    star_entry.star,
                    direct_arc,
                    converse_arc,
                    direct_years,
                    converse_years,
                    direct_jd,
                    converse_jd,
                });
        }
    }
    return result;
}

std::expected<PrimaryDirectionFromStarSet, std::string>
primary_directions_from_fixed_stars(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options,
    const FixedStarPositionOptions& star_options) {
    constexpr std::string_view kFeature =
        "primary directions from fixed stars";
    if (!std::isfinite(options.arc_deg_per_year) ||
        !(options.arc_deg_per_year > 0.0)) {
        return std::unexpected(
            std::string(kFeature) +
            " arc_deg_per_year must be finite and greater than zero");
    }
    if (!std::isfinite(options.year_days) ||
        !(options.year_days > 0.0)) {
        return std::unexpected(
            std::string(kFeature) +
            " year_days must be finite and greater than zero");
    }
    switch (options.frame) {
        case PrimaryDirectionFrame::InMundo:
        case PrimaryDirectionFrame::InZodiaco:
            break;
        default:
            return std::unexpected(
                std::string(kFeature) + " requires a valid frame");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            std::string(kFeature) + " requires a finite natal TDB");
    }
    if (!std::isfinite(chart.orientation.gast_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a finite Greenwich apparent sidereal time");
    }
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    if (!std::isfinite(obliquity) || !(obliquity > 0.0) ||
        !(obliquity < 90.0)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires true obliquity finite in (0, 90) degrees");
    }
    const double latitude_deg =
        chart.request.location.latitude_deg;
    if (!std::isfinite(latitude_deg) ||
        !(latitude_deg > -90.0) ||
        !(latitude_deg < 90.0) ||
        !std::isfinite(chart.request.location.longitude_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a valid geographic location");
    }
    const double ramc = qizheng::local_apparent_sidereal_time_deg(
        chart.orientation.gast_deg, chart.request.location);
    const double latitude_radians =
        latitude_deg * kPi / 180.0;
    const double tan_latitude = std::tan(latitude_radians);
    const double obliquity_rad = obliquity * kPi / 180.0;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;

    constexpr std::array<PrimaryDirectionTarget, 4> kTargets = {
        PrimaryDirectionTarget::Midheaven,
        PrimaryDirectionTarget::ImumCoeli,
        PrimaryDirectionTarget::Ascendant,
        PrimaryDirectionTarget::Descendant,
    };

    PrimaryDirectionFromStarSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(kFixedStarCount * 4);
    for (std::size_t index = 0;
         index < kFixedStarCount; ++index) {
        const FixedStar star =
            static_cast<FixedStar>(index);
        const auto position = fixed_star_position(
            provider, star, chart.request.jd_tdb,
            star_options);
        if (!position) {
            return std::unexpected(
                std::string(kFeature) + " for " +
                std::string(fixed_star_name(star)) + ": " +
                position.error());
        }
        const double longitude =
            position->ecliptic_longitude_deg;
        const double latitude =
            in_zodiaco
                ? 0.0
                : position->ecliptic_latitude_deg;
        if (!std::isfinite(longitude) ||
            !std::isfinite(latitude) ||
            latitude < -90.0 || latitude > 90.0) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite ecliptic coordinates for " +
                std::string(fixed_star_name(star)));
        }
        double right_ascension =
            position->right_ascension_deg;
        double declination_deg =
            position->declination_deg;
        if (in_zodiaco) {
            const double longitude_rad =
                longitude * kPi / 180.0;
            const double x = std::cos(longitude_rad);
            const double y =
                std::sin(longitude_rad) *
                std::cos(obliquity_rad);
            const double z =
                std::sin(longitude_rad) *
                std::sin(obliquity_rad);
            right_ascension = normalize_degrees(
                std::atan2(y, x) * 180.0 / kPi);
            declination_deg = std::asin(
                std::clamp(z, -1.0, 1.0)) * 180.0 / kPi;
        }
        if (!std::isfinite(right_ascension) ||
            !std::isfinite(declination_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite equatorial coordinates for " +
                std::string(fixed_star_name(star)));
        }
        if (std::abs(declination_deg) >= 90.0 - 1e-12) {
            continue;
        }
        const double argument =
            tan_latitude *
            std::tan(declination_deg * kPi / 180.0);
        if (!std::isfinite(argument) ||
            argument < -1.0 - 1e-12 ||
            argument > 1.0 + 1e-12) {
            // A star that cannot rise/set at the natal latitude has no
            // ascensional difference and is not a direction point.
            continue;
        }
        const double ascensional_difference =
            std::asin(std::clamp(argument, -1.0, 1.0)) *
            180.0 / kPi;
        const double oblique_ascension =
            normalize_degrees(right_ascension -
                              ascensional_difference);
        const double oblique_descension =
            normalize_degrees(right_ascension +
                              ascensional_difference);
        for (const PrimaryDirectionTarget target : kTargets) {
            double source_deg = 0.0;
            double target_deg = 0.0;
            switch (target) {
                case PrimaryDirectionTarget::Midheaven:
                    source_deg = right_ascension;
                    target_deg = ramc;
                    break;
                case PrimaryDirectionTarget::ImumCoeli:
                    source_deg = right_ascension;
                    target_deg = ramc + 180.0;
                    break;
                case PrimaryDirectionTarget::Ascendant:
                    source_deg = oblique_ascension;
                    target_deg = ramc + 90.0;
                    break;
                case PrimaryDirectionTarget::Descendant:
                    source_deg = oblique_descension;
                    target_deg = ramc + 270.0;
                    break;
            }
            double direct_arc =
                normalize_degrees(source_deg - target_deg);
            if (direct_arc < 1e-9 ||
                direct_arc > 360.0 - 1e-9) {
                direct_arc = 0.0;
            }
            const double converse_arc =
                direct_arc == 0.0 ? 0.0 : 360.0 - direct_arc;
            const double direct_years =
                direct_arc / options.arc_deg_per_year;
            const double converse_years =
                converse_arc == 0.0
                    ? 0.0
                    : -converse_arc /
                          options.arc_deg_per_year;
            const double direct_jd =
                chart.request.jd_tdb +
                direct_years * options.year_days;
            const double converse_jd =
                chart.request.jd_tdb +
                converse_years * options.year_days;
            if (!std::isfinite(direct_arc) ||
                !std::isfinite(converse_arc) ||
                !std::isfinite(direct_years) ||
                !std::isfinite(converse_years) ||
                !std::isfinite(direct_jd) ||
                !std::isfinite(converse_jd)) {
                return std::unexpected(
                    std::string(kFeature) +
                    " produces a non-finite direction or date");
            }
            result.directions.push_back(
                PrimaryDirectionFromStar{
                    star,
                    target,
                    direct_arc,
                    converse_arc,
                    direct_years,
                    converse_years,
                    direct_jd,
                    converse_jd,
                });
        }
    }
    return result;
}

std::expected<PrimaryDirectionStarPairSet, std::string>
primary_directions_between_fixed_stars(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options,
    const FixedStarPositionOptions& star_options) {
    constexpr std::string_view kFeature =
        "primary directions between fixed stars";
    if (!std::isfinite(options.arc_deg_per_year) ||
        !(options.arc_deg_per_year > 0.0)) {
        return std::unexpected(
            std::string(kFeature) +
            " arc_deg_per_year must be finite and greater than zero");
    }
    if (!std::isfinite(options.year_days) ||
        !(options.year_days > 0.0)) {
        return std::unexpected(
            std::string(kFeature) +
            " year_days must be finite and greater than zero");
    }
    switch (options.frame) {
        case PrimaryDirectionFrame::InMundo:
        case PrimaryDirectionFrame::InZodiaco:
            break;
        default:
            return std::unexpected(
                std::string(kFeature) + " requires a valid frame");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            std::string(kFeature) + " requires a finite natal TDB");
    }
    if (!std::isfinite(chart.orientation.gast_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a finite Greenwich apparent sidereal time");
    }
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    if (!std::isfinite(obliquity) || !(obliquity > 0.0) ||
        !(obliquity < 90.0)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires true obliquity finite in (0, 90) degrees");
    }
    const double latitude_deg =
        chart.request.location.latitude_deg;
    if (!std::isfinite(latitude_deg) ||
        !(latitude_deg > -90.0) ||
        !(latitude_deg < 90.0) ||
        !std::isfinite(chart.request.location.longitude_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a valid geographic location");
    }
    const double ramc = qizheng::local_apparent_sidereal_time_deg(
        chart.orientation.gast_deg, chart.request.location);
    const double tan_latitude =
        std::tan(latitude_deg * kPi / 180.0);
    const double obliquity_rad = obliquity * kPi / 180.0;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;

    struct StarArc {
        FixedStar star = FixedStar::Sirius;
        double semi_arc = 0.0;
        double meridian_distance = 0.0;
    };
    std::vector<StarArc> stars;
    stars.reserve(kFixedStarCount);
    for (std::size_t index = 0; index < kFixedStarCount;
         ++index) {
        const FixedStar star =
            static_cast<FixedStar>(index);
        const auto position = fixed_star_position(
            provider, star, chart.request.jd_tdb,
            star_options);
        if (!position) {
            return std::unexpected(
                std::string(kFeature) + " for " +
                std::string(fixed_star_name(star)) + ": " +
                position.error());
        }
        const double longitude =
            position->ecliptic_longitude_deg;
        const double latitude =
            in_zodiaco
                ? 0.0
                : position->ecliptic_latitude_deg;
        if (!std::isfinite(longitude) ||
            !std::isfinite(latitude) ||
            latitude < -90.0 || latitude > 90.0) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite ecliptic coordinates for " +
                std::string(fixed_star_name(star)));
        }
        double right_ascension =
            position->right_ascension_deg;
        double declination_deg =
            position->declination_deg;
        if (in_zodiaco) {
            const double longitude_rad =
                longitude * kPi / 180.0;
            const double x = std::cos(longitude_rad);
            const double y =
                std::sin(longitude_rad) *
                std::cos(obliquity_rad);
            const double z =
                std::sin(longitude_rad) *
                std::sin(obliquity_rad);
            right_ascension = normalize_degrees(
                std::atan2(y, x) * 180.0 / kPi);
            declination_deg = std::asin(
                std::clamp(z, -1.0, 1.0)) * 180.0 / kPi;
        }
        if (!std::isfinite(right_ascension) ||
            !std::isfinite(declination_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite equatorial coordinates for " +
                std::string(fixed_star_name(star)));
        }
        if (std::abs(declination_deg) >= 90.0 - 1e-12) {
            continue;
        }
        const double argument =
            tan_latitude *
            std::tan(declination_deg * kPi / 180.0);
        if (!std::isfinite(argument) ||
            argument < -1.0 - 1e-12 ||
            argument > 1.0 + 1e-12) {
            // A star that cannot rise/set at the natal latitude has no
            // proportional semi-arc and is not a direction point.
            continue;
        }
        const double ascensional_difference =
            std::asin(std::clamp(argument, -1.0, 1.0)) *
            180.0 / kPi;
        const double diurnal_semi_arc =
            90.0 + ascensional_difference;
        const double nocturnal_semi_arc =
            90.0 - ascensional_difference;
        double hour_angle =
            std::fmod(ramc - right_ascension, 360.0);
        if (hour_angle < 0.0) {
            hour_angle += 360.0;
        }
        if (hour_angle > 180.0) {
            hour_angle -= 360.0;
        }
        const bool upper =
            std::abs(hour_angle) < diurnal_semi_arc;
        const double semi_arc =
            upper ? diurnal_semi_arc : nocturnal_semi_arc;
        double meridian_distance =
            upper ? std::abs(hour_angle)
                  : 180.0 - std::abs(hour_angle);
        if (!(semi_arc > 1e-9) ||
            !std::isfinite(semi_arc) ||
            !std::isfinite(meridian_distance) ||
            meridian_distance < -1e-9 ||
            meridian_distance > semi_arc + 1e-9) {
            continue;
        }
        meridian_distance =
            std::clamp(meridian_distance, 0.0, semi_arc);
        stars.push_back(StarArc{
            star, semi_arc, meridian_distance});
    }

    PrimaryDirectionStarPairSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(
        stars.size() * (stars.size() - 1));
    for (std::size_t first_index = 0;
         first_index < stars.size(); ++first_index) {
        for (std::size_t second_index = 0;
             second_index < stars.size(); ++second_index) {
            if (first_index == second_index) {
                continue;
            }
            const StarArc& significator = stars[first_index];
            const StarArc& promissor = stars[second_index];
            double direct_arc = std::abs(
                promissor.meridian_distance -
                promissor.semi_arc *
                    (significator.meridian_distance /
                     significator.semi_arc));
            double converse_arc = std::abs(
                significator.meridian_distance -
                significator.semi_arc *
                    (promissor.meridian_distance /
                     promissor.semi_arc));
            if (direct_arc < 1e-9 ||
                direct_arc > 360.0 - 1e-9) {
                direct_arc = 0.0;
            }
            if (converse_arc < 1e-9 ||
                converse_arc > 360.0 - 1e-9) {
                converse_arc = 0.0;
            }
            const double direct_years =
                direct_arc / options.arc_deg_per_year;
            const double converse_years =
                converse_arc == 0.0
                    ? 0.0
                    : -converse_arc /
                          options.arc_deg_per_year;
            const double direct_jd =
                chart.request.jd_tdb +
                direct_years * options.year_days;
            const double converse_jd =
                chart.request.jd_tdb +
                converse_years * options.year_days;
            if (!std::isfinite(direct_arc) ||
                !std::isfinite(converse_arc) ||
                !std::isfinite(direct_years) ||
                !std::isfinite(converse_years) ||
                !std::isfinite(direct_jd) ||
                !std::isfinite(converse_jd)) {
                return std::unexpected(
                    std::string(kFeature) +
                    " produces a non-finite direction or date");
            }
            result.directions.push_back(
                PrimaryDirectionStarPair{
                    significator.star,
                    promissor.star,
                    direct_arc,
                    converse_arc,
                    direct_years,
                    converse_years,
                    direct_jd,
                    converse_jd,
                });
        }
    }
    return result;
}

std::expected<PrimaryDirectionStarCuspSet, std::string>
primary_directions_from_fixed_stars_to_house_cusps(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options,
    const FixedStarPositionOptions& star_options) {
    constexpr std::string_view kFeature =
        "primary directions from fixed stars to house cusps";
    if (!std::isfinite(options.arc_deg_per_year) ||
        !(options.arc_deg_per_year > 0.0)) {
        return std::unexpected(
            std::string(kFeature) +
            " arc_deg_per_year must be finite and greater than zero");
    }
    if (!std::isfinite(options.year_days) ||
        !(options.year_days > 0.0)) {
        return std::unexpected(
            std::string(kFeature) +
            " year_days must be finite and greater than zero");
    }
    switch (options.frame) {
        case PrimaryDirectionFrame::InMundo:
        case PrimaryDirectionFrame::InZodiaco:
            break;
        default:
            return std::unexpected(
                std::string(kFeature) + " requires a valid frame");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            std::string(kFeature) + " requires a finite natal TDB");
    }
    if (!std::isfinite(chart.orientation.gast_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a finite Greenwich apparent sidereal time");
    }
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    if (!std::isfinite(obliquity) || !(obliquity > 0.0) ||
        !(obliquity < 90.0)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires true obliquity finite in (0, 90) degrees");
    }
    const double latitude_deg =
        chart.request.location.latitude_deg;
    if (!std::isfinite(latitude_deg) ||
        !(latitude_deg > -90.0) ||
        !(latitude_deg < 90.0) ||
        !std::isfinite(chart.request.location.longitude_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a valid geographic location");
    }
    const double ramc = qizheng::local_apparent_sidereal_time_deg(
        chart.orientation.gast_deg, chart.request.location);
    const double tan_latitude =
        std::tan(latitude_deg * kPi / 180.0);
    const double obliquity_rad = obliquity * kPi / 180.0;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;

    struct SemiArc {
        double semi_arc = 0.0;
        double meridian_distance = 0.0;
    };
    const auto semi_arc_for =
        [&](double right_ascension, double declination_deg)
        -> std::expected<SemiArc, std::string> {
        if (std::abs(declination_deg) >= 90.0 - 1e-12) {
            return std::unexpected(
                "cannot compute an ascensional difference at a "
                "celestial pole");
        }
        const double argument =
            tan_latitude *
            std::tan(declination_deg * kPi / 180.0);
        if (!std::isfinite(argument) ||
            argument < -1.0 - 1e-12 ||
            argument > 1.0 + 1e-12) {
            return std::unexpected(
                "cannot compute an ascensional difference at the "
                "natal latitude");
        }
        const double ascensional_difference =
            std::asin(std::clamp(argument, -1.0, 1.0)) *
            180.0 / kPi;
        const double diurnal_semi_arc =
            90.0 + ascensional_difference;
        const double nocturnal_semi_arc =
            90.0 - ascensional_difference;
        double hour_angle =
            std::fmod(ramc - right_ascension, 360.0);
        if (hour_angle < 0.0) {
            hour_angle += 360.0;
        }
        if (hour_angle > 180.0) {
            hour_angle -= 360.0;
        }
        const bool upper =
            std::abs(hour_angle) < diurnal_semi_arc;
        const double semi_arc =
            upper ? diurnal_semi_arc : nocturnal_semi_arc;
        double meridian_distance =
            upper ? std::abs(hour_angle)
                  : 180.0 - std::abs(hour_angle);
        if (!(semi_arc > 1e-9) ||
            !std::isfinite(semi_arc) ||
            !std::isfinite(meridian_distance) ||
            meridian_distance < -1e-9 ||
            meridian_distance > semi_arc + 1e-9) {
            return std::unexpected(
                "cannot compute a proportional semi-arc at the "
                "natal latitude");
        }
        return SemiArc{
            semi_arc,
            std::clamp(meridian_distance, 0.0, semi_arc)};
    };

    const auto target_index_for_cusp =
        [](std::uint8_t cusp) -> int {
        switch (cusp) {
            case 1: return 2;   // Ascendant (index in kTargets)
            case 4: return 1;   // Imum Coeli
            case 7: return 3;   // Descendant
            case 10: return 0;  // Midheaven
            default: return -1;
        }
    };

    std::array<SemiArc, kHouseCount> cusp_arcs{};
    for (std::uint8_t cusp = 1;
         cusp <= static_cast<std::uint8_t>(kHouseCount);
         ++cusp) {
        if (target_index_for_cusp(cusp) >= 0) {
            continue;
        }
        const double longitude =
            chart.houses.cusp_longitudes_deg
                [static_cast<std::size_t>(cusp) - 1];
        if (!std::isfinite(longitude)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite ecliptic longitude for cusp " +
                std::to_string(cusp));
        }
        const double longitude_rad =
            longitude * kPi / 180.0;
        const double x = std::cos(longitude_rad);
        const double y =
            std::sin(longitude_rad) *
            std::cos(obliquity_rad);
        const double z =
            std::sin(longitude_rad) *
            std::sin(obliquity_rad);
        const double cusp_ra = normalize_degrees(
            std::atan2(y, x) * 180.0 / kPi);
        const double cusp_dec =
            std::asin(std::clamp(z, -1.0, 1.0)) *
            180.0 / kPi;
        const auto derived =
            semi_arc_for(cusp_ra, cusp_dec);
        if (!derived) {
            return std::unexpected(
                std::string(kFeature) + " cusp " +
                std::to_string(cusp) + ": " +
                derived.error());
        }
        cusp_arcs[static_cast<std::size_t>(cusp) - 1] =
            *derived;
    }

    PrimaryDirectionStarCuspSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(kFixedStarCount * kHouseCount);
    for (std::size_t index = 0; index < kFixedStarCount;
         ++index) {
        const FixedStar star =
            static_cast<FixedStar>(index);
        const auto position = fixed_star_position(
            provider, star, chart.request.jd_tdb,
            star_options);
        if (!position) {
            return std::unexpected(
                std::string(kFeature) + " for " +
                std::string(fixed_star_name(star)) + ": " +
                position.error());
        }
        const double longitude =
            position->ecliptic_longitude_deg;
        const double latitude =
            in_zodiaco
                ? 0.0
                : position->ecliptic_latitude_deg;
        if (!std::isfinite(longitude) ||
            !std::isfinite(latitude) ||
            latitude < -90.0 || latitude > 90.0) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite ecliptic coordinates for " +
                std::string(fixed_star_name(star)));
        }
        double right_ascension =
            position->right_ascension_deg;
        double declination_deg =
            position->declination_deg;
        if (in_zodiaco) {
            const double longitude_rad =
                longitude * kPi / 180.0;
            const double x = std::cos(longitude_rad);
            const double y =
                std::sin(longitude_rad) *
                std::cos(obliquity_rad);
            const double z =
                std::sin(longitude_rad) *
                std::sin(obliquity_rad);
            right_ascension = normalize_degrees(
                std::atan2(y, x) * 180.0 / kPi);
            declination_deg = std::asin(
                std::clamp(z, -1.0, 1.0)) * 180.0 / kPi;
        }
        if (!std::isfinite(right_ascension) ||
            !std::isfinite(declination_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite equatorial coordinates for " +
                std::string(fixed_star_name(star)));
        }
        const auto star_arc = semi_arc_for(
            right_ascension, declination_deg);
        if (!star_arc) {
            continue;  // Star cannot rise at the natal latitude.
        }
        const double argument =
            tan_latitude *
            std::tan(declination_deg * kPi / 180.0);
        const double ascensional_difference =
            std::asin(std::clamp(argument, -1.0, 1.0)) *
            180.0 / kPi;
        const double oblique_ascension =
            normalize_degrees(right_ascension -
                              ascensional_difference);
        const double oblique_descension =
            normalize_degrees(right_ascension +
                              ascensional_difference);
        for (std::uint8_t cusp = 1;
             cusp <= static_cast<std::uint8_t>(kHouseCount);
             ++cusp) {
            double direct_arc = 0.0;
            double converse_arc = 0.0;
            const int target_index =
                target_index_for_cusp(cusp);
            if (target_index >= 0) {
                double source_deg = 0.0;
                double target_deg = 0.0;
                switch (target_index) {
                    case 0:  // Midheaven
                        source_deg = right_ascension;
                        target_deg = ramc;
                        break;
                    case 1:  // Imum Coeli
                        source_deg = right_ascension;
                        target_deg = ramc + 180.0;
                        break;
                    case 2:  // Ascendant
                        source_deg = oblique_ascension;
                        target_deg = ramc + 90.0;
                        break;
                    case 3:  // Descendant
                        source_deg = oblique_descension;
                        target_deg = ramc + 270.0;
                        break;
                }
                direct_arc =
                    normalize_degrees(source_deg - target_deg);
                if (direct_arc < 1e-9 ||
                    direct_arc > 360.0 - 1e-9) {
                    direct_arc = 0.0;
                }
                converse_arc =
                    direct_arc == 0.0
                        ? 0.0
                        : 360.0 - direct_arc;
            } else {
                const SemiArc& cusp_arc =
                    cusp_arcs[static_cast<std::size_t>(
                                  cusp) -
                              1];
                direct_arc = std::abs(
                    cusp_arc.meridian_distance -
                    cusp_arc.semi_arc *
                        (star_arc->meridian_distance /
                         star_arc->semi_arc));
                converse_arc = std::abs(
                    star_arc->meridian_distance -
                    star_arc->semi_arc *
                        (cusp_arc.meridian_distance /
                         cusp_arc.semi_arc));
                if (direct_arc < 1e-9 ||
                    direct_arc > 360.0 - 1e-9) {
                    direct_arc = 0.0;
                }
                if (converse_arc < 1e-9 ||
                    converse_arc > 360.0 - 1e-9) {
                    converse_arc = 0.0;
                }
            }
            const double direct_years =
                direct_arc / options.arc_deg_per_year;
            const double converse_years =
                converse_arc == 0.0
                    ? 0.0
                    : -converse_arc /
                          options.arc_deg_per_year;
            const double direct_jd =
                chart.request.jd_tdb +
                direct_years * options.year_days;
            const double converse_jd =
                chart.request.jd_tdb +
                converse_years * options.year_days;
            if (!std::isfinite(direct_arc) ||
                !std::isfinite(converse_arc) ||
                !std::isfinite(direct_years) ||
                !std::isfinite(converse_years) ||
                !std::isfinite(direct_jd) ||
                !std::isfinite(converse_jd)) {
                return std::unexpected(
                    std::string(kFeature) +
                    " produces a non-finite direction or date");
            }
            result.directions.push_back(
                PrimaryDirectionStarCusp{
                    star,
                    cusp,
                    direct_arc,
                    converse_arc,
                    direct_years,
                    converse_years,
                    direct_jd,
                    converse_jd,
                });
        }
    }
    return result;
}

std::expected<PrimaryDirectionStarLotSet, std::string>
primary_directions_from_fixed_stars_to_hermetic_lots(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options,
    const FixedStarPositionOptions& star_options) {
    constexpr std::string_view kFeature =
        "primary directions from fixed stars to hermetic lots";
    if (!std::isfinite(options.arc_deg_per_year) ||
        !(options.arc_deg_per_year > 0.0)) {
        return std::unexpected(
            std::string(kFeature) +
            " arc_deg_per_year must be finite and greater than zero");
    }
    if (!std::isfinite(options.year_days) ||
        !(options.year_days > 0.0)) {
        return std::unexpected(
            std::string(kFeature) +
            " year_days must be finite and greater than zero");
    }
    switch (options.frame) {
        case PrimaryDirectionFrame::InMundo:
        case PrimaryDirectionFrame::InZodiaco:
            break;
        default:
            return std::unexpected(
                std::string(kFeature) + " requires a valid frame");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            std::string(kFeature) + " requires a finite natal TDB");
    }
    if (!std::isfinite(chart.orientation.gast_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a finite Greenwich apparent sidereal time");
    }
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    if (!std::isfinite(obliquity) || !(obliquity > 0.0) ||
        !(obliquity < 90.0)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires true obliquity finite in (0, 90) degrees");
    }
    const double latitude_deg =
        chart.request.location.latitude_deg;
    if (!std::isfinite(latitude_deg) ||
        !(latitude_deg > -90.0) ||
        !(latitude_deg < 90.0) ||
        !std::isfinite(chart.request.location.longitude_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a valid geographic location");
    }
    const auto lots = hermetic_lots(chart);
    if (!lots) {
        return std::unexpected(
            std::string(kFeature) + ": " + lots.error());
    }
    const double ramc = qizheng::local_apparent_sidereal_time_deg(
        chart.orientation.gast_deg, chart.request.location);
    const double tan_latitude =
        std::tan(latitude_deg * kPi / 180.0);
    const double obliquity_rad = obliquity * kPi / 180.0;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;

    struct SemiArc {
        double semi_arc = 0.0;
        double meridian_distance = 0.0;
    };
    const auto semi_arc_for =
        [&](double right_ascension, double declination_deg)
        -> std::expected<SemiArc, std::string> {
        if (std::abs(declination_deg) >= 90.0 - 1e-12) {
            return std::unexpected(
                "cannot compute an ascensional difference at a "
                "celestial pole");
        }
        const double argument =
            tan_latitude *
            std::tan(declination_deg * kPi / 180.0);
        if (!std::isfinite(argument) ||
            argument < -1.0 - 1e-12 ||
            argument > 1.0 + 1e-12) {
            return std::unexpected(
                "cannot compute an ascensional difference at the "
                "natal latitude");
        }
        const double ascensional_difference =
            std::asin(std::clamp(argument, -1.0, 1.0)) *
            180.0 / kPi;
        const double diurnal_semi_arc =
            90.0 + ascensional_difference;
        const double nocturnal_semi_arc =
            90.0 - ascensional_difference;
        double hour_angle =
            std::fmod(ramc - right_ascension, 360.0);
        if (hour_angle < 0.0) {
            hour_angle += 360.0;
        }
        if (hour_angle > 180.0) {
            hour_angle -= 360.0;
        }
        const bool upper =
            std::abs(hour_angle) < diurnal_semi_arc;
        const double semi_arc =
            upper ? diurnal_semi_arc : nocturnal_semi_arc;
        double meridian_distance =
            upper ? std::abs(hour_angle)
                  : 180.0 - std::abs(hour_angle);
        if (!(semi_arc > 1e-9) ||
            !std::isfinite(semi_arc) ||
            !std::isfinite(meridian_distance) ||
            meridian_distance < -1e-9 ||
            meridian_distance > semi_arc + 1e-9) {
            return std::unexpected(
                "cannot compute a proportional semi-arc at the "
                "natal latitude");
        }
        return SemiArc{
            semi_arc,
            std::clamp(meridian_distance, 0.0, semi_arc)};
    };

    std::array<SemiArc, 7> lot_arcs{};
    for (std::size_t index = 0;
         index < lots->positions.size(); ++index) {
        const LotPosition& lot = lots->positions[index];
        if (!std::isfinite(lot.longitude_deg)) {
            return std::unexpected(
                std::string(kFeature) + " for lot " +
                std::string(lot_name(lot.kind)) +
                ": non-finite longitude");
        }
        const double longitude_rad =
            lot.longitude_deg * kPi / 180.0;
        const double x = std::cos(longitude_rad);
        const double y =
            std::sin(longitude_rad) *
            std::cos(obliquity_rad);
        const double z =
            std::sin(longitude_rad) *
            std::sin(obliquity_rad);
        const double ra = normalize_degrees(
            std::atan2(y, x) * 180.0 / kPi);
        const double dec =
            std::asin(std::clamp(z, -1.0, 1.0)) *
            180.0 / kPi;
        const auto derived = semi_arc_for(ra, dec);
        if (!derived) {
            return std::unexpected(
                std::string(kFeature) + " for lot " +
                std::string(lot_name(lot.kind)) + ": " +
                derived.error());
        }
        lot_arcs[index] = *derived;
    }

    PrimaryDirectionStarLotSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(kFixedStarCount * 7);
    for (std::size_t index = 0; index < kFixedStarCount;
         ++index) {
        const FixedStar star =
            static_cast<FixedStar>(index);
        const auto position = fixed_star_position(
            provider, star, chart.request.jd_tdb,
            star_options);
        if (!position) {
            return std::unexpected(
                std::string(kFeature) + " for " +
                std::string(fixed_star_name(star)) + ": " +
                position.error());
        }
        const double longitude =
            position->ecliptic_longitude_deg;
        const double latitude =
            in_zodiaco
                ? 0.0
                : position->ecliptic_latitude_deg;
        if (!std::isfinite(longitude) ||
            !std::isfinite(latitude) ||
            latitude < -90.0 || latitude > 90.0) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite ecliptic coordinates for " +
                std::string(fixed_star_name(star)));
        }
        double right_ascension =
            position->right_ascension_deg;
        double declination_deg =
            position->declination_deg;
        if (in_zodiaco) {
            const double longitude_rad =
                longitude * kPi / 180.0;
            const double x = std::cos(longitude_rad);
            const double y =
                std::sin(longitude_rad) *
                std::cos(obliquity_rad);
            const double z =
                std::sin(longitude_rad) *
                std::sin(obliquity_rad);
            right_ascension = normalize_degrees(
                std::atan2(y, x) * 180.0 / kPi);
            declination_deg = std::asin(
                std::clamp(z, -1.0, 1.0)) * 180.0 / kPi;
        }
        if (!std::isfinite(right_ascension) ||
            !std::isfinite(declination_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite equatorial coordinates for " +
                std::string(fixed_star_name(star)));
        }
        const auto star_arc =
            semi_arc_for(right_ascension, declination_deg);
        if (!star_arc) {
            continue;  // Star cannot rise at the natal latitude.
        }
        for (std::size_t lot_index = 0;
             lot_index < lot_arcs.size(); ++lot_index) {
            const SemiArc& lot_arc = lot_arcs[lot_index];
            double direct_arc = std::abs(
                lot_arc.meridian_distance -
                lot_arc.semi_arc *
                    (star_arc->meridian_distance /
                     star_arc->semi_arc));
            double converse_arc = std::abs(
                star_arc->meridian_distance -
                star_arc->semi_arc *
                    (lot_arc.meridian_distance /
                     lot_arc.semi_arc));
            if (direct_arc < 1e-9 ||
                direct_arc > 360.0 - 1e-9) {
                direct_arc = 0.0;
            }
            if (converse_arc < 1e-9 ||
                converse_arc > 360.0 - 1e-9) {
                converse_arc = 0.0;
            }
            const double direct_years =
                direct_arc / options.arc_deg_per_year;
            const double converse_years =
                converse_arc == 0.0
                    ? 0.0
                    : -converse_arc /
                          options.arc_deg_per_year;
            const double direct_jd =
                chart.request.jd_tdb +
                direct_years * options.year_days;
            const double converse_jd =
                chart.request.jd_tdb +
                converse_years * options.year_days;
            if (!std::isfinite(direct_arc) ||
                !std::isfinite(converse_arc) ||
                !std::isfinite(direct_years) ||
                !std::isfinite(converse_years) ||
                !std::isfinite(direct_jd) ||
                !std::isfinite(converse_jd)) {
                return std::unexpected(
                    std::string(kFeature) +
                    " produces a non-finite direction or date");
            }
            result.directions.push_back(
                PrimaryDirectionStarLot{
                    star,
                    lots->positions[lot_index].kind,
                    direct_arc,
                    converse_arc,
                    direct_years,
                    converse_years,
                    direct_jd,
                    converse_jd,
                });
        }
    }
    return result;
}

std::expected<PrimaryDirectionRegiomontanusStarLotSet, std::string>
primary_directions_from_fixed_stars_to_hermetic_lots_regiomontanus(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options,
    const FixedStarPositionOptions& star_options) {
    constexpr std::string_view kFeature =
        "Regiomontanus primary directions from fixed stars to "
        "hermetic lots";
    const auto message = [&](const std::string& detail) {
        return std::string(kFeature) + " " + detail;
    };
    const auto angles = primary_directions(chart, options);
    if (!angles) {
        return std::unexpected(message(angles.error()));
    }
    const double ramc = angles->ramc_deg;
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    const double geographic_latitude =
        chart.request.location.latitude_deg;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;
    const auto lots = hermetic_lots(chart);
    if (!lots) {
        return std::unexpected(message(lots.error()));
    }

    struct RegiomontanusLotPoint {
        double right_ascension_deg = 0.0;
        double declination_deg = 0.0;
        double pole_deg = 0.0;
    };
    const auto point_from_ecliptic =
        [&](double longitude_deg, double latitude_deg)
        -> std::optional<RegiomontanusLotPoint> {
        const double longitude =
            longitude_deg * kPi / 180.0;
        const double latitude =
            latitude_deg * kPi / 180.0;
        const double epsilon =
            obliquity * kPi / 180.0;
        const double cos_latitude = std::cos(latitude);
        const double sin_latitude = std::sin(latitude);
        const double x =
            cos_latitude * std::cos(longitude);
        const double y =
            cos_latitude * std::sin(longitude) *
                std::cos(epsilon) -
            sin_latitude * std::sin(epsilon);
        const double z =
            cos_latitude * std::sin(longitude) *
                std::sin(epsilon) +
            sin_latitude * std::cos(epsilon);
        const double right_ascension =
            normalize_degrees(
                std::atan2(y, x) * 180.0 / kPi);
        const double declination =
            std::asin(std::clamp(z, -1.0, 1.0)) *
            180.0 / kPi;
        if (std::abs(declination) >=
            90.0 - 1e-12) {
            return std::nullopt;
        }
        const double phi =
            geographic_latitude * kPi / 180.0;
        const double theta = ramc * kPi / 180.0;
        const double alpha =
            right_ascension * kPi / 180.0;
        const double delta =
            declination * kPi / 180.0;
        const double sx = std::sin(phi) * std::cos(theta);
        const double sy = std::sin(phi) * std::sin(theta);
        const double sz = -std::cos(phi);
        const double px = std::cos(delta) * std::cos(alpha);
        const double py = std::cos(delta) * std::sin(alpha);
        const double pz = std::sin(delta);
        const double qx = sy * pz - sz * py;
        const double qy = sz * px - sx * pz;
        const double qz = sx * py - sy * px;
        const double norm =
            std::sqrt(qx * qx + qy * qy + qz * qz);
        if (!std::isfinite(norm) || norm <= 1e-12) {
            return std::nullopt;
        }
        const double pole =
            std::asin(std::clamp(qz / norm, -1.0, 1.0)) *
            180.0 / kPi;
        if (!std::isfinite(pole)) {
            return std::nullopt;
        }
        return RegiomontanusLotPoint{
            right_ascension, declination, pole};
    };
    const auto oblique_ascension =
        [&](const RegiomontanusLotPoint& point,
            double pole_deg) -> std::optional<double> {
        const double argument =
            std::tan(pole_deg * kPi / 180.0) *
            std::tan(point.declination_deg * kPi / 180.0);
        if (!std::isfinite(argument) ||
            argument < -1.0 - 1e-12 ||
            argument > 1.0 + 1e-12) {
            return std::nullopt;
        }
        const double ascensional_difference =
            std::asin(std::clamp(argument, -1.0, 1.0)) *
            180.0 / kPi;
        return normalize_degrees(
            point.right_ascension_deg -
            ascensional_difference);
    };

    struct LotEntry {
        LotKind kind = LotKind::Fortune;
        RegiomontanusLotPoint point{};
        double self_w = 0.0;
    };
    std::array<LotEntry, 7> lot_entries{};
    for (std::size_t index = 0; index < 7; ++index) {
        const LotPosition& lot = lots->positions[index];
        if (!std::isfinite(lot.longitude_deg)) {
            return std::unexpected(message(
                "requires finite longitudes for all seven lots"));
        }
        const auto point = point_from_ecliptic(
            lot.longitude_deg, 0.0);
        if (!point) {
            return std::unexpected(message(
                "cannot define a Regiomontanus position circle for " +
                std::string(lot_name(lot.kind))));
        }
        const auto self_w = oblique_ascension(
            *point, point->pole_deg);
        if (!self_w) {
            return std::unexpected(message(
                "cannot compute an oblique ascension for " +
                std::string(lot_name(lot.kind)) +
                " under its Regiomontanus pole"));
        }
        lot_entries[index] =
            LotEntry{lot.kind, *point, *self_w};
    }

    struct StarEntry {
        FixedStar star = FixedStar::Sirius;
        RegiomontanusLotPoint point{};
        double self_w = 0.0;
    };
    std::vector<StarEntry> stars;
    stars.reserve(kFixedStarCount);
    for (std::size_t index = 0;
         index < kFixedStarCount; ++index) {
        const FixedStar star =
            static_cast<FixedStar>(index);
        const auto position = fixed_star_position(
            provider, star, chart.request.jd_tdb,
            star_options);
        if (!position) {
            return std::unexpected(message(
                "for " + std::string(fixed_star_name(star)) +
                ": " + position.error()));
        }
        const double longitude =
            position->ecliptic_longitude_deg;
        const double latitude =
            in_zodiaco
                ? 0.0
                : position->ecliptic_latitude_deg;
        if (!std::isfinite(longitude) ||
            !std::isfinite(latitude) ||
            latitude < -90.0 || latitude > 90.0) {
            return std::unexpected(message(
                "requires finite ecliptic coordinates for " +
                std::string(fixed_star_name(star))));
        }
        const auto point =
            point_from_ecliptic(longitude, latitude);
        if (!point) {
            continue;
        }
        const auto self_w = oblique_ascension(
            *point, point->pole_deg);
        if (!self_w) {
            continue;
        }
        stars.push_back(StarEntry{star, *point, *self_w});
    }

    PrimaryDirectionRegiomontanusStarLotSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(kFixedStarCount * 7);
    for (const StarEntry& star_entry : stars) {
        for (const LotEntry& lot_entry : lot_entries) {
            const auto w_lot_under_star = oblique_ascension(
                lot_entry.point,
                star_entry.point.pole_deg);
            if (!w_lot_under_star) {
                continue;
            }
            const auto w_star_under_lot = oblique_ascension(
                star_entry.point, lot_entry.point.pole_deg);
            if (!w_star_under_lot) {
                continue;
            }
            double direct_arc = normalize_degrees(
                *w_lot_under_star - star_entry.self_w);
            if (direct_arc < 1e-9 ||
                direct_arc > 360.0 - 1e-9) {
                direct_arc = 0.0;
            }
            double converse_arc = normalize_degrees(
                *w_star_under_lot - lot_entry.self_w);
            if (converse_arc < 1e-9 ||
                converse_arc > 360.0 - 1e-9) {
                converse_arc = 0.0;
            }
            const double direct_years =
                direct_arc / options.arc_deg_per_year;
            const double converse_years =
                converse_arc == 0.0
                    ? 0.0
                    : -converse_arc /
                          options.arc_deg_per_year;
            const double direct_jd =
                chart.request.jd_tdb +
                direct_years * options.year_days;
            const double converse_jd =
                chart.request.jd_tdb +
                converse_years * options.year_days;
            if (!std::isfinite(direct_arc) ||
                !std::isfinite(converse_arc) ||
                !std::isfinite(direct_years) ||
                !std::isfinite(converse_years) ||
                !std::isfinite(direct_jd) ||
                !std::isfinite(converse_jd)) {
                return std::unexpected(message(
                    "produces a non-finite direction or date"));
            }
            result.directions.push_back(
                PrimaryDirectionRegiomontanusStarLot{
                    star_entry.star,
                    lot_entry.kind,
                    direct_arc,
                    converse_arc,
                    direct_years,
                    converse_years,
                    direct_jd,
                    converse_jd,
                });
        }
    }
    return result;
}

std::expected<
    PrimaryDirectionRegiomontanusStarAuxiliaryPointSet, std::string>
primary_directions_from_fixed_stars_to_auxiliary_points_regiomontanus(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options,
    const FixedStarPositionOptions& star_options) {
    constexpr std::string_view kFeature =
        "Regiomontanus primary directions from fixed stars to "
        "auxiliary points";
    const auto message = [&](const std::string& detail) {
        return std::string(kFeature) + " " + detail;
    };
    const auto angles = primary_directions(chart, options);
    if (!angles) {
        return std::unexpected(message(angles.error()));
    }
    const double ramc = angles->ramc_deg;
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    const double geographic_latitude =
        chart.request.location.latitude_deg;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;
    const auto points = auxiliary_points(chart);
    if (!points) {
        return std::unexpected(message(points.error()));
    }

    struct RegiomontanusAuxiliaryPoint {
        double right_ascension_deg = 0.0;
        double declination_deg = 0.0;
        double pole_deg = 0.0;
    };
    const auto point_from_ecliptic =
        [&](double longitude_deg, double latitude_deg)
        -> std::optional<RegiomontanusAuxiliaryPoint> {
        const double longitude =
            longitude_deg * kPi / 180.0;
        const double latitude =
            latitude_deg * kPi / 180.0;
        const double epsilon =
            obliquity * kPi / 180.0;
        const double cos_latitude = std::cos(latitude);
        const double sin_latitude = std::sin(latitude);
        const double x =
            cos_latitude * std::cos(longitude);
        const double y =
            cos_latitude * std::sin(longitude) *
                std::cos(epsilon) -
            sin_latitude * std::sin(epsilon);
        const double z =
            cos_latitude * std::sin(longitude) *
                std::sin(epsilon) +
            sin_latitude * std::cos(epsilon);
        const double right_ascension =
            normalize_degrees(
                std::atan2(y, x) * 180.0 / kPi);
        const double declination =
            std::asin(std::clamp(z, -1.0, 1.0)) *
            180.0 / kPi;
        if (std::abs(declination) >=
            90.0 - 1e-12) {
            return std::nullopt;
        }
        const double phi =
            geographic_latitude * kPi / 180.0;
        const double theta = ramc * kPi / 180.0;
        const double alpha =
            right_ascension * kPi / 180.0;
        const double delta =
            declination * kPi / 180.0;
        const double sx = std::sin(phi) * std::cos(theta);
        const double sy = std::sin(phi) * std::sin(theta);
        const double sz = -std::cos(phi);
        const double px = std::cos(delta) * std::cos(alpha);
        const double py = std::cos(delta) * std::sin(alpha);
        const double pz = std::sin(delta);
        const double qx = sy * pz - sz * py;
        const double qy = sz * px - sx * pz;
        const double qz = sx * py - sy * px;
        const double norm =
            std::sqrt(qx * qx + qy * qy + qz * qz);
        if (!std::isfinite(norm) || norm <= 1e-12) {
            return std::nullopt;
        }
        const double pole =
            std::asin(std::clamp(qz / norm, -1.0, 1.0)) *
            180.0 / kPi;
        if (!std::isfinite(pole)) {
            return std::nullopt;
        }
        return RegiomontanusAuxiliaryPoint{
            right_ascension, declination, pole};
    };
    const auto oblique_ascension =
        [&](const RegiomontanusAuxiliaryPoint& point,
            double pole_deg) -> std::optional<double> {
        const double argument =
            std::tan(pole_deg * kPi / 180.0) *
            std::tan(point.declination_deg * kPi / 180.0);
        if (!std::isfinite(argument) ||
            argument < -1.0 - 1e-12 ||
            argument > 1.0 + 1e-12) {
            return std::nullopt;
        }
        const double ascensional_difference =
            std::asin(std::clamp(argument, -1.0, 1.0)) *
            180.0 / kPi;
        return normalize_degrees(
            point.right_ascension_deg -
            ascensional_difference);
    };

    struct PointEntry {
        AuxiliaryPointKind kind = AuxiliaryPointKind::Vertex;
        RegiomontanusAuxiliaryPoint point{};
        double self_w = 0.0;
    };
    std::array<PointEntry, 4> point_entries{};
    for (std::size_t index = 0; index < 4; ++index) {
        const AuxiliaryPointPosition& point =
            points->positions[index];
        if (!std::isfinite(point.longitude_deg)) {
            return std::unexpected(message(
                "requires finite longitudes for all four "
                "auxiliary points"));
        }
        const auto derived = point_from_ecliptic(
            point.longitude_deg, 0.0);
        if (!derived) {
            return std::unexpected(message(
                "cannot define a Regiomontanus position circle for " +
                std::string(auxiliary_point_name(point.kind))));
        }
        const auto self_w = oblique_ascension(
            *derived, derived->pole_deg);
        if (!self_w) {
            return std::unexpected(message(
                "cannot compute an oblique ascension for " +
                std::string(auxiliary_point_name(point.kind)) +
                " under its Regiomontanus pole"));
        }
        point_entries[index] =
            PointEntry{point.kind, *derived, *self_w};
    }

    struct StarEntry {
        FixedStar star = FixedStar::Sirius;
        RegiomontanusAuxiliaryPoint point{};
        double self_w = 0.0;
    };
    std::vector<StarEntry> stars;
    stars.reserve(kFixedStarCount);
    for (std::size_t index = 0;
         index < kFixedStarCount; ++index) {
        const FixedStar star =
            static_cast<FixedStar>(index);
        const auto position = fixed_star_position(
            provider, star, chart.request.jd_tdb,
            star_options);
        if (!position) {
            return std::unexpected(message(
                "for " + std::string(fixed_star_name(star)) +
                ": " + position.error()));
        }
        const double longitude =
            position->ecliptic_longitude_deg;
        const double latitude =
            in_zodiaco
                ? 0.0
                : position->ecliptic_latitude_deg;
        if (!std::isfinite(longitude) ||
            !std::isfinite(latitude) ||
            latitude < -90.0 || latitude > 90.0) {
            return std::unexpected(message(
                "requires finite ecliptic coordinates for " +
                std::string(fixed_star_name(star))));
        }
        const auto point =
            point_from_ecliptic(longitude, latitude);
        if (!point) {
            continue;
        }
        const auto self_w = oblique_ascension(
            *point, point->pole_deg);
        if (!self_w) {
            continue;
        }
        stars.push_back(StarEntry{star, *point, *self_w});
    }

    PrimaryDirectionRegiomontanusStarAuxiliaryPointSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(kFixedStarCount * 4);
    for (const StarEntry& star_entry : stars) {
        for (const PointEntry& point_entry : point_entries) {
            const auto w_point_under_star = oblique_ascension(
                point_entry.point,
                star_entry.point.pole_deg);
            if (!w_point_under_star) {
                continue;
            }
            const auto w_star_under_point = oblique_ascension(
                star_entry.point, point_entry.point.pole_deg);
            if (!w_star_under_point) {
                continue;
            }
            double direct_arc = normalize_degrees(
                *w_point_under_star - star_entry.self_w);
            if (direct_arc < 1e-9 ||
                direct_arc > 360.0 - 1e-9) {
                direct_arc = 0.0;
            }
            double converse_arc = normalize_degrees(
                *w_star_under_point - point_entry.self_w);
            if (converse_arc < 1e-9 ||
                converse_arc > 360.0 - 1e-9) {
                converse_arc = 0.0;
            }
            const double direct_years =
                direct_arc / options.arc_deg_per_year;
            const double converse_years =
                converse_arc == 0.0
                    ? 0.0
                    : -converse_arc /
                          options.arc_deg_per_year;
            const double direct_jd =
                chart.request.jd_tdb +
                direct_years * options.year_days;
            const double converse_jd =
                chart.request.jd_tdb +
                converse_years * options.year_days;
            if (!std::isfinite(direct_arc) ||
                !std::isfinite(converse_arc) ||
                !std::isfinite(direct_years) ||
                !std::isfinite(converse_years) ||
                !std::isfinite(direct_jd) ||
                !std::isfinite(converse_jd)) {
                return std::unexpected(message(
                    "produces a non-finite direction or date"));
            }
            result.directions.push_back(
                PrimaryDirectionRegiomontanusStarAuxiliaryPoint{
                    star_entry.star,
                    point_entry.kind,
                    direct_arc,
                    converse_arc,
                    direct_years,
                    converse_years,
                    direct_jd,
                    converse_jd,
                });
        }
    }
    return result;
}

std::expected<
    PrimaryDirectionRegiomontanusStarAntiscionSet, std::string>
primary_directions_from_fixed_stars_to_antiscia_regiomontanus(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options,
    const FixedStarPositionOptions& star_options) {
    constexpr std::string_view kFeature =
        "Regiomontanus primary directions from fixed stars to "
        "antiscia";
    const auto message = [&](const std::string& detail) {
        return std::string(kFeature) + " " + detail;
    };
    const auto angles = primary_directions(chart, options);
    if (!angles) {
        return std::unexpected(message(angles.error()));
    }
    const double ramc = angles->ramc_deg;
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    const double geographic_latitude =
        chart.request.location.latitude_deg;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;
    const auto points = antiscion_positions(chart);
    if (!points) {
        return std::unexpected(message(points.error()));
    }

    struct RegiomontanusAntiscionPoint {
        double right_ascension_deg = 0.0;
        double declination_deg = 0.0;
        double pole_deg = 0.0;
    };
    const auto point_from_ecliptic =
        [&](double longitude_deg, double latitude_deg)
        -> std::optional<RegiomontanusAntiscionPoint> {
        const double longitude =
            longitude_deg * kPi / 180.0;
        const double latitude =
            latitude_deg * kPi / 180.0;
        const double epsilon =
            obliquity * kPi / 180.0;
        const double cos_latitude = std::cos(latitude);
        const double sin_latitude = std::sin(latitude);
        const double x =
            cos_latitude * std::cos(longitude);
        const double y =
            cos_latitude * std::sin(longitude) *
                std::cos(epsilon) -
            sin_latitude * std::sin(epsilon);
        const double z =
            cos_latitude * std::sin(longitude) *
                std::sin(epsilon) +
            sin_latitude * std::cos(epsilon);
        const double right_ascension =
            normalize_degrees(
                std::atan2(y, x) * 180.0 / kPi);
        const double declination =
            std::asin(std::clamp(z, -1.0, 1.0)) *
            180.0 / kPi;
        if (std::abs(declination) >=
            90.0 - 1e-12) {
            return std::nullopt;
        }
        const double phi =
            geographic_latitude * kPi / 180.0;
        const double theta = ramc * kPi / 180.0;
        const double alpha =
            right_ascension * kPi / 180.0;
        const double delta =
            declination * kPi / 180.0;
        const double sx = std::sin(phi) * std::cos(theta);
        const double sy = std::sin(phi) * std::sin(theta);
        const double sz = -std::cos(phi);
        const double px = std::cos(delta) * std::cos(alpha);
        const double py = std::cos(delta) * std::sin(alpha);
        const double pz = std::sin(delta);
        const double qx = sy * pz - sz * py;
        const double qy = sz * px - sx * pz;
        const double qz = sx * py - sy * px;
        const double norm =
            std::sqrt(qx * qx + qy * qy + qz * qz);
        if (!std::isfinite(norm) || norm <= 1e-12) {
            return std::nullopt;
        }
        const double pole =
            std::asin(std::clamp(qz / norm, -1.0, 1.0)) *
            180.0 / kPi;
        if (!std::isfinite(pole)) {
            return std::nullopt;
        }
        return RegiomontanusAntiscionPoint{
            right_ascension, declination, pole};
    };
    const auto oblique_ascension =
        [&](const RegiomontanusAntiscionPoint& point,
            double pole_deg) -> std::optional<double> {
        const double argument =
            std::tan(pole_deg * kPi / 180.0) *
            std::tan(point.declination_deg * kPi / 180.0);
        if (!std::isfinite(argument) ||
            argument < -1.0 - 1e-12 ||
            argument > 1.0 + 1e-12) {
            return std::nullopt;
        }
        const double ascensional_difference =
            std::asin(std::clamp(argument, -1.0, 1.0)) *
            180.0 / kPi;
        return normalize_degrees(
            point.right_ascension_deg -
            ascensional_difference);
    };

    struct AntiscionEntry {
        Body source = Body::Sun;
        AntiscionKind kind = AntiscionKind::Antiscion;
        RegiomontanusAntiscionPoint point{};
        double self_w = 0.0;
    };
    std::array<AntiscionEntry, kBodyCount * 2> antiscia{};
    for (std::size_t source_index = 0;
         source_index < kBodyCount; ++source_index) {
        const AntiscionPosition& entry =
            points->positions[source_index];
        for (std::size_t kind_index = 0;
             kind_index < 2; ++kind_index) {
            const double longitude =
                kind_index == 0
                    ? entry.antiscion_longitude_deg
                    : entry.contra_antiscion_longitude_deg;
            if (!std::isfinite(longitude)) {
                return std::unexpected(message(
                    "requires finite antiscion longitudes"));
            }
            const auto point = point_from_ecliptic(
                longitude, 0.0);
            if (!point) {
                return std::unexpected(message(
                    "cannot define a Regiomontanus position circle "
                    "for an antiscion of " +
                    std::string(qizheng::body_name(
                        kBodyOrder[source_index]))));
            }
            const auto self_w = oblique_ascension(
                *point, point->pole_deg);
            if (!self_w) {
                return std::unexpected(message(
                    "cannot compute an oblique ascension for an "
                    "antiscion of " +
                    std::string(qizheng::body_name(
                        kBodyOrder[source_index])) +
                    " under its Regiomontanus pole"));
            }
            antiscia[source_index * 2 + kind_index] =
                AntiscionEntry{
                    kBodyOrder[source_index],
                    kind_index == 0
                        ? AntiscionKind::Antiscion
                        : AntiscionKind::ContraAntiscion,
                    *point,
                    *self_w,
                };
        }
    }

    struct StarEntry {
        FixedStar star = FixedStar::Sirius;
        RegiomontanusAntiscionPoint point{};
        double self_w = 0.0;
    };
    std::vector<StarEntry> stars;
    stars.reserve(kFixedStarCount);
    for (std::size_t index = 0;
         index < kFixedStarCount; ++index) {
        const FixedStar star =
            static_cast<FixedStar>(index);
        const auto position = fixed_star_position(
            provider, star, chart.request.jd_tdb,
            star_options);
        if (!position) {
            return std::unexpected(message(
                "for " + std::string(fixed_star_name(star)) +
                ": " + position.error()));
        }
        const double longitude =
            position->ecliptic_longitude_deg;
        const double latitude =
            in_zodiaco
                ? 0.0
                : position->ecliptic_latitude_deg;
        if (!std::isfinite(longitude) ||
            !std::isfinite(latitude) ||
            latitude < -90.0 || latitude > 90.0) {
            return std::unexpected(message(
                "requires finite ecliptic coordinates for " +
                std::string(fixed_star_name(star))));
        }
        const auto point =
            point_from_ecliptic(longitude, latitude);
        if (!point) {
            continue;
        }
        const auto self_w = oblique_ascension(
            *point, point->pole_deg);
        if (!self_w) {
            continue;
        }
        stars.push_back(StarEntry{star, *point, *self_w});
    }

    PrimaryDirectionRegiomontanusStarAntiscionSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(kFixedStarCount * kBodyCount * 2);
    for (const StarEntry& star_entry : stars) {
        for (const AntiscionEntry& antiscion : antiscia) {
            const auto w_point_under_star = oblique_ascension(
                antiscion.point,
                star_entry.point.pole_deg);
            if (!w_point_under_star) {
                continue;
            }
            const auto w_star_under_point = oblique_ascension(
                star_entry.point, antiscion.point.pole_deg);
            if (!w_star_under_point) {
                continue;
            }
            double direct_arc = normalize_degrees(
                *w_point_under_star - star_entry.self_w);
            if (direct_arc < 1e-9 ||
                direct_arc > 360.0 - 1e-9) {
                direct_arc = 0.0;
            }
            double converse_arc = normalize_degrees(
                *w_star_under_point - antiscion.self_w);
            if (converse_arc < 1e-9 ||
                converse_arc > 360.0 - 1e-9) {
                converse_arc = 0.0;
            }
            const double direct_years =
                direct_arc / options.arc_deg_per_year;
            const double converse_years =
                converse_arc == 0.0
                    ? 0.0
                    : -converse_arc /
                          options.arc_deg_per_year;
            const double direct_jd =
                chart.request.jd_tdb +
                direct_years * options.year_days;
            const double converse_jd =
                chart.request.jd_tdb +
                converse_years * options.year_days;
            if (!std::isfinite(direct_arc) ||
                !std::isfinite(converse_arc) ||
                !std::isfinite(direct_years) ||
                !std::isfinite(converse_years) ||
                !std::isfinite(direct_jd) ||
                !std::isfinite(converse_jd)) {
                return std::unexpected(message(
                    "produces a non-finite direction or date"));
            }
            result.directions.push_back(
                PrimaryDirectionRegiomontanusStarAntiscion{
                    star_entry.star,
                    antiscion.source,
                    antiscion.kind,
                    direct_arc,
                    converse_arc,
                    direct_years,
                    converse_years,
                    direct_jd,
                    converse_jd,
                });
        }
    }
    return result;
}

std::expected<
    PrimaryDirectionRegiomontanusStarHouseCuspAntiscionSet,
    std::string>
primary_directions_from_fixed_stars_to_house_cusp_antiscia_regiomontanus(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options,
    const FixedStarPositionOptions& star_options) {
    constexpr std::string_view kFeature =
        "Regiomontanus primary directions from fixed stars to "
        "house cusp antiscia";
    const auto message = [&](const std::string& detail) {
        return std::string(kFeature) + " " + detail;
    };
    const auto angles = primary_directions(chart, options);
    if (!angles) {
        return std::unexpected(message(angles.error()));
    }
    const double ramc = angles->ramc_deg;
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    const double geographic_latitude =
        chart.request.location.latitude_deg;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;
    const auto points = house_cusp_antiscia(chart);
    if (!points) {
        return std::unexpected(message(points.error()));
    }

    struct RegiomontanusCuspAntiscionPoint {
        double right_ascension_deg = 0.0;
        double declination_deg = 0.0;
        double pole_deg = 0.0;
    };
    const auto point_from_ecliptic =
        [&](double longitude_deg, double latitude_deg)
        -> std::optional<RegiomontanusCuspAntiscionPoint> {
        const double longitude =
            longitude_deg * kPi / 180.0;
        const double latitude =
            latitude_deg * kPi / 180.0;
        const double epsilon =
            obliquity * kPi / 180.0;
        const double cos_latitude = std::cos(latitude);
        const double sin_latitude = std::sin(latitude);
        const double x =
            cos_latitude * std::cos(longitude);
        const double y =
            cos_latitude * std::sin(longitude) *
                std::cos(epsilon) -
            sin_latitude * std::sin(epsilon);
        const double z =
            cos_latitude * std::sin(longitude) *
                std::sin(epsilon) +
            sin_latitude * std::cos(epsilon);
        const double right_ascension =
            normalize_degrees(
                std::atan2(y, x) * 180.0 / kPi);
        const double declination =
            std::asin(std::clamp(z, -1.0, 1.0)) *
            180.0 / kPi;
        if (std::abs(declination) >=
            90.0 - 1e-12) {
            return std::nullopt;
        }
        const double phi =
            geographic_latitude * kPi / 180.0;
        const double theta = ramc * kPi / 180.0;
        const double alpha =
            right_ascension * kPi / 180.0;
        const double delta =
            declination * kPi / 180.0;
        const double sx = std::sin(phi) * std::cos(theta);
        const double sy = std::sin(phi) * std::sin(theta);
        const double sz = -std::cos(phi);
        const double px = std::cos(delta) * std::cos(alpha);
        const double py = std::cos(delta) * std::sin(alpha);
        const double pz = std::sin(delta);
        const double qx = sy * pz - sz * py;
        const double qy = sz * px - sx * pz;
        const double qz = sx * py - sy * px;
        const double norm =
            std::sqrt(qx * qx + qy * qy + qz * qz);
        if (!std::isfinite(norm) || norm <= 1e-12) {
            return std::nullopt;
        }
        const double pole =
            std::asin(std::clamp(qz / norm, -1.0, 1.0)) *
            180.0 / kPi;
        if (!std::isfinite(pole)) {
            return std::nullopt;
        }
        return RegiomontanusCuspAntiscionPoint{
            right_ascension, declination, pole};
    };
    const auto oblique_ascension =
        [&](const RegiomontanusCuspAntiscionPoint& point,
            double pole_deg) -> std::optional<double> {
        const double argument =
            std::tan(pole_deg * kPi / 180.0) *
            std::tan(point.declination_deg * kPi / 180.0);
        if (!std::isfinite(argument) ||
            argument < -1.0 - 1e-12 ||
            argument > 1.0 + 1e-12) {
            return std::nullopt;
        }
        const double ascensional_difference =
            std::asin(std::clamp(argument, -1.0, 1.0)) *
            180.0 / kPi;
        return normalize_degrees(
            point.right_ascension_deg -
            ascensional_difference);
    };

    struct CuspAntiscionEntry {
        std::uint8_t house = 1;
        AntiscionKind kind = AntiscionKind::Antiscion;
        RegiomontanusCuspAntiscionPoint point{};
        double self_w = 0.0;
    };
    std::array<CuspAntiscionEntry, kHouseCount * 2> antiscia{};
    for (std::size_t house_index = 0;
         house_index < kHouseCount; ++house_index) {
        const HouseCuspAntiscion& entry =
            points->positions[house_index];
        for (std::size_t kind_index = 0;
             kind_index < 2; ++kind_index) {
            const double longitude =
                kind_index == 0
                    ? entry.antiscion_longitude_deg
                    : entry.contra_antiscion_longitude_deg;
            if (!std::isfinite(longitude)) {
                return std::unexpected(message(
                    "requires finite antiscion longitudes"));
            }
            const auto point = point_from_ecliptic(
                longitude, 0.0);
            if (!point) {
                return std::unexpected(message(
                    "cannot define a Regiomontanus position circle "
                    "for a house cusp antiscion of house " +
                    std::to_string(house_index + 1)));
            }
            const auto self_w = oblique_ascension(
                *point, point->pole_deg);
            if (!self_w) {
                return std::unexpected(message(
                    "cannot compute an oblique ascension for a "
                    "house cusp antiscion of house " +
                    std::to_string(house_index + 1) +
                    " under its Regiomontanus pole"));
            }
            antiscia[house_index * 2 + kind_index] =
                CuspAntiscionEntry{
                    static_cast<std::uint8_t>(house_index + 1),
                    kind_index == 0
                        ? AntiscionKind::Antiscion
                        : AntiscionKind::ContraAntiscion,
                    *point,
                    *self_w,
                };
        }
    }

    struct StarEntry {
        FixedStar star = FixedStar::Sirius;
        RegiomontanusCuspAntiscionPoint point{};
        double self_w = 0.0;
    };
    std::vector<StarEntry> stars;
    stars.reserve(kFixedStarCount);
    for (std::size_t index = 0;
         index < kFixedStarCount; ++index) {
        const FixedStar star =
            static_cast<FixedStar>(index);
        const auto position = fixed_star_position(
            provider, star, chart.request.jd_tdb,
            star_options);
        if (!position) {
            return std::unexpected(message(
                "for " + std::string(fixed_star_name(star)) +
                ": " + position.error()));
        }
        const double longitude =
            position->ecliptic_longitude_deg;
        const double latitude =
            in_zodiaco
                ? 0.0
                : position->ecliptic_latitude_deg;
        if (!std::isfinite(longitude) ||
            !std::isfinite(latitude) ||
            latitude < -90.0 || latitude > 90.0) {
            return std::unexpected(message(
                "requires finite ecliptic coordinates for " +
                std::string(fixed_star_name(star))));
        }
        const auto point =
            point_from_ecliptic(longitude, latitude);
        if (!point) {
            continue;
        }
        const auto self_w = oblique_ascension(
            *point, point->pole_deg);
        if (!self_w) {
            continue;
        }
        stars.push_back(StarEntry{star, *point, *self_w});
    }

    PrimaryDirectionRegiomontanusStarHouseCuspAntiscionSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(
        kFixedStarCount * kHouseCount * 2);
    for (const StarEntry& star_entry : stars) {
        for (const CuspAntiscionEntry& antiscion : antiscia) {
            const auto w_point_under_star = oblique_ascension(
                antiscion.point,
                star_entry.point.pole_deg);
            if (!w_point_under_star) {
                continue;
            }
            const auto w_star_under_point = oblique_ascension(
                star_entry.point, antiscion.point.pole_deg);
            if (!w_star_under_point) {
                continue;
            }
            double direct_arc = normalize_degrees(
                *w_point_under_star - star_entry.self_w);
            if (direct_arc < 1e-9 ||
                direct_arc > 360.0 - 1e-9) {
                direct_arc = 0.0;
            }
            double converse_arc = normalize_degrees(
                *w_star_under_point - antiscion.self_w);
            if (converse_arc < 1e-9 ||
                converse_arc > 360.0 - 1e-9) {
                converse_arc = 0.0;
            }
            const double direct_years =
                direct_arc / options.arc_deg_per_year;
            const double converse_years =
                converse_arc == 0.0
                    ? 0.0
                    : -converse_arc /
                          options.arc_deg_per_year;
            const double direct_jd =
                chart.request.jd_tdb +
                direct_years * options.year_days;
            const double converse_jd =
                chart.request.jd_tdb +
                converse_years * options.year_days;
            if (!std::isfinite(direct_arc) ||
                !std::isfinite(converse_arc) ||
                !std::isfinite(direct_years) ||
                !std::isfinite(converse_years) ||
                !std::isfinite(direct_jd) ||
                !std::isfinite(converse_jd)) {
                return std::unexpected(message(
                    "produces a non-finite direction or date"));
            }
            result.directions.push_back(
                PrimaryDirectionRegiomontanusStarHouseCuspAntiscion{
                    star_entry.star,
                    antiscion.house,
                    antiscion.kind,
                    direct_arc,
                    converse_arc,
                    direct_years,
                    converse_years,
                    direct_jd,
                    converse_jd,
                });
        }
    }
    return result;
}

std::expected<
    PrimaryDirectionRegiomontanusStarLunarPointSet, std::string>
primary_directions_from_fixed_stars_to_lunar_points_regiomontanus(
    const EphemerisProvider& provider,
    const Chart& chart,
    NodeModel node_model,
    const PrimaryDirectionOptions& options,
    const FixedStarPositionOptions& star_options) {
    constexpr std::string_view kFeature =
        "Regiomontanus primary directions from fixed stars to "
        "lunar points";
    const auto message = [&](const std::string& detail) {
        return std::string(kFeature) + " " + detail;
    };
    const auto angles = primary_directions(chart, options);
    if (!angles) {
        return std::unexpected(message(angles.error()));
    }
    const double ramc = angles->ramc_deg;
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    const double geographic_latitude =
        chart.request.location.latitude_deg;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;
    const auto lunar = lunar_point_positions(
        provider, chart.request.jd_tdb, chart.houses,
        node_model);
    if (!lunar) {
        return std::unexpected(message(lunar.error()));
    }

    struct RegiomontanusLunarPoint {
        double right_ascension_deg = 0.0;
        double declination_deg = 0.0;
        double pole_deg = 0.0;
    };
    const auto point_from_ecliptic =
        [&](double longitude_deg, double latitude_deg)
        -> std::optional<RegiomontanusLunarPoint> {
        const double longitude =
            longitude_deg * kPi / 180.0;
        const double latitude =
            latitude_deg * kPi / 180.0;
        const double epsilon =
            obliquity * kPi / 180.0;
        const double cos_latitude = std::cos(latitude);
        const double sin_latitude = std::sin(latitude);
        const double x =
            cos_latitude * std::cos(longitude);
        const double y =
            cos_latitude * std::sin(longitude) *
                std::cos(epsilon) -
            sin_latitude * std::sin(epsilon);
        const double z =
            cos_latitude * std::sin(longitude) *
                std::sin(epsilon) +
            sin_latitude * std::cos(epsilon);
        const double right_ascension =
            normalize_degrees(
                std::atan2(y, x) * 180.0 / kPi);
        const double declination =
            std::asin(std::clamp(z, -1.0, 1.0)) *
            180.0 / kPi;
        if (std::abs(declination) >=
            90.0 - 1e-12) {
            return std::nullopt;
        }
        const double phi =
            geographic_latitude * kPi / 180.0;
        const double theta = ramc * kPi / 180.0;
        const double alpha =
            right_ascension * kPi / 180.0;
        const double delta =
            declination * kPi / 180.0;
        const double sx = std::sin(phi) * std::cos(theta);
        const double sy = std::sin(phi) * std::sin(theta);
        const double sz = -std::cos(phi);
        const double px = std::cos(delta) * std::cos(alpha);
        const double py = std::cos(delta) * std::sin(alpha);
        const double pz = std::sin(delta);
        const double qx = sy * pz - sz * py;
        const double qy = sz * px - sx * pz;
        const double qz = sx * py - sy * px;
        const double norm =
            std::sqrt(qx * qx + qy * qy + qz * qz);
        if (!std::isfinite(norm) || norm <= 1e-12) {
            return std::nullopt;
        }
        const double pole =
            std::asin(std::clamp(qz / norm, -1.0, 1.0)) *
            180.0 / kPi;
        if (!std::isfinite(pole)) {
            return std::nullopt;
        }
        return RegiomontanusLunarPoint{
            right_ascension, declination, pole};
    };
    const auto oblique_ascension =
        [&](const RegiomontanusLunarPoint& point,
            double pole_deg) -> std::optional<double> {
        const double argument =
            std::tan(pole_deg * kPi / 180.0) *
            std::tan(point.declination_deg * kPi / 180.0);
        if (!std::isfinite(argument) ||
            argument < -1.0 - 1e-12 ||
            argument > 1.0 + 1e-12) {
            return std::nullopt;
        }
        const double ascensional_difference =
            std::asin(std::clamp(argument, -1.0, 1.0)) *
            180.0 / kPi;
        return normalize_degrees(
            point.right_ascension_deg -
            ascensional_difference);
    };

    struct PointEntry {
        LunarPointKind kind = LunarPointKind::NorthNode;
        RegiomontanusLunarPoint point{};
        double self_w = 0.0;
    };
    std::array<PointEntry, 6> point_entries{};
    for (std::size_t index = 0; index < 6; ++index) {
        const LunarPointPosition& point =
            lunar->positions[index];
        if (!std::isfinite(point.longitude_deg)) {
            return std::unexpected(message(
                "requires finite lunar point longitudes"));
        }
        const auto derived = point_from_ecliptic(
            point.longitude_deg, 0.0);
        if (!derived) {
            return std::unexpected(message(
                "cannot define a Regiomontanus position circle for " +
                std::string(lunar_point_name(point.kind))));
        }
        const auto self_w = oblique_ascension(
            *derived, derived->pole_deg);
        if (!self_w) {
            return std::unexpected(message(
                "cannot compute an oblique ascension for " +
                std::string(lunar_point_name(point.kind)) +
                " under its Regiomontanus pole"));
        }
        point_entries[index] =
            PointEntry{point.kind, *derived, *self_w};
    }

    struct StarEntry {
        FixedStar star = FixedStar::Sirius;
        RegiomontanusLunarPoint point{};
        double self_w = 0.0;
    };
    std::vector<StarEntry> stars;
    stars.reserve(kFixedStarCount);
    for (std::size_t index = 0;
         index < kFixedStarCount; ++index) {
        const FixedStar star =
            static_cast<FixedStar>(index);
        const auto position = fixed_star_position(
            provider, star, chart.request.jd_tdb,
            star_options);
        if (!position) {
            return std::unexpected(message(
                "for " + std::string(fixed_star_name(star)) +
                ": " + position.error()));
        }
        const double longitude =
            position->ecliptic_longitude_deg;
        const double latitude =
            in_zodiaco
                ? 0.0
                : position->ecliptic_latitude_deg;
        if (!std::isfinite(longitude) ||
            !std::isfinite(latitude) ||
            latitude < -90.0 || latitude > 90.0) {
            return std::unexpected(message(
                "requires finite ecliptic coordinates for " +
                std::string(fixed_star_name(star))));
        }
        const auto point =
            point_from_ecliptic(longitude, latitude);
        if (!point) {
            continue;
        }
        const auto self_w = oblique_ascension(
            *point, point->pole_deg);
        if (!self_w) {
            continue;
        }
        stars.push_back(StarEntry{star, *point, *self_w});
    }

    PrimaryDirectionRegiomontanusStarLunarPointSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.node_model = node_model;
    result.directions.reserve(kFixedStarCount * 6);
    for (const StarEntry& star_entry : stars) {
        for (const PointEntry& point_entry : point_entries) {
            const auto w_point_under_star = oblique_ascension(
                point_entry.point,
                star_entry.point.pole_deg);
            if (!w_point_under_star) {
                continue;
            }
            const auto w_star_under_point = oblique_ascension(
                star_entry.point, point_entry.point.pole_deg);
            if (!w_star_under_point) {
                continue;
            }
            double direct_arc = normalize_degrees(
                *w_point_under_star - star_entry.self_w);
            if (direct_arc < 1e-9 ||
                direct_arc > 360.0 - 1e-9) {
                direct_arc = 0.0;
            }
            double converse_arc = normalize_degrees(
                *w_star_under_point - point_entry.self_w);
            if (converse_arc < 1e-9 ||
                converse_arc > 360.0 - 1e-9) {
                converse_arc = 0.0;
            }
            const double direct_years =
                direct_arc / options.arc_deg_per_year;
            const double converse_years =
                converse_arc == 0.0
                    ? 0.0
                    : -converse_arc /
                          options.arc_deg_per_year;
            const double direct_jd =
                chart.request.jd_tdb +
                direct_years * options.year_days;
            const double converse_jd =
                chart.request.jd_tdb +
                converse_years * options.year_days;
            if (!std::isfinite(direct_arc) ||
                !std::isfinite(converse_arc) ||
                !std::isfinite(direct_years) ||
                !std::isfinite(converse_years) ||
                !std::isfinite(direct_jd) ||
                !std::isfinite(converse_jd)) {
                return std::unexpected(message(
                    "produces a non-finite direction or date"));
            }
            result.directions.push_back(
                PrimaryDirectionRegiomontanusStarLunarPoint{
                    star_entry.star,
                    point_entry.kind,
                    direct_arc,
                    converse_arc,
                    direct_years,
                    converse_years,
                    direct_jd,
                    converse_jd,
                });
        }
    }
    return result;
}

std::expected<
    PrimaryDirectionRegiomontanusStarMidpointSet, std::string>
primary_directions_from_fixed_stars_to_midpoints_regiomontanus(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options,
    const FixedStarPositionOptions& star_options) {
    constexpr std::string_view kFeature =
        "Regiomontanus primary directions from fixed stars to "
        "midpoints";
    const auto message = [&](const std::string& detail) {
        return std::string(kFeature) + " " + detail;
    };
    const auto angles = primary_directions(chart, options);
    if (!angles) {
        return std::unexpected(message(angles.error()));
    }
    const double ramc = angles->ramc_deg;
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    const double geographic_latitude =
        chart.request.location.latitude_deg;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;
    const auto midpoints = chart_midpoints(chart);
    if (!midpoints) {
        return std::unexpected(message(midpoints.error()));
    }
    constexpr std::size_t kMidpointPairs = 66;
    if (midpoints->positions.size() != kMidpointPairs) {
        return std::unexpected(message(
            "requires 66 midpoint pairs"));
    }

    struct RegiomontanusStarMidpointPoint {
        double right_ascension_deg = 0.0;
        double declination_deg = 0.0;
        double pole_deg = 0.0;
    };
    const auto point_from_ecliptic =
        [&](double longitude_deg, double latitude_deg)
        -> std::optional<RegiomontanusStarMidpointPoint> {
        const double longitude =
            longitude_deg * kPi / 180.0;
        const double latitude =
            latitude_deg * kPi / 180.0;
        const double epsilon =
            obliquity * kPi / 180.0;
        const double cos_latitude = std::cos(latitude);
        const double sin_latitude = std::sin(latitude);
        const double x =
            cos_latitude * std::cos(longitude);
        const double y =
            cos_latitude * std::sin(longitude) *
                std::cos(epsilon) -
            sin_latitude * std::sin(epsilon);
        const double z =
            cos_latitude * std::sin(longitude) *
                std::sin(epsilon) +
            sin_latitude * std::cos(epsilon);
        const double right_ascension =
            normalize_degrees(
                std::atan2(y, x) * 180.0 / kPi);
        const double declination =
            std::asin(std::clamp(z, -1.0, 1.0)) *
            180.0 / kPi;
        if (std::abs(declination) >=
            90.0 - 1e-12) {
            return std::nullopt;
        }
        const double phi =
            geographic_latitude * kPi / 180.0;
        const double theta = ramc * kPi / 180.0;
        const double alpha =
            right_ascension * kPi / 180.0;
        const double delta =
            declination * kPi / 180.0;
        const double sx = std::sin(phi) * std::cos(theta);
        const double sy = std::sin(phi) * std::sin(theta);
        const double sz = -std::cos(phi);
        const double px = std::cos(delta) * std::cos(alpha);
        const double py = std::cos(delta) * std::sin(alpha);
        const double pz = std::sin(delta);
        const double qx = sy * pz - sz * py;
        const double qy = sz * px - sx * pz;
        const double qz = sx * py - sy * px;
        const double norm =
            std::sqrt(qx * qx + qy * qy + qz * qz);
        if (!std::isfinite(norm) || norm <= 1e-12) {
            return std::nullopt;
        }
        const double pole =
            std::asin(std::clamp(qz / norm, -1.0, 1.0)) *
            180.0 / kPi;
        if (!std::isfinite(pole)) {
            return std::nullopt;
        }
        return RegiomontanusStarMidpointPoint{
            right_ascension, declination, pole};
    };
    const auto oblique_ascension =
        [&](const RegiomontanusStarMidpointPoint& point,
            double pole_deg) -> std::optional<double> {
        const double argument =
            std::tan(pole_deg * kPi / 180.0) *
            std::tan(point.declination_deg * kPi / 180.0);
        if (!std::isfinite(argument) ||
            argument < -1.0 - 1e-12 ||
            argument > 1.0 + 1e-12) {
            return std::nullopt;
        }
        const double ascensional_difference =
            std::asin(std::clamp(argument, -1.0, 1.0)) *
            180.0 / kPi;
        return normalize_degrees(
            point.right_ascension_deg -
            ascensional_difference);
    };

    struct MidpointEntry {
        MidpointAnchor first = MidpointAnchor::Sun;
        MidpointAnchor second = MidpointAnchor::Moon;
        bool opposite = false;
        RegiomontanusStarMidpointPoint point{};
        double self_w = 0.0;
    };
    std::array<MidpointEntry, kMidpointPairs * 2> midpoint_entries{};
    for (std::size_t pair_index = 0;
         pair_index < kMidpointPairs; ++pair_index) {
        const MidpointPosition& midpoint =
            midpoints->positions[pair_index];
        for (std::size_t pole_index = 0;
             pole_index < 2; ++pole_index) {
            const double longitude =
                pole_index == 0
                    ? midpoint.direct_longitude_deg
                    : midpoint.opposite_longitude_deg;
            if (!std::isfinite(longitude)) {
                return std::unexpected(message(
                    "requires finite midpoint longitudes"));
            }
            const auto point = point_from_ecliptic(
                longitude, 0.0);
            if (!point) {
                return std::unexpected(message(
                    "cannot define a Regiomontanus position circle "
                    "for the midpoint of " +
                    std::string(midpoint_anchor_name(
                        midpoint.first)) +
                    "/" +
                    std::string(midpoint_anchor_name(
                        midpoint.second))));
            }
            const auto self_w = oblique_ascension(
                *point, point->pole_deg);
            if (!self_w) {
                return std::unexpected(message(
                    "cannot compute an oblique ascension for the "
                    "midpoint of " +
                    std::string(midpoint_anchor_name(
                        midpoint.first)) +
                    "/" +
                    std::string(midpoint_anchor_name(
                        midpoint.second)) +
                    " under its Regiomontanus pole"));
            }
            midpoint_entries[pair_index * 2 + pole_index] =
                MidpointEntry{
                    midpoint.first,
                    midpoint.second,
                    pole_index == 1,
                    *point,
                    *self_w,
                };
        }
    }

    struct StarEntry {
        FixedStar star = FixedStar::Sirius;
        RegiomontanusStarMidpointPoint point{};
        double self_w = 0.0;
    };
    std::vector<StarEntry> stars;
    stars.reserve(kFixedStarCount);
    for (std::size_t index = 0;
         index < kFixedStarCount; ++index) {
        const FixedStar star =
            static_cast<FixedStar>(index);
        const auto position = fixed_star_position(
            provider, star, chart.request.jd_tdb,
            star_options);
        if (!position) {
            return std::unexpected(message(
                "for " + std::string(fixed_star_name(star)) +
                ": " + position.error()));
        }
        const double longitude =
            position->ecliptic_longitude_deg;
        const double latitude =
            in_zodiaco
                ? 0.0
                : position->ecliptic_latitude_deg;
        if (!std::isfinite(longitude) ||
            !std::isfinite(latitude) ||
            latitude < -90.0 || latitude > 90.0) {
            return std::unexpected(message(
                "requires finite ecliptic coordinates for " +
                std::string(fixed_star_name(star))));
        }
        const auto point =
            point_from_ecliptic(longitude, latitude);
        if (!point) {
            continue;
        }
        const auto self_w = oblique_ascension(
            *point, point->pole_deg);
        if (!self_w) {
            continue;
        }
        stars.push_back(StarEntry{star, *point, *self_w});
    }

    PrimaryDirectionRegiomontanusStarMidpointSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(
        kFixedStarCount * kMidpointPairs * 2);
    for (const StarEntry& star_entry : stars) {
        for (const MidpointEntry& midpoint :
             midpoint_entries) {
            const auto w_point_under_star = oblique_ascension(
                midpoint.point,
                star_entry.point.pole_deg);
            if (!w_point_under_star) {
                continue;
            }
            const auto w_star_under_point = oblique_ascension(
                star_entry.point, midpoint.point.pole_deg);
            if (!w_star_under_point) {
                continue;
            }
            double direct_arc = normalize_degrees(
                *w_point_under_star - star_entry.self_w);
            if (direct_arc < 1e-9 ||
                direct_arc > 360.0 - 1e-9) {
                direct_arc = 0.0;
            }
            double converse_arc = normalize_degrees(
                *w_star_under_point - midpoint.self_w);
            if (converse_arc < 1e-9 ||
                converse_arc > 360.0 - 1e-9) {
                converse_arc = 0.0;
            }
            const double direct_years =
                direct_arc / options.arc_deg_per_year;
            const double converse_years =
                converse_arc == 0.0
                    ? 0.0
                    : -converse_arc /
                          options.arc_deg_per_year;
            const double direct_jd =
                chart.request.jd_tdb +
                direct_years * options.year_days;
            const double converse_jd =
                chart.request.jd_tdb +
                converse_years * options.year_days;
            if (!std::isfinite(direct_arc) ||
                !std::isfinite(converse_arc) ||
                !std::isfinite(direct_years) ||
                !std::isfinite(converse_years) ||
                !std::isfinite(direct_jd) ||
                !std::isfinite(converse_jd)) {
                return std::unexpected(message(
                    "produces a non-finite direction or date"));
            }
            result.directions.push_back(
                PrimaryDirectionRegiomontanusStarMidpoint{
                    star_entry.star,
                    midpoint.first,
                    midpoint.second,
                    midpoint.opposite,
                    direct_arc,
                    converse_arc,
                    direct_years,
                    converse_years,
                    direct_jd,
                    converse_jd,
                });
        }
    }
    return result;
}

std::expected<
    PrimaryDirectionRegiomontanusStarPairSet, std::string>
primary_directions_between_fixed_stars_regiomontanus(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options,
    const FixedStarPositionOptions& star_options) {
    constexpr std::string_view kFeature =
        "Regiomontanus primary directions between fixed stars";
    const auto message = [&](const std::string& detail) {
        return std::string(kFeature) + " " + detail;
    };
    const auto angles = primary_directions(chart, options);
    if (!angles) {
        return std::unexpected(message(angles.error()));
    }
    const double ramc = angles->ramc_deg;
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    const double geographic_latitude =
        chart.request.location.latitude_deg;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;

    struct RegiomontanusPairPoint {
        double right_ascension_deg = 0.0;
        double declination_deg = 0.0;
        double pole_deg = 0.0;
    };
    const auto point_from_ecliptic =
        [&](double longitude_deg, double latitude_deg)
        -> std::optional<RegiomontanusPairPoint> {
        const double longitude =
            longitude_deg * kPi / 180.0;
        const double latitude =
            latitude_deg * kPi / 180.0;
        const double epsilon =
            obliquity * kPi / 180.0;
        const double cos_latitude = std::cos(latitude);
        const double sin_latitude = std::sin(latitude);
        const double x =
            cos_latitude * std::cos(longitude);
        const double y =
            cos_latitude * std::sin(longitude) *
                std::cos(epsilon) -
            sin_latitude * std::sin(epsilon);
        const double z =
            cos_latitude * std::sin(longitude) *
                std::sin(epsilon) +
            sin_latitude * std::cos(epsilon);
        const double right_ascension =
            normalize_degrees(
                std::atan2(y, x) * 180.0 / kPi);
        const double declination =
            std::asin(std::clamp(z, -1.0, 1.0)) *
            180.0 / kPi;
        if (std::abs(declination) >=
            90.0 - 1e-12) {
            return std::nullopt;
        }
        const double phi =
            geographic_latitude * kPi / 180.0;
        const double theta = ramc * kPi / 180.0;
        const double alpha =
            right_ascension * kPi / 180.0;
        const double delta =
            declination * kPi / 180.0;
        const double sx = std::sin(phi) * std::cos(theta);
        const double sy = std::sin(phi) * std::sin(theta);
        const double sz = -std::cos(phi);
        const double px = std::cos(delta) * std::cos(alpha);
        const double py = std::cos(delta) * std::sin(alpha);
        const double pz = std::sin(delta);
        const double qx = sy * pz - sz * py;
        const double qy = sz * px - sx * pz;
        const double qz = sx * py - sy * px;
        const double norm =
            std::sqrt(qx * qx + qy * qy + qz * qz);
        if (!std::isfinite(norm) || norm <= 1e-12) {
            return std::nullopt;
        }
        const double pole =
            std::asin(std::clamp(qz / norm, -1.0, 1.0)) *
            180.0 / kPi;
        if (!std::isfinite(pole)) {
            return std::nullopt;
        }
        return RegiomontanusPairPoint{
            right_ascension, declination, pole};
    };
    const auto oblique_ascension =
        [&](const RegiomontanusPairPoint& point,
            double pole_deg) -> std::optional<double> {
        const double argument =
            std::tan(pole_deg * kPi / 180.0) *
            std::tan(point.declination_deg * kPi / 180.0);
        if (!std::isfinite(argument) ||
            argument < -1.0 - 1e-12 ||
            argument > 1.0 + 1e-12) {
            return std::nullopt;
        }
        const double ascensional_difference =
            std::asin(std::clamp(argument, -1.0, 1.0)) *
            180.0 / kPi;
        return normalize_degrees(
            point.right_ascension_deg -
            ascensional_difference);
    };

    struct StarEntry {
        FixedStar star = FixedStar::Sirius;
        RegiomontanusPairPoint point{};
        double self_w = 0.0;
    };
    std::vector<StarEntry> stars;
    stars.reserve(kFixedStarCount);
    for (std::size_t index = 0;
         index < kFixedStarCount; ++index) {
        const FixedStar star =
            static_cast<FixedStar>(index);
        const auto position = fixed_star_position(
            provider, star, chart.request.jd_tdb,
            star_options);
        if (!position) {
            return std::unexpected(message(
                "for " + std::string(fixed_star_name(star)) +
                ": " + position.error()));
        }
        const double longitude =
            position->ecliptic_longitude_deg;
        const double latitude =
            in_zodiaco
                ? 0.0
                : position->ecliptic_latitude_deg;
        if (!std::isfinite(longitude) ||
            !std::isfinite(latitude) ||
            latitude < -90.0 || latitude > 90.0) {
            return std::unexpected(message(
                "requires finite ecliptic coordinates for " +
                std::string(fixed_star_name(star))));
        }
        const auto point =
            point_from_ecliptic(longitude, latitude);
        if (!point) {
            continue;
        }
        const auto self_w = oblique_ascension(
            *point, point->pole_deg);
        if (!self_w) {
            continue;
        }
        stars.push_back(StarEntry{star, *point, *self_w});
    }

    PrimaryDirectionRegiomontanusStarPairSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(
        stars.size() * (stars.size() > 0 ? stars.size() - 1 : 0));
    for (const StarEntry& significator : stars) {
        for (const StarEntry& promissor : stars) {
            if (significator.star == promissor.star) {
                continue;
            }
            const auto w_promissor_under_significator =
                oblique_ascension(
                    promissor.point,
                    significator.point.pole_deg);
            if (!w_promissor_under_significator) {
                continue;
            }
            const auto w_significator_under_promissor =
                oblique_ascension(
                    significator.point,
                    promissor.point.pole_deg);
            if (!w_significator_under_promissor) {
                continue;
            }
            double direct_arc = normalize_degrees(
                *w_promissor_under_significator -
                significator.self_w);
            if (direct_arc < 1e-9 ||
                direct_arc > 360.0 - 1e-9) {
                direct_arc = 0.0;
            }
            double converse_arc = normalize_degrees(
                *w_significator_under_promissor -
                promissor.self_w);
            if (converse_arc < 1e-9 ||
                converse_arc > 360.0 - 1e-9) {
                converse_arc = 0.0;
            }
            const double direct_years =
                direct_arc / options.arc_deg_per_year;
            const double converse_years =
                converse_arc == 0.0
                    ? 0.0
                    : -converse_arc /
                          options.arc_deg_per_year;
            const double direct_jd =
                chart.request.jd_tdb +
                direct_years * options.year_days;
            const double converse_jd =
                chart.request.jd_tdb +
                converse_years * options.year_days;
            if (!std::isfinite(direct_arc) ||
                !std::isfinite(converse_arc) ||
                !std::isfinite(direct_years) ||
                !std::isfinite(converse_years) ||
                !std::isfinite(direct_jd) ||
                !std::isfinite(converse_jd)) {
                return std::unexpected(message(
                    "produces a non-finite direction or date"));
            }
            result.directions.push_back(
                PrimaryDirectionRegiomontanusStarPair{
                    significator.star,
                    promissor.star,
                    direct_arc,
                    converse_arc,
                    direct_years,
                    converse_years,
                    direct_jd,
                    converse_jd,
                });
        }
    }
    return result;
}

std::expected<
    PrimaryDirectionRegiomontanusStarCuspSet, std::string>
primary_directions_from_fixed_stars_to_house_cusps_regiomontanus(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options,
    const FixedStarPositionOptions& star_options) {
    constexpr std::string_view kFeature =
        "Regiomontanus primary directions from fixed stars to "
        "house cusps";
    const auto message = [&](const std::string& detail) {
        return std::string(kFeature) + " " + detail;
    };
    const auto angles = primary_directions(chart, options);
    if (!angles) {
        return std::unexpected(message(angles.error()));
    }
    const double ramc = angles->ramc_deg;
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    const double geographic_latitude =
        chart.request.location.latitude_deg;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;
    const double tan_latitude =
        std::tan(geographic_latitude * kPi / 180.0);

    struct RegiomontanusCuspStarPoint {
        double right_ascension_deg = 0.0;
        double declination_deg = 0.0;
        double pole_deg = 0.0;
    };
    const auto point_from_ecliptic =
        [&](double longitude_deg, double latitude_deg)
        -> std::optional<RegiomontanusCuspStarPoint> {
        const double longitude =
            longitude_deg * kPi / 180.0;
        const double latitude =
            latitude_deg * kPi / 180.0;
        const double epsilon =
            obliquity * kPi / 180.0;
        const double cos_latitude = std::cos(latitude);
        const double sin_latitude = std::sin(latitude);
        const double x =
            cos_latitude * std::cos(longitude);
        const double y =
            cos_latitude * std::sin(longitude) *
                std::cos(epsilon) -
            sin_latitude * std::sin(epsilon);
        const double z =
            cos_latitude * std::sin(longitude) *
                std::sin(epsilon) +
            sin_latitude * std::cos(epsilon);
        const double right_ascension =
            normalize_degrees(
                std::atan2(y, x) * 180.0 / kPi);
        const double declination =
            std::asin(std::clamp(z, -1.0, 1.0)) *
            180.0 / kPi;
        if (std::abs(declination) >=
            90.0 - 1e-12) {
            return std::nullopt;
        }
        const double phi =
            geographic_latitude * kPi / 180.0;
        const double theta = ramc * kPi / 180.0;
        const double alpha =
            right_ascension * kPi / 180.0;
        const double delta =
            declination * kPi / 180.0;
        const double sx = std::sin(phi) * std::cos(theta);
        const double sy = std::sin(phi) * std::sin(theta);
        const double sz = -std::cos(phi);
        const double px = std::cos(delta) * std::cos(alpha);
        const double py = std::cos(delta) * std::sin(alpha);
        const double pz = std::sin(delta);
        const double qx = sy * pz - sz * py;
        const double qy = sz * px - sx * pz;
        const double qz = sx * py - sy * px;
        const double norm =
            std::sqrt(qx * qx + qy * qy + qz * qz);
        if (!std::isfinite(norm) || norm <= 1e-12) {
            return std::nullopt;
        }
        const double pole =
            std::asin(std::clamp(qz / norm, -1.0, 1.0)) *
            180.0 / kPi;
        if (!std::isfinite(pole)) {
            return std::nullopt;
        }
        return RegiomontanusCuspStarPoint{
            right_ascension, declination, pole};
    };
    const auto oblique_ascension =
        [&](const RegiomontanusCuspStarPoint& point,
            double pole_deg) -> std::optional<double> {
        const double argument =
            std::tan(pole_deg * kPi / 180.0) *
            std::tan(point.declination_deg * kPi / 180.0);
        if (!std::isfinite(argument) ||
            argument < -1.0 - 1e-12 ||
            argument > 1.0 + 1e-12) {
            return std::nullopt;
        }
        const double ascensional_difference =
            std::asin(std::clamp(argument, -1.0, 1.0)) *
            180.0 / kPi;
        return normalize_degrees(
            point.right_ascension_deg -
            ascensional_difference);
    };
    const auto is_angle_house =
        [](std::uint8_t house) noexcept {
        return house == 1 || house == 4 ||
               house == 7 || house == 10;
    };

    struct CuspEntry {
        RegiomontanusCuspStarPoint point{};
        double self_w = 0.0;
    };
    std::array<CuspEntry, kHouseCount> cusp_entries{};
    for (std::uint8_t house = 1;
         house <= static_cast<std::uint8_t>(kHouseCount);
         ++house) {
        if (is_angle_house(house)) {
            continue;
        }
        const std::size_t index =
            static_cast<std::size_t>(house) - 1;
        const double longitude =
            chart.houses.cusp_longitudes_deg[index];
        if (!std::isfinite(longitude)) {
            return std::unexpected(message(
                "requires finite ecliptic longitude for cusp " +
                std::to_string(house)));
        }
        const auto point = point_from_ecliptic(
            longitude, 0.0);
        if (!point) {
            return std::unexpected(message(
                "cannot define a Regiomontanus position circle "
                "for cusp " + std::to_string(house)));
        }
        const auto self_w = oblique_ascension(
            *point, point->pole_deg);
        if (!self_w) {
            return std::unexpected(message(
                "cannot compute an oblique ascension for cusp " +
                std::to_string(house) +
                " under its Regiomontanus pole"));
        }
        cusp_entries[index] = CuspEntry{*point, *self_w};
    }

    PrimaryDirectionRegiomontanusStarCuspSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(kFixedStarCount * kHouseCount);
    for (std::size_t star_index = 0;
         star_index < kFixedStarCount; ++star_index) {
        const FixedStar star =
            static_cast<FixedStar>(star_index);
        const auto position = fixed_star_position(
            provider, star, chart.request.jd_tdb,
            star_options);
        if (!position) {
            return std::unexpected(message(
                "for " + std::string(fixed_star_name(star)) +
                ": " + position.error()));
        }
        const double longitude =
            position->ecliptic_longitude_deg;
        const double latitude =
            in_zodiaco
                ? 0.0
                : position->ecliptic_latitude_deg;
        if (!std::isfinite(longitude) ||
            !std::isfinite(latitude) ||
            latitude < -90.0 || latitude > 90.0) {
            return std::unexpected(message(
                "requires finite ecliptic coordinates for " +
                std::string(fixed_star_name(star))));
        }
        const auto star_point = point_from_ecliptic(
            longitude, latitude);
        if (!star_point) {
            continue;
        }
        const auto star_self_w = oblique_ascension(
            *star_point, star_point->pole_deg);
        if (!star_self_w) {
            continue;
        }
        const double ad_argument =
            tan_latitude *
            std::tan(star_point->declination_deg *
                     kPi / 180.0);
        if (!std::isfinite(ad_argument) ||
            ad_argument < -1.0 - 1e-12 ||
            ad_argument > 1.0 + 1e-12) {
            continue;
        }
        const double ad =
            std::asin(std::clamp(ad_argument, -1.0, 1.0)) *
            180.0 / kPi;
        const double oblique_ascension_deg =
            normalize_degrees(
                star_point->right_ascension_deg - ad);
        const double oblique_descension_deg =
            normalize_degrees(
                star_point->right_ascension_deg + ad);
        for (std::uint8_t house = 1;
             house <= static_cast<std::uint8_t>(kHouseCount);
             ++house) {
            double direct_arc = 0.0;
            double converse_arc = 0.0;
            if (is_angle_house(house)) {
                double source_deg = 0.0;
                double target_deg = 0.0;
                switch (house) {
                    case 1:
                        source_deg = oblique_ascension_deg;
                        target_deg = ramc + 90.0;
                        break;
                    case 4:
                        source_deg =
                            star_point->right_ascension_deg;
                        target_deg = ramc + 180.0;
                        break;
                    case 7:
                        source_deg = oblique_descension_deg;
                        target_deg = ramc + 270.0;
                        break;
                    case 10:
                        source_deg =
                            star_point->right_ascension_deg;
                        target_deg = ramc;
                        break;
                    default:
                        break;
                }
                direct_arc = normalize_degrees(
                    source_deg - target_deg);
                if (direct_arc < 1e-9 ||
                    direct_arc > 360.0 - 1e-9) {
                    direct_arc = 0.0;
                }
                converse_arc =
                    direct_arc == 0.0
                        ? 0.0
                        : 360.0 - direct_arc;
            } else {
                const CuspEntry& cusp =
                    cusp_entries[static_cast<std::size_t>(
                                     house) -
                                 1];
                const auto w_cusp_under_star =
                    oblique_ascension(
                        cusp.point,
                        star_point->pole_deg);
                if (!w_cusp_under_star) {
                    continue;
                }
                const auto w_star_under_cusp =
                    oblique_ascension(
                        *star_point, cusp.point.pole_deg);
                if (!w_star_under_cusp) {
                    continue;
                }
                direct_arc = normalize_degrees(
                    *w_cusp_under_star - *star_self_w);
                if (direct_arc < 1e-9 ||
                    direct_arc > 360.0 - 1e-9) {
                    direct_arc = 0.0;
                }
                converse_arc = normalize_degrees(
                    *w_star_under_cusp - cusp.self_w);
                if (converse_arc < 1e-9 ||
                    converse_arc > 360.0 - 1e-9) {
                    converse_arc = 0.0;
                }
            }
            const double direct_years =
                direct_arc / options.arc_deg_per_year;
            const double converse_years =
                converse_arc == 0.0
                    ? 0.0
                    : -converse_arc /
                          options.arc_deg_per_year;
            const double direct_jd =
                chart.request.jd_tdb +
                direct_years * options.year_days;
            const double converse_jd =
                chart.request.jd_tdb +
                converse_years * options.year_days;
            if (!std::isfinite(direct_arc) ||
                !std::isfinite(converse_arc) ||
                !std::isfinite(direct_years) ||
                !std::isfinite(converse_years) ||
                !std::isfinite(direct_jd) ||
                !std::isfinite(converse_jd)) {
                return std::unexpected(message(
                    "produces a non-finite direction or date"));
            }
            result.directions.push_back(
                PrimaryDirectionRegiomontanusStarCusp{
                    star,
                    house,
                    direct_arc,
                    converse_arc,
                    direct_years,
                    converse_years,
                    direct_jd,
                    converse_jd,
                });
        }
    }
    return result;
}

std::expected<PrimaryDirectionStarAuxiliaryPointSet, std::string>
primary_directions_from_fixed_stars_to_auxiliary_points(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options,
    const FixedStarPositionOptions& star_options) {
    constexpr std::string_view kFeature =
        "primary directions from fixed stars to auxiliary points";
    if (!std::isfinite(options.arc_deg_per_year) ||
        !(options.arc_deg_per_year > 0.0)) {
        return std::unexpected(
            std::string(kFeature) +
            " arc_deg_per_year must be finite and greater than zero");
    }
    if (!std::isfinite(options.year_days) ||
        !(options.year_days > 0.0)) {
        return std::unexpected(
            std::string(kFeature) +
            " year_days must be finite and greater than zero");
    }
    switch (options.frame) {
        case PrimaryDirectionFrame::InMundo:
        case PrimaryDirectionFrame::InZodiaco:
            break;
        default:
            return std::unexpected(
                std::string(kFeature) + " requires a valid frame");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            std::string(kFeature) + " requires a finite natal TDB");
    }
    if (!std::isfinite(chart.orientation.gast_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a finite Greenwich apparent sidereal time");
    }
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    if (!std::isfinite(obliquity) || !(obliquity > 0.0) ||
        !(obliquity < 90.0)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires true obliquity finite in (0, 90) degrees");
    }
    const double latitude_deg =
        chart.request.location.latitude_deg;
    if (!std::isfinite(latitude_deg) ||
        !(latitude_deg > -90.0) ||
        !(latitude_deg < 90.0) ||
        !std::isfinite(chart.request.location.longitude_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a valid geographic location");
    }
    const auto points = auxiliary_points(chart);
    if (!points) {
        return std::unexpected(
            std::string(kFeature) + ": " + points.error());
    }
    const double ramc = qizheng::local_apparent_sidereal_time_deg(
        chart.orientation.gast_deg, chart.request.location);
    const double tan_latitude =
        std::tan(latitude_deg * kPi / 180.0);
    const double obliquity_rad = obliquity * kPi / 180.0;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;

    struct SemiArc {
        double semi_arc = 0.0;
        double meridian_distance = 0.0;
    };
    const auto semi_arc_for =
        [&](double right_ascension, double declination_deg)
        -> std::expected<SemiArc, std::string> {
        if (std::abs(declination_deg) >= 90.0 - 1e-12) {
            return std::unexpected(
                "cannot compute an ascensional difference at a "
                "celestial pole");
        }
        const double argument =
            tan_latitude *
            std::tan(declination_deg * kPi / 180.0);
        if (!std::isfinite(argument) ||
            argument < -1.0 - 1e-12 ||
            argument > 1.0 + 1e-12) {
            return std::unexpected(
                "cannot compute an ascensional difference at the "
                "natal latitude");
        }
        const double ascensional_difference =
            std::asin(std::clamp(argument, -1.0, 1.0)) *
            180.0 / kPi;
        const double diurnal_semi_arc =
            90.0 + ascensional_difference;
        const double nocturnal_semi_arc =
            90.0 - ascensional_difference;
        double hour_angle =
            std::fmod(ramc - right_ascension, 360.0);
        if (hour_angle < 0.0) {
            hour_angle += 360.0;
        }
        if (hour_angle > 180.0) {
            hour_angle -= 360.0;
        }
        const bool upper =
            std::abs(hour_angle) < diurnal_semi_arc;
        const double semi_arc =
            upper ? diurnal_semi_arc : nocturnal_semi_arc;
        double meridian_distance =
            upper ? std::abs(hour_angle)
                  : 180.0 - std::abs(hour_angle);
        if (!(semi_arc > 1e-9) ||
            !std::isfinite(semi_arc) ||
            !std::isfinite(meridian_distance) ||
            meridian_distance < -1e-9 ||
            meridian_distance > semi_arc + 1e-9) {
            return std::unexpected(
                "cannot compute a proportional semi-arc at the "
                "natal latitude");
        }
        return SemiArc{
            semi_arc,
            std::clamp(meridian_distance, 0.0, semi_arc)};
    };

    std::array<SemiArc, 4> point_arcs{};
    for (std::size_t index = 0;
         index < points->positions.size(); ++index) {
        const AuxiliaryPointPosition& point =
            points->positions[index];
        if (!std::isfinite(point.longitude_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite auxiliary point longitudes");
        }
        const double longitude_rad =
            point.longitude_deg * kPi / 180.0;
        const double x = std::cos(longitude_rad);
        const double y =
            std::sin(longitude_rad) *
            std::cos(obliquity_rad);
        const double z =
            std::sin(longitude_rad) *
            std::sin(obliquity_rad);
        const double ra = normalize_degrees(
            std::atan2(y, x) * 180.0 / kPi);
        const double dec =
            std::asin(std::clamp(z, -1.0, 1.0)) *
            180.0 / kPi;
        const auto derived = semi_arc_for(ra, dec);
        if (!derived) {
            return std::unexpected(
                std::string(kFeature) + " for auxiliary point " +
                std::string(auxiliary_point_name(point.kind)) +
                ": " + derived.error());
        }
        point_arcs[index] = *derived;
    }

    PrimaryDirectionStarAuxiliaryPointSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(kFixedStarCount * 4);
    for (std::size_t index = 0; index < kFixedStarCount;
         ++index) {
        const FixedStar star =
            static_cast<FixedStar>(index);
        const auto position = fixed_star_position(
            provider, star, chart.request.jd_tdb,
            star_options);
        if (!position) {
            return std::unexpected(
                std::string(kFeature) + " for " +
                std::string(fixed_star_name(star)) + ": " +
                position.error());
        }
        const double longitude =
            position->ecliptic_longitude_deg;
        const double latitude =
            in_zodiaco
                ? 0.0
                : position->ecliptic_latitude_deg;
        if (!std::isfinite(longitude) ||
            !std::isfinite(latitude) ||
            latitude < -90.0 || latitude > 90.0) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite ecliptic coordinates for " +
                std::string(fixed_star_name(star)));
        }
        double right_ascension =
            position->right_ascension_deg;
        double declination_deg =
            position->declination_deg;
        if (in_zodiaco) {
            const double longitude_rad =
                longitude * kPi / 180.0;
            const double x = std::cos(longitude_rad);
            const double y =
                std::sin(longitude_rad) *
                std::cos(obliquity_rad);
            const double z =
                std::sin(longitude_rad) *
                std::sin(obliquity_rad);
            right_ascension = normalize_degrees(
                std::atan2(y, x) * 180.0 / kPi);
            declination_deg = std::asin(
                std::clamp(z, -1.0, 1.0)) * 180.0 / kPi;
        }
        if (!std::isfinite(right_ascension) ||
            !std::isfinite(declination_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite equatorial coordinates for " +
                std::string(fixed_star_name(star)));
        }
        const auto star_arc =
            semi_arc_for(right_ascension, declination_deg);
        if (!star_arc) {
            continue;  // Star cannot rise at the natal latitude.
        }
        for (std::size_t point_index = 0;
             point_index < point_arcs.size(); ++point_index) {
            const SemiArc& point_arc = point_arcs[point_index];
            double direct_arc = std::abs(
                point_arc.meridian_distance -
                point_arc.semi_arc *
                    (star_arc->meridian_distance /
                     star_arc->semi_arc));
            double converse_arc = std::abs(
                star_arc->meridian_distance -
                star_arc->semi_arc *
                    (point_arc.meridian_distance /
                     point_arc.semi_arc));
            if (direct_arc < 1e-9 ||
                direct_arc > 360.0 - 1e-9) {
                direct_arc = 0.0;
            }
            if (converse_arc < 1e-9 ||
                converse_arc > 360.0 - 1e-9) {
                converse_arc = 0.0;
            }
            const double direct_years =
                direct_arc / options.arc_deg_per_year;
            const double converse_years =
                converse_arc == 0.0
                    ? 0.0
                    : -converse_arc /
                          options.arc_deg_per_year;
            const double direct_jd =
                chart.request.jd_tdb +
                direct_years * options.year_days;
            const double converse_jd =
                chart.request.jd_tdb +
                converse_years * options.year_days;
            if (!std::isfinite(direct_arc) ||
                !std::isfinite(converse_arc) ||
                !std::isfinite(direct_years) ||
                !std::isfinite(converse_years) ||
                !std::isfinite(direct_jd) ||
                !std::isfinite(converse_jd)) {
                return std::unexpected(
                    std::string(kFeature) +
                    " produces a non-finite direction or date");
            }
            result.directions.push_back(
                PrimaryDirectionStarAuxiliaryPoint{
                    star,
                    points->positions[point_index].kind,
                    direct_arc,
                    converse_arc,
                    direct_years,
                    converse_years,
                    direct_jd,
                    converse_jd,
                });
        }
    }
    return result;
}

std::expected<PrimaryDirectionStarMidpointSet, std::string>
primary_directions_from_fixed_stars_to_midpoints(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options,
    const FixedStarPositionOptions& star_options) {
    constexpr std::string_view kFeature =
        "primary directions from fixed stars to midpoints";
    if (!std::isfinite(options.arc_deg_per_year) ||
        !(options.arc_deg_per_year > 0.0)) {
        return std::unexpected(
            std::string(kFeature) +
            " arc_deg_per_year must be finite and greater than zero");
    }
    if (!std::isfinite(options.year_days) ||
        !(options.year_days > 0.0)) {
        return std::unexpected(
            std::string(kFeature) +
            " year_days must be finite and greater than zero");
    }
    switch (options.frame) {
        case PrimaryDirectionFrame::InMundo:
        case PrimaryDirectionFrame::InZodiaco:
            break;
        default:
            return std::unexpected(
                std::string(kFeature) + " requires a valid frame");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            std::string(kFeature) + " requires a finite natal TDB");
    }
    if (!std::isfinite(chart.orientation.gast_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a finite Greenwich apparent sidereal time");
    }
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    if (!std::isfinite(obliquity) || !(obliquity > 0.0) ||
        !(obliquity < 90.0)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires true obliquity finite in (0, 90) degrees");
    }
    const double latitude_deg =
        chart.request.location.latitude_deg;
    if (!std::isfinite(latitude_deg) ||
        !(latitude_deg > -90.0) ||
        !(latitude_deg < 90.0) ||
        !std::isfinite(chart.request.location.longitude_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a valid geographic location");
    }
    const auto midpoints = chart_midpoints(chart);
    if (!midpoints) {
        return std::unexpected(
            std::string(kFeature) + ": " + midpoints.error());
    }
    const double ramc = qizheng::local_apparent_sidereal_time_deg(
        chart.orientation.gast_deg, chart.request.location);
    const double tan_latitude =
        std::tan(latitude_deg * kPi / 180.0);
    const double obliquity_rad = obliquity * kPi / 180.0;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;

    struct SemiArc {
        double semi_arc = 0.0;
        double meridian_distance = 0.0;
    };
    const auto semi_arc_for =
        [&](double right_ascension, double declination_deg)
        -> std::expected<SemiArc, std::string> {
        if (std::abs(declination_deg) >= 90.0 - 1e-12) {
            return std::unexpected(
                "cannot compute an ascensional difference at a "
                "celestial pole");
        }
        const double argument =
            tan_latitude *
            std::tan(declination_deg * kPi / 180.0);
        if (!std::isfinite(argument) ||
            argument < -1.0 - 1e-12 ||
            argument > 1.0 + 1e-12) {
            return std::unexpected(
                "cannot compute an ascensional difference at the "
                "natal latitude");
        }
        const double ascensional_difference =
            std::asin(std::clamp(argument, -1.0, 1.0)) *
            180.0 / kPi;
        const double diurnal_semi_arc =
            90.0 + ascensional_difference;
        const double nocturnal_semi_arc =
            90.0 - ascensional_difference;
        double hour_angle =
            std::fmod(ramc - right_ascension, 360.0);
        if (hour_angle < 0.0) {
            hour_angle += 360.0;
        }
        if (hour_angle > 180.0) {
            hour_angle -= 360.0;
        }
        const bool upper =
            std::abs(hour_angle) < diurnal_semi_arc;
        const double semi_arc =
            upper ? diurnal_semi_arc : nocturnal_semi_arc;
        double meridian_distance =
            upper ? std::abs(hour_angle)
                  : 180.0 - std::abs(hour_angle);
        if (!(semi_arc > 1e-9) ||
            !std::isfinite(semi_arc) ||
            !std::isfinite(meridian_distance) ||
            meridian_distance < -1e-9 ||
            meridian_distance > semi_arc + 1e-9) {
            return std::unexpected(
                "cannot compute a proportional semi-arc at the "
                "natal latitude");
        }
        return SemiArc{
            semi_arc,
            std::clamp(meridian_distance, 0.0, semi_arc)};
    };

    struct MidpointArc {
        MidpointAnchor first = MidpointAnchor::Sun;
        MidpointAnchor second = MidpointAnchor::Moon;
        bool opposite = false;
        SemiArc arc{};
    };
    std::vector<MidpointArc> midpoint_arcs;
    midpoint_arcs.reserve(midpoints->positions.size() * 2);
    for (const MidpointPosition& midpoint :
         midpoints->positions) {
        const std::array<double, 2> longitudes = {
            midpoint.direct_longitude_deg,
            midpoint.opposite_longitude_deg,
        };
        for (std::size_t polarity = 0; polarity < 2;
             ++polarity) {
            const double longitude = longitudes[polarity];
            if (!std::isfinite(longitude)) {
                return std::unexpected(
                    std::string(kFeature) +
                    " requires finite midpoint longitudes");
            }
            const double longitude_rad =
                longitude * kPi / 180.0;
            const double x = std::cos(longitude_rad);
            const double y =
                std::sin(longitude_rad) *
                std::cos(obliquity_rad);
            const double z =
                std::sin(longitude_rad) *
                std::sin(obliquity_rad);
            const double ra = normalize_degrees(
                std::atan2(y, x) * 180.0 / kPi);
            const double dec =
                std::asin(std::clamp(z, -1.0, 1.0)) *
                180.0 / kPi;
            const auto derived = semi_arc_for(ra, dec);
            if (!derived) {
                return std::unexpected(
                    std::string(kFeature) + " for midpoint " +
                    std::string(midpoint_anchor_name(
                        midpoint.first)) + "/" +
                    std::string(midpoint_anchor_name(
                        midpoint.second)) +
                    (polarity != 0 ? " opposite" : "") + ": " +
                    derived.error());
            }
            midpoint_arcs.push_back(MidpointArc{
                midpoint.first,
                midpoint.second,
                polarity != 0,
                *derived,
            });
        }
    }

    PrimaryDirectionStarMidpointSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(
        kFixedStarCount * midpoint_arcs.size());
    for (std::size_t index = 0; index < kFixedStarCount;
         ++index) {
        const FixedStar star =
            static_cast<FixedStar>(index);
        const auto position = fixed_star_position(
            provider, star, chart.request.jd_tdb,
            star_options);
        if (!position) {
            return std::unexpected(
                std::string(kFeature) + " for " +
                std::string(fixed_star_name(star)) + ": " +
                position.error());
        }
        const double longitude =
            position->ecliptic_longitude_deg;
        const double latitude =
            in_zodiaco
                ? 0.0
                : position->ecliptic_latitude_deg;
        if (!std::isfinite(longitude) ||
            !std::isfinite(latitude) ||
            latitude < -90.0 || latitude > 90.0) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite ecliptic coordinates for " +
                std::string(fixed_star_name(star)));
        }
        double right_ascension =
            position->right_ascension_deg;
        double declination_deg =
            position->declination_deg;
        if (in_zodiaco) {
            const double longitude_rad =
                longitude * kPi / 180.0;
            const double x = std::cos(longitude_rad);
            const double y =
                std::sin(longitude_rad) *
                std::cos(obliquity_rad);
            const double z =
                std::sin(longitude_rad) *
                std::sin(obliquity_rad);
            right_ascension = normalize_degrees(
                std::atan2(y, x) * 180.0 / kPi);
            declination_deg = std::asin(
                std::clamp(z, -1.0, 1.0)) * 180.0 / kPi;
        }
        if (!std::isfinite(right_ascension) ||
            !std::isfinite(declination_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite equatorial coordinates for " +
                std::string(fixed_star_name(star)));
        }
        const auto star_arc =
            semi_arc_for(right_ascension, declination_deg);
        if (!star_arc) {
            continue;  // Star cannot rise at the natal latitude.
        }
        for (const MidpointArc& midpoint : midpoint_arcs) {
            const SemiArc& midpoint_arc = midpoint.arc;
            double direct_arc = std::abs(
                midpoint_arc.meridian_distance -
                midpoint_arc.semi_arc *
                    (star_arc->meridian_distance /
                     star_arc->semi_arc));
            double converse_arc = std::abs(
                star_arc->meridian_distance -
                star_arc->semi_arc *
                    (midpoint_arc.meridian_distance /
                     midpoint_arc.semi_arc));
            if (direct_arc < 1e-9 ||
                direct_arc > 360.0 - 1e-9) {
                direct_arc = 0.0;
            }
            if (converse_arc < 1e-9 ||
                converse_arc > 360.0 - 1e-9) {
                converse_arc = 0.0;
            }
            const double direct_years =
                direct_arc / options.arc_deg_per_year;
            const double converse_years =
                converse_arc == 0.0
                    ? 0.0
                    : -converse_arc /
                          options.arc_deg_per_year;
            const double direct_jd =
                chart.request.jd_tdb +
                direct_years * options.year_days;
            const double converse_jd =
                chart.request.jd_tdb +
                converse_years * options.year_days;
            if (!std::isfinite(direct_arc) ||
                !std::isfinite(converse_arc) ||
                !std::isfinite(direct_years) ||
                !std::isfinite(converse_years) ||
                !std::isfinite(direct_jd) ||
                !std::isfinite(converse_jd)) {
                return std::unexpected(
                    std::string(kFeature) +
                    " produces a non-finite direction or date");
            }
            result.directions.push_back(
                PrimaryDirectionStarMidpoint{
                    star,
                    midpoint.first,
                    midpoint.second,
                    midpoint.opposite,
                    direct_arc,
                    converse_arc,
                    direct_years,
                    converse_years,
                    direct_jd,
                    converse_jd,
                });
        }
    }
    return result;
}

std::expected<PrimaryDirectionStarAntiscionSet, std::string>
primary_directions_from_fixed_stars_to_antiscia(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options,
    const FixedStarPositionOptions& star_options) {
    constexpr std::string_view kFeature =
        "primary directions from fixed stars to antiscia";
    if (!std::isfinite(options.arc_deg_per_year) ||
        !(options.arc_deg_per_year > 0.0)) {
        return std::unexpected(
            std::string(kFeature) +
            " arc_deg_per_year must be finite and greater than zero");
    }
    if (!std::isfinite(options.year_days) ||
        !(options.year_days > 0.0)) {
        return std::unexpected(
            std::string(kFeature) +
            " year_days must be finite and greater than zero");
    }
    switch (options.frame) {
        case PrimaryDirectionFrame::InMundo:
        case PrimaryDirectionFrame::InZodiaco:
            break;
        default:
            return std::unexpected(
                std::string(kFeature) + " requires a valid frame");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            std::string(kFeature) + " requires a finite natal TDB");
    }
    if (!std::isfinite(chart.orientation.gast_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a finite Greenwich apparent sidereal time");
    }
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    if (!std::isfinite(obliquity) || !(obliquity > 0.0) ||
        !(obliquity < 90.0)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires true obliquity finite in (0, 90) degrees");
    }
    const double latitude_deg =
        chart.request.location.latitude_deg;
    if (!std::isfinite(latitude_deg) ||
        !(latitude_deg > -90.0) ||
        !(latitude_deg < 90.0) ||
        !std::isfinite(chart.request.location.longitude_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a valid geographic location");
    }
    const auto antiscia = antiscion_positions(chart);
    if (!antiscia) {
        return std::unexpected(
            std::string(kFeature) + ": " + antiscia.error());
    }
    const double ramc = qizheng::local_apparent_sidereal_time_deg(
        chart.orientation.gast_deg, chart.request.location);
    const double tan_latitude =
        std::tan(latitude_deg * kPi / 180.0);
    const double obliquity_rad = obliquity * kPi / 180.0;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;

    struct SemiArc {
        double semi_arc = 0.0;
        double meridian_distance = 0.0;
    };
    const auto semi_arc_for =
        [&](double right_ascension, double declination_deg)
        -> std::expected<SemiArc, std::string> {
        if (std::abs(declination_deg) >= 90.0 - 1e-12) {
            return std::unexpected(
                "cannot compute an ascensional difference at a "
                "celestial pole");
        }
        const double argument =
            tan_latitude *
            std::tan(declination_deg * kPi / 180.0);
        if (!std::isfinite(argument) ||
            argument < -1.0 - 1e-12 ||
            argument > 1.0 + 1e-12) {
            return std::unexpected(
                "cannot compute an ascensional difference at the "
                "natal latitude");
        }
        const double ascensional_difference =
            std::asin(std::clamp(argument, -1.0, 1.0)) *
            180.0 / kPi;
        const double diurnal_semi_arc =
            90.0 + ascensional_difference;
        const double nocturnal_semi_arc =
            90.0 - ascensional_difference;
        double hour_angle =
            std::fmod(ramc - right_ascension, 360.0);
        if (hour_angle < 0.0) {
            hour_angle += 360.0;
        }
        if (hour_angle > 180.0) {
            hour_angle -= 360.0;
        }
        const bool upper =
            std::abs(hour_angle) < diurnal_semi_arc;
        const double semi_arc =
            upper ? diurnal_semi_arc : nocturnal_semi_arc;
        double meridian_distance =
            upper ? std::abs(hour_angle)
                  : 180.0 - std::abs(hour_angle);
        if (!(semi_arc > 1e-9) ||
            !std::isfinite(semi_arc) ||
            !std::isfinite(meridian_distance) ||
            meridian_distance < -1e-9 ||
            meridian_distance > semi_arc + 1e-9) {
            return std::unexpected(
                "cannot compute a proportional semi-arc at the "
                "natal latitude");
        }
        return SemiArc{
            semi_arc,
            std::clamp(meridian_distance, 0.0, semi_arc)};
    };

    struct AntiscionArc {
        Body source = Body::Sun;
        AntiscionKind kind = AntiscionKind::Antiscion;
        SemiArc arc{};
    };
    std::vector<AntiscionArc> antiscion_arcs;
    antiscion_arcs.reserve(kBodyCount * 2);
    for (std::size_t source_index = 0;
         source_index < kBodyCount; ++source_index) {
        const AntiscionPosition& position =
            antiscia->positions[source_index];
        const std::array<double, 2> longitudes = {
            position.antiscion_longitude_deg,
            position.contra_antiscion_longitude_deg,
        };
        for (std::size_t kind_index = 0; kind_index < 2;
             ++kind_index) {
            const double longitude = longitudes[kind_index];
            if (!std::isfinite(longitude)) {
                return std::unexpected(
                    std::string(kFeature) +
                    " requires finite antiscion longitudes");
            }
            const double longitude_rad =
                longitude * kPi / 180.0;
            const double x = std::cos(longitude_rad);
            const double y =
                std::sin(longitude_rad) *
                std::cos(obliquity_rad);
            const double z =
                std::sin(longitude_rad) *
                std::sin(obliquity_rad);
            const double ra = normalize_degrees(
                std::atan2(y, x) * 180.0 / kPi);
            const double dec =
                std::asin(std::clamp(z, -1.0, 1.0)) *
                180.0 / kPi;
            const auto derived = semi_arc_for(ra, dec);
            if (!derived) {
                return std::unexpected(
                    std::string(kFeature) + " for antiscion " +
                    std::string(chart_point_name(
                        position.point)) + "/" +
                    std::string(antiscion_kind_name(
                        kind_index == 0
                            ? AntiscionKind::Antiscion
                            : AntiscionKind::ContraAntiscion)) +
                    ": " + derived.error());
            }
            antiscion_arcs.push_back(AntiscionArc{
                kBodyOrder[source_index],
                kind_index == 0
                    ? AntiscionKind::Antiscion
                    : AntiscionKind::ContraAntiscion,
                *derived,
            });
        }
    }

    PrimaryDirectionStarAntiscionSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(
        kFixedStarCount * antiscion_arcs.size());
    for (std::size_t index = 0; index < kFixedStarCount;
         ++index) {
        const FixedStar star =
            static_cast<FixedStar>(index);
        const auto position = fixed_star_position(
            provider, star, chart.request.jd_tdb,
            star_options);
        if (!position) {
            return std::unexpected(
                std::string(kFeature) + " for " +
                std::string(fixed_star_name(star)) + ": " +
                position.error());
        }
        const double longitude =
            position->ecliptic_longitude_deg;
        const double latitude =
            in_zodiaco
                ? 0.0
                : position->ecliptic_latitude_deg;
        if (!std::isfinite(longitude) ||
            !std::isfinite(latitude) ||
            latitude < -90.0 || latitude > 90.0) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite ecliptic coordinates for " +
                std::string(fixed_star_name(star)));
        }
        double right_ascension =
            position->right_ascension_deg;
        double declination_deg =
            position->declination_deg;
        if (in_zodiaco) {
            const double longitude_rad =
                longitude * kPi / 180.0;
            const double x = std::cos(longitude_rad);
            const double y =
                std::sin(longitude_rad) *
                std::cos(obliquity_rad);
            const double z =
                std::sin(longitude_rad) *
                std::sin(obliquity_rad);
            right_ascension = normalize_degrees(
                std::atan2(y, x) * 180.0 / kPi);
            declination_deg = std::asin(
                std::clamp(z, -1.0, 1.0)) * 180.0 / kPi;
        }
        if (!std::isfinite(right_ascension) ||
            !std::isfinite(declination_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite equatorial coordinates for " +
                std::string(fixed_star_name(star)));
        }
        const auto star_arc =
            semi_arc_for(right_ascension, declination_deg);
        if (!star_arc) {
            continue;  // Star cannot rise at the natal latitude.
        }
        for (const AntiscionArc& antiscion : antiscion_arcs) {
            const SemiArc& point_arc = antiscion.arc;
            double direct_arc = std::abs(
                point_arc.meridian_distance -
                point_arc.semi_arc *
                    (star_arc->meridian_distance /
                     star_arc->semi_arc));
            double converse_arc = std::abs(
                star_arc->meridian_distance -
                star_arc->semi_arc *
                    (point_arc.meridian_distance /
                     point_arc.semi_arc));
            if (direct_arc < 1e-9 ||
                direct_arc > 360.0 - 1e-9) {
                direct_arc = 0.0;
            }
            if (converse_arc < 1e-9 ||
                converse_arc > 360.0 - 1e-9) {
                converse_arc = 0.0;
            }
            const double direct_years =
                direct_arc / options.arc_deg_per_year;
            const double converse_years =
                converse_arc == 0.0
                    ? 0.0
                    : -converse_arc /
                          options.arc_deg_per_year;
            const double direct_jd =
                chart.request.jd_tdb +
                direct_years * options.year_days;
            const double converse_jd =
                chart.request.jd_tdb +
                converse_years * options.year_days;
            if (!std::isfinite(direct_arc) ||
                !std::isfinite(converse_arc) ||
                !std::isfinite(direct_years) ||
                !std::isfinite(converse_years) ||
                !std::isfinite(direct_jd) ||
                !std::isfinite(converse_jd)) {
                return std::unexpected(
                    std::string(kFeature) +
                    " produces a non-finite direction or date");
            }
            result.directions.push_back(
                PrimaryDirectionStarAntiscion{
                    star,
                    antiscion.source,
                    antiscion.kind,
                    direct_arc,
                    converse_arc,
                    direct_years,
                    converse_years,
                    direct_jd,
                    converse_jd,
                });
        }
    }
    return result;
}

std::expected<PrimaryDirectionStarLunarPointSet, std::string>
primary_directions_from_fixed_stars_to_lunar_points(
    const EphemerisProvider& provider,
    const Chart& chart,
    NodeModel node_model,
    const PrimaryDirectionOptions& options,
    const FixedStarPositionOptions& star_options) {
    constexpr std::string_view kFeature =
        "primary directions from fixed stars to lunar points";
    if (!std::isfinite(options.arc_deg_per_year) ||
        !(options.arc_deg_per_year > 0.0)) {
        return std::unexpected(
            std::string(kFeature) +
            " arc_deg_per_year must be finite and greater than zero");
    }
    if (!std::isfinite(options.year_days) ||
        !(options.year_days > 0.0)) {
        return std::unexpected(
            std::string(kFeature) +
            " year_days must be finite and greater than zero");
    }
    switch (options.frame) {
        case PrimaryDirectionFrame::InMundo:
        case PrimaryDirectionFrame::InZodiaco:
            break;
        default:
            return std::unexpected(
                std::string(kFeature) + " requires a valid frame");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            std::string(kFeature) + " requires a finite natal TDB");
    }
    if (!std::isfinite(chart.orientation.gast_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a finite Greenwich apparent sidereal time");
    }
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    if (!std::isfinite(obliquity) || !(obliquity > 0.0) ||
        !(obliquity < 90.0)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires true obliquity finite in (0, 90) degrees");
    }
    const double latitude_deg =
        chart.request.location.latitude_deg;
    if (!std::isfinite(latitude_deg) ||
        !(latitude_deg > -90.0) ||
        !(latitude_deg < 90.0) ||
        !std::isfinite(chart.request.location.longitude_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a valid geographic location");
    }
    const auto lunar = lunar_point_positions(
        provider, chart.request.jd_tdb, chart.houses,
        node_model);
    if (!lunar) {
        return std::unexpected(
            std::string(kFeature) + ": " + lunar.error());
    }
    const double ramc = qizheng::local_apparent_sidereal_time_deg(
        chart.orientation.gast_deg, chart.request.location);
    const double tan_latitude =
        std::tan(latitude_deg * kPi / 180.0);
    const double obliquity_rad = obliquity * kPi / 180.0;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;

    struct SemiArc {
        double semi_arc = 0.0;
        double meridian_distance = 0.0;
    };
    const auto semi_arc_for =
        [&](double right_ascension, double declination_deg)
        -> std::expected<SemiArc, std::string> {
        if (std::abs(declination_deg) >= 90.0 - 1e-12) {
            return std::unexpected(
                "cannot compute an ascensional difference at a "
                "celestial pole");
        }
        const double argument =
            tan_latitude *
            std::tan(declination_deg * kPi / 180.0);
        if (!std::isfinite(argument) ||
            argument < -1.0 - 1e-12 ||
            argument > 1.0 + 1e-12) {
            return std::unexpected(
                "cannot compute an ascensional difference at the "
                "natal latitude");
        }
        const double ascensional_difference =
            std::asin(std::clamp(argument, -1.0, 1.0)) *
            180.0 / kPi;
        const double diurnal_semi_arc =
            90.0 + ascensional_difference;
        const double nocturnal_semi_arc =
            90.0 - ascensional_difference;
        double hour_angle =
            std::fmod(ramc - right_ascension, 360.0);
        if (hour_angle < 0.0) {
            hour_angle += 360.0;
        }
        if (hour_angle > 180.0) {
            hour_angle -= 360.0;
        }
        const bool upper =
            std::abs(hour_angle) < diurnal_semi_arc;
        const double semi_arc =
            upper ? diurnal_semi_arc : nocturnal_semi_arc;
        double meridian_distance =
            upper ? std::abs(hour_angle)
                  : 180.0 - std::abs(hour_angle);
        if (!(semi_arc > 1e-9) ||
            !std::isfinite(semi_arc) ||
            !std::isfinite(meridian_distance) ||
            meridian_distance < -1e-9 ||
            meridian_distance > semi_arc + 1e-9) {
            return std::unexpected(
                "cannot compute a proportional semi-arc at the "
                "natal latitude");
        }
        return SemiArc{
            semi_arc,
            std::clamp(meridian_distance, 0.0, semi_arc)};
    };

    struct LunarArc {
        LunarPointKind kind = LunarPointKind::NorthNode;
        SemiArc arc{};
    };
    std::vector<LunarArc> lunar_arcs;
    lunar_arcs.reserve(lunar->positions.size());
    for (std::size_t point_index = 0;
         point_index < lunar->positions.size(); ++point_index) {
        const LunarPointPosition& position =
            lunar->positions[point_index];
        const double longitude = position.longitude_deg;
        if (!std::isfinite(longitude)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite lunar point longitudes");
        }
        const double longitude_rad = longitude * kPi / 180.0;
        const double x = std::cos(longitude_rad);
        const double y =
            std::sin(longitude_rad) *
            std::cos(obliquity_rad);
        const double z =
            std::sin(longitude_rad) *
            std::sin(obliquity_rad);
        const double ra = normalize_degrees(
            std::atan2(y, x) * 180.0 / kPi);
        const double dec = std::asin(
            std::clamp(z, -1.0, 1.0)) * 180.0 / kPi;
        const auto derived = semi_arc_for(ra, dec);
        if (!derived) {
            return std::unexpected(
                std::string(kFeature) + " for lunar point " +
                std::string(lunar_point_name(position.kind)) +
                ": " + derived.error());
        }
        lunar_arcs.push_back(LunarArc{
            position.kind,
            *derived,
        });
    }

    PrimaryDirectionStarLunarPointSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.node_model = node_model;
    result.directions.reserve(
        kFixedStarCount * lunar_arcs.size());
    for (std::size_t index = 0; index < kFixedStarCount;
         ++index) {
        const FixedStar star =
            static_cast<FixedStar>(index);
        const auto position = fixed_star_position(
            provider, star, chart.request.jd_tdb,
            star_options);
        if (!position) {
            return std::unexpected(
                std::string(kFeature) + " for " +
                std::string(fixed_star_name(star)) + ": " +
                position.error());
        }
        const double longitude =
            position->ecliptic_longitude_deg;
        const double latitude =
            in_zodiaco
                ? 0.0
                : position->ecliptic_latitude_deg;
        if (!std::isfinite(longitude) ||
            !std::isfinite(latitude) ||
            latitude < -90.0 || latitude > 90.0) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite ecliptic coordinates for " +
                std::string(fixed_star_name(star)));
        }
        double right_ascension =
            position->right_ascension_deg;
        double declination_deg =
            position->declination_deg;
        if (in_zodiaco) {
            const double longitude_rad =
                longitude * kPi / 180.0;
            const double x = std::cos(longitude_rad);
            const double y =
                std::sin(longitude_rad) *
                std::cos(obliquity_rad);
            const double z =
                std::sin(longitude_rad) *
                std::sin(obliquity_rad);
            right_ascension = normalize_degrees(
                std::atan2(y, x) * 180.0 / kPi);
            declination_deg = std::asin(
                std::clamp(z, -1.0, 1.0)) * 180.0 / kPi;
        }
        if (!std::isfinite(right_ascension) ||
            !std::isfinite(declination_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite equatorial coordinates for " +
                std::string(fixed_star_name(star)));
        }
        const auto star_arc =
            semi_arc_for(right_ascension, declination_deg);
        if (!star_arc) {
            continue;  // Star cannot rise at the natal latitude.
        }
        for (const LunarArc& lunar_point : lunar_arcs) {
            const SemiArc& point_arc = lunar_point.arc;
            double direct_arc = std::abs(
                point_arc.meridian_distance -
                point_arc.semi_arc *
                    (star_arc->meridian_distance /
                     star_arc->semi_arc));
            double converse_arc = std::abs(
                star_arc->meridian_distance -
                star_arc->semi_arc *
                    (point_arc.meridian_distance /
                     point_arc.semi_arc));
            if (direct_arc < 1e-9 ||
                direct_arc > 360.0 - 1e-9) {
                direct_arc = 0.0;
            }
            if (converse_arc < 1e-9 ||
                converse_arc > 360.0 - 1e-9) {
                converse_arc = 0.0;
            }
            const double direct_years =
                direct_arc / options.arc_deg_per_year;
            const double converse_years =
                converse_arc == 0.0
                    ? 0.0
                    : -converse_arc /
                          options.arc_deg_per_year;
            const double direct_jd =
                chart.request.jd_tdb +
                direct_years * options.year_days;
            const double converse_jd =
                chart.request.jd_tdb +
                converse_years * options.year_days;
            if (!std::isfinite(direct_arc) ||
                !std::isfinite(converse_arc) ||
                !std::isfinite(direct_years) ||
                !std::isfinite(converse_years) ||
                !std::isfinite(direct_jd) ||
                !std::isfinite(converse_jd)) {
                return std::unexpected(
                    std::string(kFeature) +
                    " produces a non-finite direction or date");
            }
            result.directions.push_back(
                PrimaryDirectionStarLunarPoint{
                    star,
                    lunar_point.kind,
                    direct_arc,
                    converse_arc,
                    direct_years,
                    converse_years,
                    direct_jd,
                    converse_jd,
                });
        }
    }
    return result;
}


std::expected<PrimaryDirectionStarHouseCuspAntiscionSet, std::string>
primary_directions_from_fixed_stars_to_house_cusp_antiscia(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options,
    const FixedStarPositionOptions& star_options) {
    constexpr std::string_view kFeature =
        "primary directions from fixed stars to house cusp antiscia";
    if (!std::isfinite(options.arc_deg_per_year) ||
        !(options.arc_deg_per_year > 0.0)) {
        return std::unexpected(
            std::string(kFeature) +
            " arc_deg_per_year must be finite and greater than zero");
    }
    if (!std::isfinite(options.year_days) ||
        !(options.year_days > 0.0)) {
        return std::unexpected(
            std::string(kFeature) +
            " year_days must be finite and greater than zero");
    }
    switch (options.frame) {
        case PrimaryDirectionFrame::InMundo:
        case PrimaryDirectionFrame::InZodiaco:
            break;
        default:
            return std::unexpected(
                std::string(kFeature) + " requires a valid frame");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            std::string(kFeature) + " requires a finite natal TDB");
    }
    if (!std::isfinite(chart.orientation.gast_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a finite Greenwich apparent sidereal time");
    }
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    if (!std::isfinite(obliquity) || !(obliquity > 0.0) ||
        !(obliquity < 90.0)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires true obliquity finite in (0, 90) degrees");
    }
    const double latitude_deg =
        chart.request.location.latitude_deg;
    if (!std::isfinite(latitude_deg) ||
        !(latitude_deg > -90.0) ||
        !(latitude_deg < 90.0) ||
        !std::isfinite(chart.request.location.longitude_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a valid geographic location");
    }
    const auto antiscia = house_cusp_antiscia(chart);
    if (!antiscia) {
        return std::unexpected(
            std::string(kFeature) + ": " + antiscia.error());
    }
    const double ramc = qizheng::local_apparent_sidereal_time_deg(
        chart.orientation.gast_deg, chart.request.location);
    const double tan_latitude =
        std::tan(latitude_deg * kPi / 180.0);
    const double obliquity_rad = obliquity * kPi / 180.0;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;

    struct SemiArc {
        double semi_arc = 0.0;
        double meridian_distance = 0.0;
    };
    const auto semi_arc_for =
        [&](double right_ascension, double declination_deg)
        -> std::expected<SemiArc, std::string> {
        if (std::abs(declination_deg) >= 90.0 - 1e-12) {
            return std::unexpected(
                "cannot compute an ascensional difference at a "
                "celestial pole");
        }
        const double argument =
            tan_latitude *
            std::tan(declination_deg * kPi / 180.0);
        if (!std::isfinite(argument) ||
            argument < -1.0 - 1e-12 ||
            argument > 1.0 + 1e-12) {
            return std::unexpected(
                "cannot compute an ascensional difference at the "
                "natal latitude");
        }
        const double ascensional_difference =
            std::asin(std::clamp(argument, -1.0, 1.0)) *
            180.0 / kPi;
        const double diurnal_semi_arc =
            90.0 + ascensional_difference;
        const double nocturnal_semi_arc =
            90.0 - ascensional_difference;
        double hour_angle =
            std::fmod(ramc - right_ascension, 360.0);
        if (hour_angle < 0.0) {
            hour_angle += 360.0;
        }
        if (hour_angle > 180.0) {
            hour_angle -= 360.0;
        }
        const bool upper =
            std::abs(hour_angle) < diurnal_semi_arc;
        const double semi_arc =
            upper ? diurnal_semi_arc : nocturnal_semi_arc;
        double meridian_distance =
            upper ? std::abs(hour_angle)
                  : 180.0 - std::abs(hour_angle);
        if (!(semi_arc > 1e-9) ||
            !std::isfinite(semi_arc) ||
            !std::isfinite(meridian_distance) ||
            meridian_distance < -1e-9 ||
            meridian_distance > semi_arc + 1e-9) {
            return std::unexpected(
                "cannot compute a proportional semi-arc at the "
                "natal latitude");
        }
        return SemiArc{
            semi_arc,
            std::clamp(meridian_distance, 0.0, semi_arc)};
    };

    struct AntiscionArc {
        std::uint8_t house = 1;
        AntiscionKind kind = AntiscionKind::Antiscion;
        SemiArc arc{};
    };
    std::vector<AntiscionArc> antiscion_arcs;
    antiscion_arcs.reserve(kHouseCount * 2);
    for (std::size_t house_index = 0;
         house_index < kHouseCount; ++house_index) {
        const HouseCuspAntiscion& position =
            antiscia->positions[house_index];
        const std::array<double, 2> longitudes = {
            position.antiscion_longitude_deg,
            position.contra_antiscion_longitude_deg,
        };
        for (std::size_t kind_index = 0; kind_index < 2;
             ++kind_index) {
            const double longitude = longitudes[kind_index];
            if (!std::isfinite(longitude)) {
                return std::unexpected(
                    std::string(kFeature) +
                    " requires finite antiscion longitudes");
            }
            const double longitude_rad =
                longitude * kPi / 180.0;
            const double x = std::cos(longitude_rad);
            const double y =
                std::sin(longitude_rad) *
                std::cos(obliquity_rad);
            const double z =
                std::sin(longitude_rad) *
                std::sin(obliquity_rad);
            const double ra = normalize_degrees(
                std::atan2(y, x) * 180.0 / kPi);
            const double dec =
                std::asin(std::clamp(z, -1.0, 1.0)) *
                180.0 / kPi;
            const auto derived = semi_arc_for(ra, dec);
            if (!derived) {
                return std::unexpected(
                    std::string(kFeature) +
                    " for house cusp antiscion " +
                    std::to_string(house_index + 1) + "/" +
                    std::string(antiscion_kind_name(
                        kind_index == 0
                            ? AntiscionKind::Antiscion
                            : AntiscionKind::ContraAntiscion)) +
                    ": " + derived.error());
            }
            antiscion_arcs.push_back(AntiscionArc{
                static_cast<std::uint8_t>(house_index + 1),
                kind_index == 0
                    ? AntiscionKind::Antiscion
                    : AntiscionKind::ContraAntiscion,
                *derived,
            });
        }
    }

    PrimaryDirectionStarHouseCuspAntiscionSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(
        kFixedStarCount * antiscion_arcs.size());
    for (std::size_t index = 0; index < kFixedStarCount;
         ++index) {
        const FixedStar star =
            static_cast<FixedStar>(index);
        const auto position = fixed_star_position(
            provider, star, chart.request.jd_tdb,
            star_options);
        if (!position) {
            return std::unexpected(
                std::string(kFeature) + " for " +
                std::string(fixed_star_name(star)) + ": " +
                position.error());
        }
        const double longitude =
            position->ecliptic_longitude_deg;
        const double latitude =
            in_zodiaco
                ? 0.0
                : position->ecliptic_latitude_deg;
        if (!std::isfinite(longitude) ||
            !std::isfinite(latitude) ||
            latitude < -90.0 || latitude > 90.0) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite ecliptic coordinates for " +
                std::string(fixed_star_name(star)));
        }
        double right_ascension =
            position->right_ascension_deg;
        double declination_deg =
            position->declination_deg;
        if (in_zodiaco) {
            const double longitude_rad =
                longitude * kPi / 180.0;
            const double x = std::cos(longitude_rad);
            const double y =
                std::sin(longitude_rad) *
                std::cos(obliquity_rad);
            const double z =
                std::sin(longitude_rad) *
                std::sin(obliquity_rad);
            right_ascension = normalize_degrees(
                std::atan2(y, x) * 180.0 / kPi);
            declination_deg = std::asin(
                std::clamp(z, -1.0, 1.0)) * 180.0 / kPi;
        }
        if (!std::isfinite(right_ascension) ||
            !std::isfinite(declination_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite equatorial coordinates for " +
                std::string(fixed_star_name(star)));
        }
        const auto star_arc =
            semi_arc_for(right_ascension, declination_deg);
        if (!star_arc) {
            continue;  // Star cannot rise at the natal latitude.
        }
        for (const AntiscionArc& antiscion : antiscion_arcs) {
            const SemiArc& point_arc = antiscion.arc;
            double direct_arc = std::abs(
                point_arc.meridian_distance -
                point_arc.semi_arc *
                    (star_arc->meridian_distance /
                     star_arc->semi_arc));
            double converse_arc = std::abs(
                star_arc->meridian_distance -
                star_arc->semi_arc *
                    (point_arc.meridian_distance /
                     point_arc.semi_arc));
            if (direct_arc < 1e-9 ||
                direct_arc > 360.0 - 1e-9) {
                direct_arc = 0.0;
            }
            if (converse_arc < 1e-9 ||
                converse_arc > 360.0 - 1e-9) {
                converse_arc = 0.0;
            }
            const double direct_years =
                direct_arc / options.arc_deg_per_year;
            const double converse_years =
                converse_arc == 0.0
                    ? 0.0
                    : -converse_arc /
                          options.arc_deg_per_year;
            const double direct_jd =
                chart.request.jd_tdb +
                direct_years * options.year_days;
            const double converse_jd =
                chart.request.jd_tdb +
                converse_years * options.year_days;
            if (!std::isfinite(direct_arc) ||
                !std::isfinite(converse_arc) ||
                !std::isfinite(direct_years) ||
                !std::isfinite(converse_years) ||
                !std::isfinite(direct_jd) ||
                !std::isfinite(converse_jd)) {
                return std::unexpected(
                    std::string(kFeature) +
                    " produces a non-finite direction or date");
            }
            result.directions.push_back(
                PrimaryDirectionStarHouseCuspAntiscion{
                    star,
                    antiscion.house,
                    antiscion.kind,
                    direct_arc,
                    converse_arc,
                    direct_years,
                    converse_years,
                    direct_jd,
                    converse_jd,
                });
        }
    }
    return result;
}


namespace {

enum class StarVariantMethod : std::uint8_t { Meridian, Topocentric, Koch };

struct StarArcEntry {
    Body body = Body::Sun;
    FixedStar star = FixedStar::Sirius;
    double direct_arc = 0.0;
    double converse_arc = 0.0;
    double direct_years = 0.0;
    double converse_years = 0.0;
    double direct_jd = 0.0;
    double converse_jd = 0.0;
};

std::expected<std::vector<StarArcEntry>, std::string>
compute_to_fixed_star_variant(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options,
    const FixedStarPositionOptions& star_options,
    StarVariantMethod method,
    std::string_view feature) {
    const auto fail = [&](const std::string& detail) {
        return std::unexpected(std::string(feature) + ": " + detail);
    };
    const auto angles = primary_directions(chart, options);
    if (!angles) {
        return fail(angles.error());
    }
    const double ramc = angles->ramc_deg;
    const double obliquity = chart.orientation.true_obliquity_deg;
    const double latitude_deg = chart.request.location.latitude_deg;
    const double phi_rad = latitude_deg * kPi / 180.0;
    const double tan_latitude = std::tan(phi_rad);
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;

    struct Coord {
        double ra = 0.0;
        double dec = 0.0;
        double pole = 0.0;
        double self_w = 0.0;
    };

    const auto equatorial_of = [&](double longitude_deg,
                                   double latitude_deg) -> Coord {
        const double lon = longitude_deg * kPi / 180.0;
        const double lat = latitude_deg * kPi / 180.0;
        const double eps = obliquity * kPi / 180.0;
        const double cos_lat = std::cos(lat);
        const double sin_lat = std::sin(lat);
        const double x = cos_lat * std::cos(lon);
        const double y = cos_lat * std::sin(lon) * std::cos(eps) -
                         sin_lat * std::sin(eps);
        const double z = cos_lat * std::sin(lon) * std::sin(eps) +
                         sin_lat * std::cos(eps);
        Coord out;
        out.ra = normalize_degrees(std::atan2(y, x) * 180.0 / kPi);
        out.dec = std::asin(std::clamp(z, -1.0, 1.0)) * 180.0 / kPi;
        return out;
    };

    const auto pole_for = [&](double ra, double dec,
                              double& pole) -> bool {
        if (method == StarVariantMethod::Meridian) {
            pole = 0.0;
            return true;
        }
        if (method == StarVariantMethod::Koch) {
            pole = std::sin((ra - ramc) * kPi / 180.0) >= 0.0
                       ? latitude_deg
                       : -latitude_deg;
            return true;
        }
        const double ad_arg =
            tan_latitude * std::tan(dec * kPi / 180.0);
        if (!std::isfinite(ad_arg) || ad_arg < -1.0 - 1e-12 ||
            ad_arg > 1.0 + 1e-12) {
            return false;
        }
        const double ad = std::asin(std::clamp(ad_arg, -1.0, 1.0)) *
                          180.0 / kPi;
        const double dsa = 90.0 + ad;
        const double nsa = 90.0 - ad;
        double hour_angle = std::remainder(ramc - ra, 360.0);
        if (hour_angle <= -180.0) {
            hour_angle += 360.0;
        }
        double sa = 0.0;
        double md = 0.0;
        if (std::abs(hour_angle) < dsa) {
            sa = dsa;
            md = std::abs(hour_angle);
        } else {
            sa = nsa;
            md = 180.0 - std::abs(hour_angle);
        }
        if (!std::isfinite(sa) || !std::isfinite(md) || sa <= 1e-9 ||
            md > sa + 1e-9) {
            return false;
        }
        const double ratio = std::clamp(md / sa, 0.0, 1.0);
        const double east_sign =
            std::sin((ra - ramc) * kPi / 180.0) >= 0.0 ? 1.0 : -1.0;
        const double tan_pole = east_sign * tan_latitude * ratio;
        if (!std::isfinite(tan_pole)) {
            return false;
        }
        pole = std::atan(tan_pole) * 180.0 / kPi;
        return std::isfinite(pole);
    };

    const auto oblique_w = [&](double ra, double dec, double pole_deg)
        -> std::optional<double> {
        if (method == StarVariantMethod::Meridian) {
            return ra;
        }
        const double argument =
            std::tan(pole_deg * kPi / 180.0) *
            std::tan(dec * kPi / 180.0);
        if (!std::isfinite(argument) || argument < -1.0 - 1e-12 ||
            argument > 1.0 + 1e-12) {
            return std::nullopt;
        }
        const double ad = std::asin(std::clamp(argument, -1.0, 1.0)) *
                          180.0 / kPi;
        return normalize_degrees(ra - ad);
    };

    std::array<Coord, kBodyCount> bodies{};
    for (std::size_t i = 0; i < kBodyCount; ++i) {
        const Body body = kBodyOrder[i];
        const BodyPosition* position = nullptr;
        for (const BodyPosition& candidate : chart.bodies) {
            if (candidate.body == body) {
                position = &candidate;
                break;
            }
        }
        if (position == nullptr) {
            return fail("requires all ten body positions");
        }
        const double longitude = position->ecliptic.longitude_deg;
        const double latitude = position->ecliptic.latitude_deg;
        if (!std::isfinite(longitude)) {
            return fail(
                "requires finite ecliptic longitude for all ten bodies");
        }
        if (!in_zodiaco &&
            (!std::isfinite(latitude) || latitude < -90.0 ||
             latitude > 90.0)) {
            return fail(
                "ecliptic latitude must be finite and in [-90, 90] "
                "degrees for all ten bodies");
        }
        Coord point = equatorial_of(
            longitude, in_zodiaco ? 0.0 : latitude);
        if (!std::isfinite(point.ra) || !std::isfinite(point.dec) ||
            std::abs(point.dec) >= 90.0 - 1e-12) {
            return fail("cannot compute a direction for " +
                        std::string(qizheng::body_name(body)) +
                        " at the celestial pole");
        }
        if (!pole_for(point.ra, point.dec, point.pole)) {
            return fail("cannot define a position circle for " +
                        std::string(qizheng::body_name(body)));
        }
        const auto self_w =
            oblique_w(point.ra, point.dec, point.pole);
        if (!self_w) {
            return fail("cannot compute an oblique coordinate for " +
                        std::string(qizheng::body_name(body)));
        }
        point.self_w = *self_w;
        bodies[i] = point;
    }

    struct StarItem {
        FixedStar star = FixedStar::Sirius;
        Coord coord{};
    };
    std::vector<StarItem> stars;
    stars.reserve(kFixedStarCount);
    for (std::size_t index = 0; index < kFixedStarCount; ++index) {
        const FixedStar star = static_cast<FixedStar>(index);
        const auto position = fixed_star_position(
            provider, star, chart.request.jd_tdb, star_options);
        if (!position) {
            return fail("for " +
                        std::string(fixed_star_name(star)) + ": " +
                        position.error());
        }
        const double longitude = position->ecliptic_longitude_deg;
        const double latitude =
            in_zodiaco ? 0.0 : position->ecliptic_latitude_deg;
        if (!std::isfinite(longitude) || !std::isfinite(latitude) ||
            latitude < -90.0 || latitude > 90.0) {
            return fail("requires finite ecliptic coordinates for " +
                        std::string(fixed_star_name(star)));
        }
        Coord point = equatorial_of(longitude, latitude);
        if (!std::isfinite(point.ra) || !std::isfinite(point.dec) ||
            std::abs(point.dec) >= 90.0 - 1e-12) {
            continue;
        }
        if (!pole_for(point.ra, point.dec, point.pole)) {
            continue;
        }
        const auto self_w =
            oblique_w(point.ra, point.dec, point.pole);
        if (!self_w) {
            continue;
        }
        point.self_w = *self_w;
        stars.push_back(StarItem{star, point});
    }

    std::vector<StarArcEntry> entries;
    entries.reserve(kBodyCount * stars.size());
    for (std::size_t b = 0; b < kBodyCount; ++b) {
        for (const StarItem& item : stars) {
            double direct_arc = 0.0;
            double converse_arc = 0.0;
            if (method == StarVariantMethod::Meridian) {
                direct_arc =
                    normalize_degrees(item.coord.ra - bodies[b].ra);
                converse_arc =
                    normalize_degrees(bodies[b].ra - item.coord.ra);
            } else {
                const auto w_star_under_body = oblique_w(
                    item.coord.ra, item.coord.dec, bodies[b].pole);
                const auto w_body_under_star = oblique_w(
                    bodies[b].ra, bodies[b].dec, item.coord.pole);
                if (!w_star_under_body || !w_body_under_star) {
                    continue;
                }
                direct_arc = normalize_degrees(
                    *w_star_under_body - bodies[b].self_w);
                converse_arc = normalize_degrees(
                    *w_body_under_star - item.coord.self_w);
            }
            if (direct_arc < 1e-9 || direct_arc > 360.0 - 1e-9) {
                direct_arc = 0.0;
            }
            if (converse_arc < 1e-9 || converse_arc > 360.0 - 1e-9) {
                converse_arc = 0.0;
            }
            const double direct_years =
                direct_arc / options.arc_deg_per_year;
            const double converse_years =
                converse_arc == 0.0
                    ? 0.0
                    : -converse_arc / options.arc_deg_per_year;
            const double direct_jd =
                chart.request.jd_tdb + direct_years * options.year_days;
            const double converse_jd =
                chart.request.jd_tdb + converse_years * options.year_days;
            if (!std::isfinite(direct_arc) ||
                !std::isfinite(converse_arc) ||
                !std::isfinite(direct_years) ||
                !std::isfinite(converse_years) ||
                !std::isfinite(direct_jd) ||
                !std::isfinite(converse_jd)) {
                return fail("produces a non-finite direction or date");
            }
            entries.push_back(StarArcEntry{
                kBodyOrder[b], item.star, direct_arc, converse_arc,
                direct_years, converse_years, direct_jd, converse_jd});
        }
    }
    return entries;
}

template <typename SetT, typename EntryT>
SetT make_star_variant_set(const std::vector<StarArcEntry>& entries,
                           const Chart& chart,
                           const PrimaryDirectionOptions& options) {
    SetT set;
    set.natal_jd_tdb = chart.request.jd_tdb;
    set.arc_deg_per_year = options.arc_deg_per_year;
    set.year_days = options.year_days;
    set.frame = options.frame;
    set.directions.reserve(entries.size());
    for (const StarArcEntry& e : entries) {
        EntryT entry;
        entry.body = e.body;
        entry.star = e.star;
        entry.direct_arc_deg = e.direct_arc;
        entry.converse_arc_deg = e.converse_arc;
        entry.direct_years = e.direct_years;
        entry.converse_years = e.converse_years;
        entry.direct_jd_tdb = e.direct_jd;
        entry.converse_jd_tdb = e.converse_jd;
        set.directions.push_back(entry);
    }
    return set;
}

}  // namespace

std::expected<PrimaryDirectionMeridianStarSet, std::string>
primary_directions_to_fixed_stars_meridian(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options,
    const FixedStarPositionOptions& star_options) {
    const auto entries = compute_to_fixed_star_variant(
        provider, chart, options, star_options,
        StarVariantMethod::Meridian,
        "Meridian primary directions to fixed stars");
    if (!entries) {
        return std::unexpected(entries.error());
    }
    auto set = make_star_variant_set<PrimaryDirectionMeridianStarSet,
                                     PrimaryDirectionMeridianStar>(
        *entries, chart, options);
    const auto angles = primary_directions(chart, options);
    set.ramc_deg = angles ? angles->ramc_deg : 0.0;
    return set;
}

std::expected<PrimaryDirectionTopocentricStarSet, std::string>
primary_directions_to_fixed_stars_topocentric(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options,
    const FixedStarPositionOptions& star_options) {
    const auto entries = compute_to_fixed_star_variant(
        provider, chart, options, star_options,
        StarVariantMethod::Topocentric,
        "Topocentric primary directions to fixed stars");
    if (!entries) {
        return std::unexpected(entries.error());
    }
    auto set = make_star_variant_set<PrimaryDirectionTopocentricStarSet,
                                     PrimaryDirectionTopocentricStar>(
        *entries, chart, options);
    const auto angles = primary_directions(chart, options);
    set.ramc_deg = angles ? angles->ramc_deg : 0.0;
    return set;
}

std::expected<PrimaryDirectionKochStarSet, std::string>
primary_directions_to_fixed_stars_koch(
    const EphemerisProvider& provider,
    const Chart& chart,
    const PrimaryDirectionOptions& options,
    const FixedStarPositionOptions& star_options) {
    const auto entries = compute_to_fixed_star_variant(
        provider, chart, options, star_options,
        StarVariantMethod::Koch,
        "Koch primary directions to fixed stars");
    if (!entries) {
        return std::unexpected(entries.error());
    }
    auto set = make_star_variant_set<PrimaryDirectionKochStarSet,
                                     PrimaryDirectionKochStar>(
        *entries, chart, options);
    const auto angles = primary_directions(chart, options);
    set.ramc_deg = angles ? angles->ramc_deg : 0.0;
    return set;
}

}  // namespace qizheng::western
