#pragma once

#include <array>
#include <cmath>
#include <expected>
#include <optional>
#include <string>
#include <utility>

#include "qizheng/western.hpp"

namespace qizheng::western::aspect_core {

inline constexpr std::array<std::pair<AspectKind, double>, 11>
    kAspects = {{
        {AspectKind::Conjunction, 0.0},
        {AspectKind::Sextile, 60.0},
        {AspectKind::Square, 90.0},
        {AspectKind::Trine, 120.0},
        {AspectKind::Opposition, 180.0},
        {AspectKind::SemiSextile, 30.0},
        {AspectKind::SemiSquare, 45.0},
        {AspectKind::Quintile, 72.0},
        {AspectKind::Sesquiquadrate, 135.0},
        {AspectKind::Biquintile, 144.0},
        {AspectKind::Quincunx, 150.0},
    }};

[[nodiscard]] inline std::optional<double> aspect_orb(
    const AspectOrbs& orbs, AspectKind kind) noexcept {
    switch (kind) {
        case AspectKind::Conjunction: return orbs.conjunction_deg;
        case AspectKind::Sextile: return orbs.sextile_deg;
        case AspectKind::Square: return orbs.square_deg;
        case AspectKind::Trine: return orbs.trine_deg;
        case AspectKind::Opposition: return orbs.opposition_deg;
        case AspectKind::SemiSextile: return orbs.semi_sextile_deg;
        case AspectKind::SemiSquare: return orbs.semi_square_deg;
        case AspectKind::Quintile: return orbs.quintile_deg;
        case AspectKind::Sesquiquadrate:
            return orbs.sesquiquadrate_deg;
        case AspectKind::Biquintile: return orbs.biquintile_deg;
        case AspectKind::Quincunx: return orbs.quincunx_deg;
    }
    return std::nullopt;
}

[[nodiscard]] inline bool valid_orb(double orb) noexcept {
    return std::isfinite(orb) && orb >= 0.0;
}

[[nodiscard]] inline std::expected<void, std::string>
validate_aspect_orbs(const AspectOrbs& orbs) {
    const auto valid_optional = [](const std::optional<double>& orb) {
        return !orb || valid_orb(*orb);
    };
    if (!valid_orb(orbs.conjunction_deg) ||
        !valid_orb(orbs.sextile_deg) || !valid_orb(orbs.square_deg) ||
        !valid_orb(orbs.trine_deg) ||
        !valid_orb(orbs.opposition_deg) ||
        !valid_optional(orbs.semi_sextile_deg) ||
        !valid_optional(orbs.semi_square_deg) ||
        !valid_optional(orbs.quintile_deg) ||
        !valid_optional(orbs.sesquiquadrate_deg) ||
        !valid_optional(orbs.biquintile_deg) ||
        !valid_optional(orbs.quincunx_deg)) {
        return std::unexpected(
            "aspect orbs must be finite and non-negative");
    }
    return {};
}

struct AspectMatch {
    AspectKind kind = AspectKind::Conjunction;
    double exact_angle_deg = 0.0;
    double separation_deg = 0.0;
    double orb_deg = 0.0;
};

[[nodiscard]] inline std::optional<AspectMatch> match_aspect(
    double first_longitude_deg, double second_longitude_deg,
    const AspectOrbs& orbs) noexcept {
    const double separation = std::abs(std::remainder(
        first_longitude_deg - second_longitude_deg, 360.0));
    std::optional<AspectMatch> best;
    for (const auto& [kind, exact] : kAspects) {
        const double orb = std::abs(separation - exact);
        const auto orb_limit = aspect_orb(orbs, kind);
        if (orb_limit && orb <= *orb_limit &&
            (!best || orb < best->orb_deg)) {
            best = AspectMatch{kind, exact, separation, orb};
        }
    }
    return best;
}

/// 由双方黄经、黄经速度与已匹配相位判定入相/出相。
///
/// 与 `phased_aspects`、固定恒星入相/出相共用同一判定：
/// `difference = remainder(first - second, 360)`，`error` 为实际角距减
/// 精确相位角；`error` 在 1e-12° 内或相对速度为零时返回 `Neither`。
[[nodiscard]] inline AspectApplication aspect_application(
    double first_longitude_deg,
    double first_speed_deg_per_day,
    double second_longitude_deg,
    double second_speed_deg_per_day,
    const AspectMatch& match) noexcept {
    const double difference = std::remainder(
        first_longitude_deg - second_longitude_deg, 360.0);
    const double error =
        match.separation_deg - match.exact_angle_deg;
    if (std::abs(error) <= 1e-12) {
        return AspectApplication::Neither;
    }
    const double direction =
        difference > 0.0
            ? 1.0
            : (difference < 0.0 ? -1.0 : 0.0);
    const double rate =
        direction *
        (first_speed_deg_per_day -
         second_speed_deg_per_day);
    const double error_rate =
        (error > 0.0 ? 1.0 : -1.0) * rate;
    if (error_rate < 0.0) {
        return AspectApplication::Applying;
    }
    if (error_rate > 0.0) {
        return AspectApplication::Separating;
    }
    return AspectApplication::Neither;
}

}  // namespace qizheng::western::aspect_core
