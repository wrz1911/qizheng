#pragma once

#include <expected>
#include <string>

#include "qizheng/chart.hpp"
#include "qizheng/dignity_types.hpp"
#include "qizheng/life.hpp"

namespace qizheng {

/// 某星曜在某宫支上的全部庙旺状态。
///
/// GoodStar 表中同一星在同一宫可以有多个状态（例如火在卯为垣、庙、乐），
/// 本函数不设优先级，全部返回。
[[nodiscard]] std::expected<DignitySet, std::string>
dignity_set(ChartBody body, EarthlyBranch palace);

}  // namespace qizheng
