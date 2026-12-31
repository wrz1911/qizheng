#include <cmath>
#include <cstdio>

#include "qizheng/self.hpp"

namespace {

struct HourCase {
    qizheng::EarthlyBranch hour;
    qizheng::EarthlyBranch expected;
};

// 太阴在子时，以生时加太阴宫，逆数至酉：命例见《七政四余入门课》
// “太阴在子宫，寅时生人，即寅加子上，逆数至巳宫见酉，是巳为身宫”。
constexpr HourCase kMoonZiHourCases[] = {
    {qizheng::EarthlyBranch::Zi, qizheng::EarthlyBranch::Mao},
    {qizheng::EarthlyBranch::Chou, qizheng::EarthlyBranch::Chen},
    {qizheng::EarthlyBranch::Yin, qizheng::EarthlyBranch::Si},
    {qizheng::EarthlyBranch::Mao, qizheng::EarthlyBranch::Wu},
    {qizheng::EarthlyBranch::Chen, qizheng::EarthlyBranch::Wei},
    {qizheng::EarthlyBranch::Si, qizheng::EarthlyBranch::Shen},
    {qizheng::EarthlyBranch::Wu, qizheng::EarthlyBranch::You},
    {qizheng::EarthlyBranch::Wei, qizheng::EarthlyBranch::Xu},
    {qizheng::EarthlyBranch::Shen, qizheng::EarthlyBranch::Hai},
    {qizheng::EarthlyBranch::You, qizheng::EarthlyBranch::Zi},
    {qizheng::EarthlyBranch::Xu, qizheng::EarthlyBranch::Chou},
    {qizheng::EarthlyBranch::Hai, qizheng::EarthlyBranch::Yin},
};

}  // namespace

int main() {
    int failures = 0;

    for (std::size_t life = 0; life < qizheng::kEarthlyBranchCount; ++life) {
        const auto branch = static_cast<qizheng::EarthlyBranch>(life);
        const auto result = qizheng::self_palace(
            branch, qizheng::EarthlyBranch::Yin,
            qizheng::SelfPalaceModel::Moon);
        if (!result || *result != branch) {
            std::fprintf(stderr, "Moon self palace %zu mismatch\n", life);
            ++failures;
        }
    }

    for (const auto& item : kMoonZiHourCases) {
        const auto result = qizheng::self_palace(
            qizheng::EarthlyBranch::Zi, item.hour,
            qizheng::SelfPalaceModel::HourToYou);
        if (!result || *result != item.expected) {
            std::fprintf(stderr, "hour-to-you self palace mismatch\n");
            ++failures;
        }
    }

    const qizheng::MansionPosition moon_mansion{
        qizheng::Mansion::Fang, 12.5, 12.67};
    const auto moon_self = qizheng::self_point(
        moon_mansion, qizheng::EarthlyBranch::Mao,
        qizheng::EarthlyBranch::Xu, qizheng::SelfPalaceModel::Moon);
    if (!moon_self || moon_self->palace != qizheng::EarthlyBranch::Mao ||
        moon_self->moon_palace != qizheng::EarthlyBranch::Mao ||
        moon_self->position.mansion != qizheng::Mansion::Fang ||
        moon_self->position.degree != 12.5 ||
        moon_self->position.ancient_degree != 12.67) {
        std::puts("Moon self point mismatch");
        ++failures;
    }

    const auto hour_self = qizheng::self_point(
        moon_mansion, qizheng::EarthlyBranch::Zi,
        qizheng::EarthlyBranch::Yin,
        qizheng::SelfPalaceModel::HourToYou);
    if (!hour_self || hour_self->palace != qizheng::EarthlyBranch::Si ||
        hour_self->moon_palace != qizheng::EarthlyBranch::Zi ||
        hour_self->position.mansion != qizheng::Mansion::Fang ||
        hour_self->position.degree != 12.5) {
        std::puts("hour-to-you self point mismatch");
        ++failures;
    }

    if (qizheng::self_palace(
            static_cast<qizheng::EarthlyBranch>(99),
            qizheng::EarthlyBranch::Zi) ||
        qizheng::self_palace(
            qizheng::EarthlyBranch::Zi,
            static_cast<qizheng::EarthlyBranch>(99)) ||
        qizheng::self_palace(
            qizheng::EarthlyBranch::Zi, qizheng::EarthlyBranch::Zi,
            static_cast<qizheng::SelfPalaceModel>(99)) ||
        qizheng::self_point(
            {static_cast<qizheng::Mansion>(99), 0.0, 0.0},
            qizheng::EarthlyBranch::Zi, qizheng::EarthlyBranch::Zi) ||
        qizheng::self_point(
            {qizheng::Mansion::Fang, std::nan(""), 0.0},
            qizheng::EarthlyBranch::Zi, qizheng::EarthlyBranch::Zi) ||
        qizheng::self_point(
            {qizheng::Mansion::Fang, 360.0, 0.0},
            qizheng::EarthlyBranch::Zi, qizheng::EarthlyBranch::Zi)) {
        std::puts("expected invalid self inputs to error");
        ++failures;
    }

    if (failures != 0) {
        std::fprintf(stderr, "%d self test(s) failed\n", failures);
        return 1;
    }
    std::puts("self tests passed");
    {
        using namespace qizheng;
        // Sunset / Moonrise formula: (moon_palace + hour_branch - horizon_branch) mod 12
        for (int m = 0; m < 12; ++m) {
            for (int h = 0; h < 12; ++h) {
                for (int hb = 0; hb < 12; hb += 3) {
                    const int exp = ((m + h - hb) % 12 + 12) % 12;
                    const auto r1 = self_palace(static_cast<EarthlyBranch>(m),
                        static_cast<EarthlyBranch>(h), SelfPalaceModel::Sunset,
                        static_cast<EarthlyBranch>(hb));
                    const auto r2 = self_palace(static_cast<EarthlyBranch>(m),
                        static_cast<EarthlyBranch>(h), SelfPalaceModel::Moonrise,
                        static_cast<EarthlyBranch>(hb));
                    if (!r1 || !r2 || static_cast<int>(*r1) != exp || static_cast<int>(*r2) != exp) {
                        ++failures;
                        std::puts("self sunset/moonrise formula mismatch");
                    }
                }
            }
        }
        if (self_palace(EarthlyBranch::Zi, EarthlyBranch::Yin, SelfPalaceModel::Sunset) ||
            self_point(MansionPosition{Mansion::Jiao, 1.0}, EarthlyBranch::Zi,
                       EarthlyBranch::Yin, SelfPalaceModel::Moonrise)) {
            std::puts("self horizon model accepted missing branch");
            ++failures;
        }
        if (self_palace(EarthlyBranch::Zi, EarthlyBranch::Yin, SelfPalaceModel::Sunset,
                        static_cast<EarthlyBranch>(12))) {
            std::puts("self horizon model accepted invalid branch");
            ++failures;
        }
        // Existing models still work and ignore horizon arg.
        const auto old_h = self_palace(EarthlyBranch::Zi, EarthlyBranch::Yin,
            SelfPalaceModel::HourToYou, EarthlyBranch::You);
        if (!old_h || *old_h != EarthlyBranch::Si) {
            std::puts("self HourToYou compatibility broken");
            ++failures;
        }
    }
    return 0;
}
