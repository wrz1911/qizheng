#include "view_model.hpp"

#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>

namespace qizheng::app {
namespace {

[[nodiscard]] std::string fixed(double value, int precision) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(precision) << value;
    return out.str();
}

[[nodiscard]] double normalize_degrees(double degrees) noexcept {
    double normalized = std::fmod(degrees, 360.0);
    if (normalized < 0.0) {
        normalized += 360.0;
    }
    return normalized;
}

[[nodiscard]] std::string node_name(std::string_view name) {
    return std::string{name};
}

[[nodiscard]] std::string self_model_label(SelfPalaceModel model) {
    switch (model) {
        case SelfPalaceModel::Moon: return "太阴为身";
        case SelfPalaceModel::HourToYou: return "生时逆酉";
    }
    return "未知";
}

[[nodiscard]] std::string dignity_text(const DignitySet& set) {
    std::string result;
    for (std::size_t index = 0; index < kDignityStateCount; ++index) {
        const auto state = static_cast<DignityState>(index);
        if (!set.contains(state)) {
            continue;
        }
        if (!result.empty()) {
            result += "·";
        }
        result += dignity_name(state);
    }
    return result.empty() ? "—" : result;
}

}  // namespace

std::expected<ChartViewModel, std::string>
make_chart_view_model(const EphemerisProvider& provider,
                      const ChartRequest& request) {
    auto chart = build_chart(provider, request);
    if (!chart) {
        return std::unexpected("chart: " + chart.error());
    }
    auto palaces =
        palace_start_longitudes_deg(request.jd_tdb, request.options.mansion);
    if (!palaces) {
        return std::unexpected("palace starts: " + palaces.error());
    }
    auto mansions =
        mansion_start_longitudes_deg(request.jd_tdb, request.options.mansion);
    if (!mansions) {
        return std::unexpected("mansion starts: " + mansions.error());
    }

    ChartViewModel view{std::move(*chart)};
    view.palace_start_longitudes_deg = *palaces;
    view.mansion_start_longitudes_deg = *mansions;
    view.subtitle =
        "命盘 · 时支 " + node_name(branch_name(request.hour_branch));
    const std::string jidu_label =
        request.options.jidu_model == JiduModel::TrueNode ? "真交点"
                                                          : "平均交点";
    view.footer = "TDB " + fixed(request.jd_tdb, 3) + " · UT1 " +
                  fixed(request.jd_ut1, 3) + " · 计都 " + jidu_label +
                  " · 身法 " +
                  self_model_label(request.options.self_palace_model);
    view.life_palace =
        "命宫 " + node_name(branch_name(view.chart.life.palace));
    view.life_degree =
        "命度 " +
        node_name(mansion_name(view.chart.life.position.mansion)) + " " +
        fixed(view.chart.life.position.ancient_degree, 2) + " 古度";
    view.self_palace =
        "身宫 " + node_name(branch_name(view.chart.self.palace));
    view.self_degree =
        "身度 " +
        node_name(mansion_name(view.chart.self.position.mansion)) + " " +
        fixed(view.chart.self.position.ancient_degree, 2) + " 古度";
    view.limit_age =
        "起限 " + std::to_string(view.chart.limit.first_age) + " 岁";

    for (std::size_t index = 0; index < kChartBodyCount; ++index) {
        const auto& position = view.chart.bodies[index];
        BodyRow& row = view.rows[index];
        row.body = position.body;
        row.name = node_name(chart_body_name(position.body));
        row.house = node_name(house_name(position.house));
        row.branch = node_name(branch_name(position.palace));
        row.mansion = node_name(mansion_name(position.mansion.mansion));
        row.mansion_degree = fixed(position.mansion.ancient_degree, 2);
        row.dignity = dignity_text(position.dignities);
        if (position.ecliptic_longitude_deg) {
            const double longitude =
                normalize_degrees(*position.ecliptic_longitude_deg);
            row.longitude = fixed(longitude, 2) + "°";
            row.wheel_longitude_deg = longitude;
        } else {
            row.longitude = "—";
            row.wheel_longitude_deg = normalize_degrees(
                view.mansion_start_longitudes_deg[static_cast<std::size_t>(
                    position.mansion.mansion)] +
                position.mansion.degree);
        }
    }
    return view;
}

}  // namespace qizheng::app
