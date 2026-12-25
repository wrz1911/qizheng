#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string_view>

#include "qizheng/huayao.hpp"

namespace {

using qizheng::ChartBody;
using qizheng::EarthlyBranch;
using qizheng::EarthlyBranch::Chou;
using qizheng::EarthlyBranch::Hai;
using qizheng::EarthlyBranch::Wei;
using qizheng::EarthlyBranch::Wu;
using qizheng::EarthlyBranch::Yin;
using qizheng::EarthlyBranch::Zi;
using qizheng::HeavenlyStem;
using qizheng::HuayaoResult;

constexpr std::array<std::string_view, qizheng::kHuayaoRowCount>
    kRowNames = {
        "天禄", "天暗", "天福", "天耗", "天荫", "天贵", "天刑", "天印",
        "天囚", "天权", "食神", "伤官", "偏才", "正财", "七杀", "天官",
        "枭神", "印绶",
    };

constexpr std::array<std::string_view, qizheng::kHuayaoTableCount>
    kTableNames = {
        "文星", "魁星", "官星", "生官", "印星", "催官", "禄神", "喜神",
        "科名", "天嗣", "爵星", "天马", "地驿", "血支", "血忌", "产星",
        "值难", "地纬", "职元", "局主", "天经", "天元", "地元", "人元",
    };

constexpr std::array<std::string_view, qizheng::kHuayaoRuleCount>
    kRuleNames = {"科甲", "寿元", "禄元", "马元"};

[[nodiscard]] constexpr std::uint16_t
bit(ChartBody body) noexcept {
    return static_cast<std::uint16_t>(
        1u << static_cast<std::size_t>(body));
}

void check_names(const HuayaoResult& result, int& failures) {
    for (std::size_t index = 0; index < kRowNames.size(); ++index) {
        if (result.rows[index].name != kRowNames[index]) {
            std::fprintf(stderr, "row %zu name mismatch\n", index);
            ++failures;
        }
    }
    for (std::size_t index = 0; index < kTableNames.size(); ++index) {
        if (result.tables[index].name != kTableNames[index]) {
            std::fprintf(stderr, "table %zu name mismatch\n", index);
            ++failures;
        }
    }
    for (std::size_t index = 0; index < kRuleNames.size(); ++index) {
        if (result.rules[index].name != kRuleNames[index]) {
            std::fprintf(stderr, "rule %zu name mismatch\n", index);
            ++failures;
        }
    }
}

void check_mask(const char* label, const qizheng::ChartBodySet& set,
                std::uint16_t expected, int& failures) {
    if (set.mask() != expected) {
        std::fprintf(stderr, "%s star mask mismatch\n", label);
        ++failures;
    }
}

}  // namespace

