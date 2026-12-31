#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>
#include <string_view>

#include "qizheng/shensha.hpp"

namespace {

using qizheng::EarthlyBranch;
using qizheng::FourKillStage;
using qizheng::GuaqiInput;
using qizheng::HeavenlyStem;
using qizheng::LongLifeStage;
using qizheng::Mansion;
using qizheng::ShenshaIndex;
using qizheng::ShenshaResult;
using qizheng::ShenshaTableEntry;
using qizheng::ShenshaValue;
using qizheng::Trigram;

constexpr double kDu = 360.0 / 365.2575;

bool near(double actual, double expected, double tolerance = 1e-9) {
    return std::abs(actual - expected) <= tolerance;
}

const ShenshaTableEntry* find_table(const ShenshaResult& result,
                                    std::string_view id) {
    for (const auto& table : result.tables) {
        if (table.id == id) {
            return &table;
        }
    }
    return nullptr;
}

bool same_shensha(const ShenshaResult& left, const ShenshaResult& right) {
    if (left.long_life != right.long_life ||
        left.ge_jiao != right.ge_jiao ||
        left.kong_wang != right.kong_wang ||
        left.gu_xu != right.gu_xu) {
        return false;
    }
    for (std::size_t index = 0; index < qizheng::kFourKillCount; ++index) {
        if (left.four_kill[index].stage != right.four_kill[index].stage ||
            left.four_kill[index].position.mansion !=
                right.four_kill[index].position.mansion ||
            left.four_kill[index].position.ancient_degree !=
                right.four_kill[index].position.ancient_degree ||
            left.four_kill[index].position.degree !=
                right.four_kill[index].position.degree) {
            return false;
        }
    }
    for (std::size_t index = 0; index < qizheng::kShenshaTableCount; ++index) {
        const auto& l = left.tables[index];
        const auto& r = right.tables[index];
        if (l.id != r.id || l.name != r.name || l.index != r.index ||
            !(l.value == r.value) || !(l.placement == r.placement)) {
            return false;
        }
    }
    return true;
}

void check_branch(const ShenshaResult& result, const char* label,
                  std::string_view id, EarthlyBranch expected,
                  int& failures) {
    const auto* table = find_table(result, id);
    const auto value = table ? table->value.branch() : std::nullopt;
    if (table == nullptr || !value || *value != expected) {
        std::fprintf(stderr, "%s: %s branch mismatch\n", label,
                     std::string(id).c_str());
        ++failures;
    }
}

void check_stem(const ShenshaResult& result, const char* label,
                std::string_view id, HeavenlyStem expected,
                int& failures) {
    const auto* table = find_table(result, id);
    const auto value = table ? table->value.stem() : std::nullopt;
    if (table == nullptr || !value || *value != expected) {
        std::fprintf(stderr, "%s: %s stem mismatch\n", label,
                     std::string(id).c_str());
        ++failures;
    }
}

void check_trigram(const ShenshaResult& result, const char* label,
                   std::string_view id, Trigram expected,
                   int& failures) {
    const auto* table = find_table(result, id);
    const auto value = table ? table->value.trigram() : std::nullopt;
    if (table == nullptr || !value || *value != expected) {
        std::fprintf(stderr, "%s: %s trigram mismatch\n", label,
                     std::string(id).c_str());
        ++failures;
    }
}

void check_index(const ShenshaResult& result, const char* label,
                 std::string_view id, ShenshaIndex expected,
                 int& failures) {
    const auto* table = find_table(result, id);
    if (table == nullptr || table->index != expected) {
        std::fprintf(stderr, "%s: %s index mismatch\n", label,
                     std::string(id).c_str());
        ++failures;
    }
}

void check_placement(ShenshaValue value, const char* label,
                     std::array<EarthlyBranch, 2> expected,
                     std::size_t expected_count, int& failures) {
    const auto placement = qizheng::shensha_palaces(value);
    if (placement.count != expected_count) {
        std::fprintf(stderr, "%s: count %zu (expected %zu)\n", label,
                     placement.count, expected_count);
        ++failures;
        return;
    }
    for (std::size_t index = 0; index < expected_count; ++index) {
        if (placement.branches[index] != expected[index]) {
            std::fprintf(stderr, "%s: branch %zu mismatch\n", label,
                         index);
            ++failures;
        }
    }
}

void check_table_placements(const ShenshaResult& result, const char* label,
                            int& failures) {
    for (const auto& table : result.tables) {
        const auto placement = qizheng::shensha_palaces(table.value);
        if (placement != table.placement) {
            std::fprintf(stderr, "%s: %s placement differs from value\n",
                         label, std::string(table.id).c_str());
            ++failures;
        }
        if (table.value.empty()) {
            if (table.placement.count != 0) {
                std::fprintf(stderr, "%s: %s empty placement should be zero\n",
                             label, std::string(table.id).c_str());
                ++failures;
            }
        } else if (const auto branch = table.value.branch()) {
            if (table.placement.count != 1 ||
                table.placement.branches[0] != *branch) {
                std::fprintf(stderr, "%s: %s branch placement mismatch\n",
                             label, std::string(table.id).c_str());
                ++failures;
            }
        } else if (table.placement.count != 2) {
            std::fprintf(stderr, "%s: %s stem/trigram should span two palaces\n",
                         label, std::string(table.id).c_str());
            ++failures;
        }
    }
}

}  // namespace

