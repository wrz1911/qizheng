#include "qizheng/mansion.hpp"

#include <array>
#include <cmath>
#include <string_view>

#include "goodstar_mansions.inc"

namespace qizheng {
namespace {

constexpr double kJ2000 = 2451545.0;
constexpr double kDaysPerCentury = 36525.0;
constexpr double kBoundaryEpsilonDeg = 1e-12;
constexpr double kDegreesPerAncientDegree =
    360.0 / detail::kShoushiCircleDu;

static_assert(detail::kShoushiMansionCount == kMansionCount);
static_assert(static_cast<std::size_t>(Mansion::Zhen) + 1 == kMansionCount);

constexpr std::array<std::string_view, kMansionCount> kMansionNames = {
    "角", "亢", "氐", "房", "心", "尾", "箕", "斗", "牛", "女",
    "虚", "危", "室", "壁", "奎", "娄", "胃", "昴", "毕", "觜",
    "参", "井", "鬼", "柳", "星", "张", "翼", "轸",
};

constexpr std::array<std::string_view, kMansionCount> kMansionIds = {
    "jiao", "kang", "di", "fang", "xin", "wei1", "ji", "dou", "niu", "nv",
    "xu", "wei2", "shi", "bi", "kui", "lou", "wei3", "mao", "bi3", "zi",
    "shen", "jing", "gui", "liu", "xing", "zhang", "yi", "zhen",
};

[[nodiscard]] double normalize_degrees(double degrees) noexcept {
    double normalized = std::fmod(degrees, 360.0);
    if (normalized < 0.0) {
        normalized += 360.0;
    }
    return normalized;
}

/// 从 J2000 起累计的黄经岁差，单位度；GoodStar 授时历宿度公式所用的
/// p(T) 多项式。
[[nodiscard]] double precession_deg(double jd) noexcept {
    const double t = (jd - kJ2000) / kDaysPerCentury;
    const double arcsec =
        t * (5028.796195 +
             t * (1.1054348 +
                  t * (0.00007964 +
                       t * (-0.000023857 + t * (-0.0000000383)))));
    return arcsec / 3600.0;
}

[[nodiscard]] std::expected<void, std::string>
validate_options(MansionOptions options) {
    switch (options.scheme) {
        case MansionScheme::Shoushi:
            return {};
    }
    return std::unexpected("unsupported mansion scheme");
}

[[nodiscard]] Mansion mansion_at_step(std::size_t step) noexcept {
    const auto start = static_cast<std::size_t>(Mansion::Ji);
    return static_cast<Mansion>((start + step) % kMansionCount);
}

[[nodiscard]] double width_deg(Mansion mansion) noexcept {
    return detail::kShoushiEclipticDu[static_cast<std::size_t>(mansion)] *
           kDegreesPerAncientDegree;
}

}  // namespace

std::string_view mansion_name(Mansion mansion) noexcept {
    const auto index = static_cast<std::size_t>(mansion);
    return index < kMansionCount ? kMansionNames[index] : std::string_view{};
}

std::string_view mansion_id(Mansion mansion) noexcept {
    const auto index = static_cast<std::size_t>(mansion);
    return index < kMansionCount ? kMansionIds[index] : std::string_view{};
}

std::expected<MansionPosition, std::string>
locate_mansion(double apparent_ecliptic_longitude_deg, double jd_tdb,
               MansionOptions options) {
    if (const auto valid = validate_options(options); !valid) {
        return std::unexpected(valid.error());
    }
    if (!std::isfinite(apparent_ecliptic_longitude_deg) ||
        !std::isfinite(jd_tdb)) {
        return std::unexpected("longitude and jd_tdb must be finite");
    }

    const double solstice_offset =
        detail::kShoushiSolsticeInJiDu * kDegreesPerAncientDegree;
    const double precession_delta =
        precession_deg(jd_tdb) - precession_deg(detail::kShoushiEpochJdUt);
    double x = normalize_degrees(apparent_ecliptic_longitude_deg - 270.0 +
                                 solstice_offset - precession_delta);
    // Keep exact boundaries on the 箕/尾 wrap stable against round-off.
    if (x >= 360.0 - kBoundaryEpsilonDeg) {
        x = 0.0;
    }

    double offset = 0.0;
    double matched_start = 0.0;
    Mansion matched = Mansion::Ji;
    for (std::size_t step = 0; step < kMansionCount; ++step) {
        const Mansion mansion = mansion_at_step(step);
        if (offset > x + kBoundaryEpsilonDeg) {
            break;
        }
        matched = mansion;
        matched_start = offset;
        offset += width_deg(mansion);
    }

    double degree = x - matched_start;
    if (degree < 0.0) {
        degree = 0.0;
    }
    return MansionPosition{matched, degree, degree / kDegreesPerAncientDegree};
}

std::expected<std::array<double, kMansionCount>, std::string>
mansion_start_longitudes_deg(double jd_tdb, MansionOptions options) {
    if (const auto valid = validate_options(options); !valid) {
        return std::unexpected(valid.error());
    }
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected("jd_tdb must be finite");
    }

    const double solstice_offset =
        detail::kShoushiSolsticeInJiDu * kDegreesPerAncientDegree;
    const double precession_delta =
        precession_deg(jd_tdb) - precession_deg(detail::kShoushiEpochJdUt);
    const double base = 270.0 - solstice_offset + precession_delta;

    std::array<double, kMansionCount> result{};
    double offset = 0.0;
    for (std::size_t step = 0; step < kMansionCount; ++step) {
        const Mansion mansion = mansion_at_step(step);
        result[static_cast<std::size_t>(mansion)] =
            normalize_degrees(base + offset);
        offset += width_deg(mansion);
    }
    return result;
}

}  // namespace qizheng
