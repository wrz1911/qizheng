#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>

#include "qizheng/helper.hpp"
#include "qizheng/wuxing.hpp"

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

    {
        using qizheng::WuXing;
        using qizheng::WuXingRelation;
        constexpr std::array<WuXing, qizheng::kWuXingCount> kElements = {
            WuXing::Wood,  WuXing::Fire, WuXing::Earth,
            WuXing::Metal, WuXing::Water,
        };
        bool cycles_ok = true;
        for (std::size_t index = 0; index < kElements.size(); ++index) {
            const auto subject = kElements[index];
            for (std::size_t target_index = 0;
                 target_index < kElements.size(); ++target_index) {
                const auto target = kElements[target_index];
                const bool generates =
                    target_index == (index + 1) % kElements.size();
                const bool overcomes =
                    target_index == (index + 2) % kElements.size();
                if (qizheng::wuxing_generates(subject, target) !=
                        generates ||
                    qizheng::wuxing_overcomes(subject, target) !=
                        overcomes) {
                    cycles_ok = false;
                }
            }
        }
        if (!cycles_ok ||
            qizheng::wuxing_generates(
                static_cast<WuXing>(99), WuXing::Wood) ||
            qizheng::wuxing_overcomes(
                WuXing::Wood, static_cast<WuXing>(99))) {
            std::puts("wuxing generating/overcoming cycles mismatch");
            ++failures;
        }
        if (qizheng::wuxing_relation_name(WuXingRelation::En) != "恩" ||
            qizheng::wuxing_relation_name(WuXingRelation::Yong) != "用" ||
            qizheng::wuxing_relation_name(WuXingRelation::Chou) != "仇" ||
            qizheng::wuxing_relation_name(WuXingRelation::Nan) != "难" ||
            !qizheng::wuxing_relation_name(
                 static_cast<WuXingRelation>(99)).empty()) {
            std::puts("wuxing relation names mismatch");
            ++failures;
        }
    }

    {
        using qizheng::WuXing;
        struct BodyElementCase {
            ChartBody body;
            WuXing element;
        };
        constexpr BodyElementCase kCases[] = {
            {ChartBody::Mercury, WuXing::Water},
            {ChartBody::Venus, WuXing::Metal},
            {ChartBody::Mars, WuXing::Fire},
            {ChartBody::Jupiter, WuXing::Wood},
            {ChartBody::Saturn, WuXing::Earth},
            {ChartBody::LuoHou, WuXing::Fire},
            {ChartBody::JiDu, WuXing::Earth},
            {ChartBody::YueBei, WuXing::Water},
            {ChartBody::ZiQi, WuXing::Wood},
        };
        for (const BodyElementCase& item : kCases) {
            const auto element = qizheng::chart_body_wuxing(item.body);
            if (!element || *element != item.element) {
                std::fprintf(stderr, "%zu body element mismatch\n",
                             static_cast<std::size_t>(item.body));
                ++failures;
            }
        }
        if (qizheng::chart_body_wuxing(ChartBody::Sun) ||
            qizheng::chart_body_wuxing(ChartBody::Moon) ||
            qizheng::chart_body_wuxing(
                static_cast<ChartBody>(99))) {
            std::puts("sun, moon and invalid bodies have no wuxing");
            ++failures;
        }
    }

    {
        using qizheng::EarthlyBranch;
        using qizheng::WuXing;
        struct PalaceElementCase {
            EarthlyBranch branch;
            WuXing element;
        };
        constexpr PalaceElementCase kCases[] = {
            {EarthlyBranch::Zi, WuXing::Earth},
            {EarthlyBranch::Chou, WuXing::Earth},
            {EarthlyBranch::Yin, WuXing::Wood},
            {EarthlyBranch::Mao, WuXing::Fire},
            {EarthlyBranch::Chen, WuXing::Metal},
            {EarthlyBranch::Si, WuXing::Water},
            {EarthlyBranch::Shen, WuXing::Water},
            {EarthlyBranch::You, WuXing::Metal},
            {EarthlyBranch::Xu, WuXing::Fire},
            {EarthlyBranch::Hai, WuXing::Wood},
        };
        for (const PalaceElementCase& item : kCases) {
            const auto element =
                qizheng::life_palace_wuxing(item.branch);
            if (!element || *element != item.element) {
                std::fprintf(stderr, "%zu life palace element mismatch\n",
                             static_cast<std::size_t>(item.branch));
                ++failures;
            }
        }
        if (qizheng::life_palace_wuxing(EarthlyBranch::Wu) ||
            qizheng::life_palace_wuxing(EarthlyBranch::Wei) ||
            qizheng::life_palace_wuxing(
                static_cast<EarthlyBranch>(99))) {
            std::puts("sun/moon palaces and invalid branches have no ordinary wuxing");
            ++failures;
        }
    }

    {
        using qizheng::EarthlyBranch;
        using qizheng::WuXingRelation;
        using qizheng::WuXingRelationSet;
        constexpr std::uint16_t kWood =
            static_cast<std::uint16_t>(
                body_bit(ChartBody::Jupiter) |
                body_bit(ChartBody::ZiQi));
        constexpr std::uint16_t kFire =
            static_cast<std::uint16_t>(
                body_bit(ChartBody::Mars) |
                body_bit(ChartBody::LuoHou));
        constexpr std::uint16_t kEarth =
            static_cast<std::uint16_t>(
                body_bit(ChartBody::Saturn) |
                body_bit(ChartBody::JiDu));
        constexpr std::uint16_t kMetal = body_bit(ChartBody::Venus);
        constexpr std::uint16_t kWater =
            static_cast<std::uint16_t>(
                body_bit(ChartBody::Mercury) |
                body_bit(ChartBody::YueBei));
        constexpr std::uint16_t kLuminaries =
            static_cast<std::uint16_t>(
                body_bit(ChartBody::Sun) |
                body_bit(ChartBody::Moon));
        struct RelationCase {
            EarthlyBranch branch;
            std::uint16_t en;
            std::uint16_t yong;
            std::uint16_t chou;
            std::uint16_t nan;
        };
        constexpr RelationCase kCases[] = {
            {EarthlyBranch::Zi, kFire, kMetal, kWater, kWood},
            {EarthlyBranch::Chou, kFire, kMetal, kWater, kWood},
            {EarthlyBranch::Yin, kWater, kFire, kEarth, kMetal},
            {EarthlyBranch::Mao, kWood, kEarth, kMetal, kWater},
            {EarthlyBranch::Chen, kEarth, kWater, kWood, kFire},
            {EarthlyBranch::Si, kMetal, kWood, kFire, kEarth},
            {EarthlyBranch::Wu,
             static_cast<std::uint16_t>(
                 kMetal | body_bit(ChartBody::Mercury)),
             kFire, kEarth, kWood},
            {EarthlyBranch::Wei, kMetal, kWood, kFire, kEarth},
            {EarthlyBranch::Shen, kMetal, kWood, kFire, kEarth},
            {EarthlyBranch::You, kEarth, kWater, kWood, kFire},
            {EarthlyBranch::Xu, kWood, kEarth, kMetal, kWater},
            {EarthlyBranch::Hai, kWater, kFire, kEarth, kMetal},
        };
        for (const RelationCase& item : kCases) {
            const auto actual =
                qizheng::life_palace_wuxing_relations(item.branch);
            if (!actual) {
                std::fprintf(stderr,
                             "life palace wuxing %zu failed\n",
                             static_cast<std::size_t>(item.branch));
                ++failures;
                continue;
            }
            if (actual->en != item.en || actual->yong != item.yong ||
                actual->chou != item.chou || actual->nan != item.nan ||
                ((actual->en | actual->yong | actual->chou |
                  actual->nan) &
                 kLuminaries) != 0) {
                std::fprintf(stderr,
                             "life palace wuxing set %zu mismatch\n",
                             static_cast<std::size_t>(item.branch));
                ++failures;
            }
            const auto ruler = qizheng::branch_ruler(item.branch);
            if (!ruler) {
                std::fprintf(stderr,
                             "missing ruler for palace %zu\n",
                             static_cast<std::size_t>(item.branch));
                ++failures;
                continue;
            }
            const auto table = qizheng::helper_set(*ruler);
            if (!table ||
                (table->en &
                 static_cast<std::uint16_t>(~actual->en)) != 0 ||
                (table->nan &
                 static_cast<std::uint16_t>(~actual->nan)) != 0) {
                std::fprintf(stderr,
                             "helper table conflicts with palace %zu\n",
                             static_cast<std::size_t>(item.branch));
                ++failures;
            }
        }
        const auto zi =
            qizheng::life_palace_wuxing_relations(
                EarthlyBranch::Zi);
        if (!zi ||
            zi->mask(WuXingRelation::En) != kFire ||
            !zi->contains(WuXingRelation::En, ChartBody::Mars) ||
            zi->contains(WuXingRelation::En, ChartBody::Sun) ||
            zi->empty(WuXingRelation::En) ||
            !zi->contains(WuXingRelation::Yong,
                          ChartBody::Venus) ||
            zi->empty(WuXingRelation::Yong)) {
            std::puts("zi palace relation set semantics mismatch");
            ++failures;
        }
        WuXingRelationSet empty_set;
        if (!empty_set.empty(WuXingRelation::En) ||
            !empty_set.empty(WuXingRelation::Yong) ||
            !empty_set.empty(WuXingRelation::Chou) ||
            !empty_set.empty(WuXingRelation::Nan) ||
            empty_set.mask(WuXingRelation::En) != 0 ||
            empty_set.contains(WuXingRelation::En,
                               ChartBody::Sun) ||
            empty_set.contains(
                static_cast<WuXingRelation>(99),
                ChartBody::Sun) ||
            empty_set.contains(
                WuXingRelation::En,
                static_cast<ChartBody>(99))) {
            std::puts("empty wuxing relation set behavior mismatch");
            ++failures;
        }
        const auto invalid =
            qizheng::life_palace_wuxing_relations(
                static_cast<EarthlyBranch>(99));
        if (invalid ||
            invalid.error().find("life palace wuxing") ==
                std::string::npos) {
            std::puts("expected invalid palace wuxing branch to error");
            ++failures;
        }
    }

    if (failures != 0) {
        std::fprintf(stderr, "%d helper test(s) failed\n", failures);
        return 1;
    }
    std::puts("helper tests passed");
    return 0;
}
