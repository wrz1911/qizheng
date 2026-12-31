#include "qizheng/chart.hpp"

#include <array>
#include <cmath>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "qizheng/dignity.hpp"
#include "qizheng/mansion.hpp"

namespace qizheng {
namespace {

constexpr std::array<std::string_view, kChartBodyCount> kChartBodyNames = {
    "日", "月", "水", "金", "火", "木", "土", "罗", "计", "孛", "炁",
};

[[nodiscard]] double normalize_degrees(double degrees) noexcept {
    double normalized = std::fmod(degrees, 360.0);
    if (normalized < 0.0) {
        normalized += 360.0;
    }
    return normalized;
}

[[nodiscard]] std::optional<Body> astro_body(ChartBody body) noexcept {
    switch (body) {
        case ChartBody::Sun: return Body::Sun;
        case ChartBody::Moon: return Body::Moon;
        case ChartBody::Mercury: return Body::Mercury;
        case ChartBody::Venus: return Body::Venus;
        case ChartBody::Mars: return Body::Mars;
        case ChartBody::Jupiter: return Body::Jupiter;
        case ChartBody::Saturn: return Body::Saturn;
        case ChartBody::LuoHou:
        case ChartBody::JiDu:
        case ChartBody::YueBei:
        case ChartBody::ZiQi:
            return std::nullopt;
    }
    return std::nullopt;
}

[[nodiscard]] bool valid_branch(EarthlyBranch branch) noexcept {
    return static_cast<std::size_t>(branch) < kEarthlyBranchCount;
}

[[nodiscard]] std::expected<PalaceDegree, std::string>
palace_degree_summary(EarthlyBranch palace,
                      const MansionPosition& position,
                      std::string_view label) {
    const auto yin_yang = branch_yin_yang(palace);
    if (!yin_yang) {
        return std::unexpected(
            "life self summary: invalid " + std::string(label) +
            " palace");
    }
    const auto palace_ruler = branch_ruler(palace);
    if (!palace_ruler) {
        return std::unexpected(
            "life self summary: missing " + std::string(label) +
            " palace ruler");
    }
    if (static_cast<std::size_t>(position.mansion) >= kMansionCount) {
        return std::unexpected(
            "life self summary: invalid " + std::string(label) +
            " mansion");
    }
    if (!std::isfinite(position.degree) || position.degree < 0.0 ||
        position.degree >= 360.0) {
        return std::unexpected(
            "life self summary: " + std::string(label) +
            " mansion degree must be in [0, 360)");
    }
    if (!std::isfinite(position.ancient_degree) ||
        position.ancient_degree < 0.0) {
        return std::unexpected(
            "life self summary: " + std::string(label) +
            " ancient degree must be finite and non-negative");
    }
    const auto degree_ruler = mansion_ruler(position.mansion);
    if (!degree_ruler) {
        return std::unexpected(
            "life self summary: missing " + std::string(label) +
            " degree ruler");
    }
    return PalaceDegree{palace, *yin_yang, *palace_ruler,
                        position, *degree_ruler};
}

[[nodiscard]] std::optional<ChartBodyPosition> position_from_longitude(
    ChartBody body, double longitude_deg, double jd_tdb,
    MansionOptions options, std::string& error) {
    const double longitude = normalize_degrees(longitude_deg);
    const auto mansion = locate_mansion(longitude, jd_tdb, options);
    if (!mansion) {
        error = std::string(chart_body_name(body)) + " mansion: " +
                mansion.error();
        return std::nullopt;
    }
    const auto palace = palace_of_longitude(longitude, jd_tdb, options);
    if (!palace) {
        error = std::string(chart_body_name(body)) + " palace: " +
                palace.error();
        return std::nullopt;
    }
    ChartBodyPosition result;
    result.body = body;
    result.ecliptic_longitude_deg = longitude;
    result.mansion = *mansion;
    result.palace = *palace;
    return result;
}

}  // namespace

std::string_view chart_body_name(ChartBody body) noexcept {
    const auto index = static_cast<std::size_t>(body);
    return index < kChartBodyCount ? kChartBodyNames[index]
                                   : std::string_view{};
}

std::optional<ChartBody> branch_ruler(EarthlyBranch branch) noexcept {
    const auto index = static_cast<std::size_t>(branch);
    if (index >= kEarthlyBranchCount) {
        return std::nullopt;
    }
    constexpr std::array<ChartBody, kEarthlyBranchCount> kRulers = {
        ChartBody::Saturn,   ChartBody::Saturn,  ChartBody::Jupiter,
        ChartBody::Mars,     ChartBody::Venus,   ChartBody::Mercury,
        ChartBody::Sun,      ChartBody::Moon,    ChartBody::Mercury,
        ChartBody::Venus,    ChartBody::Mars,    ChartBody::Jupiter,
    };
    return kRulers[index];
}

std::optional<ChartBody> mansion_ruler(Mansion mansion) noexcept {
    const auto index = static_cast<std::size_t>(mansion);
    if (index >= kMansionCount) {
        return std::nullopt;
    }
    constexpr std::array<ChartBody, kMansionCount> kRulers = {
        ChartBody::Jupiter, ChartBody::Venus,   ChartBody::Saturn,
        ChartBody::Sun,     ChartBody::Moon,    ChartBody::Mars,
        ChartBody::Mercury, ChartBody::Jupiter, ChartBody::Venus,
        ChartBody::Saturn,  ChartBody::Sun,     ChartBody::Moon,
        ChartBody::Mars,    ChartBody::Mercury, ChartBody::Jupiter,
        ChartBody::Venus,   ChartBody::Saturn,  ChartBody::Sun,
        ChartBody::Moon,    ChartBody::Mars,    ChartBody::Mercury,
        ChartBody::Jupiter, ChartBody::Venus,   ChartBody::Saturn,
        ChartBody::Sun,     ChartBody::Moon,    ChartBody::Mars,
        ChartBody::Mercury,
    };
    return kRulers[index];
}

std::expected<LifeSelfSummary, std::string>
life_self_summary(const Chart& chart) {
    const auto life = palace_degree_summary(
        chart.life.palace, chart.life.position, "life");
    if (!life) {
        return std::unexpected(life.error());
    }
    const auto self = palace_degree_summary(
        chart.self.palace, chart.self.position, "self");
    if (!self) {
        return std::unexpected(self.error());
    }
    return LifeSelfSummary{*life, *self};
}

std::expected<Chart, std::string>
build_chart(const EphemerisProvider& provider, const ChartRequest& request) {
    if (!std::isfinite(request.jd_tdb) || !std::isfinite(request.jd_ut1)) {
        return std::unexpected("chart times must be finite");
    }
    if (!valid_branch(request.hour_branch)) {
        return std::unexpected("invalid hour branch");
    }
    if (request.options.jidu_model != JiduModel::TrueNode &&
        request.options.jidu_model != JiduModel::MeanNode &&
        request.options.jidu_model != JiduModel::MeanApogee) {
        return std::unexpected("unsupported Jidu model");
    }
    if (request.options.self_palace_model != SelfPalaceModel::Moon &&
        request.options.self_palace_model != SelfPalaceModel::HourToYou &&
        request.options.self_palace_model != SelfPalaceModel::Sunset &&
        request.options.self_palace_model != SelfPalaceModel::Moonrise) {
        return std::unexpected("unsupported self palace model");
    }
    if (request.options.yuebei_model != YuebeiModel::MeanApogee &&
        request.options.yuebei_model != YuebeiModel::TrueApogee) {
        return std::unexpected("unsupported Yuebei model");
    }

    Chart chart{request, {}, {}, {}, {}};

    constexpr std::array<ChartBody, 7> kAstroBodies = {
        ChartBody::Sun,    ChartBody::Moon,    ChartBody::Mercury,
        ChartBody::Venus,  ChartBody::Mars,    ChartBody::Jupiter,
        ChartBody::Saturn,
    };
    for (const ChartBody chart_body : kAstroBodies) {
        const auto body = astro_body(chart_body);
        if (!body) {
            return std::unexpected("missing astronomical body mapping");
        }
        const auto position =
            provider.apparent_geocentric_ecliptic(*body, request.jd_tdb);
        if (!position) {
            return std::unexpected(
                std::string(chart_body_name(chart_body)) + " position: " +
                position.error());
        }
        std::string error;
        const auto mapped = position_from_longitude(
            chart_body, position->longitude_deg, request.jd_tdb,
            request.options.mansion, error);
        if (!mapped) {
            return std::unexpected(error);
        }
        chart.bodies[static_cast<std::size_t>(chart_body)] = *mapped;
    }

    const auto lunar = provider.lunar_points(request.jd_tdb);
    if (!lunar) {
        return std::unexpected("lunar points: " + lunar.error());
    }
    const double node =
        request.options.jidu_model == JiduModel::TrueNode
            ? lunar->true_node_deg
            : (request.options.jidu_model == JiduModel::MeanNode
                   ? lunar->mean_node_deg
                   : lunar->mean_apogee_deg);
    const double counterpart =
        normalize_degrees(node + 180.0);
    const double yuebei =
        request.options.yuebei_model == YuebeiModel::TrueApogee
            ? lunar->true_apogee_deg
            : lunar->mean_apogee_deg;
    const bool swap = request.options.swap_luohou_jidu;
    const std::array<std::pair<ChartBody, double>, 3> lunar_positions = {{
        {ChartBody::LuoHou, swap ? node : counterpart},
        {ChartBody::JiDu, swap ? counterpart : node},
        {ChartBody::YueBei, yuebei},
    }};
    for (const auto& [chart_body, longitude] : lunar_positions) {
        std::string error;
        const auto mapped = position_from_longitude(
            chart_body, longitude, request.jd_tdb, request.options.mansion,
            error);
        if (!mapped) {
            return std::unexpected(error);
        }
        chart.bodies[static_cast<std::size_t>(chart_body)] = *mapped;
    }

    const auto ziqi = ziqi_position(request.jd_ut1);
    if (!ziqi) {
        return std::unexpected("ziqi: " + ziqi.error());
    }
    ChartBodyPosition ziqi_body;
    ziqi_body.body = ChartBody::ZiQi;
    ziqi_body.ecliptic_longitude_deg = std::nullopt;
    ziqi_body.mansion = ziqi->position;
    ziqi_body.palace = ziqi->palace;
    chart.bodies[static_cast<std::size_t>(ChartBody::ZiQi)] = ziqi_body;

    const auto& sun = chart.bodies[static_cast<std::size_t>(ChartBody::Sun)];
    const auto life =
        life_degree(sun.mansion, sun.palace, request.hour_branch);
    if (!life) {
        return std::unexpected("life point: " + life.error());
    }
    chart.life = *life;

    const auto limit = limit_start(chart.life);
    if (!limit) {
        return std::unexpected("limit: " + limit.error());
    }
    chart.limit = *limit;

    const auto& moon = chart.bodies[static_cast<std::size_t>(ChartBody::Moon)];
    const auto self = self_point(
        moon.mansion, moon.palace, request.hour_branch,
        request.options.self_palace_model,
        request.options.self_horizon_hour_branch);
    if (!self) {
        return std::unexpected("self point: " + self.error());
    }
    chart.self = *self;

    for (auto& body_position : chart.bodies) {
        const auto house = house_of(body_position.palace, chart.life.palace);
        if (!house) {
            return std::unexpected(
                std::string(chart_body_name(body_position.body)) +
                " house: " + house.error());
        }
        body_position.house = *house;
        const auto dignities =
            dignity_set(body_position.body, body_position.palace);
        if (!dignities) {
            return std::unexpected(
                std::string(chart_body_name(body_position.body)) +
                " dignities: " + dignities.error());
        }
        body_position.dignities = *dignities;
    }
    return chart;
}

}  // namespace qizheng

