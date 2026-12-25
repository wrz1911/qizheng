#include <array>
#include <cmath>
#include <cstdio>
#include <string>

#include "qizheng/life.hpp"

// GoodStar qizheng-data v1.0.0 (CC BY 4.0, https://goodstar.app) is the
// source for the printed Zheng-chart values and reference calculations below.

namespace {

constexpr double kDu = 360.0 / 365.2575;

struct PrintedLifePalaceCase {
    const char* label;
    qizheng::EarthlyBranch sun_palace;
    qizheng::EarthlyBranch hour_branch;
    qizheng::EarthlyBranch expected;
};

constexpr PrintedLifePalaceCase kLifePalaceCases[] = {
    {"chart 1", qizheng::EarthlyBranch::Xu, qizheng::EarthlyBranch::Xu,
     qizheng::EarthlyBranch::Mao},
    {"chart 2", qizheng::EarthlyBranch::Hai, qizheng::EarthlyBranch::Zi,
     qizheng::EarthlyBranch::Yin},
    {"chart 25", qizheng::EarthlyBranch::Shen, qizheng::EarthlyBranch::Zi,
     qizheng::EarthlyBranch::Hai},
    {"chart 30", qizheng::EarthlyBranch::Wei, qizheng::EarthlyBranch::Xu,
     qizheng::EarthlyBranch::Zi},
    {"chart 34", qizheng::EarthlyBranch::Chou, qizheng::EarthlyBranch::Hai,
     qizheng::EarthlyBranch::Si},
    {"chart 40", qizheng::EarthlyBranch::Chou, qizheng::EarthlyBranch::Xu,
     qizheng::EarthlyBranch::Wu},
};

struct PrintedLifeDegreeCase {
    const char* label;
    qizheng::Mansion sun_mansion;
    double printed_sun_degree;
    qizheng::EarthlyBranch sun_palace;
    qizheng::EarthlyBranch hour_branch;
    qizheng::Mansion expected_life_mansion;
    double expected_ruler_position_deg;
    double expected_degree_modern;
    double expected_degree_ancient;
    qizheng::EarthlyBranch expected_life_palace;
    double printed_life_degree;
};

constexpr PrintedLifeDegreeCase kLifeDegreeCases[] = {
    {"chart 1", qizheng::Mansion::Kui, 7.0, qizheng::EarthlyBranch::Xu,
     qizheng::EarthlyBranch::Xu, qizheng::Mansion::Di,
     27.909245337878076, 6.915845337878075, 7.016845495833336,
     qizheng::EarthlyBranch::Mao, 7.0},
    {"chart 2", qizheng::Mansion::Shi, 0.0, qizheng::EarthlyBranch::Hai,
     qizheng::EarthlyBranch::Zi, qizheng::Mansion::Wei1,
     55.6800030225252, 6.695403022525198, 6.79318380416666,
     qizheng::EarthlyBranch::Yin, 6.0},
    {"chart 34", qizheng::Mansion::Dou, 6.0, qizheng::EarthlyBranch::Chou,
     qizheng::EarthlyBranch::Hai, qizheng::Mansion::Zhang,
     324.46643929282766, 16.999239292827667, 17.247499016666673,
     qizheng::EarthlyBranch::Si, 16.0},
    {"chart 40", qizheng::Mansion::Dou, 6.0, qizheng::EarthlyBranch::Chou,
     qizheng::EarthlyBranch::Xu, qizheng::Mansion::Liu,
     294.46643929282766, 6.317139292827676, 6.40939584791668,
     qizheng::EarthlyBranch::Wu, 6.0},
};

struct LifePointCase {
    const char* label;
    double sun_longitude_deg;
    double jd;
    qizheng::EarthlyBranch hour_branch;
    qizheng::EarthlyBranch expected_palace;
    qizheng::Mansion expected_mansion;
    double expected_degree_modern;
    double expected_degree_ancient;
};

// GoodStar's inferred jdUt and its low-precision Sun longitude. The UT/TDB
// difference only affects the small precession term at these dates; tests
// pass the same numeric JD to match GoodStar's reference.
constexpr LifePointCase kLifePointCases[] = {
    {"chart 1", 10.537667891476303, 2214226.99819,
     qizheng::EarthlyBranch::Xu, qizheng::EarthlyBranch::Mao,
     qizheng::Mansion::Di, 5.980793433429291, 6.068137937529998},
    {"chart 2", 336.44159681510064, 2209079.18569,
     qizheng::EarthlyBranch::Zi, qizheng::EarthlyBranch::Yin,
     qizheng::Mansion::Wei1, 6.563711513420884, 6.6595690503148015},
    {"chart 25", 74.14981709225685, 2211736.18569,
     qizheng::EarthlyBranch::Zi, qizheng::EarthlyBranch::Hai,
     qizheng::Mansion::Shi, 3.7004128764974666, 3.754454322881315},
    {"chart 30", 100.4304842883721, 2212128.99819,
     qizheng::EarthlyBranch::Xu, qizheng::EarthlyBranch::Zi,
     qizheng::Mansion::Nv, 6.854890104390634, 6.955000061956839},
    {"chart 34", 277.7070978288539, 2213404.08153,
     qizheng::EarthlyBranch::Hai, qizheng::EarthlyBranch::Si,
     qizheng::Mansion::Yi, 0.001826628420360521,
     0.0018533048062495362},
    {"chart 40", 277.9315257592825, 2215960.99819,
     qizheng::EarthlyBranch::Xu, qizheng::EarthlyBranch::Wu,
     qizheng::Mansion::Liu, 6.448344141997609, 6.542516834571366},
};

constexpr std::array<double, qizheng::kEarthlyBranchCount>
    kPalaceStartLongitudes2025 = {
        312.7195577278882,  // 子
        284.46686476470467, // 丑
        256.57717050791314, // 寅
        226.9929237778665,  // 卯
        195.21156405219358, // 辰
        162.9831334244857,  // 巳
        132.72246526572104, // 午
        104.47637586303938, // 未
        76.58480895476231,  // 申
        46.992086012728294, // 酉
        15.216837044534657, // 戌
        342.99027906831236, // 亥
    };

struct PalaceOfSunCase {
    const char* label;
    double sun_longitude_deg;
    double jd;
    qizheng::EarthlyBranch expected;
};

constexpr PalaceOfSunCase kPalaceOfSunCases[] = {
    {"chart 1", 10.537667891476303, 2214226.99819,
     qizheng::EarthlyBranch::Xu},
    {"chart 2", 336.44159681510064, 2209079.18569,
     qizheng::EarthlyBranch::Hai},
    {"chart 25", 74.14981709225685, 2211736.18569,
     qizheng::EarthlyBranch::Shen},
    {"chart 30", 100.4304842883721, 2212128.99819,
     qizheng::EarthlyBranch::Wei},
    {"chart 34", 277.7070978288539, 2213404.08153,
     qizheng::EarthlyBranch::Chou},
    {"chart 40", 277.9315257592825, 2215960.99819,
     qizheng::EarthlyBranch::Chou},
};

struct HouseCase {
    qizheng::House house;
    const char* name;
    qizheng::EarthlyBranch branch;  // 命宫在寅时的宫支
};

// 《果老星宗》卷一《十二宫例》：命宫在寅，财帛在丑，兄弟在子，
// 田宅在亥，男女在戌，奴仆在酉，妻妾在申，疾厄在未，余同此。
constexpr HouseCase kHouseCases[] = {
    {qizheng::House::Life, "命宫", qizheng::EarthlyBranch::Yin},
    {qizheng::House::Wealth, "财帛", qizheng::EarthlyBranch::Chou},
    {qizheng::House::Siblings, "兄弟", qizheng::EarthlyBranch::Zi},
    {qizheng::House::Property, "田宅", qizheng::EarthlyBranch::Hai},
    {qizheng::House::Children, "男女", qizheng::EarthlyBranch::Xu},
    {qizheng::House::Servants, "奴仆", qizheng::EarthlyBranch::You},
    {qizheng::House::Spouse, "夫妻", qizheng::EarthlyBranch::Shen},
    {qizheng::House::Health, "疾厄", qizheng::EarthlyBranch::Wei},
    {qizheng::House::Travel, "迁移", qizheng::EarthlyBranch::Wu},
    {qizheng::House::Career, "官禄", qizheng::EarthlyBranch::Si},
    {qizheng::House::Fortune, "福德", qizheng::EarthlyBranch::Chen},
    {qizheng::House::Appearance, "相貌", qizheng::EarthlyBranch::Mao},
};

bool near(double actual, double expected, double tolerance) {
    return std::abs(actual - expected) <= tolerance;
}

}  // namespace

