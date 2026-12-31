#include <array>
#include <cmath>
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
using qizheng::EarthlyBranch::Shen;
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

bool same_huayao(const HuayaoResult& left, const HuayaoResult& right) {
    for (std::size_t index = 0; index < qizheng::kHuayaoRowCount; ++index) {
        if (left.rows[index].name != right.rows[index].name ||
            left.rows[index].inauspicious != right.rows[index].inauspicious ||
            !(left.rows[index].stars == right.rows[index].stars)) {
            return false;
        }
    }
    for (std::size_t index = 0; index < qizheng::kHuayaoTableCount; ++index) {
        if (left.tables[index].name != right.tables[index].name ||
            !(left.tables[index].stars == right.tables[index].stars)) {
            return false;
        }
    }
    for (std::size_t index = 0; index < qizheng::kHuayaoRuleCount; ++index) {
        if (left.rules[index].name != right.rules[index].name ||
            !(left.rules[index].stars == right.rules[index].stars)) {
            return false;
        }
    }
    return true;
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

    // ADR-0559：四柱历法层 + 显式命宫支 → HuayaoInput / huayao_at 桥接。
    {
        // 1984-02-10 00:30（北京）为甲子年丙寅月，子时。
        const qizheng::CivilDateTime jiazi_civil{1984, 2, 10, 0, 30, 0.0};
        const auto via_shen = qizheng::huayao_at(jiazi_civil, Wei);
        const auto explicit_shen = qizheng::huayao(qizheng::HuayaoInput{
            HeavenlyStem::Jia, Zi, Yin, Wei});
        if (!via_shen || !explicit_shen ||
            !same_huayao(*via_shen, *explicit_shen)) {
            std::puts("huayao_at mismatch with explicit HuayaoInput");
            ++failures;
        }

        const auto pillars = qizheng::four_pillars(jiazi_civil);
        if (!pillars) {
            std::puts("huayao bridge four_pillars failed");
            ++failures;
        } else {
            const auto in = qizheng::huayao_input(*pillars, Wu);
            if (!in || in->year_stem != HeavenlyStem::Jia ||
                in->year_branch != Zi || in->month_branch != Yin ||
                in->life_branch != Wu) {
                std::puts("huayao_input did not preserve life_branch");
                ++failures;
            }
        }

        // 甲年独立锚点：天禄火星、禄神木·孛双星。
        const auto jiazi_yin = qizheng::huayao_at(jiazi_civil, Yin);
        if (!jiazi_yin) {
            std::puts("huayao_at jiazi failed");
            ++failures;
        } else {
            check_mask("bridge 天禄", jiazi_yin->rows[0].stars,
                       bit(ChartBody::Mars), failures);
            check_mask("bridge 禄神", jiazi_yin->tables[6].stars,
                       static_cast<std::uint16_t>(bit(ChartBody::Jupiter) |
                                                  bit(ChartBody::YueBei)),
                       failures);
        }

        // 命宫支独立于节气月支：地纬（tables[17]）与科甲（rules[0]）随命宫支变化。
        const auto yin_life = qizheng::huayao_at(jiazi_civil, Yin);
        const auto shen_life = qizheng::huayao_at(jiazi_civil, Shen);
        if (!yin_life || !shen_life ||
            yin_life->tables[17].stars == shen_life->tables[17].stars ||
            yin_life->rules[0].stars == shen_life->rules[0].stars ||
            yin_life->rows[0].stars != shen_life->rows[0].stars) {
            std::puts("huayao_at life_branch dependence mismatch");
            ++failures;
        }

        // 立春前（农历正月初二）仍用上一年的甲辰年柱、丑月支。
        const auto before_lichun = qizheng::huayao_at(
            qizheng::CivilDateTime{2025, 1, 30, 12, 0, 0.0}, Shen);
        const auto explicit_jiachen = qizheng::huayao(qizheng::HuayaoInput{
            HeavenlyStem::Jia, EarthlyBranch::Chen, Chou, Shen});
        if (!before_lichun || !explicit_jiachen ||
            !same_huayao(*before_lichun, *explicit_jiachen)) {
            std::puts("huayao_at lichun year boundary mismatch");
            ++failures;
        }

        // 晚子时 NextDay/SameDay 不影响化曜（仅用年柱、节气月支与命宫支）。
        const qizheng::CivilDateTime late_civil{2024, 2, 10, 23, 45, 0.0};
        const auto late_next = qizheng::huayao_at(
            late_civil, Shen,
            qizheng::FourPillarsOptions{
                .late_zi = qizheng::LateZiRule::NextDay});
        const auto late_same = qizheng::huayao_at(
            late_civil, Shen,
            qizheng::FourPillarsOptions{
                .late_zi = qizheng::LateZiRule::SameDay});
        if (!late_next || !late_same ||
            !same_huayao(*late_next, *late_same)) {
            std::puts("huayao_at late zi invariance failed");
            ++failures;
        }

        const qizheng::FourPillars bad_year{
            {HeavenlyStem::Jia, Chou},
            {HeavenlyStem::Bing, Yin},
            {HeavenlyStem::Jia, Zi},
            {HeavenlyStem::Jia, Zi}};
        if (qizheng::huayao_input(bad_year, Shen) ||
            qizheng::huayao_input(*pillars, static_cast<EarthlyBranch>(12))) {
            std::puts("huayao_input accepted invalid input");
            ++failures;
        }
        if (pillars) {
            qizheng::FourPillars bad_month = *pillars;
            bad_month.month.branch = static_cast<EarthlyBranch>(99);
            if (qizheng::huayao_input(bad_month, Shen)) {
                std::puts("huayao_input accepted invalid month branch");
                ++failures;
            }
        }
        const auto bad_life = qizheng::huayao_at(
            jiazi_civil, static_cast<EarthlyBranch>(99));
        if (bad_life ||
            bad_life.error().find("huayao") == std::string_view::npos) {
            std::puts("huayao_at accepted invalid life_branch");
            ++failures;
        }
        const qizheng::CivilDateTime bad_times[] = {
            {1, 6, 1, 12, 0, 0.0},
            {3001, 1, 1, 12, 0, 0.0},
            {2025, 2, 29, 12, 0, 0.0},
            {2025, 1, 1, 12, 60, 0.0},
            {2025, 1, 1, 12, 0, 60.0},
            {2025, 1, 1, 12, 0, std::nan("")},
        };
        for (const auto& bad_time : bad_times) {
            const auto res = qizheng::huayao_at(bad_time, Shen);
            if (res ||
                res.error().find("huayao") == std::string_view::npos) {
                std::puts("huayao_at accepted invalid civil time");
                ++failures;
            }
        }
    }

    if (failures != 0) {
        std::fprintf(stderr, "%d huayao test(s) failed\n", failures);
        return 1;
    }
    std::puts("huayao tests passed");
    return 0;
}
