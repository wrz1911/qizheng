#include "view_model.hpp"
#include "qizheng/mansion.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstddef>
#include <iomanip>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>

#include "qizheng/mansion_star.hpp"
#include "qizheng/shensha.hpp"
#include "qizheng/star_pattern.hpp"
#include "qizheng/time.hpp"
#include "qizheng/four_pillars.hpp"
#include "qizheng/lunar.hpp"
#include "qizheng/wuxing.hpp"
#include "qizheng/dignity.hpp"
#include "time_input.hpp"

namespace qizheng::app {
namespace {

// 流年十二神煞：取 GoodStar 年支神煞中的十二项，顺序按传统驾前神煞；
// 第十位取“天德”（部分流派作“福德”）。每项在十二宫支上恰好落一宫。
inline constexpr std::array<std::string_view, 12>
    kFlowYearShenshaIds = {
        "taisui", "taiyang", "sangmen", "taiyin",
        "guanfu",  "sifu",    "suipo",   "longde",
        "baihu",   "tiande",  "diaoke",  "bingfu"};

// 《星学大成》卷三“总论驾后神煞歌”所列七项；均使用 GoodStar 年支表。
inline constexpr std::array<std::string_view, 7>
    kFlowAfterShenshaIds = {
        "hongluan", "tianxi", "xueren", "chenfu",
        "jieshen", "tianku", "pitou"};

// 补足 GoodStar 年支表 36 个落宫等价类中现有 19 个标签未覆盖的 19 类；
// 每类取一个代表，避免新增标签与现有标签同宫重复。当前驾前十二与驾后
// 七共覆盖 17 类（血刃、浮沉、解神同类），故本轮取 19 个代表。
inline constexpr std::array<std::string_view, 19>
    kFlowExtraShenshaIds = {
        "dijie",   "xianchi", "desha",   "guchen", "guaxiu",
        "dasha",   "sanxing", "huangfan", "baowei", "yima",
        "liuhai",  "huagai",  "jiesha",  "zaisha", "tiansha",
        "disha",   "wangshen", "jiangxing", "banan"};

// Java now 名单中的非年支条目；GoodStar 中「羊刃」对应 Java「阳刃」，
// 「天乙」对应 Java「天贵」，本应用沿用 GoodStar 表名。
inline constexpr std::array<std::string_view, 6>
    kFlowAuxShenshaIds = {
        "tianchu", "luxun", "yangren", "youyi", "qingtian", "tianyi"};

[[nodiscard]] std::string fixed(double value, int precision) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(precision) << value;
    return out.str();
}

[[nodiscard]] std::size_t display_units(std::string_view text) noexcept {
    std::size_t units = 0;
    for (const unsigned char byte : text) {
        if (byte < 0x80) {
            ++units;
        } else if ((byte & 0xc0) != 0x80) {
            units += 2;
        }
    }
    return units;
}

[[nodiscard]] std::array<std::string, 8> star_pattern_text(
    const std::vector<std::string>& names,
    const std::vector<StarPatternNature>& natures) {
    constexpr std::size_t kLineCount = 8;
    // 留 2 个显示单位给截断时追加的“…”；省略号后总宽仍不超过 68。
    constexpr std::size_t kLineLimit = 66;
    constexpr std::array<std::string_view, 3> kPrefixes = {
        "吉格：", "忌格：", "未分："};
    constexpr std::string_view kContinuation = "　　　";
    std::array<std::string, kLineCount> lines{};
    if (names.empty()) {
        lines[0] = "星格：无命中（144 条命名规则与参数化展开）";
        return lines;
    }
    std::array<std::vector<std::string_view>, 3> groups;
    for (std::size_t index = 0; index < names.size(); ++index) {
        std::size_t group = 2;
        if (index < natures.size()) {
            switch (natures[index]) {
                case StarPatternNature::Auspicious: group = 0; break;
                case StarPatternNature::Inauspicious: group = 1; break;
                case StarPatternNature::Unclassified: group = 2; break;
            }
        }
        groups[group].push_back(names[index]);
    }
    std::size_t line = 0;
    bool truncated = false;
    for (std::size_t group = 0; group < groups.size(); ++group) {
        if (groups[group].empty()) {
            continue;
        }
        std::vector<std::string> group_lines;
        std::string current{kPrefixes[group]};
        bool has_item = false;
        for (const std::string_view name : groups[group]) {
            if (has_item &&
                display_units(current) + 2 + display_units(name) >
                    kLineLimit) {
                group_lines.push_back(current);
                current = kContinuation;
                has_item = false;
            }
            if (has_item) {
                current += "、";
            }
            current += name;
            has_item = true;
        }
        if (has_item || !group_lines.empty()) {
            group_lines.push_back(current);
        }
        for (const std::string& item : group_lines) {
            if (line == lines.size()) {
                truncated = true;
                break;
            }
            lines[line++] = item;
        }
        if (truncated) {
            break;
        }
    }
    if (truncated && line > 0) {
        lines[line - 1] += "…";
    }
    return lines;
}

[[nodiscard]] double normalize_degrees(double degrees) noexcept {
    double normalized = std::fmod(degrees, 360.0);
    if (normalized < 0.0) {
        normalized += 360.0;
    }
    return normalized;
}

[[nodiscard]] std::string node_name(std::string_view name) {
    return std::string{name};
}

[[nodiscard]] std::string mansion_label(Mansion mansion) {
    std::string label = node_name(mansion_name(mansion));
    if (const auto ruler = mansion_ruler(mansion)) {
        label += node_name(chart_body_name(*ruler));
    }
    return label;
}

[[nodiscard]] std::string self_model_label(SelfPalaceModel model) {
    switch (model) {
        case SelfPalaceModel::Moon: return "太阴为身";
        case SelfPalaceModel::HourToYou: return "生时逆酉";
        case SelfPalaceModel::Sunset: return "生时逆日落";
        case SelfPalaceModel::Moonrise: return "生时逆月出";
    }
    return "未知";
}

[[nodiscard]] std::string dignity_text(const DignitySet& set) {
    std::string result;
    for (std::size_t index = 0; index < kDignityStateCount; ++index) {
        const auto state = static_cast<DignityState>(index);
        if (!set.contains(state)) {
            continue;
        }
        if (!result.empty()) {
            result += "·";
        }
        result += dignity_name(state);
    }
    return result.empty() ? "—" : result;
}

[[nodiscard]] std::string body_set_text(const ChartBodySet& set) {
    std::string result;
    for (std::size_t index = 0; index < kChartBodyCount; ++index) {
        const auto body = static_cast<ChartBody>(index);
        if (!set.contains(body)) {
            continue;
        }
        if (!result.empty()) {
            result += "·";
        }
        result += chart_body_name(body);
    }
    return result.empty() ? "—" : result;
}

[[nodiscard]] std::string
branch_pair_text(const std::array<EarthlyBranch, 2>& branches) {
    std::string result;
    for (std::size_t index = 0; index < branches.size(); ++index) {
        if (index != 0) {
            result += "、";
        }
        result += branch_name(branches[index]);
    }
    return result;
}

[[nodiscard]] std::string
placement_text(const ShenshaPlacement& placement) {
    std::string result;
    for (std::size_t index = 0; index < placement.count; ++index) {
        if (index != 0) {
            result += "、";
        }
        result += branch_name(placement.branches[index]);
    }
    return result.empty() ? "—" : result;
}

[[nodiscard]] std::string
shensha_table_text(const ShenshaTableEntry& table) {
    if (table.value.empty()) {
        return "—";
    }
    if (table.value.branch() || table.placement.count == 0) {
        return node_name(table.value.name());
    }
    return node_name(table.value.name()) + " → " +
           placement_text(table.placement);
}

[[nodiscard]] std::string
four_kill_text(const std::array<FourKillPosition, kFourKillCount>& positions) {
    std::string result;
    for (const auto& item : positions) {
        if (!result.empty()) {
            result += "·";
        }
        result += mansion_name(item.position.mansion);
        result += fixed(item.position.ancient_degree, 0);
    }
    return result;
}

[[nodiscard]] std::string
long_life_line_text(const ShenshaResult& result, std::size_t first) {
    std::string text;
    for (std::size_t offset = 0; offset < 6; ++offset) {
        const std::size_t index = first + offset;
        if (!text.empty()) {
            text += " ";
        }
        text += node_name(
            branch_name(static_cast<EarthlyBranch>(index)));
        text += node_name(long_life_stage_name(result.long_life[index]));
    }
    return text;
}

[[nodiscard]] std::string ge_jiao_text(const ShenshaResult& result) {
    std::string text;
    for (const auto branch : result.ge_jiao) {
        if (!text.empty()) {
            text += " ";
        }
        text += node_name(branch_name(branch));
    }
    return text;
}

[[nodiscard]] std::string stem_ranges_text(
    const std::array<ShenshaStemRange, kShenshaStemRangeCount>& ranges,
    std::size_t first) {
    std::string text;
    for (std::size_t offset = 0; offset < 4; ++offset) {
        const auto& range = ranges[first + offset];
        if (!text.empty()) {
            text += " ";
        }
        text += node_name(range.value.name());
        text += node_name(mansion_name(range.from.mansion));
        text += fixed(range.from.ancient_degree, 0);
        text += "→";
        text += node_name(mansion_name(range.to.mansion));
        text += fixed(range.to.ancient_degree, 0);
    }
    return text;
}

[[nodiscard]] std::string shensha_index_tip(ShenshaIndex index) {
    switch (index) {
        case ShenshaIndex::YearStem: return "年干表";
        case ShenshaIndex::YearBranch: return "年支表";
        case ShenshaIndex::MonthBranch: return "月支表";
        case ShenshaIndex::SixtyCycle: return "六十甲子表";
        case ShenshaIndex::MonthBranchHourBranch:
            return "月支时支表";
    }
    return {};
}

}  // namespace

std::string four_pillars_subtitle(
    const qizheng::FourPillars& pillars) {
    return "四柱 " + qizheng::pillar_name(pillars.year) + "年 · " +
           qizheng::pillar_name(pillars.month) + "月 · " +
           qizheng::pillar_name(pillars.day) + "日 · " +
           qizheng::pillar_name(pillars.hour) + "时";
}

std::expected<std::string, std::string>
guaqi_text(HeavenlyStem year_stem, bool day_birth,
           EarthlyBranch sun_palace, EarthlyBranch moon_palace) {
    const auto result = guaqi(GuaqiInput{
        year_stem, day_birth, sun_palace, moon_palace});
    if (!result) {
        return std::unexpected("guaqi: " + result.error());
    }
    const std::string day_label = day_birth ? "昼生" : "夜生";
    const std::string light_label = day_birth ? "日宫" : "月宫";
    return day_label + " · " +
           node_name(trigram_name(result->trigram)) + "·" +
           node_name(branch_name(result->trigram_palace)) + " → " +
           light_label + node_name(branch_name(result->light_palace)) +
           " → 逆" + std::to_string(result->steps) + "步 → " +
           node_name(heavenly_stem_name(result->result_stem)) + " → 禄" +
           node_name(branch_name(result->lu_palace));
}

