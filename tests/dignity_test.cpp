#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <initializer_list>

#include "qizheng/dignity.hpp"

namespace {

using qizheng::EarthlyBranch;
using qizheng::ChartBody;
using qizheng::DignitySet;
using qizheng::DignityState;

[[nodiscard]] DignitySet expected_set(
    std::initializer_list<DignityState> states) {
    DignitySet set;
    for (const DignityState state : states) {
        set.states |= static_cast<std::uint8_t>(
            1u << static_cast<std::size_t>(state));
    }
    return set;
}

}  // namespace

int main() {
    int failures = 0;

    const auto check = [&](const char* label, ChartBody body,
                           EarthlyBranch palace,
                           std::initializer_list<DignityState> states) {
        const auto actual = qizheng::dignity_set(body, palace);
        if (!actual) {
            std::fprintf(stderr, "%s: %s\n", label,
                         actual.error().c_str());
            ++failures;
            return;
        }
        if (*actual != expected_set(states)) {
            std::fprintf(stderr, "%s: dignity set mismatch\n", label);
            ++failures;
        }
    };

    check("Sun Xu", ChartBody::Sun, EarthlyBranch::Xu,
          {DignityState::Miao, DignityState::Wang});
    check("Saturn Zi", ChartBody::Saturn, EarthlyBranch::Zi,
          {DignityState::Yuan, DignityState::Miao,
           DignityState::Le});
    check("Mercury Si", ChartBody::Mercury, EarthlyBranch::Si,
          {DignityState::Yuan, DignityState::Wang,
           DignityState::Le});
    check("Jupiter Hai", ChartBody::Jupiter, EarthlyBranch::Hai,
          {DignityState::Yuan, DignityState::Miao,
           DignityState::Wang, DignityState::Le});
    check("Mars Mao", ChartBody::Mars, EarthlyBranch::Mao,
          {DignityState::Yuan, DignityState::Miao,
           DignityState::Le});
    check("Moon Mao", ChartBody::Moon, EarthlyBranch::Mao,
          {DignityState::Xi});
    check("Jupiter Wei", ChartBody::Jupiter, EarthlyBranch::Wei,
          {DignityState::Wang, DignityState::Xi});
    check("Venus Mao", ChartBody::Venus, EarthlyBranch::Mao,
          {DignityState::Nu});
    check("JiDu Hai", ChartBody::JiDu, EarthlyBranch::Hai,
          {DignityState::Miao});
    check("ZiQi Shen", ChartBody::ZiQi, EarthlyBranch::Shen,
          {DignityState::Miao});
    check("LuoHou Wu", ChartBody::LuoHou, EarthlyBranch::Wu,
          {DignityState::Miao});
    check("Sun Mao empty", ChartBody::Sun, EarthlyBranch::Mao, {});
    check("YueBei Mao empty", ChartBody::YueBei, EarthlyBranch::Mao,
          {});

    constexpr const char* names[] = {"垣", "庙", "旺", "乐", "喜", "怒"};
    for (std::size_t index = 0; index < qizheng::kDignityStateCount;
         ++index) {
        const auto state = static_cast<DignityState>(index);
        if (qizheng::dignity_name(state) != names[index]) {
            std::fprintf(stderr, "dignity name %zu mismatch\n", index);
            ++failures;
        }
    }
    if (!qizheng::dignity_name(static_cast<DignityState>(99)).empty()) {
        std::puts("invalid dignity name should be empty");
        ++failures;
    }

    DignitySet invalid;
    if (invalid.contains(static_cast<DignityState>(99)) ||
        invalid.contains(DignityState::Yuan) || !invalid.empty() ||
        invalid.mask() != 0) {
        std::puts("empty dignity set behavior mismatch");
        ++failures;
    }
    if (qizheng::dignity_set(static_cast<ChartBody>(99),
                             EarthlyBranch::Zi) ||
        qizheng::dignity_set(ChartBody::Sun,
                             static_cast<EarthlyBranch>(99))) {
        std::puts("expected invalid dignity inputs to error");
        ++failures;
    }

    if (failures != 0) {
        std::fprintf(stderr, "%d dignity test(s) failed\n", failures);
        return 1;
    }
    std::puts("dignity tests passed");
    return 0;
}
