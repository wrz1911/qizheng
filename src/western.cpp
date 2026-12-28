#include "qizheng/western.hpp"

#include "qizheng/ayanamsa.hpp"
#include "western_aspect_core.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>

namespace qizheng::western {
namespace {

constexpr double kPi = std::numbers::pi;
constexpr double kSpeedStepDays = 0.5;

using aspect_core::AspectMatch;
using aspect_core::aspect_orb;
using aspect_core::kAspects;
using aspect_core::match_aspect;
using aspect_core::valid_orb;
using aspect_core::validate_aspect_orbs;

[[nodiscard]] double normalize_degrees(double degrees) noexcept {
    double normalized = std::fmod(degrees, 360.0);
    if (normalized < 0.0) {
        normalized += 360.0;
    }
    return normalized;
}

[[nodiscard]] std::expected<double, std::string>
return_longitude(const EphemerisProvider& provider, ReturnBody body,
                 double jd_tdb) {
    const Body astro_body =
        body == ReturnBody::Sun ? Body::Sun : Body::Moon;
    const auto center = provider.apparent_geocentric_ecliptic(
        astro_body, jd_tdb);
    if (!center) {
        return std::unexpected(
            std::string(qizheng::body_name(astro_body)) + " position: " +
            center.error());
    }
    if (!std::isfinite(center->longitude_deg)) {
        return std::unexpected(
            std::string(qizheng::body_name(astro_body)) +
            " returned a non-finite longitude");
    }
    return normalize_degrees(center->longitude_deg);
}

[[nodiscard]] bool valid_last(double local_apparent_sidereal_time_deg) noexcept {
    return std::isfinite(local_apparent_sidereal_time_deg);
}

[[nodiscard]] bool valid_obliquity(double true_obliquity_deg) noexcept {
    return std::isfinite(true_obliquity_deg) && true_obliquity_deg > 0.0 &&
           true_obliquity_deg < 90.0;
}

[[nodiscard]] bool valid_latitude(double latitude_deg) noexcept {
    return std::isfinite(latitude_deg) && latitude_deg > -90.0 &&
           latitude_deg < 90.0;
}

struct RadianAngles {
    double ascendant = 0.0;
    double midheaven = 0.0;
};

/// 输入已在调用方验证；内部只做球面三角换算，不重复错误信息。
[[nodiscard]] RadianAngles raw_angle_radians(
    double local_apparent_sidereal_time_deg, double true_obliquity_deg,
    double latitude_deg) noexcept {
    const double theta = local_apparent_sidereal_time_deg * kPi / 180.0;
    const double eps = true_obliquity_deg * kPi / 180.0;
    const double phi = latitude_deg * kPi / 180.0;
    RadianAngles result;
    result.ascendant = std::atan2(
        std::cos(theta),
        -(std::sin(theta) * std::cos(eps) +
          std::tan(phi) * std::sin(eps)));
    result.midheaven =
        std::atan2(std::sin(theta), std::cos(theta) * std::cos(eps));
    return result;
}

[[nodiscard]] RadianAngles angle_radians(
    double local_apparent_sidereal_time_deg, double true_obliquity_deg,
    double latitude_deg) noexcept {
    const double theta = local_apparent_sidereal_time_deg * kPi / 180.0;
    const double eps = true_obliquity_deg * kPi / 180.0;
    const double phi = latitude_deg * kPi / 180.0;
    RadianAngles result = raw_angle_radians(
        local_apparent_sidereal_time_deg, true_obliquity_deg,
        latitude_deg);
    const double cos_theta = std::cos(theta);
    const double denominator = -(
        std::sin(theta) * std::cos(eps) +
        std::tan(phi) * std::sin(eps));
    if (std::fabs(cos_theta) < 1e-12 &&
        std::fabs(denominator) < 1e-12) {
        result.ascendant = theta + kPi / 2.0;
        return result;
    }
    const double ra = std::atan2(
        std::sin(result.ascendant) * std::cos(eps),
        std::cos(result.ascendant));
    double hour_angle = std::fmod(theta - ra, 2.0 * kPi);
    if (hour_angle < 0.0) {
        hour_angle += 2.0 * kPi;
    }
    if (hour_angle > 0.0 && hour_angle < kPi) {
        result.ascendant += kPi;
    }
    const auto snap_zero = [](double value) noexcept {
        const double two_pi = 2.0 * kPi;
        if (std::fabs(value) < 1e-12 ||
            std::fabs(value - two_pi) < 1e-12) {
            return 0.0;
        }
        return value;
    };
    result.ascendant = snap_zero(result.ascendant);
    result.midheaven = snap_zero(result.midheaven);
    return result;
}

struct DegreeAngles {
    double ascendant = 0.0;
    double midheaven = 0.0;
};

[[nodiscard]] DegreeAngles degree_angles(
    double local_apparent_sidereal_time_deg, double true_obliquity_deg,
    double latitude_deg) noexcept {
    const RadianAngles radians =
        angle_radians(local_apparent_sidereal_time_deg, true_obliquity_deg,
                      latitude_deg);
    return {
        normalize_degrees(radians.ascendant * 180.0 / kPi),
        normalize_degrees(radians.midheaven * 180.0 / kPi),
    };
}

[[nodiscard]] DegreeAngles raw_degree_angles(
    double local_apparent_sidereal_time_deg, double true_obliquity_deg,
    double latitude_deg) noexcept {
    const RadianAngles radians =
        raw_angle_radians(local_apparent_sidereal_time_deg,
                          true_obliquity_deg, latitude_deg);
    return {
        normalize_degrees(radians.ascendant * 180.0 / kPi),
        normalize_degrees(radians.midheaven * 180.0 / kPi),
    };
}

/// 极区（|φ| ≥ 90° − ε）且原始 AC−MC 为负时，Swiss 的若干宫制
/// 会交换轴并把宫头加 180°。这里用原始角度判定该条件。
[[nodiscard]] bool polar_house_axis_flip(
    double local_apparent_sidereal_time_deg,
    double true_obliquity_deg, double latitude_deg) noexcept {
    if (std::fabs(latitude_deg) <
        90.0 - true_obliquity_deg) {
        return false;
    }
    const DegreeAngles raw = raw_degree_angles(
        local_apparent_sidereal_time_deg, true_obliquity_deg,
        latitude_deg);
    return normalize_degrees(
               raw.ascendant - raw.midheaven) >= 180.0;
}

/// APC（Ascendant Parallel Circle）公开的闭式宫头（Swiss 'Y' 口径）。
/// `house` 为 1..12，角度参数均为弧度，返回黄经度。
[[nodiscard]] double apc_sector_deg(
    std::size_t house, double latitude_rad,
    double obliquity_rad, double last_rad) noexcept {
    constexpr double kVerySmallDeg = 1e-10;
    const double latitude_deg =
        latitude_rad * 180.0 / kPi;
    double ascensional_difference = 0.0;
    double ascendant_declination = 0.0;
    if (std::fabs(latitude_deg) >
        90.0 - kVerySmallDeg) {
        ascensional_difference = 0.0;
        ascendant_declination = 0.0;
    } else {
        const double tan_lat = std::tan(latitude_rad);
        const double tan_eps = std::tan(obliquity_rad);
        const double numerator =
            tan_lat * tan_eps * std::cos(last_rad);
        const double denominator =
            1.0 + tan_lat * tan_eps * std::sin(last_rad);
        ascensional_difference =
            denominator != 0.0
                ? std::atan(numerator / denominator)
                : std::copysign(kPi / 2.0, numerator);
        if (std::fabs(latitude_deg) < kVerySmallDeg) {
            ascendant_declination =
                (90.0 - kVerySmallDeg) * kPi / 180.0;
            if (latitude_rad < 0.0) {
                ascendant_declination = -ascendant_declination;
            }
        } else {
            ascendant_declination = std::atan(
                std::sin(ascensional_difference) / tan_lat);
        }
    }
    const bool below_horizon = house < 8;
    const double k = below_horizon
                         ? static_cast<double>(house) - 1.0
                         : static_cast<double>(house) - 13.0;
    double a = ascensional_difference + last_rad + kPi / 2.0;
    if (below_horizon) {
        a += k * (kPi / 2.0 - ascensional_difference) / 3.0;
    } else {
        a += k * (kPi / 2.0 + ascensional_difference) / 3.0;
    }
    a = std::fmod(a, 2.0 * kPi);
    if (a < 0.0) {
        a += 2.0 * kPi;
    }
    const double tan_lat = std::tan(latitude_rad);
    const double tan_dasc = std::tan(ascendant_declination);
    const double numerator =
        tan_dasc * tan_lat * std::sin(last_rad) + std::sin(a);
    const double denominator =
        std::cos(obliquity_rad) *
            (tan_dasc * tan_lat * std::cos(last_rad) +
             std::cos(a)) +
        std::sin(obliquity_rad) * tan_lat *
            std::sin(last_rad - a);
    return normalize_degrees(
        std::atan2(numerator, denominator) * 180.0 / kPi);
}

/// Swiss 对 Campanus/Regiomontanus/Topocentric 的极区收尾：
/// 保持交点 1/7 为已校正的上升/下降，其余宫头各加 180°。
void flip_polar_house_axes(HouseCusps& houses) noexcept {
    for (std::size_t house = 0; house < kHouseCount; ++house) {
        if (house == 0 || house == 6) {
            continue;
        }
        houses.cusp_longitudes_deg[house] =
            normalize_degrees(
                houses.cusp_longitudes_deg[house] + 180.0);
    }
}

[[nodiscard]] double right_ascension_deg(double longitude_deg,
                                         double obliquity_deg) noexcept {
    const double longitude = longitude_deg * kPi / 180.0;
    const double obliquity = obliquity_deg * kPi / 180.0;
    return normalize_degrees(
        std::atan2(std::sin(longitude) * std::cos(obliquity),
                   std::cos(longitude)) *
        180.0 / kPi);
}

[[nodiscard]] double ecliptic_longitude_from_ra_deg(
    double right_ascension_deg_value, double obliquity_deg) noexcept {
    const double right_ascension =
        right_ascension_deg_value * kPi / 180.0;
    const double obliquity = obliquity_deg * kPi / 180.0;
    return normalize_degrees(
        std::atan2(std::sin(right_ascension),
                   std::cos(right_ascension) * std::cos(obliquity)) *
        180.0 / kPi);
}

// Morinus divides the celestial equator and projects each equatorial
// point to the ecliptic through the ecliptic poles. This is the
// equatorial-to-ecliptic coordinate conversion for a point on the
// equator, not the inverse ecliptic-RA function above.
[[nodiscard]] double ecliptic_longitude_from_equator_ra_deg(
    double right_ascension_deg_value, double obliquity_deg) noexcept {
    const double right_ascension =
        right_ascension_deg_value * kPi / 180.0;
    const double obliquity = obliquity_deg * kPi / 180.0;
    return normalize_degrees(
        std::atan2(std::sin(right_ascension) * std::cos(obliquity),
                   std::cos(right_ascension)) *
        180.0 / kPi);
}

[[nodiscard]] bool open_arc_contains(double longitude_deg,
                                     double start_deg,
                                     double end_deg) noexcept {
    const double width = normalize_degrees(end_deg - start_deg);
    const double delta = normalize_degrees(longitude_deg - start_deg);
    return delta > 0.0 && delta < width;
}

[[nodiscard]] std::optional<double> select_cusp_root(
    double first_root_deg, double start_deg, double end_deg) noexcept {
    const double first = normalize_degrees(first_root_deg);
    if (open_arc_contains(first, start_deg, end_deg)) {
        return first;
    }
    const double second = normalize_degrees(first + 180.0);
    if (open_arc_contains(second, start_deg, end_deg)) {
        return second;
    }
    return std::nullopt;
}

[[nodiscard]] double campanus_root_deg(
    double ramc_rad, double obliquity_rad, double latitude_rad,
    double prime_vertical_height_deg) noexcept {
    const double alpha =
        (90.0 - prime_vertical_height_deg) * kPi / 180.0;
    const double cos_alpha = std::cos(alpha);
    const double sin_alpha = std::sin(alpha);
    const double cos_ramc = std::cos(ramc_rad);
    const double sin_ramc = std::sin(ramc_rad);
    const double cos_latitude = std::cos(latitude_rad);
    const double sin_latitude = std::sin(latitude_rad);
    const double cos_obliquity = std::cos(obliquity_rad);
    const double sin_obliquity = std::sin(obliquity_rad);
    const double a =
        cos_alpha * (-sin_ramc) -
        sin_alpha * (cos_ramc * cos_latitude);
    const double b =
        cos_alpha * (cos_ramc * cos_obliquity) -
        sin_alpha * (sin_ramc * cos_obliquity * cos_latitude +
                     sin_obliquity * sin_latitude);
    return normalize_degrees(std::atan2(-a, b) * 180.0 / kPi);
}

[[nodiscard]] double regiomontanus_root_deg(
    double ramc_rad, double obliquity_rad, double latitude_rad,
    double equator_offset_deg) noexcept {
    const double hour_angle = -equator_offset_deg * kPi / 180.0;
    const double cos_hour_angle = std::cos(hour_angle);
    const double sin_hour_angle = std::sin(hour_angle);
    const double cos_ramc = std::cos(ramc_rad);
    const double sin_ramc = std::sin(ramc_rad);
    const double cos_latitude = std::cos(latitude_rad);
    const double sin_latitude = std::sin(latitude_rad);
    const double cos_obliquity = std::cos(obliquity_rad);
    const double sin_obliquity = std::sin(obliquity_rad);
    const double nx = cos_hour_angle * cos_latitude;
    const double nz = sin_hour_angle;
    const double a =
        -nx * sin_ramc + nz * cos_ramc * cos_latitude;
    const double b =
        nx * cos_ramc * cos_obliquity +
        nz * (sin_ramc * cos_obliquity * cos_latitude +
              sin_obliquity * sin_latitude);
    return normalize_degrees(std::atan2(-a, b) * 180.0 / kPi);
}

[[nodiscard]] std::expected<double, std::string> placidus_cusp(
    double ramc_rad, double obliquity_rad, double latitude_rad,
    double semi_diurnal_fraction, double offset_deg) {
    const double tan_latitude = std::tan(latitude_rad);
    const double offset_rad = offset_deg * kPi / 180.0;
    double lambda = ramc_rad;
    bool converged = false;
    for (int iteration = 0; iteration < 100; ++iteration) {
        const double declination =
            std::asin(std::sin(obliquity_rad) * std::sin(lambda));
        const double argument =
            -tan_latitude * std::tan(declination);
        if (argument < -1.0 - 1e-12 || argument > 1.0 + 1e-12) {
            return std::unexpected(
                "Placidus house cusps are undefined at this latitude");
        }
        const double semi_diurnal =
            std::acos(std::clamp(argument, -1.0, 1.0));
        const double alpha =
            ramc_rad + semi_diurnal_fraction * semi_diurnal + offset_rad;
        const double next = std::atan2(
            std::sin(alpha), std::cos(alpha) * std::cos(obliquity_rad));
        if (std::abs(std::remainder(next - lambda, 2.0 * kPi)) <=
            1e-13) {
            lambda = next;
            converged = true;
            break;
        }
        lambda = next;
    }
    if (!converged) {
        return std::unexpected(
            "Placidus house cusp iteration did not converge");
    }
    return normalize_degrees(lambda * 180.0 / kPi);
}

constexpr std::array<std::string_view, kZodiacSignCount> kZodiacNames = {
    "白羊", "金牛", "双子", "巨蟹", "狮子", "处女",
    "天秤", "天蝎", "射手", "摩羯", "水瓶", "双鱼",
};

constexpr std::array<std::string_view, kZodiacSignCount> kZodiacIds = {
    "aries",   "taurus",  "gemini",   "cancer",
    "leo",     "virgo",   "libra",    "scorpio",
    "sagittarius", "capricorn", "aquarius", "pisces",
};

constexpr std::array<std::string_view, 11> kAspectNames = {
    "合相",   "六合",     "刑相",     "拱相",       "冲相", "半六合",
    "半刑",   "五分相",   "补八分相", "补五分相",   "梅花相",
};

constexpr std::array<std::string_view, 6> kLunarPointNames = {
    "北交点", "南交点", "莉莉丝",
    "真莉莉丝", "近地点", "真近地点",
};

constexpr std::array<std::string_view, 4> kAuxiliaryPointNames = {
    "宿命点", "反宿命点", "东升点", "西降点",
};

constexpr std::array<std::string_view, 7> kLotNames = {
    "福点", "精神点", "爱欲点", "必然点", "勇气点", "胜利点", "复仇点",
};

constexpr std::array<std::string_view, 12> kMidpointAnchorNames = {
    "太阳", "月亮", "水星",   "金星",   "火星",   "木星",
    "土星", "天王星", "海王星", "冥王星", "上升", "中天",
};

constexpr std::array<std::string_view, 9> kFirdariaRulerNames = {
    "太阳", "月亮", "水星", "金星", "火星",
    "木星", "土星", "北交点", "南交点",
};

constexpr std::array<std::string_view, 7>
    kProfectionRulerNames = {
        "太阳", "月亮", "水星", "金星", "火星", "木星", "土星",
    };

constexpr std::array<std::string_view, 3>
    kSolarProfectionMonthDivisionNames = {
        "太阳 30° 推进", "年十二等分", "年十三等分",
    };

constexpr std::array<ProfectionRuler, 12>
    kProfectionSignRulers = {
        ProfectionRuler::Mars,    ProfectionRuler::Venus,
        ProfectionRuler::Mercury, ProfectionRuler::Moon,
        ProfectionRuler::Sun,     ProfectionRuler::Mercury,
        ProfectionRuler::Venus,   ProfectionRuler::Mars,
        ProfectionRuler::Jupiter, ProfectionRuler::Saturn,
        ProfectionRuler::Saturn,  ProfectionRuler::Jupiter,
    };

constexpr std::array<std::string_view, 7>
    kClassicalRulerNames = {
        "太阳", "月亮", "水星", "金星", "火星", "木星", "土星",
    };

constexpr std::array<std::string_view, 5>
    kReceptionDignityNames = {
        "庙", "旺", "三分", "界", "十度",
    };

constexpr std::array<std::string_view, 2>
    kAntiscionKindNames = {
        "映点", "对映点",
    };

constexpr std::array<std::string_view, 2>
    kDeclinationAspectKindNames = {
        "平行", "反平行",
    };

constexpr std::array<std::string_view, 27>
    kAspectPatternNames = {
        "大三角", "T 三角", "大十字", "Yod",
        "风筝", "神秘矩形", "星群", "摇篮", "大六合",
        "六合链", "小三角", "楔形", "回旋镖 Yod",
        "雷神之锤", "大五分相", "五分相三角", "七分相三角",
        "Eye", "Irritation Triangle", "Hard Wedge",
        "Dominant Triangle", "Small Learning Triangle",
        "Medium Learning Triangle", "Large Learning Triangle",
        "Search Triangle", "Irritation Rectangle", "Trapeze",
    };

constexpr std::array<std::string_view, 4>
    kLunarPhaseNames = {
        "新月", "上弦", "满月", "下弦",
    };

constexpr std::array<ClassicalRuler, 12>
    kClassicalSignRulers = {
        ClassicalRuler::Mars,    ClassicalRuler::Venus,
        ClassicalRuler::Mercury, ClassicalRuler::Moon,
        ClassicalRuler::Sun,     ClassicalRuler::Mercury,
        ClassicalRuler::Venus,   ClassicalRuler::Mars,
        ClassicalRuler::Jupiter, ClassicalRuler::Saturn,
        ClassicalRuler::Saturn,  ClassicalRuler::Jupiter,
    };

constexpr std::array<double, 12>
    kZodiacalReleasingYears = {
        15.0, 8.0, 20.0, 25.0, 19.0, 20.0,
        8.0, 15.0, 12.0, 27.0, 30.0, 12.0,
    };

// 希腊十年每个 L2 子周期按月计的固定长度，按 ClassicalRuler 顺序：
// 太阳 19、月亮 25、水星 20、金星 8、火星 15、木星 12、土星 30；
// 合计 129 个月，正好等于一个主周期。
constexpr std::array<double, 7>
    kDecennialMinorMonths = {
        19.0, 25.0, 20.0, 8.0, 15.0, 12.0, 30.0,
    };

constexpr std::array<std::optional<ClassicalRuler>, 12>
    kClassicalExaltations = {
        ClassicalRuler::Sun,     ClassicalRuler::Moon,
        std::nullopt,            ClassicalRuler::Jupiter,
        std::nullopt,            ClassicalRuler::Mercury,
        ClassicalRuler::Saturn,  std::nullopt,
        std::nullopt,            ClassicalRuler::Mars,
        std::nullopt,            ClassicalRuler::Venus,
    };

constexpr std::array<TriplicityRulers, 4>
    kDorotheanTriplicity = {{
        {ClassicalRuler::Sun, ClassicalRuler::Jupiter,
         ClassicalRuler::Saturn},
        {ClassicalRuler::Venus, ClassicalRuler::Moon,
         ClassicalRuler::Mars},
        {ClassicalRuler::Saturn, ClassicalRuler::Mercury,
         ClassicalRuler::Jupiter},
        {ClassicalRuler::Venus, ClassicalRuler::Mars,
         ClassicalRuler::Moon},
    }};

constexpr std::array<TriplicityRulers, 4>
    kPtolemaicTriplicity = {{
        {ClassicalRuler::Sun, ClassicalRuler::Jupiter,
         std::nullopt},
        {ClassicalRuler::Venus, ClassicalRuler::Moon,
         std::nullopt},
        {ClassicalRuler::Saturn, ClassicalRuler::Mercury,
         std::nullopt},
        {ClassicalRuler::Mars, ClassicalRuler::Mars,
         std::nullopt},
    }};

constexpr std::array<ClassicalRuler, 7>
    kChaldeanFacesFromMars = {
        ClassicalRuler::Mars,    ClassicalRuler::Sun,
        ClassicalRuler::Venus,   ClassicalRuler::Mercury,
        ClassicalRuler::Moon,    ClassicalRuler::Saturn,
        ClassicalRuler::Jupiter,
    };

struct TermSpan {
    double end_deg = 0.0;
    ClassicalRuler ruler = ClassicalRuler::Sun;
};

constexpr std::array<std::array<TermSpan, 5>, 12>
    kEgyptianTerms = {{
        {{{6.0, ClassicalRuler::Jupiter},
          {12.0, ClassicalRuler::Venus},
          {20.0, ClassicalRuler::Mercury},
          {25.0, ClassicalRuler::Mars},
          {30.0, ClassicalRuler::Saturn}}},
        {{{8.0, ClassicalRuler::Venus},
          {14.0, ClassicalRuler::Mercury},
          {22.0, ClassicalRuler::Jupiter},
          {27.0, ClassicalRuler::Saturn},
          {30.0, ClassicalRuler::Mars}}},
        {{{6.0, ClassicalRuler::Mercury},
          {12.0, ClassicalRuler::Jupiter},
          {17.0, ClassicalRuler::Venus},
          {24.0, ClassicalRuler::Mars},
          {30.0, ClassicalRuler::Saturn}}},
        {{{7.0, ClassicalRuler::Mars},
          {13.0, ClassicalRuler::Venus},
          {19.0, ClassicalRuler::Mercury},
          {26.0, ClassicalRuler::Jupiter},
          {30.0, ClassicalRuler::Saturn}}},
        {{{6.0, ClassicalRuler::Jupiter},
          {11.0, ClassicalRuler::Venus},
          {18.0, ClassicalRuler::Saturn},
          {24.0, ClassicalRuler::Mercury},
          {30.0, ClassicalRuler::Mars}}},
        {{{7.0, ClassicalRuler::Mercury},
          {17.0, ClassicalRuler::Venus},
          {21.0, ClassicalRuler::Jupiter},
          {28.0, ClassicalRuler::Mars},
          {30.0, ClassicalRuler::Saturn}}},
        {{{6.0, ClassicalRuler::Saturn},
          {14.0, ClassicalRuler::Mercury},
          {21.0, ClassicalRuler::Jupiter},
          {28.0, ClassicalRuler::Venus},
          {30.0, ClassicalRuler::Mars}}},
        {{{7.0, ClassicalRuler::Mars},
          {11.0, ClassicalRuler::Venus},
          {19.0, ClassicalRuler::Mercury},
          {24.0, ClassicalRuler::Jupiter},
          {30.0, ClassicalRuler::Saturn}}},
        {{{12.0, ClassicalRuler::Jupiter},
          {17.0, ClassicalRuler::Venus},
          {21.0, ClassicalRuler::Mercury},
          {26.0, ClassicalRuler::Saturn},
          {30.0, ClassicalRuler::Mars}}},
        {{{7.0, ClassicalRuler::Mercury},
          {14.0, ClassicalRuler::Jupiter},
          {22.0, ClassicalRuler::Venus},
          {26.0, ClassicalRuler::Saturn},
          {30.0, ClassicalRuler::Mars}}},
        {{{7.0, ClassicalRuler::Mercury},
          {13.0, ClassicalRuler::Venus},
          {20.0, ClassicalRuler::Jupiter},
          {25.0, ClassicalRuler::Mars},
          {30.0, ClassicalRuler::Saturn}}},
        {{{12.0, ClassicalRuler::Venus},
          {16.0, ClassicalRuler::Jupiter},
          {19.0, ClassicalRuler::Mercury},
          {28.0, ClassicalRuler::Mars},
          {30.0, ClassicalRuler::Saturn}}},
    }};

constexpr std::array<std::array<TermSpan, 5>, 12>
    kPtolemaicTerms = {{
        {{{6.0, ClassicalRuler::Jupiter},
          {14.0, ClassicalRuler::Venus},
          {21.0, ClassicalRuler::Mercury},
          {26.0, ClassicalRuler::Mars},
          {30.0, ClassicalRuler::Saturn}}},
        {{{8.0, ClassicalRuler::Venus},
          {15.0, ClassicalRuler::Mercury},
          {22.0, ClassicalRuler::Jupiter},
          {24.0, ClassicalRuler::Saturn},
          {30.0, ClassicalRuler::Mars}}},
        {{{7.0, ClassicalRuler::Mercury},
          {13.0, ClassicalRuler::Jupiter},
          {20.0, ClassicalRuler::Venus},
          {26.0, ClassicalRuler::Mars},
          {30.0, ClassicalRuler::Saturn}}},
        {{{6.0, ClassicalRuler::Mars},
          {13.0, ClassicalRuler::Venus},
          {20.0, ClassicalRuler::Mercury},
          {27.0, ClassicalRuler::Jupiter},
          {30.0, ClassicalRuler::Saturn}}},
        {{{6.0, ClassicalRuler::Jupiter},
          {13.0, ClassicalRuler::Venus},
          {19.0, ClassicalRuler::Saturn},
          {25.0, ClassicalRuler::Mercury},
          {30.0, ClassicalRuler::Mars}}},
        {{{7.0, ClassicalRuler::Mercury},
          {13.0, ClassicalRuler::Venus},
          {18.0, ClassicalRuler::Jupiter},
          {24.0, ClassicalRuler::Mars},
          {30.0, ClassicalRuler::Saturn}}},
        {{{6.0, ClassicalRuler::Saturn},
          {11.0, ClassicalRuler::Mercury},
          {19.0, ClassicalRuler::Jupiter},
          {24.0, ClassicalRuler::Venus},
          {30.0, ClassicalRuler::Mars}}},
        {{{6.0, ClassicalRuler::Mars},
          {12.0, ClassicalRuler::Venus},
          {21.0, ClassicalRuler::Mercury},
          {24.0, ClassicalRuler::Jupiter},
          {30.0, ClassicalRuler::Saturn}}},
        {{{8.0, ClassicalRuler::Jupiter},
          {14.0, ClassicalRuler::Venus},
          {19.0, ClassicalRuler::Mercury},
          {25.0, ClassicalRuler::Saturn},
          {30.0, ClassicalRuler::Mars}}},
        {{{6.0, ClassicalRuler::Mercury},
          {12.0, ClassicalRuler::Jupiter},
          {19.0, ClassicalRuler::Venus},
          {25.0, ClassicalRuler::Saturn},
          {30.0, ClassicalRuler::Mars}}},
        {{{6.0, ClassicalRuler::Mercury},
          {12.0, ClassicalRuler::Venus},
          {20.0, ClassicalRuler::Jupiter},
          {25.0, ClassicalRuler::Mars},
          {30.0, ClassicalRuler::Saturn}}},
        {{{8.0, ClassicalRuler::Venus},
          {14.0, ClassicalRuler::Jupiter},
          {20.0, ClassicalRuler::Mercury},
          {26.0, ClassicalRuler::Mars},
          {30.0, ClassicalRuler::Saturn}}},
    }};

[[nodiscard]] std::optional<AspectMatch> match_hard_aspect(
    double first_longitude_deg, double second_longitude_deg,
    const RayBesiegementOptions& options) noexcept {
    const double separation = std::abs(std::remainder(
        first_longitude_deg - second_longitude_deg, 360.0));
    std::optional<AspectMatch> best;
    const auto consider = [&](AspectKind kind, double exact,
                              double orb_limit) {
        const double orb = std::abs(separation - exact);
        if (orb <= orb_limit &&
            (!best || orb < best->orb_deg)) {
            best = AspectMatch{kind, exact, separation, orb};
        }
    };
    consider(AspectKind::Conjunction, 0.0,
             options.conjunction_deg);
    consider(AspectKind::Square, 90.0,
             options.square_deg);
    consider(AspectKind::Opposition, 180.0,
             options.opposition_deg);
    return best;
}

[[nodiscard]] std::expected<BodyPosition, std::string>
compute_body_position(const EphemerisProvider& provider, Body body,
                      double jd_tdb, const HouseCusps& houses) {
    const auto center =
        provider.apparent_geocentric_ecliptic(body, jd_tdb);
    if (!center) {
        return std::unexpected(
            std::string(qizheng::body_name(body)) + " position: " +
            center.error());
    }
    const auto before = provider.apparent_geocentric_ecliptic(
        body, jd_tdb - kSpeedStepDays);
    if (!before) {
        return std::unexpected(
            std::string(qizheng::body_name(body)) + " before: " +
            before.error());
    }
    const auto after = provider.apparent_geocentric_ecliptic(
        body, jd_tdb + kSpeedStepDays);
    if (!after) {
        return std::unexpected(
            std::string(qizheng::body_name(body)) + " after: " +
            after.error());
    }
    if (!std::isfinite(center->longitude_deg) ||
        !std::isfinite(before->longitude_deg) ||
        !std::isfinite(after->longitude_deg)) {
        return std::unexpected(
            std::string(qizheng::body_name(body)) +
            " returned a non-finite longitude");
    }
    const double speed =
        std::remainder(after->longitude_deg - before->longitude_deg,
                       360.0) /
        (2.0 * kSpeedStepDays);
    if (!std::isfinite(speed)) {
        return std::unexpected(
            std::string(qizheng::body_name(body)) +
            " speed is not finite");
    }
    const auto zodiac = zodiac_position(center->longitude_deg);
    if (!zodiac) {
        return std::unexpected(
            std::string(qizheng::body_name(body)) + " zodiac: " +
            zodiac.error());
    }
    const auto house =
        house_of_longitude(houses, center->longitude_deg);
    if (!house) {
        return std::unexpected(
            std::string(qizheng::body_name(body)) + " house: " +
            house.error());
    }
    BodyPosition position;
    position.body = body;
    position.ecliptic = *center;
    position.zodiac = *zodiac;
    position.longitude_speed_deg_per_day = speed;
    position.retrograde = speed < 0.0;
    position.house = *house;
    return position;
}

constexpr std::array<Body, 7> kClassicalBodyOrder = {
    Body::Sun, Body::Moon, Body::Mercury, Body::Venus,
    Body::Mars, Body::Jupiter, Body::Saturn,
};

// 迦勒底轻重序（轻 → 重）：月、水、金、日、火、木、土。
constexpr std::array<Body, 7> kClassicalWeightOrder = {
    Body::Moon, Body::Mercury, Body::Venus, Body::Sun,
    Body::Mars, Body::Jupiter, Body::Saturn,
};

[[nodiscard]] int classical_body_weight(Body body) noexcept {
    for (std::size_t index = 0;
         index < kClassicalWeightOrder.size(); ++index) {
        if (kClassicalWeightOrder[index] == body) {
            return static_cast<int>(index);
        }
    }
    return -1;
}

struct ClassicalPlanetState {
    double longitude_deg = 0.0;
    double speed_deg_per_day = 0.0;
};

[[nodiscard]] std::expected<
    std::array<ClassicalPlanetState, 7>, std::string>
classical_planet_states(const Chart& chart,
                        std::string_view context) {
    std::array<ClassicalPlanetState, 7> states{};
    for (const Body body : kClassicalBodyOrder) {
        const std::size_t index =
            static_cast<std::size_t>(body);
        bool found = false;
        for (const auto& position : chart.bodies) {
            if (position.body != body) {
                continue;
            }
            const double longitude =
                position.ecliptic.longitude_deg;
            const double speed =
                position.longitude_speed_deg_per_day;
            if (!std::isfinite(longitude) ||
                !std::isfinite(speed)) {
                return std::unexpected(
                    std::string(context) +
                    " requires finite classical "
                    "longitudes and speeds");
            }
            const double normalized =
                normalize_degrees(longitude);
            states[index].longitude_deg =
                normalized >= 360.0 ? 0.0 : normalized;
            states[index].speed_deg_per_day = speed;
            found = true;
            break;
        }
        if (!found) {
            return std::unexpected(
                std::string(context) +
                " requires all seven classical bodies");
        }
    }
    return states;
}

[[nodiscard]] std::expected<
    std::array<double, 7>, std::string>
classical_planet_longitudes(const Chart& chart,
                            std::string_view context) {
    std::array<double, 7> longitudes{};
    for (const Body body : kClassicalBodyOrder) {
        const std::size_t index =
            static_cast<std::size_t>(body);
        bool found = false;
        for (const auto& position : chart.bodies) {
            if (position.body != body) {
                continue;
            }
            const double longitude =
                position.ecliptic.longitude_deg;
            if (!std::isfinite(longitude)) {
                return std::unexpected(
                    std::string(context) +
                    " requires finite classical longitudes");
            }
            const double normalized =
                normalize_degrees(longitude);
            longitudes[index] =
                normalized >= 360.0 ? 0.0 : normalized;
            found = true;
            break;
        }
        if (!found) {
            return std::unexpected(
                std::string(context) +
                " requires all seven classical bodies");
        }
    }
    return longitudes;
}

struct SinusoidalHouseWidths {
    std::array<double, 3> compressed{};
    std::array<double, 3> expanded{};
};

/// 由较小象限 q（0..90°）求 Pullen SD/SR 的三宫宽度；
/// `ratio` 为真时用 Sinusoidal Ratio，否则用 Sinusoidal Delta。
[[nodiscard]] SinusoidalHouseWidths sinusoidal_house_widths(
    bool ratio, double q) noexcept {
    SinusoidalHouseWidths widths;
    if (ratio) {
        if (q <= 1e-12) {
            widths.compressed = {0.0, 0.0, 0.0};
            widths.expanded = {0.0, 180.0, 0.0};
            return widths;
        }
        const double target = 180.0 - q;
        double lo = 1.0;
        double hi = 2.0;
        const auto fitted = [q](double r) noexcept {
            return q * r * r * r *
                   ((2.0 + r) / (2.0 * r + 1.0));
        };
        while (fitted(hi) < target) {
            lo = hi;
            hi *= 2.0;
        }
        for (int iteration = 0; iteration < 100;
             ++iteration) {
            const double mid = 0.5 * (lo + hi);
            if (fitted(mid) < target) {
                lo = mid;
            } else {
                hi = mid;
            }
        }
        const double r = 0.5 * (lo + hi);
        const double x = q / (2.0 * r + 1.0);
        const double r3 = r * r * r;
        widths.compressed = {r * x, x, r * x};
        widths.expanded = {x * r3, x * r3 * r, x * r3};
        return widths;
    }
    const double n = (90.0 - q) / 4.0;
    const double x = (q - 30.0) / 2.0;
    if (q >= 30.0) {
        widths.compressed = {x + n, x, x + n};
    } else {
        widths.compressed = {q / 2.0, 0.0, q / 2.0};
    }
    widths.expanded = {x + 3.0 * n, x + 4.0 * n, x + 3.0 * n};
    return widths;
}

[[nodiscard]] std::expected<HouseCusps, std::string>
pullen_house_cusps(
    const DegreeAngles& angles_deg, bool ratio) {
    HouseCusps result;
    const double ascendant = angles_deg.ascendant;
    const double midheaven = angles_deg.midheaven;
    const double imum_coeli =
        normalize_degrees(midheaven + 180.0);
    const double descendant =
        normalize_degrees(ascendant + 180.0);
    const double quadrant_one =
        normalize_degrees(imum_coeli - ascendant);
    const double quadrant_two =
        normalize_degrees(descendant - imum_coeli);
    if (std::abs(quadrant_one + quadrant_two - 180.0) >
        1e-9) {
        return std::unexpected(
            "pullen house cusps require ordered ecliptic "
            "quadrants");
    }
    const bool first_compressed =
        quadrant_one <= quadrant_two;
    const double q =
        std::min(quadrant_one, quadrant_two);
    const SinusoidalHouseWidths widths =
        sinusoidal_house_widths(ratio, q);
    const std::array<double, 3>& first =
        first_compressed ? widths.compressed : widths.expanded;
    const std::array<double, 3>& second =
        first_compressed ? widths.expanded : widths.compressed;
    const std::array<const std::array<double, 3>*, 4> quadrants = {
        &first, &second, &first, &second};
    result.cusp_longitudes_deg[0] = ascendant;
    double cursor = ascendant;
    for (std::size_t house = 0;
         house + 1 < kHouseCount; ++house) {
        cursor = normalize_degrees(
            cursor +
            (*quadrants[house / 3])[house % 3]);
        result.cusp_longitudes_deg[house + 1] = cursor;
    }
    return result;
}

[[nodiscard]] HouseCusps porphyry_house_cusps(
    const DegreeAngles& angles_deg) noexcept {
    HouseCusps result;
    const double ascendant = angles_deg.ascendant;
    const double midheaven = angles_deg.midheaven;
    const double imum_coeli =
        normalize_degrees(midheaven + 180.0);
    const double descendant =
        normalize_degrees(ascendant + 180.0);
    const auto trisect = [](double from, double to,
                            double fraction) noexcept {
        return normalize_degrees(
            from + normalize_degrees(to - from) * fraction);
    };
    result.cusp_longitudes_deg[0] = ascendant;
    result.cusp_longitudes_deg[1] =
        trisect(ascendant, imum_coeli, 1.0 / 3.0);
    result.cusp_longitudes_deg[2] =
        trisect(ascendant, imum_coeli, 2.0 / 3.0);
    result.cusp_longitudes_deg[3] = imum_coeli;
    result.cusp_longitudes_deg[4] =
        trisect(imum_coeli, descendant, 1.0 / 3.0);
    result.cusp_longitudes_deg[5] =
        trisect(imum_coeli, descendant, 2.0 / 3.0);
    result.cusp_longitudes_deg[6] = descendant;
    result.cusp_longitudes_deg[7] =
        trisect(descendant, midheaven, 1.0 / 3.0);
    result.cusp_longitudes_deg[8] =
        trisect(descendant, midheaven, 2.0 / 3.0);
    result.cusp_longitudes_deg[9] = midheaven;
    result.cusp_longitudes_deg[10] =
        trisect(midheaven, ascendant, 1.0 / 3.0);
    result.cusp_longitudes_deg[11] =
        trisect(midheaven, ascendant, 2.0 / 3.0);
    return result;
}

}  // namespace

std::string_view zodiac_sign_name(ZodiacSign sign) noexcept {
    const std::size_t index = static_cast<std::size_t>(sign);
    return index < kZodiacNames.size() ? kZodiacNames[index]
                                       : std::string_view{};
}

std::string_view zodiac_sign_id(ZodiacSign sign) noexcept {
    const std::size_t index = static_cast<std::size_t>(sign);
    return index < kZodiacIds.size() ? kZodiacIds[index]
                                     : std::string_view{};
}

std::string_view aspect_name(AspectKind kind) noexcept {
    const std::size_t index = static_cast<std::size_t>(kind);
    return index < kAspectNames.size() ? kAspectNames[index]
                                       : std::string_view{};
}

std::string_view
aspect_application_name(AspectApplication application) noexcept {
    switch (application) {
        case AspectApplication::Applying: return "入相";
        case AspectApplication::Separating: return "出相";
        case AspectApplication::Neither: return "无";
    }
    return std::string_view{};
}

std::string_view lunar_point_name(LunarPointKind kind) noexcept {
    const std::size_t index = static_cast<std::size_t>(kind);
    return index < kLunarPointNames.size() ? kLunarPointNames[index]
                                           : std::string_view{};
}

std::string_view
auxiliary_point_name(AuxiliaryPointKind kind) noexcept {
    const std::size_t index = static_cast<std::size_t>(kind);
    return index < kAuxiliaryPointNames.size()
               ? kAuxiliaryPointNames[index]
               : std::string_view{};
}

std::string_view lot_name(LotKind kind) noexcept {
    const std::size_t index = static_cast<std::size_t>(kind);
    return index < kLotNames.size() ? kLotNames[index]
                                    : std::string_view{};
}

std::string_view midpoint_anchor_name(MidpointAnchor anchor) noexcept {
    const std::size_t index = static_cast<std::size_t>(anchor);
    return index < kMidpointAnchorNames.size()
               ? kMidpointAnchorNames[index]
               : std::string_view{};
}

std::string_view chart_point_name(ChartPoint point) noexcept {
    return midpoint_anchor_name(point);
}

std::string_view
aspect_pattern_name(AspectPatternKind kind) noexcept {
    const std::size_t index =
        static_cast<std::size_t>(kind);
    return index < kAspectPatternNames.size()
               ? kAspectPatternNames[index]
               : std::string_view{};
}

std::string_view
lunar_phase_name(LunarPhaseKind kind) noexcept {
    const std::size_t index =
        static_cast<std::size_t>(kind);
    return index < kLunarPhaseNames.size()
               ? kLunarPhaseNames[index]
               : std::string_view{};
}

std::string_view firdaria_ruler_name(FirdariaRuler ruler) noexcept {
    const std::size_t index = static_cast<std::size_t>(ruler);
    return index < kFirdariaRulerNames.size()
               ? kFirdariaRulerNames[index]
               : std::string_view{};
}

std::string_view
profection_ruler_name(ProfectionRuler ruler) noexcept {
    const std::size_t index = static_cast<std::size_t>(ruler);
    return index < kProfectionRulerNames.size()
               ? kProfectionRulerNames[index]
               : std::string_view{};
}

std::string_view
solar_profection_month_division_name(
    SolarProfectionMonthDivision division) noexcept {
    const std::size_t index =
        static_cast<std::size_t>(division);
    return index < kSolarProfectionMonthDivisionNames.size()
               ? kSolarProfectionMonthDivisionNames[index]
               : std::string_view{};
}

std::string_view classical_ruler_name(ClassicalRuler ruler) noexcept {
    const std::size_t index = static_cast<std::size_t>(ruler);
    return index < kClassicalRulerNames.size()
               ? kClassicalRulerNames[index]
               : std::string_view{};
}

std::expected<DispositorSet, std::string>
dispositor_chains(const Chart& chart) {
    constexpr std::array<Body, 7> kClassicalBodies = {
        Body::Sun, Body::Moon, Body::Mercury, Body::Venus,
        Body::Mars, Body::Jupiter, Body::Saturn,
    };
    std::array<double, 7> longitudes{};
    for (std::size_t index = 0;
         index < kClassicalBodies.size(); ++index) {
        bool found = false;
        for (const auto& position : chart.bodies) {
            if (position.body != kClassicalBodies[index]) {
                continue;
            }
            const double longitude =
                position.ecliptic.longitude_deg;
            if (!std::isfinite(longitude)) {
                return std::unexpected(
                    "dispositor chains require finite "
                    "classical body longitudes");
            }
            const double normalized =
                normalize_degrees(longitude);
            longitudes[index] =
                normalized >= 360.0 ? 0.0 : normalized;
            found = true;
            break;
        }
        if (!found) {
            return std::unexpected(
                "dispositor chains require all seven "
                "classical bodies");
        }
    }

    const auto ruler_of = [&](ClassicalRuler ruler) {
        const std::size_t ruler_index =
            static_cast<std::size_t>(ruler);
        const std::size_t sign =
            static_cast<std::size_t>(
                longitudes[ruler_index] / 30.0);
        return kClassicalSignRulers[sign];
    };
    const auto less_ruler =
        [](ClassicalRuler left,
           ClassicalRuler right) {
            return static_cast<unsigned>(left) <
                   static_cast<unsigned>(right);
        };

    DispositorSet result;
    for (std::size_t subject_index = 0;
         subject_index < result.chains.size();
         ++subject_index) {
        DispositorChain chain;
        const ClassicalRuler subject =
            static_cast<ClassicalRuler>(subject_index);
        chain.subject = subject;
        chain.is_self_disposed =
            ruler_of(subject) == subject;
        std::array<bool, 7> visited{};
        ClassicalRuler current = subject;
        for (;;) {
            chain.chain.push_back(current);
            visited[static_cast<std::size_t>(current)] =
                true;
            const ClassicalRuler dispositor =
                ruler_of(current);
            if (dispositor == current) {
                chain.termination =
                    DispositorTermination::FinalDispositor;
                break;
            }
            if (visited[static_cast<std::size_t>(
                    dispositor)]) {
                chain.termination =
                    DispositorTermination::TerminalCycle;
                std::size_t entry = chain.chain.size();
                for (std::size_t member_index = 0;
                     member_index < chain.chain.size();
                     ++member_index) {
                    if (chain.chain[member_index] ==
                        dispositor) {
                        entry = member_index;
                        break;
                    }
                }
                for (std::size_t member_index = entry;
                     member_index < chain.chain.size();
                     ++member_index) {
                    chain.cycle_members.push_back(
                        chain.chain[member_index]);
                }
                break;
            }
            current = dispositor;
        }
        result.chains[subject_index] =
            std::move(chain);
    }

    for (const auto& chain : result.chains) {
        if (chain.termination !=
            DispositorTermination::FinalDispositor) {
            continue;
        }
        const ClassicalRuler final_ruler =
            chain.chain.back();
        if (std::find(
                result.final_dispositors.begin(),
                result.final_dispositors.end(),
                final_ruler) ==
            result.final_dispositors.end()) {
            result.final_dispositors.push_back(
                final_ruler);
        }
    }
    std::sort(
        result.final_dispositors.begin(),
        result.final_dispositors.end(),
        less_ruler);

    for (const auto& chain : result.chains) {
        if (chain.termination !=
            DispositorTermination::TerminalCycle) {
            continue;
        }
        auto members = chain.cycle_members;
        std::sort(
            members.begin(), members.end(),
            less_ruler);
        if (std::find(
                result.cycles.begin(),
                result.cycles.end(),
                members) == result.cycles.end()) {
            result.cycles.push_back(
                std::move(members));
        }
    }
    std::sort(
        result.cycles.begin(), result.cycles.end(),
        [&](const auto& left,
            const auto& right) {
            return std::lexicographical_compare(
                left.begin(), left.end(),
                right.begin(), right.end(),
                less_ruler);
        });
    return result;
}

std::string_view reception_dignity_name(
    ReceptionDignity dignity) noexcept {
    const std::size_t index = static_cast<std::size_t>(dignity);
    return index < kReceptionDignityNames.size()
               ? kReceptionDignityNames[index]
               : std::string_view{};
}

std::expected<std::vector<TranslationOfLight>, std::string>
translations_of_light(const Chart& chart,
                      const AspectOrbs& orbs) {
    const auto valid_orbs = validate_aspect_orbs(orbs);
    if (!valid_orbs) {
        return std::unexpected(
            "translations of light: " +
            valid_orbs.error());
    }
    const auto states_result =
        classical_planet_states(
            chart, "translations of light");
    if (!states_result) {
        return std::unexpected(states_result.error());
    }
    const auto& states = *states_result;
    std::vector<TranslationOfLight> result;
    for (std::size_t translator_index = 0;
         translator_index < states.size();
         ++translator_index) {
        const Body translator =
            kClassicalBodyOrder[translator_index];
        const int translator_weight =
            classical_body_weight(translator);
        for (std::size_t source_index = 0;
             source_index < states.size();
             ++source_index) {
            if (source_index == translator_index) {
                continue;
            }
            const Body source =
                kClassicalBodyOrder[source_index];
            if (classical_body_weight(source) <=
                translator_weight) {
                continue;
            }
            const auto source_match = match_aspect(
                states[translator_index].longitude_deg,
                states[source_index].longitude_deg,
                orbs);
            if (!source_match ||
                aspect_core::aspect_application(
                    states[translator_index]
                        .longitude_deg,
                    states[translator_index]
                        .speed_deg_per_day,
                    states[source_index]
                        .longitude_deg,
                    states[source_index]
                        .speed_deg_per_day,
                    *source_match) !=
                    AspectApplication::Separating) {
                continue;
            }
            for (std::size_t target_index = 0;
                 target_index < states.size();
                 ++target_index) {
                if (target_index ==
                        translator_index ||
                    target_index == source_index) {
                    continue;
                }
                const Body target =
                    kClassicalBodyOrder[target_index];
                if (classical_body_weight(target) <=
                    translator_weight) {
                    continue;
                }
                const auto target_match = match_aspect(
                    states[translator_index]
                        .longitude_deg,
                    states[target_index]
                        .longitude_deg,
                    orbs);
                if (!target_match ||
                    aspect_core::aspect_application(
                        states[translator_index]
                            .longitude_deg,
                        states[translator_index]
                            .speed_deg_per_day,
                        states[target_index]
                            .longitude_deg,
                        states[target_index]
                            .speed_deg_per_day,
                        *target_match) !=
                        AspectApplication::Applying) {
                    continue;
                }
                TranslationOfLight event;
                event.translator = translator;
                event.source = source;
                event.target = target;
                event.source_aspect =
                    source_match->kind;
                event.target_aspect =
                    target_match->kind;
                event.source_orb_deg =
                    source_match->orb_deg;
                event.target_orb_deg =
                    target_match->orb_deg;
                result.push_back(event);
            }
        }
    }
    return result;
}

std::expected<std::vector<CollectionOfLight>, std::string>
collections_of_light(const Chart& chart,
                     const AspectOrbs& orbs) {
    const auto valid_orbs = validate_aspect_orbs(orbs);
    if (!valid_orbs) {
        return std::unexpected(
            "collections of light: " +
            valid_orbs.error());
    }
    const auto states_result =
        classical_planet_states(
            chart, "collections of light");
    if (!states_result) {
        return std::unexpected(states_result.error());
    }
    const auto& states = *states_result;
    std::vector<CollectionOfLight> result;
    for (std::size_t collector_index = 0;
         collector_index < states.size();
         ++collector_index) {
        const Body collector =
            kClassicalBodyOrder[collector_index];
        const int collector_weight =
            classical_body_weight(collector);
        for (std::size_t first_index = 0;
             first_index < states.size();
             ++first_index) {
            if (first_index == collector_index) {
                continue;
            }
            const Body first =
                kClassicalBodyOrder[first_index];
            if (classical_body_weight(first) >=
                collector_weight) {
                continue;
            }
            const auto first_match = match_aspect(
                states[collector_index].longitude_deg,
                states[first_index].longitude_deg,
                orbs);
            if (!first_match ||
                aspect_core::aspect_application(
                    states[collector_index]
                        .longitude_deg,
                    states[collector_index]
                        .speed_deg_per_day,
                    states[first_index]
                        .longitude_deg,
                    states[first_index]
                        .speed_deg_per_day,
                    *first_match) !=
                    AspectApplication::Applying) {
                continue;
            }
            for (std::size_t second_index =
                     first_index + 1;
                 second_index < states.size();
                 ++second_index) {
                if (second_index ==
                    collector_index) {
                    continue;
                }
                const Body second =
                    kClassicalBodyOrder[second_index];
                if (classical_body_weight(second) >=
                    collector_weight) {
                    continue;
                }
                const auto second_match = match_aspect(
                    states[collector_index]
                        .longitude_deg,
                    states[second_index]
                        .longitude_deg,
                    orbs);
                if (!second_match ||
                    aspect_core::aspect_application(
                        states[collector_index]
                            .longitude_deg,
                        states[collector_index]
                            .speed_deg_per_day,
                        states[second_index]
                            .longitude_deg,
                        states[second_index]
                            .speed_deg_per_day,
                        *second_match) !=
                        AspectApplication::Applying) {
                    continue;
                }
                if (match_aspect(
                        states[first_index]
                            .longitude_deg,
                        states[second_index]
                            .longitude_deg,
                        orbs)) {
                    continue;
                }
                CollectionOfLight event;
                event.collector = collector;
                event.first = first;
                event.second = second;
                event.first_aspect =
                    first_match->kind;
                event.second_aspect =
                    second_match->kind;
                event.first_orb_deg =
                    first_match->orb_deg;
                event.second_orb_deg =
                    second_match->orb_deg;
                result.push_back(event);
            }
        }
    }
    return result;
}

std::expected<std::vector<Besiegement>, std::string>
besiegements(const Chart& chart,
             const BesiegementOptions& options) {
    if (!valid_orb(options.orb_deg) ||
        options.orb_deg >= 180.0) {
        return std::unexpected(
            "besiegements: orb must be finite, "
            "non-negative and less than 180");
    }
    const auto longitudes_result =
        classical_planet_longitudes(
            chart, "besiegements");
    if (!longitudes_result) {
        return std::unexpected(
            longitudes_result.error());
    }
    const auto& longitudes = *longitudes_result;
    const double mars_longitude =
        longitudes[static_cast<std::size_t>(
            Body::Mars)];
    const double saturn_longitude =
        longitudes[static_cast<std::size_t>(
            Body::Saturn)];
    std::vector<Besiegement> result;
    for (std::size_t target_index = 0;
         target_index < longitudes.size();
         ++target_index) {
        const Body target =
            kClassicalBodyOrder[target_index];
        if (target == Body::Mars ||
            target == Body::Saturn) {
            continue;
        }
        const double target_longitude =
            longitudes[target_index];
        const double mars_behind =
            normalize_degrees(
                target_longitude - mars_longitude);
        const double mars_ahead =
            normalize_degrees(
                mars_longitude - target_longitude);
        const double saturn_behind =
            normalize_degrees(
                target_longitude - saturn_longitude);
        const double saturn_ahead =
            normalize_degrees(
                saturn_longitude - target_longitude);
        const bool mars_first =
            mars_behind > 0.0 &&
            saturn_ahead > 0.0 &&
            mars_behind <= options.orb_deg &&
            saturn_ahead <= options.orb_deg;
        const bool saturn_first =
            saturn_behind > 0.0 &&
            mars_ahead > 0.0 &&
            saturn_behind <= options.orb_deg &&
            mars_ahead <= options.orb_deg;
        if (mars_first == saturn_first) {
            continue;
        }
        Besiegement event;
        event.target = target;
        if (mars_first) {
            event.behind = Body::Mars;
            event.ahead = Body::Saturn;
            event.behind_gap_deg = mars_behind;
            event.ahead_gap_deg = saturn_ahead;
        } else {
            event.behind = Body::Saturn;
            event.ahead = Body::Mars;
            event.behind_gap_deg = saturn_behind;
            event.ahead_gap_deg = mars_ahead;
        }
        result.push_back(event);
    }
    return result;
}

std::expected<std::vector<Besiegement>, std::string>
benefic_besiegements(const Chart& chart,
                     const BesiegementOptions& options) {
    if (!valid_orb(options.orb_deg) ||
        options.orb_deg >= 180.0) {
        return std::unexpected(
            "benefic besiegements: orb must be finite, "
            "non-negative and less than 180");
    }
    const auto longitudes_result =
        classical_planet_longitudes(
            chart, "benefic besiegements");
    if (!longitudes_result) {
        return std::unexpected(
            longitudes_result.error());
    }
    const auto& longitudes = *longitudes_result;
    const double venus_longitude =
        longitudes[static_cast<std::size_t>(
            Body::Venus)];
    const double jupiter_longitude =
        longitudes[static_cast<std::size_t>(
            Body::Jupiter)];
    std::vector<Besiegement> result;
    for (std::size_t target_index = 0;
         target_index < longitudes.size();
         ++target_index) {
        const Body target =
            kClassicalBodyOrder[target_index];
        if (target == Body::Venus ||
            target == Body::Jupiter) {
            continue;
        }
        const double target_longitude =
            longitudes[target_index];
        const double venus_behind =
            normalize_degrees(
                target_longitude - venus_longitude);
        const double venus_ahead =
            normalize_degrees(
                venus_longitude - target_longitude);
        const double jupiter_behind =
            normalize_degrees(
                target_longitude - jupiter_longitude);
        const double jupiter_ahead =
            normalize_degrees(
                jupiter_longitude - target_longitude);
        const bool venus_first =
            venus_behind > 0.0 &&
            jupiter_ahead > 0.0 &&
            venus_behind <= options.orb_deg &&
            jupiter_ahead <= options.orb_deg;
        const bool jupiter_first =
            jupiter_behind > 0.0 &&
            venus_ahead > 0.0 &&
            jupiter_behind <= options.orb_deg &&
            venus_ahead <= options.orb_deg;
        if (venus_first == jupiter_first) {
            continue;
        }
        Besiegement event;
        event.target = target;
        if (venus_first) {
            event.behind = Body::Venus;
            event.ahead = Body::Jupiter;
            event.behind_gap_deg = venus_behind;
            event.ahead_gap_deg = jupiter_ahead;
        } else {
            event.behind = Body::Jupiter;
            event.ahead = Body::Venus;
            event.behind_gap_deg = jupiter_behind;
            event.ahead_gap_deg = venus_ahead;
        }
        result.push_back(event);
    }
    return result;
}

std::expected<std::vector<AlBiruniBesiegement>, std::string>
al_biruni_besiegements(
    const Chart& chart,
    const AlBiruniBesiegementOptions& options) {
    if (options.pair != AlBiruniBesiegementPair::Malefics &&
        options.pair != AlBiruniBesiegementPair::Benefics) {
        return std::unexpected(
            "al-Biruni besiegements: pair is invalid");
    }
    const auto longitudes_result =
        classical_planet_longitudes(
            chart, "al-Biruni besiegements");
    if (!longitudes_result) {
        return std::unexpected(longitudes_result.error());
    }
    const auto& longitudes = *longitudes_result;
    const Body first_body =
        options.pair == AlBiruniBesiegementPair::Malefics
            ? Body::Mars
            : Body::Venus;
    const Body second_body =
        options.pair == AlBiruniBesiegementPair::Malefics
            ? Body::Saturn
            : Body::Jupiter;
    const double first_longitude =
        longitudes[static_cast<std::size_t>(first_body)];
    const double second_longitude =
        longitudes[static_cast<std::size_t>(second_body)];
    const auto sign_of = [](double longitude) {
        const double normalized =
            normalize_degrees(longitude);
        return static_cast<std::size_t>(
                   std::floor(normalized / 30.0)) %
               12;
    };
    const std::size_t first_sign =
        sign_of(first_longitude);
    const std::size_t second_sign =
        sign_of(second_longitude);
    std::vector<AlBiruniBesiegement> result;
    for (std::size_t target_index = 0;
         target_index < longitudes.size();
         ++target_index) {
        const Body target =
            kClassicalBodyOrder[target_index];
        if (target == first_body ||
            target == second_body) {
            continue;
        }
        const double target_longitude =
            longitudes[target_index];
        const std::size_t target_sign =
            sign_of(target_longitude);
        const std::size_t behind_sign =
            (target_sign + 11) % 12;
        const std::size_t ahead_sign =
            (target_sign + 1) % 12;
        AlBiruniBesiegement event;
        event.target = target;
        bool found = false;
        if (first_sign == target_sign &&
            second_sign == target_sign) {
            const bool first_before =
                first_longitude < target_longitude;
            const bool second_before =
                second_longitude < target_longitude;
            if (first_before != second_before) {
                const Body behind =
                    first_before ? first_body
                                 : second_body;
                const Body ahead =
                    first_before ? second_body
                                 : first_body;
                const double behind_longitude =
                    first_before ? first_longitude
                                 : second_longitude;
                const double ahead_longitude =
                    first_before ? second_longitude
                                 : first_longitude;
                event.kind =
                    AlBiruniBesiegementKind::SameSign;
                event.behind = behind;
                event.ahead = ahead;
                event.behind_gap_deg =
                    normalize_degrees(
                        target_longitude -
                        behind_longitude);
                event.ahead_gap_deg =
                    normalize_degrees(
                        ahead_longitude -
                        target_longitude);
                found = true;
            }
        } else if (
            (first_sign == behind_sign &&
             second_sign == ahead_sign) ||
            (second_sign == behind_sign &&
             first_sign == ahead_sign)) {
            const bool first_behind =
                first_sign == behind_sign;
            const Body behind =
                first_behind ? first_body
                             : second_body;
            const Body ahead =
                first_behind ? second_body
                             : first_body;
            const double behind_longitude =
                first_behind ? first_longitude
                             : second_longitude;
            const double ahead_longitude =
                first_behind ? second_longitude
                             : first_longitude;
            event.kind =
                AlBiruniBesiegementKind::NeighbouringSigns;
            event.behind = behind;
            event.ahead = ahead;
            event.behind_gap_deg =
                normalize_degrees(
                    target_longitude -
                    behind_longitude);
            event.ahead_gap_deg =
                normalize_degrees(
                    ahead_longitude -
                    target_longitude);
            found = true;
        }
        if (found) {
            result.push_back(event);
        }
    }
    return result;
}

std::expected<std::vector<RayBesiegement>, std::string>
ray_besiegements(
    const Chart& chart,
    const RayBesiegementOptions& options) {
    if (!valid_orb(options.conjunction_deg) ||
        !valid_orb(options.square_deg) ||
        !valid_orb(options.opposition_deg)) {
        return std::unexpected(
            "ray besiegements: orbs must be finite and "
            "non-negative");
    }
    const auto states_result =
        classical_planet_states(chart,
                                "ray besiegements");
    if (!states_result) {
        return std::unexpected(states_result.error());
    }
    const auto& states = *states_result;
    struct Relation {
        AspectMatch match{};
        AspectApplication application =
            AspectApplication::Neither;
    };
    const auto relation =
        [&](std::size_t target_index,
            Body malefic) -> std::optional<Relation> {
        const auto& target = states[target_index];
        const auto& other =
            states[static_cast<std::size_t>(malefic)];
        const auto match = match_hard_aspect(
            target.longitude_deg, other.longitude_deg,
            options);
        if (!match) {
            return std::nullopt;
        }
        const AspectApplication application =
            aspect_core::aspect_application(
                target.longitude_deg,
                target.speed_deg_per_day,
                other.longitude_deg,
                other.speed_deg_per_day, *match);
        if (application == AspectApplication::Neither) {
            return std::nullopt;
        }
        return Relation{*match, application};
    };

    std::vector<RayBesiegement> result;
    for (std::size_t target_index = 0;
         target_index < states.size();
         ++target_index) {
        const Body target =
            kClassicalBodyOrder[target_index];
        if (target == Body::Mars ||
            target == Body::Saturn) {
            continue;
        }
        const auto mars =
            relation(target_index, Body::Mars);
        const auto saturn =
            relation(target_index, Body::Saturn);
        if (!mars || !saturn) {
            continue;
        }
        const bool separates_from_mars =
            mars->application ==
                AspectApplication::Separating &&
            saturn->application ==
                AspectApplication::Applying;
        const bool separates_from_saturn =
            saturn->application ==
                AspectApplication::Separating &&
            mars->application ==
                AspectApplication::Applying;
        if (!separates_from_mars &&
            !separates_from_saturn) {
            continue;
        }
        RayBesiegement event;
        event.target = target;
        if (separates_from_mars) {
            event.separating_from = Body::Mars;
            event.applying_to = Body::Saturn;
            event.separating_aspect = mars->match.kind;
            event.applying_aspect = saturn->match.kind;
            event.separating_orb_deg =
                mars->match.orb_deg;
            event.applying_orb_deg =
                saturn->match.orb_deg;
        } else {
            event.separating_from = Body::Saturn;
            event.applying_to = Body::Mars;
            event.separating_aspect = saturn->match.kind;
            event.applying_aspect = mars->match.kind;
            event.separating_orb_deg =
                saturn->match.orb_deg;
            event.applying_orb_deg =
                mars->match.orb_deg;
        }
        result.push_back(event);
    }
    return result;
}

std::expected<std::vector<AlBiruniRayBesiegement>, std::string>
al_biruni_ray_besiegements(
    const Chart& chart,
    const AlBiruniRayBesiegementOptions& options) {
    if (options.pair != AlBiruniBesiegementPair::Malefics &&
        options.pair != AlBiruniBesiegementPair::Benefics) {
        return std::unexpected(
            "al-Biruni ray besiegements: pair is invalid");
    }
    if (!valid_orb(options.sextile_deg) ||
        options.sextile_deg >= 60.0) {
        return std::unexpected(
            "al-Biruni ray besiegements: sextile orb must be "
            "finite, non-negative and less than 60");
    }
    if (!valid_orb(options.square_deg) ||
        options.square_deg >= 90.0) {
        return std::unexpected(
            "al-Biruni ray besiegements: square orb must be "
            "finite, non-negative and less than 90");
    }
    const auto longitudes_result =
        classical_planet_longitudes(
            chart, "al-Biruni ray besiegements");
    if (!longitudes_result) {
        return std::unexpected(longitudes_result.error());
    }
    const auto& longitudes = *longitudes_result;
    const Body first_body =
        options.pair == AlBiruniBesiegementPair::Malefics
            ? Body::Mars
            : Body::Venus;
    const Body second_body =
        options.pair == AlBiruniBesiegementPair::Malefics
            ? Body::Saturn
            : Body::Jupiter;
    const double first_longitude =
        longitudes[static_cast<std::size_t>(first_body)];
    const double second_longitude =
        longitudes[static_cast<std::size_t>(second_body)];
    struct RayFit {
        Body ahead = Body::Mars;
        Body behind = Body::Saturn;
        AspectKind aspect = AspectKind::Sextile;
        double ahead_gap_deg = 0.0;
        double behind_gap_deg = 0.0;
        double ahead_orb_deg = 0.0;
        double behind_orb_deg = 0.0;
        double total_orb_deg = 0.0;
    };
    const auto fit_for = [&](double target_longitude,
                             AspectKind aspect,
                             double exact_angle,
                             double orb_limit)
        -> std::optional<RayFit> {
        const double first_ahead_gap =
            normalize_degrees(
                first_longitude - target_longitude);
        const double second_ahead_gap =
            normalize_degrees(
                second_longitude - target_longitude);
        const double first_behind_gap =
            normalize_degrees(
                target_longitude - first_longitude);
        const double second_behind_gap =
            normalize_degrees(
                target_longitude - second_longitude);
        const bool first_ahead =
            std::abs(first_ahead_gap - exact_angle) <=
            orb_limit;
        const bool first_behind =
            std::abs(first_behind_gap - exact_angle) <=
            orb_limit;
        const bool second_ahead =
            std::abs(second_ahead_gap - exact_angle) <=
            orb_limit;
        const bool second_behind =
            std::abs(second_behind_gap - exact_angle) <=
            orb_limit;
        const auto make_fit =
            [&](Body ahead, Body behind,
                double ahead_gap,
                double behind_gap) {
                RayFit fit;
                fit.ahead = ahead;
                fit.behind = behind;
                fit.aspect = aspect;
                fit.ahead_gap_deg = ahead_gap;
                fit.behind_gap_deg = behind_gap;
                fit.ahead_orb_deg =
                    std::abs(ahead_gap - exact_angle);
                fit.behind_orb_deg =
                    std::abs(behind_gap - exact_angle);
                fit.total_orb_deg = fit.ahead_orb_deg +
                                    fit.behind_orb_deg;
                return fit;
            };
        if (first_ahead && second_behind) {
            return make_fit(first_body, second_body,
                            first_ahead_gap,
                            second_behind_gap);
        }
        if (second_ahead && first_behind) {
            return make_fit(second_body, first_body,
                            second_ahead_gap,
                            first_behind_gap);
        }
        return std::nullopt;
    };
    std::vector<AlBiruniRayBesiegement> result;
    for (std::size_t target_index = 0;
         target_index < longitudes.size();
         ++target_index) {
        const Body target =
            kClassicalBodyOrder[target_index];
        if (target == first_body ||
            target == second_body) {
            continue;
        }
        const double target_longitude =
            longitudes[target_index];
        const auto sextile_fit = fit_for(
            target_longitude, AspectKind::Sextile,
            60.0, options.sextile_deg);
        const auto square_fit = fit_for(
            target_longitude, AspectKind::Square,
            90.0, options.square_deg);
        std::optional<RayFit> chosen;
        if (sextile_fit &&
            (!square_fit ||
             sextile_fit->total_orb_deg <=
                 square_fit->total_orb_deg)) {
            chosen = sextile_fit;
        } else if (square_fit) {
            chosen = square_fit;
        }
        if (chosen) {
            AlBiruniRayBesiegement event;
            event.target = target;
            event.ahead = chosen->ahead;
            event.behind = chosen->behind;
            event.aspect = chosen->aspect;
            event.ahead_gap_deg =
                chosen->ahead_gap_deg;
            event.behind_gap_deg =
                chosen->behind_gap_deg;
            event.ahead_orb_deg =
                chosen->ahead_orb_deg;
            event.behind_orb_deg =
                chosen->behind_orb_deg;
            result.push_back(event);
        }
    }
    return result;
}

std::expected<std::vector<EnclosureIntervention>, std::string>
enclosure_interventions(
    const Chart& chart,
    const EnclosureInterventionOptions& options) {
    if (options.pair != AlBiruniBesiegementPair::Malefics &&
        options.pair != AlBiruniBesiegementPair::Benefics) {
        return std::unexpected(
            "enclosure interventions: pair is invalid");
    }
    if (!valid_orb(options.orb_deg) ||
        options.orb_deg >= 90.0) {
        return std::unexpected(
            "enclosure interventions: orb must be finite, "
            "non-negative and less than 90");
    }
    const auto longitudes_result =
        classical_planet_longitudes(
            chart, "enclosure interventions");
    if (!longitudes_result) {
        return std::unexpected(longitudes_result.error());
    }
    const auto& longitudes = *longitudes_result;
    const Body first_body =
        options.pair == AlBiruniBesiegementPair::Malefics
            ? Body::Mars
            : Body::Venus;
    const Body second_body =
        options.pair == AlBiruniBesiegementPair::Malefics
            ? Body::Saturn
            : Body::Jupiter;
    struct Ray {
        AspectKind kind;
        double exact_angle;
    };
    constexpr std::array<Ray, 5> kRays = {{
        {AspectKind::Conjunction, 0.0},
        {AspectKind::Sextile, 60.0},
        {AspectKind::Square, 90.0},
        {AspectKind::Trine, 120.0},
        {AspectKind::Opposition, 180.0},
    }};
    std::vector<EnclosureIntervention> result;
    for (std::size_t target_index = 0;
         target_index < longitudes.size();
         ++target_index) {
        const Body target =
            kClassicalBodyOrder[target_index];
        if (target == first_body ||
            target == second_body) {
            continue;
        }
        const double target_longitude =
            longitudes[target_index];
        for (std::size_t intervenor_index = 0;
             intervenor_index < longitudes.size();
             ++intervenor_index) {
            const Body intervenor =
                kClassicalBodyOrder[intervenor_index];
            if (intervenor == target ||
                intervenor == first_body ||
                intervenor == second_body) {
                continue;
            }
            const double intervenor_longitude =
                longitudes[intervenor_index];
            const double directed =
                std::remainder(
                    target_longitude -
                        intervenor_longitude,
                    360.0);
            const double separation =
                std::abs(directed);
            bool found = false;
            EnclosureIntervention event;
            event.target = target;
            event.intervenor = intervenor;
            double best_error = 0.0;
            for (const Ray& ray : kRays) {
                const double error =
                    std::abs(separation -
                             ray.exact_angle);
                if (error > options.orb_deg) {
                    continue;
                }
                if (found && error >= best_error) {
                    continue;
                }
                const double point =
                    normalize_degrees(
                        directed >= 0.0
                            ? intervenor_longitude +
                                  ray.exact_angle
                            : intervenor_longitude -
                                  ray.exact_angle);
                event.aspect = ray.kind;
                event.point_longitude_deg = point;
                event.offset_from_target_deg =
                    std::remainder(
                        point - target_longitude,
                        360.0);
                event.orb_deg = error;
                best_error = error;
                found = true;
            }
            if (found) {
                result.push_back(event);
            }
        }
    }
    return result;
}

std::expected<std::vector<Containment>, std::string>
containments(const Chart& chart) {
    const auto longitudes_result =
        classical_planet_longitudes(chart, "containments");
    if (!longitudes_result) {
        return std::unexpected(longitudes_result.error());
    }
    const auto& longitudes = *longitudes_result;
    const auto sign_index_of = [](double longitude) {
        const double normalized =
            normalize_degrees(longitude);
        return static_cast<std::size_t>(
                   std::floor(normalized / 30.0)) %
               12;
    };
    const auto aspect_for_offset =
        [](std::size_t offset)
        -> std::optional<AspectKind> {
        switch (offset) {
            case 2:
            case 10:
                return AspectKind::Sextile;
            case 3:
            case 9:
                return AspectKind::Square;
            case 4:
            case 8:
                return AspectKind::Trine;
            case 6:
                return AspectKind::Opposition;
            default:
                return std::nullopt;
        }
    };
    std::vector<Containment> result;
    for (std::size_t target_index = 0;
         target_index < kClassicalBodyOrder.size();
         ++target_index) {
        const Body target =
            kClassicalBodyOrder[target_index];
        const double target_longitude =
            longitudes[static_cast<std::size_t>(
                target)];
        const std::size_t target_sign =
            sign_index_of(target_longitude);
        const std::size_t behind_sign =
            (target_sign + 11) % 12;
        const std::size_t ahead_sign =
            (target_sign + 1) % 12;
        for (std::size_t encloser_index = 0;
             encloser_index <
                 kClassicalBodyOrder.size();
             ++encloser_index) {
            if (encloser_index == target_index) {
                continue;
            }
            const Body encloser =
                kClassicalBodyOrder[encloser_index];
            const double encloser_longitude =
                longitudes[static_cast<std::size_t>(
                    encloser)];
            const std::size_t encloser_sign =
                sign_index_of(encloser_longitude);
            const auto behind_aspect =
                aspect_for_offset(
                    (behind_sign + 12 -
                     encloser_sign) %
                    12);
            const auto ahead_aspect =
                aspect_for_offset(
                    (ahead_sign + 12 -
                     encloser_sign) %
                    12);
            if (!behind_aspect || !ahead_aspect) {
                continue;
            }
            Containment event;
            event.target = target;
            event.encloser = encloser;
            event.target_sign =
                static_cast<ZodiacSign>(target_sign);
            event.behind_sign =
                static_cast<ZodiacSign>(behind_sign);
            event.ahead_sign =
                static_cast<ZodiacSign>(ahead_sign);
            event.behind_aspect = *behind_aspect;
            event.ahead_aspect = *ahead_aspect;
            result.push_back(event);
        }
    }
    return result;
}

std::expected<std::vector<Besiegement>, std::string>
unmitigated_besiegements(
    const Chart& chart,
    const UnmitigatedBesiegementOptions& options) {
    if (options.pair != AlBiruniBesiegementPair::Malefics &&
        options.pair != AlBiruniBesiegementPair::Benefics) {
        return std::unexpected(
            "unmitigated besiegements: pair is invalid");
    }
    const BesiegementOptions body_options{
        options.body_orb_deg};
    const auto besieged =
        options.pair == AlBiruniBesiegementPair::Malefics
            ? besiegements(chart, body_options)
            : benefic_besiegements(chart,
                                   body_options);
    if (!besieged) {
        return std::unexpected(besieged.error());
    }
    const EnclosureInterventionOptions
        intervention_options{
            options.pair,
            options.intervention_orb_deg};
    const auto interventions =
        enclosure_interventions(chart,
                                intervention_options);
    if (!interventions) {
        return std::unexpected(interventions.error());
    }
    std::vector<Besiegement> result;
    for (const auto& event : *besieged) {
        bool mitigated = false;
        for (const auto& intervention :
             *interventions) {
            if (intervention.target ==
                event.target) {
                mitigated = true;
                break;
            }
        }
        if (!mitigated) {
            result.push_back(event);
        }
    }
    return result;
}

std::string_view
antiscion_kind_name(AntiscionKind kind) noexcept {
    const std::size_t index = static_cast<std::size_t>(kind);
    return index < kAntiscionKindNames.size()
               ? kAntiscionKindNames[index]
               : std::string_view{};
}

std::string_view declination_aspect_kind_name(
    DeclinationAspectKind kind) noexcept {
    const std::size_t index = static_cast<std::size_t>(kind);
    return index < kDeclinationAspectKindNames.size()
               ? kDeclinationAspectKindNames[index]
               : std::string_view{};
}

std::expected<ZodiacPosition, std::string>
zodiac_position(double longitude_deg) {
    if (!std::isfinite(longitude_deg)) {
        return std::unexpected("longitude must be finite");
    }
    const double normalized = normalize_degrees(longitude_deg);
    const std::size_t index =
        static_cast<std::size_t>(std::floor(normalized / 30.0));
    return ZodiacPosition{
        static_cast<ZodiacSign>(index),
        normalized - 30.0 * static_cast<double>(index),
    };
}

std::expected<Angles, std::string>
angles(double local_apparent_sidereal_time_deg, double true_obliquity_deg,
       double latitude_deg) {
    if (!valid_last(local_apparent_sidereal_time_deg)) {
        return std::unexpected(
            "local apparent sidereal time must be finite");
    }
    if (!valid_obliquity(true_obliquity_deg)) {
        return std::unexpected(
            "true obliquity must be in (0, 90) degrees");
    }
    if (!valid_latitude(latitude_deg)) {
        return std::unexpected(
            "latitude must be in (-90, 90) degrees");
    }
    const RadianAngles radians =
        angle_radians(local_apparent_sidereal_time_deg,
                      true_obliquity_deg, latitude_deg);
    return Angles{
        normalize_degrees(radians.ascendant * 180.0 / kPi),
        normalize_degrees(radians.midheaven * 180.0 / kPi),
    };
}

std::expected<HouseCusps, std::string>
house_cusps(HouseSystem system, double local_apparent_sidereal_time_deg,
            double true_obliquity_deg, double latitude_deg) {
    if (!valid_last(local_apparent_sidereal_time_deg)) {
        return std::unexpected(
            "local apparent sidereal time must be finite");
    }
    if (!valid_obliquity(true_obliquity_deg)) {
        return std::unexpected(
            "true obliquity must be in (0, 90) degrees");
    }
    if (!valid_latitude(latitude_deg)) {
        return std::unexpected(
            "latitude must be in (-90, 90) degrees");
    }

    HouseCusps result;
    switch (system) {
        case HouseSystem::WholeSign: {
            const RadianAngles radians =
                angle_radians(local_apparent_sidereal_time_deg,
                              true_obliquity_deg, latitude_deg);
            const double ascendant =
                normalize_degrees(radians.ascendant * 180.0 / kPi);
            const double sign_start = std::floor(ascendant / 30.0) * 30.0;
            for (std::size_t house = 0; house < kHouseCount; ++house) {
                result.cusp_longitudes_deg[house] =
                    normalize_degrees(sign_start +
                                      30.0 * static_cast<double>(house));
            }
            return result;
        }
        case HouseSystem::Vehlow: {
            const DegreeAngles angles_deg =
                degree_angles(
                    local_apparent_sidereal_time_deg,
                    true_obliquity_deg, latitude_deg);
            const double start =
                normalize_degrees(
                    angles_deg.ascendant - 15.0);
            for (std::size_t house = 0;
                 house < kHouseCount; ++house) {
                result.cusp_longitudes_deg[house] =
                    normalize_degrees(
                        start +
                        30.0 *
                            static_cast<double>(
                                house));
            }
            return result;
        }
        case HouseSystem::Meridian: {
            const double ramc_deg =
                normalize_degrees(
                    local_apparent_sidereal_time_deg);
            const double obliquity =
                true_obliquity_deg * kPi / 180.0;
            for (std::size_t house = 0;
                 house < kHouseCount; ++house) {
                const double ra_deg =
                    normalize_degrees(
                        ramc_deg + 90.0 +
                        30.0 *
                            static_cast<double>(
                                house));
                const double ra =
                    ra_deg * kPi / 180.0;
                const double longitude_rad =
                    std::atan2(
                        std::sin(ra),
                        std::cos(ra) *
                            std::cos(obliquity));
                result.cusp_longitudes_deg[house] =
                    normalize_degrees(
                        longitude_rad * 180.0 /
                        kPi);
            }
            return result;
        }
        case HouseSystem::PullenSD: {
            const DegreeAngles angles_deg =
                degree_angles(
                    local_apparent_sidereal_time_deg,
                    true_obliquity_deg, latitude_deg);
            return pullen_house_cusps(angles_deg, false);
        }
        case HouseSystem::PullenSR: {
            const DegreeAngles angles_deg =
                degree_angles(
                    local_apparent_sidereal_time_deg,
                    true_obliquity_deg, latitude_deg);
            return pullen_house_cusps(angles_deg, true);
        }
        case HouseSystem::Porphyry: {
            return porphyry_house_cusps(
                degree_angles(local_apparent_sidereal_time_deg,
                              true_obliquity_deg, latitude_deg));
        }
        case HouseSystem::Sripati: {
            const DegreeAngles angles_deg =
                degree_angles(
                    local_apparent_sidereal_time_deg,
                    true_obliquity_deg, latitude_deg);
            const double ascendant = angles_deg.ascendant;
            const double midheaven = angles_deg.midheaven;
            const double imum_coeli =
                normalize_degrees(midheaven + 180.0);
            const double descendant =
                normalize_degrees(ascendant + 180.0);
            const double quadrant_one =
                normalize_degrees(imum_coeli - ascendant);
            const double quadrant_two =
                normalize_degrees(descendant - imum_coeli);
            if (std::abs(quadrant_one + quadrant_two - 180.0) >
                1e-9) {
                return std::unexpected(
                    "Sripati house cusps require ordered "
                    "ecliptic quadrants");
            }
            const HouseCusps porphyry =
                porphyry_house_cusps(angles_deg);
            for (std::size_t house = 0;
                 house < kHouseCount; ++house) {
                const std::size_t previous =
                    (house + kHouseCount - 1) %
                    kHouseCount;
                const double from =
                    porphyry.cusp_longitudes_deg[previous];
                const double to =
                    porphyry.cusp_longitudes_deg[house];
                result.cusp_longitudes_deg[house] =
                    normalize_degrees(
                        from +
                        normalize_degrees(to - from) * 0.5);
            }
            return result;
        }
        case HouseSystem::Krusinski: {
            const DegreeAngles angles_deg =
                degree_angles(
                    local_apparent_sidereal_time_deg,
                    true_obliquity_deg, latitude_deg);
            const double ascendant = angles_deg.ascendant;
            const double midheaven = angles_deg.midheaven;
            const double imum_coeli =
                normalize_degrees(midheaven + 180.0);
            const double descendant =
                normalize_degrees(ascendant + 180.0);
            const double quadrant_one =
                normalize_degrees(imum_coeli - ascendant);
            const double quadrant_two =
                normalize_degrees(descendant - imum_coeli);
            if (std::abs(quadrant_one + quadrant_two - 180.0) >
                1e-9) {
                return std::unexpected(
                    "Krusinski house cusps require ordered "
                    "ecliptic quadrants");
            }
            const double asc_rad =
                ascendant * kPi / 180.0;
            const double eps =
                true_obliquity_deg * kPi / 180.0;
            const double lat_rad =
                latitude_deg * kPi / 180.0;
            const double last_rad =
                local_apparent_sidereal_time_deg *
                kPi / 180.0;
            const std::array<double, 3> asc_vec = {
                std::cos(asc_rad),
                std::sin(asc_rad) * std::cos(eps),
                std::sin(asc_rad) * std::sin(eps),
            };
            const std::array<double, 3> zenith = {
                std::cos(lat_rad) * std::cos(last_rad),
                std::cos(lat_rad) * std::sin(last_rad),
                std::sin(lat_rad),
            };
            const double projection =
                asc_vec[0] * zenith[0] +
                asc_vec[1] * zenith[1] +
                asc_vec[2] * zenith[2];
            std::array<double, 3> up = {
                zenith[0] - projection * asc_vec[0],
                zenith[1] - projection * asc_vec[1],
                zenith[2] - projection * asc_vec[2],
            };
            const double up_length =
                std::sqrt(up[0] * up[0] + up[1] * up[1] +
                          up[2] * up[2]);
            if (!(up_length > 1e-12)) {
                return std::unexpected(
                    "Krusinski house cusps require distinct "
                    "ascendant and zenith directions");
            }
            up[0] /= up_length;
            up[1] /= up_length;
            up[2] /= up_length;
            const auto cusp_at =
                [&](double arc_deg)
                -> std::expected<double, std::string> {
                const double arc = arc_deg * kPi / 180.0;
                const double x =
                    std::cos(arc) * asc_vec[0] +
                    std::sin(arc) * up[0];
                const double y =
                    std::cos(arc) * asc_vec[1] +
                    std::sin(arc) * up[1];
                if (std::abs(x) + std::abs(y) <= 1e-15) {
                    return std::unexpected(
                        "Krusinski house cusps cannot project a "
                        "polar division point onto the ecliptic");
                }
                return normalize_degrees(
                    std::atan2(y, x * std::cos(eps)) *
                    180.0 / kPi);
            };
            const auto cusp_twelve = cusp_at(30.0);
            const auto cusp_eleven = cusp_at(60.0);
            const auto cusp_two = cusp_at(-30.0);
            const auto cusp_three = cusp_at(-60.0);
            if (!cusp_twelve) {
                return std::unexpected(cusp_twelve.error());
            }
            if (!cusp_eleven) {
                return std::unexpected(cusp_eleven.error());
            }
            if (!cusp_two) {
                return std::unexpected(cusp_two.error());
            }
            if (!cusp_three) {
                return std::unexpected(cusp_three.error());
            }
            result.cusp_longitudes_deg[0] = ascendant;
            result.cusp_longitudes_deg[1] = *cusp_two;
            result.cusp_longitudes_deg[2] = *cusp_three;
            result.cusp_longitudes_deg[3] = imum_coeli;
            result.cusp_longitudes_deg[4] =
                normalize_degrees(*cusp_eleven + 180.0);
            result.cusp_longitudes_deg[5] =
                normalize_degrees(*cusp_twelve + 180.0);
            result.cusp_longitudes_deg[6] = descendant;
            result.cusp_longitudes_deg[7] =
                normalize_degrees(*cusp_two + 180.0);
            result.cusp_longitudes_deg[8] =
                normalize_degrees(*cusp_three + 180.0);
            result.cusp_longitudes_deg[9] = midheaven;
            result.cusp_longitudes_deg[10] = *cusp_eleven;
            result.cusp_longitudes_deg[11] = *cusp_twelve;
            return result;
        }
        case HouseSystem::SavardA: {
            const DegreeAngles angles_deg =
                degree_angles(
                    local_apparent_sidereal_time_deg,
                    true_obliquity_deg, latitude_deg);
            const DegreeAngles raw_angles =
                raw_degree_angles(
                    local_apparent_sidereal_time_deg,
                    true_obliquity_deg, latitude_deg);
            const bool polar_axis_flip =
                std::fabs(latitude_deg) >=
                    90.0 - true_obliquity_deg &&
                normalize_degrees(
                    raw_angles.ascendant -
                    raw_angles.midheaven) >= 180.0;
            const double ascendant = angles_deg.ascendant;
            const double midheaven = angles_deg.midheaven;
            const double imum_coeli =
                normalize_degrees(midheaven + 180.0);
            const double descendant =
                normalize_degrees(ascendant + 180.0);
            const double quadrant_one =
                normalize_degrees(imum_coeli - ascendant);
            const double quadrant_two =
                normalize_degrees(descendant - imum_coeli);
            if (std::abs(quadrant_one + quadrant_two - 180.0) >
                1e-9) {
                return std::unexpected(
                    "Savard-A house cusps require ordered "
                    "ecliptic quadrants");
            }
            const double last_rad =
                local_apparent_sidereal_time_deg * kPi / 180.0;
            const double eps = true_obliquity_deg * kPi / 180.0;
            const double lat_rad = latitude_deg * kPi / 180.0;
            const std::array<double, 3> east = {
                -std::sin(last_rad),
                std::cos(last_rad),
                0.0,
            };
            const std::array<double, 3> zenith = {
                std::cos(lat_rad) * std::cos(last_rad),
                std::cos(lat_rad) * std::sin(last_rad),
                std::sin(lat_rad),
            };
            const std::array<double, 3> north = {
                zenith[1] * east[2] - zenith[2] * east[1],
                zenith[2] * east[0] - zenith[0] * east[2],
                zenith[0] * east[1] - zenith[1] * east[0],
            };
            const auto position_circle_cusp =
                [&](const std::array<double, 3>& anchor,
                    double branch_sign)
                -> std::expected<double, std::string> {
                const std::array<double, 3> normal = {
                    north[1] * anchor[2] -
                        north[2] * anchor[1],
                    north[2] * anchor[0] -
                        north[0] * anchor[2],
                    north[0] * anchor[1] -
                        north[1] * anchor[0],
                };
                const double p = normal[0];
                const double q =
                    normal[1] * std::cos(eps) +
                    normal[2] * std::sin(eps);
                if (std::abs(p) + std::abs(q) <= 1e-15) {
                    return std::unexpected(
                        "Savard-A house cusps cannot project a "
                        "position circle coincident with the "
                        "ecliptic");
                }
                double longitude = std::atan2(-p, q);
                const double x = std::cos(longitude);
                const double y =
                    std::sin(longitude) * std::cos(eps);
                const double z =
                    std::sin(longitude) * std::sin(eps);
                const double dot =
                    x * anchor[0] + y * anchor[1] +
                    z * anchor[2];
                if (branch_sign > 0.0 ? dot < 0.0
                                      : dot > 0.0) {
                    longitude += kPi;
                }
                return normalize_degrees(
                    longitude * 180.0 / kPi);
            };
            const double sin_lat = std::sin(lat_rad);
            for (const int third : {2, 1}) {
                const double s =
                    std::abs(sin_lat) <= 1e-12
                        ? static_cast<double>(third) / 3.0
                        : std::sin(
                              static_cast<double>(third) *
                              lat_rad / 3.0) /
                              sin_lat;
                const double t =
                    std::asin(std::clamp(s, -1.0, 1.0));
                const double ct = std::cos(t);
                const double st = std::sin(t);
                for (const int side : {1, -1}) {
                    const double side_value =
                        static_cast<double>(side);
                    const std::array<double, 3> anchor = {
                        side_value * ct * east[0] +
                            st * zenith[0],
                        side_value * ct * east[1] +
                            st * zenith[1],
                        side_value * ct * east[2] +
                            st * zenith[2],
                    };
                    const auto cusp =
                        position_circle_cusp(
                            anchor, side_value);
                    if (!cusp) {
                        return std::unexpected(cusp.error());
                    }
                    const int house =
                        side > 0
                            ? (third == 2 ? 11 : 12)
                            : (third == 2 ? 3 : 2);
                    result.cusp_longitudes_deg
                        [static_cast<std::size_t>(house - 1)] =
                        *cusp;
                }
            }
            result.cusp_longitudes_deg[0] = ascendant;
            result.cusp_longitudes_deg[3] =
                polar_axis_flip ? midheaven : imum_coeli;
            result.cusp_longitudes_deg[6] = descendant;
            result.cusp_longitudes_deg[9] =
                polar_axis_flip
                    ? normalize_degrees(midheaven + 180.0)
                    : midheaven;
            result.cusp_longitudes_deg[4] =
                normalize_degrees(
                    result.cusp_longitudes_deg[10] + 180.0);
            result.cusp_longitudes_deg[5] =
                normalize_degrees(
                    result.cusp_longitudes_deg[11] + 180.0);
            result.cusp_longitudes_deg[7] =
                normalize_degrees(
                    result.cusp_longitudes_deg[1] + 180.0);
            result.cusp_longitudes_deg[8] =
                normalize_degrees(
                    result.cusp_longitudes_deg[2] + 180.0);
            return result;
        }
        case HouseSystem::Carter: {
            const DegreeAngles angles_deg =
                degree_angles(
                    local_apparent_sidereal_time_deg,
                    true_obliquity_deg, latitude_deg);
            const double ra_ascendant =
                right_ascension_deg(
                    angles_deg.ascendant,
                    true_obliquity_deg);
            result.cusp_longitudes_deg[0] =
                angles_deg.ascendant;
            for (std::size_t house = 1;
                 house < kHouseCount; ++house) {
                const double ra_deg = normalize_degrees(
                    ra_ascendant +
                    30.0 * static_cast<double>(house));
                result.cusp_longitudes_deg[house] =
                    ecliptic_longitude_from_ra_deg(
                        ra_deg, true_obliquity_deg);
            }
            return result;
        }
        case HouseSystem::NaturalGradient: {
            for (std::size_t house = 0;
                 house < kHouseCount; ++house) {
                result.cusp_longitudes_deg[house] =
                    normalize_degrees(
                        30.0 *
                        static_cast<double>(house));
            }
            return result;
        }
        case HouseSystem::Horizontal: {
            const DegreeAngles angles_deg =
                degree_angles(
                    local_apparent_sidereal_time_deg,
                    true_obliquity_deg, latitude_deg);
            const double last_rad =
                local_apparent_sidereal_time_deg * kPi / 180.0;
            const double eps =
                true_obliquity_deg * kPi / 180.0;
            const double lat_rad =
                latitude_deg * kPi / 180.0;
            const std::array<double, 3> east = {
                -std::sin(last_rad),
                std::cos(last_rad),
                0.0,
            };
            const std::array<double, 3> zenith = {
                std::cos(lat_rad) * std::cos(last_rad),
                std::cos(lat_rad) * std::sin(last_rad),
                std::sin(lat_rad),
            };
            const std::array<double, 3> north = {
                zenith[1] * east[2] - zenith[2] * east[1],
                zenith[2] * east[0] - zenith[0] * east[2],
                zenith[0] * east[1] - zenith[1] * east[0],
            };
            const std::array<double, 3> ecliptic_pole = {
                0.0,
                -std::sin(eps),
                std::cos(eps),
            };
            const double direction =
                latitude_deg >= 0.0 ? -1.0 : 1.0;
            for (std::size_t house = 0; house < 6; ++house) {
                if (house == 3) {
                    result.cusp_longitudes_deg[3] =
                        normalize_degrees(
                            angles_deg.midheaven + 180.0);
                    continue;
                }
                const double azimuth_deg =
                    normalize_degrees(
                        90.0 + direction * 30.0 *
                                   static_cast<double>(house));
                const double azimuth =
                    azimuth_deg * kPi / 180.0;
                const std::array<double, 3> anchor = {
                    std::cos(azimuth) * north[0] +
                        std::sin(azimuth) * east[0],
                    std::cos(azimuth) * north[1] +
                        std::sin(azimuth) * east[1],
                    std::cos(azimuth) * north[2] +
                        std::sin(azimuth) * east[2],
                };
                const std::array<double, 3> normal = {
                    zenith[1] * anchor[2] -
                        zenith[2] * anchor[1],
                    zenith[2] * anchor[0] -
                        zenith[0] * anchor[2],
                    zenith[0] * anchor[1] -
                        zenith[1] * anchor[0],
                };
                const std::array<double, 3> raw = {
                    normal[1] * ecliptic_pole[2] -
                        normal[2] * ecliptic_pole[1],
                    normal[2] * ecliptic_pole[0] -
                        normal[0] * ecliptic_pole[2],
                    normal[0] * ecliptic_pole[1] -
                        normal[1] * ecliptic_pole[0],
                };
                const double length = std::sqrt(
                    raw[0] * raw[0] + raw[1] * raw[1] +
                    raw[2] * raw[2]);
                if (length <= 1e-12) {
                    return std::unexpected(
                        "horizontal house cusps cannot project a "
                        "vertical circle coincident with the "
                        "ecliptic");
                }
                const double side =
                    (raw[0] * anchor[0] +
                     raw[1] * anchor[1] +
                     raw[2] * anchor[2]) /
                    length;
                if (std::abs(side) <= 1e-12) {
                    return std::unexpected(
                        "horizontal house cusps cannot choose an "
                        "azimuth through the zenith");
                }
                double longitude_deg =
                    std::atan2(
                        raw[1] * std::cos(eps) +
                            raw[2] * std::sin(eps),
                        raw[0]) *
                    180.0 / kPi;
                if (side < 0.0) {
                    longitude_deg += 180.0;
                }
                result.cusp_longitudes_deg[house] =
                    normalize_degrees(longitude_deg);
            }
            for (std::size_t house = 0; house < 6; ++house) {
                result.cusp_longitudes_deg[house + 6] =
                    normalize_degrees(
                        result.cusp_longitudes_deg[house] +
                        180.0);
            }
            return result;
        }
        case HouseSystem::SunshineTreindl:
        case HouseSystem::SunshineMakransky:
            return std::unexpected(
                "sunshine house cusps require solar declination");
        case HouseSystem::Apc: {
            const DegreeAngles raw_angles =
                raw_degree_angles(
                    local_apparent_sidereal_time_deg,
                    true_obliquity_deg, latitude_deg);
            const double last_rad =
                local_apparent_sidereal_time_deg * kPi / 180.0;
            const double eps =
                true_obliquity_deg * kPi / 180.0;
            const double lat_rad =
                latitude_deg * kPi / 180.0;
            for (std::size_t house = 1;
                 house <= kHouseCount; ++house) {
                result.cusp_longitudes_deg[house - 1] =
                    apc_sector_deg(house, lat_rad, eps,
                                   last_rad);
            }
            result.cusp_longitudes_deg[3] =
                normalize_degrees(
                    raw_angles.midheaven + 180.0);
            result.cusp_longitudes_deg[9] =
                raw_angles.midheaven;
            if (polar_house_axis_flip(
                    local_apparent_sidereal_time_deg,
                    true_obliquity_deg, latitude_deg)) {
                for (double& cusp :
                     result.cusp_longitudes_deg) {
                    cusp = normalize_degrees(cusp + 180.0);
                }
            }
            return result;
        }
        case HouseSystem::Equal: {
            const DegreeAngles angles_deg =
                degree_angles(local_apparent_sidereal_time_deg,
                              true_obliquity_deg, latitude_deg);
            for (std::size_t house = 0; house < kHouseCount; ++house) {
                result.cusp_longitudes_deg[house] = normalize_degrees(
                    angles_deg.ascendant +
                    30.0 * static_cast<double>(house));
            }
            return result;
        }
        case HouseSystem::Alcabitius: {
            const DegreeAngles angles_deg =
                degree_angles(local_apparent_sidereal_time_deg,
                              true_obliquity_deg, latitude_deg);
            const double ascendant = angles_deg.ascendant;
            const double midheaven = angles_deg.midheaven;
            const double imum_coeli =
                normalize_degrees(midheaven + 180.0);
            const double descendant =
                normalize_degrees(ascendant + 180.0);
            const double ramc_deg =
                normalize_degrees(local_apparent_sidereal_time_deg);
            const double ra_ascendant =
                right_ascension_deg(ascendant, true_obliquity_deg);
            const double ra_imum_coeli =
                normalize_degrees(ramc_deg + 180.0);
            const double arc_mc_to_asc =
                normalize_degrees(ra_ascendant - ramc_deg);
            const double arc_asc_to_ic =
                normalize_degrees(ra_imum_coeli - ra_ascendant);
            const double cusp_two = ecliptic_longitude_from_ra_deg(
                normalize_degrees(ra_ascendant +
                                  arc_asc_to_ic / 3.0),
                true_obliquity_deg);
            const double cusp_three = ecliptic_longitude_from_ra_deg(
                normalize_degrees(ra_ascendant +
                                  2.0 * arc_asc_to_ic / 3.0),
                true_obliquity_deg);
            const double cusp_eleven = ecliptic_longitude_from_ra_deg(
                normalize_degrees(ramc_deg + arc_mc_to_asc / 3.0),
                true_obliquity_deg);
            const double cusp_twelve = ecliptic_longitude_from_ra_deg(
                normalize_degrees(ramc_deg +
                                  2.0 * arc_mc_to_asc / 3.0),
                true_obliquity_deg);
            result.cusp_longitudes_deg[0] = ascendant;
            result.cusp_longitudes_deg[1] = cusp_two;
            result.cusp_longitudes_deg[2] = cusp_three;
            result.cusp_longitudes_deg[3] = imum_coeli;
            result.cusp_longitudes_deg[4] =
                normalize_degrees(cusp_eleven + 180.0);
            result.cusp_longitudes_deg[5] =
                normalize_degrees(cusp_twelve + 180.0);
            result.cusp_longitudes_deg[6] = descendant;
            result.cusp_longitudes_deg[7] =
                normalize_degrees(cusp_two + 180.0);
            result.cusp_longitudes_deg[8] =
                normalize_degrees(cusp_three + 180.0);
            result.cusp_longitudes_deg[9] = midheaven;
            result.cusp_longitudes_deg[10] = cusp_eleven;
            result.cusp_longitudes_deg[11] = cusp_twelve;
            return result;
        }
        case HouseSystem::Campanus: {
            const DegreeAngles angles_deg =
                degree_angles(local_apparent_sidereal_time_deg,
                              true_obliquity_deg, latitude_deg);
            const double ascendant = angles_deg.ascendant;
            const double midheaven = angles_deg.midheaven;
            const double imum_coeli =
                normalize_degrees(midheaven + 180.0);
            const double descendant =
                normalize_degrees(ascendant + 180.0);
            const double ramc = normalize_degrees(
                local_apparent_sidereal_time_deg) * kPi / 180.0;
            const double obliquity = true_obliquity_deg * kPi / 180.0;
            const double latitude = latitude_deg * kPi / 180.0;
            const auto cusp = [&](double height) {
                return select_cusp_root(
                    campanus_root_deg(ramc, obliquity, latitude, height),
                    ascendant, descendant);
            };
            const auto cusp_two = cusp(-30.0);
            const auto cusp_three = cusp(-60.0);
            const auto cusp_eleven = select_cusp_root(
                campanus_root_deg(ramc, obliquity, latitude, 60.0),
                descendant, ascendant);
            const auto cusp_twelve = select_cusp_root(
                campanus_root_deg(ramc, obliquity, latitude, 30.0),
                descendant, ascendant);
            if (!cusp_two || !cusp_three || !cusp_eleven ||
                !cusp_twelve) {
                return std::unexpected(
                    "Campanus house cusp is undefined at this latitude");
            }
            result.cusp_longitudes_deg[0] = ascendant;
            result.cusp_longitudes_deg[1] = *cusp_two;
            result.cusp_longitudes_deg[2] = *cusp_three;
            result.cusp_longitudes_deg[3] = imum_coeli;
            result.cusp_longitudes_deg[4] =
                normalize_degrees(*cusp_eleven + 180.0);
            result.cusp_longitudes_deg[5] =
                normalize_degrees(*cusp_twelve + 180.0);
            result.cusp_longitudes_deg[6] = descendant;
            result.cusp_longitudes_deg[7] =
                normalize_degrees(*cusp_two + 180.0);
            result.cusp_longitudes_deg[8] =
                normalize_degrees(*cusp_three + 180.0);
            result.cusp_longitudes_deg[9] = midheaven;
            result.cusp_longitudes_deg[10] = *cusp_eleven;
            result.cusp_longitudes_deg[11] = *cusp_twelve;
            if (polar_house_axis_flip(
                    local_apparent_sidereal_time_deg,
                    true_obliquity_deg, latitude_deg)) {
                flip_polar_house_axes(result);
            }
            return result;
        }
        case HouseSystem::Regiomontanus: {
            const DegreeAngles angles_deg =
                degree_angles(local_apparent_sidereal_time_deg,
                              true_obliquity_deg, latitude_deg);
            const double ascendant = angles_deg.ascendant;
            const double midheaven = angles_deg.midheaven;
            const double imum_coeli =
                normalize_degrees(midheaven + 180.0);
            const double descendant =
                normalize_degrees(ascendant + 180.0);
            const double ramc = normalize_degrees(
                local_apparent_sidereal_time_deg) * kPi / 180.0;
            const double obliquity = true_obliquity_deg * kPi / 180.0;
            const double latitude = latitude_deg * kPi / 180.0;
            const auto cusp_two = select_cusp_root(
                regiomontanus_root_deg(ramc, obliquity, latitude, 120.0),
                ascendant, descendant);
            const auto cusp_three = select_cusp_root(
                regiomontanus_root_deg(ramc, obliquity, latitude, 150.0),
                ascendant, descendant);
            const auto cusp_eleven = select_cusp_root(
                regiomontanus_root_deg(ramc, obliquity, latitude, 30.0),
                descendant, ascendant);
            const auto cusp_twelve = select_cusp_root(
                regiomontanus_root_deg(ramc, obliquity, latitude, 60.0),
                descendant, ascendant);
            if (!cusp_two || !cusp_three || !cusp_eleven ||
                !cusp_twelve) {
                return std::unexpected(
                    "Regiomontanus house cusp is undefined at this "
                    "latitude");
            }
            result.cusp_longitudes_deg[0] = ascendant;
            result.cusp_longitudes_deg[1] = *cusp_two;
            result.cusp_longitudes_deg[2] = *cusp_three;
            result.cusp_longitudes_deg[3] = imum_coeli;
            result.cusp_longitudes_deg[4] =
                normalize_degrees(*cusp_eleven + 180.0);
            result.cusp_longitudes_deg[5] =
                normalize_degrees(*cusp_twelve + 180.0);
            result.cusp_longitudes_deg[6] = descendant;
            result.cusp_longitudes_deg[7] =
                normalize_degrees(*cusp_two + 180.0);
            result.cusp_longitudes_deg[8] =
                normalize_degrees(*cusp_three + 180.0);
            result.cusp_longitudes_deg[9] = midheaven;
            result.cusp_longitudes_deg[10] = *cusp_eleven;
            result.cusp_longitudes_deg[11] = *cusp_twelve;
            if (polar_house_axis_flip(
                    local_apparent_sidereal_time_deg,
                    true_obliquity_deg, latitude_deg)) {
                flip_polar_house_axes(result);
            }
            return result;
        }
        case HouseSystem::Koch: {
            if (std::abs(latitude_deg) >=
                90.0 - true_obliquity_deg) {
                return std::unexpected(
                    "Koch house cusps are undefined at this latitude");
            }
            const DegreeAngles angles_deg =
                degree_angles(local_apparent_sidereal_time_deg,
                              true_obliquity_deg, latitude_deg);
            const double latitude_rad = latitude_deg * kPi / 180.0;
            const double obliquity_rad =
                true_obliquity_deg * kPi / 180.0;
            const double midheaven_rad =
                angles_deg.midheaven * kPi / 180.0;
            const double declination_mc = std::asin(
                std::sin(midheaven_rad) * std::sin(obliquity_rad));
            const double semi_arc_arg =
                -std::tan(latitude_rad) * std::tan(declination_mc);
            if (semi_arc_arg < -1.0 || semi_arc_arg > 1.0) {
                return std::unexpected(
                    "Koch house cusps are undefined at this latitude");
            }
            const double semi_arc_rad = std::acos(semi_arc_arg);
            const double semi_arc_deg = semi_arc_rad * 180.0 / kPi;
            const auto ascendant_at = [&](double shifted_deg) noexcept {
                return degree_angles(
                           local_apparent_sidereal_time_deg + shifted_deg,
                           true_obliquity_deg, latitude_deg)
                    .ascendant;
            };
            const double cusp_eleven =
                ascendant_at(-2.0 * semi_arc_deg / 3.0);
            const double cusp_twelve =
                ascendant_at(-semi_arc_deg / 3.0);
            const double cusp_two =
                ascendant_at(semi_arc_deg / 3.0);
            const double cusp_three =
                ascendant_at(2.0 * semi_arc_deg / 3.0);
            result.cusp_longitudes_deg[0] = angles_deg.ascendant;
            result.cusp_longitudes_deg[1] = cusp_two;
            result.cusp_longitudes_deg[2] = cusp_three;
            result.cusp_longitudes_deg[3] =
                normalize_degrees(angles_deg.midheaven + 180.0);
            result.cusp_longitudes_deg[4] =
                normalize_degrees(cusp_eleven + 180.0);
            result.cusp_longitudes_deg[5] =
                normalize_degrees(cusp_twelve + 180.0);
            result.cusp_longitudes_deg[6] =
                normalize_degrees(angles_deg.ascendant + 180.0);
            result.cusp_longitudes_deg[7] =
                normalize_degrees(cusp_two + 180.0);
            result.cusp_longitudes_deg[8] =
                normalize_degrees(cusp_three + 180.0);
            result.cusp_longitudes_deg[9] = angles_deg.midheaven;
            result.cusp_longitudes_deg[10] = cusp_eleven;
            result.cusp_longitudes_deg[11] = cusp_twelve;
            return result;
        }
        case HouseSystem::EqualMC: {
            const DegreeAngles angles_deg =
                degree_angles(local_apparent_sidereal_time_deg,
                              true_obliquity_deg, latitude_deg);
            for (std::size_t house = 0; house < kHouseCount; ++house) {
                result.cusp_longitudes_deg[house] = normalize_degrees(
                    angles_deg.midheaven +
                    30.0 * (static_cast<double>(house) - 9.0));
            }
            return result;
        }
        case HouseSystem::Morinus: {
            const double ramc_deg = normalize_degrees(
                local_apparent_sidereal_time_deg);
            for (std::size_t house = 0; house < kHouseCount; ++house) {
                const double right_ascension = normalize_degrees(
                    ramc_deg +
                    30.0 * (static_cast<double>(house) - 9.0));
                result.cusp_longitudes_deg[house] =
                    ecliptic_longitude_from_equator_ra_deg(
                        right_ascension, true_obliquity_deg);
            }
            return result;
        }
        case HouseSystem::Topocentric: {
            const DegreeAngles angles_deg =
                degree_angles(local_apparent_sidereal_time_deg,
                              true_obliquity_deg, latitude_deg);
            const double ramc_deg = normalize_degrees(
                local_apparent_sidereal_time_deg);
            const double latitude_rad = latitude_deg * kPi / 180.0;
            const double obliquity_rad =
                true_obliquity_deg * kPi / 180.0;
            const auto cusp = [&](double hour_angle_deg,
                                  double pole_factor) noexcept {
                const double pole_rad = std::atan(
                    std::tan(latitude_rad) * pole_factor);
                const double right_ascension =
                    normalize_degrees(ramc_deg + hour_angle_deg -
                                      90.0) *
                    kPi / 180.0;
                return normalize_degrees(
                    std::atan2(
                        std::cos(right_ascension),
                        -(std::sin(right_ascension) *
                              std::cos(obliquity_rad) +
                          std::tan(pole_rad) *
                              std::sin(obliquity_rad))) *
                    180.0 / kPi);
            };
            const double cusp_eleven = cusp(30.0, 1.0 / 3.0);
            const double cusp_twelve = cusp(60.0, 2.0 / 3.0);
            const double cusp_two = cusp(120.0, 2.0 / 3.0);
            const double cusp_three = cusp(150.0, 1.0 / 3.0);
            result.cusp_longitudes_deg[0] = angles_deg.ascendant;
            result.cusp_longitudes_deg[1] = cusp_two;
            result.cusp_longitudes_deg[2] = cusp_three;
            result.cusp_longitudes_deg[3] =
                normalize_degrees(angles_deg.midheaven + 180.0);
            result.cusp_longitudes_deg[4] =
                normalize_degrees(cusp_eleven + 180.0);
            result.cusp_longitudes_deg[5] =
                normalize_degrees(cusp_twelve + 180.0);
            result.cusp_longitudes_deg[6] =
                normalize_degrees(angles_deg.ascendant + 180.0);
            result.cusp_longitudes_deg[7] =
                normalize_degrees(cusp_two + 180.0);
            result.cusp_longitudes_deg[8] =
                normalize_degrees(cusp_three + 180.0);
            result.cusp_longitudes_deg[9] = angles_deg.midheaven;
            result.cusp_longitudes_deg[10] = cusp_eleven;
            result.cusp_longitudes_deg[11] = cusp_twelve;
            if (polar_house_axis_flip(
                    local_apparent_sidereal_time_deg,
                    true_obliquity_deg, latitude_deg)) {
                flip_polar_house_axes(result);
            }
            return result;
        }
        case HouseSystem::Placidus: {
            if (std::fabs(latitude_deg) >=
                90.0 - true_obliquity_deg) {
                return std::unexpected(
                    "Placidus house cusps are undefined within "
                    "the polar circle");
            }
            const RadianAngles radians =
                angle_radians(local_apparent_sidereal_time_deg,
                              true_obliquity_deg, latitude_deg);
            const double ramc = local_apparent_sidereal_time_deg * kPi / 180.0;
            const double obliquity = true_obliquity_deg * kPi / 180.0;
            const double latitude = latitude_deg * kPi / 180.0;
            const auto cusp_eleven =
                placidus_cusp(ramc, obliquity, latitude, 1.0 / 3.0, 0.0);
            if (!cusp_eleven) {
                return std::unexpected(cusp_eleven.error());
            }
            const auto cusp_twelve =
                placidus_cusp(ramc, obliquity, latitude, 2.0 / 3.0, 0.0);
            if (!cusp_twelve) {
                return std::unexpected(cusp_twelve.error());
            }
            const auto cusp_two =
                placidus_cusp(ramc, obliquity, latitude, 2.0 / 3.0, 60.0);
            if (!cusp_two) {
                return std::unexpected(cusp_two.error());
            }
            const auto cusp_three =
                placidus_cusp(ramc, obliquity, latitude, 1.0 / 3.0, 120.0);
            if (!cusp_three) {
                return std::unexpected(cusp_three.error());
            }

            const double ascendant =
                normalize_degrees(radians.ascendant * 180.0 / kPi);
            const double midheaven =
                normalize_degrees(radians.midheaven * 180.0 / kPi);
            result.cusp_longitudes_deg[0] = ascendant;
            result.cusp_longitudes_deg[1] = *cusp_two;
            result.cusp_longitudes_deg[2] = *cusp_three;
            result.cusp_longitudes_deg[3] =
                normalize_degrees(midheaven + 180.0);
            result.cusp_longitudes_deg[4] =
                normalize_degrees(*cusp_eleven + 180.0);
            result.cusp_longitudes_deg[5] =
                normalize_degrees(*cusp_twelve + 180.0);
            result.cusp_longitudes_deg[6] =
                normalize_degrees(ascendant + 180.0);
            result.cusp_longitudes_deg[7] =
                normalize_degrees(*cusp_two + 180.0);
            result.cusp_longitudes_deg[8] =
                normalize_degrees(*cusp_three + 180.0);
            result.cusp_longitudes_deg[9] = midheaven;
            result.cusp_longitudes_deg[10] = *cusp_eleven;
            result.cusp_longitudes_deg[11] = *cusp_twelve;
            return result;
        }
    }
    return std::unexpected("unknown house system");
}

namespace {

/// Swiss `swe_difdeg2n` 语义：p1 − p2 归一到 [-180, 180)。
[[nodiscard]] double difference_deg_180(double p1, double p2) noexcept {
    const double dif = normalize_degrees(p1 - p2);
    return dif >= 180.0 ? dif - 360.0 : dif;
}

/// Sunshine 室内点：把赤经（或等价的 pole height）映射到黄经。
[[nodiscard]] double sunshine_ra_to_ecliptic_deg(
    double right_ascension_deg, double pole_height_deg,
    double sin_obliquity, double cos_obliquity) noexcept {
    if (std::fabs(90.0 - pole_height_deg) < 1e-10) {
        return 180.0;
    }
    if (std::fabs(90.0 + pole_height_deg) < 1e-10) {
        return 0.0;
    }
    const double ra_rad =
        normalize_degrees(right_ascension_deg) * kPi / 180.0;
    const double numerator = std::sin(ra_rad);
    const double denominator =
        cos_obliquity * std::cos(ra_rad) -
        sin_obliquity * std::tan(pole_height_deg * kPi / 180.0);
    if (std::fabs(numerator) < 1e-12 &&
        std::fabs(denominator) < 1e-12) {
        return normalize_degrees(right_ascension_deg);
    }
    return normalize_degrees(
        std::atan2(numerator, denominator) * 180.0 / kPi);
}

/// Sunshine 半日弧分点：把日/夜半日弧上的偏移投影到黄道。
/// 返回 std::nullopt 表示球面三角形退化（Swiss 在此报错并回退）。
[[nodiscard]] std::optional<double> sunshine_arc_to_ecliptic_deg(
    double offset_deg, bool diurnal, double armc_deg,
    double latitude_deg, double sun_declination_deg,
    double sin_obliquity, double cos_obliquity) noexcept {
    const double sun_dec_rad = sun_declination_deg * kPi / 180.0;
    const double offset_rad = offset_deg * kPi / 180.0;
    const double xhs =
        2.0 * std::asin(std::clamp(
            std::cos(sun_dec_rad) * std::sin(offset_rad / 2.0),
            -1.0, 1.0)) * 180.0 / kPi;
    const double xhs_rad = xhs * kPi / 180.0;
    const double cos_alpha = std::clamp(
        std::tan(sun_dec_rad) * std::tan(xhs_rad / 2.0),
        -1.0, 1.0);
    const double alpha = std::acos(cos_alpha) * 180.0 / kPi;
    double triangle_angle_deg;
    double triangle_side_deg;
    if (diurnal) {
        triangle_angle_deg = 180.0 - alpha;
        triangle_side_deg = 90.0 - latitude_deg + sun_declination_deg;
    } else {
        triangle_angle_deg = alpha;
        triangle_side_deg = 90.0 - latitude_deg - sun_declination_deg;
    }
    const double triangle_angle = triangle_angle_deg * kPi / 180.0;
    const double triangle_side = triangle_side_deg * kPi / 180.0;
    const double cos_c =
        std::cos(xhs_rad) * std::cos(triangle_side) +
        std::sin(xhs_rad) * std::sin(triangle_side) *
            std::cos(triangle_angle);
    const double c_deg =
        std::acos(std::clamp(cos_c, -1.0, 1.0)) * 180.0 / kPi;
    if (c_deg < 1e-6) {
        return std::nullopt;
    }
    const double sin_zd = std::clamp(
        std::sin(xhs_rad) * std::sin(triangle_angle) /
            std::sin(c_deg * kPi / 180.0),
        -1.0, 1.0);
    const double zenith_distance_deg =
        std::asin(sin_zd) * 180.0 / kPi;
    const double zd_rad = zenith_distance_deg * kPi / 180.0;
    const double lat_rad = latitude_deg * kPi / 180.0;
    const double equator_ra_offset_deg =
        std::atan(std::cos(lat_rad) * std::tan(zd_rad)) * 180.0 / kPi;
    double pole_height_deg =
        std::asin(std::sin(zd_rad) * std::sin(lat_rad)) * 180.0 / kPi;
    double right_ascension_deg;
    if (diurnal) {
        right_ascension_deg =
            armc_deg + equator_ra_offset_deg;
    } else {
        pole_height_deg = -pole_height_deg;
        right_ascension_deg =
            armc_deg + 180.0 + equator_ra_offset_deg;
    }
    return sunshine_ra_to_ecliptic_deg(
        right_ascension_deg, pole_height_deg,
        sin_obliquity, cos_obliquity);
}

[[nodiscard]] std::expected<HouseCusps, std::string>
sunshine_treindl_house_cusps(
    double local_apparent_sidereal_time_deg,
    double true_obliquity_deg, double latitude_deg,
    double sun_declination_deg) {
    const DegreeAngles angles_deg = raw_degree_angles(
        local_apparent_sidereal_time_deg,
        true_obliquity_deg, latitude_deg);
    double ascendant = angles_deg.ascendant;
    double midheaven = angles_deg.midheaven;
    // Swiss 对 'I' 的轴交换：AC 位于 MC 之前（AC−MC 归一化为负）时
    // 同时翻转 AC 与 MC，保证 MC 位于 AC 之前。
    if (difference_deg_180(ascendant, midheaven) < 0.0) {
        ascendant = normalize_degrees(ascendant + 180.0);
        midheaven = normalize_degrees(midheaven + 180.0);
    }
    const double last_rad =
        local_apparent_sidereal_time_deg * kPi / 180.0;
    const double eps_rad = true_obliquity_deg * kPi / 180.0;
    const double mc_declination_deg =
        std::atan(std::sin(last_rad) * std::tan(eps_rad)) *
        180.0 / kPi;
    const bool mc_under_horizon =
        std::fabs(latitude_deg - mc_declination_deg) > 90.0;

    HouseCusps result;
    result.cusp_longitudes_deg[0] = ascendant;
    result.cusp_longitudes_deg[9] = midheaven;
    result.cusp_longitudes_deg[3] =
        normalize_degrees(midheaven + 180.0);
    result.cusp_longitudes_deg[6] =
        normalize_degrees(ascendant + 180.0);

    const double ad_arg =
        std::tan(sun_declination_deg * kPi / 180.0) *
        std::tan(latitude_deg * kPi / 180.0);
    double ascensional_difference_deg;
    if (ad_arg >= 1.0) {
        ascensional_difference_deg = 90.0 - 1e-10;
    } else if (ad_arg <= -1.0) {
        ascensional_difference_deg = -90.0 + 1e-10;
    } else {
        ascensional_difference_deg =
            std::asin(ad_arg) * 180.0 / kPi;
    }
    const double nocturnal_semi_arc =
        90.0 - ascensional_difference_deg;
    const double diurnal_semi_arc =
        90.0 + ascensional_difference_deg;
    const double sin_obliquity = std::sin(eps_rad);
    const double cos_obliquity = std::cos(eps_rad);
    const auto place = [&](std::size_t house_index, double offset_deg,
                           bool diurnal)
        -> std::expected<void, std::string> {
        const auto value = sunshine_arc_to_ecliptic_deg(
            offset_deg, diurnal, local_apparent_sidereal_time_deg,
            latitude_deg, sun_declination_deg, sin_obliquity,
            cos_obliquity);
        if (!value) {
            return std::unexpected(
                "sunshine house cusps: degenerate cusp geometry for "
                "house " +
                std::to_string(house_index + 1) +
                " (c too small)");
        }
        result.cusp_longitudes_deg[house_index] =
            mc_under_horizon
                ? normalize_degrees(*value + 180.0)
                : *value;
        return {};
    };
    const std::array<std::tuple<std::size_t, double, bool>, 8> twelve = {{
        {1, -2.0 * nocturnal_semi_arc / 3.0, false},
        {2, -nocturnal_semi_arc / 3.0, false},
        {4, nocturnal_semi_arc / 3.0, false},
        {5, 2.0 * nocturnal_semi_arc / 3.0, false},
        {7, -2.0 * diurnal_semi_arc / 3.0, true},
        {8, -diurnal_semi_arc / 3.0, true},
        {10, diurnal_semi_arc / 3.0, true},
        {11, 2.0 * diurnal_semi_arc / 3.0, true},
    }};
    for (const auto& [house_index, offset_deg, diurnal] : twelve) {
        if (const auto placed = place(house_index, offset_deg, diurnal);
            !placed) {
            return std::unexpected(placed.error());
        }
    }
    return result;
}


// ---- Sunshine（Makransky 替代解，Swiss 'i'）----

[[nodiscard]] double sin_degrees(double degrees) noexcept {
    return std::sin(degrees * kPi / 180.0);
}

[[nodiscard]] double cos_degrees(double degrees) noexcept {
    return std::cos(degrees * kPi / 180.0);
}

[[nodiscard]] double tan_degrees(double degrees) noexcept {
    return std::tan(degrees * kPi / 180.0);
}

[[nodiscard]] double atan_degrees(double value) noexcept {
    return std::atan(value) * 180.0 / kPi;
}

[[nodiscard]] double asin_degrees_clamped(double value) noexcept {
    return std::asin(std::clamp(value, -1.0, 1.0)) * 180.0 / kPi;
}

/// Makransky 解：由 `w`、`pole`、真黄赤交角与宫号求宫头黄经（度）。
[[nodiscard]] double sunshine_makransky_cusp_from_w(
    double w_deg, double pole_deg, double obliquity_deg,
    std::size_t house, double latitude_deg) noexcept {
    double r = 0.0;
    double cusp = 0.0;
    if (w_deg == 90.0) {
        r = atan_degrees(sin_degrees(obliquity_deg) *
                         tan_degrees(pole_deg));
        cusp = (house <= 3 || house >= 11) ? 90.0 + r : 90.0 - r;
    } else if (w_deg == 270.0) {
        r = atan_degrees(sin_degrees(obliquity_deg) *
                         tan_degrees(pole_deg));
        cusp = (house <= 3 || house >= 11) ? 270.0 - r : 270.0 + r;
    } else {
        double z = 0.0;
        const double m = atan_degrees(std::fabs(
            tan_degrees(pole_deg) / cos_degrees(w_deg)));
        if (house <= 3 || house >= 11) {
            z = (w_deg > 90.0 && w_deg < 270.0)
                    ? m - obliquity_deg
                    : m + obliquity_deg;
        } else {
            z = (w_deg > 90.0 && w_deg < 270.0)
                    ? m + obliquity_deg
                    : m - obliquity_deg;
        }
        if (z == 90.0) {
            cusp = w_deg < 180.0 ? 90.0 : 270.0;
        } else {
            r = atan_degrees(std::fabs(
                cos_degrees(m) * tan_degrees(w_deg) /
                cos_degrees(z)));
            if (w_deg < 90.0) {
                cusp = r;
            } else if (w_deg > 90.0 && w_deg < 180.0) {
                cusp = 180.0 - r;
            } else if (w_deg > 180.0 && w_deg < 270.0) {
                cusp = 180.0 + r;
            } else {
                cusp = 360.0 - r;
            }
        }
        if (z > 90.0) {
            if (w_deg < 90.0) {
                cusp = 180.0 - r;
            } else if (w_deg > 90.0 && w_deg < 180.0) {
                cusp = r;
            } else if (w_deg > 180.0 && w_deg < 270.0) {
                cusp = 360.0 - r;
            } else {
                cusp = 180.0 + r;
            }
        }
        if (latitude_deg < 0.0) {
            cusp = normalize_degrees(cusp + 180.0);
        }
    }
    return normalize_degrees(cusp);
}

[[nodiscard]] std::expected<HouseCusps, std::string>
sunshine_makransky_house_cusps(
    double local_apparent_sidereal_time_deg,
    double true_obliquity_deg, double latitude_deg,
    double sun_declination_deg) {
    const double ad_arg = tan_degrees(sun_declination_deg) *
                          tan_degrees(latitude_deg);
    if (std::fabs(ad_arg) >= 1.0) {
        return std::unexpected(
            "sunshine makransky house cusps: sun is circumpolar "
            "at this latitude and declination");
    }
    const double ascensional_difference_deg =
        asin_degrees_clamped(ad_arg);
    const double nocturnal_semi_arc =
        90.0 - ascensional_difference_deg;
    const double diurnal_semi_arc =
        90.0 + ascensional_difference_deg;
    const DegreeAngles angles_deg = raw_degree_angles(
        local_apparent_sidereal_time_deg,
        true_obliquity_deg, latitude_deg);
    double ascendant = angles_deg.ascendant;
    const double midheaven = angles_deg.midheaven;
    if (difference_deg_180(ascendant, midheaven) < 0.0) {
        ascendant = normalize_degrees(ascendant + 180.0);
    }
    HouseCusps result;
    result.cusp_longitudes_deg[0] = ascendant;
    result.cusp_longitudes_deg[9] = midheaven;
    result.cusp_longitudes_deg[3] =
        normalize_degrees(midheaven + 180.0);
    result.cusp_longitudes_deg[6] =
        normalize_degrees(ascendant + 180.0);

    std::array<double, 13> offsets{};
    offsets[2] = -2.0 * nocturnal_semi_arc / 3.0;
    offsets[3] = -nocturnal_semi_arc / 3.0;
    offsets[5] = nocturnal_semi_arc / 3.0;
    offsets[6] = 2.0 * nocturnal_semi_arc / 3.0;
    offsets[8] = -2.0 * diurnal_semi_arc / 3.0;
    offsets[9] = -diurnal_semi_arc / 3.0;
    offsets[11] = diurnal_semi_arc / 3.0;
    offsets[12] = 2.0 * diurnal_semi_arc / 3.0;

    const double sin_lat = sin_degrees(latitude_deg);
    const double cos_lat = cos_degrees(latitude_deg);
    const double tan_lat = tan_degrees(latitude_deg);
    const double tan_dec = tan_degrees(sun_declination_deg);
    for (std::size_t house = 1; house <= kHouseCount; ++house) {
        if ((house - 1) % 3 == 0) {
            continue;
        }
        const double md = std::fabs(offsets[house]);
        double rah = house <= 6
                         ? normalize_degrees(
                               local_apparent_sidereal_time_deg +
                               180.0 + offsets[house])
                         : normalize_degrees(
                               local_apparent_sidereal_time_deg +
                               offsets[house]);
        if (latitude_deg < 0.0) {
            rah = normalize_degrees(180.0 + rah);
        }
        double zd = 0.0;
        if (md == 90.0) {
            zd = 90.0 - atan_degrees(sin_lat * tan_dec);
        } else {
            double a;
            if (md < 90.0) {
                a = atan_degrees(cos_lat * tan_degrees(md));
            } else {
                a = atan_degrees(
                    tan_degrees(md - 90.0) / cos_lat);
            }
            const double b =
                atan_degrees(tan_lat * cos_degrees(md));
            const double c = house <= 6
                                 ? b + sun_declination_deg
                                 : b - sun_declination_deg;
            const double f = atan_degrees(
                sin_lat * sin_degrees(md) * tan_degrees(c));
            zd = a + f;
        }
        const double pole = asin_degrees_clamped(
            sin_degrees(zd) * sin_lat);
        const double q = asin_degrees_clamped(
            tan_dec * tan_degrees(pole));
        const double w = house <= 3 || house >= 11
                             ? normalize_degrees(rah - q)
                             : normalize_degrees(rah + q);
        result.cusp_longitudes_deg[house - 1] =
            sunshine_makransky_cusp_from_w(
                w, pole, true_obliquity_deg, house,
                latitude_deg);
    }
    return result;
}

}  // namespace

std::expected<HouseCusps, std::string>
house_cusps(HouseSystem system, double local_apparent_sidereal_time_deg,
            double true_obliquity_deg, double latitude_deg,
            double sun_declination_deg) {
    const bool treindl =
        system == HouseSystem::SunshineTreindl;
    const bool makransky =
        system == HouseSystem::SunshineMakransky;
    if (!treindl && !makransky) {
        return house_cusps(system, local_apparent_sidereal_time_deg,
                           true_obliquity_deg, latitude_deg);
    }
    if (!valid_last(local_apparent_sidereal_time_deg)) {
        return std::unexpected(
            "local apparent sidereal time must be finite");
    }
    if (!valid_obliquity(true_obliquity_deg)) {
        return std::unexpected(
            "true obliquity must be in (0, 90) degrees");
    }
    if (!valid_latitude(latitude_deg)) {
        return std::unexpected(
            "latitude must be in (-90, 90) degrees");
    }
    if (!std::isfinite(sun_declination_deg) ||
        sun_declination_deg <= -90.0 ||
        sun_declination_deg >= 90.0) {
        return std::unexpected(
            "sunshine house cusps: sun declination must be in "
            "(-90, 90) degrees");
    }
    if (makransky) {
        return sunshine_makransky_house_cusps(
            local_apparent_sidereal_time_deg, true_obliquity_deg,
            latitude_deg, sun_declination_deg);
    }
    return sunshine_treindl_house_cusps(
        local_apparent_sidereal_time_deg, true_obliquity_deg,
        latitude_deg, sun_declination_deg);
}

std::expected<std::uint8_t, std::string>
house_of_longitude(const HouseCusps& houses, double longitude_deg) {
    if (!std::isfinite(longitude_deg)) {
        return std::unexpected("longitude must be finite");
    }
    for (const double cusp : houses.cusp_longitudes_deg) {
        if (!std::isfinite(cusp)) {
            return std::unexpected("house cusps must be finite");
        }
    }

    const double longitude = normalize_degrees(longitude_deg);
    for (std::size_t house = 0; house < kHouseCount; ++house) {
        const double start =
            normalize_degrees(houses.cusp_longitudes_deg[house]);
        const double end = normalize_degrees(
            houses.cusp_longitudes_deg[(house + 1) % kHouseCount]);
        const double width = normalize_degrees(end - start);
        if (width <= 0.0) {
            continue;
        }
        const double delta = normalize_degrees(longitude - start);
        if (delta < width) {
            return static_cast<std::uint8_t>(house + 1);
        }
    }
    return std::unexpected(
        "longitude is not covered by the house cusps");
}

std::expected<GauquelinSectorSet, std::string>
gauquelin_sectors(double local_apparent_sidereal_time_deg,
                  double true_obliquity_deg,
                  double latitude_deg) {
    if (!valid_last(local_apparent_sidereal_time_deg)) {
        return std::unexpected(
            "gauquelin sectors: local apparent sidereal "
            "time must be finite");
    }
    if (!valid_obliquity(true_obliquity_deg)) {
        return std::unexpected(
            "gauquelin sectors: true obliquity must be "
            "in (0, 90) degrees");
    }
    if (!valid_latitude(latitude_deg)) {
        return std::unexpected(
            "gauquelin sectors: latitude must be in "
            "(-90, 90) degrees");
    }
    const double ramc =
        local_apparent_sidereal_time_deg * kPi / 180.0;
    const double obliquity =
        true_obliquity_deg * kPi / 180.0;
    const double latitude = latitude_deg * kPi / 180.0;
    const DegreeAngles axis =
        degree_angles(local_apparent_sidereal_time_deg,
                      true_obliquity_deg, latitude_deg);
    const double ascendant =
        normalize_degrees(axis.ascendant);
    const double midheaven =
        normalize_degrees(axis.midheaven);
    GauquelinSectorSet result;
    const auto first_quadrant_point =
        [&](int k)
        -> std::expected<double, std::string> {
        return placidus_cusp(
            ramc, obliquity, latitude,
            static_cast<double>(k) / 9.0, 0.0);
    };
    const auto second_quadrant_point =
        [&](int k)
        -> std::expected<double, std::string> {
        return placidus_cusp(
            ramc, obliquity, latitude,
            1.0 - static_cast<double>(k) / 9.0,
            20.0 * static_cast<double>(k));
    };
    const auto wrap_error =
        [](const std::string& message) {
        return std::unexpected(
            "gauquelin sectors: " + message);
    };

    result.cusp_longitudes_deg[0] = ascendant;
    for (int index = 1; index <= 8; ++index) {
        const auto cusp = first_quadrant_point(9 - index);
        if (!cusp) {
            return wrap_error(cusp.error());
        }
        result.cusp_longitudes_deg[index] = *cusp;
    }
    result.cusp_longitudes_deg[9] = midheaven;
    for (int index = 10; index <= 18; ++index) {
        const auto cusp =
            second_quadrant_point(18 - index);
        if (!cusp) {
            return wrap_error(cusp.error());
        }
        result.cusp_longitudes_deg[index] =
            normalize_degrees(*cusp + 180.0);
    }
    for (int index = 19; index <= 27; ++index) {
        const auto cusp =
            first_quadrant_point(27 - index);
        if (!cusp) {
            return wrap_error(cusp.error());
        }
        result.cusp_longitudes_deg[index] =
            normalize_degrees(*cusp + 180.0);
    }
    for (int index = 28; index <= 35; ++index) {
        const auto cusp =
            second_quadrant_point(36 - index);
        if (!cusp) {
            return wrap_error(cusp.error());
        }
        result.cusp_longitudes_deg[index] = *cusp;
    }

    double total_width = 0.0;
    for (std::size_t index = 0;
         index < result.cusp_longitudes_deg.size();
         ++index) {
        const double start = normalize_degrees(
            result.cusp_longitudes_deg[index]);
        const double end = normalize_degrees(
            result.cusp_longitudes_deg[
                (index + 1) %
                result.cusp_longitudes_deg.size()]);
        const double width =
            normalize_degrees(start - end);
        if (!(width > 0.0) || !std::isfinite(width)) {
            return wrap_error(
                "adjacent cusps coincide");
        }
        total_width += width;
    }
    if (std::abs(total_width - 360.0) > 1e-6) {
        return wrap_error(
            "sectors do not cover the ecliptic");
    }
    return result;
}

std::expected<std::uint8_t, std::string>
gauquelin_sector_of(const GauquelinSectorSet& sectors,
                    double longitude_deg) {
    for (const double cusp :
         sectors.cusp_longitudes_deg) {
        if (!std::isfinite(cusp)) {
            return std::unexpected(
                "gauquelin sectors: cusps must be "
                "finite");
        }
    }
    if (!std::isfinite(longitude_deg)) {
        return std::unexpected(
            "gauquelin sectors: longitude must be "
            "finite");
    }
    const double longitude =
        normalize_degrees(longitude_deg);
    for (std::size_t index = 0;
         index < sectors.cusp_longitudes_deg.size();
         ++index) {
        const double start = normalize_degrees(
            sectors.cusp_longitudes_deg[index]);
        const double end = normalize_degrees(
            sectors.cusp_longitudes_deg[
                (index + 1) %
                sectors.cusp_longitudes_deg.size()]);
        const double width =
            normalize_degrees(start - end);
        if (!(width > 0.0) || !std::isfinite(width)) {
            continue;
        }
        const double delta =
            normalize_degrees(start - longitude);
        if (delta < width) {
            return static_cast<std::uint8_t>(
                index + 1);
        }
    }
    return std::unexpected(
        "longitude is not covered by the Gauquelin "
        "sectors");
}

std::string_view gauquelin_zone_name(GauquelinZone zone) noexcept {
    switch (zone) {
        case GauquelinZone::Neutral:
            return "中性区";
        case GauquelinZone::Plus:
            return "正区";
    }
    return std::string_view{};
}

std::expected<GauquelinZone, std::string>
gauquelin_sector_zone(std::uint8_t sector) {
    if (sector < 1 || sector > 36) {
        return std::unexpected(
            "gauquelin sector zone: sector must be in 1..36");
    }
    const bool plus =
        sector <= 3 ||
        (sector >= 10 && sector <= 12) ||
        (sector >= 19 && sector <= 21) ||
        (sector >= 28 && sector <= 30);
    return plus ? GauquelinZone::Plus : GauquelinZone::Neutral;
}

std::expected<GauquelinSectorStatistics, std::string>
gauquelin_sector_statistics(const Chart& chart) {
    if (!std::isfinite(chart.orientation.gast_deg)) {
        return std::unexpected(
            "gauquelin sector statistics: gast must be finite");
    }
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    if (!valid_obliquity(obliquity)) {
        return std::unexpected(
            "gauquelin sector statistics: true obliquity must be "
            "in (0, 90) degrees");
    }
    const GeoLocation& location = chart.request.location;
    if (!std::isfinite(location.longitude_deg)) {
        return std::unexpected(
            "gauquelin sector statistics: longitude must be finite");
    }
    if (!valid_latitude(location.latitude_deg)) {
        return std::unexpected(
            "gauquelin sector statistics: latitude must be in "
            "(-90, 90) degrees");
    }
    const double last = local_apparent_sidereal_time_deg(
        chart.orientation.gast_deg, location);
    const auto sectors =
        gauquelin_sectors(last, obliquity, location.latitude_deg);
    if (!sectors) {
        return std::unexpected("gauquelin sector statistics: " +
                               sectors.error());
    }
    GauquelinSectorStatistics result;
    result.sectors = *sectors;
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const double longitude =
            chart.bodies[index].ecliptic.longitude_deg;
        if (!std::isfinite(longitude)) {
            return std::unexpected(
                "gauquelin sector statistics: body longitude "
                "must be finite");
        }
        const double normalized = normalize_degrees(longitude);
        const double stored =
            normalized >= 360.0 ? 0.0 : normalized;
        const auto sector =
            gauquelin_sector_of(*sectors, stored);
        if (!sector) {
            return std::unexpected(
                "gauquelin sector statistics: " + sector.error());
        }
        const auto zone = gauquelin_sector_zone(*sector);
        if (!zone) {
            return std::unexpected(
                "gauquelin sector statistics: " + zone.error());
        }
        result.bodies[index] = GauquelinBodySector{
            chart.bodies[index].body,
            stored,
            *sector,
            *zone,
        };
        ++result.sector_counts[*sector - 1];
        if (*zone == GauquelinZone::Plus) {
            ++result.plus_zone_count;
        } else {
            ++result.neutral_zone_count;
        }
    }
    return result;
}

namespace {

/// 由太阳视黄经/黄纬与真黄赤交角求太阳视赤纬（度）。
[[nodiscard]] std::expected<double, std::string>
sun_declination_for_chart(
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

}  // namespace

std::expected<Chart, std::string>
build_chart(const EphemerisProvider& provider,
            const ChartRequest& request) {
    if (!std::isfinite(request.jd_tdb)) {
        return std::unexpected("jd_tdb must be finite");
    }
    if (!std::isfinite(request.location.longitude_deg)) {
        return std::unexpected("location longitude must be finite");
    }
    if (!valid_latitude(request.location.latitude_deg)) {
        return std::unexpected(
            "location latitude must be in (-90, 90) degrees");
    }
    if (const auto valid =
            validate_aspect_orbs(request.options.aspect_orbs);
        !valid) {
        return std::unexpected(valid.error());
    }

    const auto orientation =
        qizheng::earth_orientation(request.jd_ut1, request.jd_tt);
    if (!orientation) {
        return std::unexpected("earth orientation: " +
                               orientation.error());
    }
    const double last = qizheng::local_apparent_sidereal_time_deg(
        orientation->gast_deg, request.location);
    const auto angles_result =
        angles(last, orientation->true_obliquity_deg,
               request.location.latitude_deg);
    if (!angles_result) {
        return std::unexpected("angles: " + angles_result.error());
    }
    const auto houses_result =
        [&]() -> std::expected<HouseCusps, std::string> {
        const bool sunshine =
            request.options.house_system ==
                HouseSystem::SunshineTreindl ||
            request.options.house_system ==
                HouseSystem::SunshineMakransky;
        if (!sunshine) {
            return house_cusps(
                request.options.house_system, last,
                orientation->true_obliquity_deg,
                request.location.latitude_deg);
        }
        const auto sun_declination =
            sun_declination_for_chart(
                provider, request.jd_tdb,
                orientation->true_obliquity_deg);
        if (!sun_declination) {
            return std::unexpected(sun_declination.error());
        }
        return house_cusps(
            request.options.house_system, last,
            orientation->true_obliquity_deg,
            request.location.latitude_deg, *sun_declination);
    }();
    if (!houses_result) {
        return std::unexpected("houses: " + houses_result.error());
    }

    std::array<BodyPosition, kBodyCount> bodies{};
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const auto position = compute_body_position(
            provider, body, request.jd_tdb, *houses_result);
        if (!position) {
            return std::unexpected(position.error());
        }
        bodies[index] = *position;
    }

    Chart chart{request, *orientation, *angles_result, *houses_result,
                bodies, {}};
    for (std::size_t first = 0; first < kBodyCount; ++first) {
        for (std::size_t second = first + 1; second < kBodyCount;
             ++second) {
            const auto match = match_aspect(
                chart.bodies[first].ecliptic.longitude_deg,
                chart.bodies[second].ecliptic.longitude_deg,
                request.options.aspect_orbs);
            if (match) {
                chart.aspects.push_back(Aspect{
                    kBodyOrder[first],
                    kBodyOrder[second],
                    match->kind,
                    match->exact_angle_deg,
                    match->separation_deg,
                    match->orb_deg,
                });
            }
        }
    }
    if (request.options.sidereal.enabled) {
        Chart tropical = chart;
        tropical.request.options.sidereal = {};
        if (request.options.sidereal.anchor) {
            const auto sidereal = sidereal_chart(
                tropical, *request.options.sidereal.anchor,
                request.options.sidereal.kind);
            if (!sidereal) {
                return std::unexpected(
                    "build chart sidereal: " +
                    sidereal.error());
            }
            return sidereal->chart;
        }
        const auto sidereal = sidereal_chart(
            tropical, request.options.sidereal.system,
            request.options.sidereal.kind);
        if (!sidereal) {
            return std::unexpected(
                "build chart sidereal: " + sidereal.error());
        }
        return sidereal->chart;
    }
    return chart;
}

std::expected<Chart, std::string>
build_relocation_chart(const EphemerisProvider& provider,
                       const Chart& natal,
                       const GeoLocation& new_location) {
    if (!std::isfinite(new_location.longitude_deg) ||
        !std::isfinite(new_location.latitude_deg) ||
        !(new_location.latitude_deg > -90.0 &&
          new_location.latitude_deg < 90.0)) {
        return std::unexpected(
            "relocation chart requires a valid geographic "
            "location");
    }
    ChartRequest relocated = natal.request;
    relocated.location = new_location;
    const auto chart = build_chart(provider, relocated);
    if (!chart) {
        return std::unexpected("relocation chart: " + chart.error());
    }
    return chart;
}

namespace {

[[nodiscard]] const BodyPosition* find_chart_body(
    const Chart& chart, Body body) noexcept {
    for (const BodyPosition& position : chart.bodies) {
        if (position.body == body) {
            return &position;
        }
    }
    return nullptr;
}

// Shared by composite charts and the independent midpoint table: the
// arithmetic mean of the two normalized longitudes, shifted by 180° when
// the raw difference is wider than a semicircle.
[[nodiscard]] double shorter_arc_midpoint_deg(
    double first, double second) noexcept {
    const double a = normalize_degrees(first);
    const double b = normalize_degrees(second);
    double value = 0.5 * (a + b);
    if (std::abs(a - b) > 180.0) {
        value -= 180.0;
    }
    return normalize_degrees(value);
}

// Geometric altitude (degrees, positive above the horizon) from the
// ecliptic position, true obliquity, local apparent sidereal time and
// geographic latitude. Refraction is not applied. Callers validate the
// chart, orientation, location and coordinates first.
[[nodiscard]] double geometric_altitude_deg(
    const Chart& chart, double longitude_deg,
    double latitude_deg) noexcept {
    const double obliquity =
        chart.orientation.true_obliquity_deg * kPi / 180.0;
    const double longitude = longitude_deg * kPi / 180.0;
    const double latitude = latitude_deg * kPi / 180.0;
    const double cos_latitude = std::cos(latitude);
    const double equinox_x = cos_latitude * std::cos(longitude);
    const double equinox_y =
        cos_latitude * std::sin(longitude) * std::cos(obliquity) -
        std::sin(latitude) * std::sin(obliquity);
    const double equinox_z =
        cos_latitude * std::sin(longitude) * std::sin(obliquity) +
        std::sin(latitude) * std::cos(obliquity);
    const double right_ascension_deg =
        std::atan2(equinox_y, equinox_x) * 180.0 / kPi;
    const double declination =
        std::asin(std::clamp(equinox_z, -1.0, 1.0));
    const double local_sidereal_deg =
        qizheng::local_apparent_sidereal_time_deg(
            chart.orientation.gast_deg, chart.request.location);
    const double hour_angle =
        normalize_degrees(local_sidereal_deg - right_ascension_deg) *
        kPi / 180.0;
    const double geographic_latitude =
        chart.request.location.latitude_deg * kPi / 180.0;
    return std::asin(std::clamp(
               std::sin(geographic_latitude) *
                       std::sin(declination) +
                   std::cos(geographic_latitude) *
                       std::cos(declination) *
                       std::cos(hour_angle),
               -1.0, 1.0)) *
           180.0 / kPi;
}

// Both Part of Fortune and the Hermetic lots use the Sun's geometric
// altitude to decide the diurnal/nocturnal formula. Callers validate the
// chart and solar coordinates first.
[[nodiscard]] bool sun_above_horizon(
    const Chart& chart, const BodyPosition& sun) noexcept {
    return geometric_altitude_deg(
               chart, sun.ecliptic.longitude_deg,
               sun.ecliptic.latitude_deg) > 0.0;
}

}  // namespace

std::expected<ApparentSolarTime, std::string>
apparent_solar_time(double sun_longitude_deg,
                    double sun_latitude_deg,
                    double true_obliquity_deg,
                    double gast_deg, double longitude_deg) {
    if (!std::isfinite(sun_longitude_deg) ||
        !std::isfinite(sun_latitude_deg)) {
        return std::unexpected(
            "apparent solar time requires finite Sun "
            "longitude and latitude");
    }
    if (sun_latitude_deg < -90.0 ||
        sun_latitude_deg > 90.0) {
        return std::unexpected(
            "apparent solar time ecliptic latitude must "
            "be in [-90, 90] degrees");
    }
    if (!valid_obliquity(true_obliquity_deg)) {
        return std::unexpected(
            "apparent solar time requires true obliquity "
            "finite in (0, 90) degrees");
    }
    if (!std::isfinite(gast_deg) ||
        !std::isfinite(longitude_deg)) {
        return std::unexpected(
            "apparent solar time requires finite GAST and "
            "longitude");
    }
    const double lambda =
        normalize_degrees(sun_longitude_deg) * kPi / 180.0;
    const double beta =
        sun_latitude_deg * kPi / 180.0;
    const double eps =
        true_obliquity_deg * kPi / 180.0;
    const double cos_beta = std::cos(beta);
    const double sin_beta = std::sin(beta);
    const double x =
        cos_beta * std::cos(lambda);
    const double y =
        cos_beta * std::sin(lambda) * std::cos(eps) -
        sin_beta * std::sin(eps);
    const double right_ascension =
        std::atan2(y, x) * 180.0 / kPi;
    const double hour_angle = normalize_degrees(
        gast_deg + longitude_deg - right_ascension);
    double hours =
        std::fmod(12.0 + hour_angle / 15.0, 24.0);
    if (hours < 0.0) {
        hours += 24.0;
    }
    ApparentSolarTime result;
    result.hour_angle_deg = hour_angle;
    result.hours = hours;
    return result;
}

std::expected<ApparentSolarTime, std::string>
apparent_solar_time(const Chart& chart) {
    if (chart.request.options.sidereal.enabled) {
        return std::unexpected(
            "apparent solar time requires a tropical "
            "chart");
    }
    const BodyPosition* sun =
        find_chart_body(chart, Body::Sun);
    if (sun == nullptr) {
        return std::unexpected(
            "apparent solar time requires a Sun position");
    }
    if (!std::isfinite(sun->ecliptic.longitude_deg) ||
        !std::isfinite(sun->ecliptic.latitude_deg)) {
        return std::unexpected(
            "apparent solar time requires finite Sun "
            "longitude and latitude");
    }
    if (!std::isfinite(chart.orientation.gast_deg)) {
        return std::unexpected(
            "apparent solar time requires finite GAST");
    }
    if (!std::isfinite(
            chart.request.location.longitude_deg)) {
        return std::unexpected(
            "apparent solar time requires finite location "
            "longitude");
    }
    return apparent_solar_time(
        sun->ecliptic.longitude_deg,
        sun->ecliptic.latitude_deg,
        chart.orientation.true_obliquity_deg,
        chart.orientation.gast_deg,
        chart.request.location.longitude_deg);
}

std::expected<MeanSolarTime, std::string>
mean_solar_time(double jd_ut1, double longitude_deg) {
    if (!std::isfinite(jd_ut1) ||
        !std::isfinite(longitude_deg)) {
        return std::unexpected(
            "mean solar time requires finite UT1 and "
            "longitude");
    }
    double ut1_hours =
        std::fmod(jd_ut1 + 0.5, 1.0);
    if (ut1_hours < 0.0) {
        ut1_hours += 1.0;
    }
    double hours = std::fmod(
        ut1_hours * 24.0 + longitude_deg / 15.0,
        24.0);
    if (hours < 0.0) {
        hours += 24.0;
    }
    MeanSolarTime result;
    result.hours = hours;
    return result;
}

std::expected<MeanSolarTime, std::string>
mean_solar_time(const Chart& chart) {
    return mean_solar_time(
        chart.request.jd_ut1,
        chart.request.location.longitude_deg);
}

std::expected<EquationOfTime, std::string>
equation_of_time(double mean_solar_time_hours,
                 double apparent_solar_time_hours) {
    if (!std::isfinite(mean_solar_time_hours) ||
        !std::isfinite(apparent_solar_time_hours)) {
        return std::unexpected(
            "equation of time requires finite hours");
    }
    double hours = std::remainder(
        apparent_solar_time_hours -
            mean_solar_time_hours,
        24.0);
    if (hours <= -12.0) {
        hours += 24.0;
    }
    EquationOfTime result;
    result.hours = hours;
    result.degrees = hours * 15.0;
    result.minutes = hours * 60.0;
    return result;
}

std::expected<EquationOfTime, std::string>
equation_of_time(const Chart& chart) {
    const auto apparent = apparent_solar_time(chart);
    if (!apparent) {
        return std::unexpected(apparent.error());
    }
    const auto mean = mean_solar_time(chart);
    if (!mean) {
        return std::unexpected(mean.error());
    }
    return equation_of_time(
        mean->hours, apparent->hours);
}

std::expected<double, std::string>
part_of_fortune(const Chart& chart) {
    const BodyPosition* sun = nullptr;
    const BodyPosition* moon = nullptr;
    for (const BodyPosition& body : chart.bodies) {
        if (body.body == Body::Sun && sun == nullptr) {
            sun = &body;
        } else if (body.body == Body::Moon && moon == nullptr) {
            moon = &body;
        }
    }
    if (sun == nullptr || moon == nullptr) {
        return std::unexpected(
            "part of fortune requires Sun and Moon positions");
    }
    if (!std::isfinite(sun->ecliptic.longitude_deg) ||
        !std::isfinite(sun->ecliptic.latitude_deg) ||
        !std::isfinite(moon->ecliptic.longitude_deg)) {
        return std::unexpected(
            "part of fortune requires finite Sun and Moon positions");
    }
    if (!std::isfinite(chart.orientation.gast_deg) ||
        !std::isfinite(chart.orientation.true_obliquity_deg) ||
        !valid_obliquity(chart.orientation.true_obliquity_deg)) {
        return std::unexpected(
            "part of fortune requires finite Earth orientation and "
            "obliquity in (0, 90) degrees");
    }
    if (!std::isfinite(chart.request.location.longitude_deg) ||
        !valid_latitude(chart.request.location.latitude_deg)) {
        return std::unexpected(
            "part of fortune requires a valid geographic location");
    }
    if (!std::isfinite(chart.angles.ascendant_deg)) {
        return std::unexpected(
            "part of fortune requires a finite ascendant");
    }

    const bool day_chart = sun_above_horizon(chart, *sun);
    const double gap = normalize_degrees(
        moon->ecliptic.longitude_deg - sun->ecliptic.longitude_deg);
    return normalize_degrees(chart.angles.ascendant_deg +
                             (day_chart ? gap : -gap));
}

std::expected<PhasedAspectSet, std::string>
phased_aspects(const Chart& chart,
               const PhasedAspectOptions& options) {
    if (options.combination != OrbCombination::Moiety &&
        options.combination != OrbCombination::Sum) {
        return std::unexpected(
            "phased aspects combination is invalid");
    }
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        if (!std::isfinite(options.body_orb_deg[index]) ||
            options.body_orb_deg[index] < 0.0) {
            return std::unexpected(
                "phased aspects body orb " +
                std::to_string(index) +
                " must be finite and non-negative");
        }
    }

    std::array<const BodyPosition*, kBodyCount> positions{};
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        positions[index] =
            find_chart_body(chart, kBodyOrder[index]);
        if (positions[index] == nullptr) {
            return std::unexpected(
                "phased aspects require all ten bodies");
        }
        if (!std::isfinite(
                positions[index]->ecliptic.longitude_deg) ||
            !std::isfinite(
                positions[index]
                    ->longitude_speed_deg_per_day)) {
            return std::unexpected(
                "phased aspects require finite body "
                "longitudes and speeds");
        }
    }

    PhasedAspectSet result;
    result.combination = options.combination;
    result.body_orb_deg = options.body_orb_deg;
    for (std::size_t first = 0;
         first < kBodyCount; ++first) {
        for (std::size_t second = first + 1;
             second < kBodyCount; ++second) {
            const double first_orb =
                options.body_orb_deg[first];
            const double second_orb =
                options.body_orb_deg[second];
            if (first_orb <= 0.0 || second_orb <= 0.0) {
                continue;
            }
            const double allowed =
                options.combination ==
                        OrbCombination::Moiety
                    ? 0.5 * (first_orb + second_orb)
                    : first_orb + second_orb;
            if (!std::isfinite(allowed)) {
                return std::unexpected(
                    "phased aspects allowed orb is not finite");
            }
            AspectOrbs orbs;
            orbs.conjunction_deg = allowed;
            orbs.sextile_deg = allowed;
            orbs.square_deg = allowed;
            orbs.trine_deg = allowed;
            orbs.opposition_deg = allowed;
            const auto match = match_aspect(
                positions[first]->ecliptic.longitude_deg,
                positions[second]->ecliptic.longitude_deg,
                orbs);
            if (!match) {
                continue;
            }
            result.aspects.push_back(PhasedAspect{
                kBodyOrder[first],
                kBodyOrder[second],
                match->kind,
                match->exact_angle_deg,
                match->separation_deg,
                match->orb_deg,
                allowed,
                aspect_core::aspect_application(
                    positions[first]->ecliptic.longitude_deg,
                    positions[first]
                        ->longitude_speed_deg_per_day,
                    positions[second]
                        ->ecliptic.longitude_deg,
                    positions[second]
                        ->longitude_speed_deg_per_day,
                    *match),
            });
        }
    }
    return result;
}

namespace {

template <typename CuspsAt>
[[nodiscard]] std::expected<HouseCuspPhasedAspectSet, std::string>
house_cusp_phased_aspects_with(
    const Chart& chart, const AspectOrbs& orbs,
    CuspsAt&& cusps_at) {
    if (const auto valid = validate_aspect_orbs(orbs);
        !valid) {
        return std::unexpected(
            "house cusp phased aspects: " + valid.error());
    }
    if (!std::isfinite(chart.request.jd_ut1) ||
        !std::isfinite(chart.request.jd_tt)) {
        return std::unexpected(
            "house cusp phased aspects: natal UT1 and TT "
            "must be finite");
    }
    if (!std::isfinite(
            chart.request.location.longitude_deg) ||
        !(chart.request.location.latitude_deg > -90.0 &&
          chart.request.location.latitude_deg < 90.0)) {
        return std::unexpected(
            "house cusp phased aspects: location must have "
            "finite longitude and latitude in (-90, 90)");
    }
    for (const double cusp :
         chart.houses.cusp_longitudes_deg) {
        if (!std::isfinite(cusp)) {
            return std::unexpected(
                "house cusp phased aspects: require finite "
                "house cusps");
        }
    }
    constexpr double kStep = 0.001;
    const auto before_cusps = cusps_at(-kStep);
    if (!before_cusps) {
        return std::unexpected(
            "house cusp phased aspects: " +
            before_cusps.error());
    }
    const auto after_cusps = cusps_at(kStep);
    if (!after_cusps) {
        return std::unexpected(
            "house cusp phased aspects: " +
            after_cusps.error());
    }
    const double step_span = 2.0 * kStep;
    std::array<double, kHouseCount> cusp_speeds{};
    for (std::size_t index = 0;
         index < kHouseCount; ++index) {
        cusp_speeds[index] = std::remainder(
            after_cusps->cusp_longitudes_deg[index] -
                before_cusps->cusp_longitudes_deg[index],
            360.0) / step_span;
    }
    if (chart.request.options.sidereal.enabled) {
        const auto ayanamsa_at =
            [&](double delta)
            -> std::expected<double, std::string> {
            if (chart.request.options.sidereal.anchor) {
                return qizheng::ayanamsa_deg(
                    chart.request.jd_tt + delta,
                    *chart.request.options.sidereal.anchor,
                    chart.request.options.sidereal.kind);
            }
            return qizheng::ayanamsa_deg(
                chart.request.jd_tt + delta,
                chart.request.options.sidereal.system,
                chart.request.options.sidereal.kind);
        };
        const auto before_ayanamsa =
            ayanamsa_at(-kStep);
        if (!before_ayanamsa) {
            return std::unexpected(
                "house cusp phased aspects: " +
                before_ayanamsa.error());
        }
        const auto after_ayanamsa =
            ayanamsa_at(kStep);
        if (!after_ayanamsa) {
            return std::unexpected(
                "house cusp phased aspects: " +
                after_ayanamsa.error());
        }
        const double ayanamsa_speed = std::remainder(
            *after_ayanamsa - *before_ayanamsa,
            360.0) / step_span;
        for (double& speed : cusp_speeds) {
            speed -= ayanamsa_speed;
        }
    }
    HouseCuspPhasedAspectSet result;
    result.aspect_orbs = orbs;
    for (std::size_t first = 0;
         first < kHouseCount; ++first) {
        for (std::size_t second = first + 1;
             second < kHouseCount; ++second) {
            const double first_longitude =
                chart.houses.cusp_longitudes_deg[first];
            const double second_longitude =
                chart.houses.cusp_longitudes_deg[second];
            const auto match = match_aspect(
                first_longitude, second_longitude, orbs);
            if (!match) {
                continue;
            }
            result.aspects.push_back(
                HouseCuspPhasedAspect{
                    static_cast<std::uint8_t>(first + 1),
                    static_cast<std::uint8_t>(second + 1),
                    match->kind,
                    match->exact_angle_deg,
                    match->separation_deg,
                    match->orb_deg,
                    aspect_core::aspect_application(
                        first_longitude,
                        cusp_speeds[first],
                        second_longitude,
                        cusp_speeds[second], *match),
                });
        }
    }
    return result;
}


}  // namespace

std::expected<HouseCuspPhasedAspectSet, std::string>
house_cusp_phased_aspects(const Chart& chart,
                          const AspectOrbs& orbs) {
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
        return house_cusps(
            chart.request.options.house_system, last,
            orientation->true_obliquity_deg,
            chart.request.location.latitude_deg);
    };
    return house_cusp_phased_aspects_with(
        chart, orbs, cusps_at);
}

std::expected<HouseCuspPhasedAspectSet, std::string>
house_cusp_phased_aspects(const EphemerisProvider& provider,
                          const Chart& chart,
                          const AspectOrbs& orbs) {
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
                HouseSystem::SunshineTreindl ||
            chart.request.options.house_system ==
                HouseSystem::SunshineMakransky;
        if (!sunshine_house_system) {
            return house_cusps(
                chart.request.options.house_system, last,
                orientation->true_obliquity_deg,
                chart.request.location.latitude_deg);
        }
        const auto sun_declination =
            sun_declination_for_chart(
                provider, chart.request.jd_tdb + delta,
                orientation->true_obliquity_deg);
        if (!sun_declination) {
            return std::unexpected(sun_declination.error());
        }
        return house_cusps(
            chart.request.options.house_system, last,
            orientation->true_obliquity_deg,
            chart.request.location.latitude_deg,
            *sun_declination);
    };
    return house_cusp_phased_aspects_with(
        chart, orbs, cusps_at);
}

std::expected<LotSet, std::string> hermetic_lots(const Chart& chart) {
    constexpr std::array<Body, 7> kRequired = {
        Body::Sun, Body::Moon, Body::Mercury, Body::Venus,
        Body::Mars, Body::Jupiter, Body::Saturn,
    };
    std::array<const BodyPosition*, 7> positions{};
    for (std::size_t index = 0; index < kRequired.size(); ++index) {
        positions[index] = find_chart_body(chart, kRequired[index]);
        if (positions[index] == nullptr) {
            return std::unexpected(
                "hermetic lots require Sun, Moon, Mercury, Venus, "
                "Mars, Jupiter and Saturn positions");
        }
    }
    for (std::size_t index = 0; index < positions.size(); ++index) {
        if (!std::isfinite(positions[index]->ecliptic.longitude_deg) ||
            (index == 0 &&
             !std::isfinite(positions[index]->ecliptic.latitude_deg))) {
            return std::unexpected(
                "hermetic lots require finite Sun, Moon, Mercury, "
                "Venus, Mars, Jupiter and Saturn positions");
        }
    }
    if (!std::isfinite(chart.orientation.gast_deg) ||
        !std::isfinite(chart.orientation.true_obliquity_deg) ||
        !valid_obliquity(chart.orientation.true_obliquity_deg)) {
        return std::unexpected(
            "hermetic lots require finite Earth orientation and "
            "obliquity in (0, 90) degrees");
    }
    if (!std::isfinite(chart.request.location.longitude_deg) ||
        !valid_latitude(chart.request.location.latitude_deg)) {
        return std::unexpected(
            "hermetic lots require a valid geographic location");
    }
    if (!std::isfinite(chart.angles.ascendant_deg)) {
        return std::unexpected(
            "hermetic lots require a finite ascendant");
    }
    for (const double cusp : chart.houses.cusp_longitudes_deg) {
        if (!std::isfinite(cusp)) {
            return std::unexpected(
                "hermetic lots require finite house cusps");
        }
    }

    const bool day_chart = sun_above_horizon(chart, *positions[0]);
    const double ascendant = chart.angles.ascendant_deg;
    const double sun = positions[0]->ecliptic.longitude_deg;
    const double moon = positions[1]->ecliptic.longitude_deg;
    const double mercury = positions[2]->ecliptic.longitude_deg;
    const double venus = positions[3]->ecliptic.longitude_deg;
    const double mars = positions[4]->ecliptic.longitude_deg;
    const double jupiter = positions[5]->ecliptic.longitude_deg;
    const double saturn = positions[6]->ecliptic.longitude_deg;
    const auto lot = [&](double day_add, double day_subtract) noexcept {
        return normalize_degrees(
            ascendant +
            (day_chart ? day_add - day_subtract
                       : day_subtract - day_add));
    };
    const double fortune = lot(moon, sun);
    const double spirit = lot(sun, moon);
    const std::array<double, 7> longitudes = {
        fortune,
        spirit,
        lot(venus, spirit),
        lot(fortune, mercury),
        lot(fortune, mars),
        lot(jupiter, spirit),
        lot(fortune, saturn),
    };
    constexpr std::array<LotKind, 7> kKinds = {
        LotKind::Fortune,   LotKind::Spirit,  LotKind::Eros,
        LotKind::Necessity, LotKind::Courage, LotKind::Victory,
        LotKind::Nemesis,
    };
    LotSet result;
    result.day_chart = day_chart;
    for (std::size_t index = 0; index < kKinds.size(); ++index) {
        const auto zodiac = zodiac_position(longitudes[index]);
        if (!zodiac) {
            return std::unexpected(
                std::string(lot_name(kKinds[index])) +
                " zodiac: " + zodiac.error());
        }
        const auto house =
            house_of_longitude(chart.houses, longitudes[index]);
        if (!house) {
            return std::unexpected(
                std::string(lot_name(kKinds[index])) +
                " house: " + house.error());
        }
        result.positions[index] =
            LotPosition{kKinds[index], longitudes[index], *zodiac,
                        *house};
    }
    return result;
}


std::expected<CustomLotResult, std::string>
custom_lot(const Chart& chart, const CustomLotFormula& formula) {
    constexpr std::string_view kFeature = "custom lot";
    for (const LotOperand& operand :
         {formula.first, formula.second, formula.third}) {
        switch (operand.kind) {
            case LotOperandKind::ChartPoint: {
                const auto index =
                    static_cast<std::size_t>(operand.point);
                if (index < kBodyCount) {
                    if (find_chart_body(
                            chart,
                            kBodyOrder[index]) == nullptr) {
                        return std::unexpected(
                            std::string(kFeature) +
                            " requires the " +
                            std::string(
                                qizheng::body_name(
                                    kBodyOrder[index])) +
                            " position");
                    }
                } else if (operand.point ==
                           ChartPoint::Ascendant) {
                    if (!std::isfinite(
                            chart.angles.ascendant_deg)) {
                        return std::unexpected(
                            std::string(kFeature) +
                            " requires a finite ascendant");
                    }
                } else if (operand.point ==
                           ChartPoint::Midheaven) {
                    if (!std::isfinite(
                            chart.angles.midheaven_deg)) {
                        return std::unexpected(
                            std::string(kFeature) +
                            " requires a finite midheaven");
                    }
                } else {
                    return std::unexpected(
                        std::string(kFeature) +
                        " chart point is invalid");
                }
                break;
            }
            case LotOperandKind::Lot:
                if (static_cast<std::size_t>(
                        operand.lot) >= 7) {
                    return std::unexpected(
                        std::string(kFeature) +
                        " lot is invalid");
                }
                break;
            default:
                return std::unexpected(
                    std::string(kFeature) +
                    " operand kind is invalid");
        }
    }
    const BodyPosition* sun =
        find_chart_body(chart, Body::Sun);
    if (sun == nullptr ||
        !std::isfinite(sun->ecliptic.longitude_deg) ||
        !std::isfinite(sun->ecliptic.latitude_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a finite Sun position");
    }
    if (!std::isfinite(chart.orientation.gast_deg) ||
        !std::isfinite(
            chart.orientation.true_obliquity_deg) ||
        !valid_obliquity(
            chart.orientation.true_obliquity_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires finite Earth orientation and "
            "obliquity in (0, 90) degrees");
    }
    if (!std::isfinite(
            chart.request.location.longitude_deg) ||
        !valid_latitude(
            chart.request.location.latitude_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a valid geographic location");
    }
    const bool day_chart =
        sun_above_horizon(chart, *sun);
    std::optional<LotSet> lots;
    const auto resolve_operand =
        [&](const LotOperand& operand)
        -> std::expected<double, std::string> {
        if (operand.kind == LotOperandKind::ChartPoint) {
            const auto index =
                static_cast<std::size_t>(operand.point);
            if (index < kBodyCount) {
                const BodyPosition* position =
                    find_chart_body(
                        chart, kBodyOrder[index]);
                if (position == nullptr) {
                    return std::unexpected(
                        std::string(kFeature) +
                        " requires the " +
                        std::string(qizheng::body_name(
                            kBodyOrder[index])) +
                        " position");
                }
                if (!std::isfinite(
                        position->ecliptic
                            .longitude_deg)) {
                    return std::unexpected(
                        std::string(kFeature) +
                        " operand longitude must be finite");
                }
                return normalize_degrees(
                    position->ecliptic.longitude_deg);
            }
            if (operand.point ==
                ChartPoint::Ascendant) {
                return normalize_degrees(
                    chart.angles.ascendant_deg);
            }
            if (operand.point ==
                ChartPoint::Midheaven) {
                return normalize_degrees(
                    chart.angles.midheaven_deg);
            }
            return std::unexpected(
                std::string(kFeature) +
                " chart point is invalid");
        }
        if (!lots) {
            const auto computed = hermetic_lots(chart);
            if (!computed) {
                return std::unexpected(
                    std::string(kFeature) +
                    " hermetic lots: " +
                    computed.error());
            }
            lots = *computed;
        }
        const auto index =
            static_cast<std::size_t>(operand.lot);
        if (index >= lots->positions.size()) {
            return std::unexpected(
                std::string(kFeature) + " lot is invalid");
        }
        if (!std::isfinite(
                lots->positions[index].longitude_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " operand longitude must be finite");
        }
        return normalize_degrees(
            lots->positions[index].longitude_deg);
    };
    const auto first = resolve_operand(formula.first);
    if (!first) {
        return std::unexpected(first.error());
    }
    const auto second = resolve_operand(formula.second);
    if (!second) {
        return std::unexpected(second.error());
    }
    const auto third = resolve_operand(formula.third);
    if (!third) {
        return std::unexpected(third.error());
    }
    const double value = normalize_degrees(
        formula.sect_flip && !day_chart
            ? *first + *third - *second
            : *first + *second - *third);
    if (!std::isfinite(value)) {
        return std::unexpected(
            std::string(kFeature) +
            " produces a non-finite longitude");
    }
    for (const double cusp :
         chart.houses.cusp_longitudes_deg) {
        if (!std::isfinite(cusp)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite house cusps");
        }
    }
    const auto zodiac = zodiac_position(value);
    if (!zodiac) {
        return std::unexpected(
            std::string(kFeature) + " zodiac: " +
            zodiac.error());
    }
    const auto house =
        house_of_longitude(chart.houses, value);
    if (!house) {
        return std::unexpected(
            std::string(kFeature) + " house: " +
            house.error());
    }
    return CustomLotResult{
        day_chart, value, *zodiac, *house};
}

std::expected<MidpointSet, std::string> chart_midpoints(
    const Chart& chart) {
    constexpr std::size_t kAnchorCount = kBodyCount + 2;
    std::array<double, kAnchorCount> longitudes{};
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const BodyPosition* position =
            find_chart_body(chart, kBodyOrder[index]);
        if (position == nullptr) {
            return std::unexpected(
                "midpoints require all ten body positions");
        }
        if (!std::isfinite(position->ecliptic.longitude_deg)) {
            return std::unexpected(
                "midpoints require finite body longitudes");
        }
        longitudes[index] = position->ecliptic.longitude_deg;
    }
    if (!std::isfinite(chart.angles.ascendant_deg) ||
        !std::isfinite(chart.angles.midheaven_deg)) {
        return std::unexpected(
            "midpoints require finite ascendant and midheaven");
    }
    longitudes[kBodyCount] = chart.angles.ascendant_deg;
    longitudes[kBodyCount + 1] = chart.angles.midheaven_deg;
    for (const double cusp : chart.houses.cusp_longitudes_deg) {
        if (!std::isfinite(cusp)) {
            return std::unexpected(
                "midpoints require finite house cusps");
        }
    }

    MidpointSet result;
    result.positions.reserve(kAnchorCount * (kAnchorCount - 1) / 2);
    for (std::size_t first = 0; first < kAnchorCount; ++first) {
        for (std::size_t second = first + 1;
             second < kAnchorCount; ++second) {
            const auto first_anchor =
                static_cast<MidpointAnchor>(first);
            const auto second_anchor =
                static_cast<MidpointAnchor>(second);
            const double direct = shorter_arc_midpoint_deg(
                longitudes[first], longitudes[second]);
            const double opposite =
                normalize_degrees(direct + 180.0);
            const auto direct_zodiac = zodiac_position(direct);
            const auto opposite_zodiac = zodiac_position(opposite);
            const auto direct_house =
                house_of_longitude(chart.houses, direct);
            const auto opposite_house =
                house_of_longitude(chart.houses, opposite);
            const std::string label =
                std::string(midpoint_anchor_name(first_anchor)) +
                "/" + std::string(midpoint_anchor_name(second_anchor));
            if (!direct_zodiac || !opposite_zodiac) {
                return std::unexpected(
                    label + ": zodiac position failed");
            }
            if (!direct_house) {
                return std::unexpected(
                    label + " direct house: " + direct_house.error());
            }
            if (!opposite_house) {
                return std::unexpected(
                    label + " opposite house: " +
                    opposite_house.error());
            }
            result.positions.push_back(MidpointPosition{
                first_anchor, second_anchor, direct, opposite,
                *direct_zodiac, *opposite_zodiac, *direct_house,
                *opposite_house});
        }
    }
    return result;
}

std::expected<ExtendedMidpointSet, std::string>
chart_midpoints_extended(const Chart& chart) {
    constexpr std::size_t kAnchorCount =
        kExtendedMidpointAnchorCount;
    std::array<double, kAnchorCount> longitudes{};
    for (std::size_t index = 0; index < kBodyCount;
         ++index) {
        const BodyPosition* position =
            find_chart_body(chart, kBodyOrder[index]);
        if (position == nullptr) {
            return std::unexpected(
                "extended midpoints require all ten body "
                "positions");
        }
        if (!std::isfinite(
                position->ecliptic.longitude_deg)) {
            return std::unexpected(
                "extended midpoints require finite body "
                "longitudes");
        }
        longitudes[index] =
            position->ecliptic.longitude_deg;
    }
    if (!std::isfinite(chart.angles.ascendant_deg) ||
        !std::isfinite(chart.angles.midheaven_deg)) {
        return std::unexpected(
            "extended midpoints require finite ascendant "
            "and midheaven");
    }
    longitudes[kBodyCount] =
        chart.angles.ascendant_deg;
    longitudes[kBodyCount + 1] =
        chart.angles.midheaven_deg;
    for (const double cusp :
         chart.houses.cusp_longitudes_deg) {
        if (!std::isfinite(cusp)) {
            return std::unexpected(
                "extended midpoints require finite house "
                "cusps");
        }
    }
    const auto lots = hermetic_lots(chart);
    if (!lots) {
        return std::unexpected(lots.error());
    }
    for (std::size_t index = 0; index < 7; ++index) {
        const double longitude =
            lots->positions[index].longitude_deg;
        if (!std::isfinite(longitude)) {
            return std::unexpected(
                "extended midpoints require finite hermetic "
                "lot longitudes");
        }
        longitudes[kBodyCount + 2 + index] =
            longitude;
    }

    ExtendedMidpointSet result;
    result.positions.reserve(
        kAnchorCount * (kAnchorCount - 1) / 2);
    for (std::size_t first = 0; first < kAnchorCount;
         ++first) {
        for (std::size_t second = first + 1;
             second < kAnchorCount; ++second) {
            const auto first_anchor =
                static_cast<ExtendedMidpointAnchor>(
                    first);
            const auto second_anchor =
                static_cast<ExtendedMidpointAnchor>(
                    second);
            const double direct =
                shorter_arc_midpoint_deg(
                    longitudes[first],
                    longitudes[second]);
            const double opposite =
                normalize_degrees(direct + 180.0);
            const auto direct_zodiac =
                zodiac_position(direct);
            const auto opposite_zodiac =
                zodiac_position(opposite);
            const auto direct_house =
                house_of_longitude(chart.houses,
                                   direct);
            const auto opposite_house =
                house_of_longitude(chart.houses,
                                   opposite);
            const std::string label =
                std::string(
                    extended_midpoint_anchor_name(
                        first_anchor)) +
                "/" +
                std::string(
                    extended_midpoint_anchor_name(
                        second_anchor));
            if (!direct_zodiac || !opposite_zodiac) {
                return std::unexpected(
                    label + ": zodiac position failed");
            }
            if (!direct_house) {
                return std::unexpected(
                    label + " direct house: " +
                    direct_house.error());
            }
            if (!opposite_house) {
                return std::unexpected(
                    label + " opposite house: " +
                    opposite_house.error());
            }
            result.positions.push_back(
                ExtendedMidpointPosition{
                    first_anchor,
                    second_anchor,
                    direct,
                    opposite,
                    *direct_zodiac,
                    *opposite_zodiac,
                    *direct_house,
                    *opposite_house});
        }
    }
    return result;
}

std::string_view
extended_midpoint_anchor_name(
    ExtendedMidpointAnchor anchor) noexcept {
    const std::size_t index =
        static_cast<std::size_t>(anchor);
    if (index < kBodyCount + 2) {
        return midpoint_anchor_name(
            static_cast<MidpointAnchor>(index));
    }
    const std::size_t lot_index =
        index - (kBodyCount + 2);
    if (lot_index < 7) {
        return lot_name(
            static_cast<LotKind>(lot_index));
    }
    return {};
}

std::expected<FirdariaSet, std::string> firdaria_periods(
    const Chart& chart, const FirdariaOptions& options) {
    if (!std::isfinite(options.year_days) ||
        options.year_days <= 0.0) {
        return std::unexpected(
            "firdaria year_days must be positive and finite");
    }
    if (options.cycle_count != 1 && options.cycle_count != 2) {
        return std::unexpected(
            "firdaria cycle_count must be 1 or 2");
    }
    if (options.max_level < 1 || options.max_level > 6) {
        return std::unexpected(
            "firdaria max_level must be in 1..6");
    }
    if (options.node_placement !=
            FirdariaNodePlacement::AfterAllPlanets &&
        options.node_placement !=
            FirdariaNodePlacement::AfterMars) {
        return std::unexpected(
            "firdaria node placement is invalid");
    }
    if (options.subperiod_method !=
            FirdariaSubperiodMethod::Equal &&
        options.subperiod_method !=
            FirdariaSubperiodMethod::AbProportional) {
        return std::unexpected(
            "firdaria subperiod method is invalid");
    }
    if (options.subperiod_method ==
            FirdariaSubperiodMethod::AbProportional &&
        !options.include_nodes) {
        return std::unexpected(
            "firdaria AB subperiod method requires "
            "include_nodes");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            "firdaria natal jd_tdb must be finite");
    }
    const BodyPosition* sun =
        find_chart_body(chart, Body::Sun);
    if (sun == nullptr) {
        return std::unexpected(
            "firdaria requires a Sun position");
    }
    if (!std::isfinite(sun->ecliptic.longitude_deg) ||
        !std::isfinite(sun->ecliptic.latitude_deg)) {
        return std::unexpected(
            "firdaria requires finite Sun longitude and latitude");
    }
    if (!std::isfinite(chart.orientation.gast_deg) ||
        !std::isfinite(
            chart.orientation.true_obliquity_deg) ||
        !valid_obliquity(
            chart.orientation.true_obliquity_deg)) {
        return std::unexpected(
            "firdaria requires finite Earth orientation and "
            "obliquity in (0, 90) degrees");
    }
    if (!std::isfinite(
            chart.request.location.longitude_deg) ||
        !valid_latitude(
            chart.request.location.latitude_deg)) {
        return std::unexpected(
            "firdaria requires a valid geographic location");
    }

    const bool day_chart = sun_above_horizon(chart, *sun);
    constexpr std::array<FirdariaRuler, 7> kChaldeanCycle = {
        FirdariaRuler::Sun, FirdariaRuler::Venus,
        FirdariaRuler::Mercury, FirdariaRuler::Moon,
        FirdariaRuler::Saturn, FirdariaRuler::Jupiter,
        FirdariaRuler::Mars,
    };
    const auto major_years =
        [](FirdariaRuler ruler) -> double {
        switch (ruler) {
            case FirdariaRuler::Sun: return 10.0;
            case FirdariaRuler::Venus: return 8.0;
            case FirdariaRuler::Mercury: return 13.0;
            case FirdariaRuler::Moon: return 9.0;
            case FirdariaRuler::Saturn: return 11.0;
            case FirdariaRuler::Jupiter: return 12.0;
            case FirdariaRuler::Mars: return 7.0;
            case FirdariaRuler::NorthNode: return 3.0;
            case FirdariaRuler::SouthNode: return 2.0;
        }
        return 0.0;
    };
    const auto cycle_index =
        [&](FirdariaRuler ruler) -> std::size_t {
        for (std::size_t index = 0;
             index < kChaldeanCycle.size(); ++index) {
            if (kChaldeanCycle[index] == ruler) {
                return index;
            }
        }
        return 0;
    };

    struct MajorSpec {
        FirdariaRuler ruler = FirdariaRuler::Sun;
        double years = 0.0;
    };
    std::vector<MajorSpec> sequence;
    const std::size_t start_index = day_chart ? 0 : 3;
    for (std::size_t offset = 0;
         offset < kChaldeanCycle.size(); ++offset) {
        const FirdariaRuler ruler =
            kChaldeanCycle[(start_index + offset) %
                           kChaldeanCycle.size()];
        sequence.push_back({ruler, major_years(ruler)});
    }
    if (options.include_nodes) {
        std::size_t insert_at = sequence.size();
        if (!day_chart &&
            options.node_placement ==
                FirdariaNodePlacement::AfterMars) {
            for (std::size_t index = 0;
                 index < sequence.size(); ++index) {
                if (sequence[index].ruler ==
                    FirdariaRuler::Mars) {
                    insert_at = index + 1;
                    break;
                }
            }
        }
        const std::array<MajorSpec, 2> nodes = {{
            {FirdariaRuler::NorthNode,
             major_years(FirdariaRuler::NorthNode)},
            {FirdariaRuler::SouthNode,
             major_years(FirdariaRuler::SouthNode)},
        }};
        sequence.insert(
            sequence.begin() +
                static_cast<std::ptrdiff_t>(insert_at),
            nodes.begin(), nodes.end());
    }

    const auto append_children =
        [&](auto&& self, FirdariaSubperiod& parent,
            std::uint8_t child_level) -> void {
        if (child_level > options.max_level ||
            parent.end_age_years <= parent.start_age_years) {
            return;
        }
        const double parent_years =
            parent.end_age_years - parent.start_age_years;
        if (options.subperiod_method ==
            FirdariaSubperiodMethod::AbProportional) {
            std::size_t start = 0;
            for (std::size_t index = 0;
                 index < sequence.size(); ++index) {
                if (sequence[index].ruler ==
                    parent.ruler) {
                    start = index;
                    break;
                }
            }
            constexpr double kAbTotalYears = 75.0;
            double cumulative_years = 0.0;
            for (std::size_t index = 0;
                 index < sequence.size(); ++index) {
                const FirdariaRuler sub_ruler =
                    sequence[(start + index) %
                             sequence.size()]
                        .ruler;
                const double next_years =
                    cumulative_years +
                    major_years(sub_ruler);
                const double start_age =
                    parent.start_age_years +
                    parent_years *
                        (cumulative_years / kAbTotalYears);
                const double end_age =
                    index + 1 == sequence.size()
                        ? parent.end_age_years
                        : parent.start_age_years +
                              parent_years *
                                  (next_years /
                                   kAbTotalYears);
                FirdariaSubperiod child{
                    sub_ruler,
                    start_age,
                    end_age,
                    chart.request.jd_tdb +
                        start_age * options.year_days,
                    chart.request.jd_tdb +
                        end_age * options.year_days,
                    {},
                };
                if (child_level < options.max_level) {
                    self(self, child,
                         static_cast<std::uint8_t>(
                             child_level + 1));
                }
                parent.children.push_back(
                    std::move(child));
                cumulative_years = next_years;
            }
        } else {
            const std::size_t start =
                cycle_index(parent.ruler);
            const double step = parent_years / 7.0;
            for (std::size_t index = 0; index < 7;
                 ++index) {
                const double start_age =
                    parent.start_age_years +
                    step *
                        static_cast<double>(index);
                const double end_age =
                    index + 1 == 7
                        ? parent.end_age_years
                        : parent.start_age_years +
                              step *
                                  static_cast<double>(
                                      index + 1);
                FirdariaSubperiod child{
                    kChaldeanCycle[
                        (start + index) %
                        kChaldeanCycle.size()],
                    start_age,
                    end_age,
                    chart.request.jd_tdb +
                        start_age * options.year_days,
                    chart.request.jd_tdb +
                        end_age * options.year_days,
                    {},
                };
                if (child_level < options.max_level) {
                    self(self, child,
                         static_cast<std::uint8_t>(
                             child_level + 1));
                }
                parent.children.push_back(
                    std::move(child));
            }
        }
    };

    FirdariaSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.year_days = options.year_days;
    result.day_chart = day_chart;
    result.include_nodes = options.include_nodes;
    result.node_placement = options.node_placement;
    result.subperiod_method = options.subperiod_method;
    result.include_node_subperiods =
        options.include_node_subperiods;
    result.cycle_count = options.cycle_count;
    result.max_level = options.max_level;
    result.majors.reserve(
        sequence.size() * options.cycle_count);
    double age_years = 0.0;
    for (std::size_t cycle = 0; cycle < options.cycle_count;
         ++cycle) {
        for (const MajorSpec& spec : sequence) {
            FirdariaMajorPeriod major;
            major.ruler = spec.ruler;
            major.start_age_years = age_years;
            major.end_age_years = age_years + spec.years;
            major.start_jd_tdb =
                chart.request.jd_tdb +
                major.start_age_years * options.year_days;
            major.end_jd_tdb =
                chart.request.jd_tdb +
                major.end_age_years * options.year_days;
            const bool is_node =
                spec.ruler == FirdariaRuler::NorthNode ||
                spec.ruler == FirdariaRuler::SouthNode;
            if (options.max_level >= 2 &&
                (!is_node ||
                 options.include_node_subperiods)) {
                if (options.subperiod_method ==
                    FirdariaSubperiodMethod::AbProportional) {
                    std::size_t start = 0;
                    for (std::size_t index = 0;
                         index < sequence.size(); ++index) {
                        if (sequence[index].ruler ==
                            spec.ruler) {
                            start = index;
                            break;
                        }
                    }
                    constexpr double kAbTotalYears = 75.0;
                    double cumulative_years = 0.0;
                    for (std::size_t index = 0;
                         index < sequence.size(); ++index) {
                        const FirdariaRuler sub_ruler =
                            sequence[(start + index) %
                                     sequence.size()]
                                .ruler;
                        const double next_years =
                            cumulative_years +
                            major_years(sub_ruler);
                        const double start_age =
                            major.start_age_years +
                            spec.years *
                                (cumulative_years /
                                 kAbTotalYears);
                        const double end_age =
                            index + 1 == sequence.size()
                                ? major.end_age_years
                                : major.start_age_years +
                                      spec.years *
                                          (next_years /
                                           kAbTotalYears);
                        FirdariaSubperiod child{
                            sub_ruler,
                            start_age,
                            end_age,
                            chart.request.jd_tdb +
                                start_age *
                                    options.year_days,
                            chart.request.jd_tdb +
                                end_age *
                                    options.year_days,
                            {},
                        };
                        if (options.max_level >= 3) {
                            append_children(
                                append_children, child, 3);
                        }
                        major.subperiods.push_back(
                            std::move(child));
                        cumulative_years = next_years;
                    }
                } else {
                    const std::size_t start =
                        is_node
                            ? cycle_index(
                                  FirdariaRuler::Mars)
                            : cycle_index(spec.ruler);
                    const double step = spec.years / 7.0;
                    for (std::size_t index = 0; index < 7;
                         ++index) {
                        const double start_age =
                            major.start_age_years +
                            step *
                                static_cast<double>(index);
                        const double end_age =
                            index + 1 == 7
                                ? major.end_age_years
                                : major.start_age_years +
                                      step *
                                          static_cast<double>(
                                              index + 1);
                        FirdariaSubperiod child{
                            kChaldeanCycle[
                                (start + index) %
                                kChaldeanCycle.size()],
                            start_age,
                            end_age,
                            chart.request.jd_tdb +
                                start_age *
                                    options.year_days,
                            chart.request.jd_tdb +
                                end_age *
                                    options.year_days,
                            {},
                        };
                        if (options.max_level >= 3) {
                            append_children(
                                append_children, child, 3);
                        }
                        major.subperiods.push_back(
                            std::move(child));
                    }
                }
            }
            age_years = major.end_age_years;
            result.majors.push_back(std::move(major));
        }
    }
    return result;
}

std::expected<FirdariaMoment, std::string> firdaria_at(
    const Chart& chart, double target_jd_tdb,
    const FirdariaOptions& options) {
    if (!std::isfinite(target_jd_tdb)) {
        return std::unexpected(
            "firdaria target jd_tdb must be finite");
    }
    const auto periods = firdaria_periods(chart, options);
    if (!periods) {
        return std::unexpected(periods.error());
    }
    if (target_jd_tdb < periods->natal_jd_tdb) {
        return std::unexpected(
            "firdaria target must not be before birth");
    }
    for (const FirdariaMajorPeriod& major :
         periods->majors) {
        if (target_jd_tdb < major.start_jd_tdb ||
            target_jd_tdb >= major.end_jd_tdb) {
            continue;
        }
        FirdariaMoment moment;
        moment.age_years =
            (target_jd_tdb - periods->natal_jd_tdb) /
            periods->year_days;
        moment.major = major;
        const FirdariaSubperiod* matched = nullptr;
        for (const FirdariaSubperiod& subperiod :
             major.subperiods) {
            if (target_jd_tdb >= subperiod.start_jd_tdb &&
                target_jd_tdb < subperiod.end_jd_tdb) {
                moment.subperiod = subperiod;
                matched = &subperiod;
                break;
            }
        }
        if (matched != nullptr) {
            for (std::uint8_t level = 3;
                 level <= options.max_level; ++level) {
                const FirdariaSubperiod* child_match =
                    nullptr;
                for (const FirdariaSubperiod& child :
                     matched->children) {
                    if (target_jd_tdb >=
                            child.start_jd_tdb &&
                        target_jd_tdb < child.end_jd_tdb) {
                        child_match = &child;
                        break;
                    }
                }
                if (child_match == nullptr) {
                    break;
                }
                if (level == 3) {
                    moment.subsubperiod = *child_match;
                } else if (level == 4) {
                    moment.subsubsubperiod = *child_match;
                } else {
                    moment.deeper_subperiods.push_back(
                        *child_match);
                }
                matched = child_match;
            }
        }
        return moment;
    }
    return std::unexpected(
        "firdaria target is outside the period table");
}

std::expected<ProfectionResult, std::string> profection_at(
    const Chart& chart, double target_jd_tdb,
    const ProfectionOptions& options) {
    if (!std::isfinite(options.year_days) ||
        options.year_days <= 0.0) {
        return std::unexpected(
            "profection year_days must be positive and finite");
    }
    if (options.direction !=
            ProfectionDirection::Direct &&
        options.direction !=
            ProfectionDirection::Converse) {
        return std::unexpected(
            "profection direction is invalid");
    }
    if (options.division !=
            ProfectionDivision::TwelveEqual &&
        options.division !=
            ProfectionDivision::ThirteenEqual) {
        return std::unexpected(
            "profection division is invalid");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            "profection natal jd_tdb must be finite");
    }
    if (!std::isfinite(target_jd_tdb)) {
        return std::unexpected(
            "profection target jd_tdb must be finite");
    }
    if (target_jd_tdb < chart.request.jd_tdb) {
        return std::unexpected(
            "profection target must not be before birth");
    }

    double origin_longitude = 0.0;
    if (options.origin_longitude_deg) {
        if (!std::isfinite(
                *options.origin_longitude_deg)) {
            return std::unexpected(
                "profection origin longitude must be finite");
        }
        origin_longitude =
            *options.origin_longitude_deg;
    } else {
        if (!std::isfinite(
                chart.angles.ascendant_deg)) {
            return std::unexpected(
                "profection requires a finite ascendant or "
                "explicit origin");
        }
        origin_longitude =
            chart.angles.ascendant_deg;
    }
    const double normalized_origin =
        normalize_degrees(origin_longitude);
    const auto origin_zodiac =
        zodiac_position(normalized_origin);
    if (!origin_zodiac) {
        return std::unexpected(
            "profection origin zodiac: " +
            origin_zodiac.error());
    }

    const double natal = chart.request.jd_tdb;
    const double age_years =
        (target_jd_tdb - natal) / options.year_days;
    if (!std::isfinite(age_years)) {
        return std::unexpected(
            "profection age is not finite");
    }
    constexpr double kMaxExactAgeYears =
        9007199254740992.0;  // 2^53
    if (age_years >= kMaxExactAgeYears) {
        return std::unexpected(
            "profection age is too large");
    }
    const double floored = std::floor(age_years);
    std::uint64_t completed_years =
        floored <= 0.0
            ? 0
            : static_cast<std::uint64_t>(floored);
    while (completed_years > 0 &&
           target_jd_tdb <
               natal +
                   static_cast<double>(completed_years) *
                       options.year_days) {
        --completed_years;
    }
    while (target_jd_tdb >=
           natal +
               static_cast<double>(completed_years + 1) *
                   options.year_days) {
        ++completed_years;
    }
    const double year_start =
        natal +
        static_cast<double>(completed_years) *
            options.year_days;
    const double year_end =
        natal +
        static_cast<double>(completed_years + 1) *
            options.year_days;

    const std::uint8_t divisions =
        options.division ==
                ProfectionDivision::ThirteenEqual
            ? 13
            : 12;
    const double month_length =
        options.year_days /
        static_cast<double>(divisions);
    std::uint8_t month_index = 0;
    if (target_jd_tdb > year_start) {
        const double month_position = std::floor(
            (target_jd_tdb - year_start) /
            month_length);
        if (month_position > 0.0) {
            month_index = static_cast<std::uint8_t>(
                std::min(
                    month_position,
                    static_cast<double>(divisions - 1)));
        }
    }
    while (month_index > 0 &&
           target_jd_tdb <
               year_start +
                   static_cast<double>(month_index) *
                       month_length) {
        --month_index;
    }
    while (month_index < divisions - 1 &&
           target_jd_tdb >=
               year_start +
                   static_cast<double>(month_index + 1) *
                       month_length) {
        ++month_index;
    }
    const double month_start =
        year_start +
        static_cast<double>(month_index) *
            month_length;
    const double month_end =
        month_index == divisions - 1
            ? year_end
            : year_start +
                  static_cast<double>(month_index + 1) *
                      month_length;
    const double day_length =
        month_length / static_cast<double>(divisions);
    std::uint8_t day_index = 0;
    if (target_jd_tdb > month_start) {
        const double day_position = std::floor(
            (target_jd_tdb - month_start) /
            day_length);
        if (day_position > 0.0) {
            day_index = static_cast<std::uint8_t>(
                std::min(
                    day_position,
                    static_cast<double>(divisions - 1)));
        }
    }
    while (day_index > 0 &&
           target_jd_tdb <
               month_start +
                   static_cast<double>(day_index) *
                       day_length) {
        --day_index;
    }
    while (day_index < divisions - 1 &&
           target_jd_tdb >=
               month_start +
                   static_cast<double>(day_index + 1) *
                       day_length) {
        ++day_index;
    }
    const double day_start =
        month_start +
        static_cast<double>(day_index) * day_length;
    const double day_end =
        day_index == divisions - 1
            ? month_end
            : month_start +
                  static_cast<double>(day_index + 1) *
                      day_length;
    const double hour_length =
        day_length / static_cast<double>(divisions);
    std::uint8_t hour_index = 0;
    if (target_jd_tdb > day_start) {
        const double hour_position = std::floor(
            (target_jd_tdb - day_start) / hour_length);
        if (hour_position > 0.0) {
            hour_index = static_cast<std::uint8_t>(
                std::min(
                    hour_position,
                    static_cast<double>(divisions - 1)));
        }
    }
    while (hour_index > 0 &&
           target_jd_tdb <
               day_start +
                   static_cast<double>(hour_index) *
                       hour_length) {
        --hour_index;
    }
    while (hour_index < divisions - 1 &&
           target_jd_tdb >=
               day_start +
                   static_cast<double>(hour_index + 1) *
                       hour_length) {
        ++hour_index;
    }
    const double hour_start =
        day_start +
        static_cast<double>(hour_index) * hour_length;
    const double hour_end =
        hour_index == divisions - 1
            ? day_end
            : day_start +
                  static_cast<double>(hour_index + 1) *
                      hour_length;

    const std::size_t origin_index =
        static_cast<std::size_t>(
            origin_zodiac->sign);
    const std::size_t year_steps =
        static_cast<std::size_t>(
            completed_years % 12);
    const auto profected_sign =
        [&](std::size_t steps) -> ZodiacSign {
        const std::size_t offset = steps % 12;
        const std::size_t effective =
            options.direction ==
                    ProfectionDirection::Direct
                ? offset
                : (12 - offset) % 12;
        return static_cast<ZodiacSign>(
            (origin_index + effective) % 12);
    };
    const auto ruler_for_sign =
        [](ZodiacSign sign) -> ProfectionRuler {
        return kProfectionSignRulers[
            static_cast<std::size_t>(sign)];
    };
    const ZodiacSign year_sign =
        profected_sign(year_steps);
    const std::size_t month_steps =
        (year_steps +
         static_cast<std::size_t>(month_index)) %
        12;
    const ZodiacSign month_sign =
        profected_sign(month_steps);
    const std::size_t day_steps =
        (year_steps +
         static_cast<std::size_t>(month_index) +
         static_cast<std::size_t>(day_index)) %
        12;
    const ZodiacSign day_sign =
        profected_sign(day_steps);
    const std::size_t hour_steps =
        (day_steps +
         static_cast<std::size_t>(hour_index)) %
        12;
    const ZodiacSign hour_sign =
        profected_sign(hour_steps);

    ProfectionResult result;
    result.natal_jd_tdb = natal;
    result.target_jd_tdb = target_jd_tdb;
    result.year_days = options.year_days;
    result.age_years = age_years;
    result.completed_years = completed_years;
    result.origin_longitude_deg = normalized_origin;
    result.origin_zodiac = *origin_zodiac;
    result.direction = options.direction;
    result.month_index = month_index;
    result.year = ProfectionPeriod{
        year_sign,
        ruler_for_sign(year_sign),
        static_cast<std::uint8_t>(year_steps + 1),
        year_start,
        year_end,
    };
    result.month = ProfectionPeriod{
        month_sign,
        ruler_for_sign(month_sign),
        static_cast<std::uint8_t>(month_steps + 1),
        month_start,
        month_end,
    };
    result.day_index = day_index;
    result.day = ProfectionPeriod{
        day_sign,
        ruler_for_sign(day_sign),
        static_cast<std::uint8_t>(day_steps + 1),
        day_start,
        day_end,
    };
    result.hour_index = hour_index;
    result.hour = ProfectionPeriod{
        hour_sign,
        ruler_for_sign(hour_sign),
        static_cast<std::uint8_t>(hour_steps + 1),
        hour_start,
        hour_end,
    };
    result.division = options.division;
    return result;
}

std::expected<FixedMonthProfectionResult, std::string>
fixed_month_profection_at(
    const Chart& chart, double target_jd_tdb,
    const FixedMonthProfectionOptions& options) {
    constexpr std::string_view kFeature =
        "fixed month profection";
    if (!std::isfinite(options.days_per_month) ||
        options.days_per_month <= 0.0) {
        return std::unexpected(
            std::string(kFeature) +
            " days_per_month must be positive and finite");
    }
    if (options.direction !=
            ProfectionDirection::Direct &&
        options.direction !=
            ProfectionDirection::Converse) {
        return std::unexpected(
            std::string(kFeature) + " direction is invalid");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            std::string(kFeature) +
            " natal jd_tdb must be finite");
    }
    if (!std::isfinite(target_jd_tdb)) {
        return std::unexpected(
            std::string(kFeature) +
            " target jd_tdb must be finite");
    }
    const double natal = chart.request.jd_tdb;
    if (target_jd_tdb < natal) {
        return std::unexpected(
            std::string(kFeature) +
            " target must not be before birth");
    }
    double origin_longitude = 0.0;
    if (options.origin_longitude_deg) {
        if (!std::isfinite(
                *options.origin_longitude_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " origin longitude must be finite");
        }
        origin_longitude =
            *options.origin_longitude_deg;
    } else {
        if (!std::isfinite(
                chart.angles.ascendant_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires a finite ascendant or "
                "explicit origin");
        }
        origin_longitude =
            chart.angles.ascendant_deg;
    }
    const double normalized_origin =
        normalize_degrees(origin_longitude);
    const auto origin_zodiac =
        zodiac_position(normalized_origin);
    if (!origin_zodiac) {
        return std::unexpected(
            std::string(kFeature) + " origin zodiac: " +
            origin_zodiac.error());
    }
    const double age =
        (target_jd_tdb - natal) /
        options.days_per_month;
    if (!std::isfinite(age)) {
        return std::unexpected(
            std::string(kFeature) +
            " age is not finite");
    }
    constexpr double kMaxExactAgeYears =
        9007199254740992.0;  // 2^53
    if (age >= kMaxExactAgeYears) {
        return std::unexpected(
            std::string(kFeature) +
            " age is too large");
    }
    const double floored = std::floor(age);
    std::uint64_t completed_months =
        floored <= 0.0
            ? 0
            : static_cast<std::uint64_t>(floored);
    while (completed_months > 0 &&
           target_jd_tdb <
               natal +
                   static_cast<double>(completed_months) *
                       options.days_per_month) {
        --completed_months;
    }
    while (target_jd_tdb >=
           natal +
               static_cast<double>(completed_months + 1) *
                   options.days_per_month) {
        ++completed_months;
    }
    const double month_start =
        natal +
        static_cast<double>(completed_months) *
            options.days_per_month;
    const double month_end =
        natal +
        static_cast<double>(completed_months + 1) *
            options.days_per_month;
    const std::size_t steps =
        static_cast<std::size_t>(completed_months % 12);
    const std::size_t origin_index =
        static_cast<std::size_t>(origin_zodiac->sign);
    const std::size_t effective =
        options.direction ==
                ProfectionDirection::Direct
            ? steps
            : (12 - steps) % 12;
    const ZodiacSign sign = static_cast<ZodiacSign>(
        (origin_index + effective) % 12);
    const ProfectionRuler ruler =
        kProfectionSignRulers[
            static_cast<std::size_t>(sign)];
    FixedMonthProfectionResult result;
    result.natal_jd_tdb = natal;
    result.target_jd_tdb = target_jd_tdb;
    result.days_per_month = options.days_per_month;
    result.origin_longitude_deg = normalized_origin;
    result.origin_zodiac = *origin_zodiac;
    result.direction = options.direction;
    result.completed_months = completed_months;
    result.month_index =
        static_cast<std::uint8_t>(steps);
    result.month = ProfectionPeriod{
        sign,
        ruler,
        static_cast<std::uint8_t>(steps + 1),
        month_start,
        month_end,
    };
    return result;
}

std::expected<FixedDayProfectionResult, std::string>
fixed_day_profection_at(
    const Chart& chart, double target_jd_tdb,
    const FixedDayProfectionOptions& options) {
    constexpr std::string_view kFeature =
        "fixed day profection";
    if (!std::isfinite(options.days_per_house) ||
        options.days_per_house <= 0.0) {
        return std::unexpected(
            std::string(kFeature) +
            " days_per_house must be positive and finite");
    }
    if (options.direction !=
            ProfectionDirection::Direct &&
        options.direction !=
            ProfectionDirection::Converse) {
        return std::unexpected(
            std::string(kFeature) + " direction is invalid");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            std::string(kFeature) +
            " natal jd_tdb must be finite");
    }
    if (!std::isfinite(target_jd_tdb)) {
        return std::unexpected(
            std::string(kFeature) +
            " target jd_tdb must be finite");
    }
    const double natal = chart.request.jd_tdb;
    if (target_jd_tdb < natal) {
        return std::unexpected(
            std::string(kFeature) +
            " target must not be before birth");
    }
    double origin_longitude = 0.0;
    if (options.origin_longitude_deg) {
        if (!std::isfinite(
                *options.origin_longitude_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " origin longitude must be finite");
        }
        origin_longitude =
            *options.origin_longitude_deg;
    } else {
        if (!std::isfinite(
                chart.angles.ascendant_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires a finite ascendant or "
                "explicit origin");
        }
        origin_longitude =
            chart.angles.ascendant_deg;
    }
    const double normalized_origin =
        normalize_degrees(origin_longitude);
    const auto origin_zodiac =
        zodiac_position(normalized_origin);
    if (!origin_zodiac) {
        return std::unexpected(
            std::string(kFeature) + " origin zodiac: " +
            origin_zodiac.error());
    }
    const double age =
        (target_jd_tdb - natal) /
        options.days_per_house;
    if (!std::isfinite(age)) {
        return std::unexpected(
            std::string(kFeature) +
            " age is not finite");
    }
    constexpr double kMaxExactAgeYears =
        9007199254740992.0;  // 2^53
    if (age >= kMaxExactAgeYears) {
        return std::unexpected(
            std::string(kFeature) +
            " age is too large");
    }
    const double floored = std::floor(age);
    std::uint64_t completed_days =
        floored <= 0.0
            ? 0
            : static_cast<std::uint64_t>(floored);
    while (completed_days > 0 &&
           target_jd_tdb <
               natal +
                   static_cast<double>(completed_days) *
                       options.days_per_house) {
        --completed_days;
    }
    while (target_jd_tdb >=
           natal +
               static_cast<double>(completed_days + 1) *
                   options.days_per_house) {
        ++completed_days;
    }
    const double day_start =
        natal +
        static_cast<double>(completed_days) *
            options.days_per_house;
    const double day_end =
        natal +
        static_cast<double>(completed_days + 1) *
            options.days_per_house;
    const std::size_t steps =
        static_cast<std::size_t>(completed_days % 12);
    const std::size_t origin_index =
        static_cast<std::size_t>(origin_zodiac->sign);
    const std::size_t effective =
        options.direction ==
                ProfectionDirection::Direct
            ? steps
            : (12 - steps) % 12;
    const ZodiacSign sign = static_cast<ZodiacSign>(
        (origin_index + effective) % 12);
    const ProfectionRuler ruler =
        kProfectionSignRulers[
            static_cast<std::size_t>(sign)];
    FixedDayProfectionResult result;
    result.natal_jd_tdb = natal;
    result.target_jd_tdb = target_jd_tdb;
    result.days_per_house = options.days_per_house;
    result.origin_longitude_deg = normalized_origin;
    result.origin_zodiac = *origin_zodiac;
    result.direction = options.direction;
    result.completed_days = completed_days;
    result.day_index =
        static_cast<std::uint8_t>(steps);
    result.day = ProfectionPeriod{
        sign,
        ruler,
        static_cast<std::uint8_t>(steps + 1),
        day_start,
        day_end,
    };
    return result;
}

std::expected<SolarProfectionResult, std::string>
solar_profection_at(
    const EphemerisProvider& provider, const Chart& chart,
    double target_jd_tdb,
    const SolarProfectionOptions& options) {
    constexpr std::string_view kFeature = "solar profection";
    if (options.direction !=
            ProfectionDirection::Direct &&
        options.direction !=
            ProfectionDirection::Converse) {
        return std::unexpected(
            std::string(kFeature) + " direction is invalid");
    }
    if (options.month_division !=
            SolarProfectionMonthDivision::SunAdvance &&
        options.month_division !=
            SolarProfectionMonthDivision::TwelveEqual &&
        options.month_division !=
            SolarProfectionMonthDivision::ThirteenEqual) {
        return std::unexpected(
            std::string(kFeature) +
            " month division is invalid");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            std::string(kFeature) +
            " natal jd_tdb must be finite");
    }
    if (!std::isfinite(target_jd_tdb)) {
        return std::unexpected(
            std::string(kFeature) +
            " target jd_tdb must be finite");
    }
    const double natal = chart.request.jd_tdb;
    if (target_jd_tdb < natal) {
        return std::unexpected(
            std::string(kFeature) +
            " target must not be before birth");
    }
    const BodyPosition* sun_position =
        find_chart_body(chart, Body::Sun);
    if (sun_position == nullptr) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a natal Sun position");
    }
    const double natal_sun =
        sun_position->ecliptic.longitude_deg;
    if (!std::isfinite(natal_sun)) {
        return std::unexpected(
            std::string(kFeature) +
            " natal Sun longitude must be finite");
    }

    double origin_longitude = 0.0;
    if (options.origin_longitude_deg) {
        if (!std::isfinite(
                *options.origin_longitude_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " origin longitude must be finite");
        }
        origin_longitude =
            *options.origin_longitude_deg;
    } else {
        if (!std::isfinite(
                chart.angles.ascendant_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires a finite ascendant or explicit "
                "origin");
        }
        origin_longitude =
            chart.angles.ascendant_deg;
    }
    const double normalized_origin =
        normalize_degrees(origin_longitude);
    const auto origin_zodiac =
        zodiac_position(normalized_origin);
    if (!origin_zodiac) {
        return std::unexpected(
            std::string(kFeature) + " origin zodiac: " +
            origin_zodiac.error());
    }

    const auto target_sun =
        provider.apparent_geocentric_ecliptic(
            Body::Sun, target_jd_tdb);
    if (!target_sun) {
        return std::unexpected(
            std::string(kFeature) + " target Sun: " +
            target_sun.error());
    }
    if (!std::isfinite(target_sun->longitude_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " target Sun longitude must be finite");
    }

    constexpr double kMeanSolarYearDays = 365.2422;
    const double elapsed_days =
        target_jd_tdb - natal;
    const double age_years =
        elapsed_days / kMeanSolarYearDays;
    if (!std::isfinite(age_years)) {
        return std::unexpected(
            std::string(kFeature) +
            " age is not finite");
    }
    constexpr double kMaxExactAgeYears =
        9007199254740992.0;  // 2^53
    if (age_years >= kMaxExactAgeYears) {
        return std::unexpected(
            std::string(kFeature) + " age is too large");
    }
    std::uint64_t year_index =
        age_years <= 0.0
            ? 0
            : static_cast<std::uint64_t>(
                  std::floor(age_years));

    constexpr double kReturnSearchSpanDays = 3.0;
    const auto solar_return =
        [&](std::uint64_t index)
        -> std::expected<double, std::string> {
        if (index == 0) {
            return natal;
        }
        const double estimate =
            natal +
            static_cast<double>(index) *
                kMeanSolarYearDays;
        if (!std::isfinite(estimate)) {
            return std::unexpected(
                std::string(kFeature) +
                " solar return estimate is not finite");
        }
        const auto found = find_return(
            provider, ReturnBody::Sun, natal_sun,
            estimate, kReturnSearchSpanDays);
        if (!found) {
            return std::unexpected(
                std::string(kFeature) +
                " solar return: " + found.error());
        }
        if (!std::isfinite(found->jd_tdb)) {
            return std::unexpected(
                std::string(kFeature) +
                " solar return time is not finite");
        }
        return found->jd_tdb;
    };
    const auto year_bounds =
        [&](std::uint64_t index)
        -> std::expected<std::pair<double, double>,
                         std::string> {
        double start = natal;
        if (index > 0) {
            const auto found = solar_return(index);
            if (!found) {
                return std::unexpected(found.error());
            }
            start = *found;
        }
        const auto end = solar_return(index + 1);
        if (!end) {
            return std::unexpected(end.error());
        }
        if (!(start < *end)) {
            return std::unexpected(
                std::string(kFeature) +
                " solar year bounds are invalid");
        }
        return std::pair<double, double>{start, *end};
    };

    auto bounds = year_bounds(year_index);
    if (!bounds) {
        return std::unexpected(bounds.error());
    }
    int adjustments = 0;
    while (target_jd_tdb < bounds->first &&
           year_index > 0) {
        if (++adjustments > 8) {
            return std::unexpected(
                std::string(kFeature) +
                " cannot bracket target solar year");
        }
        --year_index;
        bounds = year_bounds(year_index);
        if (!bounds) {
            return std::unexpected(bounds.error());
        }
    }
    while (target_jd_tdb >= bounds->second) {
        if (++adjustments > 8) {
            return std::unexpected(
                std::string(kFeature) +
                " cannot bracket target solar year");
        }
        ++year_index;
        bounds = year_bounds(year_index);
        if (!bounds) {
            return std::unexpected(bounds.error());
        }
    }

    constexpr double kAngleToleranceDeg = 1e-9;
    double sun_advance = normalize_degrees(
        target_sun->longitude_deg - natal_sun);
    if (sun_advance >= 360.0 - kAngleToleranceDeg) {
        sun_advance = 0.0;
    }
    std::uint8_t month_index = 0;
    double month_start = bounds->first;
    double month_end = bounds->second;
    if (options.month_division ==
        SolarProfectionMonthDivision::SunAdvance) {
        const double month_position = std::floor(
            (sun_advance + kAngleToleranceDeg) / 30.0);
        month_index = static_cast<std::uint8_t>(
            std::min(month_position, 11.0));
        const auto month_longitude =
            [&](std::uint8_t month) {
            return normalize_degrees(
                natal_sun +
                30.0 * static_cast<double>(month));
        };
        constexpr double kMonthSearchShiftDays = 15.0;
        constexpr double kMonthSearchSpanDays = 30.0;
        if (month_index > 0) {
            const auto found = find_return(
                provider, ReturnBody::Sun,
                month_longitude(month_index),
                target_jd_tdb -
                    kMonthSearchShiftDays,
                kMonthSearchSpanDays);
            if (!found) {
                return std::unexpected(
                    std::string(kFeature) +
                    " solar month start: " +
                    found.error());
            }
            month_start = found->jd_tdb;
        }
        if (month_index < 11) {
            const auto found = find_return(
                provider, ReturnBody::Sun,
                month_longitude(
                    static_cast<std::uint8_t>(
                        month_index + 1)),
                target_jd_tdb +
                    kMonthSearchShiftDays,
                kMonthSearchSpanDays);
            if (!found) {
                return std::unexpected(
                    std::string(kFeature) +
                    " solar month end: " +
                    found.error());
            }
            month_end = found->jd_tdb;
        }
    } else {
        const std::size_t division_count =
            options.month_division ==
                    SolarProfectionMonthDivision::TwelveEqual
                ? 12
                : 13;
        const double year_length =
            bounds->second - bounds->first;
        const double month_length =
            year_length /
            static_cast<double>(division_count);
        if (!(month_length > 0.0) ||
            !std::isfinite(month_length)) {
            return std::unexpected(
                std::string(kFeature) +
                " solar year length is invalid");
        }
        const double position = std::floor(
            (target_jd_tdb - bounds->first) /
            month_length);
        std::size_t index = 0;
        if (position > 0.0) {
            const double capped = std::min(
                position,
                static_cast<double>(
                    division_count - 1));
            index = static_cast<std::size_t>(capped);
        }
        if (index >= division_count) {
            index = division_count - 1;
        }
        const auto month_start_for =
            [&](std::size_t slot) {
            return slot == 0
                       ? bounds->first
                       : bounds->first +
                             static_cast<double>(slot) *
                                 month_length;
        };
        const auto month_end_for =
            [&](std::size_t slot) {
            return slot + 1 == division_count
                       ? bounds->second
                       : bounds->first +
                             static_cast<double>(slot + 1) *
                                 month_length;
        };
        while (index > 0 &&
               target_jd_tdb <
                   month_start_for(index)) {
            --index;
        }
        while (index + 1 < division_count &&
               target_jd_tdb >=
                   month_end_for(index)) {
            ++index;
        }
        month_start = month_start_for(index);
        month_end = month_end_for(index);
        month_index =
            static_cast<std::uint8_t>(index);
    }
    if (!(month_start < month_end)) {
        return std::unexpected(
            std::string(kFeature) +
            " solar month bounds are invalid");
    }

    const std::size_t origin_index =
        static_cast<std::size_t>(
            origin_zodiac->sign);
    const std::size_t year_steps =
        static_cast<std::size_t>(
            year_index % 12);
    const auto profected_sign =
        [&](std::size_t steps) -> ZodiacSign {
        const std::size_t offset = steps % 12;
        const std::size_t effective =
            options.direction ==
                    ProfectionDirection::Direct
                ? offset
                : (12 - offset) % 12;
        return static_cast<ZodiacSign>(
            (origin_index + effective) % 12);
    };
    const auto ruler_for_sign =
        [](ZodiacSign sign) -> ProfectionRuler {
        return kProfectionSignRulers[
            static_cast<std::size_t>(sign)];
    };
    const ZodiacSign year_sign =
        profected_sign(year_steps);
    const std::size_t month_steps =
        (year_steps +
         static_cast<std::size_t>(month_index)) %
        12;
    const ZodiacSign month_sign =
        profected_sign(month_steps);

    SolarProfectionResult result;
    result.natal_jd_tdb = natal;
    result.target_jd_tdb = target_jd_tdb;
    result.natal_sun_longitude_deg = natal_sun;
    result.target_sun_longitude_deg =
        target_sun->longitude_deg;
    result.sun_advance_deg = sun_advance;
    result.completed_years = year_index;
    result.origin_longitude_deg = normalized_origin;
    result.origin_zodiac = *origin_zodiac;
    result.direction = options.direction;
    result.month_index = month_index;
    result.year = ProfectionPeriod{
        year_sign,
        ruler_for_sign(year_sign),
        static_cast<std::uint8_t>(year_steps + 1),
        bounds->first,
        bounds->second,
    };
    result.month = ProfectionPeriod{
        month_sign,
        ruler_for_sign(month_sign),
        static_cast<std::uint8_t>(month_steps + 1),
        month_start,
        month_end,
    };
    result.month_division = options.month_division;
    return result;
}

std::string_view medieval_profection_origin_name(
    MedievalProfectionOrigin origin) noexcept {
    switch (origin) {
        case MedievalProfectionOrigin::Ascendant:
            return "上升点";
        case MedievalProfectionOrigin::Midheaven:
            return "中天";
        case MedievalProfectionOrigin::Fortune:
            return "福点";
        case MedievalProfectionOrigin::Spirit:
            return "精神点";
        case MedievalProfectionOrigin::Sun:
            return "太阳";
        case MedievalProfectionOrigin::Moon:
            return "月亮";
    }
    return std::string_view{};
}

std::expected<MedievalProfectionResult, std::string>
medieval_profection_at(
    const Chart& chart, double target_jd_tdb,
    const MedievalProfectionOptions& options) {
    constexpr std::string_view kFeature =
        "medieval profection";
    if (!std::isfinite(options.year_days) ||
        options.year_days <= 0.0) {
        return std::unexpected(
            std::string(kFeature) +
            " year_days must be positive and finite");
    }
    if (options.direction !=
            ProfectionDirection::Direct &&
        options.direction !=
            ProfectionDirection::Converse) {
        return std::unexpected(
            std::string(kFeature) +
            " direction is invalid");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            std::string(kFeature) +
            " natal jd_tdb must be finite");
    }
    if (!std::isfinite(target_jd_tdb)) {
        return std::unexpected(
            std::string(kFeature) +
            " target jd_tdb must be finite");
    }
    if (target_jd_tdb < chart.request.jd_tdb) {
        return std::unexpected(
            std::string(kFeature) +
            " target must not be before birth");
    }

    switch (options.origin) {
        case MedievalProfectionOrigin::Ascendant:
        case MedievalProfectionOrigin::Midheaven:
        case MedievalProfectionOrigin::Fortune:
        case MedievalProfectionOrigin::Spirit:
        case MedievalProfectionOrigin::Sun:
        case MedievalProfectionOrigin::Moon:
            break;
        default:
            return std::unexpected(
                std::string(kFeature) +
                " origin is invalid");
    }
    if (options.origin_longitude_deg &&
        options.origin !=
            MedievalProfectionOrigin::Ascendant) {
        return std::unexpected(
            std::string(kFeature) +
            " origin conflicts with explicit longitude");
    }
    double origin_longitude = 0.0;
    if (options.origin_longitude_deg) {
        if (!std::isfinite(
                *options.origin_longitude_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " origin longitude must be finite");
        }
        origin_longitude =
            *options.origin_longitude_deg;
    } else {
        switch (options.origin) {
            case MedievalProfectionOrigin::Ascendant:
                if (!std::isfinite(
                        chart.angles.ascendant_deg)) {
                    return std::unexpected(
                        std::string(kFeature) +
                        " requires a finite ascendant or "
                        "explicit origin");
                }
                origin_longitude =
                    chart.angles.ascendant_deg;
                break;
            case MedievalProfectionOrigin::Midheaven:
                if (!std::isfinite(
                        chart.angles.midheaven_deg)) {
                    return std::unexpected(
                        std::string(kFeature) +
                        " requires a finite midheaven for "
                        "the selected origin");
                }
                origin_longitude =
                    chart.angles.midheaven_deg;
                break;
            case MedievalProfectionOrigin::Fortune:
            case MedievalProfectionOrigin::Spirit: {
                const auto lots = hermetic_lots(chart);
                if (!lots) {
                    return std::unexpected(
                        std::string(kFeature) +
                        " hermes lots: " + lots.error());
                }
                origin_longitude =
                    lots->positions[
                        options.origin ==
                                MedievalProfectionOrigin::Fortune
                            ? 0
                            : 1]
                        .longitude_deg;
                break;
            }
            case MedievalProfectionOrigin::Sun:
            case MedievalProfectionOrigin::Moon: {
                const Body body =
                    options.origin ==
                            MedievalProfectionOrigin::Sun
                        ? Body::Sun
                        : Body::Moon;
                const BodyPosition* position =
                    find_chart_body(chart, body);
                if (position == nullptr) {
                    return std::unexpected(
                        std::string(kFeature) +
                        " requires " +
                        (body == Body::Sun ? "the Sun"
                                           : "the Moon") +
                        " position");
                }
                origin_longitude =
                    position->ecliptic.longitude_deg;
                if (!std::isfinite(origin_longitude)) {
                    return std::unexpected(
                        std::string(kFeature) +
                        " origin longitude must be finite");
                }
                break;
            }
        }
    }
    const double normalized_origin =
        normalize_degrees(origin_longitude);
    const auto origin_zodiac =
        zodiac_position(normalized_origin);
    if (!origin_zodiac) {
        return std::unexpected(
            std::string(kFeature) +
            " origin zodiac: " +
            origin_zodiac.error());
    }

    const double natal = chart.request.jd_tdb;
    const double age_years =
        (target_jd_tdb - natal) / options.year_days;
    if (!std::isfinite(age_years)) {
        return std::unexpected(
            std::string(kFeature) +
            " age is not finite");
    }
    constexpr double kMaxExactAgeYears =
        9007199254740992.0;  // 2^53
    if (age_years >= kMaxExactAgeYears) {
        return std::unexpected(
            std::string(kFeature) +
            " age is too large");
    }
    const double floored = std::floor(age_years);
    std::uint64_t completed_years =
        floored <= 0.0
            ? 0
            : static_cast<std::uint64_t>(floored);
    while (completed_years > 0 &&
           target_jd_tdb <
               natal +
                   static_cast<double>(completed_years) *
                       options.year_days) {
        --completed_years;
    }
    while (target_jd_tdb >=
           natal +
               static_cast<double>(completed_years + 1) *
                   options.year_days) {
        ++completed_years;
    }

    const double sign =
        options.direction ==
                ProfectionDirection::Direct
            ? 1.0
            : -1.0;
    const double shift_deg =
        sign * 30.0 * age_years;
    if (!std::isfinite(shift_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " shift is not finite");
    }
    const double progressed_longitude_deg =
        normalize_degrees(
            normalized_origin + shift_deg);
    constexpr double kBoundaryEpsilonDeg = 1e-9;
    double normalized_progressed =
        progressed_longitude_deg;
    if (normalized_progressed >=
        360.0 - kBoundaryEpsilonDeg) {
        normalized_progressed = 0.0;
    }
    const auto progressed_zodiac =
        zodiac_position(normalized_progressed);
    if (!progressed_zodiac) {
        return std::unexpected(
            std::string(kFeature) +
            " progressed zodiac: " +
            progressed_zodiac.error());
    }

    const std::size_t origin_index =
        static_cast<std::size_t>(
            origin_zodiac->sign);
    const std::size_t year_steps =
        static_cast<std::size_t>(
            completed_years % 12);
    const std::size_t effective =
        options.direction ==
                ProfectionDirection::Direct
            ? year_steps
            : (12 - year_steps) % 12;
    const ZodiacSign year_sign =
        static_cast<ZodiacSign>(
            (origin_index + effective) % 12);

    MedievalProfectionResult result;
    result.natal_jd_tdb = natal;
    result.target_jd_tdb = target_jd_tdb;
    result.year_days = options.year_days;
    result.age_years = age_years;
    result.completed_years = completed_years;
    result.origin_longitude_deg = normalized_origin;
    result.origin_zodiac = *origin_zodiac;
    result.direction = options.direction;
    result.shift_deg = shift_deg;
    result.progressed_longitude_deg =
        normalized_progressed;
    result.progressed_zodiac = *progressed_zodiac;
    result.year_sign = year_sign;
    result.year_ruler =
        kProfectionSignRulers[
            static_cast<std::size_t>(
                year_sign)];
    result.origin = options.origin;
    return result;
}

std::expected<std::vector<MedievalProfectionAspect>, std::string>
medieval_profection_aspects(
    const Chart& chart,
    const MedievalProfectionAspectOptions& options) {
    constexpr std::string_view kFeature =
        "medieval profection aspects";
    if (!std::isfinite(options.year_days) ||
        options.year_days <= 0.0) {
        return std::unexpected(
            std::string(kFeature) +
            " year_days must be positive and finite");
    }
    if (!std::isfinite(options.max_age_years) ||
        options.max_age_years <= 0.0 ||
        options.max_age_years > 10000.0) {
        return std::unexpected(
            std::string(kFeature) +
            " max_age_years must be positive and finite and "
            "not exceed 10000");
    }
    if (options.direction !=
            ProfectionDirection::Direct &&
        options.direction !=
            ProfectionDirection::Converse) {
        return std::unexpected(
            std::string(kFeature) +
            " direction is invalid");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            std::string(kFeature) +
            " natal jd_tdb must be finite");
    }
    double origin_longitude = 0.0;
    if (options.origin_longitude_deg) {
        if (!std::isfinite(
                *options.origin_longitude_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " origin longitude must be finite");
        }
        origin_longitude =
            *options.origin_longitude_deg;
    } else {
        if (!std::isfinite(
                chart.angles.ascendant_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires a finite ascendant or explicit "
                "origin");
        }
        origin_longitude =
            chart.angles.ascendant_deg;
    }
    const double normalized_origin =
        normalize_degrees(origin_longitude);
    const auto longitudes_result =
        classical_planet_longitudes(
            chart, kFeature);
    if (!longitudes_result) {
        return std::unexpected(
            longitudes_result.error());
    }
    const auto& longitudes = *longitudes_result;
    struct PhaseSpec {
        AspectKind kind;
        double exact_angle;
    };
    constexpr std::array<PhaseSpec, 5> kPhases = {{
        {AspectKind::Conjunction, 0.0},
        {AspectKind::Sextile, 60.0},
        {AspectKind::Square, 90.0},
        {AspectKind::Trine, 120.0},
        {AspectKind::Opposition, 180.0},
    }};
    const bool direct =
        options.direction ==
        ProfectionDirection::Direct;
    std::vector<MedievalProfectionAspect> result;
    for (std::size_t index = 0;
         index < longitudes.size(); ++index) {
        const Body body =
            kClassicalBodyOrder[index];
        const double planet_longitude =
            longitudes[index];
        for (const PhaseSpec& phase : kPhases) {
            const std::size_t target_count =
                phase.exact_angle == 0.0 ||
                        phase.exact_angle == 180.0
                    ? 1
                    : 2;
            for (std::size_t target_index = 0;
                 target_index < target_count;
                 ++target_index) {
                const double signed_angle =
                    target_index == 0
                        ? phase.exact_angle
                        : -phase.exact_angle;
                const double target =
                    normalize_degrees(
                        planet_longitude +
                        signed_angle);
                const double base =
                    normalize_degrees(
                        direct
                            ? target -
                                  normalized_origin
                            : normalized_origin -
                                  target);
                if (base / 30.0 >
                    options.max_age_years) {
                    continue;
                }
                for (std::uint64_t cycle = 0;;
                     ++cycle) {
                    const double age =
                        (base +
                         360.0 *
                             static_cast<double>(
                                 cycle)) /
                        30.0;
                    if (age >
                        options.max_age_years) {
                        break;
                    }
                    const double jd =
                        chart.request.jd_tdb +
                        age * options.year_days;
                    if (!std::isfinite(jd)) {
                        return std::unexpected(
                            std::string(kFeature) +
                            " event time is not finite");
                    }
                    MedievalProfectionAspect event;
                    event.body = body;
                    event.aspect = phase.kind;
                    event.age_years = age;
                    event.jd_tdb = jd;
                    event.progressed_longitude_deg =
                        target;
                    result.push_back(event);
                }
            }
        }
    }
    std::sort(
        result.begin(), result.end(),
        [](const MedievalProfectionAspect& a,
           const MedievalProfectionAspect& b) {
            if (a.age_years != b.age_years) {
                return a.age_years < b.age_years;
            }
            if (a.body != b.body) {
                return static_cast<std::size_t>(
                           a.body) <
                       static_cast<std::size_t>(
                           b.body);
            }
            return static_cast<std::size_t>(
                       a.aspect) <
                   static_cast<std::size_t>(
                       b.aspect);
        });
    return result;
}

std::expected<std::vector<MedievalProfectionAngleAspect>, std::string>
medieval_profection_angle_aspects(
    const Chart& chart,
    const MedievalProfectionAspectOptions& options) {
    constexpr std::string_view kFeature =
        "medieval profection angle aspects";
    if (!std::isfinite(options.year_days) ||
        options.year_days <= 0.0) {
        return std::unexpected(
            std::string(kFeature) +
            " year_days must be positive and finite");
    }
    if (!std::isfinite(options.max_age_years) ||
        options.max_age_years <= 0.0 ||
        options.max_age_years > 10000.0) {
        return std::unexpected(
            std::string(kFeature) +
            " max_age_years must be positive and finite and "
            "not exceed 10000");
    }
    if (options.direction !=
            ProfectionDirection::Direct &&
        options.direction !=
            ProfectionDirection::Converse) {
        return std::unexpected(
            std::string(kFeature) +
            " direction is invalid");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            std::string(kFeature) +
            " natal jd_tdb must be finite");
    }
    double origin_longitude = 0.0;
    if (options.origin_longitude_deg) {
        if (!std::isfinite(
                *options.origin_longitude_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " origin longitude must be finite");
        }
        origin_longitude =
            *options.origin_longitude_deg;
    } else {
        if (!std::isfinite(
                chart.angles.ascendant_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires a finite ascendant or explicit "
                "origin");
        }
        origin_longitude =
            chart.angles.ascendant_deg;
    }
    const double normalized_origin =
        normalize_degrees(origin_longitude);
    const std::array<double, 2> target_longitudes = {
        chart.angles.ascendant_deg,
        chart.angles.midheaven_deg};
    for (const double target : target_longitudes) {
        if (!std::isfinite(target)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite ascendant and "
                "midheaven");
        }
    }
    struct PhaseSpec {
        AspectKind kind;
        double exact_angle;
    };
    constexpr std::array<PhaseSpec, 5> kPhases = {{
        {AspectKind::Conjunction, 0.0},
        {AspectKind::Sextile, 60.0},
        {AspectKind::Square, 90.0},
        {AspectKind::Trine, 120.0},
        {AspectKind::Opposition, 180.0},
    }};
    const bool direct =
        options.direction ==
        ProfectionDirection::Direct;
    std::vector<MedievalProfectionAngleAspect> result;
    for (std::size_t point_index = 0;
         point_index < target_longitudes.size();
         ++point_index) {
        const double target_longitude =
            target_longitudes[point_index];
        const ChartPoint point =
            static_cast<ChartPoint>(
                kBodyCount + point_index);
        for (const PhaseSpec& phase : kPhases) {
            const std::size_t target_count =
                phase.exact_angle == 0.0 ||
                        phase.exact_angle == 180.0
                    ? 1
                    : 2;
            for (std::size_t target_index = 0;
                 target_index < target_count;
                 ++target_index) {
                const double signed_angle =
                    target_index == 0
                        ? phase.exact_angle
                        : -phase.exact_angle;
                const double target =
                    normalize_degrees(
                        target_longitude +
                        signed_angle);
                const double base =
                    normalize_degrees(
                        direct
                            ? target -
                                  normalized_origin
                            : normalized_origin -
                                  target);
                if (base / 30.0 >
                    options.max_age_years) {
                    continue;
                }
                for (std::uint64_t cycle = 0;;
                     ++cycle) {
                    const double age =
                        (base +
                         360.0 *
                             static_cast<double>(
                                 cycle)) /
                        30.0;
                    if (age >
                        options.max_age_years) {
                        break;
                    }
                    const double jd =
                        chart.request.jd_tdb +
                        age * options.year_days;
                    if (!std::isfinite(jd)) {
                        return std::unexpected(
                            std::string(kFeature) +
                            " event time is not finite");
                    }
                    MedievalProfectionAngleAspect event;
                    event.point = point;
                    event.aspect = phase.kind;
                    event.age_years = age;
                    event.jd_tdb = jd;
                    event.progressed_longitude_deg =
                        target;
                    result.push_back(event);
                }
            }
        }
    }
    std::sort(
        result.begin(), result.end(),
        [](const MedievalProfectionAngleAspect& a,
           const MedievalProfectionAngleAspect& b) {
            if (a.age_years != b.age_years) {
                return a.age_years < b.age_years;
            }
            if (a.point != b.point) {
                return static_cast<std::size_t>(
                           a.point) <
                       static_cast<std::size_t>(
                           b.point);
            }
            return static_cast<std::size_t>(
                       a.aspect) <
                   static_cast<std::size_t>(
                       b.aspect);
        });
    return result;
}

std::expected<std::vector<MedievalProfectionLotAspect>, std::string>
medieval_profection_lot_aspects(
    const Chart& chart,
    const MedievalProfectionAspectOptions& options) {
    constexpr std::string_view kFeature =
        "medieval profection lot aspects";
    if (!std::isfinite(options.year_days) ||
        options.year_days <= 0.0) {
        return std::unexpected(
            std::string(kFeature) +
            " year_days must be positive and finite");
    }
    if (!std::isfinite(options.max_age_years) ||
        options.max_age_years <= 0.0 ||
        options.max_age_years > 10000.0) {
        return std::unexpected(
            std::string(kFeature) +
            " max_age_years must be positive and finite and "
            "not exceed 10000");
    }
    if (options.direction !=
            ProfectionDirection::Direct &&
        options.direction !=
            ProfectionDirection::Converse) {
        return std::unexpected(
            std::string(kFeature) +
            " direction is invalid");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            std::string(kFeature) +
            " natal jd_tdb must be finite");
    }
    double origin_longitude = 0.0;
    if (options.origin_longitude_deg) {
        if (!std::isfinite(
                *options.origin_longitude_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " origin longitude must be finite");
        }
        origin_longitude =
            *options.origin_longitude_deg;
    } else {
        if (!std::isfinite(
                chart.angles.ascendant_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires a finite ascendant or explicit "
                "origin");
        }
        origin_longitude =
            chart.angles.ascendant_deg;
    }
    const double normalized_origin =
        normalize_degrees(origin_longitude);
    const auto fortune = part_of_fortune(chart);
    if (!fortune) {
        return std::unexpected(fortune.error());
    }
    const double ascendant =
        normalize_degrees(
            chart.angles.ascendant_deg);
    const double spirit = normalize_degrees(
        2.0 * ascendant - *fortune);
    const std::array<double, 2> target_longitudes = {
        *fortune, spirit};
    const std::array<LotKind, 2> lots = {
        LotKind::Fortune, LotKind::Spirit};
    struct PhaseSpec {
        AspectKind kind;
        double exact_angle;
    };
    constexpr std::array<PhaseSpec, 5> kPhases = {{
        {AspectKind::Conjunction, 0.0},
        {AspectKind::Sextile, 60.0},
        {AspectKind::Square, 90.0},
        {AspectKind::Trine, 120.0},
        {AspectKind::Opposition, 180.0},
    }};
    const bool direct =
        options.direction ==
        ProfectionDirection::Direct;
    std::vector<MedievalProfectionLotAspect> result;
    for (std::size_t lot_index = 0;
         lot_index < target_longitudes.size();
         ++lot_index) {
        const double target_longitude =
            target_longitudes[lot_index];
        const LotKind lot = lots[lot_index];
        for (const PhaseSpec& phase : kPhases) {
            const std::size_t target_count =
                phase.exact_angle == 0.0 ||
                        phase.exact_angle == 180.0
                    ? 1
                    : 2;
            for (std::size_t target_index = 0;
                 target_index < target_count;
                 ++target_index) {
                const double signed_angle =
                    target_index == 0
                        ? phase.exact_angle
                        : -phase.exact_angle;
                const double target =
                    normalize_degrees(
                        target_longitude +
                        signed_angle);
                const double base =
                    normalize_degrees(
                        direct
                            ? target -
                                  normalized_origin
                            : normalized_origin -
                                  target);
                if (base / 30.0 >
                    options.max_age_years) {
                    continue;
                }
                for (std::uint64_t cycle = 0;;
                     ++cycle) {
                    const double age =
                        (base +
                         360.0 *
                             static_cast<double>(
                                 cycle)) /
                        30.0;
                    if (age >
                        options.max_age_years) {
                        break;
                    }
                    const double jd =
                        chart.request.jd_tdb +
                        age * options.year_days;
                    if (!std::isfinite(jd)) {
                        return std::unexpected(
                            std::string(kFeature) +
                            " event time is not finite");
                    }
                    MedievalProfectionLotAspect event;
                    event.lot = lot;
                    event.aspect = phase.kind;
                    event.age_years = age;
                    event.jd_tdb = jd;
                    event.progressed_longitude_deg =
                        target;
                    result.push_back(event);
                }
            }
        }
    }
    std::sort(
        result.begin(), result.end(),
        [](const MedievalProfectionLotAspect& a,
           const MedievalProfectionLotAspect& b) {
            if (a.age_years != b.age_years) {
                return a.age_years < b.age_years;
            }
            if (a.lot != b.lot) {
                return static_cast<std::size_t>(
                           a.lot) <
                       static_cast<std::size_t>(
                           b.lot);
            }
            return static_cast<std::size_t>(
                       a.aspect) <
                   static_cast<std::size_t>(
                       b.aspect);
        });
    return result;
}

std::expected<std::vector<MedievalProfectionLotAspect>, std::string>
medieval_profection_hermetic_lot_aspects(
    const Chart& chart,
    const MedievalProfectionAspectOptions& options) {
    constexpr std::string_view kFeature =
        "medieval profection hermetic lot aspects";
    if (!std::isfinite(options.year_days) ||
        options.year_days <= 0.0) {
        return std::unexpected(
            std::string(kFeature) +
            " year_days must be positive and finite");
    }
    if (!std::isfinite(options.max_age_years) ||
        options.max_age_years <= 0.0 ||
        options.max_age_years > 10000.0) {
        return std::unexpected(
            std::string(kFeature) +
            " max_age_years must be positive and finite and "
            "not exceed 10000");
    }
    if (options.direction !=
            ProfectionDirection::Direct &&
        options.direction !=
            ProfectionDirection::Converse) {
        return std::unexpected(
            std::string(kFeature) +
            " direction is invalid");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            std::string(kFeature) +
            " natal jd_tdb must be finite");
    }
    double origin_longitude = 0.0;
    if (options.origin_longitude_deg) {
        if (!std::isfinite(
                *options.origin_longitude_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " origin longitude must be finite");
        }
        origin_longitude =
            *options.origin_longitude_deg;
    } else {
        if (!std::isfinite(
                chart.angles.ascendant_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires a finite ascendant or explicit "
                "origin");
        }
        origin_longitude =
            chart.angles.ascendant_deg;
    }
    const double normalized_origin =
        normalize_degrees(origin_longitude);
    const auto lots = hermetic_lots(chart);
    if (!lots) {
        return std::unexpected(lots.error());
    }
    for (const auto& position : lots->positions) {
        if (!std::isfinite(position.longitude_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite hermetic lot "
                "longitudes");
        }
    }
    struct PhaseSpec {
        AspectKind kind;
        double exact_angle;
    };
    constexpr std::array<PhaseSpec, 5> kPhases = {{
        {AspectKind::Conjunction, 0.0},
        {AspectKind::Sextile, 60.0},
        {AspectKind::Square, 90.0},
        {AspectKind::Trine, 120.0},
        {AspectKind::Opposition, 180.0},
    }};
    const bool direct =
        options.direction ==
        ProfectionDirection::Direct;
    std::vector<MedievalProfectionLotAspect> result;
    for (const auto& lot_position : lots->positions) {
        const double target_longitude =
            lot_position.longitude_deg;
        const LotKind lot = lot_position.kind;
        for (const PhaseSpec& phase : kPhases) {
            const std::size_t target_count =
                phase.exact_angle == 0.0 ||
                        phase.exact_angle == 180.0
                    ? 1
                    : 2;
            for (std::size_t target_index = 0;
                 target_index < target_count;
                 ++target_index) {
                const double signed_angle =
                    target_index == 0
                        ? phase.exact_angle
                        : -phase.exact_angle;
                const double target =
                    normalize_degrees(
                        target_longitude +
                        signed_angle);
                const double base =
                    normalize_degrees(
                        direct
                            ? target -
                                  normalized_origin
                            : normalized_origin -
                                  target);
                if (base / 30.0 >
                    options.max_age_years) {
                    continue;
                }
                for (std::uint64_t cycle = 0;;
                     ++cycle) {
                    const double age =
                        (base +
                         360.0 *
                             static_cast<double>(
                                 cycle)) /
                        30.0;
                    if (age >
                        options.max_age_years) {
                        break;
                    }
                    const double jd =
                        chart.request.jd_tdb +
                        age * options.year_days;
                    if (!std::isfinite(jd)) {
                        return std::unexpected(
                            std::string(kFeature) +
                            " event time is not finite");
                    }
                    MedievalProfectionLotAspect event;
                    event.lot = lot;
                    event.aspect = phase.kind;
                    event.age_years = age;
                    event.jd_tdb = jd;
                    event.progressed_longitude_deg =
                        target;
                    result.push_back(event);
                }
            }
        }
    }
    std::sort(
        result.begin(), result.end(),
        [](const MedievalProfectionLotAspect& a,
           const MedievalProfectionLotAspect& b) {
            if (a.age_years != b.age_years) {
                return a.age_years < b.age_years;
            }
            if (a.lot != b.lot) {
                return static_cast<std::size_t>(
                           a.lot) <
                       static_cast<std::size_t>(
                           b.lot);
            }
            return static_cast<std::size_t>(
                       a.aspect) <
                   static_cast<std::size_t>(
                       b.aspect);
        });
    return result;
}

std::expected<std::vector<MedievalProfectionPoint>, std::string>
medieval_profection_points(
    const Chart& chart, double target_jd_tdb,
    const MedievalProfectionOptions& options) {
    constexpr std::string_view kFeature =
        "medieval profection points";
    const auto profection =
        medieval_profection_at(chart, target_jd_tdb,
                               options);
    if (!profection) {
        return std::unexpected(profection.error());
    }
    const double shift = profection->shift_deg;
    std::vector<MedievalProfectionPoint> result;
    result.reserve(kChartPointCount);
    for (std::size_t index = 0;
         index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
        if (position == nullptr ||
            !std::isfinite(
                position->ecliptic.longitude_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite longitudes for all ten "
                "bodies");
        }
        MedievalProfectionPoint point;
        point.point =
            static_cast<ChartPoint>(index);
        point.natal_longitude_deg =
            normalize_degrees(
                position->ecliptic.longitude_deg);
        point.progressed_longitude_deg =
            normalize_degrees(
                position->ecliptic.longitude_deg +
                shift);
        result.push_back(point);
    }
    const std::array<double, 2> angles = {
        chart.angles.ascendant_deg,
        chart.angles.midheaven_deg};
    for (std::size_t index = 0;
         index < angles.size(); ++index) {
        if (!std::isfinite(angles[index])) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite ascendant and midheaven");
        }
        MedievalProfectionPoint point;
        point.point = static_cast<ChartPoint>(
            kBodyCount + index);
        point.natal_longitude_deg =
            normalize_degrees(angles[index]);
        point.progressed_longitude_deg =
            normalize_degrees(angles[index] +
                              shift);
        result.push_back(point);
    }
    return result;
}

std::expected<ClassicalDignitySet, std::string>
classical_dignities(const Chart& chart,
                    const DignityOptions& options) {
    if (options.triplicity_system !=
            TriplicitySystem::Dorothean &&
        options.triplicity_system !=
            TriplicitySystem::Ptolemaic) {
        return std::unexpected(
            "classical dignities triplicity system is invalid");
    }
    if (options.term_system != TermSystem::Egyptian &&
        options.term_system != TermSystem::Ptolemaic) {
        return std::unexpected(
            "classical dignities term system is invalid");
    }

    constexpr std::array<Body, 7> kRequired = {
        Body::Sun,     Body::Moon,   Body::Mercury,
        Body::Venus,   Body::Mars,   Body::Jupiter,
        Body::Saturn,
    };
    constexpr std::array<ClassicalRuler, 7> kOwners = {
        ClassicalRuler::Sun,     ClassicalRuler::Moon,
        ClassicalRuler::Mercury, ClassicalRuler::Venus,
        ClassicalRuler::Mars,    ClassicalRuler::Jupiter,
        ClassicalRuler::Saturn,
    };
    std::array<const BodyPosition*, 7> positions{};
    for (std::size_t index = 0; index < kRequired.size();
         ++index) {
        positions[index] = find_chart_body(chart, kRequired[index]);
        if (positions[index] == nullptr) {
            return std::unexpected(
                "classical dignities require Sun, Moon, Mercury, "
                "Venus, Mars, Jupiter and Saturn positions");
        }
        if (!std::isfinite(
                positions[index]->ecliptic.longitude_deg)) {
            return std::unexpected(
                "classical dignities require finite classical "
                "planet longitudes");
        }
    }
    if (!std::isfinite(
            positions[0]->ecliptic.latitude_deg)) {
        return std::unexpected(
            "classical dignities require a finite Sun latitude");
    }
    if (!std::isfinite(chart.orientation.gast_deg) ||
        !std::isfinite(chart.orientation.true_obliquity_deg) ||
        !valid_obliquity(chart.orientation.true_obliquity_deg)) {
        return std::unexpected(
            "classical dignities require finite Earth orientation "
            "and obliquity in (0, 90) degrees");
    }
    if (!std::isfinite(
            chart.request.location.longitude_deg) ||
        !valid_latitude(
            chart.request.location.latitude_deg)) {
        return std::unexpected(
            "classical dignities require a valid geographic "
            "location");
    }

    const bool day_chart =
        sun_above_horizon(chart, *positions[0]);
    const auto& triplicity_table =
        options.triplicity_system ==
                TriplicitySystem::Dorothean
            ? kDorotheanTriplicity
            : kPtolemaicTriplicity;
    const auto& term_table =
        options.term_system == TermSystem::Egyptian
            ? kEgyptianTerms
            : kPtolemaicTerms;

    ClassicalDignitySet result;
    result.day_chart = day_chart;
    result.options = options;
    for (std::size_t index = 0; index < kRequired.size();
         ++index) {
        const double normalized = normalize_degrees(
            positions[index]->ecliptic.longitude_deg);
        const auto zodiac = zodiac_position(normalized);
        if (!zodiac) {
            return std::unexpected(
                "classical dignities zodiac: " +
                zodiac.error());
        }
        const std::size_t sign_index =
            static_cast<std::size_t>(zodiac->sign);
        const TriplicityRulers& triplicity =
            triplicity_table[sign_index % 4];
        const auto& terms = term_table[sign_index];
        std::size_t term_index = terms.size() - 1;
        for (std::size_t segment = 0;
             segment < terms.size(); ++segment) {
            if (zodiac->degree_in_sign <
                terms[segment].end_deg) {
                term_index = segment;
                break;
            }
        }
        const double term_start =
            term_index == 0
                ? 0.0
                : terms[term_index - 1].end_deg;
        const std::size_t face_index = std::min(
            static_cast<std::size_t>(
                zodiac->degree_in_sign / 10.0),
            std::size_t{2});
        const std::size_t face_global =
            sign_index * 3 + face_index;
        const ClassicalRuler face_ruler =
            kChaldeanFacesFromMars[
                face_global % kChaldeanFacesFromMars.size()];

        const ClassicalRuler owner = kOwners[index];
        ClassicalDignity dignity;
        dignity.body = kRequired[index];
        dignity.longitude_deg = normalized;
        dignity.zodiac = *zodiac;
        dignity.domicile_ruler =
            kClassicalSignRulers[sign_index];
        dignity.exaltation_ruler =
            kClassicalExaltations[sign_index];
        dignity.triplicity_rulers = triplicity;
        dignity.term_ruler = terms[term_index].ruler;
        dignity.term_start_deg = term_start;
        dignity.term_end_deg =
            terms[term_index].end_deg;
        dignity.face_ruler = face_ruler;
        dignity.face_index =
            static_cast<std::uint8_t>(face_index + 1);
        dignity.detriment_ruler =
            kClassicalSignRulers[(sign_index + 6) % 12];
        dignity.fall_ruler =
            kClassicalExaltations[(sign_index + 6) % 12];
        dignity.domicile =
            dignity.domicile_ruler == owner;
        dignity.exaltation =
            dignity.exaltation_ruler &&
            *dignity.exaltation_ruler == owner;
        dignity.triplicity =
            (day_chart && triplicity.day == owner) ||
            (!day_chart && triplicity.night == owner) ||
            (options.count_participating_triplicity &&
             triplicity.participating &&
             *triplicity.participating == owner);
        dignity.term = dignity.term_ruler == owner;
        dignity.face = dignity.face_ruler == owner;
        dignity.detriment =
            dignity.detriment_ruler == owner;
        dignity.fall =
            dignity.fall_ruler &&
            *dignity.fall_ruler == owner;
        result.bodies[index] = dignity;
    }
    return result;
}

std::expected<ExtendedMidpointAspectSet, std::string>
midpoint_aspects_extended(
    const Chart& chart,
    const MidpointAspectOptions& options) {
    if (!std::isfinite(options.orb_deg) ||
        options.orb_deg < 0.0) {
        return std::unexpected(
            "extended midpoint aspect orb must be finite "
            "and non-negative");
    }
    constexpr std::size_t kAnchorCount =
        kExtendedMidpointAnchorCount;
    std::array<double, kAnchorCount> longitudes{};
    for (std::size_t index = 0; index < kBodyCount;
         ++index) {
        const BodyPosition* position =
            find_chart_body(chart, kBodyOrder[index]);
        if (position == nullptr) {
            return std::unexpected(
                "extended midpoint aspects require all ten "
                "body positions");
        }
        if (!std::isfinite(
                position->ecliptic.longitude_deg)) {
            return std::unexpected(
                "extended midpoint aspects require finite "
                "body longitudes");
        }
        longitudes[index] =
            position->ecliptic.longitude_deg;
    }
    if (!std::isfinite(chart.angles.ascendant_deg) ||
        !std::isfinite(chart.angles.midheaven_deg)) {
        return std::unexpected(
            "extended midpoint aspects require finite "
            "ascendant and midheaven");
    }
    longitudes[kBodyCount] =
        chart.angles.ascendant_deg;
    longitudes[kBodyCount + 1] =
        chart.angles.midheaven_deg;
    const auto lots = hermetic_lots(chart);
    if (!lots) {
        return std::unexpected(lots.error());
    }
    for (std::size_t index = 0; index < 7; ++index) {
        const double longitude =
            lots->positions[index].longitude_deg;
        if (!std::isfinite(longitude)) {
            return std::unexpected(
                "extended midpoint aspects require finite "
                "hermetic lot longitudes");
        }
        longitudes[kBodyCount + 2 + index] =
            longitude;
    }

    AspectOrbs orbs;
    orbs.conjunction_deg = options.orb_deg;
    orbs.sextile_deg = options.orb_deg;
    orbs.square_deg = options.orb_deg;
    orbs.trine_deg = options.orb_deg;
    orbs.opposition_deg = options.orb_deg;

    ExtendedMidpointAspectSet result;
    result.allowed_orb_deg = options.orb_deg;
    result.include_opposite = options.include_opposite;
    for (std::size_t first = 0;
         first < kAnchorCount; ++first) {
        for (std::size_t second = first + 1;
             second < kAnchorCount; ++second) {
            const double midpoint =
                shorter_arc_midpoint_deg(
                    longitudes[first],
                    longitudes[second]);
            for (std::size_t trigger = 0;
                 trigger < kAnchorCount; ++trigger) {
                if (trigger == first ||
                    trigger == second) {
                    continue;
                }
                const auto append_aspect =
                    [&](double pole_longitude,
                        MidpointPole pole) {
                    const auto match = match_aspect(
                        longitudes[trigger],
                        pole_longitude, orbs);
                    if (!match) {
                        return;
                    }
                    result.aspects.push_back(
                        ExtendedMidpointAspect{
                            static_cast<
                                ExtendedMidpointAnchor>(
                                first),
                            static_cast<
                                ExtendedMidpointAnchor>(
                                second),
                            static_cast<
                                ExtendedMidpointAnchor>(
                                trigger),
                            match->kind,
                            pole_longitude,
                            match->exact_angle_deg,
                            match->separation_deg,
                            match->orb_deg,
                            pole,
                        });
                };
                append_aspect(midpoint,
                              MidpointPole::Direct);
                if (options.include_opposite) {
                    append_aspect(
                        normalize_degrees(
                            midpoint + 180.0),
                        MidpointPole::Opposite);
                }
            }
        }
    }
    return result;
}

namespace {

constexpr std::array<double, 8> kVocAspectTargets = {
    0.0, 60.0, 90.0, 120.0, 180.0, 240.0, 270.0, 300.0,
};

[[nodiscard]] AspectKind voc_aspect_kind(
    double target_deg) noexcept {
    switch (static_cast<int>(target_deg)) {
        case 0:
            return AspectKind::Conjunction;
        case 60:
        case 300:
            return AspectKind::Sextile;
        case 90:
        case 270:
            return AspectKind::Square;
        case 120:
        case 240:
            return AspectKind::Trine;
        case 180:
            return AspectKind::Opposition;
    }
    return AspectKind::Conjunction;
}

[[nodiscard]] bool valid_void_of_course_scope(
    VoidOfCourseScope scope) noexcept {
    switch (scope) {
        case VoidOfCourseScope::Traditional:
        case VoidOfCourseScope::Modern:
            return true;
    }
    return false;
}

[[nodiscard]] bool valid_void_of_course_model(
    VoidOfCourseModel model) noexcept {
    switch (model) {
        case VoidOfCourseModel::Perfection:
        case VoidOfCourseModel::LillyOrb:
        case VoidOfCourseModel::LillySeparating:
        case VoidOfCourseModel::LillyMoiety:
            return true;
    }
    return false;
}

}  // namespace

std::string_view
void_of_course_scope_name(VoidOfCourseScope scope) noexcept {
    switch (scope) {
        case VoidOfCourseScope::Traditional:
            return "传统";
        case VoidOfCourseScope::Modern:
            return "现代";
    }
    return {};
}

std::string_view
void_of_course_model_name(VoidOfCourseModel model) noexcept {
    switch (model) {
        case VoidOfCourseModel::Perfection:
            return "精确成相";
        case VoidOfCourseModel::LillyOrb:
            return "Lilly 容许度";
        case VoidOfCourseModel::LillySeparating:
            return "Lilly 分离容许度";
        case VoidOfCourseModel::LillyMoiety:
            return "Lilly 半容许度";
    }
    return {};
}

std::expected<VoidOfCourseResult, std::string>
void_of_course_moon(const Chart& chart,
                    const VoidOfCourseOptions& options) {
    if (!valid_void_of_course_scope(options.scope)) {
        return std::unexpected(
            "void of course scope is invalid");
    }
    if (!valid_void_of_course_model(options.model)) {
        return std::unexpected(
            "void of course model is invalid");
    }
    if (!std::isfinite(options.moon_applying_orb_deg) ||
        options.moon_applying_orb_deg < 0.0 ||
        !(options.moon_applying_orb_deg < 180.0)) {
        return std::unexpected(
            "void of course moon applying orb must be "
            "finite, non-negative and less than 180 "
            "degrees");
    }
    if (!std::isfinite(options.moon_separating_orb_deg) ||
        options.moon_separating_orb_deg < 0.0 ||
        !(options.moon_separating_orb_deg < 180.0)) {
        return std::unexpected(
            "void of course moon separating orb must be "
            "finite, non-negative and less than 180 "
            "degrees");
    }
    for (const double body_orb :
         options.lilly_body_orbs_deg) {
        if (!std::isfinite(body_orb) ||
            body_orb < 0.0 ||
            !(body_orb < 180.0)) {
            return std::unexpected(
                "void of course lilly body orbs must be "
                "finite, non-negative and less than 180 "
                "degrees");
        }
    }
    const BodyPosition* moon =
        find_chart_body(chart, Body::Moon);
    if (moon == nullptr) {
        return std::unexpected(
            "void of course requires a Moon position");
    }
    if (!std::isfinite(moon->ecliptic.longitude_deg) ||
        !std::isfinite(
            moon->longitude_speed_deg_per_day)) {
        return std::unexpected(
            "void of course requires a finite Moon longitude "
            "and speed");
    }
    const double moon_speed =
        moon->longitude_speed_deg_per_day;
    if (!(moon_speed > 0.0)) {
        return std::unexpected(
            "void of course requires a positive Moon speed");
    }
    const double moon_longitude =
        normalize_degrees(moon->ecliptic.longitude_deg);
    const double position_in_sign =
        std::fmod(moon_longitude, 30.0);
    const int moon_sign =
        static_cast<int>(moon_longitude / 30.0);
    const double sign_exit_days =
        (30.0 - position_in_sign) / moon_speed;
    if (!std::isfinite(sign_exit_days) ||
        !(sign_exit_days > 0.0)) {
        return std::unexpected(
            "void of course sign exit time is invalid");
    }

    constexpr std::array<Body, 9> kBodies = {
        Body::Sun,     Body::Mercury, Body::Venus,
        Body::Mars,    Body::Jupiter, Body::Saturn,
        Body::Uranus,  Body::Neptune, Body::Pluto,
    };
    const std::size_t body_count =
        options.scope == VoidOfCourseScope::Traditional
            ? 6
            : kBodies.size();
    const bool lilly_orb_family =
        options.model == VoidOfCourseModel::LillyOrb ||
        options.model == VoidOfCourseModel::LillySeparating;
    const bool lilly_separating =
        options.model == VoidOfCourseModel::LillySeparating;
    const bool lilly_moiety =
        options.model == VoidOfCourseModel::LillyMoiety;
    const double moon_lilly_orb =
        options.lilly_body_orbs_deg[1];

    VoidOfCourseResult result;
    result.scope = options.scope;
    result.model = options.model;
    result.sign_mitigation =
        moon_sign == 1 || moon_sign == 3 ||
        moon_sign == 8 || moon_sign == 11;
    result.moon_longitude_deg = moon_longitude;
    result.moon_speed_deg_per_day = moon_speed;
    result.sign_exit_days = sign_exit_days;
    double best_days = sign_exit_days;
    double best_previous_elapsed = 0.0;
    for (std::size_t index = 0; index < body_count;
         ++index) {
        const Body body = kBodies[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
        if (position == nullptr) {
            return std::unexpected(
                std::string("void of course requires ") +
                std::string(body_name(body)) + " position");
        }
        if (!std::isfinite(
                position->ecliptic.longitude_deg) ||
            !std::isfinite(
                position->longitude_speed_deg_per_day)) {
            return std::unexpected(
                std::string("void of course requires a finite ") +
                std::string(body_name(body)) +
                " longitude and speed");
        }
        const double body_lilly_orb =
            options.lilly_body_orbs_deg[
                static_cast<std::size_t>(body)];
        const double joint_moiety =
            lilly_moiety && moon_lilly_orb > 0.0 &&
                    body_lilly_orb > 0.0
                ? 0.5 * (moon_lilly_orb + body_lilly_orb)
                : 0.0;
        if (lilly_moiety && joint_moiety <= 0.0) {
            continue;
        }
        const double relative_speed =
            position->longitude_speed_deg_per_day -
            moon_speed;
        if (std::abs(relative_speed) <= 1e-12) {
            continue;
        }
        const double delta0 = normalize_degrees(
            position->ecliptic.longitude_deg -
            moon_longitude);
        for (const double target : kVocAspectTargets) {
            const double offset =
                normalize_degrees(target - delta0);
            double days = 0.0;
            if (offset < 1e-12) {
                // 当前恰在精确相位上：同一相位的下一次精确时刻要
                // 等相对黄经再走满一圈。
                days = 360.0 / std::abs(relative_speed);
            } else if (relative_speed > 0.0) {
                days = offset / relative_speed;
            } else {
                days = (offset - 360.0) / relative_speed;
            }
            if (!std::isfinite(days) || !(days > 0.0)) {
                continue;
            }
            const double abs_relative_speed =
                std::abs(relative_speed);
            if (lilly_separating || lilly_moiety) {
                const double cycle_days =
                    360.0 / abs_relative_speed;
                double elapsed = cycle_days - days;
                if (elapsed < 0.0 && elapsed > -1e-12) {
                    elapsed = 0.0;
                }
                if (elapsed >= 0.0) {
                    const double orb_now =
                        elapsed * abs_relative_speed;
                    const double separation_limit =
                        lilly_separating
                            ? options.moon_separating_orb_deg
                            : joint_moiety;
                    if (orb_now <= separation_limit + 1e-12 &&
                        (!result.previous_aspect ||
                         elapsed <
                             best_previous_elapsed - 1e-12)) {
                        best_previous_elapsed = elapsed;
                        result.previous_aspect =
                            VoidOfCourseAspect{
                                body,
                                voc_aspect_kind(target),
                                target,
                                -elapsed,
                            };
                    }
                }
            }
            const bool next_qualifies =
                lilly_moiety
                    ? (days - joint_moiety /
                                  abs_relative_speed <
                       sign_exit_days)
                    : (days < sign_exit_days);
            if (!next_qualifies) {
                continue;
            }
            if (!result.next_aspect ||
                days < best_days - 1e-12) {
                best_days = days;
                result.next_aspect = VoidOfCourseAspect{
                    body,
                    voc_aspect_kind(target),
                    target,
                    days,
                };
                result.next_aspect_after_sign_exit =
                    days >= sign_exit_days - 1e-12;
            }
        }
    }
    if (lilly_orb_family &&
        !result.next_aspect &&
        position_in_sign >= 18.0) {
        for (std::size_t index = 0;
             index < body_count; ++index) {
            const Body body = kBodies[index];
            const BodyPosition* position =
                find_chart_body(chart, body);
            if (position == nullptr) {
                return std::unexpected(
                    std::string(
                        "void of course requires ") +
                    std::string(body_name(body)) +
                    " position");
            }
            if (!std::isfinite(
                    position->ecliptic.longitude_deg) ||
                !std::isfinite(
                    position->longitude_speed_deg_per_day)) {
                return std::unexpected(
                    std::string(
                        "void of course requires a finite ") +
                    std::string(body_name(body)) +
                    " longitude and speed");
            }
            const double target_longitude =
                normalize_degrees(
                    position->ecliptic.longitude_deg);
            const int target_sign =
                static_cast<int>(
                    target_longitude / 30.0);
            const double target_in_sign =
                target_longitude -
                30.0 *
                    static_cast<double>(target_sign);
            if (target_sign == moon_sign ||
                !(target_in_sign < 10.0)) {
                continue;
            }
            const double relative_speed =
                position->longitude_speed_deg_per_day -
                moon_speed;
            if (std::abs(relative_speed) <= 1e-12) {
                continue;
            }
            const double delta0 =
                normalize_degrees(
                    target_longitude -
                    moon_longitude);
            for (const double target :
                 kVocAspectTargets) {
                const double offset =
                    normalize_degrees(target - delta0);
                if (offset < 1e-12) {
                    continue;
                }
                double days = 0.0;
                double arc = 0.0;
                if (relative_speed > 0.0) {
                    days = offset / relative_speed;
                    arc = offset;
                } else {
                    days = (offset - 360.0) /
                           relative_speed;
                    arc = 360.0 - offset;
                }
                if (!std::isfinite(days) ||
                    !(days > 0.0) ||
                    arc >
                        options.moon_applying_orb_deg +
                            1e-12) {
                    continue;
                }
                if (!result.next_aspect ||
                    days < best_days - 1e-12) {
                    best_days = days;
                    result.next_aspect =
                        VoidOfCourseAspect{
                            body,
                            voc_aspect_kind(target),
                            target,
                            days,
                        };
                    result.next_aspect_after_sign_exit =
                        days >=
                        sign_exit_days - 1e-12;
                }
            }
        }
    }
    result.void_of_course =
        !result.next_aspect.has_value() &&
        !result.previous_aspect.has_value();
    return result;
}

namespace {

constexpr std::array<std::uint8_t, 7>
    kPlanetaryJoyHouses = {9, 3, 1, 5, 6, 11, 12};

[[nodiscard]] SectMembership sect_membership_for(
    ClassicalRuler ruler) noexcept {
    switch (ruler) {
        case ClassicalRuler::Sun:
        case ClassicalRuler::Jupiter:
        case ClassicalRuler::Saturn:
            return SectMembership::Diurnal;
        case ClassicalRuler::Moon:
        case ClassicalRuler::Venus:
        case ClassicalRuler::Mars:
            return SectMembership::Nocturnal;
        case ClassicalRuler::Mercury:
            return SectMembership::Common;
    }
    return SectMembership::Common;
}

}  // namespace

std::string_view chart_sect_name(ChartSect sect) noexcept {
    switch (sect) {
        case ChartSect::Day:
            return "昼";
        case ChartSect::Night:
            return "夜";
    }
    return {};
}

std::string_view
sect_membership_name(SectMembership membership) noexcept {
    switch (membership) {
        case SectMembership::Diurnal:
            return "昼生";
        case SectMembership::Nocturnal:
            return "夜生";
        case SectMembership::Common:
            return "共";
    }
    return {};
}

std::string_view sect_status_name(SectStatus status) noexcept {
    switch (status) {
        case SectStatus::InSect:
            return "入宗";
        case SectStatus::OutOfSect:
            return "出宗";
        case SectStatus::Common:
            return "共";
    }
    return {};
}

std::expected<SectSet, std::string>
planetary_sects(const Chart& chart) {
    const BodyPosition* sun =
        find_chart_body(chart, Body::Sun);
    if (sun == nullptr) {
        return std::unexpected(
            "planetary sects require a Sun position");
    }
    if (!std::isfinite(sun->ecliptic.longitude_deg) ||
        !std::isfinite(sun->ecliptic.latitude_deg)) {
        return std::unexpected(
            "planetary sects require finite Sun coordinates");
    }
    if (!std::isfinite(chart.orientation.gast_deg) ||
        !std::isfinite(
            chart.orientation.true_obliquity_deg) ||
        !valid_obliquity(
            chart.orientation.true_obliquity_deg)) {
        return std::unexpected(
            "planetary sects require finite Earth orientation "
            "and obliquity in (0, 90) degrees");
    }
    if (!std::isfinite(
            chart.request.location.longitude_deg) ||
        !valid_latitude(
            chart.request.location.latitude_deg)) {
        return std::unexpected(
            "planetary sects require a valid geographic "
            "location");
    }
    const bool day_chart =
        sun_above_horizon(chart, *sun);
    SectSet result;
    result.sect =
        day_chart ? ChartSect::Day : ChartSect::Night;
    for (std::size_t index = 0;
         index < result.bodies.size(); ++index) {
        const ClassicalRuler ruler =
            static_cast<ClassicalRuler>(index);
        const SectMembership membership =
            sect_membership_for(ruler);
        SectStatus status = SectStatus::Common;
        if (membership != SectMembership::Common) {
            const bool in_sect =
                day_chart
                    ? membership == SectMembership::Diurnal
                    : membership ==
                          SectMembership::Nocturnal;
            status = in_sect ? SectStatus::InSect
                             : SectStatus::OutOfSect;
        }
        result.bodies[index] =
            PlanetarySect{ruler, membership, status};
    }
    return result;
}

namespace {

[[nodiscard]] PlanetaryGender
planetary_gender_for(ClassicalRuler ruler) noexcept {
    switch (ruler) {
        case ClassicalRuler::Sun:
        case ClassicalRuler::Mars:
        case ClassicalRuler::Jupiter:
        case ClassicalRuler::Saturn:
            return PlanetaryGender::Masculine;
        case ClassicalRuler::Moon:
        case ClassicalRuler::Venus:
            return PlanetaryGender::Feminine;
        case ClassicalRuler::Mercury:
            return PlanetaryGender::Neutral;
    }
    return PlanetaryGender::Neutral;
}

[[nodiscard]] bool is_masculine_sign(ZodiacSign sign) noexcept {
    const std::size_t index =
        static_cast<std::size_t>(sign);
    return index < kZodiacSignCount && index % 2 == 0;
}

}  // namespace

std::expected<HayzSet, std::string>
planetary_hayz(const Chart& chart) {
    const BodyPosition* sun =
        find_chart_body(chart, Body::Sun);
    if (sun == nullptr) {
        return std::unexpected(
            "planetary hayz requires a Sun position");
    }
    if (!std::isfinite(sun->ecliptic.longitude_deg) ||
        !std::isfinite(sun->ecliptic.latitude_deg)) {
        return std::unexpected(
            "planetary hayz requires finite Sun coordinates");
    }
    if (!std::isfinite(chart.orientation.gast_deg) ||
        !std::isfinite(
            chart.orientation.true_obliquity_deg) ||
        !valid_obliquity(
            chart.orientation.true_obliquity_deg)) {
        return std::unexpected(
            "planetary hayz requires finite Earth orientation "
            "and obliquity in (0, 90) degrees");
    }
    if (!std::isfinite(
            chart.request.location.longitude_deg) ||
        !valid_latitude(
            chart.request.location.latitude_deg)) {
        return std::unexpected(
            "planetary hayz requires a valid geographic "
            "location");
    }
    const bool day_chart =
        sun_above_horizon(chart, *sun);
    HayzSet result;
    result.sect =
        day_chart ? ChartSect::Day : ChartSect::Night;
    for (std::size_t index = 0;
         index < result.bodies.size(); ++index) {
        const Body body = kClassicalBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
        if (position == nullptr) {
            return std::unexpected(
                std::string("planetary hayz requires ") +
                std::string(body_name(body)) + " position");
        }
        if (!std::isfinite(
                position->ecliptic.longitude_deg) ||
            !std::isfinite(
                position->ecliptic.latitude_deg)) {
            return std::unexpected(
                std::string("planetary hayz requires finite ") +
                std::string(body_name(body)) +
                " coordinates");
        }
        const auto zodiac = zodiac_position(
            position->ecliptic.longitude_deg);
        if (!zodiac) {
            return std::unexpected(
                "planetary hayz zodiac: " +
                zodiac.error());
        }
        const ClassicalRuler ruler =
            static_cast<ClassicalRuler>(index);
        const SectMembership membership =
            sect_membership_for(ruler);
        const PlanetaryGender gender =
            planetary_gender_for(ruler);
        const double altitude = geometric_altitude_deg(
            chart, position->ecliptic.longitude_deg,
            position->ecliptic.latitude_deg);
        const bool above_horizon = altitude > 0.0;
        bool halb = false;
        if (membership != SectMembership::Common) {
            const bool day_planet =
                membership == SectMembership::Diurnal;
            const bool preferred_above =
                day_chart == day_planet;
            halb = above_horizon == preferred_above;
        }
        bool sign_matches = false;
        if (gender == PlanetaryGender::Masculine) {
            sign_matches =
                is_masculine_sign(zodiac->sign);
        } else if (gender ==
                   PlanetaryGender::Feminine) {
            sign_matches =
                !is_masculine_sign(zodiac->sign);
        }
        result.bodies[index] = PlanetaryHayz{
            ruler,
            membership,
            gender,
            zodiac->sign,
            altitude,
            above_horizon,
            halb,
            halb && sign_matches,
        };
    }
    return result;
}

std::uint8_t
planetary_joy_house(ClassicalRuler ruler) noexcept {
    const std::size_t index =
        static_cast<std::size_t>(ruler);
    return index < kPlanetaryJoyHouses.size()
               ? kPlanetaryJoyHouses[index]
               : 0;
}

std::expected<PlanetaryJoySet, std::string>
planetary_joys(const Chart& chart) {
    PlanetaryJoySet result;
    for (std::size_t index = 0;
         index < result.bodies.size(); ++index) {
        const Body body = kClassicalBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
        if (position == nullptr) {
            return std::unexpected(
                std::string("planetary joys require ") +
                std::string(body_name(body)) + " position");
        }
        if (!std::isfinite(
                position->ecliptic.longitude_deg)) {
            return std::unexpected(
                std::string("planetary joys require a finite ") +
                std::string(body_name(body)) +
                " longitude");
        }
        const auto house = house_of_longitude(
            chart.houses,
            position->ecliptic.longitude_deg);
        if (!house) {
            return std::unexpected(
                std::string("planetary joys ") +
                std::string(body_name(body)) +
                " house: " + house.error());
        }
        const std::uint8_t joy_house =
            kPlanetaryJoyHouses[index];
        result.bodies[index] = PlanetaryJoy{
            static_cast<ClassicalRuler>(index),
            joy_house,
            *house,
            *house == joy_house,
        };
    }
    return result;
}

namespace {

[[nodiscard]] bool valid_solar_proximity_body(
    Body body) noexcept {
    switch (body) {
        case Body::Moon:
        case Body::Mercury:
        case Body::Venus:
        case Body::Mars:
        case Body::Jupiter:
        case Body::Saturn:
        case Body::Uranus:
        case Body::Neptune:
        case Body::Pluto:
            return true;
        case Body::Sun:
        case Body::Earth:
            return false;
    }
    return false;
}

[[nodiscard]] bool valid_solar_proximity_options(
    const SolarProximityOptions& options) noexcept {
    return std::isfinite(options.cazimi_orb_deg) &&
           std::isfinite(options.combust_orb_deg) &&
           std::isfinite(options.beams_orb_deg) &&
           options.cazimi_orb_deg >= 0.0 &&
           options.combust_orb_deg >=
               options.cazimi_orb_deg &&
           options.beams_orb_deg >=
               options.combust_orb_deg &&
           options.beams_orb_deg < 180.0;
}

[[nodiscard]] SolarProximityKind classify_solar_proximity(
    double separation_deg,
    const SolarProximityOptions& options) noexcept {
    if (separation_deg <= options.cazimi_orb_deg) {
        return SolarProximityKind::Cazimi;
    }
    if (separation_deg <= options.combust_orb_deg) {
        return SolarProximityKind::Combust;
    }
    if (separation_deg <= options.beams_orb_deg) {
        return SolarProximityKind::UnderBeams;
    }
    return SolarProximityKind::Free;
}

}  // namespace

std::string_view
solar_proximity_kind_name(SolarProximityKind kind) noexcept {
    switch (kind) {
        case SolarProximityKind::Cazimi:
            return "日核";
        case SolarProximityKind::Combust:
            return "焦伤";
        case SolarProximityKind::UnderBeams:
            return "光束下";
        case SolarProximityKind::Free:
            return "无";
    }
    return {};
}

std::expected<SolarProximity, std::string>
solar_proximity_at(Body body, double body_longitude_deg,
                   double sun_longitude_deg,
                   const SolarProximityOptions& options) {
    if (!valid_solar_proximity_options(options)) {
        return std::unexpected(
            "solar proximity options must be finite with "
            "0 <= cazimi <= combust <= beams < 180");
    }
    if (!valid_solar_proximity_body(body)) {
        return std::unexpected(
            "solar proximity requires a non-Sun planetary body");
    }
    if (!std::isfinite(body_longitude_deg) ||
        !std::isfinite(sun_longitude_deg)) {
        return std::unexpected(
            "solar proximity longitudes must be finite");
    }
    const double normalized =
        normalize_degrees(body_longitude_deg);
    const double separation = std::abs(std::remainder(
        body_longitude_deg - sun_longitude_deg, 360.0));
    return SolarProximity{
        body,
        classify_solar_proximity(separation, options),
        normalized,
        separation,
    };
}

std::expected<SolarProximitySet, std::string>
solar_proximities(const Chart& chart,
                  const SolarProximityOptions& options) {
    if (!valid_solar_proximity_options(options)) {
        return std::unexpected(
            "solar proximities options must be finite with "
            "0 <= cazimi <= combust <= beams < 180");
    }
    const BodyPosition* sun =
        find_chart_body(chart, Body::Sun);
    if (sun == nullptr) {
        return std::unexpected(
            "solar proximities require a Sun position");
    }
    if (!std::isfinite(sun->ecliptic.longitude_deg)) {
        return std::unexpected(
            "solar proximities require a finite Sun longitude");
    }
    SolarProximitySet result;
    result.sun_longitude_deg =
        normalize_degrees(sun->ecliptic.longitude_deg);
    result.options = options;
    std::size_t output_index = 0;
    for (const Body body : kBodyOrder) {
        if (body == Body::Sun) {
            continue;
        }
        const BodyPosition* position =
            find_chart_body(chart, body);
        if (position == nullptr) {
            return std::unexpected(
                std::string("solar proximities require ") +
                std::string(body_name(body)) +
                " position");
        }
        if (!std::isfinite(
                position->ecliptic.longitude_deg)) {
            return std::unexpected(
                std::string("solar proximities require a finite ") +
                std::string(body_name(body)) +
                " longitude");
        }
        const double separation = std::abs(std::remainder(
            position->ecliptic.longitude_deg -
                sun->ecliptic.longitude_deg,
            360.0));
        result.bodies[output_index] = SolarProximity{
            body,
            classify_solar_proximity(separation, options),
            normalize_degrees(
                position->ecliptic.longitude_deg),
            separation,
        };
        ++output_index;
    }
    return result;
}

namespace {

constexpr double kPlanetaryPhaseBoundaryEpsilon = 1e-12;
constexpr std::array<Body, 5> kPlanetaryPhaseBodies = {
    Body::Mercury,
    Body::Venus,
    Body::Mars,
    Body::Jupiter,
    Body::Saturn,
};

[[nodiscard]] bool valid_planetary_phase_body(
    Body body) noexcept {
    switch (body) {
        case Body::Mercury:
        case Body::Venus:
        case Body::Mars:
        case Body::Jupiter:
        case Body::Saturn:
            return true;
        case Body::Sun:
        case Body::Moon:
        case Body::Earth:
        case Body::Uranus:
        case Body::Neptune:
        case Body::Pluto:
            return false;
    }
    return false;
}

}  // namespace

std::string_view
planetary_phase_kind_name(
    PlanetaryPhaseKind kind) noexcept {
    switch (kind) {
        case PlanetaryPhaseKind::Oriental:
            return "东出";
        case PlanetaryPhaseKind::Occidental:
            return "西入";
        case PlanetaryPhaseKind::Undetermined:
            return "未定";
    }
    return {};
}

std::expected<PlanetaryPhase, std::string>
planetary_phase_at(Body body,
                   double body_longitude_deg,
                   double sun_longitude_deg) {
    if (!valid_planetary_phase_body(body)) {
        return std::unexpected(
            "planetary phase requires Mercury, Venus, Mars, "
            "Jupiter or Saturn");
    }
    if (!std::isfinite(body_longitude_deg) ||
        !std::isfinite(sun_longitude_deg)) {
        return std::unexpected(
            "planetary phase longitudes must be finite");
    }
    const double forward = normalize_degrees(
        sun_longitude_deg - body_longitude_deg);
    PlanetaryPhaseKind kind =
        PlanetaryPhaseKind::Undetermined;
    if (forward > kPlanetaryPhaseBoundaryEpsilon &&
        forward <
            180.0 - kPlanetaryPhaseBoundaryEpsilon) {
        kind = PlanetaryPhaseKind::Oriental;
    } else if (
        forward >
            180.0 + kPlanetaryPhaseBoundaryEpsilon &&
        forward <
            360.0 - kPlanetaryPhaseBoundaryEpsilon) {
        kind = PlanetaryPhaseKind::Occidental;
    }
    return PlanetaryPhase{
        body,
        kind,
        normalize_degrees(body_longitude_deg),
        forward,
    };
}

std::expected<PlanetaryPhaseSet, std::string>
planetary_phases(const Chart& chart) {
    const BodyPosition* sun =
        find_chart_body(chart, Body::Sun);
    if (sun == nullptr) {
        return std::unexpected(
            "planetary phases require a Sun position");
    }
    if (!std::isfinite(sun->ecliptic.longitude_deg)) {
        return std::unexpected(
            "planetary phases require a finite Sun longitude");
    }
    PlanetaryPhaseSet result;
    result.sun_longitude_deg =
        normalize_degrees(sun->ecliptic.longitude_deg);
    for (std::size_t index = 0;
         index < result.bodies.size(); ++index) {
        const Body body = kPlanetaryPhaseBodies[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
        if (position == nullptr) {
            return std::unexpected(
                std::string("planetary phases require ") +
                std::string(body_name(body)) + " position");
        }
        if (!std::isfinite(
                position->ecliptic.longitude_deg)) {
            return std::unexpected(
                std::string(
                    "planetary phases require a finite ") +
                std::string(body_name(body)) +
                " longitude");
        }
        const auto phase = planetary_phase_at(
            body, position->ecliptic.longitude_deg,
            sun->ecliptic.longitude_deg);
        if (!phase) {
            return std::unexpected(
                "planetary phases: " + phase.error());
        }
        result.bodies[index] = *phase;
    }
    return result;
}

namespace {

constexpr double kAccidentalDignityBoundaryEpsilon = 1e-12;

// Lilly 1647 mean daily motions: Sun/Mercury/Venus 59'8", Moon
// 13°10'36", Mars 31'27", Jupiter 4'59", Saturn 2'1".
constexpr std::array<double, 7> kLillyMeanDailyMotion = {
    (59.0 + 8.0 / 60.0) / 60.0,
    13.0 + 10.0 / 60.0 + 36.0 / 3600.0,
    (59.0 + 8.0 / 60.0) / 60.0,
    (59.0 + 8.0 / 60.0) / 60.0,
    (31.0 + 27.0 / 60.0) / 60.0,
    (4.0 + 59.0 / 60.0) / 60.0,
    (2.0 + 1.0 / 60.0) / 60.0,
};

[[nodiscard]] int accidental_house_score(
    std::uint8_t house) noexcept {
    switch (house) {
        case 1:
        case 10:
            return 5;
        case 4:
        case 7:
        case 11:
            return 4;
        case 2:
        case 5:
            return 3;
        case 9:
            return 2;
        case 3:
            return 1;
        case 6:
        case 8:
            return -2;
        case 12:
            return -5;
        default:
            return 0;
    }
}

[[nodiscard]] bool is_superior_accidental_planet(
    ClassicalRuler ruler) noexcept {
    switch (ruler) {
        case ClassicalRuler::Mars:
        case ClassicalRuler::Jupiter:
        case ClassicalRuler::Saturn:
            return true;
        case ClassicalRuler::Sun:
        case ClassicalRuler::Moon:
        case ClassicalRuler::Mercury:
        case ClassicalRuler::Venus:
            return false;
    }
    return false;
}

}  // namespace

std::string_view accidental_dignity_kind_name(
    AccidentalDignityKind kind) noexcept {
    switch (kind) {
        case AccidentalDignityKind::House:
            return "宫位";
        case AccidentalDignityKind::DirectMotion:
            return "顺行";
        case AccidentalDignityKind::RetrogradeMotion:
            return "逆行";
        case AccidentalDignityKind::SwiftMotion:
            return "快行";
        case AccidentalDignityKind::SlowMotion:
            return "慢行";
        case AccidentalDignityKind::Cazimi:
            return "日核";
        case AccidentalDignityKind::Combust:
            return "焦伤";
        case AccidentalDignityKind::UnderBeams:
            return "光束下";
        case AccidentalDignityKind::FreeFromSun:
            return "远离太阳";
        case AccidentalDignityKind::MoonWaxing:
            return "月盈";
        case AccidentalDignityKind::MoonWaning:
            return "月亏";
        case AccidentalDignityKind::SuperiorOriental:
            return "优等东出";
        case AccidentalDignityKind::SuperiorOccidental:
            return "优等西入";
        case AccidentalDignityKind::InferiorOriental:
            return "劣等东出";
        case AccidentalDignityKind::InferiorOccidental:
            return "劣等西入";
        case AccidentalDignityKind::BeneficConjunction:
            return "吉星合相";
        case AccidentalDignityKind::BeneficTrine:
            return "吉星拱相";
        case AccidentalDignityKind::BeneficSextile:
            return "吉星六合";
        case AccidentalDignityKind::MaleficConjunction:
            return "凶星合相";
        case AccidentalDignityKind::MaleficOpposition:
            return "凶星冲相";
        case AccidentalDignityKind::MaleficSquare:
            return "凶星刑相";
        case AccidentalDignityKind::Besieged:
            return "火土夹宫";
        case AccidentalDignityKind::NorthNodeConjunction:
            return "北交点合相";
        case AccidentalDignityKind::SouthNodeConjunction:
            return "南交点合相";
        case AccidentalDignityKind::RegulusConjunction:
            return "轩辕十四合相";
        case AccidentalDignityKind::SpicaConjunction:
            return "角宿一合相";
        case AccidentalDignityKind::AlgolConjunction:
            return "大陵五合相";
    }
    return {};
}

std::expected<AccidentalDignitySet, std::string>
accidental_dignities(
    const Chart& chart,
    const AccidentalDignityOptions& options) {
    if (!valid_solar_proximity_options(
            options.solar_proximity)) {
        return std::unexpected(
            "accidental dignities solar proximity options must "
            "be finite with 0 <= cazimi <= combust <= beams "
            "< 180");
    }
    if (!std::isfinite(options.partile_orb_deg) ||
        options.partile_orb_deg < 0.0 ||
        options.partile_orb_deg >= 30.0) {
        return std::unexpected(
            "accidental dignities partile orb must be finite "
            "with 0 <= orb < 30");
    }
    if (!std::isfinite(options.besiegement_orb_deg) ||
        options.besiegement_orb_deg < 0.0 ||
        options.besiegement_orb_deg >= 180.0) {
        return std::unexpected(
            "accidental dignities besiegement orb must be "
            "finite with 0 <= orb < 180");
    }
    std::array<const BodyPosition*, 7> positions{};
    std::array<std::uint8_t, 7> houses{};
    for (std::size_t index = 0;
         index < positions.size(); ++index) {
        const Body body = kClassicalBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
        if (position == nullptr) {
            return std::unexpected(
                std::string("accidental dignities require ") +
                std::string(body_name(body)) + " position");
        }
        if (!std::isfinite(
                position->ecliptic.longitude_deg)) {
            return std::unexpected(
                std::string(
                    "accidental dignities require a finite ") +
                std::string(body_name(body)) +
                " longitude");
        }
        if (!std::isfinite(
                position->longitude_speed_deg_per_day)) {
            return std::unexpected(
                std::string(
                    "accidental dignities require a finite ") +
                std::string(body_name(body)) + " speed");
        }
        const auto house = house_of_longitude(
            chart.houses,
            position->ecliptic.longitude_deg);
        if (!house) {
            return std::unexpected(
                std::string("accidental dignities ") +
                std::string(body_name(body)) +
                " house: " + house.error());
        }
        positions[index] = position;
        houses[index] = *house;
    }
    const double sun_longitude =
        normalize_degrees(
            positions[0]->ecliptic.longitude_deg);
    const double moon_forward = normalize_degrees(
        positions[1]->ecliptic.longitude_deg -
        sun_longitude);
    std::vector<Body> besieged_targets;
    if (options.include_besiegement) {
        const auto besieged = besiegements(
            chart,
            BesiegementOptions{
                options.besiegement_orb_deg});
        if (!besieged) {
            return std::unexpected(
                "accidental dignities: " +
                besieged.error());
        }
        besieged_targets.reserve(besieged->size());
        for (const auto& item : *besieged) {
            besieged_targets.push_back(item.target);
        }
    }
    constexpr std::array<Body, 2> kBenefics = {
        Body::Venus, Body::Jupiter};
    constexpr std::array<Body, 2> kMalefics = {
        Body::Mars, Body::Saturn};
    AccidentalDignitySet result;
    result.options = options;
    for (std::size_t index = 0;
         index < result.bodies.size(); ++index) {
        const ClassicalRuler ruler =
            static_cast<ClassicalRuler>(index);
        const BodyPosition* position = positions[index];
        const double speed =
            position->longitude_speed_deg_per_day;
        AccidentalDignity row;
        row.ruler = ruler;
        row.house = houses[index];
        const auto add =
            [&row](AccidentalDignityKind kind,
                   int weight,
                   std::optional<Body> witness =
                       std::nullopt) {
                row.components.push_back(
                    AccidentalDignityComponent{
                        kind, weight, witness});
                row.total_score += weight;
            };
        add(AccidentalDignityKind::House,
            accidental_house_score(row.house));
        if (ruler != ClassicalRuler::Sun &&
            ruler != ClassicalRuler::Moon) {
            if (speed > 0.0) {
                add(AccidentalDignityKind::DirectMotion,
                    4);
            } else if (speed < 0.0) {
                add(
                    AccidentalDignityKind::
                        RetrogradeMotion,
                    -5);
            }
        }
        if (speed > kLillyMeanDailyMotion[index]) {
            add(AccidentalDignityKind::SwiftMotion, 2);
        } else if (speed <
                   kLillyMeanDailyMotion[index]) {
            add(AccidentalDignityKind::SlowMotion, -2);
        }
        if (ruler != ClassicalRuler::Sun) {
            const auto proximity =
                solar_proximity_at(
                    kClassicalBodyOrder[index],
                    position->ecliptic.longitude_deg,
                    positions[0]
                        ->ecliptic.longitude_deg,
                    options.solar_proximity);
            if (!proximity) {
                return std::unexpected(
                    "accidental dignities: " +
                    proximity.error());
            }
            switch (proximity->kind) {
                case SolarProximityKind::Cazimi:
                    add(AccidentalDignityKind::Cazimi,
                        5);
                    break;
                case SolarProximityKind::Combust:
                    add(AccidentalDignityKind::Combust,
                        -5);
                    break;
                case SolarProximityKind::UnderBeams:
                    add(
                        AccidentalDignityKind::
                            UnderBeams,
                        -4);
                    break;
                case SolarProximityKind::Free:
                    add(
                        AccidentalDignityKind::
                            FreeFromSun,
                        5);
                    break;
            }
        }
        if (ruler == ClassicalRuler::Moon) {
            if (moon_forward >
                    kAccidentalDignityBoundaryEpsilon &&
                moon_forward <
                    180.0 -
                        kAccidentalDignityBoundaryEpsilon) {
                add(AccidentalDignityKind::MoonWaxing,
                    2);
            } else if (
                moon_forward >
                    180.0 +
                        kAccidentalDignityBoundaryEpsilon &&
                moon_forward <
                    360.0 -
                        kAccidentalDignityBoundaryEpsilon) {
                add(AccidentalDignityKind::MoonWaning,
                    -2);
            }
        }
        if (ruler != ClassicalRuler::Sun &&
            ruler != ClassicalRuler::Moon) {
            const auto phase =
                planetary_phase_at(
                    kClassicalBodyOrder[index],
                    position->ecliptic.longitude_deg,
                    positions[0]
                        ->ecliptic.longitude_deg);
            if (!phase) {
                return std::unexpected(
                    "accidental dignities: " +
                    phase.error());
            }
            if (phase->kind ==
                PlanetaryPhaseKind::Oriental) {
                if (is_superior_accidental_planet(
                        ruler)) {
                    add(
                        AccidentalDignityKind::
                            SuperiorOriental,
                        2);
                } else {
                    add(
                        AccidentalDignityKind::
                            InferiorOriental,
                        -2);
                }
            } else if (
                phase->kind ==
                PlanetaryPhaseKind::Occidental) {
                if (is_superior_accidental_planet(
                        ruler)) {
                    add(
                        AccidentalDignityKind::
                            SuperiorOccidental,
                        -2);
                } else {
                    add(
                        AccidentalDignityKind::
                            InferiorOccidental,
                        2);
                }
            }
        }
        if (options.include_aspects) {
            const auto is_partile =
                [&](Body witness_body,
                    double exact_angle) {
                    for (std::size_t index =
                             0;
                         index < positions.size();
                         ++index) {
                        if (kClassicalBodyOrder[index] !=
                            witness_body) {
                            continue;
                        }
                        const double separation =
                            std::abs(std::remainder(
                                position->ecliptic
                                        .longitude_deg -
                                    positions[index]
                                        ->ecliptic
                                        .longitude_deg,
                                360.0));
                        return std::abs(
                                   separation -
                                   exact_angle) <
                               options.partile_orb_deg;
                    }
                    return false;
                };
            const Body self =
                kClassicalBodyOrder[index];
            for (const Body witness : kBenefics) {
                if (witness != self &&
                    is_partile(witness, 0.0)) {
                    add(AccidentalDignityKind::
                            BeneficConjunction,
                        5, witness);
                }
            }
            for (const Body witness : kBenefics) {
                if (witness != self &&
                    is_partile(witness, 120.0)) {
                    add(AccidentalDignityKind::
                            BeneficTrine,
                        4, witness);
                }
            }
            for (const Body witness : kBenefics) {
                if (witness != self &&
                    is_partile(witness, 60.0)) {
                    add(AccidentalDignityKind::
                            BeneficSextile,
                        3, witness);
                }
            }
            for (const Body witness : kMalefics) {
                if (witness != self &&
                    is_partile(witness, 0.0)) {
                    add(AccidentalDignityKind::
                            MaleficConjunction,
                        -5, witness);
                }
            }
            for (const Body witness : kMalefics) {
                if (witness != self &&
                    is_partile(witness, 180.0)) {
                    add(AccidentalDignityKind::
                            MaleficOpposition,
                        -4, witness);
                }
            }
            for (const Body witness : kMalefics) {
                if (witness != self &&
                    is_partile(witness, 90.0)) {
                    add(AccidentalDignityKind::
                            MaleficSquare,
                        -3, witness);
                }
            }
        }
        if (options.include_besiegement) {
            for (const Body target : besieged_targets) {
                if (target ==
                    kClassicalBodyOrder[index]) {
                    add(AccidentalDignityKind::Besieged,
                        -5);
                    break;
                }
            }
        }
        result.bodies[index] = std::move(row);
    }
    return result;
}

std::expected<DignityTotalSet, std::string>
dignity_totals(const Chart& chart,
               const DignityTotalOptions& options) {
    const auto essential =
        dignity_scores(chart, options.essential);
    if (!essential) {
        return std::unexpected(
            "dignity totals essential: " +
            essential.error());
    }
    const auto accidental =
        accidental_dignities(chart,
                             options.accidental);
    if (!accidental) {
        return std::unexpected(
            "dignity totals accidental: " +
            accidental.error());
    }
    DignityTotalSet result;
    result.options = options;
    for (std::size_t index = 0;
         index < result.bodies.size(); ++index) {
        result.bodies[index] = DignityTotal{
            static_cast<ClassicalRuler>(index),
            essential->bodies[index].score,
            0,
            accidental->bodies[index].total_score,
            0,
        };
    }
    if (options.include_mutual_reception) {
        ReceptionOptions reception_options;
        reception_options.dignities = options.essential;
        reception_options.require_aspect = false;
        const auto reception_set =
            receptions(chart, reception_options);
        if (!reception_set) {
            return std::unexpected(
                "dignity totals receptions: " +
                reception_set.error());
        }
        const auto has_reception =
            [&](ClassicalRuler receiver,
                ClassicalRuler received,
                ReceptionDignity dignity) -> bool {
                for (const auto& item :
                     reception_set->receptions) {
                    if (item.receiver == receiver &&
                        item.received == received &&
                        item.dignity == dignity) {
                        return true;
                    }
                }
                return false;
            };
        for (std::size_t first = 0;
             first < result.bodies.size(); ++first) {
            for (std::size_t second = first + 1;
                 second < result.bodies.size();
                 ++second) {
                const auto first_ruler =
                    static_cast<ClassicalRuler>(first);
                const auto second_ruler =
                    static_cast<ClassicalRuler>(second);
                for (const auto dignity :
                     {ReceptionDignity::Domicile,
                      ReceptionDignity::Exaltation}) {
                    if (has_reception(
                            first_ruler, second_ruler,
                            dignity) &&
                        has_reception(
                            second_ruler, first_ruler,
                            dignity)) {
                        const int weight =
                            dignity ==
                                    ReceptionDignity::Domicile
                                ? 5
                                : 4;
                        result.bodies[first]
                            .mutual_reception_score +=
                            weight;
                        result.bodies[second]
                            .mutual_reception_score +=
                            weight;
                    }
                }
            }
        }
    }
    for (auto& row : result.bodies) {
        row.total_score =
            row.essential_score +
            row.mutual_reception_score +
            row.accidental_score;
    }
    return result;
}

namespace {

[[nodiscard]] std::expected<void, std::string>
validate_dignity_options(
    const DignityOptions& options) {
    if (options.triplicity_system !=
            TriplicitySystem::Dorothean &&
        options.triplicity_system !=
            TriplicitySystem::Ptolemaic) {
        return std::unexpected(
            "dignity scoring triplicity system is "
            "invalid");
    }
    if (options.term_system != TermSystem::Egyptian &&
        options.term_system !=
            TermSystem::Ptolemaic) {
        return std::unexpected(
            "dignity scoring term system is invalid");
    }
    return {};
}

struct DegreeDignityProfile {
    ZodiacPosition zodiac{};
    std::array<int, 7> scores{};
    std::array<bool, 7> peregrine{};
};

[[nodiscard]] std::expected<DegreeDignityProfile,
                            std::string>
score_degree(double longitude_deg, bool day_chart,
             const DignityOptions& options) {
    if (!std::isfinite(longitude_deg)) {
        return std::unexpected(
            "dignity score longitude must be finite");
    }
    if (const auto valid =
            validate_dignity_options(options);
        !valid) {
        return std::unexpected(valid.error());
    }

    const double normalized =
        normalize_degrees(longitude_deg);
    const auto zodiac = zodiac_position(normalized);
    if (!zodiac) {
        return std::unexpected(
            "dignity score zodiac: " + zodiac.error());
    }
    const std::size_t sign_index =
        static_cast<std::size_t>(zodiac->sign);
    const auto& triplicity_table =
        options.triplicity_system ==
                TriplicitySystem::Dorothean
            ? kDorotheanTriplicity
            : kPtolemaicTriplicity;
    const auto& term_table =
        options.term_system == TermSystem::Egyptian
            ? kEgyptianTerms
            : kPtolemaicTerms;
    const TriplicityRulers& triplicity =
        triplicity_table[sign_index % 4];
    const auto& terms = term_table[sign_index];
    std::size_t term_index = terms.size() - 1;
    for (std::size_t segment = 0;
         segment < terms.size(); ++segment) {
        if (zodiac->degree_in_sign <
            terms[segment].end_deg) {
            term_index = segment;
            break;
        }
    }
    const std::size_t face_index = std::min(
        static_cast<std::size_t>(
            zodiac->degree_in_sign / 10.0),
        std::size_t{2});
    const ClassicalRuler face_ruler =
        kChaldeanFacesFromMars[
            (sign_index * 3 + face_index) %
            kChaldeanFacesFromMars.size()];
    const ClassicalRuler domicile_ruler =
        kClassicalSignRulers[sign_index];
    const auto exaltation_ruler =
        kClassicalExaltations[sign_index];
    const ClassicalRuler term_ruler =
        terms[term_index].ruler;
    const ClassicalRuler detriment_ruler =
        kClassicalSignRulers[(sign_index + 6) % 12];
    const auto fall_ruler =
        kClassicalExaltations[(sign_index + 6) % 12];

    DegreeDignityProfile result;
    result.zodiac = *zodiac;
    for (std::size_t index = 0;
         index < kClassicalRulerNames.size();
         ++index) {
        const auto ruler =
            static_cast<ClassicalRuler>(index);
        bool has_dignity = false;
        bool has_debility = false;
        int score = 0;
        const auto add_positive =
            [&](bool condition, int points) {
            if (condition) {
                score += points;
                has_dignity = true;
            }
        };
        const auto add_negative =
            [&](bool condition, int points) {
            if (condition) {
                score -= points;
                has_debility = true;
            }
        };
        add_positive(domicile_ruler == ruler, 5);
        add_positive(exaltation_ruler &&
                         *exaltation_ruler == ruler,
                     4);
        const bool triplicity_dignity =
            (day_chart && triplicity.day == ruler) ||
            (!day_chart && triplicity.night == ruler) ||
            (options.count_participating_triplicity &&
             triplicity.participating &&
             *triplicity.participating == ruler);
        add_positive(triplicity_dignity, 3);
        add_positive(term_ruler == ruler, 2);
        add_positive(face_ruler == ruler, 1);
        add_negative(detriment_ruler == ruler, 5);
        add_negative(fall_ruler &&
                         *fall_ruler == ruler,
                     4);
        const bool peregrine =
            !has_dignity && !has_debility;
        if (peregrine) {
            score -= 5;
        }
        result.scores[index] = score;
        result.peregrine[index] = peregrine;
    }
    return result;
}

}  // namespace

std::expected<DignityScoreSet, std::string>
dignity_scores(const Chart& chart,
               const DignityOptions& options) {
    const auto dignities =
        classical_dignities(chart, options);
    if (!dignities) {
        return std::unexpected(dignities.error());
    }

    DignityScoreSet result;
    result.day_chart = dignities->day_chart;
    result.options = options;
    for (std::size_t index = 0;
         index < result.bodies.size(); ++index) {
        const auto profile = score_degree(
            dignities->bodies[index].longitude_deg,
            dignities->day_chart, options);
        if (!profile) {
            return std::unexpected(profile.error());
        }
        result.bodies[index] = DignityScore{
            static_cast<ClassicalRuler>(index),
            profile->scores[index],
            profile->peregrine[index],
        };
    }
    return result;
}

namespace {

[[nodiscard]] DegreeAlmuten make_degree_almuten(
    double normalized_longitude, bool day_chart,
    const DegreeDignityProfile& profile) noexcept {
    DegreeAlmuten result;
    result.longitude_deg = normalized_longitude;
    result.day_chart = day_chart;
    result.zodiac = profile.zodiac;
    result.scores = profile.scores;
    int best = profile.scores[0];
    for (const int score : profile.scores) {
        if (score > best) {
            best = score;
        }
    }
    for (std::size_t index = 0;
         index < profile.scores.size(); ++index) {
        if (profile.scores[index] == best) {
            result.almutens.push_back(
                static_cast<ClassicalRuler>(index));
        }
    }
    return result;
}

}  // namespace

std::expected<DegreeAlmuten, std::string>
almuten_of_degree(const Chart& chart,
                  double longitude_deg,
                  const DignityOptions& options) {
    if (const auto valid =
            validate_dignity_options(options);
        !valid) {
        return std::unexpected(valid.error());
    }
    if (!std::isfinite(longitude_deg)) {
        return std::unexpected(
            "almuten of degree requires a finite longitude");
    }
    const BodyPosition* sun =
        find_chart_body(chart, Body::Sun);
    if (sun == nullptr) {
        return std::unexpected(
            "almuten of degree requires a Sun position");
    }
    if (!std::isfinite(sun->ecliptic.longitude_deg) ||
        !std::isfinite(sun->ecliptic.latitude_deg)) {
        return std::unexpected(
            "almuten of degree requires finite Sun "
            "coordinates");
    }
    if (!std::isfinite(chart.orientation.gast_deg) ||
        !std::isfinite(
            chart.orientation.true_obliquity_deg) ||
        !valid_obliquity(
            chart.orientation.true_obliquity_deg)) {
        return std::unexpected(
            "almuten of degree requires finite Earth "
            "orientation and obliquity in (0, 90) degrees");
    }
    if (!std::isfinite(
            chart.request.location.longitude_deg) ||
        !valid_latitude(
            chart.request.location.latitude_deg)) {
        return std::unexpected(
            "almuten of degree requires a valid geographic "
            "location");
    }
    const bool day_chart =
        sun_above_horizon(chart, *sun);
    const double normalized =
        normalize_degrees(longitude_deg);
    const auto profile =
        score_degree(normalized, day_chart, options);
    if (!profile) {
        return std::unexpected(profile.error());
    }
    return make_degree_almuten(
        normalized, day_chart, *profile);
}

std::expected<DegreeAlmuten, std::string>
midheaven_almuten(const Chart& chart,
                  const DignityOptions& options) {
    if (!std::isfinite(chart.angles.midheaven_deg)) {
        return std::unexpected(
            "midheaven almuten requires a finite "
            "midheaven longitude");
    }
    auto result = almuten_of_degree(
        chart, chart.angles.midheaven_deg, options);
    if (!result) {
        return std::unexpected(
            "midheaven almuten: " + result.error());
    }
    return result;
}

std::expected<HouseAlmutenSet, std::string>
house_almutens(const Chart& chart,
               const DignityOptions& options) {
    HouseAlmutenSet result;
    result.options = options;
    for (std::size_t index = 0;
         index < result.houses.size(); ++index) {
        const double cusp =
            chart.houses.cusp_longitudes_deg[index];
        if (!std::isfinite(cusp)) {
            return std::unexpected(
                "house almutens require finite house cusps");
        }
        auto almuten = almuten_of_degree(
            chart, cusp, options);
        if (!almuten) {
            return std::unexpected(
                "house almutens: " + almuten.error());
        }
        result.houses[index] = *almuten;
        if (index == 0) {
            result.day_chart = almuten->day_chart;
        }
    }
    return result;
}

std::expected<AlmutenFigurisSet, std::string>
almuten_figuris(const EphemerisProvider& provider,
                const Chart& chart,
                const DignityOptions& options) {
    if (const auto valid =
            validate_dignity_options(options);
        !valid) {
        return std::unexpected(valid.error());
    }
    const auto fortune = part_of_fortune(chart);
    if (!fortune) {
        return std::unexpected(
            "almuten figuris: " + fortune.error());
    }
    const BodyPosition* sun =
        find_chart_body(chart, Body::Sun);
    const BodyPosition* moon =
        find_chart_body(chart, Body::Moon);
    if (sun == nullptr || moon == nullptr) {
        return std::unexpected(
            "almuten figuris requires Sun and Moon "
            "positions");
    }
    const bool day_chart =
        sun_above_horizon(chart, *sun);
    const auto syzygy = prenatal_syzygy(
        provider, chart.request.jd_tdb);
    if (!syzygy) {
        return std::unexpected(
            "almuten figuris: " + syzygy.error());
    }

    const std::array<double, 5> longitudes = {
        normalize_degrees(
            sun->ecliptic.longitude_deg),
        normalize_degrees(
            moon->ecliptic.longitude_deg),
        normalize_degrees(chart.angles.ascendant_deg),
        normalize_degrees(*fortune),
        normalize_degrees(syzygy->moon_longitude_deg),
    };
    AlmutenFigurisSet result;
    result.day_chart = day_chart;
    result.options = options;
    result.syzygy = *syzygy;
    for (std::size_t place_index = 0;
         place_index < result.places.size();
         ++place_index) {
        const auto profile = score_degree(
            longitudes[place_index], day_chart,
            options);
        if (!profile) {
            return std::unexpected(profile.error());
        }
        AlmutenPlace place;
        place.kind = static_cast<AlmutenPlaceKind>(
            place_index);
        place.longitude_deg =
            longitudes[place_index];
        place.zodiac = profile->zodiac;
        place.scores = profile->scores;
        int best = place.scores[0];
        for (const int score : place.scores) {
            if (score > best) {
                best = score;
            }
        }
        for (std::size_t index = 0;
             index < place.scores.size(); ++index) {
            if (place.scores[index] == best) {
                place.almutens.push_back(
                    static_cast<ClassicalRuler>(index));
            }
        }
        result.places[place_index] = std::move(place);
    }
    for (std::size_t index = 0;
         index < result.totals.size(); ++index) {
        int total = 0;
        for (const auto& place : result.places) {
            total += place.scores[index];
        }
        result.totals[index] = total;
    }
    int best_total = result.totals[0];
    for (const int total : result.totals) {
        if (total > best_total) {
            best_total = total;
        }
    }
    for (std::size_t index = 0;
         index < result.totals.size(); ++index) {
        if (result.totals[index] == best_total) {
            result.almutens.push_back(
                static_cast<ClassicalRuler>(index));
        }
    }
    return result;
}

std::string_view zodiacal_releasing_loosing_bond_name(
    ZodiacalReleasingLoosingBond bond) noexcept {
    switch (bond) {
        case ZodiacalReleasingLoosingBond::Opposite:
            return "对宫";
        case ZodiacalReleasingLoosingBond::Trine:
            return "三角宫位";
    }
    return std::string_view{};
}

namespace {

[[nodiscard]] ZodiacalReleasingPeriod
build_zodiacal_releasing_period(
    std::uint8_t level,
    std::size_t sign_index,
    double start_jd_tdb,
    double end_jd_tdb,
    double unit_days,
    std::uint8_t max_level,
    std::size_t loosing_offset) {
    ZodiacalReleasingPeriod period;
    period.level = level;
    period.sign = static_cast<ZodiacSign>(sign_index);
    period.ruler = kClassicalSignRulers[sign_index];
    period.start_jd_tdb = start_jd_tdb;
    period.end_jd_tdb = end_jd_tdb;
    if (level >= max_level || start_jd_tdb >= end_jd_tdb) {
        return period;
    }
    const double child_unit = unit_days / 12.0;
    double cursor = start_jd_tdb;
    for (std::size_t offset = 0;
         offset < 12 && cursor < end_jd_tdb; ++offset) {
        const std::size_t child_sign =
            (sign_index + offset) % 12;
        const double child_length =
            kZodiacalReleasingYears[child_sign] * child_unit;
        const double child_end =
            std::min(cursor + child_length, end_jd_tdb);
        period.children.push_back(
            build_zodiacal_releasing_period(
                static_cast<std::uint8_t>(level + 1),
                child_sign, cursor, child_end, child_unit,
                max_level, loosing_offset));
        cursor = child_end;
    }
    if (cursor < end_jd_tdb) {
        std::size_t child_sign =
            (sign_index + loosing_offset) % 12;
        bool first_after_loosing = true;
        while (cursor < end_jd_tdb) {
            const double child_length =
                kZodiacalReleasingYears[child_sign] * child_unit;
            const double child_end =
                std::min(cursor + child_length, end_jd_tdb);
            auto child = build_zodiacal_releasing_period(
                static_cast<std::uint8_t>(level + 1),
                child_sign, cursor, child_end, child_unit,
                max_level, loosing_offset);
            child.is_loosing_of_the_bond =
                first_after_loosing;
            period.children.push_back(std::move(child));
            first_after_loosing = false;
            cursor = child_end;
            child_sign = (child_sign + 1) % 12;
        }
    }
    return period;
}

void mark_zodiacal_releasing_peaks(
    ZodiacalReleasingPeriod& period,
    ZodiacSign fortune_sign) {
    const int offset =
        (static_cast<int>(period.sign) -
         static_cast<int>(fortune_sign) + 12) %
        12;
    period.is_angular =
        offset == 0 || offset == 3 ||
        offset == 6 || offset == 9;
    period.is_peak = offset == 9;
    period.is_major = offset == 0 || offset == 9;
    period.is_moderate = offset == 6;
    period.is_minor = offset == 3;
    for (auto& child : period.children) {
        mark_zodiacal_releasing_peaks(
            child, fortune_sign);
    }
}

}  // namespace

std::expected<ZodiacalReleasingSet, std::string>
zodiacal_releasing(double start_jd_tdb,
                   double start_longitude_deg,
                   double span_years,
                   const ZodiacalReleasingOptions& options) {
    if (!std::isfinite(start_jd_tdb)) {
        return std::unexpected(
            "zodiacal releasing start jd_tdb must be "
            "finite");
    }
    if (!std::isfinite(start_longitude_deg)) {
        return std::unexpected(
            "zodiacal releasing start longitude must be "
            "finite");
    }
    if (!std::isfinite(span_years) ||
        span_years <= 0.0) {
        return std::unexpected(
            "zodiacal releasing span_years must be "
            "positive and finite");
    }
    if (!std::isfinite(options.year_days) ||
        options.year_days <= 0.0) {
        return std::unexpected(
            "zodiacal releasing year_days must be "
            "positive and finite");
    }
    if (options.max_level < 1 ||
        options.max_level > 4) {
        return std::unexpected(
            "zodiacal releasing max_level must be "
            "between 1 and 4");
    }
    if (options.loosing_bond !=
            ZodiacalReleasingLoosingBond::Opposite &&
        options.loosing_bond !=
            ZodiacalReleasingLoosingBond::Trine) {
        return std::unexpected(
            "zodiacal releasing loosing_bond is invalid");
    }
    const std::size_t loosing_offset =
        options.loosing_bond ==
                ZodiacalReleasingLoosingBond::Trine
            ? 4
            : 6;
    const double end_jd_tdb =
        start_jd_tdb +
        span_years * options.year_days;
    if (!std::isfinite(end_jd_tdb)) {
        return std::unexpected(
            "zodiacal releasing end jd_tdb must be "
            "finite");
    }
    const auto start_zodiac = zodiac_position(
        normalize_degrees(start_longitude_deg));
    if (!start_zodiac) {
        return std::unexpected(
            "zodiacal releasing start zodiac: " +
            start_zodiac.error());
    }

    ZodiacalReleasingSet result;
    result.start_jd_tdb = start_jd_tdb;
    result.end_jd_tdb = end_jd_tdb;
    result.year_days = options.year_days;
    result.max_level = options.max_level;
    result.start_zodiac = *start_zodiac;
    result.loosing_bond = options.loosing_bond;

    double cursor = start_jd_tdb;
    std::size_t sign_index =
        static_cast<std::size_t>(start_zodiac->sign);
    while (cursor < end_jd_tdb) {
        const double period_length =
            kZodiacalReleasingYears[sign_index] *
            options.year_days;
        const double period_end =
            std::min(cursor + period_length, end_jd_tdb);
        result.periods.push_back(
            build_zodiacal_releasing_period(
                1, sign_index, cursor, period_end,
                options.year_days, options.max_level,
                loosing_offset));
        cursor = period_end;
        sign_index = (sign_index + 1) % 12;
    }
    return result;
}

std::expected<ZodiacalReleasingSet, std::string>
zodiacal_releasing_from_chart(
    const Chart& chart,
    LotKind lot,
    double span_years,
    const ZodiacalReleasingOptions& options) {
    if (lot != LotKind::Fortune &&
        lot != LotKind::Spirit) {
        return std::unexpected(
            "zodiacal releasing from chart supports only "
            "Fortune or Spirit");
    }
    const auto fortune = part_of_fortune(chart);
    if (!fortune) {
        return std::unexpected(
            "zodiacal releasing from chart: " +
            fortune.error());
    }
    const auto fortune_zodiac =
        zodiac_position(*fortune);
    if (!fortune_zodiac) {
        return std::unexpected(
            "zodiacal releasing from chart: "
            "invalid lot zodiac");
    }
    double start_longitude = *fortune;
    if (lot == LotKind::Spirit) {
        start_longitude = normalize_degrees(
            2.0 * chart.angles.ascendant_deg - *fortune);
        const auto spirit_zodiac =
            zodiac_position(start_longitude);
        if (!spirit_zodiac) {
            return std::unexpected(
                "zodiacal releasing from chart: "
                "invalid lot zodiac");
        }
        if (fortune_zodiac->sign ==
            spirit_zodiac->sign) {
            start_longitude =
                normalize_degrees(
                    start_longitude + 30.0);
        }
    }
    auto result = zodiacal_releasing(
        chart.request.jd_tdb, start_longitude,
        span_years, options);
    if (!result) {
        return std::unexpected(
            "zodiacal releasing from chart: " +
            result.error());
    }
    for (auto& period : result->periods) {
        mark_zodiacal_releasing_peaks(
            period, fortune_zodiac->sign);
    }
    return result;
}

std::expected<ZodiacalReleasingSet, std::string>
zodiacal_releasing_from_chart_longitude(
    const Chart& chart,
    double start_longitude_deg,
    double span_years,
    const ZodiacalReleasingOptions& options) {
    auto result = zodiacal_releasing(
        chart.request.jd_tdb, start_longitude_deg,
        span_years, options);
    if (!result) {
        return std::unexpected(
            "zodiacal releasing from chart longitude: " +
            result.error());
    }
    const auto fortune = part_of_fortune(chart);
    if (!fortune) {
        return std::unexpected(
            "zodiacal releasing from chart longitude: " +
            fortune.error());
    }
    const auto fortune_zodiac =
        zodiac_position(*fortune);
    if (!fortune_zodiac) {
        return std::unexpected(
            "zodiacal releasing from chart longitude: "
            "invalid fortune zodiac");
    }
    for (auto& period : result->periods) {
        mark_zodiacal_releasing_peaks(
            period, fortune_zodiac->sign);
    }
    return result;
}

std::string_view decennials_start_rule_name(
    DecennialsStartRule rule) noexcept {
    switch (rule) {
        case DecennialsStartRule::SectLight:
            return "宗派光体";
        case DecennialsStartRule::OtherLight:
            return "另一光体";
        case DecennialsStartRule::PlanetAfterAscendant:
            return "上升之后行星";
        case DecennialsStartRule::AscendantRuler:
            return "上升主星";
        case DecennialsStartRule::ExplicitFirstRuler:
            return "显式主星";
        case DecennialsStartRule::SectLightOrOtherIfAfflicted:
            return "宗派光体受克用另一光体";
    }
    return std::string_view{};
}

std::string_view decennials_subdivision_name(
    DecennialsSubdivision subdivision) noexcept {
    switch (subdivision) {
        case DecennialsSubdivision::Proportional:
            return "按小年比例";
        case DecennialsSubdivision::DayCycle:
            return "129 天周期";
        case DecennialsSubdivision::DayCycleFromL2:
            return "129 天周期（自 L2）";
        case DecennialsSubdivision::DayCycleFromL1:
            return "129 天周期（自 L1）";
    }
    return std::string_view{};
}

std::expected<DecennialsSet, std::string>
decennials(const Chart& chart,
           double span_years,
           const DecennialsOptions& options) {
    if (!std::isfinite(span_years) ||
        span_years <= 0.0) {
        return std::unexpected(
            "decennials span_years must be positive and "
            "finite");
    }
    if (!std::isfinite(options.year_days) ||
        options.year_days <= 0.0) {
        return std::unexpected(
            "decennials year_days must be positive and "
            "finite");
    }
    if (options.max_level < 1 ||
        options.max_level > 4) {
        return std::unexpected(
            "decennials max_level must be in 1..4");
    }
    if (!std::isfinite(
            options.affliction.malefic_aspect_orb_deg) ||
        options.affliction.malefic_aspect_orb_deg < 0.0 ||
        options.affliction.malefic_aspect_orb_deg >= 45.0) {
        return std::unexpected(
            "decennials affliction malefic aspect orb must "
            "be finite and in [0, 45) degrees");
    }
    if (!std::isfinite(
            options.affliction.besieged_orb_deg) ||
        options.affliction.besieged_orb_deg < 0.0 ||
        options.affliction.besieged_orb_deg >= 180.0) {
        return std::unexpected(
            "decennials affliction besieged orb must be "
            "finite and in [0, 180) degrees");
    }
    if (!std::isfinite(
            options.affliction.solar_beams_orb_deg) ||
        options.affliction.solar_beams_orb_deg < 0.0 ||
        options.affliction.solar_beams_orb_deg >= 180.0) {
        return std::unexpected(
            "decennials affliction solar beams orb must "
            "be finite and in [0, 180) degrees");
    }
    switch (options.subdivision) {
        case DecennialsSubdivision::Proportional:
        case DecennialsSubdivision::DayCycle:
        case DecennialsSubdivision::DayCycleFromL2:
        case DecennialsSubdivision::DayCycleFromL1:
            break;
        default:
            return std::unexpected(
                "decennials subdivision is invalid");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            "decennials natal jd_tdb must be finite");
    }
    if (!std::isfinite(
            chart.request.location.longitude_deg) ||
        !valid_latitude(
            chart.request.location.latitude_deg)) {
        return std::unexpected(
            "decennials requires a valid geographic "
            "location");
    }
    if (!std::isfinite(chart.orientation.gast_deg) ||
        !std::isfinite(
            chart.orientation.true_obliquity_deg) ||
        !valid_obliquity(
            chart.orientation.true_obliquity_deg)) {
        return std::unexpected(
            "decennials requires finite Earth orientation "
            "and obliquity in (0, 90) degrees");
    }

    constexpr std::array<Body, 7> kClassicalBodies = {
        Body::Sun,     Body::Moon,   Body::Mercury,
        Body::Venus,   Body::Mars,   Body::Jupiter,
        Body::Saturn,
    };
    std::array<const BodyPosition*, 7> positions{};
    for (std::size_t index = 0;
         index < kClassicalBodies.size(); ++index) {
        positions[index] =
            find_chart_body(chart, kClassicalBodies[index]);
        if (positions[index] == nullptr) {
            return std::unexpected(
                "decennials requires all seven classical "
                "planets");
        }
        const double longitude =
            positions[index]->ecliptic.longitude_deg;
        if (!std::isfinite(longitude) ||
            (index == 0 &&
             !std::isfinite(
                 positions[index]->ecliptic
                     .latitude_deg))) {
            return std::unexpected(
                "decennials requires finite classical planet "
                "longitudes and a finite Sun latitude");
        }
    }

    const bool day_chart =
        sun_above_horizon(chart, *positions[0]);
    const std::size_t sect_index =
        day_chart ? 0 : 1;
    std::size_t start_index = sect_index;
    DecennialsStartRule effective_rule =
        DecennialsStartRule::SectLight;
    bool sect_light_afflicted = false;
    const auto longitude_separation =
        [](double first, double second) noexcept {
            const double difference =
                normalize_degrees(first - second);
            return difference <= 180.0
                       ? difference
                       : 360.0 - difference;
        };

    const auto ruler_index =
        [](ClassicalRuler ruler,
           std::size_t& index) -> bool {
        switch (ruler) {
            case ClassicalRuler::Sun:
                index = 0;
                return true;
            case ClassicalRuler::Moon:
                index = 1;
                return true;
            case ClassicalRuler::Mercury:
                index = 2;
                return true;
            case ClassicalRuler::Venus:
                index = 3;
                return true;
            case ClassicalRuler::Mars:
                index = 4;
                return true;
            case ClassicalRuler::Jupiter:
                index = 5;
                return true;
            case ClassicalRuler::Saturn:
                index = 6;
                return true;
        }
        return false;
    };

    if (options.first_ruler.has_value()) {
        if (options.start_rule !=
                DecennialsStartRule::SectLight &&
            options.start_rule !=
                DecennialsStartRule::ExplicitFirstRuler) {
            return std::unexpected(
                "decennials cannot combine first_ruler with "
                "a derived start rule");
        }
        if (!ruler_index(*options.first_ruler,
                         start_index)) {
            return std::unexpected(
                "decennials first_ruler is invalid");
        }
        effective_rule =
            DecennialsStartRule::ExplicitFirstRuler;
    } else {
        switch (options.start_rule) {
            case DecennialsStartRule::SectLight:
                start_index = sect_index;
                effective_rule =
                    DecennialsStartRule::SectLight;
                break;
            case DecennialsStartRule::OtherLight:
                start_index = 1 - sect_index;
                effective_rule =
                    DecennialsStartRule::OtherLight;
                break;
            case DecennialsStartRule::PlanetAfterAscendant: {
                if (!std::isfinite(
                        chart.angles.ascendant_deg)) {
                    return std::unexpected(
                        "decennials "
                        "PlanetAfterAscendant requires "
                        "a finite ascendant");
                }
                const double ascendant =
                    normalize_degrees(
                        chart.angles.ascendant_deg);
                double best_arc = 360.0;
                std::size_t best_index = 0;
                for (std::size_t index = 0;
                     index < kClassicalBodies.size();
                     ++index) {
                    const double arc =
                        normalize_degrees(
                            positions[index]
                                    ->ecliptic
                                    .longitude_deg -
                            ascendant);
                    if (arc == 0.0) {
                        continue;
                    }
                    if (arc < best_arc) {
                        best_arc = arc;
                        best_index = index;
                    } else if (arc == best_arc) {
                        return std::unexpected(
                            "decennials cannot order "
                            "classical planets with "
                            "identical longitudes after "
                            "the ascendant");
                    }
                }
                if (best_arc >= 360.0) {
                    return std::unexpected(
                        "decennials "
                        "PlanetAfterAscendant requires a "
                        "classical planet after the "
                        "ascendant");
                }
                start_index = best_index;
                effective_rule =
                    DecennialsStartRule::
                        PlanetAfterAscendant;
                break;
            }
            case DecennialsStartRule::AscendantRuler: {
                if (!std::isfinite(
                        chart.angles.ascendant_deg)) {
                    return std::unexpected(
                        "decennials AscendantRuler "
                        "requires a finite ascendant");
                }
                const auto position =
                    zodiac_position(
                        chart.angles.ascendant_deg);
                if (!position) {
                    return std::unexpected(
                        "decennials ascendant is "
                        "invalid");
                }
                const std::size_t sign_index =
                    static_cast<std::size_t>(
                        position->sign);
                const ProfectionRuler ruler =
                    kProfectionSignRulers[sign_index];
                start_index =
                    static_cast<std::size_t>(ruler);
                effective_rule =
                    DecennialsStartRule::AscendantRuler;
                break;
            }
            case DecennialsStartRule::
                SectLightOrOtherIfAfflicted: {
                const double sect_longitude =
                    positions[sect_index]
                        ->ecliptic.longitude_deg;
                bool afflicted = false;
                if (options.affliction.malefic_aspects) {
                    constexpr std::array<std::size_t, 2>
                        kMaleficIndices = {4, 6};
                    constexpr std::array<double, 3>
                        kHardAspects = {0.0, 90.0, 180.0};
                    for (const std::size_t malefic :
                         kMaleficIndices) {
                        const double separation =
                            longitude_separation(
                                sect_longitude,
                                positions[malefic]
                                    ->ecliptic.longitude_deg);
                        for (const double exact : kHardAspects) {
                            if (std::abs(separation - exact) <=
                                options.affliction
                                    .malefic_aspect_orb_deg) {
                                afflicted = true;
                            }
                        }
                    }
                }
                if (!afflicted &&
                    options.affliction.besieged) {
                    BesiegementOptions besieged_options;
                    besieged_options.orb_deg =
                        options.affliction.besieged_orb_deg;
                    const auto besieged = besiegements(
                        chart, besieged_options);
                    if (!besieged) {
                        return std::unexpected(
                            besieged.error());
                    }
                    for (const Besiegement& item : *besieged) {
                        if (item.target ==
                            kClassicalBodies[sect_index]) {
                            afflicted = true;
                        }
                    }
                }
                if (!afflicted &&
                    options.affliction.solar_beams &&
                    sect_index == 1) {
                    const double separation =
                        longitude_separation(
                            positions[0]
                                ->ecliptic.longitude_deg,
                            sect_longitude);
                    if (separation <=
                        options.affliction
                            .solar_beams_orb_deg) {
                        afflicted = true;
                    }
                }
                sect_light_afflicted = afflicted;
                start_index =
                    afflicted ? 1 - sect_index : sect_index;
                effective_rule =
                    DecennialsStartRule::
                        SectLightOrOtherIfAfflicted;
                break;
            }
            case DecennialsStartRule::ExplicitFirstRuler:
                return std::unexpected(
                    "decennials ExplicitFirstRuler "
                    "requires first_ruler");
            default:
                return std::unexpected(
                    "decennials start_rule is invalid");
        }
    }
    const double start_longitude =
        positions[start_index]->ecliptic.longitude_deg;

    struct OrderedPlanet {
        double arc_deg = 0.0;
        ClassicalRuler ruler = ClassicalRuler::Sun;
    };
    std::vector<OrderedPlanet> ordered;
    ordered.reserve(6);
    for (std::size_t index = 0;
         index < kClassicalBodies.size(); ++index) {
        if (index == start_index) {
            continue;
        }
        const double arc_deg = normalize_degrees(
            positions[index]->ecliptic.longitude_deg -
            start_longitude);
        if (arc_deg == 0.0) {
            return std::unexpected(
                "decennials cannot order a classical planet "
                "at the same longitude as the starting ruler");
        }
        for (const OrderedPlanet& prior : ordered) {
            if (prior.arc_deg == arc_deg) {
                return std::unexpected(
                    "decennials cannot order classical "
                    "planets with identical longitudes");
            }
        }
        ordered.push_back(
            {arc_deg,
             static_cast<ClassicalRuler>(index)});
    }
    std::sort(
        ordered.begin(), ordered.end(),
        [](const OrderedPlanet& left,
           const OrderedPlanet& right) {
            return left.arc_deg < right.arc_deg;
        });

    DecennialsSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.start_jd_tdb = chart.request.jd_tdb;
    result.end_jd_tdb =
        chart.request.jd_tdb +
        span_years * options.year_days;
    if (!std::isfinite(result.end_jd_tdb)) {
        return std::unexpected(
            "decennials end jd_tdb must be finite");
    }
    const double major_span_years =
        options.subdivision ==
                DecennialsSubdivision::DayCycleFromL1
            ? 129.0 / options.year_days
            : 10.75;
    const double estimated_major_periods =
        std::ceil(span_years / major_span_years);
    if (!std::isfinite(estimated_major_periods) ||
        estimated_major_periods > 10000.0) {
        return std::unexpected(
            "decennials span produces too many major "
            "periods");
    }
    result.year_days = options.year_days;
    result.max_level = options.max_level;
    result.day_chart = day_chart;
    result.first_ruler =
        static_cast<ClassicalRuler>(start_index);
    result.start_rule = effective_rule;
    result.sect_light_afflicted =
        sect_light_afflicted;
    result.subdivision = options.subdivision;
    result.sequence[0] = result.first_ruler;
    for (std::size_t index = 0;
         index < ordered.size(); ++index) {
        result.sequence[index + 1] = ordered[index].ruler;
    }

    const double month_days = options.year_days / 12.0;
    constexpr double kMajorMonths = 129.0;
    std::uint8_t day_cycle_min_level = 5;
    switch (options.subdivision) {
        case DecennialsSubdivision::DayCycle:
            day_cycle_min_level = 3;
            break;
        case DecennialsSubdivision::DayCycleFromL2:
            day_cycle_min_level = 2;
            break;
        case DecennialsSubdivision::DayCycleFromL1:
            day_cycle_min_level = 1;
            break;
        case DecennialsSubdivision::Proportional:
            break;
    }
    const double major_days =
        day_cycle_min_level <= 1
            ? kMajorMonths
            : kMajorMonths * month_days;

    // 递归生成下级周期：每级都从父周期的主星起按同一序列轮转。
    // L2 的标称长度仍取各曜小年月数（与旧实现逐位一致）；
    // 默认 L3/L4 把父周期的标称长度按小年/129 的比例再分配给七个
    // 子周期；日周期族（`DayCycle`、`DayCycleFromL2`、`DayCycleFromL1`）
    // 从各自起始层起把各曜小年按“天数”分配（19/25/20/8/15/12/30 天，
    // 一周期 129 天）循环到父周期终点；`DayCycleFromL1` 的 L1 每个
    // 129 天。实际子周期截断到父周期的实际终点。
    const auto sequence_position =
        [&result](ClassicalRuler ruler) -> std::size_t {
        for (std::size_t index = 0; index < 7; ++index) {
            if (result.sequence[index] == ruler) {
                return index;
            }
        }
        return 0;
    };
    const auto fill_children =
        [&](auto&& self, DecennialsPeriod& parent,
            double parent_nominal_days,
            std::uint8_t child_level) -> void {
        if (child_level > options.max_level ||
            parent.end_jd_tdb <= parent.start_jd_tdb) {
            return;
        }
        const std::size_t sequence_start =
            sequence_position(parent.ruler);
        const bool day_cycle =
            child_level >= day_cycle_min_level;
        const std::size_t child_limit =
            day_cycle ? std::size_t{1000}
                      : std::size_t{7};
        double child_cursor = parent.start_jd_tdb;
        for (std::size_t offset = 0;
             offset < child_limit &&
             child_cursor < parent.end_jd_tdb;
             ++offset) {
            const ClassicalRuler child_ruler =
                result.sequence[
                    (sequence_start + offset) % 7];
            const double minor_months =
                kDecennialMinorMonths
                    [static_cast<std::size_t>(
                        child_ruler)];
            const double child_nominal_days =
                day_cycle
                    ? minor_months
                    : child_level == 2
                          ? minor_months * month_days
                          : parent_nominal_days *
                                minor_months /
                                kMajorMonths;
            const double child_end = std::min(
                child_cursor + child_nominal_days,
                parent.end_jd_tdb);
            DecennialsPeriod child{
                child_level,
                child_ruler,
                child_cursor,
                child_end,
                {},
            };
            if (child_level < options.max_level) {
                self(self, child, child_nominal_days,
                     static_cast<std::uint8_t>(
                         child_level + 1));
            }
            child_cursor = child_end;
            parent.children.push_back(std::move(child));
        }
    };

    double cursor = chart.request.jd_tdb;
    std::size_t sequence_index = 0;
    while (cursor < result.end_jd_tdb) {
        const double period_end =
            std::min(cursor + major_days,
                     result.end_jd_tdb);
        DecennialsPeriod root;
        root.level = 1;
        root.ruler = result.sequence[sequence_index];
        root.start_jd_tdb = cursor;
        root.end_jd_tdb = period_end;
        if (options.max_level >= 2) {
            fill_children(fill_children, root,
                          major_days, 2);
        }
        result.periods.push_back(std::move(root));
        cursor = period_end;
        sequence_index = (sequence_index + 1) % 7;
    }
    return result;
}

std::expected<ReceptionSet, std::string>
receptions(const Chart& chart,
           const ReceptionOptions& options) {
    if (const auto valid =
            validate_aspect_orbs(options.aspect_orbs);
        !valid) {
        return std::unexpected(valid.error());
    }
    const auto dignities =
        classical_dignities(chart, options.dignities);
    if (!dignities) {
        return std::unexpected(dignities.error());
    }

    ReceptionSet result;
    result.day_chart = dignities->day_chart;
    result.dignity_options = options.dignities;
    result.require_aspect = options.require_aspect;
    result.aspect_orbs = options.aspect_orbs;

    constexpr std::size_t kRulerCount = 7;
    std::array<std::array<bool, kRulerCount>,
               kRulerCount>
        received_by{};
    for (std::size_t receiver_index = 0;
         receiver_index < kRulerCount;
         ++receiver_index) {
        const auto receiver =
            static_cast<ClassicalRuler>(receiver_index);
        for (std::size_t received_index = 0;
             received_index < kRulerCount;
             ++received_index) {
            if (receiver_index == received_index) {
                continue;
            }
            const auto received =
                static_cast<ClassicalRuler>(
                    received_index);
            const auto& dignity =
                dignities->bodies[received_index];
            const auto aspect = match_aspect(
                dignity.longitude_deg,
                dignities->bodies[receiver_index]
                    .longitude_deg,
                options.aspect_orbs);
            if (options.require_aspect && !aspect) {
                continue;
            }
            const std::optional<AspectKind> aspect_kind =
                aspect
                    ? std::optional<AspectKind>(
                          aspect->kind)
                    : std::nullopt;
            const auto add =
                [&](ReceptionDignity kind) {
                result.receptions.push_back(
                    Reception{receiver, received,
                              kind, aspect_kind});
                received_by[receiver_index]
                           [received_index] = true;
            };
            if (dignity.domicile_ruler == receiver) {
                add(ReceptionDignity::Domicile);
            }
            if (dignity.exaltation_ruler &&
                *dignity.exaltation_ruler == receiver) {
                add(ReceptionDignity::Exaltation);
            }
            const auto& triplicity =
                dignity.triplicity_rulers;
            const bool triplicity_receives =
                (result.day_chart &&
                 triplicity.day == receiver) ||
                (!result.day_chart &&
                 triplicity.night == receiver) ||
                (options.dignities
                     .count_participating_triplicity &&
                 triplicity.participating &&
                 *triplicity.participating == receiver);
            if (triplicity_receives) {
                add(ReceptionDignity::Triplicity);
            }
            if (dignity.term_ruler == receiver) {
                add(ReceptionDignity::Term);
            }
            if (dignity.face_ruler == receiver) {
                add(ReceptionDignity::Face);
            }
        }
    }
    for (std::size_t first = 0;
         first < kRulerCount; ++first) {
        for (std::size_t second = first + 1;
             second < kRulerCount; ++second) {
            if (received_by[first][second] &&
                received_by[second][first]) {
                result.mutual_receptions.push_back(
                    MutualReception{
                        static_cast<ClassicalRuler>(first),
                        static_cast<ClassicalRuler>(second),
                    });
            }
        }
    }
    return result;
}

namespace {

struct ChartPointCoordinates {
    std::array<double, kChartPointCount> longitudes{};
    std::array<double, kChartPointCount> latitudes{};
};

[[nodiscard]] std::expected<
    std::array<double, kChartPointCount>, std::string>
collect_point_longitudes(const Chart& chart,
                         std::string_view feature) {
    std::array<double, kChartPointCount> longitudes{};
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const BodyPosition* position =
            find_chart_body(chart, kBodyOrder[index]);
        if (position == nullptr) {
            return std::unexpected(
                std::string(feature) +
                " require all ten body positions");
        }
        if (!std::isfinite(
                position->ecliptic.longitude_deg)) {
            return std::unexpected(
                std::string(feature) +
                " require finite body longitudes");
        }
        longitudes[index] =
            position->ecliptic.longitude_deg;
    }
    if (!std::isfinite(chart.angles.ascendant_deg) ||
        !std::isfinite(chart.angles.midheaven_deg)) {
        return std::unexpected(
            std::string(feature) +
            " require finite ascendant and midheaven");
    }
    longitudes[kBodyCount] =
        chart.angles.ascendant_deg;
    longitudes[kBodyCount + 1] =
        chart.angles.midheaven_deg;
    return longitudes;
}

[[nodiscard]] std::expected<ChartPointCoordinates, std::string>
collect_point_coordinates(const Chart& chart,
                          std::string_view feature) {
    const auto longitudes =
        collect_point_longitudes(chart, feature);
    if (!longitudes) {
        return std::unexpected(longitudes.error());
    }
    ChartPointCoordinates result;
    result.longitudes = *longitudes;
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const BodyPosition* position =
            find_chart_body(chart, kBodyOrder[index]);
        if (position == nullptr) {
            return std::unexpected(
                std::string(feature) +
                " require all ten body positions");
        }
        if (!std::isfinite(
                position->ecliptic.latitude_deg)) {
            return std::unexpected(
                std::string(feature) +
                " require finite body latitudes");
        }
        result.latitudes[index] =
            position->ecliptic.latitude_deg;
    }
    result.latitudes[kBodyCount] = 0.0;
    result.latitudes[kBodyCount + 1] = 0.0;
    return result;
}

[[nodiscard]] double reflected_longitude_deg(
    double longitude_deg, AntiscionKind kind) noexcept {
    return normalize_degrees(
        kind == AntiscionKind::Antiscion
            ? 180.0 - longitude_deg
            : 360.0 - longitude_deg);
}

struct SpecialDegreeMasks {
    std::uint32_t deep = 0;
    std::uint32_t lame = 0;
    std::uint32_t increasing_fortune = 0;
};

// Lilly《Christian Astrology》“Two necessary tables of the signs”三类度数；
// 每类为 30 位掩码，位 i 表示星座内 0-based 第 i 度，即 Dg. (i + 1)。
// 注释中的 Dg. 保留原表 1-based 序号。
constexpr std::array<SpecialDegreeMasks, 12>
    kSpecialDegreeTable = {{
        // Aries: deep Dg. 6, 11, 16, 23, 29; lame none; IF 19
        {0x10408420u, 0x00000000u, 0x00040000u},
        // Taurus: deep Dg. 5, 12, 24, 25; lame 6-10; IF 3, 15, 27
        {0x01800810u, 0x000003E0u, 0x04004004u},
        // Gemini: deep Dg. 2, 12, 17, 26, 30; lame none; IF 11
        {0x22010802u, 0x00000000u, 0x00000400u},
        // Cancer: deep Dg. 12, 17, 23, 26, 30; lame 9-15; IF 1-4, 15
        {0x22410800u, 0x00007F00u, 0x0000400Fu},
        // Leo: deep Dg. 6, 13, 15, 22, 23, 28; lame 18, 27, 28;
        // IF 2, 5, 7, 19
        {0x08605020u, 0x0C020000u, 0x00040052u},
        // Virgo: deep Dg. 8, 13, 16, 21, 22; lame none; IF 3, 14, 20
        {0x00309080u, 0x00000000u, 0x00082004u},
        // Libra: deep Dg. 1, 7, 20, 30; lame none; IF 3, 15, 21
        {0x20080041u, 0x00000000u, 0x00104004u},
        // Scorpio: deep Dg. 9, 10, 22, 23, 27; lame 19, 28;
        // IF 7, 18, 20
        {0x04600300u, 0x08040000u, 0x000A0040u},
        // Sagittarius: deep Dg. 7, 12, 15, 24, 27, 30;
        // lame 1, 7, 8, 18, 19; IF 13, 20
        {0x24804840u, 0x000600C1u, 0x00081000u},
        // Capricorn: deep Dg. 7, 17, 22, 24, 29; lame 26-29;
        // IF 12, 13, 14, 20
        {0x10A10040u, 0x1E000000u, 0x00083800u},
        // Aquarius: deep Dg. 1, 12, 17, 22, 24, 29; lame 18, 19;
        // IF 7, 16, 17, 20
        {0x10A10801u, 0x00060000u, 0x00098040u},
        // Pisces: deep Dg. 4, 9, 24, 27, 28; lame none; IF 13, 20
        {0x0C800108u, 0x00000000u, 0x00081000u},
    }};

}  // namespace

std::expected<ChartPointAspectSet, std::string>
chart_point_aspects(const Chart& chart,
                    const AspectOrbs& orbs) {
    constexpr std::string_view kFeature =
        "chart point aspects";
    if (const auto valid = validate_aspect_orbs(orbs);
        !valid) {
        return std::unexpected(
            std::string(kFeature) + ": " + valid.error());
    }
    const auto longitudes =
        collect_point_longitudes(chart, kFeature);
    if (!longitudes) {
        return std::unexpected(longitudes.error());
    }
    ChartPointAspectSet result;
    result.aspect_orbs = orbs;
    result.aspects.reserve(
        kChartPointCount * (kChartPointCount - 1) / 2);
    for (std::size_t first = 0;
         first < kChartPointCount; ++first) {
        for (std::size_t second = first + 1;
             second < kChartPointCount; ++second) {
            const auto match = match_aspect(
                (*longitudes)[first],
                (*longitudes)[second], orbs);
            if (!match) {
                continue;
            }
            result.aspects.push_back(ChartPointAspect{
                static_cast<ChartPoint>(first),
                static_cast<ChartPoint>(second),
                match->kind,
                match->exact_angle_deg,
                match->separation_deg,
                match->orb_deg,
            });
        }
    }
    return result;
}

std::expected<HouseCuspAspectSet, std::string>
house_cusp_aspects(const Chart& chart,
                   const AspectOrbs& orbs) {
    constexpr std::string_view kFeature =
        "house cusp aspects";
    if (const auto valid = validate_aspect_orbs(orbs);
        !valid) {
        return std::unexpected(
            std::string(kFeature) + ": " + valid.error());
    }
    constexpr std::size_t kPointCount =
        kBodyCount + kHouseCount;
    std::array<double, kPointCount> longitudes{};
    for (std::size_t index = 0;
         index < kBodyCount; ++index) {
        const BodyPosition* position =
            find_chart_body(chart, kBodyOrder[index]);
        if (position == nullptr) {
            return std::unexpected(
                std::string(kFeature) +
                " requires all ten body positions");
        }
        if (!std::isfinite(
                position->ecliptic.longitude_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite body longitudes");
        }
        longitudes[index] =
            position->ecliptic.longitude_deg;
    }
    for (std::size_t index = 0;
         index < kHouseCount; ++index) {
        const double cusp =
            chart.houses.cusp_longitudes_deg[index];
        if (!std::isfinite(cusp)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite house cusps");
        }
        longitudes[kBodyCount + index] = cusp;
    }
    HouseCuspAspectSet result;
    result.aspect_orbs = orbs;
    result.aspects.reserve(
        kPointCount * (kPointCount - 1) / 2);
    for (std::size_t first = 0;
         first < kPointCount; ++first) {
        for (std::size_t second = first + 1;
             second < kPointCount; ++second) {
            const auto match = match_aspect(
                longitudes[first],
                longitudes[second], orbs);
            if (!match) {
                continue;
            }
            result.aspects.push_back(HouseCuspAspect{
                static_cast<AspectPatternHouseMember>(first),
                static_cast<AspectPatternHouseMember>(second),
                match->kind,
                match->exact_angle_deg,
                match->separation_deg,
                match->orb_deg,
            });
        }
    }
    return result;
}

std::expected<LunarPointAspectSet, std::string>
lunar_point_aspects(const EphemerisProvider& provider,
                    const Chart& chart, NodeModel node_model,
                    const AspectOrbs& orbs) {
    constexpr std::string_view kFeature =
        "lunar point aspects";
    if (const auto valid = validate_aspect_orbs(orbs);
        !valid) {
        return std::unexpected(
            std::string(kFeature) + ": " + valid.error());
    }
    const auto lunar = lunar_point_positions(
        provider, chart.request.jd_tdb, chart.houses,
        node_model);
    if (!lunar) {
        return std::unexpected(
            std::string(kFeature) + ": " + lunar.error());
    }
    constexpr std::size_t kLunarPointCount = 6;
    constexpr std::size_t kPointCount =
        kBodyCount + kLunarPointCount;
    std::array<double, kPointCount> longitudes{};
    for (std::size_t index = 0;
         index < kBodyCount; ++index) {
        const BodyPosition* position =
            find_chart_body(chart, kBodyOrder[index]);
        if (position == nullptr) {
            return std::unexpected(
                std::string(kFeature) +
                " requires all ten body positions");
        }
        if (!std::isfinite(
                position->ecliptic.longitude_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite body longitudes");
        }
        longitudes[index] =
            position->ecliptic.longitude_deg;
    }
    for (std::size_t index = 0;
         index < kLunarPointCount; ++index) {
        const double longitude =
            lunar->positions[index].longitude_deg;
        if (!std::isfinite(longitude)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite lunar point longitudes");
        }
        longitudes[kBodyCount + index] = longitude;
    }
    LunarPointAspectSet result;
    result.aspect_orbs = orbs;
    result.node_model = node_model;
    result.aspects.reserve(
        kPointCount * (kPointCount - 1) / 2);
    for (std::size_t first = 0;
         first < kPointCount; ++first) {
        for (std::size_t second = first + 1;
             second < kPointCount; ++second) {
            const auto match = match_aspect(
                longitudes[first],
                longitudes[second], orbs);
            if (!match) {
                continue;
            }
            result.aspects.push_back(LunarPointAspect{
                static_cast<AspectPatternMember>(first),
                static_cast<AspectPatternMember>(second),
                match->kind,
                match->exact_angle_deg,
                match->separation_deg,
                match->orb_deg,
            });
        }
    }
    return result;
}

std::expected<HermeticLotAspectSet, std::string>
hermetic_lot_aspects(const Chart& chart,
                     const AspectOrbs& orbs) {
    constexpr std::string_view kFeature =
        "hermetic lot aspects";
    if (const auto valid = validate_aspect_orbs(orbs);
        !valid) {
        return std::unexpected(
            std::string(kFeature) + ": " + valid.error());
    }
    const auto lots = hermetic_lots(chart);
    if (!lots) {
        return std::unexpected(
            std::string(kFeature) + ": " + lots.error());
    }
    constexpr std::size_t kLotCount = 7;
    constexpr std::size_t kPointCount =
        kBodyCount + kLotCount;
    std::array<double, kPointCount> longitudes{};
    for (std::size_t index = 0;
         index < kBodyCount; ++index) {
        const BodyPosition* position =
            find_chart_body(chart, kBodyOrder[index]);
        if (position == nullptr) {
            return std::unexpected(
                std::string(kFeature) +
                " requires all ten body positions");
        }
        if (!std::isfinite(
                position->ecliptic.longitude_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite body longitudes");
        }
        longitudes[index] =
            position->ecliptic.longitude_deg;
    }
    for (std::size_t index = 0;
         index < kLotCount; ++index) {
        const double longitude =
            lots->positions[index].longitude_deg;
        if (!std::isfinite(longitude)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite hermetic lot longitudes");
        }
        longitudes[kBodyCount + index] = longitude;
    }
    HermeticLotAspectSet result;
    result.aspect_orbs = orbs;
    result.day_chart = lots->day_chart;
    result.aspects.reserve(
        kPointCount * (kPointCount - 1) / 2);
    for (std::size_t first = 0;
         first < kPointCount; ++first) {
        for (std::size_t second = first + 1;
             second < kPointCount; ++second) {
            const auto match = match_aspect(
                longitudes[first],
                longitudes[second], orbs);
            if (!match) {
                continue;
            }
            result.aspects.push_back(HermeticLotAspect{
                static_cast<AspectPatternLotMember>(first),
                static_cast<AspectPatternLotMember>(second),
                match->kind,
                match->exact_angle_deg,
                match->separation_deg,
                match->orb_deg,
            });
        }
    }
    return result;
}

std::expected<AuxiliaryPointAspectSet, std::string>
auxiliary_point_aspects(const Chart& chart,
                        const AspectOrbs& orbs) {
    constexpr std::string_view kFeature =
        "auxiliary point aspects";
    if (const auto valid = validate_aspect_orbs(orbs);
        !valid) {
        return std::unexpected(
            std::string(kFeature) + ": " + valid.error());
    }
    const auto auxiliary = auxiliary_points(chart);
    if (!auxiliary) {
        return std::unexpected(
            std::string(kFeature) + ": " +
            auxiliary.error());
    }
    constexpr std::size_t kAuxiliaryPointCount = 4;
    constexpr std::size_t kPointCount =
        kBodyCount + kAuxiliaryPointCount;
    std::array<double, kPointCount> longitudes{};
    for (std::size_t index = 0;
         index < kBodyCount; ++index) {
        const BodyPosition* position =
            find_chart_body(chart, kBodyOrder[index]);
        if (position == nullptr) {
            return std::unexpected(
                std::string(kFeature) +
                " requires all ten body positions");
        }
        if (!std::isfinite(
                position->ecliptic.longitude_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite body longitudes");
        }
        longitudes[index] =
            position->ecliptic.longitude_deg;
    }
    for (std::size_t index = 0;
         index < kAuxiliaryPointCount; ++index) {
        const double longitude =
            auxiliary->positions[index].longitude_deg;
        if (!std::isfinite(longitude)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite auxiliary point longitudes");
        }
        longitudes[kBodyCount + index] = longitude;
    }
    AuxiliaryPointAspectSet result;
    result.aspect_orbs = orbs;
    result.local_sidereal_deg =
        auxiliary->local_sidereal_deg;
    result.true_obliquity_deg =
        auxiliary->true_obliquity_deg;
    result.latitude_deg = auxiliary->latitude_deg;
    result.aspects.reserve(
        kPointCount * (kPointCount - 1) / 2);
    for (std::size_t first = 0;
         first < kPointCount; ++first) {
        for (std::size_t second = first + 1;
             second < kPointCount; ++second) {
            const auto match = match_aspect(
                longitudes[first],
                longitudes[second], orbs);
            if (!match) {
                continue;
            }
            result.aspects.push_back(AuxiliaryPointAspect{
                static_cast<AspectPatternAuxiliaryPointMember>(
                    first),
                static_cast<AspectPatternAuxiliaryPointMember>(
                    second),
                match->kind,
                match->exact_angle_deg,
                match->separation_deg,
                match->orb_deg,
            });
        }
    }
    return result;
}

std::expected<MidpointToMidpointAspectSet, std::string>
midpoint_to_midpoint_aspects(
    const Chart& chart,
    const MidpointToMidpointAspectOptions& options) {
    if (!std::isfinite(options.orb_deg) ||
        options.orb_deg < 0.0) {
        return std::unexpected(
            "midpoint to midpoint aspect orb must be "
            "finite and non-negative");
    }
    const auto longitudes = collect_point_longitudes(
        chart, "midpoint to midpoint aspects");
    if (!longitudes) {
        return std::unexpected(longitudes.error());
    }

    struct MidpointInfo {
        std::size_t first = 0;
        std::size_t second = 0;
        double longitude = 0.0;
    };
    std::vector<MidpointInfo> midpoints;
    midpoints.reserve(
        kChartPointCount * (kChartPointCount - 1) / 2);
    for (std::size_t first = 0;
         first < kChartPointCount; ++first) {
        for (std::size_t second = first + 1;
             second < kChartPointCount; ++second) {
            midpoints.push_back(MidpointInfo{
                first,
                second,
                shorter_arc_midpoint_deg(
                    (*longitudes)[first],
                    (*longitudes)[second]),
            });
        }
    }

    AspectOrbs orbs;
    orbs.conjunction_deg = options.orb_deg;
    orbs.sextile_deg = options.orb_deg;
    orbs.square_deg = options.orb_deg;
    orbs.trine_deg = options.orb_deg;
    orbs.opposition_deg = options.orb_deg;

    MidpointToMidpointAspectSet result;
    result.allowed_orb_deg = options.orb_deg;
    result.exclude_shared_anchors =
        options.exclude_shared_anchors;
    result.include_opposite = options.include_opposite;
    for (std::size_t left = 0;
         left < midpoints.size(); ++left) {
        for (std::size_t right = left + 1;
             right < midpoints.size(); ++right) {
            const auto& a = midpoints[left];
            const auto& b = midpoints[right];
            if (options.exclude_shared_anchors &&
                (a.first == b.first ||
                 a.first == b.second ||
                 a.second == b.first ||
                 a.second == b.second)) {
                continue;
            }
            const auto match = match_aspect(
                a.longitude, b.longitude, orbs);
            if (match) {
                result.aspects.push_back(
                    MidpointToMidpointAspect{
                        static_cast<MidpointAnchor>(a.first),
                        static_cast<MidpointAnchor>(a.second),
                        static_cast<MidpointAnchor>(b.first),
                        static_cast<MidpointAnchor>(b.second),
                        match->kind,
                        a.longitude,
                        b.longitude,
                        match->exact_angle_deg,
                        match->separation_deg,
                        match->orb_deg,
                        MidpointPole::Direct,
                    });
            }
            if (options.include_opposite) {
                const double opposite_longitude =
                    normalize_degrees(b.longitude + 180.0);
                const auto opposite_match = match_aspect(
                    a.longitude, opposite_longitude, orbs);
                if (opposite_match) {
                    result.aspects.push_back(
                        MidpointToMidpointAspect{
                            static_cast<
                                MidpointAnchor>(a.first),
                            static_cast<
                                MidpointAnchor>(a.second),
                            static_cast<
                                MidpointAnchor>(b.first),
                            static_cast<
                                MidpointAnchor>(b.second),
                            opposite_match->kind,
                            a.longitude,
                            opposite_longitude,
                            opposite_match->exact_angle_deg,
                            opposite_match->separation_deg,
                            opposite_match->orb_deg,
                            MidpointPole::Opposite,
                        });
                }
            }
        }
    }
    return result;
}

std::expected<ExtendedMidpointToMidpointAspectSet, std::string>
midpoint_to_midpoint_aspects_extended(
    const Chart& chart,
    const MidpointToMidpointAspectOptions& options) {
    if (!std::isfinite(options.orb_deg) ||
        options.orb_deg < 0.0) {
        return std::unexpected(
            "extended midpoint to midpoint aspect orb "
            "must be finite and non-negative");
    }
    constexpr std::size_t kAnchorCount =
        kExtendedMidpointAnchorCount;
    std::array<double, kAnchorCount> longitudes{};
    for (std::size_t index = 0; index < kBodyCount;
         ++index) {
        const BodyPosition* position =
            find_chart_body(chart, kBodyOrder[index]);
        if (position == nullptr) {
            return std::unexpected(
                "extended midpoint to midpoint aspects "
                "require all ten body positions");
        }
        if (!std::isfinite(
                position->ecliptic.longitude_deg)) {
            return std::unexpected(
                "extended midpoint to midpoint aspects "
                "require finite body longitudes");
        }
        longitudes[index] =
            position->ecliptic.longitude_deg;
    }
    if (!std::isfinite(chart.angles.ascendant_deg) ||
        !std::isfinite(chart.angles.midheaven_deg)) {
        return std::unexpected(
            "extended midpoint to midpoint aspects require "
            "finite ascendant and midheaven");
    }
    longitudes[kBodyCount] =
        chart.angles.ascendant_deg;
    longitudes[kBodyCount + 1] =
        chart.angles.midheaven_deg;
    const auto lots = hermetic_lots(chart);
    if (!lots) {
        return std::unexpected(lots.error());
    }
    for (std::size_t index = 0; index < 7; ++index) {
        const double longitude =
            lots->positions[index].longitude_deg;
        if (!std::isfinite(longitude)) {
            return std::unexpected(
                "extended midpoint to midpoint aspects "
                "require finite hermetic lot longitudes");
        }
        longitudes[kBodyCount + 2 + index] =
            longitude;
    }

    struct MidpointInfo {
        std::size_t first = 0;
        std::size_t second = 0;
        double longitude = 0.0;
    };
    std::vector<MidpointInfo> midpoints;
    midpoints.reserve(
        kAnchorCount * (kAnchorCount - 1) / 2);
    for (std::size_t first = 0;
         first < kAnchorCount; ++first) {
        for (std::size_t second = first + 1;
             second < kAnchorCount; ++second) {
            midpoints.push_back(MidpointInfo{
                first,
                second,
                shorter_arc_midpoint_deg(
                    longitudes[first],
                    longitudes[second]),
            });
        }
    }

    AspectOrbs orbs;
    orbs.conjunction_deg = options.orb_deg;
    orbs.sextile_deg = options.orb_deg;
    orbs.square_deg = options.orb_deg;
    orbs.trine_deg = options.orb_deg;
    orbs.opposition_deg = options.orb_deg;

    ExtendedMidpointToMidpointAspectSet result;
    result.allowed_orb_deg = options.orb_deg;
    result.exclude_shared_anchors =
        options.exclude_shared_anchors;
    result.include_opposite = options.include_opposite;
    for (std::size_t left = 0;
         left < midpoints.size(); ++left) {
        for (std::size_t right = left + 1;
             right < midpoints.size(); ++right) {
            const auto& a = midpoints[left];
            const auto& b = midpoints[right];
            if (options.exclude_shared_anchors &&
                (a.first == b.first ||
                 a.first == b.second ||
                 a.second == b.first ||
                 a.second == b.second)) {
                continue;
            }
            const auto match = match_aspect(
                a.longitude, b.longitude, orbs);
            if (match) {
                result.aspects.push_back(
                    ExtendedMidpointToMidpointAspect{
                        static_cast<
                            ExtendedMidpointAnchor>(a.first),
                        static_cast<
                            ExtendedMidpointAnchor>(a.second),
                        static_cast<
                            ExtendedMidpointAnchor>(b.first),
                        static_cast<
                            ExtendedMidpointAnchor>(b.second),
                        match->kind,
                        a.longitude,
                        b.longitude,
                        match->exact_angle_deg,
                        match->separation_deg,
                        match->orb_deg,
                        MidpointPole::Direct,
                    });
            }
            if (options.include_opposite) {
                const double opposite_longitude =
                    normalize_degrees(b.longitude + 180.0);
                const auto opposite_match = match_aspect(
                    a.longitude, opposite_longitude, orbs);
                if (opposite_match) {
                    result.aspects.push_back(
                        ExtendedMidpointToMidpointAspect{
                            static_cast<
                                ExtendedMidpointAnchor>(
                                a.first),
                            static_cast<
                                ExtendedMidpointAnchor>(
                                a.second),
                            static_cast<
                                ExtendedMidpointAnchor>(
                                b.first),
                            static_cast<
                                ExtendedMidpointAnchor>(
                                b.second),
                            opposite_match->kind,
                            a.longitude,
                            opposite_longitude,
                            opposite_match->exact_angle_deg,
                            opposite_match->separation_deg,
                            opposite_match->orb_deg,
                            MidpointPole::Opposite,
                        });
                }
            }
        }
    }
    return result;
}

std::expected<SpecialDegreeInfo, std::string>
special_degree_at(double longitude_deg) {
    if (!std::isfinite(longitude_deg)) {
        return std::unexpected(
            "special degree longitude must be finite");
    }
    const double normalized = normalize_degrees(longitude_deg);
    const auto zodiac = zodiac_position(normalized);
    if (!zodiac) {
        return std::unexpected(
            "special degree: " + zodiac.error());
    }
    const std::uint8_t degree_index =
        static_cast<std::uint8_t>(
            std::floor(zodiac->degree_in_sign));
    if (degree_index >= 30) {
        return std::unexpected(
            "special degree: invalid degree index");
    }
    const auto sign_index =
        static_cast<std::size_t>(zodiac->sign);
    const auto& row = kSpecialDegreeTable[sign_index];
    const std::uint32_t bit = 1u << degree_index;
    return SpecialDegreeInfo{
        normalized,
        *zodiac,
        degree_index,
        (row.deep & bit) != 0u,
        (row.lame & bit) != 0u,
        (row.increasing_fortune & bit) != 0u,
    };
}

std::expected<SpecialDegreeSet, std::string>
special_degree_positions(const Chart& chart) {
    constexpr std::string_view kFeature =
        "special degree positions";
    const auto longitudes =
        collect_point_longitudes(chart, kFeature);
    if (!longitudes) {
        return std::unexpected(longitudes.error());
    }
    SpecialDegreeSet result;
    for (std::size_t index = 0;
         index < kChartPointCount; ++index) {
        const auto info =
            special_degree_at((*longitudes)[index]);
        if (!info) {
            return std::unexpected(
                std::string(kFeature) + ": " +
                info.error());
        }
        result.positions[index] = SpecialDegreePosition{
            static_cast<ChartPoint>(index), *info};
    }
    return result;
}

std::expected<double, std::string>
antiscion_longitude_deg(double longitude_deg) {
    if (!std::isfinite(longitude_deg)) {
        return std::unexpected(
            "antiscion longitude must be finite");
    }
    return normalize_degrees(180.0 - longitude_deg);
}

std::expected<double, std::string>
contra_antiscion_longitude_deg(double longitude_deg) {
    if (!std::isfinite(longitude_deg)) {
        return std::unexpected(
            "contra-antiscion longitude must be finite");
    }
    return normalize_degrees(360.0 - longitude_deg);
}

std::expected<AntiscionSet, std::string>
antiscion_positions(const Chart& chart) {
    constexpr std::string_view kFeature =
        "antiscion positions";
    const auto longitudes =
        collect_point_longitudes(chart, kFeature);
    if (!longitudes) {
        return std::unexpected(longitudes.error());
    }
    for (const double cusp :
         chart.houses.cusp_longitudes_deg) {
        if (!std::isfinite(cusp)) {
            return std::unexpected(
                "antiscion positions require finite house cusps");
        }
    }

    AntiscionSet result;
    for (std::size_t index = 0;
         index < kChartPointCount; ++index) {
        const ChartPoint point =
            static_cast<ChartPoint>(index);
        const double source =
            normalize_degrees((*longitudes)[index]);
        const auto zodiac = zodiac_position(source);
        if (!zodiac) {
            return std::unexpected(
                "antiscion positions zodiac: " +
                zodiac.error());
        }
        const auto antiscion =
            antiscion_longitude_deg(source);
        const auto contra =
            contra_antiscion_longitude_deg(source);
        if (!antiscion || !contra) {
            return std::unexpected(
                "antiscion positions reflection failed");
        }
        const auto antiscion_zodiac =
            zodiac_position(*antiscion);
        const auto contra_zodiac =
            zodiac_position(*contra);
        if (!antiscion_zodiac || !contra_zodiac) {
            return std::unexpected(
                "antiscion positions reflected zodiac "
                "failed");
        }
        const auto antiscion_house = house_of_longitude(
            chart.houses, *antiscion);
        if (!antiscion_house) {
            return std::unexpected(
                std::string(chart_point_name(point)) +
                " antiscion house: " +
                antiscion_house.error());
        }
        const auto contra_house = house_of_longitude(
            chart.houses, *contra);
        if (!contra_house) {
            return std::unexpected(
                std::string(chart_point_name(point)) +
                " contra-antiscion house: " +
                contra_house.error());
        }
        result.positions[index] = AntiscionPosition{
            point,
            source,
            *zodiac,
            *antiscion,
            *contra,
            *antiscion_zodiac,
            *contra_zodiac,
            *antiscion_house,
            *contra_house,
        };
    }
    return result;
}

std::expected<AntiscionContactSet, std::string>
antiscion_contacts(const Chart& chart,
                   const AntiscionContactOptions& options) {
    if (!std::isfinite(options.orb_deg) ||
        options.orb_deg < 0.0) {
        return std::unexpected(
            "antiscion contact orb must be finite and "
            "non-negative");
    }
    const auto longitudes = collect_point_longitudes(
        chart, "antiscion contacts");
    if (!longitudes) {
        return std::unexpected(longitudes.error());
    }

    AntiscionContactSet result;
    result.allowed_orb_deg = options.orb_deg;
    constexpr std::array<AntiscionKind, 2> kKinds = {
        AntiscionKind::Antiscion,
        AntiscionKind::ContraAntiscion,
    };
    for (std::size_t first = 0;
         first < kChartPointCount; ++first) {
        for (std::size_t second = first + 1;
             second < kChartPointCount; ++second) {
            const double first_longitude =
                normalize_degrees((*longitudes)[first]);
            const double second_longitude =
                normalize_degrees((*longitudes)[second]);
            for (const auto kind : kKinds) {
                const double reflected =
                    reflected_longitude_deg(
                        first_longitude, kind);
                const double distance = std::abs(
                    std::remainder(
                        second_longitude - reflected,
                        360.0));
                if (distance <= options.orb_deg) {
                    result.contacts.push_back(
                        AntiscionContact{
                            static_cast<ChartPoint>(first),
                            static_cast<ChartPoint>(second),
                            kind,
                            reflected,
                            distance,
                        });
                }
            }
        }
    }
    return result;
}

std::expected<HouseCuspAntiscionSet, std::string>
house_cusp_antiscia(const Chart& chart) {
    constexpr std::string_view kFeature =
        "house cusp antiscia";
    for (const double cusp :
         chart.houses.cusp_longitudes_deg) {
        if (!std::isfinite(cusp)) {
            return std::unexpected(
                std::string(kFeature) +
                " require finite house cusps");
        }
    }
    HouseCuspAntiscionSet result;
    for (std::size_t index = 0;
         index < kHouseCount; ++index) {
        const double source = normalize_degrees(
            chart.houses.cusp_longitudes_deg[index]);
        const auto zodiac = zodiac_position(source);
        if (!zodiac) {
            return std::unexpected(
                std::string(kFeature) +
                " zodiac: " + zodiac.error());
        }
        const auto antiscion =
            antiscion_longitude_deg(source);
        const auto contra =
            contra_antiscion_longitude_deg(source);
        if (!antiscion || !contra) {
            return std::unexpected(
                std::string(kFeature) +
                " reflection failed");
        }
        const auto antiscion_zodiac =
            zodiac_position(*antiscion);
        const auto contra_zodiac =
            zodiac_position(*contra);
        if (!antiscion_zodiac || !contra_zodiac) {
            return std::unexpected(
                std::string(kFeature) +
                " reflected zodiac failed");
        }
        const auto antiscion_house =
            house_of_longitude(chart.houses, *antiscion);
        if (!antiscion_house) {
            return std::unexpected(
                "house " +
                std::to_string(index + 1) +
                " antiscion house: " +
                antiscion_house.error());
        }
        const auto contra_house =
            house_of_longitude(chart.houses, *contra);
        if (!contra_house) {
            return std::unexpected(
                "house " +
                std::to_string(index + 1) +
                " contra-antiscion house: " +
                contra_house.error());
        }
        result.positions[index] = HouseCuspAntiscion{
            static_cast<std::uint8_t>(index + 1),
            source,
            *zodiac,
            *antiscion,
            *contra,
            *antiscion_zodiac,
            *contra_zodiac,
            *antiscion_house,
            *contra_house,
        };
    }
    return result;
}

std::expected<AntiscionAspectSet, std::string>
antiscion_aspects(const Chart& chart,
                  const AntiscionAspectOptions& options) {
    if (const auto valid =
            validate_aspect_orbs(options.aspect_orbs);
        !valid) {
        return std::unexpected(
            "antiscion aspects: " + valid.error());
    }
    const auto longitudes = collect_point_longitudes(
        chart, "antiscion aspects");
    if (!longitudes) {
        return std::unexpected(longitudes.error());
    }
    AntiscionAspectSet result;
    result.aspect_orbs = options.aspect_orbs;
    constexpr std::array<AntiscionKind, 2> kKinds = {
        AntiscionKind::Antiscion,
        AntiscionKind::ContraAntiscion,
    };
    for (std::size_t first = 0;
         first < kChartPointCount; ++first) {
        const double first_longitude =
            normalize_degrees((*longitudes)[first]);
        for (std::size_t second = 0;
             second < kChartPointCount; ++second) {
            if (second == first) {
                continue;
            }
            const double second_longitude =
                normalize_degrees((*longitudes)[second]);
            for (const auto kind : kKinds) {
                const double reflected =
                    reflected_longitude_deg(
                        first_longitude, kind);
                const auto match = match_aspect(
                    reflected, second_longitude,
                    options.aspect_orbs);
                if (!match) {
                    continue;
                }
                result.aspects.push_back(
                    AntiscionAspect{
                        static_cast<ChartPoint>(first),
                        static_cast<ChartPoint>(second),
                        kind,
                        match->kind,
                        reflected,
                        match->exact_angle_deg,
                        match->separation_deg,
                        match->orb_deg,
                    });
            }
        }
    }
    return result;
}

std::expected<HouseCuspAntiscionAspectSet, std::string>
house_cusp_antiscion_aspects(
    const Chart& chart,
    const HouseCuspAntiscionAspectOptions& options) {
    if (const auto valid =
            validate_aspect_orbs(options.aspect_orbs);
        !valid) {
        return std::unexpected(
            "house cusp antiscion aspects: " +
            valid.error());
    }
    const auto longitudes = collect_point_longitudes(
        chart, "house cusp antiscion aspects");
    if (!longitudes) {
        return std::unexpected(longitudes.error());
    }
    for (const double cusp :
         chart.houses.cusp_longitudes_deg) {
        if (!std::isfinite(cusp)) {
            return std::unexpected(
                "house cusp antiscion aspects require "
                "finite house cusps");
        }
    }
    HouseCuspAntiscionAspectSet result;
    result.aspect_orbs = options.aspect_orbs;
    constexpr std::array<AntiscionKind, 2> kKinds = {
        AntiscionKind::Antiscion,
        AntiscionKind::ContraAntiscion,
    };
    for (std::size_t house = 0;
         house < kHouseCount; ++house) {
        const double cusp = normalize_degrees(
            chart.houses.cusp_longitudes_deg[house]);
        for (std::size_t point = 0;
             point < kChartPointCount; ++point) {
            const double point_longitude =
                normalize_degrees((*longitudes)[point]);
            for (const auto kind : kKinds) {
                const double reflected =
                    reflected_longitude_deg(
                        cusp, kind);
                const auto match = match_aspect(
                    reflected, point_longitude,
                    options.aspect_orbs);
                if (!match) {
                    continue;
                }
                result.aspects.push_back(
                    HouseCuspAntiscionAspect{
                        static_cast<std::uint8_t>(
                            house + 1),
                        static_cast<ChartPoint>(point),
                        kind,
                        match->kind,
                        reflected,
                        match->exact_angle_deg,
                        match->separation_deg,
                        match->orb_deg,
                    });
            }
        }
    }
    return result;
}

std::expected<double, std::string>
declination_deg(double longitude_deg, double latitude_deg,
                double true_obliquity_deg) {
    if (!std::isfinite(longitude_deg) ||
        !std::isfinite(latitude_deg)) {
        return std::unexpected(
            "declination requires finite longitude and "
            "latitude");
    }
    if (latitude_deg < -90.0 || latitude_deg > 90.0) {
        return std::unexpected(
            "declination ecliptic latitude must be in "
            "[-90, 90] degrees");
    }
    if (!valid_obliquity(true_obliquity_deg)) {
        return std::unexpected(
            "declination requires true obliquity finite "
            "in (0, 90) degrees");
    }
    const double longitude =
        normalize_degrees(longitude_deg) * kPi / 180.0;
    const double latitude = latitude_deg * kPi / 180.0;
    const double obliquity =
        true_obliquity_deg * kPi / 180.0;
    const double sine =
        std::sin(latitude) * std::cos(obliquity) +
        std::cos(latitude) * std::sin(obliquity) *
            std::sin(longitude);
    return std::asin(std::clamp(sine, -1.0, 1.0)) *
           180.0 / kPi;
}

std::expected<DeclinationSet, std::string>
declination_positions(const Chart& chart) {
    const auto coordinates = collect_point_coordinates(
        chart, "declination positions");
    if (!coordinates) {
        return std::unexpected(coordinates.error());
    }
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    if (!valid_obliquity(obliquity)) {
        return std::unexpected(
            "declination positions require true obliquity "
            "finite in (0, 90) degrees");
    }

    DeclinationSet result;
    for (std::size_t index = 0;
         index < kChartPointCount; ++index) {
        const ChartPoint point =
            static_cast<ChartPoint>(index);
        const double longitude =
            normalize_degrees(
                coordinates->longitudes[index]);
        const double latitude =
            coordinates->latitudes[index];
        const auto declination = declination_deg(
            longitude, latitude, obliquity);
        if (!declination) {
            return std::unexpected(
                std::string(chart_point_name(point)) +
                " declination: " +
                declination.error());
        }
        result.positions[index] = DeclinationPosition{
            point,
            longitude,
            latitude,
            *declination,
        };
    }
    return result;
}

std::expected<DeclinationAspectSet, std::string>
declination_aspects(
    const Chart& chart,
    const DeclinationAspectOptions& options) {
    if (!std::isfinite(options.orb_deg) ||
        options.orb_deg < 0.0) {
        return std::unexpected(
            "declination aspect orb must be finite and "
            "non-negative");
    }
    const auto positions =
        declination_positions(chart);
    if (!positions) {
        return std::unexpected(positions.error());
    }

    DeclinationAspectSet result;
    result.allowed_orb_deg = options.orb_deg;
    for (std::size_t first = 0;
         first < kChartPointCount; ++first) {
        for (std::size_t second = first + 1;
             second < kChartPointCount; ++second) {
            const auto& first_position =
                positions->positions[first];
            const auto& second_position =
                positions->positions[second];
            const double first_declination =
                first_position.declination_deg;
            const double second_declination =
                second_position.declination_deg;
            const bool same_hemisphere =
                first_declination * second_declination >=
                0.0;
            const DeclinationAspectKind kind =
                same_hemisphere
                    ? DeclinationAspectKind::Parallel
                    : DeclinationAspectKind::Contraparallel;
            const double deviation =
                same_hemisphere
                    ? std::abs(first_declination -
                               second_declination)
                    : std::abs(first_declination +
                               second_declination);
            if (deviation <= options.orb_deg) {
                result.aspects.push_back(
                    DeclinationAspect{
                        first_position.point,
                        second_position.point,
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

std::expected<HouseCuspDeclinationSet, std::string>
house_cusp_declinations(const Chart& chart) {
    for (const double cusp :
         chart.houses.cusp_longitudes_deg) {
        if (!std::isfinite(cusp)) {
            return std::unexpected(
                "house cusp declinations require finite "
                "house cusps");
        }
    }
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    if (!valid_obliquity(obliquity)) {
        return std::unexpected(
            "house cusp declinations require true "
            "obliquity finite in (0, 90) degrees");
    }
    HouseCuspDeclinationSet result;
    for (std::size_t index = 0;
         index < kHouseCount; ++index) {
        const double longitude = normalize_degrees(
            chart.houses.cusp_longitudes_deg[index]);
        const auto declination =
            declination_deg(longitude, 0.0, obliquity);
        if (!declination) {
            return std::unexpected(
                "house " + std::to_string(index + 1) +
                " cusp declination: " + declination.error());
        }
        result.positions[index] =
            HouseCuspDeclination{
                static_cast<std::uint8_t>(index + 1),
                longitude,
                *declination,
            };
    }
    return result;
}

std::expected<HouseCuspDeclinationAspectSet, std::string>
house_cusp_declination_aspects(
    const Chart& chart,
    const HouseCuspDeclinationAspectOptions& options) {
    if (!std::isfinite(options.orb_deg) ||
        options.orb_deg < 0.0) {
        return std::unexpected(
            "house cusp declination aspect orb must be "
            "finite and non-negative");
    }
    const auto cusps = house_cusp_declinations(chart);
    if (!cusps) {
        return std::unexpected(cusps.error());
    }
    const auto points = declination_positions(chart);
    if (!points) {
        return std::unexpected(points.error());
    }
    HouseCuspDeclinationAspectSet result;
    result.allowed_orb_deg = options.orb_deg;
    for (std::size_t house = 0;
         house < kHouseCount; ++house) {
        const auto& cusp = cusps->positions[house];
        for (const auto& point :
             points->positions) {
            const double cusp_declination =
                cusp.declination_deg;
            const double point_declination =
                point.declination_deg;
            const bool same_hemisphere =
                cusp_declination * point_declination >=
                0.0;
            const DeclinationAspectKind kind =
                same_hemisphere
                    ? DeclinationAspectKind::Parallel
                    : DeclinationAspectKind::Contraparallel;
            const double deviation =
                same_hemisphere
                    ? std::abs(cusp_declination -
                               point_declination)
                    : std::abs(cusp_declination +
                               point_declination);
            if (deviation <= options.orb_deg) {
                result.aspects.push_back(
                    HouseCuspDeclinationAspect{
                        cusp.house,
                        point.point,
                        kind,
                        cusp_declination,
                        point_declination,
                        deviation,
                    });
            }
        }
    }
    return result;
}

std::expected<MidpointAspectSet, std::string>
midpoint_aspects(const Chart& chart,
                 const MidpointAspectOptions& options) {
    if (!std::isfinite(options.orb_deg) ||
        options.orb_deg < 0.0) {
        return std::unexpected(
            "midpoint aspect orb must be finite and "
            "non-negative");
    }
    const auto longitudes = collect_point_longitudes(
        chart, "midpoint aspects");
    if (!longitudes) {
        return std::unexpected(longitudes.error());
    }

    AspectOrbs orbs;
    orbs.conjunction_deg = options.orb_deg;
    orbs.sextile_deg = options.orb_deg;
    orbs.square_deg = options.orb_deg;
    orbs.trine_deg = options.orb_deg;
    orbs.opposition_deg = options.orb_deg;

    MidpointAspectSet result;
    result.allowed_orb_deg = options.orb_deg;
    result.include_opposite = options.include_opposite;
    for (std::size_t first = 0;
         first < kChartPointCount; ++first) {
        for (std::size_t second = first + 1;
             second < kChartPointCount; ++second) {
            const double midpoint =
                shorter_arc_midpoint_deg(
                    (*longitudes)[first],
                    (*longitudes)[second]);
            for (std::size_t trigger = 0;
                 trigger < kChartPointCount; ++trigger) {
                if (trigger == first ||
                    trigger == second) {
                    continue;
                }
                const auto append_aspect =
                    [&](double pole_longitude,
                        MidpointPole pole) {
                    const auto match = match_aspect(
                        (*longitudes)[trigger],
                        pole_longitude, orbs);
                    if (!match) {
                        return;
                    }
                    result.aspects.push_back(MidpointAspect{
                        static_cast<MidpointAnchor>(first),
                        static_cast<MidpointAnchor>(second),
                        static_cast<MidpointAnchor>(trigger),
                        match->kind,
                        pole_longitude,
                        match->exact_angle_deg,
                        match->separation_deg,
                        match->orb_deg,
                        pole,
                    });
                };
                append_aspect(midpoint, MidpointPole::Direct);
                if (options.include_opposite) {
                    append_aspect(
                        normalize_degrees(midpoint + 180.0),
                        MidpointPole::Opposite);
                }
            }
        }
    }
    return result;
}

namespace {

struct Dial90HardMatch {
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

[[nodiscard]] double
dial90_position_deg(double longitude_deg) noexcept {
    double position =
        std::fmod(normalize_degrees(longitude_deg), 90.0);
    if (position < 0.0) {
        position += 90.0;
    }
    constexpr double kBoundaryEpsilonDeg = 1e-9;
    if (position >= 90.0 - kBoundaryEpsilonDeg) {
        position = 0.0;
    }
    return position;
}

[[nodiscard]] std::optional<Dial90HardMatch>
dial90_hard_match(double first_longitude_deg,
                  double second_longitude_deg,
                  double orb_deg) noexcept {
    const double separation = std::abs(
        std::remainder(
            first_longitude_deg - second_longitude_deg, 360.0));
    Dial90HardMatch best;
    bool found = false;
    const auto consider = [&](AspectKind kind, double exact) {
        const double error = std::abs(separation - exact);
        if (error <= orb_deg &&
            (!found || error < best.orb_deg)) {
            best = Dial90HardMatch{
                kind, exact, separation, error};
            found = true;
        }
    };
    consider(AspectKind::Conjunction, 0.0);
    consider(AspectKind::Square, 90.0);
    consider(AspectKind::Opposition, 180.0);
    if (!found) {
        return std::nullopt;
    }
    return best;
}

struct MidpointDialMatch {
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

[[nodiscard]] double folded_dial_position_deg(
    double longitude_deg, double modulus_deg) noexcept {
    double position = std::fmod(
        normalize_degrees(longitude_deg), modulus_deg);
    if (position < 0.0) {
        position += modulus_deg;
    }
    constexpr double kBoundaryEpsilonDeg = 1e-9;
    if (position >= modulus_deg - kBoundaryEpsilonDeg) {
        position = 0.0;
    }
    return position;
}

[[nodiscard]] std::optional<MidpointDialMatch>
folded_dial_match(double first_longitude_deg,
                  double second_longitude_deg,
                  double modulus_deg, double orb_deg) noexcept {
    const double separation = std::abs(std::remainder(
        first_longitude_deg - second_longitude_deg, 360.0));
    const double quotient = separation / modulus_deg;
    double index = std::floor(quotient);
    if (quotient - index > 0.5) {
        ++index;
    }
    const double exact = index * modulus_deg;
    const double error = std::abs(separation - exact);
    if (!(error <= orb_deg)) {
        return std::nullopt;
    }
    return MidpointDialMatch{exact, separation, error};
}

}  // namespace

std::expected<Dial90Set, std::string>
dial90(const Chart& chart, const Dial90Options& options) {
    if (!std::isfinite(options.orb_deg) ||
        options.orb_deg < 0.0) {
        return std::unexpected(
            "dial 90 orb must be finite and non-negative");
    }
    const auto longitudes =
        collect_point_longitudes(chart, "dial 90");
    if (!longitudes) {
        return std::unexpected(longitudes.error());
    }

    Dial90Set result;
    result.allowed_orb_deg = options.orb_deg;
    for (std::size_t index = 0;
         index < kChartPointCount; ++index) {
        const double longitude =
            normalize_degrees((*longitudes)[index]);
        result.points[index] = Dial90Position{
            static_cast<ChartPoint>(index),
            longitude,
            dial90_position_deg(longitude),
        };
    }
    for (std::size_t first = 0;
         first < kChartPointCount; ++first) {
        for (std::size_t second = first + 1;
             second < kChartPointCount; ++second) {
            const auto match = dial90_hard_match(
                (*longitudes)[first],
                (*longitudes)[second],
                options.orb_deg);
            if (!match) {
                continue;
            }
            result.contacts.push_back(Dial90Contact{
                static_cast<ChartPoint>(first),
                static_cast<ChartPoint>(second),
                match->kind,
                match->exact_angle_deg,
                match->separation_deg,
                match->orb_deg,
            });
        }
    }
    for (std::size_t focus = 0;
         focus < kChartPointCount; ++focus) {
        auto& entry = result.midpoint_tree[focus];
        entry.focus = static_cast<ChartPoint>(focus);
        for (std::size_t first = 0;
             first < kChartPointCount; ++first) {
            if (first == focus) {
                continue;
            }
            for (std::size_t second = first + 1;
                 second < kChartPointCount; ++second) {
                if (second == focus) {
                    continue;
                }
                const double midpoint =
                    shorter_arc_midpoint_deg(
                        (*longitudes)[first],
                        (*longitudes)[second]);
                const auto match = dial90_hard_match(
                    (*longitudes)[focus],
                    midpoint,
                    options.orb_deg);
                if (!match) {
                    continue;
                }
                entry.pictures.push_back(
                    Dial90MidpointPicture{
                        static_cast<ChartPoint>(focus),
                        static_cast<ChartPoint>(first),
                        static_cast<ChartPoint>(second),
                        match->kind,
                        match->exact_angle_deg,
                        midpoint,
                        dial90_position_deg(midpoint),
                        match->separation_deg,
                        match->orb_deg,
                    });
            }
        }
    }
    return result;
}

std::expected<ExtendedDial90Set, std::string>
dial90_extended(const Chart& chart,
                const Dial90Options& options) {
    if (!std::isfinite(options.orb_deg) ||
        options.orb_deg < 0.0) {
        return std::unexpected(
            "extended dial 90 orb must be finite and "
            "non-negative");
    }
    constexpr std::size_t kAnchorCount =
        kExtendedMidpointAnchorCount;
    std::array<double, kAnchorCount> longitudes{};
    for (std::size_t index = 0; index < kBodyCount;
         ++index) {
        const BodyPosition* position =
            find_chart_body(chart, kBodyOrder[index]);
        if (position == nullptr) {
            return std::unexpected(
                "extended dial 90 require all ten body "
                "positions");
        }
        if (!std::isfinite(
                position->ecliptic.longitude_deg)) {
            return std::unexpected(
                "extended dial 90 require finite body "
                "longitudes");
        }
        longitudes[index] =
            position->ecliptic.longitude_deg;
    }
    if (!std::isfinite(chart.angles.ascendant_deg) ||
        !std::isfinite(chart.angles.midheaven_deg)) {
        return std::unexpected(
            "extended dial 90 require finite ascendant and "
            "midheaven");
    }
    longitudes[kBodyCount] =
        chart.angles.ascendant_deg;
    longitudes[kBodyCount + 1] =
        chart.angles.midheaven_deg;
    const auto lots = hermetic_lots(chart);
    if (!lots) {
        return std::unexpected(lots.error());
    }
    for (std::size_t index = 0; index < 7; ++index) {
        const double longitude =
            lots->positions[index].longitude_deg;
        if (!std::isfinite(longitude)) {
            return std::unexpected(
                "extended dial 90 require finite hermetic "
                "lot longitudes");
        }
        longitudes[kBodyCount + 2 + index] =
            longitude;
    }

    ExtendedDial90Set result;
    result.allowed_orb_deg = options.orb_deg;
    for (std::size_t index = 0;
         index < kAnchorCount; ++index) {
        const double longitude =
            normalize_degrees(longitudes[index]);
        result.points[index] = ExtendedDial90Position{
            static_cast<ExtendedMidpointAnchor>(index),
            longitude,
            dial90_position_deg(longitude),
        };
    }
    for (std::size_t first = 0;
         first < kAnchorCount; ++first) {
        for (std::size_t second = first + 1;
             second < kAnchorCount; ++second) {
            const auto match = dial90_hard_match(
                longitudes[first], longitudes[second],
                options.orb_deg);
            if (!match) {
                continue;
            }
            result.contacts.push_back(
                ExtendedDial90Contact{
                    static_cast<ExtendedMidpointAnchor>(
                        first),
                    static_cast<ExtendedMidpointAnchor>(
                        second),
                    match->kind,
                    match->exact_angle_deg,
                    match->separation_deg,
                    match->orb_deg,
                });
        }
    }
    for (std::size_t focus = 0;
         focus < kAnchorCount; ++focus) {
        auto& entry = result.midpoint_tree[focus];
        entry.focus =
            static_cast<ExtendedMidpointAnchor>(focus);
        for (std::size_t first = 0;
             first < kAnchorCount; ++first) {
            if (first == focus) {
                continue;
            }
            for (std::size_t second = first + 1;
                 second < kAnchorCount; ++second) {
                if (second == focus) {
                    continue;
                }
                const double midpoint =
                    shorter_arc_midpoint_deg(
                        longitudes[first],
                        longitudes[second]);
                const auto match = dial90_hard_match(
                    longitudes[focus], midpoint,
                    options.orb_deg);
                if (!match) {
                    continue;
                }
                entry.pictures.push_back(
                    ExtendedDial90MidpointPicture{
                        static_cast<
                            ExtendedMidpointAnchor>(
                            focus),
                        static_cast<
                            ExtendedMidpointAnchor>(
                            first),
                        static_cast<
                            ExtendedMidpointAnchor>(
                            second),
                        match->kind,
                        match->exact_angle_deg,
                        midpoint,
                        dial90_position_deg(midpoint),
                        match->separation_deg,
                        match->orb_deg,
                    });
            }
        }
    }
    return result;
}

std::expected<MidpointDialSet, std::string>
midpoint_dial(const Chart& chart, MidpointDialKind dial,
              const MidpointDialOptions& options) {
    if (dial != MidpointDialKind::FortyFive &&
        dial != MidpointDialKind::TwentyTwoPointFive) {
        return std::unexpected(
            "midpoint dial kind is invalid");
    }
    if (!std::isfinite(options.orb_deg) ||
        options.orb_deg < 0.0) {
        return std::unexpected(
            "midpoint dial orb must be finite and "
            "non-negative");
    }
    const double modulus =
        dial == MidpointDialKind::FortyFive
            ? 45.0
            : 22.5;
    const auto longitudes =
        collect_point_longitudes(chart, "midpoint dial");
    if (!longitudes) {
        return std::unexpected(longitudes.error());
    }

    MidpointDialSet result;
    result.dial = dial;
    result.modulus_deg = modulus;
    result.allowed_orb_deg = options.orb_deg;
    for (std::size_t index = 0;
         index < kChartPointCount; ++index) {
        const double longitude =
            normalize_degrees((*longitudes)[index]);
        result.points[index] = MidpointDialPosition{
            static_cast<ChartPoint>(index),
            longitude,
            folded_dial_position_deg(
                longitude, modulus),
        };
    }
    for (std::size_t first = 0;
         first < kChartPointCount; ++first) {
        for (std::size_t second = first + 1;
             second < kChartPointCount; ++second) {
            const auto match = folded_dial_match(
                (*longitudes)[first],
                (*longitudes)[second], modulus,
                options.orb_deg);
            if (!match) {
                continue;
            }
            result.contacts.push_back(
                MidpointDialContact{
                    static_cast<ChartPoint>(first),
                    static_cast<ChartPoint>(second),
                    match->exact_angle_deg,
                    match->separation_deg,
                    match->orb_deg,
                });
        }
    }
    for (std::size_t focus = 0;
         focus < kChartPointCount; ++focus) {
        auto& entry = result.midpoint_tree[focus];
        entry.focus = static_cast<ChartPoint>(focus);
        for (std::size_t first = 0;
             first < kChartPointCount; ++first) {
            if (first == focus) {
                continue;
            }
            for (std::size_t second = first + 1;
                 second < kChartPointCount; ++second) {
                if (second == focus) {
                    continue;
                }
                const double midpoint =
                    shorter_arc_midpoint_deg(
                        (*longitudes)[first],
                        (*longitudes)[second]);
                const auto match = folded_dial_match(
                    (*longitudes)[focus], midpoint,
                    modulus, options.orb_deg);
                if (!match) {
                    continue;
                }
                entry.pictures.push_back(
                    MidpointDialPicture{
                        static_cast<ChartPoint>(focus),
                        static_cast<ChartPoint>(first),
                        static_cast<ChartPoint>(second),
                        match->exact_angle_deg,
                        midpoint,
                        folded_dial_position_deg(
                            midpoint, modulus),
                        match->separation_deg,
                        match->orb_deg,
                    });
            }
        }
    }
    return result;
}

std::expected<ExtendedMidpointDialSet, std::string>
midpoint_dial_extended(
    const Chart& chart, MidpointDialKind dial,
    const MidpointDialOptions& options) {
    if (dial != MidpointDialKind::FortyFive &&
        dial != MidpointDialKind::TwentyTwoPointFive) {
        return std::unexpected(
            "extended midpoint dial kind is invalid");
    }
    if (!std::isfinite(options.orb_deg) ||
        options.orb_deg < 0.0) {
        return std::unexpected(
            "extended midpoint dial orb must be finite and "
            "non-negative");
    }
    const double modulus =
        dial == MidpointDialKind::FortyFive
            ? 45.0
            : 22.5;
    constexpr std::size_t kAnchorCount =
        kExtendedMidpointAnchorCount;
    std::array<double, kAnchorCount> longitudes{};
    for (std::size_t index = 0; index < kBodyCount;
         ++index) {
        const BodyPosition* position =
            find_chart_body(chart, kBodyOrder[index]);
        if (position == nullptr) {
            return std::unexpected(
                "extended midpoint dial require all ten "
                "body positions");
        }
        if (!std::isfinite(
                position->ecliptic.longitude_deg)) {
            return std::unexpected(
                "extended midpoint dial require finite body "
                "longitudes");
        }
        longitudes[index] =
            position->ecliptic.longitude_deg;
    }
    if (!std::isfinite(chart.angles.ascendant_deg) ||
        !std::isfinite(chart.angles.midheaven_deg)) {
        return std::unexpected(
            "extended midpoint dial require finite ascendant "
            "and midheaven");
    }
    longitudes[kBodyCount] =
        chart.angles.ascendant_deg;
    longitudes[kBodyCount + 1] =
        chart.angles.midheaven_deg;
    const auto lots = hermetic_lots(chart);
    if (!lots) {
        return std::unexpected(lots.error());
    }
    for (std::size_t index = 0; index < 7; ++index) {
        const double longitude =
            lots->positions[index].longitude_deg;
        if (!std::isfinite(longitude)) {
            return std::unexpected(
                "extended midpoint dial require finite "
                "hermetic lot longitudes");
        }
        longitudes[kBodyCount + 2 + index] =
            longitude;
    }

    ExtendedMidpointDialSet result;
    result.dial = dial;
    result.modulus_deg = modulus;
    result.allowed_orb_deg = options.orb_deg;
    for (std::size_t index = 0;
         index < kAnchorCount; ++index) {
        const double longitude =
            normalize_degrees(longitudes[index]);
        result.points[index] =
            ExtendedMidpointDialPosition{
                static_cast<ExtendedMidpointAnchor>(
                    index),
                longitude,
                folded_dial_position_deg(
                    longitude, modulus),
            };
    }
    for (std::size_t first = 0;
         first < kAnchorCount; ++first) {
        for (std::size_t second = first + 1;
             second < kAnchorCount; ++second) {
            const auto match = folded_dial_match(
                longitudes[first], longitudes[second],
                modulus, options.orb_deg);
            if (!match) {
                continue;
            }
            result.contacts.push_back(
                ExtendedMidpointDialContact{
                    static_cast<ExtendedMidpointAnchor>(
                        first),
                    static_cast<ExtendedMidpointAnchor>(
                        second),
                    match->exact_angle_deg,
                    match->separation_deg,
                    match->orb_deg,
                });
        }
    }
    for (std::size_t focus = 0;
         focus < kAnchorCount; ++focus) {
        auto& entry = result.midpoint_tree[focus];
        entry.focus =
            static_cast<ExtendedMidpointAnchor>(focus);
        for (std::size_t first = 0;
             first < kAnchorCount; ++first) {
            if (first == focus) {
                continue;
            }
            for (std::size_t second = first + 1;
                 second < kAnchorCount; ++second) {
                if (second == focus) {
                    continue;
                }
                const double midpoint =
                    shorter_arc_midpoint_deg(
                        longitudes[first],
                        longitudes[second]);
                const auto match = folded_dial_match(
                    longitudes[focus], midpoint, modulus,
                    options.orb_deg);
                if (!match) {
                    continue;
                }
                entry.pictures.push_back(
                    ExtendedMidpointDialPicture{
                        static_cast<
                            ExtendedMidpointAnchor>(
                            focus),
                        static_cast<
                            ExtendedMidpointAnchor>(
                            first),
                        static_cast<
                            ExtendedMidpointAnchor>(
                            second),
                        match->exact_angle_deg,
                        midpoint,
                        folded_dial_position_deg(
                            midpoint, modulus),
                        match->separation_deg,
                        match->orb_deg,
                    });
            }
        }
    }
    return result;
}

std::expected<AspectPatternSet, std::string>
aspect_patterns(const Chart& chart,
                const AspectPatternOptions& options) {
    const auto valid_orb = [](double orb) {
        return std::isfinite(orb) && orb >= 0.0;
    };
    if (!valid_orb(options.sextile_orb_deg) ||
        !valid_orb(options.square_orb_deg) ||
        !valid_orb(options.trine_orb_deg) ||
        !valid_orb(options.opposition_orb_deg) ||
        !valid_orb(options.quincunx_orb_deg) ||
        !valid_orb(options.sesquiquadrate_orb_deg) ||
        (options.quintile_orb_deg &&
         !valid_orb(*options.quintile_orb_deg)) ||
        (options.biquintile_orb_deg &&
         !valid_orb(*options.biquintile_orb_deg)) ||
        (options.septile_orb_deg &&
         !valid_orb(*options.septile_orb_deg)) ||
        !valid_orb(options.semisextile_orb_deg) ||
        !valid_orb(options.semisquare_orb_deg)) {
        return std::unexpected(
            "aspect pattern orbs must be finite and "
            "non-negative");
    }
    if (options.min_stellium_bodies < 3 ||
        options.min_stellium_bodies > kBodyCount) {
        return std::unexpected(
            "aspect pattern min_stellium_bodies must be "
            "between 3 and 10");
    }

    std::array<double, kBodyCount> longitudes{};
    std::array<Body, kBodyCount> bodies{};
    for (std::size_t index = 0;
         index < kBodyCount; ++index) {
        const double longitude =
            chart.bodies[index].ecliptic.longitude_deg;
        if (!std::isfinite(longitude)) {
            return std::unexpected(
                "aspect pattern requires finite body "
                "longitudes");
        }
        const double normalized =
            normalize_degrees(longitude);
        longitudes[index] =
            normalized >= 360.0 ? 0.0 : normalized;
        bodies[index] = chart.bodies[index].body;
    }

    AspectPatternSet result;
    result.options = options;
    result.body_count = kBodyCount;

    const auto separation =
        [&](std::size_t left,
            std::size_t right) {
        return std::abs(std::remainder(
            longitudes[left] -
                longitudes[right],
            360.0));
    };
    const auto matches =
        [&](std::size_t left,
            std::size_t right,
            double exact,
            double orb) {
        return std::abs(
                   separation(left, right) - exact) <=
               orb;
    };
    const auto by_body =
        [&](std::size_t left,
            std::size_t right) {
        return static_cast<unsigned>(
                   bodies[left]) <
               static_cast<unsigned>(
                   bodies[right]);
    };
    const auto append =
        [&](AspectPatternKind kind,
            const std::vector<std::size_t>& indices,
            std::optional<ZodiacSign> sign =
                std::nullopt) {
        AspectPattern pattern;
        pattern.kind = kind;
        pattern.sign = sign;
        pattern.bodies.reserve(indices.size());
        for (const std::size_t index : indices) {
            pattern.bodies.push_back(
                bodies[index]);
        }
        result.patterns.push_back(
            std::move(pattern));
    };
    const auto append_axes =
        [&](AspectPatternKind kind,
            std::size_t first_a,
            std::size_t first_b,
            std::size_t second_a,
            std::size_t second_b) {
        std::pair<std::size_t, std::size_t> first = {
            first_a, first_b};
        std::pair<std::size_t, std::size_t> second = {
            second_a, second_b};
        if (by_body(first.second, first.first)) {
            std::swap(first.first, first.second);
        }
        if (by_body(second.second, second.first)) {
            std::swap(second.first, second.second);
        }
        if (by_body(second.first, first.first)) {
            std::swap(first, second);
        }
        append(kind,
               {first.first, first.second,
                second.first, second.second});
    };

    for (std::size_t a = 0;
         a < kBodyCount; ++a) {
        for (std::size_t b = a + 1;
             b < kBodyCount; ++b) {
            for (std::size_t c = b + 1;
                 c < kBodyCount; ++c) {
                if (!matches(a, b, 120.0,
                             options.trine_orb_deg) ||
                    !matches(b, c, 120.0,
                             options.trine_orb_deg) ||
                    !matches(a, c, 120.0,
                             options.trine_orb_deg)) {
                    continue;
                }
                std::array<std::size_t, 3> members = {
                    a, b, c};
                std::sort(
                    members.begin(), members.end(),
                    by_body);
                append(
                    AspectPatternKind::GrandTrine,
                    {members[0], members[1],
                     members[2]});
            }
        }
    }

    for (std::size_t a = 0;
         a < kBodyCount; ++a) {
        for (std::size_t b = a + 1;
             b < kBodyCount; ++b) {
            if (!matches(a, b, 180.0,
                         options
                             .opposition_orb_deg)) {
                continue;
            }
            for (std::size_t apex = 0;
                 apex < kBodyCount; ++apex) {
                if (apex == a || apex == b) {
                    continue;
                }
                if (!matches(a, apex, 90.0,
                             options.square_orb_deg) ||
                    !matches(b, apex, 90.0,
                             options.square_orb_deg)) {
                    continue;
                }
                std::array<std::size_t, 2> pair = {
                    a, b};
                if (by_body(pair[1], pair[0])) {
                    std::swap(pair[0], pair[1]);
                }
                append(
                    AspectPatternKind::TSquare,
                    {pair[0], pair[1], apex});
            }
        }
    }

    for (std::size_t a = 0;
         a < kBodyCount; ++a) {
        for (std::size_t b = a + 1;
             b < kBodyCount; ++b) {
            if (!matches(a, b, 60.0,
                         options
                             .sextile_orb_deg)) {
                continue;
            }
            for (std::size_t apex = 0;
                 apex < kBodyCount; ++apex) {
                if (apex == a || apex == b) {
                    continue;
                }
                if (!matches(a, apex, 150.0,
                             options
                                 .quincunx_orb_deg) ||
                    !matches(b, apex, 150.0,
                             options
                                 .quincunx_orb_deg)) {
                    continue;
                }
                std::array<std::size_t, 2> pair = {
                    a, b};
                if (by_body(pair[1], pair[0])) {
                    std::swap(pair[0], pair[1]);
                }
                append(
                    AspectPatternKind::Yod,
                    {pair[0], pair[1], apex});
            }
        }
    }

    for (std::size_t a = 0;
         a < kBodyCount; ++a) {
        for (std::size_t b = a + 1;
             b < kBodyCount; ++b) {
            for (std::size_t c = b + 1;
                 c < kBodyCount; ++c) {
                for (std::size_t d = c + 1;
                     d < kBodyCount; ++d) {
                    const auto try_cross =
                        [&](std::size_t p,
                            std::size_t q,
                            std::size_t r,
                            std::size_t s) {
                        if (!matches(p, q, 180.0,
                                     options
                                         .opposition_orb_deg) ||
                            !matches(r, s, 180.0,
                                     options
                                         .opposition_orb_deg)) {
                            return false;
                        }
                        if (!matches(p, r, 90.0,
                                     options
                                         .square_orb_deg) ||
                            !matches(p, s, 90.0,
                                     options
                                         .square_orb_deg) ||
                            !matches(q, r, 90.0,
                                     options
                                         .square_orb_deg) ||
                            !matches(q, s, 90.0,
                                     options
                                         .square_orb_deg)) {
                            return false;
                        }
                        append_axes(
                            AspectPatternKind::
                                GrandCross,
                            p, q, r, s);
                        return true;
                    };
                    const auto try_rectangle =
                        [&](std::size_t p,
                            std::size_t q,
                            std::size_t r,
                            std::size_t s) {
                        if (!matches(p, q, 180.0,
                                     options
                                         .opposition_orb_deg) ||
                            !matches(r, s, 180.0,
                                     options
                                         .opposition_orb_deg)) {
                            return false;
                        }
                        const bool trine_first =
                            matches(p, r, 120.0,
                                    options
                                        .trine_orb_deg) &&
                            matches(p, s, 60.0,
                                    options
                                        .sextile_orb_deg) &&
                            matches(q, r, 60.0,
                                    options
                                        .sextile_orb_deg) &&
                            matches(q, s, 120.0,
                                    options
                                        .trine_orb_deg);
                        const bool sextile_first =
                            matches(p, r, 60.0,
                                    options
                                        .sextile_orb_deg) &&
                            matches(p, s, 120.0,
                                    options
                                        .trine_orb_deg) &&
                            matches(q, r, 120.0,
                                    options
                                        .trine_orb_deg) &&
                            matches(q, s, 60.0,
                                    options
                                        .sextile_orb_deg);
                        if (!trine_first &&
                            !sextile_first) {
                            return false;
                        }
                        append_axes(
                            AspectPatternKind::
                                MysticRectangle,
                            p, q, r, s);
                        return true;
                    };
                    const std::array<
                        std::array<std::size_t, 4>, 3>
                        pairings = {{
                            {{a, b, c, d}},
                            {{a, c, b, d}},
                            {{a, d, b, c}},
                        }};
                    for (const auto& pairing : pairings) {
                        if (try_cross(
                                pairing[0], pairing[1],
                                pairing[2], pairing[3])) {
                            break;
                        }
                    }
                    for (const auto& pairing : pairings) {
                        if (try_rectangle(
                                pairing[0], pairing[1],
                                pairing[2], pairing[3])) {
                            break;
                        }
                    }
                }
            }
        }
    }

    for (std::size_t a = 0;
         a < kBodyCount; ++a) {
        for (std::size_t b = a + 1;
             b < kBodyCount; ++b) {
            for (std::size_t c = b + 1;
                 c < kBodyCount; ++c) {
                const std::array<std::size_t, 3>
                    trine = {a, b, c};
                if (!matches(trine[0], trine[1],
                             120.0,
                             options.trine_orb_deg) ||
                    !matches(trine[1], trine[2],
                             120.0,
                             options.trine_orb_deg) ||
                    !matches(trine[0], trine[2],
                             120.0,
                             options.trine_orb_deg)) {
                    continue;
                }
                for (std::size_t tail = 0;
                     tail < kBodyCount; ++tail) {
                    if (tail == a || tail == b ||
                        tail == c) {
                        continue;
                    }
                    std::size_t apex = kBodyCount;
                    std::size_t opposed = 0;
                    for (const std::size_t member :
                         trine) {
                        if (matches(
                                tail, member,
                                180.0,
                                options
                                    .opposition_orb_deg)) {
                            apex = member;
                            ++opposed;
                        }
                    }
                    if (opposed != 1) {
                        continue;
                    }
                    std::array<std::size_t, 2>
                        wings{};
                    std::size_t wing_count = 0;
                    for (const std::size_t member :
                         trine) {
                        if (member != apex) {
                            wings[wing_count++] =
                                member;
                        }
                    }
                    if (!matches(
                            tail, wings[0], 60.0,
                            options
                                .sextile_orb_deg) ||
                        !matches(
                            tail, wings[1], 60.0,
                            options
                                .sextile_orb_deg)) {
                        continue;
                    }
                    if (by_body(wings[1], wings[0])) {
                        std::swap(wings[0], wings[1]);
                    }
                    append(
                        AspectPatternKind::Kite,
                        {tail, apex, wings[0],
                         wings[1]});
                }
            }
        }
    }

    for (std::size_t a = 0;
         a < kBodyCount; ++a) {
        for (std::size_t b = a + 1;
             b < kBodyCount; ++b) {
            for (std::size_t c = b + 1;
                 c < kBodyCount; ++c) {
                for (std::size_t d = c + 1;
                     d < kBodyCount; ++d) {
                    const std::array<std::size_t, 4>
                        group = {a, b, c, d};
                    bool matched = false;
                    for (std::size_t axis_first = 0;
                         axis_first < group.size() &&
                         !matched;
                         ++axis_first) {
                        for (std::size_t axis_second =
                                 axis_first + 1;
                             axis_second < group.size() &&
                             !matched;
                             ++axis_second) {
                            const std::size_t axis_a =
                                group[axis_first];
                            const std::size_t axis_b =
                                group[axis_second];
                            if (!matches(
                                    axis_a, axis_b,
                                    180.0,
                                    options
                                        .opposition_orb_deg)) {
                                continue;
                            }
                            std::array<std::size_t, 2>
                                support{};
                            std::size_t support_count = 0;
                            for (const std::size_t member :
                                 group) {
                                if (member != axis_a &&
                                    member != axis_b) {
                                    support[support_count++] =
                                        member;
                                }
                            }
                            for (std::size_t order = 0;
                                 order < 2; ++order) {
                                const std::size_t q =
                                    support[order];
                                const std::size_t r =
                                    support[1 - order];
                                if (!matches(
                                        axis_a, q, 120.0,
                                        options
                                            .trine_orb_deg) ||
                                    !matches(
                                        r, axis_b, 120.0,
                                        options
                                            .trine_orb_deg) ||
                                    !matches(
                                        q, r, 60.0,
                                        options
                                            .sextile_orb_deg) ||
                                    !matches(
                                        axis_a, r, 60.0,
                                        options
                                            .sextile_orb_deg) ||
                                    !matches(
                                        q, axis_b, 60.0,
                                        options
                                            .sextile_orb_deg)) {
                                    continue;
                                }
                                std::array<std::size_t, 2>
                                    axis = {
                                        axis_a, axis_b};
                                if (by_body(
                                        axis[1],
                                        axis[0])) {
                                    std::swap(
                                        axis[0],
                                        axis[1]);
                                }
                                std::array<std::size_t, 2>
                                    supports = {q, r};
                                if (by_body(
                                        supports[1],
                                        supports[0])) {
                                    std::swap(
                                        supports[0],
                                        supports[1]);
                                }
                                append(
                                    AspectPatternKind::
                                        Cradle,
                                    {axis[0], axis[1],
                                     supports[0],
                                     supports[1]});
                                matched = true;
                                break;
                            }
                        }
                    }
                }
            }
        }
    }

    std::array<std::size_t, 6> sextile_group{};
    const auto detect_grand_sextile =
        [&](auto&& self,
            const std::size_t start,
            const std::size_t depth) -> void {
        if (depth == sextile_group.size()) {
            std::array<std::size_t, 6> ordered =
                sextile_group;
            std::sort(
                ordered.begin(), ordered.end(),
                [&](std::size_t left,
                    std::size_t right) {
                    return longitudes[left] <
                           longitudes[right];
                });
            for (std::size_t index = 0;
                 index < ordered.size(); ++index) {
                const std::size_t left = ordered[index];
                const std::size_t right =
                    ordered[(index + 1) %
                            ordered.size()];
                double gap =
                    longitudes[right] -
                    longitudes[left];
                if (gap < 0.0) {
                    gap += 360.0;
                }
                if (std::abs(gap - 60.0) >
                    options.sextile_orb_deg) {
                    return;
                }
            }
            std::array<std::size_t, 6> members =
                sextile_group;
            std::sort(
                members.begin(), members.end(),
                by_body);
            append(
                AspectPatternKind::GrandSextile,
                {members[0], members[1],
                 members[2], members[3],
                 members[4], members[5]});
            return;
        }
        for (std::size_t index = start;
             index + (sextile_group.size() -
                      depth) <= kBodyCount;
             ++index) {
            sextile_group[depth] = index;
            self(self, index + 1, depth + 1);
        }
    };
    detect_grand_sextile(
        detect_grand_sextile, 0, 0);

    for (std::size_t a = 0;
         a < kBodyCount; ++a) {
        for (std::size_t b = a + 1;
             b < kBodyCount; ++b) {
            for (std::size_t c = b + 1;
                 c < kBodyCount; ++c) {
                for (std::size_t d = c + 1;
                     d < kBodyCount; ++d) {
                    const std::array<std::size_t, 4>
                        group = {a, b, c, d};
                    bool matched = false;
                    for (std::size_t end_first = 0;
                         end_first < group.size() &&
                         !matched;
                         ++end_first) {
                        for (std::size_t end_second =
                                 end_first + 1;
                             end_second < group.size() &&
                             !matched;
                             ++end_second) {
                            const std::size_t end_a =
                                group[end_first];
                            const std::size_t end_b =
                                group[end_second];
                            if (!matches(
                                    end_a, end_b,
                                    180.0,
                                    options
                                        .opposition_orb_deg)) {
                                continue;
                            }
                            std::array<std::size_t, 2>
                                middle{};
                            std::size_t middle_count = 0;
                            for (const std::size_t member :
                                 group) {
                                if (member != end_a &&
                                    member != end_b) {
                                    middle[middle_count++] =
                                        member;
                                }
                            }
                            for (std::size_t order = 0;
                                 order < 2; ++order) {
                                const std::size_t q =
                                    middle[order];
                                const std::size_t r =
                                    middle[1 - order];
                                if (!matches(
                                        end_a, q, 60.0,
                                        options
                                            .sextile_orb_deg) ||
                                    !matches(
                                        q, r, 60.0,
                                        options
                                            .sextile_orb_deg) ||
                                    !matches(
                                        r, end_b, 60.0,
                                        options
                                            .sextile_orb_deg)) {
                                    continue;
                                }
                                append(
                                    AspectPatternKind::
                                        SextileChain,
                                    {end_a, q, r,
                                     end_b});
                                matched = true;
                                break;
                            }
                        }
                    }
                }
            }
        }
    }

    for (std::size_t a = 0;
         a < kBodyCount; ++a) {
        for (std::size_t b = a + 1;
             b < kBodyCount; ++b) {
            for (std::size_t c = b + 1;
                 c < kBodyCount; ++c) {
                const std::array<std::size_t, 3>
                    group = {a, b, c};
                for (std::size_t apex_index = 0;
                     apex_index < group.size();
                     ++apex_index) {
                    const std::size_t apex =
                        group[apex_index];
                    std::array<std::size_t, 2> base{};
                    std::size_t base_count = 0;
                    for (const std::size_t member :
                         group) {
                        if (member != apex) {
                            base[base_count++] = member;
                        }
                    }
                    if (!matches(
                            base[0], base[1], 120.0,
                            options.trine_orb_deg) ||
                        !matches(
                            base[0], apex, 60.0,
                            options.sextile_orb_deg) ||
                        !matches(
                            base[1], apex, 60.0,
                            options.sextile_orb_deg)) {
                        continue;
                    }
                    append(
                        AspectPatternKind::
                            MinorGrandTrine,
                        {base[0], base[1], apex});
                    break;
                }
            }
        }
    }

    for (std::size_t a = 0;
         a < kBodyCount; ++a) {
        for (std::size_t b = a + 1;
             b < kBodyCount; ++b) {
            for (std::size_t c = b + 1;
                 c < kBodyCount; ++c) {
                const std::array<std::size_t, 3>
                    group = {a, b, c};
                bool matched = false;
                for (std::size_t pair_first = 0;
                     pair_first < group.size() &&
                     !matched;
                     ++pair_first) {
                    for (std::size_t pair_second =
                             pair_first + 1;
                         pair_second < group.size() &&
                         !matched;
                         ++pair_second) {
                        const std::size_t first =
                            group[pair_first];
                        const std::size_t second =
                            group[pair_second];
                        if (!matches(
                                first, second, 180.0,
                                options
                                    .opposition_orb_deg)) {
                            continue;
                        }
                        std::size_t apex = 0;
                        for (const std::size_t member :
                             group) {
                            if (member != first &&
                                member != second) {
                                apex = member;
                                break;
                            }
                        }
                        const bool first_trine =
                            matches(
                                first, apex, 120.0,
                                options.trine_orb_deg) &&
                            matches(
                                second, apex, 60.0,
                                options.sextile_orb_deg);
                        const bool second_trine =
                            matches(
                                first, apex, 60.0,
                                options.sextile_orb_deg) &&
                            matches(
                                second, apex, 120.0,
                                options.trine_orb_deg);
                        if (!first_trine &&
                            !second_trine) {
                            continue;
                        }
                        append(
                            AspectPatternKind::Wedge,
                            {first, second, apex});
                        matched = true;
                    }
                }
            }
        }
    }

    for (std::size_t a = 0;
         a < kBodyCount; ++a) {
        for (std::size_t b = a + 1;
             b < kBodyCount; ++b) {
            for (std::size_t c = b + 1;
                 c < kBodyCount; ++c) {
                for (std::size_t d = c + 1;
                     d < kBodyCount; ++d) {
                    const std::array<std::size_t, 4>
                        group = {a, b, c, d};
                    bool matched = false;
                    for (std::size_t apex_index = 0;
                         apex_index < group.size() &&
                         !matched;
                         ++apex_index) {
                        const std::size_t apex =
                            group[apex_index];
                        std::array<std::size_t, 3>
                            others{};
                        std::size_t others_count = 0;
                        for (const std::size_t member :
                             group) {
                            if (member != apex) {
                                others[others_count++] =
                                    member;
                            }
                        }
                        for (std::size_t tail_index = 0;
                             tail_index < others.size() &&
                             !matched;
                             ++tail_index) {
                            const std::size_t tail =
                                others[tail_index];
                            std::array<std::size_t, 2>
                                base{};
                            std::size_t base_count = 0;
                            for (const std::size_t member :
                                 others) {
                                if (member != tail) {
                                    base[base_count++] =
                                        member;
                                }
                            }
                            if (!matches(
                                    base[0], base[1],
                                    60.0,
                                    options
                                        .sextile_orb_deg) ||
                                !matches(
                                    base[0], apex, 150.0,
                                    options
                                        .quincunx_orb_deg) ||
                                !matches(
                                    base[1], apex, 150.0,
                                    options
                                        .quincunx_orb_deg) ||
                                !matches(
                                    tail, apex, 180.0,
                                    options
                                        .opposition_orb_deg)) {
                                continue;
                            }
                            append(
                                AspectPatternKind::
                                    BoomerangYod,
                                {base[0], base[1], apex,
                                 tail});
                            matched = true;
                        }
                    }
                }
            }
        }
    }

    for (std::size_t a = 0;
         a < kBodyCount; ++a) {
        for (std::size_t b = a + 1;
             b < kBodyCount; ++b) {
            for (std::size_t c = b + 1;
                 c < kBodyCount; ++c) {
                const std::array<std::size_t, 3>
                    group = {a, b, c};
                for (std::size_t apex_index = 0;
                     apex_index < group.size();
                     ++apex_index) {
                    const std::size_t apex =
                        group[apex_index];
                    std::array<std::size_t, 2> base{};
                    std::size_t base_count = 0;
                    for (const std::size_t member :
                         group) {
                        if (member != apex) {
                            base[base_count++] = member;
                        }
                    }
                    if (!matches(
                            base[0], base[1], 90.0,
                            options.square_orb_deg) ||
                        !matches(
                            base[0], apex, 135.0,
                            options
                                .sesquiquadrate_orb_deg) ||
                        !matches(
                            base[1], apex, 135.0,
                            options
                                .sesquiquadrate_orb_deg)) {
                        continue;
                    }
                    append(
                        AspectPatternKind::
                            ThorHammer,
                        {base[0], base[1], apex});
                    break;
                }
            }
        }
    }

    std::array<std::vector<std::size_t>, 12>
        sign_groups{};
    for (std::size_t index = 0;
         index < kBodyCount; ++index) {
        const std::size_t sign = static_cast<std::size_t>(
            longitudes[index] / 30.0);
        if (sign < sign_groups.size()) {
            sign_groups[sign].push_back(index);
        }
    }
    for (std::size_t sign = 0;
         sign < sign_groups.size(); ++sign) {
        auto& group = sign_groups[sign];
        if (group.size() <
            options.min_stellium_bodies) {
            continue;
        }
        std::sort(group.begin(), group.end(),
                  by_body);
        append(
            AspectPatternKind::Stellium, group,
            static_cast<ZodiacSign>(sign));
    }

    if (options.quintile_orb_deg) {
        const double quintile_orb =
            *options.quintile_orb_deg;
        for (std::size_t a = 0; a < kBodyCount; ++a) {
            for (std::size_t b = a + 1;
                 b < kBodyCount; ++b) {
                for (std::size_t c = b + 1;
                     c < kBodyCount; ++c) {
                    for (std::size_t d = c + 1;
                         d < kBodyCount; ++d) {
                        for (std::size_t e = d + 1;
                             e < kBodyCount; ++e) {
                            std::array<std::size_t, 5>
                                ordered = {a, b, c, d, e};
                            std::sort(
                                ordered.begin(),
                                ordered.end(),
                                [&](std::size_t left,
                                    std::size_t right) {
                                    if (longitudes[left] !=
                                        longitudes[right]) {
                                        return
                                            longitudes[left] <
                                            longitudes[right];
                                    }
                                    return left < right;
                                });
                            bool closed = true;
                            for (std::size_t step = 0;
                                 step < 5; ++step) {
                                const double start =
                                    longitudes[
                                        ordered[step]];
                                const double end =
                                    step == 4
                                        ? longitudes[
                                              ordered[0]] +
                                              360.0
                                        : longitudes[
                                              ordered
                                                  [step + 1]];
                                const double width =
                                    normalize_degrees(
                                        end - start);
                                if (std::abs(
                                        width - 72.0) >
                                    quintile_orb) {
                                    closed = false;
                                    break;
                                }
                            }
                            if (!closed) {
                                continue;
                            }
                            std::array<std::size_t, 5>
                                members = {a, b, c, d, e};
                            std::sort(
                                members.begin(),
                                members.end(), by_body);
                            append(
                                AspectPatternKind::
                                    GrandQuintile,
                                {members[0], members[1],
                                 members[2], members[3],
                                 members[4]});
                        }
                    }
                }
            }
        }
    }

    if (options.quintile_orb_deg &&
        options.biquintile_orb_deg) {
        const double quintile_orb =
            *options.quintile_orb_deg;
        const double biquintile_orb =
            *options.biquintile_orb_deg;
        for (std::size_t a = 0; a < kBodyCount; ++a) {
            for (std::size_t b = a + 1; b < kBodyCount; ++b) {
                for (std::size_t c = b + 1; c < kBodyCount; ++c) {
                    const std::array<std::size_t, 3>
                        group = {a, b, c};
                    for (const std::size_t apex : group) {
                        std::array<std::size_t, 2> base{};
                        std::size_t base_count = 0;
                        for (const std::size_t member : group) {
                            if (member != apex) {
                                base[base_count++] = member;
                            }
                        }
                        if (!matches(base[0], base[1], 72.0,
                                     quintile_orb) ||
                            !matches(base[0], apex, 144.0,
                                     biquintile_orb) ||
                            !matches(base[1], apex, 144.0,
                                     biquintile_orb)) {
                            continue;
                        }
                        if (by_body(base[1], base[0])) {
                            std::swap(base[0], base[1]);
                        }
                        append(
                            AspectPatternKind::QuintileTriangle,
                            {base[0], base[1], apex});
                        break;
                    }
                }
            }
        }
    }

    if (options.septile_orb_deg) {
        const double septile_orb =
            *options.septile_orb_deg;
        constexpr std::array<double, 3> kSeptileTargets = {
            360.0 / 7.0, 720.0 / 7.0, 1080.0 / 7.0,
        };
        constexpr std::array<std::array<std::size_t, 3>, 6>
            kPermutations = {{
                {{0, 1, 2}}, {{0, 2, 1}}, {{1, 0, 2}},
                {{1, 2, 0}}, {{2, 0, 1}}, {{2, 1, 0}},
            }};
        for (std::size_t a = 0; a < kBodyCount; ++a) {
            for (std::size_t b = a + 1; b < kBodyCount; ++b) {
                for (std::size_t c = b + 1; c < kBodyCount; ++c) {
                    const std::array<double, 3> separations = {
                        separation(a, b),
                        separation(a, c),
                        separation(b, c),
                    };
                    bool matched = false;
                    for (const auto& permutation : kPermutations) {
                        bool all = true;
                        for (std::size_t slot = 0; slot < 3; ++slot) {
                            if (std::abs(
                                    separations[permutation[slot]] -
                                    kSeptileTargets[slot]) >
                                septile_orb) {
                                all = false;
                                break;
                            }
                        }
                        if (all) {
                            matched = true;
                            break;
                        }
                    }
                    if (!matched) {
                        continue;
                    }
                    std::array<std::size_t, 3> members = {a, b, c};
                    std::sort(members.begin(), members.end(), by_body);
                    append(AspectPatternKind::SeptileTriangle,
                           {members[0], members[1], members[2]});
                }
            }
        }
    }

    if (options.include_huber_patterns) {
        const auto huber_orb = [&](double angle) {
            switch (static_cast<int>(angle)) {
                case 30: return options.semisextile_orb_deg;
                case 45: return options.semisquare_orb_deg;
                case 60: return options.sextile_orb_deg;
                case 90: return options.square_orb_deg;
                case 120: return options.trine_orb_deg;
                case 135: return options.sesquiquadrate_orb_deg;
                case 150: return options.quincunx_orb_deg;
                case 180: return options.opposition_orb_deg;
                default: return 0.0;
            }
        };
        const auto huber_matches =
            [&](const std::array<std::size_t, 4>& members,
                std::size_t member_count,
                const double* targets,
                std::size_t target_count) {
                if (member_count * (member_count - 1) / 2 !=
                    target_count) {
                    return false;
                }
                std::array<double, 6> separations{};
                std::size_t count = 0;
                for (std::size_t first = 0;
                     first < member_count; ++first) {
                    for (std::size_t second = first + 1;
                         second < member_count; ++second) {
                        separations[count++] =
                            separation(members[first],
                                       members[second]);
                    }
                }
                std::array<bool, 6> used{};
                const auto assign =
                    [&](auto&& self,
                        std::size_t target_index) -> bool {
                    if (target_index == target_count) {
                        return true;
                    }
                    const double target = targets[target_index];
                    const double orb = huber_orb(target);
                    for (std::size_t pair = 0;
                         pair < target_count; ++pair) {
                        if (used[pair]) {
                            continue;
                        }
                        if (std::abs(separations[pair] - target) >
                            orb) {
                            continue;
                        }
                        used[pair] = true;
                        if (self(self, target_index + 1)) {
                            return true;
                        }
                        used[pair] = false;
                    }
                    return false;
                };
                return assign(assign, 0);
            };
        constexpr std::array<AspectPatternKind, 8>
            kHuberTriangles = {
                AspectPatternKind::Eye,
                AspectPatternKind::IrritationTriangle,
                AspectPatternKind::HardWedge,
                AspectPatternKind::DominantTriangle,
                AspectPatternKind::SmallLearningTriangle,
                AspectPatternKind::MediumLearningTriangle,
                AspectPatternKind::LargeLearningTriangle,
                AspectPatternKind::SearchTriangle,
            };
        constexpr std::array<std::array<double, 3>, 8>
            kHuberTriangleAngles = {{
                {{30.0, 30.0, 60.0}},
                {{30.0, 150.0, 180.0}},
                {{45.0, 135.0, 180.0}},
                {{90.0, 120.0, 150.0}},
                {{30.0, 60.0, 90.0}},
                {{30.0, 90.0, 120.0}},
                {{60.0, 90.0, 150.0}},
                {{30.0, 120.0, 150.0}},
            }};
        for (std::size_t a = 0; a < kBodyCount; ++a) {
            for (std::size_t b = a + 1; b < kBodyCount; ++b) {
                for (std::size_t c = b + 1;
                     c < kBodyCount; ++c) {
                    const std::array<std::size_t, 4> members = {
                        a, b, c, 0};
                    for (std::size_t index = 0;
                         index < kHuberTriangles.size(); ++index) {
                        if (!huber_matches(
                                members, 3,
                                kHuberTriangleAngles[index].data(),
                                3)) {
                            continue;
                        }
                        std::array<std::size_t, 3> ordered = {
                            a, b, c};
                        std::sort(ordered.begin(),
                                  ordered.end(), by_body);
                        append(kHuberTriangles[index],
                               {ordered[0], ordered[1],
                                ordered[2]});
                    }
                }
            }
        }
        constexpr std::array<AspectPatternKind, 2>
            kHuberQuads = {
                AspectPatternKind::IrritationRectangle,
                AspectPatternKind::Trapeze,
            };
        constexpr std::array<std::array<double, 6>, 2>
            kHuberQuadAngles = {{
                {{30.0, 30.0, 150.0, 150.0, 180.0, 180.0}},
                {{60.0, 90.0, 90.0, 120.0, 150.0, 150.0}},
            }};
        for (std::size_t a = 0; a < kBodyCount; ++a) {
            for (std::size_t b = a + 1; b < kBodyCount; ++b) {
                for (std::size_t c = b + 1;
                     c < kBodyCount; ++c) {
                    for (std::size_t d = c + 1;
                         d < kBodyCount; ++d) {
                        const std::array<std::size_t, 4>
                            members = {a, b, c, d};
                        for (std::size_t index = 0;
                             index < kHuberQuads.size();
                             ++index) {
                            if (!huber_matches(
                                    members, 4,
                                    kHuberQuadAngles[index].data(),
                                    6)) {
                                continue;
                            }
                            std::array<std::size_t, 4> ordered = {
                                a, b, c, d};
                            std::sort(ordered.begin(),
                                      ordered.end(), by_body);
                            append(kHuberQuads[index],
                                   {ordered[0], ordered[1],
                                    ordered[2], ordered[3]});
                        }
                    }
                }
            }
        }
    }

    std::sort(
        result.patterns.begin(),
        result.patterns.end(),
        [](const AspectPattern& left,
           const AspectPattern& right) {
            if (left.kind != right.kind) {
                return left.kind < right.kind;
            }
            if (left.sign != right.sign) {
                return left.sign < right.sign;
            }
            return std::lexicographical_compare(
                left.bodies.begin(),
                left.bodies.end(),
                right.bodies.begin(),
                right.bodies.end(),
                [](Body a, Body b) {
                    return static_cast<unsigned>(a) <
                           static_cast<unsigned>(b);
                });
        });
    return result;
}

namespace {

[[nodiscard]] AspectPatternWithAngles
with_angle_points(const AspectPattern& pattern,
                  const std::array<std::size_t, kBodyCount>& selected) {
    AspectPatternWithAngles mapped;
    mapped.kind = pattern.kind;
    mapped.sign = pattern.sign;
    mapped.points.reserve(pattern.bodies.size());
    for (const Body body : pattern.bodies) {
        std::size_t slot = 0;
        while (slot < kBodyCount && kBodyOrder[slot] != body) {
            ++slot;
        }
        if (slot < kBodyCount) {
            mapped.points.push_back(
                static_cast<ChartPoint>(selected[slot]));
        }
    }
    return mapped;
}

void append_angle_pattern(
    std::vector<AspectPatternWithAngles>& collected,
    AspectPatternWithAngles pattern) {
    const auto less_point = [](ChartPoint left, ChartPoint right) {
        return static_cast<unsigned>(left) <
               static_cast<unsigned>(right);
    };
    for (const auto& existing : collected) {
        if (existing.kind != pattern.kind ||
            existing.sign != pattern.sign ||
            existing.points.size() != pattern.points.size()) {
            continue;
        }
        auto left = existing.points;
        auto right = pattern.points;
        std::sort(left.begin(), left.end(), less_point);
        std::sort(right.begin(), right.end(), less_point);
        if (left == right) {
            return;
        }
    }
    collected.push_back(std::move(pattern));
}

}  // namespace

std::expected<AspectPatternWithAnglesSet, std::string>
aspect_patterns_with_angles(
    const Chart& chart,
    const AspectPatternOptions& options) {
    const auto valid_orb = [](double orb) {
        return std::isfinite(orb) && orb >= 0.0;
    };
    if (!valid_orb(options.sextile_orb_deg) ||
        !valid_orb(options.square_orb_deg) ||
        !valid_orb(options.trine_orb_deg) ||
        !valid_orb(options.opposition_orb_deg) ||
        !valid_orb(options.quincunx_orb_deg) ||
        !valid_orb(options.sesquiquadrate_orb_deg) ||
        (options.quintile_orb_deg &&
         !valid_orb(*options.quintile_orb_deg)) ||
        (options.biquintile_orb_deg &&
         !valid_orb(*options.biquintile_orb_deg)) ||
        (options.septile_orb_deg &&
         !valid_orb(*options.septile_orb_deg)) ||
        !valid_orb(options.semisextile_orb_deg) ||
        !valid_orb(options.semisquare_orb_deg)) {
        return std::unexpected(
            "aspect patterns with angles: orbs must be "
            "finite and non-negative");
    }
    if (options.min_stellium_bodies < 3 ||
        options.min_stellium_bodies > kChartPointCount) {
        return std::unexpected(
            "aspect patterns with angles: "
            "min_stellium_bodies must be between 3 and "
            "12");
    }
    std::array<double, kChartPointCount> longitudes{};
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const double longitude =
            chart.bodies[index].ecliptic.longitude_deg;
        if (!std::isfinite(longitude)) {
            return std::unexpected(
                "aspect patterns with angles require "
                "finite body longitudes");
        }
        const double normalized = normalize_degrees(longitude);
        longitudes[index] =
            normalized >= 360.0 ? 0.0 : normalized;
    }
    if (!std::isfinite(chart.angles.ascendant_deg) ||
        !std::isfinite(chart.angles.midheaven_deg)) {
        return std::unexpected(
            "aspect patterns with angles require finite "
            "ascendant and midheaven");
    }
    const double ascendant =
        normalize_degrees(chart.angles.ascendant_deg);
    const double midheaven =
        normalize_degrees(chart.angles.midheaven_deg);
    longitudes[kBodyCount] =
        ascendant >= 360.0 ? 0.0 : ascendant;
    longitudes[kBodyCount + 1] =
        midheaven >= 360.0 ? 0.0 : midheaven;

    AspectPatternWithAnglesSet result;
    result.options = options;
    result.point_count = kChartPointCount;
    std::vector<AspectPatternWithAngles> collected;
    AspectPatternOptions subset_options = options;
    subset_options.min_stellium_bodies = 10;
    for (std::size_t first_removed = 0;
         first_removed < kChartPointCount; ++first_removed) {
        for (std::size_t second_removed =
                 first_removed + 1;
             second_removed < kChartPointCount;
             ++second_removed) {
            std::array<std::size_t, kBodyCount> selected{};
            std::size_t count = 0;
            for (std::size_t index = 0;
                 index < kChartPointCount; ++index) {
                if (index == first_removed ||
                    index == second_removed) {
                    continue;
                }
                selected[count++] = index;
            }
            Chart synthetic{
                ChartRequest{0.0, 0.0, 0.0,
                             GeoLocation{0.0, 0.0}},
                EarthOrientation{}, Angles{}, HouseCusps{},
                {}, {}};
            for (std::size_t slot = 0;
                 slot < kBodyCount; ++slot) {
                synthetic.bodies[slot].body =
                    kBodyOrder[slot];
                synthetic.bodies[slot].ecliptic
                    .longitude_deg =
                    longitudes[selected[slot]];
            }
            const auto found =
                aspect_patterns(synthetic, subset_options);
            if (!found) {
                return std::unexpected(
                    "aspect patterns with angles: " +
                    found.error());
            }
            for (const auto& pattern :
                 found->patterns) {
                if (pattern.kind ==
                    AspectPatternKind::Stellium) {
                    continue;
                }
                append_angle_pattern(
                    collected,
                    with_angle_points(pattern,
                                      selected));
            }
        }
    }
    std::array<std::vector<std::size_t>, 12>
        sign_groups{};
    for (std::size_t index = 0;
         index < kChartPointCount; ++index) {
        const std::size_t sign =
            static_cast<std::size_t>(
                longitudes[index] / 30.0);
        if (sign < sign_groups.size()) {
            sign_groups[sign].push_back(index);
        }
    }
    for (std::size_t sign = 0;
         sign < sign_groups.size(); ++sign) {
        auto& group = sign_groups[sign];
        if (group.size() <
            options.min_stellium_bodies) {
            continue;
        }
        std::sort(group.begin(), group.end());
        AspectPatternWithAngles pattern;
        pattern.kind = AspectPatternKind::Stellium;
        pattern.sign =
            static_cast<ZodiacSign>(sign);
        for (const std::size_t index : group) {
            pattern.points.push_back(
                static_cast<ChartPoint>(index));
        }
        append_angle_pattern(collected,
                             std::move(pattern));
    }
    std::sort(
        collected.begin(), collected.end(),
        [](const AspectPatternWithAngles& left,
           const AspectPatternWithAngles& right) {
            if (left.kind != right.kind) {
                return left.kind < right.kind;
            }
            if (left.sign != right.sign) {
                return left.sign < right.sign;
            }
            return std::lexicographical_compare(
                left.points.begin(),
                left.points.end(),
                right.points.begin(),
                right.points.end(),
                [](ChartPoint a, ChartPoint b) {
                    return static_cast<unsigned>(a) <
                           static_cast<unsigned>(b);
                });
        });
    result.patterns = std::move(collected);
    return result;
}

std::expected<LunarPointSet, std::string> lunar_point_positions(
    const EphemerisProvider& provider, double jd_tdb,
    const HouseCusps& houses, NodeModel node_model) {
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected(
            "lunar point jd_tdb must be finite");
    }
    if (node_model != NodeModel::TrueNode &&
        node_model != NodeModel::MeanNode) {
        return std::unexpected("lunar point node model is invalid");
    }
    for (const double cusp : houses.cusp_longitudes_deg) {
        if (!std::isfinite(cusp)) {
            return std::unexpected(
                "lunar point house cusps must be finite");
        }
    }

    const auto central = provider.lunar_points(jd_tdb);
    if (!central) {
        return std::unexpected("lunar points at chart time: " +
                               central.error());
    }
    const auto before = provider.lunar_points(jd_tdb - 0.5);
    if (!before) {
        return std::unexpected("lunar points before chart time: " +
                               before.error());
    }
    const auto after = provider.lunar_points(jd_tdb + 0.5);
    if (!after) {
        return std::unexpected("lunar points after chart time: " +
                               after.error());
    }

    const auto node_longitude = [node_model](
                                    const LunarPoints& values) noexcept {
        return node_model == NodeModel::TrueNode
                   ? values.true_node_deg
                   : values.mean_node_deg;
    };
    const auto point_longitude =
        [&](const LunarPoints& values,
            LunarPointKind kind) noexcept {
            switch (kind) {
                case LunarPointKind::NorthNode:
                    return normalize_degrees(node_longitude(values));
                case LunarPointKind::SouthNode:
                    return normalize_degrees(
                        node_longitude(values) + 180.0);
                case LunarPointKind::MeanLilith:
                    return normalize_degrees(values.mean_apogee_deg);
                case LunarPointKind::TrueLilith:
                    return normalize_degrees(values.true_apogee_deg);
                case LunarPointKind::MeanPerigee:
                    return normalize_degrees(
                        values.mean_apogee_deg + 180.0);
                case LunarPointKind::TruePerigee:
                    return normalize_degrees(
                        values.true_apogee_deg + 180.0);
            }
            return 0.0;
        };

    constexpr std::array<LunarPointKind, 6> kKinds = {
        LunarPointKind::NorthNode,
        LunarPointKind::SouthNode,
        LunarPointKind::MeanLilith,
        LunarPointKind::TrueLilith,
        LunarPointKind::MeanPerigee,
        LunarPointKind::TruePerigee,
    };
    constexpr std::array<const char*, 6> kLabels = {
        "north node", "south node", "lilith",
        "true lilith", "mean perigee", "true perigee",
    };
    LunarPointSet result;
    result.jd_tdb = jd_tdb;
    result.node_model = node_model;
    for (std::size_t index = 0; index < kKinds.size(); ++index) {
        const LunarPointKind kind = kKinds[index];
        const double before_longitude =
            point_longitude(*before, kind);
        const double central_longitude =
            point_longitude(*central, kind);
        const double after_longitude =
            point_longitude(*after, kind);
        if (!std::isfinite(before_longitude) ||
            !std::isfinite(central_longitude) ||
            !std::isfinite(after_longitude)) {
            return std::unexpected(std::string(kLabels[index]) +
                                   " longitude must be finite");
        }
        const double speed =
            std::remainder(after_longitude - before_longitude, 360.0);
        const auto zodiac = zodiac_position(central_longitude);
        if (!zodiac) {
            return std::unexpected(std::string(kLabels[index]) +
                                   " zodiac: " + zodiac.error());
        }
        const auto house =
            house_of_longitude(houses, central_longitude);
        if (!house) {
            return std::unexpected(std::string(kLabels[index]) +
                                   " house: " + house.error());
        }
        result.positions[index] = LunarPointPosition{
            kind, central_longitude, speed, speed < 0.0, *zodiac,
            *house};
    }
    return result;
}


namespace {

[[nodiscard]] AspectPatternWithLunarPoints
with_lunar_members(const AspectPattern& pattern,
                   const std::array<std::size_t, kBodyCount>& selected) {
    AspectPatternWithLunarPoints mapped;
    mapped.kind = pattern.kind;
    mapped.sign = pattern.sign;
    mapped.points.reserve(pattern.bodies.size());
    for (const Body body : pattern.bodies) {
        std::size_t slot = 0;
        while (slot < kBodyCount && kBodyOrder[slot] != body) {
            ++slot;
        }
        if (slot < kBodyCount) {
            mapped.points.push_back(
                static_cast<AspectPatternMember>(selected[slot]));
        }
    }
    return mapped;
}

void append_lunar_member_pattern(
    std::vector<AspectPatternWithLunarPoints>& collected,
    AspectPatternWithLunarPoints pattern) {
    const auto less_member = [](AspectPatternMember left,
                                AspectPatternMember right) {
        return static_cast<unsigned>(left) <
               static_cast<unsigned>(right);
    };
    for (const auto& existing : collected) {
        if (existing.kind != pattern.kind ||
            existing.sign != pattern.sign ||
            existing.points.size() != pattern.points.size()) {
            continue;
        }
        auto left = existing.points;
        auto right = pattern.points;
        std::sort(left.begin(), left.end(), less_member);
        std::sort(right.begin(), right.end(), less_member);
        if (left == right) {
            return;
        }
    }
    collected.push_back(std::move(pattern));
}

}  // namespace

std::expected<AspectPatternWithLunarPointsSet, std::string>
aspect_patterns_with_lunar_points(
    const EphemerisProvider& provider, const Chart& chart,
    NodeModel node_model, const AspectPatternOptions& options) {
    const auto valid_orb = [](double orb) {
        return std::isfinite(orb) && orb >= 0.0;
    };
    if (!valid_orb(options.sextile_orb_deg) ||
        !valid_orb(options.square_orb_deg) ||
        !valid_orb(options.trine_orb_deg) ||
        !valid_orb(options.opposition_orb_deg) ||
        !valid_orb(options.quincunx_orb_deg) ||
        !valid_orb(options.sesquiquadrate_orb_deg) ||
        (options.quintile_orb_deg &&
         !valid_orb(*options.quintile_orb_deg)) ||
        (options.biquintile_orb_deg &&
         !valid_orb(*options.biquintile_orb_deg)) ||
        (options.septile_orb_deg &&
         !valid_orb(*options.septile_orb_deg)) ||
        !valid_orb(options.semisextile_orb_deg) ||
        !valid_orb(options.semisquare_orb_deg)) {
        return std::unexpected(
            "aspect patterns with lunar points: orbs must be "
            "finite and non-negative");
    }
    constexpr std::size_t kPointCount = kBodyCount + 6;
    if (options.min_stellium_bodies < 3 ||
        options.min_stellium_bodies > kPointCount) {
        return std::unexpected(
            "aspect patterns with lunar points: "
            "min_stellium_bodies must be between 3 and 16");
    }
    std::array<double, kPointCount> longitudes{};
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const double longitude =
            chart.bodies[index].ecliptic.longitude_deg;
        if (!std::isfinite(longitude)) {
            return std::unexpected(
                "aspect patterns with lunar points require "
                "finite body longitudes");
        }
        const double normalized = normalize_degrees(longitude);
        longitudes[index] = normalized >= 360.0 ? 0.0 : normalized;
    }
    const auto lunar = lunar_point_positions(
        provider, chart.request.jd_tdb, chart.houses, node_model);
    if (!lunar) {
        return std::unexpected(
            "aspect patterns with lunar points: " + lunar.error());
    }
    for (std::size_t index = 0; index < 6; ++index) {
        const double longitude =
            lunar->positions[index].longitude_deg;
        if (!std::isfinite(longitude)) {
            return std::unexpected(
                "aspect patterns with lunar points require "
                "finite lunar point longitudes");
        }
        const double normalized = normalize_degrees(longitude);
        longitudes[kBodyCount + index] =
            normalized >= 360.0 ? 0.0 : normalized;
    }

    AspectPatternWithLunarPointsSet result;
    result.options = options;
    result.node_model = node_model;
    result.point_count = kPointCount;
    std::vector<AspectPatternWithLunarPoints> collected;
    AspectPatternOptions subset_options = options;
    subset_options.min_stellium_bodies = 10;
    // 16 点中除星群外的格局至多 5 个成员。以下 47 个 10 点子集构成
    // 覆盖设计：全部 C(16,5)=4368 个 5 点子集都至少落在其中一个内，
    // 因此每个非星群格局必被某个子集检出；随后映射成员并去重。
    // 每个掩码的置位即 10 个成员下标；覆盖性由构建时校验。
    static constexpr std::array<std::uint32_t, 47> kTenPointCover = {
        0x3ffu,  0xfc0fu, 0x7df0u, 0x9e73u, 0xe79cu, 0xeba3u,
        0xbaecu, 0x7357u, 0xd5cbu, 0xd93du, 0x4f6eu, 0xacd7u,
        0x36bbu, 0xaf59u, 0xd6b6u, 0x5addu, 0xb56eu, 0x3fa5u,
        0xe8fau, 0xe675u, 0x9f9au, 0xf369u, 0xdbc6u, 0x4cbfu,
        0x39beu, 0x85fdu, 0x69edu, 0x7ecau, 0x6f17u, 0xb6d5u,
        0xa33fu, 0x557bu, 0xb9d3u, 0xcf3cu, 0x74e7u, 0xf25bu,
        0xcee9u, 0x1f7cu, 0xfab1u, 0xadaeu, 0x5f0fu, 0xd9f2u,
        0xcacfu, 0x37e6u, 0xf4adu, 0x61dfu, 0xa63fu,
    };
    for (const std::uint32_t mask : kTenPointCover) {
        std::array<std::size_t, kBodyCount> selected{};
        std::size_t count = 0;
        for (std::size_t index = 0; index < kPointCount; ++index) {
            if ((mask & (std::uint32_t{1} << index)) != 0) {
                selected[count++] = index;
            }
        }
        Chart synthetic{
            ChartRequest{0.0, 0.0, 0.0,
                         GeoLocation{0.0, 0.0}},
            EarthOrientation{}, Angles{}, HouseCusps{},
            {}, {}};
        for (std::size_t slot = 0; slot < kBodyCount; ++slot) {
            synthetic.bodies[slot].body = kBodyOrder[slot];
            synthetic.bodies[slot].ecliptic.longitude_deg =
                longitudes[selected[slot]];
        }
        const auto found =
            aspect_patterns(synthetic, subset_options);
        if (!found) {
            return std::unexpected(
                "aspect patterns with lunar points: " +
                found.error());
        }
        for (const auto& pattern : found->patterns) {
            if (pattern.kind == AspectPatternKind::Stellium) {
                continue;
            }
            append_lunar_member_pattern(
                collected,
                with_lunar_members(pattern, selected));
        }
    }
    std::array<std::vector<std::size_t>, 12> sign_groups{};
    for (std::size_t index = 0; index < kPointCount; ++index) {
        const std::size_t sign =
            static_cast<std::size_t>(longitudes[index] / 30.0);
        if (sign < sign_groups.size()) {
            sign_groups[sign].push_back(index);
        }
    }
    for (std::size_t sign = 0; sign < sign_groups.size(); ++sign) {
        auto& group = sign_groups[sign];
        if (group.size() < options.min_stellium_bodies) {
            continue;
        }
        std::sort(group.begin(), group.end());
        AspectPatternWithLunarPoints pattern;
        pattern.kind = AspectPatternKind::Stellium;
        pattern.sign = static_cast<ZodiacSign>(sign);
        for (const std::size_t index : group) {
            pattern.points.push_back(
                static_cast<AspectPatternMember>(index));
        }
        append_lunar_member_pattern(collected, std::move(pattern));
    }
    std::sort(
        collected.begin(), collected.end(),
        [](const AspectPatternWithLunarPoints& left,
           const AspectPatternWithLunarPoints& right) {
            if (left.kind != right.kind) {
                return left.kind < right.kind;
            }
            if (left.sign != right.sign) {
                return left.sign < right.sign;
            }
            return std::lexicographical_compare(
                left.points.begin(), left.points.end(),
                right.points.begin(), right.points.end(),
                [](AspectPatternMember a, AspectPatternMember b) {
                    return static_cast<unsigned>(a) <
                           static_cast<unsigned>(b);
                });
        });
    result.patterns = std::move(collected);
    return result;
}

namespace {

[[nodiscard]] AspectPatternWithHouseCusps
with_house_members(const AspectPattern& pattern,
                   const std::array<std::size_t, kBodyCount>& selected) {
    AspectPatternWithHouseCusps mapped;
    mapped.kind = pattern.kind;
    mapped.sign = pattern.sign;
    mapped.points.reserve(pattern.bodies.size());
    for (const Body body : pattern.bodies) {
        std::size_t slot = 0;
        while (slot < kBodyCount && kBodyOrder[slot] != body) {
            ++slot;
        }
        if (slot < kBodyCount) {
            mapped.points.push_back(
                static_cast<AspectPatternHouseMember>(selected[slot]));
        }
    }
    return mapped;
}

void append_house_member_pattern(
    std::vector<AspectPatternWithHouseCusps>& collected,
    AspectPatternWithHouseCusps pattern) {
    const auto less_member = [](AspectPatternHouseMember left,
                                AspectPatternHouseMember right) {
        return static_cast<unsigned>(left) <
               static_cast<unsigned>(right);
    };
    for (const auto& existing : collected) {
        if (existing.kind != pattern.kind ||
            existing.sign != pattern.sign ||
            existing.points.size() != pattern.points.size()) {
            continue;
        }
        auto left = existing.points;
        auto right = pattern.points;
        std::sort(left.begin(), left.end(), less_member);
        std::sort(right.begin(), right.end(), less_member);
        if (left == right) {
            return;
        }
    }
    collected.push_back(std::move(pattern));
}

}  // namespace

std::expected<AspectPatternWithHouseCuspsSet, std::string>
aspect_patterns_with_house_cusps(
    const Chart& chart,
    const AspectPatternOptions& options) {
    const auto valid_orb = [](double orb) {
        return std::isfinite(orb) && orb >= 0.0;
    };
    if (!valid_orb(options.sextile_orb_deg) ||
        !valid_orb(options.square_orb_deg) ||
        !valid_orb(options.trine_orb_deg) ||
        !valid_orb(options.opposition_orb_deg) ||
        !valid_orb(options.quincunx_orb_deg) ||
        !valid_orb(options.sesquiquadrate_orb_deg) ||
        (options.quintile_orb_deg &&
         !valid_orb(*options.quintile_orb_deg)) ||
        (options.biquintile_orb_deg &&
         !valid_orb(*options.biquintile_orb_deg)) ||
        (options.septile_orb_deg &&
         !valid_orb(*options.septile_orb_deg)) ||
        !valid_orb(options.semisextile_orb_deg) ||
        !valid_orb(options.semisquare_orb_deg)) {
        return std::unexpected(
            "aspect patterns with house cusps: orbs must be "
            "finite and non-negative");
    }
    constexpr std::size_t kPointCount = kBodyCount + kHouseCount;
    if (options.min_stellium_bodies < 3 ||
        options.min_stellium_bodies > kPointCount) {
        return std::unexpected(
            "aspect patterns with house cusps: "
            "min_stellium_bodies must be between 3 and 22");
    }
    std::array<double, kPointCount> longitudes{};
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const double longitude =
            chart.bodies[index].ecliptic.longitude_deg;
        if (!std::isfinite(longitude)) {
            return std::unexpected(
                "aspect patterns with house cusps require "
                "finite body longitudes");
        }
        const double normalized = normalize_degrees(longitude);
        longitudes[index] =
            normalized >= 360.0 ? 0.0 : normalized;
    }
    for (std::size_t index = 0; index < kHouseCount; ++index) {
        const double longitude =
            chart.houses.cusp_longitudes_deg[index];
        if (!std::isfinite(longitude)) {
            return std::unexpected(
                "aspect patterns with house cusps require "
                "finite house cusps");
        }
        const double normalized = normalize_degrees(longitude);
        longitudes[kBodyCount + index] =
            normalized >= 360.0 ? 0.0 : normalized;
    }

    AspectPatternWithHouseCuspsSet result;
    result.options = options;
    result.point_count = kPointCount;
    std::vector<AspectPatternWithHouseCusps> collected;
    AspectPatternOptions subset_options = options;
    subset_options.min_stellium_bodies = 10;
    // 22 点中除星群外的格局至多 5 个成员。以下 307 个 10 点子集覆盖全部
    // C(22,5)=26334 个 5 点子集（由构建时验证覆盖），因此每个非星群格局
    // 必被某个子集检出；随后映射成员并去重。
    static constexpr std::array<std::uint32_t, 307> kTenPointCover = {
        0x28ffu, 0x3acfu, 0x5bdcu, 0xe769u, 0x117b6u, 0x187eau,
        0x18fd1u, 0x192beu, 0x1ad27u, 0x1d59cu, 0x1f1c3u, 0x28a77u,
        0x2935eu, 0x2f50du, 0x2fab0u, 0x3193bu, 0x32be4u, 0x36276u,
        0x3c596u, 0x3e839u, 0x45f43u, 0x465dau, 0x469d6u, 0x4b3b1u,
        0x4c373u, 0x4dc65u, 0x5253eu, 0x55715u, 0x578d8u, 0x5cc1bu,
        0x6427du, 0x64bc6u, 0x659c9u, 0x6662bu, 0x67a13u, 0x698d6u,
        0x6a4e6u, 0x6b4a5u, 0x701f9u, 0x715a3u, 0x71a6cu, 0x74a9au,
        0x76d22u, 0x7bd10u, 0x7f241u, 0x8271fu, 0x8376au, 0x871e6u,
        0x8b5b8u, 0x9163bu, 0x97e60u, 0x9a353u, 0x9caa9u, 0x9d079u,
        0xa3ec1u, 0xa538du, 0xa54bau, 0xa6ae4u, 0xa6c17u, 0xa8d9au,
        0xad11bu, 0xb0ccdu, 0xb0fa4u, 0xb287au, 0xb2ea8u, 0xb50e9u,
        0xb5552u, 0xba18du, 0xc0c6fu, 0xc3d4cu, 0xc730eu, 0xc7e90u,
        0xc8e56u, 0xce05du, 0xd3174u, 0xd4cf0u, 0xd4f28u, 0xd61a3u,
        0xd9a89u, 0xdb44au, 0xdb684u, 0xe8734u, 0xeab05u, 0xeb02bu,
        0xec683u, 0xf0761u, 0xf2296u, 0xf81b8u, 0xf8c31u, 0xfc02eu,
        0x105f29u, 0x10749du, 0x10a94fu, 0x10bc95u, 0x10cfa2u, 0x10e9d1u,
        0x10ef84u, 0x111cb3u, 0x112e5cu, 0x113476u, 0x114b0fu, 0x1162ecu,
        0x119745u, 0x11d836u, 0x1212f9u, 0x121d74u, 0x1225aeu, 0x122736u,
        0x124765u, 0x125ed0u, 0x12cd32u, 0x12e1d2u, 0x12e44bu, 0x1394cau,
        0x13a28du, 0x13b621u, 0x1484edu, 0x14953cu, 0x1499e8u, 0x14b652u,
        0x14f82au, 0x151ac3u, 0x15381du, 0x15544eu, 0x155926u, 0x1564b2u,
        0x15e1a8u, 0x160ea3u, 0x162b38u, 0x172196u, 0x178307u, 0x178865u,
        0x17d608u, 0x1833e1u, 0x18a674u, 0x18aa66u, 0x18c237u, 0x18de12u,
        0x18fb04u, 0x1941d5u, 0x194569u, 0x19a89au, 0x19f444u, 0x1a1157u,
        0x1a61b8u, 0x1a874cu, 0x1aadc0u, 0x1ad262u, 0x1b0b19u, 0x1b0e86u,
        0x1b3390u, 0x1b50a5u, 0x1b7803u, 0x1bc350u, 0x1c09b5u, 0x1c13acu,
        0x1c2789u, 0x1c2791u, 0x1c43f0u, 0x1c4659u, 0x1c4a8eu, 0x1c92d8u,
        0x1d101fu, 0x1d8d42u, 0x1e0b4au, 0x1e1c38u, 0x1e80e3u, 0x1ee214u,
        0x1f2503u, 0x1f6c04u, 0x2015f3u, 0x202e75u, 0x203778u, 0x20792du,
        0x208f1du, 0x20a2fau, 0x20fe48u, 0x212e8bu, 0x215f82u, 0x2170eau,
        0x21c2c7u, 0x21f854u, 0x2208fbu, 0x22b171u, 0x230753u, 0x233316u,
        0x233c0eu, 0x237491u, 0x23991au, 0x23cca4u, 0x23e942u, 0x2416cdu,
        0x242557u, 0x245267u, 0x246ea4u, 0x2487acu, 0x24b887u, 0x251e38u,
        0x253235u, 0x2547c1u, 0x2596d0u, 0x259a62u, 0x25a549u, 0x25b09au,
        0x25c0b5u, 0x262cc3u, 0x265436u, 0x266568u, 0x268e2au, 0x26c3c4u,
        0x26d90cu, 0x270167u, 0x27249cu, 0x28349bu, 0x28466eu, 0x284d87u,
        0x285c3cu, 0x2898aeu, 0x289d62u, 0x28a78au, 0x28e4b1u, 0x2919d4u,
        0x29624du, 0x29e116u, 0x2a02bdu, 0x2a32cau, 0x2a3925u, 0x2a4963u,
        0x2aad21u, 0x2ac1e8u, 0x2b6708u, 0x2b885cu, 0x2b9407u, 0x2bb8c0u,
        0x2c2b32u, 0x2c58c6u, 0x2c5a51u, 0x2c819bu, 0x2c91e4u, 0x2d014fu,
        0x2d1e14u, 0x2d2989u, 0x2d4958u, 0x2dea08u, 0x2e2ad0u, 0x2e6245u,
        0x2ecc88u, 0x2ed092u, 0x2f42c2u, 0x2f5320u, 0x2fa260u, 0x30497au,
        0x306393u, 0x30932bu, 0x30c49eu, 0x30e21eu, 0x30f134u, 0x311ca9u,
        0x318a2du, 0x31a5c4u, 0x31c730u, 0x31ca85u, 0x32156cu, 0x321f06u,
        0x324e98u, 0x329991u, 0x32e243u, 0x33223au, 0x332da0u, 0x33411du,
        0x343d82u, 0x3482f4u, 0x34f502u, 0x3508d6u, 0x353348u, 0x356861u,
        0x35b850u, 0x363039u, 0x36408fu, 0x364954u, 0x3652a2u, 0x3670c4u,
        0x368459u, 0x378a11u, 0x381cd2u, 0x382e0bu, 0x384b64u, 0x38c4d4u,
        0x38cc49u, 0x38d0a6u, 0x395341u, 0x398833u, 0x39912cu, 0x3a20cdu,
        0x3a9215u, 0x3aa82cu, 0x3b2470u, 0x3b5182u, 0x3c11aau, 0x3c2427u,
        0x3c7818u, 0x3cd501u, 0x3ce141u, 0x3d06a2u, 0x3d0c4cu, 0x3e1512u,
        0x3e1644u,
    };
    for (const std::uint32_t mask : kTenPointCover) {
        std::array<std::size_t, kBodyCount> selected{};
        std::size_t count = 0;
        for (std::size_t index = 0; index < kPointCount; ++index) {
            if ((mask & (std::uint32_t{1} << index)) != 0) {
                selected[count++] = index;
            }
        }
        Chart synthetic{
            ChartRequest{0.0, 0.0, 0.0,
                         GeoLocation{0.0, 0.0}},
            EarthOrientation{}, Angles{}, HouseCusps{},
            {}, {}};
        for (std::size_t slot = 0; slot < kBodyCount; ++slot) {
            synthetic.bodies[slot].body = kBodyOrder[slot];
            synthetic.bodies[slot].ecliptic.longitude_deg =
                longitudes[selected[slot]];
        }
        const auto found =
            aspect_patterns(synthetic, subset_options);
        if (!found) {
            return std::unexpected(
                "aspect patterns with house cusps: " +
                found.error());
        }
        for (const auto& pattern : found->patterns) {
            if (pattern.kind == AspectPatternKind::Stellium) {
                continue;
            }
            append_house_member_pattern(
                collected,
                with_house_members(pattern, selected));
        }
    }
    std::array<std::vector<std::size_t>, 12> sign_groups{};
    for (std::size_t index = 0; index < kPointCount; ++index) {
        const std::size_t sign =
            static_cast<std::size_t>(longitudes[index] / 30.0);
        if (sign < sign_groups.size()) {
            sign_groups[sign].push_back(index);
        }
    }
    for (std::size_t sign = 0; sign < sign_groups.size(); ++sign) {
        auto& group = sign_groups[sign];
        if (group.size() < options.min_stellium_bodies) {
            continue;
        }
        std::sort(group.begin(), group.end());
        AspectPatternWithHouseCusps pattern;
        pattern.kind = AspectPatternKind::Stellium;
        pattern.sign = static_cast<ZodiacSign>(sign);
        for (const std::size_t index : group) {
            pattern.points.push_back(
                static_cast<AspectPatternHouseMember>(index));
        }
        append_house_member_pattern(collected, std::move(pattern));
    }
    std::sort(
        collected.begin(), collected.end(),
        [](const AspectPatternWithHouseCusps& left,
           const AspectPatternWithHouseCusps& right) {
            if (left.kind != right.kind) {
                return left.kind < right.kind;
            }
            if (left.sign != right.sign) {
                return left.sign < right.sign;
            }
            return std::lexicographical_compare(
                left.points.begin(), left.points.end(),
                right.points.begin(), right.points.end(),
                [](AspectPatternHouseMember a,
                   AspectPatternHouseMember b) {
                    return static_cast<unsigned>(a) <
                           static_cast<unsigned>(b);
                });
        });
    result.patterns = std::move(collected);
    return result;
}

namespace {

[[nodiscard]] AspectPatternWithHermeticLots
with_lot_members(const AspectPattern& pattern,
                 const std::array<std::size_t, kBodyCount>& selected) {
    AspectPatternWithHermeticLots mapped;
    mapped.kind = pattern.kind;
    mapped.sign = pattern.sign;
    mapped.points.reserve(pattern.bodies.size());
    for (const Body body : pattern.bodies) {
        std::size_t slot = 0;
        while (slot < kBodyCount && kBodyOrder[slot] != body) {
            ++slot;
        }
        if (slot < kBodyCount) {
            mapped.points.push_back(
                static_cast<AspectPatternLotMember>(selected[slot]));
        }
    }
    return mapped;
}

void append_lot_member_pattern(
    std::vector<AspectPatternWithHermeticLots>& collected,
    AspectPatternWithHermeticLots pattern) {
    const auto less_member = [](AspectPatternLotMember left,
                                AspectPatternLotMember right) {
        return static_cast<unsigned>(left) <
               static_cast<unsigned>(right);
    };
    for (const auto& existing : collected) {
        if (existing.kind != pattern.kind ||
            existing.sign != pattern.sign ||
            existing.points.size() != pattern.points.size()) {
            continue;
        }
        auto left = existing.points;
        auto right = pattern.points;
        std::sort(left.begin(), left.end(), less_member);
        std::sort(right.begin(), right.end(), less_member);
        if (left == right) {
            return;
        }
    }
    collected.push_back(std::move(pattern));
}

}  // namespace

std::expected<AspectPatternWithHermeticLotsSet, std::string>
aspect_patterns_with_hermetic_lots(
    const Chart& chart,
    const AspectPatternOptions& options) {
    const auto valid_orb = [](double orb) {
        return std::isfinite(orb) && orb >= 0.0;
    };
    if (!valid_orb(options.sextile_orb_deg) ||
        !valid_orb(options.square_orb_deg) ||
        !valid_orb(options.trine_orb_deg) ||
        !valid_orb(options.opposition_orb_deg) ||
        !valid_orb(options.quincunx_orb_deg) ||
        !valid_orb(options.sesquiquadrate_orb_deg) ||
        (options.quintile_orb_deg &&
         !valid_orb(*options.quintile_orb_deg)) ||
        (options.biquintile_orb_deg &&
         !valid_orb(*options.biquintile_orb_deg)) ||
        (options.septile_orb_deg &&
         !valid_orb(*options.septile_orb_deg)) ||
        !valid_orb(options.semisextile_orb_deg) ||
        !valid_orb(options.semisquare_orb_deg)) {
        return std::unexpected(
            "aspect patterns with hermetic lots: orbs must be "
            "finite and non-negative");
    }
    constexpr std::size_t kLotCount = 7;
    constexpr std::size_t kPointCount = kBodyCount + kLotCount;
    if (options.min_stellium_bodies < 3 ||
        options.min_stellium_bodies > kPointCount) {
        return std::unexpected(
            "aspect patterns with hermetic lots: "
            "min_stellium_bodies must be between 3 and 17");
    }
    std::array<double, kPointCount> longitudes{};
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const double longitude =
            chart.bodies[index].ecliptic.longitude_deg;
        if (!std::isfinite(longitude)) {
            return std::unexpected(
                "aspect patterns with hermetic lots require "
                "finite body longitudes");
        }
        const double normalized = normalize_degrees(longitude);
        longitudes[index] =
            normalized >= 360.0 ? 0.0 : normalized;
    }
    const auto lots = hermetic_lots(chart);
    if (!lots) {
        return std::unexpected(
            "aspect patterns with hermetic lots: " +
            lots.error());
    }
    for (std::size_t index = 0; index < kLotCount; ++index) {
        const double longitude =
            lots->positions[index].longitude_deg;
        if (!std::isfinite(longitude)) {
            return std::unexpected(
                "aspect patterns with hermetic lots require "
                "finite Hermetic lot longitudes");
        }
        const double normalized = normalize_degrees(longitude);
        longitudes[kBodyCount + index] =
            normalized >= 360.0 ? 0.0 : normalized;
    }

    AspectPatternWithHermeticLotsSet result;
    result.options = options;
    result.point_count = kPointCount;
    result.day_chart = lots->day_chart;
    std::vector<AspectPatternWithHermeticLots> collected;
    AspectPatternOptions subset_options = options;
    subset_options.min_stellium_bodies = 10;
    // 17 点中除星群外的格局至多 5 个成员。以下 66 个 10 点子集覆盖全部
    // C(17,5)=6188 个 5 点子集（离线生成并验证覆盖），因此每个非星群格局
    // 必被某个子集检出；随后映射成员并去重。
    static constexpr std::array<std::uint32_t, 66> kTenPointCover = {
        0x3ffu, 0x21ffu, 0x2fe3u, 0x39eeu, 0x4c7fu, 0x4fdau,
        0x5f3au, 0x6db5u, 0x72deu, 0x7aadu, 0x7b47u, 0x7dccu,
        0x8d9fu, 0x8eeeu, 0x9addu, 0xb47bu, 0xb7c5u, 0xb979u,
        0xbf16u, 0xcf55u, 0xd4e7u, 0xd769u, 0xd9e3u, 0xe766u,
        0xe7b8u, 0xe8fcu, 0xeb27u, 0xf29bu, 0xfc0fu, 0x11d2fu,
        0x11ecbu, 0x1275du, 0x133aeu, 0x13a37u, 0x13df0u, 0x146beu,
        0x157d1u, 0x158fau, 0x1595du, 0x15ee4u, 0x16379u, 0x165cbu,
        0x16e96u, 0x17627u, 0x1766cu, 0x194bdu, 0x195d6u, 0x19af4u,
        0x1a8d7u, 0x1a9ecu, 0x1ab5au, 0x1af29u, 0x1b19bu, 0x1b267u,
        0x1b61eu, 0x1c16fu, 0x1c673u, 0x1c787u, 0x1c9b3u, 0x1db8cu,
        0x1dc35u, 0x1eae1u, 0x1ed2au, 0x1f136u, 0x1fc58u, 0x1fca2u,
    };
    for (const std::uint32_t mask : kTenPointCover) {
        std::array<std::size_t, kBodyCount> selected{};
        std::size_t count = 0;
        for (std::size_t index = 0; index < kPointCount; ++index) {
            if ((mask & (std::uint32_t{1} << index)) != 0) {
                selected[count++] = index;
            }
        }
        Chart synthetic{
            ChartRequest{0.0, 0.0, 0.0,
                         GeoLocation{0.0, 0.0}},
            EarthOrientation{}, Angles{}, HouseCusps{},
            {}, {}};
        for (std::size_t slot = 0; slot < kBodyCount; ++slot) {
            synthetic.bodies[slot].body = kBodyOrder[slot];
            synthetic.bodies[slot].ecliptic.longitude_deg =
                longitudes[selected[slot]];
        }
        const auto found =
            aspect_patterns(synthetic, subset_options);
        if (!found) {
            return std::unexpected(
                "aspect patterns with hermetic lots: " +
                found.error());
        }
        for (const auto& pattern : found->patterns) {
            if (pattern.kind == AspectPatternKind::Stellium) {
                continue;
            }
            append_lot_member_pattern(
                collected,
                with_lot_members(pattern, selected));
        }
    }
    std::array<std::vector<std::size_t>, 12> sign_groups{};
    for (std::size_t index = 0; index < kPointCount; ++index) {
        const std::size_t sign =
            static_cast<std::size_t>(longitudes[index] / 30.0);
        if (sign < sign_groups.size()) {
            sign_groups[sign].push_back(index);
        }
    }
    for (std::size_t sign = 0; sign < sign_groups.size(); ++sign) {
        auto& group = sign_groups[sign];
        if (group.size() < options.min_stellium_bodies) {
            continue;
        }
        std::sort(group.begin(), group.end());
        AspectPatternWithHermeticLots pattern;
        pattern.kind = AspectPatternKind::Stellium;
        pattern.sign = static_cast<ZodiacSign>(sign);
        for (const std::size_t index : group) {
            pattern.points.push_back(
                static_cast<AspectPatternLotMember>(index));
        }
        append_lot_member_pattern(collected, std::move(pattern));
    }
    std::sort(
        collected.begin(), collected.end(),
        [](const AspectPatternWithHermeticLots& left,
           const AspectPatternWithHermeticLots& right) {
            if (left.kind != right.kind) {
                return left.kind < right.kind;
            }
            if (left.sign != right.sign) {
                return left.sign < right.sign;
            }
            return std::lexicographical_compare(
                left.points.begin(), left.points.end(),
                right.points.begin(), right.points.end(),
                [](AspectPatternLotMember a,
                   AspectPatternLotMember b) {
                    return static_cast<unsigned>(a) <
                           static_cast<unsigned>(b);
                });
        });
    result.patterns = std::move(collected);
    return result;
}

namespace {

[[nodiscard]] AspectPatternWithAuxiliaryPoints
with_auxiliary_point_members(
    const AspectPattern& pattern,
    const std::array<std::size_t, kBodyCount>& selected) {
    AspectPatternWithAuxiliaryPoints mapped;
    mapped.kind = pattern.kind;
    mapped.sign = pattern.sign;
    mapped.points.reserve(pattern.bodies.size());
    for (const Body body : pattern.bodies) {
        std::size_t slot = 0;
        while (slot < kBodyCount && kBodyOrder[slot] != body) {
            ++slot;
        }
        if (slot < kBodyCount) {
            mapped.points.push_back(
                static_cast<AspectPatternAuxiliaryPointMember>(
                    selected[slot]));
        }
    }
    return mapped;
}

void append_auxiliary_point_pattern(
    std::vector<AspectPatternWithAuxiliaryPoints>& collected,
    AspectPatternWithAuxiliaryPoints pattern) {
    const auto less_member =
        [](AspectPatternAuxiliaryPointMember left,
           AspectPatternAuxiliaryPointMember right) {
            return static_cast<unsigned>(left) <
                   static_cast<unsigned>(right);
        };
    for (const auto& existing : collected) {
        if (existing.kind != pattern.kind ||
            existing.sign != pattern.sign ||
            existing.points.size() != pattern.points.size()) {
            continue;
        }
        auto left = existing.points;
        auto right = pattern.points;
        std::sort(left.begin(), left.end(), less_member);
        std::sort(right.begin(), right.end(), less_member);
        if (left == right) {
            return;
        }
    }
    collected.push_back(std::move(pattern));
}

}  // namespace

std::expected<AspectPatternWithAuxiliaryPointsSet, std::string>
aspect_patterns_with_auxiliary_points(
    const Chart& chart,
    const AspectPatternOptions& options) {
    const auto valid_orb = [](double orb) {
        return std::isfinite(orb) && orb >= 0.0;
    };
    if (!valid_orb(options.sextile_orb_deg) ||
        !valid_orb(options.square_orb_deg) ||
        !valid_orb(options.trine_orb_deg) ||
        !valid_orb(options.opposition_orb_deg) ||
        !valid_orb(options.quincunx_orb_deg) ||
        !valid_orb(options.sesquiquadrate_orb_deg) ||
        (options.quintile_orb_deg &&
         !valid_orb(*options.quintile_orb_deg)) ||
        (options.biquintile_orb_deg &&
         !valid_orb(*options.biquintile_orb_deg)) ||
        (options.septile_orb_deg &&
         !valid_orb(*options.septile_orb_deg)) ||
        !valid_orb(options.semisextile_orb_deg) ||
        !valid_orb(options.semisquare_orb_deg)) {
        return std::unexpected(
            "aspect patterns with auxiliary points: orbs must "
            "be finite and non-negative");
    }
    constexpr std::size_t kAuxiliaryCount = 4;
    constexpr std::size_t kPointCount =
        kBodyCount + kAuxiliaryCount;
    if (options.min_stellium_bodies < 3 ||
        options.min_stellium_bodies > kPointCount) {
        return std::unexpected(
            "aspect patterns with auxiliary points: "
            "min_stellium_bodies must be between 3 and 14");
    }
    std::array<double, kPointCount> longitudes{};
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const double longitude =
            chart.bodies[index].ecliptic.longitude_deg;
        if (!std::isfinite(longitude)) {
            return std::unexpected(
                "aspect patterns with auxiliary points require "
                "finite body longitudes");
        }
        const double normalized = normalize_degrees(longitude);
        longitudes[index] =
            normalized >= 360.0 ? 0.0 : normalized;
    }
    const auto points = auxiliary_points(chart);
    if (!points) {
        return std::unexpected(
            "aspect patterns with auxiliary points: " +
            points.error());
    }
    for (std::size_t index = 0; index < kAuxiliaryCount;
         ++index) {
        const double longitude =
            points->positions[index].longitude_deg;
        if (!std::isfinite(longitude)) {
            return std::unexpected(
                "aspect patterns with auxiliary points require "
                "finite auxiliary point longitudes");
        }
        const double normalized = normalize_degrees(longitude);
        longitudes[kBodyCount + index] =
            normalized >= 360.0 ? 0.0 : normalized;
    }

    AspectPatternWithAuxiliaryPointsSet result;
    result.options = options;
    result.point_count = kPointCount;
    result.local_sidereal_deg = points->local_sidereal_deg;
    result.true_obliquity_deg = points->true_obliquity_deg;
    result.latitude_deg = points->latitude_deg;
    std::vector<AspectPatternWithAuxiliaryPoints> collected;
    AspectPatternOptions subset_options = options;
    subset_options.min_stellium_bodies = 10;
    // 14 点中除星群外的格局至多 5 个成员。以下 22 个 10 点子集覆盖全部
    // C(14,5)=2002 个 5 点子集（离线生成并验证覆盖），因此每个非星群格局
    // 必被某个子集检出；随后映射成员并去重。
    static constexpr std::array<std::uint32_t, 22> kTenPointCover = {
        0x3ffu, 0xfafu, 0xfbbu, 0x1777u, 0x1b5fu, 0x1dfcu,
        0x1ee7u, 0x2d7du, 0x2dbeu, 0x2e7bu, 0x2eddu, 0x2f76u,
        0x35d7u, 0x35ebu, 0x36afu, 0x376eu, 0x39e7u, 0x3afau,
        0x3bb5u, 0x3c3fu, 0x3f99u, 0x3fc3u,
    };
    for (const std::uint32_t mask : kTenPointCover) {
        std::array<std::size_t, kBodyCount> selected{};
        std::size_t count = 0;
        for (std::size_t index = 0; index < kPointCount; ++index) {
            if ((mask & (std::uint32_t{1} << index)) != 0) {
                selected[count++] = index;
            }
        }
        Chart synthetic{
            ChartRequest{0.0, 0.0, 0.0,
                         GeoLocation{0.0, 0.0}},
            EarthOrientation{}, Angles{}, HouseCusps{},
            {}, {}};
        for (std::size_t slot = 0; slot < kBodyCount; ++slot) {
            synthetic.bodies[slot].body = kBodyOrder[slot];
            synthetic.bodies[slot].ecliptic.longitude_deg =
                longitudes[selected[slot]];
        }
        const auto found =
            aspect_patterns(synthetic, subset_options);
        if (!found) {
            return std::unexpected(
                "aspect patterns with auxiliary points: " +
                found.error());
        }
        for (const auto& pattern : found->patterns) {
            if (pattern.kind == AspectPatternKind::Stellium) {
                continue;
            }
            append_auxiliary_point_pattern(
                collected,
                with_auxiliary_point_members(pattern, selected));
        }
    }
    std::array<std::vector<std::size_t>, 12> sign_groups{};
    for (std::size_t index = 0; index < kPointCount; ++index) {
        const std::size_t sign =
            static_cast<std::size_t>(longitudes[index] / 30.0);
        if (sign < sign_groups.size()) {
            sign_groups[sign].push_back(index);
        }
    }
    for (std::size_t sign = 0; sign < sign_groups.size(); ++sign) {
        auto& group = sign_groups[sign];
        if (group.size() < options.min_stellium_bodies) {
            continue;
        }
        std::sort(group.begin(), group.end());
        AspectPatternWithAuxiliaryPoints pattern;
        pattern.kind = AspectPatternKind::Stellium;
        pattern.sign = static_cast<ZodiacSign>(sign);
        for (const std::size_t index : group) {
            pattern.points.push_back(
                static_cast<
                    AspectPatternAuxiliaryPointMember>(index));
        }
        append_auxiliary_point_pattern(collected, std::move(pattern));
    }
    std::sort(
        collected.begin(), collected.end(),
        [](const AspectPatternWithAuxiliaryPoints& left,
           const AspectPatternWithAuxiliaryPoints& right) {
            if (left.kind != right.kind) {
                return left.kind < right.kind;
            }
            if (left.sign != right.sign) {
                return left.sign < right.sign;
            }
            return std::lexicographical_compare(
                left.points.begin(), left.points.end(),
                right.points.begin(), right.points.end(),
                [](AspectPatternAuxiliaryPointMember a,
                   AspectPatternAuxiliaryPointMember b) {
                    return static_cast<unsigned>(a) <
                           static_cast<unsigned>(b);
                });
        });
    result.patterns = std::move(collected);
    return result;
}

std::expected<AuxiliaryPointSet, std::string>
auxiliary_points(const Chart& chart) {
    const double gast = chart.orientation.gast_deg;
    if (!std::isfinite(gast)) {
        return std::unexpected(
            "auxiliary point gast must be finite");
    }
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    if (!valid_obliquity(obliquity)) {
        return std::unexpected(
            "auxiliary point true obliquity must be in "
            "(0, 90) degrees");
    }
    const GeoLocation& location = chart.request.location;
    if (!std::isfinite(location.latitude_deg)) {
        return std::unexpected(
            "auxiliary point latitude must be finite");
    }
    if (!valid_latitude(location.latitude_deg)) {
        return std::unexpected(
            "auxiliary point latitude must be in "
            "(-90, 90) degrees");
    }
    if (!std::isfinite(location.longitude_deg)) {
        return std::unexpected(
            "auxiliary point longitude must be finite");
    }
    for (const double cusp : chart.houses.cusp_longitudes_deg) {
        if (!std::isfinite(cusp)) {
            return std::unexpected(
                "auxiliary point house cusps must be finite");
        }
    }

    const double lst = local_apparent_sidereal_time_deg(
        gast, location);
    const auto equatorial = angles(lst, obliquity, 0.0);
    if (!equatorial) {
        return std::unexpected(
            "auxiliary east point: " + equatorial.error());
    }
    const double east = equatorial->ascendant_deg;
    const double west = normalize_degrees(east + 180.0);

    // 主垂圈：过天顶（Z）、东点（E）与天底的大圆。它与黄道的两个交点
    // 里，取西侧那个（R·E < 0）为宿命点。用向量求交，避免赤道处
    // 正切项奇异。
    const double theta = lst * kPi / 180.0;
    const double eps = obliquity * kPi / 180.0;
    const double phi =
        location.latitude_deg * kPi / 180.0;
    const double sin_theta = std::sin(theta);
    const double cos_theta = std::cos(theta);
    const double sin_eps = std::sin(eps);
    const double cos_eps = std::cos(eps);
    const double sin_phi = std::sin(phi);
    const double cos_phi = std::cos(phi);

    // E = (-sinθ, cosθ, 0)
    // Z = (cosφ cosθ, cosφ sinθ, sinφ)
    // N = Z × E = (-sinφ cosθ, -sinφ sinθ, cosφ)（地平圈北点）
    // K = (0, -sinε, cosε)（黄道极）
    // R = normalize(K × N)，即主垂圈与黄道的交点对。
    double r_x = -sin_eps * cos_phi +
                 cos_eps * sin_phi * sin_theta;
    double r_y = -cos_eps * sin_phi * cos_theta;
    double r_z = -sin_eps * sin_phi * cos_theta;
    const double length =
        std::sqrt(r_x * r_x + r_y * r_y + r_z * r_z);
    if (!std::isfinite(length) || length <= 0.0) {
        return std::unexpected(
            "auxiliary vertex has no defined intersection");
    }
    r_x /= length;
    r_y /= length;
    r_z /= length;
    const double east_component =
        r_x * (-sin_theta) + r_y * cos_theta;
    if (std::abs(east_component) <= 1e-12) {
        return std::unexpected(
            "auxiliary vertex is indeterminate at the "
            "zenith or nadir");
    }
    if (east_component > 0.0) {
        r_x = -r_x;
        r_y = -r_y;
        r_z = -r_z;
    }
    const double ecliptic_x = r_x;
    const double ecliptic_y =
        r_y * cos_eps + r_z * sin_eps;
    const double vertex = normalize_degrees(
        std::atan2(ecliptic_y, ecliptic_x) * 180.0 / kPi);
    const double anti_vertex =
        normalize_degrees(vertex + 180.0);

    constexpr std::array<AuxiliaryPointKind, 4> kKinds = {
        AuxiliaryPointKind::Vertex,
        AuxiliaryPointKind::AntiVertex,
        AuxiliaryPointKind::EastPoint,
        AuxiliaryPointKind::WestPoint,
    };
    constexpr std::array<const char*, 4> kLabels = {
        "vertex", "anti-vertex", "east point", "west point",
    };
    const std::array<double, 4> longitudes = {
        vertex, anti_vertex, east, west,
    };
    AuxiliaryPointSet result;
    result.local_sidereal_deg = lst;
    result.true_obliquity_deg = obliquity;
    result.latitude_deg = location.latitude_deg;
    for (std::size_t index = 0; index < kKinds.size(); ++index) {
        const AuxiliaryPointKind kind = kKinds[index];
        const double longitude = longitudes[index];
        const auto zodiac = zodiac_position(longitude);
        if (!zodiac) {
            return std::unexpected(std::string(kLabels[index]) +
                                   " zodiac: " + zodiac.error());
        }
        const auto house =
            house_of_longitude(chart.houses, longitude);
        if (!house) {
            return std::unexpected(std::string(kLabels[index]) +
                                   " house: " + house.error());
        }
        result.positions[index] = AuxiliaryPointPosition{
            kind, longitude, *zodiac, *house};
    }
    return result;
}

std::expected<TransitChart, std::string> build_transit_chart(
    const EphemerisProvider& provider, const Chart& natal,
    double transit_jd_tdb, const TransitOptions& options) {
    if (!std::isfinite(transit_jd_tdb)) {
        return std::unexpected("transit_jd_tdb must be finite");
    }
    if (const auto valid = validate_aspect_orbs(options.aspect_orbs);
        !valid) {
        return std::unexpected(valid.error());
    }
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        if (!std::isfinite(
                natal.bodies[index].ecliptic.longitude_deg)) {
            return std::unexpected(
                std::string("natal ") +
                std::string(qizheng::body_name(kBodyOrder[index])) +
                " longitude must be finite");
        }
    }
    for (const double cusp : natal.houses.cusp_longitudes_deg) {
        if (!std::isfinite(cusp)) {
            return std::unexpected(
                "natal house cusps must be finite");
        }
    }

    TransitChart transit;
    transit.jd_tdb = transit_jd_tdb;
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const auto position = compute_body_position(
            provider, body, transit_jd_tdb, natal.houses);
        if (!position) {
            return std::unexpected("transit " + position.error());
        }
        TransitBodyPosition row;
        row.body = position->body;
        row.ecliptic = position->ecliptic;
        row.zodiac = position->zodiac;
        row.longitude_speed_deg_per_day =
            position->longitude_speed_deg_per_day;
        row.retrograde = position->retrograde;
        row.natal_house = position->house;
        transit.bodies[index] = row;
    }
    for (std::size_t transit_index = 0;
         transit_index < kBodyCount; ++transit_index) {
        for (std::size_t natal_index = 0; natal_index < kBodyCount;
             ++natal_index) {
            const auto match = match_aspect(
                transit.bodies[transit_index].ecliptic.longitude_deg,
                natal.bodies[natal_index].ecliptic.longitude_deg,
                options.aspect_orbs);
            if (match) {
                transit.aspects.push_back(TransitAspect{
                    kBodyOrder[transit_index],
                    kBodyOrder[natal_index],
                    match->kind,
                    match->exact_angle_deg,
                    match->separation_deg,
                    match->orb_deg,
                });
            }
        }
    }
    return transit;
}

std::expected<std::vector<TransitAspectEvent>, std::string>
find_transit_aspects(const EphemerisProvider& provider,
                     const Chart& natal, Body transit_body,
                     double start_jd_tdb, double end_jd_tdb,
                     const TransitSearchOptions& options) {
    if (!std::isfinite(start_jd_tdb) ||
        !std::isfinite(end_jd_tdb)) {
        return std::unexpected(
            "transit search range must be finite");
    }
    if (end_jd_tdb < start_jd_tdb) {
        return std::unexpected(
            "transit search end must not precede start");
    }
    if (!std::isfinite(options.step_days) ||
        options.step_days <= 0.0) {
        return std::unexpected(
            "transit search step_days must be positive and finite");
    }
    if (options.step_days > 1.0) {
        return std::unexpected(
            "transit search step_days must be at most 1.0");
    }
    if (options.max_events == 0) {
        return std::unexpected(
            "transit search max_events must be positive");
    }
    if (const auto valid = validate_aspect_orbs(options.aspect_orbs);
        !valid) {
        return std::unexpected(valid.error());
    }
    if (std::find(kBodyOrder.begin(), kBodyOrder.end(),
                  transit_body) == kBodyOrder.end()) {
        return std::unexpected(
            "transit search body must be one of the ten major bodies");
    }
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        if (!std::isfinite(
                natal.bodies[index].ecliptic.longitude_deg)) {
            return std::unexpected(
                std::string("natal ") +
                std::string(qizheng::body_name(kBodyOrder[index])) +
                " longitude must be finite");
        }
    }

    struct SearchTarget {
        double target_deg = 0.0;
        double exact_angle_deg = 0.0;
        AspectKind kind = AspectKind::Conjunction;
        std::size_t natal_index = 0;
    };
    std::vector<SearchTarget> targets;
    targets.reserve(kBodyCount * 8);
    for (std::size_t natal_index = 0;
         natal_index < kBodyCount; ++natal_index) {
        const double natal_longitude = normalize_degrees(
            natal.bodies[natal_index].ecliptic.longitude_deg);
        for (const auto& [kind, exact] : kAspects) {
            if (!aspect_orb(options.aspect_orbs, kind)) {
                continue;
            }
            targets.push_back(SearchTarget{
                normalize_degrees(natal_longitude + exact), exact,
                kind, natal_index});
            if (exact > 0.0 && exact < 180.0) {
                targets.push_back(SearchTarget{
                    normalize_degrees(natal_longitude - exact), exact,
                    kind, natal_index});
            }
        }
    }

    const auto longitude_at =
        [&](double jd_tdb)
        -> std::expected<double, std::string> {
        const auto position = provider.apparent_geocentric_ecliptic(
            transit_body, jd_tdb);
        if (!position) {
            return std::unexpected(
                std::string("transit search ") +
                std::string(qizheng::body_name(transit_body)) +
                " position: " + position.error());
        }
        if (!std::isfinite(position->longitude_deg)) {
            return std::unexpected(
                std::string("transit search ") +
                std::string(qizheng::body_name(transit_body)) +
                " returned a non-finite longitude");
        }
        return normalize_degrees(position->longitude_deg);
    };

    std::vector<TransitAspectEvent> raw;
    const auto add_event =
        [&](double jd_tdb, const SearchTarget& target,
            double transit_longitude)
        -> std::expected<void, std::string> {
        const Body natal_body = kBodyOrder[target.natal_index];
        for (const TransitAspectEvent& existing : raw) {
            if (existing.natal_body == natal_body &&
                existing.kind == target.kind &&
                std::abs(existing.jd_tdb - jd_tdb) <= 1e-5) {
                return {};
            }
        }
        if (raw.size() >= options.max_events) {
            return std::unexpected(
                "transit search exceeded max_events");
        }
        const double natal_longitude =
            natal.bodies[target.natal_index].ecliptic.longitude_deg;
        const double separation = std::abs(std::remainder(
            transit_longitude - natal_longitude, 360.0));
        raw.push_back(TransitAspectEvent{
            jd_tdb, transit_body, natal_body, target.kind,
            target.exact_angle_deg, transit_longitude, separation,
            std::abs(separation - target.exact_angle_deg)});
        return {};
    };

    const auto start_longitude = longitude_at(start_jd_tdb);
    if (!start_longitude) {
        return std::unexpected(start_longitude.error());
    }
    for (const SearchTarget& target : targets) {
        if (std::abs(std::remainder(
                *start_longitude - target.target_deg, 360.0)) <= 1e-9) {
            const auto added =
                add_event(start_jd_tdb, target, *start_longitude);
            if (!added) {
                return std::unexpected(added.error());
            }
        }
    }

    double previous_jd = start_jd_tdb;
    double previous_longitude = *start_longitude;
    double unwrapped = *start_longitude;
    const double span = end_jd_tdb - start_jd_tdb;
    const std::size_t steps = span <= 0.0
                                  ? 0
                                  : static_cast<std::size_t>(
                                        std::ceil(span /
                                                  options.step_days));
    for (std::size_t step = 1; step <= steps; ++step) {
        const double current_jd =
            step == steps
                ? end_jd_tdb
                : std::min(end_jd_tdb,
                           start_jd_tdb +
                               options.step_days *
                                   static_cast<double>(step));
        const auto current_longitude = longitude_at(current_jd);
        if (!current_longitude) {
            return std::unexpected(current_longitude.error());
        }
        const double delta = std::remainder(
            *current_longitude - previous_longitude, 360.0);
        if (std::abs(delta) >= 180.0) {
            return std::unexpected(
                "transit search step_days is too large for an angular step of 180 degrees or more");
        }
        const double next_unwrapped = unwrapped + delta;
        for (const SearchTarget& target : targets) {
            const double g_previous =
                (unwrapped - target.target_deg) / 360.0;
            const double g_current =
                (next_unwrapped - target.target_deg) / 360.0;
            const double low = std::min(g_previous, g_current);
            const double high = std::max(g_previous, g_current);
            const long long first_crossing =
                static_cast<long long>(std::ceil(low - 1e-12));
            const long long last_crossing =
                static_cast<long long>(std::floor(high + 1e-12));
            for (long long crossing = first_crossing;
                 crossing <= last_crossing; ++crossing) {
                const double crossing_value =
                    static_cast<double>(crossing);
                const double h_previous =
                    g_previous - crossing_value;
                const double h_current = g_current - crossing_value;
                double root_jd = current_jd;
                if (std::abs(h_previous) <= 1e-12) {
                    root_jd = previous_jd;
                } else if (std::abs(h_current) <= 1e-12) {
                    root_jd = current_jd;
                } else if ((h_previous > 0.0) == (h_current > 0.0)) {
                    continue;
                } else {
                    double low_jd = previous_jd;
                    double high_jd = current_jd;
                    double low_h = h_previous;
                    bool converged = false;
                    for (int iteration = 0; iteration < 64;
                         ++iteration) {
                        const double middle_jd =
                            0.5 * (low_jd + high_jd);
                        const auto middle_longitude =
                            longitude_at(middle_jd);
                        if (!middle_longitude) {
                            return std::unexpected(
                                middle_longitude.error());
                        }
                        const double middle_unwrapped =
                            unwrapped + std::remainder(
                                            *middle_longitude -
                                                previous_longitude,
                                            360.0);
                        const double middle_h =
                            (middle_unwrapped -
                             target.target_deg) /
                                360.0 -
                            crossing_value;
                        if (std::abs(middle_h) <= 1e-10) {
                            root_jd = middle_jd;
                            converged = true;
                            break;
                        }
                        if ((low_h > 0.0) == (middle_h > 0.0)) {
                            low_jd = middle_jd;
                            low_h = middle_h;
                        } else {
                            high_jd = middle_jd;
                        }
                        if (high_jd - low_jd <= 1e-6) {
                            root_jd = 0.5 * (low_jd + high_jd);
                            converged = true;
                            break;
                        }
                    }
                    if (!converged) {
                        root_jd = 0.5 * (low_jd + high_jd);
                    }
                }
                const auto root_longitude = longitude_at(root_jd);
                if (!root_longitude) {
                    return std::unexpected(root_longitude.error());
                }
                const auto added =
                    add_event(root_jd, target, *root_longitude);
                if (!added) {
                    return std::unexpected(added.error());
                }
            }
        }
        previous_jd = current_jd;
        previous_longitude = *current_longitude;
        unwrapped = next_unwrapped;
    }

    std::vector<TransitAspectEvent> unique_events;
    unique_events.reserve(raw.size());
    for (const TransitAspectEvent& event : raw) {
        bool duplicate = false;
        for (const TransitAspectEvent& kept : unique_events) {
            if (kept.natal_body == event.natal_body &&
                kept.kind == event.kind &&
                std::abs(kept.jd_tdb - event.jd_tdb) <= 1e-5) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate) {
            unique_events.push_back(event);
        }
    }
    std::sort(unique_events.begin(), unique_events.end(),
              [](const TransitAspectEvent& first,
                 const TransitAspectEvent& second) {
                  if (first.jd_tdb != second.jd_tdb) {
                      return first.jd_tdb < second.jd_tdb;
                  }
                  const auto first_index = std::find(
                      kBodyOrder.begin(), kBodyOrder.end(),
                      first.natal_body);
                  const auto second_index = std::find(
                      kBodyOrder.begin(), kBodyOrder.end(),
                      second.natal_body);
                  if (first_index != second_index) {
                      return first_index < second_index;
                  }
                  return static_cast<int>(first.kind) <
                         static_cast<int>(second.kind);
              });
    return unique_events;
}

std::expected<std::vector<TransitAngleAspectEvent>, std::string>
find_transit_angle_aspects(const EphemerisProvider& provider,
                           const Chart& natal, Body transit_body,
                           double start_jd_tdb, double end_jd_tdb,
                           const TransitSearchOptions& options) {
    if (!std::isfinite(start_jd_tdb) ||
        !std::isfinite(end_jd_tdb)) {
        return std::unexpected(
            "transit angle search range must be finite");
    }
    if (end_jd_tdb < start_jd_tdb) {
        return std::unexpected(
            "transit angle search end must not precede start");
    }
    if (!std::isfinite(options.step_days) ||
        options.step_days <= 0.0) {
        return std::unexpected(
            "transit angle search step_days must be positive and finite");
    }
    if (options.step_days > 1.0) {
        return std::unexpected(
            "transit angle search step_days must be at most 1.0");
    }
    if (options.max_events == 0) {
        return std::unexpected(
            "transit angle search max_events must be positive");
    }
    if (const auto valid = validate_aspect_orbs(options.aspect_orbs);
        !valid) {
        return std::unexpected(valid.error());
    }
    if (std::find(kBodyOrder.begin(), kBodyOrder.end(),
                  transit_body) == kBodyOrder.end()) {
        return std::unexpected(
            "transit angle search body must be one of the ten major bodies");
    }
    if (!std::isfinite(natal.angles.ascendant_deg) ||
        !std::isfinite(natal.angles.midheaven_deg)) {
        return std::unexpected(
            "transit angle search requires finite ascendant "
            "and midheaven");
    }

    struct SearchTarget {
        double target_deg = 0.0;
        double exact_angle_deg = 0.0;
        AspectKind kind = AspectKind::Conjunction;
        ChartPoint angle = ChartPoint::Ascendant;
    };
    std::vector<SearchTarget> targets;
    targets.reserve(2 * 8);
    for (const ChartPoint angle :
         {ChartPoint::Ascendant, ChartPoint::Midheaven}) {
        const double angle_longitude = normalize_degrees(
            angle == ChartPoint::Ascendant
                ? natal.angles.ascendant_deg
                : natal.angles.midheaven_deg);
        for (const auto& [kind, exact] : kAspects) {
            if (!aspect_orb(options.aspect_orbs, kind)) {
                continue;
            }
            targets.push_back(SearchTarget{
                normalize_degrees(angle_longitude + exact), exact,
                kind, angle});
            if (exact > 0.0 && exact < 180.0) {
                targets.push_back(SearchTarget{
                    normalize_degrees(angle_longitude - exact), exact,
                    kind, angle});
            }
        }
    }

    const auto longitude_at =
        [&](double jd_tdb)
        -> std::expected<double, std::string> {
        const auto position = provider.apparent_geocentric_ecliptic(
            transit_body, jd_tdb);
        if (!position) {
            return std::unexpected(
                std::string("transit angle search ") +
                std::string(qizheng::body_name(transit_body)) +
                " position: " + position.error());
        }
        if (!std::isfinite(position->longitude_deg)) {
            return std::unexpected(
                std::string("transit angle search ") +
                std::string(qizheng::body_name(transit_body)) +
                " returned a non-finite longitude");
        }
        return normalize_degrees(position->longitude_deg);
    };

    std::vector<TransitAngleAspectEvent> raw;
    const auto add_event =
        [&](double jd_tdb, const SearchTarget& target,
            double transit_longitude)
        -> std::expected<void, std::string> {
        for (const TransitAngleAspectEvent& existing : raw) {
            if (existing.angle == target.angle &&
                existing.kind == target.kind &&
                std::abs(existing.jd_tdb - jd_tdb) <= 1e-5) {
                return {};
            }
        }
        if (raw.size() >= options.max_events) {
            return std::unexpected(
                "transit angle search exceeded max_events");
        }
        const double natal_longitude = normalize_degrees(
            target.angle == ChartPoint::Ascendant
                ? natal.angles.ascendant_deg
                : natal.angles.midheaven_deg);
        const double separation = std::abs(std::remainder(
            transit_longitude - natal_longitude, 360.0));
        raw.push_back(TransitAngleAspectEvent{
            jd_tdb, transit_body, target.angle, target.kind,
            target.exact_angle_deg, transit_longitude, separation,
            std::abs(separation - target.exact_angle_deg)});
        return {};
    };

    const auto start_longitude = longitude_at(start_jd_tdb);
    if (!start_longitude) {
        return std::unexpected(start_longitude.error());
    }
    for (const SearchTarget& target : targets) {
        if (std::abs(std::remainder(
                *start_longitude - target.target_deg, 360.0)) <= 1e-9) {
            const auto added =
                add_event(start_jd_tdb, target, *start_longitude);
            if (!added) {
                return std::unexpected(added.error());
            }
        }
    }

    double previous_jd = start_jd_tdb;
    double previous_longitude = *start_longitude;
    double unwrapped = *start_longitude;
    const double span = end_jd_tdb - start_jd_tdb;
    const std::size_t steps = span <= 0.0
                                  ? 0
                                  : static_cast<std::size_t>(
                                        std::ceil(span /
                                                  options.step_days));
    for (std::size_t step = 1; step <= steps; ++step) {
        const double current_jd =
            step == steps
                ? end_jd_tdb
                : std::min(end_jd_tdb,
                           start_jd_tdb +
                               options.step_days *
                                   static_cast<double>(step));
        const auto current_longitude = longitude_at(current_jd);
        if (!current_longitude) {
            return std::unexpected(current_longitude.error());
        }
        const double delta = std::remainder(
            *current_longitude - previous_longitude, 360.0);
        if (std::abs(delta) >= 180.0) {
            return std::unexpected(
                "transit angle search step_days is too large for an angular step of 180 degrees or more");
        }
        const double next_unwrapped = unwrapped + delta;
        for (const SearchTarget& target : targets) {
            const double g_previous =
                (unwrapped - target.target_deg) / 360.0;
            const double g_current =
                (next_unwrapped - target.target_deg) / 360.0;
            const double low = std::min(g_previous, g_current);
            const double high = std::max(g_previous, g_current);
            const long long first_crossing =
                static_cast<long long>(std::ceil(low - 1e-12));
            const long long last_crossing =
                static_cast<long long>(std::floor(high + 1e-12));
            for (long long crossing = first_crossing;
                 crossing <= last_crossing; ++crossing) {
                const double crossing_value =
                    static_cast<double>(crossing);
                const double h_previous =
                    g_previous - crossing_value;
                const double h_current = g_current - crossing_value;
                double root_jd = current_jd;
                if (std::abs(h_previous) <= 1e-12) {
                    root_jd = previous_jd;
                } else if (std::abs(h_current) <= 1e-12) {
                    root_jd = current_jd;
                } else if ((h_previous > 0.0) == (h_current > 0.0)) {
                    continue;
                } else {
                    double low_jd = previous_jd;
                    double high_jd = current_jd;
                    double low_h = h_previous;
                    bool converged = false;
                    for (int iteration = 0; iteration < 64;
                         ++iteration) {
                        const double middle_jd =
                            0.5 * (low_jd + high_jd);
                        const auto middle_longitude =
                            longitude_at(middle_jd);
                        if (!middle_longitude) {
                            return std::unexpected(
                                middle_longitude.error());
                        }
                        const double middle_unwrapped =
                            unwrapped + std::remainder(
                                            *middle_longitude -
                                                previous_longitude,
                                            360.0);
                        const double middle_h =
                            (middle_unwrapped -
                             target.target_deg) /
                                360.0 -
                            crossing_value;
                        if (std::abs(middle_h) <= 1e-10) {
                            root_jd = middle_jd;
                            converged = true;
                            break;
                        }
                        if ((low_h > 0.0) == (middle_h > 0.0)) {
                            low_jd = middle_jd;
                            low_h = middle_h;
                        } else {
                            high_jd = middle_jd;
                        }
                        if (high_jd - low_jd <= 1e-6) {
                            root_jd = 0.5 * (low_jd + high_jd);
                            converged = true;
                            break;
                        }
                    }
                    if (!converged) {
                        root_jd = 0.5 * (low_jd + high_jd);
                    }
                }
                const auto root_longitude = longitude_at(root_jd);
                if (!root_longitude) {
                    return std::unexpected(root_longitude.error());
                }
                const auto added =
                    add_event(root_jd, target, *root_longitude);
                if (!added) {
                    return std::unexpected(added.error());
                }
            }
        }
        previous_jd = current_jd;
        previous_longitude = *current_longitude;
        unwrapped = next_unwrapped;
    }

    std::vector<TransitAngleAspectEvent> unique_events;
    unique_events.reserve(raw.size());
    for (const TransitAngleAspectEvent& event : raw) {
        bool duplicate = false;
        for (const TransitAngleAspectEvent& kept : unique_events) {
            if (kept.angle == event.angle &&
                kept.kind == event.kind &&
                std::abs(kept.jd_tdb - event.jd_tdb) <= 1e-5) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate) {
            unique_events.push_back(event);
        }
    }
    std::sort(unique_events.begin(), unique_events.end(),
              [](const TransitAngleAspectEvent& first,
                 const TransitAngleAspectEvent& second) {
                  if (first.jd_tdb != second.jd_tdb) {
                      return first.jd_tdb < second.jd_tdb;
                  }
                  if (first.angle != second.angle) {
                      return static_cast<int>(first.angle) <
                             static_cast<int>(second.angle);
                  }
                  return static_cast<int>(first.kind) <
                         static_cast<int>(second.kind);
              });
    return unique_events;
}

std::expected<std::vector<TransitHouseCuspAspectEvent>, std::string>
find_transit_house_cusp_aspects(const EphemerisProvider& provider,
                                const Chart& natal, Body transit_body,
                                double start_jd_tdb, double end_jd_tdb,
                                const TransitSearchOptions& options) {
    if (!std::isfinite(start_jd_tdb) ||
        !std::isfinite(end_jd_tdb)) {
        return std::unexpected(
            "transit house cusp search range must be finite");
    }
    if (end_jd_tdb < start_jd_tdb) {
        return std::unexpected(
            "transit house cusp search end must not precede start");
    }
    if (!std::isfinite(options.step_days) ||
        options.step_days <= 0.0) {
        return std::unexpected(
            "transit house cusp search step_days must be positive and finite");
    }
    if (options.step_days > 1.0) {
        return std::unexpected(
            "transit house cusp search step_days must be at most 1.0");
    }
    if (options.max_events == 0) {
        return std::unexpected(
            "transit house cusp search max_events must be positive");
    }
    if (const auto valid = validate_aspect_orbs(options.aspect_orbs);
        !valid) {
        return std::unexpected(valid.error());
    }
    if (std::find(kBodyOrder.begin(), kBodyOrder.end(),
                  transit_body) == kBodyOrder.end()) {
        return std::unexpected(
            "transit house cusp search body must be one of the ten major bodies");
    }
    for (const double cusp : natal.houses.cusp_longitudes_deg) {
        if (!std::isfinite(cusp)) {
            return std::unexpected(
                "transit house cusp search requires finite house cusps");
        }
    }

    struct SearchTarget {
        double target_deg = 0.0;
        double exact_angle_deg = 0.0;
        AspectKind kind = AspectKind::Conjunction;
        std::uint8_t house = 1;
    };
    std::vector<SearchTarget> targets;
    targets.reserve(kHouseCount * 8);
    for (std::size_t index = 0; index < kHouseCount; ++index) {
        const double house_longitude = normalize_degrees(
            natal.houses.cusp_longitudes_deg[index]);
        for (const auto& [kind, exact] : kAspects) {
            if (!aspect_orb(options.aspect_orbs, kind)) {
                continue;
            }
            targets.push_back(SearchTarget{
                normalize_degrees(house_longitude + exact), exact,
                kind, static_cast<std::uint8_t>(index + 1)});
            if (exact > 0.0 && exact < 180.0) {
                targets.push_back(SearchTarget{
                    normalize_degrees(house_longitude - exact), exact,
                    kind, static_cast<std::uint8_t>(index + 1)});
            }
        }
    }

    const auto longitude_at =
        [&](double jd_tdb)
        -> std::expected<double, std::string> {
        const auto position = provider.apparent_geocentric_ecliptic(
            transit_body, jd_tdb);
        if (!position) {
            return std::unexpected(
                std::string("transit house cusp search ") +
                std::string(qizheng::body_name(transit_body)) +
                " position: " + position.error());
        }
        if (!std::isfinite(position->longitude_deg)) {
            return std::unexpected(
                std::string("transit house cusp search ") +
                std::string(qizheng::body_name(transit_body)) +
                " returned a non-finite longitude");
        }
        return normalize_degrees(position->longitude_deg);
    };

    std::vector<TransitHouseCuspAspectEvent> raw;
    const auto add_event =
        [&](double jd_tdb, const SearchTarget& target,
            double transit_longitude)
        -> std::expected<void, std::string> {
        for (const TransitHouseCuspAspectEvent& existing : raw) {
            if (existing.house == target.house &&
                existing.kind == target.kind &&
                std::abs(existing.jd_tdb - jd_tdb) <= 1e-5) {
                return {};
            }
        }
        if (raw.size() >= options.max_events) {
            return std::unexpected(
                "transit house cusp search exceeded max_events");
        }
        const double natal_longitude = normalize_degrees(
            natal.houses
                .cusp_longitudes_deg[target.house - 1]);
        const double separation = std::abs(std::remainder(
            transit_longitude - natal_longitude, 360.0));
        raw.push_back(TransitHouseCuspAspectEvent{
            jd_tdb, transit_body, target.house, target.kind,
            target.exact_angle_deg, transit_longitude, separation,
            std::abs(separation - target.exact_angle_deg)});
        return {};
    };

    const auto start_longitude = longitude_at(start_jd_tdb);
    if (!start_longitude) {
        return std::unexpected(start_longitude.error());
    }
    for (const SearchTarget& target : targets) {
        if (std::abs(std::remainder(
                *start_longitude - target.target_deg, 360.0)) <= 1e-9) {
            const auto added =
                add_event(start_jd_tdb, target, *start_longitude);
            if (!added) {
                return std::unexpected(added.error());
            }
        }
    }

    double previous_jd = start_jd_tdb;
    double previous_longitude = *start_longitude;
    double unwrapped = *start_longitude;
    const double span = end_jd_tdb - start_jd_tdb;
    const std::size_t steps = span <= 0.0
                                  ? 0
                                  : static_cast<std::size_t>(
                                        std::ceil(span /
                                                  options.step_days));
    for (std::size_t step = 1; step <= steps; ++step) {
        const double current_jd =
            step == steps
                ? end_jd_tdb
                : std::min(end_jd_tdb,
                           start_jd_tdb +
                               options.step_days *
                                   static_cast<double>(step));
        const auto current_longitude = longitude_at(current_jd);
        if (!current_longitude) {
            return std::unexpected(current_longitude.error());
        }
        const double delta = std::remainder(
            *current_longitude - previous_longitude, 360.0);
        if (std::abs(delta) >= 180.0) {
            return std::unexpected(
                "transit house cusp search step_days is too large for an angular step of 180 degrees or more");
        }
        const double next_unwrapped = unwrapped + delta;
        for (const SearchTarget& target : targets) {
            const double g_previous =
                (unwrapped - target.target_deg) / 360.0;
            const double g_current =
                (next_unwrapped - target.target_deg) / 360.0;
            const double low = std::min(g_previous, g_current);
            const double high = std::max(g_previous, g_current);
            const long long first_crossing =
                static_cast<long long>(std::ceil(low - 1e-12));
            const long long last_crossing =
                static_cast<long long>(std::floor(high + 1e-12));
            for (long long crossing = first_crossing;
                 crossing <= last_crossing; ++crossing) {
                const double crossing_value =
                    static_cast<double>(crossing);
                const double h_previous =
                    g_previous - crossing_value;
                const double h_current = g_current - crossing_value;
                double root_jd = current_jd;
                if (std::abs(h_previous) <= 1e-12) {
                    root_jd = previous_jd;
                } else if (std::abs(h_current) <= 1e-12) {
                    root_jd = current_jd;
                } else if ((h_previous > 0.0) == (h_current > 0.0)) {
                    continue;
                } else {
                    double low_jd = previous_jd;
                    double high_jd = current_jd;
                    double low_h = h_previous;
                    bool converged = false;
                    for (int iteration = 0; iteration < 64;
                         ++iteration) {
                        const double middle_jd =
                            0.5 * (low_jd + high_jd);
                        const auto middle_longitude =
                            longitude_at(middle_jd);
                        if (!middle_longitude) {
                            return std::unexpected(
                                middle_longitude.error());
                        }
                        const double middle_unwrapped =
                            unwrapped + std::remainder(
                                            *middle_longitude -
                                                previous_longitude,
                                            360.0);
                        const double middle_h =
                            (middle_unwrapped -
                             target.target_deg) /
                                360.0 -
                            crossing_value;
                        if (std::abs(middle_h) <= 1e-10) {
                            root_jd = middle_jd;
                            converged = true;
                            break;
                        }
                        if ((low_h > 0.0) == (middle_h > 0.0)) {
                            low_jd = middle_jd;
                            low_h = middle_h;
                        } else {
                            high_jd = middle_jd;
                        }
                        if (high_jd - low_jd <= 1e-6) {
                            root_jd = 0.5 * (low_jd + high_jd);
                            converged = true;
                            break;
                        }
                    }
                    if (!converged) {
                        root_jd = 0.5 * (low_jd + high_jd);
                    }
                }
                const auto root_longitude = longitude_at(root_jd);
                if (!root_longitude) {
                    return std::unexpected(root_longitude.error());
                }
                const auto added =
                    add_event(root_jd, target, *root_longitude);
                if (!added) {
                    return std::unexpected(added.error());
                }
            }
        }
        previous_jd = current_jd;
        previous_longitude = *current_longitude;
        unwrapped = next_unwrapped;
    }

    std::vector<TransitHouseCuspAspectEvent> unique_events;
    unique_events.reserve(raw.size());
    for (const TransitHouseCuspAspectEvent& event : raw) {
        bool duplicate = false;
        for (const TransitHouseCuspAspectEvent& kept : unique_events) {
            if (kept.house == event.house &&
                kept.kind == event.kind &&
                std::abs(kept.jd_tdb - event.jd_tdb) <= 1e-5) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate) {
            unique_events.push_back(event);
        }
    }
    std::sort(unique_events.begin(), unique_events.end(),
              [](const TransitHouseCuspAspectEvent& first,
                 const TransitHouseCuspAspectEvent& second) {
                  if (first.jd_tdb != second.jd_tdb) {
                      return first.jd_tdb < second.jd_tdb;
                  }
                  if (first.house != second.house) {
                      return first.house < second.house;
                  }
                  return static_cast<int>(first.kind) <
                         static_cast<int>(second.kind);
              });
    return unique_events;
}

std::expected<std::vector<TransitPairAspectEvent>, std::string>
find_transit_pair_aspects(const EphemerisProvider& provider,
                          Body first_body, Body second_body,
                          double start_jd_tdb, double end_jd_tdb,
                          const TransitSearchOptions& options) {
    if (!std::isfinite(start_jd_tdb) ||
        !std::isfinite(end_jd_tdb)) {
        return std::unexpected(
            "transit pair search range must be finite");
    }
    if (end_jd_tdb < start_jd_tdb) {
        return std::unexpected(
            "transit pair search end must not precede start");
    }
    if (!std::isfinite(options.step_days) ||
        options.step_days <= 0.0) {
        return std::unexpected(
            "transit pair search step_days must be positive and finite");
    }
    if (options.step_days > 1.0) {
        return std::unexpected(
            "transit pair search step_days must be at most 1.0");
    }
    if (options.max_events == 0) {
        return std::unexpected(
            "transit pair search max_events must be positive");
    }
    if (const auto valid = validate_aspect_orbs(options.aspect_orbs);
        !valid) {
        return std::unexpected(valid.error());
    }
    if (std::find(kBodyOrder.begin(), kBodyOrder.end(),
                  first_body) == kBodyOrder.end() ||
        std::find(kBodyOrder.begin(), kBodyOrder.end(),
                  second_body) == kBodyOrder.end()) {
        return std::unexpected(
            "transit pair search bodies must be among the ten major bodies");
    }
    if (first_body == second_body) {
        return std::unexpected(
            "transit pair search requires two distinct bodies");
    }

    struct SearchTarget {
        double target_deg = 0.0;
        double exact_angle_deg = 0.0;
        AspectKind kind = AspectKind::Conjunction;
    };
    std::vector<SearchTarget> targets;
    targets.reserve(24);
    for (const auto& [kind, exact] : kAspects) {
        if (!aspect_orb(options.aspect_orbs, kind)) {
            continue;
        }
        targets.push_back(SearchTarget{exact, exact, kind});
        if (exact > 0.0 && exact < 180.0) {
            targets.push_back(
                SearchTarget{-exact, exact, kind});
        }
    }

    struct PairLongitudes {
        double first = 0.0;
        double second = 0.0;
    };
    const auto pair_at =
        [&](double jd_tdb)
        -> std::expected<PairLongitudes, std::string> {
        const auto first = provider.apparent_geocentric_ecliptic(
            first_body, jd_tdb);
        if (!first) {
            return std::unexpected(
                std::string("transit pair search ") +
                std::string(qizheng::body_name(first_body)) +
                " position: " + first.error());
        }
        if (!std::isfinite(first->longitude_deg)) {
            return std::unexpected(
                std::string("transit pair search ") +
                std::string(qizheng::body_name(first_body)) +
                " returned a non-finite longitude");
        }
        const auto second =
            provider.apparent_geocentric_ecliptic(
                second_body, jd_tdb);
        if (!second) {
            return std::unexpected(
                std::string("transit pair search ") +
                std::string(qizheng::body_name(second_body)) +
                " position: " + second.error());
        }
        if (!std::isfinite(second->longitude_deg)) {
            return std::unexpected(
                std::string("transit pair search ") +
                std::string(qizheng::body_name(second_body)) +
                " returned a non-finite longitude");
        }
        return PairLongitudes{first->longitude_deg,
                              second->longitude_deg};
    };

    std::vector<TransitPairAspectEvent> raw;
    const auto add_event =
        [&](double jd_tdb, const SearchTarget& target,
            const PairLongitudes& pair)
        -> std::expected<void, std::string> {
        for (const TransitPairAspectEvent& existing : raw) {
            if (existing.kind == target.kind &&
                std::abs(existing.jd_tdb - jd_tdb) <= 1e-5) {
                return {};
            }
        }
        if (raw.size() >= options.max_events) {
            return std::unexpected(
                "transit pair search exceeded max_events");
        }
        const double first_longitude =
            normalize_degrees(pair.first);
        const double second_longitude =
            normalize_degrees(pair.second);
        const double separation = std::abs(std::remainder(
            first_longitude - second_longitude, 360.0));
        raw.push_back(TransitPairAspectEvent{
            jd_tdb, first_body, second_body, target.kind,
            target.exact_angle_deg, first_longitude,
            second_longitude, separation,
            std::abs(separation - target.exact_angle_deg)});
        return {};
    };

    const auto start_pair = pair_at(start_jd_tdb);
    if (!start_pair) {
        return std::unexpected(start_pair.error());
    }
    const double start_difference = std::remainder(
        start_pair->first - start_pair->second, 360.0);
    for (const SearchTarget& target : targets) {
        if (std::abs(std::remainder(
                start_difference - target.target_deg, 360.0)) <=
            1e-9) {
            const auto added =
                add_event(start_jd_tdb, target, *start_pair);
            if (!added) {
                return std::unexpected(added.error());
            }
        }
    }

    double previous_jd = start_jd_tdb;
    double previous_difference = start_difference;
    double unwrapped = start_difference;
    const double span = end_jd_tdb - start_jd_tdb;
    const std::size_t steps = span <= 0.0
                                  ? 0
                                  : static_cast<std::size_t>(
                                        std::ceil(span /
                                                  options.step_days));
    for (std::size_t step = 1; step <= steps; ++step) {
        const double current_jd =
            step == steps
                ? end_jd_tdb
                : std::min(end_jd_tdb,
                           start_jd_tdb +
                               options.step_days *
                                   static_cast<double>(step));
        const auto current_pair = pair_at(current_jd);
        if (!current_pair) {
            return std::unexpected(current_pair.error());
        }
        const double current_difference = std::remainder(
            current_pair->first - current_pair->second, 360.0);
        const double delta = std::remainder(
            current_difference - previous_difference, 360.0);
        if (std::abs(delta) >= 180.0) {
            return std::unexpected(
                "transit pair search step_days is too large for a relative angular step of 180 degrees or more");
        }
        const double next_unwrapped = unwrapped + delta;
        for (const SearchTarget& target : targets) {
            const double g_previous =
                (unwrapped - target.target_deg) / 360.0;
            const double g_current =
                (next_unwrapped - target.target_deg) / 360.0;
            const double low = std::min(g_previous, g_current);
            const double high = std::max(g_previous, g_current);
            const long long first_crossing =
                static_cast<long long>(std::ceil(low - 1e-12));
            const long long last_crossing =
                static_cast<long long>(std::floor(high + 1e-12));
            for (long long crossing = first_crossing;
                 crossing <= last_crossing; ++crossing) {
                const double crossing_value =
                    static_cast<double>(crossing);
                const double h_previous =
                    g_previous - crossing_value;
                const double h_current = g_current - crossing_value;
                double root_jd = current_jd;
                if (std::abs(h_previous) <= 1e-12) {
                    root_jd = previous_jd;
                } else if (std::abs(h_current) <= 1e-12) {
                    root_jd = current_jd;
                } else if ((h_previous > 0.0) == (h_current > 0.0)) {
                    continue;
                } else {
                    double low_jd = previous_jd;
                    double high_jd = current_jd;
                    double low_h = h_previous;
                    bool converged = false;
                    for (int iteration = 0; iteration < 64;
                         ++iteration) {
                        const double middle_jd =
                            0.5 * (low_jd + high_jd);
                        const auto middle_pair =
                            pair_at(middle_jd);
                        if (!middle_pair) {
                            return std::unexpected(
                                middle_pair.error());
                        }
                        const double middle_difference =
                            std::remainder(
                                middle_pair->first -
                                    middle_pair->second,
                                360.0);
                        const double middle_unwrapped =
                            unwrapped + std::remainder(
                                            middle_difference -
                                                previous_difference,
                                            360.0);
                        const double middle_h =
                            (middle_unwrapped -
                             target.target_deg) /
                                360.0 -
                            crossing_value;
                        if (std::abs(middle_h) <= 1e-10) {
                            root_jd = middle_jd;
                            converged = true;
                            break;
                        }
                        if ((low_h > 0.0) == (middle_h > 0.0)) {
                            low_jd = middle_jd;
                            low_h = middle_h;
                        } else {
                            high_jd = middle_jd;
                        }
                        if (high_jd - low_jd <= 1e-6) {
                            root_jd = 0.5 * (low_jd + high_jd);
                            converged = true;
                            break;
                        }
                    }
                    if (!converged) {
                        root_jd = 0.5 * (low_jd + high_jd);
                    }
                }
                const auto root_pair = pair_at(root_jd);
                if (!root_pair) {
                    return std::unexpected(root_pair.error());
                }
                const auto added =
                    add_event(root_jd, target, *root_pair);
                if (!added) {
                    return std::unexpected(added.error());
                }
            }
        }
        previous_jd = current_jd;
        previous_difference = current_difference;
        unwrapped = next_unwrapped;
    }

    std::vector<TransitPairAspectEvent> unique_events;
    unique_events.reserve(raw.size());
    for (const TransitPairAspectEvent& event : raw) {
        bool duplicate = false;
        for (const TransitPairAspectEvent& kept : unique_events) {
            if (kept.kind == event.kind &&
                std::abs(kept.jd_tdb - event.jd_tdb) <= 1e-5) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate) {
            unique_events.push_back(event);
        }
    }
    std::sort(unique_events.begin(), unique_events.end(),
              [](const TransitPairAspectEvent& first,
                 const TransitPairAspectEvent& second) {
                  if (first.jd_tdb != second.jd_tdb) {
                      return first.jd_tdb < second.jd_tdb;
                  }
                  return static_cast<int>(first.kind) <
                         static_cast<int>(second.kind);
              });
    return unique_events;
}

std::expected<RelationshipChart, std::string>
build_relationship_chart(const Chart& base, const Chart& partner,
                         const RelationshipOptions& options) {
    if (const auto valid = validate_aspect_orbs(options.aspect_orbs);
        !valid) {
        return std::unexpected(valid.error());
    }
    const auto validate_chart =
        [](const Chart& chart,
           const char* label) -> std::expected<void, std::string> {
        for (std::size_t index = 0; index < kBodyCount; ++index) {
            if (!std::isfinite(
                    chart.bodies[index].ecliptic.longitude_deg)) {
                return std::unexpected(
                    std::string(label) + " " +
                    std::string(qizheng::body_name(kBodyOrder[index])) +
                    " longitude must be finite");
            }
        }
        for (const double cusp : chart.houses.cusp_longitudes_deg) {
            if (!std::isfinite(cusp)) {
                return std::unexpected(
                    std::string(label) + " house cusps must be finite");
            }
        }
        return {};
    };
    if (const auto valid = validate_chart(base, "base"); !valid) {
        return std::unexpected(valid.error());
    }
    if (const auto valid = validate_chart(partner, "partner"); !valid) {
        return std::unexpected(valid.error());
    }

    RelationshipChart relationship;
    const auto fill_side =
        [](const Chart& own, const Chart& other,
           const char* other_label,
           std::array<RelationshipBodyPosition, kBodyCount>& rows)
        -> std::expected<void, std::string> {
        for (std::size_t index = 0; index < kBodyCount; ++index) {
            const auto& source = own.bodies[index];
            const auto house = house_of_longitude(
                other.houses, source.ecliptic.longitude_deg);
            if (!house) {
                return std::unexpected(
                    std::string(other_label) + " house cusps: " +
                    house.error());
            }
            RelationshipBodyPosition row;
            row.body = kBodyOrder[index];
            row.ecliptic = source.ecliptic;
            row.zodiac = source.zodiac;
            row.longitude_speed_deg_per_day =
                source.longitude_speed_deg_per_day;
            row.retrograde = source.retrograde;
            row.other_house = *house;
            rows[index] = row;
        }
        return {};
    };
    if (const auto filled = fill_side(
            base, partner, "partner", relationship.base_bodies);
        !filled) {
        return std::unexpected(filled.error());
    }
    if (const auto filled = fill_side(
            partner, base, "base", relationship.partner_bodies);
        !filled) {
        return std::unexpected(filled.error());
    }

    for (std::size_t base_index = 0; base_index < kBodyCount;
         ++base_index) {
        for (std::size_t partner_index = 0;
             partner_index < kBodyCount; ++partner_index) {
            const auto match = match_aspect(
                relationship.base_bodies[base_index]
                    .ecliptic.longitude_deg,
                relationship.partner_bodies[partner_index]
                    .ecliptic.longitude_deg,
                options.aspect_orbs);
            if (match) {
                relationship.aspects.push_back(RelationshipAspect{
                    kBodyOrder[base_index],
                    kBodyOrder[partner_index],
                    match->kind,
                    match->exact_angle_deg,
                    match->separation_deg,
                    match->orb_deg,
                });
            }
        }
    }
    return relationship;
}

std::expected<CompositeChart, std::string>
build_composite_chart(const Chart& base, const Chart& partner,
                      const CompositeOptions& options) {
    if (const auto valid = validate_aspect_orbs(options.aspect_orbs);
        !valid) {
        return std::unexpected(valid.error());
    }
    const auto validate_chart =
        [](const Chart& chart,
           const char* label) -> std::expected<void, std::string> {
        for (std::size_t index = 0; index < kBodyCount; ++index) {
            if (!std::isfinite(
                    chart.bodies[index].ecliptic.longitude_deg)) {
                return std::unexpected(
                    std::string(label) + " " +
                    std::string(qizheng::body_name(kBodyOrder[index])) +
                    " longitude must be finite");
            }
        }
        for (std::size_t index = 0; index < kHouseCount; ++index) {
            const auto house = house_of_longitude(
                chart.houses, chart.houses.cusp_longitudes_deg[index]);
            if (!house) {
                return std::unexpected(
                    std::string(label) + " house cusps: " +
                    house.error());
            }
            if (*house != static_cast<std::uint8_t>(index + 1)) {
                return std::unexpected(
                    std::string(label) +
                    " house cusps must form twelve ordered houses");
            }
        }
        return {};
    };
    if (const auto valid = validate_chart(base, "base"); !valid) {
        return std::unexpected(valid.error());
    }
    if (const auto valid = validate_chart(partner, "partner"); !valid) {
        return std::unexpected(valid.error());
    }

    const auto unwrap_houses = [](const HouseCusps& houses) {
        std::array<double, kHouseCount> result{};
        result[0] =
            normalize_degrees(houses.cusp_longitudes_deg[0]);
        for (std::size_t index = 1; index < kHouseCount;
             ++index) {
            result[index] = normalize_degrees(
                houses.cusp_longitudes_deg[index]);
            while (result[index] <= result[index - 1]) {
                result[index] += 360.0;
            }
        }
        return result;
    };

    CompositeChart composite;
    const double midheaven = shorter_arc_midpoint_deg(
        base.houses.cusp_longitudes_deg[9],
        partner.houses.cusp_longitudes_deg[9]);
    if (options.reference_place) {
        const CompositeReferencePlace& place =
            *options.reference_place;
        if (!std::isfinite(place.location.longitude_deg)) {
            return std::unexpected(
                "composite reference place longitude must be finite");
        }
        if (!(std::isfinite(place.location.latitude_deg) &&
              place.location.latitude_deg > -90.0 &&
              place.location.latitude_deg < 90.0)) {
            return std::unexpected(
                "composite reference place latitude must be in (-90, 90) degrees");
        }
        const double obliquity =
            partner.orientation.true_obliquity_deg;
        if (!(std::isfinite(obliquity) && obliquity > 0.0 &&
              obliquity < 90.0)) {
            return std::unexpected(
                "composite partner true obliquity must be in (0, 90) degrees");
        }
        const double midheaven_rad = midheaven * kPi / 180.0;
        const double obliquity_rad = obliquity * kPi / 180.0;
        const double ramc = normalize_degrees(
            std::atan2(std::sin(midheaven_rad) *
                           std::cos(obliquity_rad),
                       std::cos(midheaven_rad)) *
            180.0 / kPi);
        const auto reference_angles =
            angles(ramc, obliquity, place.location.latitude_deg);
        if (!reference_angles) {
            return std::unexpected(
                "composite reference place angles: " +
                reference_angles.error());
        }
        const auto reference_houses = house_cusps(
            place.house_system, ramc, obliquity,
            place.location.latitude_deg);
        if (!reference_houses) {
            return std::unexpected(
                "composite reference place houses: " +
                reference_houses.error());
        }
        composite.angles = *reference_angles;
        composite.houses = *reference_houses;
    } else {
        const auto base_cusps = unwrap_houses(base.houses);
        const auto partner_cusps = unwrap_houses(partner.houses);
        const double raw_tenth = normalize_degrees(
            0.5 * (base_cusps[9] + partner_cusps[9]));
        const double offset =
            std::abs(std::remainder(raw_tenth - midheaven, 360.0)) >
                    1.0
                ? 180.0
                : 0.0;
        for (std::size_t index = 0; index < kHouseCount; ++index) {
            composite.houses.cusp_longitudes_deg[index] =
                normalize_degrees(
                    0.5 * (base_cusps[index] +
                           partner_cusps[index]) -
                    offset);
        }
        composite.angles.ascendant_deg =
            composite.houses.cusp_longitudes_deg[0];
        composite.angles.midheaven_deg =
            composite.houses.cusp_longitudes_deg[9];
    }

    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const double longitude = shorter_arc_midpoint_deg(
            base.bodies[index].ecliptic.longitude_deg,
            partner.bodies[index].ecliptic.longitude_deg);
        const auto zodiac = zodiac_position(longitude);
        if (!zodiac) {
            return std::unexpected(
                std::string("composite ") +
                std::string(qizheng::body_name(kBodyOrder[index])) +
                ": " + zodiac.error());
        }
        const auto house =
            house_of_longitude(composite.houses, longitude);
        if (!house) {
            return std::unexpected(
                "composite house: " + house.error());
        }
        composite.bodies[index] = CompositeBodyPosition{
            kBodyOrder[index], longitude, *zodiac, *house};
    }
    for (std::size_t first = 0; first < kBodyCount; ++first) {
        for (std::size_t second = first + 1; second < kBodyCount;
             ++second) {
            const auto match = match_aspect(
                composite.bodies[first].longitude_deg,
                composite.bodies[second].longitude_deg,
                options.aspect_orbs);
            if (match) {
                composite.aspects.push_back(Aspect{
                    kBodyOrder[first],
                    kBodyOrder[second],
                    match->kind,
                    match->exact_angle_deg,
                    match->separation_deg,
                    match->orb_deg,
                });
            }
        }
    }
    return composite;
}

std::expected<SecondaryProgressionMoment, std::string>
secondary_progression_moment(
    double natal_jd_tdb, double target_jd_tdb,
    const SecondaryProgressionOptions& options) {
    if (!std::isfinite(natal_jd_tdb)) {
        return std::unexpected("natal_jd_tdb must be finite");
    }
    if (!std::isfinite(target_jd_tdb)) {
        return std::unexpected("target_jd_tdb must be finite");
    }
    if (!std::isfinite(options.days_per_year) ||
        options.days_per_year <= 0.0) {
        return std::unexpected(
            "days_per_year must be positive and finite");
    }
    if (!std::isfinite(options.year_days) ||
        options.year_days <= 0.0) {
        return std::unexpected(
            "year_days must be positive and finite");
    }
    if (target_jd_tdb < natal_jd_tdb &&
        !options.allow_converse) {
        return std::unexpected(
            "target_jd_tdb must not precede natal_jd_tdb");
    }
    const double age_years =
        (target_jd_tdb - natal_jd_tdb) / options.year_days;
    const double progressed_jd_tdb =
        natal_jd_tdb + age_years * options.days_per_year;
    if (!std::isfinite(age_years) ||
        !std::isfinite(progressed_jd_tdb)) {
        return std::unexpected(
            "secondary progression result is not finite");
    }
    return SecondaryProgressionMoment{
        natal_jd_tdb, target_jd_tdb, progressed_jd_tdb, age_years};
}

std::expected<TertiaryProgressionMoment, std::string>
tertiary_progression_moment(
    double natal_jd_tdb, double target_jd_tdb,
    const TertiaryProgressionOptions& options) {
    if (!std::isfinite(natal_jd_tdb)) {
        return std::unexpected(
            "natal_jd_tdb must be finite");
    }
    if (!std::isfinite(target_jd_tdb)) {
        return std::unexpected(
            "target_jd_tdb must be finite");
    }
    if (!std::isfinite(options.days_per_month) ||
        options.days_per_month <= 0.0) {
        return std::unexpected(
            "days_per_month must be positive and finite");
    }
    if (!std::isfinite(options.month_days) ||
        options.month_days <= 0.0) {
        return std::unexpected(
            "month_days must be positive and finite");
    }
    if (target_jd_tdb < natal_jd_tdb &&
        !options.allow_converse) {
        return std::unexpected(
            "target_jd_tdb must not precede natal_jd_tdb");
    }
    const double age_months =
        (target_jd_tdb - natal_jd_tdb) /
        options.month_days;
    const double progressed_jd_tdb =
        natal_jd_tdb +
        age_months * options.days_per_month;
    if (!std::isfinite(age_months) ||
        !std::isfinite(progressed_jd_tdb)) {
        return std::unexpected(
            "tertiary progression result is not finite");
    }
    return TertiaryProgressionMoment{
        natal_jd_tdb, target_jd_tdb, progressed_jd_tdb,
        age_months};
}

std::expected<TertiaryIIProgressionMoment, std::string>
tertiary_ii_progression_moment(
    double natal_jd_tdb, double target_jd_tdb,
    const TertiaryIIProgressionOptions& options) {
    if (!std::isfinite(natal_jd_tdb)) {
        return std::unexpected(
            "T II progression natal_jd_tdb must be finite");
    }
    if (!std::isfinite(target_jd_tdb)) {
        return std::unexpected(
            "T II progression target_jd_tdb must be finite");
    }
    if (!std::isfinite(options.month_days) ||
        options.month_days <= 0.0) {
        return std::unexpected(
            "T II progression month_days must be positive and "
            "finite");
    }
    if (!std::isfinite(options.year_days) ||
        options.year_days <= 0.0) {
        return std::unexpected(
            "T II progression year_days must be positive and "
            "finite");
    }
    if (target_jd_tdb < natal_jd_tdb &&
        !options.allow_converse) {
        return std::unexpected(
            "T II progression target_jd_tdb must not precede "
            "natal_jd_tdb");
    }
    const double age_years =
        (target_jd_tdb - natal_jd_tdb) / options.year_days;
    const double progressed_jd_tdb =
        natal_jd_tdb + age_years * options.month_days;
    if (!std::isfinite(age_years) ||
        !std::isfinite(progressed_jd_tdb)) {
        return std::unexpected(
            "T II progression result is not finite");
    }
    return TertiaryIIProgressionMoment{
        natal_jd_tdb, target_jd_tdb, progressed_jd_tdb,
        age_years};
}

std::expected<std::vector<ProgressionAspectEvent>, std::string>
find_progression_aspects(const EphemerisProvider& provider,
                         const Chart& natal, Body progressed_body,
                         double start_jd_tdb, double end_jd_tdb,
                         const ProgressionSearchOptions& options) {
    if (!std::isfinite(start_jd_tdb) ||
        !std::isfinite(end_jd_tdb)) {
        return std::unexpected(
            "progression search range must be finite");
    }
    if (end_jd_tdb < start_jd_tdb) {
        return std::unexpected(
            "progression search end must not precede start");
    }
    if (!std::isfinite(options.sample_days) ||
        options.sample_days <= 0.0) {
        return std::unexpected(
            "progression search sample_days must be positive and finite");
    }
    if (options.max_events == 0) {
        return std::unexpected(
            "progression search max_events must be positive");
    }
    if (const auto valid = validate_aspect_orbs(options.aspect_orbs);
        !valid) {
        return std::unexpected(valid.error());
    }
    if (std::find(kBodyOrder.begin(), kBodyOrder.end(),
                  progressed_body) == kBodyOrder.end()) {
        return std::unexpected(
            "progression search body must be one of the ten major bodies");
    }
    if (!std::isfinite(natal.request.jd_tdb)) {
        return std::unexpected(
            "progression search natal time must be finite");
    }

    const auto start_moment = secondary_progression_moment(
        natal.request.jd_tdb, start_jd_tdb, options.progression);
    if (!start_moment) {
        return std::unexpected(start_moment.error());
    }
    const auto end_moment = secondary_progression_moment(
        natal.request.jd_tdb, end_jd_tdb, options.progression);
    if (!end_moment) {
        return std::unexpected(end_moment.error());
    }
    const double progressed_step_days =
        options.sample_days * options.progression.days_per_year /
        options.progression.year_days;
    if (!std::isfinite(progressed_step_days) ||
        progressed_step_days <= 0.0) {
        return std::unexpected(
            "progression search step is not finite");
    }
    if (progressed_step_days > 1.0) {
        return std::unexpected(
            "progression search sample_days is too large for the progression rate");
    }

    TransitSearchOptions transit_options;
    transit_options.step_days = progressed_step_days;
    transit_options.max_events = options.max_events;
    transit_options.aspect_orbs = options.aspect_orbs;
    const auto transit_events = find_transit_aspects(
        provider, natal, progressed_body,
        start_moment->progressed_jd_tdb,
        end_moment->progressed_jd_tdb, transit_options);
    if (!transit_events) {
        return std::unexpected("progression search: " +
                               transit_events.error());
    }

    std::vector<ProgressionAspectEvent> events;
    events.reserve(transit_events->size());
    for (const TransitAspectEvent& event : *transit_events) {
        const double age_years =
            (event.jd_tdb - natal.request.jd_tdb) /
            options.progression.days_per_year;
        const double target_jd_tdb =
            natal.request.jd_tdb +
            age_years * options.progression.year_days;
        if (!std::isfinite(age_years) ||
            !std::isfinite(target_jd_tdb)) {
            return std::unexpected(
                "progression search result is not finite");
        }
        events.push_back(ProgressionAspectEvent{
            target_jd_tdb, event.jd_tdb, age_years,
            event.transit_body, event.natal_body, event.kind,
            event.exact_angle_deg, event.transit_longitude_deg,
            event.separation_deg, event.orb_deg});
    }
    return events;
}

std::expected<std::vector<TertiaryProgressionAspectEvent>, std::string>
find_tertiary_progression_aspects(
    const EphemerisProvider& provider,
    const Chart& natal,
    Body progressed_body,
    double start_jd_tdb,
    double end_jd_tdb,
    const TertiaryProgressionSearchOptions& options) {
    if (!std::isfinite(start_jd_tdb) ||
        !std::isfinite(end_jd_tdb)) {
        return std::unexpected(
            "tertiary progression search range must be finite");
    }
    if (end_jd_tdb < start_jd_tdb) {
        return std::unexpected(
            "tertiary progression search end must not precede start");
    }
    if (!std::isfinite(options.sample_days) ||
        options.sample_days <= 0.0) {
        return std::unexpected(
            "tertiary progression search sample_days must be positive and finite");
    }
    if (options.max_events == 0) {
        return std::unexpected(
            "tertiary progression search max_events must be positive");
    }
    if (const auto valid =
            validate_aspect_orbs(options.aspect_orbs);
        !valid) {
        return std::unexpected(valid.error());
    }
    if (std::find(kBodyOrder.begin(), kBodyOrder.end(),
                  progressed_body) == kBodyOrder.end()) {
        return std::unexpected(
            "tertiary progression search body must be one of the ten major bodies");
    }
    if (!std::isfinite(natal.request.jd_tdb)) {
        return std::unexpected(
            "tertiary progression search natal time must be finite");
    }
    const auto start_moment = tertiary_progression_moment(
        natal.request.jd_tdb, start_jd_tdb,
        options.progression);
    if (!start_moment) {
        return std::unexpected(start_moment.error());
    }
    const auto end_moment = tertiary_progression_moment(
        natal.request.jd_tdb, end_jd_tdb,
        options.progression);
    if (!end_moment) {
        return std::unexpected(end_moment.error());
    }
    const double progressed_step_days =
        options.sample_days *
        options.progression.days_per_month /
        options.progression.month_days;
    if (!std::isfinite(progressed_step_days) ||
        progressed_step_days <= 0.0) {
        return std::unexpected(
            "tertiary progression search step must be positive and finite");
    }
    if (progressed_step_days > 1.0) {
        return std::unexpected(
            "tertiary progression search sample_days is too large for the progression rate");
    }

    TransitSearchOptions transit_options;
    transit_options.step_days = progressed_step_days;
    transit_options.max_events = options.max_events;
    transit_options.aspect_orbs = options.aspect_orbs;
    const auto transit_events = find_transit_aspects(
        provider, natal, progressed_body,
        start_moment->progressed_jd_tdb,
        end_moment->progressed_jd_tdb, transit_options);
    if (!transit_events) {
        return std::unexpected(
            "tertiary progression search: " +
            transit_events.error());
    }

    std::vector<TertiaryProgressionAspectEvent> events;
    events.reserve(transit_events->size());
    for (const TransitAspectEvent& event : *transit_events) {
        const double age_months =
            (event.jd_tdb - natal.request.jd_tdb) /
            options.progression.days_per_month;
        const double target_jd_tdb =
            natal.request.jd_tdb +
            age_months * options.progression.month_days;
        if (!std::isfinite(age_months) ||
            !std::isfinite(target_jd_tdb)) {
            return std::unexpected(
                "tertiary progression search result is not finite");
        }
        events.push_back(TertiaryProgressionAspectEvent{
            target_jd_tdb, event.jd_tdb, age_months,
            event.transit_body, event.natal_body, event.kind,
            event.exact_angle_deg, event.transit_longitude_deg,
            event.separation_deg, event.orb_deg});
    }
    return events;
}

std::expected<std::vector<TertiaryIIProgressionAspectEvent>, std::string>
find_tertiary_ii_progression_aspects(
    const EphemerisProvider& provider,
    const Chart& natal,
    Body progressed_body,
    double start_jd_tdb,
    double end_jd_tdb,
    const TertiaryIIProgressionSearchOptions& options) {
    if (!std::isfinite(start_jd_tdb) ||
        !std::isfinite(end_jd_tdb)) {
        return std::unexpected(
            "T II progression search range must be finite");
    }
    if (end_jd_tdb < start_jd_tdb) {
        return std::unexpected(
            "T II progression search end must not precede start");
    }
    if (!std::isfinite(options.sample_days) ||
        options.sample_days <= 0.0) {
        return std::unexpected(
            "T II progression search sample_days must be positive "
            "and finite");
    }
    if (options.max_events == 0) {
        return std::unexpected(
            "T II progression search max_events must be positive");
    }
    if (const auto valid =
            validate_aspect_orbs(options.aspect_orbs);
        !valid) {
        return std::unexpected(valid.error());
    }
    if (std::find(kBodyOrder.begin(), kBodyOrder.end(),
                  progressed_body) == kBodyOrder.end()) {
        return std::unexpected(
            "T II progression search body must be one of the ten "
            "major bodies");
    }
    if (!std::isfinite(natal.request.jd_tdb)) {
        return std::unexpected(
            "T II progression search natal time must be finite");
    }
    const auto start_moment = tertiary_ii_progression_moment(
        natal.request.jd_tdb, start_jd_tdb,
        options.progression);
    if (!start_moment) {
        return std::unexpected(start_moment.error());
    }
    const auto end_moment = tertiary_ii_progression_moment(
        natal.request.jd_tdb, end_jd_tdb,
        options.progression);
    if (!end_moment) {
        return std::unexpected(end_moment.error());
    }
    const double progressed_step_days =
        options.sample_days *
        options.progression.month_days /
        options.progression.year_days;
    if (!std::isfinite(progressed_step_days) ||
        progressed_step_days <= 0.0) {
        return std::unexpected(
            "T II progression search step must be positive and "
            "finite");
    }
    if (progressed_step_days > 1.0) {
        return std::unexpected(
            "T II progression search sample_days is too large for "
            "the progression rate");
    }

    TransitSearchOptions transit_options;
    transit_options.step_days = progressed_step_days;
    transit_options.max_events = options.max_events;
    transit_options.aspect_orbs = options.aspect_orbs;
    const auto transit_events = find_transit_aspects(
        provider, natal, progressed_body,
        start_moment->progressed_jd_tdb,
        end_moment->progressed_jd_tdb, transit_options);
    if (!transit_events) {
        return std::unexpected(
            "T II progression search: " +
            transit_events.error());
    }

    std::vector<TertiaryIIProgressionAspectEvent> events;
    events.reserve(transit_events->size());
    for (const TransitAspectEvent& event : *transit_events) {
        const double age_years =
            (event.jd_tdb - natal.request.jd_tdb) /
            options.progression.month_days;
        const double target_jd_tdb =
            natal.request.jd_tdb +
            age_years * options.progression.year_days;
        if (!std::isfinite(age_years) ||
            !std::isfinite(target_jd_tdb)) {
            return std::unexpected(
                "T II progression search result is not finite");
        }
        events.push_back(TertiaryIIProgressionAspectEvent{
            target_jd_tdb, event.jd_tdb, age_years,
            event.transit_body, event.natal_body, event.kind,
            event.exact_angle_deg, event.transit_longitude_deg,
            event.separation_deg, event.orb_deg});
    }
    return events;
}

std::expected<SolarArcChart, std::string> build_solar_arc_chart(
    const EphemerisProvider& provider, const Chart& natal,
    double target_jd_tdb, const SolarArcOptions& options) {
    if (const auto valid = validate_aspect_orbs(options.aspect_orbs);
        !valid) {
        return std::unexpected(valid.error());
    }
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        if (!std::isfinite(
                natal.bodies[index].ecliptic.longitude_deg)) {
            return std::unexpected(
                std::string("natal ") +
                std::string(qizheng::body_name(kBodyOrder[index])) +
                " longitude must be finite");
        }
    }
    for (const double cusp : natal.houses.cusp_longitudes_deg) {
        if (!std::isfinite(cusp)) {
            return std::unexpected(
                "natal house cusps must be finite");
        }
    }
    SecondaryProgressionOptions progression_options;
    progression_options.days_per_year = options.days_per_year;
    progression_options.year_days = options.year_days;
    const auto moment = secondary_progression_moment(
        natal.request.jd_tdb, target_jd_tdb, progression_options);
    if (!moment) {
        return std::unexpected(
            "solar arc progression: " + moment.error());
    }
    const auto progressed_sun = provider.apparent_geocentric_ecliptic(
        Body::Sun, moment->progressed_jd_tdb);
    if (!progressed_sun) {
        return std::unexpected(
            std::string("solar arc Sun position: ") +
            progressed_sun.error());
    }
    if (!std::isfinite(progressed_sun->longitude_deg)) {
        return std::unexpected(
            "solar arc Sun returned a non-finite longitude");
    }
    const double natal_sun =
        natal.bodies[0].ecliptic.longitude_deg;
    const double arc = normalize_degrees(
        progressed_sun->longitude_deg - natal_sun);

    SolarArcChart solar_arc;
    solar_arc.moment = *moment;
    solar_arc.arc_deg = arc;
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const double longitude = normalize_degrees(
            natal.bodies[index].ecliptic.longitude_deg + arc);
        const auto zodiac = zodiac_position(longitude);
        if (!zodiac) {
            return std::unexpected(
                std::string("solar arc ") +
                std::string(qizheng::body_name(kBodyOrder[index])) +
                ": " + zodiac.error());
        }
        const auto house =
            house_of_longitude(natal.houses, longitude);
        if (!house) {
            return std::unexpected(
                "solar arc house: " + house.error());
        }
        solar_arc.bodies[index] = SolarArcBodyPosition{
            kBodyOrder[index], longitude, *zodiac, *house};
    }
    for (std::size_t directed_index = 0;
         directed_index < kBodyCount; ++directed_index) {
        for (std::size_t natal_index = 0; natal_index < kBodyCount;
             ++natal_index) {
            const auto match = match_aspect(
                solar_arc.bodies[directed_index].longitude_deg,
                natal.bodies[natal_index].ecliptic.longitude_deg,
                options.aspect_orbs);
            if (match) {
                solar_arc.aspects.push_back(SolarArcAspect{
                    kBodyOrder[directed_index],
                    kBodyOrder[natal_index],
                    match->kind,
                    match->exact_angle_deg,
                    match->separation_deg,
                    match->orb_deg,
                });
            }
        }
    }
    return solar_arc;
}

std::expected<std::vector<SolarArcAspectEvent>, std::string>
find_solar_arc_aspects(const EphemerisProvider& provider,
                       const Chart& natal, Body directed_body,
                       double start_jd_tdb, double end_jd_tdb,
                       const SolarArcSearchOptions& options) {
    if (!std::isfinite(start_jd_tdb) ||
        !std::isfinite(end_jd_tdb)) {
        return std::unexpected(
            "solar arc search range must be finite");
    }
    if (end_jd_tdb < start_jd_tdb) {
        return std::unexpected(
            "solar arc search end must not precede start");
    }
    if (!std::isfinite(options.sample_days) ||
        options.sample_days <= 0.0) {
        return std::unexpected(
            "solar arc search sample_days must be positive and finite");
    }
    if (options.max_events == 0) {
        return std::unexpected(
            "solar arc search max_events must be positive");
    }
    if (const auto valid = validate_aspect_orbs(options.aspect_orbs);
        !valid) {
        return std::unexpected(valid.error());
    }
    if (std::find(kBodyOrder.begin(), kBodyOrder.end(),
                  directed_body) == kBodyOrder.end()) {
        return std::unexpected(
            "solar arc search body must be one of the ten major bodies");
    }
    if (!std::isfinite(natal.request.jd_tdb)) {
        return std::unexpected(
            "solar arc search natal time must be finite");
    }
    if (start_jd_tdb < natal.request.jd_tdb) {
        return std::unexpected(
            "solar arc search target must not precede natal");
    }
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        if (!std::isfinite(
                natal.bodies[index].ecliptic.longitude_deg)) {
            return std::unexpected(
                std::string("natal ") +
                std::string(qizheng::body_name(kBodyOrder[index])) +
                " longitude must be finite");
        }
    }

    SecondaryProgressionOptions progression_options;
    progression_options.days_per_year = options.days_per_year;
    progression_options.year_days = options.year_days;
    const auto start_moment = secondary_progression_moment(
        natal.request.jd_tdb, start_jd_tdb, progression_options);
    if (!start_moment) {
        return std::unexpected(start_moment.error());
    }
    const auto end_moment = secondary_progression_moment(
        natal.request.jd_tdb, end_jd_tdb, progression_options);
    if (!end_moment) {
        return std::unexpected(end_moment.error());
    }
    const double progressed_step_days =
        options.sample_days * options.days_per_year /
        options.year_days;
    if (!std::isfinite(progressed_step_days) ||
        progressed_step_days <= 0.0) {
        return std::unexpected(
            "solar arc search step is not finite");
    }
    if (progressed_step_days > 1.0) {
        return std::unexpected(
            "solar arc search sample_days is too large for the progression rate");
    }

    const std::size_t directed_index = static_cast<std::size_t>(
        std::find(kBodyOrder.begin(), kBodyOrder.end(),
                  directed_body) - kBodyOrder.begin());
    const double natal_sun =
        natal.bodies[0].ecliptic.longitude_deg;
    const double directed_natal_longitude =
        natal.bodies[directed_index].ecliptic.longitude_deg;

    Chart synthetic = natal;
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        synthetic.bodies[index].ecliptic.longitude_deg =
            normalize_degrees(
                natal.bodies[index].ecliptic.longitude_deg +
                natal_sun - directed_natal_longitude);
    }
    TransitSearchOptions transit_options;
    transit_options.step_days = progressed_step_days;
    transit_options.max_events = options.max_events;
    transit_options.aspect_orbs = options.aspect_orbs;
    const auto sun_events = find_transit_aspects(
        provider, synthetic, Body::Sun,
        start_moment->progressed_jd_tdb,
        end_moment->progressed_jd_tdb, transit_options);
    if (!sun_events) {
        return std::unexpected("solar arc search: " +
                               sun_events.error());
    }

    std::vector<SolarArcAspectEvent> events;
    events.reserve(sun_events->size());
    for (const TransitAspectEvent& event : *sun_events) {
        const auto natal_found = std::find(
            kBodyOrder.begin(), kBodyOrder.end(), event.natal_body);
        if (natal_found == kBodyOrder.end()) {
            return std::unexpected(
                "solar arc search event has an invalid natal body");
        }
        const std::size_t natal_index = static_cast<std::size_t>(
            natal_found - kBodyOrder.begin());
        const double age_years =
            (event.jd_tdb - natal.request.jd_tdb) /
            options.days_per_year;
        const double target_jd_tdb =
            natal.request.jd_tdb +
            age_years * options.year_days;
        const double arc_deg = normalize_degrees(
            event.transit_longitude_deg - natal_sun);
        const double directed_longitude_deg = normalize_degrees(
            directed_natal_longitude + arc_deg);
        const double separation = std::abs(std::remainder(
            directed_longitude_deg -
                natal.bodies[natal_index].ecliptic.longitude_deg,
            360.0));
        if (!std::isfinite(age_years) ||
            !std::isfinite(target_jd_tdb) ||
            !std::isfinite(arc_deg) ||
            !std::isfinite(directed_longitude_deg)) {
            return std::unexpected(
                "solar arc search result is not finite");
        }
        events.push_back(SolarArcAspectEvent{
            target_jd_tdb, event.jd_tdb, age_years,
            directed_body, event.natal_body, event.kind,
            event.exact_angle_deg, directed_longitude_deg, arc_deg,
            separation, std::abs(separation - event.exact_angle_deg)});
    }
    return events;
}

namespace {

struct SyzygyEvaluation {
    double sin_elongation = 0.0;
    double elongation_deg = 0.0;
    double sun_longitude_deg = 0.0;
    double moon_longitude_deg = 0.0;
};

[[nodiscard]] std::expected<SyzygyEvaluation,
                            std::string>
evaluate_syzygy(const EphemerisProvider& provider,
                double jd_tdb) {
    const auto sun =
        provider.apparent_geocentric_ecliptic(
            Body::Sun, jd_tdb);
    if (!sun) {
        return std::unexpected(
            "prenatal syzygy Sun: " + sun.error());
    }
    const auto moon =
        provider.apparent_geocentric_ecliptic(
            Body::Moon, jd_tdb);
    if (!moon) {
        return std::unexpected(
            "prenatal syzygy Moon: " + moon.error());
    }
    if (!std::isfinite(sun->longitude_deg) ||
        !std::isfinite(moon->longitude_deg)) {
        return std::unexpected(
            "prenatal syzygy requires finite Sun and "
            "Moon longitudes");
    }
    const double sun_longitude =
        normalize_degrees(sun->longitude_deg);
    const double moon_longitude =
        normalize_degrees(moon->longitude_deg);
    const double elongation = normalize_degrees(
        moon_longitude - sun_longitude);
    return SyzygyEvaluation{
        std::sin(elongation * kPi / 180.0),
        elongation,
        sun_longitude,
        moon_longitude,
    };
}

}  // namespace

std::expected<PrenatalSyzygy, std::string>
prenatal_syzygy(const EphemerisProvider& provider,
                double jd_tdb) {
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected(
            "prenatal syzygy jd_tdb must be finite");
    }
    constexpr double kSearchSpanDays = 16.0;
    constexpr double kStepDays = 0.25;
    constexpr double kSinTolerance = 1e-10;
    const auto make_syzygy =
        [](double jd,
           const SyzygyEvaluation& evaluation) {
        const SyzygyKind kind =
            (evaluation.elongation_deg < 90.0 ||
             evaluation.elongation_deg > 270.0)
                ? SyzygyKind::NewMoon
                : SyzygyKind::FullMoon;
        return PrenatalSyzygy{
            kind,
            jd,
            evaluation.sun_longitude_deg,
            evaluation.moon_longitude_deg,
        };
    };

    const auto birth =
        evaluate_syzygy(provider, jd_tdb);
    if (!birth) {
        return std::unexpected(birth.error());
    }
    if (std::abs(birth->sin_elongation) <=
        kSinTolerance) {
        return make_syzygy(jd_tdb, *birth);
    }

    double newer_t = jd_tdb;
    double newer_f = birth->sin_elongation;
    const int steps = static_cast<int>(
        std::ceil(kSearchSpanDays / kStepDays));
    for (int step = 1; step <= steps; ++step) {
        const double older_t =
            jd_tdb - kStepDays * step;
        const auto older =
            evaluate_syzygy(provider, older_t);
        if (!older) {
            return std::unexpected(older.error());
        }
        if (std::abs(older->sin_elongation) <=
            kSinTolerance) {
            return make_syzygy(older_t, *older);
        }
        const bool crosses =
            (older->sin_elongation < 0.0 &&
             newer_f > 0.0) ||
            (older->sin_elongation > 0.0 &&
             newer_f < 0.0);
        if (crosses) {
            double low = older_t;
            double high = newer_t;
            double low_f = older->sin_elongation;
            for (int iteration = 0;
                 iteration < 60; ++iteration) {
                const double middle =
                    0.5 * (low + high);
                const auto middle_eval =
                    evaluate_syzygy(provider, middle);
                if (!middle_eval) {
                    return std::unexpected(
                        middle_eval.error());
                }
                const double middle_f =
                    middle_eval->sin_elongation;
                if (std::abs(middle_f) <=
                    kSinTolerance) {
                    return make_syzygy(
                        middle, *middle_eval);
                }
                if ((low_f < 0.0 &&
                     middle_f < 0.0) ||
                    (low_f > 0.0 &&
                     middle_f > 0.0)) {
                    low = middle;
                    low_f = middle_f;
                } else {
                    high = middle;
                }
            }
            const double root = 0.5 * (low + high);
            const auto root_eval =
                evaluate_syzygy(provider, root);
            if (!root_eval) {
                return std::unexpected(
                    root_eval.error());
            }
            return make_syzygy(root, *root_eval);
        }
        newer_t = older_t;
        newer_f = older->sin_elongation;
    }
    return std::unexpected(
        "no prenatal syzygy within 16 days");
}

std::expected<ReturnMoment, std::string>
find_return(const EphemerisProvider& provider, ReturnBody body,
            double natal_longitude_deg, double target_jd_tdb,
            double search_span_days) {
    if (body != ReturnBody::Sun && body != ReturnBody::Moon) {
        return std::unexpected("return body must be Sun or Moon");
    }
    if (!std::isfinite(natal_longitude_deg)) {
        return std::unexpected("natal longitude must be finite");
    }
    if (!std::isfinite(target_jd_tdb)) {
        return std::unexpected("target_jd_tdb must be finite");
    }
    if (!std::isfinite(search_span_days) || search_span_days <= 0.0) {
        return std::unexpected("search_span_days must be positive");
    }
    constexpr double kMaxSearchSpanDays = 30.0;
    if (search_span_days > kMaxSearchSpanDays) {
        return std::unexpected(
            "search_span_days must be at most 30 days");
    }
    const double natal = normalize_degrees(natal_longitude_deg);
    const double start = target_jd_tdb - search_span_days;
    const double end = target_jd_tdb + search_span_days;
    constexpr double kStepDays = 0.25;
    constexpr double kLongitudeToleranceDeg = 1e-9;
    const auto signed_difference =
        [&](double jd) -> std::expected<double, std::string> {
        const auto longitude = return_longitude(provider, body, jd);
        if (!longitude) {
            return std::unexpected(longitude.error());
        }
        return std::remainder(*longitude - natal, 360.0);
    };
    std::optional<ReturnMoment> best;
    const auto consider =
        [&](double jd) -> std::expected<void, std::string> {
        const auto longitude = return_longitude(provider, body, jd);
        if (!longitude) {
            return std::unexpected(longitude.error());
        }
        ReturnMoment moment{body, jd, *longitude, jd - target_jd_tdb};
        if (!best ||
            std::abs(moment.delta_days) < std::abs(best->delta_days) ||
            (std::abs(moment.delta_days) ==
                 std::abs(best->delta_days) &&
             moment.jd_tdb < best->jd_tdb)) {
            best = moment;
        }
        return {};
    };
    const auto first = signed_difference(start);
    if (!first) {
        return std::unexpected(first.error());
    }
    double previous_t = start;
    double previous_f = *first;
    if (std::abs(previous_f) <= kLongitudeToleranceDeg) {
        if (const auto added = consider(start); !added) {
            return std::unexpected(added.error());
        }
    }
    const auto steps = static_cast<int>(
        std::ceil((end - start) / kStepDays));
    for (int index = 1; index <= steps; ++index) {
        const double t =
            std::min(start + kStepDays * static_cast<double>(index),
                     end);
        const auto current = signed_difference(t);
        if (!current) {
            return std::unexpected(current.error());
        }
        const double f = *current;
        if (std::abs(f) <= kLongitudeToleranceDeg) {
            if (const auto added = consider(t); !added) {
                return std::unexpected(added.error());
            }
        } else if (previous_f < 0.0 && f > 0.0) {
            double low = previous_t;
            double high = t;
            for (int iteration = 0; iteration < 60; ++iteration) {
                const double middle = 0.5 * (low + high);
                const auto middle_f = signed_difference(middle);
                if (!middle_f) {
                    return std::unexpected(middle_f.error());
                }
                if (*middle_f < 0.0) {
                    low = middle;
                } else {
                    high = middle;
                }
            }
            const double root = 0.5 * (low + high);
            if (const auto added = consider(root); !added) {
                return std::unexpected(added.error());
            }
        }
        previous_t = t;
        previous_f = f;
        if (t >= end) {
            break;
        }
    }
    if (!best) {
        return std::unexpected(
            body == ReturnBody::Sun
                ? "no solar return found within the search window"
                : "no lunar return found within the search window");
    }
    return *best;
}

std::expected<MoonIllumination, std::string>
moon_illumination(const EphemerisProvider& provider, double jd_tdb) {
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected(
            "moon illumination requires a finite TDB Julian day");
    }
    const auto sun = provider.apparent_geocentric_ecliptic(
        Body::Sun, jd_tdb);
    if (!sun) {
        return std::unexpected(
            "moon illumination Sun: " + sun.error());
    }
    const auto moon = provider.apparent_geocentric_ecliptic(
        Body::Moon, jd_tdb);
    if (!moon) {
        return std::unexpected(
            "moon illumination Moon: " + moon.error());
    }
    const auto finite = [](const EclipticPosition& position) {
        return std::isfinite(position.longitude_deg) &&
               std::isfinite(position.latitude_deg) &&
               std::isfinite(position.distance_km);
    };
    if (!finite(*sun) || !finite(*moon)) {
        return std::unexpected(
            "moon illumination requires finite geocentric "
            "positions");
    }
    if (!(sun->distance_km > 0.0) ||
        !(moon->distance_km > 0.0)) {
        return std::unexpected(
            "moon illumination requires positive distances");
    }
    constexpr double kRadiansToDegrees = 180.0 / kPi;
    constexpr double kDegreesToRadians = kPi / 180.0;
    const double elongation = normalize_degrees(
        moon->longitude_deg - sun->longitude_deg);
    const double sun_latitude = sun->latitude_deg * kDegreesToRadians;
    const double moon_latitude = moon->latitude_deg * kDegreesToRadians;
    double cos_psi =
        std::cos(sun_latitude) * std::cos(moon_latitude) *
            std::cos(elongation * kDegreesToRadians) +
        std::sin(sun_latitude) * std::sin(moon_latitude);
    cos_psi = std::clamp(cos_psi, -1.0, 1.0);
    const double sin_psi =
        std::sqrt(std::max(0.0, 1.0 - cos_psi * cos_psi));
    const double sun_distance = sun->distance_km;
    const double moon_distance = moon->distance_km;
    const double phase_angle = std::atan2(
        sun_distance * sin_psi,
        moon_distance - sun_distance * cos_psi) *
        kRadiansToDegrees;
    const double illuminated =
        0.5 * (1.0 + std::cos(phase_angle * kDegreesToRadians));
    return MoonIllumination{
        elongation,
        phase_angle,
        illuminated,
        moon_distance,
        sun_distance,
        elongation > 0.0 && elongation < 180.0,
    };
}

namespace {

constexpr double kLunarEclipseEarthRadiusKm = 6378.137;
constexpr double kLunarEclipseMoonRadiusKm = 1737.4;
constexpr double kLunarEclipseSunRadiusKm = 695700.0;

[[nodiscard]] std::expected<LunarEclipseState, std::string>
lunar_eclipse_state_impl(const EphemerisProvider& provider,
                         double jd_tdb,
                         LunarEclipseShadowModel shadow_model) {
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected(
            "lunar eclipse requires a finite TDB Julian day");
    }
    const auto sun = provider.apparent_geocentric_ecliptic(
        Body::Sun, jd_tdb);
    if (!sun) {
        return std::unexpected(
            "lunar eclipse Sun: " + sun.error());
    }
    const auto moon = provider.apparent_geocentric_ecliptic(
        Body::Moon, jd_tdb);
    if (!moon) {
        return std::unexpected(
            "lunar eclipse Moon: " + moon.error());
    }
    const auto finite = [](const EclipticPosition& position) {
        return std::isfinite(position.longitude_deg) &&
               std::isfinite(position.latitude_deg) &&
               std::isfinite(position.distance_km);
    };
    if (!finite(*sun) || !finite(*moon)) {
        return std::unexpected(
            "lunar eclipse requires finite geocentric positions");
    }
    if (!(sun->distance_km > 0.0) ||
        !(moon->distance_km > 0.0)) {
        return std::unexpected(
            "lunar eclipse requires positive distances");
    }
    constexpr double kRadiansToDegrees = 180.0 / kPi;
    constexpr double kDegreesToRadians = kPi / 180.0;
    const double sun_latitude =
        sun->latitude_deg * kDegreesToRadians;
    const double moon_latitude =
        moon->latitude_deg * kDegreesToRadians;
    const double cos_psi =
        std::cos(sun_latitude) * std::cos(moon_latitude) *
            std::cos(normalize_degrees(
                         moon->longitude_deg -
                         sun->longitude_deg) *
                     kDegreesToRadians) +
        std::sin(sun_latitude) * std::sin(moon_latitude);
    const double clamped_cos_psi =
        std::clamp(cos_psi, -1.0, 1.0);
    const double sin_psi = std::sqrt(std::max(
        0.0, 1.0 - clamped_cos_psi * clamped_cos_psi));
    const double separation =
        std::atan2(sin_psi, -clamped_cos_psi) *
        kRadiansToDegrees;
    double umbra_radius = 0.0;
    double penumbra_radius = 0.0;
    if (shadow_model ==
        LunarEclipseShadowModel::Geometric) {
        const double umbra_radius_km =
            kLunarEclipseEarthRadiusKm -
            moon->distance_km *
                (kLunarEclipseSunRadiusKm -
                 kLunarEclipseEarthRadiusKm) /
                sun->distance_km;
        const double penumbra_radius_km =
            kLunarEclipseEarthRadiusKm +
            moon->distance_km *
                (kLunarEclipseSunRadiusKm +
                 kLunarEclipseEarthRadiusKm) /
                sun->distance_km;
        umbra_radius =
            std::asin(std::clamp(
                          umbra_radius_km /
                              moon->distance_km,
                          0.0, 1.0)) *
            kRadiansToDegrees;
        penumbra_radius =
            std::asin(std::clamp(
                          penumbra_radius_km /
                              moon->distance_km,
                          0.0, 1.0)) *
            kRadiansToDegrees;
    } else {
        const double moon_parallax =
            std::asin(std::clamp(
                kLunarEclipseEarthRadiusKm /
                    moon->distance_km,
                0.0, 1.0));
        const double sun_semidiameter =
            std::asin(std::clamp(
                kLunarEclipseSunRadiusKm /
                    sun->distance_km,
                0.0, 1.0));
        const double sun_parallax =
            std::asin(std::clamp(
                kLunarEclipseEarthRadiusKm /
                    sun->distance_km,
                0.0, 1.0));
        if (shadow_model ==
            LunarEclipseShadowModel::Danjon) {
            umbra_radius =
                (1.01 * moon_parallax -
                 sun_semidiameter + sun_parallax) *
                kRadiansToDegrees;
            penumbra_radius =
                (1.01 * moon_parallax +
                 sun_semidiameter + sun_parallax) *
                kRadiansToDegrees;
        } else {
            const double scaled_parallax =
                0.998340 * moon_parallax;
            umbra_radius =
                1.02 *
                (scaled_parallax - sun_semidiameter +
                 sun_parallax) *
                kRadiansToDegrees;
            penumbra_radius =
                1.02 *
                (scaled_parallax + sun_semidiameter +
                 sun_parallax) *
                kRadiansToDegrees;
        }
    }
    const double moon_radius =
        std::asin(std::clamp(
                      kLunarEclipseMoonRadiusKm /
                          moon->distance_km,
                      0.0, 1.0)) *
        kRadiansToDegrees;
    if (!(moon_radius > 0.0)) {
        return std::unexpected(
            "lunar eclipse requires a positive Moon "
            "angular radius");
    }
    LunarEclipseState state;
    state.separation_deg = separation;
    state.umbral_radius_deg = umbra_radius;
    state.penumbral_radius_deg = penumbra_radius;
    state.moon_radius_deg = moon_radius;
    state.umbral_magnitude =
        (umbra_radius + moon_radius - separation) /
        (2.0 * moon_radius);
    state.penumbral_magnitude =
        (penumbra_radius + moon_radius - separation) /
        (2.0 * moon_radius);
    if (separation >= penumbra_radius + moon_radius) {
        state.kind = LunarEclipseKind::None;
    } else if (separation >= umbra_radius + moon_radius) {
        state.kind = LunarEclipseKind::Penumbral;
    } else if (separation > umbra_radius - moon_radius) {
        state.kind = LunarEclipseKind::Partial;
    } else {
        state.kind = LunarEclipseKind::Total;
    }
    return state;
}

}  // namespace

std::string_view lunar_eclipse_name(LunarEclipseKind kind) noexcept {
    switch (kind) {
    case LunarEclipseKind::None:
        return "无月食";
    case LunarEclipseKind::Penumbral:
        return "半影月食";
    case LunarEclipseKind::Partial:
        return "月偏食";
    case LunarEclipseKind::Total:
        return "月全食";
    }
    return {};
}

std::expected<LunarEclipseState, std::string>
lunar_eclipse_state(const EphemerisProvider& provider, double jd_tdb,
                    const LunarEclipseOptions& options) {
    return lunar_eclipse_state_impl(
        provider, jd_tdb, options.shadow_model);
}

std::expected<std::vector<LunarEclipseEvent>, std::string>
find_lunar_eclipses(const EphemerisProvider& provider,
                    double start_jd_tdb, double end_jd_tdb,
                    const LunarEclipseOptions& options) {
    const auto phases =
        lunar_phase_times(provider, start_jd_tdb, end_jd_tdb);
    if (!phases) {
        return std::unexpected(
            "lunar eclipse search: " + phases.error());
    }
    const auto separation_at = [&](double jd_tdb)
        -> std::expected<double, std::string> {
        const auto state =
            lunar_eclipse_state_impl(
                provider, jd_tdb, options.shadow_model);
        if (!state) {
            return std::unexpected(state.error());
        }
        return state->separation_deg;
    };
    std::vector<LunarEclipseEvent> events;
    constexpr double kHalfWindowDays = 1.0;
    constexpr int kSamples = 40;
    constexpr double kStepDays =
        2.0 * kHalfWindowDays /
        static_cast<double>(kSamples);
    constexpr double kGoldenRatio = 0.6180339887498949;
    for (const auto& phase : *phases) {
        if (phase.kind != LunarPhaseKind::FullMoon) {
            continue;
        }
        const double center = phase.jd_tdb;
        double best_jd = center;
        double best_separation =
            std::numeric_limits<double>::infinity();
        for (int index = 0; index <= kSamples; ++index) {
            const double jd =
                center - kHalfWindowDays +
                kStepDays * static_cast<double>(index);
            const auto separation = separation_at(jd);
            if (!separation) {
                return std::unexpected(
                    "lunar eclipse search: " +
                    separation.error());
            }
            if (*separation < best_separation) {
                best_separation = *separation;
                best_jd = jd;
            }
        }
        double low = std::max(
            center - kHalfWindowDays,
            best_jd - kStepDays);
        double high = std::min(
            center + kHalfWindowDays,
            best_jd + kStepDays);
        double x1 = high - kGoldenRatio * (high - low);
        double x2 = low + kGoldenRatio * (high - low);
        auto f1 = separation_at(x1);
        if (!f1) {
            return std::unexpected(
                "lunar eclipse search: " + f1.error());
        }
        auto f2 = separation_at(x2);
        if (!f2) {
            return std::unexpected(
                "lunar eclipse search: " + f2.error());
        }
        for (int index = 0; index < 60; ++index) {
            if (*f1 < *f2) {
                high = x2;
                x2 = x1;
                f2 = f1;
                x1 = high - kGoldenRatio * (high - low);
                f1 = separation_at(x1);
                if (!f1) {
                    return std::unexpected(
                        "lunar eclipse search: " +
                        f1.error());
                }
            } else {
                low = x1;
                x1 = x2;
                f1 = f2;
                x2 = low + kGoldenRatio * (high - low);
                f2 = separation_at(x2);
                if (!f2) {
                    return std::unexpected(
                        "lunar eclipse search: " +
                        f2.error());
                }
            }
        }
        const double maximum = 0.5 * (low + high);
        const auto state =
            lunar_eclipse_state_impl(
                provider, maximum, options.shadow_model);
        if (!state) {
            return std::unexpected(
                "lunar eclipse search: " + state.error());
        }
        if (state->kind == LunarEclipseKind::None) {
            continue;
        }
        LunarEclipseEvent event;
        event.kind = state->kind;
        event.maximum_jd_tdb = maximum;
        event.separation_deg = state->separation_deg;
        event.umbral_radius_deg = state->umbral_radius_deg;
        event.penumbral_radius_deg = state->penumbral_radius_deg;
        event.moon_radius_deg = state->moon_radius_deg;
        event.umbral_magnitude = state->umbral_magnitude;
        event.penumbral_magnitude = state->penumbral_magnitude;
        events.push_back(event);
    }
    return events;
}

namespace {

enum class LunarEclipseContactBoundary {
    PenumbralOuter,
    UmbralOuter,
    UmbralInner,
};

[[nodiscard]] std::expected<double, std::string>
lunar_eclipse_contact_function(
    const EphemerisProvider& provider, double jd_tdb,
    LunarEclipseContactBoundary boundary,
    LunarEclipseShadowModel shadow_model) {
    const auto state = lunar_eclipse_state_impl(
        provider, jd_tdb, shadow_model);
    if (!state) {
        return std::unexpected(state.error());
    }
    double radius = 0.0;
    switch (boundary) {
    case LunarEclipseContactBoundary::PenumbralOuter:
        radius = state->penumbral_radius_deg +
                 state->moon_radius_deg;
        break;
    case LunarEclipseContactBoundary::UmbralOuter:
        radius = state->umbral_radius_deg +
                 state->moon_radius_deg;
        break;
    case LunarEclipseContactBoundary::UmbralInner:
        radius = state->umbral_radius_deg -
                 state->moon_radius_deg;
        break;
    }
    return state->separation_deg - radius;
}

[[nodiscard]] std::expected<std::optional<double>, std::string>
find_lunar_eclipse_contact(
    const EphemerisProvider& provider, double maximum_jd_tdb,
    LunarEclipseContactBoundary boundary, double direction,
    LunarEclipseShadowModel shadow_model) {
    constexpr double kStepDays = 0.02;
    constexpr double kMaxSpanDays = 0.5;
    const auto center =
        lunar_eclipse_contact_function(
            provider, maximum_jd_tdb, boundary,
            shadow_model);
    if (!center) {
        return std::unexpected(center.error());
    }
    if (*center >= -1e-15) {
        if (*center > 0.0) {
            return std::optional<double>{};
        }
        return std::optional<double>{maximum_jd_tdb};
    }
    double inside = maximum_jd_tdb;
    double outside = maximum_jd_tdb;
    bool bracketed = false;
    for (int index = 1;
         kStepDays * static_cast<double>(index) <=
             kMaxSpanDays + 1e-12;
         ++index) {
        const double jd =
            maximum_jd_tdb +
            direction * kStepDays *
                static_cast<double>(index);
        const auto value =
            lunar_eclipse_contact_function(
                provider, jd, boundary, shadow_model);
        if (!value) {
            return std::unexpected(value.error());
        }
        if (*value > 0.0) {
            outside = jd;
            bracketed = true;
            break;
        }
        inside = jd;
    }
    if (!bracketed) {
        return std::optional<double>{};
    }
    double low = inside;
    double high = outside;
    for (int index = 0; index < 60; ++index) {
        const double mid = 0.5 * (low + high);
        const auto value =
            lunar_eclipse_contact_function(
                provider, mid, boundary, shadow_model);
        if (!value) {
            return std::unexpected(value.error());
        }
        if (*value > 0.0) {
            high = mid;
        } else {
            low = mid;
        }
    }
    return std::optional<double>{
        0.5 * (low + high)};
}

}  // namespace

std::expected<LunarEclipseContacts, std::string>
lunar_eclipse_contacts(const EphemerisProvider& provider,
                       double maximum_jd_tdb,
                       const LunarEclipseOptions& options) {
    const auto state = lunar_eclipse_state_impl(
        provider, maximum_jd_tdb, options.shadow_model);
    if (!state) {
        return std::unexpected(
            "lunar eclipse contacts: " + state.error());
    }
    if (state->kind == LunarEclipseKind::None) {
        return std::unexpected(
            "lunar eclipse contacts require an "
            "eclipse at the given time");
    }
    LunarEclipseContacts contacts;
    contacts.kind = state->kind;
    contacts.maximum_jd_tdb = maximum_jd_tdb;
    const auto fill_required =
        [&](LunarEclipseContactBoundary boundary,
            double direction, std::optional<double>& slot,
            const char* label)
        -> std::expected<void, std::string> {
        auto root = find_lunar_eclipse_contact(
            provider, maximum_jd_tdb, boundary,
            direction, options.shadow_model);
        if (!root) {
            return std::unexpected(
                "lunar eclipse contacts: " + root.error());
        }
        if (!*root) {
            return std::unexpected(
                std::string(
                    "lunar eclipse contacts did not "
                    "bracket ") +
                label);
        }
        slot = **root;
        return {};
    };
    if (const auto result = fill_required(
            LunarEclipseContactBoundary::PenumbralOuter,
            -1.0, contacts.p1_jd_tdb, "P1");
        !result) {
        return std::unexpected(result.error());
    }
    if (const auto result = fill_required(
            LunarEclipseContactBoundary::PenumbralOuter,
            1.0, contacts.p4_jd_tdb, "P4");
        !result) {
        return std::unexpected(result.error());
    }
    const bool has_umbral =
        state->kind == LunarEclipseKind::Partial ||
        state->kind == LunarEclipseKind::Total;
    const bool has_total =
        state->kind == LunarEclipseKind::Total;
    if (has_umbral) {
        if (const auto result = fill_required(
                LunarEclipseContactBoundary::UmbralOuter,
                -1.0, contacts.u1_jd_tdb, "U1");
            !result) {
            return std::unexpected(result.error());
        }
        if (const auto result = fill_required(
                LunarEclipseContactBoundary::UmbralOuter,
                1.0, contacts.u4_jd_tdb, "U4");
            !result) {
            return std::unexpected(result.error());
        }
    }
    if (has_total) {
        if (const auto result = fill_required(
                LunarEclipseContactBoundary::UmbralInner,
                -1.0, contacts.u2_jd_tdb, "U2");
            !result) {
            return std::unexpected(result.error());
        }
        if (const auto result = fill_required(
                LunarEclipseContactBoundary::UmbralInner,
                1.0, contacts.u3_jd_tdb, "U3");
            !result) {
            return std::unexpected(result.error());
        }
    }
    return contacts;
}

namespace {

constexpr double kSolarEclipseEarthRadiusKm = 6378.137;
constexpr double kSolarEclipseMoonRadiusKm = 1737.4;
constexpr double kSolarEclipseSunRadiusKm = 695700.0;

struct SolarEclipseGeometry {
    double axis_distance_km = 0.0;
    double gamma = 0.0;
    double penumbral_radius_km = 0.0;
    double umbral_radius_km = 0.0;
    double separation_deg = 0.0;
    double sun_radius_deg = 0.0;
    double moon_radius_deg = 0.0;
    SolarEclipseKind kind = SolarEclipseKind::None;
};

[[nodiscard]] std::expected<SolarEclipseGeometry, std::string>
solar_eclipse_geometry(const EphemerisProvider& provider,
                       double jd_tdb) {
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected(
            "solar eclipse requires a finite TDB Julian day");
    }
    const auto sun = provider.apparent_geocentric_ecliptic(
        Body::Sun, jd_tdb);
    if (!sun) {
        return std::unexpected(
            "solar eclipse Sun: " + sun.error());
    }
    const auto moon = provider.apparent_geocentric_ecliptic(
        Body::Moon, jd_tdb);
    if (!moon) {
        return std::unexpected(
            "solar eclipse Moon: " + moon.error());
    }
    const auto finite = [](const EclipticPosition& position) {
        return std::isfinite(position.longitude_deg) &&
               std::isfinite(position.latitude_deg) &&
               std::isfinite(position.distance_km);
    };
    if (!finite(*sun) || !finite(*moon)) {
        return std::unexpected(
            "solar eclipse requires finite geocentric positions");
    }
    if (!(sun->distance_km > 0.0) ||
        !(moon->distance_km > 0.0)) {
        return std::unexpected(
            "solar eclipse requires positive distances");
    }
    constexpr double kRadiansToDegrees = 180.0 / kPi;
    constexpr double kDegreesToRadians = kPi / 180.0;
    const auto position_vector =
        [kDegreesToRadians](const EclipticPosition& position) {
            const double longitude =
                position.longitude_deg * kDegreesToRadians;
            const double latitude =
                position.latitude_deg * kDegreesToRadians;
            return std::array<double, 3>{
                position.distance_km * std::cos(latitude) *
                    std::cos(longitude),
                position.distance_km * std::cos(latitude) *
                    std::sin(longitude),
                position.distance_km * std::sin(latitude),
            };
        };
    const auto dot = [](const std::array<double, 3>& left,
                        const std::array<double, 3>& right) {
        return left[0] * right[0] + left[1] * right[1] +
               left[2] * right[2];
    };
    const auto norm = [&dot](const std::array<double, 3>& value) {
        return std::sqrt(dot(value, value));
    };
    const auto subtract =
        [](const std::array<double, 3>& left,
           const std::array<double, 3>& right) {
            return std::array<double, 3>{
                left[0] - right[0], left[1] - right[1],
                left[2] - right[2]};
        };
    const auto scale = [](const std::array<double, 3>& value,
                          double factor) {
        return std::array<double, 3>{
            value[0] * factor, value[1] * factor,
            value[2] * factor};
    };
    const auto sun_vector = position_vector(*sun);
    const auto moon_vector = position_vector(*moon);
    const auto sun_moon = subtract(moon_vector, sun_vector);
    const double sun_moon_distance = norm(sun_moon);
    if (!(sun_moon_distance > 0.0) ||
        !std::isfinite(sun_moon_distance)) {
        return std::unexpected(
            "solar eclipse requires distinct Sun and Moon");
    }
    const auto axis = scale(sun_moon, 1.0 / sun_moon_distance);
    const double moon_projection = dot(moon_vector, axis);
    const auto perpendicular = subtract(
        moon_vector, scale(axis, moon_projection));
    const double axis_distance = norm(perpendicular);
    const double plane_distance = -moon_projection;
    const double penumbra_angle = std::asin(std::clamp(
        (kSolarEclipseSunRadiusKm +
         kSolarEclipseMoonRadiusKm) /
            sun_moon_distance,
        0.0, 1.0));
    const double umbra_angle = std::asin(std::clamp(
        (kSolarEclipseSunRadiusKm -
         kSolarEclipseMoonRadiusKm) /
            sun_moon_distance,
        0.0, 1.0));
    const double penumbral_radius =
        kSolarEclipseMoonRadiusKm +
        plane_distance * std::tan(penumbra_angle);
    const double umbral_radius =
        kSolarEclipseMoonRadiusKm -
        plane_distance * std::tan(umbra_angle);
    SolarEclipseKind kind = SolarEclipseKind::None;
    if (axis_distance > kSolarEclipseEarthRadiusKm +
                            penumbral_radius) {
        kind = SolarEclipseKind::None;
    } else if (axis_distance < kSolarEclipseEarthRadiusKm) {
        const double half_chord = std::sqrt(std::max(
            0.0,
            kSolarEclipseEarthRadiusKm *
                    kSolarEclipseEarthRadiusKm -
                axis_distance * axis_distance));
        const double near_radius =
            umbral_radius +
            half_chord * std::tan(umbra_angle);
        const double far_radius =
            umbral_radius -
            half_chord * std::tan(umbra_angle);
        if (near_radius > 0.0 && far_radius > 0.0) {
            kind = SolarEclipseKind::Total;
        } else if (near_radius < 0.0 && far_radius < 0.0) {
            kind = SolarEclipseKind::Annular;
        } else {
            kind = SolarEclipseKind::Hybrid;
        }
    } else if (axis_distance - kSolarEclipseEarthRadiusKm <
               std::abs(umbral_radius)) {
        kind = umbral_radius > 0.0
                   ? SolarEclipseKind::Total
                   : SolarEclipseKind::Annular;
    } else {
        kind = SolarEclipseKind::Partial;
    }
    const double gamma_sign =
        moon->latitude_deg > sun->latitude_deg
            ? 1.0
            : (moon->latitude_deg < sun->latitude_deg
                   ? -1.0
                   : 0.0);
    const double cosine = std::clamp(
        dot(sun_vector, moon_vector) /
            (sun->distance_km * moon->distance_km),
        -1.0, 1.0);
    SolarEclipseGeometry geometry;
    geometry.axis_distance_km = axis_distance;
    geometry.gamma =
        gamma_sign * axis_distance /
        kSolarEclipseEarthRadiusKm;
    geometry.penumbral_radius_km = penumbral_radius;
    geometry.umbral_radius_km = umbral_radius;
    geometry.separation_deg =
        std::acos(cosine) * kRadiansToDegrees;
    geometry.sun_radius_deg =
        std::asin(std::clamp(
            kSolarEclipseSunRadiusKm / sun->distance_km,
            0.0, 1.0)) *
        kRadiansToDegrees;
    geometry.moon_radius_deg =
        std::asin(std::clamp(
            kSolarEclipseMoonRadiusKm / moon->distance_km,
            0.0, 1.0)) *
        kRadiansToDegrees;
    geometry.kind = kind;
    return geometry;
}

}  // namespace

std::string_view solar_eclipse_name(
    SolarEclipseKind kind) noexcept {
    switch (kind) {
    case SolarEclipseKind::None:
        return "无日食";
    case SolarEclipseKind::Partial:
        return "日偏食";
    case SolarEclipseKind::Annular:
        return "日环食";
    case SolarEclipseKind::Total:
        return "日全食";
    case SolarEclipseKind::Hybrid:
        return "全环食";
    }
    return {};
}

std::expected<SolarEclipseState, std::string>
solar_eclipse_state(const EphemerisProvider& provider,
                    double jd_tdb) {
    const auto geometry =
        solar_eclipse_geometry(provider, jd_tdb);
    if (!geometry) {
        return std::unexpected(geometry.error());
    }
    return SolarEclipseState{
        geometry->kind,
        geometry->separation_deg,
        geometry->sun_radius_deg,
        geometry->moon_radius_deg,
        geometry->gamma,
        geometry->axis_distance_km,
        geometry->umbral_radius_km,
        geometry->penumbral_radius_km,
    };
}

std::expected<std::vector<SolarEclipseEvent>, std::string>
find_solar_eclipses(const EphemerisProvider& provider,
                    double start_jd_tdb,
                    double end_jd_tdb) {
    const auto phases =
        lunar_phase_times(provider, start_jd_tdb, end_jd_tdb);
    if (!phases) {
        return std::unexpected(
            "solar eclipse search: " + phases.error());
    }
    const auto axis_distance_at = [&](double jd_tdb)
        -> std::expected<double, std::string> {
        const auto geometry =
            solar_eclipse_geometry(provider, jd_tdb);
        if (!geometry) {
            return std::unexpected(geometry.error());
        }
        return geometry->axis_distance_km;
    };
    std::vector<SolarEclipseEvent> events;
    constexpr double kHalfWindowDays = 1.0;
    constexpr int kSamples = 40;
    constexpr double kStepDays =
        2.0 * kHalfWindowDays /
        static_cast<double>(kSamples);
    constexpr double kGoldenRatio = 0.6180339887498949;
    for (const auto& phase : *phases) {
        if (phase.kind != LunarPhaseKind::NewMoon) {
            continue;
        }
        const double center = phase.jd_tdb;
        double best_jd = center;
        double best_distance =
            std::numeric_limits<double>::infinity();
        for (int index = 0; index <= kSamples; ++index) {
            const double jd =
                center - kHalfWindowDays +
                kStepDays * static_cast<double>(index);
            const auto distance = axis_distance_at(jd);
            if (!distance) {
                return std::unexpected(
                    "solar eclipse search: " +
                    distance.error());
            }
            if (*distance < best_distance) {
                best_distance = *distance;
                best_jd = jd;
            }
        }
        double low = std::max(
            center - kHalfWindowDays,
            best_jd - kStepDays);
        double high = std::min(
            center + kHalfWindowDays,
            best_jd + kStepDays);
        double x1 = high - kGoldenRatio * (high - low);
        double x2 = low + kGoldenRatio * (high - low);
        auto f1 = axis_distance_at(x1);
        if (!f1) {
            return std::unexpected(
                "solar eclipse search: " + f1.error());
        }
        auto f2 = axis_distance_at(x2);
        if (!f2) {
            return std::unexpected(
                "solar eclipse search: " + f2.error());
        }
        for (int index = 0; index < 60; ++index) {
            if (*f1 < *f2) {
                high = x2;
                x2 = x1;
                f2 = f1;
                x1 = high - kGoldenRatio * (high - low);
                f1 = axis_distance_at(x1);
                if (!f1) {
                    return std::unexpected(
                        "solar eclipse search: " +
                        f1.error());
                }
            } else {
                low = x1;
                x1 = x2;
                f1 = f2;
                x2 = low + kGoldenRatio * (high - low);
                f2 = axis_distance_at(x2);
                if (!f2) {
                    return std::unexpected(
                        "solar eclipse search: " +
                        f2.error());
                }
            }
        }
        const double maximum = 0.5 * (low + high);
        const auto geometry =
            solar_eclipse_geometry(provider, maximum);
        if (!geometry) {
            return std::unexpected(
                "solar eclipse search: " + geometry.error());
        }
        if (geometry->kind == SolarEclipseKind::None) {
            continue;
        }
        SolarEclipseEvent event;
        event.kind = geometry->kind;
        event.maximum_jd_tdb = maximum;
        event.separation_deg = geometry->separation_deg;
        event.sun_radius_deg = geometry->sun_radius_deg;
        event.moon_radius_deg = geometry->moon_radius_deg;
        event.gamma = geometry->gamma;
        event.axis_distance_km = geometry->axis_distance_km;
        event.umbral_radius_km = geometry->umbral_radius_km;
        event.penumbral_radius_km =
            geometry->penumbral_radius_km;
        events.push_back(event);
    }
    return events;
}

std::expected<SolarEclipseContacts, std::string>
solar_eclipse_contacts(const EphemerisProvider& provider,
                       double maximum_jd_tdb) {
    if (!std::isfinite(maximum_jd_tdb)) {
        return std::unexpected(
            "solar eclipse contacts requires a finite "
            "maximum TDB Julian day");
    }
    const auto state =
        solar_eclipse_state(provider, maximum_jd_tdb);
    if (!state) {
        return std::unexpected(
            "solar eclipse contacts: " + state.error());
    }
    if (state->kind == SolarEclipseKind::None) {
        return std::unexpected(
            "solar eclipse contacts require an eclipse at "
            "the given time");
    }
    const auto penumbral = [&](double jd_tdb)
        -> std::expected<double, std::string> {
        const auto geometry =
            solar_eclipse_geometry(provider, jd_tdb);
        if (!geometry) {
            return std::unexpected(geometry.error());
        }
        return geometry->axis_distance_km -
               (kSolarEclipseEarthRadiusKm +
                geometry->penumbral_radius_km);
    };
    const auto central = [&](double jd_tdb)
        -> std::expected<double, std::string> {
        const auto geometry =
            solar_eclipse_geometry(provider, jd_tdb);
        if (!geometry) {
            return std::unexpected(geometry.error());
        }
        return geometry->axis_distance_km -
               (kSolarEclipseEarthRadiusKm +
                std::abs(geometry->umbral_radius_km));
    };
    const auto contact_root =
        [&](double direction, const auto& value_at,
            const char* label)
        -> std::expected<double, std::string> {
        const auto center = value_at(maximum_jd_tdb);
        if (!center) {
            return std::unexpected(
                "solar eclipse contacts: " +
                center.error());
        }
        if (*center >= -1e-12) {
            if (*center > 1e-9) {
                return std::unexpected(
                    std::string(
                        "solar eclipse contacts requires "
                        "the maximum to lie inside the ") +
                    label + " condition");
            }
            return maximum_jd_tdb;
        }
        constexpr double kStepDays = 0.005;
        constexpr int kMaxSteps = 400;
        double inside = maximum_jd_tdb;
        for (int index = 1; index <= kMaxSteps; ++index) {
            const double jd =
                maximum_jd_tdb + direction * kStepDays *
                                     static_cast<double>(index);
            const auto value = value_at(jd);
            if (!value) {
                return std::unexpected(
                    "solar eclipse contacts: " +
                    value.error());
            }
            if (*value >= 0.0) {
                double negative_jd = inside;
                double positive_jd = jd;
                for (int iteration = 0;
                     iteration < 60; ++iteration) {
                    const double middle =
                        0.5 * (negative_jd + positive_jd);
                    const auto middle_value =
                        value_at(middle);
                    if (!middle_value) {
                        return std::unexpected(
                            "solar eclipse contacts: " +
                            middle_value.error());
                    }
                    if (*middle_value < 0.0) {
                        negative_jd = middle;
                    } else {
                        positive_jd = middle;
                    }
                }
                return 0.5 * (negative_jd + positive_jd);
            }
            inside = jd;
        }
        return std::unexpected(
            std::string("solar eclipse contacts could not "
                        "bracket ") +
            label);
    };
    SolarEclipseContacts contacts;
    contacts.kind = state->kind;
    contacts.maximum_jd_tdb = maximum_jd_tdb;
    const auto p1 =
        contact_root(-1.0, penumbral, "P1");
    if (!p1) {
        return std::unexpected(p1.error());
    }
    const auto p4 =
        contact_root(1.0, penumbral, "P4");
    if (!p4) {
        return std::unexpected(p4.error());
    }
    contacts.p1_jd_tdb = *p1;
    contacts.p4_jd_tdb = *p4;
    if (state->kind == SolarEclipseKind::Total ||
        state->kind == SolarEclipseKind::Annular ||
        state->kind == SolarEclipseKind::Hybrid) {
        const auto u1 =
            contact_root(-1.0, central, "U1");
        if (!u1) {
            return std::unexpected(u1.error());
        }
        const auto u4 =
            contact_root(1.0, central, "U4");
        if (!u4) {
            return std::unexpected(u4.error());
        }
        contacts.u1_jd_tdb = *u1;
        contacts.u4_jd_tdb = *u4;
    }
    return contacts;
}

std::expected<std::vector<LunarPhaseEvent>, std::string>
lunar_phase_times(const EphemerisProvider& provider,
                  double start_jd_tdb,
                  double end_jd_tdb) {
    if (!std::isfinite(start_jd_tdb) ||
        !std::isfinite(end_jd_tdb)) {
        return std::unexpected(
            "lunar phase times require finite start and "
            "end");
    }
    if (!(start_jd_tdb < end_jd_tdb)) {
        return std::unexpected(
            "lunar phase search end must be after start");
    }
    constexpr double kMaxSpanDays = 400.0;
    if (end_jd_tdb - start_jd_tdb > kMaxSpanDays) {
        return std::unexpected(
            "lunar phase search span must be at most 400 "
            "days");
    }

    const auto phase_angle_deg =
        [&](double jd_tdb)
        -> std::expected<double, std::string> {
        const auto sun =
            provider.apparent_geocentric_ecliptic(
                Body::Sun, jd_tdb);
        if (!sun) {
            return std::unexpected(
                "lunar phase Sun position: " +
                sun.error());
        }
        const auto moon =
            provider.apparent_geocentric_ecliptic(
                Body::Moon, jd_tdb);
        if (!moon) {
            return std::unexpected(
                "lunar phase Moon position: " +
                moon.error());
        }
        if (!std::isfinite(sun->longitude_deg) ||
            !std::isfinite(moon->longitude_deg)) {
            return std::unexpected(
                "lunar phase requires finite Sun and Moon "
                "longitudes");
        }
        return normalize_degrees(
            moon->longitude_deg -
            sun->longitude_deg);
    };

    constexpr std::array<LunarPhaseKind, 4> kKinds = {
        LunarPhaseKind::NewMoon,
        LunarPhaseKind::FirstQuarter,
        LunarPhaseKind::FullMoon,
        LunarPhaseKind::LastQuarter,
    };
    constexpr std::array<double, 4> kTargets = {
        0.0, 90.0, 180.0, 270.0,
    };
    const auto signed_difference =
        [](double angle, double target) {
        return std::remainder(angle - target, 360.0);
    };

    std::vector<LunarPhaseEvent> events;
    const auto start_angle =
        phase_angle_deg(start_jd_tdb);
    if (!start_angle) {
        return std::unexpected(start_angle.error());
    }
    for (std::size_t index = 0;
         index < kKinds.size(); ++index) {
        if (std::abs(signed_difference(
                *start_angle, kTargets[index])) <=
            1e-9) {
            events.push_back(
                {kKinds[index], start_jd_tdb});
        }
    }

    constexpr double kStepDays = 0.25;
    const int step_count = static_cast<int>(
        std::ceil((end_jd_tdb - start_jd_tdb) /
                  kStepDays));
    double previous_jd = start_jd_tdb;
    double previous_angle = *start_angle;
    for (int step = 1; step <= step_count; ++step) {
        const double current_jd =
            step == step_count
                ? end_jd_tdb
                : start_jd_tdb +
                      static_cast<double>(step) *
                          kStepDays;
        const auto current_angle =
            phase_angle_deg(current_jd);
        if (!current_angle) {
            return std::unexpected(
                current_angle.error());
        }
        for (std::size_t index = 0;
             index < kKinds.size(); ++index) {
            const double previous_difference =
                signed_difference(
                    previous_angle,
                    kTargets[index]);
            const double current_difference =
                signed_difference(
                    *current_angle,
                    kTargets[index]);
            if (!(previous_difference < 0.0 &&
                  current_difference >= 0.0)) {
                continue;
            }
            double root_jd = current_jd;
            if (current_difference > 0.0) {
                double low = previous_jd;
                double high = current_jd;
                for (int iteration = 0;
                     iteration < 60; ++iteration) {
                    const double middle =
                        0.5 * (low + high);
                    const auto middle_angle =
                        phase_angle_deg(middle);
                    if (!middle_angle) {
                        return std::unexpected(
                            middle_angle.error());
                    }
                    const double middle_difference =
                        signed_difference(
                            *middle_angle,
                            kTargets[index]);
                    if (middle_difference < 0.0) {
                        low = middle;
                    } else {
                        high = middle;
                    }
                }
                root_jd = 0.5 * (low + high);
            }
            events.push_back(
                {kKinds[index], root_jd});
        }
        previous_jd = current_jd;
        previous_angle = *current_angle;
    }

    std::sort(
        events.begin(), events.end(),
        [](const LunarPhaseEvent& left,
           const LunarPhaseEvent& right) {
            if (left.jd_tdb != right.jd_tdb) {
                return left.jd_tdb < right.jd_tdb;
            }
            return static_cast<unsigned>(left.kind) <
                   static_cast<unsigned>(right.kind);
        });
    std::vector<LunarPhaseEvent> deduplicated;
    deduplicated.reserve(events.size());
    for (const auto& event : events) {
        bool duplicate = false;
        for (const auto& existing : deduplicated) {
            if (existing.kind == event.kind &&
                std::abs(existing.jd_tdb -
                         event.jd_tdb) <= 1e-9) {
                duplicate = true;
                break;
            }
        }
        if (!duplicate) {
            deduplicated.push_back(event);
        }
    }
    return deduplicated;
}

std::expected<DraconicChart, std::string>
build_draconic_chart(
    const EphemerisProvider& provider,
    const Chart& natal,
    NodeModel node_model) {
    constexpr std::string_view kFeature =
        "draconic chart";
    if (!std::isfinite(natal.request.jd_tdb)) {
        return std::unexpected(
            std::string(kFeature) +
            ": natal jd_tdb must be finite");
    }
    if (node_model != NodeModel::TrueNode &&
        node_model != NodeModel::MeanNode) {
        return std::unexpected(
            std::string(kFeature) +
            ": node model is invalid");
    }
    const auto lunar =
        provider.lunar_points(natal.request.jd_tdb);
    if (!lunar) {
        return std::unexpected(
            std::string(kFeature) + ": " +
            lunar.error());
    }
    const double raw_node =
        node_model == NodeModel::TrueNode
            ? lunar->true_node_deg
            : lunar->mean_node_deg;
    if (!std::isfinite(raw_node)) {
        return std::unexpected(
            std::string(kFeature) +
            ": node longitude must be finite");
    }
    const double node_longitude =
        normalize_degrees(raw_node);
    const auto longitudes =
        collect_point_longitudes(natal, kFeature);
    if (!longitudes) {
        return std::unexpected(longitudes.error());
    }
    for (const double cusp :
         natal.houses.cusp_longitudes_deg) {
        if (!std::isfinite(cusp)) {
            return std::unexpected(
                std::string(kFeature) +
                " require finite house cusps");
        }
    }
    Chart transformed = natal;
    for (auto& body : transformed.bodies) {
        if (!std::isfinite(
                body.ecliptic.longitude_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " require finite body longitudes");
        }
        body.ecliptic.longitude_deg =
            normalize_degrees(
                body.ecliptic.longitude_deg -
                node_longitude);
        const auto zodiac = zodiac_position(
            body.ecliptic.longitude_deg);
        if (!zodiac) {
            return std::unexpected(
                std::string(kFeature) + ": " +
                zodiac.error());
        }
        body.zodiac = *zodiac;
    }
    transformed.angles.ascendant_deg =
        normalize_degrees(
            transformed.angles.ascendant_deg -
            node_longitude);
    transformed.angles.midheaven_deg =
        normalize_degrees(
            transformed.angles.midheaven_deg -
            node_longitude);
    for (double& cusp :
         transformed.houses.cusp_longitudes_deg) {
        cusp = normalize_degrees(
            cusp - node_longitude);
    }
    return DraconicChart{
        std::move(transformed), node_longitude,
        node_model};
}

std::expected<HarmonicChart, std::string>
build_harmonic_chart(
    const Chart& chart,
    std::uint32_t harmonic,
    const HarmonicChartOptions& options) {
    constexpr std::string_view kFeature =
        "harmonic chart";
    if (harmonic < 1 || harmonic > 360) {
        return std::unexpected(
            std::string(kFeature) +
            ": harmonic must be between 1 and 360");
    }
    if (const auto valid =
            validate_aspect_orbs(options.aspect_orbs);
        !valid) {
        return std::unexpected(
            std::string(kFeature) + ": " +
            valid.error());
    }
    const auto longitudes =
        collect_point_longitudes(chart, kFeature);
    if (!longitudes) {
        return std::unexpected(longitudes.error());
    }
    HarmonicChart result;
    result.harmonic = harmonic;
    result.aspect_orbs = options.aspect_orbs;
    for (std::size_t index = 0;
         index < kChartPointCount; ++index) {
        const double original =
            normalize_degrees((*longitudes)[index]);
        const double transformed =
            normalize_degrees(
                static_cast<double>(harmonic) *
                original);
        const auto zodiac =
            zodiac_position(transformed);
        if (!zodiac) {
            return std::unexpected(
                std::string(kFeature) + ": " +
                zodiac.error());
        }
        result.points[index] = HarmonicPoint{
            static_cast<ChartPoint>(index),
            transformed, *zodiac};
    }
    for (std::size_t first = 0;
         first < kChartPointCount; ++first) {
        for (std::size_t second = first + 1;
             second < kChartPointCount; ++second) {
            const auto match = match_aspect(
                result.points[first].longitude_deg,
                result.points[second].longitude_deg,
                options.aspect_orbs);
            if (!match) {
                continue;
            }
            result.aspects.push_back(HarmonicAspect{
                static_cast<ChartPoint>(first),
                static_cast<ChartPoint>(second),
                match->kind,
                match->exact_angle_deg,
                match->separation_deg,
                match->orb_deg});
        }
    }
    return result;
}

namespace {

constexpr std::size_t kMaxAstrocartographyLatitudeSamples = 20000;

struct AstrocartographyEquatorial {
    double right_ascension_deg = 0.0;
    double declination_deg = 0.0;
};

[[nodiscard]] AstrocartographyEquatorial
equatorial_from_ecliptic(double longitude_deg, double latitude_deg,
                         double true_obliquity_deg) noexcept {
    const double longitude = longitude_deg * kPi / 180.0;
    const double latitude = latitude_deg * kPi / 180.0;
    const double obliquity = true_obliquity_deg * kPi / 180.0;
    const double cos_latitude = std::cos(latitude);
    const double sin_latitude = std::sin(latitude);
    const double x = cos_latitude * std::cos(longitude);
    const double y =
        cos_latitude * std::sin(longitude) * std::cos(obliquity) -
        sin_latitude * std::sin(obliquity);
    const double z =
        cos_latitude * std::sin(longitude) * std::sin(obliquity) +
        sin_latitude * std::cos(obliquity);
    return {
        normalize_degrees(std::atan2(y, x) * 180.0 / kPi),
        std::asin(std::clamp(z, -1.0, 1.0)) * 180.0 / kPi,
    };
}

// Geographic longitudes are reported in (-180, 180] so the antimeridian
// has one representative. A line crossing it wraps between adjacent
// samples; no unwrapped branch is promised.
[[nodiscard]] double normalize_geographic_longitude(
    double longitude_deg) noexcept {
    const double value =
        normalize_degrees(longitude_deg + 180.0) - 180.0;
    return value <= -180.0 ? 180.0 : value;
}

[[nodiscard]] std::size_t astrocartography_latitude_point_count(
    double lower_deg, double upper_deg, double step_deg) noexcept {
    if (lower_deg > upper_deg) {
        return 0;
    }
    if (lower_deg == upper_deg) {
        return 1;
    }
    const double ratio = (upper_deg - lower_deg) / step_deg;
    const double intervals =
        std::max(1.0, std::ceil(ratio - 1e-9));
    return static_cast<std::size_t>(intervals) + 1;
}

void append_astrocartography_latitudes(
    double lower_deg, double upper_deg, double step_deg,
    std::vector<double>& latitudes) {
    if (lower_deg > upper_deg) {
        return;
    }
    if (lower_deg == upper_deg) {
        latitudes.push_back(lower_deg);
        return;
    }
    const double span = upper_deg - lower_deg;
    const std::size_t intervals =
        astrocartography_latitude_point_count(
            lower_deg, upper_deg, step_deg) -
        1;
    latitudes.reserve(latitudes.size() + intervals + 1);
    for (std::size_t index = 0; index < intervals; ++index) {
        latitudes.push_back(
            lower_deg +
            span * static_cast<double>(index) /
                static_cast<double>(intervals));
    }
    latitudes.push_back(upper_deg);
}

}  // namespace

std::string_view astrocartography_line_kind_name(
    AstrocartographyLineKind kind) noexcept {
    switch (kind) {
        case AstrocartographyLineKind::Midheaven: return "中天";
        case AstrocartographyLineKind::ImumCoeli: return "天底";
        case AstrocartographyLineKind::Ascendant: return "上升";
        case AstrocartographyLineKind::Descendant: return "下降";
    }
    return std::string_view{};
}

std::expected<AstrocartographySet, std::string>
astrocartography(const Chart& chart,
                 const AstrocartographyOptions& options) {
    if (!std::isfinite(options.max_abs_latitude_deg) ||
        !(options.max_abs_latitude_deg > 0.0) ||
        !(options.max_abs_latitude_deg < 90.0)) {
        return std::unexpected(
            "astrocartography max_abs_latitude_deg must be finite "
            "in (0, 90) degrees");
    }
    if (!std::isfinite(options.latitude_step_deg) ||
        !(options.latitude_step_deg > 0.0)) {
        return std::unexpected(
            "astrocartography latitude_step_deg must be finite and "
            "greater than zero");
    }
    const double max_latitude = options.max_abs_latitude_deg;
    const double step = options.latitude_step_deg;
    const double full_ratio =
        (2.0 * max_latitude) / step;
    if (!std::isfinite(full_ratio) ||
        std::ceil(full_ratio - 1e-9) + 1.0 >
            static_cast<double>(
                kMaxAstrocartographyLatitudeSamples)) {
        return std::unexpected(
            "astrocartography latitude_step_deg produces too many "
            "latitude samples");
    }
    if (!std::isfinite(chart.orientation.gast_deg)) {
        return std::unexpected(
            "astrocartography requires a finite Greenwich apparent "
            "sidereal time");
    }
    if (!valid_obliquity(
            chart.orientation.true_obliquity_deg)) {
        return std::unexpected(
            "astrocartography requires true obliquity finite in "
            "(0, 90) degrees");
    }

    const double gast =
        normalize_degrees(chart.orientation.gast_deg);
    std::array<AstrocartographyEquatorial, kBodyCount>
        equatorials{};
    AstrocartographySet result;
    result.gast_deg = gast;
    result.true_obliquity_deg =
        chart.orientation.true_obliquity_deg;
    result.max_abs_latitude_deg = max_latitude;
    result.latitude_step_deg = step;
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
        if (position == nullptr) {
            return std::unexpected(
                "astrocartography requires all ten body positions");
        }
        const double longitude =
            position->ecliptic.longitude_deg;
        const double latitude =
            position->ecliptic.latitude_deg;
        if (!std::isfinite(longitude) ||
            !std::isfinite(latitude)) {
            return std::unexpected(
                "astrocartography requires finite ecliptic "
                "longitude and latitude for all ten bodies");
        }
        if (latitude < -90.0 || latitude > 90.0) {
            return std::unexpected(
                "astrocartography ecliptic latitude must be in "
                "[-90, 90] degrees");
        }
        equatorials[index] = equatorial_from_ecliptic(
            longitude, latitude, result.true_obliquity_deg);
        result.bodies[index] = AstrocartographyBody{
            body,
            equatorials[index].right_ascension_deg,
            equatorials[index].declination_deg,
            normalize_geographic_longitude(
                equatorials[index].right_ascension_deg - gast),
            normalize_geographic_longitude(
                equatorials[index].right_ascension_deg + 180.0 -
                gast),
        };
    }

    constexpr std::array<AstrocartographyLineKind, 4> kKinds = {
        AstrocartographyLineKind::Midheaven,
        AstrocartographyLineKind::ImumCoeli,
        AstrocartographyLineKind::Ascendant,
        AstrocartographyLineKind::Descendant,
    };
    result.lines.reserve(kKinds.size() * kBodyCount);
    for (const AstrocartographyLineKind kind : kKinds) {
        for (std::size_t index = 0; index < kBodyCount; ++index) {
            AstrocartographyLine line;
            line.body = kBodyOrder[index];
            line.kind = kind;
            const AstrocartographyEquatorial& equatorial =
                equatorials[index];
            if (kind == AstrocartographyLineKind::Midheaven ||
                kind == AstrocartographyLineKind::ImumCoeli) {
                const double longitude =
                    kind == AstrocartographyLineKind::Midheaven
                        ? result.bodies[index]
                              .midheaven_longitude_deg
                        : result.bodies[index]
                              .imum_coeli_longitude_deg;
                std::vector<double> latitudes;
                append_astrocartography_latitudes(
                    -max_latitude, max_latitude, step, latitudes);
                line.points.reserve(latitudes.size());
                for (const double latitude : latitudes) {
                    line.points.push_back(
                        GeoLocation{latitude, longitude});
                }
            } else if (std::abs(equatorial.declination_deg) >=
                       90.0 - 1e-12) {
                // A body on the celestial pole has no unique rising or
                // setting azimuth. Keep the line entry with no points.
            } else {
                const double natural_limit =
                    90.0 -
                    std::abs(equatorial.declination_deg);
                const double lower =
                    std::max(-max_latitude, -natural_limit);
                const double upper =
                    std::min(max_latitude, natural_limit);
                if (lower <= upper) {
                    std::vector<double> latitudes;
                    append_astrocartography_latitudes(
                        lower, upper, step, latitudes);
                    line.points.reserve(latitudes.size());
                    const double declination_radians =
                        equatorial.declination_deg * kPi / 180.0;
                    const double tan_declination =
                        std::tan(declination_radians);
                    for (const double latitude : latitudes) {
                        const double latitude_radians =
                            latitude * kPi / 180.0;
                        const double argument =
                            -std::tan(latitude_radians) *
                            tan_declination;
                        const double hour_angle =
                            std::acos(std::clamp(
                                argument, -1.0, 1.0)) *
                            180.0 / kPi;
                        const double longitude =
                            kind ==
                                    AstrocartographyLineKind::Ascendant
                                ? equatorial.right_ascension_deg -
                                      hour_angle - gast
                                : equatorial.right_ascension_deg +
                                      hour_angle - gast;
                        line.points.push_back(
                            GeoLocation{
                                latitude,
                                normalize_geographic_longitude(
                                    longitude)});
                    }
                }
            }
            result.lines.push_back(std::move(line));
        }
    }
    return result;
}


std::expected<AstrocartographyProximitySet, std::string>
astrocartography_proximities(
    const Chart& chart,
    const std::vector<GeoLocation>& places,
    const AstrocartographyOptions& options) {
    for (const GeoLocation& place : places) {
        if (!std::isfinite(place.latitude_deg) ||
            !std::isfinite(place.longitude_deg)) {
            return std::unexpected(
                "astrocartography proximities require finite "
                "place latitude and longitude");
        }
        if (!valid_latitude(place.latitude_deg)) {
            return std::unexpected(
                "astrocartography proximities require place "
                "latitude in (-90, 90) degrees");
        }
    }
    const auto set = astrocartography(chart, options);
    if (!set) {
        return std::unexpected(set.error());
    }
    if (places.empty()) {
        AstrocartographyProximitySet result;
        result.line_count = set->lines.size();
        return result;
    }

    struct UnitVector {
        double x = 0.0;
        double y = 0.0;
        double z = 0.0;
    };
    const auto unit_from_geo =
        [](const GeoLocation& location) -> UnitVector {
        const double latitude =
            location.latitude_deg * kPi / 180.0;
        const double longitude =
            location.longitude_deg * kPi / 180.0;
        const double cos_latitude = std::cos(latitude);
        return UnitVector{
            cos_latitude * std::cos(longitude),
            cos_latitude * std::sin(longitude),
            std::sin(latitude)};
    };
    const auto angle_deg =
        [](const UnitVector& first,
           const UnitVector& second) -> double {
        const double cx =
            first.y * second.z - first.z * second.y;
        const double cy =
            first.z * second.x - first.x * second.z;
        const double cz =
            first.x * second.y - first.y * second.x;
        const double dot =
            first.x * second.x +
            first.y * second.y +
            first.z * second.z;
        return std::atan2(
                   std::sqrt(cx * cx + cy * cy + cz * cz),
                   dot) *
               180.0 / kPi;
    };
    const auto geo_from_unit =
        [](const UnitVector& value) -> GeoLocation {
        const double latitude = std::atan2(
            value.z,
            std::sqrt(value.x * value.x +
                      value.y * value.y));
        double longitude = std::atan2(value.y, value.x);
        longitude = normalize_degrees(
            longitude * 180.0 / kPi);
        if (longitude > 180.0) {
            longitude -= 360.0;
        }
        return GeoLocation{
            latitude * 180.0 / kPi, longitude};
    };
    struct ArcNearest {
        double distance_deg = 0.0;
        GeoLocation point{};
    };
    const auto nearest_on_arc =
        [&](const UnitVector& point,
            const UnitVector& first,
            const UnitVector& second) -> ArcNearest {
        const double span = angle_deg(first, second);
        if (span <= 1e-12) {
            return ArcNearest{
                angle_deg(point, first),
                geo_from_unit(first)};
        }
        UnitVector normal{
            first.y * second.z - first.z * second.y,
            first.z * second.x - first.x * second.z,
            first.x * second.y - first.y * second.x};
        const double normal_length = std::sqrt(
            normal.x * normal.x + normal.y * normal.y +
            normal.z * normal.z);
        if (normal_length <= 1e-15) {
            const double first_distance =
                angle_deg(point, first);
            const double second_distance =
                angle_deg(point, second);
            return first_distance <= second_distance
                       ? ArcNearest{
                             first_distance,
                             geo_from_unit(first)}
                       : ArcNearest{
                             second_distance,
                             geo_from_unit(second)};
        }
        normal.x /= normal_length;
        normal.y /= normal_length;
        normal.z /= normal_length;
        const double normal_component =
            point.x * normal.x + point.y * normal.y +
            point.z * normal.z;
        UnitVector projected{
            point.x - normal_component * normal.x,
            point.y - normal_component * normal.y,
            point.z - normal_component * normal.z};
        const double projected_length = std::sqrt(
            projected.x * projected.x +
            projected.y * projected.y +
            projected.z * projected.z);
        if (projected_length <= 1e-15) {
            const double first_distance =
                angle_deg(point, first);
            const double second_distance =
                angle_deg(point, second);
            return first_distance <= second_distance
                       ? ArcNearest{
                             first_distance,
                             geo_from_unit(first)}
                       : ArcNearest{
                             second_distance,
                             geo_from_unit(second)};
        }
        projected.x /= projected_length;
        projected.y /= projected_length;
        projected.z /= projected_length;
        if (std::abs(
                angle_deg(first, projected) +
                    angle_deg(projected, second) -
                span) <= 1e-9) {
            return ArcNearest{
                angle_deg(point, projected),
                geo_from_unit(projected)};
        }
        const double first_distance =
            angle_deg(point, first);
        const double second_distance =
            angle_deg(point, second);
        return first_distance <= second_distance
                   ? ArcNearest{
                         first_distance,
                         geo_from_unit(first)}
                   : ArcNearest{
                         second_distance,
                         geo_from_unit(second)};
    };

    AstrocartographyProximitySet result;
    result.line_count = set->lines.size();
    result.places.reserve(places.size());
    for (const GeoLocation& place : places) {
        const UnitVector point = unit_from_geo(place);
        bool found = false;
        double best_distance = 0.0;
        AstrocartographyProximity best;
        best.location = place;
        for (std::size_t line_index = 0;
             line_index < set->lines.size();
             ++line_index) {
            const AstrocartographyLine& line =
                set->lines[line_index];
            if (line.points.empty()) {
                continue;
            }
            if (line.points.size() == 1) {
                const ArcNearest nearest{
                    angle_deg(
                        point,
                        unit_from_geo(
                            line.points.front())),
                    line.points.front()};
                if (!found ||
                    nearest.distance_deg < best_distance) {
                    found = true;
                    best_distance = nearest.distance_deg;
                    best.distance_deg =
                        nearest.distance_deg;
                    best.body = line.body;
                    best.kind = line.kind;
                    best.nearest_point = nearest.point;
                    best.line_index = line_index;
                    best.segment_index = 0;
                }
                continue;
            }
            for (std::size_t segment = 0;
                 segment + 1 < line.points.size();
                 ++segment) {
                const ArcNearest nearest = nearest_on_arc(
                    point,
                    unit_from_geo(
                        line.points[segment]),
                    unit_from_geo(
                        line.points[segment + 1]));
                if (!found ||
                    nearest.distance_deg < best_distance) {
                    found = true;
                    best_distance = nearest.distance_deg;
                    best.distance_deg =
                        nearest.distance_deg;
                    best.body = line.body;
                    best.kind = line.kind;
                    best.nearest_point = nearest.point;
                    best.line_index = line_index;
                    best.segment_index = segment;
                }
            }
        }
        if (!found) {
            return std::unexpected(
                "astrocartography proximities require at "
                "least one non-empty line");
        }
        result.places.push_back(best);
    }
    return result;
}

namespace {

constexpr std::size_t kMaxLocalSpaceSamples = 20000;

struct LocalSpaceHorizontal {
    double azimuth_deg = 0.0;
    double altitude_deg = 0.0;
};

[[nodiscard]] double local_space_strict_degrees(
    double degrees) noexcept {
    const double value = normalize_degrees(degrees);
    return value >= 360.0 ? 0.0 : value;
}

[[nodiscard]] LocalSpaceHorizontal local_space_horizontal(
    double latitude_deg, double local_sidereal_deg,
    double right_ascension_deg_value,
    double declination_deg) noexcept {
    const double latitude = latitude_deg * kPi / 180.0;
    const double declination = declination_deg * kPi / 180.0;
    const double hour_angle =
        normalize_degrees(
            local_sidereal_deg - right_ascension_deg_value) *
        kPi / 180.0;
    const double sin_latitude = std::sin(latitude);
    const double cos_latitude = std::cos(latitude);
    const double sin_declination = std::sin(declination);
    const double cos_declination = std::cos(declination);
    const double east =
        -cos_declination * std::sin(hour_angle);
    const double north =
        cos_latitude * sin_declination -
        sin_latitude * cos_declination *
            std::cos(hour_angle);
    const double up =
        sin_latitude * sin_declination +
        cos_latitude * cos_declination *
            std::cos(hour_angle);
    const double horizontal_magnitude =
        std::hypot(east, north);
    LocalSpaceHorizontal result;
    result.altitude_deg =
        std::atan2(up, horizontal_magnitude) *
        180.0 / kPi;
    if (horizontal_magnitude <= 1e-15) {
        result.azimuth_deg = 0.0;
    } else {
        result.azimuth_deg = local_space_strict_degrees(
            std::atan2(east, north) * 180.0 / kPi);
    }
    return result;
}

[[nodiscard]] GeoLocation local_space_geodesic_point(
    double latitude_deg, double longitude_deg,
    double azimuth_deg, double distance_deg) noexcept {
    const double latitude = latitude_deg * kPi / 180.0;
    const double longitude = longitude_deg * kPi / 180.0;
    const double azimuth = azimuth_deg * kPi / 180.0;
    const double distance = distance_deg * kPi / 180.0;
    const double sin_latitude = std::sin(latitude);
    const double cos_latitude = std::cos(latitude);
    const double sin_distance = std::sin(distance);
    const double cos_distance = std::cos(distance);
    const double sin_azimuth = std::sin(azimuth);
    const double cos_azimuth = std::cos(azimuth);
    const double target_latitude = std::asin(std::clamp(
        sin_latitude * cos_distance +
            cos_latitude * sin_distance * cos_azimuth,
        -1.0, 1.0));
    const double target_longitude =
        longitude +
        std::atan2(
            sin_azimuth * sin_distance * cos_latitude,
            cos_distance -
                sin_latitude * std::sin(target_latitude));
    return {
        target_latitude * 180.0 / kPi,
        normalize_geographic_longitude(
            target_longitude * 180.0 / kPi),
    };
}

}  // namespace

std::expected<LocalSpaceSet, std::string>
local_space_lines(const Chart& chart,
                  const LocalSpaceOptions& options) {
    if (!std::isfinite(options.line_length_deg) ||
        !(options.line_length_deg > 0.0) ||
        options.line_length_deg > 360.0) {
        return std::unexpected(
            "local space line_length_deg must be finite in "
            "(0, 360]");
    }
    if (!std::isfinite(options.point_step_deg) ||
        !(options.point_step_deg > 0.0)) {
        return std::unexpected(
            "local space point_step_deg must be finite and "
            "greater than zero");
    }
    const double ratio =
        options.line_length_deg / options.point_step_deg;
    if (!std::isfinite(ratio) ||
        std::ceil(ratio - 1e-9) + 1.0 >
            static_cast<double>(kMaxLocalSpaceSamples)) {
        return std::unexpected(
            "local space point_step_deg produces too many "
            "samples");
    }
    if (!std::isfinite(chart.orientation.gast_deg)) {
        return std::unexpected(
            "local space requires a finite Greenwich apparent "
            "sidereal time");
    }
    if (!valid_obliquity(
            chart.orientation.true_obliquity_deg)) {
        return std::unexpected(
            "local space requires true obliquity finite in "
            "(0, 90) degrees");
    }
    if (!valid_latitude(
            chart.request.location.latitude_deg)) {
        return std::unexpected(
            "local space requires a finite birth latitude "
            "strictly between -90 and 90 degrees");
    }
    if (!std::isfinite(
            chart.request.location.longitude_deg)) {
        return std::unexpected(
            "local space requires a finite birth longitude");
    }

    const double gast =
        local_space_strict_degrees(
            chart.orientation.gast_deg);
    const double birth_latitude =
        chart.request.location.latitude_deg;
    const double birth_longitude =
        normalize_geographic_longitude(
            chart.request.location.longitude_deg);
    const double local_sidereal_deg =
        local_apparent_sidereal_time_deg(
            chart.orientation.gast_deg,
            chart.request.location);

    LocalSpaceSet result;
    result.gast_deg = gast;
    result.true_obliquity_deg =
        chart.orientation.true_obliquity_deg;
    result.line_length_deg = options.line_length_deg;
    result.point_step_deg = options.point_step_deg;
    result.lines.reserve(kBodyCount);

    const std::size_t intervals =
        static_cast<std::size_t>(std::max(
            1.0, std::ceil(ratio - 1e-9)));

    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
        if (position == nullptr) {
            return std::unexpected(
                "local space requires all ten body positions");
        }
        const double longitude =
            position->ecliptic.longitude_deg;
        const double latitude =
            position->ecliptic.latitude_deg;
        if (!std::isfinite(longitude) ||
            !std::isfinite(latitude)) {
            return std::unexpected(
                "local space requires finite ecliptic longitude "
                "and latitude for all ten bodies");
        }
        if (latitude < -90.0 || latitude > 90.0) {
            return std::unexpected(
                "local space ecliptic latitude must be in "
                "[-90, 90] degrees");
        }
        const AstrocartographyEquatorial equatorial =
            equatorial_from_ecliptic(
                longitude, latitude,
                result.true_obliquity_deg);
        const LocalSpaceHorizontal horizontal =
            local_space_horizontal(
                birth_latitude, local_sidereal_deg,
                equatorial.right_ascension_deg,
                equatorial.declination_deg);
        LocalSpaceLine line;
        line.body = body;
        line.right_ascension_deg =
            local_space_strict_degrees(
                equatorial.right_ascension_deg);
        line.declination_deg =
            equatorial.declination_deg;
        line.azimuth_deg = horizontal.azimuth_deg;
        line.altitude_deg = horizontal.altitude_deg;
        line.points.reserve(intervals + 1);
        for (std::size_t point_index = 0;
             point_index <= intervals; ++point_index) {
            GeoLocation point{};
            if (point_index == 0 ||
                (point_index == intervals &&
                 options.line_length_deg == 360.0)) {
                point = GeoLocation{
                    birth_latitude, birth_longitude};
            } else {
                const double distance =
                    options.line_length_deg *
                    static_cast<double>(point_index) /
                    static_cast<double>(intervals);
                point = local_space_geodesic_point(
                    birth_latitude, birth_longitude,
                    line.azimuth_deg, distance);
            }
            line.points.push_back(point);
        }
        result.lines.push_back(std::move(line));
    }
    return result;
}

namespace {

constexpr double kParanMeridianEpsilonDeg = 1e-9;
constexpr double kParanPoleEpsilonDeg = 1e-9;

[[nodiscard]] double signed_degrees(double degrees) noexcept {
    const double normalized = normalize_degrees(degrees);
    return normalized > 180.0 ? normalized - 360.0
                              : normalized;
}

[[nodiscard]] bool near_meridian_angle(
    double hour_angle_deg) noexcept {
    return std::abs(hour_angle_deg) <=
               kParanMeridianEpsilonDeg ||
           std::abs(std::abs(hour_angle_deg) - 180.0) <=
               kParanMeridianEpsilonDeg;
}

[[nodiscard]] bool near_celestial_pole(
    double declination_deg) noexcept {
    return std::abs(declination_deg) >=
           90.0 - kParanPoleEpsilonDeg;
}

[[nodiscard]] AstrocartographyLineKind paran_horizon_kind(
    double hour_angle_deg) noexcept {
    return hour_angle_deg < 0.0
               ? AstrocartographyLineKind::Ascendant
               : AstrocartographyLineKind::Descendant;
}

struct ParanBody {
    Body body = Body::Sun;
    AstrocartographyEquatorial equatorial;
    double fixed_x = 0.0;
    double fixed_y = 0.0;
    double fixed_z = 0.0;
    bool near_pole = false;
};

}  // namespace

std::expected<ParanSet, std::string>
parans(const Chart& chart,
       const ParanOptions& options) {
    if (!std::isfinite(options.max_abs_latitude_deg) ||
        !(options.max_abs_latitude_deg > 0.0) ||
        !(options.max_abs_latitude_deg < 90.0)) {
        return std::unexpected(
            "parans max_abs_latitude_deg must be finite in "
            "(0, 90) degrees");
    }
    if (!std::isfinite(chart.orientation.gast_deg)) {
        return std::unexpected(
            "parans requires a finite Greenwich apparent "
            "sidereal time");
    }
    if (!valid_obliquity(
            chart.orientation.true_obliquity_deg)) {
        return std::unexpected(
            "parans requires true obliquity finite in "
            "(0, 90) degrees");
    }

    const double gast =
        normalize_degrees(chart.orientation.gast_deg);
    std::array<ParanBody, kBodyCount> bodies{};
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
        if (position == nullptr) {
            return std::unexpected(
                "parans requires all ten body positions");
        }
        const double longitude =
            position->ecliptic.longitude_deg;
        const double latitude =
            position->ecliptic.latitude_deg;
        if (!std::isfinite(longitude) ||
            !std::isfinite(latitude)) {
            return std::unexpected(
                "parans requires finite ecliptic longitude "
                "and latitude for all ten bodies");
        }
        if (latitude < -90.0 || latitude > 90.0) {
            return std::unexpected(
                "parans ecliptic latitude must be in "
                "[-90, 90] degrees");
        }
        ParanBody entry;
        entry.body = body;
        entry.equatorial = equatorial_from_ecliptic(
            longitude, latitude,
            chart.orientation.true_obliquity_deg);
        entry.near_pole =
            near_celestial_pole(
                entry.equatorial.declination_deg);
        const double declination_radians =
            entry.equatorial.declination_deg *
            kPi / 180.0;
        const double fixed_longitude_radians =
            normalize_geographic_longitude(
                entry.equatorial.right_ascension_deg -
                gast) *
            kPi / 180.0;
        const double cos_declination =
            std::cos(declination_radians);
        entry.fixed_x =
            cos_declination *
            std::cos(fixed_longitude_radians);
        entry.fixed_y =
            cos_declination *
            std::sin(fixed_longitude_radians);
        entry.fixed_z =
            std::sin(declination_radians);
        bodies[index] = entry;
    }

    ParanSet result;
    result.gast_deg = gast;
    result.true_obliquity_deg =
        chart.orientation.true_obliquity_deg;
    result.max_abs_latitude_deg =
        options.max_abs_latitude_deg;
    result.parans.reserve(512);

    const auto append_paran =
        [&](std::size_t first_index,
            AstrocartographyLineKind first_kind,
            std::size_t second_index,
            AstrocartographyLineKind second_kind,
            double latitude_deg,
            double longitude_deg) {
            Paran event;
            if (static_cast<unsigned>(bodies[first_index]
                                          .body) <
                static_cast<unsigned>(bodies[second_index]
                                          .body)) {
                event.first_body = bodies[first_index].body;
                event.first_kind = first_kind;
                event.second_body =
                    bodies[second_index].body;
                event.second_kind = second_kind;
            } else {
                event.first_body = bodies[second_index].body;
                event.first_kind = second_kind;
                event.second_body =
                    bodies[first_index].body;
                event.second_kind = first_kind;
            }
            event.latitude_deg = latitude_deg;
            event.longitude_deg = longitude_deg;
            result.parans.push_back(event);
        };

    for (std::size_t horizon_index = 0;
         horizon_index < kBodyCount; ++horizon_index) {
        if (bodies[horizon_index].near_pole) {
            continue;
        }
        for (std::size_t meridian_index = 0;
             meridian_index < kBodyCount;
             ++meridian_index) {
            if (horizon_index == meridian_index ||
                bodies[meridian_index].near_pole) {
                continue;
            }
            for (const AstrocartographyLineKind kind :
                 {AstrocartographyLineKind::Midheaven,
                  AstrocartographyLineKind::ImumCoeli}) {
                const double meridian_ra =
                    bodies[meridian_index]
                        .equatorial.right_ascension_deg +
                    (kind ==
                             AstrocartographyLineKind::ImumCoeli
                         ? 180.0
                         : 0.0);
                const double hour_angle =
                    signed_degrees(
                        meridian_ra -
                        bodies[horizon_index]
                            .equatorial.right_ascension_deg);
                if (near_meridian_angle(hour_angle)) {
                    continue;
                }
                const double declination_radians =
                    bodies[horizon_index]
                        .equatorial.declination_deg *
                    kPi / 180.0;
                const double hour_angle_radians =
                    hour_angle * kPi / 180.0;
                const double a =
                    std::cos(declination_radians) *
                    std::cos(hour_angle_radians);
                const double b =
                    std::sin(declination_radians);
                if (std::abs(a) + std::abs(b) <= 1e-15) {
                    continue;
                }
                double latitude_deg =
                    std::atan2(-a, b) *
                    180.0 / kPi;
                if (latitude_deg >= 90.0) {
                    latitude_deg -= 180.0;
                } else if (latitude_deg <= -90.0) {
                    latitude_deg += 180.0;
                }
                if (!(latitude_deg > -90.0) ||
                    !(latitude_deg < 90.0) ||
                    std::abs(latitude_deg) >
                        options.max_abs_latitude_deg) {
                    continue;
                }
                const double longitude_deg =
                    normalize_geographic_longitude(
                        meridian_ra - gast);
                append_paran(
                    horizon_index,
                    paran_horizon_kind(hour_angle),
                    meridian_index, kind,
                    latitude_deg, longitude_deg);
            }
        }
    }

    for (std::size_t first_index = 0;
         first_index < kBodyCount; ++first_index) {
        if (bodies[first_index].near_pole) {
            continue;
        }
        for (std::size_t second_index =
                 first_index + 1;
             second_index < kBodyCount;
             ++second_index) {
            if (bodies[second_index].near_pole) {
                continue;
            }
            const ParanBody& first = bodies[first_index];
            const ParanBody& second = bodies[second_index];
            const double cross_x =
                first.fixed_y * second.fixed_z -
                first.fixed_z * second.fixed_y;
            const double cross_y =
                first.fixed_z * second.fixed_x -
                first.fixed_x * second.fixed_z;
            const double cross_z =
                first.fixed_x * second.fixed_y -
                first.fixed_y * second.fixed_x;
            const double cross_length_squared =
                cross_x * cross_x + cross_y * cross_y +
                cross_z * cross_z;
            if (cross_length_squared <= 1e-24) {
                continue;
            }
            const double inverse_length =
                1.0 / std::sqrt(cross_length_squared);
            for (const double sign : {1.0, -1.0}) {
                const double x =
                    sign * cross_x * inverse_length;
                const double y =
                    sign * cross_y * inverse_length;
                const double z =
                    sign * cross_z * inverse_length;
                const double latitude_deg =
                    std::asin(std::clamp(z, -1.0, 1.0)) *
                    180.0 / kPi;
                if (std::abs(latitude_deg) >
                    options.max_abs_latitude_deg) {
                    continue;
                }
                const double longitude_deg =
                    normalize_geographic_longitude(
                        std::atan2(y, x) * 180.0 / kPi);
                const double local_sidereal_deg =
                    gast + longitude_deg;
                const double first_hour_angle =
                    signed_degrees(
                        local_sidereal_deg -
                        first.equatorial
                            .right_ascension_deg);
                const double second_hour_angle =
                    signed_degrees(
                        local_sidereal_deg -
                        second.equatorial
                            .right_ascension_deg);
                if (near_meridian_angle(first_hour_angle) ||
                    near_meridian_angle(second_hour_angle)) {
                    continue;
                }
                append_paran(
                    first_index,
                    paran_horizon_kind(first_hour_angle),
                    second_index,
                    paran_horizon_kind(second_hour_angle),
                    latitude_deg, longitude_deg);
            }
        }
    }

    std::sort(
        result.parans.begin(), result.parans.end(),
        [](const Paran& left, const Paran& right) {
            if (left.latitude_deg != right.latitude_deg) {
                return left.latitude_deg <
                       right.latitude_deg;
            }
            if (left.longitude_deg !=
                right.longitude_deg) {
                return left.longitude_deg <
                       right.longitude_deg;
            }
            if (left.first_body != right.first_body) {
                return static_cast<unsigned>(
                           left.first_body) <
                       static_cast<unsigned>(
                           right.first_body);
            }
            if (left.first_kind != right.first_kind) {
                return static_cast<unsigned>(
                           left.first_kind) <
                       static_cast<unsigned>(
                           right.first_kind);
            }
            if (left.second_body !=
                right.second_body) {
                return static_cast<unsigned>(
                           left.second_body) <
                       static_cast<unsigned>(
                           right.second_body);
            }
            return static_cast<unsigned>(
                       left.second_kind) <
                   static_cast<unsigned>(
                       right.second_kind);
        });
    return result;
}

std::expected<ParanLatitudeBandSet, std::string>
paran_latitude_bands(const Chart& chart,
                     const ParanOptions& options) {
    if (!std::isfinite(options.max_abs_latitude_deg) ||
        !(options.max_abs_latitude_deg > 0.0) ||
        !(options.max_abs_latitude_deg < 90.0)) {
        return std::unexpected(
            "paran latitude bands max_abs_latitude_deg must be "
            "finite in (0, 90) degrees");
    }
    if (!valid_obliquity(
            chart.orientation.true_obliquity_deg)) {
        return std::unexpected(
            "paran latitude bands requires true obliquity finite "
            "in (0, 90) degrees");
    }

    struct BandBody {
        Body body = Body::Sun;
        double right_ascension_deg = 0.0;
        double declination_deg = 0.0;
        double fixed_x = 0.0;
        double fixed_y = 0.0;
        double fixed_z = 0.0;
        bool near_pole = false;
    };
    std::array<BandBody, kBodyCount> bodies{};
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
        if (position == nullptr) {
            return std::unexpected(
                "paran latitude bands requires all ten body "
                "positions");
        }
        const double longitude =
            position->ecliptic.longitude_deg;
        const double latitude =
            position->ecliptic.latitude_deg;
        if (!std::isfinite(longitude) ||
            !std::isfinite(latitude)) {
            return std::unexpected(
                "paran latitude bands requires finite ecliptic "
                "longitude and latitude for all ten bodies");
        }
        if (latitude < -90.0 || latitude > 90.0) {
            return std::unexpected(
                "paran latitude bands ecliptic latitude must be "
                "in [-90, 90] degrees");
        }
        const AstrocartographyEquatorial equatorial =
            equatorial_from_ecliptic(
                longitude, latitude,
                chart.orientation.true_obliquity_deg);
        BandBody entry;
        entry.body = body;
        entry.right_ascension_deg =
            equatorial.right_ascension_deg;
        entry.declination_deg =
            equatorial.declination_deg;
        entry.near_pole = near_celestial_pole(
            equatorial.declination_deg);
        const double right_ascension_radians =
            equatorial.right_ascension_deg *
            kPi / 180.0;
        const double declination_radians =
            equatorial.declination_deg *
            kPi / 180.0;
        entry.fixed_x =
            std::cos(declination_radians) *
            std::cos(right_ascension_radians);
        entry.fixed_y =
            std::cos(declination_radians) *
            std::sin(right_ascension_radians);
        entry.fixed_z =
            std::sin(declination_radians);
        bodies[index] = entry;
    }

    ParanLatitudeBandSet result;
    result.true_obliquity_deg =
        chart.orientation.true_obliquity_deg;
    result.max_abs_latitude_deg =
        options.max_abs_latitude_deg;
    result.bands.reserve(512);

    const auto append_band =
        [&](std::size_t first_index,
            AstrocartographyLineKind first_kind,
            std::size_t second_index,
            AstrocartographyLineKind second_kind,
            double latitude_deg) {
            ParanLatitudeBand band;
            if (static_cast<unsigned>(
                    bodies[first_index].body) <
                static_cast<unsigned>(
                    bodies[second_index].body)) {
                band.first_body =
                    bodies[first_index].body;
                band.first_kind = first_kind;
                band.second_body =
                    bodies[second_index].body;
                band.second_kind = second_kind;
            } else {
                band.first_body =
                    bodies[second_index].body;
                band.first_kind = second_kind;
                band.second_body =
                    bodies[first_index].body;
                band.second_kind = first_kind;
            }
            band.latitude_deg = latitude_deg;
            result.bands.push_back(band);
        };

    for (std::size_t horizon_index = 0;
         horizon_index < kBodyCount; ++horizon_index) {
        if (bodies[horizon_index].near_pole) {
            continue;
        }
        for (std::size_t meridian_index = 0;
             meridian_index < kBodyCount;
             ++meridian_index) {
            if (horizon_index == meridian_index ||
                bodies[meridian_index].near_pole) {
                continue;
            }
            for (const AstrocartographyLineKind kind :
                 {AstrocartographyLineKind::Midheaven,
                  AstrocartographyLineKind::ImumCoeli}) {
                const double meridian_ra =
                    bodies[meridian_index]
                        .right_ascension_deg +
                    (kind ==
                             AstrocartographyLineKind::ImumCoeli
                         ? 180.0
                         : 0.0);
                const double hour_angle =
                    signed_degrees(
                        meridian_ra -
                        bodies[horizon_index]
                            .right_ascension_deg);
                if (near_meridian_angle(hour_angle)) {
                    continue;
                }
                const double declination_radians =
                    bodies[horizon_index]
                        .declination_deg *
                    kPi / 180.0;
                const double hour_angle_radians =
                    hour_angle * kPi / 180.0;
                const double a =
                    std::cos(declination_radians) *
                    std::cos(hour_angle_radians);
                const double b =
                    std::sin(declination_radians);
                if (std::abs(a) + std::abs(b) <= 1e-15) {
                    continue;
                }
                double latitude_deg =
                    std::atan2(-a, b) *
                    180.0 / kPi;
                if (latitude_deg >= 90.0) {
                    latitude_deg -= 180.0;
                } else if (latitude_deg <= -90.0) {
                    latitude_deg += 180.0;
                }
                if (!(latitude_deg > -90.0) ||
                    !(latitude_deg < 90.0) ||
                    std::abs(latitude_deg) >
                        options.max_abs_latitude_deg) {
                    continue;
                }
                append_band(
                    horizon_index,
                    paran_horizon_kind(hour_angle),
                    meridian_index, kind,
                    latitude_deg);
            }
        }
    }

    for (std::size_t first_index = 0;
         first_index < kBodyCount; ++first_index) {
        if (bodies[first_index].near_pole) {
            continue;
        }
        for (std::size_t second_index =
                 first_index + 1;
             second_index < kBodyCount;
             ++second_index) {
            if (bodies[second_index].near_pole) {
                continue;
            }
            const BandBody& first = bodies[first_index];
            const BandBody& second = bodies[second_index];
            const double cross_x =
                first.fixed_y * second.fixed_z -
                first.fixed_z * second.fixed_y;
            const double cross_y =
                first.fixed_z * second.fixed_x -
                first.fixed_x * second.fixed_z;
            const double cross_z =
                first.fixed_x * second.fixed_y -
                first.fixed_y * second.fixed_x;
            const double cross_length_squared =
                cross_x * cross_x + cross_y * cross_y +
                cross_z * cross_z;
            if (cross_length_squared <= 1e-24) {
                continue;
            }
            const double inverse_length =
                1.0 / std::sqrt(cross_length_squared);
            for (const double sign : {1.0, -1.0}) {
                const double x =
                    sign * cross_x * inverse_length;
                const double y =
                    sign * cross_y * inverse_length;
                const double z =
                    sign * cross_z * inverse_length;
                const double latitude_deg =
                    std::asin(std::clamp(z, -1.0, 1.0)) *
                    180.0 / kPi;
                if (std::abs(latitude_deg) >
                    options.max_abs_latitude_deg) {
                    continue;
                }
                const double longitude_deg =
                    normalize_geographic_longitude(
                        std::atan2(y, x) * 180.0 / kPi);
                const double first_hour_angle =
                    signed_degrees(longitude_deg -
                                   first.right_ascension_deg);
                const double second_hour_angle =
                    signed_degrees(longitude_deg -
                                   second.right_ascension_deg);
                if (near_meridian_angle(first_hour_angle) ||
                    near_meridian_angle(second_hour_angle)) {
                    continue;
                }
                append_band(
                    first_index,
                    paran_horizon_kind(first_hour_angle),
                    second_index,
                    paran_horizon_kind(second_hour_angle),
                    latitude_deg);
            }
        }
    }

    std::sort(
        result.bands.begin(), result.bands.end(),
        [](const ParanLatitudeBand& left,
           const ParanLatitudeBand& right) {
            if (left.latitude_deg != right.latitude_deg) {
                return left.latitude_deg <
                       right.latitude_deg;
            }
            if (left.first_body != right.first_body) {
                return static_cast<unsigned>(
                           left.first_body) <
                       static_cast<unsigned>(
                           right.first_body);
            }
            if (left.first_kind != right.first_kind) {
                return static_cast<unsigned>(
                           left.first_kind) <
                       static_cast<unsigned>(
                           right.first_kind);
            }
            if (left.second_body !=
                right.second_body) {
                return static_cast<unsigned>(
                           left.second_body) <
                       static_cast<unsigned>(
                           right.second_body);
            }
            return static_cast<unsigned>(
                       left.second_kind) <
                   static_cast<unsigned>(
                       right.second_kind);
        });
    return result;
}

std::expected<ParanLatitudeProximitySet, std::string>
paran_latitude_proximities(
    const Chart& chart,
    const std::vector<GeoLocation>& places,
    const ParanLatitudeProximityOptions& options) {
    for (const GeoLocation& place : places) {
        if (!std::isfinite(place.latitude_deg) ||
            !std::isfinite(place.longitude_deg)) {
            return std::unexpected(
                "paran latitude proximities requires finite "
                "place latitude and longitude");
        }
        if (!valid_latitude(place.latitude_deg)) {
            return std::unexpected(
                "paran latitude proximities requires place "
                "latitude in (-90, 90) degrees");
        }
    }
    if (!std::isfinite(options.orb_deg) ||
        options.orb_deg < 0.0 ||
        options.orb_deg >= 180.0) {
        return std::unexpected(
            "paran latitude proximities orb_deg must be finite "
            "in [0, 180) degrees");
    }
    const auto bands =
        paran_latitude_bands(chart, options.bands);
    if (!bands) {
        return std::unexpected(
            "paran latitude proximities: " +
            bands.error());
    }

    ParanLatitudeProximitySet result;
    result.true_obliquity_deg =
        bands->true_obliquity_deg;
    result.max_abs_latitude_deg =
        bands->max_abs_latitude_deg;
    result.orb_deg = options.orb_deg;
    result.band_count = bands->bands.size();
    result.places.reserve(places.size());
    for (const GeoLocation& place : places) {
        ParanLatitudePlaceProximity entry;
        entry.location = place;
        for (std::size_t index = 0;
             index < bands->bands.size(); ++index) {
            const ParanLatitudeBand& band =
                bands->bands[index];
            const double distance_deg =
                std::abs(band.latitude_deg -
                         place.latitude_deg);
            if (distance_deg <=
                options.orb_deg + 1e-12) {
                entry.matches.push_back(
                    ParanLatitudeProximity{
                        band,
                        distance_deg,
                        GeoLocation{
                            band.latitude_deg,
                            place.longitude_deg},
                        index});
            }
        }
        std::stable_sort(
            entry.matches.begin(),
            entry.matches.end(),
            [](const ParanLatitudeProximity& left,
               const ParanLatitudeProximity& right) {
                return left.distance_deg <
                       right.distance_deg;
            });
        result.places.push_back(std::move(entry));
    }
    return result;
}

namespace {

constexpr double kPrimaryDirectionArcEpsilon = 1e-9;
constexpr double kRegiomontanusPoleEpsilon = 1e-12;

/// 由星体赤道坐标求其 Regiomontanus 位置圈极的带符号赤纬。
/// 南地平点为 (sin φ cos θ, sin φ sin θ, −cos φ)，星体向量为
/// (cos δ cos α, cos δ sin α, sin δ)；两者叉乘的 Z 分量决定极的符号，
/// 在北半球东侧为正、西侧为负（南半球相反）。位置圈不唯一时返回空。
[[nodiscard]] std::optional<double> regiomontanus_pole_deg(
    double right_ascension_deg, double declination_deg,
    double latitude_deg, double ramc_deg) noexcept {
    const double phi = latitude_deg * kPi / 180.0;
    const double theta = ramc_deg * kPi / 180.0;
    const double alpha = right_ascension_deg * kPi / 180.0;
    const double delta = declination_deg * kPi / 180.0;
    const double sx = std::sin(phi) * std::cos(theta);
    const double sy = std::sin(phi) * std::sin(theta);
    const double sz = -std::cos(phi);
    const double x = std::cos(delta) * std::cos(alpha);
    const double y = std::cos(delta) * std::sin(alpha);
    const double z = std::sin(delta);
    const double qx = sy * z - sz * y;
    const double qy = sz * x - sx * z;
    const double qz = sx * y - sy * x;
    const double norm =
        std::sqrt(qx * qx + qy * qy + qz * qz);
    if (!std::isfinite(norm) ||
        norm <= kRegiomontanusPoleEpsilon) {
        return std::nullopt;
    }
    const double pole =
        std::asin(std::clamp(qz / norm, -1.0, 1.0)) *
        180.0 / kPi;
    if (!std::isfinite(pole)) {
        return std::nullopt;
    }
    return pole;
}

/// Regiomontanus 极球法斜升坐标：`RA − asin(tan P · tan δ)`，归一到
/// `[0,360)`。`P` 的符号已包含星体所在东/西侧与南/北半球。不能在该极
/// 升落时返回空。
[[nodiscard]] std::optional<double> regiomontanus_w_deg(
    double right_ascension_deg, double declination_deg,
    double pole_deg) noexcept {
    if (!std::isfinite(right_ascension_deg) ||
        !std::isfinite(declination_deg) ||
        !std::isfinite(pole_deg)) {
        return std::nullopt;
    }
    const double argument =
        std::tan(pole_deg * kPi / 180.0) *
        std::tan(declination_deg * kPi / 180.0);
    if (!std::isfinite(argument) ||
        argument < -1.0 - 1e-12 ||
        argument > 1.0 + 1e-12) {
        return std::nullopt;
    }
    const double ascensional_difference =
        std::asin(std::clamp(argument, -1.0, 1.0)) *
        180.0 / kPi;
    return normalize_degrees(
        right_ascension_deg - ascensional_difference);
}

struct RegiomontanusPoint {
    double right_ascension_deg = 0.0;
    double declination_deg = 0.0;
    double pole_deg = 0.0;
};

/// 由黄道坐标求 Regiomontanus 位置圈数据（日期真赤道 RA/δ 与带符号极）。
/// 天球极或南北地平点使数据不唯一时返回空。
[[nodiscard]] std::optional<RegiomontanusPoint>
regiomontanus_point_deg(
    double longitude_deg, double latitude_deg,
    double obliquity_deg, double geographic_latitude_deg,
    double ramc_deg) noexcept {
    const AstrocartographyEquatorial equatorial =
        equatorial_from_ecliptic(
            longitude_deg, latitude_deg, obliquity_deg);
    if (std::abs(equatorial.declination_deg) >=
        90.0 - 1e-12) {
        return std::nullopt;
    }
    const auto pole = regiomontanus_pole_deg(
        equatorial.right_ascension_deg,
        equatorial.declination_deg,
        geographic_latitude_deg, ramc_deg);
    if (!pole) {
        return std::nullopt;
    }
    return RegiomontanusPoint{
        equatorial.right_ascension_deg,
        equatorial.declination_deg,
        *pole,
    };
}

struct PrimaryDirectionRadical {
    double right_ascension_deg = 0.0;
    double declination_deg = 0.0;
    double ascensional_difference_deg = 0.0;
    double oblique_ascension_deg = 0.0;
    double oblique_descension_deg = 0.0;
};

}  // namespace

std::string_view primary_direction_target_name(
    PrimaryDirectionTarget target) noexcept {
    switch (target) {
        case PrimaryDirectionTarget::Midheaven: return "中天";
        case PrimaryDirectionTarget::ImumCoeli: return "天底";
        case PrimaryDirectionTarget::Ascendant: return "上升";
        case PrimaryDirectionTarget::Descendant: return "下降";
    }
    return std::string_view{};
}

std::string_view primary_direction_frame_name(
    PrimaryDirectionFrame frame) noexcept {
    switch (frame) {
        case PrimaryDirectionFrame::InMundo: return "实际位置";
        case PrimaryDirectionFrame::InZodiaco: return "黄道投影";
    }
    return std::string_view{};
}

std::string_view primary_direction_time_key_name(
    PrimaryDirectionTimeKey key) noexcept {
    switch (key) {
        case PrimaryDirectionTimeKey::Ptolemy: return "Ptolemy 键";
        case PrimaryDirectionTimeKey::Naibod: return "Naibod 键";
        case PrimaryDirectionTimeKey::Cardan: return "Cardan 键";
    }
    return std::string_view{};
}

double primary_direction_arc_deg_per_year(
    PrimaryDirectionTimeKey key) noexcept {
    switch (key) {
        case PrimaryDirectionTimeKey::Ptolemy: return 1.0;
        case PrimaryDirectionTimeKey::Naibod: return 360.0 / 365.2422;
        case PrimaryDirectionTimeKey::Cardan:
            return (59.0 * 60.0 + 12.0) / 3600.0;
    }
    return 0.0;
}

PrimaryDirectionOptions primary_direction_options_for_time_key(
    PrimaryDirectionTimeKey key) noexcept {
    PrimaryDirectionOptions options;
    options.arc_deg_per_year =
        primary_direction_arc_deg_per_year(key);
    return options;
}

std::expected<PrimaryDirectionSet, std::string>
primary_directions(const Chart& chart,
                   const PrimaryDirectionOptions& options) {
    if (!std::isfinite(options.arc_deg_per_year) ||
        !(options.arc_deg_per_year > 0.0)) {
        return std::unexpected(
            "primary directions arc_deg_per_year must be finite "
            "and greater than zero");
    }
    if (!std::isfinite(options.year_days) ||
        !(options.year_days > 0.0)) {
        return std::unexpected(
            "primary directions year_days must be finite and "
            "greater than zero");
    }
    switch (options.frame) {
        case PrimaryDirectionFrame::InMundo:
        case PrimaryDirectionFrame::InZodiaco:
            break;
        default:
            return std::unexpected(
                "primary directions requires a valid frame");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            "primary directions requires a finite natal TDB");
    }
    if (!std::isfinite(chart.orientation.gast_deg)) {
        return std::unexpected(
            "primary directions requires a finite Greenwich apparent "
            "sidereal time");
    }
    if (!valid_obliquity(
            chart.orientation.true_obliquity_deg)) {
        return std::unexpected(
            "primary directions requires true obliquity finite in "
            "(0, 90) degrees");
    }
    if (!valid_latitude(
            chart.request.location.latitude_deg) ||
        !std::isfinite(
            chart.request.location.longitude_deg)) {
        return std::unexpected(
            "primary directions requires a valid geographic "
            "location");
    }

    const double ramc = qizheng::local_apparent_sidereal_time_deg(
        chart.orientation.gast_deg, chart.request.location);
    const double latitude_radians =
        chart.request.location.latitude_deg * kPi / 180.0;
    const double tan_latitude = std::tan(latitude_radians);
    std::array<PrimaryDirectionRadical, kBodyCount> radicals{};
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
        if (position == nullptr) {
            return std::unexpected(
                "primary directions requires all ten body "
                "positions");
        }
        const double longitude =
            position->ecliptic.longitude_deg;
        const double latitude =
            position->ecliptic.latitude_deg;
        if (!std::isfinite(longitude)) {
            return std::unexpected(
                "primary directions requires finite ecliptic "
                "longitude for all ten bodies");
        }
        const bool in_zodiaco =
            options.frame == PrimaryDirectionFrame::InZodiaco;
        if (!in_zodiaco) {
            if (!std::isfinite(latitude)) {
                return std::unexpected(
                    "primary directions requires finite ecliptic "
                    "longitude and latitude for all ten bodies");
            }
            if (latitude < -90.0 || latitude > 90.0) {
                return std::unexpected(
                    "primary directions ecliptic latitude must be in "
                    "[-90, 90] degrees");
            }
        }
        const AstrocartographyEquatorial equatorial =
            equatorial_from_ecliptic(
                longitude, in_zodiaco ? 0.0 : latitude,
                chart.orientation.true_obliquity_deg);
        if (std::abs(equatorial.declination_deg) >=
            90.0 - 1e-12) {
            return std::unexpected(
                "primary directions cannot compute an ascensional "
                "difference for " +
                std::string(qizheng::body_name(body)) +
                " at the natal latitude");
        }
        const double declination_radians =
            equatorial.declination_deg * kPi / 180.0;
        const double argument =
            tan_latitude * std::tan(declination_radians);
        if (!std::isfinite(argument) ||
            argument < -1.0 - 1e-12 ||
            argument > 1.0 + 1e-12) {
            return std::unexpected(
                "primary directions cannot compute an ascensional "
                "difference for " +
                std::string(qizheng::body_name(body)) +
                " at the natal latitude");
        }
        const double ascensional_difference =
            std::asin(std::clamp(argument, -1.0, 1.0)) *
            180.0 / kPi;
        radicals[index] = PrimaryDirectionRadical{
            equatorial.right_ascension_deg,
            equatorial.declination_deg,
            ascensional_difference,
            normalize_degrees(
                equatorial.right_ascension_deg -
                ascensional_difference),
            normalize_degrees(
                equatorial.right_ascension_deg +
                ascensional_difference),
        };
    }

    PrimaryDirectionSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(kBodyCount * 4);
    constexpr std::array<PrimaryDirectionTarget, 4> kTargets = {
        PrimaryDirectionTarget::Midheaven,
        PrimaryDirectionTarget::ImumCoeli,
        PrimaryDirectionTarget::Ascendant,
        PrimaryDirectionTarget::Descendant,
    };
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const PrimaryDirectionRadical& radical = radicals[index];
        for (const PrimaryDirectionTarget target : kTargets) {
            double source_deg = 0.0;
            double target_deg = 0.0;
            switch (target) {
                case PrimaryDirectionTarget::Midheaven:
                    source_deg =
                        radical.right_ascension_deg;
                    target_deg = ramc;
                    break;
                case PrimaryDirectionTarget::ImumCoeli:
                    source_deg =
                        radical.right_ascension_deg;
                    target_deg = ramc + 180.0;
                    break;
                case PrimaryDirectionTarget::Ascendant:
                    source_deg =
                        radical.oblique_ascension_deg;
                    target_deg = ramc + 90.0;
                    break;
                case PrimaryDirectionTarget::Descendant:
                    source_deg =
                        radical.oblique_descension_deg;
                    target_deg = ramc + 270.0;
                    break;
            }
            double direct_arc =
                normalize_degrees(source_deg - target_deg);
            if (direct_arc < kPrimaryDirectionArcEpsilon ||
                direct_arc >
                    360.0 - kPrimaryDirectionArcEpsilon) {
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
                    "primary directions produces a non-finite "
                    "direction or date");
            }
            result.directions.push_back(
                PrimaryDirection{
                    kBodyOrder[index],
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

std::expected<PrimaryDirectionBetweenSet, std::string>
primary_directions_between_bodies(
    const Chart& chart,
    const PrimaryDirectionOptions& options) {
    if (!std::isfinite(options.arc_deg_per_year) ||
        !(options.arc_deg_per_year > 0.0)) {
        return std::unexpected(
            "primary directions between bodies arc_deg_per_year "
            "must be finite and greater than zero");
    }
    if (!std::isfinite(options.year_days) ||
        !(options.year_days > 0.0)) {
        return std::unexpected(
            "primary directions between bodies year_days must be "
            "finite and greater than zero");
    }
    switch (options.frame) {
        case PrimaryDirectionFrame::InMundo:
        case PrimaryDirectionFrame::InZodiaco:
            break;
        default:
            return std::unexpected(
                "primary directions between bodies requires a "
                "valid frame");
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(
            "primary directions between bodies requires a finite "
            "natal TDB");
    }
    if (!std::isfinite(chart.orientation.gast_deg)) {
        return std::unexpected(
            "primary directions between bodies requires a finite "
            "Greenwich apparent sidereal time");
    }
    if (!valid_obliquity(
            chart.orientation.true_obliquity_deg)) {
        return std::unexpected(
            "primary directions between bodies requires true "
            "obliquity finite in (0, 90) degrees");
    }
    if (!valid_latitude(
            chart.request.location.latitude_deg) ||
        !std::isfinite(
            chart.request.location.longitude_deg)) {
        return std::unexpected(
            "primary directions between bodies requires a valid "
            "geographic location");
    }

    const double ramc = qizheng::local_apparent_sidereal_time_deg(
        chart.orientation.gast_deg, chart.request.location);
    const double latitude_radians =
        chart.request.location.latitude_deg * kPi / 180.0;
    const double tan_latitude = std::tan(latitude_radians);

    struct Radical {
        double right_ascension_deg = 0.0;
        double declination_deg = 0.0;
        double semi_arc_deg = 0.0;
        double meridian_distance_deg = 0.0;
    };
    std::array<Radical, kBodyCount> radicals{};
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
        if (position == nullptr) {
            return std::unexpected(
                "primary directions between bodies requires all ten "
                "body positions");
        }
        const double longitude =
            position->ecliptic.longitude_deg;
        const double latitude =
            position->ecliptic.latitude_deg;
        if (!std::isfinite(longitude)) {
            return std::unexpected(
                "primary directions between bodies requires finite "
                "ecliptic longitude for all ten bodies");
        }
        const bool in_zodiaco =
            options.frame == PrimaryDirectionFrame::InZodiaco;
        if (!in_zodiaco) {
            if (!std::isfinite(latitude)) {
                return std::unexpected(
                    "primary directions between bodies requires "
                    "finite ecliptic longitude and latitude for all "
                    "ten bodies");
            }
            if (latitude < -90.0 || latitude > 90.0) {
                return std::unexpected(
                    "primary directions between bodies ecliptic "
                    "latitude must be in [-90, 90] degrees");
            }
        }
        const AstrocartographyEquatorial equatorial =
            equatorial_from_ecliptic(
                longitude, in_zodiaco ? 0.0 : latitude,
                chart.orientation.true_obliquity_deg);
        if (std::abs(equatorial.declination_deg) >=
            90.0 - 1e-12) {
            return std::unexpected(
                "primary directions between bodies cannot compute "
                "an ascensional difference for " +
                std::string(qizheng::body_name(body)) +
                " at the natal latitude");
        }
        const double declination_radians =
            equatorial.declination_deg * kPi / 180.0;
        const double argument =
            tan_latitude * std::tan(declination_radians);
        if (!std::isfinite(argument) ||
            argument < -1.0 - 1e-12 ||
            argument > 1.0 + 1e-12) {
            return std::unexpected(
                "primary directions between bodies cannot compute "
                "an ascensional difference for " +
                std::string(qizheng::body_name(body)) +
                " at the natal latitude");
        }
        const double ascensional_difference =
            std::asin(std::clamp(argument, -1.0, 1.0)) *
            180.0 / kPi;
        const double diurnal_semi_arc =
            90.0 + ascensional_difference;
        const double nocturnal_semi_arc =
            90.0 - ascensional_difference;
        const double hour_angle = signed_degrees(
            ramc - equatorial.right_ascension_deg);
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
                "primary directions between bodies cannot compute "
                "a proportional semi-arc for " +
                std::string(qizheng::body_name(body)) +
                " at the natal latitude");
        }
        if (meridian_distance < 0.0) {
            meridian_distance = 0.0;
        }
        if (meridian_distance > semi_arc) {
            meridian_distance = semi_arc;
        }
        radicals[index] = Radical{
            equatorial.right_ascension_deg,
            equatorial.declination_deg,
            semi_arc,
            meridian_distance,
        };
    }

    PrimaryDirectionBetweenSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(
        kBodyCount * (kBodyCount - 1));
    for (std::size_t first_index = 0;
         first_index < kBodyCount; ++first_index) {
        for (std::size_t second_index = 0;
             second_index < kBodyCount; ++second_index) {
            if (first_index == second_index) {
                continue;
            }
            const Radical& significator =
                radicals[first_index];
            const Radical& promissor =
                radicals[second_index];
            double direct_arc = std::abs(
                promissor.meridian_distance_deg -
                promissor.semi_arc_deg *
                    (significator.meridian_distance_deg /
                     significator.semi_arc_deg));
            double converse_arc = std::abs(
                significator.meridian_distance_deg -
                significator.semi_arc_deg *
                    (promissor.meridian_distance_deg /
                     promissor.semi_arc_deg));
            if (direct_arc < kPrimaryDirectionArcEpsilon ||
                direct_arc >
                    360.0 - kPrimaryDirectionArcEpsilon) {
                direct_arc = 0.0;
            }
            if (converse_arc < kPrimaryDirectionArcEpsilon ||
                converse_arc >
                    360.0 - kPrimaryDirectionArcEpsilon) {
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
                    "primary directions between bodies produces a "
                    "non-finite direction or date");
            }
            result.directions.push_back(
                PrimaryDirectionBetween{
                    kBodyOrder[first_index],
                    kBodyOrder[second_index],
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

std::expected<PrimaryDirectionRegiomontanusSet, std::string>
primary_directions_between_bodies_regiomontanus(
    const Chart& chart,
    const PrimaryDirectionOptions& options) {
    constexpr std::string_view kFeature =
        "Regiomontanus primary directions between bodies";
    const auto message = [&](const std::string& detail) {
        return std::string(kFeature) + " " + detail;
    };
    if (!std::isfinite(options.arc_deg_per_year) ||
        !(options.arc_deg_per_year > 0.0)) {
        return std::unexpected(message(
            "arc_deg_per_year must be finite and greater than zero"));
    }
    if (!std::isfinite(options.year_days) ||
        !(options.year_days > 0.0)) {
        return std::unexpected(message(
            "year_days must be finite and greater than zero"));
    }
    switch (options.frame) {
        case PrimaryDirectionFrame::InMundo:
        case PrimaryDirectionFrame::InZodiaco:
            break;
        default:
            return std::unexpected(message("requires a valid frame"));
    }
    if (!std::isfinite(chart.request.jd_tdb)) {
        return std::unexpected(message("requires a finite natal TDB"));
    }
    if (!std::isfinite(chart.orientation.gast_deg)) {
        return std::unexpected(message(
            "requires a finite Greenwich apparent sidereal time"));
    }
    if (!valid_obliquity(chart.orientation.true_obliquity_deg)) {
        return std::unexpected(message(
            "requires true obliquity finite in (0, 90) degrees"));
    }
    if (!valid_latitude(chart.request.location.latitude_deg) ||
        !std::isfinite(chart.request.location.longitude_deg)) {
        return std::unexpected(message(
            "requires a valid geographic location"));
    }

    const double ramc = qizheng::local_apparent_sidereal_time_deg(
        chart.orientation.gast_deg, chart.request.location);
    struct Radical {
        double right_ascension_deg = 0.0;
        double declination_deg = 0.0;
        double pole_deg = 0.0;
    };
    std::array<Radical, kBodyCount> radicals{};
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position = find_chart_body(chart, body);
        if (position == nullptr) {
            return std::unexpected(message(
                "requires all ten body positions"));
        }
        const double longitude =
            position->ecliptic.longitude_deg;
        const double latitude =
            position->ecliptic.latitude_deg;
        if (!std::isfinite(longitude)) {
            return std::unexpected(message(
                "requires finite ecliptic longitude for all ten bodies"));
        }
        const bool in_zodiaco =
            options.frame == PrimaryDirectionFrame::InZodiaco;
        if (!in_zodiaco) {
            if (!std::isfinite(latitude)) {
                return std::unexpected(message(
                    "requires finite ecliptic longitude and latitude "
                    "for all ten bodies"));
            }
            if (latitude < -90.0 || latitude > 90.0) {
                return std::unexpected(message(
                    "ecliptic latitude must be in [-90, 90] degrees"));
            }
        }
        const AstrocartographyEquatorial equatorial =
            equatorial_from_ecliptic(
                longitude, in_zodiaco ? 0.0 : latitude,
                chart.orientation.true_obliquity_deg);
        if (std::abs(equatorial.declination_deg) >=
            90.0 - 1e-12) {
            return std::unexpected(message(
                "cannot compute a direction for " +
                std::string(qizheng::body_name(body)) +
                " at the celestial pole"));
        }
        const auto pole = regiomontanus_pole_deg(
            equatorial.right_ascension_deg,
            equatorial.declination_deg,
            chart.request.location.latitude_deg, ramc);
        if (!pole) {
            return std::unexpected(message(
                "cannot define a Regiomontanus position circle for " +
                std::string(qizheng::body_name(body)) +
                " at the north/south horizon point"));
        }
        radicals[index] = Radical{
            equatorial.right_ascension_deg,
            equatorial.declination_deg,
            *pole,
        };
    }

    // oblique[pole_index][entry_index]：以 radicals[pole_index] 的极高度
    // 求 radicals[entry_index] 的斜升坐标。所有 100 个组合都会在下面的
    // 有序对中使用，因此预先校验全部组合。
    std::array<std::array<double, kBodyCount>, kBodyCount>
        oblique{};
    for (std::size_t pole_index = 0;
         pole_index < kBodyCount; ++pole_index) {
        for (std::size_t entry_index = 0;
             entry_index < kBodyCount; ++entry_index) {
            const auto w = regiomontanus_w_deg(
                radicals[entry_index].right_ascension_deg,
                radicals[entry_index].declination_deg,
                radicals[pole_index].pole_deg);
            if (!w) {
                return std::unexpected(message(
                    "cannot compute an oblique ascension for " +
                    std::string(qizheng::body_name(
                        kBodyOrder[entry_index])) +
                    " under the Regiomontanus pole of " +
                    std::string(qizheng::body_name(
                        kBodyOrder[pole_index]))));
            }
            oblique[pole_index][entry_index] = *w;
        }
    }

    PrimaryDirectionRegiomontanusSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(kBodyCount * (kBodyCount - 1));
    for (std::size_t first_index = 0;
         first_index < kBodyCount; ++first_index) {
        for (std::size_t second_index = 0;
             second_index < kBodyCount; ++second_index) {
            if (first_index == second_index) {
                continue;
            }
            double direct_arc = normalize_degrees(
                oblique[first_index][second_index] -
                oblique[first_index][first_index]);
            if (direct_arc < kPrimaryDirectionArcEpsilon ||
                direct_arc >
                    360.0 - kPrimaryDirectionArcEpsilon) {
                direct_arc = 0.0;
            }
            double converse_arc = normalize_degrees(
                oblique[second_index][first_index] -
                oblique[second_index][second_index]);
            if (converse_arc < kPrimaryDirectionArcEpsilon ||
                converse_arc >
                    360.0 - kPrimaryDirectionArcEpsilon) {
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
                PrimaryDirectionRegiomontanusBetween{
                    kBodyOrder[first_index],
                    kBodyOrder[second_index],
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

std::string_view
primary_direction_parallel_kind_name(
    PrimaryDirectionParallelKind kind) noexcept {
    switch (kind) {
        case PrimaryDirectionParallelKind::Parallel:
            return "平行";
        case PrimaryDirectionParallelKind::ContraParallel:
            return "反平行";
    }
    return std::string_view{};
}

std::expected<PrimaryDirectionParallelSet, std::string>
primary_directions_zodiacal_parallels(
    const Chart& chart,
    const PrimaryDirectionOptions& options) {
    constexpr std::string_view kFeature =
        "primary directions zodiacal parallels";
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
            std::string(kFeature) +
            " requires a finite natal TDB");
    }
    if (!std::isfinite(chart.orientation.gast_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a finite Greenwich apparent sidereal time");
    }
    if (!valid_obliquity(
            chart.orientation.true_obliquity_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires true obliquity finite in (0, 90) degrees");
    }
    if (!valid_latitude(
            chart.request.location.latitude_deg) ||
        !std::isfinite(
            chart.request.location.longitude_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a valid geographic location");
    }

    const double ramc = qizheng::local_apparent_sidereal_time_deg(
        chart.orientation.gast_deg, chart.request.location);
    const double latitude_radians =
        chart.request.location.latitude_deg * kPi / 180.0;
    const double tan_latitude = std::tan(latitude_radians);
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    const double sin_obliquity =
        std::sin(obliquity * kPi / 180.0);
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;

    struct Radical {
        double right_ascension_deg = 0.0;
        double declination_deg = 0.0;
        double semi_arc_deg = 0.0;
        double meridian_distance_deg = 0.0;
    };
    std::array<Radical, kBodyCount> radicals{};
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
        if (position == nullptr) {
            return std::unexpected(
                std::string(kFeature) +
                " requires all ten body positions");
        }
        const double longitude =
            position->ecliptic.longitude_deg;
        const double latitude =
            position->ecliptic.latitude_deg;
        if (!std::isfinite(longitude)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite ecliptic longitude for all ten "
                "bodies");
        }
        if (!in_zodiaco) {
            if (!std::isfinite(latitude)) {
                return std::unexpected(
                    std::string(kFeature) +
                    " requires finite ecliptic longitude and "
                    "latitude for all ten bodies");
            }
            if (latitude < -90.0 || latitude > 90.0) {
                return std::unexpected(
                    std::string(kFeature) +
                    " ecliptic latitude must be in [-90, 90] degrees");
            }
        }
        const AstrocartographyEquatorial equatorial =
            equatorial_from_ecliptic(
                longitude, in_zodiaco ? 0.0 : latitude,
                obliquity);
        if (std::abs(equatorial.declination_deg) >=
            90.0 - 1e-12) {
            return std::unexpected(
                std::string(kFeature) +
                " cannot compute an ascensional difference for " +
                std::string(qizheng::body_name(body)) +
                " at the natal latitude");
        }
        const double declination_radians =
            equatorial.declination_deg * kPi / 180.0;
        const double argument =
            tan_latitude * std::tan(declination_radians);
        if (!std::isfinite(argument) ||
            argument < -1.0 - 1e-12 ||
            argument > 1.0 + 1e-12) {
            return std::unexpected(
                std::string(kFeature) +
                " cannot compute an ascensional difference for " +
                std::string(qizheng::body_name(body)) +
                " at the natal latitude");
        }
        const double ascensional_difference =
            std::asin(std::clamp(argument, -1.0, 1.0)) *
            180.0 / kPi;
        const double diurnal_semi_arc =
            90.0 + ascensional_difference;
        const double nocturnal_semi_arc =
            90.0 - ascensional_difference;
        const double hour_angle = signed_degrees(
            ramc - equatorial.right_ascension_deg);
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
                std::string(kFeature) +
                " cannot compute a proportional semi-arc for " +
                std::string(qizheng::body_name(body)) +
                " at the natal latitude");
        }
        if (meridian_distance < 0.0) {
            meridian_distance = 0.0;
        }
        if (meridian_distance > semi_arc) {
            meridian_distance = semi_arc;
        }
        radicals[index] = Radical{
            equatorial.right_ascension_deg,
            equatorial.declination_deg,
            semi_arc,
            meridian_distance,
        };
    }

    const auto degree_radical =
        [&](double longitude_deg, double& semi_arc_deg,
            double& meridian_distance_deg) -> bool {
        const AstrocartographyEquatorial equatorial =
            equatorial_from_ecliptic(
                longitude_deg, 0.0, obliquity);
        if (std::abs(equatorial.declination_deg) >=
            90.0 - 1e-12) {
            return false;
        }
        const double declination_radians =
            equatorial.declination_deg * kPi / 180.0;
        const double argument =
            tan_latitude * std::tan(declination_radians);
        if (!std::isfinite(argument) ||
            argument < -1.0 - 1e-12 ||
            argument > 1.0 + 1e-12) {
            return false;
        }
        const double ascensional_difference =
            std::asin(std::clamp(argument, -1.0, 1.0)) *
            180.0 / kPi;
        const double diurnal_semi_arc =
            90.0 + ascensional_difference;
        const double nocturnal_semi_arc =
            90.0 - ascensional_difference;
        const double hour_angle = signed_degrees(
            ramc - equatorial.right_ascension_deg);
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
            return false;
        }
        if (meridian_distance < 0.0) {
            meridian_distance = 0.0;
        }
        if (meridian_distance > semi_arc) {
            meridian_distance = semi_arc;
        }
        semi_arc_deg = semi_arc;
        meridian_distance_deg = meridian_distance;
        return true;
    };

    PrimaryDirectionParallelSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(
        kBodyCount * (kBodyCount - 1) * 4);
    constexpr std::array<PrimaryDirectionParallelKind, 2>
        kKinds = {
            PrimaryDirectionParallelKind::Parallel,
            PrimaryDirectionParallelKind::ContraParallel,
        };
    for (std::size_t significator_index = 0;
         significator_index < kBodyCount;
         ++significator_index) {
        const Radical& significator =
            radicals[significator_index];
        for (std::size_t promissor_index = 0;
             promissor_index < kBodyCount;
             ++promissor_index) {
            if (significator_index == promissor_index) {
                continue;
            }
            const double source_declination =
                radicals[promissor_index].declination_deg;
            for (const PrimaryDirectionParallelKind kind :
                 kKinds) {
                const double target_declination =
                    kind ==
                            PrimaryDirectionParallelKind::Parallel
                        ? source_declination
                        : -source_declination;
                const double sin_target =
                    std::sin(target_declination * kPi /
                             180.0);
                if (std::abs(sin_target) >
                    sin_obliquity + 1e-12) {
                    continue;
                }
                const double ratio = std::clamp(
                    sin_target / sin_obliquity, -1.0, 1.0);
                const double base =
                    std::asin(ratio) * 180.0 / kPi;
                std::array<double, 2> solutions{
                    normalize_degrees(base),
                    normalize_degrees(180.0 - base),
                };
                std::size_t solution_count = 1;
                if (std::abs(solutions[0] - solutions[1]) >
                    1e-12) {
                    solution_count = 2;
                    if (solutions[1] < solutions[0]) {
                        std::swap(solutions[0], solutions[1]);
                    }
                }
                for (std::size_t slot = 0;
                     slot < solution_count; ++slot) {
                    double target_semi_arc = 0.0;
                    double target_meridian_distance = 0.0;
                    if (!degree_radical(
                            solutions[slot],
                            target_semi_arc,
                            target_meridian_distance)) {
                        continue;
                    }
                    double direct_arc = std::abs(
                        target_meridian_distance -
                        target_semi_arc *
                            (significator.meridian_distance_deg /
                             significator.semi_arc_deg));
                    double converse_arc = std::abs(
                        significator.meridian_distance_deg -
                        significator.semi_arc_deg *
                            (target_meridian_distance /
                             target_semi_arc));
                    if (direct_arc <
                            kPrimaryDirectionArcEpsilon ||
                        direct_arc >
                            360.0 -
                                kPrimaryDirectionArcEpsilon) {
                        direct_arc = 0.0;
                    }
                    if (converse_arc <
                            kPrimaryDirectionArcEpsilon ||
                        converse_arc >
                            360.0 -
                                kPrimaryDirectionArcEpsilon) {
                        converse_arc = 0.0;
                    }
                    const double direct_years =
                        direct_arc /
                        options.arc_deg_per_year;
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
                    const AstrocartographyEquatorial target_equatorial =
                        equatorial_from_ecliptic(
                            solutions[slot], 0.0, obliquity);
                    if (!std::isfinite(direct_arc) ||
                        !std::isfinite(converse_arc) ||
                        !std::isfinite(direct_years) ||
                        !std::isfinite(converse_years) ||
                        !std::isfinite(direct_jd) ||
                        !std::isfinite(converse_jd) ||
                        !std::isfinite(
                            target_equatorial.declination_deg)) {
                        return std::unexpected(
                            std::string(kFeature) +
                            " produces a non-finite direction or "
                            "date");
                    }
                    result.directions.push_back(
                        PrimaryDirectionParallel{
                            kBodyOrder[significator_index],
                            kBodyOrder[promissor_index],
                            kind,
                            solutions[slot],
                            target_equatorial.declination_deg,
                            direct_arc,
                            converse_arc,
                            direct_years,
                            converse_years,
                            direct_jd,
                            converse_jd,
                        });
                }
            }
        }
    }
    return result;
}

std::expected<PrimaryDirectionCuspSet, std::string>
primary_directions_to_house_cusps(
    const Chart& chart,
    const PrimaryDirectionOptions& options) {
    constexpr std::string_view kFeature =
        "primary directions to house cusps";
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
        const AstrocartographyEquatorial equatorial =
            equatorial_from_ecliptic(
                longitude_deg, latitude_deg, obliquity);
        if (std::abs(equatorial.declination_deg) >=
            90.0 - 1e-12) {
            return std::unexpected(
                "cannot compute an ascensional difference at "
                "a celestial pole");
        }
        const double declination_radians =
            equatorial.declination_deg * kPi / 180.0;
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
        const double hour_angle = signed_degrees(
            ramc - equatorial.right_ascension_deg);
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

    const auto target_index_for_cusp =
        [](std::uint8_t cusp) -> int {
        switch (cusp) {
            case 1: return 2;   // Ascendant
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
        const auto derived = semi_arc_for(longitude, 0.0);
        if (!derived) {
            return std::unexpected(
                std::string(kFeature) + " cusp " +
                std::to_string(cusp) + ": " + derived.error());
        }
        cusp_arcs[static_cast<std::size_t>(cusp) - 1] =
            *derived;
    }

    PrimaryDirectionCuspSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(kBodyCount * kHouseCount);
    for (std::size_t body_index = 0;
         body_index < kBodyCount; ++body_index) {
        const Body body = kBodyOrder[body_index];
        const BodyPosition* position =
            find_chart_body(chart, body);
        if (position == nullptr) {
            return std::unexpected(
                std::string(kFeature) +
                " requires all ten body positions");
        }
        const double body_latitude =
            in_zodiaco
                ? 0.0
                : position->ecliptic.latitude_deg;
        const auto body_arc = semi_arc_for(
            position->ecliptic.longitude_deg,
            body_latitude);
        if (!body_arc) {
            return std::unexpected(
                std::string(kFeature) + " for " +
                std::string(qizheng::body_name(body)) + ": " +
                body_arc.error());
        }
        for (std::uint8_t cusp = 1;
             cusp <= static_cast<std::uint8_t>(kHouseCount);
             ++cusp) {
            const int target_index =
                target_index_for_cusp(cusp);
            if (target_index >= 0) {
                const PrimaryDirection& source =
                    angles->directions
                        [body_index * 4 +
                         static_cast<std::size_t>(
                             target_index)];
                result.directions.push_back(
                    PrimaryDirectionCusp{
                        body,
                        cusp,
                        source.direct_arc_deg,
                        source.converse_arc_deg,
                        source.direct_years,
                        source.converse_years,
                        source.direct_jd_tdb,
                        source.converse_jd_tdb,
                    });
                continue;
            }
            const SemiArc& cusp_arc =
                cusp_arcs[static_cast<std::size_t>(cusp) -
                          1];
            double direct_arc = std::abs(
                cusp_arc.meridian_distance -
                cusp_arc.semi_arc *
                    (body_arc->meridian_distance /
                     body_arc->semi_arc));
            double converse_arc = std::abs(
                body_arc->meridian_distance -
                body_arc->semi_arc *
                    (cusp_arc.meridian_distance /
                     cusp_arc.semi_arc));
            if (direct_arc < kPrimaryDirectionArcEpsilon ||
                direct_arc >
                    360.0 - kPrimaryDirectionArcEpsilon) {
                direct_arc = 0.0;
            }
            if (converse_arc <
                    kPrimaryDirectionArcEpsilon ||
                converse_arc >
                    360.0 - kPrimaryDirectionArcEpsilon) {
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
                PrimaryDirectionCusp{
                    body,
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

std::expected<PrimaryDirectionRegiomontanusCuspSet, std::string>
primary_directions_to_house_cusps_regiomontanus(
    const Chart& chart,
    const PrimaryDirectionOptions& options) {
    constexpr std::string_view kFeature =
        "Regiomontanus primary directions to house cusps";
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

    std::array<RegiomontanusPoint, kBodyCount> bodies{};
    std::array<double, kBodyCount> body_self_w{};
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
        if (position == nullptr) {
            return std::unexpected(message(
                "requires all ten body positions"));
        }
        const double longitude =
            position->ecliptic.longitude_deg;
        const double latitude =
            position->ecliptic.latitude_deg;
        if (!std::isfinite(longitude) ||
            (!in_zodiaco && !std::isfinite(latitude))) {
            return std::unexpected(message(
                "requires finite ecliptic coordinates for all ten "
                "bodies"));
        }
        const auto point = regiomontanus_point_deg(
            longitude, in_zodiaco ? 0.0 : latitude,
            obliquity, geographic_latitude, ramc);
        if (!point) {
            return std::unexpected(message(
                "cannot define a Regiomontanus position circle for " +
                std::string(qizheng::body_name(body))));
        }
        bodies[index] = *point;
        const auto self_w = regiomontanus_w_deg(
            point->right_ascension_deg,
            point->declination_deg, point->pole_deg);
        if (!self_w) {
            return std::unexpected(message(
                "cannot compute an oblique ascension for " +
                std::string(qizheng::body_name(body)) +
                " under the Regiomontanus pole of " +
                std::string(qizheng::body_name(body))));
        }
        body_self_w[index] = *self_w;
    }

    const auto target_index_for_cusp =
        [](std::uint8_t cusp) -> int {
        switch (cusp) {
            case 1: return 2;   // Ascendant
            case 4: return 1;   // Imum Coeli
            case 7: return 3;   // Descendant
            case 10: return 0;  // Midheaven
            default: return -1;
        }
    };
    std::array<RegiomontanusPoint, kHouseCount> cusps{};
    std::array<double, kHouseCount> cusp_self_w{};
    for (std::size_t cusp = 1;
         cusp <= kHouseCount; ++cusp) {
        const std::uint8_t cusp_number =
            static_cast<std::uint8_t>(cusp);
        if (target_index_for_cusp(cusp_number) >= 0) {
            continue;
        }
        const std::size_t cusp_index = cusp - 1;
        const double longitude =
            chart.houses.cusp_longitudes_deg[cusp_index];
        if (!std::isfinite(longitude)) {
            return std::unexpected(message(
                "requires finite ecliptic longitude for cusp " +
                std::to_string(cusp)));
        }
        const auto point = regiomontanus_point_deg(
            longitude, 0.0, obliquity,
            geographic_latitude, ramc);
        if (!point) {
            return std::unexpected(message(
                "cannot define a Regiomontanus position circle for "
                "cusp " +
                std::to_string(cusp)));
        }
        cusps[cusp_index] = *point;
        const auto self_w = regiomontanus_w_deg(
            point->right_ascension_deg,
            point->declination_deg, point->pole_deg);
        if (!self_w) {
            return std::unexpected(message(
                "cannot compute an oblique ascension for cusp " +
                std::to_string(cusp) +
                " under the Regiomontanus pole of cusp " +
                std::to_string(cusp)));
        }
        cusp_self_w[cusp_index] = *self_w;
    }

    PrimaryDirectionRegiomontanusCuspSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(kBodyCount * kHouseCount);
    for (std::size_t body_index = 0;
         body_index < kBodyCount; ++body_index) {
        const Body body = kBodyOrder[body_index];
        for (std::size_t cusp = 1;
             cusp <= kHouseCount; ++cusp) {
            const std::size_t cusp_index = cusp - 1;
            const std::uint8_t cusp_number =
                static_cast<std::uint8_t>(cusp);
            const int target_index =
                target_index_for_cusp(cusp_number);
            if (target_index >= 0) {
                const PrimaryDirection& source =
                    angles->directions
                        [body_index * 4 +
                         static_cast<std::size_t>(
                             target_index)];
                result.directions.push_back(
                    PrimaryDirectionRegiomontanusCusp{
                        body,
                        cusp_number,
                        source.direct_arc_deg,
                        source.converse_arc_deg,
                        source.direct_years,
                        source.converse_years,
                        source.direct_jd_tdb,
                        source.converse_jd_tdb,
                    });
                continue;
            }
            const auto w_cusp_under_body =
                regiomontanus_w_deg(
                    cusps[cusp_index].right_ascension_deg,
                    cusps[cusp_index].declination_deg,
                    bodies[body_index].pole_deg);
            if (!w_cusp_under_body) {
                return std::unexpected(message(
                    "cannot compute an oblique ascension for cusp " +
                    std::to_string(cusp) +
                    " under the Regiomontanus pole of " +
                    std::string(qizheng::body_name(body))));
            }
            const auto w_body_under_cusp =
                regiomontanus_w_deg(
                    bodies[body_index].right_ascension_deg,
                    bodies[body_index].declination_deg,
                    cusps[cusp_index].pole_deg);
            if (!w_body_under_cusp) {
                return std::unexpected(message(
                    "cannot compute an oblique ascension for " +
                    std::string(qizheng::body_name(body)) +
                    " under the Regiomontanus pole of cusp " +
                    std::to_string(cusp)));
            }
            double direct_arc = normalize_degrees(
                *w_cusp_under_body -
                body_self_w[body_index]);
            if (direct_arc < kPrimaryDirectionArcEpsilon ||
                direct_arc >
                    360.0 - kPrimaryDirectionArcEpsilon) {
                direct_arc = 0.0;
            }
            double converse_arc = normalize_degrees(
                *w_body_under_cusp -
                cusp_self_w[cusp_index]);
            if (converse_arc < kPrimaryDirectionArcEpsilon ||
                converse_arc >
                    360.0 - kPrimaryDirectionArcEpsilon) {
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
                PrimaryDirectionRegiomontanusCusp{
                    body,
                    cusp_number,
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

std::expected<PrimaryDirectionRaptParallelSet, std::string>
primary_directions_rapt_parallels(
    const Chart& chart,
    const PrimaryDirectionOptions& options) {
    constexpr std::string_view kFeature =
        "primary directions rapt parallels";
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
            std::string(kFeature) +
            " requires a finite natal TDB");
    }
    if (!std::isfinite(chart.orientation.gast_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a finite Greenwich apparent sidereal time");
    }
    if (!valid_obliquity(
            chart.orientation.true_obliquity_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires true obliquity finite in (0, 90) degrees");
    }
    if (!valid_latitude(
            chart.request.location.latitude_deg) ||
        !std::isfinite(
            chart.request.location.longitude_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a valid geographic location");
    }

    const double ramc = qizheng::local_apparent_sidereal_time_deg(
        chart.orientation.gast_deg, chart.request.location);
    const double latitude_radians =
        chart.request.location.latitude_deg * kPi / 180.0;
    const double tan_latitude = std::tan(latitude_radians);
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;
    struct Radical {
        double right_ascension_deg = 0.0;
        double primary_semi_arc_deg = 0.0;
        double converse_semi_arc_deg = 0.0;
        double meridian_distance_deg = 0.0;
        double converse_meridian_distance_deg = 0.0;
        bool upper = false;
    };
    std::array<Radical, kBodyCount> radicals{};
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
        if (position == nullptr) {
            return std::unexpected(
                std::string(kFeature) +
                " requires all ten body positions");
        }
        const double longitude =
            position->ecliptic.longitude_deg;
        const double latitude =
            position->ecliptic.latitude_deg;
        if (!std::isfinite(longitude)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite ecliptic longitude for all ten "
                "bodies");
        }
        if (!in_zodiaco) {
            if (!std::isfinite(latitude)) {
                return std::unexpected(
                    std::string(kFeature) +
                    " requires finite ecliptic longitude and "
                    "latitude for all ten bodies");
            }
            if (latitude < -90.0 || latitude > 90.0) {
                return std::unexpected(
                    std::string(kFeature) +
                    " ecliptic latitude must be in [-90, 90] degrees");
            }
        }
        const AstrocartographyEquatorial equatorial =
            equatorial_from_ecliptic(
                longitude, in_zodiaco ? 0.0 : latitude,
                obliquity);
        if (std::abs(equatorial.declination_deg) >=
            90.0 - 1e-12) {
            return std::unexpected(
                std::string(kFeature) +
                " cannot compute an ascensional difference for " +
                std::string(qizheng::body_name(body)) +
                " at the natal latitude");
        }
        const double declination_radians =
            equatorial.declination_deg * kPi / 180.0;
        const double argument =
            tan_latitude * std::tan(declination_radians);
        if (!std::isfinite(argument) ||
            argument < -1.0 - 1e-12 ||
            argument > 1.0 + 1e-12) {
            return std::unexpected(
                std::string(kFeature) +
                " cannot compute an ascensional difference for " +
                std::string(qizheng::body_name(body)) +
                " at the natal latitude");
        }
        const double ascensional_difference =
            std::asin(std::clamp(argument, -1.0, 1.0)) *
            180.0 / kPi;
        const double diurnal_semi_arc =
            90.0 + ascensional_difference;
        const double nocturnal_semi_arc =
            90.0 - ascensional_difference;
        const double hour_angle = signed_degrees(
            ramc - equatorial.right_ascension_deg);
        const bool upper =
            std::abs(hour_angle) < diurnal_semi_arc;
        const double primary_semi_arc =
            upper ? diurnal_semi_arc : nocturnal_semi_arc;
        const double converse_semi_arc =
            upper ? nocturnal_semi_arc : diurnal_semi_arc;
        double meridian_distance =
            upper ? std::abs(hour_angle)
                  : 180.0 - std::abs(hour_angle);
        if (!(primary_semi_arc > 1e-9) ||
            !(converse_semi_arc > 1e-9) ||
            !std::isfinite(primary_semi_arc) ||
            !std::isfinite(converse_semi_arc) ||
            !std::isfinite(meridian_distance) ||
            meridian_distance < -1e-9 ||
            meridian_distance > primary_semi_arc + 1e-9) {
            return std::unexpected(
                std::string(kFeature) +
                " cannot compute a proportional semi-arc for " +
                std::string(qizheng::body_name(body)) +
                " at the natal latitude");
        }
        if (meridian_distance < 0.0) {
            meridian_distance = 0.0;
        }
        if (meridian_distance > primary_semi_arc) {
            meridian_distance = primary_semi_arc;
        }
        radicals[index] = Radical{
            equatorial.right_ascension_deg,
            primary_semi_arc,
            converse_semi_arc,
            meridian_distance,
            180.0 - meridian_distance,
            upper,
        };
    }

    const auto smallest_ra_difference =
        [](double left, double right) {
            const double wrapped =
                normalize_degrees(left - right + 180.0) -
                180.0;
            return std::abs(wrapped);
        };
    const auto smooth_arc = [](double arc) {
        if (arc < kPrimaryDirectionArcEpsilon ||
            arc > 360.0 - kPrimaryDirectionArcEpsilon) {
            return 0.0;
        }
        return arc;
    };

    PrimaryDirectionRaptParallelSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(
        kBodyCount * (kBodyCount - 1));
    for (std::size_t promissor_index = 0;
         promissor_index < kBodyCount;
         ++promissor_index) {
        for (std::size_t significator_index = 0;
             significator_index < kBodyCount;
             ++significator_index) {
            if (promissor_index == significator_index) {
                continue;
            }
            const Radical& promissor =
                radicals[promissor_index];
            const Radical& significator =
                radicals[significator_index];
            double adjusted_significator_ra =
                significator.right_ascension_deg;
            if (promissor.upper != significator.upper) {
                adjusted_significator_ra =
                    normalize_degrees(
                        adjusted_significator_ra + 180.0);
            }
            const double direct_ra_difference =
                smallest_ra_difference(
                    promissor.right_ascension_deg,
                    adjusted_significator_ra);
            const double direct_denominator =
                promissor.primary_semi_arc_deg +
                significator.primary_semi_arc_deg;
            const double converse_ra_difference =
                normalize_degrees(
                    significator.right_ascension_deg -
                    promissor.right_ascension_deg);
            const double converse_denominator =
                promissor.converse_semi_arc_deg +
                significator.primary_semi_arc_deg;
            if (!(direct_denominator > 1e-9) ||
                !(converse_denominator > 1e-9) ||
                !std::isfinite(direct_denominator) ||
                !std::isfinite(converse_denominator)) {
                return std::unexpected(
                    std::string(kFeature) +
                    " has a degenerate semi-arc sum");
            }
            const double direct_secondary =
                direct_ra_difference *
                promissor.primary_semi_arc_deg /
                direct_denominator;
            const double converse_secondary =
                converse_ra_difference *
                promissor.converse_semi_arc_deg /
                converse_denominator;
            double direct_arc = smooth_arc(
                std::abs(promissor.meridian_distance_deg -
                         direct_secondary));
            double converse_arc = smooth_arc(
                std::abs(
                    promissor.converse_meridian_distance_deg -
                    converse_secondary));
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
                PrimaryDirectionRaptParallel{
                    kBodyOrder[promissor_index],
                    kBodyOrder[significator_index],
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

std::expected<PrimaryDirectionMundaneParallelSet, std::string>
primary_directions_mundane_parallels(
    const Chart& chart,
    const PrimaryDirectionOptions& options) {
    constexpr std::string_view kFeature =
        "primary directions mundane parallels";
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
            std::string(kFeature) +
            " requires a finite natal TDB");
    }
    if (!std::isfinite(chart.orientation.gast_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a finite Greenwich apparent sidereal time");
    }
    if (!valid_obliquity(
            chart.orientation.true_obliquity_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires true obliquity finite in (0, 90) degrees");
    }
    if (!valid_latitude(
            chart.request.location.latitude_deg) ||
        !std::isfinite(
            chart.request.location.longitude_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a valid geographic location");
    }

    const double ramc = qizheng::local_apparent_sidereal_time_deg(
        chart.orientation.gast_deg, chart.request.location);
    const double latitude_radians =
        chart.request.location.latitude_deg * kPi / 180.0;
    const double tan_latitude = std::tan(latitude_radians);
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;
    struct Radical {
        double diurnal_semi_arc_deg = 0.0;
        double nocturnal_semi_arc_deg = 0.0;
        double hour_angle_deg = 0.0;
        double fraction = 0.0;
    };
    std::array<Radical, kBodyCount> radicals{};
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
        if (position == nullptr) {
            return std::unexpected(
                std::string(kFeature) +
                " requires all ten body positions");
        }
        const double longitude =
            position->ecliptic.longitude_deg;
        const double latitude =
            position->ecliptic.latitude_deg;
        if (!std::isfinite(longitude)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite ecliptic longitude for all ten "
                "bodies");
        }
        if (!in_zodiaco) {
            if (!std::isfinite(latitude)) {
                return std::unexpected(
                    std::string(kFeature) +
                    " requires finite ecliptic longitude and "
                    "latitude for all ten bodies");
            }
            if (latitude < -90.0 || latitude > 90.0) {
                return std::unexpected(
                    std::string(kFeature) +
                    " ecliptic latitude must be in [-90, 90] degrees");
            }
        }
        const AstrocartographyEquatorial equatorial =
            equatorial_from_ecliptic(
                longitude, in_zodiaco ? 0.0 : latitude,
                obliquity);
        if (std::abs(equatorial.declination_deg) >=
            90.0 - 1e-12) {
            return std::unexpected(
                std::string(kFeature) +
                " cannot compute an ascensional difference for " +
                std::string(qizheng::body_name(body)) +
                " at the natal latitude");
        }
        const double declination_radians =
            equatorial.declination_deg * kPi / 180.0;
        const double argument =
            tan_latitude * std::tan(declination_radians);
        if (!std::isfinite(argument) ||
            argument < -1.0 - 1e-12 ||
            argument > 1.0 + 1e-12) {
            return std::unexpected(
                std::string(kFeature) +
                " cannot compute an ascensional difference for " +
                std::string(qizheng::body_name(body)) +
                " at the natal latitude");
        }
        const double ascensional_difference =
            std::asin(std::clamp(argument, -1.0, 1.0)) *
            180.0 / kPi;
        const double diurnal_semi_arc =
            90.0 + ascensional_difference;
        const double nocturnal_semi_arc =
            90.0 - ascensional_difference;
        const double hour_angle = signed_degrees(
            ramc - equatorial.right_ascension_deg);
        const bool upper =
            std::abs(hour_angle) < diurnal_semi_arc;
        const double meridian_distance =
            upper ? std::abs(hour_angle)
                  : 180.0 - std::abs(hour_angle);
        const double semi_arc =
            upper ? diurnal_semi_arc : nocturnal_semi_arc;
        if (!(diurnal_semi_arc > 1e-9) ||
            !(nocturnal_semi_arc > 1e-9) ||
            !std::isfinite(diurnal_semi_arc) ||
            !std::isfinite(nocturnal_semi_arc) ||
            !std::isfinite(meridian_distance) ||
            meridian_distance < -1e-9 ||
            meridian_distance > semi_arc + 1e-9) {
            return std::unexpected(
                std::string(kFeature) +
                " cannot compute a proportional semi-arc for " +
                std::string(qizheng::body_name(body)) +
                " at the natal latitude");
        }
        const double clamped_distance =
            std::clamp(meridian_distance, 0.0, semi_arc);
        double fraction = std::clamp(
            clamped_distance / semi_arc, 0.0, 1.0);
        if (hour_angle < 0.0) {
            fraction = -fraction;
        }
        radicals[index] = Radical{
            diurnal_semi_arc,
            nocturnal_semi_arc,
            hour_angle,
            fraction,
        };
    }

    const auto smooth_arc = [](double arc) {
        if (arc < kPrimaryDirectionArcEpsilon ||
            arc > 360.0 - kPrimaryDirectionArcEpsilon) {
            return 0.0;
        }
        return arc;
    };

    PrimaryDirectionMundaneParallelSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(
        kBodyCount * (kBodyCount - 1));
    for (std::size_t promissor_index = 0;
         promissor_index < kBodyCount;
         ++promissor_index) {
        const Radical& promissor =
            radicals[promissor_index];
        for (std::size_t significator_index = 0;
             significator_index < kBodyCount;
             ++significator_index) {
            if (promissor_index == significator_index) {
                continue;
            }
            const Radical& significator =
                radicals[significator_index];
            const double target_fraction =
                -significator.fraction;
            const double upper_hour_angle =
                target_fraction *
                promissor.diurnal_semi_arc_deg;
            const double lower_hour_angle =
                signed_degrees(
                    180.0 -
                    target_fraction *
                        promissor
                            .nocturnal_semi_arc_deg);
            const double direct_to_upper =
                normalize_degrees(
                    upper_hour_angle -
                    promissor.hour_angle_deg);
            const double direct_to_lower =
                normalize_degrees(
                    lower_hour_angle -
                    promissor.hour_angle_deg);
            const double converse_from_upper =
                normalize_degrees(
                    promissor.hour_angle_deg -
                    upper_hour_angle);
            const double converse_from_lower =
                normalize_degrees(
                    promissor.hour_angle_deg -
                    lower_hour_angle);
            double direct_arc = smooth_arc(
                std::min(direct_to_upper, direct_to_lower));
            double converse_arc = smooth_arc(
                std::min(converse_from_upper,
                         converse_from_lower));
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
                PrimaryDirectionMundaneParallel{
                    kBodyOrder[promissor_index],
                    kBodyOrder[significator_index],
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

std::expected<PrimaryDirectionMundaneContraParallelSet, std::string>
primary_directions_mundane_contra_parallels(
    const Chart& chart,
    const PrimaryDirectionOptions& options) {
    constexpr std::string_view kFeature =
        "primary directions mundane contra parallels";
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
            std::string(kFeature) +
            " requires a finite natal TDB");
    }
    if (!std::isfinite(chart.orientation.gast_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a finite Greenwich apparent sidereal time");
    }
    if (!valid_obliquity(
            chart.orientation.true_obliquity_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires true obliquity finite in (0, 90) degrees");
    }
    if (!valid_latitude(
            chart.request.location.latitude_deg) ||
        !std::isfinite(
            chart.request.location.longitude_deg)) {
        return std::unexpected(
            std::string(kFeature) +
            " requires a valid geographic location");
    }

    const double ramc = qizheng::local_apparent_sidereal_time_deg(
        chart.orientation.gast_deg, chart.request.location);
    const double latitude_radians =
        chart.request.location.latitude_deg * kPi / 180.0;
    const double tan_latitude = std::tan(latitude_radians);
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;
    struct Radical {
        double diurnal_semi_arc_deg = 0.0;
        double nocturnal_semi_arc_deg = 0.0;
        double hour_angle_deg = 0.0;
        double fraction = 0.0;
    };
    std::array<Radical, kBodyCount> radicals{};
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
        if (position == nullptr) {
            return std::unexpected(
                std::string(kFeature) +
                " requires all ten body positions");
        }
        const double longitude =
            position->ecliptic.longitude_deg;
        const double latitude =
            position->ecliptic.latitude_deg;
        if (!std::isfinite(longitude)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite ecliptic longitude for all ten "
                "bodies");
        }
        if (!in_zodiaco) {
            if (!std::isfinite(latitude)) {
                return std::unexpected(
                    std::string(kFeature) +
                    " requires finite ecliptic longitude and "
                    "latitude for all ten bodies");
            }
            if (latitude < -90.0 || latitude > 90.0) {
                return std::unexpected(
                    std::string(kFeature) +
                    " ecliptic latitude must be in [-90, 90] degrees");
            }
        }
        const AstrocartographyEquatorial equatorial =
            equatorial_from_ecliptic(
                longitude, in_zodiaco ? 0.0 : latitude,
                obliquity);
        if (std::abs(equatorial.declination_deg) >=
            90.0 - 1e-12) {
            return std::unexpected(
                std::string(kFeature) +
                " cannot compute an ascensional difference for " +
                std::string(qizheng::body_name(body)) +
                " at the natal latitude");
        }
        const double declination_radians =
            equatorial.declination_deg * kPi / 180.0;
        const double argument =
            tan_latitude * std::tan(declination_radians);
        if (!std::isfinite(argument) ||
            argument < -1.0 - 1e-12 ||
            argument > 1.0 + 1e-12) {
            return std::unexpected(
                std::string(kFeature) +
                " cannot compute an ascensional difference for " +
                std::string(qizheng::body_name(body)) +
                " at the natal latitude");
        }
        const double ascensional_difference =
            std::asin(std::clamp(argument, -1.0, 1.0)) *
            180.0 / kPi;
        const double diurnal_semi_arc =
            90.0 + ascensional_difference;
        const double nocturnal_semi_arc =
            90.0 - ascensional_difference;
        const double hour_angle = signed_degrees(
            ramc - equatorial.right_ascension_deg);
        const bool upper =
            std::abs(hour_angle) < diurnal_semi_arc;
        const double meridian_distance =
            upper ? std::abs(hour_angle)
                  : 180.0 - std::abs(hour_angle);
        const double semi_arc =
            upper ? diurnal_semi_arc : nocturnal_semi_arc;
        if (!(diurnal_semi_arc > 1e-9) ||
            !(nocturnal_semi_arc > 1e-9) ||
            !std::isfinite(diurnal_semi_arc) ||
            !std::isfinite(nocturnal_semi_arc) ||
            !std::isfinite(meridian_distance) ||
            meridian_distance < -1e-9 ||
            meridian_distance > semi_arc + 1e-9) {
            return std::unexpected(
                std::string(kFeature) +
                " cannot compute a proportional semi-arc for " +
                std::string(qizheng::body_name(body)) +
                " at the natal latitude");
        }
        const double clamped_distance =
            std::clamp(meridian_distance, 0.0, semi_arc);
        double fraction = std::clamp(
            clamped_distance / semi_arc, 0.0, 1.0);
        if (hour_angle < 0.0) {
            fraction = -fraction;
        }
        radicals[index] = Radical{
            diurnal_semi_arc,
            nocturnal_semi_arc,
            hour_angle,
            fraction,
        };
    }

    const auto smooth_arc = [](double arc) {
        if (arc < kPrimaryDirectionArcEpsilon ||
            arc > 360.0 - kPrimaryDirectionArcEpsilon) {
            return 0.0;
        }
        return arc;
    };

    PrimaryDirectionMundaneContraParallelSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(
        kBodyCount * (kBodyCount - 1));
    for (std::size_t promissor_index = 0;
         promissor_index < kBodyCount;
         ++promissor_index) {
        const Radical& promissor =
            radicals[promissor_index];
        for (std::size_t significator_index = 0;
             significator_index < kBodyCount;
             ++significator_index) {
            if (promissor_index == significator_index) {
                continue;
            }
            const Radical& significator =
                radicals[significator_index];
            const double target_fraction =
                significator.fraction;
            const bool significator_upper =
                std::abs(significator.hour_angle_deg) <
                significator.diurnal_semi_arc_deg;
            const double target_hour_angle =
                significator_upper
                    ? signed_degrees(
                          180.0 -
                          target_fraction *
                              promissor
                                  .nocturnal_semi_arc_deg)
                    : target_fraction *
                          promissor.diurnal_semi_arc_deg;
            double direct_arc = smooth_arc(
                normalize_degrees(
                    target_hour_angle -
                    promissor.hour_angle_deg));
            double converse_arc = smooth_arc(
                normalize_degrees(
                    promissor.hour_angle_deg -
                    target_hour_angle));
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
                PrimaryDirectionMundaneContraParallel{
                    kBodyOrder[promissor_index],
                    kBodyOrder[significator_index],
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

std::expected<PrimaryDirectionLotSet, std::string>
primary_directions_to_hermetic_lots(
    const Chart& chart,
    const PrimaryDirectionOptions& options) {
    constexpr std::string_view kFeature =
        "primary directions to hermetic lots";
    const auto angles = primary_directions(chart, options);
    if (!angles) {
        return std::unexpected(
            std::string(kFeature) + ": " + angles.error());
    }
    const double ramc = angles->ramc_deg;
    const auto lots = hermetic_lots(chart);
    if (!lots) {
        return std::unexpected(
            std::string(kFeature) + ": " + lots.error());
    }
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
        const AstrocartographyEquatorial equatorial =
            equatorial_from_ecliptic(
                longitude_deg, latitude_deg, obliquity);
        if (std::abs(equatorial.declination_deg) >=
            90.0 - 1e-12) {
            return std::unexpected(
                "cannot compute an ascensional difference at "
                "a celestial pole");
        }
        const double declination_radians =
            equatorial.declination_deg * kPi / 180.0;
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
        const double hour_angle = signed_degrees(
            ramc - equatorial.right_ascension_deg);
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
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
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

    std::array<SemiArc, 7> lot_arcs{};
    for (std::size_t index = 0;
         index < lots->positions.size(); ++index) {
        const LotPosition& lot = lots->positions[index];
        if (!std::isfinite(lot.longitude_deg)) {
            return std::unexpected(
                std::string(kFeature) + " for lot " +
                std::string(qizheng::western::lot_name(
                    lot.kind)) +
                ": non-finite longitude");
        }
        const auto derived =
            semi_arc_for(lot.longitude_deg, 0.0);
        if (!derived) {
            return std::unexpected(
                std::string(kFeature) + " for lot " +
                std::string(qizheng::western::lot_name(
                    lot.kind)) +
                ": " + derived.error());
        }
        lot_arcs[index] = *derived;
    }

    PrimaryDirectionLotSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(kBodyCount * 7);
    for (std::size_t body_index = 0;
         body_index < kBodyCount; ++body_index) {
        const SemiArc& body_arc = body_arcs[body_index];
        const Body body = kBodyOrder[body_index];
        for (std::size_t lot_index = 0;
             lot_index < lot_arcs.size(); ++lot_index) {
            const SemiArc& lot_arc = lot_arcs[lot_index];
            double direct_arc = std::abs(
                lot_arc.meridian_distance -
                lot_arc.semi_arc *
                    (body_arc.meridian_distance /
                     body_arc.semi_arc));
            double converse_arc = std::abs(
                body_arc.meridian_distance -
                body_arc.semi_arc *
                    (lot_arc.meridian_distance /
                     lot_arc.semi_arc));
            if (direct_arc < kPrimaryDirectionArcEpsilon ||
                direct_arc >
                    360.0 - kPrimaryDirectionArcEpsilon) {
                direct_arc = 0.0;
            }
            if (converse_arc <
                    kPrimaryDirectionArcEpsilon ||
                converse_arc >
                    360.0 - kPrimaryDirectionArcEpsilon) {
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
                PrimaryDirectionLot{
                    body,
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

std::expected<PrimaryDirectionRegiomontanusLotSet, std::string>
primary_directions_to_hermetic_lots_regiomontanus(
    const Chart& chart,
    const PrimaryDirectionOptions& options) {
    constexpr std::string_view kFeature =
        "Regiomontanus primary directions to hermetic lots";
    const auto message = [&](const std::string& detail) {
        return std::string(kFeature) + " " + detail;
    };
    const auto angles = primary_directions(chart, options);
    if (!angles) {
        return std::unexpected(message(angles.error()));
    }
    const auto lots = hermetic_lots(chart);
    if (!lots) {
        return std::unexpected(message(lots.error()));
    }
    const double ramc = angles->ramc_deg;
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    const double geographic_latitude =
        chart.request.location.latitude_deg;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;

    std::array<RegiomontanusPoint, kBodyCount> bodies{};
    std::array<double, kBodyCount> body_self_w{};
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
        if (position == nullptr) {
            return std::unexpected(message(
                "requires all ten body positions"));
        }
        const double longitude =
            position->ecliptic.longitude_deg;
        const double latitude =
            position->ecliptic.latitude_deg;
        if (!std::isfinite(longitude) ||
            (!in_zodiaco && !std::isfinite(latitude))) {
            return std::unexpected(message(
                "requires finite ecliptic coordinates for all ten "
                "bodies"));
        }
        const auto point = regiomontanus_point_deg(
            longitude, in_zodiaco ? 0.0 : latitude,
            obliquity, geographic_latitude, ramc);
        if (!point) {
            return std::unexpected(message(
                "cannot define a Regiomontanus position circle for " +
                std::string(qizheng::body_name(body))));
        }
        bodies[index] = *point;
        const auto self_w = regiomontanus_w_deg(
            point->right_ascension_deg,
            point->declination_deg, point->pole_deg);
        if (!self_w) {
            return std::unexpected(message(
                "cannot compute an oblique ascension for " +
                std::string(qizheng::body_name(body)) +
                " under the Regiomontanus pole of " +
                std::string(qizheng::body_name(body))));
        }
        body_self_w[index] = *self_w;
    }

    std::array<RegiomontanusPoint, 7> lot_points{};
    std::array<double, 7> lot_self_w{};
    for (std::size_t index = 0; index < 7; ++index) {
        const LotPosition& lot = lots->positions[index];
        if (!std::isfinite(lot.longitude_deg)) {
            return std::unexpected(message(
                "requires finite ecliptic longitude for lot " +
                std::string(lot_name(lot.kind))));
        }
        const auto point = regiomontanus_point_deg(
            lot.longitude_deg, 0.0, obliquity,
            geographic_latitude, ramc);
        if (!point) {
            return std::unexpected(message(
                "cannot define a Regiomontanus position circle for "
                "lot " +
                std::string(lot_name(lot.kind))));
        }
        lot_points[index] = *point;
        const auto self_w = regiomontanus_w_deg(
            point->right_ascension_deg,
            point->declination_deg, point->pole_deg);
        if (!self_w) {
            return std::unexpected(message(
                "cannot compute an oblique ascension for lot " +
                std::string(lot_name(lot.kind)) +
                " under the Regiomontanus pole of lot " +
                std::string(lot_name(lot.kind))));
        }
        lot_self_w[index] = *self_w;
    }

    PrimaryDirectionRegiomontanusLotSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(kBodyCount * 7);
    for (std::size_t body_index = 0;
         body_index < kBodyCount; ++body_index) {
        const Body body = kBodyOrder[body_index];
        for (std::size_t lot_index = 0;
             lot_index < 7; ++lot_index) {
            const auto w_lot_under_body =
                regiomontanus_w_deg(
                    lot_points[lot_index]
                        .right_ascension_deg,
                    lot_points[lot_index].declination_deg,
                    bodies[body_index].pole_deg);
            if (!w_lot_under_body) {
                return std::unexpected(message(
                    "cannot compute an oblique ascension for lot " +
                    std::string(lot_name(
                        lots->positions[lot_index].kind)) +
                    " under the Regiomontanus pole of " +
                    std::string(qizheng::body_name(body))));
            }
            const auto w_body_under_lot =
                regiomontanus_w_deg(
                    bodies[body_index].right_ascension_deg,
                    bodies[body_index].declination_deg,
                    lot_points[lot_index].pole_deg);
            if (!w_body_under_lot) {
                return std::unexpected(message(
                    "cannot compute an oblique ascension for " +
                    std::string(qizheng::body_name(body)) +
                    " under the Regiomontanus pole of lot " +
                    std::string(lot_name(
                        lots->positions[lot_index].kind))));
            }
            double direct_arc = normalize_degrees(
                *w_lot_under_body -
                body_self_w[body_index]);
            if (direct_arc < kPrimaryDirectionArcEpsilon ||
                direct_arc >
                    360.0 - kPrimaryDirectionArcEpsilon) {
                direct_arc = 0.0;
            }
            double converse_arc = normalize_degrees(
                *w_body_under_lot -
                lot_self_w[lot_index]);
            if (converse_arc < kPrimaryDirectionArcEpsilon ||
                converse_arc >
                    360.0 - kPrimaryDirectionArcEpsilon) {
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
                PrimaryDirectionRegiomontanusLot{
                    body,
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

std::expected<PrimaryDirectionAuxiliaryPointSet, std::string>
primary_directions_to_auxiliary_points(
    const Chart& chart,
    const PrimaryDirectionOptions& options) {
    constexpr std::string_view kFeature =
        "primary directions to auxiliary points";
    const auto angles = primary_directions(chart, options);
    if (!angles) {
        return std::unexpected(
            std::string(kFeature) + ": " + angles.error());
    }
    const double ramc = angles->ramc_deg;
    const auto points = auxiliary_points(chart);
    if (!points) {
        return std::unexpected(
            std::string(kFeature) + ": " + points.error());
    }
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
        const AstrocartographyEquatorial equatorial =
            equatorial_from_ecliptic(
                longitude_deg, latitude_deg, obliquity);
        if (std::abs(equatorial.declination_deg) >=
            90.0 - 1e-12) {
            return std::unexpected(
                "cannot compute an ascensional difference at "
                "a celestial pole");
        }
        const double declination_radians =
            equatorial.declination_deg * kPi / 180.0;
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
        const double hour_angle = signed_degrees(
            ramc - equatorial.right_ascension_deg);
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
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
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
        const auto derived =
            semi_arc_for(point.longitude_deg, 0.0);
        if (!derived) {
            return std::unexpected(
                std::string(kFeature) +
                " cannot compute a proportional semi-arc for an "
                "auxiliary point");
        }
        point_arcs[index] = *derived;
    }

    PrimaryDirectionAuxiliaryPointSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(kBodyCount * 4);
    for (std::size_t body_index = 0;
         body_index < kBodyCount; ++body_index) {
        const SemiArc& body_arc = body_arcs[body_index];
        const Body body = kBodyOrder[body_index];
        for (std::size_t point_index = 0;
             point_index < point_arcs.size();
             ++point_index) {
            const SemiArc& point_arc =
                point_arcs[point_index];
            double direct_arc = std::abs(
                point_arc.meridian_distance -
                point_arc.semi_arc *
                    (body_arc.meridian_distance /
                     body_arc.semi_arc));
            double converse_arc = std::abs(
                body_arc.meridian_distance -
                body_arc.semi_arc *
                    (point_arc.meridian_distance /
                     point_arc.semi_arc));
            if (direct_arc < kPrimaryDirectionArcEpsilon ||
                direct_arc >
                    360.0 - kPrimaryDirectionArcEpsilon) {
                direct_arc = 0.0;
            }
            if (converse_arc <
                    kPrimaryDirectionArcEpsilon ||
                converse_arc >
                    360.0 - kPrimaryDirectionArcEpsilon) {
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
                PrimaryDirectionAuxiliaryPoint{
                    body,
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

std::expected<
    PrimaryDirectionRegiomontanusAuxiliaryPointSet, std::string>
primary_directions_to_auxiliary_points_regiomontanus(
    const Chart& chart,
    const PrimaryDirectionOptions& options) {
    constexpr std::string_view kFeature =
        "Regiomontanus primary directions to auxiliary points";
    const auto message = [&](const std::string& detail) {
        return std::string(kFeature) + " " + detail;
    };
    const auto angles = primary_directions(chart, options);
    if (!angles) {
        return std::unexpected(message(angles.error()));
    }
    const auto points = auxiliary_points(chart);
    if (!points) {
        return std::unexpected(message(points.error()));
    }
    const double ramc = angles->ramc_deg;
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    const double geographic_latitude =
        chart.request.location.latitude_deg;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;

    std::array<RegiomontanusPoint, kBodyCount> bodies{};
    std::array<double, kBodyCount> body_self_w{};
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
        if (position == nullptr) {
            return std::unexpected(message(
                "requires all ten body positions"));
        }
        const double longitude =
            position->ecliptic.longitude_deg;
        const double latitude =
            position->ecliptic.latitude_deg;
        if (!std::isfinite(longitude) ||
            (!in_zodiaco && !std::isfinite(latitude))) {
            return std::unexpected(message(
                "requires finite ecliptic coordinates for all ten "
                "bodies"));
        }
        const auto point = regiomontanus_point_deg(
            longitude, in_zodiaco ? 0.0 : latitude,
            obliquity, geographic_latitude, ramc);
        if (!point) {
            return std::unexpected(message(
                "cannot define a Regiomontanus position circle for " +
                std::string(qizheng::body_name(body))));
        }
        bodies[index] = *point;
        const auto self_w = regiomontanus_w_deg(
            point->right_ascension_deg,
            point->declination_deg, point->pole_deg);
        if (!self_w) {
            return std::unexpected(message(
                "cannot compute an oblique ascension for " +
                std::string(qizheng::body_name(body)) +
                " under the Regiomontanus pole of " +
                std::string(qizheng::body_name(body))));
        }
        body_self_w[index] = *self_w;
    }

    std::array<RegiomontanusPoint, 4> point_points{};
    std::array<double, 4> point_self_w{};
    for (std::size_t index = 0; index < 4; ++index) {
        const AuxiliaryPointPosition& point =
            points->positions[index];
        if (!std::isfinite(point.longitude_deg)) {
            return std::unexpected(message(
                "requires finite ecliptic longitude for point " +
                std::string(auxiliary_point_name(
                    point.kind))));
        }
        const auto derived = regiomontanus_point_deg(
            point.longitude_deg, 0.0, obliquity,
            geographic_latitude, ramc);
        if (!derived) {
            return std::unexpected(message(
                "cannot define a Regiomontanus position circle for "
                "point " +
                std::string(auxiliary_point_name(
                    point.kind))));
        }
        point_points[index] = *derived;
        const auto self_w = regiomontanus_w_deg(
            derived->right_ascension_deg,
            derived->declination_deg, derived->pole_deg);
        if (!self_w) {
            return std::unexpected(message(
                "cannot compute an oblique ascension for point " +
                std::string(auxiliary_point_name(
                    point.kind)) +
                " under the Regiomontanus pole of point " +
                std::string(auxiliary_point_name(
                    point.kind))));
        }
        point_self_w[index] = *self_w;
    }

    PrimaryDirectionRegiomontanusAuxiliaryPointSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(kBodyCount * 4);
    for (std::size_t body_index = 0;
         body_index < kBodyCount; ++body_index) {
        const Body body = kBodyOrder[body_index];
        for (std::size_t point_index = 0;
             point_index < 4; ++point_index) {
            const auto w_point_under_body =
                regiomontanus_w_deg(
                    point_points[point_index]
                        .right_ascension_deg,
                    point_points[point_index]
                        .declination_deg,
                    bodies[body_index].pole_deg);
            if (!w_point_under_body) {
                return std::unexpected(message(
                    "cannot compute an oblique ascension for point " +
                    std::string(auxiliary_point_name(
                        points->positions[point_index].kind)) +
                    " under the Regiomontanus pole of " +
                    std::string(qizheng::body_name(body))));
            }
            const auto w_body_under_point =
                regiomontanus_w_deg(
                    bodies[body_index].right_ascension_deg,
                    bodies[body_index].declination_deg,
                    point_points[point_index].pole_deg);
            if (!w_body_under_point) {
                return std::unexpected(message(
                    "cannot compute an oblique ascension for " +
                    std::string(qizheng::body_name(body)) +
                    " under the Regiomontanus pole of point " +
                    std::string(auxiliary_point_name(
                        points->positions[point_index].kind))));
            }
            double direct_arc = normalize_degrees(
                *w_point_under_body -
                body_self_w[body_index]);
            if (direct_arc < kPrimaryDirectionArcEpsilon ||
                direct_arc >
                    360.0 - kPrimaryDirectionArcEpsilon) {
                direct_arc = 0.0;
            }
            double converse_arc = normalize_degrees(
                *w_body_under_point -
                point_self_w[point_index]);
            if (converse_arc < kPrimaryDirectionArcEpsilon ||
                converse_arc >
                    360.0 - kPrimaryDirectionArcEpsilon) {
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
                PrimaryDirectionRegiomontanusAuxiliaryPoint{
                    body,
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

std::expected<PrimaryDirectionAntiscionPointSet, std::string>
primary_directions_to_antiscia(
    const Chart& chart,
    const PrimaryDirectionOptions& options) {
    constexpr std::string_view kFeature =
        "primary directions to antiscia";
    const auto angles = primary_directions(chart, options);
    if (!angles) {
        return std::unexpected(
            std::string(kFeature) + ": " + angles.error());
    }
    const double ramc = angles->ramc_deg;
    const auto points = antiscion_positions(chart);
    if (!points) {
        return std::unexpected(
            std::string(kFeature) + ": " + points.error());
    }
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
        const AstrocartographyEquatorial equatorial =
            equatorial_from_ecliptic(
                longitude_deg, latitude_deg, obliquity);
        if (std::abs(equatorial.declination_deg) >=
            90.0 - 1e-12) {
            return std::unexpected(
                "cannot compute an ascensional difference at "
                "a celestial pole");
        }
        const double declination_radians =
            equatorial.declination_deg * kPi / 180.0;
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
        const double hour_angle = signed_degrees(
            ramc - equatorial.right_ascension_deg);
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
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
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

    std::array<SemiArc, kBodyCount * 2> point_arcs{};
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
                return std::unexpected(
                    std::string(kFeature) +
                    " requires finite antiscion longitudes");
            }
            const auto derived =
                semi_arc_for(longitude, 0.0);
            if (!derived) {
                return std::unexpected(
                    std::string(kFeature) +
                    " cannot compute a proportional semi-arc for "
                    "an antiscion of " +
                    std::string(
                        qizheng::body_name(kBodyOrder[source_index])) +
                    ": " + derived.error());
            }
            point_arcs[source_index * 2 + kind_index] = *derived;
        }
    }

    PrimaryDirectionAntiscionPointSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(kBodyCount * kBodyCount * 2);
    for (std::size_t body_index = 0;
         body_index < kBodyCount; ++body_index) {
        const SemiArc& body_arc = body_arcs[body_index];
        const Body body = kBodyOrder[body_index];
        for (std::size_t source_index = 0;
             source_index < kBodyCount; ++source_index) {
            for (std::size_t kind_index = 0;
                 kind_index < 2; ++kind_index) {
                const SemiArc& point_arc =
                    point_arcs[source_index * 2 +
                               kind_index];
                double direct_arc = std::abs(
                    point_arc.meridian_distance -
                    point_arc.semi_arc *
                        (body_arc.meridian_distance /
                         body_arc.semi_arc));
                double converse_arc = std::abs(
                    body_arc.meridian_distance -
                    body_arc.semi_arc *
                        (point_arc.meridian_distance /
                         point_arc.semi_arc));
                if (direct_arc <
                        kPrimaryDirectionArcEpsilon ||
                    direct_arc >
                        360.0 -
                            kPrimaryDirectionArcEpsilon) {
                    direct_arc = 0.0;
                }
                if (converse_arc <
                        kPrimaryDirectionArcEpsilon ||
                    converse_arc >
                        360.0 -
                            kPrimaryDirectionArcEpsilon) {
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
                    PrimaryDirectionAntiscionPoint{
                        body,
                        kBodyOrder[source_index],
                        kind_index == 0
                            ? AntiscionKind::Antiscion
                            : AntiscionKind::ContraAntiscion,
                        direct_arc,
                        converse_arc,
                        direct_years,
                        converse_years,
                        direct_jd,
                        converse_jd,
                    });
            }
        }
    }
    return result;
}

std::expected<
    PrimaryDirectionRegiomontanusAntiscionPointSet, std::string>
primary_directions_to_antiscia_regiomontanus(
    const Chart& chart,
    const PrimaryDirectionOptions& options) {
    constexpr std::string_view kFeature =
        "Regiomontanus primary directions to antiscia";
    const auto message = [&](const std::string& detail) {
        return std::string(kFeature) + " " + detail;
    };
    const auto angles = primary_directions(chart, options);
    if (!angles) {
        return std::unexpected(message(angles.error()));
    }
    const auto points = antiscion_positions(chart);
    if (!points) {
        return std::unexpected(message(points.error()));
    }
    const double ramc = angles->ramc_deg;
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    const double geographic_latitude =
        chart.request.location.latitude_deg;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;

    std::array<RegiomontanusPoint, kBodyCount> bodies{};
    std::array<double, kBodyCount> body_self_w{};
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
        if (position == nullptr) {
            return std::unexpected(message(
                "requires all ten body positions"));
        }
        const double longitude =
            position->ecliptic.longitude_deg;
        const double latitude =
            position->ecliptic.latitude_deg;
        if (!std::isfinite(longitude) ||
            (!in_zodiaco && !std::isfinite(latitude))) {
            return std::unexpected(message(
                "requires finite ecliptic coordinates for all ten "
                "bodies"));
        }
        const auto point = regiomontanus_point_deg(
            longitude, in_zodiaco ? 0.0 : latitude,
            obliquity, geographic_latitude, ramc);
        if (!point) {
            return std::unexpected(message(
                "cannot define a Regiomontanus position circle for " +
                std::string(qizheng::body_name(body))));
        }
        bodies[index] = *point;
        const auto self_w = regiomontanus_w_deg(
            point->right_ascension_deg,
            point->declination_deg, point->pole_deg);
        if (!self_w) {
            return std::unexpected(message(
                "cannot compute an oblique ascension for " +
                std::string(qizheng::body_name(body)) +
                " under the Regiomontanus pole of " +
                std::string(qizheng::body_name(body))));
        }
        body_self_w[index] = *self_w;
    }

    std::array<RegiomontanusPoint, kBodyCount * 2>
        point_points{};
    std::array<double, kBodyCount * 2> point_self_w{};
    for (std::size_t source_index = 0;
         source_index < kBodyCount; ++source_index) {
        const AntiscionPosition& source =
            points->positions[source_index];
        for (std::size_t kind_index = 0;
             kind_index < 2; ++kind_index) {
            const double longitude =
                kind_index == 0
                    ? source.antiscion_longitude_deg
                    : source.contra_antiscion_longitude_deg;
            if (!std::isfinite(longitude)) {
                return std::unexpected(message(
                    "requires finite antiscion longitudes"));
            }
            const std::size_t point_index =
                source_index * 2 + kind_index;
            const auto point = regiomontanus_point_deg(
                longitude, 0.0, obliquity,
                geographic_latitude, ramc);
            if (!point) {
                return std::unexpected(message(
                    "cannot define a Regiomontanus position circle "
                    "for an antiscion of " +
                    std::string(qizheng::body_name(
                        kBodyOrder[source_index]))));
            }
            point_points[point_index] = *point;
            const auto self_w = regiomontanus_w_deg(
                point->right_ascension_deg,
                point->declination_deg, point->pole_deg);
            if (!self_w) {
                return std::unexpected(message(
                    "cannot compute an oblique ascension for an "
                    "antiscion of " +
                    std::string(qizheng::body_name(
                        kBodyOrder[source_index])) +
                    " under its Regiomontanus pole"));
            }
            point_self_w[point_index] = *self_w;
        }
    }

    PrimaryDirectionRegiomontanusAntiscionPointSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(kBodyCount * kBodyCount * 2);
    for (std::size_t body_index = 0;
         body_index < kBodyCount; ++body_index) {
        const Body body = kBodyOrder[body_index];
        for (std::size_t source_index = 0;
             source_index < kBodyCount; ++source_index) {
            for (std::size_t kind_index = 0;
                 kind_index < 2; ++kind_index) {
                const std::size_t point_index =
                    source_index * 2 + kind_index;
                const auto w_point_under_body =
                    regiomontanus_w_deg(
                        point_points[point_index]
                            .right_ascension_deg,
                        point_points[point_index]
                            .declination_deg,
                        bodies[body_index].pole_deg);
                if (!w_point_under_body) {
                    return std::unexpected(message(
                        "cannot compute an oblique ascension for an "
                        "antiscion of " +
                        std::string(qizheng::body_name(
                            kBodyOrder[source_index])) +
                        " under the Regiomontanus pole of " +
                        std::string(qizheng::body_name(body))));
                }
                const auto w_body_under_point =
                    regiomontanus_w_deg(
                        bodies[body_index]
                            .right_ascension_deg,
                        bodies[body_index].declination_deg,
                        point_points[point_index].pole_deg);
                if (!w_body_under_point) {
                    return std::unexpected(message(
                        "cannot compute an oblique ascension for " +
                        std::string(qizheng::body_name(body)) +
                        " under the Regiomontanus pole of an "
                        "antiscion of " +
                        std::string(qizheng::body_name(
                            kBodyOrder[source_index]))));
                }
                double direct_arc = normalize_degrees(
                    *w_point_under_body -
                    body_self_w[body_index]);
                if (direct_arc < kPrimaryDirectionArcEpsilon ||
                    direct_arc >
                        360.0 - kPrimaryDirectionArcEpsilon) {
                    direct_arc = 0.0;
                }
                double converse_arc = normalize_degrees(
                    *w_body_under_point -
                    point_self_w[point_index]);
                if (converse_arc <
                        kPrimaryDirectionArcEpsilon ||
                    converse_arc >
                        360.0 -
                            kPrimaryDirectionArcEpsilon) {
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
                    PrimaryDirectionRegiomontanusAntiscionPoint{
                        body,
                        kBodyOrder[source_index],
                        kind_index == 0
                            ? AntiscionKind::Antiscion
                            : AntiscionKind::
                                  ContraAntiscion,
                        direct_arc,
                        converse_arc,
                        direct_years,
                        converse_years,
                        direct_jd,
                        converse_jd,
                    });
            }
        }
    }
    return result;
}

std::expected<PrimaryDirectionHouseCuspAntiscionSet, std::string>
primary_directions_to_house_cusp_antiscia(
    const Chart& chart,
    const PrimaryDirectionOptions& options) {
    constexpr std::string_view kFeature =
        "primary directions to house cusp antiscia";
    const auto angles = primary_directions(chart, options);
    if (!angles) {
        return std::unexpected(
            std::string(kFeature) + ": " + angles.error());
    }
    const double ramc = angles->ramc_deg;
    const auto points = house_cusp_antiscia(chart);
    if (!points) {
        return std::unexpected(
            std::string(kFeature) + ": " + points.error());
    }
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
        const AstrocartographyEquatorial equatorial =
            equatorial_from_ecliptic(
                longitude_deg, latitude_deg, obliquity);
        if (std::abs(equatorial.declination_deg) >=
            90.0 - 1e-12) {
            return std::unexpected(
                "cannot compute an ascensional difference at "
                "a celestial pole");
        }
        const double declination_radians =
            equatorial.declination_deg * kPi / 180.0;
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
        const double hour_angle = signed_degrees(
            ramc - equatorial.right_ascension_deg);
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
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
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

    std::array<SemiArc, kHouseCount * 2> point_arcs{};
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
                return std::unexpected(
                    std::string(kFeature) +
                    " requires finite antiscion longitudes");
            }
            const auto derived =
                semi_arc_for(longitude, 0.0);
            if (!derived) {
                return std::unexpected(
                    std::string(kFeature) +
                    " cannot compute a proportional semi-arc for "
                    "an antiscion of house " +
                    std::to_string(house_index + 1) +
                    ": " + derived.error());
            }
            point_arcs[house_index * 2 + kind_index] = *derived;
        }
    }

    PrimaryDirectionHouseCuspAntiscionSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(kBodyCount * kHouseCount * 2);
    for (std::size_t body_index = 0;
         body_index < kBodyCount; ++body_index) {
        const SemiArc& body_arc = body_arcs[body_index];
        const Body body = kBodyOrder[body_index];
        for (std::size_t house_index = 0;
             house_index < kHouseCount; ++house_index) {
            for (std::size_t kind_index = 0;
                 kind_index < 2; ++kind_index) {
                const SemiArc& point_arc =
                    point_arcs[house_index * 2 +
                               kind_index];
                double direct_arc = std::abs(
                    point_arc.meridian_distance -
                    point_arc.semi_arc *
                        (body_arc.meridian_distance /
                         body_arc.semi_arc));
                double converse_arc = std::abs(
                    body_arc.meridian_distance -
                    body_arc.semi_arc *
                        (point_arc.meridian_distance /
                         point_arc.semi_arc));
                if (direct_arc <
                        kPrimaryDirectionArcEpsilon ||
                    direct_arc >
                        360.0 -
                            kPrimaryDirectionArcEpsilon) {
                    direct_arc = 0.0;
                }
                if (converse_arc <
                        kPrimaryDirectionArcEpsilon ||
                    converse_arc >
                        360.0 -
                            kPrimaryDirectionArcEpsilon) {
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
                    PrimaryDirectionHouseCuspAntiscion{
                        body,
                        static_cast<std::uint8_t>(
                            house_index + 1),
                        kind_index == 0
                            ? AntiscionKind::Antiscion
                            : AntiscionKind::ContraAntiscion,
                        direct_arc,
                        converse_arc,
                        direct_years,
                        converse_years,
                        direct_jd,
                        converse_jd,
                    });
            }
        }
    }
    return result;
}

std::expected<
    PrimaryDirectionRegiomontanusHouseCuspAntiscionSet, std::string>
primary_directions_to_house_cusp_antiscia_regiomontanus(
    const Chart& chart,
    const PrimaryDirectionOptions& options) {
    constexpr std::string_view kFeature =
        "Regiomontanus primary directions to house cusp antiscia";
    const auto message = [&](const std::string& detail) {
        return std::string(kFeature) + " " + detail;
    };
    const auto angles = primary_directions(chart, options);
    if (!angles) {
        return std::unexpected(message(angles.error()));
    }
    const auto points = house_cusp_antiscia(chart);
    if (!points) {
        return std::unexpected(message(points.error()));
    }
    const double ramc = angles->ramc_deg;
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    const double geographic_latitude =
        chart.request.location.latitude_deg;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;

    std::array<RegiomontanusPoint, kBodyCount> bodies{};
    std::array<double, kBodyCount> body_self_w{};
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
        if (position == nullptr) {
            return std::unexpected(message(
                "requires all ten body positions"));
        }
        const double longitude =
            position->ecliptic.longitude_deg;
        const double latitude =
            position->ecliptic.latitude_deg;
        if (!std::isfinite(longitude) ||
            (!in_zodiaco && !std::isfinite(latitude))) {
            return std::unexpected(message(
                "requires finite ecliptic coordinates for all ten "
                "bodies"));
        }
        const auto point = regiomontanus_point_deg(
            longitude, in_zodiaco ? 0.0 : latitude,
            obliquity, geographic_latitude, ramc);
        if (!point) {
            return std::unexpected(message(
                "cannot define a Regiomontanus position circle for " +
                std::string(qizheng::body_name(body))));
        }
        bodies[index] = *point;
        const auto self_w = regiomontanus_w_deg(
            point->right_ascension_deg,
            point->declination_deg, point->pole_deg);
        if (!self_w) {
            return std::unexpected(message(
                "cannot compute an oblique ascension for " +
                std::string(qizheng::body_name(body)) +
                " under the Regiomontanus pole of " +
                std::string(qizheng::body_name(body))));
        }
        body_self_w[index] = *self_w;
    }

    std::array<RegiomontanusPoint, kHouseCount * 2>
        point_points{};
    std::array<double, kHouseCount * 2> point_self_w{};
    for (std::size_t house_index = 0;
         house_index < kHouseCount; ++house_index) {
        const HouseCuspAntiscion& source =
            points->positions[house_index];
        for (std::size_t kind_index = 0;
             kind_index < 2; ++kind_index) {
            const double longitude =
                kind_index == 0
                    ? source.antiscion_longitude_deg
                    : source.contra_antiscion_longitude_deg;
            if (!std::isfinite(longitude)) {
                return std::unexpected(message(
                    "requires finite antiscion longitudes"));
            }
            const std::size_t point_index =
                house_index * 2 + kind_index;
            const auto point = regiomontanus_point_deg(
                longitude, 0.0, obliquity,
                geographic_latitude, ramc);
            if (!point) {
                return std::unexpected(message(
                    "cannot define a Regiomontanus position circle "
                    "for an antiscion of house " +
                    std::to_string(house_index + 1)));
            }
            point_points[point_index] = *point;
            const auto self_w = regiomontanus_w_deg(
                point->right_ascension_deg,
                point->declination_deg, point->pole_deg);
            if (!self_w) {
                return std::unexpected(message(
                    "cannot compute an oblique ascension for an "
                    "antiscion of house " +
                    std::to_string(house_index + 1) +
                    " under its Regiomontanus pole"));
            }
            point_self_w[point_index] = *self_w;
        }
    }

    PrimaryDirectionRegiomontanusHouseCuspAntiscionSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(kBodyCount * kHouseCount * 2);
    for (std::size_t body_index = 0;
         body_index < kBodyCount; ++body_index) {
        const Body body = kBodyOrder[body_index];
        for (std::size_t house_index = 0;
             house_index < kHouseCount; ++house_index) {
            for (std::size_t kind_index = 0;
                 kind_index < 2; ++kind_index) {
                const std::size_t point_index =
                    house_index * 2 + kind_index;
                const auto w_point_under_body =
                    regiomontanus_w_deg(
                        point_points[point_index]
                            .right_ascension_deg,
                        point_points[point_index]
                            .declination_deg,
                        bodies[body_index].pole_deg);
                if (!w_point_under_body) {
                    return std::unexpected(message(
                        "cannot compute an oblique ascension for an "
                        "antiscion of house " +
                        std::to_string(house_index + 1) +
                        " under the Regiomontanus pole of " +
                        std::string(qizheng::body_name(body))));
                }
                const auto w_body_under_point =
                    regiomontanus_w_deg(
                        bodies[body_index]
                            .right_ascension_deg,
                        bodies[body_index].declination_deg,
                        point_points[point_index].pole_deg);
                if (!w_body_under_point) {
                    return std::unexpected(message(
                        "cannot compute an oblique ascension for " +
                        std::string(qizheng::body_name(body)) +
                        " under the Regiomontanus pole of an "
                        "antiscion of house " +
                        std::to_string(house_index + 1)));
                }
                double direct_arc = normalize_degrees(
                    *w_point_under_body -
                    body_self_w[body_index]);
                if (direct_arc < kPrimaryDirectionArcEpsilon ||
                    direct_arc >
                        360.0 - kPrimaryDirectionArcEpsilon) {
                    direct_arc = 0.0;
                }
                double converse_arc = normalize_degrees(
                    *w_body_under_point -
                    point_self_w[point_index]);
                if (converse_arc <
                        kPrimaryDirectionArcEpsilon ||
                    converse_arc >
                        360.0 -
                            kPrimaryDirectionArcEpsilon) {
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
                    PrimaryDirectionRegiomontanusHouseCuspAntiscion{
                        body,
                        static_cast<std::uint8_t>(
                            house_index + 1),
                        kind_index == 0
                            ? AntiscionKind::Antiscion
                            : AntiscionKind::
                                  ContraAntiscion,
                        direct_arc,
                        converse_arc,
                        direct_years,
                        converse_years,
                        direct_jd,
                        converse_jd,
                    });
            }
        }
    }
    return result;
}

std::expected<PrimaryDirectionLunarPointSet, std::string>
primary_directions_to_lunar_points(
    const EphemerisProvider& provider,
    const Chart& chart,
    NodeModel node_model,
    const PrimaryDirectionOptions& options) {
    constexpr std::string_view kFeature =
        "primary directions to lunar points";
    const auto angles = primary_directions(chart, options);
    if (!angles) {
        return std::unexpected(
            std::string(kFeature) + ": " + angles.error());
    }
    const double ramc = angles->ramc_deg;
    const auto lunar = lunar_point_positions(
        provider, chart.request.jd_tdb, chart.houses,
        node_model);
    if (!lunar) {
        return std::unexpected(
            std::string(kFeature) + ": " + lunar.error());
    }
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
        const AstrocartographyEquatorial equatorial =
            equatorial_from_ecliptic(
                longitude_deg, latitude_deg, obliquity);
        if (std::abs(equatorial.declination_deg) >=
            90.0 - 1e-12) {
            return std::unexpected(
                "cannot compute an ascensional difference at "
                "a celestial pole");
        }
        const double declination_radians =
            equatorial.declination_deg * kPi / 180.0;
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
        const double hour_angle = signed_degrees(
            ramc - equatorial.right_ascension_deg);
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
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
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

    std::array<SemiArc, 6> point_arcs{};
    for (std::size_t index = 0;
         index < lunar->positions.size(); ++index) {
        const LunarPointPosition& point =
            lunar->positions[index];
        if (!std::isfinite(point.longitude_deg)) {
            return std::unexpected(
                std::string(kFeature) +
                " requires finite lunar point longitudes");
        }
        const auto derived =
            semi_arc_for(point.longitude_deg, 0.0);
        if (!derived) {
            return std::unexpected(
                std::string(kFeature) +
                " cannot compute a proportional semi-arc for a "
                "lunar point");
        }
        point_arcs[index] = *derived;
    }

    PrimaryDirectionLunarPointSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.node_model = node_model;
    result.directions.reserve(kBodyCount * 6);
    for (std::size_t body_index = 0;
         body_index < kBodyCount; ++body_index) {
        const SemiArc& body_arc = body_arcs[body_index];
        const Body body = kBodyOrder[body_index];
        for (std::size_t point_index = 0;
             point_index < point_arcs.size(); ++point_index) {
            const SemiArc& point_arc =
                point_arcs[point_index];
            double direct_arc = std::abs(
                point_arc.meridian_distance -
                point_arc.semi_arc *
                    (body_arc.meridian_distance /
                     body_arc.semi_arc));
            double converse_arc = std::abs(
                body_arc.meridian_distance -
                body_arc.semi_arc *
                    (point_arc.meridian_distance /
                     point_arc.semi_arc));
            if (direct_arc < kPrimaryDirectionArcEpsilon ||
                direct_arc >
                    360.0 - kPrimaryDirectionArcEpsilon) {
                direct_arc = 0.0;
            }
            if (converse_arc <
                    kPrimaryDirectionArcEpsilon ||
                converse_arc >
                    360.0 - kPrimaryDirectionArcEpsilon) {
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
                PrimaryDirectionLunarPoint{
                    body,
                    lunar->positions[point_index].kind,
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
    PrimaryDirectionRegiomontanusLunarPointSet, std::string>
primary_directions_to_lunar_points_regiomontanus(
    const EphemerisProvider& provider,
    const Chart& chart,
    NodeModel node_model,
    const PrimaryDirectionOptions& options) {
    constexpr std::string_view kFeature =
        "Regiomontanus primary directions to lunar points";
    const auto message = [&](const std::string& detail) {
        return std::string(kFeature) + " " + detail;
    };
    const auto angles = primary_directions(chart, options);
    if (!angles) {
        return std::unexpected(message(angles.error()));
    }
    const auto lunar = lunar_point_positions(
        provider, chart.request.jd_tdb, chart.houses,
        node_model);
    if (!lunar) {
        return std::unexpected(message(lunar.error()));
    }
    const double ramc = angles->ramc_deg;
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    const double geographic_latitude =
        chart.request.location.latitude_deg;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;

    std::array<RegiomontanusPoint, kBodyCount> bodies{};
    std::array<double, kBodyCount> body_self_w{};
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
        if (position == nullptr) {
            return std::unexpected(message(
                "requires all ten body positions"));
        }
        const double longitude =
            position->ecliptic.longitude_deg;
        const double latitude =
            position->ecliptic.latitude_deg;
        if (!std::isfinite(longitude) ||
            (!in_zodiaco && !std::isfinite(latitude))) {
            return std::unexpected(message(
                "requires finite ecliptic coordinates for all ten "
                "bodies"));
        }
        const auto point = regiomontanus_point_deg(
            longitude, in_zodiaco ? 0.0 : latitude,
            obliquity, geographic_latitude, ramc);
        if (!point) {
            return std::unexpected(message(
                "cannot define a Regiomontanus position circle for " +
                std::string(qizheng::body_name(body))));
        }
        bodies[index] = *point;
        const auto self_w = regiomontanus_w_deg(
            point->right_ascension_deg,
            point->declination_deg, point->pole_deg);
        if (!self_w) {
            return std::unexpected(message(
                "cannot compute an oblique ascension for " +
                std::string(qizheng::body_name(body)) +
                " under the Regiomontanus pole of " +
                std::string(qizheng::body_name(body))));
        }
        body_self_w[index] = *self_w;
    }

    std::array<RegiomontanusPoint, 6> point_points{};
    std::array<double, 6> point_self_w{};
    for (std::size_t point_index = 0;
         point_index < 6; ++point_index) {
        const LunarPointPosition& point =
            lunar->positions[point_index];
        if (!std::isfinite(point.longitude_deg)) {
            return std::unexpected(message(
                "requires finite lunar point longitudes"));
        }
        const auto derived = regiomontanus_point_deg(
            point.longitude_deg, 0.0, obliquity,
            geographic_latitude, ramc);
        if (!derived) {
            return std::unexpected(message(
                "cannot define a Regiomontanus position circle for " +
                std::string(lunar_point_name(point.kind))));
        }
        point_points[point_index] = *derived;
        const auto self_w = regiomontanus_w_deg(
            derived->right_ascension_deg,
            derived->declination_deg, derived->pole_deg);
        if (!self_w) {
            return std::unexpected(message(
                "cannot compute an oblique ascension for " +
                std::string(lunar_point_name(point.kind)) +
                " under its Regiomontanus pole"));
        }
        point_self_w[point_index] = *self_w;
    }

    PrimaryDirectionRegiomontanusLunarPointSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.node_model = node_model;
    result.directions.reserve(kBodyCount * 6);
    for (std::size_t body_index = 0;
         body_index < kBodyCount; ++body_index) {
        const Body body = kBodyOrder[body_index];
        for (std::size_t point_index = 0;
             point_index < 6; ++point_index) {
            const auto w_point_under_body =
                regiomontanus_w_deg(
                    point_points[point_index]
                        .right_ascension_deg,
                    point_points[point_index]
                        .declination_deg,
                    bodies[body_index].pole_deg);
            if (!w_point_under_body) {
                return std::unexpected(message(
                    "cannot compute an oblique ascension for " +
                    std::string(lunar_point_name(
                        lunar->positions[point_index].kind)) +
                    " under the Regiomontanus pole of " +
                    std::string(qizheng::body_name(body))));
            }
            const auto w_body_under_point =
                regiomontanus_w_deg(
                    bodies[body_index].right_ascension_deg,
                    bodies[body_index].declination_deg,
                    point_points[point_index].pole_deg);
            if (!w_body_under_point) {
                return std::unexpected(message(
                    "cannot compute an oblique ascension for " +
                    std::string(qizheng::body_name(body)) +
                    " under the Regiomontanus pole of " +
                    std::string(lunar_point_name(
                        lunar->positions[point_index].kind))));
            }
            double direct_arc = normalize_degrees(
                *w_point_under_body -
                body_self_w[body_index]);
            if (direct_arc < kPrimaryDirectionArcEpsilon ||
                direct_arc >
                    360.0 - kPrimaryDirectionArcEpsilon) {
                direct_arc = 0.0;
            }
            double converse_arc = normalize_degrees(
                *w_body_under_point -
                point_self_w[point_index]);
            if (converse_arc < kPrimaryDirectionArcEpsilon ||
                converse_arc >
                    360.0 - kPrimaryDirectionArcEpsilon) {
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
                PrimaryDirectionRegiomontanusLunarPoint{
                    body,
                    lunar->positions[point_index].kind,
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

std::expected<PrimaryDirectionMidpointSet, std::string>
primary_directions_to_midpoints(
    const Chart& chart,
    const PrimaryDirectionOptions& options) {
    constexpr std::string_view kFeature =
        "primary directions to midpoints";
    const auto angles = primary_directions(chart, options);
    if (!angles) {
        return std::unexpected(
            std::string(kFeature) + ": " + angles.error());
    }
    const double ramc = angles->ramc_deg;
    const auto midpoints = chart_midpoints(chart);
    if (!midpoints) {
        return std::unexpected(
            std::string(kFeature) + ": " + midpoints.error());
    }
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
        const AstrocartographyEquatorial equatorial =
            equatorial_from_ecliptic(
                longitude_deg, latitude_deg, obliquity);
        if (std::abs(equatorial.declination_deg) >=
            90.0 - 1e-12) {
            return std::unexpected(
                "cannot compute an ascensional difference at "
                "a celestial pole");
        }
        const double declination_radians =
            equatorial.declination_deg * kPi / 180.0;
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
        const double hour_angle = signed_degrees(
            ramc - equatorial.right_ascension_deg);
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
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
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

    std::vector<SemiArc> midpoint_arcs;
    midpoint_arcs.reserve(132);
    for (const MidpointPosition& midpoint :
         midpoints->positions) {
        const std::array<double, 2> longitudes = {
            midpoint.direct_longitude_deg,
            midpoint.opposite_longitude_deg,
        };
        for (const double longitude : longitudes) {
            if (!std::isfinite(longitude)) {
                return std::unexpected(
                    std::string(kFeature) +
                    " requires finite midpoint longitudes");
            }
            const auto derived =
                semi_arc_for(longitude, 0.0);
            if (!derived) {
                return std::unexpected(
                    std::string(kFeature) +
                    " cannot compute a proportional semi-arc for "
                    "a midpoint");
            }
            midpoint_arcs.push_back(*derived);
        }
    }
    if (midpoint_arcs.size() != 132) {
        return std::unexpected(
            std::string(kFeature) +
            " requires 66 midpoint pairs");
    }

    PrimaryDirectionMidpointSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(kBodyCount * 132);
    for (std::size_t body_index = 0;
         body_index < kBodyCount; ++body_index) {
        const SemiArc& body_arc = body_arcs[body_index];
        const Body body = kBodyOrder[body_index];
        for (std::size_t pair_index = 0;
             pair_index < midpoints->positions.size();
             ++pair_index) {
            const MidpointPosition& midpoint =
                midpoints->positions[pair_index];
            for (std::size_t pole_index = 0;
                 pole_index < 2; ++pole_index) {
                const bool opposite = pole_index == 1;
                const SemiArc& point_arc =
                    midpoint_arcs[pair_index * 2 + pole_index];
                double direct_arc = std::abs(
                    point_arc.meridian_distance -
                    point_arc.semi_arc *
                        (body_arc.meridian_distance /
                         body_arc.semi_arc));
                double converse_arc = std::abs(
                    body_arc.meridian_distance -
                    body_arc.semi_arc *
                        (point_arc.meridian_distance /
                         point_arc.semi_arc));
                if (direct_arc < kPrimaryDirectionArcEpsilon ||
                    direct_arc >
                        360.0 - kPrimaryDirectionArcEpsilon) {
                    direct_arc = 0.0;
                }
                if (converse_arc <
                        kPrimaryDirectionArcEpsilon ||
                    converse_arc >
                        360.0 - kPrimaryDirectionArcEpsilon) {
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
                    PrimaryDirectionMidpoint{
                        body,
                        midpoint.first,
                        midpoint.second,
                        opposite,
                        direct_arc,
                        converse_arc,
                        direct_years,
                        converse_years,
                        direct_jd,
                        converse_jd,
                    });
            }
        }
    }
    return result;
}

std::expected<
    PrimaryDirectionRegiomontanusMidpointSet, std::string>
primary_directions_to_midpoints_regiomontanus(
    const Chart& chart,
    const PrimaryDirectionOptions& options) {
    constexpr std::string_view kFeature =
        "Regiomontanus primary directions to midpoints";
    const auto message = [&](const std::string& detail) {
        return std::string(kFeature) + " " + detail;
    };
    const auto angles = primary_directions(chart, options);
    if (!angles) {
        return std::unexpected(message(angles.error()));
    }
    const auto midpoints = chart_midpoints(chart);
    if (!midpoints) {
        return std::unexpected(message(midpoints.error()));
    }
    constexpr std::size_t kMidpointPairs = 66;
    if (midpoints->positions.size() != kMidpointPairs) {
        return std::unexpected(message(
            "requires 66 midpoint pairs"));
    }
    const double ramc = angles->ramc_deg;
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    const double geographic_latitude =
        chart.request.location.latitude_deg;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;

    std::array<RegiomontanusPoint, kBodyCount> bodies{};
    std::array<double, kBodyCount> body_self_w{};
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
        if (position == nullptr) {
            return std::unexpected(message(
                "requires all ten body positions"));
        }
        const double longitude =
            position->ecliptic.longitude_deg;
        const double latitude =
            position->ecliptic.latitude_deg;
        if (!std::isfinite(longitude) ||
            (!in_zodiaco && !std::isfinite(latitude))) {
            return std::unexpected(message(
                "requires finite ecliptic coordinates for all ten "
                "bodies"));
        }
        const auto point = regiomontanus_point_deg(
            longitude, in_zodiaco ? 0.0 : latitude,
            obliquity, geographic_latitude, ramc);
        if (!point) {
            return std::unexpected(message(
                "cannot define a Regiomontanus position circle for " +
                std::string(qizheng::body_name(body))));
        }
        bodies[index] = *point;
        const auto self_w = regiomontanus_w_deg(
            point->right_ascension_deg,
            point->declination_deg, point->pole_deg);
        if (!self_w) {
            return std::unexpected(message(
                "cannot compute an oblique ascension for " +
                std::string(qizheng::body_name(body)) +
                " under the Regiomontanus pole of " +
                std::string(qizheng::body_name(body))));
        }
        body_self_w[index] = *self_w;
    }

    std::array<RegiomontanusPoint, kMidpointPairs * 2>
        point_points{};
    std::array<double, kMidpointPairs * 2> point_self_w{};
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
            const std::size_t point_index =
                pair_index * 2 + pole_index;
            const auto point = regiomontanus_point_deg(
                longitude, 0.0, obliquity,
                geographic_latitude, ramc);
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
            point_points[point_index] = *point;
            const auto self_w = regiomontanus_w_deg(
                point->right_ascension_deg,
                point->declination_deg, point->pole_deg);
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
            point_self_w[point_index] = *self_w;
        }
    }

    PrimaryDirectionRegiomontanusMidpointSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(kBodyCount * kMidpointPairs * 2);
    for (std::size_t body_index = 0;
         body_index < kBodyCount; ++body_index) {
        const Body body = kBodyOrder[body_index];
        for (std::size_t pair_index = 0;
             pair_index < kMidpointPairs; ++pair_index) {
            const MidpointPosition& midpoint =
                midpoints->positions[pair_index];
            for (std::size_t pole_index = 0;
                 pole_index < 2; ++pole_index) {
                const std::size_t point_index =
                    pair_index * 2 + pole_index;
                const auto w_point_under_body =
                    regiomontanus_w_deg(
                        point_points[point_index]
                            .right_ascension_deg,
                        point_points[point_index]
                            .declination_deg,
                        bodies[body_index].pole_deg);
                if (!w_point_under_body) {
                    return std::unexpected(message(
                        "cannot compute an oblique ascension for "
                        "the midpoint of " +
                        std::string(midpoint_anchor_name(
                            midpoint.first)) +
                        "/" +
                        std::string(midpoint_anchor_name(
                            midpoint.second)) +
                        " under the Regiomontanus pole of " +
                        std::string(qizheng::body_name(body))));
                }
                const auto w_body_under_point =
                    regiomontanus_w_deg(
                        bodies[body_index]
                            .right_ascension_deg,
                        bodies[body_index].declination_deg,
                        point_points[point_index].pole_deg);
                if (!w_body_under_point) {
                    return std::unexpected(message(
                        "cannot compute an oblique ascension for " +
                        std::string(qizheng::body_name(body)) +
                        " under the Regiomontanus pole of the "
                        "midpoint of " +
                        std::string(midpoint_anchor_name(
                            midpoint.first)) +
                        "/" +
                        std::string(midpoint_anchor_name(
                            midpoint.second))));
                }
                double direct_arc = normalize_degrees(
                    *w_point_under_body -
                    body_self_w[body_index]);
                if (direct_arc <
                        kPrimaryDirectionArcEpsilon ||
                    direct_arc >
                        360.0 -
                            kPrimaryDirectionArcEpsilon) {
                    direct_arc = 0.0;
                }
                double converse_arc = normalize_degrees(
                    *w_body_under_point -
                    point_self_w[point_index]);
                if (converse_arc <
                        kPrimaryDirectionArcEpsilon ||
                    converse_arc >
                        360.0 -
                            kPrimaryDirectionArcEpsilon) {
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
                    PrimaryDirectionRegiomontanusMidpoint{
                        body,
                        midpoint.first,
                        midpoint.second,
                        pole_index == 1,
                        direct_arc,
                        converse_arc,
                        direct_years,
                        converse_years,
                        direct_jd,
                        converse_jd,
                    });
            }
        }
    }
    return result;
}

std::expected<PrimaryDirectionExtendedMidpointSet, std::string>
primary_directions_to_extended_midpoints(
    const Chart& chart,
    const PrimaryDirectionOptions& options) {
    constexpr std::string_view kFeature =
        "primary directions to extended midpoints";
    const auto angles = primary_directions(chart, options);
    if (!angles) {
        return std::unexpected(
            std::string(kFeature) + ": " + angles.error());
    }
    const double ramc = angles->ramc_deg;
    const auto midpoints = chart_midpoints_extended(chart);
    if (!midpoints) {
        return std::unexpected(
            std::string(kFeature) + ": " + midpoints.error());
    }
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
        const AstrocartographyEquatorial equatorial =
            equatorial_from_ecliptic(
                longitude_deg, latitude_deg, obliquity);
        if (std::abs(equatorial.declination_deg) >=
            90.0 - 1e-12) {
            return std::unexpected(
                "cannot compute an ascensional difference at "
                "a celestial pole");
        }
        const double declination_radians =
            equatorial.declination_deg * kPi / 180.0;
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
        const double hour_angle = signed_degrees(
            ramc - equatorial.right_ascension_deg);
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
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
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

    std::vector<SemiArc> midpoint_arcs;
    midpoint_arcs.reserve(342);
    for (const ExtendedMidpointPosition& midpoint :
         midpoints->positions) {
        const std::array<double, 2> longitudes = {
            midpoint.direct_longitude_deg,
            midpoint.opposite_longitude_deg,
        };
        for (const double longitude : longitudes) {
            if (!std::isfinite(longitude)) {
                return std::unexpected(
                    std::string(kFeature) +
                    " requires finite midpoint longitudes");
            }
            const auto derived =
                semi_arc_for(longitude, 0.0);
            if (!derived) {
                return std::unexpected(
                    std::string(kFeature) +
                    " cannot compute a proportional semi-arc for "
                    "an extended midpoint");
            }
            midpoint_arcs.push_back(*derived);
        }
    }
    if (midpoint_arcs.size() != 342) {
        return std::unexpected(
            std::string(kFeature) +
            " requires 171 extended midpoint pairs");
    }

    PrimaryDirectionExtendedMidpointSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(kBodyCount * 342);
    for (std::size_t body_index = 0;
         body_index < kBodyCount; ++body_index) {
        const SemiArc& body_arc = body_arcs[body_index];
        const Body body = kBodyOrder[body_index];
        for (std::size_t pair_index = 0;
             pair_index < midpoints->positions.size();
             ++pair_index) {
            const ExtendedMidpointPosition& midpoint =
                midpoints->positions[pair_index];
            for (std::size_t pole_index = 0;
                 pole_index < 2; ++pole_index) {
                const bool opposite = pole_index == 1;
                const SemiArc& point_arc =
                    midpoint_arcs[pair_index * 2 + pole_index];
                double direct_arc = std::abs(
                    point_arc.meridian_distance -
                    point_arc.semi_arc *
                        (body_arc.meridian_distance /
                         body_arc.semi_arc));
                double converse_arc = std::abs(
                    body_arc.meridian_distance -
                    body_arc.semi_arc *
                        (point_arc.meridian_distance /
                         point_arc.semi_arc));
                if (direct_arc < kPrimaryDirectionArcEpsilon ||
                    direct_arc >
                        360.0 - kPrimaryDirectionArcEpsilon) {
                    direct_arc = 0.0;
                }
                if (converse_arc <
                        kPrimaryDirectionArcEpsilon ||
                    converse_arc >
                        360.0 - kPrimaryDirectionArcEpsilon) {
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
                    PrimaryDirectionExtendedMidpoint{
                        body,
                        midpoint.first,
                        midpoint.second,
                        opposite,
                        direct_arc,
                        converse_arc,
                        direct_years,
                        converse_years,
                        direct_jd,
                        converse_jd,
                    });
            }
        }
    }
    return result;
}

std::expected<
    PrimaryDirectionRegiomontanusExtendedMidpointSet, std::string>
primary_directions_to_extended_midpoints_regiomontanus(
    const Chart& chart,
    const PrimaryDirectionOptions& options) {
    constexpr std::string_view kFeature =
        "Regiomontanus primary directions to extended midpoints";
    const auto message = [&](const std::string& detail) {
        return std::string(kFeature) + " " + detail;
    };
    const auto angles = primary_directions(chart, options);
    if (!angles) {
        return std::unexpected(message(angles.error()));
    }
    const auto midpoints = chart_midpoints_extended(chart);
    if (!midpoints) {
        return std::unexpected(message(midpoints.error()));
    }
    constexpr std::size_t kMidpointPairs = 171;
    if (midpoints->positions.size() != kMidpointPairs) {
        return std::unexpected(message(
            "requires 171 extended midpoint pairs"));
    }
    const double ramc = angles->ramc_deg;
    const double obliquity =
        chart.orientation.true_obliquity_deg;
    const double geographic_latitude =
        chart.request.location.latitude_deg;
    const bool in_zodiaco =
        options.frame == PrimaryDirectionFrame::InZodiaco;

    std::array<RegiomontanusPoint, kBodyCount> bodies{};
    std::array<double, kBodyCount> body_self_w{};
    for (std::size_t index = 0; index < kBodyCount; ++index) {
        const Body body = kBodyOrder[index];
        const BodyPosition* position =
            find_chart_body(chart, body);
        if (position == nullptr) {
            return std::unexpected(message(
                "requires all ten body positions"));
        }
        const double longitude =
            position->ecliptic.longitude_deg;
        const double latitude =
            position->ecliptic.latitude_deg;
        if (!std::isfinite(longitude) ||
            (!in_zodiaco && !std::isfinite(latitude))) {
            return std::unexpected(message(
                "requires finite ecliptic coordinates for all ten "
                "bodies"));
        }
        const auto point = regiomontanus_point_deg(
            longitude, in_zodiaco ? 0.0 : latitude,
            obliquity, geographic_latitude, ramc);
        if (!point) {
            return std::unexpected(message(
                "cannot define a Regiomontanus position circle for " +
                std::string(qizheng::body_name(body))));
        }
        bodies[index] = *point;
        const auto self_w = regiomontanus_w_deg(
            point->right_ascension_deg,
            point->declination_deg, point->pole_deg);
        if (!self_w) {
            return std::unexpected(message(
                "cannot compute an oblique ascension for " +
                std::string(qizheng::body_name(body)) +
                " under the Regiomontanus pole of " +
                std::string(qizheng::body_name(body))));
        }
        body_self_w[index] = *self_w;
    }

    std::array<RegiomontanusPoint, kMidpointPairs * 2>
        point_points{};
    std::array<double, kMidpointPairs * 2> point_self_w{};
    for (std::size_t pair_index = 0;
         pair_index < kMidpointPairs; ++pair_index) {
        const ExtendedMidpointPosition& midpoint =
            midpoints->positions[pair_index];
        for (std::size_t pole_index = 0;
             pole_index < 2; ++pole_index) {
            const double longitude =
                pole_index == 0
                    ? midpoint.direct_longitude_deg
                    : midpoint.opposite_longitude_deg;
            if (!std::isfinite(longitude)) {
                return std::unexpected(message(
                    "requires finite extended midpoint longitudes"));
            }
            const std::size_t point_index =
                pair_index * 2 + pole_index;
            const auto point = regiomontanus_point_deg(
                longitude, 0.0, obliquity,
                geographic_latitude, ramc);
            if (!point) {
                return std::unexpected(message(
                    "cannot define a Regiomontanus position circle "
                    "for the extended midpoint of " +
                    std::string(extended_midpoint_anchor_name(
                        midpoint.first)) +
                    "/" +
                    std::string(extended_midpoint_anchor_name(
                        midpoint.second))));
            }
            point_points[point_index] = *point;
            const auto self_w = regiomontanus_w_deg(
                point->right_ascension_deg,
                point->declination_deg, point->pole_deg);
            if (!self_w) {
                return std::unexpected(message(
                    "cannot compute an oblique ascension for the "
                    "extended midpoint of " +
                    std::string(extended_midpoint_anchor_name(
                        midpoint.first)) +
                    "/" +
                    std::string(extended_midpoint_anchor_name(
                        midpoint.second)) +
                    " under its Regiomontanus pole"));
            }
            point_self_w[point_index] = *self_w;
        }
    }

    PrimaryDirectionRegiomontanusExtendedMidpointSet result;
    result.natal_jd_tdb = chart.request.jd_tdb;
    result.ramc_deg = ramc;
    result.arc_deg_per_year = options.arc_deg_per_year;
    result.year_days = options.year_days;
    result.frame = options.frame;
    result.directions.reserve(kBodyCount * kMidpointPairs * 2);
    for (std::size_t body_index = 0;
         body_index < kBodyCount; ++body_index) {
        const Body body = kBodyOrder[body_index];
        for (std::size_t pair_index = 0;
             pair_index < kMidpointPairs; ++pair_index) {
            const ExtendedMidpointPosition& midpoint =
                midpoints->positions[pair_index];
            for (std::size_t pole_index = 0;
                 pole_index < 2; ++pole_index) {
                const std::size_t point_index =
                    pair_index * 2 + pole_index;
                const auto w_point_under_body =
                    regiomontanus_w_deg(
                        point_points[point_index]
                            .right_ascension_deg,
                        point_points[point_index]
                            .declination_deg,
                        bodies[body_index].pole_deg);
                if (!w_point_under_body) {
                    return std::unexpected(message(
                        "cannot compute an oblique ascension for "
                        "the extended midpoint of " +
                        std::string(extended_midpoint_anchor_name(
                            midpoint.first)) +
                        "/" +
                        std::string(extended_midpoint_anchor_name(
                            midpoint.second)) +
                        " under the Regiomontanus pole of " +
                        std::string(qizheng::body_name(body))));
                }
                const auto w_body_under_point =
                    regiomontanus_w_deg(
                        bodies[body_index]
                            .right_ascension_deg,
                        bodies[body_index].declination_deg,
                        point_points[point_index].pole_deg);
                if (!w_body_under_point) {
                    return std::unexpected(message(
                        "cannot compute an oblique ascension for " +
                        std::string(qizheng::body_name(body)) +
                        " under the Regiomontanus pole of the "
                        "extended midpoint of " +
                        std::string(extended_midpoint_anchor_name(
                            midpoint.first)) +
                        "/" +
                        std::string(extended_midpoint_anchor_name(
                            midpoint.second))));
                }
                double direct_arc = normalize_degrees(
                    *w_point_under_body -
                    body_self_w[body_index]);
                if (direct_arc <
                        kPrimaryDirectionArcEpsilon ||
                    direct_arc >
                        360.0 -
                            kPrimaryDirectionArcEpsilon) {
                    direct_arc = 0.0;
                }
                double converse_arc = normalize_degrees(
                    *w_body_under_point -
                    point_self_w[point_index]);
                if (converse_arc <
                        kPrimaryDirectionArcEpsilon ||
                    converse_arc >
                        360.0 -
                            kPrimaryDirectionArcEpsilon) {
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
                    PrimaryDirectionRegiomontanusExtendedMidpoint{
                        body,
                        midpoint.first,
                        midpoint.second,
                        pole_index == 1,
                        direct_arc,
                        converse_arc,
                        direct_years,
                        converse_years,
                        direct_jd,
                        converse_jd,
                    });
            }
        }
    }
    return result;
}

}  // namespace qizheng::western
