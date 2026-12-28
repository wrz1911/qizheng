#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <xkbcommon/xkbcommon-keysyms.h>

#include "libliui/core/input.hpp"
#include "libliui/ui/menu.hpp"
#include "libliui/ui/theme.hpp"
#include "libliui/xun.hpp"
#include "qizheng/ayanamsa.hpp"
#include "qizheng/ganzhi.hpp"
#include "qizheng/wuxing.hpp"
#include "qizheng/dignity.hpp"
#include "qizheng/four_pillars.hpp"
#include "qizheng/mansion_star.hpp"
#include "qizheng/star_pattern.hpp"
#include "qizheng/time.hpp"
#include "qizheng/western.hpp"
#include "qizheng/western_stars.hpp"
#include "chart_input.hpp"
#include "interaction.hpp"
#include "page.hpp"
#include "scene.hpp"
#include "shell.hpp"
#include "time_input.hpp"
#include "transit_search.hpp"
#include "view_model.hpp"
#include "western_page.hpp"
#include "western_view_model.hpp"
#include "wheel.hpp"

namespace {

constexpr double kJd = 2461000.5;
constexpr qizheng::app::RuleInput kRuleInput{
    qizheng::HeavenlyStem::Jia,
    qizheng::EarthlyBranch::Zi,
    qizheng::EarthlyBranch::Yin,
};

constexpr std::array<double, 10> kPlanetLongitudes = {
    238.92189723742902,  // Sun
    246.70085386380748,  // Moon
    237.48469101801797,  // Mercury
    227.6290791220565,   // Venus
    251.92231464532395,  // Mars
    115.00767020241071,  // Jupiter
    355.2033618354534,   // Saturn
    4.0,                 // Uranus
    113.0,               // Neptune
    300.0,               // Pluto
};

constexpr std::array<double, 10> kPlanetSpeeds = {
    0.95, 13.2, -0.6, 1.1, 0.3, 0.1, -0.08, -0.03, -0.02, -0.01,
};

class StubProvider final : public qizheng::EphemerisProvider {
public:
    explicit StubProvider(double moon_shift = 0.0)
        : moon_shift_(moon_shift) {}

    double sun_distance_km = 1.0;
    double moon_distance_km = 1.0;
    double moon_latitude_deg = 0.0;

    std::expected<qizheng::StateVector, std::string>
    barycentric_state(qizheng::Body body,
                      double jd_tdb) const override {
        constexpr double kTwoPi = 6.283185307179586;
        constexpr double kAuKm = 149597870.7;
        constexpr double kOrbitDays = 365.25636;
        if (body == qizheng::Body::Sun) {
            return qizheng::StateVector{qizheng::Vec3{},
                                        qizheng::Vec3{}};
        }
        if (body != qizheng::Body::Earth) {
            return std::unexpected(
                "stub barycentric body is not used");
        }
        const double angle =
            kTwoPi * (jd_tdb - kJd) / kOrbitDays;
        const double omega = kTwoPi / kOrbitDays;
        return qizheng::StateVector{
            qizheng::Vec3{kAuKm * std::cos(angle),
                          kAuKm * std::sin(angle), 0.0},
            qizheng::Vec3{-kAuKm * omega * std::sin(angle),
                          kAuKm * omega * std::cos(angle), 0.0}};
    }

    std::expected<qizheng::EclipticPosition, std::string>
    apparent_geocentric_ecliptic(qizheng::Body body,
                                 double jd_tdb) const override {
        const auto found =
            std::find(qizheng::western::kBodyOrder.begin(),
                      qizheng::western::kBodyOrder.end(), body);
        if (found == qizheng::western::kBodyOrder.end()) {
            return std::unexpected("unexpected stub body");
        }
        const std::size_t index = static_cast<std::size_t>(
            found - qizheng::western::kBodyOrder.begin());
        double longitude =
            kPlanetLongitudes[index] +
            kPlanetSpeeds[index] * (jd_tdb - kJd);
        if (body == qizheng::Body::Moon) {
            longitude += moon_shift_;
        }
        const double latitude =
            body == qizheng::Body::Moon ? moon_latitude_deg
                                        : 0.0;
        double distance = 1.0;
        if (body == qizheng::Body::Sun) {
            distance = sun_distance_km;
        } else if (body == qizheng::Body::Moon) {
            distance = moon_distance_km;
        }
        return qizheng::EclipticPosition{
            longitude, latitude, distance};
    }

    std::expected<qizheng::LunarPoints, std::string>
    lunar_points(double) const override {
        return qizheng::LunarPoints{345.2702251557569,
                                    344.34121337076607,
                                    236.662567000886, 0.0};
    }

private:
    double moon_shift_ = 0.0;
};

bool contains(std::string_view text, std::string_view needle) {
    return text.find(needle) != std::string_view::npos;
}

bool near(double actual, double expected, double tolerance) {
    return std::abs(actual - expected) <= tolerance;
}

libliui::core::KeyEvent key_event(std::uint32_t keysym,
                                  bool pressed = true,
                                  bool repeat = false) {
    libliui::core::KeyEvent event;
    event.keysym = keysym;
    event.pressed = pressed;
    event.repeat = repeat;
    return event;
}

}  // namespace

int main() {
    int failures = 0;
    StubProvider provider;
    const qizheng::ChartRequest request{
        kJd, kJd, qizheng::EarthlyBranch::Xu};
    const auto view =
        qizheng::app::make_chart_view_model(provider, request,
                                            kRuleInput);
    if (!view) {
        std::fprintf(stderr, "view model: %s\n", view.error().c_str());
        return 1;
    }
    if (!view->current_date_text.empty() ||
        !view->current_lunar_text.empty() ||
        !view->current_year_pillar.empty() ||
        !view->current_lunar_month_day_text.empty() ||
        view->current_age.has_value() ||
        !qizheng::app::current_limits_line(*view).empty() ||
        !qizheng::app::current_date_line(*view).empty()) {
        std::puts("view model current date without now_local mismatch");
        ++failures;
    }
    if (qizheng::app::limit_highlight_age(*view)) {
        std::puts("limit highlight without now_local mismatch");
        ++failures;
    }
    {
        const auto starts =
            qizheng::modern_mansion_start_longitudes_deg(
                request.jd_tdb);
        if (!view->modern_mansions_available ||
            !starts) {
            std::puts(
                "view model modern mansion availability "
                "mismatch");
            ++failures;
        } else {
            for (std::size_t index = 0;
                 index <
                     view->modern_mansion_start_longitudes_deg
                         .size();
                 ++index) {
                if (!near(
                        view->modern_mansion_start_longitudes_deg
                            [index],
                        (*starts)[index], 1e-12)) {
                    std::puts(
                        "view model modern mansion start "
                        "mismatch");
                    ++failures;
                    break;
                }
            }
        }
        for (std::size_t index = 0;
             index < view->chart.bodies.size(); ++index) {
            const auto& body = view->chart.bodies[index];
            if (!body.ecliptic_longitude_deg) {
                if (!view->modern_mansion_degrees[index]
                         .empty()) {
                    std::puts(
                        "view model modern mansion should be "
                        "empty without longitude");
                    ++failures;
                }
                continue;
            }
            const auto located =
                qizheng::locate_modern_mansion(
                    *body.ecliptic_longitude_deg,
                    request.jd_tdb);
            if (!located) {
                std::puts(
                    "view model modern mansion locate "
                    "failed");
                ++failures;
                continue;
            }
            char buffer[32];
            std::snprintf(buffer, sizeof(buffer), "%.2f",
                          located->degree);
            const std::string expected =
                std::string{
                    qizheng::mansion_name(
                        located->mansion)} +
                " " + buffer;
            if (view->modern_mansion_degrees[index] !=
                expected) {
                std::puts(
                    "view model modern mansion label "
                    "mismatch");
                ++failures;
            }
        }
    }
    {
        constexpr std::array<std::string_view, qizheng::kEarthlyBranchCount>
            kExpectedZodiacLabels = {
                "水瓶", "摩羯", "射手", "天蝎", "天秤", "处女",
                "狮子", "巨蟹", "双子", "金牛", "白羊", "双鱼",
            };
        for (std::size_t index = 0;
             index < kExpectedZodiacLabels.size(); ++index) {
            const auto branch =
                static_cast<qizheng::EarthlyBranch>(index);
            if (qizheng::app::zodiac_label_for_branch(branch) !=
                kExpectedZodiacLabels[index]) {
                std::puts("zodiac branch label mismatch");
                ++failures;
            }
        }
        if (!qizheng::app::zodiac_label_for_branch(
                 static_cast<qizheng::EarthlyBranch>(12))
                 .empty()) {
            std::puts("invalid zodiac branch label mismatch");
            ++failures;
        }
    }
    {
        const libliui::core::Rect area{0.0f, 40.0f, 1620.0f, 840.0f};
        const qizheng::app::PageViewport viewport =
            qizheng::app::fit_page_viewport(area.width, area.height);
        const double longitude =
            view->rows[0].wheel_longitude_deg;
        double theta = std::fmod(270.0 - longitude, 360.0);
        if (theta < 0.0) {
            theta += 360.0;
        }
        const double theta_rad = theta * 3.14159265358979323846 / 180.0;
        const float dot_radius =
            qizheng::app::kPageWheelRadius * viewport.scale * 0.62f;
        const float page_dot_radius =
            qizheng::app::kPageWheelRadius * 0.62f;
        const float page_label_radius =
            qizheng::app::kPageWheelRadius * 0.595f;
        const float tip_x =
            viewport.x +
            qizheng::app::kPageWheelCx * viewport.scale +
            dot_radius * static_cast<float>(std::sin(theta_rad));
        const float tip_y =
            area.y + viewport.y +
            qizheng::app::kPageWheelCy * viewport.scale -
            dot_radius * static_cast<float>(std::cos(theta_rad));
        if (!qizheng::app::wheel_body_tip_at(
                *view, 0.0f, 0.0f,
                qizheng::app::kPageWheelRadius, 1.0f,
                page_dot_radius *
                    static_cast<float>(std::sin(theta_rad)),
                -page_dot_radius *
                    static_cast<float>(std::cos(theta_rad))) ||
            qizheng::app::wheel_body_tip_at(
                *view, 0.0f, 0.0f,
                qizheng::app::kPageWheelRadius, 1.0f, 0.0f, 0.0f) ||
            qizheng::app::wheel_body_tip_at(
                *view, 0.0f, 0.0f,
                qizheng::app::kPageWheelRadius, 1.0f,
                page_label_radius *
                    static_cast<float>(std::sin(theta_rad)),
                -page_label_radius *
                    static_cast<float>(std::cos(theta_rad)))) {
            std::puts("wheel body tip hit/miss mismatch");
            ++failures;
        }
        qizheng::app::ShellState tip_state;
        tip_state.page_area = area;
        qizheng::app::ShellViews tip_views;
        tip_views.qizheng = &*view;
        libliui::core::PointerEvent tip_press;
        tip_press.type = libliui::core::PointerEventType::press;
        tip_press.button = libliui::core::PointerButton::left;
        tip_press.x = tip_x;
        tip_press.y = tip_y;
        if (!qizheng::app::handle_shell_pointer(
                tip_state, tip_views, tip_press) ||
            !contains(tip_state.wheel_tip, "日") ||
            !contains(tip_state.wheel_tip, "奴仆·卯") ||
            !contains(tip_state.wheel_tip, "氐土") ||
            !contains(tip_state.wheel_tip, "黄经 238.92°")) {
            std::puts("shell body tip did not open");
            ++failures;
        }
        tip_press.x = 10.0f;
        tip_press.y = 50.0f;
        if (!qizheng::app::handle_shell_pointer(
                tip_state, tip_views, tip_press) ||
            !tip_state.wheel_tip.empty()) {
            std::puts("shell body tip did not clear");
            ++failures;
        }
    }
    {
        const libliui::core::Rect area{0.0f, 40.0f, 1620.0f, 840.0f};
        const qizheng::app::PageViewport viewport =
            qizheng::app::fit_page_viewport(area.width, area.height);
        const auto label_window =
            [&](const qizheng::app::ChartViewModel& chart,
                std::size_t index) {
                const bool has_flow = chart.flow_age.has_value();
                const float label_radius =
                    qizheng::app::kPageWheelRadius *
                    (has_flow ? 0.820f : 0.825f);
                const double theta =
                    360.0 *
                    static_cast<double>(index) /
                    static_cast<double>(
                        chart.star_pattern_names.size());
                const double theta_rad =
                    theta * 3.14159265358979323846 / 180.0;
                return std::pair{
                    viewport.x +
                        qizheng::app::kPageWheelCx *
                            viewport.scale +
                        label_radius * viewport.scale *
                            static_cast<float>(
                                std::sin(theta_rad)),
                    area.y + viewport.y +
                        qizheng::app::kPageWheelCy *
                            viewport.scale -
                        label_radius * viewport.scale *
                            static_cast<float>(
                                std::cos(theta_rad))};
            };
        if (view->star_pattern_names.empty() ||
            view->star_pattern_rules.size() !=
                view->star_pattern_names.size()) {
            std::puts("star pattern tip view data missing");
            ++failures;
        } else {
            const auto [label_x, label_y] =
                label_window(*view, 0);
            const auto label_tip =
                qizheng::app::qizheng_star_pattern_tip_at(
                    *view, area, label_x, label_y);
            if (!label_tip ||
                !contains(*label_tip, "星格") ||
                !contains(*label_tip,
                          view->star_pattern_names[0]) ||
                !contains(
                    *label_tip,
                    qizheng::star_pattern_nature_name(
                        view->star_pattern_natures[0])) ||
                !contains(*label_tip,
                          view->star_pattern_rules[0]) ||
                qizheng::app::qizheng_star_pattern_tip_at(
                    *view, area,
                    viewport.x +
                        qizheng::app::kPageWheelCx *
                            viewport.scale,
                    area.y + viewport.y +
                        qizheng::app::kPageWheelCy *
                            viewport.scale)) {
                std::puts("star pattern tip hit/miss mismatch");
                ++failures;
            }
            qizheng::app::ShellState tip_state;
            tip_state.page_area = area;
            qizheng::app::ShellViews tip_views;
            tip_views.qizheng = &*view;
            libliui::core::PointerEvent tip_press;
            tip_press.type =
                libliui::core::PointerEventType::press;
            tip_press.button =
                libliui::core::PointerButton::left;
            tip_press.x = label_x;
            tip_press.y = label_y;
            if (!qizheng::app::handle_shell_pointer(
                    tip_state, tip_views, tip_press) ||
                !contains(tip_state.wheel_tip, "星格") ||
                !contains(tip_state.wheel_tip,
                          view->star_pattern_names[0])) {
                std::puts(
                    "shell star pattern tip did not open");
                ++failures;
            }
            tip_press.x = 10.0f;
            tip_press.y = 50.0f;
            if (!qizheng::app::handle_shell_pointer(
                    tip_state, tip_views, tip_press) ||
                !tip_state.wheel_tip.empty()) {
                std::puts(
                    "shell star pattern tip did not clear");
                ++failures;
            }
        }
        const auto flow_tip_view =
            qizheng::app::make_chart_view_model(
                provider, request, kRuleInput, true, 15);
        if (!flow_tip_view ||
            flow_tip_view->star_pattern_names.empty()) {
            std::puts("star pattern flow tip view failed");
            ++failures;
        } else {
            const auto [flow_x, flow_y] =
                label_window(*flow_tip_view, 0);
            const auto flow_tip =
                qizheng::app::qizheng_star_pattern_tip_at(
                    *flow_tip_view, area, flow_x, flow_y);
            if (!flow_tip || !contains(*flow_tip, "星格") ||
                !contains(*flow_tip,
                          flow_tip_view->star_pattern_names[0])) {
                std::puts("star pattern flow tip mismatch");
                ++failures;
            }
        }
    }
    {
        const libliui::core::Rect area{0.0f, 40.0f, 1620.0f, 840.0f};
        const qizheng::app::PageViewport viewport =
            qizheng::app::fit_page_viewport(area.width, area.height);
        const auto label_window =
            [&](const qizheng::app::ChartViewModel& chart) {
                const bool has_flow = chart.flow_age.has_value();
                const float label_radius =
                    qizheng::app::kPageWheelRadius *
                    (has_flow ? 0.915f : 0.905f);
                const double start =
                    chart.palace_start_longitudes_deg[0];
                const double end =
                    chart.palace_start_longitudes_deg[11];
                double width = std::fmod(end - start, 360.0);
                if (width < 0.0) {
                    width += 360.0;
                }
                double theta =
                    std::fmod(270.0 - (start + width * 0.5),
                              360.0);
                if (theta < 0.0) {
                    theta += 360.0;
                }
                const double rad =
                    theta * 3.14159265358979323846 / 180.0;
                return std::pair{
                    viewport.x +
                        qizheng::app::kPageWheelCx *
                            viewport.scale +
                        label_radius * viewport.scale *
                            static_cast<float>(std::sin(rad)),
                    area.y + viewport.y +
                        qizheng::app::kPageWheelCy *
                            viewport.scale -
                        label_radius * viewport.scale *
                            static_cast<float>(std::cos(rad))};
            };
        const auto house = qizheng::house_of(
            qizheng::EarthlyBranch::Zi,
            view->chart.life.palace);
        if (!house) {
            std::puts("limit tip house lookup failed");
            ++failures;
        } else {
            const auto ranges = qizheng::limit_ranges(view->chart.limit);
            std::string expected_years;
            if (view->birth_year && ranges) {
                for (const auto& range : *ranges) {
                    if (range.house != *house) {
                        continue;
                    }
                    const int first_age = std::max(
                        1, static_cast<int>(
                               std::floor(range.start_age + 1e-9)));
                    const int last_age = std::max(
                        first_age,
                        static_cast<int>(
                            std::ceil(range.end_age - 1e-9)) -
                            1);
                    expected_years = std::to_string(
                        *view->birth_year + first_age - 1);
                    if (last_age > first_age) {
                        expected_years +=
                            "–" +
                            std::to_string(*view->birth_year +
                                           last_age - 1);
                    }
                    expected_years += " 年";
                    break;
                }
            }
            const auto [label_x, label_y] = label_window(*view);
            const auto label_tip =
                qizheng::app::qizheng_limit_tip_at(
                    *view, area, label_x, label_y);
            if (!label_tip || !contains(*label_tip, "大限") ||
                !contains(*label_tip,
                          qizheng::house_name(*house)) ||
                !contains(
                    *label_tip,
                    view->limit_start_ages[
                        static_cast<std::size_t>(*house)]) ||
                !view->birth_year || *view->birth_year != 2025 ||
                expected_years.empty() ||
                !contains(*label_tip, expected_years) ||
                qizheng::app::qizheng_limit_tip_at(
                    *view, area, 10.0f, 50.0f)) {
                std::puts("limit ring tip hit/miss mismatch");
                ++failures;
            }
            qizheng::app::ShellState tip_state;
            tip_state.page_area = area;
            qizheng::app::ShellViews tip_views;
            tip_views.qizheng = &*view;
            libliui::core::PointerEvent tip_press;
            tip_press.type =
                libliui::core::PointerEventType::press;
            tip_press.button =
                libliui::core::PointerButton::left;
            tip_press.x = label_x;
            tip_press.y = label_y;
            if (!qizheng::app::handle_shell_pointer(
                    tip_state, tip_views, tip_press) ||
                !contains(tip_state.wheel_tip, "大限") ||
                !contains(tip_state.wheel_tip,
                          qizheng::house_name(*house))) {
                std::puts("shell limit ring tip did not open");
                ++failures;
            }
            tip_press.x = 10.0f;
            tip_press.y = 50.0f;
            if (!qizheng::app::handle_shell_pointer(
                    tip_state, tip_views, tip_press) ||
                !tip_state.wheel_tip.empty()) {
                std::puts("shell limit ring tip did not clear");
                ++failures;
            }
        }
        const auto flow_view =
            qizheng::app::make_chart_view_model(
                provider, request, kRuleInput, true, 15);
        if (!flow_view) {
            std::puts("limit flow tip view failed");
            ++failures;
        } else {
            const auto [flow_x, flow_y] =
                label_window(*flow_view);
            const auto flow_tip =
                qizheng::app::qizheng_limit_tip_at(
                    *flow_view, area, flow_x, flow_y);
            if (!flow_tip || !contains(*flow_tip, "大限")) {
                std::puts("limit flow tip mismatch");
                ++failures;
            }
        }
    }
    {
        const libliui::core::Rect area{0.0f, 40.0f, 1620.0f, 840.0f};
        const qizheng::app::PageViewport viewport =
            qizheng::app::fit_page_viewport(area.width, area.height);
        const double band_radius =
            qizheng::app::kPageWheelRadius * viewport.scale * 0.40;
        const double cx =
            viewport.x +
            qizheng::app::kPageWheelCx * viewport.scale;
        const double cy =
            area.y + viewport.y +
            qizheng::app::kPageWheelCy * viewport.scale;
        const auto band_point =
            [&](std::size_t index) {
                const double start =
                    view->mansion_start_longitudes_deg[index];
                const double end =
                    view->mansion_start_longitudes_deg[
                        (index + 1) % qizheng::kMansionCount];
                double width = std::fmod(end - start, 360.0);
                if (width < 0.0) {
                    width += 360.0;
                }
                double theta =
                    std::fmod(270.0 - (start + width * 0.5), 360.0);
                if (theta < 0.0) {
                    theta += 360.0;
                }
                const double rad =
                    theta * 3.14159265358979323846 / 180.0;
                return std::pair{
                    static_cast<float>(
                        cx + band_radius * std::sin(rad)),
                    static_cast<float>(
                        cy - band_radius * std::cos(rad))};
            };
        bool all_mansions = true;
        for (std::size_t index = 0;
             index < qizheng::kMansionCount; ++index) {
            const auto [x, y] = band_point(index);
            const auto tip =
                qizheng::app::qizheng_mansion_tip_at(
                    *view, area, x, y);
            if (!tip || !contains(*tip, "二十八宿") ||
                !contains(
                    *tip,
                    qizheng::mansion_name(
                        static_cast<qizheng::Mansion>(index))) ||
                !contains(*tip, "度主") ||
                !contains(*tip, "宿界")) {
                all_mansions = false;
            }
        }
        const auto [first_x, first_y] = band_point(0);
        if (!all_mansions ||
            qizheng::app::qizheng_mansion_tip_at(
                *view, area, 10.0f, 50.0f) ||
            qizheng::app::qizheng_mansion_tip_at(
                *view, area,
                static_cast<float>(cx),
                static_cast<float>(
                    cy - qizheng::app::kPageWheelRadius *
                             viewport.scale * 0.20))) {
            std::puts("mansion band tip hit/miss mismatch");
            ++failures;
        }
        qizheng::app::ShellState tip_state;
        tip_state.page_area = area;
        qizheng::app::ShellViews tip_views;
        tip_views.qizheng = &*view;
        libliui::core::PointerEvent tip_press;
        tip_press.type =
            libliui::core::PointerEventType::press;
        tip_press.button = libliui::core::PointerButton::left;
        tip_press.x = first_x;
        tip_press.y = first_y;
        if (!qizheng::app::handle_shell_pointer(
                tip_state, tip_views, tip_press) ||
            !contains(tip_state.wheel_tip, "二十八宿") ||
            !contains(tip_state.wheel_tip,
                      qizheng::mansion_name(
                          qizheng::Mansion::Jiao))) {
            std::puts("shell mansion band tip did not open");
            ++failures;
        }
        tip_press.x = 10.0f;
        tip_press.y = 50.0f;
        if (!qizheng::app::handle_shell_pointer(
                tip_state, tip_views, tip_press) ||
            !tip_state.wheel_tip.empty()) {
            std::puts("shell mansion band tip did not clear");
            ++failures;
        }
    }
    {
        const libliui::core::Rect area{0.0f, 40.0f, 1620.0f, 840.0f};
        const qizheng::app::PageViewport viewport =
            qizheng::app::fit_page_viewport(area.width, area.height);
        const double cx =
            viewport.x +
            qizheng::app::kPageWheelCx * viewport.scale;
        const double cy =
            area.y + viewport.y +
            qizheng::app::kPageWheelCy * viewport.scale;
        const auto ring_point = [&](std::size_t index,
                                    double radius_factor) {
            const double start =
                view->palace_start_longitudes_deg[index];
            const double end =
                view->palace_start_longitudes_deg[
                    (index + qizheng::kEarthlyBranchCount - 1) %
                    qizheng::kEarthlyBranchCount];
            double width = std::fmod(end - start, 360.0);
            if (width < 0.0) {
                width += 360.0;
            }
            double theta =
                std::fmod(270.0 - (start + width * 0.5), 360.0);
            if (theta < 0.0) {
                theta += 360.0;
            }
            const double rad =
                theta * 3.14159265358979323846 / 180.0;
            const double r =
                qizheng::app::kPageWheelRadius * viewport.scale *
                radius_factor;
            return std::pair{
                static_cast<float>(cx + r * std::sin(rad)),
                static_cast<float>(cy - r * std::cos(rad))};
        };
        bool all_layers = true;
        for (std::size_t index = 0;
             index < qizheng::kEarthlyBranchCount; ++index) {
            const auto branch =
                static_cast<qizheng::EarthlyBranch>(index);
            const auto house = qizheng::house_of(
                branch, view->chart.life.palace);
            const auto [bx, by] = ring_point(index, 0.215);
            const auto [zx, zy] = ring_point(index, 0.260);
            const auto [hx, hy] = ring_point(index, 0.305);
            const auto branch_tip =
                qizheng::app::qizheng_house_ring_tip_at(
                    *view, area, bx, by);
            const auto zodiac_tip =
                qizheng::app::qizheng_house_ring_tip_at(
                    *view, area, zx, zy);
            const auto house_tip =
                qizheng::app::qizheng_house_ring_tip_at(
                    *view, area, hx, hy);
            if (!branch_tip || !zodiac_tip || !house_tip ||
                !contains(*branch_tip, "宫支") ||
                !contains(*branch_tip,
                          qizheng::branch_name(branch)) ||
                !contains(*branch_tip, "宫主") ||
                !contains(*branch_tip, "卦") ||
                !contains(*zodiac_tip, "星座") ||
                !contains(
                    *zodiac_tip,
                    qizheng::app::zodiac_label_for_branch(branch)) ||
                !contains(*zodiac_tip, "宫支") ||
                !contains(*zodiac_tip,
                          qizheng::branch_name(branch)) ||
                !contains(*house_tip, "宫位") ||
                !contains(*house_tip, "宫支") ||
                !contains(*house_tip, "宫主") || !house ||
                !contains(*house_tip,
                          qizheng::house_name(*house))) {
                all_layers = false;
            }
        }
        const auto [bx, by] = ring_point(0, 0.305);
        if (!all_layers ||
            qizheng::app::qizheng_house_ring_tip_at(
                *view, area, 10.0f, 50.0f) ||
            qizheng::app::qizheng_house_ring_tip_at(
                *view, area,
                static_cast<float>(cx),
                static_cast<float>(
                    cy - qizheng::app::kPageWheelRadius *
                             viewport.scale * 0.10)) ||
            qizheng::app::qizheng_house_ring_tip_at(
                *view, area,
                static_cast<float>(cx),
                static_cast<float>(
                    cy - qizheng::app::kPageWheelRadius *
                             viewport.scale * 0.40))) {
            std::puts("house ring tip hit/miss mismatch");
            ++failures;
        }
        qizheng::app::ShellState tip_state;
        tip_state.page_area = area;
        qizheng::app::ShellViews tip_views;
        tip_views.qizheng = &*view;
        libliui::core::PointerEvent tip_press;
        tip_press.type =
            libliui::core::PointerEventType::press;
        tip_press.button = libliui::core::PointerButton::left;
        tip_press.x = bx;
        tip_press.y = by;
        if (!qizheng::app::handle_shell_pointer(
                tip_state, tip_views, tip_press) ||
            !contains(tip_state.wheel_tip, "宫位") ||
            !contains(tip_state.wheel_tip, "宫支")) {
            std::puts("shell house ring tip did not open");
            ++failures;
        }
        tip_press.x = 10.0f;
        tip_press.y = 50.0f;
        if (!qizheng::app::handle_shell_pointer(
                tip_state, tip_views, tip_press) ||
            !tip_state.wheel_tip.empty()) {
            std::puts("shell house ring tip did not clear");
            ++failures;
        }
    }
    {
        const libliui::core::Rect area{0.0f, 40.0f, 1620.0f, 840.0f};
        const qizheng::app::PageViewport viewport =
            qizheng::app::fit_page_viewport(area.width, area.height);
        const float cx =
            static_cast<float>(viewport.x +
                               qizheng::app::kPageWheelCx *
                                   viewport.scale);
        const float cy = static_cast<float>(
            area.y + viewport.y +
            qizheng::app::kPageWheelCy * viewport.scale);
        const float outer = static_cast<float>(
            qizheng::app::kPageWheelRadius * viewport.scale);
        const auto center_tip =
            qizheng::app::qizheng_center_tip_at(
                *view, area, cx, cy);
        if (view->birth_civil_text != "2025-11-21 00:00:00" ||
            view->birth_lunar_text != "农历乙巳年十月初二") {
            std::puts("birth date/lunar text mismatch");
            ++failures;
        }
        if (!center_tip || !contains(*center_tip, "中心") ||
            !contains(*center_tip, "命宫") ||
            !contains(*center_tip, "身宫") ||
            !contains(*center_tip, "起限") ||
            !contains(*center_tip, "UT1 2025-11-21 00:00:00") ||
            !contains(*center_tip, "农历乙巳年十月初二") ||
            qizheng::app::qizheng_center_tip_at(
                *view, area, cx, cy + outer * 0.20f) ||
            qizheng::app::qizheng_center_tip_at(
                *view, area, 10.0f, 50.0f)) {
            std::puts("center tip hit/miss mismatch");
            ++failures;
        }
        qizheng::app::ShellState tip_state;
        tip_state.page_area = area;
        qizheng::app::ShellViews tip_views;
        tip_views.qizheng = &*view;
        libliui::core::PointerEvent tip_press;
        tip_press.type =
            libliui::core::PointerEventType::press;
        tip_press.button = libliui::core::PointerButton::left;
        tip_press.x = cx;
        tip_press.y = cy;
        if (!qizheng::app::handle_shell_pointer(
                tip_state, tip_views, tip_press) ||
            !contains(tip_state.wheel_tip, "中心") ||
            !contains(tip_state.wheel_tip, "命宫")) {
            std::puts("shell center tip did not open");
            ++failures;
        }
        tip_press.x = 10.0f;
        tip_press.y = 50.0f;
        if (!qizheng::app::handle_shell_pointer(
                tip_state, tip_views, tip_press) ||
            !tip_state.wheel_tip.empty()) {
            std::puts("shell center tip did not clear");
            ++failures;
        }
        const auto flow_view =
            qizheng::app::make_chart_view_model(
                provider, request, kRuleInput, true, 15);
        if (!flow_view) {
            std::puts("center flow tip view failed");
            ++failures;
        } else {
            const auto flow_tip =
                qizheng::app::qizheng_center_tip_at(
                    *flow_view, area, cx, cy);
            if (!flow_tip ||
                !contains(*flow_tip, "小限") ||
                !contains(*flow_tip, "飞限") ||
                !contains(*flow_tip, "大限") ||
                !contains(*flow_tip, "流年") ||
                !contains(*flow_tip, "15 岁")) {
                std::puts("center flow tip mismatch");
                ++failures;
            }
        }
        const auto child_view =
            qizheng::app::make_chart_view_model(
                provider, request, kRuleInput, true, 5);
        if (!child_view) {
            std::puts("center child tip view failed");
            ++failures;
        } else {
            const auto child_tip =
                qizheng::app::qizheng_center_tip_at(
                    *child_view, area, cx, cy);
            if (!child_tip ||
                !contains(*child_tip, "童限") ||
                !contains(*child_tip, "小限") ||
                !contains(*child_tip, "飞限")) {
                std::puts("center child tip mismatch");
                ++failures;
            }
        }
        const qizheng::CivilDateTime fixed_now{
            2026, 12, 26, 12, 0, 0.0};
        const auto current_view =
            qizheng::app::make_chart_view_model(
                provider, request, kRuleInput, true, 2, fixed_now);
        if (!current_view) {
            std::puts("center current-age tip view failed");
            ++failures;
        } else {
            if (current_view->current_date_text != "2026-12-26" ||
                current_view->current_lunar_text !=
                    "农历丙午年十一月十八" ||
                current_view->current_year_pillar != "丙午" ||
                current_view->current_lunar_month_day_text !=
                    "十一月十八" ||
                current_view->current_age != 2 ||
                current_view->current_child_limit != "童限 未" ||
                current_view->current_small_limit != "小限 未" ||
                current_view->current_month_limit != "月限 午" ||
                current_view->current_fly_limit != "飞限 申" ||
                qizheng::app::current_limits_line(*current_view) !=
                    "童限 未 · 小限 未 · 月限 午 · 飞限 申" ||
                qizheng::app::current_date_line(*current_view) !=
                    "今日 2026-12-26 · 农历丙午年十一月十八 · "
                    "虚岁 2") {
                std::puts("current date line mismatch");
                ++failures;
            }
            const auto current_tip =
                qizheng::app::qizheng_center_tip_at(
                    *current_view, area, cx, cy);
            if (!current_tip ||
                !contains(*current_tip, "月限 午") ||
                !contains(*current_tip, "小限 未") ||
                current_tip->find("当前") != std::string::npos) {
                std::puts("center current-age tip mismatch");
                ++failures;
            }
            const auto current_default =
                qizheng::app::make_chart_view_model(
                    provider, request, kRuleInput, true,
                    std::nullopt, fixed_now);
            const auto current_other =
                qizheng::app::make_chart_view_model(
                    provider, request, kRuleInput, true, 15,
                    fixed_now);
            if (!current_default || !current_other) {
                std::puts("current default/other view failed");
                ++failures;
            } else {
                const auto default_tip =
                    qizheng::app::qizheng_center_tip_at(
                        *current_default, area, cx, cy);
                const auto other_tip =
                    qizheng::app::qizheng_center_tip_at(
                        *current_other, area, cx, cy);
                if (!default_tip || !other_tip ||
                    !contains(*default_tip,
                              "当前 丙午年 · 2 岁 · 农历十一月十八") ||
                    !contains(*default_tip, "童限 未") ||
                    !contains(*default_tip, "月限 午") ||
                    !contains(*other_tip,
                              "当前 丙午年 · 2 岁 · 农历十一月十八") ||
                    !contains(*other_tip, "15 岁")) {
                    std::puts("current default/other tip mismatch");
                    ++failures;
                }
                auto out_of_range = *current_default;
                out_of_range.current_age = 0;
                if (qizheng::app::limit_highlight_age(
                        *current_default) != 2 ||
                    qizheng::app::limit_highlight_age(
                        *current_other) != 15 ||
                    qizheng::app::limit_highlight_age(
                        out_of_range)) {
                    std::puts("limit highlight age mismatch");
                    ++failures;
                }
            }
        }
    }
    {
        const qizheng::CivilDateTime boundary_now{
            2026, 2, 10, 12, 0, 0.0};
        const auto boundary_view =
            qizheng::app::make_chart_view_model(
                provider, request, kRuleInput, true, std::nullopt,
                boundary_now);
        if (!boundary_view ||
            boundary_view->current_year_pillar != "丙午" ||
            boundary_view->current_lunar_text !=
                "农历乙巳年十二月廿三" ||
            boundary_view->current_lunar_month_day_text != "十二月廿三" ||
            boundary_view->current_age != 2 ||
            qizheng::app::current_date_line(*boundary_view) !=
                "今日 2026-02-10 · 农历乙巳年十二月廿三 · 虚岁 2") {
            std::puts("current year pillar/lunar month-day mismatch");
            ++failures;
        }
    }
    const auto jd_tt = qizheng::tt_jd_from_tdb(kJd);
    if (!jd_tt) {
        std::fprintf(stderr, "TT: %s\n", jd_tt.error().c_str());
        return 1;
    }
    const qizheng::GeoLocation beijing{39.9042, 116.4074};
    const qizheng::western::ChartRequest western_request{
        kJd, kJd, *jd_tt, beijing};
    const auto western_view =
        qizheng::app::make_western_view_model(provider, western_request);
    if (!western_view) {
        std::fprintf(stderr, "western view model: %s\n",
                     western_view.error().c_str());
        return 1;
    }
    if (western_view->title != "西洋占星" ||
        western_view->subtitle != "本命盘 · Placidus" ||
        western_view->house_system != "Placidus" ||
        western_view->location_subtitle !=
            "北纬 39.9042° · 东经 116.4074°" ||
        western_view->bodies[0].name != "太阳" ||
        western_view->bodies[0].sign_degree != "天蝎 28°55′" ||
        western_view->bodies[0].speed != "顺 0.95°/日" ||
        western_view->bodies[1].sign_degree != "射手 6°42′" ||
        western_view->bodies[2].name != "水星" ||
        western_view->bodies[2].sign_degree != "天蝎 27°29′" ||
        western_view->bodies[2].speed != "逆 0.60°/日" ||
        !western_view->bodies[2].retrograde ||
        western_view->bodies[7].sign_degree != "白羊 4°00′" ||
        western_view->bodies[9].sign_degree != "水瓶 0°00′" ||
        !western_view->bodies[9].retrograde ||
        western_view->houses[0].label != "1宫" ||
        western_view->houses[11].label != "12宫" ||
        western_view->houses[0].value.empty() ||
        western_view->ascendant.empty() ||
        western_view->midheaven.empty() ||
        western_view->aspects.size() != 22 ||
        western_view->aspects.size() !=
            western_view->chart.aspects.size() ||
        western_view->aspects.empty() ||
        western_view->aspects[0].text != "日月 合相 7.8°/7.8°" ||
        !contains(western_view->footer, "TDB ") ||
        !contains(western_view->footer, "UT1 ") ||
        !contains(western_view->footer, "TT ")) {
        std::puts("western view summary mismatch");
        ++failures;
    }
    {
        const auto primary =
            qizheng::app::
                make_western_primary_directions_view_model(
                    provider, western_view->chart);
        if (!primary || primary->rows.size() != 24) {
            std::fprintf(stderr, "primary directions view: %s\n",
                         !primary
                             ? primary.error().c_str()
                             : "row count mismatch");
            ++failures;
        } else {
            constexpr std::array<std::string_view, 24>
                kLabels = {
                    "角度", "星对", "黄道平行", "宫头",
                    "联合", "世界", "世界反平行", "赫尔墨斯点",
                    "辅助点", "映点", "宫头映点",
                    "月虚点（真交点）", "恒星", "中点",
                    "扩展中点", "恒星至角度", "恒星之间",
                    "恒星至宫头", "恒星至七点", "恒星至辅助点",
                    "恒星至中点", "恒星至映点",
                    "恒星至宫头映点", "恒星至虚点",
                };
            for (std::size_t index = 0;
                 index < kLabels.size(); ++index) {
                if (primary->rows[index].label !=
                    kLabels[index]) {
                    std::fprintf(stderr,
                                 "primary directions label "
                                 "%zu mismatch\n",
                                 index);
                    ++failures;
                }
            }
            const auto check_count =
                [&](std::size_t index, std::size_t count,
                    const char* label) {
                    const std::string prefix =
                        std::to_string(count) + " 条";
                    if (!contains(primary->rows[index].value,
                                  prefix) ||
                        !contains(primary->rows[index].value,
                                  "直接弧 ")) {
                        std::fprintf(
                            stderr,
                            "primary directions %s count/range "
                            "mismatch: %s\n",
                            label,
                            primary->rows[index].value.c_str());
                        ++failures;
                    }
                };
            check_count(0, 40, "angles");
            check_count(1, 90, "between bodies");
            check_count(3, 120, "cusps");
            check_count(4, 90, "rapt");
            check_count(5, 90, "mundane");
            check_count(6, 90, "mundane contra parallels");
            check_count(7, 70, "lots");
            check_count(8, 40, "auxiliary");
            check_count(9, 200, "antiscia");
            check_count(10, 240, "house cusp antiscia");
            check_count(11, 60, "lunar points");
            check_count(13, 1320, "midpoints");
            const auto extended_midpoints =
                qizheng::western::
                    primary_directions_to_extended_midpoints(
                        western_view->chart);
            if (!extended_midpoints) {
                std::fprintf(
                    stderr,
                    "primary directions extended midpoints: %s\n",
                    extended_midpoints.error().c_str());
                ++failures;
            } else {
                check_count(
                    14, extended_midpoints->directions.size(),
                    "extended midpoints");
            }
            const auto check_star_count =
                [&](std::size_t index,
                    const auto& set,
                    const char* label) {
                    if (!set) {
                        std::fprintf(stderr,
                                     "primary directions %s: %s\n",
                                     label,
                                     set.error().c_str());
                        ++failures;
                        return;
                    }
                    check_count(index,
                                set->directions.size(),
                                label);
                };
            check_star_count(
                15,
                qizheng::western::
                    primary_directions_from_fixed_stars(
                        provider, western_view->chart),
                "fixed star angles");
            check_star_count(
                16,
                qizheng::western::
                    primary_directions_between_fixed_stars(
                        provider, western_view->chart),
                "fixed star pairs");
            check_star_count(
                17,
                qizheng::western::
                    primary_directions_from_fixed_stars_to_house_cusps(
                        provider, western_view->chart),
                "fixed star cusps");
            check_star_count(
                18,
                qizheng::western::
                    primary_directions_from_fixed_stars_to_hermetic_lots(
                        provider, western_view->chart),
                "fixed star lots");
            check_star_count(
                19,
                qizheng::western::
                    primary_directions_from_fixed_stars_to_auxiliary_points(
                        provider, western_view->chart),
                "fixed star auxiliary points");
            check_star_count(
                20,
                qizheng::western::
                    primary_directions_from_fixed_stars_to_midpoints(
                        provider, western_view->chart),
                "fixed star midpoints");
            check_star_count(
                21,
                qizheng::western::
                    primary_directions_from_fixed_stars_to_antiscia(
                        provider, western_view->chart),
                "fixed star antiscia");
            check_star_count(
                22,
                qizheng::western::
                    primary_directions_from_fixed_stars_to_house_cusp_antiscia(
                        provider, western_view->chart),
                "fixed star house cusp antiscia");
            check_star_count(
                23,
                qizheng::western::
                    primary_directions_from_fixed_stars_to_lunar_points(
                        provider, western_view->chart,
                        qizheng::western::NodeModel::TrueNode),
                "fixed star lunar points");
            const auto parallels =
                qizheng::western::
                    primary_directions_zodiacal_parallels(
                        western_view->chart);
            if (!parallels) {
                std::fprintf(stderr,
                             "primary directions parallel: "
                             "%s\n",
                             parallels.error().c_str());
                ++failures;
            } else {
                check_count(2, parallels->directions.size(),
                            "zodiacal parallels");
            }
            const auto stars =
                qizheng::western::
                    primary_directions_to_fixed_stars(
                        provider, western_view->chart);
            if (!stars) {
                std::fprintf(stderr,
                             "primary directions stars: %s\n",
                             stars.error().c_str());
                ++failures;
            } else {
                const auto mundane_contra =
                    qizheng::western::
                        primary_directions_mundane_contra_parallels(
                            western_view->chart);
                if (!mundane_contra) {
                    std::fprintf(
                        stderr,
                        "primary directions mundane contra "
                        "parallels: %s\n",
                        mundane_contra.error().c_str());
                    ++failures;
                } else {
                    check_count(
                        6, mundane_contra->directions.size(),
                        "mundane contra parallels");
                }
                check_count(12, stars->directions.size(),
                            "fixed stars");
            }
            const auto antiscia =
                qizheng::western::
                    primary_directions_to_antiscia(
                        western_view->chart);
            if (!antiscia) {
                std::fprintf(stderr,
                             "primary directions antiscia: "
                             "%s\n",
                             antiscia.error().c_str());
                ++failures;
            } else {
                check_count(
                    9, antiscia->directions.size(),
                    "antiscia");
            }
            const auto house_cusp_antiscia =
                qizheng::western::
                    primary_directions_to_house_cusp_antiscia(
                        western_view->chart);
            if (!house_cusp_antiscia) {
                std::fprintf(
                    stderr,
                    "primary directions house cusp antiscia: "
                    "%s\n",
                    house_cusp_antiscia.error().c_str());
                ++failures;
            } else {
                check_count(
                    10,
                    house_cusp_antiscia->directions.size(),
                    "house cusp antiscia");
            }
            const auto arrow_count =
                std::count(primary->angle_directions.begin(),
                           primary->angle_directions.end(),
                           static_cast<char>('\xe2'));
            if (!contains(primary->angle_directions,
                          "日→中天 直接 ") ||
                arrow_count != 40) {
                std::puts("primary directions angle text "
                          "mismatch");
                ++failures;
            }
            const auto pd_set =
                qizheng::western::primary_directions(
                    western_view->chart);
            if (!pd_set || pd_set->directions.empty()) {
                std::fprintf(stderr,
                             "primary directions years: %s\n",
                             !pd_set ? pd_set.error().c_str()
                                     : "no directions");
                ++failures;
            } else {
                const auto& first = pd_set->directions.front();
                char buffer[200];
                std::snprintf(
                    buffer, sizeof buffer,
                    "日→中天 直接 %.3f 年（JD %.3f） 逆向 %.3f 年（JD %.3f）",
                    first.direct_years, first.direct_jd_tdb,
                    std::abs(first.converse_years),
                    first.converse_jd_tdb);
                const auto year_arrow_count =
                    std::count(primary->angle_years.begin(),
                               primary->angle_years.end(),
                               static_cast<char>('\xe2'));
                if (primary->angle_years.rfind(buffer, 0) != 0 ||
                    year_arrow_count != 40) {
                    std::puts("primary directions year text mismatch");
                    ++failures;
                }
            }
            auto bad_chart = western_view->chart;
            bad_chart.angles.ascendant_deg = std::nan("");
            if (qizheng::app::
                    make_western_primary_directions_view_model(
                        provider, bad_chart)) {
                std::puts("primary directions accepted "
                          "non-finite ascendant");
                ++failures;
            }
            if (primary->arc_deg_per_year != 1.0 ||
                primary->year_days != 365.2422 ||
                primary->frame !=
                    qizheng::western::
                        PrimaryDirectionFrame::InMundo) {
                std::puts(
                    "primary directions default options echo mismatch");
                ++failures;
            }
            const auto naibod_options =
                qizheng::western::
                    primary_direction_options_for_time_key(
                        qizheng::western::
                            PrimaryDirectionTimeKey::Naibod);
            const auto naibod_view =
                qizheng::app::
                    make_western_primary_directions_view_model(
                        provider, western_view->chart,
                        naibod_options);
            if (!naibod_view ||
                naibod_view->arc_deg_per_year !=
                    naibod_options.arc_deg_per_year ||
                naibod_view->year_days != 365.2422 ||
                naibod_view->frame != naibod_options.frame ||
                naibod_view->rows.size() !=
                    primary->rows.size() ||
                naibod_view->angle_directions !=
                    primary->angle_directions ||
                naibod_view->angle_years.empty() ||
                naibod_view->angle_years ==
                    primary->angle_years) {
                std::fprintf(
                    stderr,
                    "primary directions naibod view: %s\n",
                    !naibod_view
                        ? naibod_view.error().c_str()
                        : "options echo/rows mismatch");
                ++failures;
            }
            const auto cardan_options =
                qizheng::western::
                    primary_direction_options_for_time_key(
                        qizheng::western::
                            PrimaryDirectionTimeKey::Cardan);
            const auto cardan_view =
                qizheng::app::
                    make_western_primary_directions_view_model(
                        provider, western_view->chart,
                        cardan_options);
            if (!cardan_view ||
                cardan_view->arc_deg_per_year !=
                    cardan_options.arc_deg_per_year ||
                cardan_view->year_days != 365.2422 ||
                cardan_view->frame != cardan_options.frame ||
                cardan_view->rows.size() !=
                    primary->rows.size() ||
                cardan_view->angle_directions !=
                    primary->angle_directions ||
                cardan_view->angle_years.empty() ||
                cardan_view->angle_years ==
                    primary->angle_years) {
                std::fprintf(
                    stderr,
                    "primary directions cardan view: %s\n",
                    !cardan_view
                        ? cardan_view.error().c_str()
                        : "options echo/rows mismatch");
                ++failures;
            }
            auto bad_direction_options = naibod_options;
            bad_direction_options.arc_deg_per_year = 0.0;
            if (qizheng::app::
                    make_western_primary_directions_view_model(
                        provider, western_view->chart,
                        bad_direction_options)) {
                std::puts(
                    "primary directions accepted zero rate");
                ++failures;
            }
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto texts_for =
            [&](const qizheng::western::AspectPatternSet& set) {
                std::vector<std::string> texts;
                for (const auto& pattern : set.patterns) {
                    std::string text{
                        qizheng::western::aspect_pattern_name(
                            pattern.kind)};
                    if (pattern.sign) {
                        text += "（";
                        text += qizheng::western::
                            zodiac_sign_name(*pattern.sign);
                        text += "）";
                    }
                    text += " ";
                    for (std::size_t index = 0;
                         index < pattern.bodies.size();
                         ++index) {
                        if (index != 0) {
                            text += "、";
                        }
                        const auto body =
                            pattern.bodies[index];
                        std::string name;
                        for (const auto& row :
                             western_view->bodies) {
                            if (row.body == body) {
                                name = row.name;
                                break;
                            }
                        }
                        text += name;
                    }
                    texts.push_back(std::move(text));
                }
                return texts;
            };
        const auto summary_for =
            [](const std::vector<std::string>& texts) {
                if (texts.empty()) {
                    return std::string{"无相位格局"};
                }
                std::string summary =
                    std::to_string(texts.size()) +
                    " 条相位格局：";
                for (std::size_t index = 0;
                     index < texts.size(); ++index) {
                    if (index != 0) {
                        summary += " · ";
                    }
                    summary += texts[index];
                }
                return summary;
            };
        const auto check_view =
            [&](const char* label,
                const qizheng::western::AspectPatternSet& set,
                const qizheng::app::
                    WesternAspectPatternViewModel& view) {
                const auto texts = texts_for(set);
                if (view.patterns != texts ||
                    view.summary != summary_for(texts)) {
                    std::fprintf(
                        stderr,
                        "aspect pattern view %s mismatch: %s\n",
                        label, view.summary.c_str());
                    ++failures;
                }
            };
        const auto domain =
            qizheng::western::aspect_patterns(chart);
        const auto view =
            qizheng::app::
                make_western_aspect_pattern_view_model(chart);
        if (!domain || !view) {
            std::fprintf(
                stderr, "aspect pattern view: %s\n",
                view ? "domain mismatch"
                     : view.error().c_str());
            ++failures;
        } else {
            check_view("default", *domain, *view);
        }
        qizheng::western::AspectPatternOptions huber;
        huber.include_huber_patterns = true;
        const auto huber_domain =
            qizheng::western::aspect_patterns(chart, huber);
        const auto huber_view =
            qizheng::app::
                make_western_aspect_pattern_view_model(
                    chart, huber);
        if (!huber_domain || !huber_view) {
            std::fprintf(
                stderr,
                "aspect pattern view huber: %s\n",
                huber_view ? "domain mismatch"
                           : huber_view.error().c_str());
            ++failures;
        } else {
            check_view("huber", *huber_domain,
                       *huber_view);
        }
        auto spaced = chart;
        for (std::size_t index = 0;
             index < qizheng::western::kBodyCount;
             ++index) {
            spaced.bodies[index]
                .ecliptic.longitude_deg =
                36.0 * static_cast<double>(index);
        }
        const auto spaced_domain =
            qizheng::western::aspect_patterns(spaced);
        const auto spaced_view =
            qizheng::app::
                make_western_aspect_pattern_view_model(
                    spaced);
        if (!spaced_domain || !spaced_view) {
            std::fprintf(
                stderr,
                "aspect pattern view spaced: %s\n",
                spaced_view ? "domain mismatch"
                            : spaced_view.error().c_str());
            ++failures;
        } else {
            check_view("spaced", *spaced_domain,
                       *spaced_view);
        }
        auto bad = chart;
        bad.bodies[0].ecliptic.longitude_deg =
            std::nan("");
        if (qizheng::app::
                make_western_aspect_pattern_view_model(bad)) {
            std::puts(
                "aspect pattern view accepted non-finite "
                "longitude");
            ++failures;
        }
    }
    {
        using qizheng::Body;
        using qizheng::western::AspectPatternOptions;
        const qizheng::western::ChartRequest request{
            2451545.0, 2451545.0, 2451545.0,
            qizheng::GeoLocation{0.0, 0.0}};
        const auto make_chart =
            [&](const std::array<double, 10>& body_lons,
                const std::array<double, 12>& cusp_lons) {
                qizheng::western::Chart chart{
                    request, qizheng::EarthOrientation{},
                    qizheng::western::Angles{},
                    qizheng::western::HouseCusps{}, {}, {}};
                for (std::size_t i = 0; i < 10; ++i) {
                    chart.bodies[i].body =
                        qizheng::western::kBodyOrder[i];
                    chart.bodies[i].ecliptic.longitude_deg =
                        body_lons[i];
                }
                for (std::size_t i = 0; i < 12; ++i) {
                    chart.houses.cusp_longitudes_deg[i] =
                        cusp_lons[i];
                }
                return chart;
            };
        const auto has_pattern =
            [&](const qizheng::app::
                    WesternAspectPatternViewModel& view,
                const std::string& text) {
                return std::find(view.patterns.begin(),
                                 view.patterns.end(),
                                 text) != view.patterns.end();
            };
        std::array<double, 10> body_lons = {
            0.0, 120.0, 10.0, 10.0, 10.0,
            10.0, 10.0, 10.0, 10.0, 10.0,
        };
        std::array<double, 12> cusp_lons = {
            240.0, 10.0, 10.0, 10.0, 10.0, 10.0,
            10.0, 10.0, 10.0, 10.0, 10.0, 10.0,
        };
        AspectPatternOptions options;
        options.min_stellium_bodies = 22;
        const auto chart =
            make_chart(body_lons, cusp_lons);
        const auto view =
            qizheng::app::
                make_western_house_cusp_aspect_pattern_view_model(
                    chart, options);
        if (!view ||
            !has_pattern(*view,
                         "大三角 太阳、月亮、第1宫头") ||
            !contains(view->summary,
                      "大三角 太阳、月亮、第1宫头")) {
            std::fprintf(
                stderr,
                "house cusp aspect pattern view: %s\n",
                !view ? view.error().c_str()
                      : "text mismatch");
            ++failures;
        }
        std::array<double, 10> stellium_bodies = {
            0.0, 5.0, 40.0, 70.0, 100.0,
            130.0, 160.0, 190.0, 220.0, 250.0,
        };
        std::array<double, 12> stellium_cusps = {
            10.0, 30.0, 60.0, 90.0, 120.0, 150.0,
            180.0, 210.0, 240.0, 270.0, 300.0, 330.0,
        };
        const auto stellium_view =
            qizheng::app::
                make_western_house_cusp_aspect_pattern_view_model(
                    make_chart(stellium_bodies,
                               stellium_cusps));
        if (!stellium_view ||
            !has_pattern(
                *stellium_view,
                "星群（白羊） 太阳、月亮、第1宫头")) {
            std::fprintf(
                stderr,
                "house cusp aspect pattern view stellium: %s\n",
                stellium_view
                    ? "text mismatch"
                    : stellium_view.error().c_str());
            ++failures;
        }
        auto bad = chart;
        bad.houses.cusp_longitudes_deg[2] =
            std::nan("");
        if (qizheng::app::
                make_western_house_cusp_aspect_pattern_view_model(
                    bad, options)) {
            std::puts(
                "house cusp aspect pattern view accepted "
                "NaN cusp");
            ++failures;
        }
    }
    {
        const qizheng::western::ChartRequest request{
            2451545.0, 2451545.0, 2451545.0,
            qizheng::GeoLocation{0.0, 0.0}};
        const qizheng::western::Chart chart{
            request,
            qizheng::EarthOrientation{
                0.0, 0.0, 23.4392911},
            qizheng::western::Angles{100.0, 10.0},
            qizheng::western::HouseCusps{}, {}, {}};
        std::array<double, 10> body_lons = {
            0.0, 120.0, 240.0, 10.0, 10.0,
            10.0, 10.0, 10.0, 10.0, 10.0,
        };
        auto lot_chart = chart;
        for (std::size_t i = 0; i < 10; ++i) {
            lot_chart.bodies[i].body =
                qizheng::western::kBodyOrder[i];
            lot_chart.bodies[i].ecliptic.longitude_deg =
                body_lons[i];
        }
        for (std::size_t i = 0; i < 12; ++i) {
            lot_chart.houses.cusp_longitudes_deg[i] =
                std::fmod(100.0 + 30.0 * i, 360.0);
        }
        const auto view =
            qizheng::app::
                make_western_hermetic_lot_aspect_pattern_view_model(
                    lot_chart);
        const auto has =
            [&](const std::string& text) {
                return view &&
                       std::find(view->patterns.begin(),
                                 view->patterns.end(),
                                 text) !=
                           view->patterns.end();
            };
        if (!view ||
            !has("大三角 太阳、月亮、水星") ||
            !has("星群（白羊） 太阳、金星、火星、木星、"
                 "土星、天王星、海王星、冥王星") ||
            !has("星群（狮子） 月亮、爱欲点、胜利点") ||
            view->summary.find("条相位格局：") ==
                std::string::npos ||
            view->summary.find(
                "大三角 太阳、月亮、水星") ==
                std::string::npos) {
            std::fprintf(
                stderr,
                "hermetic lot aspect pattern view: %s\n",
                view ? view->summary.c_str()
                     : view.error().c_str());
            ++failures;
        }
        auto bad = lot_chart;
        bad.houses.cusp_longitudes_deg[2] =
            std::nan("");
        if (qizheng::app::
                make_western_hermetic_lot_aspect_pattern_view_model(
                    bad)) {
            std::puts(
                "hermetic lot aspect pattern view accepted "
                "NaN cusp");
            ++failures;
        }
        auto bad_body = lot_chart;
        bad_body.bodies[0].ecliptic.longitude_deg =
            std::nan("");
        if (qizheng::app::
                make_western_hermetic_lot_aspect_pattern_view_model(
                    bad_body)) {
            std::puts(
                "hermetic lot aspect pattern view accepted "
                "NaN body");
            ++failures;
        }
    }
    {
        const qizheng::western::ChartRequest request{
            2451545.0, 2451545.0, 2451545.0,
            qizheng::GeoLocation{40.0, 30.0}};
        qizheng::western::Chart chart{
            request,
            qizheng::EarthOrientation{
                0.0, 100.0, 23.4392911},
            qizheng::western::Angles{},
            qizheng::western::HouseCusps{}, {}, {}};
        constexpr std::array<double, 10> kLongitudes = {
            0.0, 30.0, 60.0, 90.0, 120.0,
            150.0, 180.0, 210.0, 240.0, 270.0,
        };
        for (std::size_t i = 0; i < 10; ++i) {
            chart.bodies[i].body =
                qizheng::western::kBodyOrder[i];
            chart.bodies[i].ecliptic.longitude_deg =
                kLongitudes[i];
        }
        for (std::size_t i = 0; i < 12; ++i) {
            chart.houses.cusp_longitudes_deg[i] =
                30.0 * static_cast<double>(i);
        }
        const auto view =
            qizheng::app::
                make_western_auxiliary_point_aspect_pattern_view_model(
                    chart);
        const auto has =
            [&](const std::string& text) {
                return view &&
                       std::find(view->patterns.begin(),
                                 view->patterns.end(),
                                 text) !=
                           view->patterns.end();
            };
        if (!view ||
            !has("大三角 太阳、火星、海王星") ||
            view->summary.find("条相位格局：") ==
                std::string::npos ||
            view->summary.find(
                "大三角 太阳、火星、海王星") ==
                std::string::npos) {
            std::fprintf(
                stderr,
                "auxiliary point aspect pattern view: %s\n",
                view ? view->summary.c_str()
                     : view.error().c_str());
            ++failures;
        }
        auto bad = chart;
        bad.houses.cusp_longitudes_deg[2] =
            std::nan("");
        if (qizheng::app::
                make_western_auxiliary_point_aspect_pattern_view_model(
                    bad)) {
            std::puts(
                "auxiliary point aspect pattern view accepted "
                "NaN cusp");
            ++failures;
        }
        auto bad_gast = chart;
        bad_gast.orientation.gast_deg =
            std::nan("");
        if (qizheng::app::
                make_western_auxiliary_point_aspect_pattern_view_model(
                    bad_gast)) {
            std::puts(
                "auxiliary point aspect pattern view accepted "
                "NaN gast");
            ++failures;
        }
    }
    {
        using qizheng::western::ChartPoint;
        using qizheng::western::CustomLotFormula;
        const auto& chart = western_view->chart;
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto sign_text = [](double longitude_deg) {
            const auto position =
                qizheng::western::zodiac_position(
                    longitude_deg);
            if (!position) {
                return std::string{};
            }
            int total_minutes =
                static_cast<int>(std::floor(
                    position->degree_in_sign * 60.0 +
                    1e-9));
            total_minutes =
                std::clamp(total_minutes, 0, 1799);
            std::string text{
                qizheng::western::zodiac_sign_name(
                    position->sign)};
            text += ' ';
            text += std::to_string(total_minutes / 60);
            text += "°";
            if (total_minutes % 60 < 10) {
                text += '0';
            }
            text += std::to_string(total_minutes % 60);
            text += "′";
            return text;
        };
        const auto domain =
            qizheng::western::hermetic_lots(chart);
        const auto view =
            qizheng::app::
                make_western_hermetic_lot_view_model(
                    chart);
        if (!domain || !view) {
            std::fprintf(
                stderr, "hermetic lot view: %s\n",
                view ? "domain mismatch"
                     : view.error().c_str());
            ++failures;
        } else {
            bool ok =
                view->day_chart == domain->day_chart &&
                view->positions.size() == 7 &&
                view->summary ==
                    std::string{domain->day_chart
                                    ? "昼盘"
                                    : "夜盘"} +
                        " · 7 个赫尔墨斯点";
            std::string expected_text;
            for (std::size_t index = 0;
                 index < domain->positions.size();
                 ++index) {
                const auto& row =
                    domain->positions[index];
                std::string text{
                    qizheng::western::lot_name(row.kind)};
                text += ' ';
                text += sign_text(row.longitude_deg);
                text += ' ';
                text += std::to_string(
                    static_cast<unsigned>(row.house));
                text += "宫";
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += text;
                if (index >= view->positions.size() ||
                    view->positions[index] != text) {
                    ok = false;
                }
            }
            if (view->positions_text != expected_text) {
                ok = false;
            }
            if (!ok) {
                std::puts("hermetic lot view mismatch");
                ++failures;
            }
        }
        CustomLotFormula fortune;
        fortune.first.point = ChartPoint::Ascendant;
        fortune.second.point = ChartPoint::Moon;
        fortune.third.point = ChartPoint::Sun;
        const auto custom_domain =
            qizheng::western::custom_lot(
                chart, fortune);
        const auto custom_view =
            qizheng::app::
                make_western_custom_lot_view_model(
                    chart, fortune);
        if (!custom_domain || !custom_view) {
            std::fprintf(
                stderr, "custom lot view: %s\n",
                custom_view ? "domain mismatch"
                            : custom_view.error().c_str());
            ++failures;
        } else {
            const std::string text =
                sign_text(custom_domain->longitude_deg) +
                ' ' +
                std::to_string(
                    static_cast<unsigned>(
                        custom_domain->house)) +
                "宫";
            const std::string summary =
                std::string{custom_domain->day_chart
                                ? "昼盘"
                                : "夜盘"} +
                " · 自定义阿拉伯点 " +
                fixed3(custom_domain->longitude_deg) +
                "° " + text;
            if (custom_view->day_chart !=
                    custom_domain->day_chart ||
                custom_view->text != text ||
                custom_view->summary != summary) {
                std::puts("custom lot view mismatch");
                ++failures;
            }
        }
        CustomLotFormula custom;
        custom.first.point = ChartPoint::Ascendant;
        custom.second.point = ChartPoint::Venus;
        custom.third.point = ChartPoint::Saturn;
        const auto custom_domain2 =
            qizheng::western::custom_lot(
                chart, custom);
        const auto custom_view2 =
            qizheng::app::
                make_western_custom_lot_view_model(
                    chart, custom);
        if (!custom_domain2 || !custom_view2 ||
            custom_view2->summary.find(
                fixed3(custom_domain2->longitude_deg) +
                "°") == std::string::npos) {
            std::puts(
                "custom lot view custom formula mismatch");
            ++failures;
        }
        auto bad = chart;
        bad.houses.cusp_longitudes_deg[2] =
            std::nan("");
        if (qizheng::app::
                make_western_hermetic_lot_view_model(bad) ||
            qizheng::app::
                make_western_custom_lot_view_model(
                    bad, fortune)) {
            std::puts("lot view accepted NaN cusp");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto domain =
            qizheng::western::astrocartography(chart);
        const std::vector<qizheng::GeoLocation> places = {
            chart.request.location};
        const auto proximity_domain =
            qizheng::western::
                astrocartography_proximities(chart, places);
        const auto view =
            qizheng::app::make_western_acg_view_model(
                chart, places);
        if (!domain || !proximity_domain || !view) {
            std::fprintf(
                stderr, "acg view: %s\n",
                view ? "domain mismatch"
                     : view.error().c_str());
            ++failures;
        } else {
            const auto body_text =
                [&](qizheng::Body body) {
                    for (const auto& row :
                         western_view->bodies) {
                        if (row.body == body) {
                            return row.name;
                        }
                    }
                    return std::string{};
                };
            const auto fixed3 =
                [](double value) {
                    char buffer[32];
                    std::snprintf(
                        buffer, sizeof buffer,
                        "%.3f", value);
                    return std::string{buffer};
                };
            const auto kind_name =
                [](qizheng::western::
                       AstrocartographyLineKind kind) {
                    return std::string{qizheng::western::
                                           astrocartography_line_kind_name(
                                               kind)};
                };
            std::vector<std::string> expected_lines;
            for (const auto& line : domain->lines) {
                std::string text =
                    body_text(line.body) + " " +
                    kind_name(line.kind);
                if (line.points.empty()) {
                    text += " 无采样点";
                } else if (
                    line.kind ==
                        qizheng::western::
                            AstrocartographyLineKind::
                                Midheaven ||
                    line.kind ==
                        qizheng::western::
                            AstrocartographyLineKind::
                                ImumCoeli) {
                    text +=
                        " 经度 " +
                        fixed3(
                            line.points.front()
                                .longitude_deg) +
                        "°";
                } else {
                    text +=
                        " 纬度 " +
                        fixed3(
                            line.points.front()
                                .latitude_deg) +
                        "° 至 " +
                        fixed3(
                            line.points.back()
                                .latitude_deg) +
                        "°（经度 " +
                        fixed3(
                            line.points.front()
                                .longitude_deg) +
                        "°→" +
                        fixed3(
                            line.points.back()
                                .longitude_deg) +
                        "°）";
                }
                expected_lines.push_back(
                    std::move(text));
            }
            std::string expected_lines_text;
            for (std::size_t index = 0;
                 index < expected_lines.size();
                 ++index) {
                if (index != 0) {
                    expected_lines_text += " · ";
                }
                expected_lines_text +=
                    expected_lines[index];
            }
            if (view->lines != expected_lines ||
                view->lines_text !=
                    expected_lines_text ||
                view->lines.size() != 40 ||
                !contains(view->lines_text,
                          "太阳 中天 经度 ")) {
                std::fprintf(
                    stderr,
                    "acg view lines mismatch: %zu\n",
                    view->lines.size());
                ++failures;
            }
            std::vector<std::string>
                expected_proximity_texts;
            for (const auto& item :
                 proximity_domain->places) {
                const std::string text =
                    "地点 纬度 " +
                    fixed3(item.location
                               .latitude_deg) +
                    "° 经度 " +
                    fixed3(item.location
                               .longitude_deg) +
                    "° · 最近 " +
                    body_text(item.body) + " " +
                    kind_name(item.kind) +
                    " · 距离 " +
                    fixed3(item.distance_deg) +
                    "° · 最近点 纬度 " +
                    fixed3(item.nearest_point
                               .latitude_deg) +
                    "° 经度 " +
                    fixed3(item.nearest_point
                               .longitude_deg) +
                    "°";
                expected_proximity_texts.push_back(
                    text);
            }
            std::string expected_proximities_text;
            for (std::size_t index = 0;
                 index <
                 expected_proximity_texts.size();
                 ++index) {
                if (index != 0) {
                    expected_proximities_text +=
                        " · ";
                }
                expected_proximities_text +=
                    expected_proximity_texts[index];
            }
            bool ok =
                view->proximities.size() ==
                    proximity_domain->places.size() &&
                view->proximities_text ==
                    expected_proximities_text;
            if (ok) {
                for (std::size_t index = 0;
                     index <
                     proximity_domain->places.size();
                     ++index) {
                    const auto& entry =
                        view->proximities[index];
                    const auto& item =
                        proximity_domain->places[index];
                    if (entry.distance_deg !=
                            item.distance_deg ||
                        entry.body != item.body ||
                        entry.kind != item.kind ||
                        entry.nearest_latitude_deg !=
                            item.nearest_point
                                .latitude_deg ||
                        entry.nearest_longitude_deg !=
                            item.nearest_point
                                .longitude_deg ||
                        entry.text !=
                            expected_proximity_texts
                                [index]) {
                        ok = false;
                    }
                }
            }
            if (!ok) {
                std::fprintf(
                    stderr,
                    "acg view proximity mismatch: %s\n",
                    view->proximities_text.c_str());
                ++failures;
            }
            std::vector<qizheng::GeoLocation>
                no_places;
            const auto empty_view =
                qizheng::app::
                    make_western_acg_view_model(
                        chart, no_places);
            if (!empty_view ||
                empty_view->lines.size() != 40 ||
                !empty_view->proximities.empty() ||
                !empty_view->proximities_text
                     .empty()) {
                std::fprintf(
                    stderr,
                    "acg view empty places: %s\n",
                    empty_view
                        ? "field mismatch"
                        : empty_view.error().c_str());
                ++failures;
            }
            auto bad = chart;
            bad.bodies[0].ecliptic.longitude_deg =
                std::nan("");
            if (qizheng::app::
                    make_western_acg_view_model(
                        bad, places)) {
                std::puts(
                    "acg view accepted non-finite "
                    "longitude");
                ++failures;
            }
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto view =
            qizheng::app::make_western_fixed_star_view_model(
                provider, chart);
        if (!view ||
            view->stars.size() !=
                qizheng::western::kFixedStarCount) {
            std::fprintf(stderr, "fixed star view: %s\n",
                         !view ? view.error().c_str()
                               : "star count mismatch");
            ++failures;
        } else {
            const auto fixed3 = [](double value) {
                char buffer[32];
                std::snprintf(buffer, sizeof buffer,
                              "%.3f", value);
                return std::string{buffer};
            };
            std::string expected_summary =
                std::to_string(
                    qizheng::western::kFixedStarCount) +
                " 颗固定恒星：";
            for (std::size_t index = 0;
                 index < qizheng::western::kFixedStarCount;
                 ++index) {
                const auto star =
                    static_cast<qizheng::western::FixedStar>(
                        index);
                const auto position =
                    qizheng::western::fixed_star_position(
                        provider, star,
                        chart.request.jd_tdb);
                if (!position) {
                    std::fprintf(
                        stderr,
                        "fixed star domain %zu: %s\n",
                        index, position.error().c_str());
                    ++failures;
                    continue;
                }
                std::string expected{
                    qizheng::western::fixed_star_name(star)};
                expected += " 黄经 " +
                    fixed3(position->ecliptic_longitude_deg) +
                    "°";
                expected += " 黄纬 " +
                    fixed3(position->ecliptic_latitude_deg) +
                    "°";
                expected += " 赤经 " +
                    fixed3(position->right_ascension_deg) +
                    "°";
                expected += " 赤纬 " +
                    fixed3(position->declination_deg) +
                    "°";
                if (view->stars[index] != expected) {
                    std::fprintf(
                        stderr,
                        "fixed star text mismatch %zu\n",
                        index);
                    ++failures;
                }
                if (index != 0) {
                    expected_summary += " · ";
                }
                expected_summary += expected;
            }
            if (view->summary != expected_summary) {
                std::puts("fixed star summary mismatch");
                ++failures;
            }
        }
        auto bad = chart;
        bad.request.jd_tdb = std::nan("");
        if (qizheng::app::
                make_western_fixed_star_view_model(
                    provider, bad)) {
            std::puts(
                "fixed star view accepted non-finite jd");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto domain =
            qizheng::western::local_space_lines(chart);
        const auto view =
            qizheng::app::
                make_western_local_space_view_model(chart);
        if (!domain || !view) {
            std::fprintf(
                stderr, "local space view: %s\n",
                !view ? view.error().c_str()
                      : domain.error().c_str());
            ++failures;
        } else if (view->lines.size() != 10 ||
                   view->lines.size() !=
                       domain->lines.size()) {
            std::puts("local space line count mismatch");
            ++failures;
        } else {
            const auto fixed3 = [](double value) {
                char buffer[32];
                std::snprintf(buffer, sizeof buffer,
                              "%.3f", value);
                return std::string{buffer};
            };
            std::string expected_text;
            for (std::size_t index = 0;
                 index < domain->lines.size(); ++index) {
                const auto& line = domain->lines[index];
                std::string body;
                for (const auto& row :
                     western_view->bodies) {
                    if (row.body == line.body) {
                        body = row.name;
                        break;
                    }
                }
                const std::string expected =
                    body + " 方位 " +
                    fixed3(line.azimuth_deg) +
                    "° 高度 " +
                    fixed3(line.altitude_deg) +
                    "° 采样 " +
                    std::to_string(line.points.size());
                if (view->lines[index] != expected) {
                    std::fprintf(
                        stderr,
                        "local space text mismatch %zu\n",
                        index);
                    ++failures;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->lines_text != expected_text) {
                std::puts("local space text join mismatch");
                ++failures;
            }
        }
        auto bad = chart;
        bad.request.location.latitude_deg = 90.0;
        if (qizheng::app::
                make_western_local_space_view_model(
                    bad)) {
            std::puts(
                "local space view accepted invalid latitude");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto domain = qizheng::western::parans(chart);
        const auto view =
            qizheng::app::make_western_paran_view_model(
                chart);
        if (!domain || !view) {
            std::fprintf(
                stderr, "paran view: %s\n",
                !view ? view.error().c_str()
                      : domain.error().c_str());
            ++failures;
        } else if (view->parans.size() !=
                   domain->parans.size()) {
            std::puts("paran view count mismatch");
            ++failures;
        } else {
            const auto fixed3 = [](double value) {
                char buffer[32];
                std::snprintf(buffer, sizeof buffer,
                              "%.3f", value);
                return std::string{buffer};
            };
            std::string expected_text;
            for (std::size_t index = 0;
                 index < domain->parans.size(); ++index) {
                const auto& event = domain->parans[index];
                std::string first;
                std::string second;
                for (const auto& row :
                     western_view->bodies) {
                    if (row.body == event.first_body) {
                        first = row.name;
                    }
                    if (row.body == event.second_body) {
                        second = row.name;
                    }
                }
                const std::string expected =
                    first + " " +
                    std::string{qizheng::western::
                                    astrocartography_line_kind_name(
                                        event.first_kind)} +
                    " × " + second + " " +
                    std::string{qizheng::western::
                                    astrocartography_line_kind_name(
                                        event.second_kind)} +
                    " 纬度 " +
                    fixed3(event.latitude_deg) +
                    "° 经度 " +
                    fixed3(event.longitude_deg) + "°";
                if (view->parans[index] != expected) {
                    std::fprintf(
                        stderr,
                        "paran text mismatch %zu\n", index);
                    ++failures;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->parans_text != expected_text) {
                std::puts("paran text join mismatch");
                ++failures;
            }
        }
        qizheng::western::ParanOptions bad_options;
        bad_options.max_abs_latitude_deg = 0.0;
        if (qizheng::app::make_western_paran_view_model(
                chart, bad_options)) {
            std::puts(
                "paran view accepted invalid latitude");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const std::vector<qizheng::GeoLocation> places = {
            chart.request.location};
        const auto band_domain =
            qizheng::western::paran_latitude_bands(chart);
        const auto prox_domain =
            qizheng::western::
                paran_latitude_proximities(chart, places);
        const auto view =
            qizheng::app::
                make_western_paran_latitude_view_model(
                    chart, places);
        if (!band_domain || !prox_domain || !view) {
            std::fprintf(
                stderr, "paran latitude view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!band_domain
                           ? band_domain.error().c_str()
                           : prox_domain.error().c_str()));
            ++failures;
        } else if (view->bands.size() !=
                       band_domain->bands.size() ||
                   prox_domain->places.size() != 1 ||
                   view->proximities.size() !=
                       prox_domain->places[0]
                           .matches.size()) {
            std::puts("paran latitude view count mismatch");
            ++failures;
        } else {
            const auto fixed3 = [](double value) {
                char buffer[32];
                std::snprintf(buffer, sizeof buffer,
                              "%.3f", value);
                return std::string{buffer};
            };
            const auto body_text =
                [&](qizheng::Body body) {
                    for (const auto& row :
                         western_view->bodies) {
                        if (row.body == body) {
                            return row.name;
                        }
                    }
                    return std::string{};
                };
            const auto band_text =
                [&](const qizheng::western::
                        ParanLatitudeBand& band) {
                    return body_text(band.first_body) + " " +
                           std::string{qizheng::western::
                                           astrocartography_line_kind_name(
                                               band.first_kind)} +
                           " × " +
                           body_text(band.second_body) + " " +
                           std::string{qizheng::western::
                                           astrocartography_line_kind_name(
                                               band.second_kind)} +
                           " 纬度 " +
                           fixed3(band.latitude_deg) + "°";
                };
            std::string expected_bands;
            for (std::size_t index = 0;
                 index < band_domain->bands.size(); ++index) {
                const auto expected =
                    band_text(band_domain->bands[index]);
                if (view->bands[index] != expected) {
                    std::fprintf(
                        stderr,
                        "paran latitude band text mismatch %zu\n",
                        index);
                    ++failures;
                }
                if (index != 0) {
                    expected_bands += " · ";
                }
                expected_bands += expected;
            }
            if (view->bands_text != expected_bands) {
                std::puts(
                    "paran latitude bands join mismatch");
                ++failures;
            }
            const auto& place = prox_domain->places[0];
            std::string expected_proximities;
            for (std::size_t index = 0;
                 index < place.matches.size(); ++index) {
                const auto& match = place.matches[index];
                const std::string expected =
                    "地点 纬度 " +
                    fixed3(place.location.latitude_deg) +
                    "° 经度 " +
                    fixed3(place.location.longitude_deg) +
                    "° · " + band_text(match.band) +
                    " · 距离 " +
                    fixed3(match.distance_deg) +
                    "° · 最近点 纬度 " +
                    fixed3(match.nearest_point.latitude_deg) +
                    "° 经度 " +
                    fixed3(match.nearest_point.longitude_deg) +
                    "°";
                if (view->proximities[index] != expected) {
                    std::fprintf(
                        stderr,
                        "paran latitude proximity mismatch %zu\n",
                        index);
                    ++failures;
                }
                if (index != 0) {
                    expected_proximities += " · ";
                }
                expected_proximities += expected;
            }
            if (view->proximities_text !=
                expected_proximities) {
                std::puts(
                    "paran latitude proximities join mismatch");
                ++failures;
            }
            qizheng::western::ParanLatitudeProximityOptions
                wide_options;
            wide_options.orb_deg = 90.0;
            const auto wide_domain =
                qizheng::western::
                    paran_latitude_proximities(
                        chart, places, wide_options);
            const auto wide_view =
                qizheng::app::
                    make_western_paran_latitude_view_model(
                        chart, places, wide_options);
            if (!wide_domain || !wide_view ||
                wide_domain->places.size() != 1 ||
                wide_view->proximities.size() !=
                    wide_domain->places[0]
                        .matches.size() ||
                wide_view->proximities.empty()) {
                std::puts(
                    "paran latitude wide view mismatch");
                ++failures;
            } else {
                std::string expected_wide;
                const auto& location =
                    wide_domain->places[0].location;
                for (std::size_t index = 0;
                     index < wide_view->proximities.size();
                     ++index) {
                    const auto& match =
                        wide_domain->places[0]
                            .matches[index];
                    const std::string expected =
                        "地点 纬度 " +
                        fixed3(location.latitude_deg) +
                        "° 经度 " +
                        fixed3(location.longitude_deg) +
                        "° · " + band_text(match.band) +
                        " · 距离 " +
                        fixed3(match.distance_deg) +
                        "° · 最近点 纬度 " +
                        fixed3(match.nearest_point
                                   .latitude_deg) +
                        "° 经度 " +
                        fixed3(match.nearest_point
                                   .longitude_deg) +
                        "°";
                    if (wide_view->proximities[index] !=
                        expected) {
                        std::fprintf(
                            stderr,
                            "paran latitude wide proximity "
                            "mismatch %zu\n",
                            index);
                        ++failures;
                    }
                    if (index != 0) {
                        expected_wide += " · ";
                    }
                    expected_wide += expected;
                }
                if (wide_view->proximities_text !=
                    expected_wide) {
                    std::puts(
                        "paran latitude wide proximities "
                        "join mismatch");
                    ++failures;
                }
            }
        }
        const auto empty_view =
            qizheng::app::
                make_western_paran_latitude_view_model(
                    chart, {});
        if (!empty_view ||
            !empty_view->proximities.empty() ||
            !empty_view->proximities_text.empty() ||
            !band_domain ||
            empty_view->bands.size() !=
                band_domain->bands.size()) {
            std::puts(
                "paran latitude empty places mismatch");
            ++failures;
        }
        qizheng::western::ParanLatitudeProximityOptions
            bad_options;
        bad_options.bands.max_abs_latitude_deg = 0.0;
        if (qizheng::app::
                make_western_paran_latitude_view_model(
                    chart, places, bad_options)) {
            std::puts(
                "paran latitude view accepted invalid "
                "latitude");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const std::vector<qizheng::GeoLocation> places = {
            chart.request.location};
        const auto domain =
            qizheng::western::astrocartography(chart);
        const auto view =
            qizheng::app::make_western_acg_map_view_model(
                chart, places);
        if (!domain || !view ||
            view->lines.size() != domain->lines.size() ||
            view->lines.size() != 40 ||
            view->locations.size() != 1) {
            std::fprintf(
                stderr, "acg map view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!domain ? domain.error().c_str()
                               : "count mismatch"));
            ++failures;
        } else {
            const auto fixed3 = [](double value) {
                char buffer[32];
                std::snprintf(buffer, sizeof buffer,
                              "%.3f", value);
                return std::string{buffer};
            };
            const auto fixed4 = [](double value) {
                char buffer[32];
                std::snprintf(buffer, sizeof buffer,
                              "%.4f", value);
                return std::string{buffer};
            };
            const auto body_text =
                [&](qizheng::Body body) {
                    for (const auto& row :
                         western_view->bodies) {
                        if (row.body == body) {
                            return row.name;
                        }
                    }
                    return std::string{};
                };
            const std::string expected_summary =
                std::string{qizheng::map_projection_name(
                    qizheng::MapProjection::
                        Equirectangular)} +
                " · 视口 经度 -180.000°–180.000° 纬度 "
                "-80.000°–80.000° · 40 条线 · 1 个地点";
            if (view->summary != expected_summary) {
                std::puts("acg map summary mismatch");
                ++failures;
            }
            std::string expected_lines;
            for (std::size_t index = 0;
                 index < domain->lines.size(); ++index) {
                const auto& line = domain->lines[index];
                std::string expected =
                    body_text(line.body) + " " +
                    std::string{qizheng::western::
                                    astrocartography_line_kind_name(
                                        line.kind)};
                if (line.points.empty()) {
                    expected += " 无采样点";
                } else {
                    const auto path =
                        qizheng::project_map_path(
                            line.points,
                            qizheng::MapProjection::
                                Equirectangular);
                    if (!path) {
                        std::fprintf(
                            stderr,
                            "acg map path %zu: %s\n",
                            index, path.error().c_str());
                        ++failures;
                        continue;
                    }
                    expected +=
                        " " +
                        std::to_string(
                            line.points.size()) +
                        " 点 起点 (" +
                        fixed4(path->front().x) + ", " +
                        fixed4(path->front().y) +
                        ") 终点 (" +
                        fixed4(path->back().x) + ", " +
                        fixed4(path->back().y) + ")";
                }
                if (view->lines[index] != expected) {
                    std::fprintf(
                        stderr,
                        "acg map line text mismatch %zu\n",
                        index);
                    ++failures;
                }
                if (index != 0) {
                    expected_lines += " · ";
                }
                expected_lines += expected;
            }
            if (view->lines_text != expected_lines) {
                std::puts("acg map lines join mismatch");
                ++failures;
            }
            const auto expected_point =
                qizheng::project_map_point(
                    places[0],
                    qizheng::MapProjection::Equirectangular);
            if (!expected_point) {
                std::fprintf(stderr,
                             "acg map point: %s\n",
                             expected_point.error().c_str());
                ++failures;
            } else {
                const std::string expected_location =
                    "地点 纬度 " +
                    fixed3(places[0].latitude_deg) +
                    "° 经度 " +
                    fixed3(places[0].longitude_deg) +
                    "° 投影 (" +
                    fixed4(expected_point->x) + ", " +
                    fixed4(expected_point->y) + ")";
                if (view->locations[0] !=
                        expected_location ||
                    view->locations_text !=
                        expected_location) {
                    std::puts(
                        "acg map location mismatch");
                    ++failures;
                }
            }
            const auto mercator =
                qizheng::app::
                    make_western_acg_map_view_model(
                        chart, places,
                        qizheng::MapProjection::Mercator);
            if (!mercator || mercator->lines.size() != 40 ||
                mercator->locations.size() != 1) {
                std::puts("acg map mercator view mismatch");
                ++failures;
            } else {
                if (mercator->summary.find(
                        std::string{qizheng::map_projection_name(
                            qizheng::MapProjection::
                                Mercator)} +
                        " · ") != 0) {
                    std::puts(
                        "acg map mercator summary mismatch");
                    ++failures;
                }
                const auto& line = domain->lines.front();
                if (!line.points.empty()) {
                    const auto path =
                        qizheng::project_map_path(
                            line.points,
                            qizheng::MapProjection::Mercator);
                    if (!path) {
                        std::fprintf(
                            stderr,
                            "acg map mercator path: %s\n",
                            path.error().c_str());
                        ++failures;
                    } else {
                        const std::string expected =
                            body_text(line.body) + " " +
                            std::string{qizheng::western::
                                            astrocartography_line_kind_name(
                                                line.kind)} +
                            " " +
                            std::to_string(
                                line.points.size()) +
                            " 点 起点 (" +
                            fixed4(path->front().x) + ", " +
                            fixed4(path->front().y) +
                            ") 终点 (" +
                            fixed4(path->back().x) + ", " +
                            fixed4(path->back().y) + ")";
                        if (mercator->lines.front() !=
                            expected) {
                            std::puts(
                                "acg map mercator line mismatch");
                            ++failures;
                        }
                    }
                }
            }
        }
        const auto empty =
            qizheng::app::make_western_acg_map_view_model(
                chart, {});
        if (!empty || empty->lines.size() != 40 ||
            !empty->locations.empty() ||
            !empty->locations_text.empty() ||
            empty->summary.find("0 个地点") ==
                std::string::npos) {
            std::puts("acg map empty places mismatch");
            ++failures;
        }
        qizheng::MapViewport bad_viewport;
        bad_viewport.west_longitude_deg = 0.0;
        bad_viewport.east_longitude_deg = 0.0;
        if (qizheng::app::
                make_western_acg_map_view_model(
                    chart, places,
                    qizheng::MapProjection::Equirectangular,
                    bad_viewport)) {
            std::puts(
                "acg map view accepted invalid viewport");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto& location = chart.request.location;
        const double start = chart.request.jd_tdb - 0.5;
        const double end = chart.request.jd_tdb + 0.5;
        const auto domain =
            qizheng::western::
                astrocartography_time_windows(
                    provider, location, start, end);
        const auto view =
            qizheng::app::
                make_western_acg_timing_view_model(
                    provider, location, start, end);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto time_text = [](double jd_tdb) {
            const auto ut1 =
                qizheng::ut1_jd_from_tdb(jd_tdb);
            if (!ut1) {
                return std::string{};
            }
            const auto civil =
                qizheng::civil_from_ut1_jd(*ut1);
            if (!civil) {
                return std::string{};
            }
            return qizheng::app::format_civil_time(*civil);
        };
        if (!domain || !view ||
            domain->windows.empty() ||
            view->windows.size() !=
                domain->windows.size()) {
            std::fprintf(
                stderr, "acg timing view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!domain
                           ? domain.error().c_str()
                           : "window count mismatch"));
            ++failures;
        } else {
            const auto body_text =
                [&](qizheng::Body body) {
                    for (const auto& row :
                         western_view->bodies) {
                        if (row.body == body) {
                            return row.name;
                        }
                    }
                    return std::string{};
                };
            const std::string expected_summary =
                "地点 纬度 " +
                fixed3(location.latitude_deg) +
                "° 经度 " +
                fixed3(location.longitude_deg) +
                "° · 窗口 " + time_text(start) + "–" +
                time_text(end) + " UT1 · 容许度 " +
                fixed3(domain->orb_deg) +
                "° · 扫描步长 " +
                fixed3(domain->scan_step_days) +
                " 天 · " +
                std::to_string(domain->windows.size()) +
                " 条";
            if (view->summary != expected_summary) {
                std::puts("acg timing summary mismatch");
                ++failures;
            }
            std::string expected_windows;
            for (std::size_t index = 0;
                 index < domain->windows.size();
                 ++index) {
                const auto& item =
                    domain->windows[index];
                const std::string expected =
                    body_text(item.body) + " " +
                    std::string{qizheng::western::
                                    astrocartography_line_kind_name(
                                        item.angle)} +
                    " 精确 " +
                    time_text(item.exact_jd_tdb) +
                    " UT1 窗口 " +
                    time_text(item.start_jd_tdb) + "–" +
                    time_text(item.end_jd_tdb) +
                    " UT1";
                if (view->windows[index] != expected) {
                    std::fprintf(
                        stderr,
                        "acg timing window text mismatch %zu\n",
                        index);
                    ++failures;
                }
                if (index != 0) {
                    expected_windows += " · ";
                }
                expected_windows += expected;
            }
            if (view->windows_text != expected_windows) {
                std::puts("acg timing windows join mismatch");
                ++failures;
            }
        }
        if (qizheng::app::
                make_western_acg_timing_view_model(
                    provider, location, start, start)) {
            std::puts(
                "acg timing view accepted empty range");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto& location = chart.request.location;
        const double target = chart.request.jd_tdb;
        const auto solar = qizheng::western::solar_day_times(
            provider, target, location);
        if (!solar) {
            std::fprintf(
                stderr, "planetary hours solar day: %s\n",
                solar.error().c_str());
            ++failures;
        } else {
            const auto sunrise_ut1 =
                qizheng::ut1_jd_from_tdb(
                    solar->sunrise_jd_tdb);
            if (!sunrise_ut1) {
                std::fprintf(
                    stderr, "planetary hours sunrise: %s\n",
                    sunrise_ut1.error().c_str());
                ++failures;
            } else {
                const auto jdn =
                    static_cast<long long>(
                        std::floor(*sunrise_ut1 + 0.5));
                const auto weekday =
                    static_cast<qizheng::western::Weekday>(
                        (jdn + 1) % 7);
                const auto domain =
                    qizheng::western::planetary_hours(
                        provider, target, location, weekday);
                const auto view =
                    qizheng::app::
                        make_western_planetary_hours_view_model(
                            provider, target, location);
                if (!domain || !view) {
                    std::fprintf(
                        stderr, "planetary hours view: %s\n",
                        !view
                            ? view.error().c_str()
                            : domain.error().c_str());
                    ++failures;
                } else if (domain->hours.size() != 24 ||
                           view->hours.size() != 24 ||
                           domain->active_index >=
                               domain->hours.size()) {
                    std::puts(
                        "planetary hours view count mismatch");
                    ++failures;
                } else {
                    const auto fixed3 = [](double value) {
                        char buffer[32];
                        std::snprintf(buffer, sizeof buffer,
                                      "%.3f", value);
                        return std::string{buffer};
                    };
                    const auto time_text = [](double jd) {
                        const auto ut1 =
                            qizheng::ut1_jd_from_tdb(jd);
                        if (!ut1) {
                            return std::string{};
                        }
                        const auto civil =
                            qizheng::civil_from_ut1_jd(*ut1);
                        if (!civil) {
                            return std::string{};
                        }
                        return qizheng::app::format_civil_time(
                            *civil);
                    };
                    const auto two = [](std::size_t value) {
                        std::string text =
                            std::to_string(value);
                        if (text.size() < 2) {
                            text.insert(text.begin(), '0');
                        }
                        return text;
                    };
                    const auto phase = [](bool day_hour) {
                        return day_hour ? "昼" : "夜";
                    };
                    const auto ruler =
                        [](qizheng::western::ClassicalRuler value) {
                            return std::string{
                                qizheng::western::
                                    classical_ruler_name(value)};
                        };
                    const auto& active =
                        domain->hours[domain->active_index];
                    const std::string expected_summary =
                        "地点 纬度 " +
                        fixed3(location.latitude_deg) +
                        "° 经度 " +
                        fixed3(location.longitude_deg) +
                        "° · 日出 " +
                        time_text(domain->sunrise_jd_tdb) +
                        " UT1 · 日落 " +
                        time_text(domain->sunset_jd_tdb) +
                        " UT1 · 下一次日出 " +
                        time_text(
                            domain->next_sunrise_jd_tdb) +
                        " UT1 · 上中天 " +
                        time_text(domain->solar_noon_jd_tdb) +
                        " UT1 · " +
                        std::string{qizheng::western::
                                        weekday_name(
                                            domain->weekday)} +
                        " 日主 " + ruler(domain->day_ruler) +
                        " · 当前 第" +
                        two(static_cast<std::size_t>(
                                active.index) +
                            1) +
                        "时 " + phase(active.day_hour) + " " +
                        ruler(active.ruler);
                    if (view->summary != expected_summary) {
                        std::puts(
                            "planetary hours summary mismatch");
                        ++failures;
                    }
                    std::string expected_hours;
                    for (std::size_t index = 0;
                         index < domain->hours.size();
                         ++index) {
                        const auto& hour = domain->hours[index];
                        const std::string expected =
                            "第" +
                            two(static_cast<std::size_t>(
                                    hour.index) +
                                1) +
                            "时 " + phase(hour.day_hour) + " " +
                            ruler(hour.ruler) + " " +
                            time_text(hour.start_jd_tdb) +
                            "–" +
                            time_text(hour.end_jd_tdb) +
                            " UT1";
                        if (view->hours[index] != expected) {
                            std::fprintf(
                                stderr,
                                "planetary hour text mismatch %zu\n",
                                index);
                            ++failures;
                        }
                        if (index != 0) {
                            expected_hours += " · ";
                        }
                        expected_hours += expected;
                    }
                    if (view->hours_text != expected_hours) {
                        std::puts(
                            "planetary hours join mismatch");
                        ++failures;
                    }
                }
            }
        }
        qizheng::GeoLocation bad_location = location;
        bad_location.latitude_deg = 90.0;
        if (qizheng::app::
                make_western_planetary_hours_view_model(
                    provider, target, bad_location)) {
            std::puts(
                "planetary hours view accepted invalid latitude");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const double start = chart.request.jd_tdb - 15.0;
        const double end = chart.request.jd_tdb + 15.0;
        const auto domain =
            qizheng::western::lunar_phase_times(
                provider, start, end);
        const auto view =
            qizheng::app::
                make_western_lunar_phase_view_model(
                    provider, start, end);
        if (!domain || !view || domain->empty() ||
            view->phases.size() != domain->size()) {
            std::fprintf(
                stderr, "lunar phase view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!domain
                           ? domain.error().c_str()
                           : "phase count mismatch"));
            ++failures;
        } else {
            const auto time_text = [](double jd) {
                const auto ut1 =
                    qizheng::ut1_jd_from_tdb(jd);
                if (!ut1) {
                    return std::string{};
                }
                const auto civil =
                    qizheng::civil_from_ut1_jd(*ut1);
                if (!civil) {
                    return std::string{};
                }
                return qizheng::app::format_civil_time(
                    *civil);
            };
            const std::string expected_summary =
                "窗口 " + time_text(start) + "–" +
                time_text(end) + " UT1 · " +
                std::to_string(domain->size()) +
                " 条月相时刻";
            if (view->summary != expected_summary) {
                std::puts("lunar phase summary mismatch");
                ++failures;
            }
            std::string expected_phases;
            for (std::size_t index = 0;
                 index < domain->size(); ++index) {
                const auto& event = (*domain)[index];
                const std::string expected =
                    std::string{qizheng::western::
                                    lunar_phase_name(
                                        event.kind)} +
                    " " + time_text(event.jd_tdb) +
                    " UT1";
                if (view->phases[index] != expected) {
                    std::fprintf(
                        stderr,
                        "lunar phase text mismatch %zu\n",
                        index);
                    ++failures;
                }
                if (index != 0) {
                    expected_phases += " · ";
                }
                expected_phases += expected;
            }
            if (view->phases_text != expected_phases) {
                std::puts(
                    "lunar phases join mismatch");
                ++failures;
            }
        }
        if (qizheng::app::
                make_western_lunar_phase_view_model(
                    provider, start, start)) {
            std::puts(
                "lunar phase view accepted empty range");
            ++failures;
        }
    }
    {
        const double jd =
            western_view->chart.request.jd_tdb;
        const auto domain =
            qizheng::western::moon_illumination(
                provider, jd);
        const auto view =
            qizheng::app::
                make_western_moon_illumination_view_model(
                    provider, jd);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto fixed1 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.1f", value);
            return std::string{buffer};
        };
        if (!domain || !view) {
            std::fprintf(
                stderr, "moon illumination view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!domain
                           ? domain.error().c_str()
                           : "mismatch"));
            ++failures;
        } else {
            const std::string phase_label =
                domain->waxing ? "盈月"
                               : "亏月或朔望";
            const std::string expected_summary =
                "照亮 " +
                fixed3(domain->illuminated_fraction) +
                " · 相位角 " +
                fixed3(domain->phase_angle_deg) +
                "° · " + phase_label;
            if (view->summary != expected_summary ||
                !near(view->elongation_deg,
                      domain->elongation_deg, 0.0) ||
                !near(view->phase_angle_deg,
                      domain->phase_angle_deg, 0.0) ||
                !near(view->illuminated_fraction,
                      domain->illuminated_fraction, 0.0) ||
                !near(view->moon_distance_km,
                      domain->moon_distance_km, 0.0) ||
                !near(view->sun_distance_km,
                      domain->sun_distance_km, 0.0) ||
                view->waxing != domain->waxing ||
                view->rows.size() != 6) {
                std::puts(
                    "moon illumination view mismatch");
                ++failures;
            }
            const std::array<std::string, 6>
                expected_labels = {
                    "视黄经差", "相位角", "照亮比例",
                    "月地距离", "日地距离", "盈亏"};
            const std::array<std::string, 6>
                expected_values = {
                    fixed3(domain->elongation_deg) + "°",
                    fixed3(domain->phase_angle_deg) + "°",
                    fixed3(domain->illuminated_fraction),
                    fixed1(domain->moon_distance_km) +
                        " km",
                    fixed1(domain->sun_distance_km) +
                        " km",
                    phase_label};
            std::string expected_rows_text;
            for (std::size_t index = 0;
                 index < expected_labels.size();
                 ++index) {
                if (view->rows[index].label !=
                        expected_labels[index] ||
                    view->rows[index].value !=
                        expected_values[index]) {
                    std::fprintf(
                        stderr,
                        "moon illumination row %zu "
                        "mismatch\n",
                        index);
                    ++failures;
                }
                if (index != 0) {
                    expected_rows_text += " · ";
                }
                expected_rows_text +=
                    expected_labels[index] + " " +
                    expected_values[index];
            }
            if (view->rows_text != expected_rows_text) {
                std::puts(
                    "moon illumination rows join "
                    "mismatch");
                ++failures;
            }
        }
        if (qizheng::app::
                make_western_moon_illumination_view_model(
                    provider, std::nan(""))) {
            std::puts(
                "moon illumination view accepted "
                "non-finite TDB");
            ++failures;
        }
    }
    {
        StubProvider eclipse_stub;
        eclipse_stub.sun_distance_km = 149597870.7;
        eclipse_stub.moon_distance_km = 384400.0;
        eclipse_stub.moon_latitude_deg = 0.2;
        const double jd =
            western_view->chart.request.jd_tdb;
        const auto state =
            qizheng::western::lunar_eclipse_state(
                eclipse_stub, jd);
        const auto domain_events =
            qizheng::western::find_lunar_eclipses(
                eclipse_stub, jd - 180.0, jd + 180.0);
        const auto view =
            qizheng::app::
                make_western_lunar_eclipse_view_model(
                    eclipse_stub, jd);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto time_text = [](double jd_tdb) {
            const auto ut1 =
                qizheng::ut1_jd_from_tdb(jd_tdb);
            if (!ut1) {
                return std::string{};
            }
            const auto civil =
                qizheng::civil_from_ut1_jd(*ut1);
            if (!civil) {
                return std::string{};
            }
            return qizheng::app::format_civil_time(
                *civil);
        };
        if (!state || !domain_events || !view) {
            std::fprintf(
                stderr, "lunar eclipse view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!state
                           ? state.error().c_str()
                           : (!domain_events
                                  ? domain_events.error().c_str()
                                  : "mismatch")));
            ++failures;
        } else {
            const std::string kind_label{
                qizheng::western::
                    lunar_eclipse_name(state->kind)};
            const std::string expected_summary =
                "当前 " + kind_label +
                " · 前后 180 天 " +
                std::to_string(domain_events->size()) +
                " 次月食";
            if (view->kind != state->kind ||
                !near(view->separation_deg,
                      state->separation_deg, 0.0) ||
                !near(view->umbral_radius_deg,
                      state->umbral_radius_deg, 0.0) ||
                !near(view->penumbral_radius_deg,
                      state->penumbral_radius_deg, 0.0) ||
                !near(view->moon_radius_deg,
                      state->moon_radius_deg, 0.0) ||
                !near(view->umbral_magnitude,
                      state->umbral_magnitude, 0.0) ||
                !near(view->penumbral_magnitude,
                      state->penumbral_magnitude, 0.0) ||
                view->summary != expected_summary ||
                view->rows.size() != 7) {
                std::puts(
                    "lunar eclipse view mismatch");
                ++failures;
            }
            const std::array<std::string, 7>
                expected_labels = {
                    "类型", "轴距", "本影角半径",
                    "半影角半径", "月球角半径",
                    "本影食分", "半影食分"};
            const std::array<std::string, 7>
                expected_values = {
                    kind_label,
                    fixed3(state->separation_deg) + "°",
                    fixed3(state->umbral_radius_deg) + "°",
                    fixed3(state->penumbral_radius_deg) +
                        "°",
                    fixed3(state->moon_radius_deg) + "°",
                    fixed3(state->umbral_magnitude),
                    fixed3(state->penumbral_magnitude)};
            std::string expected_rows_text;
            for (std::size_t index = 0;
                 index < expected_labels.size();
                 ++index) {
                if (view->rows[index].label !=
                        expected_labels[index] ||
                    view->rows[index].value !=
                        expected_values[index]) {
                    std::fprintf(
                        stderr,
                        "lunar eclipse row %zu mismatch\n",
                        index);
                    ++failures;
                }
                if (index != 0) {
                    expected_rows_text += " · ";
                }
                expected_rows_text +=
                    expected_labels[index] + " " +
                    expected_values[index];
            }
            if (view->rows_text != expected_rows_text) {
                std::puts(
                    "lunar eclipse rows join mismatch");
                ++failures;
            }
            if (view->events.size() !=
                domain_events->size()) {
                std::puts(
                    "lunar eclipse event count mismatch");
                ++failures;
            }
            std::string expected_events_text;
            for (std::size_t index = 0;
                 index < domain_events->size() &&
                 index < view->events.size();
                 ++index) {
                const auto& event = (*domain_events)[index];
                const std::string expected =
                    std::string{qizheng::western::
                                    lunar_eclipse_name(
                                        event.kind)} +
                    " " + time_text(event.maximum_jd_tdb) +
                    " UT1 · 本影食分 " +
                    fixed3(event.umbral_magnitude) +
                    " · 半影食分 " +
                    fixed3(event.penumbral_magnitude);
                if (view->events[index] != expected) {
                    std::fprintf(
                        stderr,
                        "lunar eclipse event %zu mismatch\n",
                        index);
                    ++failures;
                }
                if (index != 0) {
                    expected_events_text += " · ";
                }
                expected_events_text += expected;
            }
            if (view->events_text != expected_events_text) {
                std::puts(
                    "lunar eclipse events join mismatch");
                ++failures;
            }
            if (view->contact_events.size() !=
                domain_events->size()) {
                std::puts(
                    "lunar eclipse contact count mismatch");
                ++failures;
            }
            std::string expected_contact_events_text;
            for (std::size_t index = 0;
                 index < domain_events->size() &&
                 index < view->contact_events.size();
                 ++index) {
                const auto& event = (*domain_events)[index];
                const auto contacts =
                    qizheng::western::
                        lunar_eclipse_contacts(
                            eclipse_stub,
                            event.maximum_jd_tdb);
                if (!contacts) {
                    std::fprintf(
                        stderr,
                        "lunar eclipse contact test: %s\n",
                        contacts.error().c_str());
                    ++failures;
                    continue;
                }
                std::string expected =
                    std::string{qizheng::western::
                                    lunar_eclipse_name(
                                        event.kind)} +
                    " " + time_text(event.maximum_jd_tdb) +
                    " UT1";
                const auto append_contact =
                    [&](const char* label,
                        const auto& jd) {
                        if (!jd) {
                            return;
                        }
                        expected += " · ";
                        expected += label;
                        expected += " ";
                        expected += time_text(*jd);
                        expected += " UT1";
                    };
                append_contact("P1", contacts->p1_jd_tdb);
                append_contact("U1", contacts->u1_jd_tdb);
                append_contact("U2", contacts->u2_jd_tdb);
                append_contact("U3", contacts->u3_jd_tdb);
                append_contact("U4", contacts->u4_jd_tdb);
                append_contact("P4", contacts->p4_jd_tdb);
                if (view->contact_events[index] !=
                    expected) {
                    std::fprintf(
                        stderr,
                        "lunar eclipse contact %zu "
                        "mismatch\n",
                        index);
                    ++failures;
                }
                if (index != 0) {
                    expected_contact_events_text += " · ";
                }
                expected_contact_events_text += expected;
            }
            if (view->contact_events_text !=
                expected_contact_events_text) {
                std::puts(
                    "lunar eclipse contact events join "
                    "mismatch");
                ++failures;
            }
        }
        StubProvider eclipse_full(172.22104337362154);
        eclipse_full.sun_distance_km = 149597870.7;
        eclipse_full.moon_distance_km = 384400.0;
        eclipse_full.moon_latitude_deg = 0.2;
        const auto full_view =
            qizheng::app::
                make_western_lunar_eclipse_view_model(
                    eclipse_full, jd);
        if (!full_view ||
            full_view->kind !=
                qizheng::western::LunarEclipseKind::Total ||
            !(full_view->umbral_magnitude > 1.0) ||
            full_view->summary.rfind(
                "当前 月全食 · 前后 180 天 ", 0) != 0 ||
            full_view->rows[0].value != "月全食" ||
            full_view->contact_events.size() !=
                full_view->events.size()) {
            std::puts(
                "lunar eclipse current total view "
                "mismatch");
            ++failures;
        }
        if (qizheng::app::
                make_western_lunar_eclipse_view_model(
                    eclipse_stub, std::nan(""))) {
            std::puts(
                "lunar eclipse view accepted "
                "non-finite TDB");
            ++failures;
        }
    }
    {
        using qizheng::western::SolarEclipseKind;

        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto fixed1 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.1f", value);
            return std::string{buffer};
        };
        const auto time_text = [](double jd_tdb) {
            const auto ut1 =
                qizheng::ut1_jd_from_tdb(jd_tdb);
            if (!ut1) {
                return std::string{};
            }
            const auto civil =
                qizheng::civil_from_ut1_jd(*ut1);
            if (!civil) {
                return std::string{};
            }
            return qizheng::app::format_civil_time(*civil);
        };
        const double jd =
            western_view->chart.request.jd_tdb;
        const double moon_shift =
            238.92189723742902 -
            246.70085386380748;
        StubProvider solar_stub(moon_shift);
        solar_stub.sun_distance_km = 149597870.7;
        solar_stub.moon_distance_km = 384400.0;
        solar_stub.moon_latitude_deg = 0.2;
        const auto state =
            qizheng::western::solar_eclipse_state(
                solar_stub, jd);
        const auto domain_events =
            qizheng::western::find_solar_eclipses(
                solar_stub, jd - 180.0, jd + 180.0);
        const auto view =
            qizheng::app::
                make_western_solar_eclipse_view_model(
                    solar_stub, jd);
        if (!state || !domain_events || !view) {
            std::fprintf(
                stderr, "solar eclipse view: %s\n",
                !state
                    ? state.error().c_str()
                    : (!domain_events
                           ? domain_events.error().c_str()
                           : view.error().c_str()));
            ++failures;
        } else {
            if (state->kind !=
                    SolarEclipseKind::Annular ||
                view->kind != state->kind ||
                view->separation_deg !=
                    state->separation_deg ||
                view->sun_radius_deg !=
                    state->sun_radius_deg ||
                view->moon_radius_deg !=
                    state->moon_radius_deg ||
                view->gamma != state->gamma ||
                view->axis_distance_km !=
                    state->axis_distance_km ||
                view->umbral_radius_km !=
                    state->umbral_radius_km ||
                view->penumbral_radius_km !=
                    state->penumbral_radius_km) {
                std::puts(
                    "solar eclipse view mismatch");
                ++failures;
            }
            const std::string kind_text{
                qizheng::western::
                    solar_eclipse_name(state->kind)};
            const std::array<std::string, 8>
                expected_labels = {
                    "类型", "日月角距", "太阳角半径",
                    "月球角半径", "gamma", "影轴距",
                    "本影半径", "半影半径",
                };
            const std::array<std::string, 8>
                expected_values = {
                    kind_text,
                    fixed3(state->separation_deg) + "°",
                    fixed3(state->sun_radius_deg) + "°",
                    fixed3(state->moon_radius_deg) + "°",
                    fixed3(state->gamma),
                    fixed1(state->axis_distance_km) +
                        " km",
                    fixed1(state->umbral_radius_km) +
                        " km",
                    fixed1(state->penumbral_radius_km) +
                        " km",
                };
            if (view->rows.size() != 8) {
                std::puts(
                    "solar eclipse row count mismatch");
                ++failures;
            }
            std::string expected_rows_text;
            for (std::size_t index = 0;
                 index < 8; ++index) {
                if (view->rows[index].label !=
                        expected_labels[index] ||
                    view->rows[index].value !=
                        expected_values[index]) {
                    std::fprintf(
                        stderr,
                        "solar eclipse row %zu mismatch\n",
                        index);
                    ++failures;
                }
                if (index != 0) {
                    expected_rows_text += " · ";
                }
                expected_rows_text +=
                    expected_labels[index] + " " +
                    expected_values[index];
            }
            if (view->rows_text !=
                expected_rows_text) {
                std::puts(
                    "solar eclipse rows join mismatch");
                ++failures;
            }
            if (view->summary !=
                "当前 " + kind_text +
                    " · 前后 180 天 " +
                    std::to_string(
                        domain_events->size()) +
                    " 次日食") {
                std::puts(
                    "solar eclipse summary mismatch");
                ++failures;
            }
            if (view->events.size() !=
                domain_events->size()) {
                std::puts(
                    "solar eclipse event count mismatch");
                ++failures;
            }
            std::string expected_events_text;
            for (std::size_t index = 0;
                 index < domain_events->size();
                 ++index) {
                const auto& event =
                    (*domain_events)[index];
                const std::string expected_event =
                    std::string{
                        qizheng::western::
                            solar_eclipse_name(event.kind)} +
                    " " +
                    time_text(event.maximum_jd_tdb) +
                    " UT1 · gamma " +
                    fixed3(event.gamma) +
                    " · 轴距 " +
                    fixed1(event.axis_distance_km) +
                    " km";
                if (index >= view->events.size() ||
                    view->events[index] !=
                        expected_event) {
                    std::fprintf(
                        stderr,
                        "solar eclipse event %zu mismatch\n",
                        index);
                    ++failures;
                }
                if (index != 0) {
                    expected_events_text += " · ";
                }
                expected_events_text +=
                    expected_event;
            }
            if (view->events_text !=
                expected_events_text) {
                std::puts(
                    "solar eclipse events join mismatch");
                ++failures;
            }
        }
        StubProvider solar_total(moon_shift);
        solar_total.sun_distance_km = 149597870.7;
        solar_total.moon_distance_km = 360000.0;
        solar_total.moon_latitude_deg = 0.0;
        const auto total_view =
            qizheng::app::
                make_western_solar_eclipse_view_model(
                    solar_total, jd);
        if (!total_view ||
            total_view->kind !=
                SolarEclipseKind::Total ||
            total_view->rows[0].value != "日全食" ||
            !(total_view->umbral_radius_km > 0.0)) {
            std::puts(
                "solar eclipse current total view "
                "mismatch");
            ++failures;
        }
        StubProvider solar_none(moon_shift);
        solar_none.sun_distance_km = 149597870.7;
        solar_none.moon_distance_km = 360000.0;
        solar_none.moon_latitude_deg = 2.0;
        const auto none_view =
            qizheng::app::
                make_western_solar_eclipse_view_model(
                    solar_none, jd);
        if (!none_view ||
            none_view->kind !=
                SolarEclipseKind::None ||
            none_view->summary !=
                "当前 无日食 · 前后 180 天 0 次日食" ||
            !none_view->events.empty() ||
            !none_view->events_text.empty()) {
            std::puts(
                "solar eclipse none view mismatch");
            ++failures;
        }
        if (qizheng::app::
                make_western_solar_eclipse_view_model(
                    solar_stub, std::nan(""))) {
            std::puts(
                "solar eclipse view accepted "
                "non-finite TDB");
            ++failures;
        }
    }
    {
        using qizheng::western::SolarEclipseKind;

        const auto fixed1 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.1f", value);
            return std::string{buffer};
        };
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto time_text = [](double jd_tdb) {
            const auto ut1 =
                qizheng::ut1_jd_from_tdb(jd_tdb);
            if (!ut1) {
                return std::string{};
            }
            const auto civil =
                qizheng::civil_from_ut1_jd(*ut1);
            if (!civil) {
                return std::string{};
            }
            return qizheng::app::format_civil_time(*civil);
        };
        const double jd =
            western_view->chart.request.jd_tdb;
        const qizheng::GeoLocation location{39.9042,
                                            116.4074};
        StubProvider lunar_stub;
        lunar_stub.sun_distance_km = 149597870.7;
        lunar_stub.moon_distance_km = 384400.0;
        lunar_stub.moon_latitude_deg = 0.2;
        const auto lunar_events =
            qizheng::western::find_lunar_eclipses(
                lunar_stub, jd - 180.0, jd + 180.0);
        const auto lunar_local =
            qizheng::app::
                make_western_lunar_eclipse_view_model(
                    lunar_stub, jd, location);
        const auto lunar_plain =
            qizheng::app::
                make_western_lunar_eclipse_view_model(
                    lunar_stub, jd);
        if (!lunar_events || !lunar_local ||
            !lunar_plain) {
            std::fprintf(
                stderr,
                "lunar eclipse localized view: %s\n",
                !lunar_events
                    ? lunar_events.error().c_str()
                    : (!lunar_local
                           ? lunar_local.error().c_str()
                           : lunar_plain.error().c_str()));
            ++failures;
        } else {
            bool valid =
                lunar_plain->visibility_events.empty() &&
                lunar_plain->visibility_events_text
                    .empty() &&
                lunar_local->visibility_events.size() ==
                    lunar_events->size();
            std::string expected_text;
            for (std::size_t index = 0;
                 index < lunar_events->size() &&
                 index < lunar_local->visibility_events
                             .size();
                 ++index) {
                const auto& event =
                    (*lunar_events)[index];
                const auto visibility =
                    qizheng::western::
                        lunar_eclipse_visibility(
                            lunar_stub,
                            event.maximum_jd_tdb,
                            location);
                if (!visibility) {
                    valid = false;
                    break;
                }
                const std::string text =
                    std::string{
                        qizheng::western::
                            lunar_eclipse_name(
                                event.kind)} +
                    " " +
                    time_text(event.maximum_jd_tdb) +
                    " UT1 · 最大食高度 " +
                    fixed1(
                        visibility->maximum_altitude_deg) +
                    "° · " +
                    (visibility->visible_during_eclipse
                         ? "本地可见"
                         : "本地不可见");
                if (lunar_local->visibility_events[index] !=
                    text) {
                    valid = false;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += text;
            }
            if (lunar_local->visibility_events_text !=
                expected_text) {
                valid = false;
            }
            if (!valid) {
                std::puts(
                    "lunar eclipse localized view "
                    "mismatch");
                ++failures;
            }
        }
        const double moon_shift =
            238.92189723742902 -
            246.70085386380748;
        StubProvider solar_stub(moon_shift);
        solar_stub.sun_distance_km = 149597870.7;
        solar_stub.moon_distance_km = 384400.0;
        solar_stub.moon_latitude_deg = 0.2;
        const auto solar_events =
            qizheng::western::find_solar_eclipses(
                solar_stub, jd - 180.0, jd + 180.0);
        const auto solar_local =
            qizheng::app::
                make_western_solar_eclipse_view_model(
                    solar_stub, jd, location);
        const auto solar_plain =
            qizheng::app::
                make_western_solar_eclipse_view_model(
                    solar_stub, jd);
        if (!solar_events || !solar_local ||
            !solar_plain) {
            std::fprintf(
                stderr,
                "solar eclipse localized view: %s\n",
                !solar_events
                    ? solar_events.error().c_str()
                    : (!solar_local
                           ? solar_local.error().c_str()
                           : solar_plain.error().c_str()));
            ++failures;
        } else {
            bool valid =
                solar_plain->local_events.empty() &&
                solar_plain->local_events_text.empty() &&
                solar_local->local_events.size() ==
                    solar_events->size();
            std::string expected_text;
            for (std::size_t index = 0;
                 index < solar_events->size() &&
                 index < solar_local->local_events
                             .size();
                 ++index) {
                const auto& event =
                    (*solar_events)[index];
                const auto local =
                    qizheng::western::
                        solar_eclipse_local_circumstances(
                            solar_stub,
                            event.maximum_jd_tdb,
                            location);
                if (!local) {
                    valid = false;
                    break;
                }
                std::string text =
                    std::string{
                        qizheng::western::
                            solar_eclipse_name(
                                event.kind)} +
                    " " +
                    time_text(event.maximum_jd_tdb) +
                    " UT1";
                if (local->kind ==
                    SolarEclipseKind::None) {
                    text += " · 本地 无日食";
                } else {
                    text += " · 本地 ";
                    text += std::string{
                        qizheng::western::
                            solar_eclipse_name(
                                local->kind)};
                    text += " " +
                            time_text(
                                local->maximum_jd_tdb) +
                            " UT1 · 食分 " +
                            fixed3(local->magnitude) +
                            " · 遮掩率 " +
                            fixed1(local->obscuration *
                                   100.0) +
                            "% · 太阳高度 " +
                            fixed1(
                                local->sun_altitude_deg) +
                            "° · " +
                            (local->visible_during_eclipse
                                 ? "本地可见"
                                 : "本地不可见");
                }
                if (solar_local->local_events[index] !=
                    text) {
                    valid = false;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += text;
            }
            if (solar_local->local_events_text !=
                expected_text) {
                valid = false;
            }
            std::string expected_contacts;
            for (std::size_t index = 0;
                 index < solar_events->size();
                 ++index) {
                const auto& event =
                    (*solar_events)[index];
                const auto contacts =
                    qizheng::western::
                        solar_eclipse_contacts(
                            solar_stub,
                            event.maximum_jd_tdb);
                if (!contacts) {
                    valid = false;
                    break;
                }
                std::string contact_text =
                    std::string{
                        qizheng::western::
                            solar_eclipse_name(
                                event.kind)} +
                    " " +
                    time_text(event.maximum_jd_tdb) +
                    " UT1";
                const auto append =
                    [&](const char* label,
                        const std::optional<double>& jd) {
                        if (!jd) {
                            return;
                        }
                        contact_text += " · ";
                        contact_text += label;
                        contact_text += " ";
                        contact_text += time_text(*jd);
                        contact_text += " UT1";
                    };
                append("P1", contacts->p1_jd_tdb);
                append("U1", contacts->u1_jd_tdb);
                append("U4", contacts->u4_jd_tdb);
                append("P4", contacts->p4_jd_tdb);
                if (index >=
                        solar_plain->contact_events
                            .size() ||
                    index >=
                        solar_local->contact_events
                            .size() ||
                    solar_plain->contact_events[index] !=
                        contact_text ||
                    solar_local->contact_events[index] !=
                        contact_text) {
                    valid = false;
                }
                if (index != 0) {
                    expected_contacts += " · ";
                }
                expected_contacts += contact_text;
            }
            if (solar_plain->contact_events.size() !=
                    solar_events->size() ||
                solar_local->contact_events.size() !=
                    solar_events->size() ||
                solar_plain->contact_events_text !=
                    expected_contacts ||
                solar_local->contact_events_text !=
                    expected_contacts) {
                valid = false;
            }
            if (!valid) {
                std::puts(
                    "solar eclipse localized view "
                    "mismatch");
                ++failures;
            }
        }
    }
    {
        using qizheng::western::LunarEclipseOptions;
        using qizheng::western::LunarEclipseShadowModel;

        const auto fixed1 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.1f", value);
            return std::string{buffer};
        };
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto time_text = [](double jd_tdb) {
            const auto ut1 =
                qizheng::ut1_jd_from_tdb(jd_tdb);
            if (!ut1) {
                return std::string{};
            }
            const auto civil =
                qizheng::civil_from_ut1_jd(*ut1);
            if (!civil) {
                return std::string{};
            }
            return qizheng::app::format_civil_time(*civil);
        };
        const LunarEclipseOptions danjon{
            LunarEclipseShadowModel::Danjon};
        StubProvider stub;
        stub.sun_distance_km = 149597870.7;
        stub.moon_distance_km = 384400.0;
        stub.moon_latitude_deg = 0.2;
        const double jd =
            western_view->chart.request.jd_tdb;
        const qizheng::GeoLocation location{39.9042,
                                            116.4074};
        const auto geometric_events =
            qizheng::western::find_lunar_eclipses(
                stub, jd - 180.0, jd + 180.0);
        const auto danjon_events =
            qizheng::western::find_lunar_eclipses(
                stub, jd - 180.0, jd + 180.0, danjon);
        const auto geometric_view =
            qizheng::app::
                make_western_lunar_eclipse_view_model(
                    stub, jd, location);
        const auto danjon_view =
            qizheng::app::
                make_western_lunar_eclipse_view_model(
                    stub, jd, location, danjon);
        const auto state =
            qizheng::western::lunar_eclipse_state(
                stub, jd, danjon);
        const auto geometric_state =
            qizheng::western::lunar_eclipse_state(
                stub, jd);
        if (!geometric_events || !danjon_events ||
            !geometric_view || !danjon_view || !state ||
            !geometric_state) {
            std::fprintf(
                stderr, "lunar eclipse danjon view: %s\n",
                !geometric_events
                    ? geometric_events.error().c_str()
                    : (!danjon_events
                           ? danjon_events.error().c_str()
                           : (!danjon_view
                                  ? danjon_view.error().c_str()
                                  : "state mismatch")));
            ++failures;
        } else {
            bool valid =
                danjon_view->kind == state->kind &&
                near(danjon_view->umbral_magnitude,
                     state->umbral_magnitude, 1e-12) &&
                near(danjon_view->penumbral_magnitude,
                     state->penumbral_magnitude,
                     1e-12) &&
                geometric_view->kind ==
                    geometric_state->kind &&
                near(geometric_view->umbral_magnitude,
                     geometric_state->umbral_magnitude,
                     1e-12) &&
                danjon_events->size() ==
                    geometric_events->size() &&
                danjon_view->events.size() ==
                    danjon_events->size() &&
                danjon_view->contact_events.size() ==
                    danjon_events->size() &&
                danjon_view->visibility_events.size() ==
                    danjon_events->size() &&
                geometric_view->events.size() ==
                    geometric_events->size();
            if (!valid) {
                std::puts(
                    "lunar eclipse danjon view basics "
                    "mismatch");
                ++failures;
            }
            if (!danjon_events->empty() &&
                !geometric_events->empty()) {
                if (!(danjon_events->front()
                          .umbral_magnitude >
                      geometric_events->front()
                          .umbral_magnitude) ||
                    danjon_view->events.front() ==
                        geometric_view->events.front()) {
                    std::puts(
                        "lunar eclipse danjon view "
                        "not distinct from geometric");
                    ++failures;
                }
            }
            std::string expected_events;
            std::string expected_contacts;
            std::string expected_visibility;
            for (std::size_t index = 0;
                 index < danjon_events->size();
                 ++index) {
                const auto& event =
                    (*danjon_events)[index];
                const std::string name{
                    qizheng::western::
                        lunar_eclipse_name(event.kind)};
                const std::string time =
                    time_text(event.maximum_jd_tdb);
                const std::string event_text =
                    name + " " + time +
                    " UT1 · 本影食分 " +
                    fixed3(event.umbral_magnitude) +
                    " · 半影食分 " +
                    fixed3(event.penumbral_magnitude);
                if (index < danjon_view->events.size() &&
                    danjon_view->events[index] !=
                        event_text) {
                    valid = false;
                }
                const auto contacts =
                    qizheng::western::
                        lunar_eclipse_contacts(
                            stub, event.maximum_jd_tdb,
                            danjon);
                if (!contacts) {
                    valid = false;
                    break;
                }
                std::string contact_text =
                    name + " " + time + " UT1";
                const auto append_contact =
                    [&](const char* label,
                        const std::optional<double>& contact_jd) {
                        if (!contact_jd) {
                            return;
                        }
                        contact_text += " · ";
                        contact_text += label;
                        contact_text += " ";
                        contact_text +=
                            time_text(*contact_jd);
                        contact_text += " UT1";
                    };
                append_contact("P1", contacts->p1_jd_tdb);
                append_contact("U1", contacts->u1_jd_tdb);
                append_contact("U2", contacts->u2_jd_tdb);
                append_contact("U3", contacts->u3_jd_tdb);
                append_contact("U4", contacts->u4_jd_tdb);
                append_contact("P4", contacts->p4_jd_tdb);
                if (index <
                        danjon_view->contact_events.size() &&
                    danjon_view->contact_events[index] !=
                        contact_text) {
                    valid = false;
                }
                const auto visibility =
                    qizheng::western::
                        lunar_eclipse_visibility(
                            stub, event.maximum_jd_tdb,
                            location, danjon);
                if (!visibility) {
                    valid = false;
                    break;
                }
                const std::string visibility_text =
                    name + " " + time +
                    " UT1 · 最大食高度 " +
                    fixed1(
                        visibility->maximum_altitude_deg) +
                    "° · " +
                    (visibility->visible_during_eclipse
                         ? "本地可见"
                         : "本地不可见");
                if (index <
                        danjon_view->visibility_events
                            .size() &&
                    danjon_view->visibility_events[index] !=
                        visibility_text) {
                    valid = false;
                }
                if (index != 0) {
                    expected_events += " · ";
                    expected_contacts += " · ";
                    expected_visibility += " · ";
                }
                expected_events += event_text;
                expected_contacts += contact_text;
                expected_visibility += visibility_text;
            }
            const std::string kind_name{
                qizheng::western::
                    lunar_eclipse_name(state->kind)};
            if (danjon_view->events_text !=
                    expected_events ||
                danjon_view->contact_events_text !=
                    expected_contacts ||
                danjon_view->visibility_events_text !=
                    expected_visibility ||
                danjon_view->summary !=
                    "当前 " + kind_name +
                        " · 前后 180 天 " +
                        std::to_string(
                            danjon_events->size()) +
                        " 次月食") {
                valid = false;
            }
            const std::array<std::string, 7>
                expected_rows = {
                    kind_name,
                    fixed3(state->separation_deg) + "°",
                    fixed3(state->umbral_radius_deg) + "°",
                    fixed3(state->penumbral_radius_deg) + "°",
                    fixed3(state->moon_radius_deg) + "°",
                    fixed3(state->umbral_magnitude),
                    fixed3(state->penumbral_magnitude),
                };
            for (std::size_t index = 0;
                 index < expected_rows.size(); ++index) {
                if (danjon_view->rows[index].value !=
                    expected_rows[index]) {
                    valid = false;
                }
            }
            if (!valid) {
                std::puts(
                    "lunar eclipse danjon view mismatch");
                ++failures;
            }
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto& location = chart.request.location;
        const double target = chart.request.jd_tdb;
        const double start = target - 0.5;
        const double end = target + 0.5;
        const qizheng::western::RiseSetOptions rise_options{
            .rise_altitude_deg = -0.5667};
        const auto view =
            qizheng::app::
                make_western_rise_set_view_model(
                    provider, start, end, location,
                    rise_options);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto time_text = [](double jd_tdb) {
            const auto ut1 =
                qizheng::ut1_jd_from_tdb(jd_tdb);
            if (!ut1) {
                return std::string{};
            }
            const auto civil =
                qizheng::civil_from_ut1_jd(*ut1);
            if (!civil) {
                return std::string{};
            }
            return qizheng::app::format_civil_time(*civil);
        };
        const auto kind_text =
            [](qizheng::western::RiseSetEventKind kind)
            -> std::string_view {
            switch (kind) {
                case qizheng::western::RiseSetEventKind::Rise:
                    return "升起";
                case qizheng::western::RiseSetEventKind::Set:
                    return "落下";
                case qizheng::western::
                    RiseSetEventKind::UpperTransit:
                    return "上中天";
                case qizheng::western::
                    RiseSetEventKind::LowerTransit:
                    return "下中天";
            }
            return {};
        };
        if (!view || view->events.empty()) {
            std::fprintf(stderr, "rise set view: %s\n",
                         !view ? view.error().c_str()
                               : "empty events");
            ++failures;
        } else {
            const auto body_text =
                [&](qizheng::Body body) {
                    for (const auto& row :
                         western_view->bodies) {
                        if (row.body == body) {
                            return row.name;
                        }
                    }
                    return std::string{};
                };
            std::vector<std::string> expected_events;
            for (const auto body :
                 qizheng::western::kBodyOrder) {
                const auto set =
                    qizheng::western::rise_set_events(
                        provider, body, start, end,
                        location, rise_options);
                if (!set) {
                    std::fprintf(
                        stderr, "rise set domain: %s\n",
                        set.error().c_str());
                    ++failures;
                    continue;
                }
                const std::string name =
                    body_text(body);
                for (const auto& event :
                     set->events) {
                    expected_events.push_back(
                        name + " " +
                        std::string{kind_text(
                            event.kind)} +
                        " " + time_text(event.jd_tdb) +
                        " UT1");
                }
            }
            if (view->events != expected_events) {
                std::puts("rise set events mismatch");
                ++failures;
            }
            const std::string expected_summary =
                "地点 纬度 " +
                fixed3(location.latitude_deg) +
                "° 经度 " +
                fixed3(location.longitude_deg) +
                "° · 窗口 " + time_text(start) + "–" +
                time_text(end) + " UT1 · " +
                std::to_string(
                    qizheng::western::kBodyOrder.size()) +
                " 星体 · " +
                std::to_string(
                    expected_events.size()) +
                " 条升落中天事件";
            if (view->summary != expected_summary) {
                std::puts("rise set summary mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected_events.size();
                 ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected_events[index];
            }
            if (view->events_text != expected_text) {
                std::puts("rise set join mismatch");
                ++failures;
            }
        }
        if (qizheng::app::
                make_western_rise_set_view_model(
                    provider, start, start, location,
                    rise_options)) {
            std::puts(
                "rise set view accepted empty range");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto& location = chart.request.location;
        const double target = chart.request.jd_tdb;
        const double start = target - 0.5;
        const double end = target + 0.5;
        const auto view =
            qizheng::app::
                make_western_fixed_star_rise_set_view_model(
                    provider, start, end, location);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto time_text = [](double jd_tdb) {
            const auto ut1 =
                qizheng::ut1_jd_from_tdb(jd_tdb);
            if (!ut1) {
                return std::string{};
            }
            const auto civil =
                qizheng::civil_from_ut1_jd(*ut1);
            if (!civil) {
                return std::string{};
            }
            return qizheng::app::format_civil_time(*civil);
        };
        const auto kind_text =
            [](qizheng::western::RiseSetEventKind kind)
            -> std::string_view {
            switch (kind) {
                case qizheng::western::RiseSetEventKind::Rise:
                    return "升起";
                case qizheng::western::RiseSetEventKind::Set:
                    return "落下";
                case qizheng::western::
                    RiseSetEventKind::UpperTransit:
                    return "上中天";
                case qizheng::western::
                    RiseSetEventKind::LowerTransit:
                    return "下中天";
            }
            return {};
        };
        if (!view || view->events.empty()) {
            std::fprintf(
                stderr,
                "fixed star rise set view: %s\n",
                !view ? view.error().c_str()
                      : "empty events");
            ++failures;
        } else {
            std::vector<std::string> expected_events;
            for (std::size_t index = 0;
                 index < qizheng::western::kFixedStarCount;
                 ++index) {
                const auto star =
                    static_cast<qizheng::western::FixedStar>(
                        index);
                const auto set =
                    qizheng::western::
                        fixed_star_rise_set_events(
                            provider, star, start, end,
                            location);
                if (!set) {
                    std::fprintf(
                        stderr,
                        "fixed star rise set domain: %s\n",
                        set.error().c_str());
                    ++failures;
                    continue;
                }
                const std::string name{
                    qizheng::western::fixed_star_name(
                        star)};
                for (const auto& event :
                     set->events) {
                    expected_events.push_back(
                        name + " " +
                        std::string{kind_text(
                            event.kind)} +
                        " " + time_text(event.jd_tdb) +
                        " UT1");
                }
            }
            if (view->events != expected_events) {
                std::puts(
                    "fixed star rise set events mismatch");
                ++failures;
            }
            const std::string expected_summary =
                "地点 纬度 " +
                fixed3(location.latitude_deg) +
                "° 经度 " +
                fixed3(location.longitude_deg) +
                "° · 窗口 " + time_text(start) + "–" +
                time_text(end) + " UT1 · " +
                std::to_string(
                    qizheng::western::kFixedStarCount) +
                " 颗固定恒星 · " +
                std::to_string(
                    expected_events.size()) +
                " 条升落中天事件";
            if (view->summary != expected_summary) {
                std::puts(
                    "fixed star rise set summary mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected_events.size();
                 ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected_events[index];
            }
            if (view->events_text != expected_text) {
                std::puts(
                    "fixed star rise set join mismatch");
                ++failures;
            }
        }
        if (qizheng::app::
                make_western_fixed_star_rise_set_view_model(
                    provider, start, start, location)) {
            std::puts(
                "fixed star rise set view accepted empty range");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const double target = chart.request.jd_tdb;
        const double start = target - 15.0;
        const double end = target + 15.0;
        const auto view =
            qizheng::app::
                make_western_heliacal_conjunction_view_model(
                    provider, start, end);
        const auto time_text = [](double jd_tdb) {
            const auto ut1 =
                qizheng::ut1_jd_from_tdb(jd_tdb);
            if (!ut1) {
                return std::string{};
            }
            const auto civil =
                qizheng::civil_from_ut1_jd(*ut1);
            if (!civil) {
                return std::string{};
            }
            return qizheng::app::format_civil_time(*civil);
        };
        if (!view) {
            std::fprintf(
                stderr,
                "heliacal conjunction view: %s\n",
                view.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected_events;
            for (std::size_t index = 0;
                 index < qizheng::western::kFixedStarCount;
                 ++index) {
                const auto star =
                    static_cast<qizheng::western::FixedStar>(
                        index);
                const auto set =
                    qizheng::western::heliacal_conjunctions(
                        provider, star, start, end);
                if (!set) {
                    std::fprintf(
                        stderr,
                        "heliacal conjunction domain: %s\n",
                        set.error().c_str());
                    ++failures;
                    continue;
                }
                const std::string name{
                    qizheng::western::fixed_star_name(
                        star)};
                for (const auto& event : set->events) {
                    char buffer[32];
                    std::snprintf(buffer, sizeof buffer,
                                  "%.3f",
                                  event.longitude_deg);
                    expected_events.push_back(
                        name + " 偕日合 " +
                        time_text(event.jd_tdb) +
                        " UT1 黄经 " +
                        std::string{buffer} + "°");
                }
            }
            if (view->events != expected_events) {
                std::puts(
                    "heliacal conjunction events mismatch");
                ++failures;
            }
            const std::string expected_summary =
                "窗口 " + time_text(start) + "–" +
                time_text(end) + " UT1 · " +
                std::to_string(
                    qizheng::western::kFixedStarCount) +
                " 颗固定恒星 · " +
                std::to_string(expected_events.size()) +
                " 次偕日合";
            if (view->summary != expected_summary) {
                std::puts(
                    "heliacal conjunction summary mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected_events.size();
                 ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected_events[index];
            }
            if (view->events_text != expected_text) {
                std::puts(
                    "heliacal conjunction join mismatch");
                ++failures;
            }
        }
        if (qizheng::app::
                make_western_heliacal_conjunction_view_model(
                    provider, start, start)) {
            std::puts(
                "heliacal conjunction view accepted empty range");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const double target = chart.request.jd_tdb;
        const double start = target - 15.0;
        const double end = target + 15.0;
        const auto view =
            qizheng::app::
                make_western_heliacal_event_view_model(
                    provider, start, end,
                    chart.request.location);
        const auto time_text = [](double jd_tdb) {
            const auto ut1 =
                qizheng::ut1_jd_from_tdb(jd_tdb);
            if (!ut1) {
                return std::string{};
            }
            const auto civil =
                qizheng::civil_from_ut1_jd(*ut1);
            if (!civil) {
                return std::string{};
            }
            return qizheng::app::format_civil_time(*civil);
        };
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!view) {
            std::fprintf(
                stderr, "heliacal event view: %s\n",
                view.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected_events;
            for (std::size_t index = 0;
                 index < qizheng::western::kFixedStarCount;
                 ++index) {
                const auto star =
                    static_cast<qizheng::western::FixedStar>(
                        index);
                const auto set =
                    qizheng::western::heliacal_events(
                        provider, star, start, end,
                        chart.request.location);
                if (!set) {
                    std::fprintf(
                        stderr,
                        "heliacal event domain: %s\n",
                        set.error().c_str());
                    ++failures;
                    continue;
                }
                const std::string name{
                    qizheng::western::fixed_star_name(
                        star)};
                for (const auto& event : set->events) {
                    const std::string kind{
                        event.kind ==
                                qizheng::western::
                                    HeliacalEventKind::
                                        HeliacalRising
                            ? "偕日升"
                            : "偕日没"};
                    expected_events.push_back(
                        name + " " + kind + " " +
                        time_text(event.jd_tdb) +
                        " UT1 太阳高度 " +
                        fixed3(event.sun_altitude_deg) +
                        "° 时角 " +
                        fixed3(event.sun_hour_angle_deg) +
                        "°");
                }
            }
            if (view->events != expected_events) {
                std::puts(
                    "heliacal event events mismatch");
                ++failures;
            }
            const std::string expected_summary =
                "地点 纬度 " +
                fixed3(
                    chart.request.location.latitude_deg) +
                "° 经度 " +
                fixed3(
                    chart.request.location.longitude_deg) +
                "° · 窗口 " + time_text(start) + "–" +
                time_text(end) + " UT1 · " +
                std::to_string(
                    qizheng::western::kFixedStarCount) +
                " 颗固定恒星 · " +
                std::to_string(expected_events.size()) +
                " 条偕日升落事件";
            if (view->summary != expected_summary) {
                std::puts(
                    "heliacal event summary mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected_events.size();
                 ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected_events[index];
            }
            if (view->events_text != expected_text) {
                std::puts(
                    "heliacal event join mismatch");
                ++failures;
            }
        }
        if (qizheng::app::
                make_western_heliacal_event_view_model(
                    provider, start, start,
                    chart.request.location)) {
            std::puts(
                "heliacal event view accepted empty range");
            ++failures;
        }
        qizheng::GeoLocation bad_location =
            chart.request.location;
        bad_location.latitude_deg = 90.0;
        if (qizheng::app::
                make_western_heliacal_event_view_model(
                    provider, start, end, bad_location)) {
            std::puts(
                "heliacal event view accepted invalid latitude");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::fixed_star_aspects(
                provider, chart);
        const auto view =
            qizheng::app::
                make_western_fixed_star_aspect_view_model(
                    provider, chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!set || !view ||
            view->aspects.size() != set->aspects.size() ||
            view->aspects.empty()) {
            std::fprintf(
                stderr, "fixed star aspect view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!set ? set.error().c_str()
                            : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            for (std::size_t index = 0;
                 index < set->aspects.size(); ++index) {
                const auto& aspect =
                    set->aspects[index];
                const std::string expected =
                    std::string{
                        qizheng::western::
                            fixed_star_name(aspect.star)} +
                    " " +
                    std::string{
                        qizheng::western::
                            aspect_name(aspect.kind)} +
                    " " +
                    std::string{
                        qizheng::western::
                            chart_point_name(aspect.point)} +
                    " 分离 " +
                    fixed3(aspect.separation_deg) +
                    "° 容许 " +
                    fixed3(aspect.orb_deg) + "°";
                if (view->aspects[index] != expected) {
                    std::fprintf(
                        stderr,
                        "fixed star aspect text mismatch %zu\n",
                        index);
                    ++failures;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->aspects_text != expected_text) {
                std::puts(
                    "fixed star aspects join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                std::to_string(
                    qizheng::western::kFixedStarCount) +
                " 颗固定恒星 · " +
                std::to_string(
                    qizheng::western::kChartPointCount) +
                " 锚点 · " +
                std::to_string(set->aspects.size()) +
                " 条黄经相位";
            if (view->summary != expected_summary) {
                std::puts(
                    "fixed star aspect summary mismatch");
                ++failures;
            }
        }
        qizheng::western::FixedStarAspectOptions bad_options;
        bad_options.aspect_orbs.conjunction_deg = -1.0;
        if (qizheng::app::
                make_western_fixed_star_aspect_view_model(
                    provider, chart, bad_options)) {
            std::puts(
                "fixed star aspect view accepted negative orb");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::fixed_star_phased_aspects(
                provider, chart);
        const auto view =
            qizheng::app::
                make_western_fixed_star_phased_aspect_view_model(
                    provider, chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto body_text =
            [&](qizheng::Body body) {
                for (const auto& row :
                     western_view->bodies) {
                    if (row.body == body) {
                        return row.name;
                    }
                }
                return std::string{};
            };
        if (!set || !view ||
            view->aspects.size() != set->aspects.size() ||
            view->aspects.empty()) {
            std::fprintf(
                stderr,
                "fixed star phased aspect view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!set ? set.error().c_str()
                            : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            for (std::size_t index = 0;
                 index < set->aspects.size(); ++index) {
                const auto& aspect =
                    set->aspects[index];
                const std::string expected =
                    std::string{
                        qizheng::western::
                            fixed_star_name(aspect.star)} +
                    " " +
                    std::string{
                        qizheng::western::
                            aspect_name(aspect.kind)} +
                    " " + body_text(aspect.body) +
                    " " +
                    std::string{
                        qizheng::western::
                            aspect_application_name(
                                aspect.application)} +
                    " 分离 " +
                    fixed3(aspect.separation_deg) +
                    "° 容许 " +
                    fixed3(aspect.orb_deg) + "°";
                if (view->aspects[index] != expected) {
                    std::fprintf(
                        stderr,
                        "fixed star phased aspect text mismatch %zu\n",
                        index);
                    ++failures;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->aspects_text != expected_text) {
                std::puts(
                    "fixed star phased aspects join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                std::to_string(
                    qizheng::western::kFixedStarCount) +
                " 颗固定恒星 · " +
                std::to_string(
                    qizheng::western::kBodyCount) +
                " 星体 · " +
                std::to_string(set->aspects.size()) +
                " 条入相出相相位";
            if (view->summary != expected_summary) {
                std::puts(
                    "fixed star phased aspect summary mismatch");
                ++failures;
            }
        }
        qizheng::western::FixedStarPhasedAspectOptions
            bad_options;
        bad_options.aspect_orbs.conjunction_deg = -1.0;
        if (qizheng::app::
                make_western_fixed_star_phased_aspect_view_model(
                    provider, chart, bad_options)) {
            std::puts(
                "fixed star phased aspect view accepted negative orb");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                primary_directions_from_fixed_stars(
                    provider, chart);
        const auto view =
            qizheng::app::
                make_western_fixed_star_angle_directions_view_model(
                    provider, chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!set || !view ||
            view->entries.size() !=
                set->directions.size() ||
            view->entries.empty()) {
            std::fprintf(
                stderr,
                "fixed star angle direction view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!set ? set.error().c_str()
                            : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            for (std::size_t index = 0;
                 index < set->directions.size();
                 ++index) {
                const auto& direction =
                    set->directions[index];
                std::string expected{
                    qizheng::western::fixed_star_name(
                        direction.star)};
                expected += "→";
                expected += std::string{
                    qizheng::western::
                        primary_direction_target_name(
                            direction.target)};
                expected += " 直接 " +
                    fixed3(direction.direct_arc_deg) +
                    "° " +
                    fixed3(direction.direct_years) +
                    " 年";
                expected += " 逆向 " +
                    fixed3(direction.converse_arc_deg) +
                    "° " +
                    fixed3(std::abs(
                        direction.converse_years)) +
                    " 年";
                if (view->entries[index] != expected) {
                    std::puts(
                        "fixed star angle direction entry mismatch");
                    ++failures;
                    break;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "fixed star angle direction join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                std::to_string(
                    qizheng::western::kFixedStarCount) +
                " 颗固定恒星 · 4 角点 · " +
                std::to_string(set->directions.size()) +
                " 条主限方向";
            if (view->summary != expected_summary) {
                std::puts(
                    "fixed star angle direction summary mismatch");
                ++failures;
            }
        }
        qizheng::western::PrimaryDirectionOptions
            bad_options;
        bad_options.arc_deg_per_year = 0.0;
        if (qizheng::app::
                make_western_fixed_star_angle_directions_view_model(
                    provider, chart, bad_options)) {
            std::puts(
                "fixed star angle direction view accepted zero rate");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                primary_directions_between_bodies_regiomontanus(
                    chart);
        const auto view =
            qizheng::app::
                make_western_regiomontanus_directions_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto body_name = [](qizheng::Body body)
            -> std::string_view {
            switch (body) {
                case qizheng::Body::Sun: return "太阳";
                case qizheng::Body::Moon: return "月亮";
                case qizheng::Body::Mercury: return "水星";
                case qizheng::Body::Venus: return "金星";
                case qizheng::Body::Mars: return "火星";
                case qizheng::Body::Jupiter: return "木星";
                case qizheng::Body::Saturn: return "土星";
                case qizheng::Body::Uranus: return "天王星";
                case qizheng::Body::Neptune: return "海王星";
                case qizheng::Body::Pluto: return "冥王星";
                case qizheng::Body::Earth: return "地球";
            }
            return {};
        };
        if (!set || !view ||
            view->entries.size() !=
                set->directions.size() ||
            view->entries.empty()) {
            std::fprintf(
                stderr,
                "regiomontanus direction view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!set ? set.error().c_str()
                            : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            for (std::size_t index = 0;
                 index < set->directions.size();
                 ++index) {
                const auto& direction =
                    set->directions[index];
                std::string expected{
                    body_name(direction.significator)};
                expected += "→";
                expected += body_name(direction.promissor);
                expected += " 直接 " +
                    fixed3(direction.direct_arc_deg) +
                    "° " +
                    fixed3(direction.direct_years) +
                    " 年";
                expected += " 逆向 " +
                    fixed3(direction.converse_arc_deg) +
                    "° " +
                    fixed3(std::abs(
                        direction.converse_years)) +
                    " 年";
                if (view->entries[index] != expected) {
                    std::puts(
                        "regiomontanus direction entry mismatch");
                    ++failures;
                    break;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "regiomontanus direction join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                "十曜 · " +
                std::to_string(set->directions.size()) +
                " 条 Regiomontanus 极球法主限弧";
            if (view->summary != expected_summary) {
                std::puts(
                    "regiomontanus direction summary mismatch");
                ++failures;
            }
        }
        qizheng::western::PrimaryDirectionOptions
            bad_options;
        bad_options.arc_deg_per_year = 0.0;
        if (qizheng::app::
                make_western_regiomontanus_directions_view_model(
                    chart, bad_options)) {
            std::puts(
                "regiomontanus direction view accepted zero rate");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                primary_directions_to_house_cusps_regiomontanus(
                    chart);
        const auto view =
            qizheng::app::
                make_western_regiomontanus_cusp_directions_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto body_name = [](qizheng::Body body)
            -> std::string_view {
            switch (body) {
                case qizheng::Body::Sun: return "太阳";
                case qizheng::Body::Moon: return "月亮";
                case qizheng::Body::Mercury: return "水星";
                case qizheng::Body::Venus: return "金星";
                case qizheng::Body::Mars: return "火星";
                case qizheng::Body::Jupiter: return "木星";
                case qizheng::Body::Saturn: return "土星";
                case qizheng::Body::Uranus: return "天王星";
                case qizheng::Body::Neptune: return "海王星";
                case qizheng::Body::Pluto: return "冥王星";
                case qizheng::Body::Earth: return "地球";
            }
            return {};
        };
        if (!set || !view ||
            view->entries.size() !=
                set->directions.size() ||
            view->entries.empty()) {
            std::fprintf(
                stderr,
                "regiomontanus cusp direction view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!set ? set.error().c_str()
                            : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            for (std::size_t index = 0;
                 index < set->directions.size();
                 ++index) {
                const auto& direction =
                    set->directions[index];
                std::string expected{
                    body_name(direction.body)};
                expected += "→第";
                expected +=
                    std::to_string(direction.cusp);
                expected += "宫 直接 " +
                    fixed3(direction.direct_arc_deg) +
                    "° " +
                    fixed3(direction.direct_years) +
                    " 年";
                expected += " 逆向 " +
                    fixed3(direction.converse_arc_deg) +
                    "° " +
                    fixed3(std::abs(
                        direction.converse_years)) +
                    " 年";
                if (view->entries[index] != expected) {
                    std::puts(
                        "regiomontanus cusp direction entry mismatch");
                    ++failures;
                    break;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "regiomontanus cusp direction join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                "十曜 · 12 宫头 · " +
                std::to_string(set->directions.size()) +
                " 条 Regiomontanus 极球法主限方向";
            if (view->summary != expected_summary) {
                std::puts(
                    "regiomontanus cusp direction summary mismatch");
                ++failures;
            }
        }
        qizheng::western::PrimaryDirectionOptions
            bad_options;
        bad_options.arc_deg_per_year = 0.0;
        if (qizheng::app::
                make_western_regiomontanus_cusp_directions_view_model(
                    chart, bad_options)) {
            std::puts(
                "regiomontanus cusp direction view accepted zero rate");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                primary_directions_to_lunar_points_regiomontanus(
                    provider, chart,
                    qizheng::western::NodeModel::TrueNode);
        const auto view =
            qizheng::app::
                make_western_regiomontanus_lunar_point_directions_view_model(
                    provider, chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto body_name = [](qizheng::Body body)
            -> std::string_view {
            switch (body) {
                case qizheng::Body::Sun: return "太阳";
                case qizheng::Body::Moon: return "月亮";
                case qizheng::Body::Mercury: return "水星";
                case qizheng::Body::Venus: return "金星";
                case qizheng::Body::Mars: return "火星";
                case qizheng::Body::Jupiter: return "木星";
                case qizheng::Body::Saturn: return "土星";
                case qizheng::Body::Uranus: return "天王星";
                case qizheng::Body::Neptune: return "海王星";
                case qizheng::Body::Pluto: return "冥王星";
                case qizheng::Body::Earth: return "地球";
            }
            return {};
        };
        if (!set || !view ||
            view->entries.size() !=
                set->directions.size() ||
            view->entries.empty()) {
            std::fprintf(
                stderr,
                "regiomontanus lunar point direction view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!set ? set.error().c_str()
                            : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            for (std::size_t index = 0;
                 index < set->directions.size();
                 ++index) {
                const auto& direction =
                    set->directions[index];
                std::string expected{
                    body_name(direction.body)};
                expected += "→";
                expected += qizheng::western::
                    lunar_point_name(direction.point);
                expected += " 直接 " +
                    fixed3(direction.direct_arc_deg) +
                    "° " +
                    fixed3(direction.direct_years) +
                    " 年";
                expected += " 逆向 " +
                    fixed3(direction.converse_arc_deg) +
                    "° " +
                    fixed3(std::abs(
                        direction.converse_years)) +
                    " 年";
                if (view->entries[index] != expected) {
                    std::puts(
                        "regiomontanus lunar point direction "
                        "entry mismatch");
                    ++failures;
                    break;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "regiomontanus lunar point direction join "
                    "mismatch");
                ++failures;
            }
            const std::string expected_summary =
                "十曜 · 6 月球虚点 · " +
                std::to_string(set->directions.size()) +
                " 条 Regiomontanus 极球法主限弧";
            if (view->summary != expected_summary) {
                std::puts(
                    "regiomontanus lunar point direction summary "
                    "mismatch");
                ++failures;
            }
        }
        qizheng::western::PrimaryDirectionOptions
            bad_options;
        bad_options.arc_deg_per_year = 0.0;
        if (qizheng::app::
                make_western_regiomontanus_lunar_point_directions_view_model(
                    provider, chart, bad_options)) {
            std::puts(
                "regiomontanus lunar point direction view accepted "
                "zero rate");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                primary_directions_to_antiscia_regiomontanus(
                    chart);
        const auto view =
            qizheng::app::
                make_western_regiomontanus_antiscion_directions_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto body_name = [](qizheng::Body body)
            -> std::string_view {
            switch (body) {
                case qizheng::Body::Sun: return "太阳";
                case qizheng::Body::Moon: return "月亮";
                case qizheng::Body::Mercury: return "水星";
                case qizheng::Body::Venus: return "金星";
                case qizheng::Body::Mars: return "火星";
                case qizheng::Body::Jupiter: return "木星";
                case qizheng::Body::Saturn: return "土星";
                case qizheng::Body::Uranus: return "天王星";
                case qizheng::Body::Neptune: return "海王星";
                case qizheng::Body::Pluto: return "冥王星";
                case qizheng::Body::Earth: return "地球";
            }
            return {};
        };
        if (!set || !view ||
            view->entries.size() !=
                set->directions.size() ||
            view->entries.empty()) {
            std::fprintf(
                stderr,
                "regiomontanus antiscion direction view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!set ? set.error().c_str()
                            : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            for (std::size_t index = 0;
                 index < set->directions.size();
                 ++index) {
                const auto& direction =
                    set->directions[index];
                std::string expected{
                    body_name(direction.body)};
                expected += "→";
                expected += body_name(direction.source);
                expected += ' ';
                expected += qizheng::western::
                    antiscion_kind_name(direction.kind);
                expected += " 直接 " +
                    fixed3(direction.direct_arc_deg) +
                    "° " +
                    fixed3(direction.direct_years) +
                    " 年";
                expected += " 逆向 " +
                    fixed3(direction.converse_arc_deg) +
                    "° " +
                    fixed3(std::abs(
                        direction.converse_years)) +
                    " 年";
                if (view->entries[index] != expected) {
                    std::puts(
                        "regiomontanus antiscion direction "
                        "entry mismatch");
                    ++failures;
                    break;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "regiomontanus antiscion direction join "
                    "mismatch");
                ++failures;
            }
            const std::string expected_summary =
                "十曜 · 20 映点 · " +
                std::to_string(set->directions.size()) +
                " 条 Regiomontanus 极球法主限弧";
            if (view->summary != expected_summary) {
                std::puts(
                    "regiomontanus antiscion direction summary "
                    "mismatch");
                ++failures;
            }
        }
        qizheng::western::PrimaryDirectionOptions
            bad_options;
        bad_options.arc_deg_per_year = 0.0;
        if (qizheng::app::
                make_western_regiomontanus_antiscion_directions_view_model(
                    chart, bad_options)) {
            std::puts(
                "regiomontanus antiscion direction view accepted "
                "zero rate");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                primary_directions_to_house_cusp_antiscia_regiomontanus(
                    chart);
        const auto view =
            qizheng::app::
                make_western_regiomontanus_house_cusp_antiscion_directions_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto body_name = [](qizheng::Body body)
            -> std::string_view {
            switch (body) {
                case qizheng::Body::Sun: return "太阳";
                case qizheng::Body::Moon: return "月亮";
                case qizheng::Body::Mercury: return "水星";
                case qizheng::Body::Venus: return "金星";
                case qizheng::Body::Mars: return "火星";
                case qizheng::Body::Jupiter: return "木星";
                case qizheng::Body::Saturn: return "土星";
                case qizheng::Body::Uranus: return "天王星";
                case qizheng::Body::Neptune: return "海王星";
                case qizheng::Body::Pluto: return "冥王星";
                case qizheng::Body::Earth: return "地球";
            }
            return {};
        };
        if (!set || !view ||
            view->entries.size() !=
                set->directions.size() ||
            view->entries.empty()) {
            std::fprintf(
                stderr,
                "regiomontanus house cusp antiscion direction "
                "view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!set ? set.error().c_str()
                            : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            for (std::size_t index = 0;
                 index < set->directions.size();
                 ++index) {
                const auto& direction =
                    set->directions[index];
                std::string expected{
                    body_name(direction.body)};
                expected += "→第";
                expected += std::to_string(
                    static_cast<unsigned>(direction.house));
                expected += "宫 ";
                expected += qizheng::western::
                    antiscion_kind_name(direction.kind);
                expected += " 直接 " +
                    fixed3(direction.direct_arc_deg) +
                    "° " +
                    fixed3(direction.direct_years) +
                    " 年";
                expected += " 逆向 " +
                    fixed3(direction.converse_arc_deg) +
                    "° " +
                    fixed3(std::abs(
                        direction.converse_years)) +
                    " 年";
                if (view->entries[index] != expected) {
                    std::puts(
                        "regiomontanus house cusp antiscion "
                        "direction entry mismatch");
                    ++failures;
                    break;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "regiomontanus house cusp antiscion direction "
                    "join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                "十曜 · 24 宫头映点 · " +
                std::to_string(set->directions.size()) +
                " 条 Regiomontanus 极球法主限弧";
            if (view->summary != expected_summary) {
                std::puts(
                    "regiomontanus house cusp antiscion direction "
                    "summary mismatch");
                ++failures;
            }
        }
        qizheng::western::PrimaryDirectionOptions
            bad_options;
        bad_options.arc_deg_per_year = 0.0;
        if (qizheng::app::
                make_western_regiomontanus_house_cusp_antiscion_directions_view_model(
                    chart, bad_options)) {
            std::puts(
                "regiomontanus house cusp antiscion direction view "
                "accepted zero rate");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                primary_directions_to_hermetic_lots_regiomontanus(
                    chart);
        const auto view =
            qizheng::app::
                make_western_regiomontanus_lot_directions_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto body_name = [](qizheng::Body body)
            -> std::string_view {
            switch (body) {
                case qizheng::Body::Sun: return "太阳";
                case qizheng::Body::Moon: return "月亮";
                case qizheng::Body::Mercury: return "水星";
                case qizheng::Body::Venus: return "金星";
                case qizheng::Body::Mars: return "火星";
                case qizheng::Body::Jupiter: return "木星";
                case qizheng::Body::Saturn: return "土星";
                case qizheng::Body::Uranus: return "天王星";
                case qizheng::Body::Neptune: return "海王星";
                case qizheng::Body::Pluto: return "冥王星";
                case qizheng::Body::Earth: return "地球";
            }
            return {};
        };
        if (!set || !view ||
            view->entries.size() !=
                set->directions.size() ||
            view->entries.empty()) {
            std::fprintf(
                stderr,
                "regiomontanus lot direction view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!set ? set.error().c_str()
                            : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            for (std::size_t index = 0;
                 index < set->directions.size();
                 ++index) {
                const auto& direction =
                    set->directions[index];
                std::string expected{
                    body_name(direction.body)};
                expected += "→";
                expected += qizheng::western::
                    lot_name(direction.lot);
                expected += " 直接 " +
                    fixed3(direction.direct_arc_deg) +
                    "° " +
                    fixed3(direction.direct_years) +
                    " 年";
                expected += " 逆向 " +
                    fixed3(direction.converse_arc_deg) +
                    "° " +
                    fixed3(std::abs(
                        direction.converse_years)) +
                    " 年";
                if (view->entries[index] != expected) {
                    std::puts(
                        "regiomontanus lot direction entry "
                        "mismatch");
                    ++failures;
                    break;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "regiomontanus lot direction join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                "十曜 · 7 赫尔墨斯点 · " +
                std::to_string(set->directions.size()) +
                " 条 Regiomontanus 极球法主限弧";
            if (view->summary != expected_summary) {
                std::puts(
                    "regiomontanus lot direction summary "
                    "mismatch");
                ++failures;
            }
        }
        qizheng::western::PrimaryDirectionOptions
            bad_options;
        bad_options.arc_deg_per_year = 0.0;
        if (qizheng::app::
                make_western_regiomontanus_lot_directions_view_model(
                    chart, bad_options)) {
            std::puts(
                "regiomontanus lot direction view accepted zero "
                "rate");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                primary_directions_to_auxiliary_points_regiomontanus(
                    chart);
        const auto view =
            qizheng::app::
                make_western_regiomontanus_auxiliary_point_directions_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto body_name = [](qizheng::Body body)
            -> std::string_view {
            switch (body) {
                case qizheng::Body::Sun: return "太阳";
                case qizheng::Body::Moon: return "月亮";
                case qizheng::Body::Mercury: return "水星";
                case qizheng::Body::Venus: return "金星";
                case qizheng::Body::Mars: return "火星";
                case qizheng::Body::Jupiter: return "木星";
                case qizheng::Body::Saturn: return "土星";
                case qizheng::Body::Uranus: return "天王星";
                case qizheng::Body::Neptune: return "海王星";
                case qizheng::Body::Pluto: return "冥王星";
                case qizheng::Body::Earth: return "地球";
            }
            return {};
        };
        if (!set || !view ||
            view->entries.size() !=
                set->directions.size() ||
            view->entries.empty()) {
            std::fprintf(
                stderr,
                "regiomontanus auxiliary point direction "
                "view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!set ? set.error().c_str()
                            : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            for (std::size_t index = 0;
                 index < set->directions.size();
                 ++index) {
                const auto& direction =
                    set->directions[index];
                std::string expected{
                    body_name(direction.body)};
                expected += "→";
                expected += qizheng::western::
                    auxiliary_point_name(direction.point);
                expected += " 直接 " +
                    fixed3(direction.direct_arc_deg) +
                    "° " +
                    fixed3(direction.direct_years) +
                    " 年";
                expected += " 逆向 " +
                    fixed3(direction.converse_arc_deg) +
                    "° " +
                    fixed3(std::abs(
                        direction.converse_years)) +
                    " 年";
                if (view->entries[index] != expected) {
                    std::puts(
                        "regiomontanus auxiliary point direction "
                        "entry mismatch");
                    ++failures;
                    break;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "regiomontanus auxiliary point direction "
                    "join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                "十曜 · 4 辅助点 · " +
                std::to_string(set->directions.size()) +
                " 条 Regiomontanus 极球法主限弧";
            if (view->summary != expected_summary) {
                std::puts(
                    "regiomontanus auxiliary point direction "
                    "summary mismatch");
                ++failures;
            }
        }
        qizheng::western::PrimaryDirectionOptions
            bad_options;
        bad_options.arc_deg_per_year = 0.0;
        if (qizheng::app::
                make_western_regiomontanus_auxiliary_point_directions_view_model(
                    chart, bad_options)) {
            std::puts(
                "regiomontanus auxiliary point direction view "
                "accepted zero rate");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                primary_directions_to_midpoints_regiomontanus(
                    chart);
        const auto view =
            qizheng::app::
                make_western_regiomontanus_midpoint_directions_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto body_name = [](qizheng::Body body)
            -> std::string_view {
            switch (body) {
                case qizheng::Body::Sun: return "太阳";
                case qizheng::Body::Moon: return "月亮";
                case qizheng::Body::Mercury: return "水星";
                case qizheng::Body::Venus: return "金星";
                case qizheng::Body::Mars: return "火星";
                case qizheng::Body::Jupiter: return "木星";
                case qizheng::Body::Saturn: return "土星";
                case qizheng::Body::Uranus: return "天王星";
                case qizheng::Body::Neptune: return "海王星";
                case qizheng::Body::Pluto: return "冥王星";
                case qizheng::Body::Earth: return "地球";
            }
            return {};
        };
        if (!set || !view ||
            view->entries.size() !=
                set->directions.size() ||
            view->entries.empty()) {
            std::fprintf(
                stderr,
                "regiomontanus midpoint direction view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!set ? set.error().c_str()
                            : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            for (std::size_t index = 0;
                 index < set->directions.size();
                 ++index) {
                const auto& direction =
                    set->directions[index];
                std::string expected{
                    body_name(direction.body)};
                expected += "→";
                expected += qizheng::western::
                    midpoint_anchor_name(direction.first);
                expected += "/";
                expected += qizheng::western::
                    midpoint_anchor_name(direction.second);
                if (direction.opposite) {
                    expected += " 对点";
                }
                expected += " 直接 " +
                    fixed3(direction.direct_arc_deg) +
                    "° " +
                    fixed3(direction.direct_years) +
                    " 年";
                expected += " 逆向 " +
                    fixed3(direction.converse_arc_deg) +
                    "° " +
                    fixed3(std::abs(
                        direction.converse_years)) +
                    " 年";
                if (view->entries[index] != expected) {
                    std::puts(
                        "regiomontanus midpoint direction entry "
                        "mismatch");
                    ++failures;
                    break;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "regiomontanus midpoint direction join "
                    "mismatch");
                ++failures;
            }
            const std::string expected_summary =
                "十曜 · 66 对中点 · " +
                std::to_string(set->directions.size()) +
                " 条 Regiomontanus 极球法主限弧";
            if (view->summary != expected_summary) {
                std::puts(
                    "regiomontanus midpoint direction summary "
                    "mismatch");
                ++failures;
            }
        }
        qizheng::western::PrimaryDirectionOptions
            bad_options;
        bad_options.arc_deg_per_year = 0.0;
        if (qizheng::app::
                make_western_regiomontanus_midpoint_directions_view_model(
                    chart, bad_options)) {
            std::puts(
                "regiomontanus midpoint direction view accepted "
                "zero rate");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                primary_directions_to_extended_midpoints_regiomontanus(
                    chart);
        const auto view =
            qizheng::app::
                make_western_regiomontanus_extended_midpoint_directions_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto body_name = [](qizheng::Body body)
            -> std::string_view {
            switch (body) {
                case qizheng::Body::Sun: return "太阳";
                case qizheng::Body::Moon: return "月亮";
                case qizheng::Body::Mercury: return "水星";
                case qizheng::Body::Venus: return "金星";
                case qizheng::Body::Mars: return "火星";
                case qizheng::Body::Jupiter: return "木星";
                case qizheng::Body::Saturn: return "土星";
                case qizheng::Body::Uranus: return "天王星";
                case qizheng::Body::Neptune: return "海王星";
                case qizheng::Body::Pluto: return "冥王星";
                case qizheng::Body::Earth: return "地球";
            }
            return {};
        };
        if (!set || !view ||
            view->entries.size() !=
                set->directions.size() ||
            view->entries.empty()) {
            std::fprintf(
                stderr,
                "regiomontanus extended midpoint direction "
                "view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!set ? set.error().c_str()
                            : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            for (std::size_t index = 0;
                 index < set->directions.size();
                 ++index) {
                const auto& direction =
                    set->directions[index];
                std::string expected{
                    body_name(direction.body)};
                expected += "→";
                expected += qizheng::western::
                    extended_midpoint_anchor_name(
                        direction.first);
                expected += "/";
                expected += qizheng::western::
                    extended_midpoint_anchor_name(
                        direction.second);
                if (direction.opposite) {
                    expected += " 对点";
                }
                expected += " 直接 " +
                    fixed3(direction.direct_arc_deg) +
                    "° " +
                    fixed3(direction.direct_years) +
                    " 年";
                expected += " 逆向 " +
                    fixed3(direction.converse_arc_deg) +
                    "° " +
                    fixed3(std::abs(
                        direction.converse_years)) +
                    " 年";
                if (view->entries[index] != expected) {
                    std::puts(
                        "regiomontanus extended midpoint "
                        "direction entry mismatch");
                    ++failures;
                    break;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "regiomontanus extended midpoint direction "
                    "join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                "十曜 · 171 对扩展中点 · " +
                std::to_string(set->directions.size()) +
                " 条 Regiomontanus 极球法主限弧";
            if (view->summary != expected_summary) {
                std::puts(
                    "regiomontanus extended midpoint direction "
                    "summary mismatch");
                ++failures;
            }
        }
        qizheng::western::PrimaryDirectionOptions
            bad_options;
        bad_options.arc_deg_per_year = 0.0;
        if (qizheng::app::
                make_western_regiomontanus_extended_midpoint_directions_view_model(
                    chart, bad_options)) {
            std::puts(
                "regiomontanus extended midpoint direction view "
                "accepted zero rate");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                primary_directions_between_fixed_stars(
                    provider, chart);
        const auto view =
            qizheng::app::
                make_western_fixed_star_pair_directions_view_model(
                    provider, chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!set || !view ||
            view->entries.size() !=
                set->directions.size() ||
            view->entries.empty()) {
            std::fprintf(
                stderr,
                "fixed star pair direction view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!set ? set.error().c_str()
                            : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            for (std::size_t index = 0;
                 index < set->directions.size();
                 ++index) {
                const auto& direction =
                    set->directions[index];
                std::string expected{
                    qizheng::western::fixed_star_name(
                        direction.significator)};
                expected += "→";
                expected += std::string{
                    qizheng::western::fixed_star_name(
                        direction.promissor)};
                expected += " 直接 " +
                    fixed3(direction.direct_arc_deg) +
                    "° " +
                    fixed3(direction.direct_years) +
                    " 年";
                expected += " 逆向 " +
                    fixed3(direction.converse_arc_deg) +
                    "° " +
                    fixed3(std::abs(
                        direction.converse_years)) +
                    " 年";
                if (view->entries[index] != expected) {
                    std::puts(
                        "fixed star pair direction entry mismatch");
                    ++failures;
                    break;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "fixed star pair direction join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                std::to_string(
                    qizheng::western::kFixedStarCount) +
                " 颗固定恒星 · " +
                std::to_string(set->directions.size()) +
                " 条主限弧";
            if (view->summary != expected_summary) {
                std::puts(
                    "fixed star pair direction summary mismatch");
                ++failures;
            }
        }
        qizheng::western::PrimaryDirectionOptions
            bad_options;
        bad_options.arc_deg_per_year = 0.0;
        if (qizheng::app::
                make_western_fixed_star_pair_directions_view_model(
                    provider, chart, bad_options)) {
            std::puts(
                "fixed star pair direction view accepted zero rate");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                primary_directions_from_fixed_stars_to_house_cusps(
                    provider, chart);
        const auto view =
            qizheng::app::
                make_western_fixed_star_cusp_directions_view_model(
                    provider, chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!set || !view ||
            view->entries.size() !=
                set->directions.size() ||
            view->entries.empty()) {
            std::fprintf(
                stderr,
                "fixed star cusp direction view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!set ? set.error().c_str()
                            : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            for (std::size_t index = 0;
                 index < set->directions.size();
                 ++index) {
                const auto& direction =
                    set->directions[index];
                std::string expected{
                    qizheng::western::fixed_star_name(
                        direction.star)};
                expected += "→第";
                expected += std::to_string(
                    static_cast<unsigned>(direction.house));
                expected += "宫";
                expected += " 直接 " +
                    fixed3(direction.direct_arc_deg) +
                    "° " +
                    fixed3(direction.direct_years) +
                    " 年";
                expected += " 逆向 " +
                    fixed3(direction.converse_arc_deg) +
                    "° " +
                    fixed3(std::abs(
                        direction.converse_years)) +
                    " 年";
                if (view->entries[index] != expected) {
                    std::puts(
                        "fixed star cusp direction entry mismatch");
                    ++failures;
                    break;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "fixed star cusp direction join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                std::to_string(
                    qizheng::western::kFixedStarCount) +
                " 颗固定恒星 · 12 宫头 · " +
                std::to_string(set->directions.size()) +
                " 条主限方向";
            if (view->summary != expected_summary) {
                std::puts(
                    "fixed star cusp direction summary mismatch");
                ++failures;
            }
        }
        qizheng::western::PrimaryDirectionOptions
            bad_options;
        bad_options.arc_deg_per_year = 0.0;
        if (qizheng::app::
                make_western_fixed_star_cusp_directions_view_model(
                    provider, chart, bad_options)) {
            std::puts(
                "fixed star cusp direction view accepted zero rate");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                primary_directions_from_fixed_stars_to_hermetic_lots(
                    provider, chart);
        const auto view =
            qizheng::app::
                make_western_fixed_star_lot_directions_view_model(
                    provider, chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!set || !view ||
            view->entries.size() !=
                set->directions.size() ||
            view->entries.empty()) {
            std::fprintf(
                stderr,
                "fixed star lot direction view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!set ? set.error().c_str()
                            : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            for (std::size_t index = 0;
                 index < set->directions.size();
                 ++index) {
                const auto& direction =
                    set->directions[index];
                std::string expected{
                    qizheng::western::fixed_star_name(
                        direction.star)};
                expected += "→";
                expected += std::string{
                    qizheng::western::lot_name(
                        direction.lot)};
                expected += " 直接 " +
                    fixed3(direction.direct_arc_deg) +
                    "° " +
                    fixed3(direction.direct_years) +
                    " 年";
                expected += " 逆向 " +
                    fixed3(direction.converse_arc_deg) +
                    "° " +
                    fixed3(std::abs(
                        direction.converse_years)) +
                    " 年";
                if (view->entries[index] != expected) {
                    std::puts(
                        "fixed star lot direction entry mismatch");
                    ++failures;
                    break;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "fixed star lot direction join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                std::to_string(
                    qizheng::western::kFixedStarCount) +
                " 颗固定恒星 · 7 赫尔墨斯点 · " +
                std::to_string(set->directions.size()) +
                " 条主限方向";
            if (view->summary != expected_summary) {
                std::puts(
                    "fixed star lot direction summary mismatch");
                ++failures;
            }
        }
        qizheng::western::PrimaryDirectionOptions
            bad_options;
        bad_options.arc_deg_per_year = 0.0;
        if (qizheng::app::
                make_western_fixed_star_lot_directions_view_model(
                    provider, chart, bad_options)) {
            std::puts(
                "fixed star lot direction view accepted zero rate");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                primary_directions_from_fixed_stars_to_auxiliary_points(
                    provider, chart);
        const auto view =
            qizheng::app::
                make_western_fixed_star_auxiliary_point_directions_view_model(
                    provider, chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!set || !view ||
            view->entries.size() !=
                set->directions.size() ||
            view->entries.empty()) {
            std::fprintf(
                stderr,
                "fixed star auxiliary point direction view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!set ? set.error().c_str()
                            : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            for (std::size_t index = 0;
                 index < set->directions.size();
                 ++index) {
                const auto& direction =
                    set->directions[index];
                std::string expected{
                    qizheng::western::fixed_star_name(
                        direction.star)};
                expected += "→";
                expected += std::string{
                    qizheng::western::auxiliary_point_name(
                        direction.point)};
                expected += " 直接 " +
                    fixed3(direction.direct_arc_deg) +
                    "° " +
                    fixed3(direction.direct_years) +
                    " 年";
                expected += " 逆向 " +
                    fixed3(direction.converse_arc_deg) +
                    "° " +
                    fixed3(std::abs(
                        direction.converse_years)) +
                    " 年";
                if (view->entries[index] != expected) {
                    std::puts(
                        "fixed star auxiliary point direction "
                        "entry mismatch");
                    ++failures;
                    break;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "fixed star auxiliary point direction join "
                    "mismatch");
                ++failures;
            }
            const std::string expected_summary =
                std::to_string(
                    qizheng::western::kFixedStarCount) +
                " 颗固定恒星 · 4 辅助点 · " +
                std::to_string(set->directions.size()) +
                " 条主限方向";
            if (view->summary != expected_summary) {
                std::puts(
                    "fixed star auxiliary point direction summary "
                    "mismatch");
                ++failures;
            }
        }
        qizheng::western::PrimaryDirectionOptions
            bad_options;
        bad_options.arc_deg_per_year = 0.0;
        if (qizheng::app::
                make_western_fixed_star_auxiliary_point_directions_view_model(
                    provider, chart, bad_options)) {
            std::puts(
                "fixed star auxiliary point direction view accepted "
                "zero rate");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                primary_directions_from_fixed_stars_to_midpoints(
                    provider, chart);
        const auto view =
            qizheng::app::
                make_western_fixed_star_midpoint_directions_view_model(
                    provider, chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!set || !view ||
            view->entries.size() !=
                set->directions.size() ||
            view->entries.empty()) {
            std::fprintf(
                stderr,
                "fixed star midpoint direction view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!set ? set.error().c_str()
                            : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            for (std::size_t index = 0;
                 index < set->directions.size();
                 ++index) {
                const auto& direction =
                    set->directions[index];
                std::string expected{
                    qizheng::western::fixed_star_name(
                        direction.star)};
                expected += "→";
                expected += std::string{
                    qizheng::western::midpoint_anchor_name(
                        direction.first)};
                expected += "/";
                expected += std::string{
                    qizheng::western::midpoint_anchor_name(
                        direction.second)};
                if (direction.opposite) {
                    expected += " 对点";
                }
                expected += " 直接 " +
                    fixed3(direction.direct_arc_deg) +
                    "° " +
                    fixed3(direction.direct_years) +
                    " 年";
                expected += " 逆向 " +
                    fixed3(direction.converse_arc_deg) +
                    "° " +
                    fixed3(std::abs(
                        direction.converse_years)) +
                    " 年";
                if (view->entries[index] != expected) {
                    std::puts(
                        "fixed star midpoint direction entry "
                        "mismatch");
                    ++failures;
                    break;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "fixed star midpoint direction join "
                    "mismatch");
                ++failures;
            }
            const std::string expected_summary =
                std::to_string(
                    qizheng::western::kFixedStarCount) +
                " 颗固定恒星 · 66 对中点 · " +
                std::to_string(set->directions.size()) +
                " 条主限方向";
            if (view->summary != expected_summary) {
                std::puts(
                    "fixed star midpoint direction summary "
                    "mismatch");
                ++failures;
            }
        }
        qizheng::western::PrimaryDirectionOptions
            bad_options;
        bad_options.arc_deg_per_year = 0.0;
        if (qizheng::app::
                make_western_fixed_star_midpoint_directions_view_model(
                    provider, chart, bad_options)) {
            std::puts(
                "fixed star midpoint direction view accepted "
                "zero rate");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                primary_directions_from_fixed_stars_to_antiscia(
                    provider, chart);
        const auto view =
            qizheng::app::
                make_western_fixed_star_antiscion_directions_view_model(
                    provider, chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!set || !view ||
            view->entries.size() !=
                set->directions.size() ||
            view->entries.empty()) {
            std::fprintf(
                stderr,
                "fixed star antiscion direction view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!set ? set.error().c_str()
                            : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            for (std::size_t index = 0;
                 index < set->directions.size();
                 ++index) {
                const auto& direction =
                    set->directions[index];
                std::string expected{
                    qizheng::western::fixed_star_name(
                        direction.star)};
                expected += "→";
                expected += std::string{
                    qizheng::western::chart_point_name(
                        static_cast<qizheng::western::ChartPoint>(
                            direction.source))};
                expected += " ";
                expected += std::string{
                    qizheng::western::antiscion_kind_name(
                        direction.kind)};
                expected += " 直接 " +
                    fixed3(direction.direct_arc_deg) +
                    "° " +
                    fixed3(direction.direct_years) +
                    " 年";
                expected += " 逆向 " +
                    fixed3(direction.converse_arc_deg) +
                    "° " +
                    fixed3(std::abs(
                        direction.converse_years)) +
                    " 年";
                if (view->entries[index] != expected) {
                    std::puts(
                        "fixed star antiscion direction entry "
                        "mismatch");
                    ++failures;
                    break;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "fixed star antiscion direction join "
                    "mismatch");
                ++failures;
            }
            const std::string expected_summary =
                std::to_string(
                    qizheng::western::kFixedStarCount) +
                " 颗固定恒星 · 20 映点 · " +
                std::to_string(set->directions.size()) +
                " 条主限方向";
            if (view->summary != expected_summary) {
                std::puts(
                    "fixed star antiscion direction summary "
                    "mismatch");
                ++failures;
            }
        }
        qizheng::western::PrimaryDirectionOptions
            bad_options;
        bad_options.arc_deg_per_year = 0.0;
        if (qizheng::app::
                make_western_fixed_star_antiscion_directions_view_model(
                    provider, chart, bad_options)) {
            std::puts(
                "fixed star antiscion direction view accepted "
                "zero rate");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                primary_directions_from_fixed_stars_to_house_cusp_antiscia(
                    provider, chart);
        const auto view =
            qizheng::app::
                make_western_fixed_star_house_cusp_antiscion_directions_view_model(
                    provider, chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!set || !view ||
            view->entries.size() !=
                set->directions.size() ||
            view->entries.empty()) {
            std::fprintf(
                stderr,
                "fixed star house cusp antiscion direction "
                "view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!set ? set.error().c_str()
                            : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            for (std::size_t index = 0;
                 index < set->directions.size();
                 ++index) {
                const auto& direction =
                    set->directions[index];
                std::string expected{
                    qizheng::western::fixed_star_name(
                        direction.star)};
                expected += "→第";
                expected += std::to_string(
                    static_cast<unsigned>(
                        direction.house));
                expected += "宫 ";
                expected += std::string{
                    qizheng::western::antiscion_kind_name(
                        direction.kind)};
                expected += " 直接 " +
                    fixed3(direction.direct_arc_deg) +
                    "° " +
                    fixed3(direction.direct_years) +
                    " 年";
                expected += " 逆向 " +
                    fixed3(direction.converse_arc_deg) +
                    "° " +
                    fixed3(std::abs(
                        direction.converse_years)) +
                    " 年";
                if (view->entries[index] != expected) {
                    std::puts(
                        "fixed star house cusp antiscion direction "
                        "entry mismatch");
                    ++failures;
                    break;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "fixed star house cusp antiscion direction "
                    "join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                std::to_string(
                    qizheng::western::kFixedStarCount) +
                " 颗固定恒星 · 24 宫头映点 · " +
                std::to_string(set->directions.size()) +
                " 条主限方向";
            if (view->summary != expected_summary) {
                std::puts(
                    "fixed star house cusp antiscion direction "
                    "summary mismatch");
                ++failures;
            }
        }
        qizheng::western::PrimaryDirectionOptions
            bad_options;
        bad_options.arc_deg_per_year = 0.0;
        if (qizheng::app::
                make_western_fixed_star_house_cusp_antiscion_directions_view_model(
                    provider, chart, bad_options)) {
            std::puts(
                "fixed star house cusp antiscion direction view "
                "accepted zero rate");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                primary_directions_from_fixed_stars_to_lunar_points(
                    provider, chart,
                    qizheng::western::NodeModel::TrueNode);
        const auto view =
            qizheng::app::
                make_western_fixed_star_lunar_point_directions_view_model(
                    provider, chart,
                    qizheng::western::NodeModel::TrueNode);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!set || !view ||
            view->entries.size() !=
                set->directions.size() ||
            view->entries.empty()) {
            std::fprintf(
                stderr,
                "fixed star lunar point direction view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!set ? set.error().c_str()
                            : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            for (std::size_t index = 0;
                 index < set->directions.size();
                 ++index) {
                const auto& direction =
                    set->directions[index];
                std::string expected{
                    qizheng::western::fixed_star_name(
                        direction.star)};
                expected += "→";
                expected += std::string{
                    qizheng::western::lunar_point_name(
                        direction.point)};
                expected += " 直接 " +
                    fixed3(direction.direct_arc_deg) +
                    "° " +
                    fixed3(direction.direct_years) +
                    " 年";
                expected += " 逆向 " +
                    fixed3(direction.converse_arc_deg) +
                    "° " +
                    fixed3(std::abs(
                        direction.converse_years)) +
                    " 年";
                if (view->entries[index] != expected) {
                    std::puts(
                        "fixed star lunar point direction entry "
                        "mismatch");
                    ++failures;
                    break;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "fixed star lunar point direction join "
                    "mismatch");
                ++failures;
            }
            const std::string expected_summary =
                std::to_string(
                    qizheng::western::kFixedStarCount) +
                " 颗固定恒星 · 6 月球虚点 · " +
                std::to_string(set->directions.size()) +
                " 条主限方向";
            if (view->summary != expected_summary) {
                std::puts(
                    "fixed star lunar point direction summary "
                    "mismatch");
                ++failures;
            }
        }
        qizheng::western::PrimaryDirectionOptions
            bad_options;
        bad_options.arc_deg_per_year = 0.0;
        if (qizheng::app::
                make_western_fixed_star_lunar_point_directions_view_model(
                    provider, chart,
                    qizheng::western::NodeModel::TrueNode,
                    bad_options)) {
            std::puts(
                "fixed star lunar point direction view accepted "
                "zero rate");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        qizheng::western::FixedStarContactOptions
            contact_options;
        contact_options.orb_deg = 5.0;
        const auto set =
            qizheng::western::fixed_star_contacts(
                provider, chart, contact_options);
        const auto view =
            qizheng::app::
                make_western_fixed_star_contact_view_model(
                    provider, chart, contact_options);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!set || !view ||
            set->contacts.empty() ||
            view->contacts.size() != set->contacts.size()) {
            std::fprintf(
                stderr, "fixed star contact view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!set ? set.error().c_str()
                            : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            for (std::size_t index = 0;
                 index < set->contacts.size(); ++index) {
                const auto& contact =
                    set->contacts[index];
                const std::string expected =
                    std::string{
                        qizheng::western::
                            fixed_star_name(contact.star)} +
                    " " +
                    std::string{
                        qizheng::western::aspect_name(
                            qizheng::western::
                                AspectKind::Conjunction)} +
                    " " +
                    std::string{
                        qizheng::western::
                            chart_point_name(contact.point)} +
                    " 角距 " +
                    fixed3(contact.orb_deg) + "°";
                if (view->contacts[index] != expected) {
                    std::fprintf(
                        stderr,
                        "fixed star contact text mismatch %zu\n",
                        index);
                    ++failures;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->contacts_text != expected_text) {
                std::puts(
                    "fixed star contacts join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                std::to_string(
                    qizheng::western::kFixedStarCount) +
                " 颗固定恒星 · " +
                std::to_string(
                    qizheng::western::kChartPointCount) +
                " 锚点 · 容许 " +
                fixed3(set->allowed_orb_deg) +
                "° · " +
                std::to_string(set->contacts.size()) +
                " 条合相接触";
            if (view->summary != expected_summary) {
                std::puts(
                    "fixed star contact summary mismatch");
                ++failures;
            }
        }
        qizheng::western::FixedStarContactOptions
            bad_options;
        bad_options.orb_deg = -1.0;
        if (qizheng::app::
                make_western_fixed_star_contact_view_model(
                    provider, chart, bad_options)) {
            std::puts(
                "fixed star contact view accepted negative orb");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                fixed_star_angle_phased_aspects(
                    provider, chart);
        const auto view =
            qizheng::app::
                make_western_fixed_star_angle_phased_aspect_view_model(
                    provider, chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!set || !view || set->aspects.empty() ||
            view->aspects.size() != set->aspects.size()) {
            std::fprintf(
                stderr,
                "fixed star angle phased aspect view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!set ? set.error().c_str()
                            : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            for (std::size_t index = 0;
                 index < set->aspects.size(); ++index) {
                const auto& aspect =
                    set->aspects[index];
                const std::string expected =
                    std::string{
                        qizheng::western::
                            fixed_star_name(aspect.star)} +
                    " " +
                    std::string{
                        qizheng::western::
                            aspect_name(aspect.kind)} +
                    " " +
                    std::string{
                        qizheng::western::
                            chart_point_name(aspect.point)} +
                    " " +
                    std::string{
                        qizheng::western::
                            aspect_application_name(
                                aspect.application)} +
                    " 分离 " +
                    fixed3(aspect.separation_deg) +
                    "° 容许 " +
                    fixed3(aspect.orb_deg) + "°";
                if (view->aspects[index] != expected) {
                    std::fprintf(
                        stderr,
                        "fixed star angle phased aspect text mismatch %zu\n",
                        index);
                    ++failures;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->aspects_text != expected_text) {
                std::puts(
                    "fixed star angle phased aspects join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                std::to_string(
                    qizheng::western::kFixedStarCount) +
                " 颗固定恒星 · 2 角点 · " +
                std::to_string(set->aspects.size()) +
                " 条入相出相相位";
            if (view->summary != expected_summary) {
                std::puts(
                    "fixed star angle phased aspect summary mismatch");
                ++failures;
            }
        }
        qizheng::western::FixedStarAnglePhasedAspectOptions
            bad_options;
        bad_options.aspect_orbs.conjunction_deg = -1.0;
        if (qizheng::app::
                make_western_fixed_star_angle_phased_aspect_view_model(
                    provider, chart, bad_options)) {
            std::puts(
                "fixed star angle phased aspect view accepted negative orb");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const double jd_tdb = chart.request.jd_tdb;
        const auto set =
            qizheng::western::
                fixed_star_pair_phased_aspects(
                    provider, jd_tdb);
        const auto view =
            qizheng::app::
                make_western_fixed_star_pair_phased_aspect_view_model(
                    provider, jd_tdb);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!set || !view || set->aspects.empty() ||
            view->aspects.size() != set->aspects.size()) {
            std::fprintf(
                stderr,
                "fixed star pair phased aspect view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!set ? set.error().c_str()
                            : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            for (std::size_t index = 0;
                 index < set->aspects.size(); ++index) {
                const auto& aspect =
                    set->aspects[index];
                const std::string expected =
                    std::string{
                        qizheng::western::
                            fixed_star_name(aspect.first)} +
                    " " +
                    std::string{
                        qizheng::western::
                            aspect_name(aspect.kind)} +
                    " " +
                    std::string{
                        qizheng::western::
                            fixed_star_name(aspect.second)} +
                    " " +
                    std::string{
                        qizheng::western::
                            aspect_application_name(
                                aspect.application)} +
                    " 分离 " +
                    fixed3(aspect.separation_deg) +
                    "° 容许 " +
                    fixed3(aspect.orb_deg) + "°";
                if (view->aspects[index] != expected) {
                    std::fprintf(
                        stderr,
                        "fixed star pair phased aspect text mismatch %zu\n",
                        index);
                    ++failures;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->aspects_text != expected_text) {
                std::puts(
                    "fixed star pair phased aspects join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                std::to_string(
                    qizheng::western::kFixedStarCount) +
                " 颗固定恒星 · " +
                std::to_string(set->aspects.size()) +
                " 对入相出相相位";
            if (view->summary != expected_summary) {
                std::puts(
                    "fixed star pair phased aspect summary mismatch");
                ++failures;
            }
        }
        qizheng::western::FixedStarPairPhasedAspectOptions
            bad_options;
        bad_options.aspect_orbs.conjunction_deg = -1.0;
        if (qizheng::app::
                make_western_fixed_star_pair_phased_aspect_view_model(
                    provider, jd_tdb, bad_options)) {
            std::puts(
                "fixed star pair phased aspect view accepted negative orb");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                fixed_star_cusp_phased_aspects(
                    provider, chart);
        const auto view =
            qizheng::app::
                make_western_fixed_star_cusp_phased_aspect_view_model(
                    provider, chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!set || !view || set->aspects.empty() ||
            view->aspects.size() != set->aspects.size()) {
            std::fprintf(
                stderr,
                "fixed star cusp phased aspect view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!set ? set.error().c_str()
                            : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            for (std::size_t index = 0;
                 index < set->aspects.size(); ++index) {
                const auto& aspect =
                    set->aspects[index];
                const std::string expected =
                    std::string{
                        qizheng::western::
                            fixed_star_name(aspect.star)} +
                    " " +
                    std::string{
                        qizheng::western::
                            aspect_name(aspect.kind)} +
                    " 第" +
                    std::to_string(
                        static_cast<unsigned>(
                            aspect.house)) +
                    "宫 " +
                    std::string{
                        qizheng::western::
                            aspect_application_name(
                                aspect.application)} +
                    " 分离 " +
                    fixed3(aspect.separation_deg) +
                    "° 容许 " +
                    fixed3(aspect.orb_deg) + "°";
                if (view->aspects[index] != expected) {
                    std::fprintf(
                        stderr,
                        "fixed star cusp phased aspect text mismatch %zu\n",
                        index);
                    ++failures;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->aspects_text != expected_text) {
                std::puts(
                    "fixed star cusp phased aspects join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                std::to_string(
                    qizheng::western::kFixedStarCount) +
                " 颗固定恒星 · 12 宫头 · " +
                std::to_string(set->aspects.size()) +
                " 条入相出相相位";
            if (view->summary != expected_summary) {
                std::puts(
                    "fixed star cusp phased aspect summary mismatch");
                ++failures;
            }
        }
        qizheng::western::FixedStarCuspPhasedAspectOptions
            bad_options;
        bad_options.aspect_orbs.conjunction_deg = -1.0;
        if (qizheng::app::
                make_western_fixed_star_cusp_phased_aspect_view_model(
                    provider, chart, bad_options)) {
            std::puts(
                "fixed star cusp phased aspect view accepted negative orb");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto stats =
            qizheng::western::gauquelin_sector_statistics(
                chart);
        const auto view =
            qizheng::app::make_western_gauquelin_view_model(
                chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!stats || !view ||
            view->bodies.size() != qizheng::western::kBodyCount ||
            view->sectors.size() != 36) {
            std::fprintf(
                stderr, "gauquelin view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!stats ? stats.error().c_str()
                              : "count mismatch"));
            ++failures;
        } else {
            const std::string expected_summary =
                "高奎林 36 扇区 · 正区 " +
                std::to_string(stats->plus_zone_count) +
                " · 中性区 " +
                std::to_string(stats->neutral_zone_count);
            if (view->summary != expected_summary) {
                std::puts(
                    "gauquelin summary mismatch");
                ++failures;
            }
            std::string expected_bodies;
            for (std::size_t index = 0;
                 index < qizheng::western::kBodyCount;
                 ++index) {
                const auto& body = stats->bodies[index];
                const std::string expected =
                    western_view->bodies[index].name +
                    " 扇区 " +
                    std::to_string(
                        static_cast<unsigned>(
                            body.sector)) +
                    " " +
                    std::string{
                        qizheng::western::
                            gauquelin_zone_name(body.zone)} +
                    " 黄经 " +
                    fixed3(body.longitude_deg) + "°";
                if (view->bodies[index] != expected) {
                    std::fprintf(
                        stderr,
                        "gauquelin body text mismatch %zu\n",
                        index);
                    ++failures;
                }
                if (index != 0) {
                    expected_bodies += " · ";
                }
                expected_bodies += expected;
            }
            if (view->bodies_text != expected_bodies) {
                std::puts(
                    "gauquelin bodies join mismatch");
                ++failures;
            }
            std::string expected_sectors;
            for (std::size_t index = 0;
                 index < 36; ++index) {
                const std::string expected =
                    "扇区 " + std::to_string(index + 1) +
                    " " +
                    std::to_string(
                        stats->sector_counts[index]) +
                    " 颗";
                if (view->sectors[index] != expected) {
                    std::fprintf(
                        stderr,
                        "gauquelin sector text mismatch %zu\n",
                        index);
                    ++failures;
                }
                if (index != 0) {
                    expected_sectors += " · ";
                }
                expected_sectors += expected;
            }
            if (view->sectors_text != expected_sectors) {
                std::puts(
                    "gauquelin sectors join mismatch");
                ++failures;
            }
        }
        auto bad_chart = chart;
        bad_chart.request.location.latitude_deg = 90.0;
        if (qizheng::app::make_western_gauquelin_view_model(
                bad_chart)) {
            std::puts(
                "gauquelin view accepted invalid latitude");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::lunar_point_positions(
                provider, chart.request.jd_tdb,
                chart.houses,
                qizheng::western::NodeModel::TrueNode);
        const auto view =
            qizheng::app::make_western_lunar_point_view_model(
                provider, chart);
        const auto sign_text = [](double longitude_deg) {
            const auto position =
                qizheng::western::zodiac_position(
                    longitude_deg);
            if (!position) {
                return std::string{};
            }
            int total_minutes =
                static_cast<int>(std::floor(
                    position->degree_in_sign * 60.0 +
                    1e-9));
            total_minutes =
                std::clamp(total_minutes, 0, 1799);
            std::string text{
                qizheng::western::zodiac_sign_name(
                    position->sign)};
            text += ' ';
            text += std::to_string(total_minutes / 60);
            text += "°";
            const int minutes = total_minutes % 60;
            if (minutes < 10) {
                text += '0';
            }
            text += std::to_string(minutes);
            text += "′";
            return text;
        };
        const auto speed_text =
            [](bool retrograde, double speed) {
                char buffer[32];
                std::snprintf(buffer, sizeof buffer,
                              "%.2f",
                              std::fabs(speed));
                return std::string{
                           retrograde ? "逆 " : "顺 "} +
                       buffer + "°/日";
            };
        if (!set || !view ||
            set->positions.size() != 6 ||
            view->points.size() != 6) {
            std::fprintf(
                stderr, "lunar points view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!set ? set.error().c_str()
                            : "count mismatch"));
            ++failures;
        } else {
            const std::string expected_summary =
                "6 个日月虚点 · 真交点";
            if (view->summary != expected_summary) {
                std::puts(
                    "lunar points summary mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < set->positions.size(); ++index) {
                const auto& position =
                    set->positions[index];
                const std::string expected =
                    std::string{
                        qizheng::western::lunar_point_name(
                            position.kind)} +
                    " " +
                    sign_text(position.longitude_deg) +
                    " " +
                    std::to_string(
                        static_cast<unsigned>(
                            position.house)) +
                    "宫 " +
                    speed_text(
                        position.retrograde,
                        position.speed_deg_per_day);
                if (view->points[index] != expected) {
                    std::fprintf(
                        stderr,
                        "lunar points text mismatch %zu\n",
                        index);
                    ++failures;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->points_text != expected_text) {
                std::puts(
                    "lunar points join mismatch");
                ++failures;
            }
        }
        auto bad_chart = chart;
        bad_chart.request.jd_tdb = std::nan("");
        if (qizheng::app::
                make_western_lunar_point_view_model(
                    provider, bad_chart)) {
            std::puts(
                "lunar points view accepted non-finite jd");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::auxiliary_points(chart);
        const auto view =
            qizheng::app::
                make_western_auxiliary_point_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto sign_text = [](double longitude_deg) {
            const auto position =
                qizheng::western::zodiac_position(
                    longitude_deg);
            if (!position) {
                return std::string{};
            }
            int total_minutes =
                static_cast<int>(std::floor(
                    position->degree_in_sign * 60.0 +
                    1e-9));
            total_minutes =
                std::clamp(total_minutes, 0, 1799);
            std::string text{
                qizheng::western::zodiac_sign_name(
                    position->sign)};
            text += ' ';
            text += std::to_string(total_minutes / 60);
            text += "°";
            const int minutes = total_minutes % 60;
            if (minutes < 10) {
                text += '0';
            }
            text += std::to_string(minutes);
            text += "′";
            return text;
        };
        if (!set || !view ||
            set->positions.size() != 4 ||
            view->points.size() != 4) {
            std::fprintf(
                stderr, "auxiliary points view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!set ? set.error().c_str()
                            : "count mismatch"));
            ++failures;
        } else {
            const std::string expected_summary =
                "4 个辅助点 · 地方视恒星时 " +
                fixed3(set->local_sidereal_deg) +
                "° · 真黄赤交角 " +
                fixed3(set->true_obliquity_deg) +
                "° · 纬度 " +
                fixed3(set->latitude_deg) + "°";
            if (view->summary != expected_summary) {
                std::puts(
                    "auxiliary points summary mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < set->positions.size(); ++index) {
                const auto& position =
                    set->positions[index];
                const std::string expected =
                    std::string{
                        qizheng::western::
                            auxiliary_point_name(
                                position.kind)} +
                    " " +
                    sign_text(position.longitude_deg) +
                    " " +
                    std::to_string(
                        static_cast<unsigned>(
                            position.house)) +
                    "宫";
                if (view->points[index] != expected) {
                    std::fprintf(
                        stderr,
                        "auxiliary points text mismatch %zu\n",
                        index);
                    ++failures;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->points_text != expected_text) {
                std::puts(
                    "auxiliary points join mismatch");
                ++failures;
            }
        }
        auto bad_chart = chart;
        bad_chart.request.location.latitude_deg = 90.0;
        if (qizheng::app::
                make_western_auxiliary_point_view_model(
                    bad_chart)) {
            std::puts(
                "auxiliary points view accepted invalid latitude");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::receptions(chart);
        const auto view =
            qizheng::app::make_western_reception_view_model(
                chart);
        if (!set || !view) {
            std::fprintf(
                stderr, "reception view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected;
            for (const auto& reception : set->receptions) {
                std::string text{
                    qizheng::western::classical_ruler_name(
                        reception.receiver)};
                text += " 接纳 ";
                text += qizheng::western::classical_ruler_name(
                    reception.received);
                text += ' ';
                text +=
                    qizheng::western::reception_dignity_name(
                        reception.dignity);
                expected.push_back(std::move(text));
            }
            if (view->receptions != expected) {
                std::puts(
                    "reception view receptions mismatch");
                ++failures;
            }
            std::vector<std::string> expected_mutual;
            for (const auto& pair :
                 set->mutual_receptions) {
                std::string text{
                    qizheng::western::classical_ruler_name(
                        pair.first)};
                text += " ↔ ";
                text += qizheng::western::classical_ruler_name(
                    pair.second);
                expected_mutual.push_back(
                    std::move(text));
            }
            if (view->mutual != expected_mutual) {
                std::puts(
                    "reception view mutual mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->receptions_text != expected_text) {
                std::puts(
                    "reception view join mismatch");
                ++failures;
            }
            std::string expected_mutual_text;
            for (std::size_t index = 0;
                 index < expected_mutual.size();
                 ++index) {
                if (index != 0) {
                    expected_mutual_text += " · ";
                }
                expected_mutual_text +=
                    expected_mutual[index];
            }
            if (view->mutual_text !=
                expected_mutual_text) {
                std::puts(
                    "reception view mutual join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                std::string{
                    set->day_chart ? "昼盘" : "夜盘"} +
                " · 接纳 " +
                std::to_string(expected.size()) +
                " 条 · 互惠 " +
                std::to_string(
                    expected_mutual.size()) +
                " 对";
            if (view->summary != expected_summary ||
                view->day_chart != set->day_chart) {
                std::puts(
                    "reception view summary mismatch");
                ++failures;
            }
        }
        qizheng::western::ReceptionOptions bad_options;
        bad_options.aspect_orbs.opposition_deg = -1.0;
        if (qizheng::app::make_western_reception_view_model(
                chart, bad_options)) {
            std::puts(
                "reception view accepted invalid orb");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::solar_proximities(chart);
        const auto view =
            qizheng::app::
                make_western_solar_proximity_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!set || !view) {
            std::fprintf(
                stderr, "solar proximity view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            constexpr std::array<std::string_view,
                qizheng::western::kBodyCount>
                kNames = {
                    "太阳", "月亮", "水星", "金星",
                    "火星", "木星", "土星", "天王星",
                    "海王星", "冥王星"};
            std::array<std::size_t, 4> counts{};
            std::vector<std::string> expected;
            for (const auto& item : set->bodies) {
                const auto found = std::find(
                    qizheng::western::kBodyOrder.begin(),
                    qizheng::western::kBodyOrder.end(),
                    item.body);
                if (found ==
                    qizheng::western::kBodyOrder.end()) {
                    std::puts(
                        "solar proximity body order mismatch");
                    ++failures;
                    continue;
                }
                const auto name = std::string{
                    kNames[static_cast<std::size_t>(
                        found -
                        qizheng::western::kBodyOrder
                            .begin())]};
                ++counts[static_cast<std::size_t>(
                    item.kind)];
                expected.push_back(
                    name + " " +
                    std::string{
                        qizheng::western::
                            solar_proximity_kind_name(
                                item.kind)} +
                    " 黄经 " +
                    fixed3(item.longitude_deg) +
                    "° 距日 " +
                    fixed3(item.separation_deg) + "°");
            }
            if (view->bodies != expected) {
                std::puts(
                    "solar proximity bodies mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->bodies_text != expected_text) {
                std::puts(
                    "solar proximity join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                "太阳 黄经 " +
                fixed3(set->sun_longitude_deg) +
                "° · 9 曜 · 日核 " +
                std::to_string(counts[0]) +
                " · 焦伤 " +
                std::to_string(counts[1]) +
                " · 光束下 " +
                std::to_string(counts[2]) +
                " · 无 " +
                std::to_string(counts[3]);
            if (view->summary != expected_summary) {
                std::puts(
                    "solar proximity summary mismatch");
                ++failures;
            }
        }
        qizheng::western::SolarProximityOptions
            bad_options;
        bad_options.beams_orb_deg = -1.0;
        if (qizheng::app::
                make_western_solar_proximity_view_model(
                    chart, bad_options)) {
            std::puts(
                "solar proximity view accepted invalid orb");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto result =
            qizheng::western::void_of_course_moon(chart);
        const auto view =
            qizheng::app::
                make_western_void_of_course_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        constexpr std::array<std::string_view,
            qizheng::western::kBodyCount>
            kNames = {
                "太阳", "月亮", "水星", "金星",
                "火星", "木星", "土星", "天王星",
                "海王星", "冥王星"};
        const auto body_text = [&](qizheng::Body body) {
            const auto found = std::find(
                qizheng::western::kBodyOrder.begin(),
                qizheng::western::kBodyOrder.end(), body);
            if (found ==
                qizheng::western::kBodyOrder.end()) {
                return std::string{};
            }
            return std::string{
                kNames[static_cast<std::size_t>(
                    found -
                    qizheng::western::kBodyOrder
                        .begin())]};
        };
        if (!result || !view) {
            std::fprintf(
                stderr, "void of course view: %s\n",
                !view ? view.error().c_str()
                      : result.error().c_str());
            ++failures;
        } else {
            const std::string expected_summary =
                std::string{
                    qizheng::western::
                        void_of_course_scope_name(
                            result->scope)} +
                " · " +
                std::string{
                    qizheng::western::
                        void_of_course_model_name(
                            result->model)} +
                " · " +
                (result->void_of_course ? "空亡"
                                        : "非空亡");
            if (view->summary != expected_summary ||
                view->void_of_course !=
                    result->void_of_course) {
                std::puts(
                    "void of course summary mismatch");
                ++failures;
            }
            std::vector<std::string> expected;
            expected.push_back(
                "月亮 黄经 " +
                fixed3(result->moon_longitude_deg) +
                "° 速度 " +
                fixed3(
                    result->moon_speed_deg_per_day) +
                "°/日 离星座 " +
                fixed3(result->sign_exit_days) +
                " 天");
            const auto aspect_text =
                [&](const qizheng::western::
                        VoidOfCourseAspect& aspect) {
                    return body_text(aspect.body) +
                           " " +
                           std::string{
                               qizheng::western::aspect_name(
                                   aspect.kind)} +
                           " " +
                           fixed3(
                               aspect.days_from_chart) +
                           " 天";
                };
            if (result->next_aspect) {
                expected.push_back(
                    "下一相位 " +
                    aspect_text(*result->next_aspect));
            }
            if (result->previous_aspect) {
                expected.push_back(
                    "上一相位 " +
                    aspect_text(
                        *result->previous_aspect));
            }
            if (result->next_aspect_after_sign_exit) {
                expected.push_back(
                    "下一相位在离星座后");
            }
            if (result->sign_mitigation) {
                expected.push_back("星座例外");
            }
            if (view->details != expected) {
                std::puts(
                    "void of course details mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->details_text != expected_text) {
                std::puts(
                    "void of course join mismatch");
                ++failures;
            }
        }
        qizheng::western::VoidOfCourseOptions
            bad_options;
        bad_options.moon_applying_orb_deg = -1.0;
        if (qizheng::app::
                make_western_void_of_course_view_model(
                    chart, bad_options)) {
            std::puts(
                "void of course view accepted invalid orb");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::house_almutens(chart);
        const auto view =
            qizheng::app::
                make_western_house_almuten_view_model(
                    chart);
        const auto sign_text = [](double longitude_deg) {
            const auto position =
                qizheng::western::zodiac_position(
                    longitude_deg);
            if (!position) {
                return std::string{};
            }
            int total_minutes =
                static_cast<int>(std::floor(
                    position->degree_in_sign * 60.0 +
                    1e-9));
            total_minutes =
                std::clamp(total_minutes, 0, 1799);
            std::string text{
                qizheng::western::zodiac_sign_name(
                    position->sign)};
            text += ' ';
            text += std::to_string(total_minutes / 60);
            text += "°";
            const int minutes = total_minutes % 60;
            if (minutes < 10) {
                text += '0';
            }
            text += std::to_string(minutes);
            text += "′";
            return text;
        };
        if (!set || !view) {
            std::fprintf(
                stderr, "house almuten view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::array<std::size_t, 7> counts{};
            std::vector<std::string> expected;
            for (std::size_t index = 0;
                 index < set->houses.size(); ++index) {
                const auto& house = set->houses[index];
                std::string text =
                    "第" + std::to_string(index + 1) +
                    "宫 " +
                    sign_text(house.longitude_deg) + " ";
                if (house.almutens.empty()) {
                    text += "—";
                } else {
                    for (std::size_t i = 0;
                         i < house.almutens.size(); ++i) {
                        if (i != 0) {
                            text += "、";
                        }
                        const auto ruler =
                            house.almutens[i];
                        text +=
                            qizheng::western::
                                classical_ruler_name(
                                    ruler);
                        ++counts[static_cast<std::size_t>(
                            ruler)];
                    }
                }
                expected.push_back(std::move(text));
            }
            if (view->houses != expected) {
                std::puts(
                    "house almuten houses mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->houses_text != expected_text) {
                std::puts(
                    "house almuten join mismatch");
                ++failures;
            }
            constexpr std::array<std::string_view, 7>
                kRulerNames = {
                    "太阳", "月亮", "水星", "金星",
                    "火星", "木星", "土星"};
            std::string expected_summary =
                std::string{
                    set->day_chart ? "昼盘" : "夜盘"} +
                " · 12 宫头";
            for (std::size_t index = 0;
                 index < counts.size(); ++index) {
                expected_summary += " · ";
                expected_summary += kRulerNames[index];
                expected_summary += ' ';
                expected_summary +=
                    std::to_string(counts[index]);
            }
            if (view->summary != expected_summary ||
                view->day_chart != set->day_chart) {
                std::puts(
                    "house almuten summary mismatch");
                ++failures;
            }
        }
        qizheng::western::DignityOptions bad_options;
        bad_options.triplicity_system =
            static_cast<qizheng::western::TriplicitySystem>(
                99);
        if (qizheng::app::
                make_western_house_almuten_view_model(
                    chart, bad_options)) {
            std::puts(
                "house almuten view accepted invalid system");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto ascendant =
            qizheng::western::almuten_of_degree(
                chart, chart.angles.ascendant_deg);
        const auto midheaven =
            qizheng::western::midheaven_almuten(chart);
        const auto view =
            qizheng::app::
                make_western_degree_almuten_view_model(
                    chart);
        const auto sign_text = [](double longitude_deg) {
            const auto position =
                qizheng::western::zodiac_position(
                    longitude_deg);
            if (!position) {
                return std::string{};
            }
            int total_minutes =
                static_cast<int>(std::floor(
                    position->degree_in_sign * 60.0 +
                    1e-9));
            total_minutes =
                std::clamp(total_minutes, 0, 1799);
            std::string text{
                qizheng::western::zodiac_sign_name(
                    position->sign)};
            text += ' ';
            text += std::to_string(total_minutes / 60);
            text += "°";
            const int minutes = total_minutes % 60;
            if (minutes < 10) {
                text += '0';
            }
            text += std::to_string(minutes);
            text += "′";
            return text;
        };
        if (!ascendant || !midheaven || !view) {
            std::fprintf(
                stderr, "degree almuten view: %s\n",
                !view ? view.error().c_str()
                      : (!ascendant
                             ? ascendant.error().c_str()
                             : midheaven.error().c_str()));
            ++failures;
        } else {
            std::vector<std::string> expected;
            const auto append =
                [&expected, &sign_text](
                    const char* label,
                    const qizheng::western::DegreeAlmuten&
                        item) {
                    std::string text = label;
                    text += ' ';
                    text += sign_text(item.longitude_deg);
                    text += ' ';
                    if (item.almutens.empty()) {
                        text += "—";
                    } else {
                        for (std::size_t ruler_index = 0;
                             ruler_index <
                             item.almutens.size();
                             ++ruler_index) {
                            if (ruler_index != 0) {
                                text += "、";
                            }
                            text +=
                                qizheng::western::
                                    classical_ruler_name(
                                        item.almutens[ruler_index]);
                        }
                    }
                    expected.push_back(std::move(text));
                };
            append("上升", *ascendant);
            append("中天", *midheaven);
            if (view->entries != expected) {
                std::puts(
                    "degree almuten entries mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "degree almuten join mismatch");
                ++failures;
            }
            if (view->summary !=
                "宫神星 " +
                    std::to_string(expected.size()) +
                    " 点 · " +
                    std::string{ascendant->day_chart
                                    ? "昼盘"
                                    : "夜盘"}) {
                std::puts(
                    "degree almuten summary mismatch");
                ++failures;
            }
            if (view->day_chart != ascendant->day_chart) {
                std::puts(
                    "degree almuten day chart mismatch");
                ++failures;
            }
        }
        auto bad_chart = chart;
        bad_chart.bodies[0].ecliptic.longitude_deg =
            std::nan("");
        if (qizheng::app::
                make_western_degree_almuten_view_model(
                    bad_chart)) {
            std::puts(
                "degree almuten view accepted non-finite sun");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::planetary_joys(chart);
        const auto view =
            qizheng::app::
                make_western_planetary_joy_view_model(
                    chart);
        if (!set || !view) {
            std::fprintf(
                stderr, "planetary joy view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::size_t in_joy = 0;
            std::vector<std::string> expected;
            for (const auto& joy : set->bodies) {
                if (joy.in_joy) {
                    ++in_joy;
                }
                std::string text{
                    qizheng::western::
                        classical_ruler_name(joy.ruler)};
                text += " 喜乐宫 ";
                text += std::to_string(
                    static_cast<unsigned>(joy.joy_house));
                text += "宫 实际 ";
                text += std::to_string(
                    static_cast<unsigned>(joy.actual_house));
                text += "宫 ";
                text += joy.in_joy ? "在喜乐宫"
                                   : "不在喜乐宫";
                expected.push_back(std::move(text));
            }
            if (view->bodies != expected) {
                std::puts(
                    "planetary joy bodies mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->bodies_text != expected_text) {
                std::puts(
                    "planetary joy join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                std::to_string(expected.size()) +
                " 古典行星 · " +
                std::to_string(in_joy) +
                " 颗在喜乐宫";
            if (view->summary != expected_summary) {
                std::puts(
                    "planetary joy summary mismatch");
                ++failures;
            }
        }
        auto bad_chart = chart;
        bad_chart.houses.cusp_longitudes_deg[0] =
            std::nan("");
        if (qizheng::app::
                make_western_planetary_joy_view_model(
                    bad_chart)) {
            std::puts(
                "planetary joy view accepted non-finite cusp");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::dignity_scores(chart);
        const auto view =
            qizheng::app::
                make_western_dignity_score_view_model(
                    chart);
        if (!set || !view) {
            std::fprintf(
                stderr, "dignity score view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            const qizheng::western::DignityScore* best =
                nullptr;
            std::vector<std::string> expected;
            for (const auto& item : set->bodies) {
                if (best == nullptr ||
                    item.score > best->score) {
                    best = &item;
                }
                std::string text{
                    qizheng::western::
                        classical_ruler_name(item.ruler)};
                text += ' ';
                text += std::to_string(item.score);
                text += " 分 ";
                text += item.peregrine ? "游走"
                                       : "非游走";
                expected.push_back(std::move(text));
            }
            if (view->bodies != expected) {
                std::puts(
                    "dignity score bodies mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->bodies_text != expected_text) {
                std::puts(
                    "dignity score join mismatch");
                ++failures;
            }
            if (best != nullptr) {
                const std::string expected_summary =
                    std::string{
                        set->day_chart ? "昼盘" : "夜盘"} +
                    " · 最高 " +
                    std::string{
                        qizheng::western::
                            classical_ruler_name(
                                best->ruler)} +
                    " " +
                    std::to_string(best->score) + " 分";
                if (view->summary != expected_summary ||
                    view->day_chart != set->day_chart) {
                    std::puts(
                        "dignity score summary mismatch");
                    ++failures;
                }
            }
        }
        qizheng::western::DignityOptions bad_options;
        bad_options.triplicity_system =
            static_cast<qizheng::western::TriplicitySystem>(
                99);
        if (qizheng::app::
                make_western_dignity_score_view_model(
                    chart, bad_options)) {
            std::puts(
                "dignity score view accepted invalid system");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::dispositor_chains(chart);
        const auto view =
            qizheng::app::
                make_western_dispositor_view_model(
                    chart);
        if (!set || !view) {
            std::fprintf(
                stderr, "dispositor view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected;
            for (const auto& item : set->chains) {
                std::string text;
                if (item.is_self_disposed) {
                    text = std::string{
                        qizheng::western::
                            classical_ruler_name(
                                item.subject)};
                    text += " 自庙";
                } else {
                    for (std::size_t index = 0;
                         index < item.chain.size();
                         ++index) {
                        if (index != 0) {
                            text += " → ";
                        }
                        text +=
                            qizheng::western::
                                classical_ruler_name(
                                    item.chain[index]);
                    }
                    if (item.termination ==
                        qizheng::western::
                            DispositorTermination::
                                TerminalCycle) {
                        text += " 闭环";
                    }
                }
                expected.push_back(std::move(text));
            }
            if (view->chains != expected) {
                std::puts(
                    "dispositor chains mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->chains_text != expected_text) {
                std::puts(
                    "dispositor join mismatch");
                ++failures;
            }
            std::string finals;
            for (std::size_t index = 0;
                 index < set->final_dispositors.size();
                 ++index) {
                if (index != 0) {
                    finals += "、";
                }
                finals +=
                    qizheng::western::
                        classical_ruler_name(
                            set->final_dispositors[index]);
            }
            if (finals.empty()) {
                finals = "无";
            }
            const std::string expected_summary =
                "7 古典行星 · 终点 " + finals +
                " · 闭环 " +
                std::to_string(set->cycles.size());
            if (view->summary != expected_summary) {
                std::puts(
                    "dispositor summary mismatch");
                ++failures;
            }
        }
        auto bad_chart = chart;
        for (auto& position : bad_chart.bodies) {
            if (position.body == qizheng::Body::Sun) {
                position.ecliptic.longitude_deg =
                    std::nan("");
            }
        }
        if (qizheng::app::
                make_western_dispositor_view_model(
                    bad_chart)) {
            std::puts(
                "dispositor view accepted non-finite sun");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto translations =
            qizheng::western::translations_of_light(
                chart);
        const auto collections =
            qizheng::western::collections_of_light(
                chart);
        const auto view =
            qizheng::app::
                make_western_light_transfer_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        constexpr std::array<std::string_view,
            qizheng::western::kBodyCount>
            kNames = {
                "太阳", "月亮", "水星", "金星",
                "火星", "木星", "土星", "天王星",
                "海王星", "冥王星"};
        const auto body_text = [&](qizheng::Body body) {
            const auto found = std::find(
                qizheng::western::kBodyOrder.begin(),
                qizheng::western::kBodyOrder.end(),
                body);
            if (found ==
                qizheng::western::kBodyOrder.end()) {
                return std::string{};
            }
            return std::string{
                kNames[static_cast<std::size_t>(
                    found -
                    qizheng::western::kBodyOrder
                        .begin())]};
        };
        if (!translations || !collections || !view) {
            std::fprintf(
                stderr, "light transfer view: %s\n",
                !view ? view.error().c_str()
                      : (!translations
                             ? translations.error().c_str()
                             : collections.error().c_str()));
            ++failures;
        } else {
            std::vector<std::string> expected_translations;
            for (const auto& item : *translations) {
                std::string text{
                    body_text(item.translator)};
                text += " 传递 ";
                text += body_text(item.source);
                text += ' ';
                text += qizheng::western::aspect_name(
                    item.source_aspect);
                text += "（" +
                        fixed3(item.source_orb_deg) +
                        "°）→ " +
                        body_text(item.target) + " " +
                        qizheng::western::aspect_name(
                            item.target_aspect) +
                        "（" +
                        fixed3(item.target_orb_deg) +
                        "°）";
                expected_translations.push_back(
                    std::move(text));
            }
            if (view->translations !=
                expected_translations) {
                std::puts(
                    "light transfer translations mismatch");
                ++failures;
            }
            std::vector<std::string> expected_collections;
            for (const auto& item : *collections) {
                std::string text{
                    body_text(item.collector)};
                text += " 收集 ";
                text += body_text(item.first);
                text += ' ';
                text += qizheng::western::aspect_name(
                    item.first_aspect);
                text += "（" +
                        fixed3(item.first_orb_deg) +
                        "°）/ " +
                        body_text(item.second) + " " +
                        qizheng::western::aspect_name(
                            item.second_aspect) +
                        "（" +
                        fixed3(item.second_orb_deg) +
                        "°）";
                expected_collections.push_back(
                    std::move(text));
            }
            if (view->collections !=
                expected_collections) {
                std::puts(
                    "light transfer collections mismatch");
                ++failures;
            }
            std::string expected_translations_text;
            for (std::size_t index = 0;
                 index <
                 expected_translations.size();
                 ++index) {
                if (index != 0) {
                    expected_translations_text += " · ";
                }
                expected_translations_text +=
                    expected_translations[index];
            }
            if (view->translations_text !=
                expected_translations_text) {
                std::puts(
                    "light transfer translations join mismatch");
                ++failures;
            }
            std::string expected_collections_text;
            for (std::size_t index = 0;
                 index <
                 expected_collections.size();
                 ++index) {
                if (index != 0) {
                    expected_collections_text += " · ";
                }
                expected_collections_text +=
                    expected_collections[index];
            }
            if (view->collections_text !=
                expected_collections_text) {
                std::puts(
                    "light transfer collections join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                "传递 " +
                std::to_string(
                    expected_translations.size()) +
                " 条 · 收集 " +
                std::to_string(
                    expected_collections.size()) +
                " 条";
            if (view->summary != expected_summary) {
                std::puts(
                    "light transfer summary mismatch");
                ++failures;
            }
        }
        qizheng::western::AspectOrbs bad_orbs;
        bad_orbs.opposition_deg = -1.0;
        if (qizheng::app::
                make_western_light_transfer_view_model(
                    chart, bad_orbs)) {
            std::puts(
                "light transfer view accepted invalid orb");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::planetary_hayz(chart);
        const auto view =
            qizheng::app::make_western_hayz_view_model(
                chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto gender_text =
            [](qizheng::western::PlanetaryGender gender)
            -> std::string {
            switch (gender) {
                case qizheng::western::
                    PlanetaryGender::Masculine:
                    return "阳";
                case qizheng::western::
                    PlanetaryGender::Feminine:
                    return "阴";
                case qizheng::western::
                    PlanetaryGender::Neutral:
                    return "中性";
            }
            return {};
        };
        if (!set || !view) {
            std::fprintf(
                stderr, "hayz view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::size_t halb_count = 0;
            std::size_t hayz_count = 0;
            std::vector<std::string> expected;
            for (const auto& item : set->bodies) {
                if (item.halb) {
                    ++halb_count;
                }
                if (item.hayz) {
                    ++hayz_count;
                }
                std::string text{
                    qizheng::western::
                        classical_ruler_name(item.ruler)};
                text += ' ';
                text +=
                    qizheng::western::sect_membership_name(
                        item.membership);
                text += ' ';
                text += gender_text(item.gender);
                text += ' ';
                text += qizheng::western::zodiac_sign_name(
                    item.sign);
                text += " 高度 " +
                        fixed3(item.altitude_deg) + "° ";
                text += item.above_horizon ? "地平线上"
                                           : "地平线下";
                if (item.membership ==
                    qizheng::western::SectMembership::
                        Common) {
                    text += " 不判";
                } else {
                    text += item.halb ? " halb" : " 非halb";
                    text += item.hayz ? " hayz" : " 非hayz";
                }
                expected.push_back(std::move(text));
            }
            if (view->bodies != expected) {
                std::puts(
                    "hayz bodies mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->bodies_text != expected_text) {
                std::puts(
                    "hayz join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                std::string{
                    set->sect ==
                            qizheng::western::ChartSect::Day
                        ? "昼盘"
                        : "夜盘"} +
                " · halb " +
                std::to_string(halb_count) +
                " · hayz " +
                std::to_string(hayz_count);
            if (view->summary != expected_summary ||
                view->day_chart !=
                    (set->sect ==
                     qizheng::western::ChartSect::Day)) {
                std::puts(
                    "hayz summary mismatch");
                ++failures;
            }
        }
        auto bad_chart = chart;
        bad_chart.request.location.latitude_deg = 90.0;
        if (qizheng::app::make_western_hayz_view_model(
                bad_chart)) {
            std::puts(
                "hayz view accepted invalid latitude");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::planetary_phases(chart);
        const auto view =
            qizheng::app::
                make_western_planetary_phase_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        constexpr std::array<std::string_view,
            qizheng::western::kBodyCount>
            kNames = {
                "太阳", "月亮", "水星", "金星",
                "火星", "木星", "土星", "天王星",
                "海王星", "冥王星"};
        const auto body_text = [&](qizheng::Body body) {
            const auto found = std::find(
                qizheng::western::kBodyOrder.begin(),
                qizheng::western::kBodyOrder.end(),
                body);
            if (found ==
                qizheng::western::kBodyOrder.end()) {
                return std::string{};
            }
            return std::string{
                kNames[static_cast<std::size_t>(
                    found -
                    qizheng::western::kBodyOrder
                        .begin())]};
        };
        if (!set || !view) {
            std::fprintf(
                stderr, "planetary phase view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::array<std::size_t, 3> counts{};
            std::vector<std::string> expected;
            for (const auto& item : set->bodies) {
                ++counts[static_cast<std::size_t>(
                    item.kind)];
                std::string text{
                    body_text(item.body)};
                text += ' ';
                text += qizheng::western::
                    planetary_phase_kind_name(
                        item.kind);
                text += " 黄经 " +
                        fixed3(item.longitude_deg) +
                        "° 顺行角距 " +
                        fixed3(
                            item.forward_separation_deg) +
                        "°";
                expected.push_back(std::move(text));
            }
            if (view->bodies != expected) {
                std::puts(
                    "planetary phase bodies mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->bodies_text != expected_text) {
                std::puts(
                    "planetary phase join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                "太阳 黄经 " +
                fixed3(set->sun_longitude_deg) +
                "° · 5 曜 · 东出 " +
                std::to_string(counts[0]) +
                " · 西入 " +
                std::to_string(counts[1]) +
                " · 未定 " +
                std::to_string(counts[2]);
            if (view->summary != expected_summary) {
                std::puts(
                    "planetary phase summary mismatch");
                ++failures;
            }
        }
        auto bad_chart = chart;
        for (auto& position : bad_chart.bodies) {
            if (position.body == qizheng::Body::Sun) {
                position.ecliptic.longitude_deg =
                    std::nan("");
            }
        }
        if (qizheng::app::
                make_western_planetary_phase_view_model(
                    bad_chart)) {
            std::puts(
                "planetary phase view accepted non-finite sun");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::accidental_dignities(
                chart);
        const auto view =
            qizheng::app::
                make_western_accidental_dignity_view_model(
                    chart);
        constexpr std::array<std::string_view,
            qizheng::western::kBodyCount>
            kNames = {
                "太阳", "月亮", "水星", "金星",
                "火星", "木星", "土星", "天王星",
                "海王星", "冥王星"};
        const auto body_text = [&](qizheng::Body body) {
            const auto found = std::find(
                qizheng::western::kBodyOrder.begin(),
                qizheng::western::kBodyOrder.end(),
                body);
            if (found ==
                qizheng::western::kBodyOrder.end()) {
                return std::string{};
            }
            return std::string{
                kNames[static_cast<std::size_t>(
                    found -
                    qizheng::western::kBodyOrder
                        .begin())]};
        };
        if (!set || !view) {
            std::fprintf(
                stderr, "accidental dignity view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            const qizheng::western::AccidentalDignity*
                best = nullptr;
            std::vector<std::string> expected;
            for (const auto& item : set->bodies) {
                if (best == nullptr ||
                    item.total_score > best->total_score) {
                    best = &item;
                }
                std::string text{
                    qizheng::western::
                        classical_ruler_name(item.ruler)};
                text += ' ';
                text += std::to_string(
                    static_cast<unsigned>(item.house));
                text += "宫 总分 ";
                text += std::to_string(item.total_score);
                text += " 分";
                for (std::size_t index = 0;
                     index < item.components.size();
                     ++index) {
                    text += index == 0 ? " " : "、";
                    const auto& component =
                        item.components[index];
                    text +=
                        qizheng::western::
                            accidental_dignity_kind_name(
                                component.kind);
                    text += ' ';
                    text += component.weight >= 0 ? "+"
                                                  : "";
                    text += std::to_string(
                        component.weight);
                    if (component.witness) {
                        text += "（" +
                                body_text(
                                    *component.witness) +
                                "）";
                    }
                }
                expected.push_back(std::move(text));
            }
            if (view->bodies != expected) {
                std::puts(
                    "accidental dignity bodies mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->bodies_text != expected_text) {
                std::puts(
                    "accidental dignity join mismatch");
                ++failures;
            }
            if (best != nullptr) {
                const std::string expected_summary =
                    "古典行星 · 最高 " +
                    std::string{
                        qizheng::western::
                            classical_ruler_name(
                                best->ruler)} +
                    " " +
                    std::to_string(best->total_score) +
                    " 分";
                if (view->summary != expected_summary) {
                    std::puts(
                        "accidental dignity summary mismatch");
                    ++failures;
                }
            }
        }
        qizheng::western::AccidentalDignityOptions
            bad_options;
        bad_options.partile_orb_deg = -1.0;
        if (qizheng::app::
                make_western_accidental_dignity_view_model(
                    chart, bad_options)) {
            std::puts(
                "accidental dignity view accepted invalid orb");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                accidental_dignities_with_ephemeris(
                    provider, chart,
                    qizheng::western::NodeModel::TrueNode);
        const auto view =
            qizheng::app::
                make_western_ephemeris_accidental_dignity_view_model(
                    provider, chart);
        constexpr std::array<std::string_view,
            qizheng::western::kBodyCount>
            kNames = {
                "太阳", "月亮", "水星", "金星",
                "火星", "木星", "土星", "天王星",
                "海王星", "冥王星"};
        const auto body_text = [&](qizheng::Body body) {
            const auto found = std::find(
                qizheng::western::kBodyOrder.begin(),
                qizheng::western::kBodyOrder.end(),
                body);
            if (found ==
                qizheng::western::kBodyOrder.end()) {
                return std::string{};
            }
            return std::string{
                kNames[static_cast<std::size_t>(
                    found -
                    qizheng::western::kBodyOrder
                        .begin())]};
        };
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!set || !view) {
            std::fprintf(
                stderr,
                "ephemeris accidental dignity view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            const qizheng::western::AccidentalDignity*
                best = nullptr;
            std::vector<std::string> expected;
            for (const auto& item : set->bodies) {
                if (best == nullptr ||
                    item.total_score > best->total_score) {
                    best = &item;
                }
                std::string text{
                    qizheng::western::
                        classical_ruler_name(item.ruler)};
                text += ' ';
                text += std::to_string(
                    static_cast<unsigned>(item.house));
                text += "宫 总分 ";
                text += std::to_string(item.total_score);
                text += " 分";
                for (std::size_t index = 0;
                     index < item.components.size();
                     ++index) {
                    text += index == 0 ? " " : "、";
                    const auto& component =
                        item.components[index];
                    text +=
                        qizheng::western::
                            accidental_dignity_kind_name(
                                component.kind);
                    text += ' ';
                    text += component.weight >= 0 ? "+"
                                                  : "";
                    text += std::to_string(
                        component.weight);
                    if (component.witness) {
                        text += "（" +
                                body_text(
                                    *component.witness) +
                                "）";
                    }
                }
                expected.push_back(std::move(text));
            }
            if (view->bodies != expected) {
                std::puts(
                    "ephemeris accidental dignity bodies mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->bodies_text != expected_text) {
                std::puts(
                    "ephemeris accidental dignity join mismatch");
                ++failures;
            }
            if (best != nullptr) {
                const std::string expected_summary =
                    "星历偶然 · 最高 " +
                    std::string{
                        qizheng::western::
                            classical_ruler_name(
                                best->ruler)} +
                    " " +
                    std::to_string(best->total_score) +
                    " 分";
                if (view->summary != expected_summary) {
                    std::puts(
                        "ephemeris accidental dignity summary mismatch");
                    ++failures;
                }
            }
            std::vector<std::string> expected_points;
            const auto add_point =
                [&expected_points, &fixed3](
                    std::string_view label, double longitude) {
                    expected_points.push_back(
                        std::string{label} + " 黄经 " +
                        fixed3(longitude) + "°");
                };
            add_point("北交点",
                      set->north_node_longitude_deg);
            add_point("南交点",
                      set->south_node_longitude_deg);
            add_point(
                qizheng::western::fixed_star_name(
                    qizheng::western::FixedStar::Regulus),
                set->regulus_longitude_deg);
            add_point(
                qizheng::western::fixed_star_name(
                    qizheng::western::FixedStar::Spica),
                set->spica_longitude_deg);
            add_point(
                qizheng::western::fixed_star_name(
                    qizheng::western::FixedStar::Algol),
                set->algol_longitude_deg);
            if (view->points != expected_points) {
                std::puts(
                    "ephemeris accidental points mismatch");
                ++failures;
            }
            std::string expected_points_text;
            for (std::size_t index = 0;
                 index < expected_points.size(); ++index) {
                if (index != 0) {
                    expected_points_text += " · ";
                }
                expected_points_text +=
                    expected_points[index];
            }
            if (view->points_text != expected_points_text) {
                std::puts(
                    "ephemeris accidental points join mismatch");
                ++failures;
            }
        }
        qizheng::western::
            EphemerisAccidentalDignityOptions bad_options;
        bad_options.node_orb_deg = -1.0;
        if (qizheng::app::
                make_western_ephemeris_accidental_dignity_view_model(
                    provider, chart, bad_options)) {
            std::puts(
                "ephemeris accidental dignity view accepted invalid orb");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::dignity_totals(chart);
        const auto view =
            qizheng::app::
                make_western_dignity_total_view_model(
                    chart);
        if (!set || !view) {
            std::fprintf(
                stderr, "dignity total view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            const qizheng::western::DignityTotal* best =
                nullptr;
            std::vector<std::string> expected;
            for (const auto& item : set->bodies) {
                if (best == nullptr ||
                    item.total_score > best->total_score) {
                    best = &item;
                }
                std::string text{
                    qizheng::western::
                        classical_ruler_name(item.ruler)};
                text += " 必然 " +
                        std::to_string(
                            item.essential_score);
                text += " · 互容 " +
                        std::to_string(
                            item.mutual_reception_score);
                text += " · 偶然 " +
                        std::to_string(
                            item.accidental_score);
                text += " · 合计 " +
                        std::to_string(item.total_score);
                expected.push_back(std::move(text));
            }
            if (view->bodies != expected) {
                std::puts(
                    "dignity total bodies mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->bodies_text != expected_text) {
                std::puts(
                    "dignity total join mismatch");
                ++failures;
            }
            if (best != nullptr) {
                const std::string expected_summary =
                    "7 古典行星 · 最高 " +
                    std::string{
                        qizheng::western::
                            classical_ruler_name(
                                best->ruler)} +
                    " " +
                    std::to_string(best->total_score) +
                    " 分";
                if (view->summary != expected_summary) {
                    std::puts(
                        "dignity total summary mismatch");
                    ++failures;
                }
            }
        }
        qizheng::western::DignityTotalOptions bad_options;
        bad_options.accidental.partile_orb_deg = -1.0;
        if (qizheng::app::
                make_western_dignity_total_view_model(
                    chart, bad_options)) {
            std::puts(
                "dignity total view accepted invalid orb");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                dignity_totals_with_ephemeris(
                    provider, chart,
                    qizheng::western::NodeModel::TrueNode);
        const auto view =
            qizheng::app::
                make_western_ephemeris_dignity_total_view_model(
                    provider, chart);
        if (!set || !view) {
            std::fprintf(
                stderr,
                "ephemeris dignity total view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            const qizheng::western::DignityTotal* best =
                nullptr;
            std::vector<std::string> expected;
            for (const auto& item : set->bodies) {
                if (best == nullptr ||
                    item.total_score > best->total_score) {
                    best = &item;
                }
                std::string text{
                    qizheng::western::
                        classical_ruler_name(item.ruler)};
                text += " 必然 " +
                        std::to_string(
                            item.essential_score);
                text += " · 互容 " +
                        std::to_string(
                            item.mutual_reception_score);
                text += " · 偶然 " +
                        std::to_string(
                            item.accidental_score);
                text += " · 合计 " +
                        std::to_string(item.total_score);
                expected.push_back(std::move(text));
            }
            if (view->bodies != expected) {
                std::puts(
                    "ephemeris dignity total bodies mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->bodies_text != expected_text) {
                std::puts(
                    "ephemeris dignity total join mismatch");
                ++failures;
            }
            if (best != nullptr) {
                const std::string expected_summary =
                    "星历合计 7 古典行星 · 最高 " +
                    std::string{
                        qizheng::western::
                            classical_ruler_name(
                                best->ruler)} +
                    " " +
                    std::to_string(best->total_score) +
                    " 分";
                if (view->summary != expected_summary) {
                    std::puts(
                        "ephemeris dignity total summary mismatch");
                    ++failures;
                }
            }
        }
        qizheng::western::
            EphemerisDignityTotalOptions bad_options;
        bad_options.node_orb_deg = -1.0;
        if (qizheng::app::
                make_western_ephemeris_dignity_total_view_model(
                    provider, chart, bad_options)) {
            std::puts(
                "ephemeris dignity total view accepted invalid orb");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto malefic =
            qizheng::western::besiegements(chart);
        const auto benefic =
            qizheng::western::benefic_besiegements(chart);
        const auto view =
            qizheng::app::
                make_western_besiegement_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        constexpr std::array<std::string_view,
            qizheng::western::kBodyCount>
            kNames = {
                "太阳", "月亮", "水星", "金星",
                "火星", "木星", "土星", "天王星",
                "海王星", "冥王星"};
        const auto body_text = [&](qizheng::Body body) {
            const auto found = std::find(
                qizheng::western::kBodyOrder.begin(),
                qizheng::western::kBodyOrder.end(),
                body);
            if (found ==
                qizheng::western::kBodyOrder.end()) {
                return std::string{};
            }
            return std::string{
                kNames[static_cast<std::size_t>(
                    found -
                    qizheng::western::kBodyOrder
                        .begin())]};
        };
        const auto format =
            [&](const qizheng::western::Besiegement& item,
                const char* verb) {
                return body_text(item.target) + " " +
                       verb + " 后 " +
                       body_text(item.behind) + " " +
                       fixed3(item.behind_gap_deg) +
                       "° 前 " +
                       body_text(item.ahead) + " " +
                       fixed3(item.ahead_gap_deg) + "°";
            };
        if (!malefic || !benefic || !view) {
            std::fprintf(
                stderr, "besiegement view: %s\n",
                !view ? view.error().c_str()
                      : (!malefic
                             ? malefic.error().c_str()
                             : benefic.error().c_str()));
            ++failures;
        } else {
            std::vector<std::string> expected_malefic;
            for (const auto& item : *malefic) {
                expected_malefic.push_back(
                    format(item, "夹宫"));
            }
            if (view->besiegements !=
                expected_malefic) {
                std::puts(
                    "besiegement malefic mismatch");
                ++failures;
            }
            std::vector<std::string> expected_benefic;
            for (const auto& item : *benefic) {
                expected_benefic.push_back(
                    format(item, "围合"));
            }
            if (view->benefic_besiegements !=
                expected_benefic) {
                std::puts(
                    "besiegement benefic mismatch");
                ++failures;
            }
            std::string expected_malefic_text;
            for (std::size_t index = 0;
                 index < expected_malefic.size();
                 ++index) {
                if (index != 0) {
                    expected_malefic_text += " · ";
                }
                expected_malefic_text +=
                    expected_malefic[index];
            }
            if (view->besiegements_text !=
                expected_malefic_text) {
                std::puts(
                    "besiegement malefic join mismatch");
                ++failures;
            }
            std::string expected_benefic_text;
            for (std::size_t index = 0;
                 index < expected_benefic.size();
                 ++index) {
                if (index != 0) {
                    expected_benefic_text += " · ";
                }
                expected_benefic_text +=
                    expected_benefic[index];
            }
            if (view->benefic_besiegements_text !=
                expected_benefic_text) {
                std::puts(
                    "besiegement benefic join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                "凶星夹宫 " +
                std::to_string(
                    expected_malefic.size()) +
                " 条 · 吉星围合 " +
                std::to_string(
                    expected_benefic.size()) +
                " 条";
            if (view->summary != expected_summary) {
                std::puts(
                    "besiegement summary mismatch");
                ++failures;
            }
        }
        qizheng::western::BesiegementOptions bad_options;
        bad_options.orb_deg = -1.0;
        if (qizheng::app::
                make_western_besiegement_view_model(
                    chart, bad_options)) {
            std::puts(
                "besiegement view accepted invalid orb");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::ray_besiegements(chart);
        const auto view =
            qizheng::app::
                make_western_ray_besiegement_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        constexpr std::array<std::string_view,
            qizheng::western::kBodyCount>
            kNames = {
                "太阳", "月亮", "水星", "金星",
                "火星", "木星", "土星", "天王星",
                "海王星", "冥王星"};
        const auto body_text = [&](qizheng::Body body) {
            const auto found = std::find(
                qizheng::western::kBodyOrder.begin(),
                qizheng::western::kBodyOrder.end(),
                body);
            if (found ==
                qizheng::western::kBodyOrder.end()) {
                return std::string{};
            }
            return std::string{
                kNames[static_cast<std::size_t>(
                    found -
                    qizheng::western::kBodyOrder
                        .begin())]};
        };
        if (!set || !view) {
            std::fprintf(
                stderr, "ray besiegement view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected;
            for (const auto& item : *set) {
                std::string text{
                    body_text(item.target)};
                text += " 光线围攻 离 " +
                        body_text(item.separating_from) +
                        " " +
                        std::string{
                            qizheng::western::aspect_name(
                                item.separating_aspect)} +
                        " " +
                        fixed3(item.separating_orb_deg) +
                        "° 入 " +
                        body_text(item.applying_to) +
                        " " +
                        std::string{
                            qizheng::western::aspect_name(
                                item.applying_aspect)} +
                        " " +
                        fixed3(item.applying_orb_deg) +
                        "°";
                expected.push_back(std::move(text));
            }
            if (view->ray_besiegements != expected) {
                std::puts(
                    "ray besiegement entries mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->ray_besiegements_text !=
                expected_text) {
                std::puts(
                    "ray besiegement join mismatch");
                ++failures;
            }
            if (view->summary !=
                "凶星光线围攻 " +
                    std::to_string(expected.size()) +
                    " 条") {
                std::puts(
                    "ray besiegement summary mismatch");
                ++failures;
            }
        }
        qizheng::western::RayBesiegementOptions bad_options;
        bad_options.conjunction_deg = -1.0;
        if (qizheng::app::
                make_western_ray_besiegement_view_model(
                    chart, bad_options)) {
            std::puts(
                "ray besiegement view accepted invalid orb");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::al_biruni_besiegements(
                chart);
        const auto view =
            qizheng::app::
                make_western_al_biruni_besiegement_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        constexpr std::array<std::string_view,
            qizheng::western::kBodyCount>
            kNames = {
                "太阳", "月亮", "水星", "金星",
                "火星", "木星", "土星", "天王星",
                "海王星", "冥王星"};
        const auto body_text = [&](qizheng::Body body) {
            const auto found = std::find(
                qizheng::western::kBodyOrder.begin(),
                qizheng::western::kBodyOrder.end(),
                body);
            if (found ==
                qizheng::western::kBodyOrder.end()) {
                return std::string{};
            }
            return std::string{
                kNames[static_cast<std::size_t>(
                    found -
                    qizheng::western::kBodyOrder
                        .begin())]};
        };
        const auto kind_text =
            [](qizheng::western::AlBiruniBesiegementKind
                   kind) -> std::string_view {
            switch (kind) {
                case qizheng::western::
                    AlBiruniBesiegementKind::SameSign:
                    return "同星座";
                case qizheng::western::
                    AlBiruniBesiegementKind::
                        NeighbouringSigns:
                    return "相邻星座";
            }
            return {};
        };
        if (!set || !view) {
            std::fprintf(
                stderr, "al-Biruni besiegement view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected;
            for (const auto& item : *set) {
                std::string text{
                    body_text(item.target)};
                text += ' ';
                text += kind_text(item.kind);
                text += " 后 ";
                text += body_text(item.behind);
                text += ' ' +
                        fixed3(item.behind_gap_deg) +
                        "° 前 ";
                text += body_text(item.ahead);
                text += ' ' +
                        fixed3(item.ahead_gap_deg) +
                        "°";
                expected.push_back(std::move(text));
            }
            if (view->entries != expected) {
                std::puts(
                    "al-Biruni besiegement entries mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "al-Biruni besiegement join mismatch");
                ++failures;
            }
            if (view->summary !=
                "al-Biruni 围困 " +
                    std::to_string(expected.size()) +
                    " 条 · 凶星") {
                std::puts(
                    "al-Biruni besiegement summary mismatch");
                ++failures;
            }
        }
        qizheng::western::AlBiruniBesiegementOptions
            bad_options;
        bad_options.pair =
            static_cast<
                qizheng::western::AlBiruniBesiegementPair>(
                99);
        if (qizheng::app::
                make_western_al_biruni_besiegement_view_model(
                    chart, bad_options)) {
            std::puts(
                "al-Biruni besiegement view accepted invalid pair");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                al_biruni_ray_besiegements(chart);
        const auto view =
            qizheng::app::
                make_western_al_biruni_ray_besiegement_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        constexpr std::array<std::string_view,
            qizheng::western::kBodyCount>
            kNames = {
                "太阳", "月亮", "水星", "金星",
                "火星", "木星", "土星", "天王星",
                "海王星", "冥王星"};
        const auto body_text = [&](qizheng::Body body) {
            const auto found = std::find(
                qizheng::western::kBodyOrder.begin(),
                qizheng::western::kBodyOrder.end(),
                body);
            if (found ==
                qizheng::western::kBodyOrder.end()) {
                return std::string{};
            }
            return std::string{
                kNames[static_cast<std::size_t>(
                    found -
                    qizheng::western::kBodyOrder
                        .begin())]};
        };
        if (!set || !view) {
            std::fprintf(
                stderr,
                "al-Biruni ray besiegement view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected;
            for (const auto& item : *set) {
                std::string text{
                    body_text(item.target)};
                text += ' ';
                text +=
                    qizheng::western::aspect_name(
                        item.aspect);
                text += " 前 ";
                text += body_text(item.ahead);
                text += ' ' +
                        fixed3(item.ahead_gap_deg) +
                        "° 后 ";
                text += body_text(item.behind);
                text += ' ' +
                        fixed3(item.behind_gap_deg) +
                        "°";
                expected.push_back(std::move(text));
            }
            if (view->entries != expected) {
                std::puts(
                    "al-Biruni ray besiegement entries mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "al-Biruni ray besiegement join mismatch");
                ++failures;
            }
            if (view->summary !=
                "al-Biruni 光线围困 " +
                    std::to_string(expected.size()) +
                    " 条 · 凶星") {
                std::puts(
                    "al-Biruni ray besiegement summary mismatch");
                ++failures;
            }
        }
        qizheng::western::AlBiruniRayBesiegementOptions
            bad_options;
        bad_options.sextile_deg = -1.0;
        if (qizheng::app::
                make_western_al_biruni_ray_besiegement_view_model(
                    chart, bad_options)) {
            std::puts(
                "al-Biruni ray besiegement view accepted invalid orb");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::enclosure_interventions(
                chart);
        const auto view =
            qizheng::app::
                make_western_enclosure_intervention_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        constexpr std::array<std::string_view,
            qizheng::western::kBodyCount>
            kNames = {
                "太阳", "月亮", "水星", "金星",
                "火星", "木星", "土星", "天王星",
                "海王星", "冥王星"};
        const auto body_text = [&](qizheng::Body body) {
            const auto found = std::find(
                qizheng::western::kBodyOrder.begin(),
                qizheng::western::kBodyOrder.end(),
                body);
            if (found ==
                qizheng::western::kBodyOrder.end()) {
                return std::string{};
            }
            return std::string{
                kNames[static_cast<std::size_t>(
                    found -
                    qizheng::western::kBodyOrder
                        .begin())]};
        };
        if (!set || !view) {
            std::fprintf(
                stderr, "enclosure intervention view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected;
            for (const auto& item : *set) {
                std::string text{
                    body_text(item.target)};
                text += ' ';
                text += body_text(item.intervenor);
                text += ' ';
                text +=
                    qizheng::western::aspect_name(
                        item.aspect);
                text += " 干预 落点 " +
                        fixed3(
                            item.point_longitude_deg) +
                        "° 偏移 ";
                if (item.offset_from_target_deg >
                    0.0) {
                    text += '+';
                }
                text += fixed3(
                            item.offset_from_target_deg) +
                        "° 容许 " +
                        fixed3(item.orb_deg) + "°";
                expected.push_back(std::move(text));
            }
            if (view->entries != expected) {
                std::puts(
                    "enclosure intervention entries mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "enclosure intervention join mismatch");
                ++failures;
            }
            if (view->summary !=
                "围困干预 " +
                    std::to_string(expected.size()) +
                    " 条 · 凶星") {
                std::puts(
                    "enclosure intervention summary mismatch");
                ++failures;
            }
        }
        qizheng::western::EnclosureInterventionOptions
            bad_options;
        bad_options.orb_deg = -1.0;
        if (qizheng::app::
                make_western_enclosure_intervention_view_model(
                    chart, bad_options)) {
            std::puts(
                "enclosure intervention view accepted invalid orb");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::containments(chart);
        const auto view =
            qizheng::app::
                make_western_containment_view_model(
                    chart);
        constexpr std::array<std::string_view,
            qizheng::western::kBodyCount>
            kNames = {
                "太阳", "月亮", "水星", "金星",
                "火星", "木星", "土星", "天王星",
                "海王星", "冥王星"};
        const auto body_text = [&](qizheng::Body body) {
            const auto found = std::find(
                qizheng::western::kBodyOrder.begin(),
                qizheng::western::kBodyOrder.end(),
                body);
            if (found ==
                qizheng::western::kBodyOrder.end()) {
                return std::string{};
            }
            return std::string{
                kNames[static_cast<std::size_t>(
                    found -
                    qizheng::western::kBodyOrder
                        .begin())]};
        };
        if (!set || !view) {
            std::fprintf(
                stderr, "containment view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected;
            for (const auto& item : *set) {
                std::string text{
                    body_text(item.target)};
                text += " 被 ";
                text += body_text(item.encloser);
                text += " 遏制 目标 ";
                text +=
                    qizheng::western::zodiac_sign_name(
                        item.target_sign);
                text += " 后 ";
                text +=
                    qizheng::western::zodiac_sign_name(
                        item.behind_sign);
                text += ' ';
                text +=
                    qizheng::western::aspect_name(
                        item.behind_aspect);
                text += " 前 ";
                text +=
                    qizheng::western::zodiac_sign_name(
                        item.ahead_sign);
                text += ' ';
                text +=
                    qizheng::western::aspect_name(
                        item.ahead_aspect);
                expected.push_back(std::move(text));
            }
            if (view->entries != expected) {
                std::puts(
                    "containment entries mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "containment join mismatch");
                ++failures;
            }
            if (view->summary !=
                "遏制 " +
                    std::to_string(expected.size()) +
                    " 条") {
                std::puts(
                    "containment summary mismatch");
                ++failures;
            }
        }
        auto bad_chart = chart;
        bad_chart.bodies[0].ecliptic.longitude_deg =
            std::nan("");
        if (qizheng::app::
                make_western_containment_view_model(
                    bad_chart)) {
            std::puts(
                "containment view accepted non-finite longitude");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                unmitigated_besiegements(chart);
        const auto view =
            qizheng::app::
                make_western_unmitigated_besiegement_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        constexpr std::array<std::string_view,
            qizheng::western::kBodyCount>
            kNames = {
                "太阳", "月亮", "水星", "金星",
                "火星", "木星", "土星", "天王星",
                "海王星", "冥王星"};
        const auto body_text = [&](qizheng::Body body) {
            const auto found = std::find(
                qizheng::western::kBodyOrder.begin(),
                qizheng::western::kBodyOrder.end(),
                body);
            if (found ==
                qizheng::western::kBodyOrder.end()) {
                return std::string{};
            }
            return std::string{
                kNames[static_cast<std::size_t>(
                    found -
                    qizheng::western::kBodyOrder
                        .begin())]};
        };
        if (!set || !view) {
            std::fprintf(
                stderr,
                "unmitigated besiegement view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected;
            for (const auto& item : *set) {
                std::string text{
                    body_text(item.target)};
                text += " 夹宫 后 ";
                text += body_text(item.behind);
                text += ' ' +
                        fixed3(item.behind_gap_deg) +
                        "° 前 ";
                text += body_text(item.ahead);
                text += ' ' +
                        fixed3(item.ahead_gap_deg) +
                        "°";
                expected.push_back(std::move(text));
            }
            if (view->entries != expected) {
                std::puts(
                    "unmitigated besiegement entries mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "unmitigated besiegement join mismatch");
                ++failures;
            }
            if (view->summary !=
                "围攻虐待 " +
                    std::to_string(expected.size()) +
                    " 条 · 凶星") {
                std::puts(
                    "unmitigated besiegement summary mismatch");
                ++failures;
            }
        }
        qizheng::western::UnmitigatedBesiegementOptions
            bad_options;
        bad_options.body_orb_deg = -1.0;
        if (qizheng::app::
                make_western_unmitigated_besiegement_view_model(
                    chart, bad_options)) {
            std::puts(
                "unmitigated besiegement view accepted invalid orb");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::antiscion_positions(
                chart);
        const auto view =
            qizheng::app::
                make_western_antiscion_position_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!set || !view) {
            std::fprintf(
                stderr, "antiscion position view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected;
            for (const auto& item : set->positions) {
                std::string text{
                    qizheng::western::chart_point_name(
                        item.point)};
                text += " 黄经 " +
                        fixed3(item.longitude_deg) +
                        "° 映点 " +
                        fixed3(
                            item.antiscion_longitude_deg) +
                        "° ";
                text += qizheng::western::zodiac_sign_name(
                    item.antiscion_zodiac.sign);
                text += ' ';
                text += std::to_string(
                    item.antiscion_house);
                text += "宫 对映点 " +
                        fixed3(
                            item.contra_antiscion_longitude_deg) +
                        "° ";
                text += qizheng::western::zodiac_sign_name(
                    item.contra_antiscion_zodiac.sign);
                text += ' ';
                text += std::to_string(
                    item.contra_antiscion_house);
                text += "宫";
                expected.push_back(std::move(text));
            }
            if (view->entries != expected) {
                std::puts(
                    "antiscion position entries mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "antiscion position join mismatch");
                ++failures;
            }
            if (view->summary !=
                "映点位置 " +
                    std::to_string(expected.size()) +
                    " 点") {
                std::puts(
                    "antiscion position summary mismatch");
                ++failures;
            }
        }
        auto bad_chart = chart;
        bad_chart.bodies[0].ecliptic.longitude_deg =
            std::nan("");
        if (qizheng::app::
                make_western_antiscion_position_view_model(
                    bad_chart)) {
            std::puts(
                "antiscion position view accepted non-finite sun");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::antiscion_contacts(
                chart);
        const auto view =
            qizheng::app::
                make_western_antiscion_contact_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!set || !view) {
            std::fprintf(
                stderr, "antiscion contact view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected;
            for (const auto& item : set->contacts) {
                std::string text{
                    qizheng::western::chart_point_name(
                        item.first)};
                text += " 与 ";
                text += qizheng::western::chart_point_name(
                    item.second);
                text += ' ';
                text += qizheng::western::antiscion_kind_name(
                    item.kind);
                text += " 接触 反射 " +
                        fixed3(
                            item.reflected_longitude_deg) +
                        "° 容许 " +
                        fixed3(item.orb_deg) + "°";
                expected.push_back(std::move(text));
            }
            if (view->entries != expected) {
                std::puts(
                    "antiscion contact entries mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "antiscion contact join mismatch");
                ++failures;
            }
            if (view->summary !=
                "映点接触 " +
                    std::to_string(expected.size()) +
                    " 条 · 容许 " +
                    fixed3(set->allowed_orb_deg) +
                    "°") {
                std::puts(
                    "antiscion contact summary mismatch");
                ++failures;
            }
        }
        qizheng::western::AntiscionContactOptions
            bad_options;
        bad_options.orb_deg = -1.0;
        if (qizheng::app::
                make_western_antiscion_contact_view_model(
                    chart, bad_options)) {
            std::puts(
                "antiscion contact view accepted invalid orb");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::declination_positions(
                chart);
        const auto view =
            qizheng::app::
                make_western_declination_position_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!set || !view) {
            std::fprintf(
                stderr, "declination position view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected;
            for (const auto& item : set->positions) {
                std::string text{
                    qizheng::western::chart_point_name(
                        item.point)};
                text += " 黄经 " +
                        fixed3(item.longitude_deg) +
                        "° 黄纬 " +
                        fixed3(item.latitude_deg) +
                        "° 赤纬 " +
                        fixed3(item.declination_deg) +
                        "°";
                expected.push_back(std::move(text));
            }
            if (view->entries != expected) {
                std::puts(
                    "declination position entries mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "declination position join mismatch");
                ++failures;
            }
            if (view->summary !=
                "赤纬位置 " +
                    std::to_string(expected.size()) +
                    " 点") {
                std::puts(
                    "declination position summary mismatch");
                ++failures;
            }
        }
        auto bad_chart = chart;
        bad_chart.bodies[0].ecliptic.longitude_deg =
            std::nan("");
        if (qizheng::app::
                make_western_declination_position_view_model(
                    bad_chart)) {
            std::puts(
                "declination position view accepted non-finite sun");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::declination_aspects(
                chart);
        const auto view =
            qizheng::app::
                make_western_declination_aspect_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!set || !view) {
            std::fprintf(
                stderr, "declination aspect view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected;
            for (const auto& item : set->aspects) {
                std::string text{
                    qizheng::western::chart_point_name(
                        item.first)};
                text += " 与 ";
                text += qizheng::western::chart_point_name(
                    item.second);
                text += ' ';
                text +=
                    qizheng::western::
                        declination_aspect_kind_name(
                            item.kind);
                text += " 赤纬 " +
                        fixed3(
                            item.first_declination_deg) +
                        "°/" +
                        fixed3(
                            item.second_declination_deg) +
                        "° 容许 " +
                        fixed3(item.orb_deg) + "°";
                expected.push_back(std::move(text));
            }
            if (view->entries != expected) {
                std::puts(
                    "declination aspect entries mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "declination aspect join mismatch");
                ++failures;
            }
            if (view->summary !=
                "赤纬相位 " +
                    std::to_string(expected.size()) +
                    " 条 · 容许 " +
                    fixed3(set->allowed_orb_deg) +
                    "°") {
                std::puts(
                    "declination aspect summary mismatch");
                ++failures;
            }
        }
        qizheng::western::DeclinationAspectOptions
            bad_options;
        bad_options.orb_deg = -1.0;
        if (qizheng::app::
                make_western_declination_aspect_view_model(
                    chart, bad_options)) {
            std::puts(
                "declination aspect view accepted invalid orb");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::house_cusp_antiscia(
                chart);
        const auto view =
            qizheng::app::
                make_western_house_cusp_antiscion_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!set || !view) {
            std::fprintf(
                stderr,
                "house cusp antiscion view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected;
            for (const auto& item : set->positions) {
                std::string text =
                    std::to_string(item.house) +
                    "宫 黄经 " +
                    fixed3(item.longitude_deg) +
                    "° 映点 " +
                    fixed3(
                        item.antiscion_longitude_deg) +
                    "° ";
                text +=
                    qizheng::western::zodiac_sign_name(
                        item.antiscion_zodiac.sign);
                text += ' ';
                text += std::to_string(
                    item.antiscion_house);
                text += "宫 对映点 " +
                        fixed3(
                            item.contra_antiscion_longitude_deg) +
                        "° ";
                text +=
                    qizheng::western::zodiac_sign_name(
                        item.contra_antiscion_zodiac.sign);
                text += ' ';
                text += std::to_string(
                    item.contra_antiscion_house);
                text += "宫";
                expected.push_back(std::move(text));
            }
            if (view->entries != expected) {
                std::puts(
                    "house cusp antiscion entries mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "house cusp antiscion join mismatch");
                ++failures;
            }
            if (view->summary !=
                "宫头映点 " +
                    std::to_string(expected.size()) +
                    " 宫") {
                std::puts(
                    "house cusp antiscion summary mismatch");
                ++failures;
            }
        }
        auto bad_chart = chart;
        bad_chart.houses.cusp_longitudes_deg[0] =
            std::nan("");
        if (qizheng::app::
                make_western_house_cusp_antiscion_view_model(
                    bad_chart)) {
            std::puts(
                "house cusp antiscion view accepted non-finite cusp");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                house_cusp_declinations(chart);
        const auto view =
            qizheng::app::
                make_western_house_cusp_declination_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!set || !view) {
            std::fprintf(
                stderr,
                "house cusp declination view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected;
            for (const auto& item : set->positions) {
                std::string text =
                    std::to_string(item.house) +
                    "宫 黄经 " +
                    fixed3(item.longitude_deg) +
                    "° 赤纬 " +
                    fixed3(item.declination_deg) +
                    "°";
                expected.push_back(std::move(text));
            }
            if (view->entries != expected) {
                std::puts(
                    "house cusp declination entries mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "house cusp declination join mismatch");
                ++failures;
            }
            if (view->summary !=
                "宫头赤纬 " +
                    std::to_string(expected.size()) +
                    " 宫") {
                std::puts(
                    "house cusp declination summary mismatch");
                ++failures;
            }
        }
        auto bad_chart = chart;
        bad_chart.houses.cusp_longitudes_deg[0] =
            std::nan("");
        if (qizheng::app::
                make_western_house_cusp_declination_view_model(
                    bad_chart)) {
            std::puts(
                "house cusp declination view accepted non-finite cusp");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                house_cusp_declination_aspects(chart);
        const auto view =
            qizheng::app::
                make_western_house_cusp_declination_aspect_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!set || !view) {
            std::fprintf(
                stderr,
                "house cusp declination aspect view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected;
            for (const auto& item : set->aspects) {
                std::string text =
                    std::to_string(item.house) +
                    "宫 与 ";
                text +=
                    qizheng::western::chart_point_name(
                        item.point);
                text += ' ';
                text +=
                    qizheng::western::
                        declination_aspect_kind_name(
                            item.kind);
                text += " 赤纬 " +
                        fixed3(
                            item.cusp_declination_deg) +
                        "°/" +
                        fixed3(
                            item.point_declination_deg) +
                        "° 容许 " +
                        fixed3(item.orb_deg) + "°";
                expected.push_back(std::move(text));
            }
            if (view->entries != expected) {
                std::puts(
                    "house cusp declination aspect entries mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "house cusp declination aspect join mismatch");
                ++failures;
            }
            if (view->summary !=
                "宫头赤纬相位 " +
                    std::to_string(expected.size()) +
                    " 条 · 容许 " +
                    fixed3(set->allowed_orb_deg) +
                    "°") {
                std::puts(
                    "house cusp declination aspect summary mismatch");
                ++failures;
            }
        }
        qizheng::western::
            HouseCuspDeclinationAspectOptions
                bad_options;
        bad_options.orb_deg = -1.0;
        if (qizheng::app::
                make_western_house_cusp_declination_aspect_view_model(
                    chart, bad_options)) {
            std::puts(
                "house cusp declination aspect view accepted invalid orb");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::antiscion_aspects(chart);
        const auto view =
            qizheng::app::
                make_western_antiscion_aspect_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!set || !view) {
            std::fprintf(
                stderr,
                "antiscion aspect view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected;
            for (const auto& item : set->aspects) {
                std::string text;
                text +=
                    qizheng::western::chart_point_name(
                        item.first);
                text += " 与 ";
                text +=
                    qizheng::western::chart_point_name(
                        item.second);
                text += ' ';
                text +=
                    qizheng::western::antiscion_kind_name(
                        item.kind);
                text += ' ';
                text +=
                    qizheng::western::aspect_name(
                        item.aspect);
                text += " 反射黄经 " +
                        fixed3(
                            item.reflected_longitude_deg) +
                        "° 精确 " +
                        fixed3(item.exact_angle_deg) +
                        "° 角距 " +
                        fixed3(item.separation_deg) +
                        "° 容许 " +
                        fixed3(item.orb_deg) + "°";
                expected.push_back(std::move(text));
            }
            if (view->entries != expected) {
                std::puts(
                    "antiscion aspect entries mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "antiscion aspect join mismatch");
                ++failures;
            }
            if (view->summary !=
                "映点相位 " +
                    std::to_string(expected.size()) +
                    " 条") {
                std::puts(
                    "antiscion aspect summary mismatch");
                ++failures;
            }
        }
        qizheng::western::AntiscionAspectOptions
            bad_options;
        bad_options.aspect_orbs.conjunction_deg = -1.0;
        if (qizheng::app::
                make_western_antiscion_aspect_view_model(
                    chart, bad_options)) {
            std::puts(
                "antiscion aspect view accepted invalid orb");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                house_cusp_antiscion_aspects(chart);
        const auto view =
            qizheng::app::
                make_western_house_cusp_antiscion_aspect_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!set || !view) {
            std::fprintf(
                stderr,
                "house cusp antiscion aspect view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected;
            for (const auto& item : set->aspects) {
                std::string text =
                    std::to_string(item.house) +
                    "宫 与 ";
                text +=
                    qizheng::western::chart_point_name(
                        item.point);
                text += ' ';
                text +=
                    qizheng::western::antiscion_kind_name(
                        item.kind);
                text += ' ';
                text +=
                    qizheng::western::aspect_name(
                        item.aspect);
                text += " 反射黄经 " +
                        fixed3(
                            item.reflected_longitude_deg) +
                        "° 精确 " +
                        fixed3(item.exact_angle_deg) +
                        "° 角距 " +
                        fixed3(item.separation_deg) +
                        "° 容许 " +
                        fixed3(item.orb_deg) + "°";
                expected.push_back(std::move(text));
            }
            if (view->entries != expected) {
                std::puts(
                    "house cusp antiscion aspect entries mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "house cusp antiscion aspect join mismatch");
                ++failures;
            }
            if (view->summary !=
                "宫头映点相位 " +
                    std::to_string(expected.size()) + " 条") {
                std::puts(
                    "house cusp antiscion aspect summary mismatch");
                ++failures;
            }
        }
        qizheng::western::
            HouseCuspAntiscionAspectOptions
                bad_options;
        bad_options.aspect_orbs.conjunction_deg = -1.0;
        if (qizheng::app::
                make_western_house_cusp_antiscion_aspect_view_model(
                    chart, bad_options)) {
            std::puts(
                "house cusp antiscion aspect view accepted invalid orb");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                special_degree_positions(chart);
        const auto view =
            qizheng::app::
                make_western_special_degree_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!set || !view) {
            std::fprintf(
                stderr,
                "special degree view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected;
            for (const auto& item : set->positions) {
                std::string text;
                text +=
                    qizheng::western::chart_point_name(
                        item.point);
                text += " 黄经 " +
                        fixed3(item.info.longitude_deg) +
                        "° ";
                text += qizheng::western::zodiac_sign_name(
                    item.info.zodiac.sign);
                text += ' ';
                text += fixed3(
                    item.info.zodiac.degree_in_sign);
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
                expected.push_back(std::move(text));
            }
            if (view->entries != expected) {
                std::puts(
                    "special degree entries mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "special degree join mismatch");
                ++failures;
            }
            if (view->summary !=
                "特殊度数 " +
                    std::to_string(expected.size()) + " 点") {
                std::puts(
                    "special degree summary mismatch");
                ++failures;
            }
        }
        auto bad_chart = chart;
        bad_chart.angles.ascendant_deg = std::nan("");
        if (qizheng::app::
                make_western_special_degree_view_model(
                    bad_chart)) {
            std::puts(
                "special degree view accepted non-finite ascendant");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const double natal_jd = chart.request.jd_tdb;
        const auto periods =
            qizheng::western::firdaria_periods(chart);
        const auto birth_moment =
            qizheng::western::firdaria_at(chart, natal_jd);
        if (!periods || periods->majors.size() != 9 ||
            !birth_moment || !birth_moment->subperiod) {
            std::fprintf(
                stderr, "firdaria view domain: %s\n",
                periods
                    ? (birth_moment
                           ? "birth moment mismatch"
                           : birth_moment.error().c_str())
                    : periods.error().c_str());
            ++failures;
        } else {
            const auto view =
                qizheng::app::
                    make_western_firdaria_view_model(
                        chart, natal_jd);
            if (!view) {
                std::fprintf(stderr,
                             "firdaria view: %s\n",
                             view.error().c_str());
                ++failures;
            } else {
                const std::string expected_prefix =
                    "目标 0.000 岁 · " +
                    std::string{periods->day_chart
                                    ? "昼生"
                                    : "夜生"} +
                    " · 主周期 " +
                    std::string{qizheng::western::
                                    firdaria_ruler_name(
                                        birth_moment
                                            ->major.ruler)};
                if (!contains(view->summary,
                              expected_prefix) ||
                    !contains(
                        view->summary,
                        "子周期 " +
                            std::string{qizheng::western::
                                            firdaria_ruler_name(
                                                birth_moment
                                                    ->subperiod
                                                    ->ruler)}) ||
                    view->day_chart !=
                        periods->day_chart ||
                    view->major_ruler !=
                        birth_moment->major.ruler ||
                    !view->subperiod_ruler ||
                    *view->subperiod_ruler !=
                        birth_moment->subperiod->ruler ||
                    std::abs(view->age_years) > 1e-12 ||
                    std::abs(view->natal_jd_tdb -
                             natal_jd) > 1e-12 ||
                    std::abs(view->target_jd_tdb -
                             natal_jd) > 1e-12) {
                    std::puts(
                        "firdaria view birth mismatch");
                    ++failures;
                }
                std::string expected_periods;
                for (const auto& major :
                     periods->majors) {
                    char row[160];
                    std::snprintf(
                        row, sizeof row,
                        "%s %.3f–%.3f 岁",
                        std::string{qizheng::western::
                                        firdaria_ruler_name(
                                            major.ruler)}
                            .c_str(),
                        major.start_age_years,
                        major.end_age_years);
                    if (!expected_periods.empty()) {
                        expected_periods += " · ";
                    }
                    expected_periods += row;
                }
                if (view->periods !=
                    expected_periods) {
                    std::fprintf(
                        stderr,
                        "firdaria view periods "
                        "mismatch: %s\n",
                        view->periods.c_str());
                    ++failures;
                }
            }
            const double target_jd =
                natal_jd +
                1.0 * periods->year_days;
            const auto target_moment =
                qizheng::western::firdaria_at(
                    chart, target_jd);
            const auto target_view =
                qizheng::app::
                    make_western_firdaria_view_model(
                        chart, target_jd);
            if (!target_moment || !target_view) {
                std::fprintf(
                    stderr, "firdaria view target: %s\n",
                    target_view
                        ? "moment mismatch"
                        : target_view.error().c_str());
                ++failures;
            } else {
                char expected_major[160];
                std::snprintf(
                    expected_major, sizeof expected_major,
                    "%.3f–%.3f 岁",
                    target_moment->major
                        .start_age_years,
                    target_moment->major
                        .end_age_years);
                if (target_view->major_ruler !=
                        target_moment->major.ruler ||
                    target_view->subperiod_ruler
                            .has_value() !=
                        target_moment->subperiod
                            .has_value() ||
                    (target_moment->subperiod &&
                     *target_view->subperiod_ruler !=
                         target_moment->subperiod
                             ->ruler) ||
                    !contains(target_view->summary,
                              "目标 1.000 岁") ||
                    !contains(target_view->summary,
                              expected_major) ||
                    std::abs(target_view->age_years -
                             1.0) > 1e-9) {
                    std::puts(
                        "firdaria view target mismatch");
                    ++failures;
                }
            }
            const double node_jd =
                natal_jd +
                71.0 * periods->year_days;
            const auto node_view =
                qizheng::app::
                    make_western_firdaria_view_model(
                        chart, node_jd);
            if (!node_view ||
                node_view->major_ruler !=
                    qizheng::western::FirdariaRuler::
                        NorthNode ||
                node_view->subperiod_ruler.has_value() ||
                contains(node_view->summary, "子周期") ||
                !contains(node_view->summary,
                          "主周期 北交点 ")) {
                std::fprintf(
                    stderr, "firdaria view node: %s\n",
                    node_view
                        ? "field mismatch"
                        : node_view.error().c_str());
                ++failures;
            }
            if (qizheng::app::
                    make_western_firdaria_view_model(
                        chart,
                        natal_jd -
                            periods->year_days) ||
                qizheng::app::
                    make_western_firdaria_view_model(
                        chart,
                        natal_jd +
                            80.0 * periods->year_days)) {
                std::puts(
                    "firdaria view accepted out-of-range "
                    "target");
                ++failures;
            }
            qizheng::western::FirdariaOptions bad_options;
            bad_options.max_level = 7;
            if (qizheng::app::
                    make_western_firdaria_view_model(
                        chart, natal_jd, bad_options)) {
                std::puts(
                    "firdaria view accepted bad max_level");
                ++failures;
            }
            qizheng::western::FirdariaOptions deep_options;
            deep_options.max_level = 4;
            const auto deep_view =
                qizheng::app::
                    make_western_firdaria_view_model(
                        chart, natal_jd, deep_options);
            if (!deep_view ||
                !contains(deep_view->summary, "第三层") ||
                !contains(deep_view->summary, "第四层") ||
                !deep_view->subsubperiod_ruler ||
                !deep_view->subsubsubperiod_ruler) {
                std::fprintf(
                    stderr, "firdaria view deep: %s\n",
                    deep_view
                        ? "layers mismatch"
                        : deep_view.error().c_str());
                ++failures;
            }
            qizheng::western::FirdariaOptions deepest_options;
            deepest_options.max_level = 6;
            const auto deepest_view =
                qizheng::app::
                    make_western_firdaria_view_model(
                        chart, natal_jd, deepest_options);
            if (!deepest_view ||
                !contains(deepest_view->summary, "第五层") ||
                !contains(deepest_view->summary, "第六层") ||
                !deepest_view->subsubsubsubperiod_ruler ||
                !deepest_view->
                     subsubsubsubsubperiod_ruler) {
                std::fprintf(
                    stderr, "firdaria view deeper: %s\n",
                    deepest_view
                        ? "layers mismatch"
                        : deepest_view.error().c_str());
                ++failures;
            }
        }
    }
    {
        const auto& chart = western_view->chart;
        const double natal_jd = chart.request.jd_tdb;
        const auto birth =
            qizheng::western::profection_at(
                chart, natal_jd);
        if (!birth) {
            std::fprintf(
                stderr, "profection view domain: %s\n",
                birth.error().c_str());
            ++failures;
        } else {
            const auto period_text =
                [](const qizheng::western::
                       ProfectionPeriod& period) {
                    return "第" +
                           std::to_string(
                               period.house) +
                           "宫 " +
                           std::string{qizheng::western::
                                           zodiac_sign_name(
                                               period.sign)} +
                           " " +
                           std::string{qizheng::western::
                                           profection_ruler_name(
                                               period.ruler)};
                };
            const auto view =
                qizheng::app::
                    make_western_profection_view_model(
                        chart, natal_jd);
            if (!view) {
                std::fprintf(
                    stderr, "profection view: %s\n",
                    view.error().c_str());
                ++failures;
            } else {
                const std::string expected_summary =
                    "目标 0.000 岁 · 年度 " +
                    period_text(birth->year) +
                    " · 月度 " +
                    period_text(birth->month) +
                    " · 日度 " +
                    period_text(birth->day) +
                    " · 时度 " +
                    period_text(birth->hour);
                if (view->summary !=
                        expected_summary ||
                    std::abs(view->age_years) > 1e-12 ||
                    view->completed_years != 0 ||
                    view->month_index != 0 ||
                    view->day_index != 0 ||
                    view->hour_index != 0 ||
                    view->origin_sign !=
                        birth->origin_zodiac.sign ||
                    view->year.house !=
                        birth->year.house ||
                    view->year.sign !=
                        birth->year.sign ||
                    view->year.ruler !=
                        birth->year.ruler ||
                    view->converse ||
                    view->thirteen_division ||
                    std::abs(view->natal_jd_tdb -
                             natal_jd) > 1e-12 ||
                    std::abs(view->target_jd_tdb -
                             natal_jd) > 1e-12) {
                    std::puts(
                        "profection view birth mismatch");
                    ++failures;
                }
                std::string expected_years;
                for (std::size_t index = 0;
                     index < 12; ++index) {
                    const auto year =
                        qizheng::western::
                            profection_at(
                                chart,
                                natal_jd +
                                    (static_cast<double>(
                                         index) +
                                     0.5) *
                                        birth->year_days);
                    if (!year) {
                        std::fprintf(
                            stderr,
                            "profection year domain: "
                            "%s\n",
                            year.error().c_str());
                        ++failures;
                        break;
                    }
                    if (!expected_years.empty()) {
                        expected_years += " · ";
                    }
                    char row[256];
                    std::snprintf(
                        row, sizeof row,
                        "第%zu年 %s %.3f–%.3f 岁",
                        index + 1,
                        period_text(year->year)
                            .c_str(),
                        static_cast<double>(index),
                        static_cast<double>(index + 1));
                    expected_years += row;
                }
                if (!expected_years.empty() &&
                    view->years != expected_years) {
                    std::fprintf(
                        stderr,
                        "profection view years "
                        "mismatch: %s\n",
                        view->years.c_str());
                    ++failures;
                }
            }
            const double one_year =
                natal_jd + birth->year_days;
            const auto one_domain =
                qizheng::western::profection_at(
                    chart, one_year);
            const auto one_view =
                qizheng::app::
                    make_western_profection_view_model(
                        chart, one_year);
            if (!one_domain || !one_view ||
                one_view->completed_years != 1 ||
                one_view->year.house != 2 ||
                one_view->year.sign !=
                    one_domain->year.sign ||
                one_view->year.ruler !=
                    one_domain->year.ruler ||
                !contains(one_view->summary,
                          "第2宫") ||
                !contains(one_view->summary,
                          "年度 " +
                              period_text(
                                  one_domain->year)) ||
                std::abs(one_view->age_years - 1.0) >
                    1e-9) {
                std::fprintf(
                    stderr,
                    "profection view one-year: %s\n",
                    one_view
                        ? "field mismatch"
                        : one_view.error().c_str());
                ++failures;
            }
            const auto wrap12 =
                qizheng::app::
                    make_western_profection_view_model(
                        chart,
                        natal_jd +
                            12.0 * birth->year_days);
            if (!wrap12 ||
                wrap12->completed_years != 12 ||
                wrap12->year.house != 1) {
                std::fputs(
                    "profection view 12-year wrap mismatch\n",
                    stderr);
                ++failures;
            }
            const auto cycle13 =
                qizheng::app::
                    make_western_profection_view_model(
                        chart,
                        natal_jd +
                            13.0 * birth->year_days);
            if (!cycle13 ||
                cycle13->completed_years != 13 ||
                cycle13->year.house != 2) {
                std::fputs(
                    "profection view 13-year cycle mismatch\n",
                    stderr);
                ++failures;
            }
            qizheng::western::ProfectionOptions alt;
            alt.division =
                qizheng::western::ProfectionDivision::
                    ThirteenEqual;
            alt.direction =
                qizheng::western::ProfectionDirection::
                    Converse;
            const double alt_jd =
                natal_jd +
                0.9 * birth->year_days;
            const auto alt_domain =
                qizheng::western::profection_at(
                    chart, alt_jd, alt);
            const auto alt_view =
                qizheng::app::
                    make_western_profection_view_model(
                        chart, alt_jd, alt);
            if (!alt_domain || !alt_view ||
                !alt_view->thirteen_division ||
                !alt_view->converse ||
                alt_view->month_index !=
                    alt_domain->month_index ||
                alt_view->day_index !=
                    alt_domain->day_index ||
                alt_view->hour_index !=
                    alt_domain->hour_index ||
                alt_view->year.sign !=
                    alt_domain->year.sign ||
                alt_view->month.sign !=
                    alt_domain->month.sign ||
                alt_view->day.sign !=
                    alt_domain->day.sign ||
                alt_view->hour.sign !=
                    alt_domain->hour.sign) {
                std::fprintf(
                    stderr,
                    "profection view alt: %s\n",
                    alt_view
                        ? "field mismatch"
                        : alt_view.error().c_str());
                ++failures;
            }
            if (qizheng::app::
                    make_western_profection_view_model(
                        chart,
                        natal_jd -
                            birth->year_days)) {
                std::puts(
                    "profection view accepted target before "
                    "birth");
                ++failures;
            }
            qizheng::western::ProfectionOptions bad;
            bad.year_days = 0.0;
            if (qizheng::app::
                    make_western_profection_view_model(
                        chart, natal_jd, bad)) {
                std::puts(
                    "profection view accepted zero year_days");
                ++failures;
            }
            auto bad_ascendant = chart;
            bad_ascendant.angles.ascendant_deg =
                std::nan("");
            if (qizheng::app::
                    make_western_profection_view_model(
                        bad_ascendant, natal_jd)) {
                std::puts(
                    "profection view accepted non-finite "
                    "ascendant");
                ++failures;
            }
        }
    }
    {
        const auto& chart = western_view->chart;
        const double natal_jd = chart.request.jd_tdb;
        const auto zr_set =
            qizheng::western::
                zodiacal_releasing_from_chart(
                    chart,
                    qizheng::western::LotKind::Fortune,
                    211.0);
        if (!zr_set || zr_set->periods.size() != 12) {
            std::fprintf(
                stderr,
                "zodiacal releasing view domain: %s\n",
                zr_set ? "period count mismatch"
                       : zr_set.error().c_str());
            ++failures;
        } else {
            const auto sign_name =
                [](qizheng::western::ZodiacSign sign) {
                    return std::string{qizheng::western::
                                           zodiac_sign_name(
                                               sign)};
                };
            const auto ruler_name =
                [](qizheng::western::ClassicalRuler
                       ruler) {
                    return std::string{qizheng::western::
                                           classical_ruler_name(
                                               ruler)};
                };
            const auto fixed3 =
                [](double value) {
                    char buffer[32];
                    std::snprintf(
                        buffer, sizeof buffer,
                        "%.3f", value);
                    return std::string{buffer};
                };
            const auto marker =
                [](const qizheng::western::
                       ZodiacalReleasingPeriod& period) {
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
            const auto years_text_for =
                [&](const qizheng::western::
                        ZodiacalReleasingSet& set,
                    double start_jd, double end_jd) {
                    return fixed3(
                               (start_jd - natal_jd) /
                               set.year_days) +
                           "–" +
                           fixed3(
                               (end_jd - natal_jd) /
                               set.year_days) +
                           " 年";
                };
            const auto find_chain =
                [&](const std::vector<
                        qizheng::western::
                            ZodiacalReleasingPeriod>&
                        periods,
                    double target) {
                    std::vector<const qizheng::western::
                                    ZodiacalReleasingPeriod*>
                        chain;
                    const std::vector<qizheng::western::
                                          ZodiacalReleasingPeriod>*
                        level = &periods;
                    while (true) {
                        const qizheng::western::
                            ZodiacalReleasingPeriod* found =
                            nullptr;
                        for (const auto& period :
                             *level) {
                            if (target >=
                                    period.start_jd_tdb &&
                                target <
                                    period.end_jd_tdb) {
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
                    return chain;
                };
            const auto expected_summary =
                [&](const qizheng::western::
                        ZodiacalReleasingSet& set,
                    const std::vector<
                        const qizheng::western::
                            ZodiacalReleasingPeriod*>&
                        chain,
                    double target,
                    qizheng::western::LotKind lot) {
                    std::string text =
                        "目标 " +
                        fixed3(
                            (target - natal_jd) /
                            set.year_days) +
                        " 年 · 起运 " +
                        std::string{qizheng::western::
                                        lot_name(lot)} +
                        " " +
                        sign_name(
                            set.start_zodiac.sign);
                    for (const auto* period : chain) {
                        text +=
                            " · L" +
                            std::to_string(
                                period->level) +
                            " " +
                            sign_name(period->sign) +
                            " " +
                            ruler_name(period->ruler) +
                            " " +
                            years_text_for(
                                set,
                                period->start_jd_tdb,
                                period->end_jd_tdb) +
                            marker(*period);
                    }
                    return text;
                };
            const auto expected_periods =
                [&](const qizheng::western::
                        ZodiacalReleasingSet& set) {
                    std::string text;
                    for (std::size_t index = 0;
                         index < set.periods.size() &&
                         index < 12;
                         ++index) {
                        const auto& period =
                            set.periods[index];
                        if (!text.empty()) {
                            text += " · ";
                        }
                        text +=
                            sign_name(period.sign) + " " +
                            ruler_name(period.ruler) +
                            " " +
                            years_text_for(
                                set,
                                period.start_jd_tdb,
                                period.end_jd_tdb) +
                            marker(period);
                    }
                    return text;
                };
            const auto check_view =
                [&](const char* label,
                    const qizheng::western::
                        ZodiacalReleasingSet& set,
                    double target,
                    qizheng::western::LotKind lot,
                    const qizheng::app::
                        WesternZodiacalReleasingViewModel&
                        view) {
                    const auto chain =
                        find_chain(set.periods, target);
                    bool ok =
                        view.current.size() == chain.size() &&
                        view.summary ==
                            expected_summary(
                                set, chain, target, lot) &&
                        view.periods ==
                            expected_periods(set) &&
                        view.natal_jd_tdb == natal_jd &&
                        view.target_jd_tdb == target &&
                        view.year_days == set.year_days &&
                        view.lot == lot &&
                        view.start_sign ==
                            set.start_zodiac.sign;
                    if (ok) {
                        for (std::size_t index = 0;
                             index < chain.size(); ++index) {
                            const auto& entry =
                                view.current[index];
                            const auto* period =
                                chain[index];
                            if (entry.level !=
                                    period->level ||
                                entry.sign !=
                                    period->sign ||
                                entry.ruler !=
                                    period->ruler ||
                                entry.start_jd_tdb !=
                                    period->start_jd_tdb ||
                                entry.end_jd_tdb !=
                                    period->end_jd_tdb ||
                                entry
                                        .is_loosing_of_the_bond !=
                                    period
                                        ->is_loosing_of_the_bond ||
                                entry.is_angular !=
                                    period->is_angular ||
                                entry.is_peak !=
                                    period->is_peak ||
                                entry.is_major !=
                                    period->is_major ||
                                entry.is_moderate !=
                                    period->is_moderate ||
                                entry.is_minor !=
                                    period->is_minor) {
                                ok = false;
                            }
                        }
                    }
                    if (!ok) {
                        std::fprintf(
                            stderr,
                            "zodiacal releasing view %s "
                            "mismatch: %s\n",
                            label,
                            view.summary.c_str());
                        ++failures;
                    }
                };
            const auto birth_view =
                qizheng::app::
                    make_western_zodiacal_releasing_view_model(
                        chart, natal_jd);
            if (!birth_view) {
                std::fprintf(
                    stderr,
                    "zodiacal releasing view birth: %s\n",
                    birth_view.error().c_str());
                ++failures;
            } else {
                check_view(
                    "birth", *zr_set, natal_jd,
                    qizheng::western::LotKind::Fortune,
                    *birth_view);
                if (!contains(birth_view->summary,
                              "目标 0.000 年 · 起运 福点 ")) {
                    std::puts(
                        "zodiacal releasing view birth "
                        "prefix mismatch");
                    ++failures;
                }
            }
            const double target_one =
                natal_jd + 1.0 * zr_set->year_days;
            const auto one_view =
                qizheng::app::
                    make_western_zodiacal_releasing_view_model(
                        chart, target_one);
            if (!one_view) {
                std::fprintf(
                    stderr,
                    "zodiacal releasing view one year: "
                    "%s\n",
                    one_view.error().c_str());
                ++failures;
            } else {
                check_view(
                    "one-year", *zr_set, target_one,
                    qizheng::western::LotKind::Fortune,
                    *one_view);
                if (!contains(one_view->summary,
                              "目标 1.000 年") ||
                    !contains(one_view->summary, "L1 ") ||
                    !contains(one_view->summary, "L2 ")) {
                    std::puts(
                        "zodiacal releasing view one-year "
                        "summary mismatch");
                    ++failures;
                }
            }
            const auto late_view =
                qizheng::app::
                    make_western_zodiacal_releasing_view_model(
                        chart,
                        natal_jd +
                            210.0 * zr_set->year_days);
            if (!late_view ||
                late_view->current.empty()) {
                std::fprintf(
                    stderr,
                    "zodiacal releasing view late: %s\n",
                    late_view
                        ? "empty current chain"
                        : late_view.error().c_str());
                ++failures;
            }
            if (qizheng::app::
                    make_western_zodiacal_releasing_view_model(
                        chart,
                        natal_jd +
                            211.0 * zr_set->year_days) ||
                qizheng::app::
                    make_western_zodiacal_releasing_view_model(
                        chart,
                        natal_jd - zr_set->year_days) ||
                qizheng::app::
                    make_western_zodiacal_releasing_view_model(
                        chart, std::nan(""))) {
                std::puts(
                    "zodiacal releasing view accepted "
                    "out-of-range target");
                ++failures;
            }
            const auto spirit_set =
                qizheng::western::
                    zodiacal_releasing_from_chart(
                        chart,
                        qizheng::western::LotKind::Spirit,
                        211.0);
            const auto spirit_view =
                qizheng::app::
                    make_western_zodiacal_releasing_view_model(
                        chart, natal_jd,
                        qizheng::western::LotKind::Spirit);
            if (!spirit_set || !spirit_view) {
                std::fprintf(
                    stderr,
                    "zodiacal releasing view spirit: %s\n",
                    spirit_view
                        ? "set mismatch"
                        : spirit_view.error().c_str());
                ++failures;
            } else {
                check_view(
                    "spirit", *spirit_set, natal_jd,
                    qizheng::western::LotKind::Spirit,
                    *spirit_view);
            }
            qizheng::western::ZodiacalReleasingOptions deep;
            deep.max_level = 3;
            const auto deep_set =
                qizheng::western::
                    zodiacal_releasing_from_chart(
                        chart,
                        qizheng::western::LotKind::Fortune,
                        211.0, deep);
            const auto deep_view =
                qizheng::app::
                    make_western_zodiacal_releasing_view_model(
                        chart, natal_jd,
                        qizheng::western::LotKind::Fortune,
                        deep);
            if (!deep_set || !deep_view) {
                std::fprintf(
                    stderr,
                    "zodiacal releasing view deep: %s\n",
                    deep_view
                        ? "set mismatch"
                        : deep_view.error().c_str());
                ++failures;
            } else {
                check_view(
                    "deep", *deep_set, natal_jd,
                    qizheng::western::LotKind::Fortune,
                    *deep_view);
                if (!contains(deep_view->summary, "L3 ") ||
                    deep_view->current.size() < 3) {
                    std::puts(
                        "zodiacal releasing view deep "
                        "did not reach L3");
                    ++failures;
                }
            }
            qizheng::western::ZodiacalReleasingOptions bad;
            bad.max_level = 5;
            if (qizheng::app::
                    make_western_zodiacal_releasing_view_model(
                        chart, natal_jd,
                        qizheng::western::LotKind::Fortune,
                        bad)) {
                std::puts(
                    "zodiacal releasing view accepted bad "
                    "max_level");
                ++failures;
            }
            auto bad_sun = chart;
            bad_sun.bodies[0].ecliptic.longitude_deg =
                std::nan("");
            if (qizheng::app::
                    make_western_zodiacal_releasing_view_model(
                        bad_sun, natal_jd)) {
                std::puts(
                    "zodiacal releasing view accepted "
                    "non-finite Sun");
                ++failures;
            }
        }
    }
    {
        const auto& chart = western_view->chart;
        const double natal_jd = chart.request.jd_tdb;
        constexpr double kSpanYears = 75.25;
        const auto set =
            qizheng::western::decennials(
                chart, kSpanYears);
        if (!set || set->periods.size() != 7) {
            std::fprintf(
                stderr,
                "decennials view domain: %s\n",
                set ? "period count mismatch"
                    : set.error().c_str());
            ++failures;
        } else {
            const auto ruler_name =
                [](qizheng::western::ClassicalRuler
                       ruler) {
                    return std::string{qizheng::western::
                                           classical_ruler_name(
                                               ruler)};
                };
            const auto fixed3 =
                [](double value) {
                    char buffer[32];
                    std::snprintf(
                        buffer, sizeof buffer,
                        "%.3f", value);
                    return std::string{buffer};
                };
            const auto years_text_for =
                [&](const qizheng::western::DecennialsSet&
                        dec,
                    double start_jd, double end_jd) {
                    return fixed3(
                               (start_jd - natal_jd) /
                               dec.year_days) +
                           "–" +
                           fixed3(
                               (end_jd - natal_jd) /
                               dec.year_days) +
                           " 年";
                };
            const auto find_chain =
                [&](const std::vector<
                        qizheng::western::
                            DecennialsPeriod>& periods,
                    double target) {
                    std::vector<const qizheng::western::
                                    DecennialsPeriod*>
                        chain;
                    const std::vector<qizheng::western::
                                          DecennialsPeriod>*
                        level = &periods;
                    while (true) {
                        const qizheng::western::
                            DecennialsPeriod* found =
                            nullptr;
                        for (const auto& period :
                             *level) {
                            if (target >=
                                    period.start_jd_tdb &&
                                target <
                                    period.end_jd_tdb) {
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
                    return chain;
                };
            const auto expected_summary =
                [&](const qizheng::western::DecennialsSet&
                        dec,
                    const std::vector<
                        const qizheng::western::
                            DecennialsPeriod*>& chain,
                    double target) {
                    std::string text =
                        "目标 " +
                        fixed3(
                            (target - natal_jd) /
                            dec.year_days) +
                        " 年 · " +
                        (dec.day_chart ? "昼生"
                                       : "夜生") +
                        " · 起运 " +
                        ruler_name(dec.first_ruler) +
                        "（" +
                        std::string{qizheng::western::
                                        decennials_start_rule_name(
                                            dec.start_rule)} +
                        "）";
                    for (const auto* period : chain) {
                        text +=
                            " · L" +
                            std::to_string(
                                period->level) +
                            " " +
                            ruler_name(period->ruler) +
                            " " +
                            years_text_for(
                                dec,
                                period->start_jd_tdb,
                                period->end_jd_tdb);
                    }
                    return text;
                };
            const auto expected_periods =
                [&](const qizheng::western::DecennialsSet&
                        dec) {
                    std::string text;
                    for (const auto& period :
                         dec.periods) {
                        if (!text.empty()) {
                            text += " · ";
                        }
                        text +=
                            ruler_name(period.ruler) +
                            " " +
                            years_text_for(
                                dec,
                                period.start_jd_tdb,
                                period.end_jd_tdb);
                    }
                    return text;
                };
            const auto check_view =
                [&](const char* label,
                    const qizheng::western::
                        DecennialsSet& dec,
                    double target,
                    const qizheng::app::
                        WesternDecennialsViewModel&
                        view) {
                    const auto chain =
                        find_chain(dec.periods, target);
                    bool ok =
                        view.current.size() ==
                            chain.size() &&
                        view.summary ==
                            expected_summary(
                                dec, chain, target) &&
                        view.periods ==
                            expected_periods(dec) &&
                        view.natal_jd_tdb == natal_jd &&
                        view.target_jd_tdb == target &&
                        view.year_days == dec.year_days &&
                        view.day_chart ==
                            dec.day_chart &&
                        view.first_ruler ==
                            dec.first_ruler &&
                        view.start_rule ==
                            dec.start_rule &&
                        view.sect_light_afflicted ==
                            dec.sect_light_afflicted &&
                        view.subdivision ==
                            dec.subdivision;
                    if (ok) {
                        for (std::size_t index = 0;
                             index < chain.size(); ++index) {
                            const auto& entry =
                                view.current[index];
                            const auto* period =
                                chain[index];
                            if (entry.level !=
                                    period->level ||
                                entry.ruler !=
                                    period->ruler ||
                                entry.start_jd_tdb !=
                                    period->start_jd_tdb ||
                                entry.end_jd_tdb !=
                                    period->end_jd_tdb) {
                                ok = false;
                            }
                        }
                    }
                    if (!ok) {
                        std::fprintf(
                            stderr,
                            "decennials view %s "
                            "mismatch: %s\n",
                            label,
                            view.summary.c_str());
                        ++failures;
                    }
                };
            const auto birth_view =
                qizheng::app::
                    make_western_decennials_view_model(
                        chart, natal_jd);
            if (!birth_view) {
                std::fprintf(
                    stderr,
                    "decennials view birth: %s\n",
                    birth_view.error().c_str());
                ++failures;
            } else {
                check_view(
                    "birth", *set, natal_jd,
                    *birth_view);
                if (!contains(birth_view->summary,
                              "目标 0.000 年") ||
                    !contains(birth_view->summary,
                              "起运 ")) {
                    std::puts(
                        "decennials view birth prefix "
                        "mismatch");
                    ++failures;
                }
            }
            const double target_one =
                natal_jd + set->year_days;
            const auto one_view =
                qizheng::app::
                    make_western_decennials_view_model(
                        chart, target_one);
            if (!one_view) {
                std::fprintf(
                    stderr,
                    "decennials view one year: %s\n",
                    one_view.error().c_str());
                ++failures;
            } else {
                check_view(
                    "one-year", *set, target_one,
                    *one_view);
                if (!contains(one_view->summary,
                              "目标 1.000 年") ||
                    !contains(one_view->summary, "L1 ") ||
                    !contains(one_view->summary, "L2 ")) {
                    std::puts(
                        "decennials view one-year summary "
                        "mismatch");
                    ++failures;
                }
            }
            const double target75 =
                natal_jd + 75.0 * set->year_days;
            const auto late_view =
                qizheng::app::
                    make_western_decennials_view_model(
                        chart, target75);
            if (!late_view ||
                late_view->current.empty()) {
                std::fprintf(
                    stderr,
                    "decennials view late: %s\n",
                    late_view
                        ? "empty current chain"
                        : late_view.error().c_str());
                ++failures;
            } else {
                check_view(
                    "late", *set, target75,
                    *late_view);
            }
            if (qizheng::app::
                    make_western_decennials_view_model(
                        chart,
                        natal_jd +
                            kSpanYears * set->year_days) ||
                qizheng::app::
                    make_western_decennials_view_model(
                        chart,
                        natal_jd -
                            set->year_days) ||
                qizheng::app::
                    make_western_decennials_view_model(
                        chart, std::nan(""))) {
                std::puts(
                    "decennials view accepted "
                    "out-of-range target");
                ++failures;
            }
            qizheng::western::DecennialsOptions deep;
            deep.max_level = 4;
            const auto deep_set =
                qizheng::western::decennials(
                    chart, kSpanYears, deep);
            const auto deep_view =
                qizheng::app::
                    make_western_decennials_view_model(
                        chart, natal_jd, deep);
            if (!deep_set || !deep_view) {
                std::fprintf(
                    stderr,
                    "decennials view deep: %s\n",
                    deep_view
                        ? "set mismatch"
                        : deep_view.error().c_str());
                ++failures;
            } else {
                check_view(
                    "deep", *deep_set, natal_jd,
                    *deep_view);
                if (!contains(deep_view->summary,
                              "L3 ") ||
                    !contains(deep_view->summary,
                              "L4 ") ||
                    deep_view->current.size() < 4) {
                    std::puts(
                        "decennials view deep did not "
                        "reach L4");
                    ++failures;
                }
            }
            qizheng::western::DecennialsOptions explicit_options;
            explicit_options.first_ruler =
                qizheng::western::ClassicalRuler::Saturn;
            const auto explicit_set =
                qizheng::western::decennials(
                    chart, kSpanYears,
                    explicit_options);
            const auto explicit_view =
                qizheng::app::
                    make_western_decennials_view_model(
                        chart, natal_jd,
                        explicit_options);
            if (!explicit_set || !explicit_view) {
                std::fprintf(
                    stderr,
                    "decennials view explicit: %s\n",
                    explicit_view
                        ? "set mismatch"
                        : explicit_view.error().c_str());
                ++failures;
            } else {
                check_view(
                    "explicit", *explicit_set, natal_jd,
                    *explicit_view);
                if (explicit_view->start_rule !=
                        qizheng::western::
                            DecennialsStartRule::
                                ExplicitFirstRuler ||
                    explicit_view->first_ruler !=
                        qizheng::western::
                            ClassicalRuler::Saturn ||
                    !contains(explicit_view->summary,
                              "起运 土星（显式主星）")) {
                    std::puts(
                        "decennials view explicit ruler "
                        "mismatch");
                    ++failures;
                }
            }
            qizheng::western::DecennialsOptions day_cycle;
            day_cycle.subdivision =
                qizheng::western::
                    DecennialsSubdivision::DayCycle;
            const auto day_set =
                qizheng::western::decennials(
                    chart, kSpanYears, day_cycle);
            const auto day_view =
                qizheng::app::
                    make_western_decennials_view_model(
                        chart, natal_jd, day_cycle);
            if (!day_set || !day_view) {
                std::fprintf(
                    stderr,
                    "decennials view day cycle: %s\n",
                    day_view
                        ? "set mismatch"
                        : day_view.error().c_str());
                ++failures;
            } else {
                check_view(
                    "day-cycle", *day_set, natal_jd,
                    *day_view);
                if (day_view->subdivision !=
                    qizheng::western::
                        DecennialsSubdivision::DayCycle) {
                    std::puts(
                        "decennials view day cycle "
                        "subdivision mismatch");
                    ++failures;
                }
            }
            qizheng::western::DecennialsOptions bad;
            bad.max_level = 5;
            if (qizheng::app::
                    make_western_decennials_view_model(
                        chart, natal_jd, bad)) {
                std::puts(
                    "decennials view accepted bad "
                    "max_level");
                ++failures;
            }
            auto bad_classical = chart;
            bad_classical.bodies[6]
                .ecliptic.longitude_deg = std::nan("");
            if (qizheng::app::
                    make_western_decennials_view_model(
                        bad_classical, natal_jd)) {
                std::puts(
                    "decennials view accepted "
                    "non-finite classical ruler");
                ++failures;
            }
        }
    }
    {
        const auto& chart = western_view->chart;
        const double natal_jd = chart.request.jd_tdb;
        const auto birth =
            qizheng::western::medieval_profection_at(
                chart, natal_jd);
        if (!birth) {
            std::fprintf(
                stderr,
                "medieval profection view domain: %s\n",
                birth.error().c_str());
            ++failures;
        } else {
            const auto sign_name =
                [](qizheng::western::ZodiacSign sign) {
                    return std::string{qizheng::western::
                                           zodiac_sign_name(
                                               sign)};
                };
            const auto ruler_name =
                [](qizheng::western::ProfectionRuler
                       ruler) {
                    return std::string{qizheng::western::
                                           profection_ruler_name(
                                               ruler)};
                };
            const auto fixed3 =
                [](double value) {
                    char buffer[32];
                    std::snprintf(
                        buffer, sizeof buffer,
                        "%.3f", value);
                    return std::string{buffer};
                };
            const auto sign_degree_text =
                [&](double longitude) {
                    const auto position =
                        qizheng::western::
                            zodiac_position(longitude);
                    if (!position) {
                        return std::string{"—"};
                    }
                    int total_minutes =
                        static_cast<int>(std::floor(
                            position->degree_in_sign *
                                60.0 +
                            1e-9));
                    total_minutes = std::clamp(
                        total_minutes, 0, 1799);
                    std::string text =
                        sign_name(position->sign);
                    text += ' ';
                    text += std::to_string(
                        total_minutes / 60);
                    text += "°";
                    if (total_minutes % 60 < 10) {
                        text += '0';
                    }
                    text += std::to_string(
                        total_minutes % 60);
                    text += "′";
                    return text;
                };
            const auto expected_summary =
                [&](const qizheng::western::
                        MedievalProfectionResult& result) {
                    return "目标 " +
                           fixed3(result.age_years) +
                           " 岁 · 推进 " +
                           sign_degree_text(
                               result
                                   .progressed_longitude_deg) +
                           "（" +
                           fixed3(result.shift_deg) +
                           "°） · 年主 " +
                           sign_name(result.year_sign) +
                           " " +
                           ruler_name(result.year_ruler);
                };
            const auto check_view =
                [&](const char* label,
                    const qizheng::western::
                        MedievalProfectionResult& result,
                    const qizheng::app::
                        WesternMedievalProfectionViewModel&
                        view) {
                    const bool ok =
                        view.natal_jd_tdb ==
                            result.natal_jd_tdb &&
                        view.target_jd_tdb ==
                            result.target_jd_tdb &&
                        view.year_days ==
                            result.year_days &&
                        view.age_years ==
                            result.age_years &&
                        view.completed_years ==
                            result.completed_years &&
                        view.origin_longitude_deg ==
                            result.origin_longitude_deg &&
                        view.origin_zodiac.sign ==
                            result.origin_zodiac.sign &&
                        view.origin_zodiac
                                .degree_in_sign ==
                            result.origin_zodiac
                                .degree_in_sign &&
                        view.converse ==
                            (result.direction ==
                             qizheng::western::
                                 ProfectionDirection::
                                     Converse) &&
                        view.shift_deg ==
                            result.shift_deg &&
                        view.progressed_longitude_deg ==
                            result
                                .progressed_longitude_deg &&
                        view.progressed_zodiac.sign ==
                            result.progressed_zodiac
                                .sign &&
                        view.progressed_zodiac
                                .degree_in_sign ==
                            result.progressed_zodiac
                                .degree_in_sign &&
                        view.year_sign ==
                            result.year_sign &&
                        view.year_ruler ==
                            result.year_ruler &&
                        view.summary ==
                            expected_summary(result);
                    if (!ok) {
                        std::fprintf(
                            stderr,
                            "medieval profection view %s "
                            "mismatch: %s\n",
                            label,
                            view.summary.c_str());
                        ++failures;
                    }
                };
            const auto birth_view =
                qizheng::app::
                    make_western_medieval_profection_view_model(
                        chart, natal_jd);
            if (!birth_view) {
                std::fprintf(
                    stderr,
                    "medieval profection view birth: %s\n",
                    birth_view.error().c_str());
                ++failures;
            } else {
                check_view(
                    "birth", *birth, *birth_view);
                if (!contains(birth_view->summary,
                              "目标 0.000 岁 · 推进 ") ||
                    !contains(birth_view->summary,
                              "（0.000°）")) {
                    std::puts(
                        "medieval profection view birth "
                        "summary mismatch");
                    ++failures;
                }
            }
            const double year_days =
                birth->year_days;
            const auto check_target =
                [&](const char* label, double target,
                    const qizheng::western::
                        MedievalProfectionOptions& options) {
                    const auto result =
                        qizheng::western::
                            medieval_profection_at(
                                chart, target,
                                options);
                    const auto view =
                        qizheng::app::
                            make_western_medieval_profection_view_model(
                                chart, target,
                                options);
                    if (!result || !view) {
                        std::fprintf(
                            stderr,
                            "medieval profection view %s: "
                            "%s\n",
                            label,
                            view
                                ? "domain mismatch"
                                : view.error().c_str());
                        ++failures;
                        return;
                    }
                    check_view(label, *result, *view);
                };
            const qizheng::western::
                MedievalProfectionOptions default_options;
            check_target(
                "one-year",
                natal_jd + year_days,
                default_options);
            const auto one_view =
                qizheng::app::
                    make_western_medieval_profection_view_model(
                        chart,
                        natal_jd + year_days);
            if (!one_view ||
                one_view->completed_years != 1 ||
                !contains(one_view->summary,
                          "（30.000°）") ||
                !contains(one_view->summary,
                          "年主 ")) {
                std::fprintf(
                    stderr,
                    "medieval profection view one-year "
                    "shift: %s\n",
                    one_view
                        ? "field mismatch"
                        : one_view.error().c_str());
                ++failures;
            }
            check_target(
                "two-half-years",
                natal_jd + 2.5 * year_days,
                default_options);
            check_target(
                "thirty-years",
                natal_jd + 30.0 * year_days,
                default_options);
            const auto thirty_view =
                qizheng::app::
                    make_western_medieval_profection_view_model(
                        chart,
                        natal_jd + 30.0 * year_days);
            if (!thirty_view ||
                thirty_view->completed_years != 30 ||
                !contains(thirty_view->summary,
                          "（900.000°）")) {
                std::fprintf(
                    stderr,
                    "medieval profection view thirty: "
                    "%s\n",
                    thirty_view
                        ? "field mismatch"
                        : thirty_view.error().c_str());
                ++failures;
            }
            qizheng::western::MedievalProfectionOptions
                converse;
            converse.direction =
                qizheng::western::ProfectionDirection::
                    Converse;
            check_target(
                "converse",
                natal_jd + year_days, converse);
            const auto converse_view =
                qizheng::app::
                    make_western_medieval_profection_view_model(
                        chart,
                        natal_jd + year_days,
                        converse);
            if (!converse_view ||
                !converse_view->converse ||
                !contains(converse_view->summary,
                          "（-30.000°）")) {
                std::fprintf(
                    stderr,
                    "medieval profection view converse: "
                    "%s\n",
                    converse_view
                        ? "field mismatch"
                        : converse_view.error().c_str());
                ++failures;
            }
            qizheng::western::MedievalProfectionOptions
                explicit_origin;
            explicit_origin.origin_longitude_deg =
                100.0;
            check_target(
                "explicit-origin",
                natal_jd + 2.5 * year_days,
                explicit_origin);
            if (qizheng::app::
                    make_western_medieval_profection_view_model(
                        chart,
                        natal_jd - year_days) ||
                qizheng::app::
                    make_western_medieval_profection_view_model(
                        chart, std::nan(""))) {
                std::puts(
                    "medieval profection view accepted "
                    "out-of-range target");
                ++failures;
            }
            qizheng::western::MedievalProfectionOptions
                bad_year;
            bad_year.year_days = 0.0;
            if (qizheng::app::
                    make_western_medieval_profection_view_model(
                        chart, natal_jd, bad_year)) {
                std::puts(
                    "medieval profection view accepted "
                    "zero year_days");
                ++failures;
            }
            auto bad_ascendant = chart;
            bad_ascendant.angles.ascendant_deg =
                std::nan("");
            if (qizheng::app::
                    make_western_medieval_profection_view_model(
                        bad_ascendant, natal_jd)) {
                std::puts(
                    "medieval profection view accepted "
                    "non-finite ascendant");
                ++failures;
            }
        }
    }
    {
        const auto& chart = western_view->chart;
        const double natal_jd = chart.request.jd_tdb;
        const auto moment =
            qizheng::western::medieval_profection_at(
                chart, natal_jd);
        const auto points =
            qizheng::western::medieval_profection_points(
                chart, natal_jd);
        const auto view =
            qizheng::app::
                make_western_medieval_profection_points_view_model(
                    chart, natal_jd);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!moment || !points || !view) {
            std::fprintf(
                stderr,
                "medieval profection points view: %s\n",
                !view ? view.error().c_str()
                      : (!moment
                             ? moment.error().c_str()
                             : points.error().c_str()));
            ++failures;
        } else {
            std::vector<std::string> expected;
            for (const auto& item : *points) {
                std::string text{
                    qizheng::western::chart_point_name(
                        item.point)};
                text += " 本命 " +
                        fixed3(item.natal_longitude_deg) +
                        "° 推进 " +
                        fixed3(
                            item.progressed_longitude_deg) +
                        "°";
                expected.push_back(std::move(text));
            }
            if (view->points != expected) {
                std::puts(
                    "medieval profection points mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->points_text != expected_text) {
                std::puts(
                    "medieval profection points join mismatch");
                ++failures;
            }
            if (view->summary !=
                "小限旋转点 " +
                    std::to_string(expected.size()) +
                    " 点 · 目标 " +
                    fixed3(moment->age_years) +
                    " 岁 · 位移 " +
                    fixed3(moment->shift_deg) + "°") {
                std::puts(
                    "medieval profection points summary mismatch");
                ++failures;
            }
            if (view->natal_jd_tdb != moment->natal_jd_tdb ||
                view->target_jd_tdb != moment->target_jd_tdb ||
                view->age_years != moment->age_years ||
                view->shift_deg != moment->shift_deg) {
                std::puts(
                    "medieval profection points moment mismatch");
                ++failures;
            }
        }
        if (qizheng::app::
                make_western_medieval_profection_points_view_model(
                    chart, natal_jd - 1.0)) {
            std::puts(
                "medieval profection points view accepted earlier target");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto events =
            qizheng::western::
                medieval_profection_angle_aspects(chart);
        const auto view =
            qizheng::app::
                make_western_medieval_profection_angle_aspect_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!events || !view) {
            std::fprintf(
                stderr,
                "medieval profection angle aspect view: %s\n",
                !view ? view.error().c_str()
                      : events.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected;
            for (const auto& item : *events) {
                std::string text = "年龄 ";
                text += fixed3(item.age_years);
                text += " 岁 ";
                text +=
                    qizheng::western::chart_point_name(
                        item.point);
                text += ' ';
                text +=
                    qizheng::western::aspect_name(
                        item.aspect);
                text += " 推进 ";
                text += fixed3(
                    item.progressed_longitude_deg);
                text += "°";
                expected.push_back(std::move(text));
            }
            if (view->entries != expected) {
                std::puts(
                    "medieval profection angle aspect entries mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "medieval profection angle aspect join mismatch");
                ++failures;
            }
            std::string expected_summary =
                "小限角点相位 " +
                std::to_string(expected.size()) + " 条";
            if (!expected.empty()) {
                expected_summary +=
                    " · 年龄 " +
                    fixed3(events->front().age_years) +
                    "–" +
                    fixed3(events->back().age_years) +
                    " 岁";
            }
            if (view->summary != expected_summary) {
                std::puts(
                    "medieval profection angle aspect summary mismatch");
                ++failures;
            }
        }
        qizheng::western::
            MedievalProfectionAspectOptions bad_options;
        bad_options.max_age_years = 0.0;
        if (qizheng::app::
                make_western_medieval_profection_angle_aspect_view_model(
                    chart, bad_options)) {
            std::puts(
                "medieval profection angle aspect view accepted zero max age");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto events =
            qizheng::western::medieval_profection_aspects(
                chart);
        const auto view =
            qizheng::app::
                make_western_medieval_profection_aspect_view_model(
                    chart);
        constexpr std::array<std::string_view,
            qizheng::western::kBodyCount>
            kNames = {
                "太阳", "月亮", "水星", "金星",
                "火星", "木星", "土星", "天王星",
                "海王星", "冥王星"};
        const auto body_text = [&](qizheng::Body body) {
            const auto found = std::find(
                qizheng::western::kBodyOrder.begin(),
                qizheng::western::kBodyOrder.end(),
                body);
            if (found ==
                qizheng::western::kBodyOrder.end()) {
                return std::string{};
            }
            return std::string{
                kNames[static_cast<std::size_t>(
                    found -
                    qizheng::western::kBodyOrder
                        .begin())]};
        };
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!events || !view) {
            std::fprintf(
                stderr,
                "medieval profection aspect view: %s\n",
                !view ? view.error().c_str()
                      : events.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected;
            for (const auto& item : *events) {
                std::string text = "年龄 ";
                text += fixed3(item.age_years);
                text += " 岁 ";
                text += body_text(item.body);
                text += ' ';
                text +=
                    qizheng::western::aspect_name(
                        item.aspect);
                text += " 推进 ";
                text += fixed3(
                    item.progressed_longitude_deg);
                text += "°";
                expected.push_back(std::move(text));
            }
            if (view->entries != expected) {
                std::puts(
                    "medieval profection aspect entries mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "medieval profection aspect join mismatch");
                ++failures;
            }
            std::string expected_summary =
                "小限行星相位 " +
                std::to_string(expected.size()) + " 条";
            if (!expected.empty()) {
                expected_summary +=
                    " · 年龄 " +
                    fixed3(events->front().age_years) +
                    "–" +
                    fixed3(events->back().age_years) +
                    " 岁";
            }
            if (view->summary != expected_summary) {
                std::puts(
                    "medieval profection aspect summary mismatch");
                ++failures;
            }
        }
        qizheng::western::
            MedievalProfectionAspectOptions bad_options;
        bad_options.max_age_years = 0.0;
        if (qizheng::app::
                make_western_medieval_profection_aspect_view_model(
                    chart, bad_options)) {
            std::puts(
                "medieval profection aspect view accepted zero max age");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto events =
            qizheng::western::
                medieval_profection_lot_aspects(chart);
        const auto view =
            qizheng::app::
                make_western_medieval_profection_lot_aspect_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!events || !view) {
            std::fprintf(
                stderr,
                "medieval profection lot aspect view: %s\n",
                !view ? view.error().c_str()
                      : events.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected;
            for (const auto& item : *events) {
                std::string text = "年龄 ";
                text += fixed3(item.age_years);
                text += " 岁 ";
                text += qizheng::western::lot_name(item.lot);
                text += ' ';
                text +=
                    qizheng::western::aspect_name(
                        item.aspect);
                text += " 推进 ";
                text += fixed3(
                    item.progressed_longitude_deg);
                text += "°";
                expected.push_back(std::move(text));
            }
            if (view->entries != expected) {
                std::puts(
                    "medieval profection lot aspect entries mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "medieval profection lot aspect join mismatch");
                ++failures;
            }
            std::string expected_summary =
                "小限福点相位 " +
                std::to_string(expected.size()) + " 条";
            if (!expected.empty()) {
                expected_summary +=
                    " · 年龄 " +
                    fixed3(events->front().age_years) +
                    "–" +
                    fixed3(events->back().age_years) +
                    " 岁";
            }
            if (view->summary != expected_summary) {
                std::puts(
                    "medieval profection lot aspect summary mismatch");
                ++failures;
            }
        }
        qizheng::western::
            MedievalProfectionAspectOptions bad_options;
        bad_options.max_age_years = 0.0;
        if (qizheng::app::
                make_western_medieval_profection_lot_aspect_view_model(
                    chart, bad_options)) {
            std::puts(
                "medieval profection lot aspect view accepted zero max age");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto events =
            qizheng::western::
                medieval_profection_hermetic_lot_aspects(
                    chart);
        const auto view =
            qizheng::app::
                make_western_medieval_profection_hermetic_lot_aspect_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!events || !view) {
            std::fprintf(
                stderr,
                "medieval profection hermetic lot aspect view: %s\n",
                !view ? view.error().c_str()
                      : events.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected;
            for (const auto& item : *events) {
                std::string text = "年龄 ";
                text += fixed3(item.age_years);
                text += " 岁 ";
                text += qizheng::western::lot_name(item.lot);
                text += ' ';
                text +=
                    qizheng::western::aspect_name(
                        item.aspect);
                text += " 推进 ";
                text += fixed3(
                    item.progressed_longitude_deg);
                text += "°";
                expected.push_back(std::move(text));
            }
            if (view->entries != expected) {
                std::puts(
                    "medieval profection hermetic lot aspect entries mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "medieval profection hermetic lot aspect join mismatch");
                ++failures;
            }
            std::string expected_summary =
                "小限赫尔墨斯点相位 " +
                std::to_string(expected.size()) + " 条";
            if (!expected.empty()) {
                expected_summary +=
                    " · 年龄 " +
                    fixed3(events->front().age_years) +
                    "–" +
                    fixed3(events->back().age_years) +
                    " 岁";
            }
            if (view->summary != expected_summary) {
                std::puts(
                    "medieval profection hermetic lot aspect summary mismatch");
                ++failures;
            }
        }
        qizheng::western::
            MedievalProfectionAspectOptions bad_options;
        bad_options.max_age_years = 0.0;
        if (qizheng::app::
                make_western_medieval_profection_hermetic_lot_aspect_view_model(
                    chart, bad_options)) {
            std::puts(
                "medieval profection hermetic lot aspect view accepted zero max age");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto draconic =
            qizheng::western::build_draconic_chart(
                provider, chart,
                qizheng::western::NodeModel::TrueNode);
        const auto view =
            qizheng::app::
                make_western_draconic_chart_view_model(
                    provider, chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto longitude =
            [](const qizheng::western::Chart& c,
               std::size_t index) -> double {
                if (index <
                    qizheng::western::kBodyCount) {
                    return c.bodies[index]
                        .ecliptic.longitude_deg;
                }
                if (index ==
                    qizheng::western::kBodyCount) {
                    return c.angles.ascendant_deg;
                }
                return c.angles.midheaven_deg;
            };
        if (!draconic || !view) {
            std::fprintf(
                stderr,
                "draconic chart view: %s\n",
                !view ? view.error().c_str()
                      : draconic.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected;
            for (std::size_t index = 0;
                 index <
                 qizheng::western::kChartPointCount;
                 ++index) {
                std::string text{
                    qizheng::western::chart_point_name(
                        static_cast<
                            qizheng::western::ChartPoint>(
                            index))};
                text += " 本命 " +
                        fixed3(
                            longitude(chart, index)) +
                        "° 龙首 " +
                        fixed3(longitude(
                            draconic->chart, index)) +
                        "°";
                expected.push_back(std::move(text));
            }
            if (view->entries != expected) {
                std::puts(
                    "draconic chart entries mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->entries_text != expected_text) {
                std::puts(
                    "draconic chart join mismatch");
                ++failures;
            }
            if (view->summary !=
                "龙首盘 · 真交点 · 北交点 " +
                    fixed3(
                        draconic->node_longitude_deg) +
                    "° · 12 锚点") {
                std::puts(
                    "draconic chart summary mismatch");
                ++failures;
            }
        }
        auto bad_chart = chart;
        bad_chart.angles.ascendant_deg =
            std::nan("");
        if (qizheng::app::
                make_western_draconic_chart_view_model(
                    provider, bad_chart)) {
            std::puts(
                "draconic chart view accepted non-finite ascendant");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto harmonic =
            qizheng::western::build_harmonic_chart(
                chart, 5);
        const auto view =
            qizheng::app::
                make_western_harmonic_chart_view_model(
                    chart, 5);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto longitude =
            [](const qizheng::western::Chart& c,
               std::size_t index) -> double {
                if (index <
                    qizheng::western::kBodyCount) {
                    return c.bodies[index]
                        .ecliptic.longitude_deg;
                }
                if (index ==
                    qizheng::western::kBodyCount) {
                    return c.angles.ascendant_deg;
                }
                return c.angles.midheaven_deg;
            };
        if (!harmonic || !view) {
            std::fprintf(
                stderr,
                "harmonic chart view: %s\n",
                !view ? view.error().c_str()
                      : harmonic.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected;
            for (std::size_t index = 0;
                 index <
                 qizheng::western::kChartPointCount;
                 ++index) {
                std::string text{
                    qizheng::western::chart_point_name(
                        static_cast<
                            qizheng::western::ChartPoint>(
                            index))};
                text += " 本命 " +
                        fixed3(
                            longitude(chart, index)) +
                        "° 泛音 " +
                        fixed3(
                            harmonic->points[index]
                                .longitude_deg) +
                        "°";
                expected.push_back(std::move(text));
            }
            if (view->entries != expected) {
                std::puts(
                    "harmonic chart entries mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->entries_text !=
                expected_text) {
                std::puts(
                    "harmonic chart join mismatch");
                ++failures;
            }
            std::vector<std::string> expected_aspects;
            for (const auto& aspect :
                 harmonic->aspects) {
                std::string text{
                    qizheng::western::chart_point_name(
                        aspect.first)};
                text += ' ';
                text += qizheng::western::aspect_name(
                    aspect.kind);
                text += ' ';
                text += qizheng::western::chart_point_name(
                    aspect.second);
                text += " 分离 " +
                        fixed3(
                            aspect.separation_deg) +
                        "° 容许 " +
                        fixed3(aspect.orb_deg) +
                        "°";
                expected_aspects.push_back(
                    std::move(text));
            }
            if (view->aspects !=
                expected_aspects) {
                std::puts(
                    "harmonic chart aspects mismatch");
                ++failures;
            }
            std::string expected_aspects_text;
            for (std::size_t index = 0;
                 index <
                 expected_aspects.size();
                 ++index) {
                if (index != 0) {
                    expected_aspects_text +=
                        " · ";
                }
                expected_aspects_text +=
                    expected_aspects[index];
            }
            if (view->aspects_text !=
                expected_aspects_text) {
                std::puts(
                    "harmonic chart aspects join mismatch");
                ++failures;
            }
            if (view->summary !=
                "泛音盘 H5 · 12 锚点 · " +
                    std::to_string(
                        harmonic->aspects.size()) +
                    " 相位") {
                std::puts(
                    "harmonic chart summary mismatch");
                ++failures;
            }
        }
        if (qizheng::app::
                make_western_harmonic_chart_view_model(
                    chart, 0)) {
            std::puts(
                "harmonic chart view accepted zero harmonic");
            ++failures;
        }
        auto bad_chart = chart;
        bad_chart.angles.ascendant_deg =
            std::nan("");
        if (qizheng::app::
                make_western_harmonic_chart_view_model(
                    bad_chart, 5)) {
            std::puts(
                "harmonic chart view accepted non-finite ascendant");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::chart_midpoints(chart);
        const auto view =
            qizheng::app::make_western_midpoint_view_model(
                chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto sign_text = [](double longitude_deg) {
            const auto position =
                qizheng::western::zodiac_position(
                    longitude_deg);
            if (!position) {
                return std::string{};
            }
            int total_minutes =
                static_cast<int>(std::floor(
                    position->degree_in_sign * 60.0 +
                    1e-9));
            total_minutes =
                std::clamp(total_minutes, 0, 1799);
            std::string text{
                qizheng::western::zodiac_sign_name(
                    position->sign)};
            text += ' ';
            text += std::to_string(total_minutes / 60);
            text += "°";
            const int minutes = total_minutes % 60;
            if (minutes < 10) {
                text += '0';
            }
            text += std::to_string(minutes);
            text += "′";
            return text;
        };
        if (!set || !view) {
            std::fprintf(
                stderr,
                "midpoint chart view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected;
            for (const auto& item : set->positions) {
                std::string text{
                    qizheng::western::midpoint_anchor_name(
                        item.first)};
                text += '/';
                text +=
                    qizheng::western::midpoint_anchor_name(
                        item.second);
                text += " 直接 " +
                        fixed3(
                            item.direct_longitude_deg) +
                        "° " +
                        sign_text(
                            item.direct_longitude_deg) +
                        " " +
                        std::to_string(
                            item.direct_house) +
                        "宫 对点 " +
                        fixed3(
                            item.opposite_longitude_deg) +
                        "° " +
                        sign_text(
                            item.opposite_longitude_deg) +
                        " " +
                        std::to_string(
                            item.opposite_house) +
                        "宫";
                expected.push_back(std::move(text));
            }
            if (view->entries != expected) {
                std::puts(
                    "midpoint table entries mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->entries_text !=
                expected_text) {
                std::puts(
                    "midpoint table join mismatch");
                ++failures;
            }
            if (view->entries.size() != 66) {
                std::puts(
                    "midpoint table count mismatch");
                ++failures;
            }
            if (view->summary !=
                "中点表 66 对 · 12 锚点") {
                std::puts(
                    "midpoint table summary mismatch");
                ++failures;
            }
        }
        auto bad_chart = chart;
        bad_chart.houses.cusp_longitudes_deg[0] =
            std::nan("");
        if (qizheng::app::
                make_western_midpoint_view_model(
                    bad_chart)) {
            std::puts(
                "midpoint view accepted non-finite house cusp");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::midpoint_aspects(chart);
        const auto view =
            qizheng::app::
                make_western_midpoint_aspect_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto aspect_text =
            [&fixed3](const auto& aspects) {
                std::vector<std::string> expected;
                for (const auto& aspect : aspects) {
                    std::string text{
                        qizheng::western::midpoint_anchor_name(
                            aspect.first)};
                    text += '/';
                    text += qizheng::western::
                        midpoint_anchor_name(
                            aspect.second);
                    text += ' ';
                    text += qizheng::western::aspect_name(
                        aspect.kind);
                    text += ' ';
                    text += qizheng::western::
                        midpoint_anchor_name(
                            aspect.trigger);
                    text += ' ';
                    text += aspect.pole ==
                                    qizheng::western::
                                        MidpointPole::Direct
                                ? "直接"
                                : "对点";
                    text += " 中点 " +
                            fixed3(
                                aspect
                                    .midpoint_longitude_deg) +
                            "° 分离 " +
                            fixed3(
                                aspect.separation_deg) +
                            "° 容许 " +
                            fixed3(aspect.orb_deg) + "°";
                    expected.push_back(std::move(text));
                }
                return expected;
            };
        const auto join_text =
            [](const std::vector<std::string>& items) {
                std::string text;
                for (std::size_t index = 0;
                     index < items.size(); ++index) {
                    if (index != 0) {
                        text += " · ";
                    }
                    text += items[index];
                }
                return text;
            };
        if (!set || !view) {
            std::fprintf(
                stderr,
                "midpoint aspect view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            const auto expected =
                aspect_text(set->aspects);
            if (view->entries != expected) {
                std::puts(
                    "midpoint aspect entries mismatch");
                ++failures;
            }
            if (view->entries_text !=
                join_text(expected)) {
                std::puts(
                    "midpoint aspect join mismatch");
                ++failures;
            }
            if (view->summary !=
                "中点相位 " +
                    std::to_string(
                        set->aspects.size()) +
                    " 条 · 容许 " +
                    fixed3(
                        set->allowed_orb_deg) +
                    "°") {
                std::puts(
                    "midpoint aspect summary mismatch");
                ++failures;
            }
        }
        qizheng::western::MidpointAspectOptions opposite;
        opposite.include_opposite = true;
        const auto opposite_set =
            qizheng::western::midpoint_aspects(
                chart, opposite);
        const auto opposite_view =
            qizheng::app::
                make_western_midpoint_aspect_view_model(
                    chart, opposite);
        if (!opposite_set || !opposite_view) {
            std::fprintf(
                stderr,
                "midpoint aspect opposite view: %s\n",
                !opposite_view
                    ? opposite_view.error().c_str()
                    : opposite_set.error().c_str());
            ++failures;
        } else {
            const auto expected =
                aspect_text(opposite_set->aspects);
            if (opposite_view->entries != expected) {
                std::puts(
                    "midpoint aspect opposite entries mismatch");
                ++failures;
            }
            if (opposite_view->summary !=
                "中点相位 " +
                    std::to_string(
                        opposite_set->aspects.size()) +
                    " 条 · 容许 " +
                    fixed3(
                        opposite_set->allowed_orb_deg) +
                    "° · 含对点") {
                std::puts(
                    "midpoint aspect opposite summary mismatch");
                ++failures;
            }
        }
        qizheng::western::MidpointAspectOptions bad_orb;
        bad_orb.orb_deg = -1.0;
        if (qizheng::app::
                make_western_midpoint_aspect_view_model(
                    chart, bad_orb)) {
            std::puts(
                "midpoint aspect view accepted negative orb");
            ++failures;
        }
        auto bad_chart = chart;
        bad_chart.angles.ascendant_deg =
            std::nan("");
        if (qizheng::app::
                make_western_midpoint_aspect_view_model(
                    bad_chart)) {
            std::puts(
                "midpoint aspect view accepted non-finite ascendant");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::chart_midpoints_extended(
                chart);
        const auto view =
            qizheng::app::
                make_western_extended_midpoint_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto sign_text = [](double longitude_deg) {
            const auto position =
                qizheng::western::zodiac_position(
                    longitude_deg);
            if (!position) {
                return std::string{};
            }
            int total_minutes =
                static_cast<int>(std::floor(
                    position->degree_in_sign * 60.0 +
                    1e-9));
            total_minutes =
                std::clamp(total_minutes, 0, 1799);
            std::string text{
                qizheng::western::zodiac_sign_name(
                    position->sign)};
            text += ' ';
            text += std::to_string(total_minutes / 60);
            text += "°";
            const int minutes = total_minutes % 60;
            if (minutes < 10) {
                text += '0';
            }
            text += std::to_string(minutes);
            text += "′";
            return text;
        };
        if (!set || !view) {
            std::fprintf(
                stderr,
                "extended midpoint view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected;
            for (const auto& item : set->positions) {
                std::string text{
                    qizheng::western::
                        extended_midpoint_anchor_name(
                            item.first)};
                text += '/';
                text += qizheng::western::
                    extended_midpoint_anchor_name(
                        item.second);
                text += " 直接 " +
                        fixed3(
                            item.direct_longitude_deg) +
                        "° " +
                        sign_text(
                            item.direct_longitude_deg) +
                        " " +
                        std::to_string(
                            item.direct_house) +
                        "宫 对点 " +
                        fixed3(
                            item.opposite_longitude_deg) +
                        "° " +
                        sign_text(
                            item.opposite_longitude_deg) +
                        " " +
                        std::to_string(
                            item.opposite_house) +
                        "宫";
                expected.push_back(std::move(text));
            }
            if (view->entries != expected) {
                std::puts(
                    "extended midpoint entries mismatch");
                ++failures;
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            if (view->entries_text !=
                expected_text) {
                std::puts(
                    "extended midpoint join mismatch");
                ++failures;
            }
            if (view->entries.size() != 171) {
                std::puts(
                    "extended midpoint count mismatch");
                ++failures;
            }
            if (view->summary !=
                "扩展中点表 171 对 · 19 锚点") {
                std::puts(
                    "extended midpoint summary mismatch");
                ++failures;
            }
        }
        auto bad_chart = chart;
        bad_chart.houses.cusp_longitudes_deg[0] =
            std::nan("");
        if (qizheng::app::
                make_western_extended_midpoint_view_model(
                    bad_chart)) {
            std::puts(
                "extended midpoint view accepted non-finite house cusp");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::midpoint_aspects_extended(
                chart);
        const auto view =
            qizheng::app::
                make_western_extended_midpoint_aspect_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto aspect_text =
            [&fixed3](const auto& aspects) {
                std::vector<std::string> expected;
                for (const auto& aspect : aspects) {
                    std::string text{
                        qizheng::western::
                            extended_midpoint_anchor_name(
                                aspect.first)};
                    text += '/';
                    text += qizheng::western::
                        extended_midpoint_anchor_name(
                            aspect.second);
                    text += ' ';
                    text += qizheng::western::aspect_name(
                        aspect.kind);
                    text += ' ';
                    text += qizheng::western::
                        extended_midpoint_anchor_name(
                            aspect.trigger);
                    text += ' ';
                    text += aspect.pole ==
                                    qizheng::western::
                                        MidpointPole::Direct
                                ? "直接"
                                : "对点";
                    text += " 中点 " +
                            fixed3(
                                aspect
                                    .midpoint_longitude_deg) +
                            "° 分离 " +
                            fixed3(
                                aspect.separation_deg) +
                            "° 容许 " +
                            fixed3(aspect.orb_deg) + "°";
                    expected.push_back(std::move(text));
                }
                return expected;
            };
        const auto join_text =
            [](const std::vector<std::string>& items) {
                std::string text;
                for (std::size_t index = 0;
                     index < items.size(); ++index) {
                    if (index != 0) {
                        text += " · ";
                    }
                    text += items[index];
                }
                return text;
            };
        if (!set || !view) {
            std::fprintf(
                stderr,
                "extended midpoint aspect view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            const auto expected =
                aspect_text(set->aspects);
            if (view->entries != expected) {
                std::puts(
                    "extended midpoint aspect entries mismatch");
                ++failures;
            }
            if (view->entries_text !=
                join_text(expected)) {
                std::puts(
                    "extended midpoint aspect join mismatch");
                ++failures;
            }
            if (view->summary !=
                "扩展中点相位 " +
                    std::to_string(
                        set->aspects.size()) +
                    " 条 · 容许 " +
                    fixed3(
                        set->allowed_orb_deg) +
                    "°") {
                std::puts(
                    "extended midpoint aspect summary mismatch");
                ++failures;
            }
        }
        qizheng::western::MidpointAspectOptions opposite;
        opposite.include_opposite = true;
        const auto opposite_set =
            qizheng::western::midpoint_aspects_extended(
                chart, opposite);
        const auto opposite_view =
            qizheng::app::
                make_western_extended_midpoint_aspect_view_model(
                    chart, opposite);
        if (!opposite_set || !opposite_view) {
            std::fprintf(
                stderr,
                "extended midpoint aspect opposite view: %s\n",
                !opposite_view
                    ? opposite_view.error().c_str()
                    : opposite_set.error().c_str());
            ++failures;
        } else {
            const auto expected =
                aspect_text(opposite_set->aspects);
            if (opposite_view->entries != expected) {
                std::puts(
                    "extended midpoint aspect opposite entries mismatch");
                ++failures;
            }
            if (opposite_view->summary !=
                "扩展中点相位 " +
                    std::to_string(
                        opposite_set->aspects.size()) +
                    " 条 · 容许 " +
                    fixed3(
                        opposite_set->allowed_orb_deg) +
                    "° · 含对点") {
                std::puts(
                    "extended midpoint aspect opposite summary mismatch");
                ++failures;
            }
        }
        qizheng::western::MidpointAspectOptions bad_orb;
        bad_orb.orb_deg = -1.0;
        if (qizheng::app::
                make_western_extended_midpoint_aspect_view_model(
                    chart, bad_orb)) {
            std::puts(
                "extended midpoint aspect view accepted negative orb");
            ++failures;
        }
        auto bad_chart = chart;
        bad_chart.angles.ascendant_deg =
            std::nan("");
        if (qizheng::app::
                make_western_extended_midpoint_aspect_view_model(
                    bad_chart)) {
            std::puts(
                "extended midpoint aspect view accepted non-finite ascendant");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                midpoint_to_midpoint_aspects(chart);
        const auto view =
            qizheng::app::
                make_western_midpoint_to_midpoint_aspect_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto aspect_text =
            [&fixed3](const auto& aspects) {
                std::vector<std::string> expected;
                for (const auto& aspect : aspects) {
                    std::string text{
                        qizheng::western::midpoint_anchor_name(
                            aspect.first)};
                    text += '/';
                    text += qizheng::western::midpoint_anchor_name(
                        aspect.second);
                    text += ' ';
                    text += qizheng::western::aspect_name(
                        aspect.kind);
                    text += ' ';
                    text += qizheng::western::midpoint_anchor_name(
                        aspect.third);
                    text += '/';
                    text += qizheng::western::midpoint_anchor_name(
                        aspect.fourth);
                    text += ' ';
                    text += aspect.pole ==
                                    qizheng::western::
                                        MidpointPole::Direct
                                ? "直接"
                                : "对点";
                    text += " 中点 " +
                            fixed3(
                                aspect
                                    .first_midpoint_longitude_deg) +
                            "°/" +
                            fixed3(
                                aspect
                                    .second_midpoint_longitude_deg) +
                            "° 分离 " +
                            fixed3(
                                aspect.separation_deg) +
                            "° 容许 " +
                            fixed3(aspect.orb_deg) + "°";
                    expected.push_back(std::move(text));
                }
                return expected;
            };
        const auto join_text =
            [](const std::vector<std::string>& items) {
                std::string text;
                for (std::size_t index = 0;
                     index < items.size(); ++index) {
                    if (index != 0) {
                        text += " · ";
                    }
                    text += items[index];
                }
                return text;
            };
        if (!set || !view) {
            std::fprintf(
                stderr,
                "midpoint to midpoint aspect view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            const auto expected =
                aspect_text(set->aspects);
            if (view->entries != expected) {
                std::puts(
                    "midpoint to midpoint aspect entries mismatch");
                ++failures;
            }
            if (view->entries_text !=
                join_text(expected)) {
                std::puts(
                    "midpoint to midpoint aspect join mismatch");
                ++failures;
            }
            if (view->summary !=
                "中点间相位 " +
                    std::to_string(
                        set->aspects.size()) +
                    " 条 · 容许 " +
                    fixed3(
                        set->allowed_orb_deg) +
                    "°") {
                std::puts(
                    "midpoint to midpoint aspect summary mismatch");
                ++failures;
            }
        }
        qizheng::western::MidpointToMidpointAspectOptions
            no_shared;
        no_shared.exclude_shared_anchors = true;
        const auto no_shared_set =
            qizheng::western::midpoint_to_midpoint_aspects(
                chart, no_shared);
        const auto no_shared_view =
            qizheng::app::
                make_western_midpoint_to_midpoint_aspect_view_model(
                    chart, no_shared);
        if (!no_shared_set || !no_shared_view) {
            std::fprintf(
                stderr,
                "midpoint to midpoint aspect no-shared view: %s\n",
                !no_shared_view
                    ? no_shared_view.error().c_str()
                    : no_shared_set.error().c_str());
            ++failures;
        } else {
            if (no_shared_view->entries !=
                aspect_text(no_shared_set->aspects)) {
                std::puts(
                    "midpoint to midpoint aspect exclude-shared entries mismatch");
                ++failures;
            }
            if (no_shared_view->summary !=
                "中点间相位 " +
                    std::to_string(
                        no_shared_set->aspects.size()) +
                    " 条 · 容许 " +
                    fixed3(
                        no_shared_set->allowed_orb_deg) +
                    "° · 排除共锚") {
                std::puts(
                    "midpoint to midpoint aspect exclude-shared summary mismatch");
                ++failures;
            }
        }
        qizheng::western::MidpointToMidpointAspectOptions
            opposite;
        opposite.include_opposite = true;
        const auto opposite_set =
            qizheng::western::midpoint_to_midpoint_aspects(
                chart, opposite);
        const auto opposite_view =
            qizheng::app::
                make_western_midpoint_to_midpoint_aspect_view_model(
                    chart, opposite);
        if (!opposite_set || !opposite_view) {
            std::fprintf(
                stderr,
                "midpoint to midpoint aspect opposite view: %s\n",
                !opposite_view
                    ? opposite_view.error().c_str()
                    : opposite_set.error().c_str());
            ++failures;
        } else {
            if (opposite_view->entries !=
                aspect_text(opposite_set->aspects)) {
                std::puts(
                    "midpoint to midpoint aspect opposite entries mismatch");
                ++failures;
            }
            if (opposite_view->summary !=
                "中点间相位 " +
                    std::to_string(
                        opposite_set->aspects.size()) +
                    " 条 · 容许 " +
                    fixed3(
                        opposite_set->allowed_orb_deg) +
                    "° · 含对点") {
                std::puts(
                    "midpoint to midpoint aspect opposite summary mismatch");
                ++failures;
            }
        }
        qizheng::western::MidpointToMidpointAspectOptions
            bad_orb;
        bad_orb.orb_deg = -1.0;
        if (qizheng::app::
                make_western_midpoint_to_midpoint_aspect_view_model(
                    chart, bad_orb)) {
            std::puts(
                "midpoint to midpoint aspect view accepted negative orb");
            ++failures;
        }
        auto bad_chart = chart;
        bad_chart.angles.ascendant_deg =
            std::nan("");
        if (qizheng::app::
                make_western_midpoint_to_midpoint_aspect_view_model(
                    bad_chart)) {
            std::puts(
                "midpoint to midpoint aspect view accepted non-finite ascendant");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::
                midpoint_to_midpoint_aspects_extended(
                    chart);
        const auto view =
            qizheng::app::
                make_western_extended_midpoint_to_midpoint_aspect_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto aspect_text =
            [&fixed3](const auto& aspects) {
                std::vector<std::string> expected;
                for (const auto& aspect : aspects) {
                    std::string text{
                        qizheng::western::
                            extended_midpoint_anchor_name(
                                aspect.first)};
                    text += '/';
                    text += qizheng::western::
                        extended_midpoint_anchor_name(
                            aspect.second);
                    text += ' ';
                    text += qizheng::western::aspect_name(
                        aspect.kind);
                    text += ' ';
                    text += qizheng::western::
                        extended_midpoint_anchor_name(
                            aspect.third);
                    text += '/';
                    text += qizheng::western::
                        extended_midpoint_anchor_name(
                            aspect.fourth);
                    text += ' ';
                    text += aspect.pole ==
                                    qizheng::western::
                                        MidpointPole::Direct
                                ? "直接"
                                : "对点";
                    text += " 中点 " +
                            fixed3(
                                aspect
                                    .first_midpoint_longitude_deg) +
                            "°/" +
                            fixed3(
                                aspect
                                    .second_midpoint_longitude_deg) +
                            "° 分离 " +
                            fixed3(
                                aspect.separation_deg) +
                            "° 容许 " +
                            fixed3(aspect.orb_deg) + "°";
                    expected.push_back(std::move(text));
                }
                return expected;
            };
        const auto join_text =
            [](const std::vector<std::string>& items) {
                std::string text;
                for (std::size_t index = 0;
                     index < items.size(); ++index) {
                    if (index != 0) {
                        text += " · ";
                    }
                    text += items[index];
                }
                return text;
            };
        if (!set || !view) {
            std::fprintf(
                stderr,
                "extended midpoint to midpoint aspect view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            const auto expected =
                aspect_text(set->aspects);
            if (view->entries != expected) {
                std::puts(
                    "extended midpoint to midpoint aspect entries mismatch");
                ++failures;
            }
            if (view->entries_text !=
                join_text(expected)) {
                std::puts(
                    "extended midpoint to midpoint aspect join mismatch");
                ++failures;
            }
            if (view->summary !=
                "扩展中点间相位 " +
                    std::to_string(
                        set->aspects.size()) +
                    " 条 · 容许 " +
                    fixed3(
                        set->allowed_orb_deg) +
                    "°") {
                std::puts(
                    "extended midpoint to midpoint aspect summary mismatch");
                ++failures;
            }
        }
        qizheng::western::MidpointToMidpointAspectOptions
            no_shared;
        no_shared.exclude_shared_anchors = true;
        const auto no_shared_set =
            qizheng::western::
                midpoint_to_midpoint_aspects_extended(
                    chart, no_shared);
        const auto no_shared_view =
            qizheng::app::
                make_western_extended_midpoint_to_midpoint_aspect_view_model(
                    chart, no_shared);
        if (!no_shared_set || !no_shared_view) {
            std::fprintf(
                stderr,
                "extended midpoint to midpoint no-shared view: %s\n",
                !no_shared_view
                    ? no_shared_view.error().c_str()
                    : no_shared_set.error().c_str());
            ++failures;
        } else {
            if (no_shared_view->entries !=
                aspect_text(no_shared_set->aspects)) {
                std::puts(
                    "extended midpoint to midpoint exclude-shared entries mismatch");
                ++failures;
            }
            if (no_shared_view->summary !=
                "扩展中点间相位 " +
                    std::to_string(
                        no_shared_set->aspects.size()) +
                    " 条 · 容许 " +
                    fixed3(
                        no_shared_set->allowed_orb_deg) +
                    "° · 排除共锚") {
                std::puts(
                    "extended midpoint to midpoint exclude-shared summary mismatch");
                ++failures;
            }
        }
        qizheng::western::MidpointToMidpointAspectOptions
            opposite;
        opposite.include_opposite = true;
        const auto opposite_set =
            qizheng::western::
                midpoint_to_midpoint_aspects_extended(
                    chart, opposite);
        const auto opposite_view =
            qizheng::app::
                make_western_extended_midpoint_to_midpoint_aspect_view_model(
                    chart, opposite);
        if (!opposite_set || !opposite_view) {
            std::fprintf(
                stderr,
                "extended midpoint to midpoint opposite view: %s\n",
                !opposite_view
                    ? opposite_view.error().c_str()
                    : opposite_set.error().c_str());
            ++failures;
        } else {
            if (opposite_view->entries !=
                aspect_text(opposite_set->aspects)) {
                std::puts(
                    "extended midpoint to midpoint opposite entries mismatch");
                ++failures;
            }
            if (opposite_view->summary !=
                "扩展中点间相位 " +
                    std::to_string(
                        opposite_set->aspects.size()) +
                    " 条 · 容许 " +
                    fixed3(
                        opposite_set->allowed_orb_deg) +
                    "° · 含对点") {
                std::puts(
                    "extended midpoint to midpoint opposite summary mismatch");
                ++failures;
            }
        }
        qizheng::western::MidpointToMidpointAspectOptions
            bad_orb;
        bad_orb.orb_deg = -1.0;
        if (qizheng::app::
                make_western_extended_midpoint_to_midpoint_aspect_view_model(
                    chart, bad_orb)) {
            std::puts(
                "extended midpoint to midpoint aspect view accepted negative orb");
            ++failures;
        }
        auto bad_chart = chart;
        bad_chart.angles.ascendant_deg =
            std::nan("");
        if (qizheng::app::
                make_western_extended_midpoint_to_midpoint_aspect_view_model(
                    bad_chart)) {
            std::puts(
                "extended midpoint to midpoint aspect view accepted non-finite ascendant");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::dial90(chart);
        const auto view =
            qizheng::app::make_western_dial90_view_model(
                chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto join_text =
            [](const std::vector<std::string>& items) {
                std::string text;
                for (std::size_t index = 0;
                     index < items.size(); ++index) {
                    if (index != 0) {
                        text += " · ";
                    }
                    text += items[index];
                }
                return text;
            };
        if (!set || !view) {
            std::fprintf(
                stderr,
                "dial 90 view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected_entries;
            for (const auto& item : set->points) {
                std::string text{
                    qizheng::western::chart_point_name(
                        item.point)};
                text += " 黄经 " +
                        fixed3(item.longitude_deg) +
                        "° 盘位 " +
                        fixed3(item.dial_position_deg) +
                        "°";
                expected_entries.push_back(
                    std::move(text));
            }
            if (view->entries != expected_entries) {
                std::puts(
                    "dial 90 entries mismatch");
                ++failures;
            }
            if (view->entries_text !=
                join_text(expected_entries)) {
                std::puts(
                    "dial 90 entries join mismatch");
                ++failures;
            }
            if (view->entries.size() != 12) {
                std::puts(
                    "dial 90 entry count mismatch");
                ++failures;
            }
            std::vector<std::string> expected_contacts;
            for (const auto& item : set->contacts) {
                std::string text{
                    qizheng::western::chart_point_name(
                        item.first)};
                text += ' ';
                text += qizheng::western::aspect_name(
                    item.kind);
                text += ' ';
                text += qizheng::western::chart_point_name(
                    item.second);
                text += " 分离 " +
                        fixed3(item.separation_deg) +
                        "° 容许 " +
                        fixed3(item.orb_deg) + "°";
                expected_contacts.push_back(
                    std::move(text));
            }
            if (view->contacts != expected_contacts) {
                std::puts(
                    "dial 90 contacts mismatch");
                ++failures;
            }
            if (view->contacts_text !=
                join_text(expected_contacts)) {
                std::puts(
                    "dial 90 contacts join mismatch");
                ++failures;
            }
            std::vector<std::string> expected_tree;
            for (const auto& entry :
                 set->midpoint_tree) {
                for (const auto& picture :
                     entry.pictures) {
                    std::string text{
                        qizheng::western::
                            chart_point_name(
                                picture.focus)};
                    text += ' ';
                    text += qizheng::western::
                        chart_point_name(picture.first);
                    text += '/';
                    text += qizheng::western::
                        chart_point_name(picture.second);
                    text += ' ';
                    text += qizheng::western::aspect_name(
                        picture.kind);
                    text += " 中点 " +
                            fixed3(
                                picture
                                    .midpoint_longitude_deg) +
                            "° 盘位 " +
                            fixed3(
                                picture
                                    .midpoint_dial_position_deg) +
                            "° 分离 " +
                            fixed3(
                                picture.separation_deg) +
                            "° 容许 " +
                            fixed3(picture.orb_deg) +
                            "°";
                    expected_tree.push_back(
                        std::move(text));
                }
            }
            if (view->midpoint_tree !=
                expected_tree) {
                std::puts(
                    "dial 90 midpoint tree mismatch");
                ++failures;
            }
            if (view->midpoint_tree_text !=
                join_text(expected_tree)) {
                std::puts(
                    "dial 90 midpoint tree join mismatch");
                ++failures;
            }
            if (view->summary !=
                "90°盘 12 锚点 · " +
                    std::to_string(
                        set->contacts.size()) +
                    " 接触 · " +
                    std::to_string(
                        expected_tree.size()) +
                    " 图像 · 容许 " +
                    fixed3(set->allowed_orb_deg) +
                    "°") {
                std::puts(
                    "dial 90 summary mismatch");
                ++failures;
            }
        }
        qizheng::western::Dial90Options wide;
        wide.orb_deg = 2.0;
        const auto wide_set =
            qizheng::western::dial90(chart, wide);
        const auto wide_view =
            qizheng::app::make_western_dial90_view_model(
                chart, wide);
        if (!wide_set || !wide_view) {
            std::fprintf(
                stderr,
                "dial 90 wide orb view: %s\n",
                !wide_view
                    ? wide_view.error().c_str()
                    : wide_set.error().c_str());
            ++failures;
        } else {
            std::size_t picture_count = 0;
            for (const auto& entry :
                 wide_set->midpoint_tree) {
                picture_count += entry.pictures.size();
            }
            if (wide_view->summary !=
                "90°盘 12 锚点 · " +
                    std::to_string(
                        wide_set->contacts.size()) +
                    " 接触 · " +
                    std::to_string(picture_count) +
                    " 图像 · 容许 2.000°") {
                std::puts(
                    "dial 90 wide orb check failed");
                ++failures;
            }
        }
        qizheng::western::Dial90Options bad_orb;
        bad_orb.orb_deg = -1.0;
        if (qizheng::app::make_western_dial90_view_model(
                chart, bad_orb)) {
            std::puts(
                "dial 90 view accepted negative orb");
            ++failures;
        }
        auto bad_chart = chart;
        bad_chart.angles.ascendant_deg =
            std::nan("");
        if (qizheng::app::make_western_dial90_view_model(
                bad_chart)) {
            std::puts(
                "dial 90 view accepted non-finite ascendant");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::midpoint_dial(
                chart,
                qizheng::western::MidpointDialKind::
                    FortyFive);
        const auto view =
            qizheng::app::
                make_western_folded_dial_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto join_text =
            [](const std::vector<std::string>& items) {
                std::string text;
                for (std::size_t index = 0;
                     index < items.size(); ++index) {
                    if (index != 0) {
                        text += " · ";
                    }
                    text += items[index];
                }
                return text;
            };
        if (!set || !view) {
            std::fprintf(
                stderr,
                "folded dial view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected_entries;
            for (const auto& item : set->points) {
                std::string text{
                    qizheng::western::chart_point_name(
                        item.point)};
                text += " 黄经 " +
                        fixed3(item.longitude_deg) +
                        "° 盘位 " +
                        fixed3(item.dial_position_deg) +
                        "°";
                expected_entries.push_back(
                    std::move(text));
            }
            if (view->entries != expected_entries) {
                std::puts(
                    "folded dial entries mismatch");
                ++failures;
            }
            if (view->entries_text !=
                join_text(expected_entries)) {
                std::puts(
                    "folded dial entries join mismatch");
                ++failures;
            }
            if (view->entries.size() != 12) {
                std::puts(
                    "folded dial entry count mismatch");
                ++failures;
            }
            std::vector<std::string> expected_contacts;
            for (const auto& item : set->contacts) {
                std::string text{
                    qizheng::western::chart_point_name(
                        item.first)};
                text += ' ';
                text += qizheng::western::chart_point_name(
                    item.second);
                text += " 精确 " +
                        fixed3(item.exact_angle_deg) +
                        "° 分离 " +
                        fixed3(item.separation_deg) +
                        "° 容许 " +
                        fixed3(item.orb_deg) + "°";
                expected_contacts.push_back(
                    std::move(text));
            }
            if (view->contacts != expected_contacts) {
                std::puts(
                    "folded dial contacts mismatch");
                ++failures;
            }
            if (view->contacts_text !=
                join_text(expected_contacts)) {
                std::puts(
                    "folded dial contacts join mismatch");
                ++failures;
            }
            std::vector<std::string> expected_tree;
            for (const auto& entry :
                 set->midpoint_tree) {
                for (const auto& picture :
                     entry.pictures) {
                    std::string text{
                        qizheng::western::
                            chart_point_name(
                                picture.focus)};
                    text += ' ';
                    text += qizheng::western::
                        chart_point_name(picture.first);
                    text += '/';
                    text += qizheng::western::
                        chart_point_name(picture.second);
                    text += " 精确 " +
                            fixed3(
                                picture.exact_angle_deg) +
                            "° 中点 " +
                            fixed3(
                                picture
                                    .midpoint_longitude_deg) +
                            "° 盘位 " +
                            fixed3(
                                picture
                                    .midpoint_dial_position_deg) +
                            "° 分离 " +
                            fixed3(
                                picture.separation_deg) +
                            "° 容许 " +
                            fixed3(picture.orb_deg) +
                            "°";
                    expected_tree.push_back(
                        std::move(text));
                }
            }
            if (view->midpoint_tree !=
                expected_tree) {
                std::puts(
                    "folded dial midpoint tree mismatch");
                ++failures;
            }
            if (view->midpoint_tree_text !=
                join_text(expected_tree)) {
                std::puts(
                    "folded dial midpoint tree join mismatch");
                ++failures;
            }
            if (view->summary !=
                "45°折叠盘 12 锚点 · " +
                    std::to_string(
                        set->contacts.size()) +
                    " 接触 · " +
                    std::to_string(
                        expected_tree.size()) +
                    " 图像 · 容许 " +
                    fixed3(set->allowed_orb_deg) +
                    "°") {
                std::puts(
                    "folded dial summary mismatch");
                ++failures;
            }
        }
        const auto half_set =
            qizheng::western::midpoint_dial(
                chart,
                qizheng::western::MidpointDialKind::
                    TwentyTwoPointFive);
        const auto half_view =
            qizheng::app::
                make_western_folded_dial_view_model(
                    chart,
                    qizheng::western::MidpointDialKind::
                        TwentyTwoPointFive);
        if (!half_set || !half_view) {
            std::fprintf(
                stderr,
                "half folded dial view: %s\n",
                !half_view
                    ? half_view.error().c_str()
                    : half_set.error().c_str());
            ++failures;
        } else {
            std::size_t half_tree = 0;
            for (const auto& entry :
                 half_set->midpoint_tree) {
                half_tree += entry.pictures.size();
            }
            if (half_view->entries.size() != 12 ||
                half_view->summary !=
                    "22.5°折叠盘 12 锚点 · " +
                        std::to_string(
                            half_set->contacts.size()) +
                        " 接触 · " +
                        std::to_string(half_tree) +
                        " 图像 · 容许 " +
                        fixed3(
                            half_set->allowed_orb_deg) +
                        "°") {
                std::puts(
                    "half folded dial check failed");
                ++failures;
            }
        }
        if (qizheng::app::
                make_western_folded_dial_view_model(
                    chart,
                    static_cast<
                        qizheng::western::MidpointDialKind>(
                        99))) {
            std::puts(
                "folded dial view accepted invalid dial kind");
            ++failures;
        }
        qizheng::western::MidpointDialOptions bad_orb;
        bad_orb.orb_deg = -1.0;
        if (qizheng::app::
                make_western_folded_dial_view_model(
                    chart,
                    qizheng::western::MidpointDialKind::
                        FortyFive,
                    bad_orb)) {
            std::puts(
                "folded dial view accepted negative orb");
            ++failures;
        }
        auto bad_chart = chart;
        bad_chart.angles.ascendant_deg =
            std::nan("");
        if (qizheng::app::
                make_western_folded_dial_view_model(
                    bad_chart)) {
            std::puts(
                "folded dial view accepted non-finite ascendant");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::dial90_extended(chart);
        const auto view =
            qizheng::app::
                make_western_extended_dial90_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto join_text =
            [](const std::vector<std::string>& items) {
                std::string text;
                for (std::size_t index = 0;
                     index < items.size(); ++index) {
                    if (index != 0) {
                        text += " · ";
                    }
                    text += items[index];
                }
                return text;
            };
        if (!set || !view) {
            std::fprintf(
                stderr,
                "extended dial 90 view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected_entries;
            for (const auto& item : set->points) {
                std::string text{
                    qizheng::western::
                        extended_midpoint_anchor_name(
                            item.point)};
                text += " 黄经 " +
                        fixed3(item.longitude_deg) +
                        "° 盘位 " +
                        fixed3(item.dial_position_deg) +
                        "°";
                expected_entries.push_back(
                    std::move(text));
            }
            if (view->entries != expected_entries) {
                std::puts(
                    "extended dial 90 entries mismatch");
                ++failures;
            }
            if (view->entries_text !=
                join_text(expected_entries)) {
                std::puts(
                    "extended dial 90 entries join mismatch");
                ++failures;
            }
            if (view->entries.size() != 19) {
                std::puts(
                    "extended dial 90 entry count mismatch");
                ++failures;
            }
            std::vector<std::string> expected_contacts;
            for (const auto& item : set->contacts) {
                std::string text{
                    qizheng::western::
                        extended_midpoint_anchor_name(
                            item.first)};
                text += ' ';
                text += qizheng::western::aspect_name(
                    item.kind);
                text += ' ';
                text += qizheng::western::
                    extended_midpoint_anchor_name(
                        item.second);
                text += " 分离 " +
                        fixed3(item.separation_deg) +
                        "° 容许 " +
                        fixed3(item.orb_deg) + "°";
                expected_contacts.push_back(
                    std::move(text));
            }
            if (view->contacts != expected_contacts) {
                std::puts(
                    "extended dial 90 contacts mismatch");
                ++failures;
            }
            if (view->contacts_text !=
                join_text(expected_contacts)) {
                std::puts(
                    "extended dial 90 contacts join mismatch");
                ++failures;
            }
            std::vector<std::string> expected_tree;
            for (const auto& entry :
                 set->midpoint_tree) {
                for (const auto& picture :
                     entry.pictures) {
                    std::string text{
                        qizheng::western::
                            extended_midpoint_anchor_name(
                                picture.focus)};
                    text += ' ';
                    text += qizheng::western::
                        extended_midpoint_anchor_name(
                            picture.first);
                    text += '/';
                    text += qizheng::western::
                        extended_midpoint_anchor_name(
                            picture.second);
                    text += ' ';
                    text += qizheng::western::aspect_name(
                        picture.kind);
                    text += " 中点 " +
                            fixed3(
                                picture
                                    .midpoint_longitude_deg) +
                            "° 盘位 " +
                            fixed3(
                                picture
                                    .midpoint_dial_position_deg) +
                            "° 分离 " +
                            fixed3(
                                picture.separation_deg) +
                            "° 容许 " +
                            fixed3(picture.orb_deg) +
                            "°";
                    expected_tree.push_back(
                        std::move(text));
                }
            }
            if (view->midpoint_tree !=
                expected_tree) {
                std::puts(
                    "extended dial 90 midpoint tree mismatch");
                ++failures;
            }
            if (view->midpoint_tree_text !=
                join_text(expected_tree)) {
                std::puts(
                    "extended dial 90 midpoint tree join mismatch");
                ++failures;
            }
            if (view->summary !=
                "扩展 90°盘 19 锚点 · " +
                    std::to_string(
                        set->contacts.size()) +
                    " 接触 · " +
                    std::to_string(
                        expected_tree.size()) +
                    " 图像 · 容许 " +
                    fixed3(set->allowed_orb_deg) +
                    "°") {
                std::puts(
                    "extended dial 90 summary mismatch");
                ++failures;
            }
        }
        qizheng::western::Dial90Options wide;
        wide.orb_deg = 2.0;
        const auto wide_set =
            qizheng::western::dial90_extended(
                chart, wide);
        const auto wide_view =
            qizheng::app::
                make_western_extended_dial90_view_model(
                    chart, wide);
        if (!wide_set || !wide_view) {
            std::fprintf(
                stderr,
                "extended dial 90 wide view: %s\n",
                !wide_view
                    ? wide_view.error().c_str()
                    : wide_set.error().c_str());
            ++failures;
        } else {
            std::size_t picture_count = 0;
            for (const auto& entry :
                 wide_set->midpoint_tree) {
                picture_count += entry.pictures.size();
            }
            if (wide_view->summary !=
                "扩展 90°盘 19 锚点 · " +
                    std::to_string(
                        wide_set->contacts.size()) +
                    " 接触 · " +
                    std::to_string(picture_count) +
                    " 图像 · 容许 2.000°") {
                std::puts(
                    "extended dial 90 wide orb check failed");
                ++failures;
            }
        }
        qizheng::western::Dial90Options bad_orb;
        bad_orb.orb_deg = -1.0;
        if (qizheng::app::
                make_western_extended_dial90_view_model(
                    chart, bad_orb)) {
            std::puts(
                "extended dial 90 view accepted negative orb");
            ++failures;
        }
        auto bad_chart = chart;
        bad_chart.angles.ascendant_deg =
            std::nan("");
        if (qizheng::app::
                make_western_extended_dial90_view_model(
                    bad_chart)) {
            std::puts(
                "extended dial 90 view accepted non-finite ascendant");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::midpoint_dial_extended(
                chart,
                qizheng::western::MidpointDialKind::
                    FortyFive);
        const auto view =
            qizheng::app::
                make_western_extended_folded_dial_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto join_text =
            [](const std::vector<std::string>& items) {
                std::string text;
                for (std::size_t index = 0;
                     index < items.size(); ++index) {
                    if (index != 0) {
                        text += " · ";
                    }
                    text += items[index];
                }
                return text;
            };
        if (!set || !view) {
            std::fprintf(
                stderr,
                "extended folded dial view: %s\n",
                !view ? view.error().c_str()
                      : set.error().c_str());
            ++failures;
        } else {
            std::vector<std::string> expected_entries;
            for (const auto& item : set->points) {
                std::string text{
                    qizheng::western::
                        extended_midpoint_anchor_name(
                            item.point)};
                text += " 黄经 " +
                        fixed3(item.longitude_deg) +
                        "° 盘位 " +
                        fixed3(item.dial_position_deg) +
                        "°";
                expected_entries.push_back(
                    std::move(text));
            }
            if (view->entries != expected_entries) {
                std::puts(
                    "extended folded dial entries mismatch");
                ++failures;
            }
            if (view->entries_text !=
                join_text(expected_entries)) {
                std::puts(
                    "extended folded dial entries join mismatch");
                ++failures;
            }
            if (view->entries.size() != 19) {
                std::puts(
                    "extended folded dial entry count mismatch");
                ++failures;
            }
            std::vector<std::string> expected_contacts;
            for (const auto& item : set->contacts) {
                std::string text{
                    qizheng::western::
                        extended_midpoint_anchor_name(
                            item.first)};
                text += ' ';
                text += qizheng::western::
                    extended_midpoint_anchor_name(
                        item.second);
                text += " 精确 " +
                        fixed3(item.exact_angle_deg) +
                        "° 分离 " +
                        fixed3(item.separation_deg) +
                        "° 容许 " +
                        fixed3(item.orb_deg) + "°";
                expected_contacts.push_back(
                    std::move(text));
            }
            if (view->contacts != expected_contacts) {
                std::puts(
                    "extended folded dial contacts mismatch");
                ++failures;
            }
            if (view->contacts_text !=
                join_text(expected_contacts)) {
                std::puts(
                    "extended folded dial contacts join mismatch");
                ++failures;
            }
            std::vector<std::string> expected_tree;
            for (const auto& entry :
                 set->midpoint_tree) {
                for (const auto& picture :
                     entry.pictures) {
                    std::string text{
                        qizheng::western::
                            extended_midpoint_anchor_name(
                                picture.focus)};
                    text += ' ';
                    text += qizheng::western::
                        extended_midpoint_anchor_name(
                            picture.first);
                    text += '/';
                    text += qizheng::western::
                        extended_midpoint_anchor_name(
                            picture.second);
                    text += " 精确 " +
                            fixed3(
                                picture.exact_angle_deg) +
                            "° 中点 " +
                            fixed3(
                                picture
                                    .midpoint_longitude_deg) +
                            "° 盘位 " +
                            fixed3(
                                picture
                                    .midpoint_dial_position_deg) +
                            "° 分离 " +
                            fixed3(
                                picture.separation_deg) +
                            "° 容许 " +
                            fixed3(picture.orb_deg) +
                            "°";
                    expected_tree.push_back(
                        std::move(text));
                }
            }
            if (view->midpoint_tree !=
                expected_tree) {
                std::puts(
                    "extended folded dial midpoint tree mismatch");
                ++failures;
            }
            if (view->midpoint_tree_text !=
                join_text(expected_tree)) {
                std::puts(
                    "extended folded dial midpoint tree join mismatch");
                ++failures;
            }
            if (view->summary !=
                "扩展 45°折叠盘 19 锚点 · " +
                    std::to_string(
                        set->contacts.size()) +
                    " 接触 · " +
                    std::to_string(
                        expected_tree.size()) +
                    " 图像 · 容许 " +
                    fixed3(set->allowed_orb_deg) +
                    "°") {
                std::puts(
                    "extended folded dial summary mismatch");
                ++failures;
            }
        }
        const auto half_set =
            qizheng::western::midpoint_dial_extended(
                chart,
                qizheng::western::MidpointDialKind::
                    TwentyTwoPointFive);
        const auto half_view =
            qizheng::app::
                make_western_extended_folded_dial_view_model(
                    chart,
                    qizheng::western::MidpointDialKind::
                        TwentyTwoPointFive);
        if (!half_set || !half_view) {
            std::fprintf(
                stderr,
                "half extended folded dial view: %s\n",
                !half_view
                    ? half_view.error().c_str()
                    : half_set.error().c_str());
            ++failures;
        } else {
            std::size_t half_tree = 0;
            for (const auto& entry :
                 half_set->midpoint_tree) {
                half_tree += entry.pictures.size();
            }
            if (half_view->entries.size() != 19 ||
                half_view->summary !=
                    "扩展 22.5°折叠盘 19 锚点 · " +
                        std::to_string(
                            half_set->contacts.size()) +
                        " 接触 · " +
                        std::to_string(half_tree) +
                        " 图像 · 容许 " +
                        fixed3(
                            half_set->allowed_orb_deg) +
                        "°") {
                std::puts(
                    "half extended folded dial check failed");
                ++failures;
            }
        }
        if (qizheng::app::
                make_western_extended_folded_dial_view_model(
                    chart,
                    static_cast<
                        qizheng::western::MidpointDialKind>(
                        99))) {
            std::puts(
                "extended folded dial view accepted invalid dial kind");
            ++failures;
        }
        qizheng::western::MidpointDialOptions bad_orb;
        bad_orb.orb_deg = -1.0;
        if (qizheng::app::
                make_western_extended_folded_dial_view_model(
                    chart,
                    qizheng::western::MidpointDialKind::
                        FortyFive,
                    bad_orb)) {
            std::puts(
                "extended folded dial view accepted negative orb");
            ++failures;
        }
        auto bad_chart = chart;
        bad_chart.angles.ascendant_deg =
            std::nan("");
        if (qizheng::app::
                make_western_extended_folded_dial_view_model(
                    bad_chart)) {
            std::puts(
                "extended folded dial view accepted non-finite ascendant");
            ++failures;
        }
    }
    {
        const auto& base =
            western_view->chart.request;
        auto partner = base;
        partner.jd_tdb += 10.0;
        partner.jd_ut1 += 10.0;
        partner.jd_tt += 10.0;
        partner.location.latitude_deg = 10.0;
        partner.location.longitude_deg = 20.0;
        const auto davison =
            qizheng::western::build_davison_chart(
                provider,
                qizheng::western::DavisonBirth{
                    base.jd_ut1, base.location},
                qizheng::western::DavisonBirth{
                    partner.jd_ut1, partner.location});
        const auto view =
            qizheng::app::
                make_western_davison_view_model(
                    provider, base, partner);
        if (!davison || !view) {
            std::fprintf(
                stderr,
                "davison view: %s\n",
                !view ? view.error().c_str()
                      : davison.error().c_str());
            ++failures;
        } else {
            if (view->title != "戴维森盘" ||
                view->subtitle.rfind(
                    "戴维森时空盘 · ", 0) != 0) {
                std::puts(
                    "davison title/subtitle mismatch");
                ++failures;
            }
            if (view->davison_rows.size() != 5) {
                std::puts(
                    "davison rows count mismatch");
                ++failures;
            } else {
                const std::array<std::string, 4>
                    labels{"第一盘", "第二盘",
                           "地点一", "地点二"};
                for (std::size_t index = 0;
                     index < labels.size(); ++index) {
                    if (view->davison_rows[index].label !=
                        labels[index]) {
                        std::puts(
                            "davison row label mismatch");
                        ++failures;
                    }
                }
                if (view->davison_rows[0].value.rfind(
                        "UT1 ", 0) != 0 ||
                    view->davison_rows[1].value.rfind(
                        "UT1 ", 0) != 0 ||
                    view->davison_rows[4].value !=
                        "UT1 时间中点 · 经纬度中点") {
                    std::puts(
                        "davison row value mismatch");
                    ++failures;
                }
            }
            if (view->chart.request.jd_tdb !=
                    davison->request.jd_tdb ||
                view->chart.request.jd_ut1 !=
                    davison->request.jd_ut1 ||
                view->chart.request.location.latitude_deg !=
                    davison->request.location.latitude_deg ||
                view->chart.request.location.longitude_deg !=
                    davison->request.location.longitude_deg) {
                std::puts(
                    "davison request mismatch");
                ++failures;
            }
            if (view->chart.bodies[0].ecliptic.longitude_deg !=
                davison->bodies[0].ecliptic.longitude_deg) {
                std::puts(
                    "davison body mismatch");
                ++failures;
            }
        }
        auto bad_partner = partner;
        bad_partner.jd_ut1 = std::nan("");
        if (qizheng::app::
                make_western_davison_view_model(
                    provider, base, bad_partner)) {
            std::puts(
                "davison view accepted non-finite UT1");
            ++failures;
        }
    }
    {
        const auto& base =
            western_view->chart.request;
        auto partner = base;
        partner.jd_tdb += 10.0;
        partner.jd_ut1 += 10.0;
        partner.jd_tt += 10.0;
        partner.location.latitude_deg = 10.0;
        partner.location.longitude_deg = 20.0;
        const auto base_chart =
            qizheng::western::build_chart(
                provider, base);
        const auto partner_chart =
            qizheng::western::build_chart(
                provider, partner);
        const auto relationship =
            qizheng::western::build_davison_chart(
                provider,
                qizheng::western::DavisonBirth{
                    base.jd_ut1, base.location},
                qizheng::western::DavisonBirth{
                    partner.jd_ut1,
                    partner.location});
        const auto view =
            qizheng::app::
                make_western_marks_view_model(
                    provider, base, partner);
        if (!base_chart || !partner_chart ||
            !relationship || !view) {
            std::puts("marks view failed");
            ++failures;
        } else {
            const auto first_marks =
                qizheng::western::build_marks_chart(
                    provider, *base_chart,
                    *relationship);
            const auto second_marks =
                qizheng::western::build_marks_chart(
                    provider, *partner_chart,
                    *relationship);
            if (!first_marks || !second_marks) {
                std::puts(
                    "marks relation chart build failed");
                ++failures;
            } else {
                if (view->first.title != "第一方马盘" ||
                    view->second.title != "第二方马盘" ||
                    view->first.subtitle.rfind(
                        "马盘 · ", 0) != 0 ||
                    view->second.subtitle.rfind(
                        "马盘 · ", 0) != 0) {
                    std::puts(
                        "marks title/subtitle mismatch");
                    ++failures;
                }
                if (view->rows.size() != 6) {
                    std::puts(
                        "marks rows count mismatch");
                    ++failures;
                } else {
                    const std::array<std::string, 5>
                        labels{"第一方马盘", "第二方马盘",
                               "关系盘", "地点一",
                               "地点二"};
                    for (std::size_t index = 0;
                         index < labels.size();
                         ++index) {
                        if (view->rows[index].label !=
                            labels[index]) {
                            std::puts(
                                "marks row label mismatch");
                            ++failures;
                        }
                    }
                    if (view->rows[5].label != "说明" ||
                        view->rows[0].value.rfind(
                            "UT1 ", 0) != 0 ||
                        view->rows[1].value.rfind(
                            "UT1 ", 0) != 0 ||
                        view->rows[2].value.rfind(
                            "UT1 ", 0) != 0 ||
                        view->rows[0].value.find(
                            view->first.location_subtitle) ==
                            std::string::npos ||
                        view->rows[1].value.find(
                            view->second.location_subtitle) ==
                            std::string::npos ||
                        view->rows[5].value !=
                            "本命与戴维森关系盘二次中点") {
                        std::puts(
                            "marks row value mismatch");
                        ++failures;
                    }
                }
                if (view->first.chart.request.jd_tdb !=
                        first_marks->request.jd_tdb ||
                    view->first.chart.request.jd_ut1 !=
                        first_marks->request.jd_ut1 ||
                    view->first.chart.request.location
                            .latitude_deg !=
                        first_marks->request.location
                            .latitude_deg ||
                    view->first.chart.request.location
                            .longitude_deg !=
                        first_marks->request.location
                            .longitude_deg ||
                    view->second.chart.request.jd_tdb !=
                        second_marks->request.jd_tdb ||
                    view->second.chart.request.jd_ut1 !=
                        second_marks->request.jd_ut1) {
                    std::puts(
                        "marks request mismatch");
                    ++failures;
                }
                if (view->first.chart.bodies[0]
                            .ecliptic.longitude_deg !=
                        first_marks->bodies[0]
                            .ecliptic.longitude_deg ||
                    view->second.chart.bodies[0]
                            .ecliptic.longitude_deg !=
                        second_marks->bodies[0]
                            .ecliptic.longitude_deg) {
                    std::puts(
                        "marks body mismatch");
                    ++failures;
                }
                if (std::fabs(
                        view->first.chart.request.jd_ut1 -
                        (0.5 * base.jd_ut1 +
                         0.5 * relationship->request
                             .jd_ut1)) > 1e-9 ||
                    std::fabs(
                        view->second.chart.request.jd_ut1 -
                        (0.5 * partner.jd_ut1 +
                         0.5 * relationship->request
                             .jd_ut1)) > 1e-9) {
                    std::puts(
                        "marks midpoint mismatch");
                    ++failures;
                }
            }
        }
        auto bad_partner = partner;
        bad_partner.jd_ut1 = std::nan("");
        if (qizheng::app::
                make_western_marks_view_model(
                    provider, base, bad_partner)) {
            std::puts(
                "marks view accepted non-finite UT1");
            ++failures;
        }
    }
    {
        const auto& natal = western_view->chart;
        const qizheng::GeoLocation new_location{10.0, 20.0};
        const auto relocation =
            qizheng::western::build_relocation_chart(
                provider, natal, new_location);
        const auto view =
            qizheng::app::
                make_western_relocation_view_model(
                    provider, natal, new_location);
        if (!relocation || !view) {
            std::puts("relocation view failed");
            ++failures;
        } else {
            if (view->title != "重置盘" ||
                view->subtitle.rfind(
                    "重置盘 · ", 0) != 0) {
                std::puts(
                    "relocation title/subtitle mismatch");
                ++failures;
            }
            if (view->relocation_rows.size() != 5) {
                std::puts(
                    "relocation rows count mismatch");
                ++failures;
            } else {
                const std::array<std::string, 5>
                    labels{"本命地点", "重置地点", "上升",
                           "中天", "说明"};
                for (std::size_t index = 0;
                     index < labels.size(); ++index) {
                    if (view->relocation_rows[index]
                            .label != labels[index]) {
                        std::puts(
                            "relocation row label mismatch");
                        ++failures;
                    }
                }
                if (view->relocation_rows[0].value !=
                        "北纬 39.9042° · 东经 116.4074°" ||
                    view->relocation_rows[1].value !=
                        "北纬 10.0000° · 东经 20.0000°" ||
                    view->relocation_rows[2].value.rfind(
                        "本命 ", 0) != 0 ||
                    view->relocation_rows[2].value.find(
                        " · 重置 ") ==
                        std::string::npos ||
                    view->relocation_rows[3].value.rfind(
                        "本命 ", 0) != 0 ||
                    view->relocation_rows[3].value.find(
                        " · 重置 ") ==
                        std::string::npos ||
                    view->relocation_rows[4].value !=
                        "同出生时刻与宫制 · 仅换地点") {
                    std::puts(
                        "relocation row value mismatch");
                    ++failures;
                }
            }
            if (view->chart.request.jd_tdb !=
                    natal.request.jd_tdb ||
                view->chart.request.jd_ut1 !=
                    natal.request.jd_ut1 ||
                view->chart.request.location
                        .latitude_deg != 10.0 ||
                view->chart.request.location
                        .longitude_deg != 20.0 ||
                view->chart.angles.ascendant_deg !=
                    relocation->angles.ascendant_deg ||
                view->chart.angles.midheaven_deg !=
                    relocation->angles.midheaven_deg) {
                std::puts(
                    "relocation angles/request mismatch");
                ++failures;
            }
            if (view->chart.bodies[0]
                        .ecliptic.longitude_deg !=
                    natal.bodies[0]
                        .ecliptic.longitude_deg ||
                western_view->chart.request.location
                        .latitude_deg != 39.9042 ||
                western_view->chart.request.location
                        .longitude_deg != 116.4074) {
                std::puts(
                    "relocation body/natal mutation mismatch");
                ++failures;
            }
        }
        const auto same =
            qizheng::app::
                make_western_relocation_view_model(
                    provider, natal,
                    natal.request.location);
        if (!same ||
            same->chart.angles.ascendant_deg !=
                natal.angles.ascendant_deg ||
            same->chart.angles.midheaven_deg !=
                natal.angles.midheaven_deg) {
            std::puts(
                "relocation same-place mismatch");
            ++failures;
        }
        const auto bad =
            qizheng::app::
                make_western_relocation_view_model(
                    provider, natal,
                    qizheng::GeoLocation{95.0, 0.0});
        if (bad) {
            std::puts(
                "relocation view accepted invalid latitude");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto set =
            qizheng::western::phased_aspects(chart);
        const auto view =
            qizheng::app::
                make_western_phased_aspect_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const std::array<std::string, 10> body_names{
            "太阳", "月亮", "水星", "金星", "火星",
            "木星", "土星", "天王星", "海王星",
            "冥王星"};
        const auto body_text =
            [&](qizheng::Body body) -> std::string {
            const auto found = std::find(
                qizheng::western::kBodyOrder.begin(),
                qizheng::western::kBodyOrder.end(),
                body);
            if (found ==
                qizheng::western::kBodyOrder.end()) {
                return {};
            }
            return body_names[static_cast<std::size_t>(
                found -
                qizheng::western::kBodyOrder.begin())];
        };
        if (!set || !view) {
            std::puts(
                "phased aspect view failed");
            ++failures;
        } else {
            if (view->aspects.size() !=
                    set->aspects.size() ||
                view->summary !=
                    "十曜 · 星体容许度 · " +
                        std::to_string(
                            set->aspects.size()) +
                        " 条入相出相相位") {
                std::puts(
                    "phased aspect view count/summary mismatch");
                ++failures;
            }
            std::string expected;
            for (std::size_t index = 0;
                 index < set->aspects.size();
                 ++index) {
                const auto& aspect =
                    set->aspects[index];
                std::string text{
                    body_text(aspect.first)};
                text += ' ';
                text += qizheng::western::aspect_name(
                    aspect.kind);
                text += ' ';
                text += body_text(aspect.second);
                text += ' ';
                text +=
                    qizheng::western::
                        aspect_application_name(
                            aspect.application);
                text += " 分离 " +
                        fixed3(
                            aspect.separation_deg) +
                        "°";
                text += " 偏差 " +
                        fixed3(aspect.orb_deg) +
                        "°";
                text += " 容许 " +
                        fixed3(
                            aspect.allowed_orb_deg) +
                        "°";
                if (index != 0) {
                    expected += " · ";
                }
                expected += text;
                if (index < view->aspects.size() &&
                    view->aspects[index] != text) {
                    std::puts(
                        "phased aspect row text mismatch");
                    ++failures;
                }
            }
            if (view->aspects_text != expected) {
                std::puts(
                    "phased aspect text mismatch");
                ++failures;
            }
            if (view->aspects_text.find("天王星") !=
                    std::string::npos ||
                view->aspects_text.find("海王星") !=
                    std::string::npos ||
                view->aspects_text.find("冥王星") !=
                    std::string::npos) {
                std::puts(
                    "phased aspect default included outer planets");
                ++failures;
            }
        }
        qizheng::western::PhasedAspectOptions sum_options;
        sum_options.combination =
            qizheng::western::OrbCombination::Sum;
        const auto sum_set =
            qizheng::western::phased_aspects(
                chart, sum_options);
        const auto sum_view =
            qizheng::app::
                make_western_phased_aspect_view_model(
                    chart, sum_options);
        if (!sum_set || !sum_view ||
            sum_view->aspects.size() !=
                sum_set->aspects.size() ||
            sum_view->summary.find(
                std::to_string(sum_set->aspects.size()) +
                " 条入相出相相位") ==
                std::string::npos) {
            std::puts(
                "phased aspect sum view mismatch");
            ++failures;
        }
        auto bad_chart = chart;
        bad_chart.bodies[0].ecliptic.longitude_deg =
            std::nan("");
        if (qizheng::app::
                make_western_phased_aspect_view_model(
                    bad_chart)) {
            std::puts(
                "phased aspect view accepted non-finite longitude");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto domain =
            qizheng::western::chart_point_aspects(chart);
        const auto view =
            qizheng::app::
                make_western_chart_point_aspect_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!domain || !view ||
            view->aspects.size() !=
                domain->aspects.size() ||
            view->aspects.empty()) {
            std::fprintf(
                stderr,
                "chart point aspect view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!domain ? domain.error().c_str()
                               : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            for (std::size_t index = 0;
                 index < domain->aspects.size();
                 ++index) {
                const auto& aspect =
                    domain->aspects[index];
                std::string expected{
                    qizheng::western::chart_point_name(
                        aspect.first)};
                expected += " ";
                expected += std::string{
                    qizheng::western::aspect_name(
                        aspect.kind)};
                expected += " ";
                expected += std::string{
                    qizheng::western::chart_point_name(
                        aspect.second)};
                expected += " 分离 " +
                    fixed3(aspect.separation_deg) +
                    "°";
                expected += " 容许 " +
                    fixed3(aspect.orb_deg) + "°";
                if (view->aspects[index] != expected) {
                    std::puts(
                        "chart point aspect entry mismatch");
                    ++failures;
                    break;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->aspects_text != expected_text) {
                std::puts(
                    "chart point aspect join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                "十曜、上升与中天 · " +
                std::to_string(domain->aspects.size()) +
                " 条黄经相位";
            if (view->summary != expected_summary) {
                std::puts(
                    "chart point aspect summary mismatch");
                ++failures;
            }
        }
        auto semi_orbs = qizheng::western::AspectOrbs{};
        semi_orbs.semi_sextile_deg = 2.0;
        const auto semi_domain =
            qizheng::western::chart_point_aspects(
                chart, semi_orbs);
        const auto semi_view =
            qizheng::app::
                make_western_chart_point_aspect_view_model(
                    chart, semi_orbs);
        if (!semi_domain || !semi_view ||
            semi_view->aspects.size() !=
                semi_domain->aspects.size()) {
            std::puts(
                "chart point aspect semi-sextile view "
                "mismatch");
            ++failures;
        }
        auto bad_orbs = qizheng::western::AspectOrbs{};
        bad_orbs.opposition_deg = -1.0;
        if (qizheng::app::
                make_western_chart_point_aspect_view_model(
                    chart, bad_orbs)) {
            std::puts(
                "chart point aspect view accepted negative "
                "orb");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto domain =
            qizheng::western::house_cusp_aspects(chart);
        const auto view =
            qizheng::app::
                make_western_house_cusp_aspect_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!domain || !view ||
            view->aspects.size() !=
                domain->aspects.size() ||
            view->aspects.empty()) {
            std::fprintf(
                stderr,
                "house cusp aspect view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!domain ? domain.error().c_str()
                               : "count mismatch"));
            ++failures;
        } else {
            const auto anchor_text =
                [](qizheng::western::
                       AspectPatternHouseMember member)
                -> std::string {
                const std::size_t index =
                    static_cast<std::size_t>(member);
                if (index <
                    qizheng::western::kBodyCount) {
                    return std::string{
                        qizheng::western::chart_point_name(
                            static_cast<
                                qizheng::western::ChartPoint>(
                                index))};
                }
                return "第" +
                       std::to_string(
                           index -
                           qizheng::western::kBodyCount +
                           1) +
                       "宫头";
            };
            std::string expected_text;
            for (std::size_t index = 0;
                 index < domain->aspects.size();
                 ++index) {
                const auto& aspect =
                    domain->aspects[index];
                std::string expected =
                    anchor_text(aspect.first);
                expected += " ";
                expected += std::string{
                    qizheng::western::aspect_name(
                        aspect.kind)};
                expected += " ";
                expected += anchor_text(aspect.second);
                expected += " 分离 " +
                    fixed3(aspect.separation_deg) +
                    "°";
                expected += " 容许 " +
                    fixed3(aspect.orb_deg) + "°";
                if (view->aspects[index] != expected) {
                    std::puts(
                        "house cusp aspect entry mismatch");
                    ++failures;
                    break;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (view->aspects_text != expected_text) {
                std::puts(
                    "house cusp aspect join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                "十曜与十二宫头 · " +
                std::to_string(domain->aspects.size()) +
                " 条黄经相位";
            if (view->summary != expected_summary) {
                std::puts(
                    "house cusp aspect summary mismatch");
                ++failures;
            }
        }
        auto semi_orbs = qizheng::western::AspectOrbs{};
        semi_orbs.semi_sextile_deg = 2.0;
        const auto semi_domain =
            qizheng::western::house_cusp_aspects(
                chart, semi_orbs);
        const auto semi_view =
            qizheng::app::
                make_western_house_cusp_aspect_view_model(
                    chart, semi_orbs);
        if (!semi_domain || !semi_view ||
            semi_view->aspects.size() !=
                semi_domain->aspects.size()) {
            std::puts(
                "house cusp aspect semi-sextile view "
                "mismatch");
            ++failures;
        }
        auto bad_orbs = qizheng::western::AspectOrbs{};
        bad_orbs.square_deg = -1.0;
        if (qizheng::app::
                make_western_house_cusp_aspect_view_model(
                    chart, bad_orbs)) {
            std::puts(
                "house cusp aspect view accepted negative "
                "orb");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const double start = chart.request.jd_tdb;
        const double end = start + 400.0;
        const auto domain =
            qizheng::western::find_transit_angle_aspects(
                provider, chart, qizheng::Body::Sun, start,
                end);
        const auto view =
            qizheng::app::
                make_western_transit_angle_aspect_view_model(
                    provider, chart, qizheng::Body::Sun,
                    start, end);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!domain || !view || view->aspects.empty() ||
            view->aspects.size() != domain->size()) {
            std::fprintf(
                stderr,
                "transit angle aspect view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!domain
                           ? domain.error().c_str()
                           : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            bool bad = false;
            for (std::size_t index = 0;
                 index < domain->size();
                 ++index) {
                const auto& event = (*domain)[index];
                const auto ut1 =
                    qizheng::ut1_jd_from_tdb(event.jd_tdb);
                if (!ut1) {
                    std::puts(
                        "transit angle aspect view time "
                        "mismatch");
                    bad = true;
                    break;
                }
                const auto civil =
                    qizheng::civil_from_ut1_jd(*ut1);
                if (!civil) {
                    std::puts(
                        "transit angle aspect view time "
                        "mismatch");
                    bad = true;
                    break;
                }
                std::string expected =
                    qizheng::app::format_civil_time(*civil);
                expected += " UT1 太阳 ";
                expected += std::string{
                    qizheng::western::aspect_name(
                        event.kind)};
                expected += " ";
                expected +=
                    qizheng::western::chart_point_name(
                        event.angle);
                expected += " 分离 " +
                    fixed3(event.separation_deg) + "°";
                expected += " 容许 " +
                    fixed3(event.orb_deg) + "°";
                if (view->aspects[index] != expected) {
                    std::puts(
                        "transit angle aspect entry "
                        "mismatch");
                    bad = true;
                    break;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (!bad &&
                view->aspects_text != expected_text) {
                std::puts(
                    "transit angle aspect join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                "流年 太阳 · 上升与中天 · " +
                std::to_string(domain->size()) +
                " 条黄经相位";
            if (!bad && view->summary != expected_summary) {
                std::puts(
                    "transit angle aspect summary "
                    "mismatch");
                ++failures;
            }
        }
        qizheng::western::TransitSearchOptions semi_options;
        semi_options.aspect_orbs.semi_sextile_deg = 2.0;
        const auto semi_domain =
            qizheng::western::find_transit_angle_aspects(
                provider, chart, qizheng::Body::Sun, start,
                end, semi_options);
        const auto semi_view =
            qizheng::app::
                make_western_transit_angle_aspect_view_model(
                    provider, chart, qizheng::Body::Sun,
                    start, end, semi_options);
        if (!semi_domain || !semi_view ||
            semi_view->aspects.size() !=
                semi_domain->size()) {
            std::puts(
                "transit angle aspect semi-sextile view "
                "mismatch");
            ++failures;
        } else {
            bool saw_semi = false;
            for (const auto& event : *semi_domain) {
                if (event.kind ==
                    qizheng::western::AspectKind::SemiSextile) {
                    saw_semi = true;
                    break;
                }
            }
            if (!saw_semi) {
                std::puts(
                    "transit angle aspect semi-sextile "
                    "missing");
                ++failures;
            }
        }
        qizheng::western::TransitSearchOptions bad_options;
        bad_options.step_days = 2.0;
        if (qizheng::app::
                make_western_transit_angle_aspect_view_model(
                    provider, chart, qizheng::Body::Sun,
                    start, end, bad_options)) {
            std::puts(
                "transit angle aspect view accepted large "
                "step");
            ++failures;
        }
        qizheng::western::TransitSearchOptions bad_orbs;
        bad_orbs.aspect_orbs.opposition_deg = -1.0;
        if (qizheng::app::
                make_western_transit_angle_aspect_view_model(
                    provider, chart, qizheng::Body::Sun,
                    start, end, bad_orbs)) {
            std::puts(
                "transit angle aspect view accepted negative "
                "orb");
            ++failures;
        }
        if (qizheng::app::
                make_western_transit_angle_aspect_view_model(
                    provider, chart, qizheng::Body::Earth,
                    start, end)) {
            std::puts(
                "transit angle aspect view accepted "
                "unsupported body");
            ++failures;
        }
        if (qizheng::app::
                make_western_transit_angle_aspect_view_model(
                    provider, chart, qizheng::Body::Sun,
                    end, start)) {
            std::puts(
                "transit angle aspect view accepted "
                "reversed range");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const double start = chart.request.jd_tdb;
        const double end = start + 400.0;
        const auto domain =
            qizheng::western::
                find_transit_house_cusp_aspects(
                    provider, chart, qizheng::Body::Sun,
                    start, end);
        const auto view =
            qizheng::app::
                make_western_transit_house_cusp_aspect_view_model(
                    provider, chart, qizheng::Body::Sun,
                    start, end);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!domain || !view || view->aspects.empty() ||
            view->aspects.size() != domain->size()) {
            std::fprintf(
                stderr,
                "transit house cusp aspect view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!domain
                           ? domain.error().c_str()
                           : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            bool bad = false;
            for (std::size_t index = 0;
                 index < domain->size(); ++index) {
                const auto& event = (*domain)[index];
                const auto ut1 =
                    qizheng::ut1_jd_from_tdb(event.jd_tdb);
                if (!ut1) {
                    std::puts(
                        "transit house cusp aspect view time "
                        "mismatch");
                    bad = true;
                    break;
                }
                const auto civil =
                    qizheng::civil_from_ut1_jd(*ut1);
                if (!civil) {
                    std::puts(
                        "transit house cusp aspect view time "
                        "mismatch");
                    bad = true;
                    break;
                }
                std::string expected =
                    qizheng::app::format_civil_time(*civil);
                expected += " UT1 太阳 ";
                expected += std::string{
                    qizheng::western::aspect_name(
                        event.kind)};
                expected += " 第" +
                    std::to_string(
                        static_cast<unsigned>(
                            event.house)) +
                    "宫头";
                expected += " 分离 " +
                    fixed3(event.separation_deg) + "°";
                expected += " 容许 " +
                    fixed3(event.orb_deg) + "°";
                if (view->aspects[index] != expected) {
                    std::puts(
                        "transit house cusp aspect entry "
                        "mismatch");
                    bad = true;
                    break;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (!bad &&
                view->aspects_text != expected_text) {
                std::puts(
                    "transit house cusp aspect join "
                    "mismatch");
                ++failures;
            }
            const std::string expected_summary =
                "流年 太阳 · 十二宫头 · " +
                std::to_string(domain->size()) +
                " 条黄经相位";
            if (!bad && view->summary != expected_summary) {
                std::puts(
                    "transit house cusp aspect summary "
                    "mismatch");
                ++failures;
            }
        }
        qizheng::western::TransitSearchOptions semi_options;
        semi_options.aspect_orbs.semi_sextile_deg = 2.0;
        const auto semi_domain =
            qizheng::western::
                find_transit_house_cusp_aspects(
                    provider, chart, qizheng::Body::Sun,
                    start, end, semi_options);
        const auto semi_view =
            qizheng::app::
                make_western_transit_house_cusp_aspect_view_model(
                    provider, chart, qizheng::Body::Sun,
                    start, end, semi_options);
        if (!semi_domain || !semi_view ||
            semi_view->aspects.size() !=
                semi_domain->size()) {
            std::puts(
                "transit house cusp aspect semi-sextile "
                "view mismatch");
            ++failures;
        } else {
            bool saw_semi = false;
            for (const auto& event : *semi_domain) {
                if (event.kind ==
                    qizheng::western::AspectKind::SemiSextile) {
                    saw_semi = true;
                    break;
                }
            }
            if (!saw_semi) {
                std::puts(
                    "transit house cusp aspect semi-sextile "
                    "missing");
                ++failures;
            }
        }
        qizheng::western::TransitSearchOptions bad_options;
        bad_options.step_days = 2.0;
        if (qizheng::app::
                make_western_transit_house_cusp_aspect_view_model(
                    provider, chart, qizheng::Body::Sun,
                    start, end, bad_options)) {
            std::puts(
                "transit house cusp aspect view accepted "
                "large step");
            ++failures;
        }
        qizheng::western::TransitSearchOptions bad_orbs;
        bad_orbs.aspect_orbs.opposition_deg = -1.0;
        if (qizheng::app::
                make_western_transit_house_cusp_aspect_view_model(
                    provider, chart, qizheng::Body::Sun,
                    start, end, bad_orbs)) {
            std::puts(
                "transit house cusp aspect view accepted "
                "negative orb");
            ++failures;
        }
        if (qizheng::app::
                make_western_transit_house_cusp_aspect_view_model(
                    provider, chart, qizheng::Body::Earth,
                    start, end)) {
            std::puts(
                "transit house cusp aspect view accepted "
                "unsupported body");
            ++failures;
        }
        if (qizheng::app::
                make_western_transit_house_cusp_aspect_view_model(
                    provider, chart, qizheng::Body::Sun,
                    end, start)) {
            std::puts(
                "transit house cusp aspect view accepted "
                "reversed range");
            ++failures;
        }
        auto bad_house_chart = chart;
        bad_house_chart.houses.cusp_longitudes_deg[4] =
            std::nan("");
        if (qizheng::app::
                make_western_transit_house_cusp_aspect_view_model(
                    provider, bad_house_chart,
                    qizheng::Body::Sun, start, end)) {
            std::puts(
                "transit house cusp aspect view accepted "
                "non-finite cusp");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const double start = chart.request.jd_tdb;
        const double end = start + 400.0;
        const auto domain =
            qizheng::western::find_transit_pair_aspects(
                provider, qizheng::Body::Sun,
                qizheng::Body::Moon, start, end);
        const auto view =
            qizheng::app::
                make_western_transit_pair_aspect_view_model(
                    provider, qizheng::Body::Sun,
                    qizheng::Body::Moon, start, end);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!domain || !view || view->aspects.empty() ||
            view->aspects.size() != domain->size()) {
            std::fprintf(
                stderr,
                "transit pair aspect view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!domain
                           ? domain.error().c_str()
                           : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            bool bad = false;
            for (std::size_t index = 0;
                 index < domain->size(); ++index) {
                const auto& event = (*domain)[index];
                const auto ut1 =
                    qizheng::ut1_jd_from_tdb(event.jd_tdb);
                if (!ut1) {
                    std::puts(
                        "transit pair aspect view time "
                        "mismatch");
                    bad = true;
                    break;
                }
                const auto civil =
                    qizheng::civil_from_ut1_jd(*ut1);
                if (!civil) {
                    std::puts(
                        "transit pair aspect view time "
                        "mismatch");
                    bad = true;
                    break;
                }
                std::string expected =
                    qizheng::app::format_civil_time(*civil);
                expected += " UT1 太阳 ";
                expected += std::string{
                    qizheng::western::aspect_name(
                        event.kind)};
                expected += " 月亮";
                expected += " 分离 " +
                    fixed3(event.separation_deg) + "°";
                expected += " 容许 " +
                    fixed3(event.orb_deg) + "°";
                if (view->aspects[index] != expected) {
                    std::puts(
                        "transit pair aspect entry "
                        "mismatch");
                    bad = true;
                    break;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (!bad &&
                view->aspects_text != expected_text) {
                std::puts(
                    "transit pair aspect join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                "流年 太阳—月亮 · " +
                std::to_string(domain->size()) +
                " 条黄经相位";
            if (!bad && view->summary != expected_summary) {
                std::puts(
                    "transit pair aspect summary "
                    "mismatch");
                ++failures;
            }
        }
        qizheng::western::TransitSearchOptions semi_options;
        semi_options.aspect_orbs.semi_sextile_deg = 2.0;
        const auto semi_domain =
            qizheng::western::find_transit_pair_aspects(
                provider, qizheng::Body::Sun,
                qizheng::Body::Moon, start, end,
                semi_options);
        const auto semi_view =
            qizheng::app::
                make_western_transit_pair_aspect_view_model(
                    provider, qizheng::Body::Sun,
                    qizheng::Body::Moon, start, end,
                    semi_options);
        if (!semi_domain || !semi_view ||
            semi_view->aspects.size() != semi_domain->size()) {
            std::puts(
                "transit pair aspect semi-sextile view "
                "mismatch");
            ++failures;
        } else {
            bool saw_semi = false;
            for (const auto& event : *semi_domain) {
                if (event.kind ==
                    qizheng::western::AspectKind::SemiSextile) {
                    saw_semi = true;
                    break;
                }
            }
            if (!saw_semi) {
                std::puts(
                    "transit pair aspect semi-sextile "
                    "missing");
                ++failures;
            }
        }
        qizheng::western::TransitSearchOptions bad_options;
        bad_options.step_days = 2.0;
        if (qizheng::app::
                make_western_transit_pair_aspect_view_model(
                    provider, qizheng::Body::Sun,
                    qizheng::Body::Moon, start, end,
                    bad_options)) {
            std::puts(
                "transit pair aspect view accepted large "
                "step");
            ++failures;
        }
        qizheng::western::TransitSearchOptions bad_orbs;
        bad_orbs.aspect_orbs.opposition_deg = -1.0;
        if (qizheng::app::
                make_western_transit_pair_aspect_view_model(
                    provider, qizheng::Body::Sun,
                    qizheng::Body::Moon, start, end,
                    bad_orbs)) {
            std::puts(
                "transit pair aspect view accepted "
                "negative orb");
            ++failures;
        }
        if (qizheng::app::
                make_western_transit_pair_aspect_view_model(
                    provider, qizheng::Body::Sun,
                    qizheng::Body::Sun, start, end)) {
            std::puts(
                "transit pair aspect view accepted same "
                "body");
            ++failures;
        }
        if (qizheng::app::
                make_western_transit_pair_aspect_view_model(
                    provider, qizheng::Body::Sun,
                    qizheng::Body::Earth, start, end)) {
            std::puts(
                "transit pair aspect view accepted "
                "unsupported body");
            ++failures;
        }
        if (qizheng::app::
                make_western_transit_pair_aspect_view_model(
                    provider, qizheng::Body::Sun,
                    qizheng::Body::Moon, end, start)) {
            std::puts(
                "transit pair aspect view accepted reversed "
                "range");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto domain =
            qizheng::western::lunar_point_aspects(
                provider, chart,
                qizheng::western::NodeModel::TrueNode);
        const auto view =
            qizheng::app::
                make_western_lunar_point_aspect_view_model(
                    provider, chart,
                    qizheng::western::NodeModel::TrueNode);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto member_text =
            [](qizheng::western::AspectPatternMember member)
            -> std::string {
            const std::size_t index =
                static_cast<std::size_t>(member);
            if (index < qizheng::western::kBodyCount) {
                return std::string{
                    qizheng::western::chart_point_name(
                        static_cast<qizheng::western::
                                       ChartPoint>(index))};
            }
            return std::string{
                qizheng::western::lunar_point_name(
                    static_cast<qizheng::western::
                                   LunarPointKind>(
                        index -
                        qizheng::western::kBodyCount))};
        };
        if (!domain || !view || view->aspects.empty() ||
            view->aspects.size() != domain->aspects.size()) {
            std::fprintf(
                stderr,
                "lunar point aspect view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!domain
                           ? domain.error().c_str()
                           : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            bool bad = false;
            for (std::size_t index = 0;
                 index < domain->aspects.size(); ++index) {
                const auto& aspect = domain->aspects[index];
                std::string expected =
                    member_text(aspect.first);
                expected += " ";
                expected += std::string{
                    qizheng::western::aspect_name(
                        aspect.kind)};
                expected += " ";
                expected += member_text(aspect.second);
                expected += " 分离 " +
                    fixed3(aspect.separation_deg) + "°";
                expected += " 容许 " +
                    fixed3(aspect.orb_deg) + "°";
                if (view->aspects[index] != expected) {
                    std::puts(
                        "lunar point aspect entry mismatch");
                    bad = true;
                    break;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (!bad &&
                view->aspects_text != expected_text) {
                std::puts(
                    "lunar point aspect join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                "十曜与六月球虚点 · 真交点 · " +
                std::to_string(domain->aspects.size()) +
                " 条黄经相位";
            if (!bad && view->summary != expected_summary) {
                std::puts(
                    "lunar point aspect summary mismatch");
                ++failures;
            }
        }
        qizheng::western::AspectOrbs semi_orbs;
        semi_orbs.semi_sextile_deg = 8.0;
        const auto semi_domain =
            qizheng::western::lunar_point_aspects(
                provider, chart,
                qizheng::western::NodeModel::TrueNode,
                semi_orbs);
        const auto semi_view =
            qizheng::app::
                make_western_lunar_point_aspect_view_model(
                    provider, chart,
                    qizheng::western::NodeModel::TrueNode,
                    semi_orbs);
        if (!semi_domain || !semi_view ||
            semi_view->aspects.size() !=
                semi_domain->aspects.size()) {
            std::puts(
                "lunar point aspect semi-sextile view "
                "mismatch");
            ++failures;
        } else {
            bool saw_semi = false;
            for (const auto& aspect : semi_domain->aspects) {
                if (aspect.kind ==
                    qizheng::western::AspectKind::SemiSextile) {
                    saw_semi = true;
                    break;
                }
            }
            if (!saw_semi) {
                std::puts(
                    "lunar point aspect semi-sextile missing");
                ++failures;
            }
        }
        qizheng::western::AspectOrbs bad_orbs;
        bad_orbs.square_deg = -1.0;
        if (qizheng::app::
                make_western_lunar_point_aspect_view_model(
                    provider, chart,
                    qizheng::western::NodeModel::TrueNode,
                    bad_orbs)) {
            std::puts(
                "lunar point aspect view accepted negative "
                "orb");
            ++failures;
        }
        if (qizheng::app::
                make_western_lunar_point_aspect_view_model(
                    provider, chart,
                    static_cast<qizheng::western::NodeModel>(99))) {
            std::puts(
                "lunar point aspect view accepted invalid "
                "node model");
            ++failures;
        }
        auto bad_lunar_chart = chart;
        bad_lunar_chart.bodies[0]
            .ecliptic.longitude_deg = std::nan("");
        if (qizheng::app::
                make_western_lunar_point_aspect_view_model(
                    provider, bad_lunar_chart,
                    qizheng::western::NodeModel::TrueNode)) {
            std::puts(
                "lunar point aspect view accepted non-finite "
                "body");
            ++failures;
        }
        auto bad_lunar_cusp_chart = chart;
        bad_lunar_cusp_chart.houses.cusp_longitudes_deg[0] =
            std::nan("");
        if (qizheng::app::
                make_western_lunar_point_aspect_view_model(
                    provider, bad_lunar_cusp_chart,
                    qizheng::western::NodeModel::TrueNode)) {
            std::puts(
                "lunar point aspect view accepted non-finite "
                "cusp");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto domain =
            qizheng::western::hermetic_lot_aspects(chart);
        const auto view =
            qizheng::app::
                make_western_hermetic_lot_aspect_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto member_text =
            [](qizheng::western::AspectPatternLotMember member)
            -> std::string {
            const std::size_t index =
                static_cast<std::size_t>(member);
            if (index < qizheng::western::kBodyCount) {
                return std::string{
                    qizheng::western::chart_point_name(
                        static_cast<qizheng::western::
                                       ChartPoint>(index))};
            }
            return std::string{
                qizheng::western::lot_name(
                    static_cast<qizheng::western::LotKind>(
                        index -
                        qizheng::western::kBodyCount))};
        };
        if (!domain || !view || view->aspects.empty() ||
            view->aspects.size() != domain->aspects.size()) {
            std::fprintf(
                stderr,
                "hermetic lot aspect view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!domain
                           ? domain.error().c_str()
                           : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            bool bad = false;
            for (std::size_t index = 0;
                 index < domain->aspects.size(); ++index) {
                const auto& aspect = domain->aspects[index];
                std::string expected =
                    member_text(aspect.first);
                expected += " ";
                expected += std::string{
                    qizheng::western::aspect_name(
                        aspect.kind)};
                expected += " ";
                expected += member_text(aspect.second);
                expected += " 分离 " +
                    fixed3(aspect.separation_deg) + "°";
                expected += " 容许 " +
                    fixed3(aspect.orb_deg) + "°";
                if (view->aspects[index] != expected) {
                    std::puts(
                        "hermetic lot aspect entry mismatch");
                    bad = true;
                    break;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (!bad &&
                view->aspects_text != expected_text) {
                std::puts(
                    "hermetic lot aspect join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                "十曜与七赫尔墨斯点 · " +
                std::string{domain->day_chart ? "昼盘"
                                              : "夜盘"} +
                " · " +
                std::to_string(domain->aspects.size()) +
                " 条黄经相位";
            if (!bad && view->summary != expected_summary) {
                std::puts(
                    "hermetic lot aspect summary mismatch");
                ++failures;
            }
        }
        qizheng::western::AspectOrbs semi_orbs;
        semi_orbs.semi_sextile_deg = 8.0;
        const auto semi_domain =
            qizheng::western::hermetic_lot_aspects(
                chart, semi_orbs);
        const auto semi_view =
            qizheng::app::
                make_western_hermetic_lot_aspect_view_model(
                    chart, semi_orbs);
        if (!semi_domain || !semi_view ||
            semi_view->aspects.size() !=
                semi_domain->aspects.size()) {
            std::puts(
                "hermetic lot aspect semi-sextile view "
                "mismatch");
            ++failures;
        } else {
            bool saw_semi = false;
            for (const auto& aspect : semi_domain->aspects) {
                if (aspect.kind ==
                    qizheng::western::AspectKind::SemiSextile) {
                    saw_semi = true;
                    break;
                }
            }
            if (!saw_semi) {
                std::puts(
                    "hermetic lot aspect semi-sextile missing");
                ++failures;
            }
        }
        qizheng::western::AspectOrbs bad_orbs;
        bad_orbs.square_deg = -1.0;
        if (qizheng::app::
                make_western_hermetic_lot_aspect_view_model(
                    chart, bad_orbs)) {
            std::puts(
                "hermetic lot aspect view accepted negative "
                "orb");
            ++failures;
        }
        auto bad_lot_chart = chart;
        bad_lot_chart.angles.ascendant_deg = std::nan("");
        if (qizheng::app::
                make_western_hermetic_lot_aspect_view_model(
                    bad_lot_chart)) {
            std::puts(
                "hermetic lot aspect view accepted non-finite "
                "ascendant");
            ++failures;
        }
        auto bad_lot_cusp_chart = chart;
        bad_lot_cusp_chart.houses.cusp_longitudes_deg[0] =
            std::nan("");
        if (qizheng::app::
                make_western_hermetic_lot_aspect_view_model(
                    bad_lot_cusp_chart)) {
            std::puts(
                "hermetic lot aspect view accepted non-finite "
                "cusp");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto domain =
            qizheng::western::auxiliary_point_aspects(chart);
        const auto view =
            qizheng::app::
                make_western_auxiliary_point_aspect_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto member_text =
            [](qizheng::western::
                   AspectPatternAuxiliaryPointMember member)
            -> std::string {
            const std::size_t index =
                static_cast<std::size_t>(member);
            if (index < qizheng::western::kBodyCount) {
                return std::string{
                    qizheng::western::chart_point_name(
                        static_cast<qizheng::western::
                                       ChartPoint>(index))};
            }
            return std::string{
                qizheng::western::auxiliary_point_name(
                    static_cast<qizheng::western::
                                   AuxiliaryPointKind>(
                        index -
                        qizheng::western::kBodyCount))};
        };
        if (!domain || !view || view->aspects.empty() ||
            view->aspects.size() != domain->aspects.size()) {
            std::fprintf(
                stderr,
                "auxiliary point aspect view: %s\n",
                !view
                    ? view.error().c_str()
                    : (!domain
                           ? domain.error().c_str()
                           : "count mismatch"));
            ++failures;
        } else {
            std::string expected_text;
            bool bad = false;
            for (std::size_t index = 0;
                 index < domain->aspects.size(); ++index) {
                const auto& aspect = domain->aspects[index];
                std::string expected =
                    member_text(aspect.first);
                expected += " ";
                expected += std::string{
                    qizheng::western::aspect_name(
                        aspect.kind)};
                expected += " ";
                expected += member_text(aspect.second);
                expected += " 分离 " +
                    fixed3(aspect.separation_deg) + "°";
                expected += " 容许 " +
                    fixed3(aspect.orb_deg) + "°";
                if (view->aspects[index] != expected) {
                    std::puts(
                        "auxiliary point aspect entry "
                        "mismatch");
                    bad = true;
                    break;
                }
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected;
            }
            if (!bad &&
                view->aspects_text != expected_text) {
                std::puts(
                    "auxiliary point aspect join mismatch");
                ++failures;
            }
            const std::string expected_summary =
                "十曜与四辅助点 · " +
                std::to_string(domain->aspects.size()) +
                " 条黄经相位";
            if (!bad && view->summary != expected_summary) {
                std::puts(
                    "auxiliary point aspect summary "
                    "mismatch");
                ++failures;
            }
        }
        qizheng::western::AspectOrbs semi_orbs;
        semi_orbs.semi_sextile_deg = 8.0;
        const auto semi_domain =
            qizheng::western::auxiliary_point_aspects(
                chart, semi_orbs);
        const auto semi_view =
            qizheng::app::
                make_western_auxiliary_point_aspect_view_model(
                    chart, semi_orbs);
        if (!semi_domain || !semi_view ||
            semi_view->aspects.size() !=
                semi_domain->aspects.size()) {
            std::puts(
                "auxiliary point aspect semi-sextile view "
                "mismatch");
            ++failures;
        } else {
            bool saw_semi = false;
            for (const auto& aspect : semi_domain->aspects) {
                if (aspect.kind ==
                    qizheng::western::AspectKind::SemiSextile) {
                    saw_semi = true;
                    break;
                }
            }
            if (!saw_semi) {
                std::puts(
                    "auxiliary point aspect semi-sextile "
                    "missing");
                ++failures;
            }
        }
        qizheng::western::AspectOrbs bad_orbs;
        bad_orbs.square_deg = -1.0;
        if (qizheng::app::
                make_western_auxiliary_point_aspect_view_model(
                    chart, bad_orbs)) {
            std::puts(
                "auxiliary point aspect view accepted "
                "negative orb");
            ++failures;
        }
        auto bad_aux_gast = chart;
        bad_aux_gast.orientation.gast_deg = std::nan("");
        if (qizheng::app::
                make_western_auxiliary_point_aspect_view_model(
                    bad_aux_gast)) {
            std::puts(
                "auxiliary point aspect view accepted "
                "non-finite gast");
            ++failures;
        }
        auto bad_aux_obliquity = chart;
        bad_aux_obliquity.orientation.true_obliquity_deg =
            0.0;
        if (qizheng::app::
                make_western_auxiliary_point_aspect_view_model(
                    bad_aux_obliquity)) {
            std::puts(
                "auxiliary point aspect view accepted "
                "invalid obliquity");
            ++failures;
        }
        auto bad_aux_latitude = chart;
        bad_aux_latitude.request.location.latitude_deg =
            91.0;
        if (qizheng::app::
                make_western_auxiliary_point_aspect_view_model(
                    bad_aux_latitude)) {
            std::puts(
                "auxiliary point aspect view accepted "
                "invalid latitude");
            ++failures;
        }
        auto bad_aux_cusp = chart;
        bad_aux_cusp.houses.cusp_longitudes_deg[0] =
            std::nan("");
        if (qizheng::app::
                make_western_auxiliary_point_aspect_view_model(
                    bad_aux_cusp)) {
            std::puts(
                "auxiliary point aspect view accepted "
                "non-finite cusp");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto domain =
            qizheng::western::
                house_cusp_phased_aspects(chart);
        const auto view =
            qizheng::app::
                make_western_house_cusp_phased_aspect_view_model(
                    chart);
        if (!domain || !view) {
            std::fprintf(
                stderr,
                "house cusp phased aspect view: %s\n",
                view ? "domain mismatch"
                     : view.error().c_str());
            ++failures;
        } else {
            bool ok =
                view->aspects.size() ==
                    domain->aspects.size() &&
                view->summary ==
                    "12 宫头 · 相位容许度 · " +
                        std::to_string(
                            domain->aspects.size()) +
                        " 条入相出相相位";
            std::string expected;
            for (std::size_t index = 0;
                 index < domain->aspects.size();
                 ++index) {
                const auto& row =
                    domain->aspects[index];
                std::string text{"第"};
                text += std::to_string(
                    static_cast<unsigned>(row.first));
                text += "宫头 ";
                text += qizheng::western::aspect_name(
                    row.kind);
                text += " 第";
                text += std::to_string(
                    static_cast<unsigned>(row.second));
                text += "宫头 ";
                text += qizheng::western::
                    aspect_application_name(
                        row.application);
                text += " 分离 " +
                        fixed3(row.separation_deg) +
                        "°";
                text += " 偏差 " +
                        fixed3(row.orb_deg) + "°";
                if (index >= view->aspects.size() ||
                    view->aspects[index] != text) {
                    ok = false;
                }
                if (index != 0) {
                    expected += " · ";
                }
                expected += text;
            }
            if (view->aspects_text != expected) {
                ok = false;
            }
            if (!ok) {
                std::puts(
                    "house cusp phased aspect view mismatch");
                ++failures;
            }
        }
        auto bad = chart;
        bad.houses.cusp_longitudes_deg[2] =
            std::nan("");
        if (qizheng::app::
                make_western_house_cusp_phased_aspect_view_model(
                    bad)) {
            std::puts(
                "house cusp phased aspect view accepted "
                "NaN cusp");
            ++failures;
        }
        qizheng::western::AspectOrbs orbs;
        orbs.conjunction_deg = 30.0;
        if (!qizheng::app::
                make_western_house_cusp_phased_aspect_view_model(
                    chart, orbs)) {
            std::puts(
                "house cusp phased aspect view rejected "
                "custom orbs");
            ++failures;
        }
        const auto provider_view =
            qizheng::app::
                make_western_house_cusp_phased_aspect_view_model(
                    provider, chart);
        if (!provider_view) {
            std::fprintf(
                stderr,
                "house cusp phased aspect provider view: %s\n",
                provider_view.error().c_str());
            ++failures;
        }
    }
    {
        auto sunshine_options = western_request.options;
        sunshine_options.house_system =
            qizheng::western::HouseSystem::SunshineTreindl;
        const qizheng::western::ChartRequest sunshine_request{
            western_request.jd_tdb, western_request.jd_ut1,
            western_request.jd_tt, western_request.location,
            sunshine_options};
        const auto sunshine_chart =
            qizheng::western::build_chart(
                provider, sunshine_request);
        if (!sunshine_chart) {
            std::fprintf(
                stderr, "sunshine app chart: %s\n",
                sunshine_chart.error().c_str());
            ++failures;
        } else {
            if (qizheng::app::
                    make_western_house_cusp_phased_aspect_view_model(
                        *sunshine_chart)) {
                std::puts(
                    "house cusp phased aspect view accepted "
                    "Sunshine without provider");
                ++failures;
            }
            const auto domain =
                qizheng::western::house_cusp_phased_aspects(
                    provider, *sunshine_chart);
            const auto view =
                qizheng::app::
                    make_western_house_cusp_phased_aspect_view_model(
                        provider, *sunshine_chart);
            if (!domain || !view) {
                std::fprintf(
                    stderr,
                    "sunshine house cusp phased view: %s\n",
                    view ? "domain failed"
                         : view.error().c_str());
                ++failures;
            } else if (
                view->aspects.size() != domain->aspects.size() ||
                view->summary !=
                    "12 宫头 · 相位容许度 · " +
                        std::to_string(view->aspects.size()) +
                        " 条入相出相相位") {
                std::puts(
                    "sunshine house cusp phased view mismatch");
                ++failures;
            }
        }
    }
    {
        const auto& chart = western_view->chart;
        const double jd_tdb = chart.request.jd_tdb;
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        qizheng::western::FixedStarDeclinationAspectOptions dec_options;
        dec_options.orb_deg = 30.0;
        const auto dec =
            qizheng::western::fixed_star_declination_aspects(
                provider, chart, dec_options);
        const auto dec_view =
            qizheng::app::
                make_western_fixed_star_declination_aspect_view_model(
                    provider, chart, dec_options);
        if (!dec || !dec_view ||
            dec_view->aspects.size() !=
                dec->aspects.size()) {
            std::puts(
                "fixed star declination view failed");
            ++failures;
        } else {
            std::string expected;
            for (std::size_t index = 0;
                 index < dec->aspects.size(); ++index) {
                const auto& aspect =
                    dec->aspects[index];
                std::string text{
                    qizheng::western::fixed_star_name(
                        aspect.star)};
                text += ' ';
                text +=
                    qizheng::western::
                        declination_aspect_kind_name(
                            aspect.kind);
                text += ' ';
                text += qizheng::western::chart_point_name(
                    aspect.point);
                text += " 恒星赤纬 " +
                        fixed3(
                            aspect.star_declination_deg) +
                        "°";
                text += " 锚点赤纬 " +
                        fixed3(
                            aspect.point_declination_deg) +
                        "°";
                text += " 偏差 " +
                        fixed3(aspect.orb_deg) + "°";
                if (index != 0) {
                    expected += " · ";
                }
                expected += text;
                if (index < dec_view->aspects.size() &&
                    dec_view->aspects[index] != text) {
                    std::puts(
                        "fixed star declination row mismatch");
                    ++failures;
                }
            }
            if (dec_view->aspects_text != expected ||
                dec_view->summary !=
                    "60 颗固定恒星 · 12 锚点 · 容许 " +
                        fixed3(dec->allowed_orb_deg) +
                        "° · " +
                        std::to_string(
                            dec->aspects.size()) +
                        " 条赤纬平行反平行") {
                std::puts(
                    "fixed star declination text/summary mismatch");
                ++failures;
            }
        }
        qizheng::western::FixedStarLatitudeAspectOptions lat_options;
        lat_options.orb_deg = 30.0;
        const auto lat =
            qizheng::western::fixed_star_latitude_aspects(
                provider, chart, lat_options);
        const auto lat_view =
            qizheng::app::
                make_western_fixed_star_latitude_aspect_view_model(
                    provider, chart, lat_options);
        if (!lat || !lat_view ||
            lat_view->aspects.size() !=
                lat->aspects.size()) {
            std::puts(
                "fixed star latitude view failed");
            ++failures;
        } else {
            std::string expected;
            for (std::size_t index = 0;
                 index < lat->aspects.size(); ++index) {
                const auto& aspect =
                    lat->aspects[index];
                std::string text{
                    qizheng::western::fixed_star_name(
                        aspect.star)};
                text += ' ';
                text +=
                    qizheng::western::
                        latitude_aspect_kind_name(
                            aspect.kind);
                text += ' ';
                text += qizheng::western::chart_point_name(
                    aspect.point);
                text += " 恒星黄纬 " +
                        fixed3(
                            aspect.star_latitude_deg) +
                        "°";
                text += " 锚点黄纬 " +
                        fixed3(
                            aspect.point_latitude_deg) +
                        "°";
                text += " 偏差 " +
                        fixed3(aspect.orb_deg) + "°";
                if (index != 0) {
                    expected += " · ";
                }
                expected += text;
                if (index < lat_view->aspects.size() &&
                    lat_view->aspects[index] != text) {
                    std::puts(
                        "fixed star latitude row mismatch");
                    ++failures;
                }
            }
            if (lat_view->aspects_text != expected ||
                lat_view->summary !=
                    "60 颗固定恒星 · 12 锚点 · 容许 " +
                        fixed3(lat->allowed_orb_deg) +
                        "° · " +
                        std::to_string(
                            lat->aspects.size()) +
                        " 条黄纬平行反平行") {
                std::puts(
                    "fixed star latitude text/summary mismatch");
                ++failures;
            }
        }
        qizheng::western::FixedStarPairDeclinationAspectOptions
            pair_dec_options;
        pair_dec_options.orb_deg = 30.0;
        const auto pair_dec =
            qizheng::western::
                fixed_star_pair_declination_aspects(
                    provider, jd_tdb, pair_dec_options);
        const auto pair_dec_view =
            qizheng::app::
                make_western_fixed_star_pair_declination_aspect_view_model(
                    provider, jd_tdb, pair_dec_options);
        if (!pair_dec || !pair_dec_view ||
            pair_dec_view->aspects.size() !=
                pair_dec->aspects.size()) {
            std::puts(
                "fixed star pair declination view failed");
            ++failures;
        } else {
            std::string expected;
            for (std::size_t index = 0;
                 index < pair_dec->aspects.size();
                 ++index) {
                const auto& aspect =
                    pair_dec->aspects[index];
                std::string text{
                    qizheng::western::fixed_star_name(
                        aspect.first)};
                text += ' ';
                text +=
                    qizheng::western::
                        declination_aspect_kind_name(
                            aspect.kind);
                text += ' ';
                text +=
                    qizheng::western::fixed_star_name(
                        aspect.second);
                text += " 赤纬 " +
                        fixed3(
                            aspect
                                .first_declination_deg) +
                        "°/" +
                        fixed3(
                            aspect
                                .second_declination_deg) +
                        "°";
                text += " 偏差 " +
                        fixed3(aspect.orb_deg) + "°";
                if (index != 0) {
                    expected += " · ";
                }
                expected += text;
                if (index <
                        pair_dec_view->aspects.size() &&
                    pair_dec_view->aspects[index] !=
                        text) {
                    std::puts(
                        "fixed star pair declination row mismatch");
                    ++failures;
                }
            }
            if (pair_dec_view->aspects_text !=
                    expected ||
                pair_dec_view->summary !=
                    "60 颗固定恒星 · 容许 " +
                        fixed3(
                            pair_dec->allowed_orb_deg) +
                        "° · " +
                        std::to_string(
                            pair_dec->aspects.size()) +
                        " 对赤纬平行反平行") {
                std::puts(
                    "fixed star pair declination text/summary mismatch");
                ++failures;
            }
        }
        qizheng::western::FixedStarPairLatitudeAspectOptions
            pair_lat_options;
        pair_lat_options.orb_deg = 30.0;
        const auto pair_lat =
            qizheng::western::
                fixed_star_pair_latitude_aspects(
                    provider, jd_tdb, pair_lat_options);
        const auto pair_lat_view =
            qizheng::app::
                make_western_fixed_star_pair_latitude_aspect_view_model(
                    provider, jd_tdb, pair_lat_options);
        if (!pair_lat || !pair_lat_view ||
            pair_lat_view->aspects.size() !=
                pair_lat->aspects.size()) {
            std::puts(
                "fixed star pair latitude view failed");
            ++failures;
        } else {
            std::string expected;
            for (std::size_t index = 0;
                 index < pair_lat->aspects.size();
                 ++index) {
                const auto& aspect =
                    pair_lat->aspects[index];
                std::string text{
                    qizheng::western::fixed_star_name(
                        aspect.first)};
                text += ' ';
                text +=
                    qizheng::western::
                        latitude_aspect_kind_name(
                            aspect.kind);
                text += ' ';
                text +=
                    qizheng::western::fixed_star_name(
                        aspect.second);
                text += " 黄纬 " +
                        fixed3(
                            aspect.first_latitude_deg) +
                        "°/" +
                        fixed3(
                            aspect.second_latitude_deg) +
                        "°";
                text += " 偏差 " +
                        fixed3(aspect.orb_deg) + "°";
                if (index != 0) {
                    expected += " · ";
                }
                expected += text;
                if (index <
                        pair_lat_view->aspects.size() &&
                    pair_lat_view->aspects[index] !=
                        text) {
                    std::puts(
                        "fixed star pair latitude row mismatch");
                    ++failures;
                }
            }
            if (pair_lat_view->aspects_text !=
                    expected ||
                pair_lat_view->summary !=
                    "60 颗固定恒星 · 容许 " +
                        fixed3(
                            pair_lat->allowed_orb_deg) +
                        "° · " +
                        std::to_string(
                            pair_lat->aspects.size()) +
                        " 对黄纬平行反平行") {
                std::puts(
                    "fixed star pair latitude text/summary mismatch");
                ++failures;
            }
        }
        qizheng::western::FixedStarPairLatitudeAspectOptions
            bad_orb;
        bad_orb.orb_deg = -1.0;
        if (qizheng::app::
                make_western_fixed_star_pair_latitude_aspect_view_model(
                    provider, jd_tdb, bad_orb)) {
            std::puts(
                "fixed star pair latitude view accepted negative orb");
            ++failures;
        }
        qizheng::western::FixedStarDeclinationAspectOptions
            bad_dec_orb;
        bad_dec_orb.orb_deg = -1.0;
        if (qizheng::app::
                make_western_fixed_star_declination_aspect_view_model(
                    provider, chart, bad_dec_orb)) {
            std::puts(
                "fixed star declination view accepted negative orb");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto apparent =
            qizheng::western::apparent_solar_time(chart);
        const auto mean =
            qizheng::western::mean_solar_time(chart);
        const auto equation =
            qizheng::western::equation_of_time(chart);
        const auto view =
            qizheng::app::
                make_western_solar_time_view_model(
                    chart);
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        if (!apparent || !mean || !equation || !view) {
            std::puts("solar time view failed");
            ++failures;
        } else {
            if (view->apparent_hour_angle_deg !=
                    apparent->hour_angle_deg ||
                view->apparent_hours !=
                    apparent->hours ||
                view->mean_hours != mean->hours ||
                view->equation_hours !=
                    equation->hours ||
                view->equation_degrees !=
                    equation->degrees ||
                view->equation_minutes !=
                    equation->minutes) {
                std::puts(
                    "solar time values mismatch");
                ++failures;
            }
            const auto expected_summary =
                "真太阳时 " +
                fixed3(apparent->hours) +
                " 时 · 平太阳时 " +
                fixed3(mean->hours) +
                " 时 · 均时差 " +
                fixed3(equation->hours) + " 时";
            if (view->summary != expected_summary) {
                std::puts(
                    "solar time summary mismatch");
                ++failures;
            }
            if (view->rows.size() != 3) {
                std::puts(
                    "solar time rows count mismatch");
                ++failures;
            } else {
                if (view->rows[0].label != "真太阳时" ||
                    view->rows[1].label != "平太阳时" ||
                    view->rows[2].label != "均时差" ||
                    view->rows[0].value !=
                        "时角 " +
                            fixed3(
                                apparent->hour_angle_deg) +
                            "° · " +
                            fixed3(apparent->hours) +
                            " 时" ||
                    view->rows[1].value !=
                        fixed3(mean->hours) + " 时" ||
                    view->rows[2].value !=
                        fixed3(equation->hours) +
                            " 时 · " +
                            fixed3(equation->degrees) +
                            "° · " +
                            fixed3(equation->minutes) +
                            " 分") {
                    std::puts(
                        "solar time row mismatch");
                    ++failures;
                }
                const auto expected_rows =
                    "真太阳时 " + view->rows[0].value +
                    " · 平太阳时 " +
                    view->rows[1].value +
                    " · 均时差 " +
                    view->rows[2].value;
                if (view->rows_text != expected_rows) {
                    std::puts(
                        "solar time rows text mismatch");
                    ++failures;
                }
            }
        }
        auto bad_chart = chart;
        bad_chart.orientation.gast_deg = std::nan("");
        if (qizheng::app::
                make_western_solar_time_view_model(
                    bad_chart)) {
            std::puts(
                "solar time view accepted non-finite GAST");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto point_longitude =
            [](const qizheng::western::Chart& c,
               std::size_t index) -> double {
                if (index < qizheng::western::kBodyCount) {
                    return c.bodies[index]
                        .ecliptic.longitude_deg;
                }
                if (index ==
                    qizheng::western::kBodyCount) {
                    return c.angles.ascendant_deg;
                }
                return c.angles.midheaven_deg;
            };
        const auto set = qizheng::western::sidereal_chart(
            chart,
            qizheng::AyanamsaSystem::FaganBradley,
            qizheng::AyanamsaKind::True);
        const auto view =
            qizheng::app::
                make_western_sidereal_chart_view_model(
                    chart);
        if (!set || !view) {
            std::puts("sidereal chart view failed");
            ++failures;
        } else {
            if (view->system !=
                    qizheng::AyanamsaSystem::FaganBradley ||
                view->kind != qizheng::AyanamsaKind::True ||
                view->ayanamsa_deg != set->ayanamsa_deg ||
                view->ayanamsa_speed_deg_per_day !=
                    set->ayanamsa_speed_deg_per_day) {
                std::puts(
                    "sidereal chart values mismatch");
                ++failures;
            }
            const auto expected_summary =
                "恒星黄道 · Fagan/Bradley · 真 · 黄经偏移 " +
                fixed3(set->ayanamsa_deg) +
                "° · 12 锚点";
            if (view->summary != expected_summary) {
                std::puts(
                    "sidereal chart summary mismatch");
                ++failures;
            }
            if (view->entries.size() !=
                qizheng::western::kChartPointCount) {
                std::puts(
                    "sidereal chart entries count mismatch");
                ++failures;
            } else {
                std::string expected;
                for (std::size_t index = 0;
                     index <
                     qizheng::western::kChartPointCount;
                     ++index) {
                    std::string text{
                        qizheng::western::chart_point_name(
                            static_cast<
                                qizheng::western::ChartPoint>(
                                index))};
                    text += " 本命 " +
                            fixed3(
                                point_longitude(
                                    chart, index)) +
                            "° 恒星 " +
                            fixed3(
                                point_longitude(
                                    set->chart, index)) +
                            "°";
                    if (index != 0) {
                        expected += " · ";
                    }
                    expected += text;
                    if (view->entries[index] != text) {
                        std::puts(
                            "sidereal chart entry mismatch");
                        ++failures;
                    }
                }
                if (view->entries_text != expected) {
                    std::puts(
                        "sidereal chart entries text mismatch");
                    ++failures;
                }
            }
        }
        const auto lahiri = qizheng::western::sidereal_chart(
            chart, qizheng::AyanamsaSystem::Lahiri,
            qizheng::AyanamsaKind::Mean);
        const auto lahiri_view =
            qizheng::app::
                make_western_sidereal_chart_view_model(
                    chart,
                    qizheng::AyanamsaSystem::Lahiri,
                    qizheng::AyanamsaKind::Mean);
        if (!lahiri || !lahiri_view ||
            lahiri_view->system !=
                qizheng::AyanamsaSystem::Lahiri ||
            lahiri_view->kind !=
                qizheng::AyanamsaKind::Mean ||
            lahiri_view->summary.find(
                "恒星黄道 · Lahiri · 平 · 黄经偏移 ") != 0 ||
            lahiri_view->entries_text.find(
                "太阳 本命 ") == std::string::npos) {
            std::puts(
                "sidereal chart Lahiri/Mean mismatch");
            ++failures;
        }
        const auto krishnamurti =
            qizheng::western::sidereal_chart(
                chart, qizheng::AyanamsaSystem::Krishnamurti,
                qizheng::AyanamsaKind::Mean);
        const auto krishnamurti_view =
            qizheng::app::
                make_western_sidereal_chart_view_model(
                    chart,
                    qizheng::AyanamsaSystem::Krishnamurti,
                    qizheng::AyanamsaKind::Mean);
        if (!krishnamurti || !krishnamurti_view ||
            krishnamurti_view->system !=
                qizheng::AyanamsaSystem::Krishnamurti ||
            krishnamurti_view->kind !=
                qizheng::AyanamsaKind::Mean ||
            krishnamurti_view->summary.find(
                "恒星黄道 · Krishnamurti · 平 · 黄经偏移 ") != 0 ||
            krishnamurti_view->entries_text.find(
                "太阳 本命 ") == std::string::npos) {
            std::puts(
                "sidereal chart Krishnamurti/Mean mismatch");
            ++failures;
        }
        const auto raman =
            qizheng::western::sidereal_chart(
                chart, qizheng::AyanamsaSystem::Raman,
                qizheng::AyanamsaKind::Mean);
        const auto raman_view =
            qizheng::app::
                make_western_sidereal_chart_view_model(
                    chart, qizheng::AyanamsaSystem::Raman,
                    qizheng::AyanamsaKind::Mean);
        if (!raman || !raman_view ||
            raman_view->system !=
                qizheng::AyanamsaSystem::Raman ||
            raman_view->kind != qizheng::AyanamsaKind::Mean ||
            raman_view->summary.find(
                "恒星黄道 · Raman · 平 · 黄经偏移 ") != 0 ||
            raman_view->entries_text.find("太阳 本命 ") ==
                std::string::npos) {
            std::puts("sidereal chart Raman/Mean mismatch");
            ++failures;
        }
        const auto yukteshwar =
            qizheng::western::sidereal_chart(
                chart, qizheng::AyanamsaSystem::Yukteshwar,
                qizheng::AyanamsaKind::Mean);
        const auto yukteshwar_view =
            qizheng::app::
                make_western_sidereal_chart_view_model(
                    chart,
                    qizheng::AyanamsaSystem::Yukteshwar,
                    qizheng::AyanamsaKind::Mean);
        if (!yukteshwar || !yukteshwar_view ||
            yukteshwar_view->system !=
                qizheng::AyanamsaSystem::Yukteshwar ||
            yukteshwar_view->kind !=
                qizheng::AyanamsaKind::Mean ||
            yukteshwar_view->summary.find(
                "恒星黄道 · Yukteshwar · 平 · 黄经偏移 ") !=
                0 ||
            yukteshwar_view->entries_text.find("太阳 本命 ") ==
                std::string::npos) {
            std::puts(
                "sidereal chart Yukteshwar/Mean mismatch");
            ++failures;
        }
        const auto ushashashi =
            qizheng::western::sidereal_chart(
                chart, qizheng::AyanamsaSystem::UshaShashi,
                qizheng::AyanamsaKind::Mean);
        const auto ushashashi_view =
            qizheng::app::
                make_western_sidereal_chart_view_model(
                    chart,
                    qizheng::AyanamsaSystem::UshaShashi,
                    qizheng::AyanamsaKind::Mean);
        if (!ushashashi || !ushashashi_view ||
            ushashashi_view->system !=
                qizheng::AyanamsaSystem::UshaShashi ||
            ushashashi_view->kind !=
                qizheng::AyanamsaKind::Mean ||
            ushashashi_view->summary.find(
                "恒星黄道 · Usha/Shashi · 平 · 黄经偏移 ") !=
                0 ||
            ushashashi_view->entries_text.find("太阳 本命 ") ==
                std::string::npos) {
            std::puts(
                "sidereal chart Usha/Shashi/Mean mismatch");
            ++failures;
        }
        const auto deluce =
            qizheng::western::sidereal_chart(
                chart, qizheng::AyanamsaSystem::DeLuce,
                qizheng::AyanamsaKind::Mean);
        const auto deluce_view =
            qizheng::app::
                make_western_sidereal_chart_view_model(
                    chart, qizheng::AyanamsaSystem::DeLuce,
                    qizheng::AyanamsaKind::Mean);
        if (!deluce || !deluce_view ||
            deluce_view->system !=
                qizheng::AyanamsaSystem::DeLuce ||
            deluce_view->kind != qizheng::AyanamsaKind::Mean ||
            deluce_view->summary.find(
                "恒星黄道 · De Luce · 平 · 黄经偏移 ") != 0 ||
            deluce_view->entries_text.find("太阳 本命 ") ==
                std::string::npos) {
            std::puts("sidereal chart De Luce/Mean mismatch");
            ++failures;
        }
        const auto hipparchos =
            qizheng::western::sidereal_chart(
                chart, qizheng::AyanamsaSystem::Hipparchos,
                qizheng::AyanamsaKind::Mean);
        const auto hipparchos_view =
            qizheng::app::
                make_western_sidereal_chart_view_model(
                    chart,
                    qizheng::AyanamsaSystem::Hipparchos,
                    qizheng::AyanamsaKind::Mean);
        if (!hipparchos || !hipparchos_view ||
            hipparchos_view->system !=
                qizheng::AyanamsaSystem::Hipparchos ||
            hipparchos_view->kind !=
                qizheng::AyanamsaKind::Mean ||
            hipparchos_view->summary.find(
                "恒星黄道 · Hipparchos · 平 · 黄经偏移 ") !=
                0 ||
            hipparchos_view->entries_text.find("太阳 本命 ") ==
                std::string::npos) {
            std::puts(
                "sidereal chart Hipparchos/Mean mismatch");
            ++failures;
        }
        const auto sassanian =
            qizheng::western::sidereal_chart(
                chart, qizheng::AyanamsaSystem::Sassanian,
                qizheng::AyanamsaKind::Mean);
        const auto sassanian_view =
            qizheng::app::
                make_western_sidereal_chart_view_model(
                    chart,
                    qizheng::AyanamsaSystem::Sassanian,
                    qizheng::AyanamsaKind::Mean);
        if (!sassanian || !sassanian_view ||
            sassanian_view->system !=
                qizheng::AyanamsaSystem::Sassanian ||
            sassanian_view->kind !=
                qizheng::AyanamsaKind::Mean ||
            sassanian_view->summary.find(
                "恒星黄道 · Sassanian · 平 · 黄经偏移 ") !=
                0 ||
            sassanian_view->entries_text.find("太阳 本命 ") ==
                std::string::npos) {
            std::puts(
                "sidereal chart Sassanian/Mean mismatch");
            ++failures;
        }
        const auto britton =
            qizheng::western::sidereal_chart(
                chart,
                qizheng::AyanamsaSystem::BabylonianBritton,
                qizheng::AyanamsaKind::Mean);
        const auto britton_view =
            qizheng::app::
                make_western_sidereal_chart_view_model(
                    chart,
                    qizheng::AyanamsaSystem::BabylonianBritton,
                    qizheng::AyanamsaKind::Mean);
        if (!britton || !britton_view ||
            britton_view->system !=
                qizheng::AyanamsaSystem::BabylonianBritton ||
            britton_view->kind !=
                qizheng::AyanamsaKind::Mean ||
            britton_view->summary.find(
                "恒星黄道 · Babylonian/Britton · 平 · 黄经偏移 ") !=
                0 ||
            britton_view->entries_text.find("太阳 本命 ") ==
                std::string::npos) {
            std::puts(
                "sidereal chart Babylonian/Britton/Mean "
                "mismatch");
            ++failures;
        }
        const auto valens =
            qizheng::western::sidereal_chart(
                chart,
                qizheng::AyanamsaSystem::VettiusValens,
                qizheng::AyanamsaKind::Mean);
        const auto valens_view =
            qizheng::app::
                make_western_sidereal_chart_view_model(
                    chart,
                    qizheng::AyanamsaSystem::VettiusValens,
                    qizheng::AyanamsaKind::Mean);
        if (!valens || !valens_view ||
            valens_view->system !=
                qizheng::AyanamsaSystem::VettiusValens ||
            valens_view->kind !=
                qizheng::AyanamsaKind::Mean ||
            valens_view->summary.find(
                "恒星黄道 · Vettius Valens · 平 · 黄经偏移 ") !=
                0 ||
            valens_view->entries_text.find("太阳 本命 ") ==
                std::string::npos) {
            std::puts(
                "sidereal chart Vettius Valens/Mean mismatch");
            ++failures;
        }
        struct IndianViewCase {
            qizheng::AyanamsaSystem system;
            const char* name;
        };
        const IndianViewCase indian_views[] = {
            {qizheng::AyanamsaSystem::Suryasiddhanta,
             "Suryasiddhanta"},
            {qizheng::AyanamsaSystem::SuryasiddhantaMeanSun,
             "Suryasiddhanta, mean Sun"},
            {qizheng::AyanamsaSystem::Aryabhata, "Aryabhata"},
            {qizheng::AyanamsaSystem::AryabhataMeanSun,
             "Aryabhata, mean Sun"},
            {qizheng::AyanamsaSystem::SSRevati, "SS Revati"},
            {qizheng::AyanamsaSystem::SSCitra, "SS Citra"},
        };
        for (const auto& item : indian_views) {
            const auto chart_view =
                qizheng::western::sidereal_chart(
                    chart, item.system,
                    qizheng::AyanamsaKind::Mean);
            const auto view =
                qizheng::app::
                    make_western_sidereal_chart_view_model(
                        chart, item.system,
                        qizheng::AyanamsaKind::Mean);
            const std::string prefix =
                std::string{"恒星黄道 · "} + item.name +
                " · 平 · 黄经偏移 ";
            if (!chart_view || !view ||
                view->system != item.system ||
                view->kind != qizheng::AyanamsaKind::Mean ||
                view->summary.find(prefix) != 0 ||
                view->entries_text.find("太阳 本命 ") ==
                    std::string::npos) {
                std::printf(
                    "sidereal chart %s/Mean mismatch\n",
                    item.name);
                ++failures;
            }
        }
        struct BabylonianViewCase {
            qizheng::AyanamsaSystem system;
            const char* name;
        };
        const BabylonianViewCase babylonian_views[] = {
            {qizheng::AyanamsaSystem::BabylonianKugler1,
             "Babylonian/Kugler 1"},
            {qizheng::AyanamsaSystem::BabylonianKugler2,
             "Babylonian/Kugler 2"},
            {qizheng::AyanamsaSystem::BabylonianKugler3,
             "Babylonian/Kugler 3"},
            {qizheng::AyanamsaSystem::BabylonianHuber,
             "Babylonian/Huber"},
            {qizheng::AyanamsaSystem::BabylonianEtaPiscium,
             "Babylonian/Eta Piscium"},
            {qizheng::AyanamsaSystem::BabylonianAldebaran,
             "Babylonian/Aldebaran = 15 Tau"},
        };
        for (const auto& item : babylonian_views) {
            const auto chart_view =
                qizheng::western::sidereal_chart(
                    chart, item.system,
                    qizheng::AyanamsaKind::Mean);
            const auto view =
                qizheng::app::
                    make_western_sidereal_chart_view_model(
                        chart, item.system,
                        qizheng::AyanamsaKind::Mean);
            const std::string prefix =
                std::string{"恒星黄道 · "} + item.name +
                " · 平 · 黄经偏移 ";
            if (!chart_view || !view ||
                view->system != item.system ||
                view->kind != qizheng::AyanamsaKind::Mean ||
                view->summary.find(prefix) != 0 ||
                view->entries_text.find("太阳 本命 ") ==
                    std::string::npos) {
                std::printf(
                    "sidereal chart %s/Mean mismatch\n",
                    item.name);
                ++failures;
            }
        }
        struct RemainingViewCase {
            qizheng::AyanamsaSystem system;
            const char* name;
        };
        const RemainingViewCase remaining_views[] = {
            {qizheng::AyanamsaSystem::J2000, "J2000"},
            {qizheng::AyanamsaSystem::J1900, "J1900"},
            {qizheng::AyanamsaSystem::B1950, "B1950"},
            {qizheng::AyanamsaSystem::Aryabhata522,
             "Aryabhata 522"},
            {qizheng::AyanamsaSystem::Lahiri1940, "Lahiri 1940"},
            {qizheng::AyanamsaSystem::LahiriVP285,
             "Lahiri VP285"},
            {qizheng::AyanamsaSystem::KrishnamurtiVP291,
             "Krishnamurti-Senthilathiban"},
            {qizheng::AyanamsaSystem::LahiriICRC,
             "Lahiri ICRC"},
            {qizheng::AyanamsaSystem::SkydramMardyks,
             "Skydram (Mardyks)"},
            {qizheng::AyanamsaSystem::GalacticEquatorFiorenza,
             "Galactic Equator (Fiorenza)"},
            {qizheng::AyanamsaSystem::DjwhalKhul,
             "Djwhal Khul"},
            {qizheng::AyanamsaSystem::JNBhasin, "J.N. Bhasin"},
        };
        for (const auto& item : remaining_views) {
            const auto chart_view =
                qizheng::western::sidereal_chart(
                    chart, item.system,
                    qizheng::AyanamsaKind::Mean);
            const auto view =
                qizheng::app::
                    make_western_sidereal_chart_view_model(
                        chart, item.system,
                        qizheng::AyanamsaKind::Mean);
            const std::string prefix =
                std::string{"恒星黄道 · "} + item.name +
                " · 平 · 黄经偏移 ";
            if (!chart_view || !view ||
                view->system != item.system ||
                view->kind != qizheng::AyanamsaKind::Mean ||
                view->summary.find(prefix) != 0 ||
                view->entries_text.find("太阳 本命 ") ==
                    std::string::npos) {
                std::printf(
                    "sidereal chart %s/Mean mismatch\n",
                    item.name);
                ++failures;
            }
        }
        if (qizheng::app::
                make_western_sidereal_chart_view_model(
                    chart,
                    static_cast<qizheng::AyanamsaSystem>(99),
                    qizheng::AyanamsaKind::True)) {
            std::puts(
                "sidereal chart view accepted invalid system");
            ++failures;
        }
        auto marked = chart;
        marked.request.options.sidereal.enabled = true;
        if (qizheng::app::
                make_western_sidereal_chart_view_model(
                    marked)) {
            std::puts(
                "sidereal chart view accepted marked sidereal chart");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const auto point_longitude =
            [](const qizheng::western::Chart& c,
               std::size_t index) -> double {
                if (index < qizheng::western::kBodyCount) {
                    return c.bodies[index]
                        .ecliptic.longitude_deg;
                }
                if (index ==
                    qizheng::western::kBodyCount) {
                    return c.angles.ascendant_deg;
                }
                return c.angles.midheaven_deg;
            };
        const auto set =
            qizheng::western::spica_sidereal_chart(
                provider, chart);
        const auto view =
            qizheng::app::
                make_western_spica_sidereal_chart_view_model(
                    provider, chart);
        if (!set || !view) {
            std::fprintf(
                stderr, "spica sidereal chart view: %s\n",
                view ? "domain mismatch"
                     : view.error().c_str());
            ++failures;
        } else {
            bool ok =
                view->ayanamsa_deg ==
                    set->ayanamsa_deg &&
                view->ayanamsa_speed_deg_per_day ==
                    set->ayanamsa_speed_deg_per_day &&
                view->entries.size() ==
                    qizheng::western::kChartPointCount &&
                view->summary ==
                    "恒星黄道 · Spica 定义 · 黄经偏移 " +
                        fixed3(set->ayanamsa_deg) +
                        "° · 12 锚点";
            std::string expected_text;
            for (std::size_t index = 0;
                 index < view->entries.size();
                 ++index) {
                std::string text{
                    qizheng::western::chart_point_name(
                        static_cast<
                            qizheng::western::
                                ChartPoint>(index))};
                text += " 本命 ";
                text += fixed3(point_longitude(
                    chart, index));
                text += "° 恒星 ";
                text += fixed3(point_longitude(
                    set->chart, index));
                text += "°";
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += text;
                if (view->entries[index] != text) {
                    ok = false;
                }
            }
            if (view->entries_text != expected_text) {
                ok = false;
            }
            if (!ok) {
                std::puts(
                    "spica sidereal chart view mismatch");
                ++failures;
            }
        }
        auto marked = chart;
        marked.request.options.sidereal.enabled = true;
        if (qizheng::app::
                make_western_spica_sidereal_chart_view_model(
                    provider, marked)) {
            std::puts(
                "spica sidereal chart view accepted marked "
                "sidereal chart");
            ++failures;
        }
        auto bad = chart;
        bad.request.jd_tdb = std::nan("");
        if (qizheng::app::
                make_western_spica_sidereal_chart_view_model(
                    provider, bad)) {
            std::puts(
                "spica sidereal chart view accepted NaN jd");
            ++failures;
        }
    }
    {
        using qizheng::western::FixedStar;
        const auto& chart = western_view->chart;
        const auto spica_view =
            qizheng::app::
                make_western_spica_sidereal_chart_view_model(
                    provider, chart);
        const auto generic_spica =
            qizheng::app::
                make_western_star_defined_sidereal_chart_view_model(
                    provider, chart, FixedStar::Spica,
                    180.0);
        if (!spica_view || !generic_spica) {
            std::fprintf(
                stderr,
                "star defined sidereal view: %s\n",
                !generic_spica
                    ? generic_spica.error().c_str()
                    : spica_view.error().c_str());
            ++failures;
        } else if (
            generic_spica->star != FixedStar::Spica ||
            generic_spica->sidereal_longitude_deg != 180.0 ||
            generic_spica->ayanamsa_deg !=
                spica_view->ayanamsa_deg ||
            generic_spica->ayanamsa_speed_deg_per_day !=
                spica_view
                    ->ayanamsa_speed_deg_per_day ||
            generic_spica->entries !=
                spica_view->entries ||
            generic_spica->entries_text !=
                spica_view->entries_text ||
            generic_spica->summary.find(
                "恒星黄道 · Spica 定义 180.000° · 黄经偏移 ") !=
                0) {
            std::puts(
                "star defined sidereal view Spica mismatch");
            ++failures;
        }
        const auto regulus_set =
            qizheng::western::star_sidereal_chart(
                provider, FixedStar::Regulus, 150.0,
                chart);
        const auto regulus_view =
            qizheng::app::
                make_western_star_defined_sidereal_chart_view_model(
                    provider, chart, FixedStar::Regulus,
                    150.0);
        if (!regulus_set || !regulus_view) {
            std::fprintf(
                stderr,
                "star defined sidereal view regulus: %s\n",
                !regulus_view
                    ? regulus_view.error().c_str()
                    : regulus_set.error().c_str());
            ++failures;
        } else if (
            regulus_view->star != FixedStar::Regulus ||
            regulus_view->sidereal_longitude_deg !=
                150.0 ||
            regulus_view->ayanamsa_deg !=
                regulus_set->ayanamsa_deg ||
            regulus_view->ayanamsa_speed_deg_per_day !=
                regulus_set
                    ->ayanamsa_speed_deg_per_day ||
            regulus_view->entries.size() !=
                qizheng::western::kChartPointCount ||
            regulus_view->summary.find(
                "恒星黄道 · Regulus 定义 150.000° · "
                "黄经偏移 ") != 0) {
            std::puts(
                "star defined sidereal view Regulus mismatch");
            ++failures;
        }
        if (qizheng::app::
                make_western_star_defined_sidereal_chart_view_model(
                    provider, chart,
                    static_cast<FixedStar>(999), 150.0)) {
            std::puts(
                "star defined sidereal view accepted invalid star");
            ++failures;
        }
        if (qizheng::app::
                make_western_star_defined_sidereal_chart_view_model(
                    provider, chart, FixedStar::Spica,
                    std::nan(""))) {
            std::puts(
                "star defined sidereal view accepted NaN "
                "sidereal longitude");
            ++failures;
        }
        auto marked = chart;
        marked.request.options.sidereal.enabled = true;
        if (qizheng::app::
                make_western_star_defined_sidereal_chart_view_model(
                    provider, marked, FixedStar::Spica,
                    180.0)) {
            std::puts(
                "star defined sidereal view accepted marked "
                "sidereal chart");
            ++failures;
        }
    }
    {
        using qizheng::western::NamedDynamicAyanamsa;
        const auto& chart = western_view->chart;
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        constexpr NamedDynamicAyanamsa all[] = {
            NamedDynamicAyanamsa::TrueCitra,
            NamedDynamicAyanamsa::TrueRevati,
            NamedDynamicAyanamsa::TruePushya,
            NamedDynamicAyanamsa::TrueMula,
            NamedDynamicAyanamsa::TrueSheoran,
            NamedDynamicAyanamsa::GalacticCenter0Sagittarius,
            NamedDynamicAyanamsa::GalacticCenter0Capricorn,
            NamedDynamicAyanamsa::GalacticCenterGilBrand,
            NamedDynamicAyanamsa::DhruvaGalacticCenter,
            NamedDynamicAyanamsa::GalacticEquatorIAU1958,
            NamedDynamicAyanamsa::GalacticEquator,
            NamedDynamicAyanamsa::GalacticEquatorMula,
        };
        for (const auto item : all) {
            const auto domain =
                qizheng::western::
                    named_dynamic_sidereal_chart(
                        provider, chart, item);
            const auto view =
                qizheng::app::
                    make_western_named_dynamic_sidereal_chart_view_model(
                        provider, chart, item);
            if (!domain || !view) {
                std::printf(
                    "named dynamic sidereal view %u "
                    "missing\n",
                    static_cast<unsigned>(item));
                ++failures;
                continue;
            }
            const std::string name{
                qizheng::western::
                    named_dynamic_ayanamsa_name(item)};
            bool ok =
                view->ayanamsa == item &&
                view->ayanamsa_deg ==
                    domain->ayanamsa_deg &&
                view->ayanamsa_speed_deg_per_day ==
                    domain
                        ->ayanamsa_speed_deg_per_day &&
                view->entries.size() ==
                    qizheng::western::kChartPointCount &&
                view->summary ==
                    "恒星黄道 · " + name +
                        " 定义 · 黄经偏移 " +
                        fixed3(domain->ayanamsa_deg) +
                        "° · 12 锚点";
            std::string joined;
            for (std::size_t index = 0;
                 index < view->entries.size();
                 ++index) {
                if (index != 0) {
                    joined += " · ";
                }
                joined += view->entries[index];
            }
            if (view->entries_text != joined) {
                ok = false;
            }
            if (!ok) {
                std::printf(
                    "named dynamic sidereal view %u "
                    "mismatch\n",
                    static_cast<unsigned>(item));
                ++failures;
            }
        }
        const auto spica_view =
            qizheng::app::
                make_western_spica_sidereal_chart_view_model(
                    provider, chart);
        const auto citra_view =
            qizheng::app::
                make_western_named_dynamic_sidereal_chart_view_model(
                    provider, chart,
                    NamedDynamicAyanamsa::TrueCitra);
        if (!spica_view || !citra_view ||
            spica_view->entries != citra_view->entries ||
            spica_view->entries_text !=
                citra_view->entries_text ||
            spica_view->ayanamsa_deg !=
                citra_view->ayanamsa_deg) {
            std::puts(
                "named dynamic sidereal view True Citra "
                "spica mismatch");
            ++failures;
        }
        if (qizheng::app::
                make_western_named_dynamic_sidereal_chart_view_model(
                    provider, chart,
                    static_cast<NamedDynamicAyanamsa>(99))) {
            std::puts(
                "named dynamic sidereal view accepted "
                "invalid ayanamsa");
            ++failures;
        }
        auto bad = chart;
        bad.request.jd_tdb = std::nan("");
        if (qizheng::app::
                make_western_named_dynamic_sidereal_chart_view_model(
                    provider, bad,
                    NamedDynamicAyanamsa::TrueCitra)) {
            std::puts(
                "named dynamic sidereal view accepted NaN "
                "jd");
            ++failures;
        }
    }
    {
        const auto& chart = western_view->chart;
        const auto fixed3 = [](double value) {
            char buffer[32];
            std::snprintf(buffer, sizeof buffer,
                          "%.3f", value);
            return std::string{buffer};
        };
        const qizheng::AyanamsaAnchor anchor{
            chart.request.jd_tt, 23.85};
        const auto domain =
            qizheng::western::sidereal_chart(
                chart, anchor,
                qizheng::AyanamsaKind::True);
        const auto view =
            qizheng::app::
                make_western_anchored_sidereal_chart_view_model(
                    chart, anchor,
                    qizheng::AyanamsaKind::True);
        if (!domain || !view) {
            std::fprintf(
                stderr,
                "anchored sidereal chart view: %s\n",
                view ? "domain mismatch"
                     : view.error().c_str());
            ++failures;
        } else {
            bool ok =
                view->anchor.jd_tt == anchor.jd_tt &&
                view->anchor.ayanamsa_deg ==
                    anchor.ayanamsa_deg &&
                view->kind == qizheng::AyanamsaKind::True &&
                view->ayanamsa_deg ==
                    domain->ayanamsa_deg &&
                view->ayanamsa_speed_deg_per_day ==
                    domain
                        ->ayanamsa_speed_deg_per_day &&
                view->entries.size() ==
                    qizheng::western::kChartPointCount &&
                view->summary ==
                    "恒星黄道 · 自定义锚点 JD " +
                        fixed3(anchor.jd_tt) + " " +
                        fixed3(anchor.ayanamsa_deg) +
                        "° · 真 · 黄经偏移 " +
                        fixed3(domain->ayanamsa_deg) +
                        "° · 12 锚点";
            std::string joined;
            for (std::size_t index = 0;
                 index < view->entries.size();
                 ++index) {
                if (index != 0) {
                    joined += " · ";
                }
                joined += view->entries[index];
            }
            if (view->entries_text != joined) {
                ok = false;
            }
            if (!ok) {
                std::puts(
                    "anchored sidereal chart view "
                    "mismatch");
                ++failures;
            }
        }
        auto bad = anchor;
        bad.ayanamsa_deg = std::nan("");
        if (qizheng::app::
                make_western_anchored_sidereal_chart_view_model(
                    chart, bad,
                    qizheng::AyanamsaKind::True)) {
            std::puts(
                "anchored sidereal chart view accepted "
                "NaN anchor");
            ++failures;
        }
        auto marked = chart;
        marked.request.options.sidereal.enabled = true;
        if (qizheng::app::
                make_western_anchored_sidereal_chart_view_model(
                    marked, anchor,
                    qizheng::AyanamsaKind::True)) {
            std::puts(
                "anchored sidereal chart view accepted "
                "marked chart");
            ++failures;
        }
    }
    {
        const libliui::core::Rect area{0.0f, 40.0f, 1620.0f, 840.0f};
        const qizheng::app::PageViewport viewport =
            qizheng::app::fit_page_viewport(area.width, area.height);
        const auto marker_xy =
            [&](double longitude, double ascendant,
                float marker_radius) {
                double theta =
                    std::fmod(270.0 + ascendant - longitude, 360.0);
                if (theta < 0.0) {
                    theta += 360.0;
                }
                const double theta_rad =
                    theta * 3.14159265358979323846 / 180.0;
                const float cx =
                    viewport.x +
                    qizheng::app::kPageWheelCx * viewport.scale;
                const float cy =
                    area.y + viewport.y +
                    qizheng::app::kPageWheelCy * viewport.scale;
                return std::pair{
                    cx + marker_radius *
                             static_cast<float>(std::sin(theta_rad)),
                    cy - marker_radius *
                             static_cast<float>(std::cos(theta_rad))};
            };
        const float scale_radius =
            qizheng::app::kPageWheelRadius * viewport.scale;
        const auto [sun_x, sun_y] = marker_xy(
            western_view->bodies[0].wheel_longitude_deg,
            western_view->chart.angles.ascendant_deg,
            scale_radius * 0.71f);
        const auto western_tip = qizheng::app::western_body_tip_at(
            *western_view, area, sun_x, sun_y);
        if (!western_tip ||
            !contains(*western_tip, "太阳") ||
            !contains(*western_tip, "天蝎 28°55′") ||
            qizheng::app::western_body_tip_at(
                *western_view, area, 10.0f, 50.0f)) {
            std::puts("western body tip hit/miss mismatch");
            ++failures;
        }
        qizheng::app::ShellState tip_state;
        tip_state.kind = qizheng::app::ChartKind::Western;
        tip_state.page_area = area;
        qizheng::app::ShellViews tip_views;
        tip_views.western = &*western_view;
        libliui::core::PointerEvent tip_press;
        tip_press.type = libliui::core::PointerEventType::press;
        tip_press.button = libliui::core::PointerButton::left;
        tip_press.x = sun_x;
        tip_press.y = sun_y;
        if (!qizheng::app::handle_shell_pointer(
                tip_state, tip_views, tip_press) ||
            !contains(tip_state.wheel_tip, "太阳")) {
            std::puts("western shell body tip did not open");
            ++failures;
        }
        tip_press.x = 10.0f;
        tip_press.y = 50.0f;
        if (!qizheng::app::handle_shell_pointer(
                tip_state, tip_views, tip_press) ||
            !tip_state.wheel_tip.empty()) {
            std::puts("western shell body tip did not clear");
            ++failures;
        }
        const double first_cusp =
            western_view->chart.houses.cusp_longitudes_deg[0];
        const double second_cusp =
            western_view->chart.houses.cusp_longitudes_deg[1];
        double house_width =
            std::fmod(second_cusp - first_cusp, 360.0);
        if (house_width < 0.0) {
            house_width += 360.0;
        }
        const auto [house_x, house_y] = marker_xy(
            first_cusp + house_width * 0.5,
            western_view->chart.angles.ascendant_deg,
            scale_radius * 0.77f);
        const auto [sign_x, sign_y] = marker_xy(
            15.0, western_view->chart.angles.ascendant_deg,
            scale_radius * 0.925f);
        const auto [inner_x, inner_y] = marker_xy(
            first_cusp + house_width * 0.5,
            western_view->chart.angles.ascendant_deg,
            scale_radius * 0.50f);
        const auto house_tip =
            qizheng::app::western_ring_tip_at(
                *western_view, area, house_x, house_y);
        const auto sign_tip =
            qizheng::app::western_ring_tip_at(
                *western_view, area, sign_x, sign_y);
        if (!house_tip || !contains(*house_tip, "宫位") ||
            !contains(*house_tip, "命宫") ||
            !contains(*house_tip, "宫头") ||
            !contains(*house_tip, "宫支") ||
            !contains(*house_tip, "宫主") ||
            !contains(*house_tip, "卦") || !sign_tip ||
            !contains(*sign_tip, "星座") ||
            !contains(*sign_tip, "白羊") ||
            !contains(*sign_tip, "宫支") ||
            !contains(*sign_tip, "宫主") ||
            !contains(*sign_tip, "卦") ||
            qizheng::app::western_ring_tip_at(
                *western_view, area, 10.0f, 50.0f) ||
            qizheng::app::western_ring_tip_at(
                *western_view, area, inner_x, inner_y)) {
            std::puts("western ring tip hit/miss mismatch");
            ++failures;
        }
        libliui::core::PointerEvent ring_press;
        ring_press.type =
            libliui::core::PointerEventType::press;
        ring_press.button = libliui::core::PointerButton::left;
        ring_press.x = sign_x;
        ring_press.y = sign_y;
        if (!qizheng::app::handle_shell_pointer(
                tip_state, tip_views, ring_press) ||
            !contains(tip_state.wheel_tip, "星座") ||
            !contains(tip_state.wheel_tip, "白羊")) {
            std::puts("western shell ring tip did not open");
            ++failures;
        }
        ring_press.x = 10.0f;
        ring_press.y = 50.0f;
        if (!qizheng::app::handle_shell_pointer(
                tip_state, tip_views, ring_press) ||
            !tip_state.wheel_tip.empty()) {
            std::puts("western shell ring tip did not clear");
            ++failures;
        }
        const double ascendant =
            western_view->chart.angles.ascendant_deg;
        const double midheaven =
            western_view->chart.angles.midheaven_deg;
        const auto [angle_asc_x, angle_asc_y] = marker_xy(
            ascendant, ascendant, scale_radius * 0.36f);
        const auto [angle_mc_x, angle_mc_y] = marker_xy(
            midheaven, ascendant, scale_radius * 0.36f);
        const auto [angle_rim_x, angle_rim_y] = marker_xy(
            ascendant, ascendant, scale_radius * 0.40f);
        const auto [angle_inner_x, angle_inner_y] = marker_xy(
            ascendant, ascendant, scale_radius * 0.20f);
        const auto asc_tip =
            qizheng::app::western_angle_tip_at(
                *western_view, area, angle_asc_x, angle_asc_y);
        const auto mc_tip =
            qizheng::app::western_angle_tip_at(
                *western_view, area, angle_mc_x, angle_mc_y);
        const auto rim_tip =
            qizheng::app::western_angle_tip_at(
                *western_view, area, angle_rim_x, angle_rim_y);
        if (!asc_tip || !contains(*asc_tip, "上升") ||
            !contains(*asc_tip, western_view->ascendant) ||
            !mc_tip || !contains(*mc_tip, "中天") ||
            !contains(*mc_tip, western_view->midheaven) ||
            !rim_tip || !contains(*rim_tip, "上升") ||
            qizheng::app::western_angle_tip_at(
                *western_view, area, 10.0f, 50.0f) ||
            qizheng::app::western_angle_tip_at(
                *western_view, area, angle_inner_x,
                angle_inner_y)) {
            std::puts("western angle tip hit/miss mismatch");
            ++failures;
        }
        ring_press.x = angle_asc_x;
        ring_press.y = angle_asc_y;
        if (!qizheng::app::handle_shell_pointer(
                tip_state, tip_views, ring_press) ||
            !contains(tip_state.wheel_tip, "上升")) {
            std::puts("western shell angle tip did not open");
            ++failures;
        }
        ring_press.x = 10.0f;
        ring_press.y = 50.0f;
        if (!qizheng::app::handle_shell_pointer(
                tip_state, tip_views, ring_press) ||
            !tip_state.wheel_tip.empty()) {
            std::puts("western shell angle tip did not clear");
            ++failures;
        }
        const float center_x =
            viewport.x +
            qizheng::app::kPageWheelCx * viewport.scale;
        const float center_y =
            area.y + viewport.y +
            qizheng::app::kPageWheelCy * viewport.scale;
        const auto center_tip =
            qizheng::app::western_center_tip_at(
                *western_view, area, center_x, center_y);
        if (!center_tip || !contains(*center_tip, "中心") ||
            !contains(*center_tip, western_view->subtitle) ||
            !contains(*center_tip, "上升") ||
            !contains(*center_tip, western_view->ascendant) ||
            !contains(*center_tip, "中天") ||
            !contains(*center_tip, western_view->midheaven) ||
            (western_view->fortune_available &&
             !contains(*center_tip, western_view->fortune)) ||
            qizheng::app::western_center_tip_at(
                *western_view, area,
                center_x + scale_radius * 0.20f, center_y)) {
            std::puts("western center tip hit/miss mismatch");
            ++failures;
        }
        tip_press.x = center_x;
        tip_press.y = center_y;
        if (!qizheng::app::handle_shell_pointer(
                tip_state, tip_views, tip_press) ||
            !contains(tip_state.wheel_tip, "中心")) {
            std::puts("western shell center tip did not open");
            ++failures;
        }
        tip_press.x = 10.0f;
        tip_press.y = 50.0f;
        if (!qizheng::app::handle_shell_pointer(
                tip_state, tip_views, tip_press) ||
            !tip_state.wheel_tip.empty()) {
            std::puts("western shell center tip did not clear");
            ++failures;
        }
        const auto transit_view =
            qizheng::app::make_western_transit_view_model(
                provider, western_request, std::nullopt);
        if (!transit_view) {
            std::puts("western transit view for tip failed");
            ++failures;
        } else {
            const auto [inner_x, inner_y] = marker_xy(
                transit_view->bodies[0].wheel_longitude_deg,
                transit_view->chart.angles.ascendant_deg,
                scale_radius * 0.60f);
            const auto [outer_x, outer_y] = marker_xy(
                transit_view->transit_bodies[0].wheel_longitude_deg,
                transit_view->chart.angles.ascendant_deg,
                scale_radius * 0.74f);
            const auto inner_tip =
                qizheng::app::western_body_tip_at(
                    *transit_view, area, inner_x, inner_y);
            const auto outer_tip =
                qizheng::app::western_body_tip_at(
                    *transit_view, area, outer_x, outer_y);
            if (!inner_tip || !outer_tip ||
                !contains(*inner_tip, "内圈") ||
                !contains(*inner_tip, "太阳") ||
                !contains(*outer_tip, "外圈 流年") ||
                !contains(*outer_tip, "太阳")) {
                std::puts("western double-wheel body tip mismatch");
                ++failures;
            }
        }
    }
    {
        const libliui::core::Rect area{0.0f, 40.0f, 1620.0f, 840.0f};
        const qizheng::app::PageViewport viewport =
            qizheng::app::fit_page_viewport(area.width, area.height);
        struct AspectCase {
            double first = 0.0;
            double second = 0.0;
            std::string expected;
        };
        const auto longitude_of = [](const auto& rows,
                                     qizheng::Body body)
            -> std::optional<double> {
            for (const auto& row : rows) {
                if (row.body == body) {
                    return row.wheel_longitude_deg;
                }
            }
            return std::nullopt;
        };
        const auto aspect_midpoint =
            [&](const qizheng::app::WesternViewModel& view,
                float page_cx, float page_cy, float page_radius,
                double first_longitude,
                double second_longitude)
            -> std::optional<std::pair<float, float>> {
            const auto point_at = [&](double longitude) {
                double theta = std::fmod(
                    270.0 + view.chart.angles.ascendant_deg -
                        longitude,
                    360.0);
                if (theta < 0.0) {
                    theta += 360.0;
                }
                const double radians =
                    theta * 3.14159265358979323846 / 180.0;
                const float cx = area.x + viewport.x +
                                 page_cx * viewport.scale;
                const float cy = area.y + viewport.y +
                                 page_cy * viewport.scale;
                const float radius =
                    page_radius * viewport.scale * 0.40f;
                return std::pair{
                    cx + radius *
                             static_cast<float>(std::sin(radians)),
                    cy - radius *
                             static_cast<float>(std::cos(radians))};
            };
            const auto first = point_at(first_longitude);
            const auto second = point_at(second_longitude);
            if (std::hypot(second.first - first.first,
                           second.second - first.second) < 0.01f) {
                return std::nullopt;
            }
            return std::pair{
                (first.first + second.first) * 0.5f,
                (first.second + second.second) * 0.5f};
        };
        const auto single_cases =
            [&](const qizheng::app::WesternViewModel& view) {
                std::vector<AspectCase> cases;
                for (std::size_t index = 0;
                     index < view.chart.aspects.size() &&
                     index < view.aspects.size();
                     ++index) {
                    const auto& aspect = view.chart.aspects[index];
                    const auto first =
                        longitude_of(view.bodies, aspect.first);
                    const auto second =
                        longitude_of(view.bodies, aspect.second);
                    if (first && second) {
                        cases.push_back(AspectCase{
                            *first, *second,
                            view.aspects[index].text});
                    }
                }
                return cases;
            };
        const auto find_aspect_hit =
            [&](const qizheng::app::WesternViewModel& view,
                const std::vector<AspectCase>& cases, float page_cx,
                float page_cy, float page_radius)
            -> std::optional<std::pair<float, float>> {
            for (const AspectCase& item : cases) {
                const auto midpoint = aspect_midpoint(
                    view, page_cx, page_cy, page_radius,
                    item.first, item.second);
                if (!midpoint) {
                    continue;
                }
                const auto tip = qizheng::app::western_aspect_tip_at(
                    view, area, midpoint->first, midpoint->second);
                if (tip && *tip == "相位 · " + item.expected) {
                    return midpoint;
                }
            }
            return std::nullopt;
        };
        const auto single_cases_view = single_cases(*western_view);
        const auto natal_aspect_point = find_aspect_hit(
            *western_view, single_cases_view,
            qizheng::app::kPageWheelCx,
            qizheng::app::kPageWheelCy,
            qizheng::app::kPageWheelRadius);
        if (!natal_aspect_point ||
            qizheng::app::western_aspect_tip_at(
                *western_view, area, 10.0f, 50.0f)) {
            std::puts("western natal aspect tip mismatch");
            ++failures;
        }
        const float wheel_cx = area.x + viewport.x +
                               qizheng::app::kPageWheelCx *
                                   viewport.scale;
        const float wheel_cy = area.y + viewport.y +
                               qizheng::app::kPageWheelCy *
                                   viewport.scale;
        const float outside_radius =
            qizheng::app::kPageWheelRadius * viewport.scale * 0.45f;
        if (qizheng::app::western_aspect_tip_at(
                *western_view, area, wheel_cx - outside_radius,
                wheel_cy)) {
            std::puts("western aspect tip hit outside phase circle");
            ++failures;
        }
        if (natal_aspect_point) {
            const auto expected = qizheng::app::western_aspect_tip_at(
                *western_view, area, natal_aspect_point->first,
                natal_aspect_point->second);
            qizheng::app::ShellState tip_state;
            tip_state.kind = qizheng::app::ChartKind::Western;
            tip_state.page_area = area;
            qizheng::app::ShellViews tip_views;
            tip_views.western = &*western_view;
            libliui::core::PointerEvent tip_press;
            tip_press.type =
                libliui::core::PointerEventType::press;
            tip_press.button = libliui::core::PointerButton::left;
            tip_press.x = natal_aspect_point->first;
            tip_press.y = natal_aspect_point->second;
            if (!expected ||
                !qizheng::app::handle_shell_pointer(
                    tip_state, tip_views, tip_press) ||
                tip_state.wheel_tip != *expected) {
                std::puts("western shell aspect tip did not open");
                ++failures;
            }
            tip_press.x = 10.0f;
            tip_press.y = 50.0f;
            if (!qizheng::app::handle_shell_pointer(
                    tip_state, tip_views, tip_press) ||
                !tip_state.wheel_tip.empty()) {
                std::puts("western shell aspect tip did not clear");
                ++failures;
            }
        }
        const auto transit_view =
            qizheng::app::make_western_transit_view_model(
                provider, western_request, std::nullopt);
        if (!transit_view || !transit_view->transit) {
            std::puts("western transit view for aspect tip failed");
            ++failures;
        } else {
            std::vector<AspectCase> cases;
            for (std::size_t index = 0;
                 index < transit_view->transit->aspects.size() &&
                 index < transit_view->transit_aspects.size();
                 ++index) {
                const auto& aspect =
                    transit_view->transit->aspects[index];
                const auto first = longitude_of(
                    transit_view->transit_bodies,
                    aspect.transit_body);
                const auto second = longitude_of(
                    transit_view->bodies, aspect.natal_body);
                if (first && second) {
                    cases.push_back(AspectCase{
                        *first, *second,
                        transit_view->transit_aspects[index].text});
                }
            }
            if (!find_aspect_hit(
                    *transit_view, cases,
                    qizheng::app::kPageWheelCx,
                    qizheng::app::kPageWheelCy,
                    qizheng::app::kPageWheelRadius)) {
                std::puts("western transit aspect tip mismatch");
                ++failures;
            }
        }
        const double progression_target_jd =
            kJd + 30.0 * 365.2422;
        const auto progression_target_tt =
            qizheng::tt_jd_from_tdb(progression_target_jd);
        const auto progression_target_ut1 =
            qizheng::ut1_jd_from_tdb(progression_target_jd);
        std::optional<qizheng::app::WesternTargetMoment>
            progression_target;
        if (progression_target_tt && progression_target_ut1) {
            progression_target =
                qizheng::app::WesternTargetMoment{
                    progression_target_jd, *progression_target_ut1,
                    *progression_target_tt};
        } else {
            std::puts(
                "western progression aspect target time failed");
            ++failures;
        }
        const auto progression =
            qizheng::app::make_western_progression_view_model(
                provider, western_request, progression_target);
        if (!progression) {
            std::puts("western progression view for aspect tip failed");
            ++failures;
        } else {
            if (!find_aspect_hit(
                    *progression, single_cases(*progression),
                    qizheng::app::kPageWheelCx,
                    qizheng::app::kPageWheelCy,
                    qizheng::app::kPageWheelRadius)) {
                std::puts("western progression own aspect tip mismatch");
                ++failures;
            }
            std::vector<AspectCase> cases;
            for (std::size_t index = 0;
                 index < progression->progression_lines.size() &&
                 index < progression->progression_cross_aspects.size();
                 ++index) {
                const auto& line =
                    progression->progression_lines[index];
                const auto first = longitude_of(
                    progression->bodies, line.progressed_body);
                const auto second = longitude_of(
                    progression->progression_natal_bodies,
                    line.natal_body);
                if (first && second) {
                    cases.push_back(AspectCase{
                        *first, *second,
                        progression->progression_cross_aspects[index]
                            .text});
                }
            }
            if (!find_aspect_hit(
                    *progression, cases,
                    qizheng::app::kPageWheelCx,
                    qizheng::app::kPageWheelCy,
                    qizheng::app::kPageWheelRadius)) {
                std::puts("western progression cross aspect tip mismatch");
                ++failures;
            }
        }
        const auto solar_arc =
            qizheng::app::make_western_solar_arc_view_model(
                provider, western_request, std::nullopt);
        if (!solar_arc) {
            std::puts("western solar arc view for aspect tip failed");
            ++failures;
        } else {
            std::vector<AspectCase> cases;
            for (std::size_t index = 0;
                 index < solar_arc->solar_arc_lines.size() &&
                 index < solar_arc->solar_arc_aspects.size();
                 ++index) {
                const auto& line = solar_arc->solar_arc_lines[index];
                const auto first = longitude_of(
                    solar_arc->bodies, line.natal_body);
                const auto second = longitude_of(
                    solar_arc->solar_arc_bodies,
                    line.directed_body);
                if (first && second) {
                    cases.push_back(AspectCase{
                        *first, *second,
                        solar_arc->solar_arc_aspects[index].text});
                }
            }
            if (!find_aspect_hit(
                    *solar_arc, cases,
                    qizheng::app::kPageWheelCx,
                    qizheng::app::kPageWheelCy,
                    qizheng::app::kPageWheelRadius)) {
                std::puts("western solar arc aspect tip mismatch");
                ++failures;
            }
        }
        const double partner_jd = kJd + 30.0;
        const auto partner_tt =
            qizheng::tt_jd_from_tdb(partner_jd);
        const auto partner_ut1 =
            qizheng::ut1_jd_from_tdb(partner_jd);
        if (!partner_tt || !partner_ut1) {
            std::puts("western aspect tip partner time failed");
            ++failures;
        } else {
            const qizheng::western::ChartRequest partner_request{
                partner_jd, *partner_ut1, *partner_tt, beijing};
            const auto relationship =
                qizheng::app::make_western_relationship_view_model(
                    provider, western_request, partner_request);
            if (!relationship) {
                std::puts(
                    "western relationship view for aspect tip failed");
                ++failures;
            } else {
                std::vector<AspectCase> cases;
                for (std::size_t index = 0;
                     index < relationship->relationship_lines.size() &&
                     index <
                         relationship->relationship_aspects.size();
                     ++index) {
                    const auto& line =
                        relationship->relationship_lines[index];
                    const auto first = longitude_of(
                        relationship->bodies, line.base_body);
                    const auto second = longitude_of(
                        relationship->relationship_bodies,
                        line.partner_body);
                    if (first && second) {
                        cases.push_back(AspectCase{
                            *first, *second,
                            relationship->relationship_aspects[index]
                                .text});
                    }
                }
                if (!find_aspect_hit(
                        *relationship, cases,
                        qizheng::app::kPageWheelCx,
                        qizheng::app::kPageWheelCy,
                        qizheng::app::kPageWheelRadius)) {
                    std::puts(
                        "western relationship aspect tip mismatch");
                    ++failures;
                }
            }
            const auto comparison =
                qizheng::app::make_western_comparison_view_model(
                    provider, western_request, partner_request);
            if (!comparison) {
                std::puts(
                    "western comparison view for aspect tip failed");
                ++failures;
            } else {
                const auto comparison_hit =
                    [&](std::size_t column) {
                        const qizheng::app::WesternViewModel& chart =
                            column == 0 ? comparison->first
                                        : comparison->second;
                        const float page_cx =
                            column == 0 ? 420.0f : 1230.0f;
                        const auto cases = single_cases(chart);
                        for (const AspectCase& item : cases) {
                            const auto midpoint = aspect_midpoint(
                                chart, page_cx, 330.0f, 235.0f,
                                item.first, item.second);
                            if (!midpoint) {
                                continue;
                            }
                            const auto tip = qizheng::app::
                                western_comparison_aspect_tip_at(
                                    *comparison, area,
                                    midpoint->first, midpoint->second);
                            const std::string expected =
                                std::string{column == 0 ? "第一盘"
                                                         : "第二盘"} +
                                " · 相位 · " + item.expected;
                            if (tip && *tip == expected) {
                                return midpoint;
                            }
                        }
                        return std::optional<
                            std::pair<float, float>>{};
                    };
                const auto first_point = comparison_hit(0);
                const auto second_point = comparison_hit(1);
                if (!first_point || !second_point) {
                    std::puts(
                        "western comparison aspect tip mismatch");
                    ++failures;
                }
                if (first_point) {
                    qizheng::app::ShellState tip_state;
                    tip_state.kind =
                        qizheng::app::ChartKind::WesternComparison;
                    tip_state.page_area = area;
                    qizheng::app::ShellViews tip_views;
                    tip_views.western_comparison = &*comparison;
                    libliui::core::PointerEvent tip_press;
                    tip_press.type =
                        libliui::core::PointerEventType::press;
                    tip_press.button =
                        libliui::core::PointerButton::left;
                    tip_press.x = first_point->first;
                    tip_press.y = first_point->second;
                    if (!qizheng::app::handle_shell_pointer(
                            tip_state, tip_views, tip_press) ||
                        !contains(tip_state.wheel_tip, "第一盘") ||
                        !contains(tip_state.wheel_tip, "相位")) {
                        std::puts(
                            "comparison shell aspect tip did not open");
                        ++failures;
                    }
                    tip_press.x = 10.0f;
                    tip_press.y = 50.0f;
                    if (!qizheng::app::handle_shell_pointer(
                            tip_state, tip_views, tip_press) ||
                        !tip_state.wheel_tip.empty()) {
                        std::puts(
                            "comparison shell aspect tip did not clear");
                        ++failures;
                    }
                }
            }
        }
    }
    const qizheng::GeoLocation santiago{-33.4489, -70.6693};
    const auto santiago_view = qizheng::app::make_western_view_model(
        provider,
        qizheng::western::ChartRequest{kJd, kJd, *jd_tt, santiago});
    if (!santiago_view ||
        santiago_view->location_subtitle !=
            "南纬 33.4489° · 西经 70.6693°") {
        std::puts("southern/western location text mismatch");
        ++failures;
    }
    qizheng::western::ChartOptions whole_sign_options;
    whole_sign_options.house_system =
        qizheng::western::HouseSystem::WholeSign;
    const auto whole_sign_view = qizheng::app::make_western_view_model(
        provider, qizheng::western::ChartRequest{
                      kJd, kJd, *jd_tt, beijing, whole_sign_options});
    if (!whole_sign_view ||
        whole_sign_view->house_system != "整宫制" ||
        whole_sign_view->subtitle != "本命盘 · 整宫制") {
        std::puts("whole-sign western view label mismatch");
        ++failures;
    }
    {
        const double solar_period = 360.0 / 0.95;
        const auto solar_return =
            qizheng::app::make_western_return_view_model(
                provider, western_request,
                qizheng::western::ReturnBody::Sun,
                kJd + solar_period + 0.5);
        if (!solar_return ||
            solar_return->title != "太阳返照" ||
            solar_return->subtitle != "返照盘 · Placidus" ||
            solar_return->return_rows.size() != 4 ||
            solar_return->return_rows[0].label != "本命" ||
            solar_return->return_rows[1].label != "返照" ||
            solar_return->return_rows[2].label != "目标" ||
            solar_return->return_rows[3].label != "相差" ||
            !contains(solar_return->return_rows[0].value, "UT1 ") ||
            solar_return->return_rows[3].value != "-0.500 天" ||
            !near(std::remainder(
                      solar_return->chart.bodies[0].ecliptic
                              .longitude_deg -
                          western_view->chart.bodies[0].ecliptic
                              .longitude_deg,
                      360.0),
                  0.0, 1e-6)) {
            std::puts("solar return view mismatch");
            ++failures;
        }
        const auto lunar_return =
            qizheng::app::make_western_return_view_model(
                provider, western_request,
                qizheng::western::ReturnBody::Moon, std::nullopt);
        if (!lunar_return ||
            lunar_return->title != "太阴返照" ||
            lunar_return->return_rows.size() != 5 ||
            lunar_return->return_rows[4].label != "说明" ||
            lunar_return->return_rows[4].value !=
                "目标留空，取下一返照" ||
            !near(std::remainder(
                      lunar_return->chart.bodies[1].ecliptic
                              .longitude_deg -
                          western_view->chart.bodies[1].ecliptic
                              .longitude_deg,
                      360.0),
                  0.0, 1e-6)) {
            std::puts("lunar return view mismatch");
            ++failures;
        }
        const auto missing_return =
            qizheng::app::make_western_return_view_model(
                provider, western_request,
                qizheng::western::ReturnBody::Sun, kJd + 100.0);
        if (missing_return) {
            std::puts("return view without return in window succeeded");
            ++failures;
        }
    }
    {
        const auto empty_transit =
            qizheng::app::make_western_transit_view_model(
                provider, western_request, std::nullopt);
        if (!empty_transit || empty_transit->title != "流年" ||
            empty_transit->subtitle != "流年盘 · Placidus" ||
            !empty_transit->transit ||
            empty_transit->transit_bodies[0].name != "太阳" ||
            empty_transit->transit_rows.size() != 6 ||
            empty_transit->transit_rows[0].label != "本命" ||
            empty_transit->transit_rows[1].label != "流年" ||
            empty_transit->transit_rows[2].label != "流年上升" ||
            empty_transit->transit_rows[3].label != "流年中天" ||
            empty_transit->transit_rows[4].label != "流年福点" ||
            empty_transit->transit_rows[4].value !=
                empty_transit->transit_own_fortune ||
            !empty_transit->transit_own_fortune_available ||
            empty_transit->transit_rows[5].label != "说明" ||
            empty_transit->transit_rows[5].value !=
                "目标时刻留空，取星盘时刻" ||
            empty_transit->transit_rows[1].value !=
                empty_transit->transit_rows[0].value ||
            !contains(empty_transit->footer, "本命 TDB") ||
            !contains(empty_transit->footer, "流年 TDB") ||
            !near(empty_transit->transit_bodies[0]
                      .wheel_longitude_deg,
                  western_view->bodies[0].wheel_longitude_deg,
                  1e-9) ||
            empty_transit->transit->aspects.size() !=
                empty_transit->transit_aspects.size()) {
            std::puts("empty transit view mismatch");
            ++failures;
        } else {
            if (empty_transit->transit_own_ascendant !=
                    western_view->ascendant ||
                empty_transit->transit_own_midheaven !=
                    western_view->midheaven ||
                empty_transit->transit_rows[2].value !=
                    empty_transit->transit_own_ascendant ||
                empty_transit->transit_rows[3].value !=
                    empty_transit->transit_own_midheaven ||
                empty_transit->transit_own_aspects.size() !=
                    western_view->aspects.size()) {
                std::puts("empty transit own angles/aspects mismatch");
                ++failures;
            }
            if (!empty_transit->transit_own_aspects.empty() &&
                (!contains(empty_transit->transit_own_aspects[0].text,
                           "流") ||
                 !contains(empty_transit->transit_own_aspects[0].text,
                           "→流"))) {
                std::puts("empty transit own aspect format mismatch");
                ++failures;
            }
            for (std::size_t index = 0;
                 index < qizheng::western::kHouseCount; ++index) {
                if (empty_transit->transit_own_houses[index].value !=
                    western_view->houses[index].value) {
                    std::puts("empty transit own house mismatch");
                    ++failures;
                    break;
                }
            }
            for (std::size_t index = 0;
                 index < qizheng::western::kBodyCount; ++index) {
                if (empty_transit->transit_own_body_houses[index] !=
                    western_view->chart.bodies[index].house) {
                    std::puts("empty transit own body house mismatch");
                    ++failures;
                    break;
                }
            }
        }
        const auto transit_tt = qizheng::tt_jd_from_tdb(kJd + 10.0);
        if (!transit_tt) {
            std::puts("transit TT failed");
            ++failures;
        } else {
            const qizheng::app::WesternTargetMoment moment{
                kJd + 10.0, kJd + 10.0, *transit_tt};
            const auto transit_view =
                qizheng::app::make_western_transit_view_model(
                    provider, western_request, moment);
            if (!transit_view ||
                transit_view->transit_rows.size() != 5 ||
                transit_view->transit_rows[0].label != "本命" ||
                transit_view->transit_rows[1].label != "流年" ||
                transit_view->transit_rows[2].label != "流年上升" ||
                transit_view->transit_rows[3].label != "流年中天" ||
                transit_view->transit_rows[4].label != "流年福点" ||
                transit_view->transit_rows[4].value !=
                    transit_view->transit_own_fortune ||
                !transit_view->transit_own_fortune_available ||
                transit_view->transit_rows[0].value ==
                    transit_view->transit_rows[1].value ||
                !transit_view->transit ||
                !near(transit_view->transit_bodies[0]
                          .wheel_longitude_deg,
                      western_view->bodies[0].wheel_longitude_deg + 9.5,
                      1e-9) ||
                transit_view->transit_bodies[2].speed != "逆 0.60°/日" ||
                !transit_view->transit_bodies[2].retrograde ||
                transit_view->transit_aspects.size() !=
                    transit_view->transit->aspects.size() ||
                transit_view->transit_aspects.empty() ||
                !contains(transit_view->transit_aspects[0].text,
                          "流") ||
                !contains(transit_view->transit_aspects[0].text, "→")) {
                std::puts("explicit transit view mismatch");
                ++failures;
            } else {
                const auto own_view =
                    qizheng::app::make_western_view_model(
                        provider,
                        qizheng::western::ChartRequest{
                            moment.jd_tdb, moment.jd_ut1,
                            moment.jd_tt, western_request.location,
                            western_request.options});
                if (!own_view ||
                    transit_view->transit_own_ascendant !=
                        own_view->ascendant ||
                    transit_view->transit_own_midheaven !=
                        own_view->midheaven ||
                    transit_view->transit_own_fortune_available !=
                        own_view->fortune_available ||
                    transit_view->transit_own_fortune !=
                        own_view->fortune ||
                    transit_view->transit_rows[2].value !=
                        own_view->ascendant ||
                    transit_view->transit_rows[3].value !=
                        own_view->midheaven ||
                    transit_view->transit_own_aspects.size() !=
                        own_view->aspects.size()) {
                    std::puts("explicit transit own chart mismatch");
                    ++failures;
                } else {
                    if (!transit_view->transit_own_aspects.empty() &&
                        (!contains(transit_view->transit_own_aspects[0]
                                       .text,
                                   "流") ||
                         !contains(transit_view->transit_own_aspects[0]
                                       .text,
                                   "→流"))) {
                        std::puts(
                            "explicit transit own aspect format mismatch");
                        ++failures;
                    }
                    for (std::size_t index = 0;
                         index < qizheng::western::kHouseCount;
                         ++index) {
                        if (transit_view->transit_own_houses[index]
                                .value !=
                            own_view->houses[index].value) {
                            std::puts(
                                "explicit transit own house mismatch");
                            ++failures;
                            break;
                        }
                    }
                    for (std::size_t index = 0;
                         index < qizheng::western::kBodyCount;
                         ++index) {
                        if (transit_view->transit_own_body_houses[index] !=
                            own_view->chart.bodies[index].house) {
                            std::puts(
                                "explicit transit own body house mismatch");
                            ++failures;
                            break;
                        }
                    }
                }
            }
            const auto bad_transit =
                qizheng::app::make_western_transit_view_model(
                    provider, western_request,
                    qizheng::app::WesternTargetMoment{
                        std::nan(""), kJd, *transit_tt});
            if (bad_transit) {
                std::puts("non-finite transit moment succeeded");
                ++failures;
            }
        }
    }
    {
        const auto empty_progression =
            qizheng::app::make_western_progression_view_model(
                provider, western_request, std::nullopt);
        if (!empty_progression ||
            empty_progression->title != "推运" ||
            empty_progression->subtitle != "次限推运 · Placidus" ||
            empty_progression->progression_rows.size() != 6 ||
            empty_progression->progression_rows[0].label != "本命" ||
            empty_progression->progression_rows[1].label != "目标" ||
            empty_progression->progression_rows[2].label != "推运" ||
            empty_progression->progression_rows[3].label != "年龄" ||
            empty_progression->progression_rows[4].label != "本命福点" ||
            empty_progression->progression_rows[4].value !=
                empty_progression->progression_natal_fortune ||
            !empty_progression->progression_natal_fortune_available ||
            empty_progression->progression_rows[5].label != "说明" ||
            empty_progression->progression_rows[5].value !=
                "目标时刻留空，取星盘时刻" ||
            !near(empty_progression->chart.request.jd_tdb, kJd, 0.0) ||
            !contains(empty_progression->footer, "推运 TDB")) {
            std::puts("empty progression view mismatch");
            ++failures;
        } else {
            const auto expected_cross =
                qizheng::western::build_relationship_chart(
                    western_view->chart, western_view->chart);
            if (!expected_cross ||
                empty_progression->progression_cross_aspects.size() !=
                    expected_cross->aspects.size() ||
                empty_progression->progression_lines.size() !=
                    expected_cross->aspects.size() ||
                empty_progression->progression_cross_aspects.empty() ||
                !contains(empty_progression->progression_cross_aspects[0]
                              .text,
                          "推") ||
                !contains(empty_progression->progression_cross_aspects[0]
                              .text,
                          "→")) {
                std::puts("empty progression cross aspects mismatch");
                ++failures;
            }
            for (std::size_t index = 0;
                 index < qizheng::western::kBodyCount; ++index) {
                if (!near(empty_progression->progression_natal_bodies[index]
                              .wheel_longitude_deg,
                          western_view->bodies[index].wheel_longitude_deg,
                          1e-9)) {
                    std::puts("empty progression natal ring mismatch");
                    ++failures;
                    break;
                }
            }
        }
        const double target_jd = kJd + 30.0 * 365.2422;
        const auto target_tt = qizheng::tt_jd_from_tdb(target_jd);
        const auto target_ut1 = qizheng::ut1_jd_from_tdb(target_jd);
        if (!target_tt || !target_ut1) {
            std::puts("progression target time conversion failed");
            ++failures;
        } else {
            const qizheng::app::WesternTargetMoment moment{
                target_jd, *target_ut1, *target_tt};
            const auto progression =
                qizheng::app::make_western_progression_view_model(
                    provider, western_request, moment);
            if (!progression ||
                progression->title != "推运" ||
                progression->progression_rows.size() != 5 ||
                progression->progression_rows[3].label != "年龄" ||
                progression->progression_rows[3].value != "30.000 年" ||
                progression->progression_rows[4].label != "本命福点" ||
                progression->progression_rows[4].value !=
                    progression->progression_natal_fortune ||
                !progression->progression_natal_fortune_available ||
                !near(progression->chart.request.jd_tdb, kJd + 30.0,
                      1e-6) ||
                !near(progression->bodies[0].wheel_longitude_deg,
                      western_view->bodies[0].wheel_longitude_deg + 28.5,
                      1e-9) ||
                !contains(progression->footer, "目标 TDB") ||
                !contains(progression->footer, "推运 UT1")) {
                std::puts("explicit progression view mismatch");
                ++failures;
            } else {
                const auto expected_cross =
                    qizheng::western::build_relationship_chart(
                        progression->chart, western_view->chart);
                if (!expected_cross ||
                    progression->progression_cross_aspects.size() !=
                        expected_cross->aspects.size() ||
                    progression->progression_lines.size() !=
                        expected_cross->aspects.size() ||
                    progression->progression_cross_aspects.empty() ||
                    !contains(progression->progression_cross_aspects[0]
                                  .text,
                              "推") ||
                    !contains(progression->progression_cross_aspects[0]
                                  .text,
                              "→")) {
                    std::puts(
                        "explicit progression cross aspects mismatch");
                    ++failures;
                }
                for (std::size_t index = 0;
                     index < qizheng::western::kBodyCount; ++index) {
                    if (!near(progression->progression_natal_bodies[index]
                                  .wheel_longitude_deg,
                              western_view->bodies[index]
                                  .wheel_longitude_deg,
                              1e-9)) {
                        std::puts(
                            "explicit progression natal ring mismatch");
                        ++failures;
                        break;
                    }
                }
            }
            const auto bad_progression =
                qizheng::app::make_western_progression_view_model(
                    provider, western_request,
                    qizheng::app::WesternTargetMoment{
                        kJd - 1.0, kJd - 1.0, *jd_tt});
            if (bad_progression) {
                std::puts("target before natal progression succeeded");
                ++failures;
            }
            const double converse_target =
                kJd - 30.0 * 365.2422;
            const auto converse_tt =
                qizheng::tt_jd_from_tdb(converse_target);
            const auto converse_ut1 =
                qizheng::ut1_jd_from_tdb(converse_target);
            if (!converse_tt || !converse_ut1) {
                std::puts("converse progression time conversion failed");
                ++failures;
            } else {
                const auto converse =
                    qizheng::app::make_western_progression_view_model(
                        provider, western_request,
                        qizheng::app::WesternTargetMoment{
                            converse_target, *converse_ut1,
                            *converse_tt},
                        true);
                if (!converse ||
                    converse->progression_rows.size() != 5 ||
                    converse->progression_rows[3].label != "年龄" ||
                    converse->progression_rows[3].value !=
                        "-30.000 年（逆向）" ||
                    converse->progression_rows[4].label != "本命福点" ||
                    !converse->progression_natal_fortune_available ||
                    !near(converse->chart.request.jd_tdb,
                          kJd - 30.0, 1e-6)) {
                    std::puts("converse progression view mismatch");
                    ++failures;
                }
            }
        }
    }
    {
        const auto empty_tertiary =
            qizheng::app::
                make_western_tertiary_progression_view_model(
                    provider, western_request, std::nullopt);
        if (!empty_tertiary ||
            empty_tertiary->title != "三限推运" ||
            empty_tertiary->subtitle !=
                "三限推运 T I · Placidus" ||
            empty_tertiary->progression_rows.size() != 6 ||
            empty_tertiary->progression_rows[0].label !=
                "本命" ||
            empty_tertiary->progression_rows[1].label !=
                "目标" ||
            empty_tertiary->progression_rows[2].label !=
                "推运" ||
            empty_tertiary->progression_rows[3].label !=
                "月数" ||
            empty_tertiary->progression_rows[3].value !=
                "0.000 月" ||
            empty_tertiary->progression_rows[4].label !=
                "本命福点" ||
            empty_tertiary->progression_rows[4].value !=
                empty_tertiary
                    ->progression_natal_fortune ||
            !empty_tertiary
                 ->progression_natal_fortune_available ||
            empty_tertiary->progression_rows[5].label !=
                "说明" ||
            empty_tertiary->progression_rows[5].value !=
                "目标时刻留空，取星盘时刻" ||
            !near(empty_tertiary->chart.request.jd_tdb,
                  kJd, 0.0) ||
            !contains(empty_tertiary->footer, "推运 TDB")) {
            std::puts("empty tertiary progression view mismatch");
            ++failures;
        } else {
            const auto expected_cross =
                qizheng::western::build_relationship_chart(
                    western_view->chart, western_view->chart);
            if (!expected_cross ||
                empty_tertiary
                        ->progression_cross_aspects.size() !=
                    expected_cross->aspects.size() ||
                empty_tertiary->progression_lines.size() !=
                    expected_cross->aspects.size() ||
                empty_tertiary
                    ->progression_cross_aspects.empty() ||
                !contains(empty_tertiary
                              ->progression_cross_aspects[0]
                              .text,
                          "三") ||
                !contains(empty_tertiary
                              ->progression_cross_aspects[0]
                              .text,
                          "→")) {
                std::puts(
                    "empty tertiary progression cross aspects "
                    "mismatch");
                ++failures;
            }
            for (std::size_t index = 0;
                 index < qizheng::western::kBodyCount;
                 ++index) {
                if (!near(
                        empty_tertiary
                            ->progression_natal_bodies[index]
                            .wheel_longitude_deg,
                        western_view->bodies[index]
                            .wheel_longitude_deg,
                        1e-9)) {
                    std::puts(
                        "empty tertiary progression natal ring "
                        "mismatch");
                    ++failures;
                    break;
                }
            }
        }
        const double target_jd =
            kJd + 30.0 * 365.2422;
        const auto target_tt =
            qizheng::tt_jd_from_tdb(target_jd);
        const auto target_ut1 =
            qizheng::ut1_jd_from_tdb(target_jd);
        const auto expected_moment =
            qizheng::western::tertiary_progression_moment(
                kJd, target_jd);
        if (!target_tt || !target_ut1 ||
            !expected_moment) {
            std::puts(
                "tertiary progression target time conversion "
                "failed");
            ++failures;
        } else {
            const qizheng::app::WesternTargetMoment moment{
                target_jd, *target_ut1, *target_tt};
            const auto tertiary =
                qizheng::app::
                    make_western_tertiary_progression_view_model(
                        provider, western_request, moment);
            if (!tertiary ||
                tertiary->title != "三限推运" ||
                tertiary->progression_rows.size() != 5 ||
                tertiary->progression_rows[3].label !=
                    "月数" ||
                !contains(
                    tertiary->progression_rows[3].value,
                    " 月") ||
                contains(
                    tertiary->progression_rows[3].value,
                    "逆向") ||
                tertiary->progression_rows[4].label !=
                    "本命福点" ||
                !tertiary
                     ->progression_natal_fortune_available ||
                !near(
                    tertiary->chart.request.jd_tdb,
                    expected_moment
                        ->progressed_jd_tdb,
                    1e-6) ||
                !contains(tertiary->footer, "目标 TDB") ||
                !contains(tertiary->footer, "推运 UT1")) {
                std::puts(
                    "explicit tertiary progression view "
                    "mismatch");
                ++failures;
            } else {
                const auto expected_cross =
                    qizheng::western::
                        build_relationship_chart(
                            tertiary->chart,
                            western_view->chart);
                if (!expected_cross ||
                    tertiary
                            ->progression_cross_aspects.size() !=
                        expected_cross->aspects.size() ||
                    tertiary->progression_lines.size() !=
                        expected_cross->aspects.size() ||
                    !contains(
                        tertiary
                            ->progression_cross_aspects[0]
                            .text,
                        "三")) {
                    std::puts(
                        "explicit tertiary progression cross "
                        "aspects mismatch");
                    ++failures;
                }
            }
            const auto bad_tertiary =
                qizheng::app::
                    make_western_tertiary_progression_view_model(
                        provider, western_request,
                        qizheng::app::WesternTargetMoment{
                            kJd - 1.0, kJd - 1.0,
                            *jd_tt});
            if (bad_tertiary) {
                std::puts(
                    "target before natal tertiary progression "
                    "succeeded");
                ++failures;
            }
            const double converse_target =
                kJd - 30.0 * 365.2422;
            const auto converse_tt =
                qizheng::tt_jd_from_tdb(converse_target);
            const auto converse_ut1 =
                qizheng::ut1_jd_from_tdb(converse_target);
            qizheng::western::TertiaryProgressionOptions
                converse_options;
            converse_options.allow_converse = true;
            const auto converse_moment =
                qizheng::western::
                    tertiary_progression_moment(
                        kJd, converse_target,
                        converse_options);
            if (!converse_tt || !converse_ut1 ||
                !converse_moment) {
                std::puts(
                    "tertiary progression converse time "
                    "conversion failed");
                ++failures;
            } else {
                const auto converse =
                    qizheng::app::
                        make_western_tertiary_progression_view_model(
                            provider, western_request,
                            qizheng::app::
                                WesternTargetMoment{
                                    converse_target,
                                    *converse_ut1,
                                    *converse_tt},
                            true);
                if (!converse ||
                    converse->progression_rows.size() != 5 ||
                    converse->progression_rows[3].label !=
                        "月数" ||
                    !contains(
                        converse->progression_rows[3].value,
                        "月（逆向）") ||
                    !near(
                        converse->chart.request.jd_tdb,
                        converse_moment
                            ->progressed_jd_tdb,
                        1e-6)) {
                    std::puts(
                        "converse tertiary progression view "
                        "mismatch");
                    ++failures;
                }
            }
        }
    }
    {
        const auto empty_tertiary_ii =
            qizheng::app::
                make_western_tertiary_ii_progression_view_model(
                    provider, western_request, std::nullopt);
        if (!empty_tertiary_ii ||
            empty_tertiary_ii->title != "三限推运" ||
            empty_tertiary_ii->subtitle !=
                "三限推运 T II/minor · Placidus" ||
            empty_tertiary_ii->progression_rows.size() != 6 ||
            empty_tertiary_ii->progression_rows[3].label !=
                "年数" ||
            empty_tertiary_ii->progression_rows[3].value !=
                "0.000 年" ||
            empty_tertiary_ii->progression_rows[4].label !=
                "本命福点" ||
            empty_tertiary_ii->progression_rows[5].label !=
                "说明" ||
            empty_tertiary_ii->progression_rows[5].value !=
                "目标时刻留空，取星盘时刻" ||
            !near(empty_tertiary_ii->chart.request.jd_tdb,
                  kJd, 0.0) ||
            !contains(empty_tertiary_ii->footer, "推运 TDB")) {
            std::puts(
                "empty tertiary ii progression view mismatch");
            ++failures;
        }
        const double target_jd =
            kJd + 30.0 * 365.2422;
        const auto target_tt =
            qizheng::tt_jd_from_tdb(target_jd);
        const auto target_ut1 =
            qizheng::ut1_jd_from_tdb(target_jd);
        const auto expected_moment =
            qizheng::western::
                tertiary_ii_progression_moment(
                    kJd, target_jd);
        if (!target_tt || !target_ut1 || !expected_moment) {
            std::puts(
                "tertiary ii target time conversion failed");
            ++failures;
        } else {
            const qizheng::app::WesternTargetMoment moment{
                target_jd, *target_ut1, *target_tt};
            const auto tertiary =
                qizheng::app::
                    make_western_tertiary_ii_progression_view_model(
                        provider, western_request, moment);
            if (!tertiary ||
                tertiary->title != "三限推运" ||
                tertiary->subtitle !=
                    "三限推运 T II/minor · Placidus" ||
                tertiary->progression_rows.size() != 5 ||
                tertiary->progression_rows[3].label !=
                    "年数" ||
                tertiary->progression_rows[3].value !=
                    "30.000 年" ||
                !near(
                    tertiary->chart.request.jd_tdb,
                    expected_moment
                        ->progressed_jd_tdb,
                    1e-6) ||
                !contains(tertiary->footer, "目标 TDB") ||
                !contains(tertiary->footer, "推运 UT1")) {
                std::puts(
                    "explicit tertiary ii progression view mismatch");
                ++failures;
            } else {
                const auto expected_cross =
                    qizheng::western::
                        build_relationship_chart(
                            tertiary->chart,
                            western_view->chart);
                if (!expected_cross ||
                    tertiary
                            ->progression_cross_aspects.size() !=
                        expected_cross->aspects.size() ||
                    tertiary->progression_lines.size() !=
                        expected_cross->aspects.size() ||
                    !contains(
                        tertiary
                            ->progression_cross_aspects[0]
                            .text,
                        "三")) {
                    std::puts(
                        "explicit tertiary ii progression cross aspects mismatch");
                    ++failures;
                }
            }
            const auto bad_tertiary =
                qizheng::app::
                    make_western_tertiary_ii_progression_view_model(
                        provider, western_request,
                        qizheng::app::WesternTargetMoment{
                            kJd - 1.0, kJd - 1.0,
                            *jd_tt});
            if (bad_tertiary) {
                std::puts(
                    "target before natal tertiary ii progression succeeded");
                ++failures;
            }
            const double converse_target =
                kJd - 30.0 * 365.2422;
            const auto converse_tt =
                qizheng::tt_jd_from_tdb(converse_target);
            const auto converse_ut1 =
                qizheng::ut1_jd_from_tdb(converse_target);
            qizheng::western::TertiaryIIProgressionOptions
                converse_options;
            converse_options.allow_converse = true;
            const auto converse_moment =
                qizheng::western::
                    tertiary_ii_progression_moment(
                        kJd, converse_target,
                        converse_options);
            if (!converse_tt || !converse_ut1 ||
                !converse_moment) {
                std::puts(
                    "tertiary ii converse time conversion failed");
                ++failures;
            } else {
                const auto converse =
                    qizheng::app::
                        make_western_tertiary_ii_progression_view_model(
                            provider, western_request,
                            qizheng::app::
                                WesternTargetMoment{
                                    converse_target,
                                    *converse_ut1,
                                    *converse_tt},
                            true);
                if (!converse ||
                    converse->progression_rows.size() != 5 ||
                    converse->progression_rows[3].label !=
                        "年数" ||
                    !contains(
                        converse->progression_rows[3]
                            .value,
                        "年（逆向）") ||
                    !near(
                        converse->chart.request.jd_tdb,
                        converse_moment
                            ->progressed_jd_tdb,
                        1e-6)) {
                    std::puts(
                        "converse tertiary ii progression view mismatch");
                    ++failures;
                }
            }
        }
    }
    {
        const auto empty_mundane =
            qizheng::app::
                make_western_mundane_chart_view_model(
                    provider, western_request, std::nullopt);
        if (!empty_mundane ||
            empty_mundane->title != "天象单盘" ||
            empty_mundane->subtitle != "天象单盘 · Placidus" ||
            !near(empty_mundane->chart.request.jd_tdb,
                  kJd, 0.0) ||
            empty_mundane->chart.request.location
                    .latitude_deg !=
                western_request.location.latitude_deg ||
            empty_mundane->chart.angles.ascendant_deg !=
                western_view->chart.angles.ascendant_deg ||
            empty_mundane->bodies[0].sign_degree !=
                western_view->bodies[0].sign_degree ||
            empty_mundane->aspects.size() !=
                western_view->aspects.size() ||
            empty_mundane->aspects[0].text !=
                western_view->aspects[0].text) {
            std::puts(
                "empty mundane chart view mismatch");
            ++failures;
        }
        const double target_jd = kJd + 40.0;
        const auto target_tt =
            qizheng::tt_jd_from_tdb(target_jd);
        const auto target_ut1 =
            qizheng::ut1_jd_from_tdb(target_jd);
        if (!target_tt || !target_ut1) {
            std::puts(
                "mundane chart target time conversion failed");
            ++failures;
        } else {
            const qizheng::app::WesternTargetMoment moment{
                target_jd, *target_ut1, *target_tt};
            const auto mundane =
                qizheng::app::
                    make_western_mundane_chart_view_model(
                        provider, western_request, moment);
            const auto direct =
                qizheng::app::make_western_view_model(
                    provider,
                    qizheng::western::ChartRequest{
                        target_jd, *target_ut1,
                        *target_tt,
                        western_request.location,
                        western_request.options});
            if (!mundane || !direct ||
                mundane->title != "天象单盘" ||
                mundane->subtitle != "天象单盘 · Placidus" ||
                !near(mundane->chart.request.jd_tdb,
                      target_jd, 0.0) ||
                mundane->chart.bodies[0]
                        .ecliptic.longitude_deg !=
                    direct->chart.bodies[0]
                        .ecliptic.longitude_deg ||
                mundane->chart.angles.ascendant_deg !=
                    direct->chart.angles.ascendant_deg ||
                mundane->aspects.size() !=
                    direct->aspects.size()) {
                std::puts(
                    "explicit mundane chart view mismatch");
                ++failures;
            }
        }
        if (qizheng::app::
                make_western_mundane_chart_view_model(
                    provider, western_request,
                    qizheng::app::WesternTargetMoment{
                        std::nan(""), kJd, *jd_tt})) {
            std::puts(
                "mundane chart view accepted non-finite target");
            ++failures;
        }
    }
    {
        const auto empty_solar_arc =
            qizheng::app::make_western_solar_arc_view_model(
                provider, western_request, std::nullopt);
        const auto domain_zero =
            qizheng::western::build_solar_arc_chart(
                provider, western_view->chart, kJd);
        if (!empty_solar_arc || !domain_zero ||
            empty_solar_arc->title != "太阳弧角" ||
            empty_solar_arc->subtitle !=
                "太阳弧方向 · Placidus" ||
            empty_solar_arc->solar_arc_rows.size() != 6 ||
            empty_solar_arc->solar_arc_rows[0].label != "本命" ||
            empty_solar_arc->solar_arc_rows[1].label != "目标" ||
            empty_solar_arc->solar_arc_rows[2].label != "推进" ||
            empty_solar_arc->solar_arc_rows[3].label != "年龄" ||
            empty_solar_arc->solar_arc_rows[4].label != "太阳弧" ||
            empty_solar_arc->solar_arc_rows[5].label != "说明" ||
            empty_solar_arc->solar_arc_rows[4].value != "0.000°" ||
            empty_solar_arc->solar_arc_rows[5].value !=
                "目标时刻留空，取星盘时刻" ||
            !near(empty_solar_arc->solar_arc_deg, 0.0, 0.0) ||
            !near(empty_solar_arc->chart.request.jd_tdb, kJd, 0.0) ||
            !near(empty_solar_arc->solar_arc_bodies[0]
                      .wheel_longitude_deg,
                  western_view->bodies[0].wheel_longitude_deg, 1e-9) ||
            empty_solar_arc->solar_arc_bodies[0].speed != "—" ||
            empty_solar_arc->solar_arc_aspects.size() !=
                domain_zero->aspects.size() ||
            empty_solar_arc->solar_arc_lines.size() !=
                domain_zero->aspects.size() ||
            !contains(empty_solar_arc->footer, "推进 TDB") ||
            !contains(empty_solar_arc->footer, "推进 UT1")) {
            std::puts("empty solar arc view mismatch");
            ++failures;
        }
        const double target_jd = kJd + 30.0 * 365.2422;
        const auto target_tt = qizheng::tt_jd_from_tdb(target_jd);
        const auto target_ut1 = qizheng::ut1_jd_from_tdb(target_jd);
        if (!target_tt || !target_ut1) {
            std::puts("solar arc target time conversion failed");
            ++failures;
        } else {
            const qizheng::app::WesternTargetMoment moment{
                target_jd, *target_ut1, *target_tt};
            const auto solar_arc =
                qizheng::app::make_western_solar_arc_view_model(
                    provider, western_request, moment);
            const auto expected =
                qizheng::western::build_solar_arc_chart(
                    provider, western_view->chart, target_jd);
            if (!solar_arc || !expected ||
                solar_arc->title != "太阳弧角" ||
                solar_arc->subtitle != "太阳弧方向 · Placidus" ||
                solar_arc->solar_arc_rows.size() != 5 ||
                solar_arc->solar_arc_rows[3].value != "30.000 年" ||
                solar_arc->solar_arc_rows[4].value != "28.500°" ||
                !near(solar_arc->solar_arc_deg, 28.5, 1e-9) ||
                solar_arc->solar_arc_bodies[0].speed != "—" ||
                !contains(solar_arc->solar_arc_aspects[0].text,
                          "弧") ||
                !contains(solar_arc->solar_arc_aspects[0].text,
                          "→") ||
                solar_arc->solar_arc_aspects.size() !=
                    expected->aspects.size() ||
                solar_arc->solar_arc_lines.size() !=
                    expected->aspects.size() ||
                !contains(solar_arc->footer, "目标 TDB") ||
                !contains(solar_arc->footer, "推进 UT1")) {
                std::puts("explicit solar arc view mismatch");
                ++failures;
            } else {
                bool bodies_ok = true;
                for (std::size_t index = 0;
                     index < qizheng::western::kBodyCount;
                     ++index) {
                    const auto expected_house =
                        qizheng::western::house_of_longitude(
                            western_view->chart.houses,
                            expected->bodies[index].longitude_deg);
                    if (!expected_house ||
                        !near(solar_arc->solar_arc_bodies[index]
                                  .wheel_longitude_deg,
                              expected->bodies[index].longitude_deg,
                              1e-9) ||
                        std::abs(std::remainder(
                                     solar_arc->solar_arc_bodies[index]
                                             .wheel_longitude_deg -
                                         (western_view->bodies[index]
                                                  .wheel_longitude_deg +
                                          28.5),
                                     360.0)) > 1e-9 ||
                        solar_arc->solar_arc_bodies[index].house !=
                            std::to_string(*expected_house) + "宫") {
                        bodies_ok = false;
                    }
                }
                if (!bodies_ok) {
                    std::puts("solar arc view bodies mismatch");
                    ++failures;
                }
            }
            const auto bad_solar_arc =
                qizheng::app::make_western_solar_arc_view_model(
                    provider, western_request,
                    qizheng::app::WesternTargetMoment{
                        kJd - 1.0, kJd - 1.0, *jd_tt});
            const auto nan_solar_arc =
                qizheng::app::make_western_solar_arc_view_model(
                    provider, western_request,
                    qizheng::app::WesternTargetMoment{
                        std::nan(""), kJd, *jd_tt});
            if (bad_solar_arc || nan_solar_arc) {
                std::puts("invalid solar arc target succeeded");
                ++failures;
            }
        }
    }
    {
        const double partner_jd = kJd + 10.0;
        const auto partner_tt = qizheng::tt_jd_from_tdb(partner_jd);
        if (!partner_tt) {
            std::puts("composite partner TT conversion failed");
            ++failures;
        } else {
            const qizheng::GeoLocation shanghai{31.2304,
                                                 121.4737};
            const qizheng::western::ChartRequest partner_request{
                partner_jd, partner_jd, *partner_tt, shanghai};
            const auto base_chart =
                qizheng::western::build_chart(provider,
                                              western_request);
            const auto partner_chart =
                qizheng::western::build_chart(provider,
                                              partner_request);
            const auto expected = base_chart && partner_chart
                                      ? qizheng::western::
                                            build_composite_chart(
                                                *base_chart,
                                                *partner_chart)
                                      : std::expected<
                                            qizheng::western::
                                                CompositeChart,
                                            std::string>(
                                            std::unexpected(
                                                "chart build failed"));
            const auto composite =
                qizheng::app::make_western_composite_view_model(
                    provider, western_request, partner_request);
            if (!expected) {
                std::puts("composite expectation failed");
                ++failures;
            } else if (!composite) {
                std::fprintf(stderr, "composite view: %s\n",
                             composite.error().c_str());
                ++failures;
            } else {
                bool ok = composite->title == "组合盘" &&
                          composite->subtitle ==
                              "组合中点盘 · Placidus" &&
                          !composite->composite_reference_place &&
                          composite->composite_reference_location_text
                              .empty() &&
                          composite->composite_rows.size() == 5 &&
                          composite->composite_rows[0].label ==
                              "第一盘" &&
                          composite->composite_rows[1].label ==
                              "第二盘" &&
                          composite->composite_rows[2].label ==
                              "地点一" &&
                          composite->composite_rows[3].label ==
                              "地点二" &&
                          composite->composite_rows[4].label ==
                              "说明" &&
                          composite->composite_rows[4].value ==
                              "中点合成 · 不合成速度" &&
                          contains(composite->footer,
                                   "第一盘 TDB") &&
                          contains(composite->footer,
                                   "第二盘 TDB") &&
                          composite->aspects.size() ==
                              expected->aspects.size() &&
                          composite->bodies[0].speed == "—" &&
                          !composite->bodies[0].retrograde &&
                          near(composite->bodies[0]
                                       .wheel_longitude_deg,
                               expected->bodies[0].longitude_deg,
                               1e-9) &&
                          near(composite->chart.angles
                                       .ascendant_deg,
                               expected->angles.ascendant_deg,
                               1e-9) &&
                          near(composite->chart.houses
                                       .cusp_longitudes_deg[9],
                               expected->houses
                                       .cusp_longitudes_deg[9],
                               1e-9);
                for (std::size_t index = 0; index <
                     qizheng::western::kBodyCount; ++index) {
                    if (!near(composite->bodies[index]
                                      .wheel_longitude_deg,
                              expected->bodies[index]
                                  .longitude_deg,
                              1e-9) ||
                        composite->bodies[index].speed != "—") {
                        ok = false;
                    }
                }
                if (!ok) {
                    std::puts("composite view mismatch");
                    ++failures;
                }
            }
            auto bad_partner = partner_request;
            bad_partner.location.latitude_deg = 90.0;
            const auto bad_composite =
                qizheng::app::make_western_composite_view_model(
                    provider, western_request, bad_partner);
            if (bad_composite) {
                std::puts("invalid composite partner succeeded");
                ++failures;
            }
            qizheng::western::CompositeOptions reference_options;
            reference_options.reference_place =
                qizheng::western::CompositeReferencePlace{
                    qizheng::GeoLocation{22.3193, 114.1694},
                    qizheng::western::HouseSystem::Placidus};
            const auto expected_reference =
                base_chart && partner_chart
                    ? qizheng::western::build_composite_chart(
                          *base_chart, *partner_chart,
                          reference_options)
                    : std::expected<qizheng::western::CompositeChart,
                                    std::string>(
                          std::unexpected("chart build failed"));
            const auto reference_view =
                qizheng::app::make_western_composite_view_model(
                    provider, western_request, partner_request,
                    reference_options);
            if (!expected_reference) {
                std::puts("composite reference expectation failed");
                ++failures;
            } else if (!reference_view) {
                std::fprintf(stderr, "composite reference view: %s\n",
                             reference_view.error().c_str());
                ++failures;
            } else {
                bool ok = reference_view->composite_reference_place &&
                          reference_view->subtitle ==
                              "组合中点盘 · 参考地点宫头 · Placidus" &&
                          reference_view->composite_reference_location_text ==
                              "22.32°,114.17°" &&
                          reference_view->composite_rows.size() == 5 &&
                          reference_view->composite_rows[4].value ==
                              "参考地点 22.32°,114.17°" &&
                          near(reference_view->chart.angles
                                       .ascendant_deg,
                               expected_reference->angles.ascendant_deg,
                               1e-9) &&
                          near(reference_view->chart.angles.midheaven_deg,
                               expected_reference->angles.midheaven_deg,
                               1e-9);
                for (std::size_t index = 0;
                     index < qizheng::western::kHouseCount; ++index) {
                    if (!near(reference_view->chart.houses
                                      .cusp_longitudes_deg[index],
                              expected_reference->houses
                                  .cusp_longitudes_deg[index],
                              1e-9)) {
                        ok = false;
                    }
                }
                for (std::size_t index = 0;
                     index < qizheng::western::kBodyCount; ++index) {
                    if (!near(reference_view->bodies[index]
                                      .wheel_longitude_deg,
                              expected_reference->bodies[index]
                                  .longitude_deg,
                              1e-9)) {
                        ok = false;
                    }
                }
                ok = ok &&
                     reference_view->aspects.size() ==
                         expected_reference->aspects.size();
                if (!ok) {
                    std::puts("composite reference view mismatch");
                    ++failures;
                }
            }
            qizheng::western::CompositeOptions bad_reference_options;
            bad_reference_options.reference_place =
                qizheng::western::CompositeReferencePlace{
                    qizheng::GeoLocation{89.0, 0.0},
                    qizheng::western::HouseSystem::Placidus};
            if (qizheng::app::make_western_composite_view_model(
                    provider, western_request, partner_request,
                    bad_reference_options)) {
                std::puts("invalid composite reference place succeeded");
                ++failures;
            }
        }
    }
    {
        const double partner_jd = kJd + 10.0;
        const auto partner_tt = qizheng::tt_jd_from_tdb(partner_jd);
        if (!partner_tt) {
            std::puts("relationship partner TT conversion failed");
            ++failures;
        } else {
            const qizheng::GeoLocation shanghai{31.2304,
                                                 121.4737};
            const qizheng::western::ChartRequest partner_request{
                partner_jd, partner_jd, *partner_tt, shanghai};
            const auto base_chart =
                qizheng::western::build_chart(provider,
                                              western_request);
            const auto partner_chart =
                qizheng::western::build_chart(provider,
                                              partner_request);
            const auto partner_view =
                qizheng::app::make_western_view_model(
                    provider, partner_request);
            const auto expected =
                base_chart && partner_chart
                    ? qizheng::western::build_relationship_chart(
                          *base_chart, *partner_chart)
                    : std::expected<
                          qizheng::western::RelationshipChart,
                          std::string>(std::unexpected(
                          std::string("chart build failed")));
            const auto relationship =
                qizheng::app::make_western_relationship_view_model(
                    provider, western_request, partner_request);
            if (!expected) {
                std::puts("relationship expectation failed");
                ++failures;
            } else if (!relationship || !partner_view) {
                std::fprintf(stderr, "relationship view: %s\n",
                             relationship
                                 ? "partner view failed"
                                 : relationship.error().c_str());
                ++failures;
            } else {
                bool ok =
                    relationship->title == "关系盘" &&
                    relationship->subtitle ==
                        "跨盘关系 · Placidus" &&
                    relationship->relationship_rows.size() == 5 &&
                    relationship->relationship_rows[0].label ==
                        "第一盘" &&
                    relationship->relationship_rows[1].label ==
                        "第二盘" &&
                    relationship->relationship_rows[2].label ==
                        "地点一" &&
                    relationship->relationship_rows[3].label ==
                        "地点二" &&
                    relationship->relationship_rows[4].label ==
                        "说明" &&
                    relationship->relationship_rows[4].value ==
                        "跨盘相位与互落宫位" &&
                    contains(relationship->footer, "第一盘 TDB") &&
                    contains(relationship->footer, "第二盘 TDB") &&
                    relationship->relationship_table.size() ==
                        qizheng::western::kBodyCount &&
                    relationship->relationship_filter_label.empty() &&
                    relationship->relationship_aspects.size() ==
                        expected->aspects.size() &&
                    relationship->relationship_lines.size() ==
                        expected->aspects.size() &&
                    relationship->relationship_table[0].body ==
                        qizheng::Body::Sun &&
                    relationship->relationship_table[0].name ==
                        "日" &&
                    relationship->relationship_table[0].base_text ==
                        western_view->bodies[0].sign_degree + " " +
                            std::to_string(
                                expected->base_bodies[0]
                                    .other_house) +
                            "宫" &&
                    relationship->relationship_table[0]
                            .partner_text ==
                        partner_view->bodies[0].sign_degree + " " +
                            std::to_string(
                                expected->partner_bodies[0]
                                    .other_house) +
                            "宫" &&
                    relationship->relationship_partner_ascendant ==
                        partner_view->ascendant &&
                    relationship->relationship_partner_midheaven ==
                        partner_view->midheaven &&
                    relationship->fortune_available &&
                    relationship->relationship_partner_fortune_available &&
                    relationship->relationship_partner_fortune ==
                        partner_view->fortune &&
                    near(relationship->relationship_partner_fortune_longitude_deg,
                         partner_view->fortune_longitude_deg, 1e-12);
                for (std::size_t index = 0; index <
                     qizheng::western::kHouseCount; ++index) {
                    if (relationship->relationship_partner_houses[index]
                                .label !=
                            partner_view->houses[index].label ||
                        relationship->relationship_partner_houses[index]
                                .value !=
                            partner_view->houses[index].value ||
                        !near(relationship->relationship_partner_cusps_deg
                                      [index],
                              partner_chart->houses
                                  .cusp_longitudes_deg[index],
                              0.0)) {
                        ok = false;
                    }
                }
                for (std::size_t index = 0; index <
                     qizheng::western::kBodyCount; ++index) {
                    if (!near(
                            relationship->relationship_bodies[index]
                                .wheel_longitude_deg,
                            expected->partner_bodies[index]
                                .ecliptic.longitude_deg,
                            1e-9) ||
                        relationship->relationship_bodies[index]
                                .house !=
                            std::to_string(
                                expected->partner_bodies[index]
                                    .other_house) +
                                "宫") {
                        ok = false;
                    }
                }
                if (!ok) {
                    std::puts("relationship view mismatch");
                    ++failures;
                }
                const auto filter_accepts =
                    [](const qizheng::western::RelationshipAspect&
                           aspect,
                       const qizheng::app::RelationshipFilter& filter) {
                        const bool hard =
                            aspect.kind ==
                                qizheng::western::AspectKind::
                                    Conjunction ||
                            aspect.kind ==
                                qizheng::western::AspectKind::
                                    Opposition ||
                            aspect.kind ==
                                qizheng::western::AspectKind::Square;
                        const bool soft =
                            aspect.kind ==
                                qizheng::western::AspectKind::Sextile ||
                            aspect.kind ==
                                qizheng::western::AspectKind::Trine;
                        if (filter.aspect_group ==
                                qizheng::app::
                                    RelationshipAspectGroup::Hard &&
                            !hard) {
                            return false;
                        }
                        if (filter.aspect_group ==
                                qizheng::app::
                                    RelationshipAspectGroup::Soft &&
                            !soft) {
                            return false;
                        }
                        if (filter.body &&
                            aspect.base_body != *filter.body &&
                            aspect.partner_body != *filter.body) {
                            return false;
                        }
                        return true;
                    };
                const auto count_matching =
                    [&](const qizheng::app::RelationshipFilter&
                            filter) {
                        std::size_t count = 0;
                        for (const auto& aspect : expected->aspects) {
                            if (filter_accepts(aspect, filter)) {
                                ++count;
                            }
                        }
                        return count;
                    };
                struct RelationshipFilterCase {
                    qizheng::app::RelationshipFilter filter;
                    std::string_view label;
                };
                const std::array<RelationshipFilterCase, 4>
                    filter_cases = {{
                        {qizheng::app::RelationshipFilter{
                             qizheng::app::
                                 RelationshipAspectGroup::Hard,
                             std::nullopt},
                         "合冲刑"},
                        {qizheng::app::RelationshipFilter{
                             qizheng::app::
                                 RelationshipAspectGroup::Soft,
                             std::nullopt},
                         "六合拱"},
                        {qizheng::app::RelationshipFilter{
                             qizheng::app::
                                 RelationshipAspectGroup::All,
                             qizheng::Body::Sun},
                         "日"},
                        {qizheng::app::RelationshipFilter{
                             qizheng::app::
                                 RelationshipAspectGroup::Hard,
                             qizheng::Body::Moon},
                         "合冲刑 · 月"},
                    }};
                for (const auto& item : filter_cases) {
                    const auto filtered =
                        qizheng::app::
                            make_western_relationship_view_model(
                                provider, western_request,
                                partner_request, item.filter);
                    if (!filtered) {
                        std::puts(
                            "relationship filter view failed");
                        ++failures;
                        continue;
                    }
                    const std::size_t expected_count =
                        count_matching(item.filter);
                    bool filter_ok =
                        filtered->relationship_filter_label ==
                            item.label &&
                        filtered->relationship_aspects.size() ==
                            expected_count &&
                        filtered->relationship_lines.size() ==
                            expected_count &&
                        filtered->relationship_table.size() ==
                            qizheng::western::kBodyCount &&
                        filtered->relationship_rows.size() == 5 &&
                        filtered->relationship_partner_ascendant ==
                            relationship
                                ->relationship_partner_ascendant &&
                        filtered->relationship_partner_midheaven ==
                            relationship
                                ->relationship_partner_midheaven;
                    for (const auto& line :
                         filtered->relationship_lines) {
                        if (item.filter.body &&
                            line.base_body !=
                                *item.filter.body &&
                            line.partner_body !=
                                *item.filter.body) {
                            filter_ok = false;
                        }
                        if (item.filter.aspect_group ==
                                qizheng::app::
                                    RelationshipAspectGroup::Hard &&
                            line.kind !=
                                qizheng::western::AspectKind::
                                    Conjunction &&
                            line.kind !=
                                qizheng::western::AspectKind::
                                    Opposition &&
                            line.kind !=
                                qizheng::western::AspectKind::Square) {
                            filter_ok = false;
                        }
                        if (item.filter.aspect_group ==
                                qizheng::app::
                                    RelationshipAspectGroup::Soft &&
                            line.kind !=
                                qizheng::western::AspectKind::Sextile &&
                            line.kind !=
                                qizheng::western::AspectKind::Trine) {
                            filter_ok = false;
                        }
                    }
                    if (!filter_ok) {
                        std::puts(
                            "relationship filter mismatch");
                        ++failures;
                    }
                }
            }
            auto bad_partner = partner_request;
            bad_partner.location.latitude_deg = 90.0;
            const auto bad_relationship =
                qizheng::app::make_western_relationship_view_model(
                    provider, western_request, bad_partner);
            if (bad_relationship) {
                std::puts("invalid relationship partner succeeded");
                ++failures;
            }
        }
    }
    {
        const double partner_jd = kJd + 10.0;
        const auto partner_tt = qizheng::tt_jd_from_tdb(partner_jd);
        if (!partner_tt) {
            std::puts("comparison partner TT conversion failed");
            ++failures;
        } else {
            const qizheng::GeoLocation shanghai{31.2304,
                                                 121.4737};
            const qizheng::western::ChartRequest partner_request{
                partner_jd, partner_jd, *partner_tt, shanghai};
            const auto partner_view =
                qizheng::app::make_western_view_model(
                    provider, partner_request);
            const auto comparison =
                qizheng::app::make_western_comparison_view_model(
                    provider, western_request, partner_request);
            if (!partner_view || !comparison) {
                std::fprintf(
                    stderr, "comparison view: %s\n",
                    comparison ? "partner view failed"
                               : comparison.error().c_str());
                ++failures;
            } else {
                bool ok =
                    comparison->first.title == "西洋占星" &&
                    comparison->second.title == "西洋占星" &&
                    comparison->first.bodies[0].name == "太阳" &&
                    comparison->second.bodies[0].name == "太阳" &&
                    comparison->first.aspects.size() ==
                        western_view->aspects.size() &&
                    comparison->second.aspects.size() ==
                        partner_view->aspects.size() &&
                    comparison->rows.size() == 4 &&
                    comparison->rows[0].label == "第一盘时间" &&
                    comparison->rows[1].label == "第一盘角度" &&
                    comparison->rows[2].label == "第二盘时间" &&
                    comparison->rows[3].label == "第二盘角度" &&
                    contains(comparison->rows[0].value, "UT1 ") &&
                    contains(comparison->rows[0].value,
                             western_view->location_subtitle) &&
                    contains(comparison->rows[1].value,
                             western_view->ascendant) &&
                    contains(comparison->rows[1].value,
                             western_view->midheaven) &&
                    contains(comparison->rows[2].value, "UT1 ") &&
                    contains(comparison->rows[2].value,
                             partner_view->location_subtitle) &&
                    contains(comparison->rows[3].value,
                             partner_view->ascendant) &&
                    contains(comparison->rows[3].value,
                             partner_view->midheaven) &&
                    comparison->footer ==
                        "比较盘 · 两盘独立宫位与相位";
                for (std::size_t index = 0;
                     index < qizheng::western::kBodyCount; ++index) {
                    if (comparison->first.bodies[index].sign_degree !=
                            western_view->bodies[index].sign_degree ||
                        comparison->first.bodies[index].house !=
                            western_view->bodies[index].house ||
                        comparison->second.bodies[index].sign_degree !=
                            partner_view->bodies[index].sign_degree ||
                        comparison->second.bodies[index].house !=
                            partner_view->bodies[index].house) {
                        ok = false;
                    }
                }
                for (std::size_t index = 0;
                     index < comparison->first.aspects.size() &&
                     index < western_view->aspects.size();
                     ++index) {
                    if (comparison->first.aspects[index].text !=
                        western_view->aspects[index].text) {
                        ok = false;
                    }
                }
                for (std::size_t index = 0;
                     index < comparison->second.aspects.size() &&
                     index < partner_view->aspects.size();
                     ++index) {
                    if (comparison->second.aspects[index].text !=
                        partner_view->aspects[index].text) {
                        ok = false;
                    }
                }
                if (!ok) {
                    std::puts("comparison view mismatch");
                    ++failures;
                }
            }
            auto bad_partner = partner_request;
            bad_partner.location.latitude_deg = 90.0;
            if (qizheng::app::make_western_comparison_view_model(
                    provider, western_request, bad_partner)) {
                std::puts("invalid comparison partner succeeded");
                ++failures;
            }
        }
    }

    {
        const double partner_jd = kJd + 10.0;
        const auto partner_tt = qizheng::tt_jd_from_tdb(partner_jd);
        if (!partner_tt) {
            std::puts("comparison tip partner TT conversion failed");
            ++failures;
        } else {
            const qizheng::GeoLocation shanghai{31.2304,
                                                 121.4737};
            const qizheng::western::ChartRequest partner_request{
                partner_jd, partner_jd, *partner_tt, shanghai};
            const auto comparison =
                qizheng::app::make_western_comparison_view_model(
                    provider, western_request, partner_request);
            if (!comparison) {
                std::puts("comparison tip view failed");
                ++failures;
            } else {
                const libliui::core::Rect area{0.0f, 40.0f, 1620.0f,
                                               840.0f};
                const qizheng::app::PageViewport viewport =
                    qizheng::app::fit_page_viewport(area.width,
                                                    area.height);
                const auto marker_xy =
                    [&](const qizheng::app::WesternViewModel& chart,
                        float page_cx, double longitude) {
                        double theta = std::fmod(
                            270.0 + chart.chart.angles.ascendant_deg -
                                longitude,
                            360.0);
                        if (theta < 0.0) {
                            theta += 360.0;
                        }
                        const double theta_rad =
                            theta *
                            3.14159265358979323846 / 180.0;
                        const float cx =
                            area.x + viewport.x +
                            page_cx * viewport.scale;
                        const float cy =
                            area.y + viewport.y +
                            330.0f * viewport.scale;
                        const float marker_radius =
                            235.0f * 0.71f * viewport.scale;
                        return std::pair{
                            cx + marker_radius *
                                     static_cast<float>(
                                         std::sin(theta_rad)),
                            cy - marker_radius *
                                     static_cast<float>(
                                         std::cos(theta_rad))};
                    };
                const auto [first_x, first_y] = marker_xy(
                    comparison->first, 420.0f,
                    comparison->first.bodies[0]
                        .wheel_longitude_deg);
                const auto [second_x, second_y] = marker_xy(
                    comparison->second, 1230.0f,
                    comparison->second.bodies[0]
                        .wheel_longitude_deg);
                const auto first_tip =
                    qizheng::app::western_comparison_body_tip_at(
                        *comparison, area, first_x, first_y);
                const auto second_tip =
                    qizheng::app::western_comparison_body_tip_at(
                        *comparison, area, second_x, second_y);
                if (!first_tip || !second_tip ||
                    !contains(*first_tip, "第一盘") ||
                    !contains(*first_tip, "太阳") ||
                    !contains(*second_tip, "第二盘") ||
                    !contains(*second_tip, "太阳") ||
                    qizheng::app::western_comparison_body_tip_at(
                        *comparison, area, 10.0f, 50.0f)) {
                    std::puts("comparison body tip mismatch");
                    ++failures;
                }
                qizheng::app::ShellState tip_state;
                tip_state.kind =
                    qizheng::app::ChartKind::WesternComparison;
                tip_state.page_area = area;
                qizheng::app::ShellViews tip_views;
                tip_views.western_comparison = &*comparison;
                libliui::core::PointerEvent tip_press;
                tip_press.type =
                    libliui::core::PointerEventType::press;
                tip_press.button =
                    libliui::core::PointerButton::left;
                tip_press.x = first_x;
                tip_press.y = first_y;
                if (!qizheng::app::handle_shell_pointer(
                        tip_state, tip_views, tip_press) ||
                    !contains(tip_state.wheel_tip, "第一盘") ||
                    !contains(tip_state.wheel_tip, "太阳")) {
                    std::puts("comparison shell body tip did not open");
                    ++failures;
                }
                tip_press.x = 10.0f;
                tip_press.y = 50.0f;
                if (!qizheng::app::handle_shell_pointer(
                        tip_state, tip_views, tip_press) ||
                    !tip_state.wheel_tip.empty()) {
                    std::puts(
                        "comparison shell body tip did not clear");
                    ++failures;
                }
                const float first_center_x =
                    area.x + viewport.x + 420.0f * viewport.scale;
                const float first_center_y =
                    area.y + viewport.y + 330.0f * viewport.scale;
                const float second_center_x =
                    area.x + viewport.x + 1230.0f * viewport.scale;
                const auto first_center =
                    qizheng::app::western_comparison_center_tip_at(
                        *comparison, area, first_center_x,
                        first_center_y);
                const auto second_center =
                    qizheng::app::western_comparison_center_tip_at(
                        *comparison, area, second_center_x,
                        first_center_y);
                const auto first_center_miss =
                    qizheng::app::western_comparison_center_tip_at(
                        *comparison, area,
                        first_center_x +
                            235.0f * 0.20f * viewport.scale,
                        first_center_y);
                if (!first_center || !second_center ||
                    first_center_miss ||
                    !contains(*first_center, "第一盘") ||
                    !contains(*first_center, "中心") ||
                    !contains(*first_center,
                              comparison->first.ascendant) ||
                    !contains(*second_center, "第二盘") ||
                    !contains(*second_center, "中心") ||
                    !contains(*second_center,
                              comparison->second.ascendant)) {
                    std::puts("comparison center tip mismatch");
                    ++failures;
                }
                tip_press.x = first_center_x;
                tip_press.y = first_center_y;
                if (!qizheng::app::handle_shell_pointer(
                        tip_state, tip_views, tip_press) ||
                    !contains(tip_state.wheel_tip, "第一盘") ||
                    !contains(tip_state.wheel_tip, "中心")) {
                    std::puts(
                        "comparison shell center tip did not open");
                    ++failures;
                }
                tip_press.x = 10.0f;
                tip_press.y = 50.0f;
                if (!qizheng::app::handle_shell_pointer(
                        tip_state, tip_views, tip_press) ||
                    !tip_state.wheel_tip.empty()) {
                    std::puts(
                        "comparison shell center tip did not clear");
                    ++failures;
                }
                const auto ring_xy =
                    [&](const qizheng::app::WesternViewModel& chart,
                        float page_cx, double longitude,
                        double factor) {
                        double theta = std::fmod(
                            270.0 + chart.chart.angles.ascendant_deg -
                                longitude,
                            360.0);
                        if (theta < 0.0) {
                            theta += 360.0;
                        }
                        const double theta_rad =
                            theta *
                            3.14159265358979323846 / 180.0;
                        const float cx =
                            area.x + viewport.x +
                            page_cx * viewport.scale;
                        const float cy =
                            area.y + viewport.y +
                            330.0f * viewport.scale;
                        const float marker_radius =
                            235.0f * static_cast<float>(factor) *
                            viewport.scale;
                        return std::pair{
                            cx + marker_radius *
                                     static_cast<float>(
                                         std::sin(theta_rad)),
                            cy - marker_radius *
                                     static_cast<float>(
                                         std::cos(theta_rad))};
                    };
                const double first_cusp =
                    comparison->first.chart.houses
                        .cusp_longitudes_deg[0];
                const double second_cusp =
                    comparison->first.chart.houses
                        .cusp_longitudes_deg[1];
                double house_width =
                    std::fmod(second_cusp - first_cusp, 360.0);
                if (house_width < 0.0) {
                    house_width += 360.0;
                }
                const auto [first_house_x, first_house_y] =
                    ring_xy(comparison->first, 420.0f,
                            first_cusp + house_width * 0.5, 0.77);
                const auto [second_sign_x, second_sign_y] =
                    ring_xy(comparison->second, 1230.0f, 15.0, 0.925);
                const auto first_ring =
                    qizheng::app::western_comparison_ring_tip_at(
                        *comparison, area, first_house_x,
                        first_house_y);
                const auto second_ring =
                    qizheng::app::western_comparison_ring_tip_at(
                        *comparison, area, second_sign_x,
                        second_sign_y);
                if (!first_ring || !second_ring ||
                    !contains(*first_ring, "第一盘") ||
                    !contains(*first_ring, "宫位") ||
                    !contains(*first_ring, "命宫") ||
                    !contains(*first_ring, "宫头") ||
                    !contains(*first_ring, "宫支") ||
                    !contains(*second_ring, "第二盘") ||
                    !contains(*second_ring, "星座") ||
                    !contains(*second_ring, "白羊") ||
                    !contains(*second_ring, "宫支") ||
                    !contains(*second_ring, "宫主") ||
                    qizheng::app::western_comparison_ring_tip_at(
                        *comparison, area, 10.0f, 50.0f)) {
                    std::puts("comparison ring tip mismatch");
                    ++failures;
                }
                tip_press.x = first_house_x;
                tip_press.y = first_house_y;
                if (!qizheng::app::handle_shell_pointer(
                        tip_state, tip_views, tip_press) ||
                    !contains(tip_state.wheel_tip, "第一盘") ||
                    !contains(tip_state.wheel_tip, "宫位")) {
                    std::puts(
                        "comparison shell ring tip did not open");
                    ++failures;
                }
                tip_press.x = 10.0f;
                tip_press.y = 50.0f;
                if (!qizheng::app::handle_shell_pointer(
                        tip_state, tip_views, tip_press) ||
                    !tip_state.wheel_tip.empty()) {
                    std::puts(
                        "comparison shell ring tip did not clear");
                    ++failures;
                }
                const auto [first_angle_x, first_angle_y] =
                    ring_xy(comparison->first, 420.0f,
                            comparison->first.chart.angles
                                .ascendant_deg,
                            0.36);
                const auto [second_angle_x, second_angle_y] =
                    ring_xy(comparison->second, 1230.0f,
                            comparison->second.chart.angles
                                .ascendant_deg,
                            0.36);
                const auto first_angle =
                    qizheng::app::western_comparison_angle_tip_at(
                        *comparison, area, first_angle_x,
                        first_angle_y);
                const auto second_angle =
                    qizheng::app::western_comparison_angle_tip_at(
                        *comparison, area, second_angle_x,
                        second_angle_y);
                if (!first_angle || !second_angle ||
                    !contains(*first_angle, "第一盘") ||
                    !contains(*first_angle, "上升") ||
                    !contains(*first_angle,
                              comparison->first.ascendant) ||
                    !contains(*second_angle, "第二盘") ||
                    !contains(*second_angle, "上升") ||
                    !contains(*second_angle,
                              comparison->second.ascendant) ||
                    qizheng::app::
                        western_comparison_angle_tip_at(
                            *comparison, area, 10.0f, 50.0f)) {
                    std::puts("comparison angle tip mismatch");
                    ++failures;
                }
                tip_press.x = first_angle_x;
                tip_press.y = first_angle_y;
                if (!qizheng::app::handle_shell_pointer(
                        tip_state, tip_views, tip_press) ||
                    !contains(tip_state.wheel_tip, "第一盘") ||
                    !contains(tip_state.wheel_tip, "上升")) {
                    std::puts(
                        "comparison shell angle tip did not open");
                    ++failures;
                }
                tip_press.x = 10.0f;
                tip_press.y = 50.0f;
                if (!qizheng::app::handle_shell_pointer(
                        tip_state, tip_views, tip_press) ||
                    !tip_state.wheel_tip.empty()) {
                    std::puts(
                        "comparison shell angle tip did not clear");
                    ++failures;
                }
            }
        }
    }

    {
        const auto expected_patterns = qizheng::star_patterns(
            view->chart,
            qizheng::StarPatternContext{
                kRuleInput.month_branch, true, kRuleInput.year_stem,
                kRuleInput.year_branch, request.hour_branch});
        std::string expected_names;
        bool patterns_ok =
            view->star_pattern_names.size() == expected_patterns.size();
        bool natures_ok =
            view->star_pattern_natures.size() ==
            expected_patterns.size();
        for (std::size_t index = 0; index < expected_patterns.size();
             ++index) {
            if (index < view->star_pattern_names.size() &&
                view->star_pattern_names[index] !=
                    std::string{expected_patterns[index].name}) {
                patterns_ok = false;
            }
            if (index >= view->star_pattern_natures.size() ||
                view->star_pattern_natures[index] !=
                    expected_patterns[index].nature) {
                natures_ok = false;
            }
            if (index != 0) {
                expected_names += "、";
            }
            expected_names += expected_patterns[index].name;
        }
        const std::array<std::string, 8> expected_lines = {
            "吉格：日月并明、火金侍月、荧惑居垣、金水从阳、金水相涵、"
            "禄守财宫",
            "　　　妻守财宫、官星升殿、福星居垣、妻星升殿",
            "忌格：土在木宫、地雌战室、孛犯太阳、日陷奴宫、月躔日宿、"
            "水乘火位",
            "　　　水火相刑、火孛共战、火罗犯日、火金交战、金乘火位、"
            "命居奴仆",
            "　　　身入奴宫、田入奴宫、福陷奴宫、子入奴宫、财星失躔、"
            "田星失躔",
            "　　　嗣星失垣、命临飞廉、命坐天雄、身坐刃乡",
            "未分：日出扶桑、身坐两歧",
        };
        if (!patterns_ok || !natures_ok ||
            view->star_pattern_lines != expected_lines ||
            expected_names !=
                "土在木宫、地雌战室、孛犯太阳、日出扶桑、日月并明、"
                "日陷奴宫、月躔日宿、水乘火位、水火相刑、火孛共战、"
                "火罗犯日、火金交战、火金侍月、荧惑居垣、身坐两歧、"
                "金乘火位、金水从阳、金水相涵、命居奴仆、身入奴宫、"
                "禄守财宫、妻守财宫、田入奴宫、福陷奴宫、子入奴宫、"
                "官星升殿、福星居垣、妻星升殿、财星失躔、田星失躔、"
                "嗣星失垣、命临飞廉、命坐天雄、身坐刃乡") {
            std::puts("star pattern view mismatch");
            ++failures;
        }
    }
    {
        const auto self_summary =
            qizheng::life_self_summary(view->chart);
        if (!self_summary) {
            std::fprintf(
                stderr, "life self summary: %s\n",
                self_summary.error().c_str());
            ++failures;
        } else {
            const auto fixed2 = [](double value) {
                char buffer[32];
                std::snprintf(buffer, sizeof buffer,
                              "%.2f", value);
                return std::string{buffer};
            };
            const auto degree_text =
                [&](const qizheng::PalaceDegree& degree,
                    std::string_view label) {
                    std::string text{label};
                    text += ' ';
                    text += qizheng::branch_name(
                        degree.palace);
                    text += ' ';
                    text += qizheng::branch_yin_yang_name(
                        degree.yin_yang);
                    text += " 宫主 ";
                    text += qizheng::chart_body_name(
                        degree.palace_ruler);
                    text += " 度主 ";
                    text += qizheng::chart_body_name(
                        degree.degree_ruler);
                    text += ' ';
                    text += qizheng::mansion_name(
                        degree.position.mansion);
                    if (const auto ruler =
                            qizheng::mansion_ruler(
                                degree.position.mansion)) {
                        text += qizheng::chart_body_name(
                            *ruler);
                    }
                    text += ' ';
                    text += fixed2(
                        degree.position.ancient_degree);
                    text += " 古度";
                    return text;
                };
            const auto summary_part =
                [](const qizheng::PalaceDegree& degree,
                   std::string_view label) {
                    std::string text{label};
                    text += ' ';
                    text += qizheng::branch_name(
                        degree.palace);
                    text += " · 宫主 ";
                    text += qizheng::chart_body_name(
                        degree.palace_ruler);
                    text += " · 度主 ";
                    text += qizheng::chart_body_name(
                        degree.degree_ruler);
                    return text;
                };
            const std::string life =
                degree_text(self_summary->life, "命宫");
            const std::string self =
                degree_text(self_summary->self, "身宫");
            const std::string summary =
                summary_part(self_summary->life, "命宫") +
                " · " +
                summary_part(self_summary->self, "身宫");
            if (view->life_self_lines[0] != life ||
                view->life_self_lines[1] != self ||
                view->life_self_text !=
                    life + " · " + self ||
                view->life_self_summary != summary) {
                std::puts("life self view mismatch");
                ++failures;
            }
        }
    }
    {
        const auto relations =
            qizheng::life_palace_wuxing_relations(
                view->chart.life.palace);
        if (!relations) {
            std::fprintf(
                stderr, "life palace wuxing: %s\n",
                relations.error().c_str());
            ++failures;
        } else {
            constexpr std::array<qizheng::WuXingRelation, 4>
                kRelations = {
                    qizheng::WuXingRelation::En,
                    qizheng::WuXingRelation::Yong,
                    qizheng::WuXingRelation::Chou,
                    qizheng::WuXingRelation::Nan,
                };
            std::array<std::string, 4> expected{};
            for (std::size_t index = 0;
                 index < kRelations.size(); ++index) {
                std::string text{
                    qizheng::wuxing_relation_name(
                        kRelations[index])};
                text += ' ';
                bool first = true;
                for (std::size_t body = 0;
                     body < qizheng::kChartBodyCount;
                     ++body) {
                    const auto star =
                        static_cast<qizheng::ChartBody>(
                            body);
                    if (!relations->contains(
                            kRelations[index], star)) {
                        continue;
                    }
                    if (!first) {
                        text += "、";
                    }
                    first = false;
                    text +=
                        qizheng::chart_body_name(star);
                }
                expected[index] = std::move(text);
            }
            std::string expected_text;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                if (index != 0) {
                    expected_text += " · ";
                }
                expected_text += expected[index];
            }
            std::string palace_text{
                qizheng::branch_name(
                    view->chart.life.palace)};
            palace_text += ' ';
            if (const auto element =
                    qizheng::life_palace_wuxing(
                        view->chart.life.palace)) {
                palace_text +=
                    qizheng::wuxing_name(*element);
            } else {
                palace_text +=
                    view->chart.life.palace ==
                            qizheng::EarthlyBranch::Wu
                        ? "太阳"
                        : "太阴";
            }
            const std::string expected_summary =
                "命宫 " + palace_text + " · " +
                expected_text;
            if (view->wuxing_relations != expected ||
                view->wuxing_text != expected_text ||
                view->wuxing_summary !=
                    expected_summary) {
                std::puts("wuxing view mismatch");
                ++failures;
            }
        }
    }
    {
        std::vector<std::string> expected_bodies;
        bool dian_ok = true;
        for (std::size_t index = 0;
             index < qizheng::kChartBodyCount; ++index) {
            const auto& position =
                view->chart.bodies[index];
            const auto dignities =
                qizheng::dignity_set(
                    position.body,
                    position.palace,
                    position.mansion.mansion);
            if (!dignities) {
                dian_ok = false;
                break;
            }
            if (!dignities->contains(
                    qizheng::DignityState::Dian)) {
                continue;
            }
            std::string text{
                qizheng::chart_body_name(
                    position.body)};
            text += ' ';
            text += qizheng::mansion_name(
                position.mansion.mansion);
            expected_bodies.push_back(std::move(text));
        }
        std::string expected_text;
        for (std::size_t index = 0;
             index < expected_bodies.size(); ++index) {
            if (index != 0) {
                expected_text += " · ";
            }
            expected_text += expected_bodies[index];
        }
        const std::string expected_summary =
            !dian_ok ? std::string{}
                     : (expected_bodies.empty()
                            ? std::string{"无升殿"}
                            : "升殿 " +
                                  std::to_string(
                                      expected_bodies.size()) +
                                  " 曜");
        if (!dian_ok ||
            view->dian_bodies != expected_bodies ||
            view->dian_text != expected_text ||
            view->dian_summary != expected_summary) {
            std::puts("dian view mismatch");
            ++failures;
        }
    }
    if (view->chart.life.palace != qizheng::EarthlyBranch::Shen ||
        view->life_palace != "命宫 申" ||
        view->life_degree != "命度 参水 1.86 古度" ||
        view->self_palace != "身宫 卯" ||
        view->self_degree != "身度 房日 4.74 古度" ||
        view->limit_age != "起限 15 岁" ||
        view->guaqi !=
            "昼生 · 乾·亥 → 日宫卯 → 逆8步 → 壬 → 禄亥" ||
        view->flow_age.has_value() || !view->flow_year.empty() ||
        !view->flow_small_limit.empty() ||
        std::any_of(view->flow_shensha_labels.begin(),
                    view->flow_shensha_labels.end(),
                    [](const std::string& label) {
                        return !label.empty();
                    }) ||
        std::any_of(view->flow_after_shensha_labels.begin(),
                    view->flow_after_shensha_labels.end(),
                    [](const std::vector<std::string>& labels) {
                        return !labels.empty();
                    }) ||
        std::any_of(view->flow_extra_shensha_labels.begin(),
                    view->flow_extra_shensha_labels.end(),
                    [](const std::vector<std::string>& labels) {
                        return !labels.empty();
                    }) ||
        std::any_of(view->flow_aux_shensha_labels.begin(),
                    view->flow_aux_shensha_labels.end(),
                    [](const std::vector<std::string>& labels) {
                        return !labels.empty();
                    }) ||
        std::any_of(view->flow_shensha_tips.begin(),
                    view->flow_shensha_tips.end(),
                    [](const std::vector<std::string>& tips) {
                        return !tips.empty();
                    }) ||
        !contains(view->subtitle, "时支 戌") ||
        !contains(view->footer, "TDB") ||
        !contains(view->footer, "UT1") ||
        !contains(view->footer, "身法 太阴为身")) {
        std::puts("view summary mismatch");
        ++failures;
    }
    constexpr
        std::array<std::pair<qizheng::House, std::string_view>, 12>
            kExpectedLimitAges = {{
                {qizheng::House::Life, "1"},
                {qizheng::House::Wealth, "95.5"},
                {qizheng::House::Siblings, "90.5"},
                {qizheng::House::Property, "86"},
                {qizheng::House::Children, "81.5"},
                {qizheng::House::Servants, "77"},
                {qizheng::House::Spouse, "66"},
                {qizheng::House::Health, "59"},
                {qizheng::House::Travel, "51"},
                {qizheng::House::Career, "36"},
                {qizheng::House::Fortune, "25"},
                {qizheng::House::Appearance, "15"},
            }};
    for (const auto& [house, age] : kExpectedLimitAges) {
        if (view->limit_start_ages[static_cast<std::size_t>(house)] != age) {
            std::fprintf(stderr,
                         "limit start age for house %zu mismatch\n",
                         static_cast<std::size_t>(house));
            ++failures;
        }
    }
    if (qizheng::child_limit_end_age(
            view->chart.limit.degree_in_palace) !=
        std::optional<int>{13}) {
        std::puts("child limit default end mismatch");
        ++failures;
    }
    {
        const auto angle_one =
            qizheng::app::limit_ring_age_angle(*view, 1.0);
        const auto angle_fifteen =
            qizheng::app::limit_ring_age_angle(*view, 15.0);
        const auto angle_twenty_five =
            qizheng::app::limit_ring_age_angle(*view, 25.0);
        const auto angle_thirty_six =
            qizheng::app::limit_ring_age_angle(*view, 36.0);
        const auto angle_end =
            qizheng::app::limit_ring_age_angle(*view, 100.5);
        if (!angle_one || !angle_fifteen || !angle_twenty_five ||
            !angle_thirty_six || !angle_end ||
            !near(*angle_one, 165.524, 2e-2) ||
            !near(*angle_fifteen, 193.415, 2e-2) ||
            !near(*angle_twenty_five, 223.008, 2e-2) ||
            !near(*angle_thirty_six, 254.783, 2e-2) ||
            !near(*angle_end - *angle_one, 360.0, 2e-2) ||
            qizheng::app::limit_ring_age_angle(*view, 0.5) ||
            qizheng::app::limit_ring_age_angle(*view, 101.0)) {
            std::puts("limit ring age angles mismatch");
            ++failures;
        }
    }
    {
        const libliui::core::Rect area{0.0f, 40.0f, 1620.0f, 840.0f};
        const qizheng::app::PageViewport viewport =
            qizheng::app::fit_page_viewport(area.width, area.height);
        const double cx =
            viewport.x +
            qizheng::app::kPageWheelCx * viewport.scale;
        const double cy =
            area.y + viewport.y +
            qizheng::app::kPageWheelCy * viewport.scale;
        const double radius =
            qizheng::app::kPageWheelRadius * viewport.scale;
        const auto point_for_age = [&](double age) {
            const auto theta =
                qizheng::app::limit_ring_age_angle(*view, age);
            if (!theta) {
                return std::pair{-1.0f, -1.0f};
            }
            const double rad =
                *theta * 3.14159265358979323846 / 180.0;
            return std::pair{
                static_cast<float>(
                    cx + radius * 0.93 * std::sin(rad)),
                static_cast<float>(
                    cy - radius * 0.93 * std::cos(rad))};
        };
        struct YearTipSample {
            double age;
            std::string house;
            std::string year_pillar;
            std::string child_limit;
            std::string small_limit;
            std::string fly_limit;
        };
        const std::array<YearTipSample, 3> samples = {{
            {5.5, "命宫", "戊辰", "童限 戌", "小限 辰", "飞限 子"},
            {15.5, "相貌", "戊寅", "", "小限 午", "飞限 酉"},
            {25.5, "福德", "戊子", "", "小限 申", "飞限 戌"},
        }};
        bool ok = true;
        for (const auto& sample : samples) {
            const double age = sample.age;
            const auto [x, y] = point_for_age(age);
            const auto tip =
                qizheng::app::qizheng_limit_year_tip_at(
                    *view, area, x, y);
            if (!tip || !contains(*tip, "行限") ||
                !contains(*tip, sample.house) ||
                !contains(*tip,
                          std::to_string(static_cast<int>(age))) ||
                !contains(*tip, " 岁") ||
                !view->birth_year ||
                !contains(*tip,
                          std::to_string(*view->birth_year +
                                         static_cast<int>(age) - 1) +
                              " 年") ||
                !contains(*tip, sample.year_pillar) ||
                (!sample.child_limit.empty() &&
                 !contains(*tip, sample.child_limit)) ||
                (sample.child_limit.empty() &&
                 contains(*tip, "童限")) ||
                !contains(*tip, sample.small_limit) ||
                !contains(*tip, sample.fly_limit) ||
                !contains(*tip, "°–")) {
                ok = false;
            }
        }
        if (!ok ||
            qizheng::app::qizheng_limit_year_tip_at(
                *view, area, 10.0f, 50.0f) ||
            qizheng::app::qizheng_limit_year_tip_at(
                *view, area, static_cast<float>(cx),
                static_cast<float>(cy))) {
            std::puts("limit year tip hit/miss mismatch");
            ++failures;
        }
        const auto [year_x, year_y] = point_for_age(15.5);
        qizheng::app::ShellState tip_state;
        tip_state.page_area = area;
        qizheng::app::ShellViews tip_views;
        tip_views.qizheng = &*view;
        libliui::core::PointerEvent tip_press;
        tip_press.type =
            libliui::core::PointerEventType::press;
        tip_press.button = libliui::core::PointerButton::left;
        tip_press.x = year_x;
        tip_press.y = year_y;
        if (!qizheng::app::handle_shell_pointer(
                tip_state, tip_views, tip_press) ||
            !contains(tip_state.wheel_tip, "行限") ||
            !contains(tip_state.wheel_tip, "相貌")) {
            std::puts("shell limit year tip did not open");
            ++failures;
        }
        tip_press.x = 10.0f;
        tip_press.y = 50.0f;
        if (!qizheng::app::handle_shell_pointer(
                tip_state, tip_views, tip_press) ||
            !tip_state.wheel_tip.empty()) {
            std::puts("shell limit year tip did not clear");
            ++failures;
        }
    }
    {
        const auto flow_one = qizheng::app::make_chart_view_model(
            provider, request, kRuleInput, true, 1);
        const auto flow_five = qizheng::app::make_chart_view_model(
            provider, request, kRuleInput, true, 5);
        const auto flow_fifteen = qizheng::app::make_chart_view_model(
            provider, request, kRuleInput, true, 15);
        const auto flow_hundred = qizheng::app::make_chart_view_model(
            provider, request, kRuleInput, true, 100);
        const auto flow_twenty_five =
            qizheng::app::make_chart_view_model(
                provider, request, kRuleInput, true, 25);
        const auto flow_ninety_five =
            qizheng::app::make_chart_view_model(
                provider, request, kRuleInput, true, 95);
        const auto flow_ninety_six =
            qizheng::app::make_chart_view_model(
                provider, request, kRuleInput, true, 96);
        const auto flow_eighty_one =
            qizheng::app::make_chart_view_model(
                provider, request, kRuleInput, true, 81);
        const qizheng::CivilDateTime fixed_now{
            2026, 12, 26, 12, 0, 0.0};
        const auto flow_current =
            qizheng::app::make_chart_view_model(
                provider, request, kRuleInput, true, 2, fixed_now);
        const auto flow_current_fifteen =
            qizheng::app::make_chart_view_model(
                provider, request, kRuleInput, true, 15, fixed_now);
        const auto flow_over = qizheng::app::make_chart_view_model(
            provider, request, kRuleInput, true, 101);
        const auto flow_zero = qizheng::app::make_chart_view_model(
            provider, request, kRuleInput, true, 0);
        if (!flow_one || !flow_one->flow_age ||
            *flow_one->flow_age != 1 || flow_one->flow_year != "甲子" ||
            flow_one->flow_limit_house != "命宫" ||
            flow_one->flow_child_limit != "童限 申" ||
            flow_one->flow_small_limit != "小限 申" ||
            flow_one->flow_fly_limit != "飞限 申" ||
            !flow_five || !flow_five->flow_age ||
            *flow_five->flow_age != 5 ||
            flow_five->flow_year != "戊辰" ||
            flow_five->flow_limit_house != "命宫" ||
            flow_five->flow_child_limit != "童限 戌" ||
            flow_five->flow_small_limit != "小限 辰" ||
            flow_five->flow_fly_limit != "飞限 子" ||
            !flow_fifteen || !flow_fifteen->flow_age ||
            *flow_fifteen->flow_age != 15 ||
            !flow_fifteen->rule_year_cycle ||
            *flow_fifteen->rule_year_cycle != 0 ||
            flow_fifteen->flow_year != "戊寅" ||
            flow_fifteen->flow_limit_house != "相貌" ||
            !flow_fifteen->flow_child_limit.empty() ||
            flow_fifteen->flow_small_limit != "小限 午" ||
            flow_fifteen->flow_fly_limit != "飞限 酉" ||
            !flow_hundred || !flow_hundred->flow_age ||
            *flow_hundred->flow_age != 100 ||
            flow_hundred->flow_year != "癸卯" ||
            flow_hundred->flow_limit_house != "财帛" ||
            flow_hundred->flow_small_limit != "小限 巳" ||
            flow_hundred->flow_fly_limit != "飞限 卯" ||
            !flow_twenty_five || !flow_twenty_five->flow_age ||
            flow_twenty_five->flow_limit_house != "福德" ||
            flow_twenty_five->flow_small_limit != "小限 申" ||
            flow_twenty_five->flow_fly_limit != "飞限 戌" ||
            !flow_ninety_five || !flow_ninety_five->flow_age ||
            flow_ninety_five->flow_limit_house != "兄弟" ||
            flow_ninety_five->flow_small_limit != "小限 戌" ||
            flow_ninety_five->flow_fly_limit !=
                "飞限 戌、未 各半年" ||
            !flow_ninety_six || !flow_ninety_six->flow_age ||
            flow_ninety_six->flow_limit_house != "财帛" ||
            flow_ninety_six->flow_small_limit != "小限 酉" ||
            flow_ninety_six->flow_fly_limit != "飞限 未" ||
            !flow_eighty_one || !flow_eighty_one->flow_age ||
            flow_eighty_one->flow_fly_limit !=
                "飞限 亥、辰 各半年" ||
            !flow_current || !flow_current->flow_age ||
            *flow_current->flow_age != 2 ||
            flow_current->flow_year != "乙丑" ||
            flow_current->flow_limit_house != "命宫" ||
            flow_current->flow_child_limit != "童限 未" ||
            flow_current->flow_small_limit != "小限 未" ||
            flow_current->flow_month_limit != "月限 午" ||
            flow_current->flow_fly_limit != "飞限 申" ||
            !flow_current_fifteen ||
            !flow_current_fifteen->flow_month_limit.empty() ||
            flow_over ||
            flow_over.error() != "流年虚岁须在 1 至 100 之间" ||
            flow_zero || !flow_zero.error().starts_with("流年虚岁须在")) {
            std::puts("flow year view mismatch");
            ++failures;
        }
        constexpr std::array<std::string_view,
                             qizheng::kEarthlyBranchCount>
            kFlowOneShensha = {
                "太岁", "太阳", "丧门", "太阴", "官符", "死符",
                "岁破", "龙德", "白虎", "天德", "吊客", "病符"};
        constexpr std::array<std::string_view,
                             qizheng::kEarthlyBranchCount>
            kFlowFifteenShensha = {
                "吊客", "病符", "太岁", "太阳", "丧门", "太阴",
                "官符", "死符", "岁破", "龙德", "白虎", "天德"};
        const auto annual_matches =
            [](const std::array<std::string,
                                qizheng::kEarthlyBranchCount>& labels,
               const std::array<std::string_view,
                                qizheng::kEarthlyBranchCount>& expected) {
                for (std::size_t index = 0; index < expected.size();
                     ++index) {
                    if (labels[index] != expected[index]) {
                        return false;
                    }
                }
                return true;
            };
        if (!flow_one || !flow_fifteen ||
            !annual_matches(flow_one->flow_shensha_labels,
                            kFlowOneShensha) ||
            !annual_matches(flow_fifteen->flow_shensha_labels,
                            kFlowFifteenShensha)) {
            std::puts("flow year shensha ring mismatch");
            ++failures;
        }
        using AfterLabels =
            std::array<std::vector<std::string_view>,
                       qizheng::kEarthlyBranchCount>;
        const AfterLabels kFlowOneAfter = {{
            {},
            {},
            {},
            {"红鸾"},
            {"披头"},
            {},
            {"天哭"},
            {},
            {},
            {"天喜"},
            {"血刃", "浮沉", "解神"},
            {},
        }};
        const AfterLabels kFlowFifteenAfter = {{
            {},
            {"红鸾"},
            {"披头"},
            {},
            {"天哭"},
            {},
            {},
            {"天喜"},
            {"血刃", "浮沉", "解神"},
            {},
            {},
            {},
        }};
        const auto after_matches =
            [](const std::array<std::vector<std::string>,
                                qizheng::kEarthlyBranchCount>& labels,
               const AfterLabels& expected) {
                for (std::size_t index = 0; index < expected.size();
                     ++index) {
                    if (labels[index].size() !=
                        expected[index].size()) {
                        return false;
                    }
                    for (std::size_t item = 0;
                         item < expected[index].size(); ++item) {
                        if (labels[index][item] !=
                            expected[index][item]) {
                            return false;
                        }
                    }
                }
                return true;
            };
        if (!flow_one || !flow_fifteen ||
            !after_matches(flow_one->flow_after_shensha_labels,
                           kFlowOneAfter) ||
            !after_matches(flow_fifteen->flow_after_shensha_labels,
                           kFlowFifteenAfter)) {
            std::puts("flow year after shensha mismatch");
            ++failures;
        }
        const AfterLabels kFlowOneExtra = {{
            {"将星"},
            {"板鞍"},
            {"孤辰", "驿马"},
            {"三刑"},
            {"黄幡", "华盖"},
            {"的杀", "劫杀"},
            {"灾杀"},
            {"地解", "六害", "天杀"},
            {"大杀", "地杀"},
            {"咸池"},
            {"寡宿", "豹尾"},
            {"亡神"},
        }};
        const AfterLabels kFlowFifteenExtra = {{
            {"灾杀"},
            {"寡宿", "天杀"},
            {"地杀"},
            {"咸池"},
            {"豹尾"},
            {"孤辰", "三刑", "六害", "亡神"},
            {"将星"},
            {"黄幡", "板鞍"},
            {"地解", "驿马"},
            {"的杀"},
            {"大杀", "华盖"},
            {"劫杀"},
        }};
        if (!flow_one || !flow_fifteen ||
            !after_matches(flow_one->flow_extra_shensha_labels,
                           kFlowOneExtra) ||
            !after_matches(flow_fifteen->flow_extra_shensha_labels,
                           kFlowFifteenExtra)) {
            std::puts("flow year extra shensha mismatch");
            ++failures;
        }
        const AfterLabels kFlowOneAux = {{
            {"擎天"},
            {},
            {"禄勋"},
            {"羊刃"},
            {},
            {"天厨"},
            {"游奕"},
            {"天乙"},
            {},
            {},
            {},
            {},
        }};
        const AfterLabels kFlowFifteenAux = {{
            {"游奕"},
            {"天乙"},
            {},
            {},
            {},
            {"禄勋"},
            {"天厨", "羊刃", "擎天"},
            {},
            {},
            {},
            {},
            {},
        }};
        if (!flow_one || !flow_fifteen ||
            !after_matches(flow_one->flow_aux_shensha_labels,
                           kFlowOneAux) ||
            !after_matches(flow_fifteen->flow_aux_shensha_labels,
                           kFlowFifteenAux)) {
            std::puts("flow year aux shensha mismatch");
            ++failures;
        }
        if (!flow_fifteen ||
            flow_fifteen->flow_shensha_tips[0] !=
                std::vector<std::string>{
                    "流年神煞 · 子 · 吊客 · 年支表",
                    "流年神煞 · 子 · 灾杀 · 年支表",
                    "流年神煞 · 子 · 游奕 · 六十甲子表"} ||
            flow_fifteen->flow_shensha_tips[1] !=
                std::vector<std::string>{
                    "流年神煞 · 丑 · 病符 · 年支表",
                    "流年神煞 · 丑 · 红鸾 · 年支表",
                    "流年神煞 · 丑 · 寡宿 · 年支表",
                    "流年神煞 · 丑 · 天杀 · 年支表",
                    "流年神煞 · 丑 · 天乙 · 年干表"}) {
            std::puts("flow shensha tips mismatch");
            ++failures;
        }
    }
    const auto night_view = qizheng::app::make_chart_view_model(
        provider, request, kRuleInput, false);
    if (!night_view ||
        night_view->guaqi !=
            "夜生 · 乾·亥 → 月宫卯 → 逆8步 → 壬 → 禄亥") {
        std::puts("guaqi night view mismatch");
        ++failures;
    }
    if (night_view) {
        const auto night_patterns = qizheng::star_patterns(
            night_view->chart,
            qizheng::StarPatternContext{
                kRuleInput.month_branch, false, kRuleInput.year_stem,
                kRuleInput.year_branch, request.hour_branch});
        bool night_ok =
            night_view->star_pattern_names.size() ==
                night_patterns.size() &&
            night_view->star_pattern_natures.size() ==
                night_patterns.size();
        for (std::size_t index = 0;
             night_ok && index < night_patterns.size(); ++index) {
            night_ok =
                night_view->star_pattern_names[index] ==
                    std::string{night_patterns[index].name} &&
                night_view->star_pattern_natures[index] ==
                    night_patterns[index].nature;
        }
        if (!night_ok) {
            std::puts("night star pattern view mismatch");
            ++failures;
        }
    }
    const auto guaqi_day_other = qizheng::app::guaqi_text(
        qizheng::HeavenlyStem::Jia, true,
        qizheng::EarthlyBranch::You, qizheng::EarthlyBranch::Mao);
    const auto guaqi_night_other = qizheng::app::guaqi_text(
        qizheng::HeavenlyStem::Jia, false,
        qizheng::EarthlyBranch::You, qizheng::EarthlyBranch::Mao);
    if (!guaqi_day_other ||
        *guaqi_day_other !=
            "昼生 · 乾·亥 → 日宫酉 → 逆2步 → 丙 → 禄巳" ||
        !guaqi_night_other ||
        *guaqi_night_other !=
            "夜生 · 乾·亥 → 月宫卯 → 逆8步 → 壬 → 禄亥" ||
        qizheng::app::guaqi_text(
            static_cast<qizheng::HeavenlyStem>(99), true,
            qizheng::EarthlyBranch::Zi, qizheng::EarthlyBranch::Zi)) {
        std::puts("guaqi text mismatch");
        ++failures;
    }
    {
        StubProvider shifted_provider(30.0);
        const auto shifted_day = qizheng::app::make_chart_view_model(
            shifted_provider, request, kRuleInput, true);
        const auto shifted_night = qizheng::app::make_chart_view_model(
            shifted_provider, request, kRuleInput, false);
        if (!shifted_day || !shifted_night) {
            std::puts("shifted guaqi view failed");
            ++failures;
        } else {
            const auto& sun_palace =
                shifted_day->chart.bodies[static_cast<std::size_t>(
                    qizheng::ChartBody::Sun)]
                    .palace;
            const auto& moon_palace =
                shifted_day->chart.bodies[static_cast<std::size_t>(
                    qizheng::ChartBody::Moon)]
                    .palace;
            const auto expected_day = qizheng::app::guaqi_text(
                qizheng::HeavenlyStem::Jia, true, sun_palace, moon_palace);
            const auto expected_night = qizheng::app::guaqi_text(
                qizheng::HeavenlyStem::Jia, false, sun_palace, moon_palace);
            if (sun_palace == moon_palace || !expected_day ||
                !expected_night ||
                shifted_day->guaqi != *expected_day ||
                shifted_night->guaqi != *expected_night ||
                shifted_day->guaqi == shifted_night->guaqi) {
                std::puts("shifted guaqi day/night mismatch");
                ++failures;
            }
        }
    }
    if (view->rule_subtitle != "显式 甲子年 · 寅月 · 戌时") {
        std::puts("rule subtitle mismatch");
        ++failures;
    }
    constexpr std::array<std::string_view, qizheng::kHuayaoRowCount>
        kHuayaoNames = {
            "天禄", "天暗", "天福", "天耗", "天荫", "天贵", "天刑", "天印",
            "天囚", "天权", "食神", "伤官", "偏才", "正财", "七杀", "天官",
            "枭神", "印绶",
        };
    constexpr std::array<std::string_view, qizheng::kHuayaoRowCount>
        kHuayaoJia = {
            "火", "孛", "木", "金", "土", "月", "水", "炁", "计", "罗",
            "木", "金", "土", "月", "水", "炁", "计", "罗",
        };
    for (std::size_t index = 0; index < kHuayaoNames.size(); ++index) {
        if (view->huayao_rows[index].label != kHuayaoNames[index] ||
            view->huayao_rows[index].value != kHuayaoJia[index]) {
            std::fprintf(stderr, "huayao row %zu mismatch\n", index);
            ++failures;
        }
    }
    for (std::size_t index = 0; index < qizheng::kHuayaoRowCount; ++index) {
        const bool expected_alert =
            index == 1 || index == 3 || index == 6 || index == 8;
        if (view->huayao_rows[index].alert != expected_alert) {
            std::fprintf(stderr, "huayao row %zu alert mismatch\n",
                         index);
            ++failures;
        }
    }
    constexpr std::array<std::string_view, qizheng::kHuayaoRuleCount>
        kHuayaoRuleNames = {"科甲", "寿元", "禄元", "马元"};
    constexpr std::array<std::string_view, qizheng::kHuayaoRuleCount>
        kHuayaoRuleJia = {"木", "金", "木", "木"};
    for (std::size_t index = 0; index < kHuayaoRuleNames.size(); ++index) {
        if (view->huayao_rules[index].label != kHuayaoRuleNames[index] ||
            view->huayao_rules[index].value != kHuayaoRuleJia[index]) {
            std::fprintf(stderr, "huayao rule %zu mismatch\n", index);
            ++failures;
        }
    }
    constexpr std::array<std::string_view, qizheng::kHuayaoTableCount>
        kHuayaoTableNames = {
            "文星", "魁星", "官星", "生官", "印星", "催官", "禄神", "喜神",
            "科名", "天嗣", "爵星", "天马", "地驿", "血支", "血忌", "产星",
            "值难", "地纬", "职元", "局主", "天经", "天元", "地元", "人元",
        };
    constexpr std::array<std::string_view, qizheng::kHuayaoTableCount>
        kHuayaoTableJia = {
            "罗", "月", "炁", "月", "木", "金", "木·孛", "罗",
            "木", "月", "土", "火", "木", "木", "日", "金",
            "日", "金", "罗", "土", "水", "计", "火", "金",
        };
    for (std::size_t index = 0; index < kHuayaoTableNames.size(); ++index) {
        if (view->huayao_tables[index].label != kHuayaoTableNames[index] ||
            view->huayao_tables[index].value != kHuayaoTableJia[index]) {
            std::fprintf(stderr, "huayao table %zu mismatch\n", index);
            ++failures;
        }
    }
    constexpr std::array<std::string_view,
                         qizheng::app::kRuleShenshaRuleCount>
        kShenshaRuleNames = {"空亡", "孤虚", "四煞"};
    constexpr std::array<std::string_view,
                         qizheng::app::kRuleShenshaRuleCount>
        kShenshaRuleJia = {"戌、亥", "辰、巳", "尾17·牛3·危1·星4"};
    for (std::size_t index = 0; index < kShenshaRuleNames.size(); ++index) {
        if (view->shensha_rules[index].label != kShenshaRuleNames[index] ||
            view->shensha_rules[index].value != kShenshaRuleJia[index]) {
            std::fprintf(stderr, "shensha rule %zu mismatch\n", index);
            ++failures;
        }
    }
    if (view->shensha_long_life[0] !=
            "子死 丑墓 寅绝 卯胎 辰养 巳长生" ||
        view->shensha_long_life[1] !=
            "午沐浴 未冠带 申临官 酉帝旺 戌衰 亥病" ||
        view->shensha_ge_jiao != "未 申 戌 亥 丑 寅 辰 巳" ||
        view->shensha_stem_ranges[0] !=
            "壬危6→室4 癸牛2→女8 艮箕6→斗10 甲心0→尾9" ||
        view->shensha_stem_ranges[1] !=
            "乙亢3→氐7 巽轸1→轸16 丙张1→翼4 丁鬼1→柳11" ||
        view->shensha_stem_ranges[2] !=
            "坤井2→井15 庚毕0→毕13 辛娄7→胃11 乾壁2→奎9") {
        std::puts("shensha extra rules mismatch");
        ++failures;
    }
    if (qizheng::app::kRuleShenshaTableCount !=
        qizheng::kShenshaTableCount) {
        std::puts("shensha table count mismatch");
        ++failures;
    }
    {
        struct ShenshaCheck {
            std::size_t index;
            std::string_view label;
            std::string_view value;
        };
        constexpr std::array<ShenshaCheck, 9> kShenshaChecks = {{
            {0, "文昌", "巳"},
            {4, "禄勋", "寅"},
            {14, "岁驾", "子"},
            {36, "月空（按年支）", "午"},
            {71, "驿马", "寅"},
            {95, "天德贵人", "丁 → 未、午"},
            {96, "月德贵人", "丙 → 午、巳"},
            {97, "月合", "辛 → 戌、酉"},
            {98, "月空（按生月）", "壬 → 子、亥"},
        }};
        for (const auto& check : kShenshaChecks) {
            if (check.index >= qizheng::app::kRuleShenshaTableCount ||
                view->shensha_tables[check.index].label != check.label ||
                view->shensha_tables[check.index].value != check.value) {
                std::fprintf(stderr, "shensha table %zu mismatch\n",
                             check.index);
                ++failures;
            }
        }
    }

    {
        const std::array<std::size_t, 12> expected_counts = {
            12, 6, 9, 7, 9, 12, 13, 9, 7, 15, 14, 6};
        const auto contains_name =
            [](const std::vector<std::string>& labels,
               std::string_view name) {
                return std::find(labels.begin(), labels.end(), name) !=
                       labels.end();
            };
        bool counts_ok = true;
        bool tips_ok = true;
        for (std::size_t branch = 0; branch < expected_counts.size();
             ++branch) {
            if (view->shensha_ring_labels[branch].size() !=
                expected_counts[branch]) {
                counts_ok = false;
            }
            if (view->shensha_ring_tips[branch].size() !=
                view->shensha_ring_labels[branch].size()) {
                tips_ok = false;
            }
        }
        if (!counts_ok || !tips_ok ||
            view->shensha_ring_tips[0].front() !=
                "十二长生 · 子 · 死" ||
            view->shensha_ring_tips[0][1] !=
                "神煞 · 子 · 岁驾 · 年支表" ||
            view->shensha_ring_tips[4].back() != "孤虚 · 辰" ||
            view->shensha_ring_tips[10].back() != "空亡 · 戌" ||
            !contains_name(view->shensha_ring_labels[7], "天德贵人") ||
            !contains_name(view->shensha_ring_labels[6], "天德贵人") ||
            !contains_name(view->shensha_ring_labels[10], "月合") ||
            !contains_name(view->shensha_ring_labels[9], "月合") ||
            !contains_name(view->shensha_ring_labels[6],
                           "月空（按年支）") ||
            !contains_name(view->shensha_ring_labels[0],
                           "月空（按生月）") ||
            !contains_name(view->shensha_ring_labels[11],
                           "月空（按生月）") ||
            view->shensha_ring_labels[0].front() != "死" ||
            view->shensha_ring_labels[0].back() != "月空（按生月）" ||
            view->shensha_ring_labels[4].front() != "养" ||
            view->shensha_ring_labels[4].back() != "孤虚" ||
            view->shensha_ring_labels[5].front() != "长生" ||
            view->shensha_ring_labels[5].back() != "孤虚" ||
            view->shensha_ring_labels[6].front() != "沐浴" ||
            view->shensha_ring_labels[6].back() != "月德贵人" ||
            view->shensha_ring_labels[7].front() != "冠带" ||
            view->shensha_ring_labels[7].back() != "天德贵人" ||
            view->shensha_ring_labels[10].front() != "衰" ||
            view->shensha_ring_labels[10].back() != "空亡" ||
            view->shensha_ring_labels[11].front() != "病" ||
            view->shensha_ring_labels[11].back() != "空亡" ||
            view->shensha_ring_labels[7][1] != "天乙" ||
            view->shensha_ring_labels[6][1] != "红艳" ||
            view->shensha_ring_labels[0][1] != "岁驾") {
            std::puts("shensha ring grouping mismatch");
            ++failures;
        }
    }
    {
        qizheng::app::ShellState region_state;
        region_state.shensha_regions.push_back(
            qizheng::app::WheelTipRegion{
                {100.0f, 100.0f, 50.0f, 20.0f},
                "神煞 · 子 · 岁驾 · 年支表"});
        qizheng::app::ShellViews region_views;
        region_views.qizheng = &*view;
        libliui::core::PointerEvent region_press;
        region_press.type = libliui::core::PointerEventType::press;
        region_press.button = libliui::core::PointerButton::left;
        region_press.x = 110.0f;
        region_press.y = 105.0f;
        if (!qizheng::app::handle_shell_pointer(
                region_state, region_views, region_press) ||
            region_state.wheel_tip !=
                "神煞 · 子 · 岁驾 · 年支表") {
            std::puts("shensha ring region tip did not open");
            ++failures;
        }
        region_press.x = 10.0f;
        region_press.y = 10.0f;
        if (!qizheng::app::handle_shell_pointer(
                region_state, region_views, region_press) ||
            !region_state.wheel_tip.empty()) {
            std::puts("shensha ring region tip did not clear");
            ++failures;
        }
    }

    const auto& sun = view->rows[0];
    if (sun.name != "日" || sun.house != "奴仆" || sun.branch != "卯" ||
        sun.mansion != "氐土" || sun.longitude != "238.92°" ||
        sun.mansion_degree != "13.25" ||
        !near(sun.wheel_longitude_deg, 238.92189723742902, 1e-9)) {
        std::puts("Sun row mismatch");
        ++failures;
    }
    const auto& ziqi = view->rows[10];
    if (ziqi.name != "炁" || ziqi.longitude != "—" ||
        !std::isfinite(ziqi.wheel_longitude_deg) ||
        ziqi.wheel_longitude_deg < 0.0 ||
        ziqi.wheel_longitude_deg >= 360.0) {
        std::puts("ZiQi row mismatch");
        ++failures;
    }
    if (view->rows[0].dignity != "—" ||
        view->rows[1].dignity != "喜" ||
        view->rows[3].dignity != "怒" ||
        view->rows[4].dignity != "垣·庙·乐" ||
        view->rows[5].dignity != "旺·喜" ||
        view->rows[8].dignity != "庙") {
        std::puts("body dignity text mismatch");
        ++failures;
    }
    constexpr std::array<std::string_view, qizheng::kChartBodyCount>
        kBodyNames = {"日", "月", "水", "金", "火", "木",
                      "土", "罗", "计", "孛", "炁"};
    for (std::size_t index = 0; index < view->rows.size(); ++index) {
        const auto& row = view->rows[index];
        if (row.name != kBodyNames[index] || row.house.empty() ||
            row.branch.empty() || row.mansion.empty() ||
            row.mansion_degree.empty()) {
            std::fprintf(stderr, "body row %zu field mismatch\n", index);
            ++failures;
        }
    }

    auto scene = qizheng::app::build_scene();
    if (scene.root.kind != libliui::xun::Kind::custom ||
        scene.root.leaf != "qizheng.shell" ||
        !scene.root.children.empty() ||
        scene.root.layout.width.mode != libliui::xun::SizeMode::fill ||
        scene.root.layout.height.mode != libliui::xun::SizeMode::fill) {
        std::puts("single page scene mismatch");
        ++failures;
    }
    const auto page_viewport =
        qizheng::app::fit_page_viewport(1620.0f, 880.0f);
    const float expected_scale = std::min(
        1620.0f / qizheng::app::kPageBaseWidth,
        880.0f / qizheng::app::kPageBaseHeight);
    if (!near(page_viewport.scale, expected_scale, 1e-6) ||
        !near(page_viewport.x,
              (1620.0f -
               qizheng::app::kPageBaseWidth * expected_scale) *
                  0.5f,
              1e-4) ||
        !near(page_viewport.y,
              (880.0f -
               qizheng::app::kPageBaseHeight * expected_scale) *
                  0.5f,
              1e-4) ||
        qizheng::app::fit_page_viewport(0.0f, 880.0f).scale != 0.0f ||
        qizheng::app::fit_page_viewport(1620.0f, -1.0f).scale != 0.0f) {
        std::puts("page viewport fit mismatch");
        ++failures;
    }
    const auto width_limited =
        qizheng::app::fit_page_viewport(1280.0f, 720.0f);
    const float width_limited_scale = std::min(
        1280.0f / qizheng::app::kPageBaseWidth,
        720.0f / qizheng::app::kPageBaseHeight);
    if (!near(width_limited.scale, width_limited_scale, 1e-6) ||
        !near(width_limited.x,
              (1280.0f -
               qizheng::app::kPageBaseWidth * width_limited_scale) *
                  0.5f,
              1e-4) ||
        !near(width_limited.y,
              (720.0f -
               qizheng::app::kPageBaseHeight * width_limited_scale) *
                  0.5f,
              1e-4)) {
        std::puts("width-limited page viewport mismatch");
        ++failures;
    }

    auto theme =
        libliui::ui::Theme::create(libliui::ui::ThemeKind::light);
    if (!theme) {
        std::puts("theme creation failed");
        return 1;
    }
    auto engine = libliui::xun::Engine::create();
    if (!engine) {
        std::puts("xun engine creation failed");
        return 1;
    }
    libliui::xun::DrawResources resources;
    qizheng::app::ShellState shell_state;
    qizheng::app::ChartInputCurrent input_current;
    qizheng::app::ShellViews shell_views{
        &*view, &*western_view, &input_current};
    if (!qizheng::app::register_shell_leaf(
            resources, shell_views, shell_state, *theme) ||
        !resources.leaves.contains("qizheng.shell")) {
        std::puts("shell leaf registration failed");
        ++failures;
    }
    const auto plan =
        engine->solve(*theme, scene, {1620.0f, 880.0f});
    if (!plan) {
        std::puts("xun solve failed");
        return 1;
    }
    if (!plan->diagnostics.empty()) {
        std::fprintf(stderr, "%zu layout diagnostic(s)\n",
                     plan->diagnostics.size());
        for (const auto& diagnostic : plan->diagnostics) {
            std::fprintf(stderr, "  node=%s: %s (required %.1f, available %.1f)\n",
                         diagnostic.node.c_str(),
                         diagnostic.message.c_str(),
                         static_cast<double>(diagnostic.required),
                         static_cast<double>(diagnostic.available));
        }
        ++failures;
    }
    if (plan->root.kind != libliui::xun::Kind::custom ||
        plan->root.id != "root" ||
        !near(plan->root.box.width, 1620.0, 1e-3) ||
        !near(plan->root.box.height, 880.0, 1e-3)) {
        std::puts("solved page geometry mismatch");
        ++failures;
    }

    const auto menu_items =
        qizheng::app::chart_menu_items(qizheng::app::ChartKind::Qizheng);
    if (menu_items[0].label != "七政四余" ||
        menu_items[1].label != "西洋占星" ||
        menu_items[2].label != "太阳返照" ||
        menu_items[3].label != "太阴返照" ||
        menu_items[4].label != "流年" ||
        menu_items[5].label != "推运" ||
        menu_items[6].label != "组合盘" ||
        menu_items[7].label != "关系盘" ||
        menu_items[8].label != "太阳弧角" ||
        menu_items[9].label != "比较盘" ||
        menu_items[0].flags != libliui::ui::MenuItemFlag::checked ||
        menu_items[1].flags != libliui::ui::MenuItemFlag::none ||
        menu_items[2].flags != libliui::ui::MenuItemFlag::none ||
        menu_items[3].flags != libliui::ui::MenuItemFlag::none ||
        menu_items[4].flags != libliui::ui::MenuItemFlag::none ||
        menu_items[5].flags != libliui::ui::MenuItemFlag::none ||
        menu_items[6].flags != libliui::ui::MenuItemFlag::none ||
        menu_items[7].flags != libliui::ui::MenuItemFlag::none ||
        menu_items[8].flags != libliui::ui::MenuItemFlag::none ||
        menu_items[9].flags != libliui::ui::MenuItemFlag::none) {
        std::puts("chart menu items mismatch");
        ++failures;
    }
    qizheng::app::ShellState menu_state;
    menu_state.button_rect = {10.0f, 5.0f, 160.0f, 30.0f};
    libliui::core::PointerEvent button_press;
    button_press.type = libliui::core::PointerEventType::press;
    button_press.button = libliui::core::PointerButton::left;
    button_press.x = 40.0f;
    button_press.y = 18.0f;
    if (!qizheng::app::handle_shell_pointer(menu_state, shell_views,
                                            button_press) ||
        !menu_state.menu_open) {
        std::puts("chart menu did not open");
        ++failures;
    }
    menu_state.menu_rect = {10.0f, 39.0f, 180.0f, 360.0f};
    const auto open_items =
        qizheng::app::chart_menu_items(menu_state.kind);
    const libliui::ui::MenuDesc open_menu{open_items, -1, -1};
    const auto second_item = libliui::ui::menu_item_rect(
        open_menu, menu_state.menu_rect, 1);
    if (!second_item) {
        std::puts("chart menu geometry failed");
        ++failures;
    } else {
        libliui::core::PointerEvent item_press;
        item_press.type = libliui::core::PointerEventType::press;
        item_press.button = libliui::core::PointerButton::left;
        item_press.x = second_item->x + second_item->width * 0.5f;
        item_press.y = second_item->y + second_item->height * 0.5f;
        if (!qizheng::app::handle_shell_pointer(menu_state, shell_views,
                                                item_press) ||
            menu_state.kind != qizheng::app::ChartKind::Western ||
            menu_state.menu_open) {
            std::puts("chart menu item did not select western chart");
            ++failures;
        }
    }
    menu_state.menu_open = true;
    const auto solar_item = libliui::ui::menu_item_rect(
        open_menu, menu_state.menu_rect, 2);
    const auto lunar_item = libliui::ui::menu_item_rect(
        open_menu, menu_state.menu_rect, 3);
    const auto transit_item = libliui::ui::menu_item_rect(
        open_menu, menu_state.menu_rect, 4);
    const auto progression_item = libliui::ui::menu_item_rect(
        open_menu, menu_state.menu_rect, 5);
    const auto composite_item = libliui::ui::menu_item_rect(
        open_menu, menu_state.menu_rect, 6);
    const auto relationship_item = libliui::ui::menu_item_rect(
        open_menu, menu_state.menu_rect, 7);
    const auto solar_arc_item = libliui::ui::menu_item_rect(
        open_menu, menu_state.menu_rect, 8);
    const auto comparison_item = libliui::ui::menu_item_rect(
        open_menu, menu_state.menu_rect, 9);
    if (!solar_item || !lunar_item || !transit_item ||
        !progression_item || !composite_item || !relationship_item ||
        !solar_arc_item || !comparison_item) {
        std::puts("return chart menu geometry failed");
        ++failures;
    } else {
        libliui::core::PointerEvent solar_press;
        solar_press.type = libliui::core::PointerEventType::press;
        solar_press.button = libliui::core::PointerButton::left;
        solar_press.x = solar_item->x + solar_item->width * 0.5f;
        solar_press.y = solar_item->y + solar_item->height * 0.5f;
        if (!qizheng::app::handle_shell_pointer(
                menu_state, shell_views, solar_press) ||
            menu_state.kind !=
                qizheng::app::ChartKind::WesternSolarReturn ||
            menu_state.menu_open) {
            std::puts("chart menu item did not select solar return");
            ++failures;
        }
        menu_state.menu_open = true;
        libliui::core::PointerEvent lunar_press;
        lunar_press.type = libliui::core::PointerEventType::press;
        lunar_press.button = libliui::core::PointerButton::left;
        lunar_press.x = lunar_item->x + lunar_item->width * 0.5f;
        lunar_press.y = lunar_item->y + lunar_item->height * 0.5f;
        if (!qizheng::app::handle_shell_pointer(
                menu_state, shell_views, lunar_press) ||
            menu_state.kind !=
                qizheng::app::ChartKind::WesternLunarReturn ||
            menu_state.menu_open) {
            std::puts("chart menu item did not select lunar return");
            ++failures;
        }
        menu_state.menu_open = true;
        libliui::core::PointerEvent transit_press;
        transit_press.type = libliui::core::PointerEventType::press;
        transit_press.button = libliui::core::PointerButton::left;
        transit_press.x =
            transit_item->x + transit_item->width * 0.5f;
        transit_press.y =
            transit_item->y + transit_item->height * 0.5f;
        if (!qizheng::app::handle_shell_pointer(
                menu_state, shell_views, transit_press) ||
            menu_state.kind !=
                qizheng::app::ChartKind::WesternTransit ||
            menu_state.menu_open) {
            std::puts("chart menu item did not select transit");
            ++failures;
        }
        menu_state.menu_open = true;
        libliui::core::PointerEvent progression_press;
        progression_press.type = libliui::core::PointerEventType::press;
        progression_press.button = libliui::core::PointerButton::left;
        progression_press.x =
            progression_item->x + progression_item->width * 0.5f;
        progression_press.y =
            progression_item->y + progression_item->height * 0.5f;
        if (!qizheng::app::handle_shell_pointer(
                menu_state, shell_views, progression_press) ||
            menu_state.kind !=
                qizheng::app::ChartKind::WesternProgression ||
            menu_state.menu_open) {
            std::puts("chart menu item did not select progression");
            ++failures;
        }
        menu_state.menu_open = true;
        libliui::core::PointerEvent composite_press;
        composite_press.type = libliui::core::PointerEventType::press;
        composite_press.button = libliui::core::PointerButton::left;
        composite_press.x =
            composite_item->x + composite_item->width * 0.5f;
        composite_press.y =
            composite_item->y + composite_item->height * 0.5f;
        if (!qizheng::app::handle_shell_pointer(
                menu_state, shell_views, composite_press) ||
            menu_state.kind !=
                qizheng::app::ChartKind::WesternComposite ||
            menu_state.menu_open) {
            std::puts("chart menu item did not select composite");
            ++failures;
        }
        menu_state.menu_open = true;
        libliui::core::PointerEvent relationship_press;
        relationship_press.type =
            libliui::core::PointerEventType::press;
        relationship_press.button =
            libliui::core::PointerButton::left;
        relationship_press.x =
            relationship_item->x + relationship_item->width * 0.5f;
        relationship_press.y =
            relationship_item->y + relationship_item->height * 0.5f;
        if (!qizheng::app::handle_shell_pointer(
                menu_state, shell_views, relationship_press) ||
            menu_state.kind !=
                qizheng::app::ChartKind::WesternRelationship ||
            menu_state.menu_open) {
            std::puts("chart menu item did not select relationship");
            ++failures;
        }
        menu_state.menu_open = true;
        libliui::core::PointerEvent solar_arc_press;
        solar_arc_press.type =
            libliui::core::PointerEventType::press;
        solar_arc_press.button =
            libliui::core::PointerButton::left;
        solar_arc_press.x =
            solar_arc_item->x + solar_arc_item->width * 0.5f;
        solar_arc_press.y =
            solar_arc_item->y + solar_arc_item->height * 0.5f;
        if (!qizheng::app::handle_shell_pointer(
                menu_state, shell_views, solar_arc_press) ||
            menu_state.kind !=
                qizheng::app::ChartKind::WesternSolarArc ||
            menu_state.menu_open) {
            std::puts("chart menu item did not select solar arc");
            ++failures;
        }
        menu_state.menu_open = true;
        libliui::core::PointerEvent comparison_press;
        comparison_press.type =
            libliui::core::PointerEventType::press;
        comparison_press.button =
            libliui::core::PointerButton::left;
        comparison_press.x =
            comparison_item->x + comparison_item->width * 0.5f;
        comparison_press.y =
            comparison_item->y + comparison_item->height * 0.5f;
        if (!qizheng::app::handle_shell_pointer(
                menu_state, shell_views, comparison_press) ||
            menu_state.kind !=
                qizheng::app::ChartKind::WesternComparison ||
            menu_state.menu_open) {
            std::puts("chart menu item did not select comparison");
            ++failures;
        }
    }
    menu_state.menu_open = true;
    if (!qizheng::app::handle_shell_key(
            menu_state, key_event(XKB_KEY_Escape)) ||
        menu_state.menu_open) {
        std::puts("Escape did not close chart menu");
        ++failures;
    }
    menu_state.menu_open = true;
    libliui::core::PointerEvent outside_press;
    outside_press.type = libliui::core::PointerEventType::press;
    outside_press.button = libliui::core::PointerButton::left;
    outside_press.x = 900.0f;
    outside_press.y = 500.0f;
    if (!qizheng::app::handle_shell_pointer(menu_state, shell_views,
                                            outside_press) ||
        menu_state.menu_open) {
        std::puts("outside click did not close chart menu");
        ++failures;
    }
    qizheng::app::ShellState kind_state;
    kind_state.menu_open = true;
    if (!qizheng::app::select_chart_kind(
            kind_state, qizheng::app::ChartKind::Western) ||
        kind_state.kind != qizheng::app::ChartKind::Western ||
        kind_state.menu_open ||
        qizheng::app::select_chart_kind(
            kind_state, qizheng::app::ChartKind::Western)) {
        std::puts("select_chart_kind state transition mismatch");
        ++failures;
    }

    {
        qizheng::app::ChartInputDraft draft;
        draft.time_text = "2025-08-01T12:00:00";
        draft.time_basis = qizheng::CivilTimeBasis::Utc;
        draft.latitude_text = "39.9042";
        draft.longitude_text = "116.4074";
        draft.house_system = qizheng::western::HouseSystem::WholeSign;
        draft.day_birth = false;
        draft.year_pillar_text = "甲子";
        draft.month_branch_text = "寅";
        draft.hour_branch_text = "戌";
        draft.flow_age_text = " 15 ";
        draft.return_target_text = "2026-08-01T12:00:00";
        draft.target_time_text = "2026-09-01T12:00:00";
        const auto parsed_input =
            qizheng::app::parse_chart_input(draft);
        const auto expected_time = qizheng::app::resolve_civil_time(
            qizheng::CivilDateTime{2025, 8, 1, 12, 0, 0},
            qizheng::CivilTimeBasis::Utc);
        if (!parsed_input || !parsed_input->time_given ||
            parsed_input->local_time_given ||
            !parsed_input->year_pillar ||
            qizheng::pillar_name(*parsed_input->year_pillar) != "甲子" ||
            !parsed_input->month_branch ||
            *parsed_input->month_branch != qizheng::EarthlyBranch::Yin ||
            !parsed_input->hour_branch ||
            *parsed_input->hour_branch != qizheng::EarthlyBranch::Xu ||
            parsed_input->time_basis != qizheng::CivilTimeBasis::Utc ||
            !near(parsed_input->location.latitude_deg, 39.9042, 1e-12) ||
            !near(parsed_input->location.longitude_deg, 116.4074, 1e-12) ||
            !expected_time ||
            !near(parsed_input->time_jd.jd_tdb, expected_time->jd_tdb,
                  1e-12) ||
            !near(parsed_input->time_jd.jd_ut1, expected_time->jd_ut1,
                  1e-12) ||
            parsed_input->day_birth ||
            !parsed_input->flow_age || *parsed_input->flow_age != 15 ||
            !parsed_input->return_target_given ||
            parsed_input->return_target.year != 2026 ||
            parsed_input->return_target.month != 8 ||
            parsed_input->return_target.day != 1 ||
            parsed_input->return_target.hour != 12 ||
            !parsed_input->target_time_given ||
            parsed_input->target_time.year != 2026 ||
            parsed_input->target_time.month != 9 ||
            parsed_input->target_time.day != 1 ||
            parsed_input->target_time.hour != 12 ||
            parsed_input->house_system !=
                qizheng::western::HouseSystem::WholeSign) {
            std::puts("chart input parse mismatch");
            ++failures;
        }
        qizheng::app::ChartInputDraft keep_draft;
        keep_draft.latitude_text = "-33.4489";
        keep_draft.longitude_text = "-70.6693";
        const auto keep_input =
            qizheng::app::parse_chart_input(keep_draft);
        if (!keep_input || keep_input->time_given ||
            keep_input->local_time_given ||
            keep_input->year_pillar || keep_input->month_branch ||
            keep_input->hour_branch ||
            keep_input->flow_age ||
            keep_input->return_target_given ||
            keep_input->target_time_given ||
            !near(keep_input->location.latitude_deg, -33.4489, 1e-12) ||
            !near(keep_input->location.longitude_deg, -70.6693, 1e-12)) {
            std::puts("empty chart time should keep current time");
            ++failures;
        }
        qizheng::app::ChartInputDraft bad_latitude;
        bad_latitude.latitude_text = "90";
        bad_latitude.longitude_text = "116";
        const auto bad_latitude_result =
            qizheng::app::parse_chart_input(bad_latitude);
        qizheng::app::ChartInputDraft bad_longitude;
        bad_longitude.latitude_text = "39";
        bad_longitude.longitude_text = "181";
        const auto bad_longitude_result =
            qizheng::app::parse_chart_input(bad_longitude);
        qizheng::app::ChartInputDraft bad_time;
        bad_time.time_text = "2025-08-01";
        bad_time.latitude_text = "39";
        bad_time.longitude_text = "116";
        const auto bad_time_result =
            qizheng::app::parse_chart_input(bad_time);
        qizheng::app::ChartInputDraft bad_number;
        bad_number.latitude_text = "abc";
        bad_number.longitude_text = "116";
        const auto bad_number_result =
            qizheng::app::parse_chart_input(bad_number);
        qizheng::app::ChartInputDraft four_draft;
        four_draft.local_time_text = "2025-08-01T12:00:00";
        four_draft.latitude_text = "39";
        four_draft.longitude_text = "116";
        const auto four_input =
            qizheng::app::parse_chart_input(four_draft);
        qizheng::app::ChartInputDraft ascii_draft;
        ascii_draft.latitude_text = "39";
        ascii_draft.longitude_text = "116";
        ascii_draft.year_pillar_text = "GUIHAI";
        ascii_draft.month_branch_text = "chou";
        ascii_draft.hour_branch_text = "xu";
        const auto ascii_input =
            qizheng::app::parse_chart_input(ascii_draft);
        qizheng::app::ChartInputDraft bad_year_pair;
        bad_year_pair.latitude_text = "39";
        bad_year_pair.longitude_text = "116";
        bad_year_pair.year_pillar_text = "甲丑";
        const auto bad_year_pair_result =
            qizheng::app::parse_chart_input(bad_year_pair);
        qizheng::app::ChartInputDraft bad_month_branch;
        bad_month_branch.latitude_text = "39";
        bad_month_branch.longitude_text = "116";
        bad_month_branch.month_branch_text = "甲";
        const auto bad_month_branch_result =
            qizheng::app::parse_chart_input(bad_month_branch);
        qizheng::app::ChartInputDraft bad_hour_branch;
        bad_hour_branch.latitude_text = "39";
        bad_hour_branch.longitude_text = "116";
        bad_hour_branch.hour_branch_text = "甲";
        const auto bad_hour_branch_result =
            qizheng::app::parse_chart_input(bad_hour_branch);
        qizheng::app::ChartInputDraft four_ignores_direct = four_draft;
        four_ignores_direct.year_pillar_text = "甲子";
        four_ignores_direct.month_branch_text = "寅";
        four_ignores_direct.hour_branch_text = "戌";
        const auto four_ignores_direct_result =
            qizheng::app::parse_chart_input(four_ignores_direct);
        qizheng::app::ChartInputDraft bad_local_format = four_draft;
        bad_local_format.local_time_text = "2025-08-01";
        const auto bad_local_format_result =
            qizheng::app::parse_chart_input(bad_local_format);
        qizheng::app::ChartInputDraft bad_local_date = four_draft;
        bad_local_date.local_time_text = "2025-02-30T12:00:00";
        const auto bad_local_date_result =
            qizheng::app::parse_chart_input(bad_local_date);
        const auto bad_flow_age = [](std::string_view text) {
            qizheng::app::ChartInputDraft draft;
            draft.latitude_text = "39";
            draft.longitude_text = "116";
            draft.flow_age_text = text;
            return qizheng::app::parse_chart_input(draft);
        };
        const auto zero_flow_age = bad_flow_age("0");
        const auto abc_flow_age = bad_flow_age("abc");
        const auto fraction_flow_age = bad_flow_age("1.5");
        const auto negative_flow_age = bad_flow_age("-1");
        const auto empty_flow_age = bad_flow_age("");
        const auto return_target_parse =
            [](std::string_view text) {
                qizheng::app::ChartInputDraft draft;
                draft.latitude_text = "39";
                draft.longitude_text = "116";
                draft.return_target_text = text;
                return qizheng::app::parse_chart_input(draft);
            };
        const auto invalid_return_target =
            return_target_parse("not-a-time");
        const auto invalid_target_date =
            return_target_parse("2025-02-30T12:00:00");
        const auto empty_return_target = return_target_parse("");
        const auto target_time_parse =
            [](std::string_view text) {
                qizheng::app::ChartInputDraft draft;
                draft.latitude_text = "39";
                draft.longitude_text = "116";
                draft.target_time_text = text;
                return qizheng::app::parse_chart_input(draft);
            };
        const auto invalid_target_time =
            target_time_parse("not-a-time");
        const auto invalid_transit_date =
            target_time_parse("2025-02-30T12:00:00");
        const auto empty_target_time = target_time_parse("");
        if (bad_latitude_result ||
            !contains(bad_latitude_result.error(), "纬度") ||
            bad_longitude_result ||
            !contains(bad_longitude_result.error(), "经度") ||
            bad_time_result ||
            !contains(bad_time_result.error(), "时刻格式无效") ||
            bad_number_result ||
            !contains(bad_number_result.error(), "纬度格式无效") ||
            !four_input || !four_input->local_time_given ||
            four_input->time_given ||
            qizheng::pillar_name(four_input->four_pillars.year) !=
                "乙巳" ||
            qizheng::pillar_name(four_input->four_pillars.month) !=
                "癸未" ||
            qizheng::pillar_name(four_input->four_pillars.day) !=
                "壬寅" ||
            qizheng::pillar_name(four_input->four_pillars.hour) !=
                "丙午" ||
            bad_local_format_result ||
            !contains(bad_local_format_result.error(),
                      "四柱用时格式无效") ||
            bad_local_date_result ||
            !contains(bad_local_date_result.error(),
                      "四柱用时无效") ||
            !ascii_input || !ascii_input->year_pillar ||
            qizheng::pillar_name(*ascii_input->year_pillar) != "癸亥" ||
            !ascii_input->month_branch ||
            *ascii_input->month_branch != qizheng::EarthlyBranch::Chou ||
            !ascii_input->hour_branch ||
            *ascii_input->hour_branch != qizheng::EarthlyBranch::Xu ||
            bad_year_pair_result ||
            !contains(bad_year_pair_result.error(), "年柱无效") ||
            bad_month_branch_result ||
            !contains(bad_month_branch_result.error(), "月支格式无效") ||
            bad_hour_branch_result ||
            !contains(bad_hour_branch_result.error(), "时支格式无效") ||
            !four_ignores_direct_result ||
            !four_ignores_direct_result->local_time_given ||
            four_ignores_direct_result->year_pillar ||
            four_ignores_direct_result->month_branch ||
            four_ignores_direct_result->hour_branch ||
            qizheng::app::four_pillars_subtitle(
                four_input->four_pillars) !=
                "四柱 乙巳年 · 癸未月 · 壬寅日 · 丙午时" ||
            zero_flow_age ||
            !contains(zero_flow_age.error(), "流年虚岁无效") ||
            abc_flow_age ||
            !contains(abc_flow_age.error(), "流年虚岁无效") ||
            fraction_flow_age ||
            !contains(fraction_flow_age.error(), "流年虚岁无效") ||
            negative_flow_age ||
            !contains(negative_flow_age.error(), "流年虚岁无效") ||
            !empty_flow_age || empty_flow_age->flow_age ||
            invalid_return_target ||
            !contains(invalid_return_target.error(),
                      "返照目标时刻格式无效") ||
            invalid_target_date ||
            !contains(invalid_target_date.error(),
                      "返照目标换算失败") ||
            !empty_return_target ||
            empty_return_target->return_target_given ||
            invalid_target_time ||
            !contains(invalid_target_time.error(),
                      "目标时刻格式无效") ||
            invalid_transit_date ||
            !contains(invalid_transit_date.error(),
                      "目标时刻换算失败") ||
            !empty_target_time ||
            empty_target_time->target_time_given ||
            qizheng::app::format_coordinate(39.9042) != "39.9042" ||
            qizheng::app::format_coordinate(-70.6693) != "-70.6693") {
            std::puts("chart input validation mismatch");
            ++failures;
        }
    }
    {
        qizheng::app::TransitSearchDraft search_draft;
        search_draft.start_text = "2025-08-01T00:00:00";
        search_draft.end_text = "2025-08-31T00:00:00";
        search_draft.body_index = 5;
        const auto search_input =
            qizheng::app::parse_transit_search_input(
                search_draft, qizheng::CivilTimeBasis::Utc);
        const auto expected_start = qizheng::app::resolve_civil_time(
            qizheng::CivilDateTime{2025, 8, 1, 0, 0, 0},
            qizheng::CivilTimeBasis::Utc);
        const auto expected_end = qizheng::app::resolve_civil_time(
            qizheng::CivilDateTime{2025, 8, 31, 0, 0, 0},
            qizheng::CivilTimeBasis::Utc);
        const auto search_ut1 =
            qizheng::app::parse_transit_search_input(
                search_draft, qizheng::CivilTimeBasis::Ut1);
        const auto expected_ut1_start =
            qizheng::app::resolve_civil_time(
                qizheng::CivilDateTime{2025, 8, 1, 0, 0, 0},
                qizheng::CivilTimeBasis::Ut1);
        const auto expected_ut1_end =
            qizheng::app::resolve_civil_time(
                qizheng::CivilDateTime{2025, 8, 31, 0, 0, 0},
                qizheng::CivilTimeBasis::Ut1);
        qizheng::app::TransitSearchDraft empty_start = search_draft;
        empty_start.start_text.clear();
        const auto empty_start_result =
            qizheng::app::parse_transit_search_input(
                empty_start, qizheng::CivilTimeBasis::Utc);
        qizheng::app::TransitSearchDraft empty_end = search_draft;
        empty_end.end_text.clear();
        const auto empty_end_result =
            qizheng::app::parse_transit_search_input(
                empty_end, qizheng::CivilTimeBasis::Utc);
        qizheng::app::TransitSearchDraft malformed_end = search_draft;
        malformed_end.end_text = "2025-08-31";
        const auto malformed_end_result =
            qizheng::app::parse_transit_search_input(
                malformed_end, qizheng::CivilTimeBasis::Utc);
        qizheng::app::TransitSearchDraft bad_start = search_draft;
        bad_start.start_text = "2025-08-01";
        const auto bad_start_result =
            qizheng::app::parse_transit_search_input(
                bad_start, qizheng::CivilTimeBasis::Utc);
        qizheng::app::TransitSearchDraft bad_end = search_draft;
        bad_end.end_text = "2025-07-31T00:00:00";
        const auto bad_end_result =
            qizheng::app::parse_transit_search_input(
                bad_end, qizheng::CivilTimeBasis::Utc);
        qizheng::app::TransitSearchDraft bad_body = search_draft;
        bad_body.body_index = 99;
        const auto bad_body_result =
            qizheng::app::parse_transit_search_input(
                bad_body, qizheng::CivilTimeBasis::Utc);
        if (!search_input || search_input->body_index != 5 ||
            search_input->transit_body != qizheng::Body::Jupiter ||
            search_input->time_basis != qizheng::CivilTimeBasis::Utc ||
            !expected_start || !expected_end ||
            !near(search_input->start_jd.jd_tdb,
                  expected_start->jd_tdb, 1e-12) ||
            !near(search_input->start_jd.jd_ut1,
                  expected_start->jd_ut1, 1e-12) ||
            !near(search_input->end_jd.jd_tdb,
                  expected_end->jd_tdb, 1e-12) ||
            !search_ut1 ||
            search_ut1->time_basis != qizheng::CivilTimeBasis::Ut1 ||
            !expected_ut1_start || !expected_ut1_end ||
            !near(search_ut1->start_jd.jd_tdb,
                  expected_ut1_start->jd_tdb, 1e-12) ||
            !near(search_ut1->end_jd.jd_ut1,
                  expected_ut1_end->jd_ut1, 1e-12) ||
            empty_start_result ||
            !contains(empty_start_result.error(), "起始时刻") ||
            empty_end_result ||
            !contains(empty_end_result.error(), "结束时刻") ||
            malformed_end_result ||
            !contains(malformed_end_result.error(), "结束时刻格式无效") ||
            bad_start_result ||
            !contains(bad_start_result.error(), "起始时刻格式无效") ||
            bad_end_result ||
            !contains(bad_end_result.error(),
                      "结束时刻须不早于起始时刻") ||
            bad_body_result ||
            !contains(bad_body_result.error(), "星体编号无效")) {
            std::puts("transit search input mismatch");
            ++failures;
        }
    }
    {
        qizheng::app::TransitSearchDraft search_draft;
        search_draft.start_text = "2025-08-01T00:00:00";
        search_draft.end_text = "2025-09-01T00:00:00";
        search_draft.body_index = 0;
        const auto parsed =
            qizheng::app::parse_transit_search_input(
                search_draft, qizheng::CivilTimeBasis::Utc);
        const auto result = parsed
            ? qizheng::app::make_transit_search_result(
                  provider, western_view->chart, *parsed)
            : std::expected<qizheng::app::TransitSearchResult,
                            std::string>(
                  std::unexpected(parsed.error()));
        const auto domain = parsed
            ? qizheng::western::find_transit_aspects(
                  provider, western_view->chart, qizheng::Body::Sun,
                  parsed->start_jd.jd_tdb, parsed->end_jd.jd_tdb)
            : std::expected<
                  std::vector<qizheng::western::TransitAspectEvent>,
                  std::string>(
                  std::unexpected("transit search parse failed"));
        bool rows_ok = result && domain &&
                       result->rows.size() == domain->size() &&
                       !result->rows.empty() &&
                       contains(result->summary, "太阳") &&
                       contains(result->summary,
                                "共 " +
                                    std::to_string(domain->size()) +
                                    " 条") &&
                       contains(result->summary, "输入 UTC") &&
                       contains(result->summary, "事件 UT1");
        for (std::size_t index = 0;
             result && domain && index < result->rows.size() &&
             index < domain->size();
             ++index) {
            if (!contains(result->rows[index], " UT1  流日→") ||
                !contains(result->rows[index],
                          qizheng::western::aspect_name(
                              (*domain)[index].kind)) ||
                !contains(result->rows[index], "°")) {
                rows_ok = false;
            }
        }
        if (!rows_ok ||
            (result && result->rows.size() != domain->size())) {
            std::puts("transit search result mismatch");
            ++failures;
        }
    }
    {
        qizheng::app::TransitSearchDraft search_draft;
        search_draft.start_text = "2032-08-01T00:00:00";
        search_draft.end_text = "2034-08-01T00:00:00";
        search_draft.body_index = 0;
        const auto parsed =
            qizheng::app::parse_transit_search_input(
                search_draft, qizheng::CivilTimeBasis::Utc);
        const auto result = parsed
            ? qizheng::app::make_progression_search_result(
                  provider, western_view->chart, *parsed)
            : std::expected<qizheng::app::TransitSearchResult,
                            std::string>(
                  std::unexpected(parsed.error()));
        qizheng::western::ProgressionSearchOptions domain_options;
        domain_options.progression.allow_converse = true;
        const auto domain = parsed
            ? qizheng::western::find_progression_aspects(
                  provider, western_view->chart, qizheng::Body::Sun,
                  parsed->start_jd.jd_tdb, parsed->end_jd.jd_tdb,
                  domain_options)
            : std::expected<
                  std::vector<qizheng::western::ProgressionAspectEvent>,
                  std::string>(
                  std::unexpected("progression search parse failed"));
        bool rows_ok = result && domain &&
                       result->rows.size() == domain->size() &&
                       !result->rows.empty() &&
                       contains(result->summary, "推运 太阳") &&
                       contains(result->summary,
                                "共 " +
                                    std::to_string(domain->size()) +
                                    " 条") &&
                       contains(result->summary, "输入 UTC") &&
                       contains(result->summary, "事件 UT1");
        for (std::size_t index = 0;
             result && domain && index < result->rows.size() &&
             index < domain->size();
             ++index) {
            if (!contains(result->rows[index], " UT1  推日→") ||
                !contains(result->rows[index],
                          qizheng::western::aspect_name(
                              (*domain)[index].kind)) ||
                !contains(result->rows[index], "°") ||
                !contains(result->rows[index], "年")) {
                rows_ok = false;
            }
        }
        if (!rows_ok ||
            (result && result->rows.size() != domain->size())) {
            std::puts("progression search result mismatch");
            ++failures;
        }
    }
    {
        qizheng::app::TransitSearchDraft search_draft;
        search_draft.start_text = "2032-08-01T00:00:00";
        search_draft.end_text = "2034-08-01T00:00:00";
        search_draft.body_index = 0;
        const auto parsed =
            qizheng::app::parse_transit_search_input(
                search_draft, qizheng::CivilTimeBasis::Utc);
        const auto result = parsed
            ? qizheng::app::make_solar_arc_search_result(
                  provider, western_view->chart, *parsed)
            : std::expected<qizheng::app::TransitSearchResult,
                            std::string>(
                  std::unexpected(parsed.error()));
        const auto domain = parsed
            ? qizheng::western::find_solar_arc_aspects(
                  provider, western_view->chart, qizheng::Body::Sun,
                  parsed->start_jd.jd_tdb, parsed->end_jd.jd_tdb)
            : std::expected<
                  std::vector<qizheng::western::SolarArcAspectEvent>,
                  std::string>(
                  std::unexpected("solar arc search parse failed"));
        bool rows_ok = result && domain &&
                       result->rows.size() == domain->size() &&
                       !result->rows.empty() &&
                       contains(result->summary, "太阳弧 太阳") &&
                       contains(result->summary,
                                "共 " +
                                    std::to_string(domain->size()) +
                                    " 条") &&
                       contains(result->summary, "输入 UTC") &&
                       contains(result->summary, "事件 UT1");
        for (std::size_t index = 0;
             result && domain && index < result->rows.size() &&
             index < domain->size();
             ++index) {
            if (!contains(result->rows[index], " UT1  弧日→") ||
                !contains(result->rows[index],
                          qizheng::western::aspect_name(
                              (*domain)[index].kind)) ||
                !contains(result->rows[index], "°") ||
                !contains(result->rows[index], "弧 ")) {
                rows_ok = false;
            }
        }
        if (!rows_ok ||
            (result && result->rows.size() != domain->size())) {
            std::puts("solar arc search result mismatch");
            ++failures;
        }
    }
    {
        qizheng::app::ShellState search_state;
        search_state.transit_search_body = 99;
        const auto search_draft =
            qizheng::app::shell_transit_search_draft(search_state);
        if (search_draft.body_index != 9 ||
            !search_draft.start_text.empty() ||
            !search_draft.end_text.empty()) {
            std::puts("transit search draft mismatch");
            ++failures;
        }
    }
    {
        qizheng::app::PartnerInputDraft partner_draft;
        partner_draft.time_text = "2010-05-15T08:30:00";
        partner_draft.time_basis = qizheng::CivilTimeBasis::Utc;
        partner_draft.latitude_text = "31.2304";
        partner_draft.longitude_text = "121.4737";
        const auto partner_input =
            qizheng::app::parse_partner_input(partner_draft);
        qizheng::app::PartnerInputDraft empty_partner_draft;
        const auto empty_partner =
            qizheng::app::parse_partner_input(empty_partner_draft);
        qizheng::app::PartnerInputDraft bad_partner_time;
        bad_partner_time.time_text = "bad";
        const auto bad_time_result =
            qizheng::app::parse_partner_input(bad_partner_time);
        qizheng::app::PartnerInputDraft bad_partner_latitude;
        bad_partner_latitude.latitude_text = "90";
        const auto bad_latitude_result =
            qizheng::app::parse_partner_input(bad_partner_latitude);
        qizheng::app::PartnerInputDraft bad_partner_longitude;
        bad_partner_longitude.longitude_text = "181";
        const auto bad_longitude_result =
            qizheng::app::parse_partner_input(
                bad_partner_longitude);
        qizheng::app::PartnerInputDraft bad_partner_number;
        bad_partner_number.latitude_text = "abc";
        const auto bad_number_result =
            qizheng::app::parse_partner_input(bad_partner_number);
        if (!partner_input || !partner_input->time_given ||
            !partner_input->latitude_deg ||
            !near(*partner_input->latitude_deg, 31.2304, 1e-12) ||
            !partner_input->longitude_deg ||
            !near(*partner_input->longitude_deg, 121.4737, 1e-12) ||
            !empty_partner || empty_partner->time_given ||
            empty_partner->latitude_deg ||
            empty_partner->longitude_deg ||
            bad_time_result ||
            !contains(bad_time_result.error(),
                      "第二盘时刻格式无效") ||
            bad_latitude_result ||
            !contains(bad_latitude_result.error(),
                      "第二盘纬度超出范围") ||
            bad_longitude_result ||
            !contains(bad_longitude_result.error(),
                      "第二盘经度超出范围") ||
            bad_number_result ||
            !contains(bad_number_result.error(),
                      "第二盘纬度格式无效")) {
            std::puts("partner input validation mismatch");
            ++failures;
        }
    }
    {
        qizheng::app::CompositeInputDraft draft;
        draft.use_reference_place = true;
        draft.latitude_text = "22.3193";
        draft.longitude_text = "114.1694";
        const auto parsed =
            qizheng::app::parse_composite_input(draft);
        qizheng::app::CompositeInputDraft empty_midpoint;
        const auto midpoint_empty =
            qizheng::app::parse_composite_input(empty_midpoint);
        qizheng::app::CompositeInputDraft midpoint_place;
        midpoint_place.latitude_text = " -12.5 ";
        midpoint_place.longitude_text = "130.25";
        const auto saved_place =
            qizheng::app::parse_composite_input(midpoint_place);
        qizheng::app::CompositeInputDraft reference_empty;
        reference_empty.use_reference_place = true;
        const auto missing_reference =
            qizheng::app::parse_composite_input(reference_empty);
        qizheng::app::CompositeInputDraft partial;
        partial.latitude_text = "22.3";
        const auto partial_result =
            qizheng::app::parse_composite_input(partial);
        qizheng::app::CompositeInputDraft bad_latitude;
        bad_latitude.latitude_text = "abc";
        bad_latitude.longitude_text = "0";
        const auto bad_latitude_result =
            qizheng::app::parse_composite_input(bad_latitude);
        qizheng::app::CompositeInputDraft bad_longitude;
        bad_longitude.latitude_text = "0";
        bad_longitude.longitude_text = "181";
        const auto bad_longitude_result =
            qizheng::app::parse_composite_input(bad_longitude);
        qizheng::app::CompositeInputDraft bad_reference_latitude;
        bad_reference_latitude.use_reference_place = true;
        bad_reference_latitude.latitude_text = "90";
        bad_reference_latitude.longitude_text = "0";
        const auto bad_reference_latitude_result =
            qizheng::app::parse_composite_input(
                bad_reference_latitude);
        if (!parsed || !parsed->use_reference_place ||
            !parsed->reference_location ||
            !near(parsed->reference_location->latitude_deg, 22.3193,
                  1e-12) ||
            !near(parsed->reference_location->longitude_deg, 114.1694,
                  1e-12) ||
            !midpoint_empty || midpoint_empty->use_reference_place ||
            midpoint_empty->reference_location ||
            !saved_place || saved_place->use_reference_place ||
            !saved_place->reference_location ||
            !near(saved_place->reference_location->latitude_deg, -12.5,
                  1e-12) ||
            !near(saved_place->reference_location->longitude_deg, 130.25,
                  1e-12) ||
            missing_reference ||
            !contains(missing_reference.error(),
                      "参考地点宫头法需要填写参考地点纬度与经度") ||
            partial_result ||
            !contains(partial_result.error(), "须同时填写") ||
            bad_latitude_result ||
            !contains(bad_latitude_result.error(),
                      "参考地点纬度格式无效") ||
            bad_longitude_result ||
            !contains(bad_longitude_result.error(),
                      "参考地点经度超出范围") ||
            bad_reference_latitude_result ||
            !contains(bad_reference_latitude_result.error(),
                      "参考地点纬度超出范围")) {
            std::puts("composite input validation mismatch");
            ++failures;
        }
    }

    {
        const auto press_at = [](float x, float y) {
            libliui::core::PointerEvent event;
            event.type = libliui::core::PointerEventType::press;
            event.button = libliui::core::PointerButton::left;
            event.x = x;
            event.y = y;
            return event;
        };
        const auto center = [](const libliui::core::Rect& rect) {
            return std::pair{rect.x + rect.width * 0.5f,
                             rect.y + rect.height * 0.5f};
        };
        const auto scroll_at = [](float x, float y, float delta,
                                  std::uint32_t mods) {
            libliui::core::PointerEvent event;
            event.type = libliui::core::PointerEventType::scroll;
            event.x = x;
            event.y = y;
            event.scroll_y = delta;
            event.wheel = true;
            event.mods = mods;
            return event;
        };
        qizheng::app::ChartInputCurrent panel_current;
        panel_current.has_civil_time = true;
        panel_current.civil_time_text = "2025-08-01 12:00:00";
        panel_current.local_time_text = "2025-08-01 12:00:00";
        panel_current.location = beijing;
        panel_current.house_system =
            qizheng::western::HouseSystem::WholeSign;
        panel_current.day_birth = false;
        panel_current.flow_age = 15;
        panel_current.return_target_text = "2026-08-01 12:00:00";
        panel_current.target_time_text = "2026-09-01 12:00:00";
        panel_current.current_year_pillar_text = "甲子";
        panel_current.current_month_branch_text = "寅";
        panel_current.current_hour_branch_text = "戌";
        qizheng::app::ShellViews panel_views{
            &*view, &*western_view, &panel_current};
        qizheng::app::ShellState panel_state;
        panel_state.button_rect = {14.0f, 5.0f, 149.0f, 30.0f};
        panel_state.input_button_rect = {171.0f, 5.0f, 93.0f, 30.0f};
        panel_state.input_panel_rect = {171.0f, 39.0f, 540.0f, 672.0f};
        const auto input_press = press_at(200.0f, 20.0f);
        if (!qizheng::app::handle_shell_pointer(panel_state, panel_views,
                                                input_press) ||
            !panel_state.input_open ||
            !panel_state.input_edits[0].has_value() ||
            !panel_state.input_edits[1].has_value() ||
            !panel_state.input_edits[2].has_value() ||
            !panel_state.input_edits[3].has_value() ||
            !panel_state.input_edits[4].has_value() ||
            !panel_state.input_edits[5].has_value() ||
            !panel_state.input_edits[6].has_value() ||
            !panel_state.input_edits[7].has_value() ||
            !panel_state.input_edits[8].has_value() ||
            !panel_state.input_edits[9].has_value()) {
            std::puts("time/location panel did not open");
            ++failures;
        }
        const auto panel_layout =
            qizheng::app::shell_input_layout(panel_state.input_panel_rect);
        const auto prefilled =
            qizheng::app::shell_input_draft(panel_state);
        if (prefilled.time_text != "2025-08-01 12:00:00" ||
            prefilled.local_time_text != "2025-08-01 12:00:00" ||
            !prefilled.year_pillar_text.empty() ||
            !prefilled.month_branch_text.empty() ||
            !prefilled.hour_branch_text.empty() ||
            prefilled.latitude_text != "39.9042" ||
            prefilled.longitude_text != "116.4074" ||
            prefilled.flow_age_text != "15" ||
            prefilled.return_target_text != "2026-08-01 12:00:00" ||
            prefilled.target_time_text != "2026-09-01 12:00:00" ||
            prefilled.time_basis != qizheng::CivilTimeBasis::Utc ||
            prefilled.day_birth ||
            prefilled.house_system !=
                qizheng::western::HouseSystem::WholeSign) {
            std::puts("time/location panel prefill mismatch");
            ++failures;
        }
        const std::time_t current_time = std::time(nullptr);
        const std::tm* current_local =
            std::localtime(&current_time);
        const int current_year =
            current_local != nullptr
                ? current_local->tm_year + 1900
                : 0;
        const int expected_current_age = current_year - 2025 + 1;
        const auto [flow_now_x, flow_now_y] =
            center(panel_layout.flow_age_now_button);
        if (expected_current_age < 1 ||
            !qizheng::app::handle_shell_pointer(
                panel_state, panel_views,
                press_at(flow_now_x, flow_now_y)) ||
            panel_state.input_edits[7]->text() !=
                std::to_string(expected_current_age) ||
            panel_state.input_focus != 7 ||
            !panel_state.input_error.empty()) {
            std::puts("current flow age button mismatch");
            ++failures;
        }
        const auto [scroll_time_x, scroll_time_y] =
            center(panel_layout.time_field);
        if (!qizheng::app::handle_shell_pointer(
                panel_state, panel_views,
                scroll_at(scroll_time_x, scroll_time_y, 1.0f, 0)) ||
            panel_state.input_edits[0]->text() !=
                "2025-08-01 13:00:00" ||
            panel_state.input_focus != 0 ||
            !qizheng::app::handle_shell_pointer(
                panel_state, panel_views,
                scroll_at(scroll_time_x, scroll_time_y, 1.0f,
                          libliui::core::modifier_shift)) ||
            panel_state.input_edits[0]->text() !=
                "2025-08-02 13:00:00" ||
            !qizheng::app::handle_shell_pointer(
                panel_state, panel_views,
                scroll_at(scroll_time_x, scroll_time_y, -1.0f,
                          libliui::core::modifier_shift)) ||
            panel_state.input_edits[0]->text() !=
                "2025-08-01 13:00:00" ||
            !qizheng::app::handle_shell_pointer(
                panel_state, panel_views,
                scroll_at(scroll_time_x, scroll_time_y, -1.0f, 0)) ||
            panel_state.input_edits[0]->text() !=
                "2025-08-01 12:00:00") {
            std::puts("chart time wheel step mismatch");
            ++failures;
        }
        const auto [scroll_local_x, scroll_local_y] =
            center(panel_layout.local_time_field);
        if (!qizheng::app::handle_shell_pointer(
                panel_state, panel_views,
                scroll_at(scroll_local_x, scroll_local_y, 1.0f, 0)) ||
            panel_state.input_edits[1]->text() !=
                "2025-08-01 13:00:00" ||
            panel_state.input_focus != 1 ||
            !qizheng::app::handle_shell_pointer(
                panel_state, panel_views,
                scroll_at(scroll_local_x, scroll_local_y, 1.0f,
                          libliui::core::modifier_shift)) ||
            panel_state.input_edits[1]->text() !=
                "2025-08-02 13:00:00") {
            std::puts("four-pillar time wheel step mismatch");
            ++failures;
        }
        if (!panel_state.input_edits[1]->set_text("")) {
            std::puts("four-pillar time empty setup failed");
            ++failures;
        } else if (!qizheng::app::handle_shell_pointer(
                       panel_state, panel_views,
                       scroll_at(scroll_local_x, scroll_local_y, 1.0f,
                                 0)) ||
                   panel_state.input_edits[1]->text() !=
                       "2025-08-01 13:00:00") {
            std::puts("four-pillar empty time wheel fallback mismatch");
            ++failures;
        } else if (!panel_state.input_edits[1]->set_text(
                       "2025-08-01 12:00:00")) {
            std::puts("four-pillar time restore failed");
            ++failures;
        }
        const auto [time_x, time_y] = center(panel_layout.time_field);
        if (!qizheng::app::handle_shell_pointer(
                panel_state, panel_views, press_at(time_x, time_y)) ||
            panel_state.input_focus != 0) {
            std::puts("time field did not take focus");
            ++failures;
        }
        libliui::core::KeyEvent typed = key_event(XKB_KEY_x);
        typed.text = "x";
        if (!qizheng::app::handle_shell_key(panel_state, typed) ||
            panel_state.input_edits[0]->text() !=
                "2025-08-01 12:00:00x" ||
            !qizheng::app::handle_shell_key(
                panel_state, key_event(XKB_KEY_BackSpace)) ||
            panel_state.input_edits[0]->text() !=
                "2025-08-01 12:00:00") {
            std::puts("panel text editing mismatch");
            ++failures;
        }
        if (!qizheng::app::handle_shell_key(panel_state,
                                            key_event(XKB_KEY_Tab)) ||
            panel_state.input_focus != 1) {
            std::puts("Tab did not move to four-pillar time");
            ++failures;
        }
        libliui::core::KeyEvent local_typed = key_event(XKB_KEY_y);
        local_typed.text = "y";
        if (!qizheng::app::handle_shell_key(panel_state, local_typed) ||
            panel_state.input_edits[1]->text() !=
                "2025-08-01 12:00:00y" ||
            !qizheng::app::handle_shell_key(
                panel_state, key_event(XKB_KEY_BackSpace)) ||
            panel_state.input_edits[1]->text() !=
                "2025-08-01 12:00:00") {
            std::puts("four-pillar time text editing mismatch");
            ++failures;
        }
        bool tab_ok = true;
        for (int expected_focus = 2; expected_focus <= 9;
             ++expected_focus) {
            if (!qizheng::app::handle_shell_key(
                    panel_state, key_event(XKB_KEY_Tab)) ||
                panel_state.input_focus != expected_focus) {
                tab_ok = false;
                break;
            }
        }
        if (tab_ok &&
            (!qizheng::app::handle_shell_key(
                 panel_state, key_event(XKB_KEY_Tab)) ||
             panel_state.input_focus != 0)) {
            tab_ok = false;
        }
        if (!tab_ok) {
            std::puts("Tab did not cycle through all ten fields");
            ++failures;
        }
        if (!panel_state.input_edits[2]->set_text("甲子") ||
            !panel_state.input_edits[3]->set_text("寅") ||
            !panel_state.input_edits[4]->set_text("戌") ||
            qizheng::app::shell_input_draft(panel_state)
                    .year_pillar_text != "甲子" ||
            qizheng::app::shell_input_draft(panel_state)
                    .month_branch_text != "寅" ||
            qizheng::app::shell_input_draft(panel_state)
                    .hour_branch_text != "戌") {
            std::puts("direct year/month/hour branch text mismatch");
            ++failures;
        }
        libliui::core::KeyEvent backward_tab =
            key_event(XKB_KEY_ISO_Left_Tab);
        backward_tab.mods = libliui::core::modifier_shift;
        if (!qizheng::app::handle_shell_key(panel_state, backward_tab) ||
            panel_state.input_focus != 9) {
            std::puts("Shift+Tab did not wrap to transit time");
            ++failures;
        }
        const auto [target_x, target_y] =
            center(panel_layout.return_target_field);
        if (!qizheng::app::handle_shell_pointer(
                panel_state, panel_views, press_at(target_x, target_y)) ||
            panel_state.input_focus != 8) {
            std::puts("return target field did not take focus");
            ++failures;
        }
        const auto [transit_x, transit_y] =
            center(panel_layout.target_time_field);
        if (!qizheng::app::handle_shell_pointer(
                panel_state, panel_views,
                press_at(transit_x, transit_y)) ||
            panel_state.input_focus != 9) {
            std::puts("transit time field did not take focus");
            ++failures;
        }
        const auto [flow_x, flow_y] =
            center(panel_layout.flow_age_field);
        if (!qizheng::app::handle_shell_pointer(
                panel_state, panel_views, press_at(flow_x, flow_y)) ||
            panel_state.input_focus != 7) {
            std::puts("flow age field did not take focus");
            ++failures;
        }
        const auto [year_x, year_y] =
            center(panel_layout.year_pillar_field);
        if (!qizheng::app::handle_shell_pointer(
                panel_state, panel_views, press_at(year_x, year_y)) ||
            panel_state.input_focus != 2) {
            std::puts("year pillar field did not take focus");
            ++failures;
        }
        const auto [month_x, month_y] =
            center(panel_layout.month_branch_field);
        if (!qizheng::app::handle_shell_pointer(
                panel_state, panel_views, press_at(month_x, month_y)) ||
            panel_state.input_focus != 3) {
            std::puts("month branch field did not take focus");
            ++failures;
        }
        const auto [hour_x, hour_y] =
            center(panel_layout.hour_branch_field);
        if (!qizheng::app::handle_shell_pointer(
                panel_state, panel_views, press_at(hour_x, hour_y)) ||
            panel_state.input_focus != 4) {
            std::puts("hour branch field did not take focus");
            ++failures;
        }
        const auto [local_x, local_y] =
            center(panel_layout.local_time_field);
        if (!qizheng::app::handle_shell_pointer(
                panel_state, panel_views,
                press_at(local_x, local_y)) ||
            panel_state.input_focus != 1) {
            std::puts("four-pillar time field did not take focus");
            ++failures;
        }
        const auto basis_x =
            panel_layout.basis_control.x +
            panel_layout.basis_control.width * 0.75f;
        const auto basis_y =
            panel_layout.basis_control.y +
            panel_layout.basis_control.height * 0.5f;
        if (!qizheng::app::handle_shell_pointer(
                panel_state, panel_views, press_at(basis_x, basis_y)) ||
            panel_state.input_time_basis != qizheng::CivilTimeBasis::Ut1) {
            std::puts("UT1 segment did not take effect");
            ++failures;
        }
        const auto house_x =
            panel_layout.house_control.x +
            panel_layout.house_control.width * 0.75f;
        const auto house_y =
            panel_layout.house_control.y +
            panel_layout.house_control.height * 0.5f;
        if (!qizheng::app::handle_shell_pointer(
                panel_state, panel_views, press_at(house_x, house_y)) ||
            panel_state.input_house_system !=
                qizheng::western::HouseSystem::WholeSign) {
            std::puts("house system segment did not take effect");
            ++failures;
        }
        const auto day_x =
            panel_layout.day_control.x +
            panel_layout.day_control.width * 0.25f;
        const auto day_y =
            panel_layout.day_control.y +
            panel_layout.day_control.height * 0.5f;
        if (!qizheng::app::handle_shell_pointer(
                panel_state, panel_views, press_at(day_x, day_y)) ||
            !panel_state.input_day_birth ||
            !qizheng::app::shell_input_draft(panel_state).day_birth) {
            std::puts("day/night segment did not take effect");
            ++failures;
        }
        const auto [year_next_x, year_next_y] =
            center(panel_layout.year_pillar_next);
        const auto [month_prev_x, month_prev_y] =
            center(panel_layout.month_branch_prev);
        const auto [hour_next_x, hour_next_y] =
            center(panel_layout.hour_branch_next);
        (void)qizheng::app::handle_shell_pointer(
            panel_state, panel_views,
            press_at(year_next_x, year_next_y));
        if (panel_state.input_edits[2]->text() != "甲子") {
            std::puts("year step should be disabled with four-pillar time");
            ++failures;
        }
        const auto [picker_year_x, picker_year_y] =
            center(panel_layout.year_pillar_pick);
        (void)qizheng::app::handle_shell_pointer(
            panel_state, panel_views,
            press_at(picker_year_x, picker_year_y));
        if (panel_state.input_picker_field != -1) {
            std::puts("picker should be disabled with four-pillar time");
            ++failures;
        }
        if (!panel_state.input_edits[1]->set_text("") ||
            !panel_state.input_edits[2]->set_text("") ||
            !panel_state.input_edits[3]->set_text("") ||
            !panel_state.input_edits[4]->set_text("")) {
            std::puts("failed to clear direct input fields");
            ++failures;
        }
        if (!qizheng::app::handle_shell_pointer(
                panel_state, panel_views,
                press_at(year_next_x, year_next_y)) ||
            panel_state.input_edits[2]->text() != "乙丑" ||
            panel_state.input_focus != 2 ||
            !qizheng::app::handle_shell_pointer(
                panel_state, panel_views,
                press_at(month_prev_x, month_prev_y)) ||
            panel_state.input_edits[3]->text() != "丑" ||
            panel_state.input_focus != 3 ||
            !qizheng::app::handle_shell_pointer(
                panel_state, panel_views,
                press_at(hour_next_x, hour_next_y)) ||
            panel_state.input_edits[4]->text() != "亥" ||
            panel_state.input_focus != 4) {
            std::puts("input step buttons did not update drafts");
            ++failures;
        }
        const libliui::core::Rect picker_content{0.0f, 0.0f, 1620.0f,
                                                 880.0f};
        const auto click_picker_item =
            [&](const libliui::core::Rect& rect,
                std::size_t index) {
                return qizheng::app::handle_shell_pointer(
                    panel_state, panel_views,
                    press_at(rect.x + rect.width * 0.5f,
                             rect.y + 18.0f +
                                 static_cast<float>(index) * 36.0f));
            };
        (void)qizheng::app::handle_shell_pointer(
            panel_state, panel_views,
            press_at(picker_year_x, picker_year_y));
        if (panel_state.input_picker_field != 2 ||
            panel_state.input_picker_stem != -1) {
            std::puts("year picker did not open at stem stage");
            ++failures;
        } else {
            const auto stem_choices =
                qizheng::app::input_picker_choices(panel_state);
            if (stem_choices.size() != 10 ||
                stem_choices.front().label != "甲" ||
                stem_choices.back().label != "癸" ||
                !stem_choices[1].checked ||
                stem_choices[0].checked) {
                std::puts("year picker stem labels mismatch");
                ++failures;
            }
            panel_state.input_picker_rect =
                qizheng::app::shell_input_picker_rect(
                    panel_layout, picker_content, 2, 10);
            if (!click_picker_item(panel_state.input_picker_rect,
                                   0) ||
                panel_state.input_picker_field != 2 ||
                panel_state.input_picker_stem != 0) {
                std::puts("year picker did not select a stem");
                ++failures;
            }
            const auto branch_choices =
                qizheng::app::input_picker_choices(panel_state);
            if (branch_choices.size() != 6 ||
                branch_choices.front().label != "甲子" ||
                branch_choices.back().label != "甲戌" ||
                branch_choices.front().checked) {
                std::puts("year picker branch labels mismatch");
                ++failures;
            }
            panel_state.input_picker_rect =
                qizheng::app::shell_input_picker_rect(
                    panel_layout, picker_content, 2, 6);
            if (!click_picker_item(panel_state.input_picker_rect,
                                   0) ||
                panel_state.input_edits[2]->text() != "甲子" ||
                panel_state.input_focus != 2 ||
                panel_state.input_picker_field != -1) {
                std::puts("year picker did not select a branch");
                ++failures;
            }
        }
        const auto [picker_month_x, picker_month_y] =
            center(panel_layout.month_branch_pick);
        (void)qizheng::app::handle_shell_pointer(
            panel_state, panel_views,
            press_at(picker_month_x, picker_month_y));
        if (panel_state.input_picker_field != 3) {
            std::puts("month picker did not open");
            ++failures;
        } else {
            const auto month_choices =
                qizheng::app::input_picker_choices(panel_state);
            if (month_choices.size() != 12 ||
                month_choices.front().label != "子" ||
                month_choices.back().label != "亥") {
                std::puts("month picker labels mismatch");
                ++failures;
            }
            panel_state.input_picker_rect =
                qizheng::app::shell_input_picker_rect(
                    panel_layout, picker_content, 3, 12);
            if (!click_picker_item(panel_state.input_picker_rect,
                                   2) ||
                panel_state.input_edits[3]->text() != "寅" ||
                panel_state.input_focus != 3 ||
                panel_state.input_picker_field != -1) {
                std::puts("month picker did not select a branch");
                ++failures;
            }
        }
        const auto [picker_hour_x, picker_hour_y] =
            center(panel_layout.hour_branch_pick);
        (void)qizheng::app::handle_shell_pointer(
            panel_state, panel_views,
            press_at(picker_hour_x, picker_hour_y));
        if (panel_state.input_picker_field != 4) {
            std::puts("hour picker did not open");
            ++failures;
        } else {
            panel_state.input_picker_rect =
                qizheng::app::shell_input_picker_rect(
                    panel_layout, picker_content, 4, 12);
            if (!click_picker_item(panel_state.input_picker_rect,
                                   10) ||
                panel_state.input_edits[4]->text() != "戌" ||
                panel_state.input_focus != 4 ||
                panel_state.input_picker_field != -1) {
                std::puts("hour picker did not select a branch");
                ++failures;
            }
        }
        (void)qizheng::app::handle_shell_pointer(
            panel_state, panel_views,
            press_at(picker_year_x, picker_year_y));
        if (panel_state.input_picker_field != 2) {
            std::puts("year picker did not reopen for Escape");
            ++failures;
        } else if (!qizheng::app::handle_shell_key(
                       panel_state, key_event(XKB_KEY_Escape)) ||
                   panel_state.input_picker_field != -1 ||
                   !panel_state.input_open) {
            std::puts("Escape did not close the picker only");
            ++failures;
        }
        (void)qizheng::app::handle_shell_pointer(
            panel_state, panel_views,
            press_at(picker_month_x, picker_month_y));
        if (panel_state.input_picker_field != 3) {
            std::puts("month picker did not reopen for outside click");
            ++failures;
        } else {
            panel_state.input_picker_rect =
                qizheng::app::shell_input_picker_rect(
                    panel_layout, picker_content, 3, 12);
            if (!qizheng::app::handle_shell_pointer(
                    panel_state, panel_views,
                    press_at(1000.0f, 700.0f)) ||
                panel_state.input_picker_field != -1 ||
                !panel_state.input_open) {
                std::puts("outside click did not close the picker only");
                ++failures;
            }
        }
        const auto [apply_x, apply_y] =
            center(panel_layout.apply_button);
        if (!qizheng::app::handle_shell_pointer(
                panel_state, panel_views, press_at(apply_x, apply_y)) ||
            !panel_state.input_apply_requested) {
            std::puts("Apply did not request input commit");
            ++failures;
        }
        panel_state.input_apply_requested = false;
        if (!qizheng::app::handle_shell_key(
                panel_state, key_event(XKB_KEY_Return)) ||
            !panel_state.input_apply_requested) {
            std::puts("Return did not request input commit");
            ++failures;
        }
        panel_state.input_apply_requested = false;
        const auto [close_x, close_y] =
            center(panel_layout.close_button);
        if (!qizheng::app::handle_shell_pointer(
                panel_state, panel_views, press_at(close_x, close_y)) ||
            panel_state.input_open || panel_state.input_focus != -1) {
            std::puts("Cancel did not close the input panel");
            ++failures;
        }
        (void)qizheng::app::handle_shell_pointer(
            panel_state, panel_views, input_press);
        if (!qizheng::app::handle_shell_key(
                panel_state, key_event(XKB_KEY_Escape)) ||
            panel_state.input_open) {
            std::puts("Escape did not close the input panel");
            ++failures;
        }
        (void)qizheng::app::handle_shell_pointer(
            panel_state, panel_views, input_press);
        if (!qizheng::app::handle_shell_pointer(panel_state, panel_views,
                                                press_at(1000.0f, 700.0f)) ||
            panel_state.input_open) {
            std::puts("outside click did not close the input panel");
            ++failures;
        }
        panel_state.kind = qizheng::app::ChartKind::Western;
        (void)qizheng::app::handle_shell_pointer(
            panel_state, panel_views, input_press);
        if (!qizheng::app::select_chart_kind(
                panel_state, qizheng::app::ChartKind::Western) ||
            panel_state.input_open) {
            std::puts("same-kind selection did not close the input panel");
            ++failures;
        }
        (void)qizheng::app::handle_shell_pointer(
            panel_state, panel_views, input_press);
        if (!qizheng::app::handle_shell_pointer(
                panel_state, panel_views, press_at(40.0f, 18.0f)) ||
            !panel_state.menu_open || panel_state.input_open) {
            std::puts("chart menu should close the input panel");
            ++failures;
        }
    }

    {
        const auto press_at = [](float x, float y) {
            libliui::core::PointerEvent event;
            event.type = libliui::core::PointerEventType::press;
            event.button = libliui::core::PointerButton::left;
            event.x = x;
            event.y = y;
            return event;
        };
        const auto center = [](const libliui::core::Rect& rect) {
            return std::pair{rect.x + rect.width * 0.5f,
                             rect.y + rect.height * 0.5f};
        };
        qizheng::app::ChartInputCurrent no_date_current;
        qizheng::app::ShellViews no_date_views{
            &*view, &*western_view, &no_date_current};
        qizheng::app::ShellState no_date_state;
        no_date_state.button_rect = {14.0f, 5.0f, 149.0f, 30.0f};
        no_date_state.input_button_rect = {171.0f, 5.0f, 93.0f, 30.0f};
        no_date_state.input_panel_rect = {171.0f, 39.0f, 540.0f,
                                          672.0f};
        if (!qizheng::app::handle_shell_pointer(
                no_date_state, no_date_views,
                press_at(200.0f, 20.0f)) ||
            !no_date_state.input_open) {
            std::puts("current flow age panel did not open");
            ++failures;
        }
        const auto no_date_layout =
            qizheng::app::shell_input_layout(
                no_date_state.input_panel_rect);
        const auto [no_date_x, no_date_y] =
            center(no_date_layout.flow_age_now_button);
        if (!qizheng::app::handle_shell_pointer(
                no_date_state, no_date_views,
                press_at(no_date_x, no_date_y)) ||
            !contains(no_date_state.input_error,
                      "星盘时刻没有民用日期") ||
            !no_date_state.input_edits[7]->text().empty() ||
            no_date_state.input_focus == 7) {
            std::puts("current flow age without civil time mismatch");
            ++failures;
        }
        no_date_current.has_civil_time = true;
        no_date_current.civil_time_text = "2025-08-01 12:00:00";
        const std::time_t current_time = std::time(nullptr);
        const std::tm* current_local =
            std::localtime(&current_time);
        const int current_year =
            current_local != nullptr
                ? current_local->tm_year + 1900
                : 0;
        const int expected_current_age = current_year - 2025 + 1;
        if (expected_current_age < 1 ||
            !qizheng::app::handle_shell_pointer(
                no_date_state, no_date_views,
                press_at(no_date_x, no_date_y)) ||
            no_date_state.input_edits[7]->text() !=
                std::to_string(expected_current_age) ||
            !no_date_state.input_error.empty() ||
            no_date_state.input_focus != 7) {
            std::puts(
                "current flow age applied-time fallback mismatch");
            ++failures;
        }
    }

    {
        const auto press_at = [](float x, float y) {
            libliui::core::PointerEvent event;
            event.type = libliui::core::PointerEventType::press;
            event.button = libliui::core::PointerButton::left;
            event.x = x;
            event.y = y;
            return event;
        };
        const auto center = [](const libliui::core::Rect& rect) {
            return std::pair{rect.x + rect.width * 0.5f,
                             rect.y + rect.height * 0.5f};
        };
        qizheng::app::PartnerInputCurrent partner_current;
        partner_current.time_text = "2010-05-15 08:30:00";
        partner_current.time_basis = qizheng::CivilTimeBasis::Utc;
        partner_current.latitude_text = "31.2304";
        partner_current.longitude_text = "121.4737";
        qizheng::app::ShellViews partner_views{
            &*view, &*western_view, shell_views.input};
        partner_views.partner = &partner_current;
        qizheng::app::ShellState partner_state;
        partner_state.button_rect = {14.0f, 5.0f, 149.0f, 30.0f};
        partner_state.input_button_rect = {171.0f, 5.0f, 93.0f, 30.0f};
        partner_state.partner_button_rect = {272.0f, 5.0f, 70.0f, 30.0f};
        partner_state.partner_panel_rect = {272.0f, 39.0f, 540.0f,
                                            310.0f};
        const auto [partner_button_x, partner_button_y] =
            center(partner_state.partner_button_rect);
        if (!qizheng::app::handle_shell_pointer(
                partner_state, partner_views,
                press_at(partner_button_x, partner_button_y)) ||
            !partner_state.partner_open ||
            !partner_state.partner_edits[0].has_value() ||
            !partner_state.partner_edits[1].has_value() ||
            !partner_state.partner_edits[2].has_value()) {
            std::puts("partner panel did not open");
            ++failures;
        }
        const auto partner_layout = qizheng::app::shell_partner_layout(
            partner_state.partner_panel_rect);
        const auto partner_prefilled =
            qizheng::app::shell_partner_input_draft(partner_state);
        if (partner_prefilled.time_text != "2010-05-15 08:30:00" ||
            partner_prefilled.latitude_text != "31.2304" ||
            partner_prefilled.longitude_text != "121.4737" ||
            partner_prefilled.time_basis !=
                qizheng::CivilTimeBasis::Utc) {
            std::puts("partner panel prefill mismatch");
            ++failures;
        }
        const auto [partner_time_x, partner_time_y] =
            center(partner_layout.time_field);
        if (!qizheng::app::handle_shell_pointer(
                partner_state, partner_views,
                press_at(partner_time_x, partner_time_y)) ||
            partner_state.partner_focus != 0) {
            std::puts("partner time field did not take focus");
            ++failures;
        }
        if (!qizheng::app::handle_shell_key(
                partner_state, key_event(XKB_KEY_Tab)) ||
            partner_state.partner_focus != 1 ||
            !qizheng::app::handle_shell_key(
                partner_state, key_event(XKB_KEY_Tab)) ||
            partner_state.partner_focus != 2 ||
            !qizheng::app::handle_shell_key(
                partner_state, key_event(XKB_KEY_Tab)) ||
            partner_state.partner_focus != 0) {
            std::puts("partner panel Tab order mismatch");
            ++failures;
        }
        libliui::core::KeyEvent partner_typed = key_event(XKB_KEY_z);
        partner_typed.text = "z";
        if (!qizheng::app::handle_shell_key(partner_state,
                                            partner_typed) ||
            partner_state.partner_edits[0]->text() !=
                "2010-05-15 08:30:00z" ||
            !qizheng::app::handle_shell_key(
                partner_state, key_event(XKB_KEY_BackSpace)) ||
            partner_state.partner_edits[0]->text() !=
                "2010-05-15 08:30:00") {
            std::puts("partner text editing mismatch");
            ++failures;
        }
        const auto partner_basis_x =
            partner_layout.basis_control.x +
            partner_layout.basis_control.width * 0.75f;
        const auto partner_basis_y =
            partner_layout.basis_control.y +
            partner_layout.basis_control.height * 0.5f;
        if (!qizheng::app::handle_shell_pointer(
                partner_state, partner_views,
                press_at(partner_basis_x, partner_basis_y)) ||
            partner_state.partner_time_basis !=
                qizheng::CivilTimeBasis::Ut1) {
            std::puts("partner UT1 segment did not take effect");
            ++failures;
        }
        const auto [partner_apply_x, partner_apply_y] =
            center(partner_layout.apply_button);
        if (!qizheng::app::handle_shell_pointer(
                partner_state, partner_views,
                press_at(partner_apply_x, partner_apply_y)) ||
            !partner_state.partner_apply_requested) {
            std::puts("partner Apply did not request commit");
            ++failures;
        }
        partner_state.partner_apply_requested = false;
        if (!qizheng::app::handle_shell_key(
                partner_state, key_event(XKB_KEY_Return)) ||
            !partner_state.partner_apply_requested) {
            std::puts("partner Return did not request commit");
            ++failures;
        }
        partner_state.partner_apply_requested = false;
        const auto [partner_close_x, partner_close_y] =
            center(partner_layout.close_button);
        if (!qizheng::app::handle_shell_pointer(
                partner_state, partner_views,
                press_at(partner_close_x, partner_close_y)) ||
            partner_state.partner_open ||
            partner_state.partner_focus != -1) {
            std::puts("partner Cancel did not close the panel");
            ++failures;
        }
        (void)qizheng::app::handle_shell_pointer(
            partner_state, partner_views,
            press_at(partner_button_x, partner_button_y));
        if (!qizheng::app::handle_shell_key(
                partner_state, key_event(XKB_KEY_Escape)) ||
            partner_state.partner_open) {
            std::puts("Escape did not close the partner panel");
            ++failures;
        }
        (void)qizheng::app::handle_shell_pointer(
            partner_state, partner_views,
            press_at(partner_button_x, partner_button_y));
        if (!qizheng::app::handle_shell_pointer(
                partner_state, partner_views, press_at(1000.0f, 700.0f)) ||
            partner_state.partner_open) {
            std::puts("outside click did not close the partner panel");
            ++failures;
        }
        const auto [input_button_x, input_button_y] =
            center(partner_state.input_button_rect);
        (void)qizheng::app::handle_shell_pointer(
            partner_state, partner_views,
            press_at(input_button_x, input_button_y));
        (void)qizheng::app::handle_shell_pointer(
            partner_state, partner_views,
            press_at(partner_button_x, partner_button_y));
        if (!partner_state.partner_open || partner_state.input_open) {
            std::puts("partner panel did not replace input panel");
            ++failures;
        }
        (void)qizheng::app::handle_shell_pointer(
            partner_state, partner_views,
            press_at(input_button_x, input_button_y));
        if (!partner_state.input_open || partner_state.partner_open) {
            std::puts("input panel did not replace partner panel");
            ++failures;
        }
        (void)qizheng::app::handle_shell_pointer(
            partner_state, partner_views,
            press_at(partner_button_x, partner_button_y));
        if (!partner_state.partner_open || partner_state.input_open) {
            std::puts("partner panel did not close input panel");
            ++failures;
        }
        (void)qizheng::app::handle_shell_pointer(
            partner_state, partner_views, press_at(40.0f, 18.0f));
        if (!partner_state.menu_open || partner_state.partner_open) {
            std::puts("chart menu should close the partner panel");
            ++failures;
        }
        (void)qizheng::app::select_chart_kind(
            partner_state, partner_state.kind);
        (void)qizheng::app::handle_shell_pointer(
            partner_state, partner_views,
            press_at(partner_button_x, partner_button_y));
        if (!partner_state.partner_open ||
            !qizheng::app::select_chart_kind(
                partner_state, qizheng::app::ChartKind::Western) ||
            partner_state.partner_open) {
            std::puts("chart kind selection did not close partner");
            ++failures;
        }
        partner_current.time_text.clear();
        partner_current.time_jd_override = true;
        (void)qizheng::app::handle_shell_pointer(
            partner_state, partner_views,
            press_at(partner_button_x, partner_button_y));
        if (!partner_state.partner_open ||
            !partner_state.partner_time_jd_override ||
            (partner_state.partner_edits[0] &&
             !partner_state.partner_edits[0]->text().empty())) {
            std::puts("partner JD override prefill mismatch");
            ++failures;
        }
        const auto jd_layout = qizheng::app::shell_partner_layout(
            partner_state.partner_panel_rect);
        const auto [partner_clear_x, partner_clear_y] =
            center(jd_layout.clear_button);
        if (!qizheng::app::handle_shell_pointer(
                partner_state, partner_views,
                press_at(partner_clear_x, partner_clear_y)) ||
            !partner_state.partner_clear_jd_requested ||
            !partner_state.partner_open) {
            std::puts("partner JD clear did not request");
            ++failures;
        }
    }
    {
        const auto press_at = [](float x, float y) {
            libliui::core::PointerEvent event;
            event.type = libliui::core::PointerEventType::press;
            event.button = libliui::core::PointerButton::left;
            event.x = x;
            event.y = y;
            return event;
        };
        const auto center = [](const libliui::core::Rect& rect) {
            return std::pair{rect.x + rect.width * 0.5f,
                             rect.y + rect.height * 0.5f};
        };
        qizheng::app::CompositeInputCurrent composite_current;
        composite_current.use_reference_place = true;
        composite_current.has_reference_location = true;
        composite_current.reference_location =
            qizheng::GeoLocation{22.3193, 114.1694};
        qizheng::app::ShellViews composite_views{
            &*view, &*western_view, shell_views.input};
        composite_views.composite_input = &composite_current;
        qizheng::app::ShellState composite_state;
        composite_state.button_rect = {14.0f, 5.0f, 149.0f, 30.0f};
        composite_state.input_button_rect = {171.0f, 5.0f, 93.0f,
                                             30.0f};
        composite_state.partner_button_rect = {272.0f, 5.0f, 70.0f,
                                               30.0f};
        composite_state.composite_button_rect = {350.0f, 5.0f, 84.0f,
                                                 30.0f};
        composite_state.composite_panel_rect = {350.0f, 39.0f, 540.0f,
                                                310.0f};
        const auto [composite_button_x, composite_button_y] =
            center(composite_state.composite_button_rect);
        if (!qizheng::app::handle_shell_pointer(
                composite_state, composite_views,
                press_at(composite_button_x, composite_button_y)) ||
            !composite_state.composite_open ||
            !composite_state.composite_edits[0].has_value() ||
            !composite_state.composite_edits[1].has_value()) {
            std::puts("composite panel did not open");
            ++failures;
        }
        const auto layout = qizheng::app::shell_composite_layout(
            composite_state.composite_panel_rect);
        const auto composite_prefilled =
            qizheng::app::shell_composite_input_draft(
                composite_state);
        if (!composite_prefilled.use_reference_place ||
            composite_prefilled.latitude_text != "22.3193" ||
            composite_prefilled.longitude_text != "114.1694") {
            std::puts("composite panel prefill mismatch");
            ++failures;
        }
        const auto [composite_lat_x, composite_lat_y] =
            center(layout.latitude_field);
        if (!qizheng::app::handle_shell_pointer(
                composite_state, composite_views,
                press_at(composite_lat_x, composite_lat_y)) ||
            composite_state.composite_focus != 0) {
            std::puts("composite latitude field did not take focus");
            ++failures;
        }
        if (!qizheng::app::handle_shell_key(
                composite_state, key_event(XKB_KEY_Tab)) ||
            composite_state.composite_focus != 1 ||
            !qizheng::app::handle_shell_key(
                composite_state, key_event(XKB_KEY_Tab)) ||
            composite_state.composite_focus != 0) {
            std::puts("composite panel Tab order mismatch");
            ++failures;
        }
        libliui::core::KeyEvent composite_typed =
            key_event(XKB_KEY_z);
        composite_typed.text = "z";
        if (!qizheng::app::handle_shell_key(composite_state,
                                            composite_typed) ||
            composite_state.composite_edits[0]->text() !=
                "22.3193z" ||
            !qizheng::app::handle_shell_key(
                composite_state, key_event(XKB_KEY_BackSpace)) ||
            composite_state.composite_edits[0]->text() != "22.3193") {
            std::puts("composite text editing mismatch");
            ++failures;
        }
        const float composite_method_x =
            layout.method_control.x +
            layout.method_control.width * 0.25f;
        const float composite_method_y =
            layout.method_control.y +
            layout.method_control.height * 0.5f;
        if (!qizheng::app::handle_shell_pointer(
                composite_state, composite_views,
                press_at(composite_method_x, composite_method_y)) ||
            composite_state.composite_use_reference) {
            std::puts("composite midpoint method did not take effect");
            ++failures;
        }
        if (!qizheng::app::handle_shell_pointer(
                composite_state, composite_views,
                press_at(layout.method_control.x +
                             layout.method_control.width * 0.75f,
                         composite_method_y)) ||
            !composite_state.composite_use_reference) {
            std::puts("composite reference method did not take effect");
            ++failures;
        }
        const auto [composite_apply_x, composite_apply_y] =
            center(layout.apply_button);
        if (!qizheng::app::handle_shell_pointer(
                composite_state, composite_views,
                press_at(composite_apply_x, composite_apply_y)) ||
            !composite_state.composite_apply_requested) {
            std::puts("composite Apply did not request commit");
            ++failures;
        }
        composite_state.composite_apply_requested = false;
        if (!qizheng::app::handle_shell_key(
                composite_state, key_event(XKB_KEY_Return)) ||
            !composite_state.composite_apply_requested) {
            std::puts("composite Return did not request commit");
            ++failures;
        }
        composite_state.composite_apply_requested = false;
        const auto [composite_close_x, composite_close_y] =
            center(layout.close_button);
        if (!qizheng::app::handle_shell_pointer(
                composite_state, composite_views,
                press_at(composite_close_x, composite_close_y)) ||
            composite_state.composite_open ||
            composite_state.composite_focus != -1) {
            std::puts("composite Cancel did not close the panel");
            ++failures;
        }
        (void)qizheng::app::handle_shell_pointer(
            composite_state, composite_views,
            press_at(composite_button_x, composite_button_y));
        if (!qizheng::app::handle_shell_key(
                composite_state, key_event(XKB_KEY_Escape)) ||
            composite_state.composite_open) {
            std::puts("Escape did not close the composite panel");
            ++failures;
        }
        (void)qizheng::app::handle_shell_pointer(
            composite_state, composite_views,
            press_at(composite_button_x, composite_button_y));
        if (!qizheng::app::handle_shell_pointer(
                composite_state, composite_views,
                press_at(1000.0f, 700.0f)) ||
            composite_state.composite_open) {
            std::puts("outside click did not close composite panel");
            ++failures;
        }
        const auto [composite_input_x, composite_input_y] =
            center(composite_state.input_button_rect);
        const auto [composite_partner_x, composite_partner_y] =
            center(composite_state.partner_button_rect);
        (void)qizheng::app::handle_shell_pointer(
            composite_state, composite_views,
            press_at(composite_input_x, composite_input_y));
        (void)qizheng::app::handle_shell_pointer(
            composite_state, composite_views,
            press_at(composite_button_x, composite_button_y));
        if (!composite_state.composite_open ||
            composite_state.input_open) {
            std::puts("composite panel did not close input panel");
            ++failures;
        }
        (void)qizheng::app::handle_shell_pointer(
            composite_state, composite_views,
            press_at(composite_partner_x, composite_partner_y));
        if (!composite_state.partner_open ||
            composite_state.composite_open) {
            std::puts("partner panel did not replace composite panel");
            ++failures;
        }
        (void)qizheng::app::handle_shell_pointer(
            composite_state, composite_views,
            press_at(composite_button_x, composite_button_y));
        if (!composite_state.composite_open ||
            composite_state.partner_open) {
            std::puts("composite panel did not close partner panel");
            ++failures;
        }
        (void)qizheng::app::handle_shell_pointer(
            composite_state, composite_views, press_at(40.0f, 18.0f));
        if (!composite_state.menu_open ||
            composite_state.composite_open) {
            std::puts("chart menu should close the composite panel");
            ++failures;
        }
        (void)qizheng::app::select_chart_kind(
            composite_state, qizheng::app::ChartKind::Western);
        (void)qizheng::app::handle_shell_pointer(
            composite_state, composite_views,
            press_at(composite_button_x, composite_button_y));
        if (!composite_state.composite_open ||
            !qizheng::app::select_chart_kind(
                composite_state, qizheng::app::ChartKind::Qizheng) ||
            composite_state.composite_open) {
            std::puts("chart kind selection did not close composite");
            ++failures;
        }
        composite_current.use_reference_place = false;
        composite_current.has_reference_location = false;
        composite_current.reference_location = {};
        (void)qizheng::app::handle_shell_pointer(
            composite_state, composite_views,
            press_at(composite_button_x, composite_button_y));
        if (!composite_state.composite_open ||
            composite_state.composite_use_reference ||
            (composite_state.composite_edits[0] &&
             !composite_state.composite_edits[0]->text().empty()) ||
            (composite_state.composite_edits[1] &&
             !composite_state.composite_edits[1]->text().empty())) {
            std::puts("composite midpoint prefill mismatch");
            ++failures;
        }
        composite_current.first_location =
            qizheng::GeoLocation{39.9042, 116.4074};
        composite_current.second_location =
            qizheng::GeoLocation{31.2304, 121.4737};
        (void)qizheng::app::handle_shell_pointer(
            composite_state, composite_views,
            press_at(composite_button_x, composite_button_y));
        (void)qizheng::app::handle_shell_pointer(
            composite_state, composite_views,
            press_at(composite_button_x, composite_button_y));
        const auto preset_layout = qizheng::app::shell_composite_layout(
            composite_state.composite_panel_rect);
        const auto [first_preset_x, first_preset_y] =
            center(preset_layout.first_preset_button);
        if (!qizheng::app::handle_shell_pointer(
                composite_state, composite_views,
                press_at(first_preset_x, first_preset_y)) ||
            !composite_state.composite_use_reference ||
            !composite_state.composite_edits[0] ||
            !composite_state.composite_edits[1] ||
            composite_state.composite_edits[0]->text() !=
                "39.9042" ||
            composite_state.composite_edits[1]->text() !=
                "116.4074") {
            std::puts("composite first preset mismatch");
            ++failures;
        }
        const auto [second_preset_x, second_preset_y] =
            center(preset_layout.second_preset_button);
        if (!qizheng::app::handle_shell_pointer(
                composite_state, composite_views,
                press_at(second_preset_x, second_preset_y)) ||
            composite_state.composite_edits[0]->text() !=
                "31.2304" ||
            composite_state.composite_edits[1]->text() !=
                "121.4737" ||
            !composite_state.composite_use_reference) {
            std::puts("composite second preset mismatch");
            ++failures;
        }
    }

    qizheng::ChartOptions hour_options;
    hour_options.self_palace_model =
        qizheng::SelfPalaceModel::HourToYou;
    const auto hour_view = qizheng::app::make_chart_view_model(
        provider,
        qizheng::ChartRequest{kJd, kJd, qizheng::EarthlyBranch::Xu,
                              hour_options},
        kRuleInput);
    if (!hour_view || hour_view->self_palace != "身宫 辰" ||
        hour_view->self_degree != "身度 房日 4.74 古度" ||
        hour_view->limit_age != "起限 15 岁" ||
        !contains(hour_view->footer, "身法 生时逆酉")) {
        std::puts("hour-to-you view mismatch");
        ++failures;
    }

    if (qizheng::app::step_hour_branch(qizheng::EarthlyBranch::Xu, 1) !=
            qizheng::EarthlyBranch::Hai ||
        qizheng::app::step_hour_branch(qizheng::EarthlyBranch::Xu, -1) !=
            qizheng::EarthlyBranch::You ||
        qizheng::app::step_hour_branch(qizheng::EarthlyBranch::Hai, 1) !=
            qizheng::EarthlyBranch::Zi ||
        qizheng::app::step_hour_branch(qizheng::EarthlyBranch::Zi, -1) !=
            qizheng::EarthlyBranch::Hai) {
        std::puts("hour branch wrapping mismatch");
        ++failures;
    }
    const auto invalid_branch =
        static_cast<qizheng::EarthlyBranch>(99);
    if (qizheng::app::step_hour_branch(invalid_branch, 1) !=
        invalid_branch) {
        std::puts("invalid hour branch should be unchanged");
        ++failures;
    }
    if (qizheng::app::toggle_self_palace_model(
            qizheng::SelfPalaceModel::Moon) !=
            qizheng::SelfPalaceModel::HourToYou ||
        qizheng::app::toggle_self_palace_model(
            qizheng::SelfPalaceModel::HourToYou) !=
            qizheng::SelfPalaceModel::Moon) {
        std::puts("self palace toggle mismatch");
        ++failures;
    }

    qizheng::ChartRequest left_request{
        kJd, kJd, qizheng::EarthlyBranch::Xu};
    if (!qizheng::app::apply_chart_key(
            key_event(XKB_KEY_Left), left_request) ||
        left_request.hour_branch != qizheng::EarthlyBranch::You) {
        std::puts("left key did not step the hour branch");
        ++failures;
    }
    const auto left_view =
        qizheng::app::make_chart_view_model(provider, left_request,
                                            kRuleInput);
    if (!left_view || left_view->life_palace != "命宫 酉") {
        std::puts("left key view did not move the life palace");
        ++failures;
    }
    if (left_view) {
        const auto left_ranges =
            qizheng::limit_ranges(left_view->chart.limit);
        if (!left_ranges) {
            std::puts("left view limit ranges failed");
            ++failures;
        } else {
            const auto left_start =
                qizheng::app::limit_ring_age_angle(*left_view, 1.0);
            const auto left_end = qizheng::app::limit_ring_age_angle(
                *left_view, left_ranges->back().end_age);
            if (!left_start || !left_end ||
                !near(*left_end - *left_start, 360.0, 2e-2) ||
                qizheng::app::limit_ring_age_angle(*left_view, 0.5)) {
                std::puts("left view limit ring angles mismatch");
                ++failures;
            }
        }
    }

    qizheng::ChartRequest locked_request{
        kJd, kJd, qizheng::EarthlyBranch::Xu};
    if (qizheng::app::apply_chart_key(
            key_event(XKB_KEY_Left), locked_request, false) ||
        locked_request.hour_branch != qizheng::EarthlyBranch::Xu ||
        !qizheng::app::apply_chart_key(
            key_event(XKB_KEY_Up), locked_request, false) ||
        locked_request.options.self_palace_model !=
            qizheng::SelfPalaceModel::HourToYou) {
        std::puts("four-pillar hour lock mismatch");
        ++failures;
    }

    qizheng::ChartRequest right_request{
        kJd, kJd, qizheng::EarthlyBranch::Xu};
    if (!qizheng::app::apply_chart_key(
            key_event(XKB_KEY_Right), right_request) ||
        right_request.hour_branch != qizheng::EarthlyBranch::Hai) {
        std::puts("right key did not step the hour branch");
        ++failures;
    }
    const auto right_view =
        qizheng::app::make_chart_view_model(provider, right_request,
                                            kRuleInput);
    if (!right_view || right_view->life_palace != "命宫 未") {
        std::puts("right key view did not move the life palace");
        ++failures;
    }

    qizheng::ChartRequest self_request{
        kJd, kJd, qizheng::EarthlyBranch::Xu};
    if (!qizheng::app::apply_chart_key(
            key_event(XKB_KEY_Up), self_request) ||
        self_request.options.self_palace_model !=
            qizheng::SelfPalaceModel::HourToYou) {
        std::puts("up key did not toggle self palace model");
        ++failures;
    }
    const auto self_view =
        qizheng::app::make_chart_view_model(provider, self_request,
                                            kRuleInput);
    if (!self_view || self_view->self_palace != "身宫 辰") {
        std::puts("self palace key view mismatch");
        ++failures;
    }

    qizheng::ChartRequest repeat_request{
        kJd, kJd, qizheng::EarthlyBranch::Xu};
    if (qizheng::app::apply_chart_key(
            key_event(XKB_KEY_Up, true, true), repeat_request) ||
        repeat_request.options.self_palace_model !=
            qizheng::SelfPalaceModel::Moon) {
        std::puts("repeated self palace key should be ignored");
        ++failures;
    }
    qizheng::ChartRequest release_request{
        kJd, kJd, qizheng::EarthlyBranch::Xu};
    if (qizheng::app::apply_chart_key(
            key_event(XKB_KEY_Left, false), release_request) ||
        release_request.hour_branch != qizheng::EarthlyBranch::Xu ||
        qizheng::app::apply_chart_key(
            key_event(XKB_KEY_a), release_request)) {
        std::puts("release or unrelated key should be ignored");
        ++failures;
    }

    const auto next_year =
        qizheng::app::step_year_pillar(kRuleInput, 1);
    if (next_year.year_stem != qizheng::HeavenlyStem::Yi ||
        next_year.year_branch != qizheng::EarthlyBranch::Chou ||
        next_year.month_branch != qizheng::EarthlyBranch::Yin) {
        std::puts("year pillar forward step mismatch");
        ++failures;
    }
    const auto previous_year =
        qizheng::app::step_year_pillar(kRuleInput, -1);
    if (previous_year.year_stem != qizheng::HeavenlyStem::Gui ||
        previous_year.year_branch != qizheng::EarthlyBranch::Hai) {
        std::puts("year pillar backward step mismatch");
        ++failures;
    }
    const qizheng::app::RuleInput gui_hai{
        qizheng::HeavenlyStem::Gui, qizheng::EarthlyBranch::Hai,
        qizheng::EarthlyBranch::Yin};
    const auto wrapped_year =
        qizheng::app::step_year_pillar(gui_hai, 1);
    if (wrapped_year.year_stem != qizheng::HeavenlyStem::Jia ||
        wrapped_year.year_branch != qizheng::EarthlyBranch::Zi) {
        std::puts("year pillar wrap mismatch");
        ++failures;
    }
    const qizheng::app::RuleInput invalid_year{
        qizheng::HeavenlyStem::Jia, qizheng::EarthlyBranch::Chou,
        qizheng::EarthlyBranch::Yin};
    const auto invalid_stepped =
        qizheng::app::step_year_pillar(invalid_year, 1);
    if (invalid_stepped.year_stem != qizheng::HeavenlyStem::Jia ||
        invalid_stepped.year_branch != qizheng::EarthlyBranch::Chou) {
        std::puts("invalid year pillar should be unchanged");
        ++failures;
    }
    if (qizheng::app::step_month_branch(qizheng::EarthlyBranch::Yin, 1) !=
            qizheng::EarthlyBranch::Mao ||
        qizheng::app::step_month_branch(qizheng::EarthlyBranch::Yin, -1) !=
            qizheng::EarthlyBranch::Chou) {
        std::puts("month branch step mismatch");
        ++failures;
    }

    qizheng::app::RuleInput rule_key_input = kRuleInput;
    if (!qizheng::app::apply_rule_key(
            key_event(XKB_KEY_bracketright), rule_key_input) ||
        rule_key_input.year_stem != qizheng::HeavenlyStem::Yi ||
        rule_key_input.year_branch != qizheng::EarthlyBranch::Chou ||
        !qizheng::app::apply_rule_key(
            key_event(XKB_KEY_comma), rule_key_input) ||
        rule_key_input.month_branch != qizheng::EarthlyBranch::Chou ||
        !qizheng::app::apply_rule_key(
            key_event(XKB_KEY_period), rule_key_input) ||
        rule_key_input.month_branch != qizheng::EarthlyBranch::Yin ||
        !qizheng::app::apply_rule_key(
            key_event(XKB_KEY_bracketleft), rule_key_input) ||
        rule_key_input.year_stem != qizheng::HeavenlyStem::Jia ||
        rule_key_input.year_branch != qizheng::EarthlyBranch::Zi) {
        std::puts("rule key mapping mismatch");
        ++failures;
    }
    if (!qizheng::app::apply_rule_key(
            key_event(XKB_KEY_bracketright, true, true),
            rule_key_input) ||
        rule_key_input.year_stem != qizheng::HeavenlyStem::Yi) {
        std::puts("repeated rule key should step year pillar");
        ++failures;
    }
    qizheng::app::RuleInput rule_release = next_year;
    if (qizheng::app::apply_rule_key(
            key_event(XKB_KEY_bracketleft, false), rule_release) ||
        rule_release.year_stem != qizheng::HeavenlyStem::Yi ||
        qizheng::app::apply_rule_key(
            key_event(XKB_KEY_a), rule_release)) {
        std::puts("rule release or unrelated key should be ignored");
        ++failures;
    }
    const auto stepped_year_view = qizheng::app::make_chart_view_model(
        provider, request, next_year);
    if (!stepped_year_view ||
        stepped_year_view->rule_subtitle !=
            "显式 乙丑年 · 寅月 · 戌时" ||
        stepped_year_view->huayao_rows[0].value != "孛") {
        std::puts("stepped year pillar view mismatch");
        ++failures;
    }
    qizheng::app::RuleInput month_rule = kRuleInput;
    month_rule.month_branch =
        qizheng::app::step_month_branch(month_rule.month_branch, 1);
    const auto stepped_month_view = qizheng::app::make_chart_view_model(
        provider, request, month_rule);
    if (!stepped_month_view ||
        stepped_month_view->rule_subtitle !=
            "显式 甲子年 · 卯月 · 戌时" ||
        stepped_month_view->shensha_tables[97].value != "—") {
        std::puts("stepped month branch view mismatch");
        ++failures;
    }

    const qizheng::app::RuleInput second_rule{
        qizheng::HeavenlyStem::Gui,
        qizheng::EarthlyBranch::Hai,
        qizheng::EarthlyBranch::Wu,
    };
    const auto second_view = qizheng::app::make_chart_view_model(
        provider, request, second_rule);
    if (!second_view ||
        second_view->rule_subtitle != "显式 癸亥年 · 午月 · 戌时" ||
        second_view->huayao_rows[0].value != "罗" ||
        second_view->huayao_rules[0].value != "木" ||
        second_view->huayao_rules[1].value != "水" ||
        second_view->huayao_rules[2].value != "土" ||
        second_view->huayao_rules[3].value != "水" ||
        second_view->huayao_tables[0].value != "月" ||
        second_view->huayao_tables[6].value != "月" ||
        second_view->huayao_tables[17].value != "金" ||
        second_view->huayao_tables[21].value != "水" ||
        second_view->huayao_tables[23].value != "土" ||
        second_view->shensha_rules[0].value != "子、丑" ||
        second_view->shensha_rules[1].value != "午、未" ||
        second_view->shensha_rules[2].value != "翼19·氐1·氐16·胃14" ||
        second_view->shensha_tables[95].value != "乾 → 亥、戌" ||
        second_view->shensha_tables[96].value != "丙 → 午、巳" ||
        second_view->shensha_tables[98].value != "壬 → 子、亥" ||
        second_view->shensha_tables[0].value != "卯" ||
        second_view->shensha_tables[4].value != "子" ||
        second_view->shensha_tables[71].value != "巳" ||
        second_view->shensha_tables[14].value != "亥") {
        std::puts("second rule input mismatch");
        ++failures;
    }
    if (qizheng::app::make_chart_view_model(
            provider, request,
            qizheng::app::RuleInput{
                qizheng::HeavenlyStem::Jia,
                qizheng::EarthlyBranch::Chou,
                qizheng::EarthlyBranch::Yin,
            })) {
        std::puts("invalid year pillar should error");
        ++failures;
    }

    const auto parsed =
        qizheng::app::parse_civil_time("2025-08-01T12:00:00.5");
    if (!parsed || parsed->year != 2025 || parsed->month != 8 ||
        parsed->day != 1 || parsed->hour != 12 || parsed->minute != 0 ||
        !near(parsed->second, 0.5, 1e-12) ||
        qizheng::app::format_civil_time(*parsed) !=
            "2025-08-01 12:00:00.500") {
        std::puts("civil time parse/format mismatch");
        ++failures;
    }
    const auto parsed_space =
        qizheng::app::parse_civil_time("2000-01-01 12:00:00");
    if (!parsed_space ||
        qizheng::app::format_civil_time(*parsed_space) !=
            "2000-01-01 12:00:00" ||
        qizheng::app::parse_civil_time("2025-08-01") ||
        qizheng::app::parse_civil_time("2025-08-01T12:00:00x") ||
        qizheng::app::parse_civil_time("")) {
        std::puts("civil time syntax mismatch");
        ++failures;
    }
    if (parsed_space) {
        const auto utc = qizheng::app::resolve_civil_time(
            *parsed_space, qizheng::CivilTimeBasis::Utc);
        if (!utc ||
            !near(utc->jd_tdb, 2451545.0007428695, 5e-10) ||
            !near(utc->jd_ut1, 2451545.0000041095, 5e-10)) {
            std::puts("UTC resolve mismatch");
            ++failures;
        }
    }
    const auto parsed_2025 =
        qizheng::app::parse_civil_time("2025-08-01T12:00:00");
    if (!parsed_2025) {
        std::puts("2025 civil parse mismatch");
        ++failures;
    } else {
        const auto ut1 = qizheng::app::resolve_civil_time(
            *parsed_2025, qizheng::CivilTimeBasis::Ut1);
        const auto expected_tdb = qizheng::tdb_jd_from_civil(
            *parsed_2025, qizheng::CivilTimeBasis::Ut1);
        if (!ut1 || !expected_tdb ||
            !near(ut1->jd_ut1, 2460889.0, 5e-10) ||
            !near(ut1->jd_tdb, *expected_tdb, 5e-10)) {
            std::puts("UT1 resolve mismatch");
            ++failures;
        }
    }
    const auto leap =
        qizheng::app::parse_civil_time("2016-12-31T23:59:60");
    if (!leap) {
        std::puts("leap-second parse mismatch");
        ++failures;
    } else {
        const auto leap_utc = qizheng::app::resolve_civil_time(
            *leap, qizheng::CivilTimeBasis::Utc);
        if (!leap_utc ||
            !near(leap_utc->jd_ut1, 2457754.49999527, 5e-10) ||
            qizheng::app::resolve_civil_time(
                *leap, qizheng::CivilTimeBasis::Ut1)) {
            std::puts("leap-second UTC resolve mismatch");
            ++failures;
        }
    }
    const auto invalid_date =
        qizheng::app::parse_civil_time("2025-13-01T12:00:00");
    if (!invalid_date ||
        qizheng::app::resolve_civil_time(
            *invalid_date, qizheng::CivilTimeBasis::Utc)) {
        std::puts("invalid civil date should be rejected");
        ++failures;
    }
    {
        const auto base =
            qizheng::app::parse_civil_time("2025-08-01T12:00:00.5");
        const auto leap_day =
            qizheng::app::parse_civil_time("2024-02-28T12:00:00");
        const auto cutover_before =
            qizheng::app::parse_civil_time("1582-10-04T12:00:00");
        const auto cutover_after =
            qizheng::app::parse_civil_time("1582-10-15T12:00:00");
        const auto year_start =
            qizheng::app::parse_civil_time("0001-01-01T00:00:00");
        const auto year_end =
            qizheng::app::parse_civil_time("3000-12-31T23:00:00");
        const auto year_rollover =
            qizheng::app::parse_civil_time("2025-01-01T00:30:00");
        if (!base || !leap_day || !cutover_before || !cutover_after ||
            !year_rollover ||
            !year_start || !year_end) {
            std::puts("civil shift setup parse failed");
            ++failures;
        } else {
            const auto hour_forward =
                qizheng::app::shift_civil_time(*base, 1);
            const auto day_forward =
                qizheng::app::shift_civil_time(*base, 24);
            const auto hour_backward =
                qizheng::app::shift_civil_time(*base, -1);
            if (!hour_forward || !day_forward || !hour_backward ||
                qizheng::app::format_civil_time(*hour_forward) !=
                    "2025-08-01 13:00:00.500" ||
                qizheng::app::format_civil_time(*day_forward) !=
                    "2025-08-02 12:00:00.500" ||
                qizheng::app::format_civil_time(*hour_backward) !=
                    "2025-08-01 11:00:00.500") {
                std::puts("civil hour/day shift mismatch");
                ++failures;
            }
            const auto leap_next =
                qizheng::app::shift_civil_time(*leap_day, 24);
            const auto leap_after =
                qizheng::app::shift_civil_time(*leap_day, 48);
            if (!leap_next || !leap_after ||
                qizheng::app::format_civil_time(*leap_next) !=
                    "2024-02-29 12:00:00" ||
                qizheng::app::format_civil_time(*leap_after) !=
                    "2024-03-01 12:00:00") {
                std::puts("civil leap-day shift mismatch");
                ++failures;
            }
            const auto to_gregorian =
                qizheng::app::shift_civil_time(*cutover_before, 24);
            const auto to_julian =
                qizheng::app::shift_civil_time(*cutover_after, -24);
            if (!to_gregorian || !to_julian ||
                qizheng::app::format_civil_time(*to_gregorian) !=
                    "1582-10-15 12:00:00" ||
                qizheng::app::format_civil_time(*to_julian) !=
                    "1582-10-04 12:00:00") {
                std::puts("civil 1582 cutover shift mismatch");
                ++failures;
            }
            const auto previous_year =
                qizheng::app::shift_civil_time(*year_rollover, -1);
            if (!previous_year ||
                qizheng::app::format_civil_time(*previous_year) !=
                    "2024-12-31 23:30:00") {
                std::puts("civil year rollover shift mismatch");
                ++failures;
            }
            if (qizheng::app::shift_civil_time(*year_start, -1) ||
                qizheng::app::shift_civil_time(*year_end, 1) ||
                qizheng::app::shift_civil_time(
                    qizheng::CivilDateTime{1582, 10, 5, 12, 0, 0.0},
                    1)) {
                std::puts("civil shift bounds should be rejected");
                ++failures;
            }
        }
    }

    {
        const auto press_at = [](float x, float y) {
            libliui::core::PointerEvent event;
            event.type = libliui::core::PointerEventType::press;
            event.button = libliui::core::PointerButton::left;
            event.x = x;
            event.y = y;
            return event;
        };
        const auto center = [](const libliui::core::Rect& rect) {
            return std::pair{rect.x + rect.width * 0.5f,
                             rect.y + rect.height * 0.5f};
        };
        qizheng::app::TransitSearchCurrent search_current;
        search_current.has_result = true;
        search_current.start_text = "2025-08-01 00:00:00";
        search_current.end_text = "2025-09-01 00:00:00";
        search_current.time_basis = qizheng::CivilTimeBasis::Utc;
        search_current.body_index = 1;
        search_current.summary =
            "月亮 · 共 13 条 · 输入 UTC · 事件 UT1";
        for (int index = 0; index < 13; ++index) {
            search_current.rows.push_back("事件行");
        }
        qizheng::app::ShellViews search_views{
            &*view, &*western_view, &input_current};
        search_views.transit_search = &search_current;
        qizheng::app::ShellState search_state;
        search_state.kind = qizheng::app::ChartKind::WesternTransit;
        search_state.button_rect = {14.0f, 5.0f, 149.0f, 30.0f};
        search_state.transit_search_button_rect = {
            442.0f, 5.0f, 100.0f, 30.0f};
        search_state.transit_search_panel_rect = {
            442.0f, 39.0f, 540.0f, 560.0f};
        const auto [button_x, button_y] =
            center(search_state.transit_search_button_rect);
        if (!qizheng::app::handle_shell_pointer(
                search_state, search_views,
                press_at(button_x, button_y)) ||
            !search_state.transit_search_open ||
            !search_state.transit_search_edits[0].has_value() ||
            !search_state.transit_search_edits[1].has_value() ||
            search_state.transit_search_body != 1) {
            std::puts("transit search panel did not open");
            ++failures;
        }
        const auto search_layout =
            qizheng::app::shell_transit_search_layout(
                search_state.transit_search_panel_rect);
        const auto search_prefilled =
            qizheng::app::shell_transit_search_draft(search_state);
        if (search_prefilled.start_text != "2025-08-01 00:00:00" ||
            search_prefilled.end_text != "2025-09-01 00:00:00" ||
            search_prefilled.body_index != 1) {
            std::puts("transit search panel prefill mismatch");
            ++failures;
        }
        const auto [start_x, start_y] =
            center(search_layout.start_field);
        if (!qizheng::app::handle_shell_pointer(
                search_state, search_views,
                press_at(start_x, start_y)) ||
            search_state.transit_search_focus != 0) {
            std::puts("transit search start field did not take focus");
            ++failures;
        }
        libliui::core::KeyEvent search_typed =
            key_event(XKB_KEY_q);
        search_typed.text = "q";
        if (!qizheng::app::handle_shell_key(search_state,
                                            search_typed) ||
            search_state.transit_search_edits[0]->text() !=
                "2025-08-01 00:00:00q" ||
            !qizheng::app::handle_shell_key(
                search_state, key_event(XKB_KEY_BackSpace)) ||
            search_state.transit_search_edits[0]->text() !=
                "2025-08-01 00:00:00") {
            std::puts("transit search text editing mismatch");
            ++failures;
        }
        if (!qizheng::app::handle_shell_key(
                search_state, key_event(XKB_KEY_Tab)) ||
            search_state.transit_search_focus != 1 ||
            !qizheng::app::handle_shell_key(
                search_state, key_event(XKB_KEY_Tab)) ||
            search_state.transit_search_focus != 0) {
            std::puts("transit search Tab order mismatch");
            ++failures;
        }
        const float body_x =
            search_layout.body_control.x +
            search_layout.body_control.width * 0.25f;
        const float body_y =
            search_layout.body_control.y +
            search_layout.body_control.height * 0.5f;
        if (!qizheng::app::handle_shell_pointer(
                search_state, search_views,
                press_at(body_x, body_y)) ||
            search_state.transit_search_body != 2) {
            std::puts("transit search body selection mismatch");
            ++failures;
        }
        const auto [next_x, next_y] =
            center(search_layout.next_button);
        if (!qizheng::app::handle_shell_pointer(
                search_state, search_views,
                press_at(next_x, next_y)) ||
            search_state.transit_search_page != 1) {
            std::puts("transit search next page mismatch");
            ++failures;
        }
        const auto [prev_x, prev_y] =
            center(search_layout.prev_button);
        if (!qizheng::app::handle_shell_pointer(
                search_state, search_views,
                press_at(prev_x, prev_y)) ||
            search_state.transit_search_page != 0) {
            std::puts("transit search previous page mismatch");
            ++failures;
        }
        const auto [search_apply_x, search_apply_y] =
            center(search_layout.apply_button);
        if (!qizheng::app::handle_shell_pointer(
                search_state, search_views,
                press_at(search_apply_x, search_apply_y)) ||
            !search_state.transit_search_apply_requested) {
            std::puts("transit search Apply did not request commit");
            ++failures;
        }
        search_state.transit_search_apply_requested = false;
        if (!qizheng::app::handle_shell_key(
                search_state, key_event(XKB_KEY_Return)) ||
            !search_state.transit_search_apply_requested) {
            std::puts("transit search Return did not request commit");
            ++failures;
        }
        search_state.transit_search_apply_requested = false;
        if (!qizheng::app::handle_shell_key(
                search_state, key_event(XKB_KEY_Escape)) ||
            search_state.transit_search_open) {
            std::puts("transit search Escape did not close panel");
            ++failures;
        }
        if (!qizheng::app::handle_shell_pointer(
                search_state, search_views,
                press_at(button_x, button_y)) ||
            !qizheng::app::handle_shell_pointer(
                search_state, search_views,
                press_at(1000.0f, 700.0f)) ||
            search_state.transit_search_open) {
            std::puts("transit search outside click did not close");
            ++failures;
        }
        if (!qizheng::app::handle_shell_pointer(
                search_state, search_views,
                press_at(button_x, button_y)) ||
            !qizheng::app::select_chart_kind(
                search_state,
                qizheng::app::ChartKind::Western) ||
            search_state.transit_search_open) {
            std::puts("chart kind selection did not close search");
            ++failures;
        }
    }
    {
        if (!qizheng::app::chart_has_search_panel(
                qizheng::app::ChartKind::WesternTransit) ||
            !qizheng::app::chart_has_search_panel(
                qizheng::app::ChartKind::WesternProgression) ||
            !qizheng::app::chart_has_search_panel(
                qizheng::app::ChartKind::WesternSolarArc) ||
            qizheng::app::chart_has_search_panel(
                qizheng::app::ChartKind::Western) ||
            qizheng::app::chart_search_label(
                qizheng::app::ChartKind::WesternTransit) != "流年搜索" ||
            qizheng::app::chart_search_label(
                qizheng::app::ChartKind::WesternProgression) != "推运搜索" ||
            qizheng::app::chart_search_label(
                qizheng::app::ChartKind::WesternSolarArc) != "太阳弧搜索" ||
            qizheng::app::chart_search_mode(
                qizheng::app::ChartKind::WesternSolarArc) !=
                qizheng::app::TransitSearchMode::SolarArc) {
            std::puts("search panel mode helpers mismatch");
            ++failures;
        }
        const auto press_at = [](float x, float y) {
            libliui::core::PointerEvent event;
            event.type = libliui::core::PointerEventType::press;
            event.button = libliui::core::PointerButton::left;
            event.x = x;
            event.y = y;
            return event;
        };
        qizheng::app::TransitSearchCurrent progress_current;
        progress_current.has_result = true;
        progress_current.mode =
            qizheng::app::TransitSearchMode::Progression;
        progress_current.start_text = "2032-08-01 00:00:00";
        progress_current.end_text = "2034-08-01 00:00:00";
        progress_current.body_index = 1;
        qizheng::app::ShellViews progress_views{
            &*view, &*western_view, &input_current};
        progress_views.transit_search = &progress_current;
        qizheng::app::ShellState progress_state;
        progress_state.kind = qizheng::app::ChartKind::WesternProgression;
        progress_state.transit_search_button_rect = {
            442.0f, 5.0f, 100.0f, 30.0f};
        progress_state.transit_search_panel_rect = {
            442.0f, 39.0f, 540.0f, 560.0f};
        if (!qizheng::app::handle_shell_pointer(
                progress_state, progress_views, press_at(492.0f, 20.0f)) ||
            !progress_state.transit_search_open ||
            progress_state.transit_search_body != 1 ||
            !progress_state.transit_search_edits[0].has_value() ||
            !progress_state.transit_search_edits[1].has_value() ||
            progress_state.transit_search_edits[0]->text() !=
                "2032-08-01 00:00:00" ||
            progress_state.transit_search_edits[1]->text() !=
                "2034-08-01 00:00:00") {
            std::puts("progression search prefill mismatch");
            ++failures;
        }

        qizheng::app::TransitSearchCurrent solar_current;
        solar_current.has_result = true;
        solar_current.mode =
            qizheng::app::TransitSearchMode::SolarArc;
        solar_current.start_text = "2025-08-01 00:00:00";
        solar_current.end_text = "2060-08-01 00:00:00";
        solar_current.body_index = 0;
        qizheng::app::ShellViews solar_views{
            &*view, &*western_view, &input_current};
        solar_views.transit_search = &solar_current;
        qizheng::app::ShellState solar_state;
        solar_state.kind = qizheng::app::ChartKind::WesternSolarArc;
        solar_state.transit_search_button_rect = {
            442.0f, 5.0f, 100.0f, 30.0f};
        solar_state.transit_search_panel_rect = {
            442.0f, 39.0f, 540.0f, 560.0f};
        if (!qizheng::app::handle_shell_pointer(
                solar_state, solar_views, press_at(492.0f, 20.0f)) ||
            !solar_state.transit_search_open ||
            solar_state.transit_search_body != 0 ||
            !solar_state.transit_search_edits[0].has_value() ||
            !solar_state.transit_search_edits[1].has_value() ||
            solar_state.transit_search_edits[0]->text() !=
                "2025-08-01 00:00:00" ||
            solar_state.transit_search_edits[1]->text() !=
                "2060-08-01 00:00:00") {
            std::puts("solar arc search prefill mismatch");
            ++failures;
        }

        qizheng::app::TransitSearchCurrent transit_current;
        transit_current.has_result = true;
        transit_current.mode =
            qizheng::app::TransitSearchMode::Transit;
        transit_current.start_text = "2025-08-01 00:00:00";
        transit_current.end_text = "2025-09-01 00:00:00";
        transit_current.body_index = 1;
        qizheng::app::ShellViews mismatch_views{
            &*view, &*western_view, &input_current};
        mismatch_views.transit_search = &transit_current;
        qizheng::app::ShellState mismatch_state;
        mismatch_state.kind =
            qizheng::app::ChartKind::WesternProgression;
        mismatch_state.transit_search_button_rect = {
            442.0f, 5.0f, 100.0f, 30.0f};
        mismatch_state.transit_search_panel_rect = {
            442.0f, 39.0f, 540.0f, 560.0f};
        if (!qizheng::app::handle_shell_pointer(
                mismatch_state, mismatch_views, press_at(492.0f, 20.0f)) ||
            !mismatch_state.transit_search_open ||
            mismatch_state.transit_search_body != 0 ||
            !mismatch_state.transit_search_edits[0].has_value() ||
            !mismatch_state.transit_search_edits[1].has_value() ||
            !mismatch_state.transit_search_edits[0]->text().empty() ||
            !mismatch_state.transit_search_edits[1]->text().empty()) {
            std::puts("search panel mode isolation mismatch");
            ++failures;
        }
    }

    {
        const auto press_at = [](float x, float y) {
            libliui::core::PointerEvent event;
            event.type = libliui::core::PointerEventType::press;
            event.button = libliui::core::PointerButton::left;
            event.x = x;
            event.y = y;
            return event;
        };
        const auto center = [](const libliui::core::Rect& rect) {
            return std::pair{rect.x + rect.width * 0.5f,
                             rect.y + rect.height * 0.5f};
        };
        qizheng::app::RelationshipFilter current_filter{
            qizheng::app::RelationshipAspectGroup::Hard,
            qizheng::Body::Sun};
        qizheng::app::ShellViews filter_views{
            &*view, &*western_view, &input_current};
        filter_views.relationship_filter = &current_filter;
        qizheng::app::ShellState filter_state;
        filter_state.kind =
            qizheng::app::ChartKind::WesternRelationship;
        filter_state.relationship_filter_button_rect = {
            442.0f, 5.0f, 100.0f, 30.0f};
        filter_state.relationship_filter_panel_rect = {
            442.0f, 39.0f, 540.0f, 310.0f};
        filter_state.input_button_rect = {171.0f, 5.0f, 93.0f,
                                          30.0f};
        filter_state.button_rect = {14.0f, 5.0f, 149.0f, 30.0f};
        const auto [filter_button_x, filter_button_y] =
            center(filter_state.relationship_filter_button_rect);
        if (!qizheng::app::handle_shell_pointer(
                filter_state, filter_views,
                press_at(filter_button_x, filter_button_y)) ||
            !filter_state.relationship_filter_open ||
            filter_state.relationship_filter_aspect != 1 ||
            filter_state.relationship_filter_body != 1) {
            std::puts("relationship filter panel did not prefill");
            ++failures;
        }
        const auto layout =
            qizheng::app::shell_relationship_filter_layout(
                filter_state.relationship_filter_panel_rect);
        const float aspect_width =
            layout.aspect_control.width / 3.0f;
        const auto [soft_x, soft_y] = center(libliui::core::Rect{
            layout.aspect_control.x + aspect_width * 2.0f,
            layout.aspect_control.y, aspect_width,
            layout.aspect_control.height});
        if (!qizheng::app::handle_shell_pointer(
                filter_state, filter_views,
                press_at(soft_x, soft_y)) ||
            filter_state.relationship_filter_aspect != 2) {
            std::puts("relationship filter aspect selection failed");
            ++failures;
        }
        const float body_width =
            layout.body_control.width / 11.0f;
        const auto [moon_x, moon_y] = center(libliui::core::Rect{
            layout.body_control.x + body_width * 2.0f,
            layout.body_control.y, body_width,
            layout.body_control.height});
        if (!qizheng::app::handle_shell_pointer(
                filter_state, filter_views,
                press_at(moon_x, moon_y)) ||
            filter_state.relationship_filter_body != 2) {
            std::puts("relationship filter body selection failed");
            ++failures;
        }
        const auto filter_draft =
            qizheng::app::shell_relationship_filter_draft(
                filter_state);
        if (filter_draft.aspect_group !=
                qizheng::app::RelationshipAspectGroup::Soft ||
            !filter_draft.body ||
            *filter_draft.body != qizheng::Body::Moon) {
            std::puts("relationship filter draft mismatch");
            ++failures;
        }
        const auto [apply_x, apply_y] =
            center(layout.apply_button);
        if (!qizheng::app::handle_shell_pointer(
                filter_state, filter_views,
                press_at(apply_x, apply_y)) ||
            !filter_state.relationship_filter_apply_requested) {
            std::puts("relationship filter apply request missing");
            ++failures;
        }
        filter_state.relationship_filter_apply_requested = false;
        if (!qizheng::app::handle_shell_key(
                filter_state, key_event(XKB_KEY_Return)) ||
            !filter_state.relationship_filter_apply_requested) {
            std::puts("relationship filter return key failed");
            ++failures;
        }
        if (!qizheng::app::handle_shell_key(
                filter_state, key_event(XKB_KEY_Escape)) ||
            filter_state.relationship_filter_open ||
            filter_state.relationship_filter_apply_requested) {
            std::puts("relationship filter escape key failed");
            ++failures;
        }
        if (!qizheng::app::handle_shell_pointer(
                filter_state, filter_views,
                press_at(filter_button_x, filter_button_y)) ||
            !filter_state.relationship_filter_open) {
            std::puts("relationship filter did not reopen");
            ++failures;
        }
        const auto [input_x, input_y] =
            center(filter_state.input_button_rect);
        if (!qizheng::app::handle_shell_pointer(
                filter_state, filter_views,
                press_at(input_x, input_y)) ||
            filter_state.relationship_filter_open ||
            !filter_state.input_open) {
            std::puts("relationship filter and input panel overlap");
            ++failures;
        }
        if (!qizheng::app::handle_shell_pointer(
                filter_state, filter_views,
                press_at(filter_button_x, filter_button_y)) ||
            !filter_state.relationship_filter_open ||
            filter_state.input_open) {
            std::puts("relationship filter did not close input panel");
            ++failures;
        }
        if (!qizheng::app::select_chart_kind(
                filter_state,
                qizheng::app::ChartKind::Western) ||
            filter_state.relationship_filter_open ||
            filter_state.kind != qizheng::app::ChartKind::Western) {
            std::puts("relationship filter survived chart change");
            ++failures;
        }
    }

    if (failures != 0) {
        std::fprintf(stderr, "%d app test(s) failed\n", failures);
        return 1;
    }
    std::puts("app view tests passed");
    return 0;
}
