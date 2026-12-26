#pragma once

#include <expected>
#include <string>

#include "qizheng/chart.hpp"
#include "qizheng/dignity_types.hpp"
#include "qizheng/life.hpp"
#include "qizheng/mansion.hpp"

namespace qizheng {

/// 某星曜在某宫支上的全部庙旺状态。
///
/// GoodStar 表中同一星在同一宫可以有多个状态（例如火在卯为垣、庙、乐），
/// 本函数不设优先级，全部返回。只返回六种宫支表状态，不包含“殿”；
/// 升殿须使用带 `Mansion` 的重载。
[[nodiscard]] std::expected<DignitySet, std::string>
dignity_set(ChartBody body, EarthlyBranch palace);

/// 某星曜在某宫支与宿上的全部状态，包含按宿度主判定的“殿”。
///
/// 先取 `dignity_set(body, palace)` 的六种宫支表状态；若该宿的宿度主
/// 等于本星，再置 `DignityState::Dian`。四余没有宿度主，不会升殿；
/// 日、月分别在房、虚、昴、星与心、危、毕、张宿升殿。无效星曜、宫支
/// 或宿时返回错误。
[[nodiscard]] std::expected<DignitySet, std::string>
dignity_set(ChartBody body, EarthlyBranch palace, Mansion mansion);

}  // namespace qizheng
