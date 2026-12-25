#include <array>
#include <cstddef>
#include <cstdio>
#include <string_view>

#include "qizheng/ganzhi.hpp"

namespace {

using qizheng::EarthlyBranch;
using qizheng::HeavenlyStem;
using qizheng::WuXing;

struct StemName {
    HeavenlyStem stem;
    std::string_view name;
};

constexpr StemName kStemNames[] = {
    {HeavenlyStem::Jia, "甲"},  {HeavenlyStem::Yi, "乙"},
    {HeavenlyStem::Bing, "丙"}, {HeavenlyStem::Ding, "丁"},
    {HeavenlyStem::Wu, "戊"},   {HeavenlyStem::Ji, "己"},
    {HeavenlyStem::Geng, "庚"}, {HeavenlyStem::Xin, "辛"},
    {HeavenlyStem::Ren, "壬"},  {HeavenlyStem::Gui, "癸"},
};

struct ElementName {
    WuXing element;
    std::string_view name;
};

constexpr ElementName kElementNames[] = {
    {WuXing::Wood, "木"}, {WuXing::Fire, "火"}, {WuXing::Earth, "土"},
    {WuXing::Metal, "金"}, {WuXing::Water, "水"},
};

// The thirty nayin elements for 甲子乙丑 .. 壬戌癸亥, from the standard
// sixty-cycle table. This is also verified against tyme4cpp's Sound names.
constexpr std::array<WuXing, 30> kNayin = {
    WuXing::Metal, WuXing::Fire,  WuXing::Wood,  WuXing::Earth,
    WuXing::Metal, WuXing::Fire,  WuXing::Water, WuXing::Earth,
    WuXing::Metal, WuXing::Wood,  WuXing::Water, WuXing::Earth,
    WuXing::Fire,  WuXing::Wood,  WuXing::Water, WuXing::Metal,
    WuXing::Fire,  WuXing::Wood,  WuXing::Earth, WuXing::Metal,
    WuXing::Fire,  WuXing::Water, WuXing::Earth, WuXing::Metal,
    WuXing::Wood,  WuXing::Water, WuXing::Earth, WuXing::Fire,
    WuXing::Wood,  WuXing::Water,
};

}  // namespace

int main() {
    int failures = 0;

    for (const auto& item : kStemNames) {
        if (qizheng::heavenly_stem_name(item.stem) != item.name) {
            std::fprintf(stderr, "stem name %.*s mismatch\n",
                         static_cast<int>(item.name.size()),
                         item.name.data());
            ++failures;
        }
    }
    if (!qizheng::heavenly_stem_name(
             static_cast<HeavenlyStem>(99)).empty()) {
        std::puts("invalid stem name should be empty");
        ++failures;
    }
    for (const auto& item : kElementNames) {
        if (qizheng::wuxing_name(item.element) != item.name) {
            std::fprintf(stderr, "wuxing name %.*s mismatch\n",
                         static_cast<int>(item.name.size()),
                         item.name.data());
            ++failures;
        }
    }
    if (!qizheng::wuxing_name(static_cast<WuXing>(99)).empty()) {
        std::puts("invalid wuxing name should be empty");
        ++failures;
    }

    for (int index = 0; index < 60; ++index) {
        const auto cycle = qizheng::sixty_cycle_index(
            static_cast<HeavenlyStem>(index % 10),
            static_cast<EarthlyBranch>(index % 12));
        if (!cycle ||
            *cycle != static_cast<std::size_t>(index)) {
            std::fprintf(stderr,
                         "sixty-cycle index %d mismatch\n", index);
            ++failures;
        }
        const auto result = qizheng::nayin_element(
            static_cast<HeavenlyStem>(index % 10),
            static_cast<EarthlyBranch>(index % 12));
        if (!result || *result != kNayin[static_cast<std::size_t>(index / 2)]) {
            std::fprintf(stderr,
                         "nayin %d (%d/%d) mismatch\n", index,
                         index % 10, index % 12);
            ++failures;
        }
    }

    if (qizheng::nayin_element(HeavenlyStem::Jia, EarthlyBranch::Chou) ||
        qizheng::nayin_element(HeavenlyStem::Yi, EarthlyBranch::Zi) ||
        qizheng::nayin_element(static_cast<HeavenlyStem>(99),
                               EarthlyBranch::Zi) ||
        qizheng::nayin_element(HeavenlyStem::Jia,
                               static_cast<EarthlyBranch>(99))) {
        std::puts("invalid nayin input should error");
        ++failures;
    }
    if (qizheng::sixty_cycle_index(
            HeavenlyStem::Jia, EarthlyBranch::Chou) ||
        qizheng::sixty_cycle_index(
            HeavenlyStem::Yi, EarthlyBranch::Zi) ||
        qizheng::sixty_cycle_index(
            static_cast<HeavenlyStem>(99), EarthlyBranch::Zi) ||
        qizheng::sixty_cycle_index(
            HeavenlyStem::Jia,
            static_cast<EarthlyBranch>(99))) {
        std::puts("invalid sixty-cycle pair should error");
        ++failures;
    }

    if (failures != 0) {
        std::fprintf(stderr, "%d ganzhi test(s) failed\n", failures);
        return 1;
    }
    std::puts("ganzhi tests passed");
    return 0;
}
