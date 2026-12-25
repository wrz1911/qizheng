#include "qizheng/mansion.hpp"

#include <array>
#include <cmath>
#include <string_view>

#include "mansion_internal.hpp"

namespace qizheng {
namespace {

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
    if (const auto valid = detail::validate_mansion_options(options); !valid) {
        return std::unexpected(valid.error());
    }
    if (!std::isfinite(apparent_ecliptic_longitude_deg) ||
        !std::isfinite(jd_tdb)) {
        return std::unexpected("longitude and jd_tdb must be finite");
    }

    double x = detail::shoushi_scale_x(apparent_ecliptic_longitude_deg, jd_tdb);
    // Keep exact boundaries on the 箕/尾 wrap stable against round-off.
    if (x >= 360.0 - detail::kBoundaryEpsilonDeg) {
        x = 0.0;
    }

    double offset = 0.0;
    double matched_start = 0.0;
    Mansion matched = Mansion::Ji;
    for (std::size_t step = 0; step < kMansionCount; ++step) {
        const Mansion mansion = detail::shoushi_mansion_at_step(step);
        if (offset > x + detail::kBoundaryEpsilonDeg) {
            break;
        }
        matched = mansion;
        matched_start = offset;
        offset += detail::shoushi_mansion_width_deg(mansion);
    }

    double degree = x - matched_start;
    if (degree < 0.0) {
        degree = 0.0;
    }
    return MansionPosition{matched, degree,
                           degree / detail::kDegreesPerAncientDegree};
}

std::expected<std::array<double, kMansionCount>, std::string>
mansion_start_longitudes_deg(double jd_tdb, MansionOptions options) {
    if (const auto valid = detail::validate_mansion_options(options); !valid) {
        return std::unexpected(valid.error());
    }
    if (!std::isfinite(jd_tdb)) {
        return std::unexpected("jd_tdb must be finite");
    }

    std::array<double, kMansionCount> result{};
    double offset = 0.0;
    for (std::size_t step = 0; step < kMansionCount; ++step) {
        const Mansion mansion = detail::shoushi_mansion_at_step(step);
        result[static_cast<std::size_t>(mansion)] =
            detail::shoushi_longitude_from_x(offset, jd_tdb);
        offset += detail::shoushi_mansion_width_deg(mansion);
    }
    return result;
}

}  // namespace qizheng
