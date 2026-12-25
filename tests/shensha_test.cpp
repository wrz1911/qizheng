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
using qizheng::HeavenlyStem;
using qizheng::LongLifeStage;
using qizheng::Mansion;
using qizheng::ShenshaIndex;
using qizheng::ShenshaResult;
using qizheng::ShenshaTableEntry;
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
        !yuehe->value.name().empty()) {
        std::puts("yuehe missing value should be empty");
        ++failures;
    }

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

    if (failures != 0) {
        std::fprintf(stderr, "%d shensha test(s) failed\n", failures);
        return 1;
    }
    std::puts("shensha tests passed");
    return 0;
}
