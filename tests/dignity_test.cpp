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
using qizheng::Mansion;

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

    const auto check_mansion =
        [&](const char* label, ChartBody body, EarthlyBranch palace,
            Mansion mansion, std::initializer_list<DignityState> states) {
            const auto actual =
                qizheng::dignity_set(body, palace, mansion);
            if (!actual) {
                std::fprintf(stderr, "%s: %s\n", label,
                             actual.error().c_str());
                ++failures;
                return;
            }
            if (*actual != expected_set(states)) {
                std::fprintf(stderr, "%s: mansion dignity set mismatch\n",
                             label);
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

    check_mansion("Moon Zi Wei ascend", ChartBody::Moon,
                  EarthlyBranch::Zi, Mansion::Wei2,
                  {DignityState::Dian});
    check_mansion("Moon Zi Xu no ascend", ChartBody::Moon,
                  EarthlyBranch::Zi, Mansion::Xu, {});
    check_mansion("Moon Zi Nv no ascend", ChartBody::Moon,
                  EarthlyBranch::Zi, Mansion::Nv, {});
    check_mansion("Sun Wu Xing ascend", ChartBody::Sun,
                  EarthlyBranch::Wu, Mansion::Xing,
                  {DignityState::Yuan, DignityState::Le,
                   DignityState::Dian});
    check_mansion("Sun Wu Jiao no ascend", ChartBody::Sun,
                  EarthlyBranch::Wu, Mansion::Jiao,
                  {DignityState::Yuan, DignityState::Le});
    check_mansion("Mercury Si Ji ascend", ChartBody::Mercury,
                  EarthlyBranch::Si, Mansion::Ji,
                  {DignityState::Yuan, DignityState::Wang,
                   DignityState::Le, DignityState::Dian});
    check_mansion("LuoHou Wu Xing no ascend", ChartBody::LuoHou,
                  EarthlyBranch::Wu, Mansion::Xing,
                  {DignityState::Miao});

    bool full_mansion_ok = true;
    for (std::size_t body_index = 0;
         body_index < qizheng::kChartBodyCount; ++body_index) {
        const auto body = static_cast<ChartBody>(body_index);
        for (std::size_t branch_index = 0;
             branch_index < qizheng::kEarthlyBranchCount;
             ++branch_index) {
            const auto branch =
                static_cast<EarthlyBranch>(branch_index);
            const auto base = qizheng::dignity_set(body, branch);
            if (!base) {
                full_mansion_ok = false;
                continue;
            }
            for (std::size_t mansion_index = 0;
                 mansion_index < qizheng::kMansionCount;
                 ++mansion_index) {
                const auto mansion =
                    static_cast<Mansion>(mansion_index);
                const auto actual =
                    qizheng::dignity_set(body, branch, mansion);
                DignitySet expected = *base;
                const auto ruler = qizheng::mansion_ruler(mansion);
                if (ruler && *ruler == body) {
                    expected.states |= static_cast<std::uint8_t>(
                        1u << static_cast<std::size_t>(
                            DignityState::Dian));
                }
                if (!actual || *actual != expected) {
                    full_mansion_ok = false;
                }
            }
        }
    }
    if (!full_mansion_ok) {
        std::puts("full body/palace/mansion dignity mismatch");
        ++failures;
    }

    constexpr const char* names[] = {"垣", "庙", "旺", "乐",
                                     "喜", "怒", "殿"};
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
    if (qizheng::dignity_set(ChartBody::Sun,
                             EarthlyBranch::Wu,
                             static_cast<Mansion>(99)) ||
        qizheng::dignity_set(static_cast<ChartBody>(99),
                             EarthlyBranch::Wu, Mansion::Jiao) ||
        qizheng::dignity_set(ChartBody::Sun,
                             static_cast<EarthlyBranch>(99),
                             Mansion::Jiao)) {
        std::puts("expected invalid mansion dignity inputs to error");
        ++failures;
    }

    if (failures != 0) {
        std::fprintf(stderr, "%d dignity test(s) failed\n", failures);
        return 1;
    }
    std::puts("dignity tests passed");
    return 0;
}