int main() {
    int failures = 0;
    const qizheng::HuayaoInput first_input{
        HeavenlyStem::Jia, Zi, Yin, Yin};
    const auto first = qizheng::huayao(first_input);
    if (!first) {
        std::fprintf(stderr, "first huayao: %s\n",
                     first.error().c_str());
        return 1;
    }
    const HuayaoResult& a = *first;
    check_names(a, failures);

    check_mask("天禄", a.rows[0].stars, bit(ChartBody::Mars), failures);
    check_mask("天暗", a.rows[1].stars, bit(ChartBody::YueBei), failures);
    check_mask("天福", a.rows[2].stars, bit(ChartBody::Jupiter), failures);
    check_mask("天荫", a.rows[4].stars, bit(ChartBody::Saturn), failures);
    check_mask("天刑", a.rows[6].stars, bit(ChartBody::Mercury), failures);
    check_mask("天囚", a.rows[8].stars, bit(ChartBody::JiDu), failures);
    check_mask("天权", a.rows[9].stars, bit(ChartBody::LuoHou), failures);
    check_mask("印绶", a.rows[17].stars, bit(ChartBody::LuoHou), failures);
    int xiong_count = 0;
    for (std::size_t index = 0; index < kRowNames.size(); ++index) {
        const bool expected =
            a.rows[index].name == "天暗" || a.rows[index].name == "天耗" ||
            a.rows[index].name == "天刑" || a.rows[index].name == "天囚";
        if (a.rows[index].inauspicious != expected) {
            std::fprintf(stderr, "row %zu xiong flag mismatch\n", index);
            ++failures;
        }
        xiong_count += a.rows[index].inauspicious ? 1 : 0;
    }
    if (xiong_count != 4) {
        std::puts("expected exactly four xiong rows");
        ++failures;
    }

    check_mask("文星", a.tables[0].stars, bit(ChartBody::LuoHou), failures);
    check_mask("禄神", a.tables[6].stars,
               static_cast<std::uint16_t>(bit(ChartBody::Jupiter) |
                                          bit(ChartBody::YueBei)),
               failures);
    if (a.tables[6].stars.mask() == 0 ||
        !a.tables[6].stars.contains(ChartBody::Jupiter) ||
        !a.tables[6].stars.contains(ChartBody::YueBei) ||
        a.tables[6].stars.contains(ChartBody::Mars)) {
        std::puts("禄神 multi-star membership mismatch");
        ++failures;
    }
    check_mask("爵星", a.tables[10].stars, bit(ChartBody::Saturn), failures);
    check_mask("值难", a.tables[16].stars, bit(ChartBody::Sun), failures);
    check_mask("地纬", a.tables[17].stars, bit(ChartBody::Jupiter), failures);
    check_mask("职元", a.tables[18].stars, bit(ChartBody::Venus), failures);
    check_mask("人元", a.tables[23].stars, bit(ChartBody::Jupiter), failures);

    check_mask("科甲", a.rules[0].stars, bit(ChartBody::Mercury), failures);
    check_mask("寿元", a.rules[1].stars, bit(ChartBody::Venus), failures);
    check_mask("禄元", a.rules[2].stars, bit(ChartBody::Jupiter), failures);
    check_mask("马元", a.rules[3].stars, bit(ChartBody::Jupiter), failures);

    const auto second = qizheng::huayao(
        qizheng::HuayaoInput{HeavenlyStem::Gui, Hai, Wu, Wei});
    if (!second) {
        std::fprintf(stderr, "second huayao: %s\n",
                     second.error().c_str());
        return 1;
    }
    const HuayaoResult& b = *second;
    check_mask("癸天禄", b.rows[0].stars, bit(ChartBody::LuoHou), failures);
    check_mask("癸天荫", b.rows[4].stars, bit(ChartBody::Venus), failures);
    check_mask("癸文星", b.tables[0].stars, bit(ChartBody::Moon), failures);
    check_mask("癸爵星", b.tables[10].stars, bit(ChartBody::Mars), failures);
    check_mask("癸值难", b.tables[16].stars, bit(ChartBody::Mars), failures);
    check_mask("癸地纬", b.tables[17].stars, bit(ChartBody::Saturn), failures);
    check_mask("癸职元", b.tables[18].stars, bit(ChartBody::Mars), failures);
    check_mask("癸人元", b.tables[23].stars, bit(ChartBody::Saturn), failures);
    check_mask("癸科甲", b.rules[0].stars, bit(ChartBody::Saturn), failures);
    check_mask("癸寿元", b.rules[1].stars, bit(ChartBody::Mercury), failures);
    check_mask("癸禄元", b.rules[2].stars, bit(ChartBody::Saturn), failures);
    check_mask("癸马元", b.rules[3].stars, bit(ChartBody::Mercury), failures);

    const qizheng::HuayaoInput bad_pillar{
        HeavenlyStem::Jia, Chou, Zi, Zi};
    if (qizheng::huayao(bad_pillar)) {
        std::puts("invalid year pillar should error");
        ++failures;
    }
    if (qizheng::huayao(qizheng::HuayaoInput{
            static_cast<HeavenlyStem>(99), Zi, Zi, Zi}) ||
        qizheng::huayao(qizheng::HuayaoInput{
            HeavenlyStem::Jia, static_cast<EarthlyBranch>(99), Zi, Zi}) ||
        qizheng::huayao(qizheng::HuayaoInput{
            HeavenlyStem::Jia, Zi, static_cast<EarthlyBranch>(99), Zi}) ||
        qizheng::huayao(qizheng::HuayaoInput{
            HeavenlyStem::Jia, Zi, Zi, static_cast<EarthlyBranch>(99)})) {
        std::puts("invalid huayao enum should error");
        ++failures;
    }

    qizheng::ChartBodySet empty;
    if (!empty.empty() || empty.contains(ChartBody::Sun) ||
        empty.mask() != 0) {
        std::puts("empty ChartBodySet mismatch");
        ++failures;
    }

    if (failures != 0) {
        std::fprintf(stderr, "%d huayao test(s) failed\n", failures);
        return 1;
    }
    std::puts("huayao tests passed");
    return 0;
}