std::string current_date_line(const ChartViewModel& view) {
    std::string text;
    if (!view.current_date_text.empty()) {
        text = "今日 " + view.current_date_text;
    }
    if (!view.current_lunar_text.empty()) {
        if (!text.empty()) {
            text += " · ";
        }
        text += view.current_lunar_text;
    }
    if (view.current_age) {
        if (!text.empty()) {
            text += " · ";
        }
        text += "虚岁 " + std::to_string(*view.current_age);
    }
    return text;
}

std::string current_limits_line(const ChartViewModel& view) {
    std::string text;
    const auto add = [&text](const std::string& part) {
        if (part.empty()) {
            return;
        }
        if (!text.empty()) {
            text += " · ";
        }
        text += part;
    };
    add(view.current_child_limit);
    add(view.current_small_limit);
    add(view.current_month_limit);
    add(view.current_fly_limit);
    return text;
}

std::expected<ChartViewModel, std::string>
make_chart_view_model(const EphemerisProvider& provider,
                      const ChartRequest& request,
                      const RuleInput& rule_input, bool day_birth,
                      std::optional<int> flow_age,
                      std::optional<qizheng::CivilDateTime> now_local) {
    const auto cycle =
        sixty_cycle_index(rule_input.year_stem, rule_input.year_branch);
    if (!cycle) {
        return std::unexpected("rule input: " + cycle.error());
    }
    auto chart = build_chart(provider, request);
    if (!chart) {
        return std::unexpected("chart: " + chart.error());
    }
    auto palaces =
        palace_start_longitudes_deg(request.jd_tdb, request.options.mansion);
    if (!palaces) {
        return std::unexpected("palace starts: " + palaces.error());
    }
    auto mansions =
        mansion_start_longitudes_deg(request.jd_tdb, request.options.mansion);
    if (!mansions) {
        return std::unexpected("mansion starts: " + mansions.error());
    }

    std::optional<int> birth_lunar_month;
    ChartViewModel view{std::move(*chart)};
    if (const auto civil = qizheng::civil_from_ut1_jd(request.jd_ut1)) {
        view.birth_year = civil->year;
        view.birth_civil_text = format_civil_time(*civil);
        if (const auto lunar = qizheng::lunar_day_text(*civil)) {
            view.birth_lunar_text = *lunar;
        }
        if (const auto month = qizheng::lunar_month_number(*civil)) {
            birth_lunar_month = *month;
        }
    }
    if (now_local && view.birth_year) {
        const int age = now_local->year - *view.birth_year + 1;
        if (age >= 1) {
            view.current_age = age;
        }
    }
    if (now_local) {
        view.current_date_text = format_civil_date(*now_local);
        if (const auto lunar = qizheng::lunar_day_text(*now_local)) {
            view.current_lunar_text = *lunar;
        }
        if (const auto month_day =
                qizheng::lunar_month_day_text(*now_local)) {
            view.current_lunar_month_day_text = *month_day;
        }
        if (const auto pillars = qizheng::four_pillars(*now_local)) {
            view.current_year_pillar =
                qizheng::pillar_name(pillars->year);
        }
    }
    view.rule_year_cycle = static_cast<int>(*cycle);
    view.palace_start_longitudes_deg = *palaces;
    view.mansion_start_longitudes_deg = *mansions;
    if (const auto modern =
            qizheng::modern_mansion_start_longitudes_deg(
                request.jd_tdb)) {
        view.modern_mansion_start_longitudes_deg = *modern;
        view.modern_mansions_available = true;
        for (std::size_t index = 0;
             index < view.chart.bodies.size(); ++index) {
            const auto& body = view.chart.bodies[index];
            if (!body.ecliptic_longitude_deg) {
                continue;
            }
            const auto located =
                qizheng::locate_modern_mansion(
                    *body.ecliptic_longitude_deg,
                    request.jd_tdb);
            if (!located) {
                continue;
            }
            view.modern_mansion_degrees[index] =
                std::string{
                    qizheng::mansion_name(located->mansion)} +
                " " + fixed(located->degree, 2);
        }
    }
    view.subtitle =
        "命盘 · 时支 " + node_name(branch_name(request.hour_branch));
    for (const StarPatternMatch& match :
         star_patterns(view.chart,
                       StarPatternContext{rule_input.month_branch,
                                          day_birth,
                                          rule_input.year_stem,
                                          rule_input.year_branch,
                                          request.hour_branch})) {
        view.star_pattern_names.emplace_back(match.name);
        view.star_pattern_natures.push_back(match.nature);
        view.star_pattern_rules.emplace_back(match.rule);
    }
    view.star_pattern_lines =
        star_pattern_text(view.star_pattern_names,
                          view.star_pattern_natures);
    const std::string jidu_label =
        request.options.jidu_model == JiduModel::TrueNode
            ? "真交点"
            : (request.options.jidu_model == JiduModel::MeanNode
                   ? "平均交点"
                   : "月远地点");
    view.footer = "TDB " + fixed(request.jd_tdb, 3) + " · UT1 " +
                  fixed(request.jd_ut1, 3) + " · 计都 " + jidu_label +
                  " · 身法 " +
                  self_model_label(request.options.self_palace_model);
    view.life_palace =
        "命宫 " + node_name(branch_name(view.chart.life.palace));
    view.life_degree =
        "命度 " + mansion_label(view.chart.life.position.mansion) + " " +
        fixed(view.chart.life.position.ancient_degree, 2) + " 古度";
    view.self_palace =
        "身宫 " + node_name(branch_name(view.chart.self.palace));
    view.self_degree =
        "身度 " + mansion_label(view.chart.self.position.mansion) + " " +
        fixed(view.chart.self.position.ancient_degree, 2) + " 古度";
    if (const auto life_self =
            life_self_summary(view.chart)) {
        const auto degree_text =
            [&](const PalaceDegree& degree,
                std::string_view label) {
                std::string text{label};
                text += ' ';
                text += branch_name(degree.palace);
                text += ' ';
                text += branch_yin_yang_name(
                    degree.yin_yang);
                text += " 宫主 ";
                text += chart_body_name(
                    degree.palace_ruler);
                text += " 度主 ";
                text += chart_body_name(
                    degree.degree_ruler);
                text += ' ';
                text += mansion_label(
                    degree.position.mansion);
                text += ' ';
                text += fixed(
                    degree.position.ancient_degree, 2);
                text += " 古度";
                return text;
            };
        view.life_self_lines[0] =
            degree_text(life_self->life, "命宫");
        view.life_self_lines[1] =
            degree_text(life_self->self, "身宫");
        for (std::size_t index = 0;
             index < view.life_self_lines.size();
             ++index) {
            if (index != 0) {
                view.life_self_text += " · ";
            }
            view.life_self_text +=
                view.life_self_lines[index];
        }
        const auto summary_part =
            [](const PalaceDegree& degree,
               std::string_view label) {
                std::string text{label};
                text += ' ';
                text += branch_name(degree.palace);
                text += " · 宫主 ";
                text += chart_body_name(
                    degree.palace_ruler);
                text += " · 度主 ";
                text += chart_body_name(
                    degree.degree_ruler);
                return text;
            };
        view.life_self_summary =
            summary_part(life_self->life, "命宫") +
            " · " +
            summary_part(life_self->self, "身宫");
    }
    if (const auto relations =
            life_palace_wuxing_relations(
                view.chart.life.palace)) {
        constexpr std::array<WuXingRelation, 4>
            kRelations = {
                WuXingRelation::En,
                WuXingRelation::Yong,
                WuXingRelation::Chou,
                WuXingRelation::Nan,
            };
        for (std::size_t index = 0;
             index < kRelations.size(); ++index) {
            std::string text{
                wuxing_relation_name(
                    kRelations[index])};
            text += ' ';
            bool first = true;
            for (std::size_t body = 0;
                 body < kChartBodyCount; ++body) {
                const auto star =
                    static_cast<ChartBody>(body);
                if (!relations->contains(
                        kRelations[index], star)) {
                    continue;
                }
                if (!first) {
                    text += "、";
                }
                first = false;
                text += chart_body_name(star);
            }
            view.wuxing_relations[index] =
                std::move(text);
        }
        for (std::size_t index = 0;
             index < view.wuxing_relations.size();
             ++index) {
            if (index != 0) {
                view.wuxing_text += " · ";
            }
            view.wuxing_text +=
                view.wuxing_relations[index];
        }
        std::string palace_text{
            branch_name(view.chart.life.palace)};
        palace_text += ' ';
        if (const auto element =
                life_palace_wuxing(
                    view.chart.life.palace)) {
            palace_text += wuxing_name(*element);
        } else {
            palace_text +=
                view.chart.life.palace ==
                        EarthlyBranch::Wu
                    ? "太阳"
                    : "太阴";
        }
        view.wuxing_summary =
            "命宫 " + palace_text + " · " +
            view.wuxing_text;
    }
    bool dian_ok = true;
    for (std::size_t index = 0;
         index < kChartBodyCount; ++index) {
        const auto& position =
            view.chart.bodies[index];
        const auto dignities = dignity_set(
            position.body, position.palace,
            position.mansion.mansion);
        if (!dignities) {
            dian_ok = false;
            break;
        }
        if (!dignities->contains(
                DignityState::Dian)) {
            continue;
        }
        std::string text{
            chart_body_name(position.body)};
        text += ' ';
        text += mansion_name(
            position.mansion.mansion);
        view.dian_bodies.push_back(std::move(text));
    }
    if (dian_ok) {
        view.dian_summary =
            view.dian_bodies.empty()
                ? "无升殿"
                : "升殿 " +
                      std::to_string(
                          view.dian_bodies.size()) +
                      " 曜";
        for (std::size_t index = 0;
             index < view.dian_bodies.size();
             ++index) {
            if (index != 0) {
                view.dian_text += " · ";
            }
            view.dian_text +=
                view.dian_bodies[index];
        }
    } else {
        view.dian_bodies.clear();
    }
    view.limit_age =
        "起限 " + std::to_string(view.chart.limit.first_age) + " 岁";
    const auto& sun_palace =
        view.chart.bodies[static_cast<std::size_t>(ChartBody::Sun)].palace;
    const auto& moon_palace =
        view.chart.bodies[static_cast<std::size_t>(ChartBody::Moon)].palace;
    const auto guaqi_line =
        guaqi_text(rule_input.year_stem, day_birth, sun_palace, moon_palace);
    if (!guaqi_line) {
        return std::unexpected(guaqi_line.error());
    }
    view.guaqi = *guaqi_line;
    const auto ranges = qizheng::limit_ranges(view.chart.limit);
    if (!ranges) {
        return std::unexpected("limit ranges: " + ranges.error());
    }
    for (const auto& range : *ranges) {
        std::string age;
        const double rounded = std::round(range.start_age);
        if (std::abs(range.start_age - rounded) < 1e-9) {
            age = std::to_string(static_cast<long long>(rounded));
        } else {
            age = fixed(range.start_age, 1);
        }
        view.limit_start_ages[static_cast<std::size_t>(range.house)] =
            std::move(age);
    }
    if (flow_age) {
        const int max_age =
            static_cast<int>(std::ceil(ranges->back().end_age)) - 1;
        if (*flow_age < 1 || *flow_age > max_age) {
            return std::unexpected(
                "流年虚岁须在 1 至 " + std::to_string(max_age) +
                " 之间");
        }
        view.flow_age = flow_age;
        const int offset = *flow_age - 1;
        const auto flow_stem = static_cast<HeavenlyStem>(
            (static_cast<int>(rule_input.year_stem) + offset) % 10);
        const auto flow_branch = static_cast<EarthlyBranch>(
            (static_cast<int>(rule_input.year_branch) + offset) % 12);
        const auto flow_shensha = shensha(ShenshaInput{
            flow_stem, flow_branch, rule_input.month_branch,
            request.hour_branch});
        if (!flow_shensha) {
            return std::unexpected("flow shensha: " +
                                   flow_shensha.error());
        }
        std::array<std::vector<std::string>, kEarthlyBranchCount>
            flow_tip_labels;
        const auto flow_tip =
            [](std::size_t branch, const std::string& name,
               ShenshaIndex index) {
                return "流年神煞 · " +
                       node_name(branch_name(
                           static_cast<EarthlyBranch>(branch))) +
                       " · " + name + " · " +
                       shensha_index_tip(index);
            };
        const auto add_flow_tip =
            [&view, &flow_tip_labels](
                std::size_t branch, const std::string& name,
                std::string tip) {
                if (name.empty()) {
                    return;
                }
                auto& seen = flow_tip_labels[branch];
                if (std::find(seen.begin(), seen.end(), name) !=
                    seen.end()) {
                    return;
                }
                seen.push_back(name);
                view.flow_shensha_tips[branch].push_back(
                    std::move(tip));
            };
        std::size_t flow_shensha_count = 0;
        for (const auto& table : flow_shensha->tables) {
            bool selected = false;
            for (const auto id : kFlowYearShenshaIds) {
                if (id == table.id) {
                    selected = true;
                    break;
                }
            }
            if (!selected) {
                continue;
            }
            if (table.placement.count != 1) {
                return std::unexpected("flow shensha placement: " +
                                       std::string(table.name));
            }
            const auto index = static_cast<std::size_t>(
                table.placement.branches[0]);
            if (index >= kEarthlyBranchCount ||
                !view.flow_shensha_labels[index].empty()) {
                return std::unexpected("flow shensha palace invalid");
            }
            const std::string name = node_name(table.name);
            view.flow_shensha_labels[index] = name;
            add_flow_tip(
                index, name, flow_tip(index, name, table.index));
            ++flow_shensha_count;
        }
        if (flow_shensha_count != kFlowYearShenshaIds.size()) {
            return std::unexpected("flow shensha tables incomplete");
        }
        std::size_t flow_after_count = 0;
        for (const std::string_view id : kFlowAfterShenshaIds) {
            const ShenshaTableEntry* table = nullptr;
            for (const ShenshaTableEntry& candidate :
                 flow_shensha->tables) {
                if (candidate.id == id) {
                    table = &candidate;
                    break;
                }
            }
            if (table == nullptr) {
                return std::unexpected(
                    "flow after shensha table missing: " +
                    std::string(id));
            }
            if (table->placement.count != 1) {
                return std::unexpected(
                    "flow after shensha placement: " +
                    std::string(table->name));
            }
            const std::size_t index = static_cast<std::size_t>(
                table->placement.branches[0]);
            if (index >= kEarthlyBranchCount) {
                return std::unexpected(
                    "flow after shensha palace invalid");
            }
            const std::string name = node_name(table->name);
            view.flow_after_shensha_labels[index].push_back(name);
            add_flow_tip(
                index, name, flow_tip(index, name, table->index));
            ++flow_after_count;
        }
        if (flow_after_count != kFlowAfterShenshaIds.size()) {
            return std::unexpected(
                "flow after shensha tables incomplete");
        }
        std::size_t flow_extra_count = 0;
        for (const std::string_view id : kFlowExtraShenshaIds) {
            const ShenshaTableEntry* table = nullptr;
            for (const ShenshaTableEntry& candidate :
                 flow_shensha->tables) {
                if (candidate.id == id) {
                    table = &candidate;
                    break;
                }
            }
            if (table == nullptr) {
                return std::unexpected(
                    "flow extra shensha table missing: " +
                    std::string(id));
            }
            if (table->placement.count != 1) {
                return std::unexpected(
                    "flow extra shensha placement: " +
                    std::string(table->name));
            }
            const std::size_t index = static_cast<std::size_t>(
                table->placement.branches[0]);
            if (index >= kEarthlyBranchCount) {
                return std::unexpected(
                    "flow extra shensha palace invalid");
            }
            const std::string name = node_name(table->name);
            view.flow_extra_shensha_labels[index].push_back(name);
            add_flow_tip(
                index, name, flow_tip(index, name, table->index));
            ++flow_extra_count;
        }
        if (flow_extra_count != kFlowExtraShenshaIds.size()) {
            return std::unexpected(
                "flow extra shensha tables incomplete");
        }
        std::size_t flow_aux_count = 0;
        for (const std::string_view id : kFlowAuxShenshaIds) {
            const ShenshaTableEntry* table = nullptr;
            for (const ShenshaTableEntry& candidate :
                 flow_shensha->tables) {
                if (candidate.id == id) {
                    table = &candidate;
                    break;
                }
            }
            if (table == nullptr) {
                return std::unexpected(
                    "flow aux shensha table missing: " +
                    std::string(id));
            }
            if (table->placement.count != 1) {
                return std::unexpected(
                    "flow aux shensha placement: " +
                    std::string(table->name));
            }
            const std::size_t index = static_cast<std::size_t>(
                table->placement.branches[0]);
            if (index >= kEarthlyBranchCount) {
                return std::unexpected(
                    "flow aux shensha palace invalid");
            }
            const std::string name = node_name(table->name);
            view.flow_aux_shensha_labels[index].push_back(name);
            add_flow_tip(
                index, name, flow_tip(index, name, table->index));
            ++flow_aux_count;
        }
        if (flow_aux_count != kFlowAuxShenshaIds.size()) {
            return std::unexpected(
                "flow aux shensha tables incomplete");
        }
        view.flow_year = node_name(heavenly_stem_name(flow_stem)) +
                         node_name(branch_name(flow_branch));
        const double flow_age_value = static_cast<double>(*flow_age);
        for (const auto& range : *ranges) {
            if (flow_age_value >= range.start_age &&
                flow_age_value < range.end_age) {
                view.flow_limit_house =
                    node_name(house_name(range.house));
                break;
            }
        }
        if (const auto small_limit = small_limit_palace(
                view.chart.life.palace, *flow_age)) {
            view.flow_small_limit =
                "小限 " + node_name(branch_name(*small_limit));
        }
        view.flow_child_limit = child_limit_text(view, *flow_age);
        view.flow_fly_limit = fly_limit_text(view, *flow_age);
        if (now_local && view.birth_year && birth_lunar_month &&
            *flow_age == now_local->year - *view.birth_year + 1) {
            if (const auto now_month =
                    qizheng::lunar_month_number(*now_local)) {
                if (const auto palace = qizheng::month_limit_palace(
                        view.chart.life.palace, *flow_age,
                        *birth_lunar_month, *now_month)) {
                    view.flow_month_limit =
                        "月限 " + node_name(branch_name(*palace));
                }
            }
        }
        if (view.flow_limit_house.empty()) {
            return std::unexpected("流年虚岁不在大限区间内");
        }
    }
    if (view.current_age && now_local) {
        view.current_child_limit =
            child_limit_text(view, *view.current_age);
        if (const auto small = small_limit_palace(
                view.chart.life.palace, *view.current_age)) {
            view.current_small_limit =
                "小限 " + node_name(branch_name(*small));
        }
        if (birth_lunar_month) {
            if (const auto current_month =
                    qizheng::lunar_month_number(*now_local)) {
                if (const auto palace = qizheng::month_limit_palace(
                        view.chart.life.palace, *view.current_age,
                        *birth_lunar_month, *current_month)) {
                    view.current_month_limit =
                        "月限 " + node_name(branch_name(*palace));
                }
            }
        }
        view.current_fly_limit =
            fly_limit_text(view, *view.current_age);
    }
    view.rule_subtitle =
        "显式 " +
        node_name(heavenly_stem_name(rule_input.year_stem)) +
        node_name(branch_name(rule_input.year_branch)) + "年 · " +
        node_name(branch_name(rule_input.month_branch)) + "月 · " +
        node_name(branch_name(request.hour_branch)) + "时";

    const auto huayao_result = huayao(HuayaoInput{
        rule_input.year_stem,
        rule_input.year_branch,
        rule_input.month_branch,
        view.chart.life.palace,
    });
    if (!huayao_result) {
        return std::unexpected("huayao: " + huayao_result.error());
    }
    for (std::size_t index = 0; index < kHuayaoRowCount; ++index) {
        const auto& row = huayao_result->rows[index];
        view.huayao_rows[index] = {
            node_name(row.name),
            body_set_text(row.stars),
            row.inauspicious,
        };
    }
    for (std::size_t index = 0; index < kHuayaoRuleCount; ++index) {
        const auto& rule = huayao_result->rules[index];
        view.huayao_rules[index] = {
            node_name(rule.name),
            body_set_text(rule.stars),
        };
    }
    for (std::size_t index = 0; index < kHuayaoTableCount; ++index) {
        const auto& table = huayao_result->tables[index];
        view.huayao_tables[index] = {
            node_name(table.name),
            body_set_text(table.stars),
        };
    }

    const auto shensha_result = shensha(ShenshaInput{
        rule_input.year_stem,
        rule_input.year_branch,
        rule_input.month_branch,
        request.hour_branch,
    });
    if (!shensha_result) {
        return std::unexpected("shensha: " + shensha_result.error());
    }
    view.shensha_rules[0] = {"空亡",
                             branch_pair_text(shensha_result->kong_wang)};
    view.shensha_rules[1] = {"孤虚",
                             branch_pair_text(shensha_result->gu_xu)};
    view.shensha_rules[2] = {"四煞",
                             four_kill_text(shensha_result->four_kill)};
    view.shensha_long_life[0] = long_life_line_text(*shensha_result, 0);
    view.shensha_long_life[1] = long_life_line_text(*shensha_result, 6);
    view.shensha_ge_jiao = ge_jiao_text(*shensha_result);
    const auto stem_ranges = shensha_stem_ranges();
    view.shensha_stem_ranges[0] = stem_ranges_text(stem_ranges, 0);
    view.shensha_stem_ranges[1] = stem_ranges_text(stem_ranges, 4);
    view.shensha_stem_ranges[2] = stem_ranges_text(stem_ranges, 8);
    for (std::size_t branch = 0; branch < kEarthlyBranchCount; ++branch) {
        const std::string stage{
            long_life_stage_name(
                shensha_result->long_life[branch])};
        const std::string branch_text =
            node_name(branch_name(
                static_cast<EarthlyBranch>(branch)));
        view.shensha_ring_labels[branch].push_back(stage);
        view.shensha_ring_tips[branch].push_back(
            "十二长生 · " + branch_text + " · " + stage);
    }
    for (std::size_t index = 0; index < kRuleShenshaTableCount; ++index) {
        const auto& table = shensha_result->tables[index];
        view.shensha_tables[index] = {
            node_name(table.name),
            shensha_table_text(table),
        };
        const std::string name = node_name(table.name);
        for (std::size_t position = 0; position < table.placement.count;
             ++position) {
            const std::size_t branch = static_cast<std::size_t>(
                table.placement.branches[position]);
            view.shensha_ring_labels[branch].push_back(name);
            view.shensha_ring_tips[branch].push_back(
                "神煞 · " +
                node_name(branch_name(
                    static_cast<EarthlyBranch>(branch))) +
                " · " + name + " · " +
                shensha_index_tip(table.index));
        }
    }
    for (const auto branch : shensha_result->kong_wang) {
        const std::size_t index = static_cast<std::size_t>(branch);
        view.shensha_ring_labels[index].push_back("空亡");
        view.shensha_ring_tips[index].push_back(
            "空亡 · " + node_name(branch_name(branch)));
    }
    for (const auto branch : shensha_result->gu_xu) {
        const std::size_t index = static_cast<std::size_t>(branch);
        view.shensha_ring_labels[index].push_back("孤虚");
        view.shensha_ring_tips[index].push_back(
            "孤虚 · " + node_name(branch_name(branch)));
    }

    for (std::size_t index = 0; index < kChartBodyCount; ++index) {
        const auto& position = view.chart.bodies[index];
        BodyRow& row = view.rows[index];
        row.body = position.body;
        row.name = node_name(chart_body_name(position.body));
        row.house = node_name(house_name(position.house));
        row.branch = node_name(branch_name(position.palace));
        row.mansion = mansion_label(position.mansion.mansion);
        row.mansion_degree = fixed(position.mansion.ancient_degree, 2);
        row.dignity = dignity_text(position.dignities);
        if (position.ecliptic_longitude_deg) {
            const double longitude =
                normalize_degrees(*position.ecliptic_longitude_deg);
            row.longitude = fixed(longitude, 2) + "°";
            row.wheel_longitude_deg = longitude;
        } else {
            row.longitude = "—";
            row.wheel_longitude_deg = normalize_degrees(
                view.mansion_start_longitudes_deg[static_cast<std::size_t>(
                    position.mansion.mansion)] +
                position.mansion.degree);
        }
    }
    {
        bool eq_ok = true;
        std::string eq_lines_text;
        std::vector<std::string> eq_vec;
        char eq_buf[128];
        for (int i = 0; i < static_cast<int>(kMansionCount); ++i) {
            const Mansion m = static_cast<Mansion>(i);
            const auto du = mansion_equatorial_width_du(m);
            const auto deg = mansion_equatorial_width_deg(m);
            if (!du || !deg) { eq_ok = false; break; }
            std::snprintf(eq_buf, sizeof eq_buf, "%s 赤道 %.4f 古度 / %.3f°",
                          std::string{mansion_name(m)}.c_str(), *du, *deg);
            eq_vec.push_back(eq_buf);
            if (i != 0) eq_lines_text += " · ";
            eq_lines_text += eq_buf;
        }
        if (eq_ok && eq_vec.size() == 28) {
            view.equatorial_mansions_lines = std::move(eq_vec);
            view.equatorial_mansions_text = eq_lines_text;
            view.equatorial_mansions_summary = "古赤道宿度 · 28 宿 · 满周 365.2575 古度";
        }
    }
    if (const auto lords = house_lords(view.chart)) {
        std::string joined;
        for (std::size_t index = 0; index < lords->size(); ++index) {
            const auto& item = (*lords)[index];
            view.house_lords_lines[index] =
                std::string{house_name(item.house)} + " " +
                std::string{branch_name(item.palace_branch)} +
                " 主" + std::string{chart_body_name(item.lord)} + " 入" +
                std::string{house_name(item.lord_house)};
            if (index != 0) joined += " · ";
            joined += view.house_lords_lines[index];
        }
        view.house_lords_text = joined;
        view.house_lords_summary =
            "十二宫主 · 命主" +
            std::string{chart_body_name((*lords)[static_cast<std::size_t>(House::Life)].lord)} +
            "入" +
            std::string{house_name((*lords)[static_cast<std::size_t>(House::Life)].lord_house)};
    }
    return view;
}

