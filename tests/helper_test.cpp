#include <cstddef>
#include <cstdint>
#include <cstdio>

#include "qizheng/helper.hpp"

namespace {

using qizheng::ChartBody;
using qizheng::HelperKind;
using qizheng::HelperSet;

[[nodiscard]] constexpr std::uint16_t
body_bit(ChartBody body) noexcept {
    return static_cast<std::uint16_t>(
        1u << static_cast<std::size_t>(body));
}

}  // namespace

int main() {
    int failures = 0;

    struct Case {
        const char* label;
        ChartBody star;
        std::uint16_t en;
        std::uint16_t nan;
    };
    constexpr Case cases[] = {
        {"Sun", ChartBody::Sun,
         static_cast<std::uint16_t>(body_bit(ChartBody::Venus) |
                                    body_bit(ChartBody::Mercury)),
         static_cast<std::uint16_t>(body_bit(ChartBody::Jupiter) |
                                    body_bit(ChartBody::ZiQi))},
        {"Moon", ChartBody::Moon, 0,
         static_cast<std::uint16_t>(body_bit(ChartBody::Saturn) |
                                    body_bit(ChartBody::JiDu))},
        {"Mercury", ChartBody::Mercury, body_bit(ChartBody::Venus), 0},
        {"Venus", ChartBody::Venus,
         static_cast<std::uint16_t>(body_bit(ChartBody::Saturn) |
                                    body_bit(ChartBody::JiDu)),
         static_cast<std::uint16_t>(body_bit(ChartBody::Mars) |
                                    body_bit(ChartBody::LuoHou))},
        {"Mars", ChartBody::Mars,
         static_cast<std::uint16_t>(body_bit(ChartBody::Jupiter) |
                                    body_bit(ChartBody::ZiQi)),
         static_cast<std::uint16_t>(body_bit(ChartBody::Mercury) |
                                    body_bit(ChartBody::YueBei))},
        {"Jupiter", ChartBody::Jupiter,
         static_cast<std::uint16_t>(body_bit(ChartBody::Mercury) |
                                    body_bit(ChartBody::YueBei)),
         0},
        {"Saturn", ChartBody::Saturn,
         static_cast<std::uint16_t>(body_bit(ChartBody::Mars) |
                                    body_bit(ChartBody::LuoHou)),
         static_cast<std::uint16_t>(body_bit(ChartBody::Jupiter) |
                                    body_bit(ChartBody::ZiQi))},
    };
    for (const Case& item : cases) {
        const auto actual = qizheng::helper_set(item.star);
        if (!actual || actual->en != item.en ||
            actual->nan != item.nan) {
            std::fprintf(stderr, "%s helper set mismatch\n", item.label);
            ++failures;
        }
    }

    const auto sun = qizheng::helper_set(ChartBody::Sun);
    const auto moon = qizheng::helper_set(ChartBody::Moon);
    if (!sun || !sun->contains(HelperKind::En, ChartBody::Venus) ||
        !sun->contains(HelperKind::En, ChartBody::Mercury) ||
        !sun->contains(HelperKind::Nan, ChartBody::Jupiter) ||
        !sun->contains(HelperKind::Nan, ChartBody::ZiQi) ||
        !moon || !moon->empty(HelperKind::En) ||
        !moon->contains(HelperKind::Nan, ChartBody::Saturn) ||
        !moon->contains(HelperKind::Nan, ChartBody::JiDu)) {
        std::puts("helper membership mismatch");
        ++failures;
    }

    const auto luohou = qizheng::helper_set(ChartBody::LuoHou);
    const auto jidu = qizheng::helper_set(ChartBody::JiDu);
    const auto yuebei = qizheng::helper_set(ChartBody::YueBei);
    const auto ziqi = qizheng::helper_set(ChartBody::ZiQi);
    const auto mars = qizheng::helper_set(ChartBody::Mars);
    const auto saturn = qizheng::helper_set(ChartBody::Saturn);
    const auto mercury = qizheng::helper_set(ChartBody::Mercury);
    const auto jupiter = qizheng::helper_set(ChartBody::Jupiter);
    if (!luohou || !jidu || !yuebei || !ziqi || !mars ||
        !saturn || !mercury || !jupiter ||
        luohou->en != mars->en || luohou->nan != mars->nan ||
        jidu->en != saturn->en || jidu->nan != saturn->nan ||
        yuebei->en != mercury->en || yuebei->nan != mercury->nan ||
        ziqi->en != jupiter->en || ziqi->nan != jupiter->nan) {
        std::puts("four remainders should follow their base star");
        ++failures;
    }

    if (qizheng::helper_name(HelperKind::En) != "恩" ||
        qizheng::helper_name(HelperKind::Nan) != "难" ||
        !qizheng::helper_name(
             static_cast<HelperKind>(99)).empty()) {
        std::puts("helper names mismatch");
        ++failures;
    }

    HelperSet empty;
    if (!empty.empty(HelperKind::En) ||
        !empty.empty(HelperKind::Nan) ||
        empty.contains(static_cast<HelperKind>(99), ChartBody::Sun) ||
        empty.contains(HelperKind::En,
                       static_cast<ChartBody>(99)) ||
        empty.mask(HelperKind::En) != 0) {
        std::puts("empty helper set behavior mismatch");
        ++failures;
    }
    if (qizheng::helper_set(static_cast<ChartBody>(99))) {
        std::puts("expected invalid helper star to error");
        ++failures;
    }

    if (failures != 0) {
        std::fprintf(stderr, "%d helper test(s) failed\n", failures);
        return 1;
    }
    std::puts("helper tests passed");
    return 0;
}
