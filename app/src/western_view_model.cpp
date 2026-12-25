#include "western_view_model.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>

#include "time_input.hpp"

namespace qizheng::app {
namespace {

constexpr std::array<std::string_view, western::kBodyCount> kBodyNames = {
    "太阳", "月亮", "水星", "金星", "火星",
    "木星", "土星", "天王星", "海王星", "冥王星",
};

constexpr std::array<std::string_view, western::kBodyCount> kBodyShortNames =
    {
        "日", "月", "水", "金", "火",
        "木", "土", "天", "海", "冥",
};

[[nodiscard]] std::string fixed(double value, int precision) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(precision) << value;
    return out.str();
}

[[nodiscard]] std::string sign_degree_text(double longitude_deg) {
    const auto position = western::zodiac_position(longitude_deg);
    if (!position) {
        return "—";
    }
    int total_minutes = static_cast<int>(
        std::floor(position->degree_in_sign * 60.0 + 1e-9));
    total_minutes = std::clamp(total_minutes, 0, 1799);
    const int degrees = total_minutes / 60;
    const int minutes = total_minutes % 60;
    std::string text{western::zodiac_sign_name(position->sign)};
    text += ' ';
    text += std::to_string(degrees);
    text += "°";
    if (minutes < 10) {
        text += '0';
    }
    text += std::to_string(minutes);
    text += "′";
    return text;
}

[[nodiscard]] std::string latitude_text(double latitude_deg) {
    return std::string{latitude_deg < 0.0 ? "南纬 " : "北纬 "} +
           fixed(std::fabs(latitude_deg), 4) + "°";
}

[[nodiscard]] std::string longitude_text(double longitude_deg) {
    return std::string{longitude_deg < 0.0 ? "西经 " : "东经 "} +
           fixed(std::fabs(longitude_deg), 4) + "°";
}

[[nodiscard]] std::string_view house_system_name(
    western::HouseSystem system) noexcept {
    switch (system) {
        case western::HouseSystem::Placidus: return "Placidus";
        case western::HouseSystem::WholeSign: return "整宫制";
    }
    return "未知";
}

[[nodiscard]] std::string speed_text(const western::BodyPosition& body) {
    std::string text{body.retrograde ? "逆 " : "顺 "};
    text += fixed(std::fabs(body.longitude_speed_deg_per_day), 2);
    text += "°/日";
    return text;
}

}  // namespace

std::expected<WesternViewModel, std::string> make_western_view_model(
    const EphemerisProvider& provider,
    const western::ChartRequest& request) {
    auto chart = western::build_chart(provider, request);
    if (!chart) {
        return std::unexpected(chart.error());
    }
    WesternViewModel view{std::move(*chart)};
    view.title = "西洋占星";
    view.house_system =
        std::string{house_system_name(request.options.house_system)};
    view.subtitle = "本命盘 · " + view.house_system;
    view.location_subtitle = latitude_text(request.location.latitude_deg) +
                             " · " +
                             longitude_text(request.location.longitude_deg);
    view.footer = "TDB " + fixed(request.jd_tdb, 3) + " · UT1 " +
                  fixed(request.jd_ut1, 3) + " · TT " +
                  fixed(request.jd_tt, 3);

    view.ascendant = sign_degree_text(view.chart.angles.ascendant_deg);
    view.midheaven = sign_degree_text(view.chart.angles.midheaven_deg);

    for (std::size_t index = 0; index < western::kBodyCount; ++index) {
        const western::BodyPosition& position = view.chart.bodies[index];
        WesternBodyRow& row = view.bodies[index];
        row.body = position.body;
        row.name = std::string{kBodyNames[index]};
        row.short_name = std::string{kBodyShortNames[index]};
        row.sign_degree = sign_degree_text(position.ecliptic.longitude_deg);
        row.house = std::to_string(position.house) + "宫";
        row.speed = speed_text(position);
        row.retrograde = position.retrograde;
        row.wheel_longitude_deg = position.ecliptic.longitude_deg;
    }

    for (std::size_t index = 0; index < western::kHouseCount; ++index) {
        WesternRow& row = view.houses[index];
        row.label = std::to_string(index + 1) + "宫";
        row.value = sign_degree_text(
            view.chart.houses.cusp_longitudes_deg[index]);
    }

    view.aspects.reserve(view.chart.aspects.size());
    // 相位双方在 body 顺序中的下标由显式查找得到，避免依赖枚举值。
    for (const western::Aspect& aspect : view.chart.aspects) {
        const auto first = std::find(western::kBodyOrder.begin(),
                                     western::kBodyOrder.end(),
                                     aspect.first);
        const auto second = std::find(western::kBodyOrder.begin(),
                                      western::kBodyOrder.end(),
                                      aspect.second);
        if (first == western::kBodyOrder.end() ||
            second == western::kBodyOrder.end()) {
            return std::unexpected("aspect body is not in kBodyOrder");
        }
        const std::size_t first_index =
            static_cast<std::size_t>(first - western::kBodyOrder.begin());
        const std::size_t second_index =
            static_cast<std::size_t>(second - western::kBodyOrder.begin());
        WesternAspectRow row;
        row.text = std::string{kBodyShortNames[first_index]} +
                   std::string{kBodyShortNames[second_index]} + " " +
                   std::string{western::aspect_name(aspect.kind)} + " " +
                   fixed(aspect.separation_deg, 1) + "°/" +
                   fixed(aspect.orb_deg, 1) + "°";
        view.aspects.push_back(std::move(row));
    }
    return view;
}

