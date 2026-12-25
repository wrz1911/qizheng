#pragma once

#include <expected>
#include <string>

#include "qizheng/life.hpp"

namespace qizheng {

/// 紫气位置。
///
/// 紫气是传统推算点，没有对应的实测天体。`scale_position_deg` 是授时历
/// 黄道宿度尺上从箕宿初度量起的度数；`position` 为该尺上的宿与入宿度；
/// `palace` 为该位置所在十二宫宫支。
struct ZiqiPosition {
    double scale_position_deg = 0.0;
    MansionPosition position;
    EarthlyBranch palace = EarthlyBranch::Zi;
};

/// 按 GoodStar `methods.json` 的 `ziqi` 口径求紫气位置。
///
/// 输入 `jd_ut1` 必须是 UT1 儒略日：公式以历元 `shoushi-mansions` 的 UT
/// 儒略日与 10227.1792 日周期计算。UTC→UT1 不由本函数处理；可用
/// `ut1_jd_from_civil` 按 ΔT 年表模型换算，或由调用方提供 IERS EOP/DUT1 的
/// UT1。
/// 紫气不随岁差改变相对于授时历宿度的位置，此点无实测验证；当前仅以
/// 元代星案抽样校验。
[[nodiscard]] std::expected<ZiqiPosition, std::string>
ziqi_position(double jd_ut1);

}  // namespace qizheng
