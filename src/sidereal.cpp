#include "qizheng/sidereal.hpp"

#include "tyme/time/sidereal.h"

namespace qizheng {

std::expected<EarthOrientation, std::string>
earth_orientation(double jd_ut1, double jd_tt) {
    const auto oriented =
        tyme::time::earth_orientation(jd_ut1, jd_tt);
    if (!oriented) {
        return std::unexpected(oriented.error());
    }
    return EarthOrientation{
        oriented->gmst_deg,
        oriented->gast_deg,
        oriented->true_obliquity_deg,
    };
}

double local_apparent_sidereal_time_deg(
    double gast_deg, const GeoLocation& location) noexcept {
    return tyme::time::local_apparent_sidereal_time_deg(
        gast_deg, location.longitude_deg);
}

}  // namespace qizheng
