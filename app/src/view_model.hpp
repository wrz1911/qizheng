#pragma once

#include <array>
#include <expected>
#include <string>
#include <utility>

#include "qizheng/chart.hpp"
#include "qizheng/ephemeris.hpp"
#include "qizheng/life.hpp"
#include "qizheng/mansion.hpp"

namespace qizheng::app {

/// 十一曜表格中的一行。字符串字段已经按盘面展示需要格式化。
struct BodyRow {
    ChartBody body = ChartBody::Sun;
    std::string name;
    std::string house;
    std::string branch;
    std::string mansion;
    /// 黄经（度）或“—”；紫气没有实测黄经。
    std::string longitude;
    /// 授时历宿度中的入宿度（古度），两位小数。
    std::string mansion_degree;
    /// 本宫全部庙旺状态，按垣、庙、旺、乐、喜、怒的顺序用“·”连接；
    /// 无匹配时为“—”。
    std::string dignity;
    /// 命盘环上的黄经位置。紫气没有实测黄经，用所在宿的起点
    /// 加授时历入宿度还原到黄道上。
    double wheel_longitude_deg = 0.0;
};

/// 应用首版的纯视图数据。不依赖 libliui，可在无窗口环境中测试。
struct ChartViewModel {
    explicit ChartViewModel(Chart chart_value)
        : chart(std::move(chart_value)) {}

    Chart chart;
    std::array<double, kEarthlyBranchCount> palace_start_longitudes_deg{};
    std::array<double, kMansionCount> mansion_start_longitudes_deg{};
    std::array<BodyRow, kChartBodyCount> rows{};
    std::string title = "七政四余";
    std::string subtitle;
    std::string footer;
    std::string life_palace;
    std::string life_degree;
    std::string self_palace;
    std::string self_degree;
    /// 大限起岁，格式如“起限 15 岁”。
    std::string limit_age;
};

/// 从星历 provider 和排盘请求生成视图数据。
[[nodiscard]] std::expected<ChartViewModel, std::string>
make_chart_view_model(const EphemerisProvider& provider,
                      const ChartRequest& request);

}  // namespace qizheng::app
