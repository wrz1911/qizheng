#include "transit_search.hpp"

#include <array>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <sstream>
#include <string>
#include <string_view>

#include "qizheng/time.hpp"
#include "time_input.hpp"

namespace qizheng::app {
namespace {

constexpr std::array<std::string_view, qizheng::western::kBodyCount>
    kBodyNames = {"太阳", "月亮", "水星", "金星", "火星",
                  "木星", "土星", "天王星", "海王星", "冥王星"};
constexpr std::array<std::string_view, qizheng::western::kBodyCount>
    kBodyShortNames = {"日", "月", "水", "金", "火",
                       "木", "土", "天", "海", "冥"};

[[nodiscard]] std::string fixed(double value, int precision) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(precision) << value;
    return out.str();
}

[[nodiscard]] std::size_t body_index(qizheng::Body body) {
    for (std::size_t index = 0; index < qizheng::western::kBodyCount;
         ++index) {
        if (qizheng::western::kBodyOrder[index] == body) {
            return index;
        }
    }
    return qizheng::western::kBodyCount;
}

[[nodiscard]] std::string_view basis_name(
    qizheng::CivilTimeBasis basis) noexcept {
    return basis == qizheng::CivilTimeBasis::Utc ? "UTC" : "UT1";
}

}  // namespace

std::expected<TransitSearchResult, std::string>
make_transit_search_result(const qizheng::EphemerisProvider& provider,
                           const qizheng::western::Chart& natal,
                           const ParsedTransitSearchInput& input) {
    const std::size_t transit_index = body_index(input.transit_body);
    if (transit_index >= qizheng::western::kBodyCount) {
        return std::unexpected(
            "transit search body must be one of the ten major bodies");
    }
    const auto events = qizheng::western::find_transit_aspects(
        provider, natal, input.transit_body, input.start_jd.jd_tdb,
        input.end_jd.jd_tdb);
    if (!events) {
        return std::unexpected(events.error());
    }
    TransitSearchResult result;
    result.summary = std::string{kBodyNames[transit_index]} +
                     " · 共 " + std::to_string(events->size()) +
                     " 条 · 输入 " + std::string{basis_name(input.time_basis)} +
                     " · 事件 UT1";
    result.rows.reserve(events->size());
    for (const qizheng::western::TransitAspectEvent& event : *events) {
        const std::size_t natal_index = body_index(event.natal_body);
        if (natal_index >= qizheng::western::kBodyCount) {
            return std::unexpected(
                "transit search event has an invalid natal body");
        }
        const auto ut1 = qizheng::ut1_jd_from_tdb(event.jd_tdb);
        if (!ut1) {
            return std::unexpected(
                "transit search event time: " + ut1.error());
        }
        const auto civil = qizheng::civil_from_ut1_jd(*ut1);
        if (!civil) {
            return std::unexpected(
                "transit search event time: " + civil.error());
        }
        result.rows.push_back(
            format_civil_time(*civil) + " UT1  流" +
            std::string{kBodyShortNames[transit_index]} + "→" +
            std::string{kBodyShortNames[natal_index]} + " " +
            std::string{qizheng::western::aspect_name(event.kind)} +
            " " + fixed(event.separation_deg, 2) + "°");
    }
    return result;
}

std::expected<TransitSearchResult, std::string>
make_progression_search_result(
    const qizheng::EphemerisProvider& provider,
    const qizheng::western::Chart& natal,
    const ParsedTransitSearchInput& input) {
    const std::size_t progression_index =
        body_index(input.transit_body);
    if (progression_index >= qizheng::western::kBodyCount) {
        return std::unexpected(
            "progression search body must be one of the ten major bodies");
    }
    qizheng::western::ProgressionSearchOptions options;
    options.progression.allow_converse = true;
    const auto events = qizheng::western::find_progression_aspects(
        provider, natal, input.transit_body, input.start_jd.jd_tdb,
        input.end_jd.jd_tdb, options);
    if (!events) {
        return std::unexpected(events.error());
    }
    TransitSearchResult result;
    result.summary =
        "推运 " + std::string{kBodyNames[progression_index]} +
        " · 共 " + std::to_string(events->size()) + " 条 · 输入 " +
        std::string{basis_name(input.time_basis)} + " · 事件 UT1";
    result.rows.reserve(events->size());
    for (const qizheng::western::ProgressionAspectEvent& event :
         *events) {
        const std::size_t natal_index = body_index(event.natal_body);
        if (natal_index >= qizheng::western::kBodyCount) {
            return std::unexpected(
                "progression search event has an invalid natal body");
        }
        const auto ut1 = qizheng::ut1_jd_from_tdb(event.jd_tdb);
        if (!ut1) {
            return std::unexpected(
                "progression search event time: " + ut1.error());
        }
        const auto civil = qizheng::civil_from_ut1_jd(*ut1);
        if (!civil) {
            return std::unexpected(
                "progression search event time: " + civil.error());
        }
        result.rows.push_back(
            format_civil_time(*civil) + " UT1  推" +
            std::string{kBodyShortNames[progression_index]} + "→" +
            std::string{kBodyShortNames[natal_index]} + " " +
            std::string{qizheng::western::aspect_name(event.kind)} +
            " " + fixed(event.separation_deg, 2) + "° · " +
            fixed(event.age_years, 3) +
            (event.age_years < 0.0 ? " 年（逆）" : " 年"));
    }
    return result;
}

std::expected<TransitSearchResult, std::string>
make_solar_arc_search_result(
    const qizheng::EphemerisProvider& provider,
    const qizheng::western::Chart& natal,
    const ParsedTransitSearchInput& input) {
    const std::size_t directed_index =
        body_index(input.transit_body);
    if (directed_index >= qizheng::western::kBodyCount) {
        return std::unexpected(
            "solar arc search body must be one of the ten major bodies");
    }
    const auto events = qizheng::western::find_solar_arc_aspects(
        provider, natal, input.transit_body, input.start_jd.jd_tdb,
        input.end_jd.jd_tdb);
    if (!events) {
        return std::unexpected(events.error());
    }
    TransitSearchResult result;
    result.summary =
        "太阳弧 " + std::string{kBodyNames[directed_index]} +
        " · 共 " + std::to_string(events->size()) + " 条 · 输入 " +
        std::string{basis_name(input.time_basis)} + " · 事件 UT1";
    result.rows.reserve(events->size());
    for (const qizheng::western::SolarArcAspectEvent& event :
         *events) {
        const std::size_t natal_index = body_index(event.natal_body);
        if (natal_index >= qizheng::western::kBodyCount) {
            return std::unexpected(
                "solar arc search event has an invalid natal body");
        }
        const auto ut1 = qizheng::ut1_jd_from_tdb(event.jd_tdb);
        if (!ut1) {
            return std::unexpected(
                "solar arc search event time: " + ut1.error());
        }
        const auto civil = qizheng::civil_from_ut1_jd(*ut1);
        if (!civil) {
            return std::unexpected(
                "solar arc search event time: " + civil.error());
        }
        result.rows.push_back(
            format_civil_time(*civil) + " UT1  弧" +
            std::string{kBodyShortNames[directed_index]} + "→" +
            std::string{kBodyShortNames[natal_index]} + " " +
            std::string{qizheng::western::aspect_name(event.kind)} +
            " " + fixed(event.separation_deg, 2) + "° · 弧 " +
            fixed(event.arc_deg, 3) + "°");
    }
    return result;
}

}  // namespace qizheng::app
