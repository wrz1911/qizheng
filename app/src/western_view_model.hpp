#pragma once

#include <array>
#include <expected>
#include <string>
#include <utility>
#include <vector>

#include "qizheng/ephemeris.hpp"
#include "qizheng/western.hpp"

namespace qizheng::app {

/// 十曜表格中的一行；字段已按界面需要格式化。
struct WesternBodyRow {
    Body body = Body::Sun;
    std::string name;
    std::string short_name;
    /// 星座与星座内度数，如“天蝎 28°55′”。
    std::string sign_degree;
    /// 宫位，如“4宫”。
    std::string house;
    /// 视黄经速度与顺逆，如“逆 0.60°/日”。
    std::string speed;
    bool retrograde = false;
    /// 用于圆盘定位的视黄经，单位度。
    double wheel_longitude_deg = 0.0;
};

/// 西洋页中的一组标签与值。
struct WesternRow {
    std::string label;
    std::string value;
};

/// 主要相位表中的一行；文本已包含双方、相位与角距/容许度。
struct WesternAspectRow {
    std::string text;
};

/// 西洋本命盘整页的视图数据，不依赖 libliui。
struct WesternViewModel {
    WesternViewModel() = delete;
    explicit WesternViewModel(western::Chart chart_value)
        : chart(std::move(chart_value)) {}

    western::Chart chart;
    std::string title;
    std::string subtitle;
    std::string location_subtitle;
    std::string footer;
    std::string ascendant;
    std::string midheaven;
    std::string house_system;
    std::array<WesternBodyRow, western::kBodyCount> bodies{};
    std::array<WesternRow, western::kHouseCount> houses{};
    std::vector<WesternAspectRow> aspects;
};

/// 由星历 provider 与显式请求构建西洋本命盘视图模型。
[[nodiscard]] std::expected<WesternViewModel, std::string>
make_western_view_model(const EphemerisProvider& provider,
                        const western::ChartRequest& request);

}  // namespace qizheng::app
