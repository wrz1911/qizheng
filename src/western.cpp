#include "qizheng/western.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>

namespace qizheng::western {
namespace {

constexpr double kPi = std::numbers::pi;

[[nodiscard]] double normalize_degrees(double degrees) noexcept {
    double normalized = std::fmod(degrees, 360.0);
    if (normalized < 0.0) {
        normalized += 360.0;
    }
    return normalized;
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
[[nodiscard]] RadianAngles angle_radians(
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

}  // namespace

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
        case HouseSystem::Placidus: {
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

}  // namespace qizheng::western
