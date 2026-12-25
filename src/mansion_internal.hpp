#pragma once

#include <cstddef>
#include <expected>
#include <string>
#include <cmath>

#include "qizheng/life.hpp"
#include "qizheng/mansion.hpp"

#include "goodstar_mansions.inc"

namespace qizheng::detail {

inline constexpr double kJ2000 = 2451545.0;
inline constexpr double kDaysPerCentury = 36525.0;
inline constexpr double kDegreesPerAncientDegree =
    360.0 / kShoushiCircleDu;
inline constexpr double kBoundaryEpsilonDeg = 1e-12;

[[nodiscard]] inline double normalize_degrees(double degrees) noexcept {
    double normalized = std::fmod(degrees, 360.0);
    if (normalized < 0.0) {
        normalized += 360.0;
    }
    return normalized;
}

[[nodiscard]] inline double shoushi_precession_deg(double jd) noexcept {
    const double t = (jd - kJ2000) / kDaysPerCentury;
    const double arcsec =
        t * (5028.796195 +
             t * (1.1054348 +
                  t * (0.00007964 +
                       t * (-0.000023857 + t * (-0.0000000383)))));
    return arcsec / 3600.0;
}

[[nodiscard]] inline double shoushi_solstice_offset_deg() noexcept {
    return kShoushiSolsticeInJiDu * kDegreesPerAncientDegree;
}

[[nodiscard]] inline double shoushi_precession_delta_deg(double jd) noexcept {
    return shoushi_precession_deg(jd) -
           shoushi_precession_deg(kShoushiEpochJdUt);
}

[[nodiscard]] inline double shoushi_scale_x(
    double apparent_ecliptic_longitude_deg, double jd_tdb) noexcept {
    return normalize_degrees(apparent_ecliptic_longitude_deg - 270.0 +
                             shoushi_solstice_offset_deg() -
                             shoushi_precession_delta_deg(jd_tdb));
}

[[nodiscard]] inline double shoushi_longitude_from_x(
    double x, double jd_tdb) noexcept {
    return normalize_degrees(x + 270.0 - shoushi_solstice_offset_deg() +
                             shoushi_precession_delta_deg(jd_tdb));
}

[[nodiscard]] inline Mansion shoushi_mansion_at_step(
    std::size_t step) noexcept {
    const auto start = static_cast<std::size_t>(Mansion::Ji);
    return static_cast<Mansion>((start + step) % kMansionCount);
}

[[nodiscard]] inline double shoushi_mansion_width_deg(
    Mansion mansion) noexcept {
    return kShoushiEclipticDu[static_cast<std::size_t>(mansion)] *
           kDegreesPerAncientDegree;
}

[[nodiscard]] inline double shoushi_mansion_start_from_ji_deg(
    Mansion target) noexcept {
    double offset = 0.0;
    for (std::size_t step = 0; step < kMansionCount; ++step) {
        const Mansion mansion = shoushi_mansion_at_step(step);
        if (mansion == target) {
            return offset;
        }
        offset += shoushi_mansion_width_deg(mansion);
    }
    return 0.0;
}

[[nodiscard]] inline std::expected<void, std::string>
validate_mansion_options(MansionOptions options) {
    switch (options.scheme) {
        case MansionScheme::Shoushi:
            return {};
    }
    return std::unexpected("unsupported mansion scheme");
}

}  // namespace qizheng::detail