int main() {
    int failures = 0;

    // Twelve fundamental palace boundaries and the palace containing each.
    const auto starts =
        qizheng::palace_start_longitudes_deg(2461000.5);
    if (!starts) {
        std::fprintf(stderr, "palace starts: %s\n",
                     starts.error().c_str());
        ++failures;
    } else {
        for (std::size_t index = 0; index < kPalaceStartLongitudes2025.size();
             ++index) {
            if (!near((*starts)[index], kPalaceStartLongitudes2025[index],
                      1e-9)) {
                std::fprintf(stderr,
                             "palace start %zu: got %.12f, expected %.12f\n",
                             index, (*starts)[index],
                             kPalaceStartLongitudes2025[index]);
                ++failures;
            }
        }
        for (std::size_t index = 0; index < kPalaceStartLongitudes2025.size();
             ++index) {
            const auto branch = qizheng::palace_of_longitude(
                (*starts)[index], 2461000.5);
            if (!branch ||
                static_cast<std::size_t>(*branch) != index) {
                std::fprintf(stderr,
                             "palace boundary %zu did not round-trip\n",
                             index);
                ++failures;
            }
        }
    }

    for (const auto& item : kPalaceOfSunCases) {
        const auto branch =
            qizheng::palace_of_longitude(item.sun_longitude_deg, item.jd);
        if (!branch || *branch != item.expected) {
            std::fprintf(stderr, "%s Sun palace mismatch\n", item.label);
            ++failures;
        }
    }

    if (qizheng::branch_name(qizheng::EarthlyBranch::Zi) != "子" ||
        qizheng::branch_name(qizheng::EarthlyBranch::Xu) != "戌" ||
        !qizheng::branch_name(static_cast<qizheng::EarthlyBranch>(99)).empty()) {
        std::puts("branch names mismatch");
        ++failures;
    }
    {
        constexpr std::array<const char*, qizheng::kEarthlyBranchCount>
            kTrigrams = {"坎", "艮", "艮", "震", "巽", "巽",
                         "离", "坤", "坤", "兑", "乾", "乾"};
        bool trigrams_ok = true;
        for (std::size_t index = 0; index < kTrigrams.size(); ++index) {
            if (qizheng::branch_trigram(
                    static_cast<qizheng::EarthlyBranch>(index)) !=
                kTrigrams[index]) {
                trigrams_ok = false;
            }
        }
        if (!trigrams_ok ||
            !qizheng::branch_trigram(
                 static_cast<qizheng::EarthlyBranch>(99))
                 .empty()) {
            std::puts("branch trigrams mismatch");
            ++failures;
        }
    }

    for (const auto& item : kHouseCases) {
        if (qizheng::house_name(item.house) != item.name) {
            std::fprintf(stderr, "house name %s mismatch\n", item.name);
            ++failures;
        }
        const auto house =
            qizheng::house_of(item.branch, qizheng::EarthlyBranch::Yin);
        if (!house || *house != item.house) {
            std::fprintf(stderr, "house of Yin-palace branch %s mismatch\n",
                         item.name);
            ++failures;
        }
        const auto branch =
            qizheng::branch_of_house(item.house, qizheng::EarthlyBranch::Yin);
        if (!branch || *branch != item.branch) {
            std::fprintf(stderr, "branch of house %s mismatch\n", item.name);
            ++failures;
        }
    }

    for (std::size_t life_index = 0; life_index < qizheng::kEarthlyBranchCount;
         ++life_index) {
        const auto life_branch =
            static_cast<qizheng::EarthlyBranch>(life_index);
        for (std::size_t house_index = 0; house_index < qizheng::kHouseCount;
             ++house_index) {
            const auto house = static_cast<qizheng::House>(house_index);
            const auto branch =
                qizheng::branch_of_house(house, life_branch);
            if (!branch) {
                std::fprintf(stderr,
                             "life palace %zu / house %zu branch error\n",
                             life_index, house_index);
                ++failures;
                continue;
            }
            const auto back = qizheng::house_of(*branch, life_branch);
            if (!back || *back != house) {
                std::fprintf(stderr,
                             "life palace %zu / house %zu did not round-trip\n",
                             life_index, house_index);
                ++failures;
            }
        }
    }

    for (const auto& item : kLifePalaceCases) {
        const auto result =
            qizheng::life_palace(item.sun_palace, item.hour_branch);
        if (!result || *result != item.expected) {
            std::fprintf(stderr, "%s life palace mismatch\n", item.label);
            ++failures;
        }
    }

    for (const auto& item : kLifeDegreeCases) {
        const qizheng::MansionPosition sun_position{
            item.sun_mansion, (item.printed_sun_degree + 0.5) * kDu,
            item.printed_sun_degree + 0.5};
        const auto result = qizheng::life_degree(
            sun_position, item.sun_palace, item.hour_branch);
        if (!result) {
            std::fprintf(stderr, "%s life degree: %s\n", item.label,
                         result.error().c_str());
            ++failures;
            continue;
        }
        if (result->palace != item.expected_life_palace ||
            result->position.mansion != item.expected_life_mansion ||
            !near(result->ruler_position_deg,
                  item.expected_ruler_position_deg, 1e-9) ||
            !near(result->position.degree, item.expected_degree_modern,
                  1e-9) ||
            !near(result->position.ancient_degree,
                  item.expected_degree_ancient, 1e-9)) {
            std::fprintf(stderr, "%s life degree mismatch\n", item.label);
            ++failures;
        }
        // GoodStar's book-check convention uses the midpoint of a printed
        // whole degree and a one-degree tolerance.
        if (std::abs(result->position.ancient_degree -
                     (item.printed_life_degree + 0.5)) > 1.0) {
            std::fprintf(stderr,
                         "%s printed life degree is more than 1 du away\n",
                         item.label);
            ++failures;
        }
    }

    for (const auto& item : kLifePointCases) {
        const auto result = qizheng::life_point(
            item.sun_longitude_deg, item.jd, item.hour_branch);
        if (!result) {
            std::fprintf(stderr, "%s life point: %s\n", item.label,
                         result.error().c_str());
            ++failures;
            continue;
        }
        if (result->palace != item.expected_palace ||
            result->position.mansion != item.expected_mansion ||
            !near(result->position.degree, item.expected_degree_modern,
                  1e-6) ||
            !near(result->position.ancient_degree,
                  item.expected_degree_ancient, 1e-6)) {
            std::fprintf(stderr, "%s life point mismatch\n", item.label);
            ++failures;
        }
    }

    if (qizheng::palace_of_longitude(std::nan(""), 2451545.0) ||
        qizheng::palace_start_longitudes_deg(std::nan("")) ||
        qizheng::life_palace(static_cast<qizheng::EarthlyBranch>(99),
                             qizheng::EarthlyBranch::Zi) ||
        qizheng::life_degree(
            {qizheng::Mansion::Jiao, std::nan(""), 0.0},
            qizheng::EarthlyBranch::Zi, qizheng::EarthlyBranch::Zi) ||
        qizheng::life_point(std::nan(""), 2451545.0,
                            qizheng::EarthlyBranch::Zi) ||
        qizheng::life_point(0.0, 2451545.0,
                            static_cast<qizheng::EarthlyBranch>(99))) {
        std::puts("expected invalid life inputs to error");
        ++failures;
    }
    if (qizheng::palace_of_longitude(
            0.0, 2451545.0,
            {static_cast<qizheng::MansionScheme>(99)})) {
        std::puts("expected unsupported palace scheme to error");
        ++failures;
    }
    if (!qizheng::house_name(static_cast<qizheng::House>(99)).empty() ||
        qizheng::house_of(static_cast<qizheng::EarthlyBranch>(99),
                          qizheng::EarthlyBranch::Yin) ||
        qizheng::house_of(qizheng::EarthlyBranch::Zi,
                          static_cast<qizheng::EarthlyBranch>(99)) ||
        qizheng::branch_of_house(static_cast<qizheng::House>(99),
                                 qizheng::EarthlyBranch::Yin) ||
        qizheng::branch_of_house(qizheng::House::Life,
                                 static_cast<qizheng::EarthlyBranch>(99))) {
        std::puts("expected invalid house inputs to error");
        ++failures;
    }

    if (failures != 0) {
        std::fprintf(stderr, "%d life test(s) failed\n", failures);
        return 1;
    }
    std::puts("life tests passed");
    return 0;
}