void fill_pillars_bridge_fields(
    ChartViewModel& view,
    const std::optional<qizheng::FourPillars>& pillars) {
    view.pillars_shensha_summary.clear();
    view.pillars_shensha_lines.clear();
    view.pillars_shensha_text.clear();
    view.pillars_huayao_summary.clear();
    view.pillars_huayao_lines.clear();
    view.pillars_huayao_text.clear();
    if (!pillars) {
        return;
    }

    const auto shensha_in = qizheng::shensha_input(*pillars);
    const auto huayao_in =
        qizheng::huayao_input(*pillars, view.chart.life.palace);
    if (!shensha_in || !huayao_in) {
        return;
    }
    const auto shensha_res = qizheng::shensha(*shensha_in);
    const auto huayao_res = qizheng::huayao(*huayao_in);
    if (!shensha_res || !huayao_res) {
        return;
    }

    const std::string year_text = qizheng::pillar_name(pillars->year);
    if (!year_text.empty()) {
        view.pillars_shensha_lines = {
            "桥接输入 年柱" + year_text + " 节气月支" +
                node_name(branch_name(shensha_in->month_branch)) +
                " 时支" + node_name(branch_name(shensha_in->hour_branch)),
            "空亡 " + branch_pair_text(shensha_res->kong_wang) + " · 孤虚 " +
                branch_pair_text(shensha_res->gu_xu),
            "四煞 " + four_kill_text(shensha_res->four_kill),
            "隔角 " + ge_jiao_text(*shensha_res),
            long_life_line_text(*shensha_res, 0),
            long_life_line_text(*shensha_res, 6),
        };
        view.pillars_shensha_summary =
            "四柱神煞桥接 · " + year_text + "年 " +
            node_name(branch_name(shensha_in->month_branch)) + "月 " +
            node_name(branch_name(shensha_in->hour_branch)) +
            "时 · 99 表";

        view.pillars_huayao_lines = {
            "桥接输入 年柱" + year_text + " 节气月支" +
                node_name(branch_name(huayao_in->month_branch)) +
                " 命宫支" +
                node_name(branch_name(huayao_in->life_branch)),
        };
        for (const auto& rule : huayao_res->rules) {
            view.pillars_huayao_lines.push_back(
                node_name(rule.name) + " " + body_set_text(rule.stars));
        }
        view.pillars_huayao_summary =
            "四柱化曜桥接 · " + year_text + "年 " +
            node_name(branch_name(huayao_in->month_branch)) +
            "月 · 命宫 " +
            node_name(branch_name(huayao_in->life_branch));
    }

    const auto join_lines = [](const std::vector<std::string>& lines) {
        std::string joined;
        for (std::size_t index = 0; index < lines.size(); ++index) {
            if (index != 0) {
                joined += " · ";
            }
            joined += lines[index];
        }
        return joined;
    };
    view.pillars_shensha_text = join_lines(view.pillars_shensha_lines);
    view.pillars_huayao_text = join_lines(view.pillars_huayao_lines);
}

