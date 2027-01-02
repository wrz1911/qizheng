#include "western_view_model.hpp"
#include "qizheng/planetary_hours.hpp"
#include "qizheng/time.hpp"
#include "qizheng/western_keys.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>

#include "time_input.hpp"
#include "qizheng/ayanamsa.hpp"
#include "qizheng/western_stars.hpp"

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

[[nodiscard]] std::string_view body_display_name(
    Body body) noexcept {
    const auto found = std::find(
        western::kBodyOrder.begin(),
        western::kBodyOrder.end(), body);
    if (found == western::kBodyOrder.end()) {
        return {};
    }
    return kBodyNames[static_cast<std::size_t>(
        found - western::kBodyOrder.begin())];
}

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
        case western::HouseSystem::Porphyry: return "Porphyry";
        case western::HouseSystem::Equal: return "Equal";
        case western::HouseSystem::Alcabitius: return "Alcabitius";
        case western::HouseSystem::Campanus: return "Campanus";
        case western::HouseSystem::Regiomontanus:
            return "Regiomontanus";
        case western::HouseSystem::Koch: return "Koch";
        case western::HouseSystem::EqualMC: return "Equal(MC)";
        case western::HouseSystem::Morinus: return "Morinus";
        case western::HouseSystem::Topocentric: return "Topocentric";
        case western::HouseSystem::Vehlow: return "Vehlow";
        case western::HouseSystem::Meridian: return "Meridian";
        case western::HouseSystem::PullenSD: return "Pullen SD";
        case western::HouseSystem::PullenSR: return "Pullen SR";
        case western::HouseSystem::Sripati: return "Sripati";
        case western::HouseSystem::Krusinski: return "Krusinski";
        case western::HouseSystem::SavardA: return "Savard-A";
        case western::HouseSystem::Carter:
            return "Carter Poli-Equatorial";
        case western::HouseSystem::Apc:
            return "APC";
        case western::HouseSystem::NaturalGradient:
            return "Natural Gradient";
        case western::HouseSystem::Horizontal:
            return "Horizontal";
        case western::HouseSystem::SunshineTreindl:
            return "Sunshine (Treindl)";
        case western::HouseSystem::SunshineMakransky:
            return "Sunshine (Makransky)";
    }
    return "未知";
}

[[nodiscard]] std::string speed_text(bool retrograde, double speed) {
    std::string text{retrograde ? "逆 " : "顺 "};
    text += fixed(std::fabs(speed), 2);
    text += "°/日";
    return text;
}

[[nodiscard]] WesternBodyRow make_body_row(
    std::size_t index, Body body, double longitude_deg,
    std::uint8_t house, double speed, bool retrograde) {
    WesternBodyRow row;
    row.body = body;
    row.name = std::string{kBodyNames[index]};
    row.short_name = std::string{kBodyShortNames[index]};
    row.sign_degree = sign_degree_text(longitude_deg);
    row.house = std::to_string(house) + "宫";
    row.speed = speed_text(retrograde, speed);
    row.retrograde = retrograde;
    row.wheel_longitude_deg = longitude_deg;
    return row;
}

[[nodiscard]] std::expected<WesternAspectRow, std::string>
make_aspect_row(const western::Aspect& aspect) {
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
    return row;
}

[[nodiscard]] bool relationship_aspect_matches(
    const RelationshipFilter& filter,
    const western::RelationshipAspect& aspect) noexcept {
    if (filter.body &&
        aspect.base_body != *filter.body &&
        aspect.partner_body != *filter.body) {
        return false;
    }
    switch (filter.aspect_group) {
        case RelationshipAspectGroup::All:
            return true;
        case RelationshipAspectGroup::Hard:
            return aspect.kind == western::AspectKind::Conjunction ||
                   aspect.kind == western::AspectKind::Opposition ||
                   aspect.kind == western::AspectKind::Square;
        case RelationshipAspectGroup::Soft:
            return aspect.kind == western::AspectKind::Sextile ||
                   aspect.kind == western::AspectKind::Trine;
    }
    return true;
}

[[nodiscard]] std::string relationship_filter_label(
    const RelationshipFilter& filter) {
    std::string label;
    if (filter.aspect_group == RelationshipAspectGroup::Hard) {
        label = "合冲刑";
    } else if (filter.aspect_group == RelationshipAspectGroup::Soft) {
        label = "六合拱";
    }
    if (filter.body) {
        const auto found =
            std::find(western::kBodyOrder.begin(),
                      western::kBodyOrder.end(), *filter.body);
        if (found != western::kBodyOrder.end()) {
            if (!label.empty()) {
                label += " · ";
            }
            label += kBodyShortNames[static_cast<std::size_t>(
                found - western::kBodyOrder.begin())];
        }
    }
    return label;
}

}  // namespace

WesternViewModel::WesternViewModel(western::Chart chart_value)
    : chart(std::move(chart_value)) {
    if (const auto value = western::part_of_fortune(chart); value) {
        fortune_available = true;
        fortune_longitude_deg = *value;
        fortune = sign_degree_text(*value);
    } else {
        fortune = "—";
    }
}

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
        view.bodies[index] = make_body_row(
            index, position.body, position.ecliptic.longitude_deg,
            position.house, position.longitude_speed_deg_per_day,
            position.retrograde);
    }

    for (std::size_t index = 0; index < western::kHouseCount; ++index) {
        WesternRow& row = view.houses[index];
        row.label = std::to_string(index + 1) + "宫";
        row.value = sign_degree_text(
            view.chart.houses.cusp_longitudes_deg[index]);
    }

    view.aspects.reserve(view.chart.aspects.size());
    for (const western::Aspect& aspect : view.chart.aspects) {
        auto row = make_aspect_row(aspect);
        if (!row) {
            return std::unexpected(row.error());
        }
        view.aspects.push_back(std::move(*row));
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

std::expected<WesternViewModel, std::string>
make_western_mundane_chart_view_model(
    const EphemerisProvider& provider,
    const western::ChartRequest& base_request,
    std::optional<WesternTargetMoment> target) {
    const WesternTargetMoment moment =
        target.value_or(WesternTargetMoment{
            base_request.jd_tdb, base_request.jd_ut1,
            base_request.jd_tt});
    if (!std::isfinite(moment.jd_tdb) ||
        !std::isfinite(moment.jd_ut1) ||
        !std::isfinite(moment.jd_tt)) {
        return std::unexpected(
            "mundane chart view: target moment must be finite");
    }
    const western::ChartRequest request{
        moment.jd_tdb, moment.jd_ut1, moment.jd_tt,
        base_request.location, base_request.options};
    auto view = make_western_view_model(provider, request);
    if (!view) {
        return std::unexpected(
            "mundane chart view: " + view.error());
    }
    view->title = "天象单盘";
    view->subtitle = "天象单盘 · " + view->house_system;
    return view;
}

std::expected<WesternViewModel, std::string>
make_western_transit_view_model(
    const EphemerisProvider& provider,
    const western::ChartRequest& natal_request,
    std::optional<WesternTargetMoment> target) {
    const WesternTargetMoment moment =
        target.value_or(WesternTargetMoment{
            natal_request.jd_tdb, natal_request.jd_ut1,
            natal_request.jd_tt});
    if (!std::isfinite(moment.jd_tdb) ||
        !std::isfinite(moment.jd_ut1) ||
        !std::isfinite(moment.jd_tt)) {
        return std::unexpected("transit moment must be finite");
    }
    auto view = make_western_view_model(provider, natal_request);
    if (!view) {
        return std::unexpected("transit natal chart: " + view.error());
    }
    auto transit_chart = western::build_transit_chart(
        provider, view->chart, moment.jd_tdb);
    if (!transit_chart) {
        return std::unexpected("transit chart: " +
                               transit_chart.error());
    }

    view->title = "流年";
    view->subtitle = "流年盘 · " + view->house_system;
    for (std::size_t index = 0; index < western::kBodyCount; ++index) {
        const western::TransitBodyPosition& position =
            transit_chart->bodies[index];
        view->transit_bodies[index] = make_body_row(
            index, position.body, position.ecliptic.longitude_deg,
            position.natal_house, position.longitude_speed_deg_per_day,
            position.retrograde);
    }
    view->transit_aspects.reserve(transit_chart->aspects.size());
    for (const western::TransitAspect& aspect : transit_chart->aspects) {
        const auto transit_body = std::find(
            western::kBodyOrder.begin(), western::kBodyOrder.end(),
            aspect.transit_body);
        const auto natal_body = std::find(
            western::kBodyOrder.begin(), western::kBodyOrder.end(),
            aspect.natal_body);
        if (transit_body == western::kBodyOrder.end() ||
            natal_body == western::kBodyOrder.end()) {
            return std::unexpected(
                "transit aspect body is not in kBodyOrder");
        }
        const std::size_t transit_index = static_cast<std::size_t>(
            transit_body - western::kBodyOrder.begin());
        const std::size_t natal_index = static_cast<std::size_t>(
            natal_body - western::kBodyOrder.begin());
        WesternAspectRow row;
        row.text = "流" +
                   std::string{kBodyShortNames[transit_index]} +
                   "→" +
                   std::string{kBodyShortNames[natal_index]} + " " +
                   std::string{western::aspect_name(aspect.kind)} + " " +
                   fixed(aspect.separation_deg, 1) + "°/" +
                   fixed(aspect.orb_deg, 1) + "°";
        view->transit_aspects.push_back(std::move(row));
    }

    const auto natal_civil =
        qizheng::civil_from_ut1_jd(natal_request.jd_ut1);
    const auto transit_civil =
        qizheng::civil_from_ut1_jd(moment.jd_ut1);
    if (!natal_civil || !transit_civil) {
        return std::unexpected(
            "transit civil time conversion failed");
    }
    const western::ChartRequest own_request{
        moment.jd_tdb, moment.jd_ut1, moment.jd_tt,
        natal_request.location, natal_request.options};
    auto own_view = make_western_view_model(provider, own_request);
    if (!own_view) {
        return std::unexpected(
            "transit own chart: " + own_view.error());
    }
    view->transit_own_ascendant = own_view->ascendant;
    view->transit_own_midheaven = own_view->midheaven;
    view->transit_own_fortune_available = own_view->fortune_available;
    view->transit_own_fortune_longitude_deg =
        own_view->fortune_longitude_deg;
    view->transit_own_fortune = own_view->fortune;
    view->transit_own_houses = own_view->houses;
    for (std::size_t index = 0; index < western::kBodyCount; ++index) {
        view->transit_own_body_houses[index] =
            own_view->chart.bodies[index].house;
    }
    view->transit_own_aspects.reserve(
        own_view->chart.aspects.size());
    for (const western::Aspect& aspect : own_view->chart.aspects) {
        const auto first = std::find(
            western::kBodyOrder.begin(), western::kBodyOrder.end(),
            aspect.first);
        const auto second = std::find(
            western::kBodyOrder.begin(), western::kBodyOrder.end(),
            aspect.second);
        if (first == western::kBodyOrder.end() ||
            second == western::kBodyOrder.end()) {
            return std::unexpected(
                "transit own aspect body is not in kBodyOrder");
        }
        const std::size_t first_index =
            static_cast<std::size_t>(first - western::kBodyOrder.begin());
        const std::size_t second_index =
            static_cast<std::size_t>(second - western::kBodyOrder.begin());
        WesternAspectRow row;
        row.text = "流" +
                   std::string{kBodyShortNames[first_index]} +
                   "→流" +
                   std::string{kBodyShortNames[second_index]} + " " +
                   std::string{western::aspect_name(aspect.kind)} +
                   " " + fixed(aspect.separation_deg, 1) + "°/" +
                   fixed(aspect.orb_deg, 1) + "°";
        view->transit_own_aspects.push_back(std::move(row));
    }
    view->transit_rows = {
        WesternRow{"本命", "UT1 " + format_civil_time(*natal_civil)},
        WesternRow{"流年", "UT1 " + format_civil_time(*transit_civil)},
        WesternRow{"流年上升", view->transit_own_ascendant},
        WesternRow{"流年中天", view->transit_own_midheaven},
    };
    if (view->transit_own_fortune_available) {
        view->transit_rows.push_back(
            WesternRow{"流年福点", view->transit_own_fortune});
    }
    if (!target) {
        view->transit_rows.push_back(
            WesternRow{"说明", "目标时刻留空，取星盘时刻"});
    }
    view->footer =
        "本命 TDB " + fixed(natal_request.jd_tdb, 3) + " · UT1 " +
        fixed(natal_request.jd_ut1, 3) + " · TT " +
        fixed(natal_request.jd_tt, 3) + " · 流年 TDB " +
        fixed(moment.jd_tdb, 3) + " · UT1 " +
        fixed(moment.jd_ut1, 3) + " · TT " +
        fixed(moment.jd_tt, 3);
    view->transit = std::move(*transit_chart);
    return view;
}

std::expected<WesternViewModel, std::string>
make_western_progression_view_model(
    const EphemerisProvider& provider,
    const western::ChartRequest& natal_request,
    std::optional<WesternTargetMoment> target,
    bool allow_converse) {
    const WesternTargetMoment target_moment =
        target.value_or(WesternTargetMoment{
            natal_request.jd_tdb, natal_request.jd_ut1,
            natal_request.jd_tt});
    if (!std::isfinite(target_moment.jd_tdb) ||
        !std::isfinite(target_moment.jd_ut1) ||
        !std::isfinite(target_moment.jd_tt)) {
        return std::unexpected(
            "progression target moment must be finite");
    }
    western::SecondaryProgressionOptions progression_options;
    progression_options.allow_converse = allow_converse;
    const auto progression =
        western::secondary_progression_moment(
            natal_request.jd_tdb, target_moment.jd_tdb,
            progression_options);
    if (!progression) {
        return std::unexpected(
            "secondary progression: " + progression.error());
    }
    double progressed_ut1 = 0.0;
    double progressed_tt = 0.0;
    if (progression->age_years == 0.0) {
        progressed_ut1 = natal_request.jd_ut1;
        progressed_tt = natal_request.jd_tt;
    } else {
        const auto derived_ut1 = qizheng::ut1_jd_from_tdb(
            progression->progressed_jd_tdb);
        if (!derived_ut1) {
            return std::unexpected(
                "progression UT1: " + derived_ut1.error());
        }
        const auto derived_tt = qizheng::tt_jd_from_tdb(
            progression->progressed_jd_tdb);
        if (!derived_tt) {
            return std::unexpected(
                "progression TT: " + derived_tt.error());
        }
        progressed_ut1 = *derived_ut1;
        progressed_tt = *derived_tt;
    }
    auto view = make_western_view_model(
        provider,
        western::ChartRequest{
            progression->progressed_jd_tdb, progressed_ut1,
            progressed_tt, natal_request.location, natal_request.options});
    if (!view) {
        return std::unexpected(
            "progression chart: " + view.error());
    }
    auto natal_view =
        make_western_view_model(provider, natal_request);
    if (!natal_view) {
        return std::unexpected(
            "progression natal chart: " + natal_view.error());
    }
    view->progression_natal_bodies = natal_view->bodies;
    view->progression_natal_fortune_available =
        natal_view->fortune_available;
    view->progression_natal_fortune_longitude_deg =
        natal_view->fortune_longitude_deg;
    view->progression_natal_fortune = natal_view->fortune;
    western::RelationshipOptions cross_options;
    cross_options.aspect_orbs =
        natal_request.options.aspect_orbs;
    const auto cross = western::build_relationship_chart(
        view->chart, natal_view->chart, cross_options);
    if (!cross) {
        return std::unexpected(
            "progression cross aspects: " + cross.error());
    }
    view->progression_cross_aspects.reserve(
        cross->aspects.size());
    view->progression_lines.reserve(cross->aspects.size());
    for (const western::RelationshipAspect& aspect :
         cross->aspects) {
        const auto progressed = std::find(
            western::kBodyOrder.begin(), western::kBodyOrder.end(),
            aspect.base_body);
        const auto natal = std::find(
            western::kBodyOrder.begin(), western::kBodyOrder.end(),
            aspect.partner_body);
        if (progressed == western::kBodyOrder.end() ||
            natal == western::kBodyOrder.end()) {
            return std::unexpected(
                "progression cross aspect body is not in kBodyOrder");
        }
        const std::size_t progressed_index =
            static_cast<std::size_t>(
                progressed - western::kBodyOrder.begin());
        const std::size_t natal_index = static_cast<std::size_t>(
            natal - western::kBodyOrder.begin());
        WesternAspectRow row;
        row.text = "推" +
                   std::string{kBodyShortNames[progressed_index]} +
                   "→" +
                   std::string{kBodyShortNames[natal_index]} + " " +
                   std::string{western::aspect_name(aspect.kind)} +
                   " " + fixed(aspect.separation_deg, 1) + "°/" +
                   fixed(aspect.orb_deg, 1) + "°";
        view->progression_cross_aspects.push_back(std::move(row));
        view->progression_lines.push_back(WesternProgressedLine{
            aspect.base_body, aspect.partner_body, aspect.kind});
    }
    view->title = "推运";
    view->subtitle = "次限推运 · " + view->house_system;

    const auto natal_civil =
        qizheng::civil_from_ut1_jd(natal_request.jd_ut1);
    const auto target_civil =
        qizheng::civil_from_ut1_jd(target_moment.jd_ut1);
    const auto progressed_civil =
        qizheng::civil_from_ut1_jd(progressed_ut1);
    if (!natal_civil || !target_civil || !progressed_civil) {
        return std::unexpected(
            "progression civil time conversion failed");
    }
    view->progression_rows = {
        WesternRow{"本命", "UT1 " + format_civil_time(*natal_civil)},
        WesternRow{"目标", "UT1 " + format_civil_time(*target_civil)},
        WesternRow{"推运", "UT1 " + format_civil_time(*progressed_civil)},
        WesternRow{"年龄",
                   fixed(progression->age_years, 3) +
                       (progression->age_years < 0.0
                            ? " 年（逆向）"
                            : " 年")},
    };
    if (view->progression_natal_fortune_available) {
        view->progression_rows.push_back(
            WesternRow{"本命福点", view->progression_natal_fortune});
    }
    if (!target) {
        view->progression_rows.push_back(
            WesternRow{"说明", "目标时刻留空，取星盘时刻"});
    }
    view->footer =
        "本命 TDB " + fixed(natal_request.jd_tdb, 3) + " · 目标 TDB " +
        fixed(target_moment.jd_tdb, 3) + " · 推运 TDB " +
        fixed(progression->progressed_jd_tdb, 3) + " · 推运 UT1 " +
        fixed(progressed_ut1, 3) + " · 推运 TT " +
        fixed(progressed_tt, 3);
    return view;
}

std::expected<WesternViewModel, std::string>
make_western_tertiary_progression_view_model(
    const EphemerisProvider& provider,
    const western::ChartRequest& natal_request,
    std::optional<WesternTargetMoment> target,
    bool allow_converse) {
    const WesternTargetMoment target_moment =
        target.value_or(WesternTargetMoment{
            natal_request.jd_tdb, natal_request.jd_ut1,
            natal_request.jd_tt});
    if (!std::isfinite(target_moment.jd_tdb) ||
        !std::isfinite(target_moment.jd_ut1) ||
        !std::isfinite(target_moment.jd_tt)) {
        return std::unexpected(
            "tertiary progression target moment must be finite");
    }
    western::TertiaryProgressionOptions progression_options;
    progression_options.allow_converse = allow_converse;
    const auto progression =
        western::tertiary_progression_moment(
            natal_request.jd_tdb, target_moment.jd_tdb,
            progression_options);
    if (!progression) {
        return std::unexpected(
            "tertiary progression: " + progression.error());
    }
    double progressed_ut1 = 0.0;
    double progressed_tt = 0.0;
    if (progression->age_months == 0.0) {
        progressed_ut1 = natal_request.jd_ut1;
        progressed_tt = natal_request.jd_tt;
    } else {
        const auto derived_ut1 = qizheng::ut1_jd_from_tdb(
            progression->progressed_jd_tdb);
        if (!derived_ut1) {
            return std::unexpected(
                "tertiary progression UT1: " +
                derived_ut1.error());
        }
        const auto derived_tt = qizheng::tt_jd_from_tdb(
            progression->progressed_jd_tdb);
        if (!derived_tt) {
            return std::unexpected(
                "tertiary progression TT: " +
                derived_tt.error());
        }
        progressed_ut1 = *derived_ut1;
        progressed_tt = *derived_tt;
    }
    auto view = make_western_view_model(
        provider,
        western::ChartRequest{
            progression->progressed_jd_tdb, progressed_ut1,
            progressed_tt, natal_request.location,
            natal_request.options});
    if (!view) {
        return std::unexpected(
            "tertiary progression chart: " + view.error());
    }
    auto natal_view =
        make_western_view_model(provider, natal_request);
    if (!natal_view) {
        return std::unexpected(
            "tertiary progression natal chart: " +
            natal_view.error());
    }
    view->progression_natal_bodies = natal_view->bodies;
    view->progression_natal_fortune_available =
        natal_view->fortune_available;
    view->progression_natal_fortune_longitude_deg =
        natal_view->fortune_longitude_deg;
    view->progression_natal_fortune = natal_view->fortune;
    western::RelationshipOptions cross_options;
    cross_options.aspect_orbs =
        natal_request.options.aspect_orbs;
    const auto cross = western::build_relationship_chart(
        view->chart, natal_view->chart, cross_options);
    if (!cross) {
        return std::unexpected(
            "tertiary progression cross aspects: " +
            cross.error());
    }
    view->progression_cross_aspects.reserve(
        cross->aspects.size());
    view->progression_lines.reserve(cross->aspects.size());
    for (const western::RelationshipAspect& aspect :
         cross->aspects) {
        const auto progressed = std::find(
            western::kBodyOrder.begin(),
            western::kBodyOrder.end(),
            aspect.base_body);
        const auto natal = std::find(
            western::kBodyOrder.begin(),
            western::kBodyOrder.end(),
            aspect.partner_body);
        if (progressed == western::kBodyOrder.end() ||
            natal == western::kBodyOrder.end()) {
            return std::unexpected(
                "tertiary progression cross aspect body is not "
                "in kBodyOrder");
        }
        const std::size_t progressed_index =
            static_cast<std::size_t>(
                progressed - western::kBodyOrder.begin());
        const std::size_t natal_index =
            static_cast<std::size_t>(
                natal - western::kBodyOrder.begin());
        WesternAspectRow row;
        row.text =
            "三" +
            std::string{kBodyShortNames[progressed_index]} +
            "→" +
            std::string{kBodyShortNames[natal_index]} + " " +
            std::string{western::aspect_name(aspect.kind)} + " " +
            fixed(aspect.separation_deg, 1) + "°/" +
            fixed(aspect.orb_deg, 1) + "°";
        view->progression_cross_aspects.push_back(
            std::move(row));
        view->progression_lines.push_back(
            WesternProgressedLine{
                aspect.base_body, aspect.partner_body,
                aspect.kind});
    }
    view->title = "三限推运";
    view->subtitle = "三限推运 T I · " + view->house_system;

    const auto natal_civil =
        qizheng::civil_from_ut1_jd(natal_request.jd_ut1);
    const auto target_civil =
        qizheng::civil_from_ut1_jd(target_moment.jd_ut1);
    const auto progressed_civil =
        qizheng::civil_from_ut1_jd(progressed_ut1);
    if (!natal_civil || !target_civil ||
        !progressed_civil) {
        return std::unexpected(
            "tertiary progression civil time conversion "
            "failed");
    }
    view->progression_rows = {
        WesternRow{"本命",
                   "UT1 " + format_civil_time(*natal_civil)},
        WesternRow{"目标",
                   "UT1 " + format_civil_time(*target_civil)},
        WesternRow{"推运",
                   "UT1 " +
                       format_civil_time(*progressed_civil)},
        WesternRow{"月数",
                   fixed(progression->age_months, 3) +
                       (progression->age_months < 0.0
                            ? " 月（逆向）"
                            : " 月")},
    };
    if (view->progression_natal_fortune_available) {
        view->progression_rows.push_back(
            WesternRow{"本命福点",
                       view->progression_natal_fortune});
    }
    if (!target) {
        view->progression_rows.push_back(
            WesternRow{"说明",
                       "目标时刻留空，取星盘时刻"});
    }
    view->footer =
        "本命 TDB " + fixed(natal_request.jd_tdb, 3) +
        " · 目标 TDB " + fixed(target_moment.jd_tdb, 3) +
        " · 推运 TDB " +
        fixed(progression->progressed_jd_tdb, 3) +
        " · 推运 UT1 " + fixed(progressed_ut1, 3) +
        " · 推运 TT " + fixed(progressed_tt, 3);
    return view;
}

std::expected<WesternViewModel, std::string>
make_western_tertiary_ii_progression_view_model(
    const EphemerisProvider& provider,
    const western::ChartRequest& natal_request,
    std::optional<WesternTargetMoment> target,
    bool allow_converse) {
    const WesternTargetMoment target_moment =
        target.value_or(WesternTargetMoment{
            natal_request.jd_tdb, natal_request.jd_ut1,
            natal_request.jd_tt});
    if (!std::isfinite(target_moment.jd_tdb) ||
        !std::isfinite(target_moment.jd_ut1) ||
        !std::isfinite(target_moment.jd_tt)) {
        return std::unexpected(
            "tertiary ii progression target moment must be finite");
    }
    western::TertiaryIIProgressionOptions progression_options;
    progression_options.allow_converse = allow_converse;
    const auto progression =
        western::tertiary_ii_progression_moment(
            natal_request.jd_tdb, target_moment.jd_tdb,
            progression_options);
    if (!progression) {
        return std::unexpected(
            "tertiary ii progression: " + progression.error());
    }
    double progressed_ut1 = 0.0;
    double progressed_tt = 0.0;
    if (progression->age_years == 0.0) {
        progressed_ut1 = natal_request.jd_ut1;
        progressed_tt = natal_request.jd_tt;
    } else {
        const auto derived_ut1 = qizheng::ut1_jd_from_tdb(
            progression->progressed_jd_tdb);
        if (!derived_ut1) {
            return std::unexpected(
                "tertiary ii progression UT1: " +
                derived_ut1.error());
        }
        const auto derived_tt = qizheng::tt_jd_from_tdb(
            progression->progressed_jd_tdb);
        if (!derived_tt) {
            return std::unexpected(
                "tertiary ii progression TT: " +
                derived_tt.error());
        }
        progressed_ut1 = *derived_ut1;
        progressed_tt = *derived_tt;
    }
    auto view = make_western_view_model(
        provider,
        western::ChartRequest{
            progression->progressed_jd_tdb, progressed_ut1,
            progressed_tt, natal_request.location,
            natal_request.options});
    if (!view) {
        return std::unexpected(
            "tertiary ii progression chart: " + view.error());
    }
    auto natal_view =
        make_western_view_model(provider, natal_request);
    if (!natal_view) {
        return std::unexpected(
            "tertiary ii progression natal chart: " +
            natal_view.error());
    }
    view->progression_natal_bodies = natal_view->bodies;
    view->progression_natal_fortune_available =
        natal_view->fortune_available;
    view->progression_natal_fortune_longitude_deg =
        natal_view->fortune_longitude_deg;
    view->progression_natal_fortune = natal_view->fortune;
    western::RelationshipOptions cross_options;
    cross_options.aspect_orbs =
        natal_request.options.aspect_orbs;
    const auto cross = western::build_relationship_chart(
        view->chart, natal_view->chart, cross_options);
    if (!cross) {
        return std::unexpected(
            "tertiary ii progression cross aspects: " +
            cross.error());
    }
    view->progression_cross_aspects.reserve(
        cross->aspects.size());
    view->progression_lines.reserve(cross->aspects.size());
    for (const western::RelationshipAspect& aspect :
         cross->aspects) {
        const auto progressed = std::find(
            western::kBodyOrder.begin(),
            western::kBodyOrder.end(),
            aspect.base_body);
        const auto natal = std::find(
            western::kBodyOrder.begin(),
            western::kBodyOrder.end(),
            aspect.partner_body);
        if (progressed == western::kBodyOrder.end() ||
            natal == western::kBodyOrder.end()) {
            return std::unexpected(
                "tertiary ii progression cross aspect body is not "
                "in kBodyOrder");
        }
        const std::size_t progressed_index =
            static_cast<std::size_t>(
                progressed - western::kBodyOrder.begin());
        const std::size_t natal_index =
            static_cast<std::size_t>(
                natal - western::kBodyOrder.begin());
        WesternAspectRow row;
        row.text =
            "三" +
            std::string{kBodyShortNames[progressed_index]} +
            "→" +
            std::string{kBodyShortNames[natal_index]} + " " +
            std::string{western::aspect_name(aspect.kind)} + " " +
            fixed(aspect.separation_deg, 1) + "°/" +
            fixed(aspect.orb_deg, 1) + "°";
        view->progression_cross_aspects.push_back(
            std::move(row));
        view->progression_lines.push_back(
            WesternProgressedLine{
                aspect.base_body, aspect.partner_body,
                aspect.kind});
    }
    view->title = "三限推运";
    view->subtitle = "三限推运 T II/minor · " + view->house_system;

    const auto natal_civil =
        qizheng::civil_from_ut1_jd(natal_request.jd_ut1);
    const auto target_civil =
        qizheng::civil_from_ut1_jd(target_moment.jd_ut1);
    const auto progressed_civil =
        qizheng::civil_from_ut1_jd(progressed_ut1);
    if (!natal_civil || !target_civil ||
        !progressed_civil) {
        return std::unexpected(
            "tertiary ii progression civil time conversion "
            "failed");
    }
    view->progression_rows = {
        WesternRow{"本命",
                   "UT1 " + format_civil_time(*natal_civil)},
        WesternRow{"目标",
                   "UT1 " + format_civil_time(*target_civil)},
        WesternRow{"推运",
                   "UT1 " +
                       format_civil_time(*progressed_civil)},
        WesternRow{"年数",
                   fixed(progression->age_years, 3) +
                       (progression->age_years < 0.0
                            ? " 年（逆向）"
                            : " 年")},
    };
    if (view->progression_natal_fortune_available) {
        view->progression_rows.push_back(
            WesternRow{"本命福点",
                       view->progression_natal_fortune});
    }
    if (!target) {
        view->progression_rows.push_back(
            WesternRow{"说明",
                       "目标时刻留空，取星盘时刻"});
    }
    view->footer =
        "本命 TDB " + fixed(natal_request.jd_tdb, 3) +
        " · 目标 TDB " + fixed(target_moment.jd_tdb, 3) +
        " · 推运 TDB " +
        fixed(progression->progressed_jd_tdb, 3) +
        " · 推运 UT1 " + fixed(progressed_ut1, 3) +
        " · 推运 TT " + fixed(progressed_tt, 3);
    return view;
}

std::expected<WesternViewModel, std::string>
make_western_solar_arc_view_model(
    const EphemerisProvider& provider,
    const western::ChartRequest& natal_request,
    std::optional<WesternTargetMoment> target) {
    const WesternTargetMoment moment =
        target.value_or(WesternTargetMoment{
            natal_request.jd_tdb, natal_request.jd_ut1,
            natal_request.jd_tt});
    if (!std::isfinite(moment.jd_tdb) ||
        !std::isfinite(moment.jd_ut1) ||
        !std::isfinite(moment.jd_tt)) {
        return std::unexpected("solar arc moment must be finite");
    }
    auto natal_view =
        make_western_view_model(provider, natal_request);
    if (!natal_view) {
        return std::unexpected("solar arc natal chart: " +
                               natal_view.error());
    }
    const auto solar_arc = western::build_solar_arc_chart(
        provider, natal_view->chart, moment.jd_tdb);
    if (!solar_arc) {
        return std::unexpected("solar arc: " +
                               solar_arc.error());
    }
    WesternViewModel view = std::move(*natal_view);
    view.title = "太阳弧角";
    view.subtitle = "太阳弧方向 · " + view.house_system;
    view.solar_arc_deg = solar_arc->arc_deg;
    for (std::size_t index = 0;
         index < western::kBodyCount; ++index) {
        const western::SolarArcBodyPosition& position =
            solar_arc->bodies[index];
        view.solar_arc_bodies[index] = make_body_row(
            index, position.body, position.longitude_deg,
            position.natal_house, 0.0, false);
        view.solar_arc_bodies[index].speed = "—";
        view.solar_arc_bodies[index].retrograde = false;
    }
    view.solar_arc_aspects.reserve(solar_arc->aspects.size());
    view.solar_arc_lines.reserve(solar_arc->aspects.size());
    for (const western::SolarArcAspect& aspect :
         solar_arc->aspects) {
        const auto directed = std::find(
            western::kBodyOrder.begin(), western::kBodyOrder.end(),
            aspect.directed_body);
        const auto natal = std::find(
            western::kBodyOrder.begin(), western::kBodyOrder.end(),
            aspect.natal_body);
        if (directed == western::kBodyOrder.end() ||
            natal == western::kBodyOrder.end()) {
            return std::unexpected(
                "solar arc aspect body is not in kBodyOrder");
        }
        const std::size_t directed_index =
            static_cast<std::size_t>(
                directed - western::kBodyOrder.begin());
        const std::size_t natal_index = static_cast<std::size_t>(
            natal - western::kBodyOrder.begin());
        WesternAspectRow row;
        row.text = "弧" +
                   std::string{kBodyShortNames[directed_index]} +
                   "→" +
                   std::string{kBodyShortNames[natal_index]} + " " +
                   std::string{western::aspect_name(aspect.kind)} +
                   " " + fixed(aspect.separation_deg, 1) + "°/" +
                   fixed(aspect.orb_deg, 1) + "°";
        view.solar_arc_aspects.push_back(std::move(row));
        view.solar_arc_lines.push_back(WesternSolarArcLine{
            aspect.directed_body, aspect.natal_body, aspect.kind});
    }

    const auto natal_civil =
        qizheng::civil_from_ut1_jd(natal_request.jd_ut1);
    const auto target_civil =
        qizheng::civil_from_ut1_jd(moment.jd_ut1);
    if (!natal_civil || !target_civil) {
        return std::unexpected(
            "solar arc civil time conversion failed");
    }
    double progressed_ut1 = 0.0;
    double progressed_tt = 0.0;
    if (solar_arc->moment.age_years == 0.0) {
        progressed_ut1 = natal_request.jd_ut1;
        progressed_tt = natal_request.jd_tt;
    } else {
        const auto derived_ut1 = qizheng::ut1_jd_from_tdb(
            solar_arc->moment.progressed_jd_tdb);
        if (!derived_ut1) {
            return std::unexpected(
                "solar arc UT1: " + derived_ut1.error());
        }
        const auto derived_tt = qizheng::tt_jd_from_tdb(
            solar_arc->moment.progressed_jd_tdb);
        if (!derived_tt) {
            return std::unexpected(
                "solar arc TT: " + derived_tt.error());
        }
        progressed_ut1 = *derived_ut1;
        progressed_tt = *derived_tt;
    }
    const auto progressed_civil =
        qizheng::civil_from_ut1_jd(progressed_ut1);
    if (!progressed_civil) {
        return std::unexpected(
            "solar arc progressed civil time conversion failed");
    }
    view.solar_arc_rows = {
        WesternRow{"本命", "UT1 " + format_civil_time(*natal_civil)},
        WesternRow{"目标", "UT1 " + format_civil_time(*target_civil)},
        WesternRow{"推进", "UT1 " + format_civil_time(*progressed_civil)},
        WesternRow{"年龄",
                   fixed(solar_arc->moment.age_years, 3) + " 年"},
        WesternRow{"太阳弧", fixed(solar_arc->arc_deg, 3) + "°"},
    };
    if (!target) {
        view.solar_arc_rows.push_back(
            WesternRow{"说明", "目标时刻留空，取星盘时刻"});
    }
    view.footer =
        "本命 TDB " + fixed(natal_request.jd_tdb, 3) + " · 目标 TDB " +
        fixed(moment.jd_tdb, 3) + " · 推进 TDB " +
        fixed(solar_arc->moment.progressed_jd_tdb, 3) + " · 推进 UT1 " +
        fixed(progressed_ut1, 3) + " · 推进 TT " +
        fixed(progressed_tt, 3);
    return view;
}

std::expected<WesternViewModel, std::string>
make_western_davison_view_model(
    const EphemerisProvider& provider,
    const western::ChartRequest& base_request,
    const western::ChartRequest& partner_request,
    const western::DavisonOptions& options) {
    const auto davison =
        western::build_davison_chart(
            provider,
            western::DavisonBirth{
                base_request.jd_ut1,
                base_request.location},
            western::DavisonBirth{
                partner_request.jd_ut1,
                partner_request.location},
            options);
    if (!davison) {
        return std::unexpected(
            "davison: " + davison.error());
    }
    auto view =
        make_western_view_model(provider, davison->request);
    if (!view) {
        return std::unexpected(
            "davison view: " + view.error());
    }
    const auto base_civil =
        qizheng::civil_from_ut1_jd(base_request.jd_ut1);
    const auto partner_civil =
        qizheng::civil_from_ut1_jd(
            partner_request.jd_ut1);
    if (!base_civil || !partner_civil) {
        return std::unexpected(
            "davison civil time conversion failed");
    }
    view->title = "戴维森盘";
    view->subtitle =
        "戴维森时空盘 · " + view->house_system;
    view->location_subtitle =
        "第一盘 " +
        fixed(base_request.location.latitude_deg, 2) +
        "°," +
        fixed(base_request.location.longitude_deg, 2) +
        "° · 第二盘 " +
        fixed(partner_request.location.latitude_deg, 2) +
        "°," +
        fixed(partner_request.location.longitude_deg, 2) +
        "°";
    view->footer =
        "第一盘 TDB " + fixed(base_request.jd_tdb, 3) +
        " · UT1 " + fixed(base_request.jd_ut1, 3) +
        " · 第二盘 TDB " + fixed(partner_request.jd_tdb, 3) +
        " · UT1 " + fixed(partner_request.jd_ut1, 3);
    view->davison_rows = {
        WesternRow{"第一盘",
                   "UT1 " + format_civil_time(*base_civil)},
        WesternRow{"第二盘",
                   "UT1 " + format_civil_time(*partner_civil)},
        WesternRow{"地点一",
                   latitude_text(
                       base_request.location.latitude_deg) +
                       " · " +
                       longitude_text(
                           base_request.location.longitude_deg)},
        WesternRow{"地点二",
                   latitude_text(
                       partner_request.location.latitude_deg) +
                       " · " +
                       longitude_text(
                           partner_request.location.longitude_deg)},
        WesternRow{"说明", "UT1 时间中点 · 经纬度中点"},
    };
    return view;
}

std::expected<WesternMarksViewModel, std::string>
make_western_marks_view_model(
    const EphemerisProvider& provider,
    const western::ChartRequest& base_request,
    const western::ChartRequest& partner_request,
    const western::DavisonOptions& options) {
    auto base_view =
        make_western_view_model(provider, base_request);
    if (!base_view) {
        return std::unexpected(
            "marks base: " + base_view.error());
    }
    auto partner_view =
        make_western_view_model(provider, partner_request);
    if (!partner_view) {
        return std::unexpected(
            "marks partner: " + partner_view.error());
    }
    const auto relationship =
        western::build_davison_chart(
            provider,
            western::DavisonBirth{
                base_request.jd_ut1,
                base_request.location},
            western::DavisonBirth{
                partner_request.jd_ut1,
                partner_request.location},
            options);
    if (!relationship) {
        return std::unexpected(
            "marks relationship: " +
            relationship.error());
    }
    const auto first = western::build_marks_chart(
        provider, base_view->chart, *relationship, options);
    if (!first) {
        return std::unexpected(
            "marks first: " + first.error());
    }
    const auto second = western::build_marks_chart(
        provider, partner_view->chart, *relationship,
        options);
    if (!second) {
        return std::unexpected(
            "marks second: " + second.error());
    }
    auto first_view =
        make_western_view_model(provider, first->request);
    if (!first_view) {
        return std::unexpected(
            "marks first view: " + first_view.error());
    }
    auto second_view =
        make_western_view_model(provider, second->request);
    if (!second_view) {
        return std::unexpected(
            "marks second view: " + second_view.error());
    }
    const auto base_civil =
        qizheng::civil_from_ut1_jd(base_request.jd_ut1);
    const auto partner_civil =
        qizheng::civil_from_ut1_jd(
            partner_request.jd_ut1);
    const auto relationship_civil =
        qizheng::civil_from_ut1_jd(
            relationship->request.jd_ut1);
    const auto first_civil =
        qizheng::civil_from_ut1_jd(
            first->request.jd_ut1);
    const auto second_civil =
        qizheng::civil_from_ut1_jd(
            second->request.jd_ut1);
    if (!base_civil || !partner_civil ||
        !relationship_civil || !first_civil ||
        !second_civil) {
        return std::unexpected(
            "marks civil time conversion failed");
    }
    first_view->title = "第一方马盘";
    first_view->subtitle =
        "马盘 · " + first_view->house_system;
    second_view->title = "第二方马盘";
    second_view->subtitle =
        "马盘 · " + second_view->house_system;
    WesternMarksViewModel view{
        std::move(*first_view),
        std::move(*second_view), {},
        "马盘 · 本命与戴维森关系盘二次中点"};
    view.rows = {
        WesternRow{
            "第一方马盘",
            "UT1 " + format_civil_time(*first_civil) +
                " · " +
                latitude_text(
                    first->request.location.latitude_deg) +
                " · " +
                longitude_text(
                    first->request.location.longitude_deg)},
        WesternRow{
            "第二方马盘",
            "UT1 " + format_civil_time(*second_civil) +
                " · " +
                latitude_text(
                    second->request.location.latitude_deg) +
                " · " +
                longitude_text(
                    second->request.location.longitude_deg)},
        WesternRow{
            "关系盘",
            "UT1 " +
                format_civil_time(*relationship_civil)},
        WesternRow{
            "地点一",
            latitude_text(
                base_request.location.latitude_deg) +
                " · " +
                longitude_text(
                    base_request.location.longitude_deg)},
        WesternRow{
            "地点二",
            latitude_text(
                partner_request.location.latitude_deg) +
                " · " +
                longitude_text(
                    partner_request.location.longitude_deg)},
        WesternRow{
            "说明", "本命与戴维森关系盘二次中点"},
    };
    return view;
}

std::expected<WesternViewModel, std::string>
make_western_relocation_view_model(
    const EphemerisProvider& provider,
    const western::Chart& natal,
    const qizheng::GeoLocation& new_location) {
    const auto relocation =
        western::build_relocation_chart(
            provider, natal, new_location);
    if (!relocation) {
        return std::unexpected(
            "relocation: " + relocation.error());
    }
    auto view =
        make_western_view_model(provider, relocation->request);
    if (!view) {
        return std::unexpected(
            "relocation view: " + view.error());
    }
    view->title = "重置盘";
    view->subtitle =
        "重置盘 · " + view->house_system;
    view->relocation_rows = {
        WesternRow{
            "本命地点",
            latitude_text(
                natal.request.location.latitude_deg) +
                " · " +
                longitude_text(
                    natal.request.location.longitude_deg)},
        WesternRow{
            "重置地点",
            latitude_text(new_location.latitude_deg) +
                " · " +
                longitude_text(
                    new_location.longitude_deg)},
        WesternRow{
            "上升",
            "本命 " +
                sign_degree_text(
                    natal.angles.ascendant_deg) +
                " · 重置 " +
                sign_degree_text(
                    relocation->angles.ascendant_deg)},
        WesternRow{
            "中天",
            "本命 " +
                sign_degree_text(
                    natal.angles.midheaven_deg) +
                " · 重置 " +
                sign_degree_text(
                    relocation->angles.midheaven_deg)},
        WesternRow{
            "说明", "同出生时刻与宫制 · 仅换地点"},
    };
    return view;
}

std::expected<WesternViewModel, std::string>
make_western_composite_view_model(
    const EphemerisProvider& provider,
    const western::ChartRequest& base_request,
    const western::ChartRequest& partner_request,
    const western::CompositeOptions& options) {
    auto base_view = make_western_view_model(provider, base_request);
    if (!base_view) {
        return std::unexpected("composite base: " + base_view.error());
    }
    auto partner_view =
        make_western_view_model(provider, partner_request);
    if (!partner_view) {
        return std::unexpected("composite partner: " +
                               partner_view.error());
    }
    const auto composite = western::build_composite_chart(
        base_view->chart, partner_view->chart, options);
    if (!composite) {
        return std::unexpected("composite: " + composite.error());
    }
    const auto base_civil =
        qizheng::civil_from_ut1_jd(base_request.jd_ut1);
    const auto partner_civil =
        qizheng::civil_from_ut1_jd(partner_request.jd_ut1);
    if (!base_civil || !partner_civil) {
        return std::unexpected(
            "composite civil time conversion failed");
    }

    WesternViewModel view = std::move(*base_view);
    view.title = "组合盘";
    view.composite_reference_place =
        options.reference_place.has_value();
    if (options.reference_place) {
        view.composite_reference_location_text =
            fixed(options.reference_place->location.latitude_deg, 2) +
            "°," +
            fixed(options.reference_place->location.longitude_deg, 2) +
            "°";
        view.subtitle = "组合中点盘 · 参考地点宫头 · " +
                        view.house_system;
    } else {
        view.subtitle = "组合中点盘 · " + view.house_system;
    }
    view.location_subtitle =
        "第一盘 " + fixed(base_request.location.latitude_deg, 2) +
        "°," + fixed(base_request.location.longitude_deg, 2) +
        "° · 第二盘 " +
        fixed(partner_request.location.latitude_deg, 2) + "°," +
        fixed(partner_request.location.longitude_deg, 2) + "°";
    view.footer =
        "第一盘 TDB " + fixed(base_request.jd_tdb, 3) +
        " · UT1 " + fixed(base_request.jd_ut1, 3) +
        " · 第二盘 TDB " + fixed(partner_request.jd_tdb, 3) +
        " · UT1 " + fixed(partner_request.jd_ut1, 3);

    view.composite_rows = {
        WesternRow{"第一盘", "UT1 " + format_civil_time(*base_civil)},
        WesternRow{"第二盘",
                   "UT1 " + format_civil_time(*partner_civil)},
        WesternRow{"地点一",
                   latitude_text(base_request.location.latitude_deg) +
                       " · " +
                       longitude_text(
                           base_request.location.longitude_deg)},
        WesternRow{"地点二",
                   latitude_text(
                       partner_request.location.latitude_deg) +
                       " · " +
                       longitude_text(
                           partner_request.location.longitude_deg)},
        WesternRow{"说明",
                   view.composite_reference_place
                       ? "参考地点 " +
                             view.composite_reference_location_text
                       : "中点合成 · 不合成速度"},
    };

    view.chart.angles = composite->angles;
    view.chart.houses = composite->houses;
    for (std::size_t index = 0; index < western::kBodyCount;
         ++index) {
        const auto& source = composite->bodies[index];
        auto& target = view.chart.bodies[index];
        target.ecliptic.longitude_deg = source.longitude_deg;
        target.ecliptic.latitude_deg = 0.0;
        target.ecliptic.distance_km = 0.0;
        target.zodiac = source.zodiac;
        target.house = source.house;
        target.longitude_speed_deg_per_day = 0.0;
        target.retrograde = false;
        view.bodies[index] = make_body_row(
            index, source.body, source.longitude_deg, source.house,
            0.0, false);
        view.bodies[index].speed = "—";
    }
    view.chart.aspects = composite->aspects;
    view.ascendant =
        sign_degree_text(view.chart.angles.ascendant_deg);
    view.midheaven =
        sign_degree_text(view.chart.angles.midheaven_deg);
    for (std::size_t index = 0; index < western::kHouseCount;
         ++index) {
        view.houses[index].label =
            std::to_string(index + 1) + "宫";
        view.houses[index].value = sign_degree_text(
            view.chart.houses.cusp_longitudes_deg[index]);
    }
    view.aspects.clear();
    view.aspects.reserve(composite->aspects.size());
    for (const western::Aspect& aspect : composite->aspects) {
        auto row = make_aspect_row(aspect);
        if (!row) {
            return std::unexpected(row.error());
        }
        view.aspects.push_back(std::move(*row));
    }
    return view;
}

std::expected<WesternViewModel, std::string>
make_western_relationship_view_model(
    const EphemerisProvider& provider,
    const western::ChartRequest& base_request,
    const western::ChartRequest& partner_request,
    const RelationshipFilter& filter) {
    auto base_view = make_western_view_model(provider, base_request);
    if (!base_view) {
        return std::unexpected("relationship base: " +
                               base_view.error());
    }
    auto partner_view =
        make_western_view_model(provider, partner_request);
    if (!partner_view) {
        return std::unexpected("relationship partner: " +
                               partner_view.error());
    }
    const auto relationship = western::build_relationship_chart(
        base_view->chart, partner_view->chart);
    if (!relationship) {
        return std::unexpected("relationship: " +
                               relationship.error());
    }
    const auto base_civil =
        qizheng::civil_from_ut1_jd(base_request.jd_ut1);
    const auto partner_civil =
        qizheng::civil_from_ut1_jd(partner_request.jd_ut1);
    if (!base_civil || !partner_civil) {
        return std::unexpected(
            "relationship civil time conversion failed");
    }

    WesternViewModel view = std::move(*base_view);
    view.relationship_partner_fortune_available =
        partner_view->fortune_available;
    view.relationship_partner_fortune_longitude_deg =
        partner_view->fortune_longitude_deg;
    view.relationship_partner_fortune = partner_view->fortune;
    view.title = "关系盘";
    view.subtitle = "跨盘关系 · " + view.house_system;
    view.location_subtitle =
        "第一盘 " + fixed(base_request.location.latitude_deg, 2) +
        "°," + fixed(base_request.location.longitude_deg, 2) +
        "° · 第二盘 " +
        fixed(partner_request.location.latitude_deg, 2) + "°," +
        fixed(partner_request.location.longitude_deg, 2) + "°";
    view.footer =
        "第一盘 TDB " + fixed(base_request.jd_tdb, 3) +
        " · UT1 " + fixed(base_request.jd_ut1, 3) +
        " · 第二盘 TDB " + fixed(partner_request.jd_tdb, 3) +
        " · UT1 " + fixed(partner_request.jd_ut1, 3);
    view.relationship_rows = {
        WesternRow{"第一盘", "UT1 " + format_civil_time(*base_civil)},
        WesternRow{"第二盘",
                   "UT1 " + format_civil_time(*partner_civil)},
        WesternRow{"地点一",
                   latitude_text(base_request.location.latitude_deg) +
                       " · " +
                       longitude_text(
                           base_request.location.longitude_deg)},
        WesternRow{"地点二",
                   latitude_text(
                       partner_request.location.latitude_deg) +
                       " · " +
                       longitude_text(
                           partner_request.location.longitude_deg)},
        WesternRow{"说明", "跨盘相位与互落宫位"},
    };
    view.relationship_filter_label =
        relationship_filter_label(filter);
    view.relationship_partner_ascendant =
        sign_degree_text(partner_view->chart.angles.ascendant_deg);
    view.relationship_partner_midheaven =
        sign_degree_text(partner_view->chart.angles.midheaven_deg);
    for (std::size_t index = 0; index < western::kHouseCount;
         ++index) {
        view.relationship_partner_houses[index] = WesternRow{
            std::to_string(index + 1) + "宫",
            sign_degree_text(partner_view->chart.houses
                                 .cusp_longitudes_deg[index])};
        view.relationship_partner_cusps_deg[index] =
            partner_view->chart.houses.cusp_longitudes_deg[index];
    }

    view.relationship_table.reserve(western::kBodyCount);
    for (std::size_t index = 0; index < western::kBodyCount;
         ++index) {
        const auto& base_row = relationship->base_bodies[index];
        const auto& partner_row =
            relationship->partner_bodies[index];
        view.relationship_bodies[index] = make_body_row(
            index, partner_row.body,
            partner_row.ecliptic.longitude_deg,
            partner_row.other_house,
            partner_row.longitude_speed_deg_per_day,
            partner_row.retrograde);
        WesternRelationshipBodyRow row;
        row.body = base_row.body;
        row.name = std::string{kBodyShortNames[index]};
        row.base_text =
            sign_degree_text(base_row.ecliptic.longitude_deg) + " " +
            std::to_string(base_row.other_house) + "宫";
        row.partner_text =
            sign_degree_text(partner_row.ecliptic.longitude_deg) +
            " " + std::to_string(partner_row.other_house) +
            "宫";
        view.relationship_table.push_back(std::move(row));
    }
    view.relationship_aspects.reserve(
        relationship->aspects.size());
    view.relationship_lines.reserve(relationship->aspects.size());
    for (const auto& aspect : relationship->aspects) {
        if (!relationship_aspect_matches(filter, aspect)) {
            continue;
        }
        const auto first = std::find(
            western::kBodyOrder.begin(),
            western::kBodyOrder.end(), aspect.base_body);
        const auto second = std::find(
            western::kBodyOrder.begin(),
            western::kBodyOrder.end(), aspect.partner_body);
        if (first == western::kBodyOrder.end() ||
            second == western::kBodyOrder.end()) {
            return std::unexpected(
                "relationship aspect body is not in kBodyOrder");
        }
        const std::size_t first_index =
            static_cast<std::size_t>(
                first - western::kBodyOrder.begin());
        const std::size_t second_index =
            static_cast<std::size_t>(
                second - western::kBodyOrder.begin());
        WesternAspectRow row;
        row.text = std::string{kBodyShortNames[first_index]} +
                   std::string{kBodyShortNames[second_index]} +
                   " " +
                   std::string{western::aspect_name(aspect.kind)} +
                   " " + fixed(aspect.separation_deg, 1) + "°/" +
                   fixed(aspect.orb_deg, 1) + "°";
        view.relationship_aspects.push_back(std::move(row));
        view.relationship_lines.push_back(
            WesternRelationshipLine{aspect.base_body,
                                    aspect.partner_body,
                                    aspect.kind});
    }
    return view;
}

std::expected<WesternComparisonViewModel, std::string>
make_western_comparison_view_model(
    const EphemerisProvider& provider,
    const western::ChartRequest& first_request,
    const western::ChartRequest& second_request) {
    auto first = make_western_view_model(provider, first_request);
    if (!first) {
        return std::unexpected("first chart: " + first.error());
    }
    auto second = make_western_view_model(provider, second_request);
    if (!second) {
        return std::unexpected("second chart: " + second.error());
    }
    const auto first_civil =
        qizheng::civil_from_ut1_jd(first_request.jd_ut1);
    const auto second_civil =
        qizheng::civil_from_ut1_jd(second_request.jd_ut1);
    if (!first_civil || !second_civil) {
        return std::unexpected(
            "comparison civil time conversion failed");
    }
    WesternComparisonViewModel view{
        std::move(*first), std::move(*second), {},
        "比较盘 · 两盘独立宫位与相位"};
    view.rows = {
        {"第一盘时间",
         "UT1 " + format_civil_time(*first_civil) + " · " +
             view.first.location_subtitle},
        {"第一盘角度",
         "上升 " + view.first.ascendant + " · 中天 " +
             view.first.midheaven + " · " +
             view.first.house_system},
        {"第二盘时间",
         "UT1 " + format_civil_time(*second_civil) + " · " +
             view.second.location_subtitle},
        {"第二盘角度",
         "上升 " + view.second.ascendant + " · 中天 " +
             view.second.midheaven + " · " +
             view.second.house_system},
    };
    return view;
}

std::expected<WesternPrimaryDirectionsViewModel, std::string>
make_western_primary_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    WesternPrimaryDirectionsViewModel view;
    view.arc_deg_per_year = options.arc_deg_per_year;
    view.year_days = options.year_days;
    view.frame = options.frame;
    const auto row_value = [](const auto& set) {
        std::string value =
            std::to_string(set.directions.size()) + " 条";
        if (!set.directions.empty()) {
            double minimum =
                set.directions.front().direct_arc_deg;
            double maximum = minimum;
            for (const auto& entry : set.directions) {
                minimum = std::min(
                    minimum, entry.direct_arc_deg);
                maximum = std::max(
                    maximum, entry.direct_arc_deg);
            }
            value += " · 直接弧 " + fixed(minimum, 3) +
                     "°–" + fixed(maximum, 3) + "°";
        }
        return value;
    };
    const auto angles =
        western::primary_directions(chart, options);
    if (!angles) {
        return std::unexpected(
            "primary directions: " + angles.error());
    }
    view.rows.push_back(
        WesternPrimaryDirectionRow{"角度", row_value(*angles)});
    for (const auto& direction : angles->directions) {
        const auto found = std::find(
            western::kBodyOrder.begin(),
            western::kBodyOrder.end(), direction.body);
        if (found == western::kBodyOrder.end()) {
            return std::unexpected(
                "primary directions: unknown body");
        }
        const std::size_t index =
            static_cast<std::size_t>(
                found - western::kBodyOrder.begin());
        if (!view.angle_directions.empty()) {
            view.angle_directions += " · ";
        }
        view.angle_directions +=
            std::string{kBodyShortNames[index]} + "→" +
            std::string{western::primary_direction_target_name(
                direction.target)} +
            " 直接 " + fixed(direction.direct_arc_deg, 3) +
            "° 逆向 " +
            fixed(direction.converse_arc_deg, 3) + "°";
        if (!view.angle_years.empty()) {
            view.angle_years += " · ";
        }
        view.angle_years +=
            std::string{kBodyShortNames[index]} + "→" +
            std::string{western::primary_direction_target_name(
                direction.target)} +
            " 直接 " + fixed(direction.direct_years, 3) +
            " 年（JD " +
            fixed(direction.direct_jd_tdb, 3) + "） 逆向 " +
            fixed(std::abs(direction.converse_years), 3) +
            " 年（JD " +
            fixed(direction.converse_jd_tdb, 3) + "）";
    }
    const auto between =
        western::primary_directions_between_bodies(
            chart, options);
    if (!between) {
        return std::unexpected(
            "primary directions between bodies: " +
            between.error());
    }
    view.rows.push_back(
        WesternPrimaryDirectionRow{"星对", row_value(*between)});
    const auto parallels =
        western::primary_directions_zodiacal_parallels(
            chart, options);
    if (!parallels) {
        return std::unexpected(
            "primary directions zodiacal parallels: " +
            parallels.error());
    }
    view.rows.push_back(
        WesternPrimaryDirectionRow{"黄道平行", row_value(*parallels)});
    const auto cusps =
        western::primary_directions_to_house_cusps(
            chart, options);
    if (!cusps) {
        return std::unexpected(
            "primary directions to house cusps: " +
            cusps.error());
    }
    view.rows.push_back(
        WesternPrimaryDirectionRow{"宫头", row_value(*cusps)});
    const auto rapt =
        western::primary_directions_rapt_parallels(
            chart, options);
    if (!rapt) {
        return std::unexpected(
            "primary directions rapt parallels: " +
            rapt.error());
    }
    view.rows.push_back(
        WesternPrimaryDirectionRow{"联合", row_value(*rapt)});
    const auto mundane =
        western::primary_directions_mundane_parallels(
            chart, options);
    if (!mundane) {
        return std::unexpected(
            "primary directions mundane parallels: " +
            mundane.error());
    }
    view.rows.push_back(
        WesternPrimaryDirectionRow{"世界", row_value(*mundane)});
    const auto mundane_contra =
        western::primary_directions_mundane_contra_parallels(
            chart, options);
    if (!mundane_contra) {
        return std::unexpected(
            "primary directions mundane contra parallels: " +
            mundane_contra.error());
    }
    view.rows.push_back(
        WesternPrimaryDirectionRow{"世界反平行",
                                   row_value(*mundane_contra)});
    const auto lots =
        western::primary_directions_to_hermetic_lots(
            chart, options);
    if (!lots) {
        return std::unexpected(
            "primary directions to hermetic lots: " +
            lots.error());
    }
    view.rows.push_back(
        WesternPrimaryDirectionRow{"赫尔墨斯点", row_value(*lots)});
    const auto auxiliary =
        western::primary_directions_to_auxiliary_points(
            chart, options);
    if (!auxiliary) {
        return std::unexpected(
            "primary directions to auxiliary points: " +
            auxiliary.error());
    }
    view.rows.push_back(
        WesternPrimaryDirectionRow{"辅助点", row_value(*auxiliary)});
    const auto antiscia =
        western::primary_directions_to_antiscia(chart, options);
    if (!antiscia) {
        return std::unexpected(
            "primary directions to antiscia: " +
            antiscia.error());
    }
    view.rows.push_back(
        WesternPrimaryDirectionRow{"映点", row_value(*antiscia)});
    const auto house_cusp_antiscia =
        western::primary_directions_to_house_cusp_antiscia(
            chart, options);
    if (!house_cusp_antiscia) {
        return std::unexpected(
            "primary directions to house cusp antiscia: " +
            house_cusp_antiscia.error());
    }
    view.rows.push_back(
        WesternPrimaryDirectionRow{"宫头映点",
                                   row_value(*house_cusp_antiscia)});
    const auto lunar =
        western::primary_directions_to_lunar_points(
            provider, chart, western::NodeModel::TrueNode,
            options);
    if (!lunar) {
        return std::unexpected(
            "primary directions to lunar points: " +
            lunar.error());
    }
    view.rows.push_back(
        WesternPrimaryDirectionRow{"月虚点（真交点）",
                                   row_value(*lunar)});
    const auto stars =
        western::primary_directions_to_fixed_stars(
            provider, chart, options);
    if (!stars) {
        return std::unexpected(
            "primary directions to fixed stars: " +
            stars.error());
    }
    view.rows.push_back(
        WesternPrimaryDirectionRow{"恒星", row_value(*stars)});
    const auto midpoints =
        western::primary_directions_to_midpoints(
            chart, options);
    if (!midpoints) {
        return std::unexpected(
            "primary directions to midpoints: " +
            midpoints.error());
    }
    view.rows.push_back(
        WesternPrimaryDirectionRow{"中点", row_value(*midpoints)});
    const auto extended_midpoints =
        western::primary_directions_to_extended_midpoints(
            chart, options);
    if (!extended_midpoints) {
        return std::unexpected(
            "primary directions to extended midpoints: " +
            extended_midpoints.error());
    }
    view.rows.push_back(
        WesternPrimaryDirectionRow{"扩展中点",
                                   row_value(*extended_midpoints)});
    const auto star_angles =
        western::primary_directions_from_fixed_stars(
            provider, chart, options);
    if (!star_angles) {
        return std::unexpected(
            "primary directions from fixed stars: " +
            star_angles.error());
    }
    view.rows.push_back(
        WesternPrimaryDirectionRow{"恒星至角度",
                                   row_value(*star_angles)});
    const auto star_pairs =
        western::primary_directions_between_fixed_stars(
            provider, chart, options);
    if (!star_pairs) {
        return std::unexpected(
            "primary directions between fixed stars: " +
            star_pairs.error());
    }
    view.rows.push_back(
        WesternPrimaryDirectionRow{"恒星之间",
                                   row_value(*star_pairs)});
    const auto star_cusps =
        western::primary_directions_from_fixed_stars_to_house_cusps(
            provider, chart, options);
    if (!star_cusps) {
        return std::unexpected(
            "primary directions from fixed stars to house cusps: " +
            star_cusps.error());
    }
    view.rows.push_back(
        WesternPrimaryDirectionRow{"恒星至宫头",
                                   row_value(*star_cusps)});
    const auto star_lots =
        western::primary_directions_from_fixed_stars_to_hermetic_lots(
            provider, chart, options);
    if (!star_lots) {
        return std::unexpected(
            "primary directions from fixed stars to hermetic lots: " +
            star_lots.error());
    }
    view.rows.push_back(
        WesternPrimaryDirectionRow{"恒星至七点",
                                   row_value(*star_lots)});
    const auto star_auxiliary =
        western::primary_directions_from_fixed_stars_to_auxiliary_points(
            provider, chart, options);
    if (!star_auxiliary) {
        return std::unexpected(
            "primary directions from fixed stars to auxiliary "
            "points: " +
            star_auxiliary.error());
    }
    view.rows.push_back(
        WesternPrimaryDirectionRow{"恒星至辅助点",
                                   row_value(*star_auxiliary)});
    const auto star_midpoints =
        western::primary_directions_from_fixed_stars_to_midpoints(
            provider, chart, options);
    if (!star_midpoints) {
        return std::unexpected(
            "primary directions from fixed stars to midpoints: " +
            star_midpoints.error());
    }
    view.rows.push_back(
        WesternPrimaryDirectionRow{"恒星至中点",
                                   row_value(*star_midpoints)});
    const auto star_antiscia =
        western::primary_directions_from_fixed_stars_to_antiscia(
            provider, chart, options);
    if (!star_antiscia) {
        return std::unexpected(
            "primary directions from fixed stars to antiscia: " +
            star_antiscia.error());
    }
    view.rows.push_back(
        WesternPrimaryDirectionRow{"恒星至映点",
                                   row_value(*star_antiscia)});
    const auto star_house_cusp_antiscia =
        western::primary_directions_from_fixed_stars_to_house_cusp_antiscia(
            provider, chart, options);
    if (!star_house_cusp_antiscia) {
        return std::unexpected(
            "primary directions from fixed stars to house cusp "
            "antiscia: " +
            star_house_cusp_antiscia.error());
    }
    view.rows.push_back(
        WesternPrimaryDirectionRow{"恒星至宫头映点",
                                   row_value(*star_house_cusp_antiscia)});
    const auto star_lunar_points =
        western::primary_directions_from_fixed_stars_to_lunar_points(
            provider, chart, western::NodeModel::TrueNode, options);
    if (!star_lunar_points) {
        return std::unexpected(
            "primary directions from fixed stars to lunar points: " +
            star_lunar_points.error());
    }
    view.rows.push_back(
        WesternPrimaryDirectionRow{"恒星至虚点",
                                   row_value(*star_lunar_points)});
    return view;
}

std::expected<WesternRegiomontanusDirectionsViewModel, std::string>
make_western_regiomontanus_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set =
        western::primary_directions_between_bodies_regiomontanus(
            chart, options);
    if (!set) {
        return std::unexpected(
            "Regiomontanus direction view: " + set.error());
    }
    WesternRegiomontanusDirectionsViewModel view;
    view.entries.reserve(set->directions.size());
    for (const auto& direction : set->directions) {
        std::string text{
            body_display_name(direction.significator)};
        text += "→";
        text += body_display_name(direction.promissor);
        text += " 直接 " +
                fixed(direction.direct_arc_deg, 3) + "° " +
                fixed(direction.direct_years, 3) + " 年";
        text += " 逆向 " +
                fixed(direction.converse_arc_deg, 3) + "° " +
                fixed(std::abs(direction.converse_years), 3) +
                " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "十曜 · " + std::to_string(view.entries.size()) +
        " 条 Regiomontanus 极球法主限弧";
    for (std::size_t index = 0; index < view.entries.size();
         ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternRegiomontanusCuspDirectionsViewModel, std::string>
make_western_regiomontanus_cusp_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set =
        western::primary_directions_to_house_cusps_regiomontanus(
            chart, options);
    if (!set) {
        return std::unexpected(
            "Regiomontanus cusp direction view: " + set.error());
    }
    WesternRegiomontanusCuspDirectionsViewModel view;
    view.entries.reserve(set->directions.size());
    for (const auto& direction : set->directions) {
        std::string text{
            body_display_name(direction.body)};
        text += "→第";
        text += std::to_string(direction.cusp);
        text += "宫 直接 " +
                fixed(direction.direct_arc_deg, 3) + "° " +
                fixed(direction.direct_years, 3) + " 年";
        text += " 逆向 " +
                fixed(direction.converse_arc_deg, 3) + "° " +
                fixed(std::abs(direction.converse_years), 3) +
                " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "十曜 · 12 宫头 · " +
        std::to_string(view.entries.size()) +
        " 条 Regiomontanus 极球法主限方向";
    for (std::size_t index = 0; index < view.entries.size();
         ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<
    WesternRegiomontanusLunarPointDirectionsViewModel, std::string>
make_western_regiomontanus_lunar_point_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set =
        western::primary_directions_to_lunar_points_regiomontanus(
            provider, chart, western::NodeModel::TrueNode,
            options);
    if (!set) {
        return std::unexpected(
            "Regiomontanus lunar point direction view: " +
            set.error());
    }
    WesternRegiomontanusLunarPointDirectionsViewModel view;
    view.entries.reserve(set->directions.size());
    for (const auto& direction : set->directions) {
        std::string text{
            body_display_name(direction.body)};
        text += "→";
        text += western::lunar_point_name(direction.point);
        text += " 直接 " +
                fixed(direction.direct_arc_deg, 3) + "° " +
                fixed(direction.direct_years, 3) + " 年";
        text += " 逆向 " +
                fixed(direction.converse_arc_deg, 3) + "° " +
                fixed(std::abs(direction.converse_years), 3) +
                " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "十曜 · 6 月球虚点 · " +
        std::to_string(view.entries.size()) +
        " 条 Regiomontanus 极球法主限弧";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<
    WesternRegiomontanusAntiscionDirectionsViewModel, std::string>
make_western_regiomontanus_antiscion_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set =
        western::primary_directions_to_antiscia_regiomontanus(
            chart, options);
    if (!set) {
        return std::unexpected(
            "Regiomontanus antiscion direction view: " +
            set.error());
    }
    WesternRegiomontanusAntiscionDirectionsViewModel view;
    view.entries.reserve(set->directions.size());
    for (const auto& direction : set->directions) {
        std::string text{
            body_display_name(direction.body)};
        text += "→";
        text += body_display_name(direction.source);
        text += ' ';
        text += western::antiscion_kind_name(direction.kind);
        text += " 直接 " +
                fixed(direction.direct_arc_deg, 3) + "° " +
                fixed(direction.direct_years, 3) + " 年";
        text += " 逆向 " +
                fixed(direction.converse_arc_deg, 3) + "° " +
                fixed(std::abs(direction.converse_years), 3) +
                " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "十曜 · 20 映点 · " +
        std::to_string(view.entries.size()) +
        " 条 Regiomontanus 极球法主限弧";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<
    WesternRegiomontanusHouseCuspAntiscionDirectionsViewModel,
    std::string>
make_western_regiomontanus_house_cusp_antiscion_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set =
        western::primary_directions_to_house_cusp_antiscia_regiomontanus(
            chart, options);
    if (!set) {
        return std::unexpected(
            "Regiomontanus house cusp antiscion direction view: " +
            set.error());
    }
    WesternRegiomontanusHouseCuspAntiscionDirectionsViewModel view;
    view.entries.reserve(set->directions.size());
    for (const auto& direction : set->directions) {
        std::string text{
            body_display_name(direction.body)};
        text += "→第";
        text += std::to_string(
            static_cast<unsigned>(direction.house));
        text += "宫 ";
        text += western::antiscion_kind_name(direction.kind);
        text += " 直接 " +
                fixed(direction.direct_arc_deg, 3) + "° " +
                fixed(direction.direct_years, 3) + " 年";
        text += " 逆向 " +
                fixed(direction.converse_arc_deg, 3) + "° " +
                fixed(std::abs(direction.converse_years), 3) +
                " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "十曜 · 24 宫头映点 · " +
        std::to_string(view.entries.size()) +
        " 条 Regiomontanus 极球法主限弧";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternRegiomontanusLotDirectionsViewModel, std::string>
make_western_regiomontanus_lot_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set =
        western::primary_directions_to_hermetic_lots_regiomontanus(
            chart, options);
    if (!set) {
        return std::unexpected(
            "Regiomontanus lot direction view: " +
            set.error());
    }
    WesternRegiomontanusLotDirectionsViewModel view;
    view.entries.reserve(set->directions.size());
    for (const auto& direction : set->directions) {
        std::string text{
            body_display_name(direction.body)};
        text += "→";
        text += western::lot_name(direction.lot);
        text += " 直接 " +
                fixed(direction.direct_arc_deg, 3) + "° " +
                fixed(direction.direct_years, 3) + " 年";
        text += " 逆向 " +
                fixed(direction.converse_arc_deg, 3) + "° " +
                fixed(std::abs(direction.converse_years), 3) +
                " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "十曜 · 7 赫尔墨斯点 · " +
        std::to_string(view.entries.size()) +
        " 条 Regiomontanus 极球法主限弧";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<
    WesternRegiomontanusAuxiliaryPointDirectionsViewModel, std::string>
make_western_regiomontanus_auxiliary_point_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set =
        western::primary_directions_to_auxiliary_points_regiomontanus(
            chart, options);
    if (!set) {
        return std::unexpected(
            "Regiomontanus auxiliary point direction view: " +
            set.error());
    }
    WesternRegiomontanusAuxiliaryPointDirectionsViewModel view;
    view.entries.reserve(set->directions.size());
    for (const auto& direction : set->directions) {
        std::string text{
            body_display_name(direction.body)};
        text += "→";
        text += western::auxiliary_point_name(direction.point);
        text += " 直接 " +
                fixed(direction.direct_arc_deg, 3) + "° " +
                fixed(direction.direct_years, 3) + " 年";
        text += " 逆向 " +
                fixed(direction.converse_arc_deg, 3) + "° " +
                fixed(std::abs(direction.converse_years), 3) +
                " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "十曜 · 4 辅助点 · " +
        std::to_string(view.entries.size()) +
        " 条 Regiomontanus 极球法主限弧";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<
    WesternRegiomontanusMidpointDirectionsViewModel, std::string>
make_western_regiomontanus_midpoint_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set =
        western::primary_directions_to_midpoints_regiomontanus(
            chart, options);
    if (!set) {
        return std::unexpected(
            "Regiomontanus midpoint direction view: " +
            set.error());
    }
    WesternRegiomontanusMidpointDirectionsViewModel view;
    view.entries.reserve(set->directions.size());
    for (const auto& direction : set->directions) {
        std::string text{
            body_display_name(direction.body)};
        text += "→";
        text += western::midpoint_anchor_name(direction.first);
        text += "/";
        text += western::midpoint_anchor_name(direction.second);
        if (direction.opposite) {
            text += " 对点";
        }
        text += " 直接 " +
                fixed(direction.direct_arc_deg, 3) + "° " +
                fixed(direction.direct_years, 3) + " 年";
        text += " 逆向 " +
                fixed(direction.converse_arc_deg, 3) + "° " +
                fixed(std::abs(direction.converse_years), 3) +
                " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "十曜 · 66 对中点 · " +
        std::to_string(view.entries.size()) +
        " 条 Regiomontanus 极球法主限弧";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<
    WesternRegiomontanusExtendedMidpointDirectionsViewModel, std::string>
make_western_regiomontanus_extended_midpoint_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set =
        western::primary_directions_to_extended_midpoints_regiomontanus(
            chart, options);
    if (!set) {
        return std::unexpected(
            "Regiomontanus extended midpoint direction view: " +
            set.error());
    }
    WesternRegiomontanusExtendedMidpointDirectionsViewModel view;
    view.entries.reserve(set->directions.size());
    for (const auto& direction : set->directions) {
        std::string text{
            body_display_name(direction.body)};
        text += "→";
        text += western::extended_midpoint_anchor_name(
            direction.first);
        text += "/";
        text += western::extended_midpoint_anchor_name(
            direction.second);
        if (direction.opposite) {
            text += " 对点";
        }
        text += " 直接 " +
                fixed(direction.direct_arc_deg, 3) + "° " +
                fixed(direction.direct_years, 3) + " 年";
        text += " 逆向 " +
                fixed(direction.converse_arc_deg, 3) + "° " +
                fixed(std::abs(direction.converse_years), 3) +
                " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "十曜 · 171 对扩展中点 · " +
        std::to_string(view.entries.size()) +
        " 条 Regiomontanus 极球法主限弧";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<
    WesternRegiomontanusFixedStarDirectionsViewModel, std::string>
make_western_regiomontanus_fixed_star_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options,
    const western::FixedStarPositionOptions& star_options) {
    const auto set =
        western::primary_directions_to_fixed_stars_regiomontanus(
            provider, chart, options, star_options);
    if (!set) {
        return std::unexpected(
            "Regiomontanus fixed star direction view: " +
            set.error());
    }
    WesternRegiomontanusFixedStarDirectionsViewModel view;
    view.entries.reserve(set->directions.size());
    for (const auto& direction : set->directions) {
        std::string text{
            body_display_name(direction.body)};
        text += "→";
        text += western::fixed_star_name(direction.star);
        text += " 直接 " +
                fixed(direction.direct_arc_deg, 3) + "° " +
                fixed(direction.direct_years, 3) + " 年";
        text += " 逆向 " +
                fixed(direction.converse_arc_deg, 3) + "° " +
                fixed(std::abs(direction.converse_years), 3) +
                " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "十曜 · 60 固定恒星 · " +
        std::to_string(view.entries.size()) +
        " 条 Regiomontanus 极球法主限弧";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<
    WesternRegiomontanusFixedStarLotDirectionsViewModel, std::string>
make_western_regiomontanus_fixed_star_lot_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options,
    const western::FixedStarPositionOptions& star_options) {
    const auto set =
        western::primary_directions_from_fixed_stars_to_hermetic_lots_regiomontanus(
            provider, chart, options, star_options);
    if (!set) {
        return std::unexpected(
            "Regiomontanus fixed star lot direction view: " +
            set.error());
    }
    WesternRegiomontanusFixedStarLotDirectionsViewModel view;
    view.entries.reserve(set->directions.size());
    for (const auto& direction : set->directions) {
        std::string text{
            western::fixed_star_name(direction.star)};
        text += "→";
        text += western::lot_name(direction.lot);
        text += " 直接 " +
                fixed(direction.direct_arc_deg, 3) + "° " +
                fixed(direction.direct_years, 3) + " 年";
        text += " 逆向 " +
                fixed(direction.converse_arc_deg, 3) + "° " +
                fixed(std::abs(direction.converse_years), 3) +
                " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        std::to_string(western::kFixedStarCount) +
        " 固定恒星 · 7 赫尔墨斯点 · " +
        std::to_string(view.entries.size()) +
        " 条 Regiomontanus 极球法主限弧";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<
    WesternRegiomontanusFixedStarAuxiliaryPointDirectionsViewModel,
    std::string>
make_western_regiomontanus_fixed_star_auxiliary_point_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options,
    const western::FixedStarPositionOptions& star_options) {
    const auto set =
        western::primary_directions_from_fixed_stars_to_auxiliary_points_regiomontanus(
            provider, chart, options, star_options);
    if (!set) {
        return std::unexpected(
            "Regiomontanus fixed star auxiliary point direction view: " +
            set.error());
    }
    WesternRegiomontanusFixedStarAuxiliaryPointDirectionsViewModel view;
    view.entries.reserve(set->directions.size());
    for (const auto& direction : set->directions) {
        std::string text{
            western::fixed_star_name(direction.star)};
        text += "→";
        text += western::auxiliary_point_name(direction.point);
        text += " 直接 " +
                fixed(direction.direct_arc_deg, 3) + "° " +
                fixed(direction.direct_years, 3) + " 年";
        text += " 逆向 " +
                fixed(direction.converse_arc_deg, 3) + "° " +
                fixed(std::abs(direction.converse_years), 3) +
                " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        std::to_string(western::kFixedStarCount) +
        " 固定恒星 · 4 辅助点 · " +
        std::to_string(view.entries.size()) +
        " 条 Regiomontanus 极球法主限弧";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

namespace {

template <typename View, typename Set>
View build_body_variant_view(
    const std::expected<Set, std::string>& set,
    std::string_view summary_tail) {
    View view;
    for (const auto& direction : set->directions) {
        std::string text{body_display_name(direction.significator)};
        text += "→";
        text += body_display_name(direction.promissor);
        text += " 直接 " + fixed(direction.direct_arc_deg, 3) + "° " +
                fixed(direction.direct_years, 3) + " 年";
        text += " 逆向 " + fixed(direction.converse_arc_deg, 3) + "° " +
                fixed(std::abs(direction.converse_years), 3) + " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary = "十曜 · " + std::to_string(view.entries.size()) +
                   " 条 " + std::string(summary_tail);
    for (std::size_t index = 0; index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

}  // namespace

std::expected<WesternMeridianDirectionsViewModel, std::string>
make_western_meridian_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set =
        western::primary_directions_between_bodies_meridian(
            chart, options);
    if (!set) {
        return std::unexpected("Meridian direction view: " + set.error());
    }
    return build_body_variant_view<WesternMeridianDirectionsViewModel>(
        set, "Meridian 主限弧");
}

std::expected<WesternTopocentricDirectionsViewModel, std::string>
make_western_topocentric_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set =
        western::primary_directions_between_bodies_topocentric(
            chart, options);
    if (!set) {
        return std::unexpected("Topocentric direction view: " +
                               set.error());
    }
    return build_body_variant_view<WesternTopocentricDirectionsViewModel>(
        set, "Topocentric 主限弧");
}

std::expected<WesternKochDirectionsViewModel, std::string>
make_western_koch_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set = western::primary_directions_between_bodies_koch(
        chart, options);
    if (!set) {
        return std::unexpected("Koch direction view: " + set.error());
    }
    return build_body_variant_view<WesternKochDirectionsViewModel>(
        set, "Koch 主限弧");
}

std::expected<WesternTrueSolarArcDirectionsViewModel, std::string>
make_western_true_solar_arc_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options,
    double year_days) {
    western::PrimaryDirectionOptions base_options;
    base_options.frame = options.frame;
    const auto base =
        western::primary_directions_between_bodies(chart, base_options);
    if (!base) {
        return std::unexpected("True solar arc direction view: " +
                               base.error());
    }
    if (!std::isfinite(year_days) || !(year_days > 0.0)) {
        return std::unexpected(
            "True solar arc direction view: year_days must be finite and "
            "greater than zero");
    }
    WesternTrueSolarArcDirectionsViewModel view;
    view.entries.reserve(base->directions.size());
    for (const auto& d : base->directions) {
        const auto pair = western::true_solar_arc_pair_mapping(
            provider, chart, d.direct_arc_deg, d.converse_arc_deg, year_days);
        if (!pair) {
            return std::unexpected("True solar arc direction view: " +
                                   pair.error());
        }
        std::string text{body_display_name(d.significator)};
        text += "→";
        text += body_display_name(d.promissor);
        text += " 直接 " + fixed(d.direct_arc_deg, 3) + "° " +
                fixed(pair->direct.years, 3) + " 年";
        text += " 逆向 " + fixed(d.converse_arc_deg, 3) + "° " +
                fixed(std::abs(pair->converse.years), 3) + " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary = "十曜 · " + std::to_string(view.entries.size()) +
                   " 条主限真太阳弧方向";
    for (std::size_t index = 0; index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternPlanetaryMotionEventsViewModel, std::string>
make_western_planetary_motion_events_view_model(
    const EphemerisProvider& provider,
    qizheng::Body body,
    double start_jd_tdb,
    double end_jd_tdb) {
    const auto events = western::find_planetary_motion_events(
        provider, body, start_jd_tdb, end_jd_tdb);
    if (!events) {
        return std::unexpected("Planetary motion events view: " +
                               events.error());
    }
    WesternPlanetaryMotionEventsViewModel view;
    view.entries.reserve(events->size());
    for (const auto& ev : *events) {
        const auto ut1 = qizheng::ut1_jd_from_tdb(ev.jd_tdb);
        if (!ut1) {
            return std::unexpected("Planetary motion events view: UT1 " +
                                   ut1.error());
        }
        const auto civil = qizheng::civil_from_ut1_jd(*ut1);
        if (!civil) {
            return std::unexpected("Planetary motion events view: civil conversion failed");
        }
        char stamp[64];
        int sec = static_cast<int>(std::floor(civil->second + 1e-6));
        if (sec > 59) sec = 59;
        std::snprintf(stamp, sizeof stamp, "%04d-%02d-%02d %02d:%02d:%02d UT1 ",
                      civil->year, civil->month, civil->day, civil->hour,
                      civil->minute, sec);
        std::string text{stamp};
        text += body_display_name(ev.body);
        text += " ";
        text += western::planetary_motion_event_kind_name(ev.kind);
        text += " ";
        text += western::zodiac_sign_name(
            static_cast<western::ZodiacSign>(ev.sign_index));
        if (ev.kind == western::PlanetaryMotionEventKind::Ingress) {
            text += " " + fixed(ev.longitude_deg, 3) + "°";
        } else {
            text += " " + fixed(ev.longitude_deg, 3) + "°";
        }
        view.entries.push_back(std::move(text));
    }
    view.summary = std::string{body_display_name(body)} + " · " +
                   std::to_string(view.entries.size()) +
                   " 条入座与留事件";
    for (std::size_t index = 0; index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternTermDistributionViewModel, std::string>
make_western_term_distribution_view_model(
    const western::Chart& chart,
    const western::TermDistributionOptions& options) {
    const auto set = western::term_distribution(chart, options);
    if (!set) {
        return std::unexpected("Term distribution view: " + set.error());
    }
    WesternTermDistributionViewModel view;
    view.entries.reserve(set->periods.size());
    for (const auto& p : set->periods) {
        std::string text{
            western::zodiac_sign_name(
                static_cast<western::ZodiacSign>(p.sign_index))};
        text += " ";
        text += western::classical_ruler_name(p.ruler);
        text += " " + fixed(p.start_longitude_deg, 3) + "°–" +
                fixed(p.end_longitude_deg, 3) + "° " +
                fixed(p.start_years, 3) + "–" + fixed(p.end_years, 3) +
                " 岁";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        (options.terms == western::TermSystem::Egyptian ? "埃及界" : "托勒密界") +
        std::string(" · ") + std::to_string(view.entries.size()) +
        " 段界限分布";
    for (std::size_t index = 0; index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternCircumambulationsViewModel, std::string>
make_western_circumambulations_view_model(
    const western::Chart& chart,
    const western::CircumambulationOptions& options) {
    const auto set = western::circumambulations(chart, options);
    if (!set) {
        return std::unexpected("Circumambulation view: " + set.error());
    }
    WesternCircumambulationsViewModel view;
    view.entries.reserve(set->periods.size());
    for (const auto& p : set->periods) {
        std::string text{
            western::zodiac_sign_name(
                static_cast<western::ZodiacSign>(p.sign_index))};
        text += " ";
        text += western::classical_ruler_name(p.ruler);
        text += " " + fixed(p.start_longitude_deg, 3) + "°–" +
                fixed(p.end_longitude_deg, 3) + "° " +
                fixed(p.start_years, 3) + "–" + fixed(p.end_years, 3) +
                " 岁";
        view.entries.push_back(std::move(text));
    }
    const std::string terms_label =
        options.terms == western::TermSystem::Egyptian ? "埃及界" : "托勒密界";
    const std::string measure_label =
        set->measure == western::CircumambulationMeasure::ObliqueAscension
            ? "斜升"
            : "赤经";
    const std::string key_label =
        options.arc_deg_per_year.has_value()
            ? "自定义速率"
            : std::string(western::primary_direction_time_key_name(
                  options.time_key));
    view.summary = terms_label + " · " + measure_label + "绕行 · " +
                   key_label + " · " +
                   std::to_string(view.entries.size()) + " 段";
    for (std::size_t index = 0; index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

namespace {
template <typename View, typename Set>
View build_cusp_variant_view(const std::expected<Set, std::string>& set,
                             std::string_view tail) {
    View view;
    for (const auto& d : set->directions) {
        std::string text{body_display_name(d.body)};
        text += "→第" + std::to_string(d.cusp) + "宫";
        text += " 直接 " + fixed(d.direct_arc_deg, 3) + "° " +
                fixed(d.direct_years, 3) + " 年";
        text += " 逆向 " + fixed(d.converse_arc_deg, 3) + "° " +
                fixed(std::abs(d.converse_years), 3) + " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary = "十曜 · 12 宫头 · " + std::to_string(view.entries.size()) +
                   " 条 " + std::string(tail);
    for (std::size_t i = 0; i < view.entries.size(); ++i) {
        if (i != 0) view.entries_text += " · ";
        view.entries_text += view.entries[i];
    }
    return view;
}
}  // namespace

std::expected<WesternMeridianCuspDirectionsViewModel, std::string>
make_western_meridian_cusp_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set = western::primary_directions_to_house_cusps_meridian(chart, options);
    if (!set) return std::unexpected("Meridian cusp direction view: " + set.error());
    return build_cusp_variant_view<WesternMeridianCuspDirectionsViewModel>(set, "Meridian 主限弧");
}

std::expected<WesternTopocentricCuspDirectionsViewModel, std::string>
make_western_topocentric_cusp_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set = western::primary_directions_to_house_cusps_topocentric(chart, options);
    if (!set) return std::unexpected("Topocentric cusp direction view: " + set.error());
    return build_cusp_variant_view<WesternTopocentricCuspDirectionsViewModel>(set, "Topocentric 主限弧");
}

std::expected<WesternKochCuspDirectionsViewModel, std::string>
make_western_koch_cusp_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set = western::primary_directions_to_house_cusps_koch(chart, options);
    if (!set) return std::unexpected("Koch cusp direction view: " + set.error());
    return build_cusp_variant_view<WesternKochCuspDirectionsViewModel>(set, "Koch 主限弧");
}

namespace {
template <typename View, typename Set>
View build_lot_variant_view(const Set& set, std::string_view tail) {
    View view;
    view.entries.reserve(set.directions.size());
    for (const auto& d : set.directions) {
        std::string text{body_display_name(d.body)};
        text += "→";
        text += western::lot_name(d.lot);
        text += " 直接 " + fixed(d.direct_arc_deg, 3) + "° " +
                fixed(d.direct_years, 3) + " 年";
        text += " 逆向 " + fixed(d.converse_arc_deg, 3) + "° " +
                fixed(std::abs(d.converse_years), 3) + " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary = "十曜 · 7 赫尔墨斯点 · " +
                   std::to_string(view.entries.size()) + " 条 " +
                   std::string(tail);
    for (std::size_t i = 0; i < view.entries.size(); ++i) {
        if (i != 0) view.entries_text += " · ";
        view.entries_text += view.entries[i];
    }
    return view;
}
}  // namespace

std::expected<WesternMeridianLotDirectionsViewModel, std::string>
make_western_meridian_lot_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set = western::primary_directions_to_hermetic_lots_meridian(chart, options);
    if (!set) return std::unexpected("Meridian lot direction view: " + set.error());
    return build_lot_variant_view<WesternMeridianLotDirectionsViewModel>(
        *set, "Meridian 主限弧");
}

std::expected<WesternTopocentricLotDirectionsViewModel, std::string>
make_western_topocentric_lot_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set = western::primary_directions_to_hermetic_lots_topocentric(chart, options);
    if (!set) return std::unexpected("Topocentric lot direction view: " + set.error());
    return build_lot_variant_view<WesternTopocentricLotDirectionsViewModel>(
        *set, "Topocentric 主限弧");
}

std::expected<WesternKochLotDirectionsViewModel, std::string>
make_western_koch_lot_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set = western::primary_directions_to_hermetic_lots_koch(chart, options);
    if (!set) return std::unexpected("Koch lot direction view: " + set.error());
    return build_lot_variant_view<WesternKochLotDirectionsViewModel>(
        *set, "Koch 主限弧");
}

namespace {
template <typename View, typename Set>
View build_aux_variant_view(const Set& set, std::string_view tail) {
    View view;
    view.entries.reserve(set.directions.size());
    for (const auto& d : set.directions) {
        std::string text{body_display_name(d.body)};
        text += "→";
        text += western::auxiliary_point_name(d.point);
        text += " 直接 " + fixed(d.direct_arc_deg, 3) + "° " +
                fixed(d.direct_years, 3) + " 年";
        text += " 逆向 " + fixed(d.converse_arc_deg, 3) + "° " +
                fixed(std::abs(d.converse_years), 3) + " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary = "十曜 · 4 辅助点 · " +
                   std::to_string(view.entries.size()) + " 条 " +
                   std::string(tail);
    for (std::size_t i = 0; i < view.entries.size(); ++i) {
        if (i != 0) view.entries_text += " · ";
        view.entries_text += view.entries[i];
    }
    return view;
}
}  // namespace

std::expected<WesternMeridianAuxiliaryPointDirectionsViewModel, std::string>
make_western_meridian_auxiliary_point_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set = western::primary_directions_to_auxiliary_points_meridian(chart, options);
    if (!set) return std::unexpected("Meridian auxiliary point direction view: " + set.error());
    return build_aux_variant_view<WesternMeridianAuxiliaryPointDirectionsViewModel>(
        *set, "Meridian 主限弧");
}

std::expected<WesternTopocentricAuxiliaryPointDirectionsViewModel, std::string>
make_western_topocentric_auxiliary_point_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set = western::primary_directions_to_auxiliary_points_topocentric(chart, options);
    if (!set) return std::unexpected("Topocentric auxiliary point direction view: " + set.error());
    return build_aux_variant_view<WesternTopocentricAuxiliaryPointDirectionsViewModel>(
        *set, "Topocentric 主限弧");
}

std::expected<WesternKochAuxiliaryPointDirectionsViewModel, std::string>
make_western_koch_auxiliary_point_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set = western::primary_directions_to_auxiliary_points_koch(chart, options);
    if (!set) return std::unexpected("Koch auxiliary point direction view: " + set.error());
    return build_aux_variant_view<WesternKochAuxiliaryPointDirectionsViewModel>(
        *set, "Koch 主限弧");
}

namespace {
template <typename View, typename Set>
View build_antiscion_variant_view(const Set& set, std::string_view tail) {
    View view;
    view.entries.reserve(set.directions.size());
    for (const auto& d : set.directions) {
        std::string text{body_display_name(d.body)};
        text += "→";
        text += body_display_name(d.source);
        text += ' ';
        text += western::antiscion_kind_name(d.kind);
        text += " 直接 " + fixed(d.direct_arc_deg, 3) + "° " +
                fixed(d.direct_years, 3) + " 年";
        text += " 逆向 " + fixed(d.converse_arc_deg, 3) + "° " +
                fixed(std::abs(d.converse_years), 3) + " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary = "十曜 · 20 映点 · " +
                   std::to_string(view.entries.size()) + " 条 " +
                   std::string(tail);
    for (std::size_t i = 0; i < view.entries.size(); ++i) {
        if (i != 0) view.entries_text += " · ";
        view.entries_text += view.entries[i];
    }
    return view;
}
}  // namespace

std::expected<WesternMeridianAntiscionDirectionsViewModel, std::string>
make_western_meridian_antiscion_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set = western::primary_directions_to_antiscia_meridian(chart, options);
    if (!set) return std::unexpected("Meridian antiscion direction view: " + set.error());
    return build_antiscion_variant_view<WesternMeridianAntiscionDirectionsViewModel>(
        *set, "Meridian 主限弧");
}

std::expected<WesternTopocentricAntiscionDirectionsViewModel, std::string>
make_western_topocentric_antiscion_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set = western::primary_directions_to_antiscia_topocentric(chart, options);
    if (!set) return std::unexpected("Topocentric antiscion direction view: " + set.error());
    return build_antiscion_variant_view<WesternTopocentricAntiscionDirectionsViewModel>(
        *set, "Topocentric 主限弧");
}

std::expected<WesternKochAntiscionDirectionsViewModel, std::string>
make_western_koch_antiscion_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set = western::primary_directions_to_antiscia_koch(chart, options);
    if (!set) return std::unexpected("Koch antiscion direction view: " + set.error());
    return build_antiscion_variant_view<WesternKochAntiscionDirectionsViewModel>(
        *set, "Koch 主限弧");
}

namespace {
template <typename View, typename Set>
View build_midpoint_variant_view(const Set& set, std::string_view tail) {
    View view;
    view.entries.reserve(set.directions.size());
    for (const auto& d : set.directions) {
        std::string text{body_display_name(d.body)};
        text += "→";
        text += western::midpoint_anchor_name(d.first);
        text += "/";
        text += western::midpoint_anchor_name(d.second);
        if (d.opposite) text += " 对点";
        text += " 直接 " + fixed(d.direct_arc_deg, 3) + "° " +
                fixed(d.direct_years, 3) + " 年";
        text += " 逆向 " + fixed(d.converse_arc_deg, 3) + "° " +
                fixed(std::abs(d.converse_years), 3) + " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary = "十曜 · 66 对中点 · " +
                   std::to_string(view.entries.size()) + " 条 " +
                   std::string(tail);
    for (std::size_t i = 0; i < view.entries.size(); ++i) {
        if (i != 0) view.entries_text += " · ";
        view.entries_text += view.entries[i];
    }
    return view;
}
}  // namespace

std::expected<WesternMeridianMidpointDirectionsViewModel, std::string>
make_western_meridian_midpoint_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set = western::primary_directions_to_midpoints_meridian(chart, options);
    if (!set) return std::unexpected("Meridian midpoint direction view: " + set.error());
    return build_midpoint_variant_view<WesternMeridianMidpointDirectionsViewModel>(
        *set, "Meridian 主限弧");
}

std::expected<WesternTopocentricMidpointDirectionsViewModel, std::string>
make_western_topocentric_midpoint_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set = western::primary_directions_to_midpoints_topocentric(chart, options);
    if (!set) return std::unexpected("Topocentric midpoint direction view: " + set.error());
    return build_midpoint_variant_view<WesternTopocentricMidpointDirectionsViewModel>(
        *set, "Topocentric 主限弧");
}

std::expected<WesternKochMidpointDirectionsViewModel, std::string>
make_western_koch_midpoint_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set = western::primary_directions_to_midpoints_koch(chart, options);
    if (!set) return std::unexpected("Koch midpoint direction view: " + set.error());
    return build_midpoint_variant_view<WesternKochMidpointDirectionsViewModel>(
        *set, "Koch 主限弧");
}

namespace {
template <typename View, typename Set>
View build_hc_antiscion_variant_view(const Set& set, std::string_view tail) {
    View view;
    view.entries.reserve(set.directions.size());
    for (const auto& d : set.directions) {
        std::string text{body_display_name(d.body)};
        text += "→第";
        text += std::to_string(static_cast<unsigned>(d.house));
        text += "宫 ";
        text += western::antiscion_kind_name(d.kind);
        text += " 直接 " + fixed(d.direct_arc_deg, 3) + "° " +
                fixed(d.direct_years, 3) + " 年";
        text += " 逆向 " + fixed(d.converse_arc_deg, 3) + "° " +
                fixed(std::abs(d.converse_years), 3) + " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary = "十曜 · 24 宫头映点 · " +
                   std::to_string(view.entries.size()) + " 条 " +
                   std::string(tail);
    for (std::size_t i = 0; i < view.entries.size(); ++i) {
        if (i != 0) view.entries_text += " · ";
        view.entries_text += view.entries[i];
    }
    return view;
}
}  // namespace

std::expected<WesternMeridianHouseCuspAntiscionDirectionsViewModel, std::string>
make_western_meridian_house_cusp_antiscion_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set = western::primary_directions_to_house_cusp_antiscia_meridian(chart, options);
    if (!set) return std::unexpected("Meridian house cusp antiscion direction view: " + set.error());
    return build_hc_antiscion_variant_view<WesternMeridianHouseCuspAntiscionDirectionsViewModel>(
        *set, "Meridian 主限弧");
}

std::expected<WesternTopocentricHouseCuspAntiscionDirectionsViewModel, std::string>
make_western_topocentric_house_cusp_antiscion_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set = western::primary_directions_to_house_cusp_antiscia_topocentric(chart, options);
    if (!set) return std::unexpected("Topocentric house cusp antiscion direction view: " + set.error());
    return build_hc_antiscion_variant_view<WesternTopocentricHouseCuspAntiscionDirectionsViewModel>(
        *set, "Topocentric 主限弧");
}

std::expected<WesternKochHouseCuspAntiscionDirectionsViewModel, std::string>
make_western_koch_house_cusp_antiscion_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set = western::primary_directions_to_house_cusp_antiscia_koch(chart, options);
    if (!set) return std::unexpected("Koch house cusp antiscion direction view: " + set.error());
    return build_hc_antiscion_variant_view<WesternKochHouseCuspAntiscionDirectionsViewModel>(
        *set, "Koch 主限弧");
}

namespace {
template <typename View, typename Set>
View build_ext_midpoint_variant_view(const Set& set, std::string_view tail) {
    View view;
    view.entries.reserve(set.directions.size());
    for (const auto& d : set.directions) {
        std::string text{body_display_name(d.body)};
        text += "→";
        text += western::extended_midpoint_anchor_name(d.first);
        text += "/";
        text += western::extended_midpoint_anchor_name(d.second);
        if (d.opposite) text += " 对点";
        text += " 直接 " + fixed(d.direct_arc_deg, 3) + "° " +
                fixed(d.direct_years, 3) + " 年";
        text += " 逆向 " + fixed(d.converse_arc_deg, 3) + "° " +
                fixed(std::abs(d.converse_years), 3) + " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary = "十曜 · 171 对扩展中点 · " +
                   std::to_string(view.entries.size()) + " 条 " +
                   std::string(tail);
    for (std::size_t i = 0; i < view.entries.size(); ++i) {
        if (i != 0) view.entries_text += " · ";
        view.entries_text += view.entries[i];
    }
    return view;
}
}  // namespace

std::expected<WesternMeridianExtendedMidpointDirectionsViewModel, std::string>
make_western_meridian_extended_midpoint_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set = western::primary_directions_to_extended_midpoints_meridian(chart, options);
    if (!set) return std::unexpected("Meridian extended midpoint direction view: " + set.error());
    return build_ext_midpoint_variant_view<WesternMeridianExtendedMidpointDirectionsViewModel>(
        *set, "Meridian 主限弧");
}

std::expected<WesternTopocentricExtendedMidpointDirectionsViewModel, std::string>
make_western_topocentric_extended_midpoint_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set = western::primary_directions_to_extended_midpoints_topocentric(chart, options);
    if (!set) return std::unexpected("Topocentric extended midpoint direction view: " + set.error());
    return build_ext_midpoint_variant_view<WesternTopocentricExtendedMidpointDirectionsViewModel>(
        *set, "Topocentric 主限弧");
}

std::expected<WesternKochExtendedMidpointDirectionsViewModel, std::string>
make_western_koch_extended_midpoint_directions_view_model(
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set = western::primary_directions_to_extended_midpoints_koch(chart, options);
    if (!set) return std::unexpected("Koch extended midpoint direction view: " + set.error());
    return build_ext_midpoint_variant_view<WesternKochExtendedMidpointDirectionsViewModel>(
        *set, "Koch 主限弧");
}

namespace {
template <typename View, typename Set>
View build_lunar_point_variant_view(const Set& set, std::string_view tail) {
    View view;
    view.entries.reserve(set.directions.size());
    for (const auto& d : set.directions) {
        std::string text{body_display_name(d.body)};
        text += "→";
        text += western::lunar_point_name(d.point);
        text += " 直接 " + fixed(d.direct_arc_deg, 3) + "° " +
                fixed(d.direct_years, 3) + " 年";
        text += " 逆向 " + fixed(d.converse_arc_deg, 3) + "° " +
                fixed(std::abs(d.converse_years), 3) + " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary = "十曜 · 6 月球虚点 · " +
                   std::to_string(view.entries.size()) + " 条 " +
                   std::string(tail);
    for (std::size_t i = 0; i < view.entries.size(); ++i) {
        if (i != 0) view.entries_text += " · ";
        view.entries_text += view.entries[i];
    }
    return view;
}
}  // namespace

std::expected<WesternMeridianLunarPointDirectionsViewModel, std::string>
make_western_meridian_lunar_point_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set = western::primary_directions_to_lunar_points_meridian(
        provider, chart, western::NodeModel::TrueNode, options);
    if (!set) return std::unexpected("Meridian lunar point direction view: " + set.error());
    return build_lunar_point_variant_view<WesternMeridianLunarPointDirectionsViewModel>(
        *set, "Meridian 主限弧");
}

std::expected<WesternTopocentricLunarPointDirectionsViewModel, std::string>
make_western_topocentric_lunar_point_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set = western::primary_directions_to_lunar_points_topocentric(
        provider, chart, western::NodeModel::TrueNode, options);
    if (!set) return std::unexpected("Topocentric lunar point direction view: " + set.error());
    return build_lunar_point_variant_view<WesternTopocentricLunarPointDirectionsViewModel>(
        *set, "Topocentric 主限弧");
}

std::expected<WesternKochLunarPointDirectionsViewModel, std::string>
make_western_koch_lunar_point_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options) {
    const auto set = western::primary_directions_to_lunar_points_koch(
        provider, chart, western::NodeModel::TrueNode, options);
    if (!set) return std::unexpected("Koch lunar point direction view: " + set.error());
    return build_lunar_point_variant_view<WesternKochLunarPointDirectionsViewModel>(
        *set, "Koch 主限弧");
}






std::expected<WesternFirdariaViewModel, std::string>
make_western_firdaria_view_model(
    const western::Chart& chart, double target_jd_tdb,
    const western::FirdariaOptions& options) {
    const auto periods =
        western::firdaria_periods(chart, options);
    if (!periods) {
        return std::unexpected(
            "firdaria view: " + periods.error());
    }
    const auto moment =
        western::firdaria_at(chart, target_jd_tdb, options);
    if (!moment) {
        return std::unexpected(
            "firdaria view: " + moment.error());
    }
    const auto range_text =
        [](double start_age, double end_age) {
            return fixed(start_age, 3) + "–" +
                   fixed(end_age, 3) + " 岁";
        };
    WesternFirdariaViewModel view;
    view.natal_jd_tdb = periods->natal_jd_tdb;
    view.target_jd_tdb = target_jd_tdb;
    view.age_years = moment->age_years;
    view.day_chart = periods->day_chart;
    view.major_ruler = moment->major.ruler;
    view.summary =
        "目标 " + fixed(moment->age_years, 3) + " 岁 · " +
        (periods->day_chart ? "昼生" : "夜生") +
        " · 主周期 " +
        std::string{western::firdaria_ruler_name(
            moment->major.ruler)} +
        " " +
        range_text(moment->major.start_age_years,
                   moment->major.end_age_years);
    if (moment->subperiod) {
        view.subperiod_ruler =
            moment->subperiod->ruler;
        view.summary +=
            " · 子周期 " +
            std::string{western::firdaria_ruler_name(
                moment->subperiod->ruler)} +
            " " +
            range_text(moment->subperiod->start_age_years,
                       moment->subperiod->end_age_years);
    }
    if (moment->subsubperiod) {
        view.subsubperiod_ruler =
            moment->subsubperiod->ruler;
        view.summary +=
            " · 第三层 " +
            std::string{western::firdaria_ruler_name(
                moment->subsubperiod->ruler)} +
            " " +
            range_text(
                moment->subsubperiod->start_age_years,
                moment->subsubperiod->end_age_years);
    }
    if (moment->subsubsubperiod) {
        view.subsubsubperiod_ruler =
            moment->subsubsubperiod->ruler;
        view.summary +=
            " · 第四层 " +
            std::string{western::firdaria_ruler_name(
                moment->subsubsubperiod->ruler)} +
            " " +
            range_text(
                moment->subsubsubperiod->start_age_years,
                moment->subsubsubperiod->end_age_years);
    }
    if (moment->deeper_subperiods.size() >= 1) {
        const auto& fifth =
            moment->deeper_subperiods[0];
        view.subsubsubsubperiod_ruler = fifth.ruler;
        view.summary +=
            " · 第五层 " +
            std::string{western::firdaria_ruler_name(
                fifth.ruler)} +
            " " +
            range_text(fifth.start_age_years,
                       fifth.end_age_years);
    }
    if (moment->deeper_subperiods.size() >= 2) {
        const auto& sixth =
            moment->deeper_subperiods[1];
        view.subsubsubsubsubperiod_ruler =
            sixth.ruler;
        view.summary +=
            " · 第六层 " +
            std::string{western::firdaria_ruler_name(
                sixth.ruler)} +
            " " +
            range_text(sixth.start_age_years,
                       sixth.end_age_years);
    }
    for (const auto& major : periods->majors) {
        if (!view.periods.empty()) {
            view.periods += " · ";
        }
        view.periods +=
            std::string{western::firdaria_ruler_name(
                major.ruler)} +
            " " +
            range_text(major.start_age_years,
                       major.end_age_years);
    }
    return view;
}

std::expected<WesternProfectionViewModel, std::string>
make_western_profection_view_model(
    const western::Chart& chart, double target_jd_tdb,
    const western::ProfectionOptions& options) {
    const auto result =
        western::profection_at(chart, target_jd_tdb, options);
    if (!result) {
        return std::unexpected(
            "profection view: " + result.error());
    }
    const auto period_text =
        [](const western::ProfectionPeriod& period) {
            return "第" +
                   std::to_string(period.house) + "宫 " +
                   std::string{western::zodiac_sign_name(
                       period.sign)} +
                   " " +
                   std::string{western::profection_ruler_name(
                       period.ruler)};
        };
    WesternProfectionViewModel view;
    view.natal_jd_tdb = result->natal_jd_tdb;
    view.target_jd_tdb = result->target_jd_tdb;
    view.age_years = result->age_years;
    view.year_days = result->year_days;
    view.completed_years = result->completed_years;
    view.month_index = result->month_index;
    view.day_index = result->day_index;
    view.hour_index = result->hour_index;
    view.origin_sign = result->origin_zodiac.sign;
    view.year = result->year;
    view.month = result->month;
    view.day = result->day;
    view.hour = result->hour;
    view.converse =
        result->direction ==
        western::ProfectionDirection::Converse;
    view.thirteen_division =
        result->division ==
        western::ProfectionDivision::ThirteenEqual;
    view.summary =
        "目标 " + fixed(result->age_years, 3) +
        " 岁 · 年度 " + period_text(result->year) +
        " · 月度 " + period_text(result->month) +
        " · 日度 " + period_text(result->day) +
        " · 时度 " + period_text(result->hour);
    for (std::size_t index = 0; index < 12; ++index) {
        const double midpoint_jd =
            result->natal_jd_tdb +
            (static_cast<double>(index) + 0.5) *
                result->year_days;
        const auto year_result = western::profection_at(
            chart, midpoint_jd, options);
        if (!year_result) {
            return std::unexpected(
                "profection view: " +
                year_result.error());
        }
        if (!view.years.empty()) {
            view.years += " · ";
        }
        view.years +=
            "第" + std::to_string(index + 1) + "年 " +
            period_text(year_result->year) + " " +
            fixed(static_cast<double>(index), 3) + "–" +
            fixed(static_cast<double>(index + 1), 3) +
            " 岁";
    }
    return view;
}

std::expected<WesternZodiacalReleasingViewModel, std::string>
make_western_zodiacal_releasing_view_model(
    const western::Chart& chart, double target_jd_tdb,
    western::LotKind lot,
    const western::ZodiacalReleasingOptions& options) {
    const double natal_jd = chart.request.jd_tdb;
    if (!std::isfinite(natal_jd)) {
        return std::unexpected(
            "zodiacal releasing view: natal jd_tdb must be "
            "finite");
    }
    if (!std::isfinite(target_jd_tdb)) {
        return std::unexpected(
            "zodiacal releasing view: target jd_tdb must be "
            "finite");
    }
    if (target_jd_tdb < natal_jd) {
        return std::unexpected(
            "zodiacal releasing view: target must not be "
            "before birth");
    }
    constexpr double kSpanYears = 211.0;
    const auto set =
        western::zodiacal_releasing_from_chart(
            chart, lot, kSpanYears, options);
    if (!set) {
        return std::unexpected(
            "zodiacal releasing view: " + set.error());
    }
    if (target_jd_tdb >= set->end_jd_tdb) {
        return std::unexpected(
            "zodiacal releasing view: target is outside the "
            "211-year span");
    }
    const double year_days = set->year_days;
    const auto years_text =
        [&](double start_jd, double end_jd) {
            return fixed((start_jd - natal_jd) / year_days,
                         3) +
                   "–" +
                   fixed((end_jd - natal_jd) / year_days,
                         3) +
                   " 年";
        };
    const auto marker =
        [](const western::ZodiacalReleasingPeriod& period) {
            std::string text;
            if (period.is_major) {
                text = "（主峰）";
            } else if (period.is_peak) {
                text = "（峰值）";
            } else if (period.is_moderate) {
                text = "（中峰）";
            } else if (period.is_minor) {
                text = "（次峰）";
            } else if (period.is_angular) {
                text = "（角宫）";
            }
            if (period.is_loosing_of_the_bond) {
                text += "（LB）";
            }
            return text;
        };
    std::vector<const western::ZodiacalReleasingPeriod*>
        chain;
    const std::vector<western::ZodiacalReleasingPeriod>*
        level = &set->periods;
    while (true) {
        const western::ZodiacalReleasingPeriod* found =
            nullptr;
        for (const auto& period : *level) {
            if (target_jd_tdb >= period.start_jd_tdb &&
                target_jd_tdb < period.end_jd_tdb) {
                found = &period;
                break;
            }
        }
        if (found == nullptr) {
            break;
        }
        chain.push_back(found);
        if (found->children.empty()) {
            break;
        }
        level = &found->children;
    }
    if (chain.empty()) {
        return std::unexpected(
            "zodiacal releasing view: target is outside the "
            "released periods");
    }
    WesternZodiacalReleasingViewModel view;
    view.natal_jd_tdb = natal_jd;
    view.target_jd_tdb = target_jd_tdb;
    view.year_days = year_days;
    view.lot = lot;
    view.start_sign = set->start_zodiac.sign;
    view.summary =
        "目标 " +
        fixed((target_jd_tdb - natal_jd) / year_days, 3) +
        " 年 · 起运 " +
        std::string{western::lot_name(lot)} + " " +
        std::string{western::zodiac_sign_name(
            set->start_zodiac.sign)};
    for (const auto* period : chain) {
        view.summary +=
            " · L" + std::to_string(period->level) + " " +
            std::string{western::zodiac_sign_name(
                period->sign)} +
            " " +
            std::string{western::classical_ruler_name(
                period->ruler)} +
            " " +
            years_text(period->start_jd_tdb,
                       period->end_jd_tdb) +
            marker(*period);
        view.current.push_back(
            WesternZodiacalReleasingLevel{
                period->level,
                period->sign,
                period->ruler,
                period->start_jd_tdb,
                period->end_jd_tdb,
                period->is_loosing_of_the_bond,
                period->is_angular,
                period->is_peak,
                period->is_major,
                period->is_moderate,
                period->is_minor,
            });
    }
    for (std::size_t index = 0;
         index < set->periods.size() && index < 12;
         ++index) {
        const auto& period = set->periods[index];
        if (!view.periods.empty()) {
            view.periods += " · ";
        }
        view.periods +=
            std::string{western::zodiac_sign_name(
                period.sign)} +
            " " +
            std::string{western::classical_ruler_name(
                period.ruler)} +
            " " +
            years_text(period.start_jd_tdb,
                       period.end_jd_tdb) +
            marker(period);
    }
    return view;
}

std::expected<WesternDecennialsViewModel, std::string>
make_western_decennials_view_model(
    const western::Chart& chart, double target_jd_tdb,
    const western::DecennialsOptions& options) {
    const double natal_jd = chart.request.jd_tdb;
    if (!std::isfinite(natal_jd)) {
        return std::unexpected(
            "decennials view: natal jd_tdb must be finite");
    }
    if (!std::isfinite(target_jd_tdb)) {
        return std::unexpected(
            "decennials view: target jd_tdb must be finite");
    }
    if (target_jd_tdb < natal_jd) {
        return std::unexpected(
            "decennials view: target must not be before birth");
    }
    constexpr double kSpanYears = 75.25;
    const auto set =
        western::decennials(chart, kSpanYears, options);
    if (!set) {
        return std::unexpected(
            "decennials view: " + set.error());
    }
    if (target_jd_tdb >= set->end_jd_tdb) {
        return std::unexpected(
            "decennials view: target is outside the "
            "75.25-year span");
    }
    const double year_days = set->year_days;
    const auto years_text =
        [&](double start_jd, double end_jd) {
            return fixed((start_jd - natal_jd) / year_days,
                         3) +
                   "–" +
                   fixed((end_jd - natal_jd) / year_days,
                         3) +
                   " 年";
        };
    std::vector<const western::DecennialsPeriod*> chain;
    const std::vector<western::DecennialsPeriod>* level =
        &set->periods;
    while (true) {
        const western::DecennialsPeriod* found = nullptr;
        for (const auto& period : *level) {
            if (target_jd_tdb >= period.start_jd_tdb &&
                target_jd_tdb < period.end_jd_tdb) {
                found = &period;
                break;
            }
        }
        if (found == nullptr) {
            break;
        }
        chain.push_back(found);
        if (found->children.empty()) {
            break;
        }
        level = &found->children;
    }
    if (chain.empty()) {
        return std::unexpected(
            "decennials view: target is outside the "
            "released periods");
    }
    WesternDecennialsViewModel view;
    view.natal_jd_tdb = natal_jd;
    view.target_jd_tdb = target_jd_tdb;
    view.year_days = year_days;
    view.day_chart = set->day_chart;
    view.first_ruler = set->first_ruler;
    view.start_rule = set->start_rule;
    view.sect_light_afflicted =
        set->sect_light_afflicted;
    view.subdivision = set->subdivision;
    view.summary =
        "目标 " +
        fixed((target_jd_tdb - natal_jd) / year_days, 3) +
        " 年 · " +
        (set->day_chart ? "昼生" : "夜生") +
        " · 起运 " +
        std::string{western::classical_ruler_name(
            set->first_ruler)} +
        "（" +
        std::string{western::decennials_start_rule_name(
            set->start_rule)} +
        "）";
    for (const auto* period : chain) {
        view.summary +=
            " · L" + std::to_string(period->level) + " " +
            std::string{western::classical_ruler_name(
                period->ruler)} +
            " " +
            years_text(period->start_jd_tdb,
                       period->end_jd_tdb);
        view.current.push_back(WesternDecennialsLevel{
            period->level,
            period->ruler,
            period->start_jd_tdb,
            period->end_jd_tdb,
        });
    }
    for (const auto& period : set->periods) {
        if (!view.periods.empty()) {
            view.periods += " · ";
        }
        view.periods +=
            std::string{western::classical_ruler_name(
                period.ruler)} +
            " " +
            years_text(period.start_jd_tdb,
                       period.end_jd_tdb);
    }
    return view;
}

std::expected<WesternMedievalProfectionViewModel, std::string>
make_western_medieval_profection_view_model(
    const western::Chart& chart, double target_jd_tdb,
    const western::MedievalProfectionOptions& options) {
    const auto result =
        western::medieval_profection_at(
            chart, target_jd_tdb, options);
    if (!result) {
        return std::unexpected(
            "medieval profection view: " +
            result.error());
    }
    WesternMedievalProfectionViewModel view;
    view.natal_jd_tdb = result->natal_jd_tdb;
    view.target_jd_tdb = result->target_jd_tdb;
    view.year_days = result->year_days;
    view.age_years = result->age_years;
    view.completed_years = result->completed_years;
    view.origin_longitude_deg =
        result->origin_longitude_deg;
    view.origin_zodiac = result->origin_zodiac;
    view.converse =
        result->direction ==
        western::ProfectionDirection::Converse;
    view.shift_deg = result->shift_deg;
    view.progressed_longitude_deg =
        result->progressed_longitude_deg;
    view.progressed_zodiac = result->progressed_zodiac;
    view.year_sign = result->year_sign;
    view.year_ruler = result->year_ruler;
    view.summary =
        "目标 " + fixed(result->age_years, 3) +
        " 岁 · 推进 " +
        sign_degree_text(
            result->progressed_longitude_deg) +
        "（" + fixed(result->shift_deg, 3) +
        "°） · 年主 " +
        std::string{western::zodiac_sign_name(
            result->year_sign)} +
        " " +
        std::string{western::profection_ruler_name(
            result->year_ruler)};
    return view;
}

std::expected<WesternMedievalProfectionPointsViewModel, std::string>
make_western_medieval_profection_points_view_model(
    const western::Chart& chart,
    double target_jd_tdb,
    const western::MedievalProfectionOptions& options) {
    const auto moment =
        western::medieval_profection_at(
            chart, target_jd_tdb, options);
    if (!moment) {
        return std::unexpected(
            "medieval profection points view: " +
            moment.error());
    }
    const auto points =
        western::medieval_profection_points(
            chart, target_jd_tdb, options);
    if (!points) {
        return std::unexpected(
            "medieval profection points view: " +
            points.error());
    }
    WesternMedievalProfectionPointsViewModel view;
    view.natal_jd_tdb = moment->natal_jd_tdb;
    view.target_jd_tdb = moment->target_jd_tdb;
    view.age_years = moment->age_years;
    view.shift_deg = moment->shift_deg;
    view.points.reserve(points->size());
    for (const auto& item : *points) {
        std::string text{
            western::chart_point_name(item.point)};
        text += " 本命 ";
        text += fixed(item.natal_longitude_deg, 3);
        text += "° 推进 ";
        text += fixed(item.progressed_longitude_deg, 3);
        text += "°";
        view.points.push_back(std::move(text));
    }
    view.summary =
        "小限旋转点 " +
        std::to_string(view.points.size()) +
        " 点 · 目标 " +
        fixed(view.age_years, 3) +
        " 岁 · 位移 " +
        fixed(view.shift_deg, 3) + "°";
    for (std::size_t index = 0;
         index < view.points.size(); ++index) {
        if (index != 0) {
            view.points_text += " · ";
        }
        view.points_text += view.points[index];
    }
    return view;
}

std::expected<WesternMedievalProfectionAngleAspectViewModel,
             std::string>
make_western_medieval_profection_angle_aspect_view_model(
    const western::Chart& chart,
    const western::MedievalProfectionAspectOptions& options) {
    const auto events =
        western::medieval_profection_angle_aspects(
            chart, options);
    if (!events) {
        return std::unexpected(
            "medieval profection angle aspect view: " +
            events.error());
    }
    WesternMedievalProfectionAngleAspectViewModel view;
    view.entries.reserve(events->size());
    for (const auto& item : *events) {
        std::string text = "年龄 ";
        text += fixed(item.age_years, 3);
        text += " 岁 ";
        text += western::chart_point_name(item.point);
        text += ' ';
        text += western::aspect_name(item.aspect);
        text += " 推进 ";
        text += fixed(
            item.progressed_longitude_deg, 3);
        text += "°";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "小限角点相位 " +
        std::to_string(view.entries.size()) + " 条";
    if (!events->empty()) {
        view.summary += " · 年龄 " +
                        fixed(events->front().age_years, 3) +
                        "–" +
                        fixed(events->back().age_years, 3) +
                        " 岁";
    }
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternMedievalProfectionAspectViewModel,
             std::string>
make_western_medieval_profection_aspect_view_model(
    const western::Chart& chart,
    const western::MedievalProfectionAspectOptions& options) {
    const auto events =
        western::medieval_profection_aspects(
            chart, options);
    if (!events) {
        return std::unexpected(
            "medieval profection aspect view: " +
            events.error());
    }
    const auto body_text =
        [](Body body) -> std::string {
            const auto found = std::find(
                western::kBodyOrder.begin(),
                western::kBodyOrder.end(), body);
            if (found == western::kBodyOrder.end()) {
                return {};
            }
            return std::string{
                kBodyNames[static_cast<std::size_t>(
                    found - western::kBodyOrder.begin())]};
        };
    WesternMedievalProfectionAspectViewModel view;
    view.entries.reserve(events->size());
    for (const auto& item : *events) {
        std::string text = "年龄 ";
        text += fixed(item.age_years, 3);
        text += " 岁 ";
        text += body_text(item.body);
        text += ' ';
        text += western::aspect_name(item.aspect);
        text += " 推进 ";
        text += fixed(
            item.progressed_longitude_deg, 3);
        text += "°";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "小限行星相位 " +
        std::to_string(view.entries.size()) + " 条";
    if (!events->empty()) {
        view.summary += " · 年龄 " +
                        fixed(events->front().age_years, 3) +
                        "–" +
                        fixed(events->back().age_years, 3) +
                        " 岁";
    }
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternMedievalProfectionLotAspectViewModel,
             std::string>
make_western_medieval_profection_lot_aspect_view_model(
    const western::Chart& chart,
    const western::MedievalProfectionAspectOptions& options) {
    const auto events =
        western::medieval_profection_lot_aspects(
            chart, options);
    if (!events) {
        return std::unexpected(
            "medieval profection lot aspect view: " +
            events.error());
    }
    WesternMedievalProfectionLotAspectViewModel view;
    view.entries.reserve(events->size());
    for (const auto& item : *events) {
        std::string text = "年龄 ";
        text += fixed(item.age_years, 3);
        text += " 岁 ";
        text += western::lot_name(item.lot);
        text += ' ';
        text += western::aspect_name(item.aspect);
        text += " 推进 ";
        text += fixed(
            item.progressed_longitude_deg, 3);
        text += "°";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "小限福点相位 " +
        std::to_string(view.entries.size()) + " 条";
    if (!events->empty()) {
        view.summary += " · 年龄 " +
                        fixed(events->front().age_years, 3) +
                        "–" +
                        fixed(events->back().age_years, 3) +
                        " 岁";
    }
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternMedievalProfectionHermeticLotAspectViewModel,
             std::string>
make_western_medieval_profection_hermetic_lot_aspect_view_model(
    const western::Chart& chart,
    const western::MedievalProfectionAspectOptions& options) {
    const auto events =
        western::medieval_profection_hermetic_lot_aspects(
            chart, options);
    if (!events) {
        return std::unexpected(
            "medieval profection hermetic lot aspect view: " +
            events.error());
    }
    WesternMedievalProfectionHermeticLotAspectViewModel view;
    view.entries.reserve(events->size());
    for (const auto& item : *events) {
        std::string text = "年龄 ";
        text += fixed(item.age_years, 3);
        text += " 岁 ";
        text += western::lot_name(item.lot);
        text += ' ';
        text += western::aspect_name(item.aspect);
        text += " 推进 ";
        text += fixed(
            item.progressed_longitude_deg, 3);
        text += "°";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "小限赫尔墨斯点相位 " +
        std::to_string(view.entries.size()) + " 条";
    if (!events->empty()) {
        view.summary += " · 年龄 " +
                        fixed(events->front().age_years, 3) +
                        "–" +
                        fixed(events->back().age_years, 3) +
                        " 岁";
    }
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternDraconicChartViewModel, std::string>
make_western_draconic_chart_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart) {
    const auto draconic =
        western::build_draconic_chart(
            provider, chart,
            western::NodeModel::TrueNode);
    if (!draconic) {
        return std::unexpected(
            "draconic chart view: " + draconic.error());
    }
    WesternDraconicChartViewModel view;
    const auto longitude =
        [](const western::Chart& c,
           std::size_t index) -> double {
            if (index < western::kBodyCount) {
                return c.bodies[index]
                    .ecliptic.longitude_deg;
            }
            if (index == western::kBodyCount) {
                return c.angles.ascendant_deg;
            }
            return c.angles.midheaven_deg;
        };
    view.entries.reserve(western::kChartPointCount);
    for (std::size_t index = 0;
         index < western::kChartPointCount; ++index) {
        std::string text{
            western::chart_point_name(
                static_cast<western::ChartPoint>(index))};
        text += " 本命 ";
        text += fixed(longitude(chart, index), 3);
        text += "° 龙首 ";
        text += fixed(
            longitude(draconic->chart, index), 3);
        text += "°";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "龙首盘 · 真交点 · 北交点 " +
        fixed(draconic->node_longitude_deg, 3) +
        "° · 12 锚点";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternSiderealChartViewModel, std::string>
make_western_sidereal_chart_view_model(
    const western::Chart& chart,
    qizheng::AyanamsaSystem system,
    qizheng::AyanamsaKind kind) {
    const auto sidereal =
        western::sidereal_chart(chart, system, kind);
    if (!sidereal) {
        return std::unexpected(
            "sidereal chart view: " + sidereal.error());
    }
    WesternSiderealChartViewModel view;
    view.system = sidereal->system;
    view.kind = sidereal->kind;
    view.ayanamsa_deg = sidereal->ayanamsa_deg;
    view.ayanamsa_speed_deg_per_day =
        sidereal->ayanamsa_speed_deg_per_day;
    const auto longitude =
        [](const western::Chart& c,
           std::size_t index) -> double {
            if (index < western::kBodyCount) {
                return c.bodies[index]
                    .ecliptic.longitude_deg;
            }
            if (index == western::kBodyCount) {
                return c.angles.ascendant_deg;
            }
            return c.angles.midheaven_deg;
        };
    view.entries.reserve(western::kChartPointCount);
    for (std::size_t index = 0;
         index < western::kChartPointCount; ++index) {
        std::string text{
            western::chart_point_name(
                static_cast<western::ChartPoint>(index))};
        text += " 本命 ";
        text += fixed(longitude(chart, index), 3);
        text += "° 恒星 ";
        text += fixed(
            longitude(sidereal->chart, index), 3);
        text += "°";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "恒星黄道 · " +
        std::string{
            qizheng::ayanamsa_system_name(
                sidereal->system)} +
        " · " +
        std::string{
            qizheng::ayanamsa_kind_name(
                sidereal->kind)} +
        " · 黄经偏移 " +
        fixed(sidereal->ayanamsa_deg, 3) +
        "° · " +
        std::to_string(view.entries.size()) +
        " 锚点";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternSpicaSiderealChartViewModel, std::string>
make_western_spica_sidereal_chart_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart) {
    const auto sidereal =
        western::spica_sidereal_chart(provider, chart);
    if (!sidereal) {
        return std::unexpected(
            "spica sidereal chart view: " +
            sidereal.error());
    }
    WesternSpicaSiderealChartViewModel view;
    view.ayanamsa_deg = sidereal->ayanamsa_deg;
    view.ayanamsa_speed_deg_per_day =
        sidereal->ayanamsa_speed_deg_per_day;
    const auto longitude =
        [](const western::Chart& c,
           std::size_t index) -> double {
            if (index < western::kBodyCount) {
                return c.bodies[index]
                    .ecliptic.longitude_deg;
            }
            if (index == western::kBodyCount) {
                return c.angles.ascendant_deg;
            }
            return c.angles.midheaven_deg;
        };
    view.entries.reserve(western::kChartPointCount);
    for (std::size_t index = 0;
         index < western::kChartPointCount; ++index) {
        std::string text{
            western::chart_point_name(
                static_cast<western::ChartPoint>(index))};
        text += " 本命 ";
        text += fixed(longitude(chart, index), 3);
        text += "° 恒星 ";
        text += fixed(
            longitude(sidereal->chart, index), 3);
        text += "°";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "恒星黄道 · Spica 定义 · 黄经偏移 " +
        fixed(sidereal->ayanamsa_deg, 3) +
        "° · " +
        std::to_string(view.entries.size()) +
        " 锚点";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternStarDefinedSiderealChartViewModel, std::string>
make_western_star_defined_sidereal_chart_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    western::FixedStar star,
    double sidereal_longitude_deg) {
    const auto sidereal =
        western::star_sidereal_chart(
            provider, star, sidereal_longitude_deg,
            chart);
    if (!sidereal) {
        return std::unexpected(
            "star defined sidereal chart view: " +
            sidereal.error());
    }
    WesternStarDefinedSiderealChartViewModel view;
    view.star = sidereal->star;
    view.sidereal_longitude_deg =
        sidereal->sidereal_longitude_deg;
    view.ayanamsa_deg = sidereal->ayanamsa_deg;
    view.ayanamsa_speed_deg_per_day =
        sidereal->ayanamsa_speed_deg_per_day;
    const auto longitude =
        [](const western::Chart& c,
           std::size_t index) -> double {
            if (index < western::kBodyCount) {
                return c.bodies[index]
                    .ecliptic.longitude_deg;
            }
            if (index == western::kBodyCount) {
                return c.angles.ascendant_deg;
            }
            return c.angles.midheaven_deg;
        };
    view.entries.reserve(western::kChartPointCount);
    for (std::size_t index = 0;
         index < western::kChartPointCount; ++index) {
        std::string text{
            western::chart_point_name(
                static_cast<western::ChartPoint>(index))};
        text += " 本命 ";
        text += fixed(longitude(chart, index), 3);
        text += "° 恒星 ";
        text += fixed(
            longitude(sidereal->chart, index), 3);
        text += "°";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "恒星黄道 · " +
        std::string{
            western::fixed_star_name(sidereal->star)} +
        " 定义 " +
        fixed(sidereal->sidereal_longitude_deg, 3) +
        "° · 黄经偏移 " +
        fixed(sidereal->ayanamsa_deg, 3) +
        "° · " +
        std::to_string(view.entries.size()) +
        " 锚点";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternNamedDynamicSiderealChartViewModel, std::string>
make_western_named_dynamic_sidereal_chart_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    western::NamedDynamicAyanamsa ayanamsa) {
    const auto sidereal =
        western::named_dynamic_sidereal_chart(
            provider, chart, ayanamsa);
    if (!sidereal) {
        return std::unexpected(
            "named dynamic sidereal chart view: " +
            sidereal.error());
    }
    WesternNamedDynamicSiderealChartViewModel view;
    view.ayanamsa = sidereal->ayanamsa;
    view.ayanamsa_deg = sidereal->ayanamsa_deg;
    view.ayanamsa_speed_deg_per_day =
        sidereal->ayanamsa_speed_deg_per_day;
    const auto longitude =
        [](const western::Chart& c,
           std::size_t index) -> double {
            if (index < western::kBodyCount) {
                return c.bodies[index]
                    .ecliptic.longitude_deg;
            }
            if (index == western::kBodyCount) {
                return c.angles.ascendant_deg;
            }
            return c.angles.midheaven_deg;
        };
    view.entries.reserve(western::kChartPointCount);
    for (std::size_t index = 0;
         index < western::kChartPointCount; ++index) {
        std::string text{
            western::chart_point_name(
                static_cast<western::ChartPoint>(index))};
        text += " 本命 ";
        text += fixed(longitude(chart, index), 3);
        text += "° 恒星 ";
        text += fixed(
            longitude(sidereal->chart, index), 3);
        text += "°";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "恒星黄道 · " +
        std::string{western::named_dynamic_ayanamsa_name(
            sidereal->ayanamsa)} +
        " 定义 · 黄经偏移 " +
        fixed(sidereal->ayanamsa_deg, 3) +
        "° · " +
        std::to_string(view.entries.size()) +
        " 锚点";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternAnchoredSiderealChartViewModel, std::string>
make_western_anchored_sidereal_chart_view_model(
    const western::Chart& chart,
    const qizheng::AyanamsaAnchor& anchor,
    qizheng::AyanamsaKind kind) {
    const auto sidereal =
        western::sidereal_chart(chart, anchor, kind);
    if (!sidereal) {
        return std::unexpected(
            "anchored sidereal chart view: " +
            sidereal.error());
    }
    WesternAnchoredSiderealChartViewModel view;
    view.anchor = sidereal->anchor;
    view.kind = sidereal->kind;
    view.ayanamsa_deg = sidereal->ayanamsa_deg;
    view.ayanamsa_speed_deg_per_day =
        sidereal->ayanamsa_speed_deg_per_day;
    const auto longitude =
        [](const western::Chart& c,
           std::size_t index) -> double {
            if (index < western::kBodyCount) {
                return c.bodies[index]
                    .ecliptic.longitude_deg;
            }
            if (index == western::kBodyCount) {
                return c.angles.ascendant_deg;
            }
            return c.angles.midheaven_deg;
        };
    view.entries.reserve(western::kChartPointCount);
    for (std::size_t index = 0;
         index < western::kChartPointCount; ++index) {
        std::string text{
            western::chart_point_name(
                static_cast<western::ChartPoint>(index))};
        text += " 本命 ";
        text += fixed(longitude(chart, index), 3);
        text += "° 恒星 ";
        text += fixed(
            longitude(sidereal->chart, index), 3);
        text += "°";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "恒星黄道 · 自定义锚点 JD " +
        fixed(sidereal->anchor.jd_tt, 3) + " " +
        fixed(sidereal->anchor.ayanamsa_deg, 3) +
        "° · " +
        std::string{qizheng::ayanamsa_kind_name(
            sidereal->kind)} +
        " · 黄经偏移 " +
        fixed(sidereal->ayanamsa_deg, 3) +
        "° · " +
        std::to_string(view.entries.size()) +
        " 锚点";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternHarmonicChartViewModel, std::string>
make_western_harmonic_chart_view_model(
    const western::Chart& chart,
    std::uint32_t harmonic,
    const western::HarmonicChartOptions& options) {
    const auto harmonic_chart =
        western::build_harmonic_chart(chart, harmonic, options);
    if (!harmonic_chart) {
        return std::unexpected(
            "harmonic chart view: " +
            harmonic_chart.error());
    }
    WesternHarmonicChartViewModel view;
    const auto longitude =
        [](const western::Chart& c,
           std::size_t index) -> double {
            if (index < western::kBodyCount) {
                return c.bodies[index]
                    .ecliptic.longitude_deg;
            }
            if (index == western::kBodyCount) {
                return c.angles.ascendant_deg;
            }
            return c.angles.midheaven_deg;
        };
    view.entries.reserve(western::kChartPointCount);
    for (std::size_t index = 0;
         index < western::kChartPointCount; ++index) {
        std::string text{
            western::chart_point_name(
                static_cast<western::ChartPoint>(index))};
        text += " 本命 ";
        text += fixed(longitude(chart, index), 3);
        text += "° 泛音 ";
        text += fixed(
            harmonic_chart->points[index].longitude_deg, 3);
        text += "°";
        view.entries.push_back(std::move(text));
    }
    view.aspects.reserve(harmonic_chart->aspects.size());
    for (const auto& aspect : harmonic_chart->aspects) {
        std::string text{
            western::chart_point_name(aspect.first)};
        text += ' ';
        text += western::aspect_name(aspect.kind);
        text += ' ';
        text += western::chart_point_name(aspect.second);
        text += " 分离 " +
                fixed(aspect.separation_deg, 3) +
                "° 容许 " +
                fixed(aspect.orb_deg, 3) + "°";
        view.aspects.push_back(std::move(text));
    }
    view.summary =
        "泛音盘 H" +
        std::to_string(harmonic_chart->harmonic) +
        " · 12 锚点 · " +
        std::to_string(view.aspects.size()) + " 相位";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    for (std::size_t index = 0;
         index < view.aspects.size(); ++index) {
        if (index != 0) {
            view.aspects_text += " · ";
        }
        view.aspects_text += view.aspects[index];
    }
    return view;
}

std::expected<WesternMidpointViewModel, std::string>
make_western_midpoint_view_model(
    const western::Chart& chart) {
    const auto set = western::chart_midpoints(chart);
    if (!set) {
        return std::unexpected(
            "midpoint chart view: " + set.error());
    }
    WesternMidpointViewModel view;
    view.entries.reserve(set->positions.size());
    for (const auto& item : set->positions) {
        std::string text{
            western::midpoint_anchor_name(item.first)};
        text += '/';
        text += western::midpoint_anchor_name(item.second);
        text += " 直接 ";
        text += fixed(item.direct_longitude_deg, 3);
        text += "° ";
        text += sign_degree_text(
            item.direct_longitude_deg);
        text += ' ';
        text += std::to_string(item.direct_house);
        text += "宫 对点 ";
        text += fixed(item.opposite_longitude_deg, 3);
        text += "° ";
        text += sign_degree_text(
            item.opposite_longitude_deg);
        text += ' ';
        text += std::to_string(item.opposite_house);
        text += "宫";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "中点表 " +
        std::to_string(view.entries.size()) +
        " 对 · 12 锚点";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternMidpointAspectViewModel, std::string>
make_western_midpoint_aspect_view_model(
    const western::Chart& chart,
    const western::MidpointAspectOptions& options) {
    const auto set =
        western::midpoint_aspects(chart, options);
    if (!set) {
        return std::unexpected(
            "midpoint aspect view: " + set.error());
    }
    WesternMidpointAspectViewModel view;
    view.entries.reserve(set->aspects.size());
    for (const auto& aspect : set->aspects) {
        std::string text{
            western::midpoint_anchor_name(
                aspect.first)};
        text += '/';
        text += western::midpoint_anchor_name(
            aspect.second);
        text += ' ';
        text += western::aspect_name(aspect.kind);
        text += ' ';
        text += western::midpoint_anchor_name(
            aspect.trigger);
        text += ' ';
        text +=
            aspect.pole ==
                    western::MidpointPole::Direct
                ? "直接"
                : "对点";
        text += " 中点 ";
        text += fixed(
            aspect.midpoint_longitude_deg, 3);
        text += "° 分离 " +
                fixed(aspect.separation_deg, 3) +
                "° 容许 " +
                fixed(aspect.orb_deg, 3) + "°";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "中点相位 " +
        std::to_string(view.entries.size()) +
        " 条 · 容许 " +
        fixed(set->allowed_orb_deg, 3) + "°";
    if (set->include_opposite) {
        view.summary += " · 含对点";
    }
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternExtendedMidpointViewModel, std::string>
make_western_extended_midpoint_view_model(
    const western::Chart& chart) {
    const auto set =
        western::chart_midpoints_extended(chart);
    if (!set) {
        return std::unexpected(
            "extended midpoint view: " + set.error());
    }
    WesternExtendedMidpointViewModel view;
    view.entries.reserve(set->positions.size());
    for (const auto& item : set->positions) {
        std::string text{
            western::extended_midpoint_anchor_name(
                item.first)};
        text += '/';
        text += western::extended_midpoint_anchor_name(
            item.second);
        text += " 直接 ";
        text += fixed(item.direct_longitude_deg, 3);
        text += "° ";
        text += sign_degree_text(
            item.direct_longitude_deg);
        text += ' ';
        text += std::to_string(item.direct_house);
        text += "宫 对点 ";
        text += fixed(item.opposite_longitude_deg, 3);
        text += "° ";
        text += sign_degree_text(
            item.opposite_longitude_deg);
        text += ' ';
        text += std::to_string(item.opposite_house);
        text += "宫";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "扩展中点表 " +
        std::to_string(view.entries.size()) +
        " 对 · 19 锚点";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternExtendedMidpointAspectViewModel,
             std::string>
make_western_extended_midpoint_aspect_view_model(
    const western::Chart& chart,
    const western::MidpointAspectOptions& options) {
    const auto set =
        western::midpoint_aspects_extended(chart, options);
    if (!set) {
        return std::unexpected(
            "extended midpoint aspect view: " +
            set.error());
    }
    WesternExtendedMidpointAspectViewModel view;
    view.entries.reserve(set->aspects.size());
    for (const auto& aspect : set->aspects) {
        std::string text{
            western::extended_midpoint_anchor_name(
                aspect.first)};
        text += '/';
        text += western::extended_midpoint_anchor_name(
            aspect.second);
        text += ' ';
        text += western::aspect_name(aspect.kind);
        text += ' ';
        text += western::extended_midpoint_anchor_name(
            aspect.trigger);
        text += ' ';
        text +=
            aspect.pole ==
                    western::MidpointPole::Direct
                ? "直接"
                : "对点";
        text += " 中点 ";
        text += fixed(
            aspect.midpoint_longitude_deg, 3);
        text += "° 分离 " +
                fixed(aspect.separation_deg, 3) +
                "° 容许 " +
                fixed(aspect.orb_deg, 3) + "°";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "扩展中点相位 " +
        std::to_string(view.entries.size()) +
        " 条 · 容许 " +
        fixed(set->allowed_orb_deg, 3) + "°";
    if (set->include_opposite) {
        view.summary += " · 含对点";
    }
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternMidpointToMidpointAspectViewModel,
             std::string>
make_western_midpoint_to_midpoint_aspect_view_model(
    const western::Chart& chart,
    const western::MidpointToMidpointAspectOptions& options) {
    const auto set =
        western::midpoint_to_midpoint_aspects(
            chart, options);
    if (!set) {
        return std::unexpected(
            "midpoint to midpoint aspect view: " +
            set.error());
    }
    WesternMidpointToMidpointAspectViewModel view;
    view.entries.reserve(set->aspects.size());
    for (const auto& aspect : set->aspects) {
        std::string text{
            western::midpoint_anchor_name(
                aspect.first)};
        text += '/';
        text += western::midpoint_anchor_name(
            aspect.second);
        text += ' ';
        text += western::aspect_name(aspect.kind);
        text += ' ';
        text += western::midpoint_anchor_name(
            aspect.third);
        text += '/';
        text += western::midpoint_anchor_name(
            aspect.fourth);
        text += ' ';
        text +=
            aspect.pole ==
                    western::MidpointPole::Direct
                ? "直接"
                : "对点";
        text += " 中点 " +
                fixed(
                    aspect.first_midpoint_longitude_deg,
                    3) +
                "°/" +
                fixed(
                    aspect.second_midpoint_longitude_deg,
                    3) +
                "°";
        text += " 分离 " +
                fixed(aspect.separation_deg, 3) +
                "° 容许 " +
                fixed(aspect.orb_deg, 3) + "°";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "中点间相位 " +
        std::to_string(view.entries.size()) +
        " 条 · 容许 " +
        fixed(set->allowed_orb_deg, 3) + "°";
    if (set->include_opposite) {
        view.summary += " · 含对点";
    }
    if (set->exclude_shared_anchors) {
        view.summary += " · 排除共锚";
    }
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<
    WesternExtendedMidpointToMidpointAspectViewModel,
    std::string>
make_western_extended_midpoint_to_midpoint_aspect_view_model(
    const western::Chart& chart,
    const western::MidpointToMidpointAspectOptions& options) {
    const auto set =
        western::midpoint_to_midpoint_aspects_extended(
            chart, options);
    if (!set) {
        return std::unexpected(
            "extended midpoint to midpoint aspect view: " +
            set.error());
    }
    WesternExtendedMidpointToMidpointAspectViewModel view;
    view.entries.reserve(set->aspects.size());
    for (const auto& aspect : set->aspects) {
        std::string text{
            western::extended_midpoint_anchor_name(
                aspect.first)};
        text += '/';
        text += western::extended_midpoint_anchor_name(
            aspect.second);
        text += ' ';
        text += western::aspect_name(aspect.kind);
        text += ' ';
        text += western::extended_midpoint_anchor_name(
            aspect.third);
        text += '/';
        text += western::extended_midpoint_anchor_name(
            aspect.fourth);
        text += ' ';
        text +=
            aspect.pole ==
                    western::MidpointPole::Direct
                ? "直接"
                : "对点";
        text += " 中点 " +
                fixed(
                    aspect.first_midpoint_longitude_deg,
                    3) +
                "°/" +
                fixed(
                    aspect.second_midpoint_longitude_deg,
                    3) +
                "°";
        text += " 分离 " +
                fixed(aspect.separation_deg, 3) +
                "° 容许 " +
                fixed(aspect.orb_deg, 3) + "°";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "扩展中点间相位 " +
        std::to_string(view.entries.size()) +
        " 条 · 容许 " +
        fixed(set->allowed_orb_deg, 3) + "°";
    if (set->include_opposite) {
        view.summary += " · 含对点";
    }
    if (set->exclude_shared_anchors) {
        view.summary += " · 排除共锚";
    }
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternDial90ViewModel, std::string>
make_western_dial90_view_model(
    const western::Chart& chart,
    const western::Dial90Options& options) {
    const auto set = western::dial90(chart, options);
    if (!set) {
        return std::unexpected(
            "dial 90 view: " + set.error());
    }
    WesternDial90ViewModel view;
    view.entries.reserve(set->points.size());
    for (const auto& item : set->points) {
        std::string text{
            western::chart_point_name(item.point)};
        text += " 黄经 " +
                fixed(item.longitude_deg, 3) +
                "° 盘位 " +
                fixed(item.dial_position_deg, 3) + "°";
        view.entries.push_back(std::move(text));
    }
    view.contacts.reserve(set->contacts.size());
    for (const auto& item : set->contacts) {
        std::string text{
            western::chart_point_name(item.first)};
        text += ' ';
        text += western::aspect_name(item.kind);
        text += ' ';
        text += western::chart_point_name(item.second);
        text += " 分离 " +
                fixed(item.separation_deg, 3) +
                "° 容许 " +
                fixed(item.orb_deg, 3) + "°";
        view.contacts.push_back(std::move(text));
    }
    for (const auto& entry : set->midpoint_tree) {
        for (const auto& picture : entry.pictures) {
            std::string text{
                western::chart_point_name(
                    picture.focus)};
            text += ' ';
            text += western::chart_point_name(
                picture.first);
            text += '/';
            text += western::chart_point_name(
                picture.second);
            text += ' ';
            text += western::aspect_name(picture.kind);
            text += " 中点 " +
                    fixed(
                        picture.midpoint_longitude_deg,
                        3) +
                    "° 盘位 " +
                    fixed(
                        picture
                            .midpoint_dial_position_deg,
                        3) +
                    "° 分离 " +
                    fixed(picture.separation_deg, 3) +
                    "° 容许 " +
                    fixed(picture.orb_deg, 3) + "°";
            view.midpoint_tree.push_back(
                std::move(text));
        }
    }
    view.summary =
        "90°盘 12 锚点 · " +
        std::to_string(view.contacts.size()) +
        " 接触 · " +
        std::to_string(view.midpoint_tree.size()) +
        " 图像 · 容许 " +
        fixed(set->allowed_orb_deg, 3) + "°";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    for (std::size_t index = 0;
         index < view.contacts.size(); ++index) {
        if (index != 0) {
            view.contacts_text += " · ";
        }
        view.contacts_text += view.contacts[index];
    }
    for (std::size_t index = 0;
         index < view.midpoint_tree.size(); ++index) {
        if (index != 0) {
            view.midpoint_tree_text += " · ";
        }
        view.midpoint_tree_text +=
            view.midpoint_tree[index];
    }
    return view;
}

std::expected<WesternFoldedDialViewModel, std::string>
make_western_folded_dial_view_model(
    const western::Chart& chart,
    western::MidpointDialKind dial,
    const western::MidpointDialOptions& options) {
    const auto set =
        western::midpoint_dial(chart, dial, options);
    if (!set) {
        return std::unexpected(
            "folded dial view: " + set.error());
    }
    WesternFoldedDialViewModel view;
    const auto dial_name =
        [](western::MidpointDialKind kind) -> std::string {
            return kind ==
                           western::MidpointDialKind::
                               FortyFive
                       ? "45°折叠盘"
                       : "22.5°折叠盘";
        };
    view.entries.reserve(set->points.size());
    for (const auto& item : set->points) {
        std::string text{
            western::chart_point_name(item.point)};
        text += " 黄经 " +
                fixed(item.longitude_deg, 3) +
                "° 盘位 " +
                fixed(item.dial_position_deg, 3) + "°";
        view.entries.push_back(std::move(text));
    }
    view.contacts.reserve(set->contacts.size());
    for (const auto& item : set->contacts) {
        std::string text{
            western::chart_point_name(item.first)};
        text += ' ';
        text += western::chart_point_name(item.second);
        text += " 精确 " +
                fixed(item.exact_angle_deg, 3) +
                "° 分离 " +
                fixed(item.separation_deg, 3) +
                "° 容许 " +
                fixed(item.orb_deg, 3) + "°";
        view.contacts.push_back(std::move(text));
    }
    for (const auto& entry : set->midpoint_tree) {
        for (const auto& picture : entry.pictures) {
            std::string text{
                western::chart_point_name(
                    picture.focus)};
            text += ' ';
            text += western::chart_point_name(
                picture.first);
            text += '/';
            text += western::chart_point_name(
                picture.second);
            text += " 精确 " +
                    fixed(
                        picture.exact_angle_deg,
                        3) +
                    "° 中点 " +
                    fixed(
                        picture.midpoint_longitude_deg,
                        3) +
                    "° 盘位 " +
                    fixed(
                        picture
                            .midpoint_dial_position_deg,
                        3) +
                    "° 分离 " +
                    fixed(picture.separation_deg, 3) +
                    "° 容许 " +
                    fixed(picture.orb_deg, 3) + "°";
            view.midpoint_tree.push_back(
                std::move(text));
        }
    }
    view.summary =
        dial_name(set->dial) + " 12 锚点 · " +
        std::to_string(view.contacts.size()) +
        " 接触 · " +
        std::to_string(view.midpoint_tree.size()) +
        " 图像 · 容许 " +
        fixed(set->allowed_orb_deg, 3) + "°";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    for (std::size_t index = 0;
         index < view.contacts.size(); ++index) {
        if (index != 0) {
            view.contacts_text += " · ";
        }
        view.contacts_text += view.contacts[index];
    }
    for (std::size_t index = 0;
         index < view.midpoint_tree.size(); ++index) {
        if (index != 0) {
            view.midpoint_tree_text += " · ";
        }
        view.midpoint_tree_text +=
            view.midpoint_tree[index];
    }
    return view;
}

std::expected<WesternExtendedDial90ViewModel, std::string>
make_western_extended_dial90_view_model(
    const western::Chart& chart,
    const western::Dial90Options& options) {
    const auto set =
        western::dial90_extended(chart, options);
    if (!set) {
        return std::unexpected(
            "extended dial 90 view: " + set.error());
    }
    WesternExtendedDial90ViewModel view;
    view.entries.reserve(set->points.size());
    for (const auto& item : set->points) {
        std::string text{
            western::extended_midpoint_anchor_name(
                item.point)};
        text += " 黄经 " +
                fixed(item.longitude_deg, 3) +
                "° 盘位 " +
                fixed(item.dial_position_deg, 3) + "°";
        view.entries.push_back(std::move(text));
    }
    view.contacts.reserve(set->contacts.size());
    for (const auto& item : set->contacts) {
        std::string text{
            western::extended_midpoint_anchor_name(
                item.first)};
        text += ' ';
        text += western::aspect_name(item.kind);
        text += ' ';
        text += western::extended_midpoint_anchor_name(
            item.second);
        text += " 分离 " +
                fixed(item.separation_deg, 3) +
                "° 容许 " +
                fixed(item.orb_deg, 3) + "°";
        view.contacts.push_back(std::move(text));
    }
    for (const auto& entry : set->midpoint_tree) {
        for (const auto& picture : entry.pictures) {
            std::string text{
                western::extended_midpoint_anchor_name(
                    picture.focus)};
            text += ' ';
            text += western::extended_midpoint_anchor_name(
                picture.first);
            text += '/';
            text += western::extended_midpoint_anchor_name(
                picture.second);
            text += ' ';
            text += western::aspect_name(picture.kind);
            text += " 中点 " +
                    fixed(
                        picture.midpoint_longitude_deg,
                        3) +
                    "° 盘位 " +
                    fixed(
                        picture
                            .midpoint_dial_position_deg,
                        3) +
                    "° 分离 " +
                    fixed(picture.separation_deg, 3) +
                    "° 容许 " +
                    fixed(picture.orb_deg, 3) + "°";
            view.midpoint_tree.push_back(
                std::move(text));
        }
    }
    view.summary =
        "扩展 90°盘 19 锚点 · " +
        std::to_string(view.contacts.size()) +
        " 接触 · " +
        std::to_string(view.midpoint_tree.size()) +
        " 图像 · 容许 " +
        fixed(set->allowed_orb_deg, 3) + "°";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    for (std::size_t index = 0;
         index < view.contacts.size(); ++index) {
        if (index != 0) {
            view.contacts_text += " · ";
        }
        view.contacts_text += view.contacts[index];
    }
    for (std::size_t index = 0;
         index < view.midpoint_tree.size(); ++index) {
        if (index != 0) {
            view.midpoint_tree_text += " · ";
        }
        view.midpoint_tree_text +=
            view.midpoint_tree[index];
    }
    return view;
}

std::expected<WesternExtendedFoldedDialViewModel,
             std::string>
make_western_extended_folded_dial_view_model(
    const western::Chart& chart,
    western::MidpointDialKind dial,
    const western::MidpointDialOptions& options) {
    const auto set =
        western::midpoint_dial_extended(
            chart, dial, options);
    if (!set) {
        return std::unexpected(
            "extended folded dial view: " +
            set.error());
    }
    WesternExtendedFoldedDialViewModel view;
    const auto dial_name =
        [](western::MidpointDialKind kind) -> std::string {
            return kind ==
                           western::MidpointDialKind::
                               FortyFive
                       ? "扩展 45°折叠盘"
                       : "扩展 22.5°折叠盘";
        };
    view.entries.reserve(set->points.size());
    for (const auto& item : set->points) {
        std::string text{
            western::extended_midpoint_anchor_name(
                item.point)};
        text += " 黄经 " +
                fixed(item.longitude_deg, 3) +
                "° 盘位 " +
                fixed(item.dial_position_deg, 3) + "°";
        view.entries.push_back(std::move(text));
    }
    view.contacts.reserve(set->contacts.size());
    for (const auto& item : set->contacts) {
        std::string text{
            western::extended_midpoint_anchor_name(
                item.first)};
        text += ' ';
        text += western::extended_midpoint_anchor_name(
            item.second);
        text += " 精确 " +
                fixed(item.exact_angle_deg, 3) +
                "° 分离 " +
                fixed(item.separation_deg, 3) +
                "° 容许 " +
                fixed(item.orb_deg, 3) + "°";
        view.contacts.push_back(std::move(text));
    }
    for (const auto& entry : set->midpoint_tree) {
        for (const auto& picture : entry.pictures) {
            std::string text{
                western::extended_midpoint_anchor_name(
                    picture.focus)};
            text += ' ';
            text += western::extended_midpoint_anchor_name(
                picture.first);
            text += '/';
            text += western::extended_midpoint_anchor_name(
                picture.second);
            text += " 精确 " +
                    fixed(
                        picture.exact_angle_deg,
                        3) +
                    "° 中点 " +
                    fixed(
                        picture.midpoint_longitude_deg,
                        3) +
                    "° 盘位 " +
                    fixed(
                        picture
                            .midpoint_dial_position_deg,
                        3) +
                    "° 分离 " +
                    fixed(picture.separation_deg, 3) +
                    "° 容许 " +
                    fixed(picture.orb_deg, 3) + "°";
            view.midpoint_tree.push_back(
                std::move(text));
        }
    }
    view.summary =
        dial_name(set->dial) + " 19 锚点 · " +
        std::to_string(view.contacts.size()) +
        " 接触 · " +
        std::to_string(view.midpoint_tree.size()) +
        " 图像 · 容许 " +
        fixed(set->allowed_orb_deg, 3) + "°";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    for (std::size_t index = 0;
         index < view.contacts.size(); ++index) {
        if (index != 0) {
            view.contacts_text += " · ";
        }
        view.contacts_text += view.contacts[index];
    }
    for (std::size_t index = 0;
         index < view.midpoint_tree.size(); ++index) {
        if (index != 0) {
            view.midpoint_tree_text += " · ";
        }
        view.midpoint_tree_text +=
            view.midpoint_tree[index];
    }
    return view;
}

std::expected<WesternAspectPatternViewModel, std::string>
make_western_aspect_pattern_view_model(
    const western::Chart& chart,
    const western::AspectPatternOptions& options) {
    const auto result =
        western::aspect_patterns(chart, options);
    if (!result) {
        return std::unexpected(
            "aspect pattern view: " + result.error());
    }
    const auto body_text =
        [](qizheng::Body body) -> std::string {
            const auto found = std::find(
                western::kBodyOrder.begin(),
                western::kBodyOrder.end(), body);
            if (found == western::kBodyOrder.end()) {
                return {};
            }
            return std::string{
                kBodyNames[static_cast<std::size_t>(
                    found - western::kBodyOrder.begin())]};
        };
    WesternAspectPatternViewModel view;
    view.patterns.reserve(result->patterns.size());
    for (const auto& pattern : result->patterns) {
        std::string text{
            western::aspect_pattern_name(pattern.kind)};
        if (pattern.sign) {
            text += "（";
            text += western::zodiac_sign_name(*pattern.sign);
            text += "）";
        }
        text += " ";
        for (std::size_t index = 0;
             index < pattern.bodies.size(); ++index) {
            if (index != 0) {
                text += "、";
            }
            text += body_text(pattern.bodies[index]);
        }
        view.patterns.push_back(std::move(text));
    }
    if (view.patterns.empty()) {
        view.summary = "无相位格局";
    } else {
        view.summary =
            std::to_string(view.patterns.size()) +
            " 条相位格局：";
        for (std::size_t index = 0;
             index < view.patterns.size(); ++index) {
            if (index != 0) {
                view.summary += " · ";
            }
            view.summary += view.patterns[index];
        }
    }
    return view;
}

std::expected<WesternAspectPatternViewModel, std::string>
make_western_house_cusp_aspect_pattern_view_model(
    const western::Chart& chart,
    const western::AspectPatternOptions& options) {
    const auto result =
        western::aspect_patterns_with_house_cusps(chart, options);
    if (!result) {
        return std::unexpected(
            "house cusp aspect pattern view: " +
            result.error());
    }
    const auto body_text =
        [](qizheng::Body body) -> std::string {
            const auto found = std::find(
                western::kBodyOrder.begin(),
                western::kBodyOrder.end(), body);
            if (found == western::kBodyOrder.end()) {
                return {};
            }
            return std::string{
                kBodyNames[static_cast<std::size_t>(
                    found - western::kBodyOrder.begin())]};
        };
    const auto member_text =
        [&](western::AspectPatternHouseMember member) -> std::string {
            const auto index =
                static_cast<std::size_t>(member);
            if (index < western::kBodyCount) {
                return body_text(
                    western::kBodyOrder[index]);
            }
            return "第" +
                   std::to_string(index -
                                  western::kBodyCount +
                                  1) +
                   "宫头";
        };
    WesternAspectPatternViewModel view;
    view.patterns.reserve(result->patterns.size());
    for (const auto& pattern : result->patterns) {
        std::string text{
            western::aspect_pattern_name(pattern.kind)};
        if (pattern.sign) {
            text += "（";
            text += western::zodiac_sign_name(*pattern.sign);
            text += "）";
        }
        text += " ";
        for (std::size_t index = 0;
             index < pattern.points.size(); ++index) {
            if (index != 0) {
                text += "、";
            }
            text += member_text(pattern.points[index]);
        }
        view.patterns.push_back(std::move(text));
    }
    if (view.patterns.empty()) {
        view.summary = "无相位格局";
    } else {
        view.summary =
            std::to_string(view.patterns.size()) +
            " 条相位格局：";
        for (std::size_t index = 0;
             index < view.patterns.size(); ++index) {
            if (index != 0) {
                view.summary += " · ";
            }
            view.summary += view.patterns[index];
        }
    }
    return view;
}

std::expected<WesternAspectPatternViewModel, std::string>
make_western_hermetic_lot_aspect_pattern_view_model(
    const western::Chart& chart,
    const western::AspectPatternOptions& options) {
    const auto result =
        western::aspect_patterns_with_hermetic_lots(
            chart, options);
    if (!result) {
        return std::unexpected(
            "hermetic lot aspect pattern view: " +
            result.error());
    }
    const auto body_text =
        [](qizheng::Body body) -> std::string {
            const auto found = std::find(
                western::kBodyOrder.begin(),
                western::kBodyOrder.end(), body);
            if (found == western::kBodyOrder.end()) {
                return {};
            }
            return std::string{
                kBodyNames[static_cast<std::size_t>(
                    found - western::kBodyOrder.begin())]};
        };
    const auto member_text =
        [&](western::AspectPatternLotMember member)
        -> std::string {
            const auto index =
                static_cast<std::size_t>(member);
            if (index < western::kBodyCount) {
                return body_text(
                    western::kBodyOrder[index]);
            }
            return std::string{
                western::lot_name(
                    static_cast<western::LotKind>(
                        index - western::kBodyCount))};
        };
    WesternAspectPatternViewModel view;
    view.patterns.reserve(result->patterns.size());
    for (const auto& pattern : result->patterns) {
        std::string text{
            western::aspect_pattern_name(pattern.kind)};
        if (pattern.sign) {
            text += "（";
            text += western::zodiac_sign_name(*pattern.sign);
            text += "）";
        }
        text += " ";
        for (std::size_t index = 0;
             index < pattern.points.size(); ++index) {
            if (index != 0) {
                text += "、";
            }
            text += member_text(pattern.points[index]);
        }
        view.patterns.push_back(std::move(text));
    }
    if (view.patterns.empty()) {
        view.summary = "无相位格局";
    } else {
        view.summary =
            std::to_string(view.patterns.size()) +
            " 条相位格局：";
        for (std::size_t index = 0;
             index < view.patterns.size(); ++index) {
            if (index != 0) {
                view.summary += " · ";
            }
            view.summary += view.patterns[index];
        }
    }
    return view;
}

std::expected<WesternAspectPatternViewModel, std::string>
make_western_auxiliary_point_aspect_pattern_view_model(
    const western::Chart& chart,
    const western::AspectPatternOptions& options) {
    const auto result =
        western::aspect_patterns_with_auxiliary_points(
            chart, options);
    if (!result) {
        return std::unexpected(
            "auxiliary point aspect pattern view: " +
            result.error());
    }
    const auto body_text =
        [](qizheng::Body body) -> std::string {
            const auto found = std::find(
                western::kBodyOrder.begin(),
                western::kBodyOrder.end(), body);
            if (found == western::kBodyOrder.end()) {
                return {};
            }
            return std::string{
                kBodyNames[static_cast<std::size_t>(
                    found - western::kBodyOrder.begin())]};
        };
    const auto member_text =
        [&](western::AspectPatternAuxiliaryPointMember member)
        -> std::string {
            const auto index =
                static_cast<std::size_t>(member);
            if (index < western::kBodyCount) {
                return body_text(
                    western::kBodyOrder[index]);
            }
            return std::string{
                western::auxiliary_point_name(
                    static_cast<western::AuxiliaryPointKind>(
                        index - western::kBodyCount))};
        };
    WesternAspectPatternViewModel view;
    view.patterns.reserve(result->patterns.size());
    for (const auto& pattern : result->patterns) {
        std::string text{
            western::aspect_pattern_name(pattern.kind)};
        if (pattern.sign) {
            text += "（";
            text += western::zodiac_sign_name(*pattern.sign);
            text += "）";
        }
        text += " ";
        for (std::size_t index = 0;
             index < pattern.points.size(); ++index) {
            if (index != 0) {
                text += "、";
            }
            text += member_text(pattern.points[index]);
        }
        view.patterns.push_back(std::move(text));
    }
    if (view.patterns.empty()) {
        view.summary = "无相位格局";
    } else {
        view.summary =
            std::to_string(view.patterns.size()) +
            " 条相位格局：";
        for (std::size_t index = 0;
             index < view.patterns.size(); ++index) {
            if (index != 0) {
                view.summary += " · ";
            }
            view.summary += view.patterns[index];
        }
    }
    return view;
}

std::expected<WesternAcgViewModel, std::string>
make_western_acg_view_model(
    const western::Chart& chart,
    const std::vector<GeoLocation>& places,
    const western::AstrocartographyOptions& options) {
    const auto set =
        western::astrocartography(chart, options);
    if (!set) {
        return std::unexpected(
            "astrocartography view: " + set.error());
    }
    const auto body_text =
        [](Body body) -> std::string {
            const auto found = std::find(
                western::kBodyOrder.begin(),
                western::kBodyOrder.end(), body);
            if (found == western::kBodyOrder.end()) {
                return {};
            }
            return std::string{
                kBodyNames[static_cast<std::size_t>(
                    found - western::kBodyOrder.begin())]};
        };
    WesternAcgViewModel view;
    view.lines.reserve(set->lines.size());
    for (const auto& line : set->lines) {
        std::string text = body_text(line.body);
        text += ' ';
        text += western::astrocartography_line_kind_name(
            line.kind);
        if (line.points.empty()) {
            text += " 无采样点";
        } else if (
            line.kind ==
                western::AstrocartographyLineKind::
                    Midheaven ||
            line.kind ==
                western::AstrocartographyLineKind::
                    ImumCoeli) {
            text += " 经度 " +
                    fixed(line.points.front()
                              .longitude_deg,
                          3) +
                    "°";
        } else {
            text += " 纬度 " +
                    fixed(line.points.front()
                              .latitude_deg,
                          3) +
                    "° 至 " +
                    fixed(line.points.back()
                              .latitude_deg,
                          3) +
                    "°（经度 " +
                    fixed(line.points.front()
                              .longitude_deg,
                          3) +
                    "°→" +
                    fixed(line.points.back()
                              .longitude_deg,
                          3) +
                    "°）";
        }
        view.lines.push_back(std::move(text));
    }
    for (std::size_t index = 0;
         index < view.lines.size(); ++index) {
        if (index != 0) {
            view.lines_text += " · ";
        }
        view.lines_text += view.lines[index];
    }
    const auto proximity =
        western::astrocartography_proximities(
            chart, places, options);
    if (!proximity) {
        return std::unexpected(
            "astrocartography view: " +
            proximity.error());
    }
    for (const auto& item : proximity->places) {
        WesternAcgProximityViewModel entry;
        entry.distance_deg = item.distance_deg;
        entry.body = item.body;
        entry.kind = item.kind;
        entry.nearest_latitude_deg =
            item.nearest_point.latitude_deg;
        entry.nearest_longitude_deg =
            item.nearest_point.longitude_deg;
        entry.text =
            "地点 纬度 " +
            fixed(item.location.latitude_deg, 3) +
            "° 经度 " +
            fixed(item.location.longitude_deg, 3) +
            "° · 最近 " + body_text(item.body) + " " +
            std::string{western::
                            astrocartography_line_kind_name(
                                item.kind)} +
            " · 距离 " +
            fixed(item.distance_deg, 3) +
            "° · 最近点 纬度 " +
            fixed(item.nearest_point.latitude_deg,
                  3) +
            "° 经度 " +
            fixed(item.nearest_point.longitude_deg,
                  3) +
            "°";
        view.proximities.push_back(std::move(entry));
    }
    for (std::size_t index = 0;
         index < view.proximities.size(); ++index) {
        if (index != 0) {
            view.proximities_text += " · ";
        }
        view.proximities_text +=
            view.proximities[index].text;
    }
    return view;
}

std::expected<WesternFixedStarViewModel, std::string>
make_western_fixed_star_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::FixedStarPositionOptions& options) {
    WesternFixedStarViewModel view;
    view.stars.reserve(western::kFixedStarCount);
    for (std::size_t index = 0;
         index < western::kFixedStarCount; ++index) {
        const auto star =
            static_cast<western::FixedStar>(index);
        const auto position =
            western::fixed_star_position(
                provider, star, chart.request.jd_tdb,
                options);
        if (!position) {
            return std::unexpected(
                "fixed star view: " + position.error());
        }
        std::string text{
            western::fixed_star_name(star)};
        text += " 黄经 " +
                fixed(position->ecliptic_longitude_deg,
                      3) +
                "°";
        text += " 黄纬 " +
                fixed(position->ecliptic_latitude_deg,
                      3) +
                "°";
        text += " 赤经 " +
                fixed(position->right_ascension_deg,
                      3) +
                "°";
        text += " 赤纬 " +
                fixed(position->declination_deg,
                      3) +
                "°";
        view.stars.push_back(std::move(text));
    }
    view.summary =
        std::to_string(view.stars.size()) +
        " 颗固定恒星：";
    for (std::size_t index = 0;
         index < view.stars.size(); ++index) {
        if (index != 0) {
            view.summary += " · ";
        }
        view.summary += view.stars[index];
    }
    return view;
}

std::expected<WesternFixedStarAspectViewModel, std::string>
make_western_fixed_star_aspect_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::FixedStarAspectOptions& options) {
    const auto set =
        western::fixed_star_aspects(provider, chart, options);
    if (!set) {
        return std::unexpected(
            "fixed star aspect view: " + set.error());
    }
    WesternFixedStarAspectViewModel view;
    view.aspects.reserve(set->aspects.size());
    for (const auto& aspect : set->aspects) {
        std::string text{
            western::fixed_star_name(aspect.star)};
        text += ' ';
        text += western::aspect_name(aspect.kind);
        text += ' ';
        text += western::chart_point_name(aspect.point);
        text += " 分离 " +
                fixed(aspect.separation_deg, 3) +
                "°";
        text += " 容许 " +
                fixed(aspect.orb_deg, 3) + "°";
        view.aspects.push_back(std::move(text));
    }
    view.summary =
        std::to_string(western::kFixedStarCount) +
        " 颗固定恒星 · " +
        std::to_string(western::kChartPointCount) +
        " 锚点 · " +
        std::to_string(view.aspects.size()) +
        " 条黄经相位";
    for (std::size_t index = 0;
         index < view.aspects.size(); ++index) {
        if (index != 0) {
            view.aspects_text += " · ";
        }
        view.aspects_text += view.aspects[index];
    }
    return view;
}

std::expected<WesternSolarTimeViewModel, std::string>
make_western_solar_time_view_model(
    const western::Chart& chart) {
    const auto apparent =
        western::apparent_solar_time(chart);
    if (!apparent) {
        return std::unexpected(
            "solar time view: " + apparent.error());
    }
    const auto mean =
        western::mean_solar_time(chart);
    if (!mean) {
        return std::unexpected(
            "solar time view: " + mean.error());
    }
    const auto equation =
        western::equation_of_time(chart);
    if (!equation) {
        return std::unexpected(
            "solar time view: " + equation.error());
    }
    WesternSolarTimeViewModel view;
    view.apparent_hour_angle_deg =
        apparent->hour_angle_deg;
    view.apparent_hours = apparent->hours;
    view.mean_hours = mean->hours;
    view.equation_hours = equation->hours;
    view.equation_degrees = equation->degrees;
    view.equation_minutes = equation->minutes;
    view.summary =
        "真太阳时 " + fixed(apparent->hours, 3) +
        " 时 · 平太阳时 " + fixed(mean->hours, 3) +
        " 时 · 均时差 " +
        fixed(equation->hours, 3) + " 时";
    view.rows = {
        WesternRow{
            "真太阳时",
            "时角 " +
                fixed(apparent->hour_angle_deg, 3) +
                "° · " +
                fixed(apparent->hours, 3) + " 时"},
        WesternRow{
            "平太阳时",
            fixed(mean->hours, 3) + " 时"},
        WesternRow{
            "均时差",
            fixed(equation->hours, 3) + " 时 · " +
                fixed(equation->degrees, 3) + "° · " +
                fixed(equation->minutes, 3) + " 分"},
    };
    for (const auto& row : view.rows) {
        if (!view.rows_text.empty()) {
            view.rows_text += " · ";
        }
        view.rows_text += row.label;
        view.rows_text += " ";
        view.rows_text += row.value;
    }
    return view;
}

std::expected<WesternFixedStarDeclinationAspectViewModel, std::string>
make_western_fixed_star_declination_aspect_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::FixedStarDeclinationAspectOptions& options) {
    const auto set =
        western::fixed_star_declination_aspects(
            provider, chart, options);
    if (!set) {
        return std::unexpected(
            "fixed star declination aspect view: " +
            set.error());
    }
    WesternFixedStarDeclinationAspectViewModel view;
    view.aspects.reserve(set->aspects.size());
    for (const auto& aspect : set->aspects) {
        std::string text{
            western::fixed_star_name(aspect.star)};
        text += ' ';
        text +=
            western::declination_aspect_kind_name(
                aspect.kind);
        text += ' ';
        text += western::chart_point_name(aspect.point);
        text += " 恒星赤纬 " +
                fixed(
                    aspect.star_declination_deg, 3) +
                "°";
        text += " 锚点赤纬 " +
                fixed(
                    aspect.point_declination_deg, 3) +
                "°";
        text += " 偏差 " +
                fixed(aspect.orb_deg, 3) + "°";
        view.aspects.push_back(std::move(text));
    }
    view.summary =
        std::to_string(western::kFixedStarCount) +
        " 颗固定恒星 · " +
        std::to_string(western::kChartPointCount) +
        " 锚点 · 容许 " +
        fixed(set->allowed_orb_deg, 3) +
        "° · " +
        std::to_string(view.aspects.size()) +
        " 条赤纬平行反平行";
    for (std::size_t index = 0;
         index < view.aspects.size(); ++index) {
        if (index != 0) {
            view.aspects_text += " · ";
        }
        view.aspects_text += view.aspects[index];
    }
    return view;
}

std::expected<WesternFixedStarLatitudeAspectViewModel, std::string>
make_western_fixed_star_latitude_aspect_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::FixedStarLatitudeAspectOptions& options) {
    const auto set =
        western::fixed_star_latitude_aspects(
            provider, chart, options);
    if (!set) {
        return std::unexpected(
            "fixed star latitude aspect view: " +
            set.error());
    }
    WesternFixedStarLatitudeAspectViewModel view;
    view.aspects.reserve(set->aspects.size());
    for (const auto& aspect : set->aspects) {
        std::string text{
            western::fixed_star_name(aspect.star)};
        text += ' ';
        text += western::latitude_aspect_kind_name(
            aspect.kind);
        text += ' ';
        text += western::chart_point_name(aspect.point);
        text += " 恒星黄纬 " +
                fixed(
                    aspect.star_latitude_deg, 3) + "°";
        text += " 锚点黄纬 " +
                fixed(
                    aspect.point_latitude_deg, 3) +
                "°";
        text += " 偏差 " +
                fixed(aspect.orb_deg, 3) + "°";
        view.aspects.push_back(std::move(text));
    }
    view.summary =
        std::to_string(western::kFixedStarCount) +
        " 颗固定恒星 · " +
        std::to_string(western::kChartPointCount) +
        " 锚点 · 容许 " +
        fixed(set->allowed_orb_deg, 3) +
        "° · " +
        std::to_string(view.aspects.size()) +
        " 条黄纬平行反平行";
    for (std::size_t index = 0;
         index < view.aspects.size(); ++index) {
        if (index != 0) {
            view.aspects_text += " · ";
        }
        view.aspects_text += view.aspects[index];
    }
    return view;
}

std::expected<WesternFixedStarPairDeclinationAspectViewModel, std::string>
make_western_fixed_star_pair_declination_aspect_view_model(
    const EphemerisProvider& provider,
    double jd_tdb,
    const western::FixedStarPairDeclinationAspectOptions& options) {
    const auto set =
        western::fixed_star_pair_declination_aspects(
            provider, jd_tdb, options);
    if (!set) {
        return std::unexpected(
            "fixed star pair declination aspect view: " +
            set.error());
    }
    WesternFixedStarPairDeclinationAspectViewModel view;
    view.aspects.reserve(set->aspects.size());
    for (const auto& aspect : set->aspects) {
        std::string text{
            western::fixed_star_name(aspect.first)};
        text += ' ';
        text +=
            western::declination_aspect_kind_name(
                aspect.kind);
        text += ' ';
        text +=
            western::fixed_star_name(aspect.second);
        text += " 赤纬 " +
                fixed(
                    aspect.first_declination_deg, 3) +
                "°/" +
                fixed(
                    aspect.second_declination_deg, 3) +
                "°";
        text += " 偏差 " +
                fixed(aspect.orb_deg, 3) + "°";
        view.aspects.push_back(std::move(text));
    }
    view.summary =
        std::to_string(western::kFixedStarCount) +
        " 颗固定恒星 · 容许 " +
        fixed(set->allowed_orb_deg, 3) +
        "° · " +
        std::to_string(view.aspects.size()) +
        " 对赤纬平行反平行";
    for (std::size_t index = 0;
         index < view.aspects.size(); ++index) {
        if (index != 0) {
            view.aspects_text += " · ";
        }
        view.aspects_text += view.aspects[index];
    }
    return view;
}

std::expected<WesternFixedStarPairLatitudeAspectViewModel, std::string>
make_western_fixed_star_pair_latitude_aspect_view_model(
    const EphemerisProvider& provider,
    double jd_tdb,
    const western::FixedStarPairLatitudeAspectOptions& options) {
    const auto set =
        western::fixed_star_pair_latitude_aspects(
            provider, jd_tdb, options);
    if (!set) {
        return std::unexpected(
            "fixed star pair latitude aspect view: " +
            set.error());
    }
    WesternFixedStarPairLatitudeAspectViewModel view;
    view.aspects.reserve(set->aspects.size());
    for (const auto& aspect : set->aspects) {
        std::string text{
            western::fixed_star_name(aspect.first)};
        text += ' ';
        text += western::latitude_aspect_kind_name(
            aspect.kind);
        text += ' ';
        text +=
            western::fixed_star_name(aspect.second);
        text += " 黄纬 " +
                fixed(
                    aspect.first_latitude_deg, 3) +
                "°/" +
                fixed(
                    aspect.second_latitude_deg, 3) +
                "°";
        text += " 偏差 " +
                fixed(aspect.orb_deg, 3) + "°";
        view.aspects.push_back(std::move(text));
    }
    view.summary =
        std::to_string(western::kFixedStarCount) +
        " 颗固定恒星 · 容许 " +
        fixed(set->allowed_orb_deg, 3) +
        "° · " +
        std::to_string(view.aspects.size()) +
        " 对黄纬平行反平行";
    for (std::size_t index = 0;
         index < view.aspects.size(); ++index) {
        if (index != 0) {
            view.aspects_text += " · ";
        }
        view.aspects_text += view.aspects[index];
    }
    return view;
}

std::expected<WesternPhasedAspectViewModel, std::string>
make_western_phased_aspect_view_model(
    const western::Chart& chart,
    const western::PhasedAspectOptions& options) {
    const auto set =
        western::phased_aspects(chart, options);
    if (!set) {
        return std::unexpected(
            "phased aspect view: " + set.error());
    }
    const auto body_text =
        [](Body body) -> std::string {
        const auto found = std::find(
            western::kBodyOrder.begin(),
            western::kBodyOrder.end(), body);
        if (found == western::kBodyOrder.end()) {
            return {};
        }
        return std::string{
            kBodyNames[static_cast<std::size_t>(
                found - western::kBodyOrder.begin())]};
    };
    WesternPhasedAspectViewModel view;
    view.aspects.reserve(set->aspects.size());
    for (const auto& aspect : set->aspects) {
        std::string text{body_text(aspect.first)};
        text += ' ';
        text += western::aspect_name(aspect.kind);
        text += ' ';
        text += body_text(aspect.second);
        text += ' ';
        text += western::aspect_application_name(
            aspect.application);
        text += " 分离 " +
                fixed(aspect.separation_deg, 3) +
                "°";
        text += " 偏差 " +
                fixed(aspect.orb_deg, 3) + "°";
        text += " 容许 " +
                fixed(aspect.allowed_orb_deg, 3) +
                "°";
        view.aspects.push_back(std::move(text));
    }
    view.summary =
        "十曜 · 星体容许度 · " +
        std::to_string(view.aspects.size()) +
        " 条入相出相相位";
    for (std::size_t index = 0;
         index < view.aspects.size(); ++index) {
        if (index != 0) {
            view.aspects_text += " · ";
        }
        view.aspects_text += view.aspects[index];
    }
    return view;
}

std::expected<WesternChartPointAspectViewModel, std::string>
make_western_chart_point_aspect_view_model(
    const western::Chart& chart,
    const western::AspectOrbs& orbs) {
    const auto set =
        western::chart_point_aspects(chart, orbs);
    if (!set) {
        return std::unexpected(
            "chart point aspect view: " + set.error());
    }
    WesternChartPointAspectViewModel view;
    view.aspects.reserve(set->aspects.size());
    for (const auto& aspect : set->aspects) {
        std::string text{
            western::chart_point_name(aspect.first)};
        text += " ";
        text += western::aspect_name(aspect.kind);
        text += " ";
        text += western::chart_point_name(aspect.second);
        text += " 分离 " +
                fixed(aspect.separation_deg, 3) + "°";
        text += " 容许 " +
                fixed(aspect.orb_deg, 3) + "°";
        view.aspects.push_back(std::move(text));
    }
    view.summary =
        "十曜、上升与中天 · " +
        std::to_string(view.aspects.size()) +
        " 条黄经相位";
    for (std::size_t index = 0;
         index < view.aspects.size(); ++index) {
        if (index != 0) {
            view.aspects_text += " · ";
        }
        view.aspects_text += view.aspects[index];
    }
    return view;
}

std::expected<WesternHouseCuspAspectViewModel, std::string>
make_western_house_cusp_aspect_view_model(
    const western::Chart& chart,
    const western::AspectOrbs& orbs) {
    const auto set =
        western::house_cusp_aspects(chart, orbs);
    if (!set) {
        return std::unexpected(
            "house cusp aspect view: " + set.error());
    }
    const auto anchor_text =
        [](western::AspectPatternHouseMember member) {
            const std::size_t index =
                static_cast<std::size_t>(member);
            if (index < western::kBodyCount) {
                return std::string{
                    western::chart_point_name(
                        static_cast<western::ChartPoint>(
                            index))};
            }
            return "第" +
                   std::to_string(index -
                                  western::kBodyCount + 1) +
                   "宫头";
        };
    WesternHouseCuspAspectViewModel view;
    view.aspects.reserve(set->aspects.size());
    for (const auto& aspect : set->aspects) {
        std::string text = anchor_text(aspect.first);
        text += " ";
        text += western::aspect_name(aspect.kind);
        text += " ";
        text += anchor_text(aspect.second);
        text += " 分离 " +
                fixed(aspect.separation_deg, 3) + "°";
        text += " 容许 " +
                fixed(aspect.orb_deg, 3) + "°";
        view.aspects.push_back(std::move(text));
    }
    view.summary =
        "十曜与十二宫头 · " +
        std::to_string(view.aspects.size()) +
        " 条黄经相位";
    for (std::size_t index = 0;
         index < view.aspects.size(); ++index) {
        if (index != 0) {
            view.aspects_text += " · ";
        }
        view.aspects_text += view.aspects[index];
    }
    return view;
}

std::expected<WesternLunarPointAspectViewModel, std::string>
make_western_lunar_point_aspect_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    western::NodeModel node_model,
    const western::AspectOrbs& orbs) {
    const auto set = western::lunar_point_aspects(
        provider, chart, node_model, orbs);
    if (!set) {
        return std::unexpected(
            "lunar point aspect view: " + set.error());
    }
    const auto member_text =
        [](western::AspectPatternMember member) -> std::string {
        const std::size_t index =
            static_cast<std::size_t>(member);
        if (index < western::kBodyCount) {
            return std::string{
                western::chart_point_name(
                    static_cast<western::ChartPoint>(index))};
        }
        return std::string{western::lunar_point_name(
            static_cast<western::LunarPointKind>(
                index - western::kBodyCount))};
    };
    WesternLunarPointAspectViewModel view;
    view.aspects.reserve(set->aspects.size());
    for (const auto& aspect : set->aspects) {
        std::string text = member_text(aspect.first);
        text += " ";
        text += western::aspect_name(aspect.kind);
        text += " ";
        text += member_text(aspect.second);
        text += " 分离 " +
                fixed(aspect.separation_deg, 3) + "°";
        text += " 容许 " +
                fixed(aspect.orb_deg, 3) + "°";
        view.aspects.push_back(std::move(text));
    }
    view.summary =
        "十曜与六月球虚点 · " +
        std::string{node_model ==
                            western::NodeModel::TrueNode
                        ? "真交点"
                        : "平交点"} +
        " · " + std::to_string(view.aspects.size()) +
        " 条黄经相位";
    for (std::size_t index = 0;
         index < view.aspects.size(); ++index) {
        if (index != 0) {
            view.aspects_text += " · ";
        }
        view.aspects_text += view.aspects[index];
    }
    return view;
}

std::expected<WesternHermeticLotAspectViewModel, std::string>
make_western_hermetic_lot_aspect_view_model(
    const western::Chart& chart,
    const western::AspectOrbs& orbs) {
    const auto set =
        western::hermetic_lot_aspects(chart, orbs);
    if (!set) {
        return std::unexpected(
            "hermetic lot aspect view: " + set.error());
    }
    const auto member_text =
        [](western::AspectPatternLotMember member)
        -> std::string {
        const std::size_t index =
            static_cast<std::size_t>(member);
        if (index < western::kBodyCount) {
            return std::string{
                western::chart_point_name(
                    static_cast<western::ChartPoint>(index))};
        }
        return std::string{western::lot_name(
            static_cast<western::LotKind>(
                index - western::kBodyCount))};
    };
    WesternHermeticLotAspectViewModel view;
    view.aspects.reserve(set->aspects.size());
    for (const auto& aspect : set->aspects) {
        std::string text = member_text(aspect.first);
        text += " ";
        text += western::aspect_name(aspect.kind);
        text += " ";
        text += member_text(aspect.second);
        text += " 分离 " +
                fixed(aspect.separation_deg, 3) + "°";
        text += " 容许 " +
                fixed(aspect.orb_deg, 3) + "°";
        view.aspects.push_back(std::move(text));
    }
    view.summary =
        "十曜与七赫尔墨斯点 · " +
        std::string{set->day_chart ? "昼盘" : "夜盘"} +
        " · " + std::to_string(view.aspects.size()) +
        " 条黄经相位";
    for (std::size_t index = 0;
         index < view.aspects.size(); ++index) {
        if (index != 0) {
            view.aspects_text += " · ";
        }
        view.aspects_text += view.aspects[index];
    }
    return view;
}

std::expected<WesternAuxiliaryPointAspectViewModel, std::string>
make_western_auxiliary_point_aspect_view_model(
    const western::Chart& chart,
    const western::AspectOrbs& orbs) {
    const auto set =
        western::auxiliary_point_aspects(chart, orbs);
    if (!set) {
        return std::unexpected(
            "auxiliary point aspect view: " + set.error());
    }
    const auto member_text =
        [](western::AspectPatternAuxiliaryPointMember member)
        -> std::string {
        const std::size_t index =
            static_cast<std::size_t>(member);
        if (index < western::kBodyCount) {
            return std::string{
                western::chart_point_name(
                    static_cast<western::ChartPoint>(index))};
        }
        return std::string{western::auxiliary_point_name(
            static_cast<western::AuxiliaryPointKind>(
                index - western::kBodyCount))};
    };
    WesternAuxiliaryPointAspectViewModel view;
    view.aspects.reserve(set->aspects.size());
    for (const auto& aspect : set->aspects) {
        std::string text = member_text(aspect.first);
        text += " ";
        text += western::aspect_name(aspect.kind);
        text += " ";
        text += member_text(aspect.second);
        text += " 分离 " +
                fixed(aspect.separation_deg, 3) + "°";
        text += " 容许 " +
                fixed(aspect.orb_deg, 3) + "°";
        view.aspects.push_back(std::move(text));
    }
    view.summary =
        "十曜与四辅助点 · " +
        std::to_string(view.aspects.size()) +
        " 条黄经相位";
    for (std::size_t index = 0;
         index < view.aspects.size(); ++index) {
        if (index != 0) {
            view.aspects_text += " · ";
        }
        view.aspects_text += view.aspects[index];
    }
    return view;
}

std::expected<WesternTransitAngleAspectViewModel, std::string>
make_western_transit_angle_aspect_view_model(
    const EphemerisProvider& provider,
    const western::Chart& natal,
    Body transit_body,
    double start_jd_tdb,
    double end_jd_tdb,
    const western::TransitSearchOptions& options) {
    const auto events =
        western::find_transit_angle_aspects(
            provider, natal, transit_body, start_jd_tdb,
            end_jd_tdb, options);
    if (!events) {
        return std::unexpected(
            "transit angle aspect view: " + events.error());
    }
    const auto body_text = [](Body body) -> std::string_view {
        for (std::size_t index = 0;
             index < western::kBodyCount; ++index) {
            if (western::kBodyOrder[index] == body) {
                return kBodyNames[index];
            }
        }
        return {};
    };
    const std::string_view transit_name =
        body_text(transit_body);
    if (transit_name.empty()) {
        return std::unexpected(
            "transit angle aspect view: unsupported "
            "transit body");
    }
    WesternTransitAngleAspectViewModel view;
    view.aspects.reserve(events->size());
    for (const auto& event : *events) {
        const auto ut1 = qizheng::ut1_jd_from_tdb(event.jd_tdb);
        if (!ut1) {
            return std::unexpected(
                "transit angle aspect view: " + ut1.error());
        }
        const auto civil = qizheng::civil_from_ut1_jd(*ut1);
        if (!civil) {
            return std::unexpected(
                "transit angle aspect view: " + civil.error());
        }
        std::string text = format_civil_time(*civil);
        text += " UT1 ";
        text += transit_name;
        text += " ";
        text += western::aspect_name(event.kind);
        text += " ";
        text += western::chart_point_name(event.angle);
        text += " 分离 " +
                fixed(event.separation_deg, 3) + "°";
        text += " 容许 " +
                fixed(event.orb_deg, 3) + "°";
        view.aspects.push_back(std::move(text));
    }
    view.summary =
        "流年 " + std::string{transit_name} +
        " · 上升与中天 · " +
        std::to_string(view.aspects.size()) +
        " 条黄经相位";
    for (std::size_t index = 0;
         index < view.aspects.size(); ++index) {
        if (index != 0) {
            view.aspects_text += " · ";
        }
        view.aspects_text += view.aspects[index];
    }
    return view;
}

std::expected<WesternTransitHouseCuspAspectViewModel, std::string>
make_western_transit_house_cusp_aspect_view_model(
    const EphemerisProvider& provider,
    const western::Chart& natal,
    Body transit_body,
    double start_jd_tdb,
    double end_jd_tdb,
    const western::TransitSearchOptions& options) {
    const auto events =
        western::find_transit_house_cusp_aspects(
            provider, natal, transit_body, start_jd_tdb,
            end_jd_tdb, options);
    if (!events) {
        return std::unexpected(
            "transit house cusp aspect view: " +
            events.error());
    }
    const auto body_text = [](Body body) -> std::string_view {
        for (std::size_t index = 0;
             index < western::kBodyCount; ++index) {
            if (western::kBodyOrder[index] == body) {
                return kBodyNames[index];
            }
        }
        return {};
    };
    const std::string_view transit_name =
        body_text(transit_body);
    if (transit_name.empty()) {
        return std::unexpected(
            "transit house cusp aspect view: unsupported "
            "transit body");
    }
    WesternTransitHouseCuspAspectViewModel view;
    view.aspects.reserve(events->size());
    for (const auto& event : *events) {
        const auto ut1 = qizheng::ut1_jd_from_tdb(event.jd_tdb);
        if (!ut1) {
            return std::unexpected(
                "transit house cusp aspect view: " +
                ut1.error());
        }
        const auto civil = qizheng::civil_from_ut1_jd(*ut1);
        if (!civil) {
            return std::unexpected(
                "transit house cusp aspect view: " +
                civil.error());
        }
        std::string text = format_civil_time(*civil);
        text += " UT1 ";
        text += transit_name;
        text += " ";
        text += western::aspect_name(event.kind);
        text += " 第";
        text += std::to_string(
            static_cast<unsigned>(event.house));
        text += "宫头";
        text += " 分离 " +
                fixed(event.separation_deg, 3) + "°";
        text += " 容许 " +
                fixed(event.orb_deg, 3) + "°";
        view.aspects.push_back(std::move(text));
    }
    view.summary =
        "流年 " + std::string{transit_name} +
        " · 十二宫头 · " +
        std::to_string(view.aspects.size()) +
        " 条黄经相位";
    for (std::size_t index = 0;
         index < view.aspects.size(); ++index) {
        if (index != 0) {
            view.aspects_text += " · ";
        }
        view.aspects_text += view.aspects[index];
    }
    return view;
}

std::expected<WesternTransitPairAspectViewModel, std::string>
make_western_transit_pair_aspect_view_model(
    const EphemerisProvider& provider,
    Body first_body,
    Body second_body,
    double start_jd_tdb,
    double end_jd_tdb,
    const western::TransitSearchOptions& options) {
    const auto events =
        western::find_transit_pair_aspects(
            provider, first_body, second_body, start_jd_tdb,
            end_jd_tdb, options);
    if (!events) {
        return std::unexpected(
            "transit pair aspect view: " + events.error());
    }
    const auto body_text = [](Body body) -> std::string_view {
        for (std::size_t index = 0;
             index < western::kBodyCount; ++index) {
            if (western::kBodyOrder[index] == body) {
                return kBodyNames[index];
            }
        }
        return {};
    };
    const std::string_view first_name = body_text(first_body);
    const std::string_view second_name = body_text(second_body);
    if (first_name.empty() || second_name.empty()) {
        return std::unexpected(
            "transit pair aspect view: unsupported "
            "transit body");
    }
    WesternTransitPairAspectViewModel view;
    view.aspects.reserve(events->size());
    for (const auto& event : *events) {
        const auto ut1 = qizheng::ut1_jd_from_tdb(event.jd_tdb);
        if (!ut1) {
            return std::unexpected(
                "transit pair aspect view: " + ut1.error());
        }
        const auto civil = qizheng::civil_from_ut1_jd(*ut1);
        if (!civil) {
            return std::unexpected(
                "transit pair aspect view: " +
                civil.error());
        }
        std::string text = format_civil_time(*civil);
        text += " UT1 ";
        text += first_name;
        text += " ";
        text += western::aspect_name(event.kind);
        text += " ";
        text += second_name;
        text += " 分离 " +
                fixed(event.separation_deg, 3) + "°";
        text += " 容许 " +
                fixed(event.orb_deg, 3) + "°";
        view.aspects.push_back(std::move(text));
    }
    view.summary =
        "流年 " + std::string{first_name} + "—" +
        std::string{second_name} + " · " +
        std::to_string(view.aspects.size()) +
        " 条黄经相位";
    for (std::size_t index = 0;
         index < view.aspects.size(); ++index) {
        if (index != 0) {
            view.aspects_text += " · ";
        }
        view.aspects_text += view.aspects[index];
    }
    return view;
}

namespace {

WesternPhasedAspectViewModel
house_cusp_phased_aspect_view_from_set(
    const western::HouseCuspPhasedAspectSet& set) {
    WesternPhasedAspectViewModel view;
    view.aspects.reserve(set.aspects.size());
    for (const auto& aspect : set.aspects) {
        std::string text{"第"};
        text += std::to_string(
            static_cast<unsigned>(aspect.first));
        text += "宫头 ";
        text += western::aspect_name(aspect.kind);
        text += " 第";
        text += std::to_string(
            static_cast<unsigned>(aspect.second));
        text += "宫头 ";
        text += western::aspect_application_name(
            aspect.application);
        text += " 分离 " +
                fixed(aspect.separation_deg, 3) +
                "°";
        text += " 偏差 " +
                fixed(aspect.orb_deg, 3) + "°";
        view.aspects.push_back(std::move(text));
    }
    view.summary =
        "12 宫头 · 相位容许度 · " +
        std::to_string(view.aspects.size()) +
        " 条入相出相相位";
    for (std::size_t index = 0;
         index < view.aspects.size(); ++index) {
        if (index != 0) {
            view.aspects_text += " · ";
        }
        view.aspects_text += view.aspects[index];
    }
    return view;
}

}  // namespace

std::expected<WesternPhasedAspectViewModel, std::string>
make_western_house_cusp_phased_aspect_view_model(
    const western::Chart& chart,
    const western::AspectOrbs& orbs) {
    const auto set =
        western::house_cusp_phased_aspects(chart, orbs);
    if (!set) {
        return std::unexpected(
            "house cusp phased aspect view: " +
            set.error());
    }
    return house_cusp_phased_aspect_view_from_set(*set);
}

std::expected<WesternPhasedAspectViewModel, std::string>
make_western_house_cusp_phased_aspect_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::AspectOrbs& orbs) {
    const auto set =
        western::house_cusp_phased_aspects(provider, chart, orbs);
    if (!set) {
        return std::unexpected(
            "house cusp phased aspect view: " +
            set.error());
    }
    return house_cusp_phased_aspect_view_from_set(*set);
}

std::expected<WesternFixedStarPhasedAspectViewModel, std::string>
make_western_fixed_star_phased_aspect_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::FixedStarPhasedAspectOptions& options) {
    const auto set =
        western::fixed_star_phased_aspects(
            provider, chart, options);
    if (!set) {
        return std::unexpected(
            "fixed star phased aspect view: " +
            set.error());
    }
    const auto body_text =
        [](Body body) -> std::string {
        const auto found = std::find(
            western::kBodyOrder.begin(),
            western::kBodyOrder.end(), body);
        if (found == western::kBodyOrder.end()) {
            return {};
        }
        return std::string{
            kBodyNames[static_cast<std::size_t>(
                found - western::kBodyOrder.begin())]};
    };
    WesternFixedStarPhasedAspectViewModel view;
    view.aspects.reserve(set->aspects.size());
    for (const auto& aspect : set->aspects) {
        std::string text{
            western::fixed_star_name(aspect.star)};
        text += ' ';
        text += western::aspect_name(aspect.kind);
        text += ' ';
        text += body_text(aspect.body);
        text += ' ';
        text += western::aspect_application_name(
            aspect.application);
        text += " 分离 " +
                fixed(aspect.separation_deg, 3) +
                "°";
        text += " 容许 " +
                fixed(aspect.orb_deg, 3) + "°";
        view.aspects.push_back(std::move(text));
    }
    view.summary =
        std::to_string(western::kFixedStarCount) +
        " 颗固定恒星 · " +
        std::to_string(western::kBodyCount) +
        " 星体 · " +
        std::to_string(view.aspects.size()) +
        " 条入相出相相位";
    for (std::size_t index = 0;
         index < view.aspects.size(); ++index) {
        if (index != 0) {
            view.aspects_text += " · ";
        }
        view.aspects_text += view.aspects[index];
    }
    return view;
}

std::expected<WesternFixedStarAngleDirectionsViewModel, std::string>
make_western_fixed_star_angle_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options,
    const western::FixedStarPositionOptions& star_options) {
    const auto set =
        western::primary_directions_from_fixed_stars(
            provider, chart, options, star_options);
    if (!set) {
        return std::unexpected(
            "fixed star angle direction view: " + set.error());
    }
    WesternFixedStarAngleDirectionsViewModel view;
    view.entries.reserve(set->directions.size());
    for (const auto& direction : set->directions) {
        std::string text{
            western::fixed_star_name(direction.star)};
        text += "→";
        text += western::primary_direction_target_name(
            direction.target);
        text += " 直接 " +
                fixed(direction.direct_arc_deg, 3) + "° " +
                fixed(direction.direct_years, 3) + " 年";
        text += " 逆向 " +
                fixed(direction.converse_arc_deg, 3) + "° " +
                fixed(std::abs(direction.converse_years), 3) +
                " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        std::to_string(western::kFixedStarCount) +
        " 颗固定恒星 · 4 角点 · " +
        std::to_string(view.entries.size()) +
        " 条主限方向";
    for (std::size_t index = 0; index < view.entries.size();
         ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternFixedStarPairDirectionsViewModel, std::string>
make_western_fixed_star_pair_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options,
    const western::FixedStarPositionOptions& star_options) {
    const auto set =
        western::primary_directions_between_fixed_stars(
            provider, chart, options, star_options);
    if (!set) {
        return std::unexpected(
            "fixed star pair direction view: " + set.error());
    }
    WesternFixedStarPairDirectionsViewModel view;
    view.entries.reserve(set->directions.size());
    for (const auto& direction : set->directions) {
        std::string text{
            western::fixed_star_name(
                direction.significator)};
        text += "→";
        text += western::fixed_star_name(
            direction.promissor);
        text += " 直接 " +
                fixed(direction.direct_arc_deg, 3) + "° " +
                fixed(direction.direct_years, 3) + " 年";
        text += " 逆向 " +
                fixed(direction.converse_arc_deg, 3) + "° " +
                fixed(std::abs(direction.converse_years), 3) +
                " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        std::to_string(western::kFixedStarCount) +
        " 颗固定恒星 · " +
        std::to_string(view.entries.size()) +
        " 条主限弧";
    for (std::size_t index = 0; index < view.entries.size();
         ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternFixedStarCuspDirectionsViewModel, std::string>
make_western_fixed_star_cusp_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options,
    const western::FixedStarPositionOptions& star_options) {
    const auto set =
        western::primary_directions_from_fixed_stars_to_house_cusps(
            provider, chart, options, star_options);
    if (!set) {
        return std::unexpected(
            "fixed star cusp direction view: " + set.error());
    }
    WesternFixedStarCuspDirectionsViewModel view;
    view.entries.reserve(set->directions.size());
    for (const auto& direction : set->directions) {
        std::string text{
            western::fixed_star_name(direction.star)};
        text += "→第";
        text += std::to_string(
            static_cast<unsigned>(direction.house));
        text += "宫";
        text += " 直接 " +
                fixed(direction.direct_arc_deg, 3) + "° " +
                fixed(direction.direct_years, 3) + " 年";
        text += " 逆向 " +
                fixed(direction.converse_arc_deg, 3) + "° " +
                fixed(std::abs(direction.converse_years), 3) +
                " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        std::to_string(western::kFixedStarCount) +
        " 颗固定恒星 · 12 宫头 · " +
        std::to_string(view.entries.size()) +
        " 条主限方向";
    for (std::size_t index = 0; index < view.entries.size();
         ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternFixedStarLotDirectionsViewModel, std::string>
make_western_fixed_star_lot_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options,
    const western::FixedStarPositionOptions& star_options) {
    const auto set =
        western::primary_directions_from_fixed_stars_to_hermetic_lots(
            provider, chart, options, star_options);
    if (!set) {
        return std::unexpected(
            "fixed star lot direction view: " + set.error());
    }
    WesternFixedStarLotDirectionsViewModel view;
    view.entries.reserve(set->directions.size());
    for (const auto& direction : set->directions) {
        std::string text{
            western::fixed_star_name(direction.star)};
        text += "→";
        text += western::lot_name(direction.lot);
        text += " 直接 " +
                fixed(direction.direct_arc_deg, 3) + "° " +
                fixed(direction.direct_years, 3) + " 年";
        text += " 逆向 " +
                fixed(direction.converse_arc_deg, 3) + "° " +
                fixed(std::abs(direction.converse_years), 3) +
                " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        std::to_string(western::kFixedStarCount) +
        " 颗固定恒星 · 7 赫尔墨斯点 · " +
        std::to_string(view.entries.size()) +
        " 条主限方向";
    for (std::size_t index = 0; index < view.entries.size();
         ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternFixedStarAuxiliaryPointDirectionsViewModel, std::string>
make_western_fixed_star_auxiliary_point_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options,
    const western::FixedStarPositionOptions& star_options) {
    const auto set =
        western::primary_directions_from_fixed_stars_to_auxiliary_points(
            provider, chart, options, star_options);
    if (!set) {
        return std::unexpected(
            "fixed star auxiliary point direction view: " +
            set.error());
    }
    WesternFixedStarAuxiliaryPointDirectionsViewModel view;
    view.entries.reserve(set->directions.size());
    for (const auto& direction : set->directions) {
        std::string text{
            western::fixed_star_name(direction.star)};
        text += "→";
        text += western::auxiliary_point_name(direction.point);
        text += " 直接 " +
                fixed(direction.direct_arc_deg, 3) + "° " +
                fixed(direction.direct_years, 3) + " 年";
        text += " 逆向 " +
                fixed(direction.converse_arc_deg, 3) + "° " +
                fixed(std::abs(direction.converse_years), 3) +
                " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        std::to_string(western::kFixedStarCount) +
        " 颗固定恒星 · 4 辅助点 · " +
        std::to_string(view.entries.size()) +
        " 条主限方向";
    for (std::size_t index = 0; index < view.entries.size();
         ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternFixedStarMidpointDirectionsViewModel, std::string>
make_western_fixed_star_midpoint_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options,
    const western::FixedStarPositionOptions& star_options) {
    const auto set =
        western::primary_directions_from_fixed_stars_to_midpoints(
            provider, chart, options, star_options);
    if (!set) {
        return std::unexpected(
            "fixed star midpoint direction view: " +
            set.error());
    }
    WesternFixedStarMidpointDirectionsViewModel view;
    view.entries.reserve(set->directions.size());
    for (const auto& direction : set->directions) {
        std::string text{
            western::fixed_star_name(direction.star)};
        text += "→";
        text += western::midpoint_anchor_name(direction.first);
        text += "/";
        text += western::midpoint_anchor_name(direction.second);
        if (direction.opposite) {
            text += " 对点";
        }
        text += " 直接 " +
                fixed(direction.direct_arc_deg, 3) + "° " +
                fixed(direction.direct_years, 3) + " 年";
        text += " 逆向 " +
                fixed(direction.converse_arc_deg, 3) + "° " +
                fixed(std::abs(direction.converse_years), 3) +
                " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        std::to_string(western::kFixedStarCount) +
        " 颗固定恒星 · 66 对中点 · " +
        std::to_string(view.entries.size()) +
        " 条主限方向";
    for (std::size_t index = 0; index < view.entries.size();
         ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternFixedStarAntiscionDirectionsViewModel, std::string>
make_western_fixed_star_antiscion_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options,
    const western::FixedStarPositionOptions& star_options) {
    const auto set =
        western::primary_directions_from_fixed_stars_to_antiscia(
            provider, chart, options, star_options);
    if (!set) {
        return std::unexpected(
            "fixed star antiscion direction view: " +
            set.error());
    }
    WesternFixedStarAntiscionDirectionsViewModel view;
    view.entries.reserve(set->directions.size());
    for (const auto& direction : set->directions) {
        std::string text{
            western::fixed_star_name(direction.star)};
        text += "→";
        text += western::chart_point_name(
            static_cast<western::ChartPoint>(direction.source));
        text += ' ';
        text += western::antiscion_kind_name(direction.kind);
        text += " 直接 " +
                fixed(direction.direct_arc_deg, 3) + "° " +
                fixed(direction.direct_years, 3) + " 年";
        text += " 逆向 " +
                fixed(direction.converse_arc_deg, 3) + "° " +
                fixed(std::abs(direction.converse_years), 3) +
                " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        std::to_string(western::kFixedStarCount) +
        " 颗固定恒星 · 20 映点 · " +
        std::to_string(view.entries.size()) +
        " 条主限方向";
    for (std::size_t index = 0; index < view.entries.size();
         ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternFixedStarHouseCuspAntiscionDirectionsViewModel,
              std::string>
make_western_fixed_star_house_cusp_antiscion_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options,
    const western::FixedStarPositionOptions& star_options) {
    const auto set =
        western::primary_directions_from_fixed_stars_to_house_cusp_antiscia(
            provider, chart, options, star_options);
    if (!set) {
        return std::unexpected(
            "fixed star house cusp antiscion direction view: " +
            set.error());
    }
    WesternFixedStarHouseCuspAntiscionDirectionsViewModel view;
    view.entries.reserve(set->directions.size());
    for (const auto& direction : set->directions) {
        std::string text{
            western::fixed_star_name(direction.star)};
        text += "→第";
        text += std::to_string(
            static_cast<unsigned>(direction.house));
        text += "宫 ";
        text += western::antiscion_kind_name(direction.kind);
        text += " 直接 " +
                fixed(direction.direct_arc_deg, 3) + "° " +
                fixed(direction.direct_years, 3) + " 年";
        text += " 逆向 " +
                fixed(direction.converse_arc_deg, 3) + "° " +
                fixed(std::abs(direction.converse_years), 3) +
                " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        std::to_string(western::kFixedStarCount) +
        " 颗固定恒星 · 24 宫头映点 · " +
        std::to_string(view.entries.size()) +
        " 条主限方向";
    for (std::size_t index = 0; index < view.entries.size();
         ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternFixedStarLunarPointDirectionsViewModel, std::string>
make_western_fixed_star_lunar_point_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    western::NodeModel node_model,
    const western::PrimaryDirectionOptions& options,
    const western::FixedStarPositionOptions& star_options) {
    const auto set =
        western::primary_directions_from_fixed_stars_to_lunar_points(
            provider, chart, node_model, options, star_options);
    if (!set) {
        return std::unexpected(
            "fixed star lunar point direction view: " +
            set.error());
    }
    WesternFixedStarLunarPointDirectionsViewModel view;
    view.entries.reserve(set->directions.size());
    for (const auto& direction : set->directions) {
        std::string text{
            western::fixed_star_name(direction.star)};
        text += "→";
        text += western::lunar_point_name(direction.point);
        text += " 直接 " +
                fixed(direction.direct_arc_deg, 3) + "° " +
                fixed(direction.direct_years, 3) + " 年";
        text += " 逆向 " +
                fixed(direction.converse_arc_deg, 3) + "° " +
                fixed(std::abs(direction.converse_years), 3) +
                " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        std::to_string(western::kFixedStarCount) +
        " 颗固定恒星 · 6 月球虚点 · " +
        std::to_string(view.entries.size()) +
        " 条主限方向";
    for (std::size_t index = 0; index < view.entries.size();
         ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternFixedStarContactViewModel, std::string>
make_western_fixed_star_contact_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::FixedStarContactOptions& options) {
    const auto set =
        western::fixed_star_contacts(
            provider, chart, options);
    if (!set) {
        return std::unexpected(
            "fixed star contact view: " +
            set.error());
    }
    WesternFixedStarContactViewModel view;
    view.contacts.reserve(set->contacts.size());
    for (const auto& contact : set->contacts) {
        std::string text{
            western::fixed_star_name(contact.star)};
        text += ' ';
        text += western::aspect_name(
            western::AspectKind::Conjunction);
        text += ' ';
        text += western::chart_point_name(contact.point);
        text += " 角距 " +
                fixed(contact.orb_deg, 3) + "°";
        view.contacts.push_back(std::move(text));
    }
    view.summary =
        std::to_string(western::kFixedStarCount) +
        " 颗固定恒星 · " +
        std::to_string(western::kChartPointCount) +
        " 锚点 · 容许 " +
        fixed(set->allowed_orb_deg, 3) +
        "° · " +
        std::to_string(view.contacts.size()) +
        " 条合相接触";
    for (std::size_t index = 0;
         index < view.contacts.size(); ++index) {
        if (index != 0) {
            view.contacts_text += " · ";
        }
        view.contacts_text += view.contacts[index];
    }
    return view;
}

std::expected<WesternFixedStarAnglePhasedAspectViewModel,
              std::string>
make_western_fixed_star_angle_phased_aspect_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::FixedStarAnglePhasedAspectOptions& options) {
    const auto set =
        western::fixed_star_angle_phased_aspects(
            provider, chart, options);
    if (!set) {
        return std::unexpected(
            "fixed star angle phased aspect view: " +
            set.error());
    }
    WesternFixedStarAnglePhasedAspectViewModel view;
    view.aspects.reserve(set->aspects.size());
    for (const auto& aspect : set->aspects) {
        std::string text{
            western::fixed_star_name(aspect.star)};
        text += ' ';
        text += western::aspect_name(aspect.kind);
        text += ' ';
        text += western::chart_point_name(aspect.point);
        text += ' ';
        text += western::aspect_application_name(
            aspect.application);
        text += " 分离 " +
                fixed(aspect.separation_deg, 3) +
                "°";
        text += " 容许 " +
                fixed(aspect.orb_deg, 3) + "°";
        view.aspects.push_back(std::move(text));
    }
    view.summary =
        std::to_string(western::kFixedStarCount) +
        " 颗固定恒星 · 2 角点 · " +
        std::to_string(view.aspects.size()) +
        " 条入相出相相位";
    for (std::size_t index = 0;
         index < view.aspects.size(); ++index) {
        if (index != 0) {
            view.aspects_text += " · ";
        }
        view.aspects_text += view.aspects[index];
    }
    return view;
}

std::expected<WesternFixedStarPairPhasedAspectViewModel,
              std::string>
make_western_fixed_star_pair_phased_aspect_view_model(
    const EphemerisProvider& provider,
    double jd_tdb,
    const western::FixedStarPairPhasedAspectOptions& options) {
    const auto set =
        western::fixed_star_pair_phased_aspects(
            provider, jd_tdb, options);
    if (!set) {
        return std::unexpected(
            "fixed star pair phased aspect view: " +
            set.error());
    }
    WesternFixedStarPairPhasedAspectViewModel view;
    view.aspects.reserve(set->aspects.size());
    for (const auto& aspect : set->aspects) {
        std::string text{
            western::fixed_star_name(aspect.first)};
        text += ' ';
        text += western::aspect_name(aspect.kind);
        text += ' ';
        text += western::fixed_star_name(aspect.second);
        text += ' ';
        text += western::aspect_application_name(
            aspect.application);
        text += " 分离 " +
                fixed(aspect.separation_deg, 3) +
                "°";
        text += " 容许 " +
                fixed(aspect.orb_deg, 3) + "°";
        view.aspects.push_back(std::move(text));
    }
    view.summary =
        std::to_string(western::kFixedStarCount) +
        " 颗固定恒星 · " +
        std::to_string(view.aspects.size()) +
        " 对入相出相相位";
    for (std::size_t index = 0;
         index < view.aspects.size(); ++index) {
        if (index != 0) {
            view.aspects_text += " · ";
        }
        view.aspects_text += view.aspects[index];
    }
    return view;
}

std::expected<WesternFixedStarCuspPhasedAspectViewModel,
              std::string>
make_western_fixed_star_cusp_phased_aspect_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::FixedStarCuspPhasedAspectOptions& options) {
    const auto set =
        western::fixed_star_cusp_phased_aspects(
            provider, chart, options);
    if (!set) {
        return std::unexpected(
            "fixed star cusp phased aspect view: " +
            set.error());
    }
    WesternFixedStarCuspPhasedAspectViewModel view;
    view.aspects.reserve(set->aspects.size());
    for (const auto& aspect : set->aspects) {
        std::string text{
            western::fixed_star_name(aspect.star)};
        text += ' ';
        text += western::aspect_name(aspect.kind);
        text += " 第" +
                std::to_string(
                    static_cast<unsigned>(aspect.house)) +
                "宫 ";
        text += western::aspect_application_name(
            aspect.application);
        text += " 分离 " +
                fixed(aspect.separation_deg, 3) +
                "°";
        text += " 容许 " +
                fixed(aspect.orb_deg, 3) + "°";
        view.aspects.push_back(std::move(text));
    }
    view.summary =
        std::to_string(western::kFixedStarCount) +
        " 颗固定恒星 · 12 宫头 · " +
        std::to_string(view.aspects.size()) +
        " 条入相出相相位";
    for (std::size_t index = 0;
         index < view.aspects.size(); ++index) {
        if (index != 0) {
            view.aspects_text += " · ";
        }
        view.aspects_text += view.aspects[index];
    }
    return view;
}

std::expected<WesternFixedStarRiseSetViewModel, std::string>
make_western_fixed_star_rise_set_view_model(
    const EphemerisProvider& provider,
    double start_jd_tdb,
    double end_jd_tdb,
    const GeoLocation& location,
    const western::RiseSetOptions& options) {
    const auto time_text =
        [](double jd_tdb)
        -> std::expected<std::string, std::string> {
        const auto ut1 = ut1_jd_from_tdb(jd_tdb);
        if (!ut1) {
            return std::unexpected(ut1.error());
        }
        const auto civil = civil_from_ut1_jd(*ut1);
        if (!civil) {
            return std::unexpected(civil.error());
        }
        return format_civil_time(*civil);
    };
    const auto kind_text =
        [](western::RiseSetEventKind kind) -> std::string_view {
        switch (kind) {
            case western::RiseSetEventKind::Rise:
                return "升起";
            case western::RiseSetEventKind::Set:
                return "落下";
            case western::RiseSetEventKind::UpperTransit:
                return "上中天";
            case western::RiseSetEventKind::LowerTransit:
                return "下中天";
        }
        return {};
    };
    const auto start_text = time_text(start_jd_tdb);
    if (!start_text) {
        return std::unexpected(
            "fixed star rise set view: " +
            start_text.error());
    }
    const auto end_text = time_text(end_jd_tdb);
    if (!end_text) {
        return std::unexpected(
            "fixed star rise set view: " +
            end_text.error());
    }
    WesternFixedStarRiseSetViewModel view;
    for (std::size_t index = 0;
         index < western::kFixedStarCount; ++index) {
        const auto star =
            static_cast<western::FixedStar>(index);
        const auto name =
            std::string{western::fixed_star_name(star)};
        const auto set =
            western::fixed_star_rise_set_events(
                provider, star, start_jd_tdb,
                end_jd_tdb, location, options);
        if (!set) {
            return std::unexpected(
                "fixed star rise set view: " + name +
                ": " + set.error());
        }
        for (const auto& event : set->events) {
            const auto time = time_text(event.jd_tdb);
            if (!time) {
                return std::unexpected(
                    "fixed star rise set view: " +
                    name + ": " + time.error());
            }
            std::string text{name};
            text += ' ';
            text += kind_text(event.kind);
            text += " " + *time + " UT1";
            view.events.push_back(std::move(text));
        }
    }
    view.summary =
        "地点 纬度 " + fixed(location.latitude_deg, 3) +
        "° 经度 " + fixed(location.longitude_deg, 3) +
        "° · 窗口 " + *start_text + "–" + *end_text +
        " UT1 · " +
        std::to_string(western::kFixedStarCount) +
        " 颗固定恒星 · " +
        std::to_string(view.events.size()) +
        " 条升落中天事件";
    for (std::size_t index = 0;
         index < view.events.size(); ++index) {
        if (index != 0) {
            view.events_text += " · ";
        }
        view.events_text += view.events[index];
    }
    return view;
}

std::expected<WesternHeliacalConjunctionViewModel, std::string>
make_western_heliacal_conjunction_view_model(
    const EphemerisProvider& provider,
    double start_jd_tdb,
    double end_jd_tdb) {
    const auto time_text =
        [](double jd_tdb)
        -> std::expected<std::string, std::string> {
        const auto ut1 = ut1_jd_from_tdb(jd_tdb);
        if (!ut1) {
            return std::unexpected(ut1.error());
        }
        const auto civil = civil_from_ut1_jd(*ut1);
        if (!civil) {
            return std::unexpected(civil.error());
        }
        return format_civil_time(*civil);
    };
    const auto start_text = time_text(start_jd_tdb);
    if (!start_text) {
        return std::unexpected(
            "heliacal conjunction view: " +
            start_text.error());
    }
    const auto end_text = time_text(end_jd_tdb);
    if (!end_text) {
        return std::unexpected(
            "heliacal conjunction view: " +
            end_text.error());
    }
    WesternHeliacalConjunctionViewModel view;
    for (std::size_t index = 0;
         index < western::kFixedStarCount; ++index) {
        const auto star =
            static_cast<western::FixedStar>(index);
        const auto name =
            std::string{western::fixed_star_name(star)};
        const auto set =
            western::heliacal_conjunctions(
                provider, star, start_jd_tdb,
                end_jd_tdb);
        if (!set) {
            return std::unexpected(
                "heliacal conjunction view: " +
                name + ": " + set.error());
        }
        for (const auto& event : set->events) {
            const auto time = time_text(event.jd_tdb);
            if (!time) {
                return std::unexpected(
                    "heliacal conjunction view: " +
                    name + ": " + time.error());
            }
            std::string text{name};
            text += " 偕日合 " + *time +
                    " UT1 黄经 " +
                    fixed(event.longitude_deg, 3) +
                    "°";
            view.events.push_back(std::move(text));
        }
    }
    view.summary =
        "窗口 " + *start_text + "–" + *end_text +
        " UT1 · " +
        std::to_string(western::kFixedStarCount) +
        " 颗固定恒星 · " +
        std::to_string(view.events.size()) +
        " 次偕日合";
    for (std::size_t index = 0;
         index < view.events.size(); ++index) {
        if (index != 0) {
            view.events_text += " · ";
        }
        view.events_text += view.events[index];
    }
    return view;
}

std::expected<WesternHeliacalEventViewModel, std::string>
make_western_heliacal_event_view_model(
    const EphemerisProvider& provider,
    double start_jd_tdb,
    double end_jd_tdb,
    const GeoLocation& location,
    const western::HeliacalOptions& options) {
    const auto time_text =
        [](double jd_tdb)
        -> std::expected<std::string, std::string> {
        const auto ut1 = ut1_jd_from_tdb(jd_tdb);
        if (!ut1) {
            return std::unexpected(ut1.error());
        }
        const auto civil = civil_from_ut1_jd(*ut1);
        if (!civil) {
            return std::unexpected(civil.error());
        }
        return format_civil_time(*civil);
    };
    const auto kind_text =
        [](western::HeliacalEventKind kind) -> std::string_view {
        switch (kind) {
            case western::HeliacalEventKind::HeliacalRising:
                return "偕日升";
            case western::HeliacalEventKind::HeliacalSetting:
                return "偕日没";
        }
        return {};
    };
    const auto start_text = time_text(start_jd_tdb);
    if (!start_text) {
        return std::unexpected(
            "heliacal event view: " + start_text.error());
    }
    const auto end_text = time_text(end_jd_tdb);
    if (!end_text) {
        return std::unexpected(
            "heliacal event view: " + end_text.error());
    }
    WesternHeliacalEventViewModel view;
    for (std::size_t index = 0;
         index < western::kFixedStarCount; ++index) {
        const auto star =
            static_cast<western::FixedStar>(index);
        const auto name =
            std::string{western::fixed_star_name(star)};
        const auto set = western::heliacal_events(
            provider, star, start_jd_tdb, end_jd_tdb,
            location, options);
        if (!set) {
            return std::unexpected(
                "heliacal event view: " + name +
                ": " + set.error());
        }
        for (const auto& event : set->events) {
            const auto time = time_text(event.jd_tdb);
            if (!time) {
                return std::unexpected(
                    "heliacal event view: " + name +
                    ": " + time.error());
            }
            std::string text{name};
            text += ' ';
            text += kind_text(event.kind);
            text += " " + *time + " UT1 太阳高度 " +
                    fixed(event.sun_altitude_deg, 3) +
                    "° 时角 " +
                    fixed(event.sun_hour_angle_deg, 3) +
                    "°";
            view.events.push_back(std::move(text));
        }
    }
    view.summary =
        "地点 纬度 " + fixed(location.latitude_deg, 3) +
        "° 经度 " + fixed(location.longitude_deg, 3) +
        "° · 窗口 " + *start_text + "–" + *end_text +
        " UT1 · " +
        std::to_string(western::kFixedStarCount) +
        " 颗固定恒星 · " +
        std::to_string(view.events.size()) +
        " 条偕日升落事件";
    for (std::size_t index = 0;
         index < view.events.size(); ++index) {
        if (index != 0) {
            view.events_text += " · ";
        }
        view.events_text += view.events[index];
    }
    return view;
}

std::expected<WesternLocalSpaceViewModel, std::string>
make_western_local_space_view_model(
    const western::Chart& chart,
    const western::LocalSpaceOptions& options) {
    const auto set =
        western::local_space_lines(chart, options);
    if (!set) {
        return std::unexpected(
            "local space view: " + set.error());
    }
    const auto body_text =
        [](Body body) -> std::string {
            const auto found = std::find(
                western::kBodyOrder.begin(),
                western::kBodyOrder.end(), body);
            if (found == western::kBodyOrder.end()) {
                return {};
            }
            return std::string{
                kBodyNames[static_cast<std::size_t>(
                    found - western::kBodyOrder.begin())]};
        };
    WesternLocalSpaceViewModel view;
    view.lines.reserve(set->lines.size());
    for (const auto& line : set->lines) {
        std::string text = body_text(line.body);
        text += " 方位 " +
                fixed(line.azimuth_deg, 3) + "°";
        text += " 高度 " +
                fixed(line.altitude_deg, 3) + "°";
        text += " 采样 " +
                std::to_string(line.points.size());
        view.lines.push_back(std::move(text));
    }
    for (std::size_t index = 0;
         index < view.lines.size(); ++index) {
        if (index != 0) {
            view.lines_text += " · ";
        }
        view.lines_text += view.lines[index];
    }
    return view;
}

std::expected<WesternParanViewModel, std::string>
make_western_paran_view_model(
    const western::Chart& chart,
    const western::ParanOptions& options) {
    const auto set = western::parans(chart, options);
    if (!set) {
        return std::unexpected(
            "paran view: " + set.error());
    }
    const auto body_text =
        [](Body body) -> std::string {
            const auto found = std::find(
                western::kBodyOrder.begin(),
                western::kBodyOrder.end(), body);
            if (found == western::kBodyOrder.end()) {
                return {};
            }
            return std::string{
                kBodyNames[static_cast<std::size_t>(
                    found - western::kBodyOrder.begin())]};
        };
    WesternParanViewModel view;
    view.parans.reserve(set->parans.size());
    for (const auto& event : set->parans) {
        std::string text = body_text(event.first_body);
        text += ' ';
        text += western::astrocartography_line_kind_name(
            event.first_kind);
        text += " × ";
        text += body_text(event.second_body);
        text += ' ';
        text += western::astrocartography_line_kind_name(
            event.second_kind);
        text += " 纬度 " +
                fixed(event.latitude_deg, 3) + "°";
        text += " 经度 " +
                fixed(event.longitude_deg, 3) + "°";
        view.parans.push_back(std::move(text));
    }
    for (std::size_t index = 0;
         index < view.parans.size(); ++index) {
        if (index != 0) {
            view.parans_text += " · ";
        }
        view.parans_text += view.parans[index];
    }
    return view;
}

std::expected<WesternParanLatitudeViewModel, std::string>
make_western_paran_latitude_view_model(
    const western::Chart& chart,
    const std::vector<GeoLocation>& places,
    const western::ParanLatitudeProximityOptions& options) {
    const auto bands =
        western::paran_latitude_bands(chart, options.bands);
    if (!bands) {
        return std::unexpected(
            "paran latitude view: " + bands.error());
    }
    const auto body_text =
        [](Body body) -> std::string {
            const auto found = std::find(
                western::kBodyOrder.begin(),
                western::kBodyOrder.end(), body);
            if (found == western::kBodyOrder.end()) {
                return {};
            }
            return std::string{
                kBodyNames[static_cast<std::size_t>(
                    found - western::kBodyOrder.begin())]};
        };
    const auto band_text =
        [&](const western::ParanLatitudeBand& band) {
            std::string text = body_text(band.first_body);
            text += ' ';
            text += western::astrocartography_line_kind_name(
                band.first_kind);
            text += " × ";
            text += body_text(band.second_body);
            text += ' ';
            text += western::astrocartography_line_kind_name(
                band.second_kind);
            text += " 纬度 " +
                    fixed(band.latitude_deg, 3) + "°";
            return text;
        };
    WesternParanLatitudeViewModel view;
    view.bands.reserve(bands->bands.size());
    for (const auto& band : bands->bands) {
        view.bands.push_back(band_text(band));
    }
    for (std::size_t index = 0;
         index < view.bands.size(); ++index) {
        if (index != 0) {
            view.bands_text += " · ";
        }
        view.bands_text += view.bands[index];
    }
    const auto proximity =
        western::paran_latitude_proximities(
            chart, places, options);
    if (!proximity) {
        return std::unexpected(
            "paran latitude view: " +
            proximity.error());
    }
    for (const auto& place : proximity->places) {
        for (const auto& match : place.matches) {
            std::string text =
                "地点 纬度 " +
                fixed(place.location.latitude_deg, 3) +
                "° 经度 " +
                fixed(place.location.longitude_deg, 3) +
                "° · " + band_text(match.band) +
                " · 距离 " +
                fixed(match.distance_deg, 3) +
                "° · 最近点 纬度 " +
                fixed(match.nearest_point.latitude_deg,
                      3) +
                "° 经度 " +
                fixed(match.nearest_point.longitude_deg,
                      3) +
                "°";
            view.proximities.push_back(
                std::move(text));
        }
    }
    for (std::size_t index = 0;
         index < view.proximities.size(); ++index) {
        if (index != 0) {
            view.proximities_text += " · ";
        }
        view.proximities_text +=
            view.proximities[index];
    }
    return view;
}

std::expected<WesternAcgMapViewModel, std::string>
make_western_acg_map_view_model(
    const western::Chart& chart,
    const std::vector<GeoLocation>& places,
    MapProjection projection,
    const MapViewport& viewport) {
    const auto set = western::astrocartography(chart);
    if (!set) {
        return std::unexpected(
            "acg map view: " + set.error());
    }
    const auto body_text =
        [](Body body) -> std::string {
            const auto found = std::find(
                western::kBodyOrder.begin(),
                western::kBodyOrder.end(), body);
            if (found == western::kBodyOrder.end()) {
                return {};
            }
            return std::string{
                kBodyNames[static_cast<std::size_t>(
                    found - western::kBodyOrder.begin())]};
        };
    WesternAcgMapViewModel view;
    view.lines.reserve(set->lines.size());
    for (const auto& line : set->lines) {
        std::string text = body_text(line.body);
        text += ' ';
        text += western::astrocartography_line_kind_name(
            line.kind);
        if (line.points.empty()) {
            text += " 无采样点";
        } else {
            const auto path = project_map_path(
                line.points, projection, viewport);
            if (!path) {
                return std::unexpected(
                    "acg map view: " + path.error());
            }
            text += " " +
                    std::to_string(line.points.size()) +
                    " 点 起点 (" +
                    fixed(path->front().x, 4) + ", " +
                    fixed(path->front().y, 4) +
                    ") 终点 (" +
                    fixed(path->back().x, 4) + ", " +
                    fixed(path->back().y, 4) + ")";
        }
        view.lines.push_back(std::move(text));
    }
    for (std::size_t index = 0;
         index < view.lines.size(); ++index) {
        if (index != 0) {
            view.lines_text += " · ";
        }
        view.lines_text += view.lines[index];
    }
    view.summary =
        std::string{map_projection_name(projection)};
    view.summary +=
        " · 视口 经度 " +
        fixed(viewport.west_longitude_deg, 3) + "°–" +
        fixed(viewport.east_longitude_deg, 3) +
        "° 纬度 " +
        fixed(viewport.south_latitude_deg, 3) + "°–" +
        fixed(viewport.north_latitude_deg, 3) +
        "° · " + std::to_string(view.lines.size()) +
        " 条线 · " + std::to_string(places.size()) +
        " 个地点";
    for (const auto& location : places) {
        const auto point = project_map_point(
            location, projection, viewport);
        if (!point) {
            return std::unexpected(
                "acg map view: " + point.error());
        }
        std::string text =
            "地点 纬度 " +
            fixed(location.latitude_deg, 3) +
            "° 经度 " +
            fixed(location.longitude_deg, 3) +
            "° 投影 (" + fixed(point->x, 4) + ", " +
            fixed(point->y, 4) + ")";
        view.locations.push_back(std::move(text));
    }
    for (std::size_t index = 0;
         index < view.locations.size(); ++index) {
        if (index != 0) {
            view.locations_text += " · ";
        }
        view.locations_text += view.locations[index];
    }
    return view;
}

std::expected<WesternAcgTimingViewModel, std::string>
make_western_acg_timing_view_model(
    const EphemerisProvider& provider,
    const GeoLocation& location,
    double start_jd_tdb,
    double end_jd_tdb,
    const western::AstrocartographyTimingOptions& options) {
    const auto set =
        western::astrocartography_time_windows(
            provider, location, start_jd_tdb, end_jd_tdb,
            options);
    if (!set) {
        return std::unexpected(
            "acg timing view: " + set.error());
    }
    const auto time_text =
        [](double jd_tdb)
        -> std::expected<std::string, std::string> {
        const auto ut1 = ut1_jd_from_tdb(jd_tdb);
        if (!ut1) {
            return std::unexpected(ut1.error());
        }
        const auto civil = civil_from_ut1_jd(*ut1);
        if (!civil) {
            return std::unexpected(civil.error());
        }
        return format_civil_time(*civil);
    };
    const auto start_text = time_text(start_jd_tdb);
    if (!start_text) {
        return std::unexpected(
            "acg timing view: " + start_text.error());
    }
    const auto end_text = time_text(end_jd_tdb);
    if (!end_text) {
        return std::unexpected(
            "acg timing view: " + end_text.error());
    }
    const auto body_text =
        [](Body body) -> std::string {
            const auto found = std::find(
                western::kBodyOrder.begin(),
                western::kBodyOrder.end(), body);
            if (found == western::kBodyOrder.end()) {
                return {};
            }
            return std::string{
                kBodyNames[static_cast<std::size_t>(
                    found - western::kBodyOrder.begin())]};
        };
    WesternAcgTimingViewModel view;
    view.summary =
        "地点 纬度 " + fixed(location.latitude_deg, 3) +
        "° 经度 " + fixed(location.longitude_deg, 3) +
        "° · 窗口 " + *start_text + "–" + *end_text +
        " UT1 · 容许度 " + fixed(set->orb_deg, 3) +
        "° · 扫描步长 " +
        fixed(set->scan_step_days, 3) +
        " 天 · " + std::to_string(set->windows.size()) +
        " 条";
    view.windows.reserve(set->windows.size());
    for (const auto& item : set->windows) {
        const auto exact = time_text(item.exact_jd_tdb);
        const auto start = time_text(item.start_jd_tdb);
        const auto end = time_text(item.end_jd_tdb);
        if (!exact || !start || !end) {
            const std::string error =
                !exact
                    ? exact.error()
                    : (!start ? start.error() : end.error());
            return std::unexpected(
                "acg timing view: " + error);
        }
        std::string text = body_text(item.body);
        text += ' ';
        text += western::astrocartography_line_kind_name(
            item.angle);
        text += " 精确 " + *exact +
                " UT1 窗口 " + *start + "–" + *end +
                " UT1";
        view.windows.push_back(std::move(text));
    }
    for (std::size_t index = 0;
         index < view.windows.size(); ++index) {
        if (index != 0) {
            view.windows_text += " · ";
        }
        view.windows_text += view.windows[index];
    }
    return view;
}

std::expected<WesternGauquelinViewModel, std::string>
make_western_gauquelin_view_model(const western::Chart& chart) {
    const auto stats =
        western::gauquelin_sector_statistics(chart);
    if (!stats) {
        return std::unexpected(
            "gauquelin view: " + stats.error());
    }
    WesternGauquelinViewModel view;
    view.bodies.reserve(western::kBodyCount);
    for (std::size_t index = 0;
         index < western::kBodyCount; ++index) {
        const auto& body = stats->bodies[index];
        std::string text{kBodyNames[index]};
        text += " 扇区 " +
                std::to_string(
                    static_cast<unsigned>(body.sector));
        text += ' ';
        text += western::gauquelin_zone_name(body.zone);
        text += " 黄经 " +
                fixed(body.longitude_deg, 3) + "°";
        view.bodies.push_back(std::move(text));
    }
    view.sectors.reserve(stats->sector_counts.size());
    for (std::size_t index = 0;
         index < stats->sector_counts.size(); ++index) {
        std::string text{
            "扇区 " + std::to_string(index + 1)};
        text += " " +
                std::to_string(stats->sector_counts[index]) +
                " 颗";
        view.sectors.push_back(std::move(text));
    }
    view.summary =
        "高奎林 36 扇区 · 正区 " +
        std::to_string(stats->plus_zone_count) +
        " · 中性区 " +
        std::to_string(stats->neutral_zone_count);
    for (std::size_t index = 0;
         index < view.bodies.size(); ++index) {
        if (index != 0) {
            view.bodies_text += " · ";
        }
        view.bodies_text += view.bodies[index];
    }
    for (std::size_t index = 0;
         index < view.sectors.size(); ++index) {
        if (index != 0) {
            view.sectors_text += " · ";
        }
        view.sectors_text += view.sectors[index];
    }
    return view;
}

std::expected<WesternLunarPointViewModel, std::string>
make_western_lunar_point_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    western::NodeModel node_model) {
    const auto set = western::lunar_point_positions(
        provider, chart.request.jd_tdb, chart.houses,
        node_model);
    if (!set) {
        return std::unexpected(
            "lunar points view: " + set.error());
    }
    WesternLunarPointViewModel view;
    view.points.reserve(set->positions.size());
    for (const auto& position : set->positions) {
        std::string text{
            western::lunar_point_name(position.kind)};
        text += ' ';
        text += sign_degree_text(position.longitude_deg);
        text += ' ' +
                std::to_string(
                    static_cast<unsigned>(position.house)) +
                "宫";
        text += ' ';
        text += speed_text(position.retrograde,
                           position.speed_deg_per_day);
        view.points.push_back(std::move(text));
    }
    view.summary =
        "6 个日月虚点 · " +
        std::string{node_model ==
                            western::NodeModel::MeanNode
                        ? "平交点"
                        : "真交点"};
    for (std::size_t index = 0;
         index < view.points.size(); ++index) {
        if (index != 0) {
            view.points_text += " · ";
        }
        view.points_text += view.points[index];
    }
    return view;
}

std::expected<WesternAuxiliaryPointViewModel, std::string>
make_western_auxiliary_point_view_model(
    const western::Chart& chart) {
    const auto set = western::auxiliary_points(chart);
    if (!set) {
        return std::unexpected(
            "auxiliary points view: " + set.error());
    }
    WesternAuxiliaryPointViewModel view;
    view.points.reserve(set->positions.size());
    for (const auto& position : set->positions) {
        std::string text{
            western::auxiliary_point_name(position.kind)};
        text += ' ';
        text += sign_degree_text(position.longitude_deg);
        text += ' ' +
                std::to_string(
                    static_cast<unsigned>(position.house)) +
                "宫";
        view.points.push_back(std::move(text));
    }
    view.summary =
        "4 个辅助点 · 地方视恒星时 " +
        fixed(set->local_sidereal_deg, 3) +
        "° · 真黄赤交角 " +
        fixed(set->true_obliquity_deg, 3) +
        "° · 纬度 " +
        fixed(set->latitude_deg, 3) + "°";
    for (std::size_t index = 0;
         index < view.points.size(); ++index) {
        if (index != 0) {
            view.points_text += " · ";
        }
        view.points_text += view.points[index];
    }
    return view;
}

std::expected<WesternHermeticLotViewModel, std::string>
make_western_hermetic_lot_view_model(
    const western::Chart& chart) {
    const auto set = western::hermetic_lots(chart);
    if (!set) {
        return std::unexpected(
            "hermetic lots view: " + set.error());
    }
    WesternHermeticLotViewModel view;
    view.day_chart = set->day_chart;
    view.positions.reserve(set->positions.size());
    for (const auto& position : set->positions) {
        std::string text{
            western::lot_name(position.kind)};
        text += ' ';
        text += sign_degree_text(position.longitude_deg);
        text += ' ';
        text += std::to_string(
            static_cast<unsigned>(position.house));
        text += "宫";
        view.positions.push_back(std::move(text));
    }
    view.summary =
        std::string{set->day_chart ? "昼盘" : "夜盘"} +
        " · 7 个赫尔墨斯点";
    for (std::size_t index = 0;
         index < view.positions.size(); ++index) {
        if (index != 0) {
            view.positions_text += " · ";
        }
        view.positions_text += view.positions[index];
    }
    return view;
}

std::expected<WesternCustomLotViewModel, std::string>
make_western_custom_lot_view_model(
    const western::Chart& chart,
    const western::CustomLotFormula& formula) {
    const auto result =
        western::custom_lot(chart, formula);
    if (!result) {
        return std::unexpected(
            "custom lot view: " + result.error());
    }
    WesternCustomLotViewModel view;
    view.day_chart = result->day_chart;
    view.text =
        sign_degree_text(result->longitude_deg) + ' ' +
        std::to_string(
            static_cast<unsigned>(result->house)) +
        "宫";
    view.summary =
        std::string{result->day_chart ? "昼盘" : "夜盘"} +
        " · 自定义阿拉伯点 " +
        fixed(result->longitude_deg, 3) + "° " +
        view.text;
    return view;
}

std::expected<WesternTraditionalLotsViewModel, std::string>
make_western_traditional_lots_view_model(
    const western::Chart& chart) {
    const auto set = western::traditional_lots(chart);
    if (!set) {
        return std::unexpected("traditional lots view: " + set.error());
    }
    WesternTraditionalLotsViewModel view;
    view.day_chart = set->day_chart;
    view.entries.reserve(set->positions.size());
    for (const auto& p : set->positions) {
        std::string text{western::traditional_lot_name(p.kind)};
        text += ' ';
        text += sign_degree_text(p.longitude_deg);
        text += ' ';
        text += std::to_string(static_cast<unsigned>(p.house));
        text += "宫";
        view.entries.push_back(std::move(text));
    }
    view.summary = std::string{set->day_chart ? "昼盘" : "夜盘"} +
                   " · " + std::to_string(view.entries.size()) +
                   " 个传统阿拉伯点（比鲁尼 §476）";
    for (std::size_t i = 0; i < view.entries.size(); ++i) {
        if (i != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[i];
    }
    return view;
}

std::expected<WesternReceptionViewModel, std::string>
make_western_reception_view_model(
    const western::Chart& chart,
    const western::ReceptionOptions& options) {
    const auto set = western::receptions(chart, options);
    if (!set) {
        return std::unexpected(
            "reception view: " + set.error());
    }
    WesternReceptionViewModel view;
    view.day_chart = set->day_chart;
    view.receptions.reserve(set->receptions.size());
    for (const auto& reception : set->receptions) {
        std::string text{
            western::classical_ruler_name(
                reception.receiver)};
        text += " 接纳 ";
        text += western::classical_ruler_name(
            reception.received);
        text += ' ';
        text += western::reception_dignity_name(
            reception.dignity);
        view.receptions.push_back(std::move(text));
    }
    view.mutual.reserve(set->mutual_receptions.size());
    for (const auto& pair : set->mutual_receptions) {
        std::string text{
            western::classical_ruler_name(pair.first)};
        text += " ↔ ";
        text += western::classical_ruler_name(
            pair.second);
        view.mutual.push_back(std::move(text));
    }
    view.summary =
        std::string{set->day_chart ? "昼盘" : "夜盘"} +
        " · 接纳 " +
        std::to_string(view.receptions.size()) +
        " 条 · 互惠 " +
        std::to_string(view.mutual.size()) + " 对";
    for (std::size_t index = 0;
         index < view.receptions.size(); ++index) {
        if (index != 0) {
            view.receptions_text += " · ";
        }
        view.receptions_text += view.receptions[index];
    }
    for (std::size_t index = 0;
         index < view.mutual.size(); ++index) {
        if (index != 0) {
            view.mutual_text += " · ";
        }
        view.mutual_text += view.mutual[index];
    }
    return view;
}

std::expected<WesternSolarProximityViewModel, std::string>
make_western_solar_proximity_view_model(
    const western::Chart& chart,
    const western::SolarProximityOptions& options) {
    const auto set =
        western::solar_proximities(chart, options);
    if (!set) {
        return std::unexpected(
            "solar proximity view: " + set.error());
    }
    const auto body_text =
        [](Body body) -> std::string {
            const auto found = std::find(
                western::kBodyOrder.begin(),
                western::kBodyOrder.end(), body);
            if (found == western::kBodyOrder.end()) {
                return {};
            }
            return std::string{
                kBodyNames[static_cast<std::size_t>(
                    found - western::kBodyOrder.begin())]};
        };
    WesternSolarProximityViewModel view;
    std::array<std::size_t, 4> counts{};
    view.bodies.reserve(set->bodies.size());
    for (const auto& item : set->bodies) {
        const auto kind_index =
            static_cast<std::size_t>(item.kind);
        if (kind_index < counts.size()) {
            ++counts[kind_index];
        }
        std::string text{
            body_text(item.body)};
        text += ' ';
        text += western::solar_proximity_kind_name(
            item.kind);
        text += " 黄经 " +
                fixed(item.longitude_deg, 3) +
                "° 距日 " +
                fixed(item.separation_deg, 3) + "°";
        view.bodies.push_back(std::move(text));
    }
    view.summary =
        "太阳 黄经 " +
        fixed(set->sun_longitude_deg, 3) +
        "° · 9 曜 · 日核 " +
        std::to_string(counts[0]) + " · 焦伤 " +
        std::to_string(counts[1]) + " · 光束下 " +
        std::to_string(counts[2]) + " · 无 " +
        std::to_string(counts[3]);
    for (std::size_t index = 0;
         index < view.bodies.size(); ++index) {
        if (index != 0) {
            view.bodies_text += " · ";
        }
        view.bodies_text += view.bodies[index];
    }
    return view;
}

std::expected<WesternVoidOfCourseViewModel, std::string>
make_western_void_of_course_view_model(
    const western::Chart& chart,
    const western::VoidOfCourseOptions& options) {
    const auto result =
        western::void_of_course_moon(chart, options);
    if (!result) {
        return std::unexpected(
            "void of course view: " + result.error());
    }
    const auto body_text =
        [](Body body) -> std::string {
            const auto found = std::find(
                western::kBodyOrder.begin(),
                western::kBodyOrder.end(), body);
            if (found == western::kBodyOrder.end()) {
                return {};
            }
            return std::string{
                kBodyNames[static_cast<std::size_t>(
                    found - western::kBodyOrder.begin())]};
        };
    const auto aspect_text =
        [&](const western::VoidOfCourseAspect& aspect) {
            std::string text{body_text(aspect.body)};
            text += ' ';
            text += western::aspect_name(aspect.kind);
            text += ' ';
            text += fixed(aspect.days_from_chart, 3);
            text += " 天";
            return text;
        };
    WesternVoidOfCourseViewModel view;
    view.void_of_course = result->void_of_course;
    view.summary =
        std::string{western::void_of_course_scope_name(
            result->scope)} +
        " · " +
        std::string{western::void_of_course_model_name(
            result->model)} +
        " · " +
        (result->void_of_course ? "空亡" : "非空亡");
    view.details.push_back(
        "月亮 黄经 " +
        fixed(result->moon_longitude_deg, 3) +
        "° 速度 " +
        fixed(result->moon_speed_deg_per_day, 3) +
        "°/日 离星座 " +
        fixed(result->sign_exit_days, 3) + " 天");
    if (result->next_aspect) {
        view.details.push_back(
            "下一相位 " +
            aspect_text(*result->next_aspect));
    }
    if (result->previous_aspect) {
        view.details.push_back(
            "上一相位 " +
            aspect_text(*result->previous_aspect));
    }
    if (result->next_aspect_after_sign_exit) {
        view.details.push_back("下一相位在离星座后");
    }
    if (result->sign_mitigation) {
        view.details.push_back("星座例外");
    }
    for (std::size_t index = 0;
         index < view.details.size(); ++index) {
        if (index != 0) {
            view.details_text += " · ";
        }
        view.details_text += view.details[index];
    }
    return view;
}

std::expected<WesternHouseAlmutenViewModel, std::string>
make_western_house_almuten_view_model(
    const western::Chart& chart,
    const western::DignityOptions& options) {
    const auto set =
        western::house_almutens(chart, options);
    if (!set) {
        return std::unexpected(
            "house almuten view: " + set.error());
    }
    WesternHouseAlmutenViewModel view;
    view.day_chart = set->day_chart;
    std::array<std::size_t, 7> counts{};
    view.houses.reserve(set->houses.size());
    for (std::size_t index = 0;
         index < set->houses.size(); ++index) {
        const auto& house = set->houses[index];
        std::string text =
            "第" + std::to_string(index + 1) + "宫 ";
        text += sign_degree_text(house.longitude_deg);
        text += ' ';
        if (house.almutens.empty()) {
            text += "—";
        } else {
            for (std::size_t ruler_index = 0;
                 ruler_index < house.almutens.size();
                 ++ruler_index) {
                if (ruler_index != 0) {
                    text += "、";
                }
                const auto ruler =
                    house.almutens[ruler_index];
                text += western::classical_ruler_name(ruler);
                const auto counted =
                    static_cast<std::size_t>(ruler);
                if (counted < counts.size()) {
                    ++counts[counted];
                }
            }
        }
        view.houses.push_back(std::move(text));
    }
    view.summary =
        std::string{set->day_chart ? "昼盘" : "夜盘"} +
        " · 12 宫头";
    for (std::size_t index = 0;
         index < counts.size(); ++index) {
        view.summary += " · ";
        view.summary += western::classical_ruler_name(
            static_cast<western::ClassicalRuler>(index));
        view.summary += ' ';
        view.summary += std::to_string(counts[index]);
    }
    for (std::size_t index = 0;
         index < view.houses.size(); ++index) {
        if (index != 0) {
            view.houses_text += " · ";
        }
        view.houses_text += view.houses[index];
    }
    return view;
}

std::expected<WesternDegreeAlmutenViewModel, std::string>
make_western_degree_almuten_view_model(
    const western::Chart& chart,
    const western::DignityOptions& options) {
    const auto ascendant =
        western::almuten_of_degree(
            chart, chart.angles.ascendant_deg, options);
    if (!ascendant) {
        return std::unexpected(
            "degree almuten view: " + ascendant.error());
    }
    const auto midheaven =
        western::midheaven_almuten(chart, options);
    if (!midheaven) {
        return std::unexpected(
            "degree almuten view: " + midheaven.error());
    }
    WesternDegreeAlmutenViewModel view;
    view.day_chart = ascendant->day_chart;
    const auto append =
        [&view](const char* label,
                const western::DegreeAlmuten& item) {
            std::string text = label;
            text += ' ';
            text += sign_degree_text(item.longitude_deg);
            text += ' ';
            if (item.almutens.empty()) {
                text += "—";
            } else {
                for (std::size_t ruler_index = 0;
                     ruler_index < item.almutens.size();
                     ++ruler_index) {
                    if (ruler_index != 0) {
                        text += "、";
                    }
                    text += western::classical_ruler_name(
                        item.almutens[ruler_index]);
                }
            }
            view.entries.push_back(std::move(text));
        };
    append("上升", *ascendant);
    append("中天", *midheaven);
    view.summary =
        "宫神星 " +
        std::to_string(view.entries.size()) +
        " 点 · " +
        std::string{ascendant->day_chart ? "昼盘" : "夜盘"};
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternPlanetaryJoyViewModel, std::string>
make_western_planetary_joy_view_model(
    const western::Chart& chart) {
    const auto set = western::planetary_joys(chart);
    if (!set) {
        return std::unexpected(
            "planetary joy view: " + set.error());
    }
    WesternPlanetaryJoyViewModel view;
    std::size_t in_joy = 0;
    view.bodies.reserve(set->bodies.size());
    for (const auto& joy : set->bodies) {
        if (joy.in_joy) {
            ++in_joy;
        }
        std::string text{
            western::classical_ruler_name(joy.ruler)};
        text += " 喜乐宫 ";
        text += std::to_string(
            static_cast<unsigned>(joy.joy_house));
        text += "宫 实际 ";
        text += std::to_string(
            static_cast<unsigned>(joy.actual_house));
        text += "宫 ";
        text += joy.in_joy ? "在喜乐宫" : "不在喜乐宫";
        view.bodies.push_back(std::move(text));
    }
    view.summary =
        std::to_string(view.bodies.size()) +
        " 古典行星 · " + std::to_string(in_joy) +
        " 颗在喜乐宫";
    for (std::size_t index = 0;
         index < view.bodies.size(); ++index) {
        if (index != 0) {
            view.bodies_text += " · ";
        }
        view.bodies_text += view.bodies[index];
    }
    return view;
}

std::expected<WesternDignityScoreViewModel, std::string>
make_western_dignity_score_view_model(
    const western::Chart& chart,
    const western::DignityOptions& options) {
    const auto set = western::dignity_scores(chart, options);
    if (!set) {
        return std::unexpected(
            "dignity score view: " + set.error());
    }
    WesternDignityScoreViewModel view;
    view.day_chart = set->day_chart;
    const western::DignityScore* best = nullptr;
    view.bodies.reserve(set->bodies.size());
    for (const auto& item : set->bodies) {
        if (best == nullptr || item.score > best->score) {
            best = &item;
        }
        std::string text{
            western::classical_ruler_name(item.ruler)};
        text += ' ';
        text += std::to_string(item.score);
        text += " 分 ";
        text += item.peregrine ? "游走" : "非游走";
        view.bodies.push_back(std::move(text));
    }
    if (best != nullptr) {
        view.summary =
            std::string{set->day_chart ? "昼盘" : "夜盘"} +
            " · 最高 " +
            std::string{
                western::classical_ruler_name(best->ruler)} +
            " " + std::to_string(best->score) + " 分";
    }
    for (std::size_t index = 0;
         index < view.bodies.size(); ++index) {
        if (index != 0) {
            view.bodies_text += " · ";
        }
        view.bodies_text += view.bodies[index];
    }
    return view;
}

std::expected<WesternDispositorViewModel, std::string>
make_western_dispositor_view_model(
    const western::Chart& chart) {
    const auto set = western::dispositor_chains(chart);
    if (!set) {
        return std::unexpected(
            "dispositor view: " + set.error());
    }
    WesternDispositorViewModel view;
    view.chains.reserve(set->chains.size());
    for (const auto& item : set->chains) {
        std::string text;
        if (item.is_self_disposed) {
            text = std::string{
                western::classical_ruler_name(
                    item.subject)};
            text += " 自庙";
        } else {
            for (std::size_t index = 0;
                 index < item.chain.size(); ++index) {
                if (index != 0) {
                    text += " → ";
                }
                text += western::classical_ruler_name(
                    item.chain[index]);
            }
            if (item.termination ==
                western::DispositorTermination::
                    TerminalCycle) {
                text += " 闭环";
            }
        }
        view.chains.push_back(std::move(text));
    }
    std::string finals;
    for (std::size_t index = 0;
         index < set->final_dispositors.size();
         ++index) {
        if (index != 0) {
            finals += "、";
        }
        finals += western::classical_ruler_name(
            set->final_dispositors[index]);
    }
    if (finals.empty()) {
        finals = "无";
    }
    view.summary =
        "7 古典行星 · 终点 " + finals +
        " · 闭环 " +
        std::to_string(set->cycles.size());
    for (std::size_t index = 0;
         index < view.chains.size(); ++index) {
        if (index != 0) {
            view.chains_text += " · ";
        }
        view.chains_text += view.chains[index];
    }
    return view;
}

std::expected<WesternLightTransferViewModel, std::string>
make_western_light_transfer_view_model(
    const western::Chart& chart,
    const western::AspectOrbs& orbs) {
    const auto translations =
        western::translations_of_light(chart, orbs);
    if (!translations) {
        return std::unexpected(
            "light transfer view: " +
            translations.error());
    }
    const auto collections =
        western::collections_of_light(chart, orbs);
    if (!collections) {
        return std::unexpected(
            "light transfer view: " +
            collections.error());
    }
    const auto body_text =
        [](Body body) -> std::string {
            const auto found = std::find(
                western::kBodyOrder.begin(),
                western::kBodyOrder.end(), body);
            if (found == western::kBodyOrder.end()) {
                return {};
            }
            return std::string{
                kBodyNames[static_cast<std::size_t>(
                    found - western::kBodyOrder.begin())]};
        };
    WesternLightTransferViewModel view;
    view.translations.reserve(translations->size());
    for (const auto& item : *translations) {
        std::string text{
            body_text(item.translator)};
        text += " 传递 ";
        text += body_text(item.source);
        text += ' ';
        text += western::aspect_name(item.source_aspect);
        text += "（" + fixed(item.source_orb_deg, 3) +
                "°）→ ";
        text += body_text(item.target);
        text += ' ';
        text += western::aspect_name(item.target_aspect);
        text += "（" + fixed(item.target_orb_deg, 3) +
                "°）";
        view.translations.push_back(std::move(text));
    }
    view.collections.reserve(collections->size());
    for (const auto& item : *collections) {
        std::string text{
            body_text(item.collector)};
        text += " 收集 ";
        text += body_text(item.first);
        text += ' ';
        text += western::aspect_name(item.first_aspect);
        text += "（" + fixed(item.first_orb_deg, 3) +
                "°）/ ";
        text += body_text(item.second);
        text += ' ';
        text += western::aspect_name(item.second_aspect);
        text += "（" + fixed(item.second_orb_deg, 3) +
                "°）";
        view.collections.push_back(std::move(text));
    }
    view.summary =
        "传递 " + std::to_string(view.translations.size()) +
        " 条 · 收集 " +
        std::to_string(view.collections.size()) + " 条";
    for (std::size_t index = 0;
         index < view.translations.size(); ++index) {
        if (index != 0) {
            view.translations_text += " · ";
        }
        view.translations_text += view.translations[index];
    }
    for (std::size_t index = 0;
         index < view.collections.size(); ++index) {
        if (index != 0) {
            view.collections_text += " · ";
        }
        view.collections_text += view.collections[index];
    }
    return view;
}

std::expected<WesternHayzViewModel, std::string>
make_western_hayz_view_model(
    const western::Chart& chart) {
    const auto set = western::planetary_hayz(chart);
    if (!set) {
        return std::unexpected(
            "hayz view: " + set.error());
    }
    const auto gender_text =
        [](western::PlanetaryGender gender)
        -> std::string_view {
        switch (gender) {
            case western::PlanetaryGender::Masculine:
                return "阳";
            case western::PlanetaryGender::Feminine:
                return "阴";
            case western::PlanetaryGender::Neutral:
                return "中性";
        }
        return {};
    };
    WesternHayzViewModel view;
    view.day_chart = set->sect == western::ChartSect::Day;
    std::size_t halb_count = 0;
    std::size_t hayz_count = 0;
    view.bodies.reserve(set->bodies.size());
    for (const auto& item : set->bodies) {
        if (item.halb) {
            ++halb_count;
        }
        if (item.hayz) {
            ++hayz_count;
        }
        std::string text{
            western::classical_ruler_name(item.ruler)};
        text += ' ';
        text += western::sect_membership_name(
            item.membership);
        text += ' ';
        text += gender_text(item.gender);
        text += ' ';
        text += western::zodiac_sign_name(item.sign);
        text += " 高度 ";
        text += fixed(item.altitude_deg, 3);
        text += "° ";
        text += item.above_horizon ? "地平线上"
                                   : "地平线下";
        if (item.membership ==
            western::SectMembership::Common) {
            text += " 不判";
        } else {
            text += item.halb ? " halb" : " 非halb";
            text += item.hayz ? " hayz" : " 非hayz";
        }
        view.bodies.push_back(std::move(text));
    }
    view.summary =
        std::string{
            set->sect == western::ChartSect::Day
                ? "昼盘"
                : "夜盘"} +
        " · halb " + std::to_string(halb_count) +
        " · hayz " + std::to_string(hayz_count);
    for (std::size_t index = 0;
         index < view.bodies.size(); ++index) {
        if (index != 0) {
            view.bodies_text += " · ";
        }
        view.bodies_text += view.bodies[index];
    }
    return view;
}

std::expected<WesternPlanetaryPhaseViewModel, std::string>
make_western_planetary_phase_view_model(
    const western::Chart& chart) {
    const auto set = western::planetary_phases(chart);
    if (!set) {
        return std::unexpected(
            "planetary phase view: " + set.error());
    }
    const auto body_text =
        [](Body body) -> std::string {
            const auto found = std::find(
                western::kBodyOrder.begin(),
                western::kBodyOrder.end(), body);
            if (found == western::kBodyOrder.end()) {
                return {};
            }
            return std::string{
                kBodyNames[static_cast<std::size_t>(
                    found - western::kBodyOrder.begin())]};
        };
    WesternPlanetaryPhaseViewModel view;
    std::array<std::size_t, 3> counts{};
    view.bodies.reserve(set->bodies.size());
    for (const auto& item : set->bodies) {
        const auto kind_index =
            static_cast<std::size_t>(item.kind);
        if (kind_index < counts.size()) {
            ++counts[kind_index];
        }
        std::string text{body_text(item.body)};
        text += ' ';
        text += western::planetary_phase_kind_name(
            item.kind);
        text += " 黄经 " +
                fixed(item.longitude_deg, 3) +
                "° 顺行角距 " +
                fixed(item.forward_separation_deg, 3) +
                "°";
        view.bodies.push_back(std::move(text));
    }
    view.summary =
        "太阳 黄经 " +
        fixed(set->sun_longitude_deg, 3) +
        "° · 5 曜 · 东出 " +
        std::to_string(counts[0]) + " · 西入 " +
        std::to_string(counts[1]) + " · 未定 " +
        std::to_string(counts[2]);
    for (std::size_t index = 0;
         index < view.bodies.size(); ++index) {
        if (index != 0) {
            view.bodies_text += " · ";
        }
        view.bodies_text += view.bodies[index];
    }
    return view;
}

std::expected<WesternAccidentalDignityViewModel, std::string>
make_western_accidental_dignity_view_model(
    const western::Chart& chart,
    const western::AccidentalDignityOptions& options) {
    const auto set =
        western::accidental_dignities(chart, options);
    if (!set) {
        return std::unexpected(
            "accidental dignity view: " + set.error());
    }
    const auto body_text =
        [](Body body) -> std::string {
            const auto found = std::find(
                western::kBodyOrder.begin(),
                western::kBodyOrder.end(), body);
            if (found == western::kBodyOrder.end()) {
                return {};
            }
            return std::string{
                kBodyNames[static_cast<std::size_t>(
                    found - western::kBodyOrder.begin())]};
        };
    WesternAccidentalDignityViewModel view;
    const western::AccidentalDignity* best = nullptr;
    view.bodies.reserve(set->bodies.size());
    for (const auto& item : set->bodies) {
        if (best == nullptr ||
            item.total_score > best->total_score) {
            best = &item;
        }
        std::string text{
            western::classical_ruler_name(item.ruler)};
        text += ' ';
        text += std::to_string(
            static_cast<unsigned>(item.house));
        text += "宫 总分 ";
        text += std::to_string(item.total_score);
        text += " 分";
        for (std::size_t index = 0;
             index < item.components.size(); ++index) {
            text += index == 0 ? " " : "、";
            const auto& component = item.components[index];
            text += western::accidental_dignity_kind_name(
                component.kind);
            text += ' ';
            text += component.weight >= 0 ? "+" : "";
            text += std::to_string(component.weight);
            if (component.witness) {
                text += "（" + body_text(*component.witness) +
                        "）";
            }
        }
        view.bodies.push_back(std::move(text));
    }
    if (best != nullptr) {
        view.summary =
            "古典行星 · 最高 " +
            std::string{
                western::classical_ruler_name(best->ruler)} +
            " " + std::to_string(best->total_score) + " 分";
    }
    for (std::size_t index = 0;
         index < view.bodies.size(); ++index) {
        if (index != 0) {
            view.bodies_text += " · ";
        }
        view.bodies_text += view.bodies[index];
    }
    return view;
}

std::expected<WesternEphemerisAccidentalDignityViewModel,
             std::string>
make_western_ephemeris_accidental_dignity_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::EphemerisAccidentalDignityOptions&
        options) {
    const auto set =
        western::accidental_dignities_with_ephemeris(
            provider, chart,
            western::NodeModel::TrueNode, options);
    if (!set) {
        return std::unexpected(
            "ephemeris accidental dignity view: " +
            set.error());
    }
    const auto body_text =
        [](Body body) -> std::string {
            const auto found = std::find(
                western::kBodyOrder.begin(),
                western::kBodyOrder.end(), body);
            if (found == western::kBodyOrder.end()) {
                return {};
            }
            return std::string{
                kBodyNames[static_cast<std::size_t>(
                    found - western::kBodyOrder.begin())]};
        };
    WesternEphemerisAccidentalDignityViewModel view;
    const western::AccidentalDignity* best = nullptr;
    view.bodies.reserve(set->bodies.size());
    for (const auto& item : set->bodies) {
        if (best == nullptr ||
            item.total_score > best->total_score) {
            best = &item;
        }
        std::string text{
            western::classical_ruler_name(item.ruler)};
        text += ' ';
        text += std::to_string(
            static_cast<unsigned>(item.house));
        text += "宫 总分 ";
        text += std::to_string(item.total_score);
        text += " 分";
        for (std::size_t index = 0;
             index < item.components.size(); ++index) {
            text += index == 0 ? " " : "、";
            const auto& component = item.components[index];
            text += western::accidental_dignity_kind_name(
                component.kind);
            text += ' ';
            text += component.weight >= 0 ? "+" : "";
            text += std::to_string(component.weight);
            if (component.witness) {
                text += "（" + body_text(*component.witness) +
                        "）";
            }
        }
        view.bodies.push_back(std::move(text));
    }
    if (best != nullptr) {
        view.summary =
            "星历偶然 · 最高 " +
            std::string{
                western::classical_ruler_name(best->ruler)} +
            " " + std::to_string(best->total_score) + " 分";
    }
    for (std::size_t index = 0;
         index < view.bodies.size(); ++index) {
        if (index != 0) {
            view.bodies_text += " · ";
        }
        view.bodies_text += view.bodies[index];
    }
    const auto add_point =
        [&view](const char* label, double longitude_deg) {
            std::string text = label;
            text += " 黄经 ";
            text += fixed(longitude_deg, 3);
            text += "°";
            view.points.push_back(std::move(text));
        };
    add_point("北交点", set->north_node_longitude_deg);
    add_point("南交点", set->south_node_longitude_deg);
    add_point(
        std::string{
            western::fixed_star_name(
                western::FixedStar::Regulus)}.c_str(),
        set->regulus_longitude_deg);
    add_point(
        std::string{
            western::fixed_star_name(
                western::FixedStar::Spica)}.c_str(),
        set->spica_longitude_deg);
    add_point(
        std::string{
            western::fixed_star_name(
                western::FixedStar::Algol)}.c_str(),
        set->algol_longitude_deg);
    for (std::size_t index = 0;
         index < view.points.size(); ++index) {
        if (index != 0) {
            view.points_text += " · ";
        }
        view.points_text += view.points[index];
    }
    return view;
}

std::expected<WesternDignityTotalViewModel, std::string>
make_western_dignity_total_view_model(
    const western::Chart& chart,
    const western::DignityTotalOptions& options) {
    const auto set =
        western::dignity_totals(chart, options);
    if (!set) {
        return std::unexpected(
            "dignity total view: " + set.error());
    }
    WesternDignityTotalViewModel view;
    const western::DignityTotal* best = nullptr;
    view.bodies.reserve(set->bodies.size());
    for (const auto& item : set->bodies) {
        if (best == nullptr ||
            item.total_score > best->total_score) {
            best = &item;
        }
        std::string text{
            western::classical_ruler_name(item.ruler)};
        text += " 必然 " +
                std::to_string(item.essential_score);
        text += " · 互容 " +
                std::to_string(
                    item.mutual_reception_score);
        text += " · 偶然 " +
                std::to_string(item.accidental_score);
        text += " · 合计 " +
                std::to_string(item.total_score);
        view.bodies.push_back(std::move(text));
    }
    if (best != nullptr) {
        view.summary =
            "7 古典行星 · 最高 " +
            std::string{
                western::classical_ruler_name(best->ruler)} +
            " " + std::to_string(best->total_score) + " 分";
    }
    for (std::size_t index = 0;
         index < view.bodies.size(); ++index) {
        if (index != 0) {
            view.bodies_text += " · ";
        }
        view.bodies_text += view.bodies[index];
    }
    return view;
}

std::expected<WesternEphemerisDignityTotalViewModel, std::string>
make_western_ephemeris_dignity_total_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::EphemerisDignityTotalOptions& options) {
    const auto set =
        western::dignity_totals_with_ephemeris(
            provider, chart,
            western::NodeModel::TrueNode, options);
    if (!set) {
        return std::unexpected(
            "ephemeris dignity total view: " +
            set.error());
    }
    WesternEphemerisDignityTotalViewModel view;
    const western::DignityTotal* best = nullptr;
    view.bodies.reserve(set->bodies.size());
    for (const auto& item : set->bodies) {
        if (best == nullptr ||
            item.total_score > best->total_score) {
            best = &item;
        }
        std::string text{
            western::classical_ruler_name(item.ruler)};
        text += " 必然 " +
                std::to_string(item.essential_score);
        text += " · 互容 " +
                std::to_string(
                    item.mutual_reception_score);
        text += " · 偶然 " +
                std::to_string(item.accidental_score);
        text += " · 合计 " +
                std::to_string(item.total_score);
        view.bodies.push_back(std::move(text));
    }
    if (best != nullptr) {
        view.summary =
            "星历合计 7 古典行星 · 最高 " +
            std::string{
                western::classical_ruler_name(best->ruler)} +
            " " + std::to_string(best->total_score) + " 分";
    }
    for (std::size_t index = 0;
         index < view.bodies.size(); ++index) {
        if (index != 0) {
            view.bodies_text += " · ";
        }
        view.bodies_text += view.bodies[index];
    }
    return view;
}

std::expected<WesternBesiegementViewModel, std::string>
make_western_besiegement_view_model(
    const western::Chart& chart,
    const western::BesiegementOptions& options) {
    const auto malefic =
        western::besiegements(chart, options);
    if (!malefic) {
        return std::unexpected(
            "besiegement view: " + malefic.error());
    }
    const auto benefic =
        western::benefic_besiegements(chart, options);
    if (!benefic) {
        return std::unexpected(
            "besiegement view: " + benefic.error());
    }
    const auto body_text =
        [](Body body) -> std::string {
            const auto found = std::find(
                western::kBodyOrder.begin(),
                western::kBodyOrder.end(), body);
            if (found == western::kBodyOrder.end()) {
                return {};
            }
            return std::string{
                kBodyNames[static_cast<std::size_t>(
                    found - western::kBodyOrder.begin())]};
        };
    const auto format =
        [&](const western::Besiegement& item,
            const char* verb) {
            std::string text{body_text(item.target)};
            text += ' ';
            text += verb;
            text += " 后 ";
            text += body_text(item.behind);
            text += ' ' +
                    fixed(item.behind_gap_deg, 3) +
                    "° 前 ";
            text += body_text(item.ahead);
            text += ' ' +
                    fixed(item.ahead_gap_deg, 3) + "°";
            return text;
        };
    WesternBesiegementViewModel view;
    view.besiegements.reserve(malefic->size());
    for (const auto& item : *malefic) {
        view.besiegements.push_back(
            format(item, "夹宫"));
    }
    view.benefic_besiegements.reserve(benefic->size());
    for (const auto& item : *benefic) {
        view.benefic_besiegements.push_back(
            format(item, "围合"));
    }
    view.summary =
        "凶星夹宫 " +
        std::to_string(view.besiegements.size()) +
        " 条 · 吉星围合 " +
        std::to_string(
            view.benefic_besiegements.size()) +
        " 条";
    for (std::size_t index = 0;
         index < view.besiegements.size(); ++index) {
        if (index != 0) {
            view.besiegements_text += " · ";
        }
        view.besiegements_text += view.besiegements[index];
    }
    for (std::size_t index = 0;
         index < view.benefic_besiegements.size();
         ++index) {
        if (index != 0) {
            view.benefic_besiegements_text += " · ";
        }
        view.benefic_besiegements_text +=
            view.benefic_besiegements[index];
    }
    return view;
}

std::expected<WesternRayBesiegementViewModel, std::string>
make_western_ray_besiegement_view_model(
    const western::Chart& chart,
    const western::RayBesiegementOptions& options) {
    const auto set =
        western::ray_besiegements(chart, options);
    if (!set) {
        return std::unexpected(
            "ray besiegement view: " + set.error());
    }
    const auto body_text =
        [](Body body) -> std::string {
            const auto found = std::find(
                western::kBodyOrder.begin(),
                western::kBodyOrder.end(), body);
            if (found == western::kBodyOrder.end()) {
                return {};
            }
            return std::string{
                kBodyNames[static_cast<std::size_t>(
                    found - western::kBodyOrder.begin())]};
        };
    WesternRayBesiegementViewModel view;
    view.ray_besiegements.reserve(set->size());
    for (const auto& item : *set) {
        std::string text{body_text(item.target)};
        text += " 光线围攻 离 ";
        text += body_text(item.separating_from);
        text += ' ';
        text += western::aspect_name(
            item.separating_aspect);
        text += ' ' +
                fixed(item.separating_orb_deg, 3) +
                "° 入 ";
        text += body_text(item.applying_to);
        text += ' ';
        text += western::aspect_name(
            item.applying_aspect);
        text += ' ' +
                fixed(item.applying_orb_deg, 3) +
                "°";
        view.ray_besiegements.push_back(
            std::move(text));
    }
    view.summary =
        "凶星光线围攻 " +
        std::to_string(
            view.ray_besiegements.size()) +
        " 条";
    for (std::size_t index = 0;
         index < view.ray_besiegements.size();
         ++index) {
        if (index != 0) {
            view.ray_besiegements_text += " · ";
        }
        view.ray_besiegements_text +=
            view.ray_besiegements[index];
    }
    return view;
}

std::expected<WesternAlBiruniBesiegementViewModel, std::string>
make_western_al_biruni_besiegement_view_model(
    const western::Chart& chart,
    const western::AlBiruniBesiegementOptions& options) {
    const auto set =
        western::al_biruni_besiegements(chart, options);
    if (!set) {
        return std::unexpected(
            "al-Biruni besiegement view: " +
            set.error());
    }
    const auto kind_text =
        [](western::AlBiruniBesiegementKind kind)
        -> std::string_view {
        switch (kind) {
            case western::AlBiruniBesiegementKind::
                SameSign:
                return "同星座";
            case western::AlBiruniBesiegementKind::
                NeighbouringSigns:
                return "相邻星座";
        }
        return {};
    };
    const auto pair_text =
        [](western::AlBiruniBesiegementPair pair)
        -> std::string_view {
        switch (pair) {
            case western::AlBiruniBesiegementPair::
                Malefics:
                return "凶星";
            case western::AlBiruniBesiegementPair::
                Benefics:
                return "吉星";
        }
        return {};
    };
    const auto body_text =
        [](Body body) -> std::string {
            const auto found = std::find(
                western::kBodyOrder.begin(),
                western::kBodyOrder.end(), body);
            if (found == western::kBodyOrder.end()) {
                return {};
            }
            return std::string{
                kBodyNames[static_cast<std::size_t>(
                    found - western::kBodyOrder.begin())]};
        };
    WesternAlBiruniBesiegementViewModel view;
    view.entries.reserve(set->size());
    for (const auto& item : *set) {
        std::string text{body_text(item.target)};
        text += ' ';
        text += kind_text(item.kind);
        text += " 后 ";
        text += body_text(item.behind);
        text += ' ' +
                fixed(item.behind_gap_deg, 3) +
                "° 前 ";
        text += body_text(item.ahead);
        text += ' ' +
                fixed(item.ahead_gap_deg, 3) + "°";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "al-Biruni 围困 " +
        std::to_string(view.entries.size()) +
        " 条 · " +
        std::string{pair_text(options.pair)};
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternAlBiruniRayBesiegementViewModel, std::string>
make_western_al_biruni_ray_besiegement_view_model(
    const western::Chart& chart,
    const western::AlBiruniRayBesiegementOptions& options) {
    const auto set =
        western::al_biruni_ray_besiegements(
            chart, options);
    if (!set) {
        return std::unexpected(
            "al-Biruni ray besiegement view: " +
            set.error());
    }
    const auto pair_text =
        [](western::AlBiruniBesiegementPair pair)
        -> std::string_view {
        switch (pair) {
            case western::AlBiruniBesiegementPair::
                Malefics:
                return "凶星";
            case western::AlBiruniBesiegementPair::
                Benefics:
                return "吉星";
        }
        return {};
    };
    const auto body_text =
        [](Body body) -> std::string {
            const auto found = std::find(
                western::kBodyOrder.begin(),
                western::kBodyOrder.end(), body);
            if (found == western::kBodyOrder.end()) {
                return {};
            }
            return std::string{
                kBodyNames[static_cast<std::size_t>(
                    found - western::kBodyOrder.begin())]};
        };
    WesternAlBiruniRayBesiegementViewModel view;
    view.entries.reserve(set->size());
    for (const auto& item : *set) {
        std::string text{body_text(item.target)};
        text += ' ';
        text += western::aspect_name(item.aspect);
        text += " 前 ";
        text += body_text(item.ahead);
        text += ' ' +
                fixed(item.ahead_gap_deg, 3) +
                "° 后 ";
        text += body_text(item.behind);
        text += ' ' +
                fixed(item.behind_gap_deg, 3) + "°";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "al-Biruni 光线围困 " +
        std::to_string(view.entries.size()) +
        " 条 · " +
        std::string{pair_text(options.pair)};
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternEnclosureInterventionViewModel, std::string>
make_western_enclosure_intervention_view_model(
    const western::Chart& chart,
    const western::EnclosureInterventionOptions& options) {
    const auto set =
        western::enclosure_interventions(
            chart, options);
    if (!set) {
        return std::unexpected(
            "enclosure intervention view: " +
            set.error());
    }
    const auto pair_text =
        [](western::AlBiruniBesiegementPair pair)
        -> std::string_view {
        switch (pair) {
            case western::AlBiruniBesiegementPair::
                Malefics:
                return "凶星";
            case western::AlBiruniBesiegementPair::
                Benefics:
                return "吉星";
        }
        return {};
    };
    const auto body_text =
        [](Body body) -> std::string {
            const auto found = std::find(
                western::kBodyOrder.begin(),
                western::kBodyOrder.end(), body);
            if (found == western::kBodyOrder.end()) {
                return {};
            }
            return std::string{
                kBodyNames[static_cast<std::size_t>(
                    found - western::kBodyOrder.begin())]};
        };
    WesternEnclosureInterventionViewModel view;
    view.entries.reserve(set->size());
    for (const auto& item : *set) {
        std::string text{body_text(item.target)};
        text += ' ';
        text += body_text(item.intervenor);
        text += ' ';
        text += western::aspect_name(item.aspect);
        text += " 干预 落点 " +
                fixed(item.point_longitude_deg, 3) +
                "° 偏移 ";
        if (item.offset_from_target_deg > 0.0) {
            text += '+';
        }
        text += fixed(
            item.offset_from_target_deg, 3);
        text += "° 容许 " +
                fixed(item.orb_deg, 3) + "°";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "围困干预 " +
        std::to_string(view.entries.size()) +
        " 条 · " +
        std::string{pair_text(options.pair)};
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternContainmentViewModel, std::string>
make_western_containment_view_model(
    const western::Chart& chart) {
    const auto set = western::containments(chart);
    if (!set) {
        return std::unexpected(
            "containment view: " + set.error());
    }
    const auto body_text =
        [](Body body) -> std::string {
            const auto found = std::find(
                western::kBodyOrder.begin(),
                western::kBodyOrder.end(), body);
            if (found == western::kBodyOrder.end()) {
                return {};
            }
            return std::string{
                kBodyNames[static_cast<std::size_t>(
                    found - western::kBodyOrder.begin())]};
        };
    WesternContainmentViewModel view;
    view.entries.reserve(set->size());
    for (const auto& item : *set) {
        std::string text{body_text(item.target)};
        text += " 被 ";
        text += body_text(item.encloser);
        text += " 遏制 目标 ";
        text += western::zodiac_sign_name(
            item.target_sign);
        text += " 后 ";
        text += western::zodiac_sign_name(
            item.behind_sign);
        text += ' ';
        text += western::aspect_name(
            item.behind_aspect);
        text += " 前 ";
        text += western::zodiac_sign_name(
            item.ahead_sign);
        text += ' ';
        text += western::aspect_name(
            item.ahead_aspect);
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "遏制 " +
        std::to_string(view.entries.size()) + " 条";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternUnmitigatedBesiegementViewModel, std::string>
make_western_unmitigated_besiegement_view_model(
    const western::Chart& chart,
    const western::UnmitigatedBesiegementOptions& options) {
    const auto set =
        western::unmitigated_besiegements(
            chart, options);
    if (!set) {
        return std::unexpected(
            "unmitigated besiegement view: " +
            set.error());
    }
    const auto pair_text =
        [](western::AlBiruniBesiegementPair pair)
        -> std::string_view {
        switch (pair) {
            case western::AlBiruniBesiegementPair::
                Malefics:
                return "凶星";
            case western::AlBiruniBesiegementPair::
                Benefics:
                return "吉星";
        }
        return {};
    };
    const auto body_text =
        [](Body body) -> std::string {
            const auto found = std::find(
                western::kBodyOrder.begin(),
                western::kBodyOrder.end(), body);
            if (found == western::kBodyOrder.end()) {
                return {};
            }
            return std::string{
                kBodyNames[static_cast<std::size_t>(
                    found - western::kBodyOrder.begin())]};
        };
    const bool malefic =
        options.pair ==
        western::AlBiruniBesiegementPair::Malefics;
    const char* verb = malefic ? "夹宫" : "围合";
    WesternUnmitigatedBesiegementViewModel view;
    view.entries.reserve(set->size());
    for (const auto& item : *set) {
        std::string text{body_text(item.target)};
        text += ' ';
        text += verb;
        text += " 后 ";
        text += body_text(item.behind);
        text += ' ' +
                fixed(item.behind_gap_deg, 3) +
                "° 前 ";
        text += body_text(item.ahead);
        text += ' ' +
                fixed(item.ahead_gap_deg, 3) + "°";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "围攻虐待 " +
        std::to_string(view.entries.size()) +
        " 条 · " +
        std::string{pair_text(options.pair)};
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternAntiscionPositionViewModel, std::string>
make_western_antiscion_position_view_model(
    const western::Chart& chart) {
    const auto set =
        western::antiscion_positions(chart);
    if (!set) {
        return std::unexpected(
            "antiscion position view: " +
            set.error());
    }
    WesternAntiscionPositionViewModel view;
    view.entries.reserve(set->positions.size());
    for (const auto& item : set->positions) {
        std::string text{
            western::chart_point_name(item.point)};
        text += " 黄经 " +
                fixed(item.longitude_deg, 3) +
                "° 映点 " +
                fixed(item.antiscion_longitude_deg, 3) +
                "° ";
        text += western::zodiac_sign_name(
            item.antiscion_zodiac.sign);
        text += ' ';
        text += std::to_string(
            item.antiscion_house);
        text += "宫 对映点 " +
                fixed(
                    item.contra_antiscion_longitude_deg,
                    3) +
                "° ";
        text += western::zodiac_sign_name(
            item.contra_antiscion_zodiac.sign);
        text += ' ';
        text += std::to_string(
            item.contra_antiscion_house);
        text += "宫";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "映点位置 " +
        std::to_string(view.entries.size()) + " 点";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternAntiscionContactViewModel, std::string>
make_western_antiscion_contact_view_model(
    const western::Chart& chart,
    const western::AntiscionContactOptions& options) {
    const auto set =
        western::antiscion_contacts(chart, options);
    if (!set) {
        return std::unexpected(
            "antiscion contact view: " +
            set.error());
    }
    WesternAntiscionContactViewModel view;
    view.entries.reserve(set->contacts.size());
    for (const auto& item : set->contacts) {
        std::string text{
            western::chart_point_name(item.first)};
        text += " 与 ";
        text += western::chart_point_name(item.second);
        text += ' ';
        text += western::antiscion_kind_name(item.kind);
        text += " 接触 反射 " +
                fixed(item.reflected_longitude_deg, 3) +
                "° 容许 " +
                fixed(item.orb_deg, 3) + "°";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "映点接触 " +
        std::to_string(view.entries.size()) +
        " 条 · 容许 " +
        fixed(set->allowed_orb_deg, 3) + "°";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternDeclinationPositionViewModel, std::string>
make_western_declination_position_view_model(
    const western::Chart& chart) {
    const auto set =
        western::declination_positions(chart);
    if (!set) {
        return std::unexpected(
            "declination position view: " +
            set.error());
    }
    WesternDeclinationPositionViewModel view;
    view.entries.reserve(set->positions.size());
    for (const auto& item : set->positions) {
        std::string text{
            western::chart_point_name(item.point)};
        text += " 黄经 " +
                fixed(item.longitude_deg, 3) +
                "° 黄纬 " +
                fixed(item.latitude_deg, 3) +
                "° 赤纬 " +
                fixed(item.declination_deg, 3) + "°";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "赤纬位置 " +
        std::to_string(view.entries.size()) + " 点";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternDeclinationAspectViewModel, std::string>
make_western_declination_aspect_view_model(
    const western::Chart& chart,
    const western::DeclinationAspectOptions& options) {
    const auto set =
        western::declination_aspects(chart, options);
    if (!set) {
        return std::unexpected(
            "declination aspect view: " +
            set.error());
    }
    WesternDeclinationAspectViewModel view;
    view.entries.reserve(set->aspects.size());
    for (const auto& item : set->aspects) {
        std::string text{
            western::chart_point_name(item.first)};
        text += " 与 ";
        text += western::chart_point_name(item.second);
        text += ' ';
        text += western::declination_aspect_kind_name(
            item.kind);
        text += " 赤纬 " +
                fixed(item.first_declination_deg, 3) +
                "°/" +
                fixed(item.second_declination_deg, 3) +
                "° 容许 " +
                fixed(item.orb_deg, 3) + "°";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "赤纬相位 " +
        std::to_string(view.entries.size()) +
        " 条 · 容许 " +
        fixed(set->allowed_orb_deg, 3) + "°";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternHouseCuspAntiscionViewModel, std::string>
make_western_house_cusp_antiscion_view_model(
    const western::Chart& chart) {
    const auto set =
        western::house_cusp_antiscia(chart);
    if (!set) {
        return std::unexpected(
            "house cusp antiscion view: " +
            set.error());
    }
    WesternHouseCuspAntiscionViewModel view;
    view.entries.reserve(set->positions.size());
    for (const auto& item : set->positions) {
        std::string text =
            std::to_string(item.house) +
            "宫 黄经 " +
            fixed(item.longitude_deg, 3) +
            "° 映点 " +
            fixed(item.antiscion_longitude_deg, 3) +
            "° ";
        text += western::zodiac_sign_name(
            item.antiscion_zodiac.sign);
        text += ' ';
        text += std::to_string(
            item.antiscion_house);
        text += "宫 对映点 " +
                fixed(
                    item.contra_antiscion_longitude_deg,
                    3) +
                "° ";
        text += western::zodiac_sign_name(
            item.contra_antiscion_zodiac.sign);
        text += ' ';
        text += std::to_string(
            item.contra_antiscion_house);
        text += "宫";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "宫头映点 " +
        std::to_string(view.entries.size()) + " 宫";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternHouseCuspDeclinationViewModel, std::string>
make_western_house_cusp_declination_view_model(
    const western::Chart& chart) {
    const auto set =
        western::house_cusp_declinations(chart);
    if (!set) {
        return std::unexpected(
            "house cusp declination view: " +
            set.error());
    }
    WesternHouseCuspDeclinationViewModel view;
    view.entries.reserve(set->positions.size());
    for (const auto& item : set->positions) {
        std::string text =
            std::to_string(item.house) +
            "宫 黄经 " +
            fixed(item.longitude_deg, 3) +
            "° 赤纬 " +
            fixed(item.declination_deg, 3) + "°";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "宫头赤纬 " +
        std::to_string(view.entries.size()) + " 宫";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternHouseCuspDeclinationAspectViewModel, std::string>
make_western_house_cusp_declination_aspect_view_model(
    const western::Chart& chart,
    const western::HouseCuspDeclinationAspectOptions&
        options) {
    const auto set =
        western::house_cusp_declination_aspects(
            chart, options);
    if (!set) {
        return std::unexpected(
            "house cusp declination aspect view: " +
            set.error());
    }
    WesternHouseCuspDeclinationAspectViewModel view;
    view.entries.reserve(set->aspects.size());
    for (const auto& item : set->aspects) {
        std::string text =
            std::to_string(item.house) + "宫 与 ";
        text += western::chart_point_name(item.point);
        text += ' ';
        text += western::declination_aspect_kind_name(
            item.kind);
        text += " 赤纬 " +
                fixed(item.cusp_declination_deg, 3) +
                "°/" +
                fixed(item.point_declination_deg, 3) +
                "° 容许 " +
                fixed(item.orb_deg, 3) + "°";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "宫头赤纬相位 " +
        std::to_string(view.entries.size()) +
        " 条 · 容许 " +
        fixed(set->allowed_orb_deg, 3) + "°";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternAntiscionAspectViewModel, std::string>
make_western_antiscion_aspect_view_model(
    const western::Chart& chart,
    const western::AntiscionAspectOptions& options) {
    const auto set =
        western::antiscion_aspects(chart, options);
    if (!set) {
        return std::unexpected(
            "antiscion aspect view: " + set.error());
    }
    WesternAntiscionAspectViewModel view;
    view.entries.reserve(set->aspects.size());
    for (const auto& item : set->aspects) {
        std::string text;
        text += western::chart_point_name(item.first);
        text += " 与 ";
        text += western::chart_point_name(item.second);
        text += ' ';
        text += western::antiscion_kind_name(item.kind);
        text += ' ';
        text += western::aspect_name(item.aspect);
        text += " 反射黄经 ";
        text += fixed(item.reflected_longitude_deg, 3);
        text += "° 精确 ";
        text += fixed(item.exact_angle_deg, 3);
        text += "° 角距 ";
        text += fixed(item.separation_deg, 3);
        text += "° 容许 ";
        text += fixed(item.orb_deg, 3);
        text += "°";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "映点相位 " +
        std::to_string(view.entries.size()) + " 条";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternHouseCuspAntiscionAspectViewModel, std::string>
make_western_house_cusp_antiscion_aspect_view_model(
    const western::Chart& chart,
    const western::HouseCuspAntiscionAspectOptions& options) {
    const auto set =
        western::house_cusp_antiscion_aspects(
            chart, options);
    if (!set) {
        return std::unexpected(
            "house cusp antiscion aspect view: " +
            set.error());
    }
    WesternHouseCuspAntiscionAspectViewModel view;
    view.entries.reserve(set->aspects.size());
    for (const auto& item : set->aspects) {
        std::string text =
            std::to_string(item.house) + "宫 与 ";
        text += western::chart_point_name(item.point);
        text += ' ';
        text += western::antiscion_kind_name(item.kind);
        text += ' ';
        text += western::aspect_name(item.aspect);
        text += " 反射黄经 ";
        text += fixed(item.reflected_longitude_deg, 3);
        text += "° 精确 ";
        text += fixed(item.exact_angle_deg, 3);
        text += "° 角距 ";
        text += fixed(item.separation_deg, 3);
        text += "° 容许 ";
        text += fixed(item.orb_deg, 3);
        text += "°";
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "宫头映点相位 " +
        std::to_string(view.entries.size()) + " 条";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternSpecialDegreeViewModel, std::string>
make_western_special_degree_view_model(
    const western::Chart& chart) {
    const auto set =
        western::special_degree_positions(chart);
    if (!set) {
        return std::unexpected(
            "special degree view: " + set.error());
    }
    WesternSpecialDegreeViewModel view;
    view.entries.reserve(set->positions.size());
    for (const auto& item : set->positions) {
        std::string text;
        text += western::chart_point_name(item.point);
        text += " 黄经 ";
        text += fixed(item.info.longitude_deg, 3);
        text += "° ";
        text += western::zodiac_sign_name(
            item.info.zodiac.sign);
        text += ' ';
        text += fixed(
            item.info.zodiac.degree_in_sign, 3);
        text += "°";
        bool marked = false;
        if (item.info.deep) {
            text += " 陷度";
            marked = true;
        }
        if (item.info.lame) {
            text += " 慢病";
            marked = true;
        }
        if (item.info.increasing_fortune) {
            text += " 增福";
            marked = true;
        }
        if (!marked) {
            text += " 无";
        }
        view.entries.push_back(std::move(text));
    }
    view.summary =
        "特殊度数 " +
        std::to_string(view.entries.size()) + " 点";
    for (std::size_t index = 0;
         index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}

std::expected<WesternPlanetaryHoursViewModel, std::string>
make_western_planetary_hours_view_model(
    const EphemerisProvider& provider,
    double target_jd_tdb,
    const GeoLocation& location,
    const western::SolarTimesOptions& options) {
    const auto day = western::solar_day_times(
        provider, target_jd_tdb, location, options);
    if (!day) {
        return std::unexpected(
            "planetary hours view: " + day.error());
    }
    const auto sunrise_ut1 =
        ut1_jd_from_tdb(day->sunrise_jd_tdb);
    if (!sunrise_ut1) {
        return std::unexpected(
            "planetary hours view: " +
            sunrise_ut1.error());
    }
    const auto jdn = static_cast<long long>(
        std::floor(*sunrise_ut1 + 0.5));
    const auto weekday =
        static_cast<western::Weekday>((jdn + 1) % 7);
    const auto set = western::planetary_hours(
        provider, target_jd_tdb, location, weekday,
        options);
    if (!set) {
        return std::unexpected(
            "planetary hours view: " + set.error());
    }
    const auto time_text =
        [](double jd_tdb)
        -> std::expected<std::string, std::string> {
        const auto ut1 = ut1_jd_from_tdb(jd_tdb);
        if (!ut1) {
            return std::unexpected(ut1.error());
        }
        const auto civil = civil_from_ut1_jd(*ut1);
        if (!civil) {
            return std::unexpected(civil.error());
        }
        return format_civil_time(*civil);
    };
    const auto phase = [](bool day_hour) {
        return day_hour ? "昼" : "夜";
    };
    const auto two_digits = [](std::size_t value) {
        std::string text = std::to_string(value);
        if (text.size() < 2) {
            text.insert(text.begin(), '0');
        }
        return text;
    };
    WesternPlanetaryHoursViewModel view;
    const auto sunrise = time_text(set->sunrise_jd_tdb);
    const auto sunset = time_text(set->sunset_jd_tdb);
    const auto next_sunrise =
        time_text(set->next_sunrise_jd_tdb);
    const auto solar_noon =
        time_text(set->solar_noon_jd_tdb);
    if (!sunrise || !sunset || !next_sunrise ||
        !solar_noon) {
        const std::string error =
            !sunrise
                ? sunrise.error()
                : (!sunset
                       ? sunset.error()
                       : (!next_sunrise
                              ? next_sunrise.error()
                              : solar_noon.error()));
        return std::unexpected(
            "planetary hours view: " + error);
    }
    const auto& active =
        set->hours[set->active_index];
    view.summary =
        "地点 纬度 " + fixed(location.latitude_deg, 3) +
        "° 经度 " + fixed(location.longitude_deg, 3) +
        "° · 日出 " + *sunrise + " UT1 · 日落 " +
        *sunset + " UT1 · 下一次日出 " +
        *next_sunrise + " UT1 · 上中天 " +
        *solar_noon + " UT1 · " +
        std::string{
            western::weekday_name(set->weekday)} +
        " 日主 " +
        std::string{western::classical_ruler_name(
            set->day_ruler)} +
        " · 当前 第" +
        two_digits(static_cast<std::size_t>(
                       active.index) +
                   1) +
        "时 " + phase(active.day_hour) + " " +
        std::string{western::classical_ruler_name(
            active.ruler)};
    view.hours.reserve(set->hours.size());
    for (const auto& hour : set->hours) {
        const auto start = time_text(hour.start_jd_tdb);
        const auto end = time_text(hour.end_jd_tdb);
        if (!start || !end) {
            const std::string error =
                !start ? start.error() : end.error();
            return std::unexpected(
                "planetary hours view: " + error);
        }
        std::string text =
            "第" +
            two_digits(static_cast<std::size_t>(
                           hour.index) +
                       1) +
            "时 " + phase(hour.day_hour) + " " +
            std::string{western::classical_ruler_name(
                hour.ruler)} +
            " " + *start + "–" + *end + " UT1";
        view.hours.push_back(std::move(text));
    }
    for (std::size_t index = 0;
         index < view.hours.size(); ++index) {
        if (index != 0) {
            view.hours_text += " · ";
        }
        view.hours_text += view.hours[index];
    }
    return view;
}

std::expected<WesternLunarPhaseViewModel, std::string>
make_western_lunar_phase_view_model(
    const EphemerisProvider& provider,
    double start_jd_tdb,
    double end_jd_tdb) {
    const auto events = western::lunar_phase_times(
        provider, start_jd_tdb, end_jd_tdb);
    if (!events) {
        return std::unexpected(
            "lunar phase view: " + events.error());
    }
    const auto time_text =
        [](double jd_tdb)
        -> std::expected<std::string, std::string> {
        const auto ut1 = ut1_jd_from_tdb(jd_tdb);
        if (!ut1) {
            return std::unexpected(ut1.error());
        }
        const auto civil = civil_from_ut1_jd(*ut1);
        if (!civil) {
            return std::unexpected(civil.error());
        }
        return format_civil_time(*civil);
    };
    const auto start_text = time_text(start_jd_tdb);
    if (!start_text) {
        return std::unexpected(
            "lunar phase view: " + start_text.error());
    }
    const auto end_text = time_text(end_jd_tdb);
    if (!end_text) {
        return std::unexpected(
            "lunar phase view: " + end_text.error());
    }
    WesternLunarPhaseViewModel view;
    view.summary =
        "窗口 " + *start_text + "–" + *end_text +
        " UT1 · " + std::to_string(events->size()) +
        " 条月相时刻";
    view.phases.reserve(events->size());
    for (const auto& event : *events) {
        const auto time = time_text(event.jd_tdb);
        if (!time) {
            return std::unexpected(
                "lunar phase view: " + time.error());
        }
        std::string text{
            western::lunar_phase_name(event.kind)};
        text += " " + *time + " UT1";
        view.phases.push_back(std::move(text));
    }
    for (std::size_t index = 0;
         index < view.phases.size(); ++index) {
        if (index != 0) {
            view.phases_text += " · ";
        }
        view.phases_text += view.phases[index];
    }
    return view;
}

std::expected<WesternMoonIlluminationViewModel, std::string>
make_western_moon_illumination_view_model(
    const EphemerisProvider& provider, double jd_tdb) {
    const auto illumination =
        western::moon_illumination(provider, jd_tdb);
    if (!illumination) {
        return std::unexpected(
            "moon illumination view: " +
            illumination.error());
    }
    WesternMoonIlluminationViewModel view;
    view.elongation_deg = illumination->elongation_deg;
    view.phase_angle_deg = illumination->phase_angle_deg;
    view.illuminated_fraction =
        illumination->illuminated_fraction;
    view.moon_distance_km =
        illumination->moon_distance_km;
    view.sun_distance_km = illumination->sun_distance_km;
    view.waxing = illumination->waxing;
    const std::string phase_label =
        view.waxing ? "盈月" : "亏月或朔望";
    view.summary =
        "照亮 " +
        fixed(view.illuminated_fraction, 3) +
        " · 相位角 " +
        fixed(view.phase_angle_deg, 3) + "° · " +
        phase_label;
    view.rows = {
        WesternRow{"视黄经差",
                   fixed(view.elongation_deg, 3) + "°"},
        WesternRow{"相位角",
                   fixed(view.phase_angle_deg, 3) + "°"},
        WesternRow{"照亮比例",
                   fixed(view.illuminated_fraction, 3)},
        WesternRow{"月地距离",
                   fixed(view.moon_distance_km, 1) +
                       " km"},
        WesternRow{"日地距离",
                   fixed(view.sun_distance_km, 1) +
                       " km"},
        WesternRow{"盈亏", phase_label},
    };
    for (std::size_t index = 0;
         index < view.rows.size(); ++index) {
        if (index != 0) {
            view.rows_text += " · ";
        }
        view.rows_text += view.rows[index].label;
        view.rows_text += " ";
        view.rows_text += view.rows[index].value;
    }
    return view;
}

namespace {

std::expected<WesternLunarEclipseViewModel, std::string>
build_western_lunar_eclipse_view_model(
    const EphemerisProvider& provider, double jd_tdb,
    const GeoLocation* location,
    const western::LunarEclipseOptions& options) {
    const auto state =
        western::lunar_eclipse_state(provider, jd_tdb,
                                     options);
    if (!state) {
        return std::unexpected(
            "lunar eclipse view: " + state.error());
    }
    constexpr double kHalfWindowDays = 180.0;
    const auto domain_events =
        western::find_lunar_eclipses(
            provider, jd_tdb - kHalfWindowDays,
            jd_tdb + kHalfWindowDays, options);
    if (!domain_events) {
        return std::unexpected(
            "lunar eclipse view: " +
            domain_events.error());
    }
    WesternLunarEclipseViewModel view;
    view.kind = state->kind;
    view.separation_deg = state->separation_deg;
    view.umbral_radius_deg = state->umbral_radius_deg;
    view.penumbral_radius_deg =
        state->penumbral_radius_deg;
    view.moon_radius_deg = state->moon_radius_deg;
    view.umbral_magnitude = state->umbral_magnitude;
    view.penumbral_magnitude =
        state->penumbral_magnitude;
    const std::string kind_label{
        western::lunar_eclipse_name(view.kind)};
    view.summary =
        "当前 " + kind_label + " · 前后 180 天 " +
        std::to_string(domain_events->size()) +
        " 次月食";
    view.rows = {
        WesternRow{"类型", kind_label},
        WesternRow{"轴距",
                   fixed(view.separation_deg, 3) + "°"},
        WesternRow{"本影角半径",
                   fixed(view.umbral_radius_deg, 3) +
                       "°"},
        WesternRow{"半影角半径",
                   fixed(view.penumbral_radius_deg, 3) +
                       "°"},
        WesternRow{"月球角半径",
                   fixed(view.moon_radius_deg, 3) + "°"},
        WesternRow{"本影食分",
                   fixed(view.umbral_magnitude, 3)},
        WesternRow{"半影食分",
                   fixed(view.penumbral_magnitude, 3)},
    };
    for (std::size_t index = 0;
         index < view.rows.size(); ++index) {
        if (index != 0) {
            view.rows_text += " · ";
        }
        view.rows_text += view.rows[index].label;
        view.rows_text += " ";
        view.rows_text += view.rows[index].value;
    }
    const auto time_text =
        [](double jd_tdb)
        -> std::expected<std::string, std::string> {
        const auto ut1 = ut1_jd_from_tdb(jd_tdb);
        if (!ut1) {
            return std::unexpected(ut1.error());
        }
        const auto civil = civil_from_ut1_jd(*ut1);
        if (!civil) {
            return std::unexpected(civil.error());
        }
        return format_civil_time(*civil);
    };
    view.events.reserve(domain_events->size());
    view.contact_events.reserve(domain_events->size());
    for (const auto& event : *domain_events) {
        const auto time = time_text(event.maximum_jd_tdb);
        if (!time) {
            return std::unexpected(
                "lunar eclipse view: " + time.error());
        }
        std::string text{
            western::lunar_eclipse_name(event.kind)};
        text += " " + *time + " UT1 · 本影食分 " +
                fixed(event.umbral_magnitude, 3) +
                " · 半影食分 " +
                fixed(event.penumbral_magnitude, 3);
        view.events.push_back(std::move(text));
        const auto contacts =
            western::lunar_eclipse_contacts(
                provider, event.maximum_jd_tdb,
                options);
        if (!contacts) {
            return std::unexpected(
                "lunar eclipse view: " +
                contacts.error());
        }
        std::string contact_text{
            western::lunar_eclipse_name(event.kind)};
        contact_text += " " + *time + " UT1";
        const auto append_contact =
            [&](const char* label,
                const std::optional<double>& jd)
            -> std::expected<void, std::string> {
            if (!jd) {
                return {};
            }
            const auto contact_time = time_text(*jd);
            if (!contact_time) {
                return std::unexpected(
                    contact_time.error());
            }
            contact_text += " · ";
            contact_text += label;
            contact_text += " ";
            contact_text += *contact_time;
            contact_text += " UT1";
            return {};
        };
        if (const auto result = append_contact(
                "P1", contacts->p1_jd_tdb);
            !result) {
            return std::unexpected(
                "lunar eclipse view: " +
                result.error());
        }
        if (const auto result = append_contact(
                "U1", contacts->u1_jd_tdb);
            !result) {
            return std::unexpected(
                "lunar eclipse view: " +
                result.error());
        }
        if (const auto result = append_contact(
                "U2", contacts->u2_jd_tdb);
            !result) {
            return std::unexpected(
                "lunar eclipse view: " +
                result.error());
        }
        if (const auto result = append_contact(
                "U3", contacts->u3_jd_tdb);
            !result) {
            return std::unexpected(
                "lunar eclipse view: " +
                result.error());
        }
        if (const auto result = append_contact(
                "U4", contacts->u4_jd_tdb);
            !result) {
            return std::unexpected(
                "lunar eclipse view: " +
                result.error());
        }
        if (const auto result = append_contact(
                "P4", contacts->p4_jd_tdb);
            !result) {
            return std::unexpected(
                "lunar eclipse view: " +
                result.error());
        }
        view.contact_events.push_back(
            std::move(contact_text));
    }
    for (std::size_t index = 0;
         index < view.events.size(); ++index) {
        if (index != 0) {
            view.events_text += " · ";
        }
        view.events_text += view.events[index];
    }
    for (std::size_t index = 0;
         index < view.contact_events.size(); ++index) {
        if (index != 0) {
            view.contact_events_text += " · ";
        }
        view.contact_events_text +=
            view.contact_events[index];
    }
    if (location != nullptr) {
        view.visibility_events.reserve(
            domain_events->size());
        for (const auto& event : *domain_events) {
            const auto visibility =
                western::lunar_eclipse_visibility(
                    provider, event.maximum_jd_tdb,
                    *location, options);
            if (!visibility) {
                return std::unexpected(
                    "lunar eclipse view: " +
                    visibility.error());
            }
            const auto ut1 = ut1_jd_from_tdb(
                event.maximum_jd_tdb);
            if (!ut1) {
                return std::unexpected(
                    "lunar eclipse view: " + ut1.error());
            }
            const auto civil = civil_from_ut1_jd(*ut1);
            if (!civil) {
                return std::unexpected(
                    "lunar eclipse view: " +
                    civil.error());
            }
            std::string text{
                western::lunar_eclipse_name(event.kind)};
            text += " " + format_civil_time(*civil) +
                    " UT1 · 最大食高度 " +
                    fixed(visibility->maximum_altitude_deg,
                          1) +
                    "° · " +
                    (visibility->visible_during_eclipse
                         ? "本地可见"
                         : "本地不可见");
            view.visibility_events.push_back(
                std::move(text));
        }
        for (std::size_t index = 0;
             index < view.visibility_events.size();
             ++index) {
            if (index != 0) {
                view.visibility_events_text += " · ";
            }
            view.visibility_events_text +=
                view.visibility_events[index];
        }
    }
    return view;
}

std::expected<WesternSolarEclipseViewModel, std::string>
build_western_solar_eclipse_view_model(
    const EphemerisProvider& provider, double jd_tdb,
    const GeoLocation* location) {
    const auto state =
        western::solar_eclipse_state(provider, jd_tdb);
    if (!state) {
        return std::unexpected(
            "solar eclipse view: " + state.error());
    }
    constexpr double kHalfWindowDays = 180.0;
    const auto domain_events =
        western::find_solar_eclipses(
            provider, jd_tdb - kHalfWindowDays,
            jd_tdb + kHalfWindowDays);
    if (!domain_events) {
        return std::unexpected(
            "solar eclipse view: " +
            domain_events.error());
    }
    WesternSolarEclipseViewModel view;
    view.kind = state->kind;
    view.separation_deg = state->separation_deg;
    view.sun_radius_deg = state->sun_radius_deg;
    view.moon_radius_deg = state->moon_radius_deg;
    view.gamma = state->gamma;
    view.axis_distance_km = state->axis_distance_km;
    view.umbral_radius_km = state->umbral_radius_km;
    view.penumbral_radius_km =
        state->penumbral_radius_km;
    const std::string kind_label{
        western::solar_eclipse_name(view.kind)};
    view.summary =
        "当前 " + kind_label + " · 前后 180 天 " +
        std::to_string(domain_events->size()) +
        " 次日食";
    view.rows = {
        WesternRow{"类型", kind_label},
        WesternRow{"日月角距",
                   fixed(view.separation_deg, 3) + "°"},
        WesternRow{"太阳角半径",
                   fixed(view.sun_radius_deg, 3) + "°"},
        WesternRow{"月球角半径",
                   fixed(view.moon_radius_deg, 3) + "°"},
        WesternRow{"gamma", fixed(view.gamma, 3)},
        WesternRow{"影轴距",
                   fixed(view.axis_distance_km, 1) +
                       " km"},
        WesternRow{"本影半径",
                   fixed(view.umbral_radius_km, 1) +
                       " km"},
        WesternRow{"半影半径",
                   fixed(view.penumbral_radius_km, 1) +
                       " km"},
    };
    for (std::size_t index = 0;
         index < view.rows.size(); ++index) {
        if (index != 0) {
            view.rows_text += " · ";
        }
        view.rows_text += view.rows[index].label;
        view.rows_text += " ";
        view.rows_text += view.rows[index].value;
    }
    view.events.reserve(domain_events->size());
    for (const auto& event : *domain_events) {
        const auto ut1 = ut1_jd_from_tdb(
            event.maximum_jd_tdb);
        if (!ut1) {
            return std::unexpected(
                "solar eclipse view: " + ut1.error());
        }
        const auto civil = civil_from_ut1_jd(*ut1);
        if (!civil) {
            return std::unexpected(
                "solar eclipse view: " +
                civil.error());
        }
        const std::string event_time =
            format_civil_time(*civil);
        std::string text{
            western::solar_eclipse_name(event.kind)};
        text += " " + event_time +
                " UT1 · gamma " +
                fixed(event.gamma, 3) + " · 轴距 " +
                fixed(event.axis_distance_km, 1) +
                " km";
        view.events.push_back(std::move(text));
        {
            const auto contacts =
                western::solar_eclipse_contacts(
                    provider, event.maximum_jd_tdb);
            if (!contacts) {
                return std::unexpected(
                    "solar eclipse view: " +
                    contacts.error());
            }
            std::string contact_text{
                western::solar_eclipse_name(event.kind)};
            contact_text += " " + event_time + " UT1";
            const auto append_contact =
                [&](const char* label,
                    const std::optional<double>& jd)
                -> std::expected<void, std::string> {
                if (!jd) {
                    return {};
                }
                const auto contact_ut1 =
                    ut1_jd_from_tdb(*jd);
                if (!contact_ut1) {
                    return std::unexpected(
                        contact_ut1.error());
                }
                const auto contact_civil =
                    civil_from_ut1_jd(*contact_ut1);
                if (!contact_civil) {
                    return std::unexpected(
                        contact_civil.error());
                }
                contact_text += " · ";
                contact_text += label;
                contact_text += " ";
                contact_text +=
                    format_civil_time(*contact_civil);
                contact_text += " UT1";
                return {};
            };
            if (const auto result =
                    append_contact("P1", contacts->p1_jd_tdb);
                !result) {
                return std::unexpected(
                    "solar eclipse view: " +
                    result.error());
            }
            if (const auto result =
                    append_contact("U1", contacts->u1_jd_tdb);
                !result) {
                return std::unexpected(
                    "solar eclipse view: " +
                    result.error());
            }
            if (const auto result =
                    append_contact("U4", contacts->u4_jd_tdb);
                !result) {
                return std::unexpected(
                    "solar eclipse view: " +
                    result.error());
            }
            if (const auto result =
                    append_contact("P4", contacts->p4_jd_tdb);
                !result) {
                return std::unexpected(
                    "solar eclipse view: " +
                    result.error());
            }
            view.contact_events.push_back(
                std::move(contact_text));
        }
        if (location != nullptr) {
            const auto local =
                western::solar_eclipse_local_circumstances(
                    provider, event.maximum_jd_tdb,
                    *location);
            if (!local) {
                return std::unexpected(
                    "solar eclipse view: " +
                    local.error());
            }
            std::string local_text{
                western::solar_eclipse_name(event.kind)};
            local_text += " " + event_time + " UT1";
            if (local->kind ==
                western::SolarEclipseKind::None) {
                local_text += " · 本地 无日食";
            } else {
                const auto local_ut1 =
                    ut1_jd_from_tdb(local->maximum_jd_tdb);
                if (!local_ut1) {
                    return std::unexpected(
                        "solar eclipse view: " +
                        local_ut1.error());
                }
                const auto local_civil =
                    civil_from_ut1_jd(*local_ut1);
                if (!local_civil) {
                    return std::unexpected(
                        "solar eclipse view: " +
                        local_civil.error());
                }
                local_text += " · 本地 ";
                local_text += std::string{
                    western::solar_eclipse_name(
                        local->kind)};
                local_text +=
                    " " + format_civil_time(*local_civil) +
                    " UT1 · 食分 " +
                    fixed(local->magnitude, 3) +
                    " · 遮掩率 " +
                    fixed(local->obscuration * 100.0, 1) +
                    "% · 太阳高度 " +
                    fixed(local->sun_altitude_deg, 1) +
                    "° · " +
                    (local->visible_during_eclipse
                         ? "本地可见"
                         : "本地不可见");
            }
            view.local_events.push_back(
                std::move(local_text));
        }
    }
    for (std::size_t index = 0;
         index < view.events.size(); ++index) {
        if (index != 0) {
            view.events_text += " · ";
        }
        view.events_text += view.events[index];
    }
    for (std::size_t index = 0;
         index < view.contact_events.size(); ++index) {
        if (index != 0) {
            view.contact_events_text += " · ";
        }
        view.contact_events_text +=
            view.contact_events[index];
    }
    for (std::size_t index = 0;
         index < view.local_events.size(); ++index) {
        if (index != 0) {
            view.local_events_text += " · ";
        }
        view.local_events_text +=
            view.local_events[index];
    }
    return view;
}

}  // namespace

std::expected<WesternLunarEclipseViewModel, std::string>
make_western_lunar_eclipse_view_model(
    const EphemerisProvider& provider, double jd_tdb,
    const western::LunarEclipseOptions& options) {
    return build_western_lunar_eclipse_view_model(
        provider, jd_tdb, nullptr, options);
}

std::expected<WesternLunarEclipseViewModel, std::string>
make_western_lunar_eclipse_view_model(
    const EphemerisProvider& provider, double jd_tdb,
    const GeoLocation& location,
    const western::LunarEclipseOptions& options) {
    return build_western_lunar_eclipse_view_model(
        provider, jd_tdb, &location, options);
}

std::expected<WesternSolarEclipseViewModel, std::string>
make_western_solar_eclipse_view_model(
    const EphemerisProvider& provider, double jd_tdb) {
    return build_western_solar_eclipse_view_model(
        provider, jd_tdb, nullptr);
}

std::expected<WesternSolarEclipseViewModel, std::string>
make_western_solar_eclipse_view_model(
    const EphemerisProvider& provider, double jd_tdb,
    const GeoLocation& location) {
    return build_western_solar_eclipse_view_model(
        provider, jd_tdb, &location);
}

std::expected<WesternRiseSetViewModel, std::string>
make_western_rise_set_view_model(
    const EphemerisProvider& provider,
    double start_jd_tdb,
    double end_jd_tdb,
    const GeoLocation& location,
    const western::RiseSetOptions& options) {
    const auto time_text =
        [](double jd_tdb)
        -> std::expected<std::string, std::string> {
        const auto ut1 = ut1_jd_from_tdb(jd_tdb);
        if (!ut1) {
            return std::unexpected(ut1.error());
        }
        const auto civil = civil_from_ut1_jd(*ut1);
        if (!civil) {
            return std::unexpected(civil.error());
        }
        return format_civil_time(*civil);
    };
    const auto kind_text =
        [](western::RiseSetEventKind kind) -> std::string_view {
        switch (kind) {
            case western::RiseSetEventKind::Rise:
                return "升起";
            case western::RiseSetEventKind::Set:
                return "落下";
            case western::RiseSetEventKind::UpperTransit:
                return "上中天";
            case western::RiseSetEventKind::LowerTransit:
                return "下中天";
        }
        return {};
    };
    const auto start_text = time_text(start_jd_tdb);
    if (!start_text) {
        return std::unexpected(
            "rise set view: " + start_text.error());
    }
    const auto end_text = time_text(end_jd_tdb);
    if (!end_text) {
        return std::unexpected(
            "rise set view: " + end_text.error());
    }
    WesternRiseSetViewModel view;
    for (std::size_t index = 0;
         index < western::kBodyOrder.size(); ++index) {
        const auto body = western::kBodyOrder[index];
        const auto set = western::rise_set_events(
            provider, body, start_jd_tdb, end_jd_tdb,
            location, options);
        if (!set) {
            return std::unexpected(
                "rise set view: " +
                std::string{kBodyNames[index]} + ": " +
                set.error());
        }
        for (const auto& event : set->events) {
            const auto time = time_text(event.jd_tdb);
            if (!time) {
                return std::unexpected(
                    "rise set view: " +
                    std::string{kBodyNames[index]} + ": " +
                    time.error());
            }
            std::string text{kBodyNames[index]};
            text += ' ';
            text += kind_text(event.kind);
            text += " " + *time + " UT1";
            view.events.push_back(std::move(text));
        }
    }
    view.summary =
        "地点 纬度 " + fixed(location.latitude_deg, 3) +
        "° 经度 " + fixed(location.longitude_deg, 3) +
        "° · 窗口 " + *start_text + "–" + *end_text +
        " UT1 · " +
        std::to_string(western::kBodyOrder.size()) +
        " 星体 · " + std::to_string(view.events.size()) +
        " 条升落中天事件";
    for (std::size_t index = 0;
         index < view.events.size(); ++index) {
        if (index != 0) {
            view.events_text += " · ";
        }
        view.events_text += view.events[index];
    }
    return view;
}


std::expected<WesternMeridianFixedStarDirectionsViewModel, std::string>
make_western_meridian_fixed_star_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options,
    const western::FixedStarPositionOptions& star_options) {
    const auto set = western::primary_directions_to_fixed_stars_meridian(
        provider, chart, options, star_options);
    if (!set) {
        return std::unexpected(
            "Meridian fixed star direction view: " + set.error());
    }
    WesternMeridianFixedStarDirectionsViewModel view;
    view.entries.reserve(set->directions.size());
    for (const auto& direction : set->directions) {
        std::string text{body_display_name(direction.body)};
        text += "→";
        text += western::fixed_star_name(direction.star);
        text += " 直接 " + fixed(direction.direct_arc_deg, 3) + "° " +
                fixed(direction.direct_years, 3) + " 年";
        text += " 逆向 " + fixed(direction.converse_arc_deg, 3) + "° " +
                fixed(std::abs(direction.converse_years), 3) + " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary = "十曜 · 60 固定恒星 · " +
                   std::to_string(view.entries.size()) +
                   " 条 Meridian 主限弧";
    for (std::size_t index = 0; index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}


std::expected<WesternTopocentricFixedStarDirectionsViewModel, std::string>
make_western_topocentric_fixed_star_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options,
    const western::FixedStarPositionOptions& star_options) {
    const auto set = western::primary_directions_to_fixed_stars_topocentric(
        provider, chart, options, star_options);
    if (!set) {
        return std::unexpected(
            "Topocentric fixed star direction view: " + set.error());
    }
    WesternTopocentricFixedStarDirectionsViewModel view;
    view.entries.reserve(set->directions.size());
    for (const auto& direction : set->directions) {
        std::string text{body_display_name(direction.body)};
        text += "→";
        text += western::fixed_star_name(direction.star);
        text += " 直接 " + fixed(direction.direct_arc_deg, 3) + "° " +
                fixed(direction.direct_years, 3) + " 年";
        text += " 逆向 " + fixed(direction.converse_arc_deg, 3) + "° " +
                fixed(std::abs(direction.converse_years), 3) + " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary = "十曜 · 60 固定恒星 · " +
                   std::to_string(view.entries.size()) +
                   " 条 Topocentric 主限弧";
    for (std::size_t index = 0; index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}


std::expected<WesternKochFixedStarDirectionsViewModel, std::string>
make_western_koch_fixed_star_directions_view_model(
    const EphemerisProvider& provider,
    const western::Chart& chart,
    const western::PrimaryDirectionOptions& options,
    const western::FixedStarPositionOptions& star_options) {
    const auto set = western::primary_directions_to_fixed_stars_koch(
        provider, chart, options, star_options);
    if (!set) {
        return std::unexpected(
            "Koch fixed star direction view: " + set.error());
    }
    WesternKochFixedStarDirectionsViewModel view;
    view.entries.reserve(set->directions.size());
    for (const auto& direction : set->directions) {
        std::string text{body_display_name(direction.body)};
        text += "→";
        text += western::fixed_star_name(direction.star);
        text += " 直接 " + fixed(direction.direct_arc_deg, 3) + "° " +
                fixed(direction.direct_years, 3) + " 年";
        text += " 逆向 " + fixed(direction.converse_arc_deg, 3) + "° " +
                fixed(std::abs(direction.converse_years), 3) + " 年";
        view.entries.push_back(std::move(text));
    }
    view.summary = "十曜 · 60 固定恒星 · " +
                   std::to_string(view.entries.size()) +
                   " 条 Koch 主限弧";
    for (std::size_t index = 0; index < view.entries.size(); ++index) {
        if (index != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[index];
    }
    return view;
}


std::expected<WesternAcgCrossingsViewModel, std::string>
make_western_acg_crossings_view_model(
    const western::Chart& chart,
    const western::AstrocartographyCrossingOptions& options) {
    const auto set = western::astrocartography_crossings(chart, options);
    if (!set) {
        return std::unexpected("ACG crossings view: " + set.error());
    }
    WesternAcgCrossingsViewModel view;
    view.pair_count_checked = set->pair_count_checked;
    view.entries.reserve(set->crossings.size());
    for (const auto& c : set->crossings) {
        std::string text{body_display_name(c.first_body)};
        text += western::astrocartography_line_kind_name(c.first_kind);
        text += "×";
        text += body_display_name(c.second_body);
        text += western::astrocartography_line_kind_name(c.second_kind);
        text += " 纬度 " + fixed(c.latitude_deg, 3) + "° 经度 " +
                fixed(c.longitude_deg, 3) + "°";
        view.entries.push_back(std::move(text));
    }
    view.summary = "ACG 线交点 · " +
                   std::to_string(view.entries.size()) + " 处（已查 " +
                   std::to_string(view.pair_count_checked) + " 对线）";
    for (std::size_t i = 0; i < view.entries.size(); ++i) {
        if (i != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[i];
    }
    return view;
}

}  // namespace qizheng::app
