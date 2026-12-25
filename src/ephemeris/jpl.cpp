#include "qizheng/ephemeris/jpl.hpp"

#include <memory>
#include <utility>

#include "ephemeris/reduction.hpp"
#include "ephemeris/spk.hpp"

namespace qizheng::ephemeris {
namespace {

[[nodiscard]] int naif_target(Body body) {
    switch (body) {
        case Body::Sun: return 10;
        case Body::Moon: return 301;
        case Body::Mercury: return 199;
        case Body::Venus: return 299;
        // DE440s has no body-center segment for these bodies; use the
        // available barycenter until a planet-center correction is added.
        case Body::Mars: return 4;
        case Body::Jupiter: return 5;
        case Body::Saturn: return 6;
        case Body::Uranus: return 7;
        case Body::Neptune: return 8;
        case Body::Pluto: return 9;
        case Body::Earth: return 399;
    }
    return -1;
}

}  // namespace

struct JplEphemeris::Impl {
    explicit Impl(detail::SpkKernel&& kernel) : kernel(std::move(kernel)) {}

    detail::SpkKernel kernel;
};

JplEphemeris::JplEphemeris(std::unique_ptr<Impl> impl) noexcept
    : impl_(std::move(impl)) {}

JplEphemeris::JplEphemeris(JplEphemeris&& other) noexcept = default;
JplEphemeris& JplEphemeris::operator=(JplEphemeris&& other) noexcept = default;
JplEphemeris::~JplEphemeris() = default;

std::expected<JplEphemeris, std::string>
JplEphemeris::open(std::string_view spk_path) {
    auto kernel = detail::SpkKernel::open(spk_path);
    if (!kernel) {
        return std::unexpected(kernel.error());
    }
    return JplEphemeris(std::make_unique<Impl>(std::move(*kernel)));
}

std::expected<StateVector, std::string>
JplEphemeris::barycentric_state(Body body, double jd_tdb) const {
    if (!impl_) {
        return std::unexpected("JPL ephemeris is not initialized");
    }
    const int target = naif_target(body);
    if (target < 0) {
        return std::unexpected("unsupported body");
    }
    return impl_->kernel.barycentric_state(target, jd_tdb);
}

std::expected<EclipticPosition, std::string>
JplEphemeris::apparent_geocentric_ecliptic(Body body, double jd_tdb) const {
    if (!impl_) {
        return std::unexpected("JPL ephemeris is not initialized");
    }
    return detail::apparent_geocentric_ecliptic(*this, body, jd_tdb);
}

std::expected<LunarPoints, std::string>
JplEphemeris::lunar_points(double jd_tdb) const {
    if (!impl_) {
        return std::unexpected("JPL ephemeris is not initialized");
    }
    return detail::lunar_points(*this, jd_tdb);
}

}  // namespace qizheng::ephemeris