int main() {
    int failures = 0;

    const auto a = qizheng::shensha(
        qizheng::ShenshaInput{HeavenlyStem::Jia, EarthlyBranch::Zi,
                              EarthlyBranch::Yin, EarthlyBranch::Zi});
    if (!a) {
        std::fprintf(stderr, "shensha A: %s\n", a.error().c_str());
        return 1;
    }
    const auto& result = *a;
    if (result.tables.size() != qizheng::kShenshaTableCount ||
        result.tables.front().id != "wenchang" ||
        result.tables.front().name != "文昌" ||
        result.tables.back().id != "yuekongbymonth") {
        std::puts("shensha table order/count mismatch");
        ++failures;
    }

    check_branch(result, "A", "wenchang", EarthlyBranch::Si, failures);
    check_branch(result, "A", "suijia", EarthlyBranch::Zi, failures);
    check_branch(result, "A", "yinsha", EarthlyBranch::Chou, failures);
    check_branch(result, "A", "suidian", EarthlyBranch::Zi, failures);
    check_branch(result, "A", "doushao", EarthlyBranch::Chen, failures);
    check_branch(result, "A", "luxun", EarthlyBranch::Yin, failures);
    check_branch(result, "A", "yima", EarthlyBranch::Yin, failures);
    check_stem(result, "A", "tiandeguiren", HeavenlyStem::Ding, failures);
    check_stem(result, "A", "yuedeguiren", HeavenlyStem::Bing, failures);
    check_stem(result, "A", "yuehe", HeavenlyStem::Xin, failures);
    check_stem(result, "A", "yuekongbymonth", HeavenlyStem::Ren, failures);

    check_index(result, "A", "wenchang", ShenshaIndex::YearStem, failures);
    check_index(result, "A", "suijia", ShenshaIndex::YearBranch, failures);
    check_index(result, "A", "yinsha", ShenshaIndex::MonthBranch, failures);
    check_index(result, "A", "suidian", ShenshaIndex::SixtyCycle, failures);
    check_index(result, "A", "doushao",
                ShenshaIndex::MonthBranchHourBranch, failures);

    constexpr std::array<ShenshaValue, 12> kStemValues = {{
        {ShenshaValue::Kind::Stem, 8},     // 壬
        {ShenshaValue::Kind::Stem, 9},     // 癸
        {ShenshaValue::Kind::Trigram, 6},  // 艮
        {ShenshaValue::Kind::Stem, 0},     // 甲
        {ShenshaValue::Kind::Stem, 1},     // 乙
        {ShenshaValue::Kind::Trigram, 3},  // 巽
        {ShenshaValue::Kind::Stem, 2},     // 丙
        {ShenshaValue::Kind::Stem, 3},     // 丁
        {ShenshaValue::Kind::Trigram, 1},  // 坤
        {ShenshaValue::Kind::Stem, 6},     // 庚
        {ShenshaValue::Kind::Stem, 7},     // 辛
        {ShenshaValue::Kind::Trigram, 0},  // 乾
    }};
    constexpr std::array<std::array<EarthlyBranch, 2>, 12> kStemPalaces = {{
        {EarthlyBranch::Zi, EarthlyBranch::Hai},
        {EarthlyBranch::Chou, EarthlyBranch::Zi},
        {EarthlyBranch::Yin, EarthlyBranch::Chou},
        {EarthlyBranch::Mao, EarthlyBranch::Yin},
        {EarthlyBranch::Chen, EarthlyBranch::Mao},
        {EarthlyBranch::Si, EarthlyBranch::Chen},
        {EarthlyBranch::Wu, EarthlyBranch::Si},
        {EarthlyBranch::Wei, EarthlyBranch::Wu},
        {EarthlyBranch::Shen, EarthlyBranch::Wei},
        {EarthlyBranch::You, EarthlyBranch::Shen},
        {EarthlyBranch::Xu, EarthlyBranch::You},
        {EarthlyBranch::Hai, EarthlyBranch::Xu},
    }};
    for (std::size_t index = 0; index < kStemValues.size(); ++index) {
        check_placement(kStemValues[index], "stem range",
                        kStemPalaces[index], 2, failures);
    }
    check_placement(
        ShenshaValue{ShenshaValue::Kind::Branch,
                     static_cast<std::uint8_t>(EarthlyBranch::Si)},
        "branch value", {EarthlyBranch::Si, EarthlyBranch::Zi}, 1,
        failures);
    check_placement(ShenshaValue{}, "empty value",
                    {EarthlyBranch::Zi, EarthlyBranch::Zi}, 0, failures);
    check_placement(
        ShenshaValue{ShenshaValue::Kind::Stem, 99}, "invalid stem",
        {EarthlyBranch::Zi, EarthlyBranch::Zi}, 0, failures);
    check_placement(
        ShenshaValue{ShenshaValue::Kind::Trigram, 99}, "invalid trigram",
        {EarthlyBranch::Zi, EarthlyBranch::Zi}, 0, failures);
    check_placement(
        ShenshaValue{ShenshaValue::Kind::Branch, 99}, "invalid branch",
        {EarthlyBranch::Zi, EarthlyBranch::Zi}, 0, failures);

    check_table_placements(result, "A", failures);
    const auto* tiande_a = find_table(result, "tiandeguiren");
    if (tiande_a == nullptr ||
        !(tiande_a->placement ==
          qizheng::ShenshaPlacement{
              {EarthlyBranch::Wei, EarthlyBranch::Wu}, 2})) {
        std::puts("A tiandeguiren placement mismatch");
        ++failures;
    }
    const auto* yuede_a = find_table(result, "yuedeguiren");
    if (yuede_a == nullptr ||
        !(yuede_a->placement ==
          qizheng::ShenshaPlacement{
              {EarthlyBranch::Wu, EarthlyBranch::Si}, 2})) {
        std::puts("A yuedeguiren placement mismatch");
        ++failures;
    }
    const auto* wenchang_a = find_table(result, "wenchang");
    if (wenchang_a == nullptr ||
        !(wenchang_a->placement ==
          qizheng::ShenshaPlacement{
              {EarthlyBranch::Si, EarthlyBranch::Zi}, 1})) {
        std::puts("A wenchang placement mismatch");
        ++failures;
    }

    const auto mao_month = qizheng::shensha(
        qizheng::ShenshaInput{HeavenlyStem::Jia, EarthlyBranch::Zi,
                              EarthlyBranch::Mao, EarthlyBranch::Zi});
    if (!mao_month) {
        std::fprintf(stderr, "shensha Mao month: %s\n",
                     mao_month.error().c_str());
        return 1;
    }
    check_trigram(*mao_month, "Mao", "tiandeguiren", Trigram::Kun,
                  failures);
    const auto* yuehe = find_table(*mao_month, "yuehe");
    if (yuehe == nullptr || !yuehe->value.empty() ||
        !yuehe->value.name().empty() || yuehe->placement.count != 0) {
        std::puts("yuehe missing value should be empty");
        ++failures;
    }
    const auto* tiande_mao = find_table(*mao_month, "tiandeguiren");
    if (tiande_mao == nullptr ||
        !(tiande_mao->placement ==
          qizheng::ShenshaPlacement{
              {EarthlyBranch::Shen, EarthlyBranch::Wei}, 2})) {
        std::puts("Mao tiandeguiren placement mismatch");
        ++failures;
    }
    check_table_placements(*mao_month, "Mao", failures);

    const auto b = qizheng::shensha(
        qizheng::ShenshaInput{HeavenlyStem::Gui, EarthlyBranch::Hai,
                              EarthlyBranch::Wu, EarthlyBranch::Wei});
    if (!b) {
        std::fprintf(stderr, "shensha B: %s\n", b.error().c_str());
        return 1;
    }
    check_branch(*b, "B", "wenchang", EarthlyBranch::Mao, failures);
    check_branch(*b, "B", "suijia", EarthlyBranch::Hai, failures);
    check_branch(*b, "B", "yinsha", EarthlyBranch::Chou, failures);
    check_branch(*b, "B", "suidian", EarthlyBranch::Shen, failures);
    check_branch(*b, "B", "doushao", EarthlyBranch::Mao, failures);
    check_branch(*b, "B", "luxun", EarthlyBranch::Zi, failures);
    check_branch(*b, "B", "yima", EarthlyBranch::Si, failures);
    check_trigram(*b, "B", "tiandeguiren", Trigram::Qian, failures);
    check_stem(*b, "B", "yuedeguiren", HeavenlyStem::Bing, failures);
    check_stem(*b, "B", "yuehe", HeavenlyStem::Xin, failures);
    const auto* tiande_b = find_table(*b, "tiandeguiren");
    if (tiande_b == nullptr ||
        !(tiande_b->placement ==
          qizheng::ShenshaPlacement{
              {EarthlyBranch::Hai, EarthlyBranch::Xu}, 2})) {
        std::puts("B tiandeguiren placement mismatch");
        ++failures;
    }
    check_table_placements(*b, "B", failures);

    // 甲子年纳音金，长生在巳。
    constexpr std::array<LongLifeStage, 12> kLongLifeJiaZi = {
        LongLifeStage::Si,       LongLifeStage::Mu,
        LongLifeStage::Jue,      LongLifeStage::Tai,
        LongLifeStage::Yang,     LongLifeStage::ChangSheng,
        LongLifeStage::MuYu,     LongLifeStage::GuanDai,
        LongLifeStage::LinGuan,  LongLifeStage::DiWang,
        LongLifeStage::Shuai,    LongLifeStage::Bing,
    };
    for (std::size_t index = 0; index < 12; ++index) {
        if (result.long_life[index] != kLongLifeJiaZi[index]) {
            std::fprintf(stderr, "long life A branch %zu mismatch\n",
                         index);
            ++failures;
        }
    }
    // 癸亥年纳音水，长生在申。
    if (b->long_life[static_cast<std::size_t>(EarthlyBranch::Shen)] !=
            LongLifeStage::ChangSheng ||
        b->long_life[static_cast<std::size_t>(EarthlyBranch::You)] !=
            LongLifeStage::MuYu ||
        b->long_life[static_cast<std::size_t>(EarthlyBranch::Wei)] !=
            LongLifeStage::Yang) {
        std::puts("long life B mismatch");
        ++failures;
    }

    constexpr std::array<EarthlyBranch, 8> kGeJiao = {
        EarthlyBranch::Wei,  EarthlyBranch::Shen,
        EarthlyBranch::Xu,   EarthlyBranch::Hai,
        EarthlyBranch::Chou, EarthlyBranch::Yin,
        EarthlyBranch::Chen, EarthlyBranch::Si,
    };
    for (std::size_t index = 0; index < 8; ++index) {
        if (result.ge_jiao[index] != kGeJiao[index]) {
            std::fprintf(stderr, "gejiao %zu mismatch\n", index);
            ++failures;
        }
    }

    {
        constexpr std::array<std::string_view, 12> kRangeNames = {
            "壬", "癸", "艮", "甲", "乙", "巽",
            "丙", "丁", "坤", "庚", "辛", "乾",
        };
        constexpr std::array<std::array<EarthlyBranch, 2>, 12>
            kRangeBranches = {{
                {EarthlyBranch::Zi, EarthlyBranch::Hai},
                {EarthlyBranch::Chou, EarthlyBranch::Zi},
                {EarthlyBranch::Yin, EarthlyBranch::Chou},
                {EarthlyBranch::Mao, EarthlyBranch::Yin},
                {EarthlyBranch::Chen, EarthlyBranch::Mao},
                {EarthlyBranch::Si, EarthlyBranch::Chen},
                {EarthlyBranch::Wu, EarthlyBranch::Si},
                {EarthlyBranch::Wei, EarthlyBranch::Wu},
                {EarthlyBranch::Shen, EarthlyBranch::Wei},
                {EarthlyBranch::You, EarthlyBranch::Shen},
                {EarthlyBranch::Xu, EarthlyBranch::You},
                {EarthlyBranch::Hai, EarthlyBranch::Xu},
            }};
        constexpr std::array<Mansion, 12> kFromMansions = {
            Mansion::Wei2, Mansion::Niu, Mansion::Ji, Mansion::Xin,
            Mansion::Kang, Mansion::Zhen, Mansion::Zhang, Mansion::Gui,
            Mansion::Jing, Mansion::Bi3, Mansion::Lou, Mansion::Bi,
        };
        constexpr std::array<double, 12> kFromDegrees = {
            6.0, 2.0, 6.0, 0.0, 3.0, 1.0,
            1.0, 1.0, 2.0, 0.0, 7.0, 2.0,
        };
        constexpr std::array<Mansion, 12> kToMansions = {
            Mansion::Shi, Mansion::Nv, Mansion::Dou, Mansion::Wei1,
            Mansion::Di, Mansion::Zhen, Mansion::Yi, Mansion::Liu,
            Mansion::Jing, Mansion::Bi3, Mansion::Wei3, Mansion::Kui,
        };
        constexpr std::array<double, 12> kToDegrees = {
            4.0, 8.0, 10.0, 9.0, 7.0, 16.0,
            4.0, 11.0, 15.0, 13.0, 11.0, 9.0,
        };
        const auto ranges = qizheng::shensha_stem_ranges();
        for (std::size_t index = 0; index < ranges.size(); ++index) {
            const auto& range = ranges[index];
            if (range.value.name() != kRangeNames[index] ||
                range.from.mansion != kFromMansions[index] ||
                !near(range.from.ancient_degree, kFromDegrees[index]) ||
                !near(range.from.degree, kFromDegrees[index] * kDu) ||
                range.to.mansion != kToMansions[index] ||
                !near(range.to.ancient_degree, kToDegrees[index]) ||
                !near(range.to.degree, kToDegrees[index] * kDu) ||
                range.placement.count != 2 ||
                range.placement.branches[0] !=
                    kRangeBranches[index][0] ||
                range.placement.branches[1] !=
                    kRangeBranches[index][1]) {
                std::fprintf(stderr, "stem range %zu mismatch\n", index);
                ++failures;
            }
        }
    }

    // 甲子年纳音金：绝尾17、墓牛3、死危1、沐浴星4。
    constexpr std::array<Mansion, 4> kGoldMansions = {
        Mansion::Wei1, Mansion::Niu, Mansion::Wei2, Mansion::Xing,
    };
    constexpr std::array<double, 4> kGoldDegrees = {17.0, 3.0, 1.0, 4.0};
    for (std::size_t index = 0; index < 4; ++index) {
        const auto& item = result.four_kill[index];
        if (item.stage != static_cast<FourKillStage>(index) ||
            item.position.mansion != kGoldMansions[index] ||
            !near(item.position.ancient_degree, kGoldDegrees[index]) ||
            !near(item.position.degree, kGoldDegrees[index] * kDu)) {
            std::fprintf(stderr, "four kill gold %zu mismatch\n", index);
            ++failures;
        }
    }
    // 癸亥年纳音水：绝翼19、墓氐1、死氐16、沐浴胃14。
    constexpr std::array<Mansion, 4> kWaterMansions = {
        Mansion::Yi, Mansion::Di, Mansion::Di, Mansion::Wei3,
    };
    constexpr std::array<double, 4> kWaterDegrees = {19.0, 1.0, 16.0,
                                                     14.0};
    for (std::size_t index = 0; index < 4; ++index) {
        const auto& item = b->four_kill[index];
        if (item.position.mansion != kWaterMansions[index] ||
            !near(item.position.ancient_degree, kWaterDegrees[index])) {
            std::fprintf(stderr, "four kill water %zu mismatch\n",
                         index);
            ++failures;
        }
    }

    if (result.kong_wang[0] != EarthlyBranch::Xu ||
        result.kong_wang[1] != EarthlyBranch::Hai ||
        result.gu_xu[0] != EarthlyBranch::Chen ||
        result.gu_xu[1] != EarthlyBranch::Si ||
        b->kong_wang[0] != EarthlyBranch::Zi ||
        b->kong_wang[1] != EarthlyBranch::Chou ||
        b->gu_xu[0] != EarthlyBranch::Wu ||
        b->gu_xu[1] != EarthlyBranch::Wei) {
        std::puts("kongwang/guxu mismatch");
        ++failures;
    }

    if (qizheng::trigram_name(Trigram::Qian) != "乾" ||
        qizheng::trigram_name(Trigram::Dui) != "兑" ||
        !qizheng::trigram_name(static_cast<Trigram>(99)).empty() ||
        qizheng::long_life_stage_name(LongLifeStage::ChangSheng) != "长生" ||
        qizheng::long_life_stage_name(LongLifeStage::Yang) != "养" ||
        qizheng::four_kill_stage_name(FourKillStage::Jue) != "绝" ||
        qizheng::four_kill_stage_name(FourKillStage::MuYu) != "沐浴") {
        std::puts("shensha name helpers mismatch");
        ++failures;
    }

    if (qizheng::shensha(qizheng::ShenshaInput{
            HeavenlyStem::Jia, EarthlyBranch::Chou, EarthlyBranch::Zi,
            EarthlyBranch::Zi}) ||
        qizheng::shensha(qizheng::ShenshaInput{
            static_cast<HeavenlyStem>(99), EarthlyBranch::Zi,
            EarthlyBranch::Zi, EarthlyBranch::Zi}) ||
        qizheng::shensha(qizheng::ShenshaInput{
            HeavenlyStem::Jia, static_cast<EarthlyBranch>(99),
            EarthlyBranch::Zi, EarthlyBranch::Zi}) ||
        qizheng::shensha(qizheng::ShenshaInput{
            HeavenlyStem::Jia, EarthlyBranch::Zi,
            static_cast<EarthlyBranch>(99), EarthlyBranch::Zi}) ||
        qizheng::shensha(qizheng::ShenshaInput{
            HeavenlyStem::Jia, EarthlyBranch::Zi, EarthlyBranch::Zi,
            static_cast<EarthlyBranch>(99)})) {
        std::puts("invalid shensha input should error");
        ++failures;
    }

    const auto guaqi_jia =
        qizheng::guaqi(GuaqiInput{HeavenlyStem::Jia, true,
                                  EarthlyBranch::You,
                                  EarthlyBranch::Mao});
    if (!guaqi_jia ||
        guaqi_jia->trigram != Trigram::Qian ||
        guaqi_jia->trigram_palace != EarthlyBranch::Hai ||
        guaqi_jia->light_palace != EarthlyBranch::You ||
        guaqi_jia->steps != 2 ||
        guaqi_jia->result_stem != HeavenlyStem::Bing ||
        guaqi_jia->lu_palace != EarthlyBranch::Si) {
        std::puts("guaqi Jia day example mismatch");
        ++failures;
    }
    const auto guaqi_yi =
        qizheng::guaqi(GuaqiInput{HeavenlyStem::Yi, false,
                                  EarthlyBranch::Wu,
                                  EarthlyBranch::Mao});
    if (!guaqi_yi ||
        guaqi_yi->trigram != Trigram::Kun ||
        guaqi_yi->trigram_palace != EarthlyBranch::Shen ||
        guaqi_yi->light_palace != EarthlyBranch::Mao ||
        guaqi_yi->steps != 5 ||
        guaqi_yi->result_stem != HeavenlyStem::Geng ||
        guaqi_yi->lu_palace != EarthlyBranch::Shen) {
        std::puts("guaqi Yi night example mismatch");
        ++failures;
    }

    constexpr std::array<HeavenlyStem, qizheng::kHeavenlyStemCount>
        kGuaqiStems = {
            HeavenlyStem::Jia,  HeavenlyStem::Yi,
            HeavenlyStem::Bing, HeavenlyStem::Ding,
            HeavenlyStem::Wu,   HeavenlyStem::Ji,
            HeavenlyStem::Geng, HeavenlyStem::Xin,
            HeavenlyStem::Ren,  HeavenlyStem::Gui,
        };
    constexpr std::array<Trigram, qizheng::kHeavenlyStemCount>
        kGuaqiTrigrams = {
            Trigram::Qian, Trigram::Kun,  Trigram::Gen,
            Trigram::Dui,  Trigram::Kan,  Trigram::Li,
            Trigram::Zhen, Trigram::Xun,  Trigram::Qian,
            Trigram::Kun,
        };
    constexpr std::array<EarthlyBranch, qizheng::kHeavenlyStemCount>
        kGuaqiPalaces = {
            EarthlyBranch::Hai,  EarthlyBranch::Shen,
            EarthlyBranch::Yin,  EarthlyBranch::You,
            EarthlyBranch::Zi,   EarthlyBranch::Wu,
            EarthlyBranch::Mao,  EarthlyBranch::Si,
            EarthlyBranch::Hai,  EarthlyBranch::Shen,
        };
    constexpr std::array<EarthlyBranch, qizheng::kHeavenlyStemCount>
        kLuxunPalaces = {
            EarthlyBranch::Yin,  EarthlyBranch::Mao,
            EarthlyBranch::Si,   EarthlyBranch::Wu,
            EarthlyBranch::Si,   EarthlyBranch::Wu,
            EarthlyBranch::Shen, EarthlyBranch::You,
            EarthlyBranch::Hai,  EarthlyBranch::Zi,
        };
    for (std::size_t index = 0; index < kGuaqiStems.size(); ++index) {
        const auto result = qizheng::guaqi(GuaqiInput{
            kGuaqiStems[index], true, kGuaqiPalaces[index],
            EarthlyBranch::Zi});
        if (!result || result->trigram != kGuaqiTrigrams[index] ||
            result->trigram_palace != kGuaqiPalaces[index] ||
            result->steps != 0 ||
            result->result_stem != kGuaqiStems[index] ||
            result->lu_palace != kLuxunPalaces[index]) {
            std::fprintf(stderr, "guaqi mapping %zu mismatch\n", index);
            ++failures;
        }
    }
    if (qizheng::guaqi(GuaqiInput{
            static_cast<HeavenlyStem>(99), true, EarthlyBranch::Zi,
            EarthlyBranch::Zi}) ||
        qizheng::guaqi(GuaqiInput{
            HeavenlyStem::Jia, true,
            static_cast<EarthlyBranch>(99), EarthlyBranch::Zi}) ||
        qizheng::guaqi(GuaqiInput{
            HeavenlyStem::Jia, true, EarthlyBranch::Zi,
            static_cast<EarthlyBranch>(99)})) {
        std::puts("invalid guaqi input should error");
        ++failures;
    }

    // ADR-0559：四柱历法层 → ShenshaInput / shensha_at 桥接。
    {
        const qizheng::CivilDateTime mao_example{1893, 12, 26, 8, 30, 0.0};
        const auto pillars = qizheng::four_pillars(mao_example);
        if (!pillars) {
            std::puts("shensha bridge: four_pillars failed for 1893 example");
            ++failures;
        } else {
            const auto in = qizheng::shensha_input(*pillars);
            if (!in || in->year_stem != HeavenlyStem::Gui ||
                in->year_branch != EarthlyBranch::Si ||
                in->month_branch != EarthlyBranch::Zi ||
                in->hour_branch != EarthlyBranch::Chen) {
                std::puts("shensha bridge input 1893 mismatch");
                ++failures;
            }
            const auto direct = qizheng::shensha(qizheng::ShenshaInput{
                HeavenlyStem::Gui, EarthlyBranch::Si, EarthlyBranch::Zi,
                EarthlyBranch::Chen});
            const auto via_at = qizheng::shensha_at(mao_example);
            if (!direct || !via_at ||
                !same_shensha(*direct, *via_at)) {
                std::puts("shensha_at 1893 mismatch with explicit input");
                ++failures;
            }
        }

        // 公开锚点：甲子年寅月子时（1984 立春后，00:30 子时）。
        const qizheng::CivilDateTime jiazi_civil{1984, 2, 10, 0, 30, 0.0};
        const auto jiazi = qizheng::shensha_at(jiazi_civil);
        if (!jiazi) {
            std::puts("shensha_at jiazi failed");
            ++failures;
        } else {
            check_branch(*jiazi, "bridge", "wenchang", EarthlyBranch::Si,
                         failures);
            check_branch(*jiazi, "bridge", "suijia", EarthlyBranch::Zi,
                         failures);
            check_branch(*jiazi, "bridge", "doushao", EarthlyBranch::Chen,
                         failures);
            if (jiazi->kong_wang[0] != EarthlyBranch::Xu ||
                jiazi->kong_wang[1] != EarthlyBranch::Hai ||
                jiazi->gu_xu[0] != EarthlyBranch::Chen ||
                jiazi->gu_xu[1] != EarthlyBranch::Si) {
                std::puts("shensha_at jiazi kongwang/guxu mismatch");
                ++failures;
            }
        }
        const auto jiazi_chou = qizheng::shensha_at(
            qizheng::CivilDateTime{1984, 2, 10, 2, 30, 0.0});
        if (!jiazi_chou || !jiazi ||
            same_shensha(*jiazi, *jiazi_chou)) {
            std::puts("shensha_at hour branch change not reflected");
            ++failures;
        }

        // 立春换年而非正月初一：2025 春节 1-29 之后、立春 2-3 22:10 之前。
        const auto before_lichun = qizheng::shensha_at(
            qizheng::CivilDateTime{2025, 1, 30, 12, 0, 0.0});
        const auto pre_lichun_in =
            qizheng::four_pillars(qizheng::CivilDateTime{2025, 1, 30, 12, 0, 0.0});
        if (!before_lichun || !pre_lichun_in ||
            pre_lichun_in->year.stem != HeavenlyStem::Jia ||
            pre_lichun_in->year.branch != EarthlyBranch::Chen) {
            std::puts("shensha_at lunar new year wrongly changed year pillar");
            ++failures;
        }
        const auto lichun_early = qizheng::four_pillars(
            qizheng::CivilDateTime{2025, 2, 3, 22, 5, 0.0});
        const auto lichun_late = qizheng::four_pillars(
            qizheng::CivilDateTime{2025, 2, 3, 22, 15, 0.0});
        if (!lichun_early || !lichun_late) {
            std::puts("lichun four_pillars failed");
            ++failures;
        } else {
            const auto in_early = qizheng::shensha_input(*lichun_early);
            const auto in_late = qizheng::shensha_input(*lichun_late);
            if (!in_early || !in_late ||
                in_early->year_branch != EarthlyBranch::Chen ||
                in_early->month_branch != EarthlyBranch::Chou ||
                in_late->year_branch != EarthlyBranch::Si ||
                in_late->month_branch != EarthlyBranch::Yin) {
                std::puts("shensha_input lichun boundary mismatch");
                ++failures;
            }
        }
        // 中气（雨水）不换月：2025-02-20 仍为寅月。
        const auto yushui = qizheng::four_pillars(
            qizheng::CivilDateTime{2025, 2, 20, 12, 0, 0.0});
        bool yushui_ok = false;
        if (yushui) {
            if (const auto in = qizheng::shensha_input(*yushui)) {
                yushui_ok = in->month_branch == EarthlyBranch::Yin;
            }
        }
        if (!yushui_ok) {
            std::puts("shensha_input zhongqi changed month branch");
            ++failures;
        }

        // 晚子时规则只改日柱/时干，不改年柱、节气月支与时支。
        const qizheng::CivilDateTime late_zi_civil{2024, 2, 10, 23, 30, 0.0};
        const auto late_next = qizheng::shensha_at(
            late_zi_civil,
            qizheng::FourPillarsOptions{
                .late_zi = qizheng::LateZiRule::NextDay});
        const auto late_same = qizheng::shensha_at(
            late_zi_civil,
            qizheng::FourPillarsOptions{
                .late_zi = qizheng::LateZiRule::SameDay});
        const auto p_next = qizheng::four_pillars(
            late_zi_civil,
            qizheng::FourPillarsOptions{
                .late_zi = qizheng::LateZiRule::NextDay});
        const auto p_same = qizheng::four_pillars(
            late_zi_civil,
            qizheng::FourPillarsOptions{
                .late_zi = qizheng::LateZiRule::SameDay});
        if (!late_next || !late_same || !p_next || !p_same ||
            p_next->day.stem == p_same->day.stem ||
            !same_shensha(*late_next, *late_same)) {
            std::puts("shensha_at late zi invariance failed");
            ++failures;
        }

        // 手工构造的非法 FourPillars 与非法历法时间。
        const qizheng::FourPillars bad_pillars[] = {
            {{HeavenlyStem::Jia, EarthlyBranch::Chou},
             {HeavenlyStem::Bing, EarthlyBranch::Yin},
             {HeavenlyStem::Jia, EarthlyBranch::Zi},
             {HeavenlyStem::Jia, EarthlyBranch::Zi}},
            {{static_cast<HeavenlyStem>(99), EarthlyBranch::Zi},
             {HeavenlyStem::Bing, EarthlyBranch::Yin},
             {HeavenlyStem::Jia, EarthlyBranch::Zi},
             {HeavenlyStem::Jia, EarthlyBranch::Zi}},
            {{HeavenlyStem::Jia, EarthlyBranch::Zi},
             {HeavenlyStem::Bing, static_cast<EarthlyBranch>(12)},
             {HeavenlyStem::Jia, EarthlyBranch::Zi},
             {HeavenlyStem::Jia, EarthlyBranch::Zi}},
            {{HeavenlyStem::Jia, EarthlyBranch::Zi},
             {HeavenlyStem::Bing, EarthlyBranch::Yin},
             {HeavenlyStem::Jia, EarthlyBranch::Zi},
             {HeavenlyStem::Jia, static_cast<EarthlyBranch>(99)}},
        };
        for (const auto& bad : bad_pillars) {
            if (qizheng::shensha_input(bad)) {
                std::puts("shensha_input accepted invalid FourPillars");
                ++failures;
            }
        }
        const qizheng::CivilDateTime bad_times[] = {
            {1, 6, 1, 12, 0, 0.0},
            {3001, 1, 1, 12, 0, 0.0},
            {2025, 2, 30, 12, 0, 0.0},
            {2025, 1, 1, 24, 0, 0.0},
            {2025, 1, 1, 12, 0, 60.0},
            {2025, 1, 1, 12, 0, -0.5},
            {2025, 1, 1, 12, 0, std::nan("")},
        };
        for (const auto& bad_time : bad_times) {
            const auto res = qizheng::shensha_at(bad_time);
            if (res || res.error().find("shensha") == std::string::npos) {
                std::puts("shensha_at accepted invalid civil time");
                ++failures;
            }
        }
    }

    if (failures != 0) {
        std::fprintf(stderr, "%d shensha test(s) failed\n", failures);
        return 1;
    }
    std::puts("shensha tests passed");
    return 0;
}
