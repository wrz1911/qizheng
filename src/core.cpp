#include "qizheng/qizheng.hpp"

#include "qizheng/astro.hpp"

namespace qizheng {

std::string_view version() noexcept {
    return "0.1.0";
}

std::string_view body_name(Body body) noexcept {
    switch (body) {
        case Body::Sun: return "Sun";
        case Body::Moon: return "Moon";
        case Body::Mercury: return "Mercury";
        case Body::Venus: return "Venus";
        case Body::Mars: return "Mars";
        case Body::Jupiter: return "Jupiter";
        case Body::Saturn: return "Saturn";
        case Body::Uranus: return "Uranus";
        case Body::Neptune: return "Neptune";
        case Body::Pluto: return "Pluto";
        case Body::Earth: return "Earth";
    }
    return "Unknown";
}

}  // namespace qizheng
