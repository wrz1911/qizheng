#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <string>

#include "qizheng/life.hpp"
#include "qizheng/mansion.hpp"

namespace qizheng {

/// 身宫取法。
enum class SelfPalaceModel : std::uint8_t {
    /// 太阴为身：身宫取太阴所在宫支（默认）。
    Moon,
    /// 太阴起生时逆数至酉：以生时加太阴宫，逆数至酉。
    HourToYou,
    /// 太阴起生时逆数至日落时支；核心库须由 `horizon_hour_branch` 传入日落时支。
    Sunset,
    /// 太阴起生时逆数至月出时支；核心库须由 `horizon_hour_branch` 传入月出时支。
    Moonrise,
};

/// 身宫与身度。
struct SelfPoint {
    /// 身宫宫支。
    EarthlyBranch palace = EarthlyBranch::Zi;
    /// 身度：太阴所躔之度（授时历黄道宿度）。
    MansionPosition position;
    /// 太阴所在宫支，保留用于追溯身宫取法。
    EarthlyBranch moon_palace = EarthlyBranch::Zi;
};

/// 身宫：由太阴宫支、时支和显式取法求身宫支。
///
/// `SelfPalaceModel::Moon` 直接返回太阴宫支；
/// `SelfPalaceModel::HourToYou` 按
/// `(moon_palace_index + hour_branch_index - 9) mod 12` 计算。
[[nodiscard]] std::expected<EarthlyBranch, std::string>
self_palace(EarthlyBranch moon_palace, EarthlyBranch hour_branch,
            SelfPalaceModel model = SelfPalaceModel::Moon,
            std::optional<EarthlyBranch> horizon_hour_branch = std::nullopt);

/// 身宫与身度：身度固定取太阴的授时历宿度；身宫由 `self_palace` 求出。
[[nodiscard]] std::expected<SelfPoint, std::string>
self_point(const MansionPosition& moon_mansion,
           EarthlyBranch moon_palace, EarthlyBranch hour_branch,
           SelfPalaceModel model = SelfPalaceModel::Moon,
           std::optional<EarthlyBranch> horizon_hour_branch = std::nullopt);

}  // namespace qizheng