namespace qizheng {

std::expected<ChartBody, std::string> house_lord_branch(
    House house, EarthlyBranch life_palace) {
    constexpr std::string_view kFeature = "house lord";
    if (static_cast<std::size_t>(house) >= kHouseCount) {
        return std::unexpected(std::string(kFeature) + ": invalid house");
    }
    const auto branch = branch_of_house(house, life_palace);
    if (!branch) {
        return std::unexpected(std::string(kFeature) + ": " + branch.error());
    }
    const auto ruler = branch_ruler(*branch);
    if (!ruler) {
        return std::unexpected(std::string(kFeature) +
                               ": branch ruler unavailable");
    }
    return *ruler;
}

std::expected<std::array<HouseLordInfo, kHouseCount>, std::string>
house_lords(const Chart& chart) {
    constexpr std::string_view kFeature = "house lords";
    if (static_cast<std::size_t>(chart.life.palace) >= kEarthlyBranchCount) {
        return std::unexpected(std::string(kFeature) +
                               ": invalid life palace branch");
    }
    std::array<HouseLordInfo, kHouseCount> out{};
    for (std::size_t i = 0; i < kHouseCount; ++i) {
        const House h = static_cast<House>(i);
        const auto pbranch = branch_of_house(h, chart.life.palace);
        if (!pbranch) {
            return std::unexpected(std::string(kFeature) + ": " + pbranch.error());
        }
        const auto lord = branch_ruler(*pbranch);
        if (!lord) {
            return std::unexpected(std::string(kFeature) +
                                   ": branch ruler unavailable");
        }
        bool found_body = false;
        EarthlyBranch lord_branch = EarthlyBranch::Zi;
        for (const auto& b : chart.bodies) {
            if (b.body == *lord) {
                lord_branch = b.palace;
                found_body = true;
                break;
            }
        }
        if (!found_body || static_cast<std::size_t>(lord_branch) >= kEarthlyBranchCount) {
            return std::unexpected(std::string(kFeature) +
                                   ": lord position missing or invalid branch");
        }
        const auto lhouse = house_of(lord_branch, chart.life.palace);
        if (!lhouse) {
            return std::unexpected(std::string(kFeature) + ": " + lhouse.error());
        }
        out[i] = HouseLordInfo{h, *pbranch, *lord, lord_branch, *lhouse};
    }
    return out;
}

}  // namespace qizheng