std::string fly_limit_text(const ChartViewModel& view, int age) {
    const auto ranges = qizheng::limit_ranges(view.chart.limit);
    if (!ranges) {
        return {};
    }
    const auto fly = qizheng::fly_limit_palace(
        view.chart.life.palace, *ranges, age);
    if (!fly) {
        return {};
    }
    std::string text =
        "飞限 " + node_name(branch_name(fly->first));
    if (fly->second) {
        text += "、" + node_name(branch_name(*fly->second)) +
                " 各半年";
    }
    return text;
}

std::string child_limit_text(const ChartViewModel& view, int age) {
    const auto end_age =
        qizheng::child_limit_end_age(
            view.chart.limit.degree_in_palace);
    if (!end_age || age < 1 || age > *end_age) {
        return {};
    }
    const auto palace =
        qizheng::child_limit_palace(view.chart.life.palace, age);
    if (!palace) {
        return {};
    }
    return "童限 " + node_name(branch_name(*palace));
}


std::vector<std::string> default_time_zone_astro_names() {
    return {"UTC",          "Asia/Shanghai",    "Asia/Tokyo",
            "Europe/London", "America/New_York", "America/Los_Angeles",
            "Australia/Sydney", "Pacific/Auckland"};
}

std::expected<TimeZoneAstroViewModel, std::string>
make_time_zone_astro_view_model(
    double jd_tdb, const std::vector<std::string>& zone_names,
    const qizheng::IanaZonePathOptions& path_options) {
    if (zone_names.empty()) {
        return std::unexpected(
            "time zone astro view: zone list must not be empty");
    }
    TimeZoneAstroViewModel view;
    view.zone_names = zone_names;
    view.entries.reserve(zone_names.size());
    const auto format_civil = [](const qizheng::CivilDateTime& c) {
        char buf[48];
        std::snprintf(buf, sizeof buf, "%04d-%02d-%02d %02d:%02d:%06.3f",
                      c.year, c.month, c.day, c.hour, c.minute, c.second);
        return std::string{buf};
    };
    const auto format_offset = [](int seconds) {
        const char sign = seconds < 0 ? '-' : '+';
        int abs_s = seconds < 0 ? -seconds : seconds;
        const int h = abs_s / 3600;
        const int m = (abs_s % 3600) / 60;
        const int s = abs_s % 60;
        char buf[24];
        if (s != 0) {
            std::snprintf(buf, sizeof buf, "%c%02d:%02d:%02d", sign, h, m, s);
        } else {
            std::snprintf(buf, sizeof buf, "%c%02d:%02d", sign, h, m);
        }
        return std::string{buf};
    };
    for (const auto& name : zone_names) {
        const auto zone = qizheng::IanaTimeZone::load_named(name, path_options);
        if (!zone) {
            return std::unexpected("time zone astro view for " + name +
                                   ": " + zone.error());
        }
        const auto astro = qizheng::iana_astro_time_from_tdb(jd_tdb, *zone);
        if (!astro) {
            return std::unexpected("time zone astro view for " + name +
                                   ": " + astro.error());
        }
        std::string text = name + " 本地 " + format_civil(astro->local) +
                           " 偏移 " + format_offset(astro->offset_seconds) +
                           (astro->daylight_saving ? " 夏令时" : " 标准时") +
                           " 基准" +
                           std::string(qizheng::iana_julian_basis_name(
                               astro->julian_basis));
        view.entries.push_back(std::move(text));
    }
    view.summary = "IANA 时区对照 · " +
                   std::to_string(view.entries.size()) + " 个时区";
    for (std::size_t i = 0; i < view.entries.size(); ++i) {
        if (i != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[i];
    }
    return view;
}


std::expected<FourPillarsBasisViewModel, std::string>
make_four_pillars_basis_view_model(
    double jd_tdb, FourPillarsTimeBasis basis, double longitude_deg,
    std::string_view zone_name, FourPillarsOptions options) {
    std::expected<FourPillarsAtEpoch, std::string> result =
        std::unexpected(std::string{"uninitialized"});
    if (basis == FourPillarsTimeBasis::LocalZoneCivil) {
        const auto zone =
            qizheng::IanaTimeZone::load_named(std::string(zone_name));
        if (!zone) {
            return std::unexpected(
                "four pillars basis view zone: " + zone.error());
        }
        result = qizheng::four_pillars_for_epoch_in_zone(
            jd_tdb, *zone, basis, longitude_deg, options);
    } else {
        result = qizheng::four_pillars_for_epoch(
            jd_tdb, basis, longitude_deg, options);
    }
    if (!result) {
        return std::unexpected("four pillars basis view: " + result.error());
    }
    FourPillarsBasisViewModel view;
    view.pillars = result->pillars;
    view.basis = result->basis;
    view.entries = {
        "年柱 " + qizheng::pillar_name(result->pillars.year),
        "月柱 " + qizheng::pillar_name(result->pillars.month),
        "日柱 " + qizheng::pillar_name(result->pillars.day),
        "时柱 " + qizheng::pillar_name(result->pillars.hour),
    };
    view.summary = "四柱 · " +
                   std::string(qizheng::four_pillars_time_basis_name(basis)) +
                   " · " + qizheng::pillar_name(result->pillars.year) +
                   " " + qizheng::pillar_name(result->pillars.month) +
                   " " + qizheng::pillar_name(result->pillars.day) +
                   " " + qizheng::pillar_name(result->pillars.hour);
    for (std::size_t i = 0; i < view.entries.size(); ++i) {
        if (i != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[i];
    }
    return view;
}


std::expected<SolarTermsViewModel, std::string>
make_solar_terms_view_model(const EphemerisProvider& provider,
                            double jd_tdb,
                            std::string_view zone_name) {
    const auto zone = qizheng::IanaTimeZone::load_named(std::string(zone_name));
    if (!zone) {
        return std::unexpected("solar terms view zone: " + zone.error());
    }
    const auto now_local = qizheng::iana_astro_time_from_tdb(jd_tdb, *zone);
    if (!now_local) {
        return std::unexpected("solar terms view: " + now_local.error());
    }
    const int year = now_local->local.year;
    const auto terms = qizheng::year_solar_terms(provider, year);
    if (!terms) {
        return std::unexpected("solar terms view: " + terms.error());
    }
    const auto interval = qizheng::solar_term_interval_at(provider, jd_tdb);
    if (!interval) {
        return std::unexpected("solar terms view: " + interval.error());
    }

    SolarTermsViewModel view;
    view.year = year;
    view.zone_name = std::string(zone_name);
    view.entries.reserve(qizheng::kSolarTermCount);
    for (const auto& moment : *terms) {
        const auto loc = qizheng::iana_astro_time_from_tdb(moment.jd_tdb, *zone);
        if (!loc) {
            return std::unexpected("solar terms view: " + loc.error());
        }
        char buf[48];
        std::snprintf(buf, sizeof buf, "%04d-%02d-%02d %02d:%02d:%02d",
                      loc->local.year, loc->local.month, loc->local.day,
                      loc->local.hour, loc->local.minute,
                      static_cast<int>(std::floor(loc->local.second)));
        std::string text = std::string(qizheng::solar_term_name(moment.kind)) +
                           " " + buf + " " +
                           (qizheng::solar_term_is_jie(moment.kind) ? "节" : "中气");
        view.entries.push_back(std::move(text));
    }
    view.summary = "节气 · " + std::to_string(year) + " 年 · 上一节 " +
                   std::string(qizheng::solar_term_name(interval->previous_jie.kind)) +
                   " · 下一节 " +
                   std::string(qizheng::solar_term_name(interval->next_jie.kind)) +
                   " · 节气月支 " +
                   std::string(qizheng::branch_name(interval->jie_month_branch)) +
                   " · 时区 " + std::string(zone_name);
    for (std::size_t i = 0; i < view.entries.size(); ++i) {
        if (i != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[i];
    }
    return view;
}


std::expected<DayunViewModel, std::string>
make_dayun_view_model(const EphemerisProvider& provider, double jd_tdb,
                      const DayunViewOptions& options) {
    // 先求同一基准下的年干与月柱（复用基准四柱领域接口）。
    std::expected<qizheng::FourPillarsAtEpoch, std::string> fp =
        std::unexpected(std::string{"uninitialized"});
    if (options.pillar_basis == qizheng::FourPillarsTimeBasis::LocalZoneCivil) {
        const auto zone =
            qizheng::IanaTimeZone::load_named(options.pillar_zone_name);
        if (!zone) {
            return std::unexpected("dayun view pillar zone: " + zone.error());
        }
        fp = qizheng::four_pillars_for_epoch_in_zone(
            jd_tdb, *zone, options.pillar_basis, options.longitude_deg,
            options.four_pillars);
    } else {
        fp = qizheng::four_pillars_for_epoch(
            jd_tdb, options.pillar_basis, options.longitude_deg,
            options.four_pillars);
    }
    if (!fp) {
        return std::unexpected("dayun view: " + fp.error());
    }
    const auto chart = qizheng::dayun(
        provider, jd_tdb, fp->pillars.year.stem, fp->pillars.month,
        options.gender, options.step_count, options.year_days);
    if (!chart) {
        return std::unexpected("dayun view: " + chart.error());
    }
    std::optional<qizheng::IanaTimeZone> disp_zone;
    const auto z = qizheng::IanaTimeZone::load_named(options.display_zone_name);
    if (z) {
        disp_zone = *z;
    }

    DayunViewModel view;
    view.gender = chart->gender;
    view.direction = chart->direction;
    view.month_pillar = chart->month_pillar;
    view.folded_years = chart->folded_years;

    char age_buf[32];
    std::snprintf(age_buf, sizeof age_buf, "%.3f", chart->folded_years);
    view.summary = "大运 · " + std::string(qizheng::dayun_direction_name(chart->direction)) +
                   " · 月柱 " + qizheng::pillar_name(chart->month_pillar) +
                   " · 起运 " + std::to_string(chart->folded_years_whole) +
                   "岁" + std::to_string(chart->folded_months) +
                   "月" + std::to_string(chart->folded_days) +
                   "日（折算 " + age_buf + " 岁） · 基准 " +
                   std::string(qizheng::four_pillars_time_basis_name(options.pillar_basis));

    view.entries.reserve(chart->steps.size());
    for (const auto& step : chart->steps) {
        char sa[32];
        std::snprintf(sa, sizeof sa, "%.3f", step.start_age_years);
        std::string text = "第" + std::to_string(step.index) + "运 " +
                           qizheng::pillar_name(step.pillar) + " " + sa +
                           "岁起";
        if (disp_zone.has_value()) {
            const auto loc = qizheng::iana_astro_time_from_tdb(step.start_jd_tdb, *disp_zone);
            if (loc && loc->local.year >= 2 && loc->local.year <= 3000) {
                char dbuf[20];
                std::snprintf(dbuf, sizeof dbuf, "%04d-%02d-%02d",
                              loc->local.year, loc->local.month, loc->local.day);
                text += "（约 " + std::string(dbuf) + "）";
            }
        }
        view.entries.push_back(std::move(text));
    }
    for (std::size_t i = 0; i < view.entries.size(); ++i) {
        if (i != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[i];
    }
    return view;
}


std::expected<TopocentricPositionsViewModel, std::string>
make_topocentric_positions_view_model(
    const EphemerisProvider& provider, double jd_tdb, double latitude_deg,
    double longitude_deg, double elevation_m) {
    const auto set = qizheng::topocentric_body_positions(
        provider, jd_tdb, latitude_deg, longitude_deg, elevation_m);
    if (!set) {
        return std::unexpected("topocentric view: " + set.error());
    }
    static const std::array<std::string_view, 10> kNames{{
        "太阳", "月亮", "水星", "金星", "火星",
        "木星", "土星", "天王星", "海王星", "冥王星"}};
    TopocentricPositionsViewModel view;
    view.elevation_m = elevation_m;
    std::string max_body_name;
    for (std::size_t i = 0; i < set->positions.size() && i < kNames.size(); ++i) {
        const auto& item = set->positions[i];
        const double abs_shift = std::abs(item.topo.delta_longitude_deg);
        if (i == 0 || abs_shift > std::abs(view.max_longitude_shift_deg)) {
            view.max_longitude_shift_deg = item.topo.delta_longitude_deg;
            max_body_name = std::string(kNames[i]);
        }
        char lon_buf[24], dlon_buf[24], par_buf[24];
        std::snprintf(lon_buf, sizeof lon_buf, "%.3f", item.topo.longitude_deg);
        std::snprintf(dlon_buf, sizeof dlon_buf, "%+.3f", item.topo.delta_longitude_deg);
        std::snprintf(par_buf, sizeof par_buf, "%.2f", item.topo.shift_arcsec);
        std::string text = std::string(kNames[i]) + " 地面 " + lon_buf +
                           "° 偏移 " + dlon_buf + "° 视差角 " + par_buf + "\"";
        view.entries.push_back(std::move(text));
    }
    char el_buf[24], mx_buf[24];
    std::snprintf(el_buf, sizeof el_buf, "%.1f", elevation_m);
    std::snprintf(mx_buf, sizeof mx_buf, "%+.3f", view.max_longitude_shift_deg);
    view.summary = "地面视位置（Topocentric 视差） · 十曜 · 高程 " +
                   std::string(el_buf) + " 米 · 最大黄经偏移 " +
                   max_body_name + " " + mx_buf + "°";
    for (std::size_t i = 0; i < view.entries.size(); ++i) {
        if (i != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[i];
    }
    return view;
}


std::expected<ObservedPositionsViewModel, std::string>
make_observed_positions_view_model(
    const EphemerisProvider& provider, double jd_tdb, double latitude_deg,
    double longitude_deg, double elevation_m,
    const ObservedPositionOptions& options) {
    const auto set = qizheng::observed_body_positions(
        provider, jd_tdb, latitude_deg, longitude_deg, elevation_m, options);
    if (!set) {
        return std::unexpected("observed view: " + set.error());
    }
    static const std::array<std::string_view, 10> kNames{{
        "太阳", "月亮", "水星", "金星", "火星",
        "木星", "土星", "天王星", "海王星", "冥王星"}};
    ObservedPositionsViewModel view;
    view.entries.reserve(set->positions.size());
    for (std::size_t i = 0; i < set->positions.size() && i < kNames.size(); ++i) {
        const auto& item = set->positions[i];
        char h_buf[24], a_buf[24], lon_buf[24], dlon_buf[24];
        std::snprintf(h_buf, sizeof h_buf, "%.2f", item.stage.altitude_deg);
        std::snprintf(a_buf, sizeof a_buf, "%.2f", item.stage.azimuth_deg);
        std::snprintf(lon_buf, sizeof lon_buf, "%.3f", item.stage.longitude_deg);
        std::snprintf(dlon_buf, sizeof dlon_buf, "%+.3f", item.delta_longitude_from_geo_deg);
        std::string text = std::string(kNames[i]) + " 高度 " + h_buf +
                           "° 方位 " + a_buf + "° 视黄经 " + lon_buf +
                           "°（较地心 " + dlon_buf + "°）";
        view.entries.push_back(std::move(text));
    }
    std::string flags;
    flags += options.include_parallax ? "视差+" : "无视差 ";
    flags += options.include_diurnal_aberration ? "周日光行差+" : "无周日光行差 ";
    flags += options.include_refraction ? "折射" : "无折射";
    char p_buf[16], t_buf[16];
    std::snprintf(p_buf, sizeof p_buf, "%.0f", options.refraction.pressure_hpa);
    std::snprintf(t_buf, sizeof t_buf, "%.1f", options.refraction.temperature_c);
    view.summary = "地面观测位置 · 十曜 · " + flags + " · P=" +
                   std::string(p_buf) + "hPa T=" + t_buf + "°C";
    for (std::size_t i = 0; i < view.entries.size(); ++i) {
        if (i != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[i];
    }
    return view;
}


std::expected<TenGodsViewModel, std::string>
make_ten_gods_view_model(const FourPillars& pillars) {
    const auto summary_gods = qizheng::four_pillars_ten_gods(pillars);
    if (!summary_gods) {
        return std::unexpected("ten gods view: " + summary_gods.error());
    }
    TenGodsViewModel view;
    view.day_master = pillars.day.stem;
    view.entries.reserve(20);

    const std::array<std::string_view, 4> pos_names{{"年干", "月干", "日干", "时干"}};
    const std::array<HeavenlyStem, 4> stems{{
        pillars.year.stem, pillars.month.stem, pillars.day.stem, pillars.hour.stem}};
    const std::array<qizheng::TenGod, 4> stem_gods{{
        summary_gods->year_stem_god, summary_gods->month_stem_god,
        qizheng::TenGod::BiJian, summary_gods->hour_stem_god}};
    for (std::size_t i = 0; i < 4; ++i) {
        std::string text = std::string(pos_names[i]) + " " +
                           std::string(qizheng::heavenly_stem_name(stems[i])) + "(";
        text += (i == 2) ? "日主)" : (std::string(qizheng::ten_god_name(stem_gods[i])) + ")");
        view.entries.push_back(std::move(text));
    }

    const std::array<std::string_view, 4> bpos_names{{"年支", "月支", "日支", "时支"}};
    const std::array<EarthlyBranch, 4> branches{{
        pillars.year.branch, pillars.month.branch, pillars.day.branch, pillars.hour.branch}};
    const std::array<qizheng::TenGod, 4> b_gods{{
        summary_gods->year_branch_main_god, summary_gods->month_branch_main_god,
        summary_gods->day_branch_main_god, summary_gods->hour_branch_main_god}};
    for (std::size_t i = 0; i < 4; ++i) {
        const auto main_s = qizheng::earthly_branch_main_qi_stem(branches[i]);
        std::string text = std::string(bpos_names[i]) + " " +
                           std::string(qizheng::branch_name(branches[i])) +
                           "藏" + std::string(qizheng::heavenly_stem_name(*main_s)) +
                           "(本气" + std::string(qizheng::ten_god_name(b_gods[i])) + ")";
        view.entries.push_back(std::move(text));
    }

    for (int b = 0; b < 12; ++b) {
        const auto branch = static_cast<EarthlyBranch>(b);
        const auto stems_b = qizheng::earthly_branch_hidden_stems(branch);
        const auto gods_b = qizheng::earthly_branch_hidden_ten_gods(pillars.day.stem, branch);
        if (!gods_b) {
            return std::unexpected("ten gods view: " + gods_b.error());
        }
        std::string text = std::string(qizheng::branch_name(branch)) + "藏";
        for (std::size_t k = 0; k < stems_b.size(); ++k) {
            if (k != 0) text += "、";
            text += qizheng::heavenly_stem_name(stems_b[k]);
            text += "(";
            text += qizheng::ten_god_name((*gods_b)[k]);
            text += ")";
        }
        view.entries.push_back(std::move(text));
    }

    WuXing dm_wx = WuXing::Wood;
    (void)qizheng::heavenly_stem_wuxing(pillars.day.stem, dm_wx);
    view.summary = "十神 · 日主" + std::string(qizheng::heavenly_stem_name(pillars.day.stem)) +
                   "(" + std::string(qizheng::wuxing_name(dm_wx)) + ") · 年月时干 " +
                   std::string(qizheng::ten_god_name(summary_gods->year_stem_god)) + "/" +
                   std::string(qizheng::ten_god_name(summary_gods->month_stem_god)) + "/" +
                   std::string(qizheng::ten_god_name(summary_gods->hour_stem_god));
    for (std::size_t i = 0; i < view.entries.size(); ++i) {
        if (i != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[i];
    }
    return view;
}


std::expected<GanZhiRelationsViewModel, std::string>
make_ganzhi_relations_view_model(const FourPillars& pillars) {
    // 校验四柱干支均为合法六十甲子配对（保证纳音非空且配对有意义）。
    const std::array<qizheng::Pillar, 4> ps{{
        pillars.year, pillars.month, pillars.day, pillars.hour}};
    const std::array<std::string_view, 4> pnames{{"年柱", "月柱", "日柱", "时柱"}};
    const std::array<std::string_view, 4> short_p{{"年", "月", "日", "时"}};
    for (const auto& p : ps) {
        if (!qizheng::sixty_cycle_index(p.stem, p.branch)) {
            return std::unexpected("ganzhi relations view: pillar is not a valid sexagenary pair");
        }
    }

    GanZhiRelationsViewModel view;
    view.entries.reserve(10);
    std::string nayin_summary;
    for (std::size_t i = 0; i < 4; ++i) {
        const std::string ny = qizheng::nayin_name(ps[i].stem, ps[i].branch);
        view.entries.push_back(std::string(pnames[i]) + " " +
                               qizheng::pillar_name(ps[i]) + "纳音 " + ny);
        if (i != 0) nayin_summary += "/";
        nayin_summary += ny;
    }

    for (std::size_t i = 0; i < 4; ++i) {
        for (std::size_t j = i + 1; j < 4; ++j) {
            const auto labels = qizheng::branch_relation_labels(
                ps[i].branch, ps[j].branch);
            std::string text = std::string(short_p[i]) + "支" +
                               std::string(qizheng::branch_name(ps[i].branch)) +
                               "与" + std::string(short_p[j]) + "支" +
                               std::string(qizheng::branch_name(ps[j].branch)) + "：";
            if (labels.empty()) {
                text += "无合冲害刑关系";
            } else {
                for (std::size_t k = 0; k < labels.size(); ++k) {
                    if (k != 0) text += "、";
                    text += labels[k];
                }
            }
            view.entries.push_back(std::move(text));
        }
    }

    view.summary = "干支关系 · 纳音 " + nayin_summary;
    for (std::size_t i = 0; i < view.entries.size(); ++i) {
        if (i != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[i];
    }
    return view;
}


std::expected<StemLongevityViewModel, std::string>
make_stem_longevity_view_model(const FourPillars& pillars, LongLifeRule rule) {
    const auto dm_stages =
        qizheng::four_pillars_day_master_longevity(pillars, pillars.day.stem, rule);
    if (!dm_stages) {
        return std::unexpected("stem longevity view: " + dm_stages.error());
    }
    StemLongevityViewModel view;
    view.rule = rule;
    view.entries.reserve(11);

    const std::array<qizheng::LongLifeStage, 5> keys{{
        qizheng::LongLifeStage::ChangSheng, qizheng::LongLifeStage::LinGuan,
        qizheng::LongLifeStage::DiWang, qizheng::LongLifeStage::Mu,
        qizheng::LongLifeStage::Si}};
    const std::array<std::string_view, 5> key_names{{"长生", "临官", "帝旺", "墓", "死"}};
    for (int s = 0; s < 10; ++s) {
        const auto stem = static_cast<HeavenlyStem>(s);
        std::string text = std::string(qizheng::heavenly_stem_name(stem)) + "：";
        for (std::size_t k = 0; k < keys.size(); ++k) {
            const auto br = qizheng::stem_long_life_stage_branch(stem, keys[k], rule);
            if (!br) {
                return std::unexpected("stem longevity view: stage branch failed");
            }
            if (k != 0) text += " ";
            text += key_names[k] + std::string(qizheng::branch_name(*br));
        }
        view.entries.push_back(std::move(text));
    }

    const std::array<std::string_view, 4> pos_names{{"年", "月", "日", "时"}};
    std::string last_text = "日主" +
                            std::string(qizheng::heavenly_stem_name(pillars.day.stem)) + "坐支 ";
    for (std::size_t i = 0; i < 4; ++i) {
        if (i != 0) last_text += " ";
        last_text += std::string(pos_names[i]) +
                     std::string(qizheng::long_life_stage_name((*dm_stages)[i]));
    }
    view.entries.push_back(std::move(last_text));

    view.summary = "十干十二长生 · " + std::string(qizheng::long_life_rule_name(rule)) +
                   " · 日主" + std::string(qizheng::heavenly_stem_name(pillars.day.stem)) +
                   "坐年/月/日/时支：" +
                   std::string(qizheng::long_life_stage_name((*dm_stages)[0])) + "/" +
                   std::string(qizheng::long_life_stage_name((*dm_stages)[1])) + "/" +
                   std::string(qizheng::long_life_stage_name((*dm_stages)[2])) + "/" +
                   std::string(qizheng::long_life_stage_name((*dm_stages)[3]));
    for (std::size_t i = 0; i < view.entries.size(); ++i) {
        if (i != 0) {
            view.entries_text += " · ";
        }
        view.entries_text += view.entries[i];
    }
    return view;
}


std::expected<SuyaoViewModel, std::string>
make_suyao_view_model(const CivilDateTime& birth_civil,
                      const SuyaoViewOptions& options) {
    int natal = -1;
    int lunar_month = 0;
    int lunar_day = 0;
    std::string natal_source;
    if (options.natal_mansion.has_value()) {
        if (!qizheng::is_valid_suyao_mansion(*options.natal_mansion)) {
            return std::unexpected("suyao view: 指定本命宿索引须在 0..26 之间");
        }
        natal = *options.natal_mansion;
        natal_source = "指定";
    }
    const auto cb = qizheng::suyao_birth_mansion_from_civil(birth_civil);
    if (cb) {
        lunar_month = cb->lunar_month;
        lunar_day = cb->lunar_day;
        if (natal < 0) {
            natal = cb->mansion_index;
            natal_source = "农历生日";
        }
    } else {
        if (natal < 0) {
            return std::unexpected("suyao view: " + cb.error());
        }
        // 已显式指定本命宿时，若农历转换因闰月失败，仍允许计算本命三九（月日信息省略）。
        lunar_month = 0;
        lunar_day = 0;
    }

    const int day_mansion =
        (lunar_month >= 1 && lunar_month <= 12 && lunar_day >= 1 && lunar_day <= 30)
            ? qizheng::suyao_lunar_day_mansion(lunar_month, lunar_day).value_or(natal)
            : natal;
    const auto day_rel = qizheng::suyao_relation_between(natal, day_mansion);
    const auto table = qizheng::suyao_three_nine_table(natal);
    if (!day_rel || !table) {
        return std::unexpected("suyao view: 三九关系计算失败");
    }

    SuyaoViewModel view;
    view.natal_mansion = natal;
    view.natal_mansion_name = std::string(qizheng::suyao_mansion_name(natal));
    view.lunar_month = lunar_month;
    view.lunar_day = lunar_day;
    view.day_mansion = day_mansion;
    view.day_relation = day_rel->relation;

    const std::array<SuyaoRelation, 11> rel_order{{
        SuyaoRelation::Ming, SuyaoRelation::Ye, SuyaoRelation::Tai,
        SuyaoRelation::Rong, SuyaoRelation::Shuai, SuyaoRelation::An,
        SuyaoRelation::Wei, SuyaoRelation::Cheng, SuyaoRelation::Huai,
        SuyaoRelation::You, SuyaoRelation::Qin,
    }};
    view.entries.reserve(rel_order.size());
    for (const SuyaoRelation rel : rel_order) {
        std::string line(qizheng::suyao_relation_name(rel));
        line += "：";
        bool first = true;
        for (const auto& item : *table) {
            if (item.relation != rel) continue;
            if (!first) line += "、";
            first = false;
            line += qizheng::suyao_mansion_name(item.target_mansion);
        }
        view.entries.push_back(std::move(line));
    }

    std::string summary = "宿曜三九 · 本命" + view.natal_mansion_name + "宿(" + natal_source + ")";
    if (lunar_month > 0) {
        summary += "(农历" + std::to_string(lunar_month) + "月" +
                   std::to_string(lunar_day) + "日)";
    }
    summary += " · 值日" + std::string(qizheng::suyao_mansion_name(day_mansion)) +
               "为" + std::string(qizheng::suyao_relation_name(day_rel->relation));
    view.summary = std::move(summary);

    for (std::size_t i = 0; i < view.entries.size(); ++i) {
        if (i != 0) view.entries_text += " · ";
        view.entries_text += view.entries[i];
    }
    return view;
}


std::expected<SunElongationViewModel, std::string>
make_sun_elongation_view_model(const EphemerisProvider& provider, double jd_tdb,
                               const SunElongationViewOptions& options) {
    if (!std::isfinite(jd_tdb) || !std::isfinite(options.half_window_days) ||
        options.half_window_days <= 0.0 || options.half_window_days > 1000.0) {
        return std::unexpected("sun elongation view: 基准时刻或搜索半窗宽非法");
    }
    qizheng::SunElongationOptions domain_opts;
    domain_opts.frame = options.frame;
    const auto ev = qizheng::find_sun_elongation_events(
        provider, options.body, jd_tdb - options.half_window_days,
        jd_tdb + options.half_window_days, domain_opts);
    if (!ev) {
        return std::unexpected("sun elongation view: " + ev.error());
    }

    const auto body_zh = [](Body b) -> std::string {
        switch (b) {
            case Body::Moon: return "月球";
            case Body::Mercury: return "水星";
            case Body::Venus: return "金星";
            case Body::Mars: return "火星";
            case Body::Jupiter: return "木星";
            case Body::Saturn: return "土星";
            case Body::Uranus: return "天王星";
            case Body::Neptune: return "海王星";
            case Body::Pluto: return "冥王星";
            default: return "星体";
        }
    };
    const std::string body_name = body_zh(options.body);
    const std::string frame_name =
        options.frame == SunElongationFrame::EclipticLongitude ? "黄经" : "赤经";

    const auto fmt_utmoment = [](double tdb) -> std::string {
        const auto ut1 = qizheng::ut1_jd_from_tdb(tdb);
        if (!ut1) return {};
        const auto civil = qizheng::civil_from_ut1_jd(*ut1);
        if (!civil) return {};
        char buf[40];
        std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d",
                      civil->year, civil->month, civil->day, civil->hour, civil->minute);
        return std::string(buf);
    };

    SunElongationViewModel view;
    view.entries.reserve(ev->size());
    std::size_t n_sup = 0, n_inf = 0, n_c = 0, n_o = 0;
    for (const auto& e : *ev) {
        const std::string tstr = fmt_utmoment(e.jd_tdb);
        if (tstr.empty()) {
            return std::unexpected("sun elongation view: 时刻 UT1 格式化失败");
        }
        switch (e.kind) {
            case SunElongationEventKind::SuperiorConjunction: ++n_sup; break;
            case SunElongationEventKind::InferiorConjunction: ++n_inf; break;
            case SunElongationEventKind::Conjunction: ++n_c; break;
            case SunElongationEventKind::Opposition: ++n_o; break;
        }
        std::ostringstream line;
        line << std::fixed << std::setprecision(2);
        std::string lbl = qizheng::sun_elongation_event_label(e.body, e.kind);
        if (e.body == Body::Moon) {
            // 月球标签去掉括号内的长说明，保持紧凑一致
            lbl = (e.kind == SunElongationEventKind::Conjunction) ? "朔(合日)" : "望(冲日)";
        }
        line << body_name << " " << lbl << " " << tstr << " UT1"
             << " 经度 " << e.longitude_deg << "°"
             << " 角距 " << e.separation_deg << "°"
             << " 地心距 " << std::setprecision(3) << e.distance_au << " AU";
        view.entries.push_back(line.str());
    }

    std::string summary = "行星合冲 · " + body_name + " " + frame_name +
                          "口径 · ±" + std::to_string(static_cast<int>(options.half_window_days)) +
                          "天 " + std::to_string(ev->size()) + " 次";
    if (options.body == Body::Mercury || options.body == Body::Venus) {
        summary += "(上合" + std::to_string(n_sup) + " 下合" + std::to_string(n_inf) + ")";
    } else if (options.body == Body::Moon) {
        summary += "(朔" + std::to_string(n_c) + " 望" + std::to_string(n_o) + ")";
    } else {
        summary += "(合日" + std::to_string(n_c) + " 冲日" + std::to_string(n_o) + ")";
    }
    view.summary = std::move(summary);
    for (std::size_t i = 0; i < view.entries.size(); ++i) {
        if (i != 0) view.entries_text += " · ";
        view.entries_text += view.entries[i];
    }
    return view;
}


std::expected<PlanetaryPhaseViewModel, std::string>
make_planetary_phase_view_model(const EphemerisProvider& provider, double jd_tdb,
                                const PlanetaryPhaseViewOptions& options) {
    if (!std::isfinite(jd_tdb) || !std::isfinite(options.half_window_days) ||
        options.half_window_days <= 0.0 || options.half_window_days > 500.0) {
        return std::unexpected("planetary phase view: 基准时刻或大距搜索半窗宽非法（须在 (0, 500] 天）");
    }
    if (static_cast<unsigned>(options.measure) > 1u) {
        return std::unexpected("planetary phase view: measure 枚举非法");
    }

    const auto body_zh = [](Body b) -> std::string {
        switch (b) {
            case Body::Moon: return "月";
            case Body::Mercury: return "水";
            case Body::Venus: return "金";
            case Body::Mars: return "火";
            case Body::Jupiter: return "木";
            case Body::Saturn: return "土";
            case Body::Uranus: return "天";
            case Body::Neptune: return "海";
            case Body::Pluto: return "冥";
            default: return "?";
        }
    };
    const auto body_full_zh = [](Body b) -> std::string {
        switch (b) {
            case Body::Moon: return "月亮";
            case Body::Mercury: return "水星";
            case Body::Venus: return "金星";
            default: return "星体";
        }
    };

    PlanetaryPhaseViewModel view;
    const std::array<Body, 9> bodies{{
        Body::Moon, Body::Mercury, Body::Venus, Body::Mars, Body::Jupiter,
        Body::Saturn, Body::Uranus, Body::Neptune, Body::Pluto,
    }};
    view.entries.reserve(9);
    std::string east_west_summary;
    for (Body b : bodies) {
        const auto st = qizheng::planetary_phase_at(provider, b, jd_tdb);
        if (!st) return std::unexpected("planetary phase view: " + st.error());
        std::ostringstream line;
        line << body_zh(b) << "：" << "黄经距角 "
             << std::showpos << std::fixed << std::setprecision(2) << st->longitude_elongation_deg
             << std::noshowpos << "° 角距 " << st->angular_separation_deg << "°"
             << " 相位角 " << std::setprecision(1) << st->phase_angle_deg << "°"
             << " 照亮 " << std::setprecision(1) << (st->illuminated_fraction * 100.0) << "%"
             << " 视径 " << std::setprecision(2) << st->apparent_diameter_arcsec << "角秒"
             << " 地心距 " << std::setprecision(3) << st->distance_au << "AU";
        view.entries.push_back(line.str());
    }

    // 大距搜索（水星与金星分别搜索后合并排序）
    qizheng::GreatestElongationOptions ge_opts;
    ge_opts.measure = options.measure;
    const double lo = jd_tdb - options.half_window_days, hi = jd_tdb + options.half_window_days;
    const auto merc_ge = qizheng::find_greatest_elongation_events(provider, Body::Mercury, lo, hi, ge_opts);
    if (!merc_ge) return std::unexpected("planetary phase view: " + merc_ge.error());
    const auto ven_ge = qizheng::find_greatest_elongation_events(provider, Body::Venus, lo, hi, ge_opts);
    if (!ven_ge) return std::unexpected("planetary phase view: " + ven_ge.error());

    std::vector<qizheng::GreatestElongationEvent> merged = *merc_ge;
    merged.insert(merged.end(), ven_ge->begin(), ven_ge->end());
    std::sort(merged.begin(), merged.end(),
              [](const qizheng::GreatestElongationEvent& a, const qizheng::GreatestElongationEvent& b) {
                  return a.jd_tdb < b.jd_tdb;
              });

    const auto ut1_str = [](double tdb) -> std::string {
        const auto ut1 = qizheng::ut1_jd_from_tdb(tdb);
        if (!ut1) return {};
        const auto civil = qizheng::civil_from_ut1_jd(*ut1);
        if (!civil) return {};
        char buf[40];
        std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d",
                      civil->year, civil->month, civil->day, civil->hour, civil->minute);
        return std::string(buf);
    };

    const std::string measure_name =
        options.measure == ElongationMeasure::LongitudeDifference ? "黄经距角" : "球面角距";
    view.elongation_events.reserve(merged.size());
    std::size_t n_east = 0, n_west = 0;
    for (const auto& e : merged) {
        if (e.kind == qizheng::GreatestElongationKind::Eastern) ++n_east;
        else ++n_west;
        const std::string ts = ut1_str(e.jd_tdb);
        if (ts.empty()) return std::unexpected("planetary phase view: 大距时刻 UT1 格式化失败");
        std::ostringstream line;
        line << body_full_zh(e.body) << " " << qizheng::greatest_elongation_kind_name(e.kind)
             << " " << ts << " UT1"
             << " 黄经距角 " << std::showpos << std::fixed << std::setprecision(2)
             << e.longitude_elongation_deg << std::noshowpos << "°"
             << " 角距 " << e.angular_separation_deg << "°"
             << " 照亮 " << std::setprecision(1) << (e.illuminated_fraction * 100.0) << "%"
             << " 视径 " << std::setprecision(2) << e.apparent_diameter_arcsec << "角秒";
        view.elongation_events.push_back(line.str());
    }
    for (std::size_t i = 0; i < view.entries.size(); ++i) {
        if (i != 0) view.entries_text += " · ";
        view.entries_text += view.entries[i];
    }
    for (std::size_t i = 0; i < view.elongation_events.size(); ++i) {
        if (i != 0) view.elongation_events_text += " · ";
        view.elongation_events_text += view.elongation_events[i];
    }

    view.elongation_summary = "内行星大距 · " + measure_name + "口径 · ±" +
        std::to_string(static_cast<int>(options.half_window_days)) + "天 共 " +
        std::to_string(merged.size()) + " 次(东大距" + std::to_string(n_east) +
        " 西大距" + std::to_string(n_west) + ")";

    const auto short_elong = [](const std::string& full) -> std::string {
        const auto pos = full.find(" 角距");
        return pos == std::string::npos ? full : full.substr(0, pos);
    };
    view.summary = "行星圆面相位 · 9星瞬时状态 · " + view.elongation_summary +
                   " · " + short_elong(view.entries[1]);
    return view;
}


std::expected<ZipingShenshaViewModel, std::string>
make_ziping_shensha_view_model(const FourPillars& pillars,
                               const ZipingShenshaViewOptions& options) {
    const auto r = qizheng::ziping_shensha_report(pillars, options.shensha);
    if (!r) return std::unexpected("ziping shensha view: " + r.error());

    const auto br_str = [](EarthlyBranch b) -> std::string {
        return std::string(qizheng::branch_name(b));
    };
    const auto st_str = [](HeavenlyStem s) -> std::string {
        return std::string(qizheng::heavenly_stem_name(s));
    };
    const auto targets_str = [](const BranchTargets& t) {
        std::string s;
        for (std::size_t i = 0; i < t.count; ++i) {
            if (i) s += "、";
            s += qizheng::branch_name(t.branches[i]);
        }
        return s;
    };

    const std::string ref_tag = options.shensha.sanhe_ref_by_day_branch ? "日支起" : "年支起";
    ZipingShenshaViewModel v;
    v.entries.reserve(16);
    auto push_branch = [&](const std::string& label, const std::string& target, unsigned mask) {
        v.entries.push_back(label + "：" + target + "（命中：" + qizheng::shensha_hit_labels(mask) + "）");
    };
    push_branch("年干天乙", targets_str(r->year_tian_yi_targets), r->year_tian_yi_hits);
    push_branch("日干天乙", targets_str(r->day_tian_yi_targets), r->day_tian_yi_hits);
    push_branch("文昌(日干)", br_str(r->wenchang), r->wenchang_hits);
    push_branch("禄神(日干)", br_str(r->lu_shen), r->lu_shen_hits);
    push_branch(r->tiande.is_stem ? "天德(月支查干)" : "天德(月支查支)",
                r->tiande.is_stem ? st_str(r->tiande.stem) : br_str(r->tiande.branch), r->tiande_hits);
    push_branch("月德(月支查干)", st_str(r->yuede), r->yuede_hits);
    push_branch("驿马(" + ref_tag + ")", br_str(r->yima), r->yima_hits);
    push_branch("咸池(" + ref_tag + ")", br_str(r->xianchi), r->xianchi_hits);
    push_branch("华盖(" + ref_tag + ")", br_str(r->huagai), r->huagai_hits);
    push_branch("将星(" + ref_tag + ")", br_str(r->jiangxing), r->jiangxing_hits);
    push_branch("劫煞(" + ref_tag + ")", br_str(r->jiesha), r->jiesha_hits);
    push_branch("亡神(" + ref_tag + ")", br_str(r->wangshen), r->wangshen_hits);
    push_branch("红鸾(年支)", br_str(r->hongluan), r->hongluan_hits);
    push_branch("天喜(年支)", br_str(r->tianxi), r->tianxi_hits);
    push_branch("孤辰(年支)", br_str(r->guchen), r->guchen_hits);
    push_branch("寡宿(年支)", br_str(r->guasu), r->guasu_hits);

    const std::string ty_mode = options.shensha.tian_yi_mode == TianYiDayNight::Both
                                    ? "昼夜通查"
                                    : (options.shensha.tian_yi_mode == TianYiDayNight::Day ? "昼贵" : "夜贵");
    v.summary = "子平神煞 · 三合" + ref_tag + " · 天乙" + ty_mode +
                " · 日干天乙" + targets_str(r->day_tian_yi_targets) +
                "命中" + qizheng::shensha_hit_labels(r->day_tian_yi_hits) +
                " · 月德" + st_str(r->yuede) + "命中" + qizheng::shensha_hit_labels(r->yuede_hits);
    for (std::size_t i = 0; i < v.entries.size(); ++i) {
        if (i != 0) v.entries_text += " · ";
        v.entries_text += v.entries[i];
    }
    return v;
}


std::expected<StemRootsExposureViewModel, std::string>
make_stem_roots_exposure_view_model(const FourPillars& pillars) {
    const auto r = qizheng::four_pillars_roots_and_exposure(pillars);
    if (!r) return std::unexpected("stem roots view: " + r.error());

    const std::array<const char*, 4> slot_names{{"年", "月", "日", "时"}};
    const auto br_name = [](EarthlyBranch b) -> std::string {
        return std::string(qizheng::branch_name(b));
    };
    const auto st_name = [](HeavenlyStem s) -> std::string {
        return std::string(qizheng::heavenly_stem_name(s));
    };
    const auto join_stems = [](const std::vector<HeavenlyStem>& v) {
        std::string s;
        for (std::size_t i = 0; i < v.size(); ++i) {
            if (i) s += "、";
            s += qizheng::heavenly_stem_name(v[i]);
        }
        return s;
    };

    // 精确/本气/同五行命中柱位的紧凑列表（带上提供根的藏干说明，如 辰(藏乙)）
    const auto mask_branches = [&](const qizheng::PillarStemRoots& sr, int kind) {
        std::string s;
        for (std::size_t b = 0; b < 4; ++b) {
            unsigned flag = 0;
            if (kind == 0) flag = sr.in_branches[b].exact_stem_root ? 1u : 0u;
            else if (kind == 1) flag = sr.in_branches[b].main_qi_root ? 1u : 0u;
            else flag = sr.in_branches[b].same_wuxing_root ? 1u : 0u;
            if (!flag) continue;
            if (!s.empty()) s += "、";
            s += slot_names[b];
            s += br_name(sr.in_branches[b].branch);
            if (kind != 0) {
                s += "(藏";
                s += join_stems(sr.in_branches[b].matching_hidden_stems);
                s += ")";
            }
        }
        return s.empty() ? std::string("无") : s;
    };

    StemRootsExposureViewModel v;
    v.entries.reserve(8);
    for (std::size_t s = 0; s < 4; ++s) {
        const auto& sr = r->stems[s];
        std::string line = std::string(slot_names[s]) + "干" + st_name(sr.stem) + "通根";
        line += " 本干[" + mask_branches(sr, 0) + "]";
        line += " 本气[" + mask_branches(sr, 1) + "]";
        line += " 同五行[" + mask_branches(sr, 2) + "]";
        v.entries.push_back(std::move(line));
    }
    for (std::size_t b = 0; b < 4; ++b) {
        const auto& be = r->branches[b];
        std::string line = std::string(slot_names[b]) + "支" + br_name(be.branch) + "藏干：";
        for (std::size_t j = 0; j < be.items.size(); ++j) {
            const auto& it = be.items[j];
            if (j != 0) line += "、";
            line += st_name(it.stem) + "(";
            if (it.is_main_qi) line += "本气·";
            line += qizheng::ten_god_name(it.ten_god);
            if (it.exposed) {
                // 透出柱位列表
                std::string cols;
                for (std::size_t t = 0; t < 4; ++t) {
                    if (it.exposed_mask & (1u << t)) {
                        if (!cols.empty()) cols += "、";
                        cols += slot_names[t];
                    }
                }
                line += " 透" + cols;
            } else {
                line += " 不透";
            }
            line += ")";
        }
        v.entries.push_back(std::move(line));
    }

    const auto& dm_sr = r->stems[2];  // 日主自身的四支通根
    const auto mask_to_names = [&](unsigned m) {
        std::string s;
        for (std::size_t b = 0; b < 4; ++b) {
            if (m & (1u << b)) {
                if (!s.empty()) s += "、";
                s += slot_names[b];
            }
        }
        return s.empty() ? std::string("无") : s;
    };
    // 月令（月支）本气藏干透出摘要
    const auto& month_main = r->branches[1].items.front();
    std::string mq_exposed = month_main.exposed ? "透" : "未透";
    v.summary = "通根透出 · 日主" + st_name(r->day_master) + "本干根[" + mask_to_names(dm_sr.exact_root_mask) +
                "] 同五行根[" + mask_to_names(dm_sr.same_wuxing_root_mask) + "] · 月令" +
                br_name(r->branches[1].branch) + "本气" + st_name(month_main.stem) +
                "(" + std::string(qizheng::ten_god_name(month_main.ten_god)) + ")" + mq_exposed;

    for (std::size_t i = 0; i < v.entries.size(); ++i) {
        if (i != 0) v.entries_text += " · ";
        v.entries_text += v.entries[i];
    }
    return v;
}

}  // namespace qizheng::app
