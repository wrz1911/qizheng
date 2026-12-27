#include "qizheng/map_projection.hpp"

#include <cmath>
#include <string>
#include <vector>

namespace qizheng {
namespace {

constexpr double kPi = 3.14159265358979323846;

[[nodiscard]] bool valid_projection(MapProjection projection) noexcept {
    switch (projection) {
        case MapProjection::Equirectangular:
        case MapProjection::Mercator:
            return true;
    }
    return false;
}

[[nodiscard]] bool validate_viewport(const MapViewport& viewport,
                                     MapProjection projection,
                                     std::string& error) {
    if (!std::isfinite(viewport.west_longitude_deg) ||
        !std::isfinite(viewport.east_longitude_deg) ||
        !std::isfinite(viewport.south_latitude_deg) ||
        !std::isfinite(viewport.north_latitude_deg)) {
        error = "map projection viewport must be finite";
        return false;
    }
    if (!(viewport.west_longitude_deg < viewport.east_longitude_deg)) {
        error =
            "map projection requires west longitude below east longitude";
        return false;
    }
    if (viewport.east_longitude_deg - viewport.west_longitude_deg >
        360.0) {
        error =
            "map projection longitude span must not exceed 360 degrees";
        return false;
    }
    if (!(viewport.south_latitude_deg < viewport.north_latitude_deg)) {
        error =
            "map projection requires south latitude below north latitude";
        return false;
    }
    if (viewport.south_latitude_deg < -90.0 ||
        viewport.north_latitude_deg > 90.0) {
        error = "map projection latitude must be in [-90, 90] degrees";
        return false;
    }
    if (projection == MapProjection::Mercator &&
        (viewport.south_latitude_deg <= -90.0 ||
         viewport.north_latitude_deg >= 90.0)) {
        error =
            "map projection Mercator latitude must be in (-90, 90) degrees";
        return false;
    }
    return true;
}

[[nodiscard]] double wrap_longitude(double longitude,
                                    double west) noexcept {
    double relative = std::fmod(longitude - west, 360.0);
    if (relative < 0.0) {
        relative += 360.0;
    }
    return west + relative;
}

[[nodiscard]] double mercator_y(double latitude_deg) noexcept {
    const double latitude = latitude_deg * kPi / 180.0;
    return std::asinh(std::tan(latitude));
}

[[nodiscard]] bool validate_latitude(double latitude_deg,
                                     MapProjection projection,
                                     std::string& error) {
    if (!std::isfinite(latitude_deg) ||
        latitude_deg < -90.0 || latitude_deg > 90.0) {
        error =
            "map projection latitude must be finite and in [-90, 90] degrees";
        return false;
    }
    if (projection == MapProjection::Mercator &&
        (latitude_deg <= -90.0 || latitude_deg >= 90.0)) {
        error =
            "map projection Mercator latitude must be in (-90, 90) degrees";
        return false;
    }
    return true;
}

[[nodiscard]] double latitude_fraction(
    double latitude_deg, MapProjection projection,
    const MapViewport& viewport) noexcept {
    if (projection == MapProjection::Mercator) {
        const double top = mercator_y(viewport.north_latitude_deg);
        const double bottom = mercator_y(viewport.south_latitude_deg);
        return (top - mercator_y(latitude_deg)) / (top - bottom);
    }
    return (viewport.north_latitude_deg - latitude_deg) /
           (viewport.north_latitude_deg -
            viewport.south_latitude_deg);
}

}  // namespace

std::string_view map_projection_name(
    MapProjection projection) noexcept {
    switch (projection) {
        case MapProjection::Equirectangular:
            return "等距圆柱";
        case MapProjection::Mercator:
            return "墨卡托";
    }
    return std::string_view{};
}

std::expected<MapPoint, std::string>
project_map_point(const GeoLocation& location,
                  MapProjection projection,
                  const MapViewport& viewport) {
    if (!valid_projection(projection)) {
        return std::unexpected(
            "map projection requires a valid projection kind");
    }
    std::string error;
    if (!validate_viewport(viewport, projection, error)) {
        return std::unexpected(std::move(error));
    }
    if (!std::isfinite(location.longitude_deg) ||
        !std::isfinite(location.latitude_deg)) {
        return std::unexpected(
            "map projection requires finite longitude and latitude");
    }
    if (!validate_latitude(location.latitude_deg, projection, error)) {
        return std::unexpected(std::move(error));
    }
    const double span =
        viewport.east_longitude_deg - viewport.west_longitude_deg;
    const double longitude =
        wrap_longitude(location.longitude_deg,
                       viewport.west_longitude_deg);
    MapPoint point;
    point.x = (longitude - viewport.west_longitude_deg) / span;
    point.y = latitude_fraction(location.latitude_deg, projection,
                                viewport);
    return point;
}

std::expected<std::vector<MapPoint>, std::string>
project_map_path(const std::vector<GeoLocation>& path,
                 MapProjection projection,
                 const MapViewport& viewport) {
    if (!valid_projection(projection)) {
        return std::unexpected(
            "map projection requires a valid projection kind");
    }
    std::string error;
    if (!validate_viewport(viewport, projection, error)) {
        return std::unexpected(std::move(error));
    }
    const double span =
        viewport.east_longitude_deg - viewport.west_longitude_deg;
    std::vector<MapPoint> points;
    points.reserve(path.size());
    bool has_previous = false;
    double previous_longitude = 0.0;
    for (std::size_t index = 0; index < path.size(); ++index) {
        const GeoLocation& location = path[index];
        if (!std::isfinite(location.longitude_deg) ||
            !std::isfinite(location.latitude_deg)) {
            return std::unexpected(
                "map projection requires finite longitude and latitude");
        }
        if (!validate_latitude(location.latitude_deg, projection,
                               error)) {
            return std::unexpected(std::move(error));
        }
        double longitude =
            wrap_longitude(location.longitude_deg,
                           viewport.west_longitude_deg);
        if (has_previous) {
            const double delta = longitude - previous_longitude;
            if (delta > 180.0) {
                longitude -= 360.0;
            } else if (delta < -180.0) {
                longitude += 360.0;
            }
        }
        previous_longitude = longitude;
        has_previous = true;
        MapPoint point;
        point.x = (longitude - viewport.west_longitude_deg) / span;
        point.y = latitude_fraction(location.latitude_deg, projection,
                                    viewport);
        points.push_back(point);
    }
    return points;
}

}  // namespace qizheng