std::expected<WesternViewModel, std::string>
make_western_return_view_model(const EphemerisProvider& provider,
                               const western::ChartRequest& natal_request,
                               western::ReturnBody body,
                               std::optional<double> target_jd_tdb) {
    const Body astro_body =
        body == western::ReturnBody::Sun ? Body::Sun : Body::Moon;
    const auto natal_body = provider.apparent_geocentric_ecliptic(
        astro_body, natal_request.jd_tdb);
    if (!natal_body) {
        return std::unexpected(
            std::string(qizheng::body_name(astro_body)) +
            " natal position: " + natal_body.error());
    }
    if (!std::isfinite(natal_body->longitude_deg)) {
        return std::unexpected(
            std::string(qizheng::body_name(astro_body)) +
            " natal longitude is not finite");
    }
    const double period_days =
        body == western::ReturnBody::Sun ? 365.2422 : 27.321661;
    const double target =
        target_jd_tdb.value_or(natal_request.jd_tdb + period_days);
    if (!std::isfinite(target)) {
        return std::unexpected("return target must be finite");
    }
    const double search_span = target_jd_tdb ? 30.0 : 3.0;
    const auto moment = western::find_return(
        provider, body, natal_body->longitude_deg, target,
        search_span);
    if (!moment) {
        return std::unexpected(moment.error());
    }
    const auto return_tt = tt_jd_from_tdb(moment->jd_tdb);
    if (!return_tt) {
        return std::unexpected("return TT: " + return_tt.error());
    }
    const auto return_ut1 = ut1_jd_from_tdb(moment->jd_tdb);
    if (!return_ut1) {
        return std::unexpected("return UT1: " + return_ut1.error());
    }
    const auto target_ut1 = ut1_jd_from_tdb(target);
    if (!target_ut1) {
        return std::unexpected("return target UT1: " +
                               target_ut1.error());
    }
    auto view = make_western_view_model(
        provider,
        western::ChartRequest{moment->jd_tdb, *return_ut1, *return_tt,
                              natal_request.location,
                              natal_request.options});
    if (!view) {
        return std::unexpected("return chart: " + view.error());
    }
    const auto natal_civil =
        qizheng::civil_from_ut1_jd(natal_request.jd_ut1);
    const auto return_civil =
        qizheng::civil_from_ut1_jd(*return_ut1);
    const auto target_civil =
        qizheng::civil_from_ut1_jd(*target_ut1);
    if (!natal_civil || !return_civil || !target_civil) {
        return std::unexpected("return civil time conversion failed");
    }
    view->title =
        body == western::ReturnBody::Sun ? "太阳返照" : "太阴返照";
    view->subtitle = "返照盘 · " + view->house_system;
    view->return_rows = {
        WesternRow{"本命",
                   "UT1 " + format_civil_time(*natal_civil)},
        WesternRow{"返照",
                   "UT1 " + format_civil_time(*return_civil)},
        WesternRow{"目标",
                   "UT1 " + format_civil_time(*target_civil)},
        WesternRow{"相差", fixed(moment->delta_days, 3) + " 天"},
    };
    if (!target_jd_tdb) {
        view->return_rows.push_back(
            WesternRow{"说明", "目标留空，取下一返照"});
    }
    return view;
}

}  // namespace qizheng::app
