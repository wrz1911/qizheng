#include "qizheng/star_pattern.hpp"

#include "qizheng/shensha.hpp"

#include "goodstar_life_ruler.inc"
#include "mansion_internal.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <optional>
#include <utility>
#include <vector>

namespace qizheng {
namespace {

[[nodiscard]] const ChartBodyPosition* find_body(
    const Chart& chart, ChartBody body) noexcept {
    for (const ChartBodyPosition& position : chart.bodies) {
        if (position.body == body) {
            return &position;
        }
    }
    return nullptr;
}

[[nodiscard]] bool body_is_in(
    ChartBody body, std::initializer_list<ChartBody> members) noexcept {
    for (const ChartBody member : members) {
        if (member == body) {
            return true;
        }
    }
    return false;
}

/// 连珠类星格按黄道顺序比较星曜位置。紫气没有实测黄经，按授时历宿度
/// 尺上的宿与入宿度加上该宿在日期的黄经起点还原为排序用黄经。
[[nodiscard]] std::optional<double> ordering_longitude(
    const Chart& chart, const ChartBodyPosition& position) {
    if (position.ecliptic_longitude_deg) {
        return *position.ecliptic_longitude_deg;
    }
    if (position.body != ChartBody::ZiQi) {
        return std::nullopt;
    }
    const auto starts = mansion_start_longitudes_deg(
        chart.request.jd_tdb, chart.request.options.mansion);
    if (!starts) {
        return std::nullopt;
    }
    double longitude =
        (*starts)[static_cast<std::size_t>(position.mansion.mansion)] +
        position.mansion.degree;
    longitude = std::fmod(longitude, 360.0);
    if (longitude < 0.0) {
        longitude += 360.0;
    }
    return longitude;
}

/// 给定星曜组是否在全部可用星曜的黄道顺序中连续出现（可跨 360°）。
/// 与 Java 特殊格相同：只比较七政与四余；缺失排序位置的星曜不参与。
[[nodiscard]] bool bodies_form_contiguous_block(
    const Chart& chart, std::initializer_list<ChartBody> members) {
    if (members.size() == 0 || members.size() > chart.bodies.size()) {
        return false;
    }
    std::vector<std::pair<double, ChartBody>> ordered;
    ordered.reserve(chart.bodies.size());
    for (const ChartBodyPosition& position : chart.bodies) {
        const auto longitude = ordering_longitude(chart, position);
        if (longitude) {
            ordered.emplace_back(*longitude, position.body);
        }
    }
    if (ordered.size() < members.size()) {
        return false;
    }
    for (const ChartBody member : members) {
        bool present = false;
        for (const auto& entry : ordered) {
            if (entry.second == member) {
                present = true;
                break;
            }
        }
        if (!present) {
            return false;
        }
    }
    std::stable_sort(ordered.begin(), ordered.end(),
                     [](const auto& left, const auto& right) {
                         return left.first < right.first;
                     });
    for (std::size_t start = 0; start < ordered.size(); ++start) {
        bool contiguous = true;
        for (std::size_t offset = 0; offset < members.size(); ++offset) {
            const ChartBody body =
                ordered[(start + offset) % ordered.size()].second;
            if (!body_is_in(body, members)) {
                contiguous = false;
                break;
            }
        }
        if (contiguous) {
            return true;
        }
    }
    return false;
}

/// 领星（日或月）之后是否紧接着给定星曜组的完整连续块。
/// 用于“五星随日/随月”的 Java 特殊块意图判定。
[[nodiscard]] bool bodies_form_leading_block(
    const Chart& chart, ChartBody leader,
    std::initializer_list<ChartBody> followers) {
    if (followers.size() == 0) {
        return false;
    }
    std::vector<std::pair<double, ChartBody>> ordered;
    ordered.reserve(chart.bodies.size());
    for (const ChartBodyPosition& position : chart.bodies) {
        const auto longitude = ordering_longitude(chart, position);
        if (longitude) {
            ordered.emplace_back(*longitude, position.body);
        }
    }
    if (ordered.size() < followers.size() + 1) {
        return false;
    }
    for (const ChartBody follower : followers) {
        bool present = false;
        for (const auto& entry : ordered) {
            if (entry.second == follower) {
                present = true;
                break;
            }
        }
        if (!present) {
            return false;
        }
    }
    std::stable_sort(ordered.begin(), ordered.end(),
                     [](const auto& left, const auto& right) {
                         return left.first < right.first;
                     });
    std::size_t leader_index = ordered.size();
    for (std::size_t index = 0; index < ordered.size(); ++index) {
        if (ordered[index].second == leader) {
            leader_index = index;
            break;
        }
    }
    if (leader_index == ordered.size()) {
        return false;
    }
    for (std::size_t offset = 1; offset <= followers.size(); ++offset) {
        const ChartBody body =
            ordered[(leader_index + offset) % ordered.size()].second;
        if (!body_is_in(body, followers)) {
            return false;
        }
    }
    return true;
}

[[nodiscard]] bool in_palace(
    const Chart& chart, ChartBody body,
    std::initializer_list<EarthlyBranch> palaces) noexcept {
    const ChartBodyPosition* position = find_body(chart, body);
    if (position == nullptr) {
        return false;
    }
    for (const EarthlyBranch palace : palaces) {
        if (position->palace == palace) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] bool in_mansion(
    const Chart& chart, ChartBody body,
    std::initializer_list<Mansion> mansions) noexcept {
    const ChartBodyPosition* position = find_body(chart, body);
    if (position == nullptr) {
        return false;
    }
    for (const Mansion mansion : mansions) {
        if (position->mansion.mansion == mansion) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] bool in_house(const Chart& chart, ChartBody body,
                            House house) noexcept {
    const ChartBodyPosition* position = find_body(chart, body);
    return position != nullptr && position->house == house;
}

[[nodiscard]] bool together(const Chart& chart, ChartBody first,
                            ChartBody second) noexcept {
    const ChartBodyPosition* left = find_body(chart, first);
    const ChartBodyPosition* right = find_body(chart, second);
    return left != nullptr && right != nullptr &&
           left->palace == right->palace;
}

[[nodiscard]] bool month_in(
    const StarPatternContext& context,
    std::initializer_list<EarthlyBranch> branches) noexcept {
    if (!context.month_branch) {
        return false;
    }
    for (const EarthlyBranch branch : branches) {
        if (*context.month_branch == branch) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] bool day_is(const StarPatternContext& context,
                          bool day_birth) noexcept {
    return context.day_birth.has_value() &&
           *context.day_birth == day_birth;
}

/// 日、月是否分居目标宫支两侧 `offset` 个宫位（顺序不限）。
/// `offset=4` 为三合拱宫，`offset=1` 为相邻夹宫。
[[nodiscard]] bool sun_moon_straddle_palace(
    const Chart& chart, EarthlyBranch target, int offset) noexcept {
    const ChartBodyPosition* sun = find_body(chart, ChartBody::Sun);
    const ChartBodyPosition* moon = find_body(chart, ChartBody::Moon);
    if (sun == nullptr || moon == nullptr || offset <= 0) {
        return false;
    }
    const int count = static_cast<int>(kEarthlyBranchCount);
    const int target_index = static_cast<int>(target);
    const int plus = (target_index + offset) % count;
    const int minus = (target_index - offset + count) % count;
    const int sun_index = static_cast<int>(sun->palace);
    const int moon_index = static_cast<int>(moon->palace);
    return (sun_index == plus && moon_index == minus) ||
           (sun_index == minus && moon_index == plus);
}

[[nodiscard]] std::optional<double> moon_elongation_deg(
    const Chart& chart) noexcept {
    const ChartBodyPosition* sun =
        find_body(chart, ChartBody::Sun);
    const ChartBodyPosition* moon =
        find_body(chart, ChartBody::Moon);
    if (sun == nullptr || moon == nullptr ||
        !sun->ecliptic_longitude_deg ||
        !moon->ecliptic_longitude_deg) {
        return std::nullopt;
    }
    double elongation =
        std::fmod(*moon->ecliptic_longitude_deg -
                      *sun->ecliptic_longitude_deg,
                  360.0);
    if (elongation < 0.0) {
        elongation += 360.0;
    }
    return elongation;
}

[[nodiscard]] bool moon_between_quarters(
    const Chart& chart) noexcept {
    const auto elongation = moon_elongation_deg(chart);
    return elongation && *elongation > 90.0 && *elongation < 270.0;
}

/// 朔望月前近合朔窗口的项目近似：日月黄经差 ≤ 60° 或 ≥ 300°，
/// 约相当于农历二十六日至次月初五，用于晦朔类星格。
[[nodiscard]] bool moon_in_new_moon_window(
    const Chart& chart) noexcept {
    const auto elongation = moon_elongation_deg(chart);
    return elongation && (*elongation <= 60.0 || *elongation >= 300.0);
}

/// “两岐”边界容差：距最近宫界或宿界不足 1° 即视为坐歧。
inline constexpr double kTwoForkBoundaryDeg = 1.0;

[[nodiscard]] double cyclic_distance_deg(double left,
                                        double right) noexcept {
    double difference = std::fmod(std::fabs(left - right), 360.0);
    if (difference > 180.0) {
        difference = 360.0 - difference;
    }
    return difference;
}

[[nodiscard]] bool life_near_palace_edge(
    const LifePoint& life) noexcept {
    if (!std::isfinite(life.ruler_position_deg) ||
        life.ruler_position_deg < 0.0 ||
        life.ruler_position_deg >= 360.0) {
        return false;
    }
    for (const auto& palace : detail::kShoushiPalaces) {
        const auto index = static_cast<std::size_t>(palace.mansion);
        const double edge =
            detail::kLifeRulerStartDeg[index] +
            palace.degree_du * detail::kDegreesPerAncientDegree;
        if (cyclic_distance_deg(life.ruler_position_deg, edge) <
            kTwoForkBoundaryDeg) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] bool life_near_mansion_edge(
    const LifePoint& life) noexcept {
    if (!std::isfinite(life.ruler_position_deg) ||
        life.ruler_position_deg < 0.0 ||
        life.ruler_position_deg >= 360.0) {
        return false;
    }
    for (const double edge : detail::kLifeRulerStartDeg) {
        if (cyclic_distance_deg(life.ruler_position_deg, edge) <
            kTwoForkBoundaryDeg) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] std::optional<double> self_ecliptic_position_x(
    const SelfPoint& self) noexcept {
    if (static_cast<std::size_t>(self.position.mansion) >=
            kMansionCount ||
        !std::isfinite(self.position.degree) ||
        self.position.degree < 0.0 ||
        self.position.degree >= 360.0) {
        return std::nullopt;
    }
    return detail::normalize_degrees(
        detail::shoushi_mansion_start_from_ji_deg(
            self.position.mansion) +
        self.position.degree);
}

[[nodiscard]] bool self_near_palace_edge(
    const SelfPoint& self) noexcept {
    const auto position = self_ecliptic_position_x(self);
    if (!position) {
        return false;
    }
    for (const auto& palace : detail::kShoushiPalaces) {
        const double edge =
            detail::shoushi_mansion_start_from_ji_deg(
                palace.mansion) +
            palace.degree_du * detail::kDegreesPerAncientDegree;
        if (cyclic_distance_deg(*position, edge) <
            kTwoForkBoundaryDeg) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] bool self_near_mansion_edge(
    const SelfPoint& self) noexcept {
    const auto position = self_ecliptic_position_x(self);
    if (!position) {
        return false;
    }
    for (std::size_t index = 0; index < kMansionCount; ++index) {
        const double edge =
            detail::shoushi_mansion_start_from_ji_deg(
                static_cast<Mansion>(index));
        if (cyclic_distance_deg(*position, edge) <
            kTwoForkBoundaryDeg) {
            return true;
        }
    }
    return false;
}

/// 失垣、失躔所用的克制星：日月按既有“日月失垣/日月失殿”口径互换光体，
/// 五曜按五行相克取克星；四余不参与本参数化条目的宫主判定。
[[nodiscard]] std::optional<ChartBody> overcoming_body(
    ChartBody body) noexcept {
    switch (body) {
        case ChartBody::Sun:
            return ChartBody::Moon;
        case ChartBody::Moon:
            return ChartBody::Sun;
        case ChartBody::Mercury:
            return ChartBody::Saturn;
        case ChartBody::Venus:
            return ChartBody::Mars;
        case ChartBody::Mars:
            return ChartBody::Mercury;
        case ChartBody::Jupiter:
            return ChartBody::Venus;
        case ChartBody::Saturn:
            return ChartBody::Jupiter;
        default:
            return std::nullopt;
    }
}

[[nodiscard]] bool body_alone_in_palace(
    const Chart& chart, ChartBody body) noexcept {
    const ChartBodyPosition* target = find_body(chart, body);
    if (target == nullptr) {
        return false;
    }
    for (const ChartBodyPosition& position : chart.bodies) {
        if (position.body != body &&
            position.palace == target->palace) {
            return false;
        }
    }
    return true;
}

[[nodiscard]] std::optional<ShenshaResult> shensha_for_context(
    const StarPatternContext& context) {
    if (!context.year_stem || !context.year_branch) {
        return std::nullopt;
    }
    auto result = shensha(ShenshaInput{
        *context.year_stem, *context.year_branch,
        context.month_branch.value_or(EarthlyBranch::Zi),
        context.hour_branch.value_or(EarthlyBranch::Zi)});
    if (!result) {
        return std::nullopt;
    }
    return *result;
}

[[nodiscard]] std::optional<EarthlyBranch> shensha_branch_of(
    const ShenshaResult& result, std::string_view id) noexcept {
    for (const ShenshaTableEntry& table : result.tables) {
        if (table.id == id) {
            return table.value.branch();
        }
    }
    return std::nullopt;
}

[[nodiscard]] StarPatternNature
nature_for(std::string_view name) noexcept {
    // 依 GoodStar styles.json 来源篇名标注：合格篇为吉，忌格/愚格篇为忌；
    // 仅从赋文、通微赋等篇名无法确定者保持未分类。
    constexpr std::array<std::string_view, 58> auspicious = {
        "七政入垣", "出干入巽", "四余独步", "土日合照",
        "土荧相会", "太白居垣", "岁星居垣", "日东月西",
        "日到日躔", "日南月北", "日居日位", "日月升殿",
        "日月居垣", "月入月垣", "月升月殿", "水土朝北",
        "水土相会", "罗计中分", "荧惑居垣", "身居福地",
        "辰星居垣", "镇星居垣", "风雷鼓舞",
        "勾陈镇殿", "朱雀衔符", "玄武持旗", "白虎从驾",
        "青龙扶砚", "天地开明", "山泽通气", "身居闲极",
        "土金坚实", "木火文明", "火土高强",
        "土罗相会", "火月同宵", "金水相涵",
        "金助月华", "阴阳得地", "君臣庆会",
        "五曜连珠", "木月清贵", "出干入坤", "戴天履地",
        "火金侍月", "金计同垣", "水涵蟾魄", "祥云捧月",
        "众曜拱南", "日月并明", "群星朝北", "金水从阳",
        "五曜环阳", "四余捧月", "文武两班", "罗月交辉",
        "五星随月", "五曜随阳",
    };
    constexpr std::array<std::string_view, 47> inauspicious = {
        "土在木宫", "土居水地", "孛犯太阳", "日居月位",
        "日躔月度", "日陷奴宫", "月到日宫", "月躔日宿",
        "木入土室", "木入金乡", "水乘火位", "水居土室",
        "火到金乡", "火居水地", "炁日同宫", "罗犯太阳",
        "计犯太阳", "金乘火位", "金在木宫", "风雷相博",
        "土计掩月", "木蔽阳光", "火罗犯日",
        "土水相激", "木土相克", "水火相刑", "火金交战",
        "火孛共战", "日北月南", "日西月东", "日月失所",
        "孛罗交战", "计孛交战", "寒月单行",
        "土孛混杂", "山泽沉埋", "金罗同克",
        "刃临妻位", "天狗临儿", "福宫坐刃",
        "地雌战室", "雄破禄宫", "孤阳无辅", "水火相射",
        "日月失垣", "日月失殿", "阴阳俱晦",
    };
    for (const auto item : auspicious) {
        if (item == name) {
            return StarPatternNature::Auspicious;
        }
    }
    for (const auto item : inauspicious) {
        if (item == name) {
            return StarPatternNature::Inauspicious;
        }
    }
    return StarPatternNature::Unclassified;
}

/// GoodStar 参数化条目“日月拱某宫、日月夹某宫”的十二人事宫展开。
/// 名称取《张果星宗五·日月合格/日月忌格》的条目名；分类按所在篇名。
struct SunMoonHouseTarget {
    House house;
    std::string_view arch_name;
    std::string_view flank_name;
    StarPatternNature nature;
};

constexpr std::array<SunMoonHouseTarget, 12> kSunMoonHouseTargets = {{
    {House::Life, "日月拱命", "日月夹命", StarPatternNature::Auspicious},
    {House::Wealth, "日月拱财", "日月夹财", StarPatternNature::Auspicious},
    {House::Property, "日月拱田", "日月夹田", StarPatternNature::Auspicious},
    {House::Career, "日月拱官", "日月夹官", StarPatternNature::Auspicious},
    {House::Fortune, "日月拱福", "日月夹福", StarPatternNature::Auspicious},
    {House::Spouse, "日月拱妻", "日月夹妻", StarPatternNature::Auspicious},
    {House::Children, "日月拱嗣", "日月夹嗣", StarPatternNature::Auspicious},
    {House::Servants, "日月拱奴仆", "日月夹奴仆",
     StarPatternNature::Inauspicious},
    {House::Health, "日月拱疾厄", "日月夹疾厄",
     StarPatternNature::Inauspicious},
    {House::Travel, "日月拱迁移", "日月夹迁移",
     StarPatternNature::Inauspicious},
    {House::Siblings, "日月拱兄弟", "日月夹兄弟",
     StarPatternNature::Inauspicious},
    {House::Appearance, "日月拱相貌", "日月夹相貌",
     StarPatternNature::Inauspicious},
}};

/// GoodStar 参数化第一组的“某星/某主”变体。
/// 目标取该宫宫主星当前所在宫；正式七宫按原典用“命主/财星/田主/官星/
/// 福星/妻主/嗣星”，忌格五宫沿用 Java 短名“奴星/疾星/迁星/兄星/相星”。
struct SunMoonStarTarget {
    House house;
    std::string_view arch_name;
    std::string_view flank_name;
    StarPatternNature nature;
};

constexpr std::array<SunMoonStarTarget, 12> kSunMoonStarTargets = {{
    {House::Life, "日月拱命主", "日月夹命主",
     StarPatternNature::Auspicious},
    {House::Wealth, "日月拱财星", "日月夹财星",
     StarPatternNature::Auspicious},
    {House::Property, "日月拱田主", "日月夹田主",
     StarPatternNature::Auspicious},
    {House::Career, "日月拱官星", "日月夹官星",
     StarPatternNature::Auspicious},
    {House::Fortune, "日月拱福星", "日月夹福星",
     StarPatternNature::Auspicious},
    {House::Spouse, "日月拱妻主", "日月夹妻主",
     StarPatternNature::Auspicious},
    {House::Children, "日月拱嗣星", "日月夹嗣星",
     StarPatternNature::Auspicious},
    {House::Servants, "日月拱奴星", "日月夹奴星",
     StarPatternNature::Inauspicious},
    {House::Health, "日月拱疾星", "日月夹疾星",
     StarPatternNature::Inauspicious},
    {House::Travel, "日月拱迁星", "日月夹迁星",
     StarPatternNature::Inauspicious},
    {House::Siblings, "日月拱兄星", "日月夹兄星",
     StarPatternNature::Inauspicious},
    {House::Appearance, "日月拱相星", "日月夹相星",
     StarPatternNature::Inauspicious},
}};

/// 日月拱夹神煞条目对上下文的依赖。
enum class SunMoonShenshaNeed : std::uint8_t {
    Year,
    Month,
    MonthHour,
    YearDay,
};

/// GoodStar 参数化条目“日月拱某神煞、日月夹某神煞”的逐神煞展开。
/// 名称取 Java 逐项名称；正例 9 项、忌例 15 项，各分拱、夹。
/// “紫微”取天厄表的别名，“贵人”昼取天乙、夜取玉堂。
struct SunMoonShenshaTarget {
    std::string_view day_table_id;
    std::string_view night_table_id;
    std::string_view arch_name;
    std::string_view flank_name;
    StarPatternNature nature;
    SunMoonShenshaNeed need;
};

constexpr std::array<SunMoonShenshaTarget, 24>
    kSunMoonShenshaTargets = {{
        {"tiane", "tiane", "日月拱紫微", "日月夹紫微",
         StarPatternNature::Auspicious, SunMoonShenshaNeed::Year},
        {"luxun", "luxun", "日月拱禄勋", "日月夹禄勋",
         StarPatternNature::Auspicious, SunMoonShenshaNeed::Year},
        {"yima", "yima", "日月拱驿马", "日月夹驿马",
         StarPatternNature::Auspicious, SunMoonShenshaNeed::Year},
        {"suijia", "suijia", "日月拱岁驾", "日月夹岁驾",
         StarPatternNature::Auspicious, SunMoonShenshaNeed::Year},
        {"suidian", "suidian", "日月拱岁殿", "日月夹岁殿",
         StarPatternNature::Auspicious, SunMoonShenshaNeed::Year},
        {"doushao", "doushao", "日月拱斗杓", "日月夹斗杓",
         StarPatternNature::Auspicious, SunMoonShenshaNeed::MonthHour},
        {"tangfu", "tangfu", "日月拱唐符", "日月夹唐符",
         StarPatternNature::Auspicious, SunMoonShenshaNeed::Year},
        {"guoyin", "guoyin", "日月拱国印", "日月夹国印",
         StarPatternNature::Auspicious, SunMoonShenshaNeed::Year},
        {"tianyi", "yutang", "日月拱贵人", "日月夹贵人",
         StarPatternNature::Auspicious, SunMoonShenshaNeed::YearDay},
        {"yangren", "yangren", "日月拱刃", "日月夹刃",
         StarPatternNature::Inauspicious, SunMoonShenshaNeed::Year},
        {"tianxiong", "tianxiong", "日月拱天雄", "日月夹天雄",
         StarPatternNature::Inauspicious, SunMoonShenshaNeed::Year},
        {"desha", "desha", "日月拱的杀", "日月夹的杀",
         StarPatternNature::Inauspicious, SunMoonShenshaNeed::Year},
        {"jiesha", "jiesha", "日月拱劫杀", "日月夹劫杀",
         StarPatternNature::Inauspicious, SunMoonShenshaNeed::Year},
        {"feilian", "feilian", "日月拱飞廉", "日月夹飞廉",
         StarPatternNature::Inauspicious, SunMoonShenshaNeed::Year},
        {"jianfeng", "jianfeng", "日月拱剑锋", "日月夹剑锋",
         StarPatternNature::Inauspicious, SunMoonShenshaNeed::Year},
        {"dahao", "dahao", "日月拱大耗", "日月夹大耗",
         StarPatternNature::Inauspicious, SunMoonShenshaNeed::Year},
        {"tianhao", "tianhao", "日月拱天耗", "日月夹天耗",
         StarPatternNature::Inauspicious, SunMoonShenshaNeed::Month},
        {"dihao", "dihao", "日月拱地耗", "日月夹地耗",
         StarPatternNature::Inauspicious, SunMoonShenshaNeed::Month},
        {"sifu", "sifu", "日月拱死符", "日月夹死符",
         StarPatternNature::Inauspicious, SunMoonShenshaNeed::Year},
        {"bingfu", "bingfu", "日月拱病符", "日月夹病符",
         StarPatternNature::Inauspicious, SunMoonShenshaNeed::Year},
        {"guchen", "guchen", "日月拱孤辰", "日月夹孤辰",
         StarPatternNature::Inauspicious, SunMoonShenshaNeed::Year},
        {"guaxiu", "guaxiu", "日月拱寡宿", "日月夹寡宿",
         StarPatternNature::Inauspicious, SunMoonShenshaNeed::Year},
        {"sanxing", "sanxing", "日月拱三刑", "日月夹三刑",
         StarPatternNature::Inauspicious, SunMoonShenshaNeed::Year},
        {"liuhai", "liuhai", "日月拱六害", "日月夹六害",
         StarPatternNature::Inauspicious, SunMoonShenshaNeed::Year},
    }};

/// GoodStar 参数化条目“命入某宫”“身居某宫”的宫位展开。
/// 命主、身主分别取命宫、身宫宫支的宫主星；名称取 Java 展开与
/// GoodStar 忌格名称，身宫在兄弟宫沿用既有的“身居兄弟”避免与
/// 命名条目“身居闲极”重名。
struct RulerHouseTarget {
    House house;
    std::string_view life_name;
    std::string_view self_name;
    StarPatternNature nature;
};

constexpr std::array<RulerHouseTarget, 11> kRulerHouseTargets = {{
    {House::Wealth, "命临财帛", "身居财帛", StarPatternNature::Auspicious},
    {House::Property, "命临田宅", "身居田宅", StarPatternNature::Auspicious},
    {House::Career, "命临官禄", "身居官禄", StarPatternNature::Auspicious},
    {House::Fortune, "命临福德", "身居福德", StarPatternNature::Auspicious},
    {House::Spouse, "命临妻位", "身居妻妾", StarPatternNature::Auspicious},
    {House::Children, "命临子位", "身居男女", StarPatternNature::Auspicious},
    {House::Servants, "命居奴仆", "身入奴宫",
     StarPatternNature::Inauspicious},
    {House::Health, "命临疾厄", "身临疾厄",
     StarPatternNature::Inauspicious},
    {House::Travel, "命居迁移", "身居迁移",
     StarPatternNature::Inauspicious},
    {House::Siblings, "命入闲极", "身居兄弟",
     StarPatternNature::Inauspicious},
    {House::Appearance, "命临相貌", "身居相貌",
     StarPatternNature::Inauspicious},
}};

/// GoodStar 参数化条目“财田官福妻嗣守某宫、入某宫”的宫主星入宫展开。
/// 宫主星取本宫宫支的宫主；名称按 Java 的公开别名与《十二宫定格》。
struct HouseLordPattern {
    House lord_house;
    House target_house;
    std::string_view name;
    StarPatternNature nature;
};

constexpr std::array<HouseLordPattern, 67> kHouseLordPatterns = {{
    // 正格：各宫主星入财、田、官、福、妻、嗣、命之吉宫。
    {House::Wealth, House::Fortune, "财入福宫",
     StarPatternNature::Auspicious},
    {House::Wealth, House::Spouse, "财守妻宫",
     StarPatternNature::Auspicious},
    {House::Wealth, House::Wealth, "财居财位",
     StarPatternNature::Auspicious},
    {House::Wealth, House::Property, "财入田垣",
     StarPatternNature::Auspicious},
    {House::Wealth, House::Career, "财居官禄",
     StarPatternNature::Auspicious},
    {House::Wealth, House::Children, "财星守儿",
     StarPatternNature::Auspicious},
    {House::Property, House::Life, "田主守命",
     StarPatternNature::Auspicious},
    {House::Property, House::Fortune, "田入福宫",
     StarPatternNature::Auspicious},
    {House::Property, House::Spouse, "田守妻宫",
     StarPatternNature::Auspicious},
    {House::Property, House::Wealth, "田入财垣",
     StarPatternNature::Auspicious},
    {House::Property, House::Property, "田居田位",
     StarPatternNature::Auspicious},
    {House::Property, House::Career, "田入官禄",
     StarPatternNature::Auspicious},
    {House::Property, House::Children, "田居儿位",
     StarPatternNature::Auspicious},
    {House::Career, House::Life, "官星守命",
     StarPatternNature::Auspicious},
    {House::Career, House::Fortune, "禄居福位",
     StarPatternNature::Auspicious},
    {House::Career, House::Spouse, "禄守妻宫",
     StarPatternNature::Auspicious},
    {House::Career, House::Wealth, "禄守财宫",
     StarPatternNature::Auspicious},
    {House::Career, House::Property, "官禄临田",
     StarPatternNature::Auspicious},
    {House::Career, House::Career, "官曜居宫",
     StarPatternNature::Auspicious},
    {House::Career, House::Children, "禄守儿宫",
     StarPatternNature::Auspicious},
    {House::Fortune, House::Life, "福星守命",
     StarPatternNature::Auspicious},
    {House::Fortune, House::Fortune, "福星守福",
     StarPatternNature::Auspicious},
    {House::Fortune, House::Spouse, "福守妻妾",
     StarPatternNature::Auspicious},
    {House::Fortune, House::Wealth, "福守财宫",
     StarPatternNature::Auspicious},
    {House::Fortune, House::Property, "福居田宅",
     StarPatternNature::Auspicious},
    {House::Fortune, House::Career, "福入禄宫",
     StarPatternNature::Auspicious},
    {House::Fortune, House::Children, "福守儿宫",
     StarPatternNature::Auspicious},
    {House::Spouse, House::Life, "妻星守命",
     StarPatternNature::Auspicious},
    {House::Spouse, House::Fortune, "妻居福德",
     StarPatternNature::Auspicious},
    {House::Spouse, House::Spouse, "妻居妻位",
     StarPatternNature::Auspicious},
    {House::Spouse, House::Wealth, "妻守财宫",
     StarPatternNature::Auspicious},
    {House::Spouse, House::Property, "妻居田宅",
     StarPatternNature::Auspicious},
    {House::Spouse, House::Career, "妻居禄地",
     StarPatternNature::Auspicious},
    {House::Spouse, House::Children, "妻守儿宫",
     StarPatternNature::Auspicious},
    {House::Children, House::Life, "嗣星守命",
     StarPatternNature::Auspicious},
    {House::Children, House::Fortune, "子居福地",
     StarPatternNature::Auspicious},
    {House::Children, House::Spouse, "嗣守妻宫",
     StarPatternNature::Auspicious},
    {House::Children, House::Wealth, "子居财帛",
     StarPatternNature::Auspicious},
    {House::Children, House::Property, "子入田宫",
     StarPatternNature::Auspicious},
    {House::Children, House::Career, "子居官禄",
     StarPatternNature::Auspicious},
    {House::Children, House::Children, "子居子位",
     StarPatternNature::Auspicious},
    // 忌格：各宫主星入奴、疾、迁、貌、闲之凶宫。
    {House::Wealth, House::Travel, "财入迁移",
     StarPatternNature::Inauspicious},
    {House::Wealth, House::Health, "财临疾厄",
     StarPatternNature::Inauspicious},
    {House::Wealth, House::Appearance, "财居相貌",
     StarPatternNature::Inauspicious},
    {House::Wealth, House::Siblings, "财入兄弟",
     StarPatternNature::Inauspicious},
    {House::Property, House::Servants, "田入奴宫",
     StarPatternNature::Inauspicious},
    {House::Property, House::Health, "田居疾厄",
     StarPatternNature::Inauspicious},
    {House::Property, House::Appearance, "田居相貌",
     StarPatternNature::Inauspicious},
    {House::Property, House::Siblings, "田入闲极",
     StarPatternNature::Inauspicious},
    {House::Career, House::Servants, "禄陷奴宫",
     StarPatternNature::Inauspicious},
    {House::Career, House::Health, "禄入疾厄",
     StarPatternNature::Inauspicious},
    {House::Career, House::Travel, "禄守迁移",
     StarPatternNature::Inauspicious},
    {House::Career, House::Appearance, "禄居相貌",
     StarPatternNature::Inauspicious},
    {House::Career, House::Siblings, "禄居闲极",
     StarPatternNature::Inauspicious},
    {House::Fortune, House::Servants, "福陷奴宫",
     StarPatternNature::Inauspicious},
    {House::Fortune, House::Health, "福居厄地",
     StarPatternNature::Inauspicious},
    {House::Fortune, House::Travel, "福入迁移",
     StarPatternNature::Inauspicious},
    {House::Fortune, House::Appearance, "福居相貌",
     StarPatternNature::Inauspicious},
    {House::Spouse, House::Servants, "妻陷奴宫",
     StarPatternNature::Inauspicious},
    {House::Spouse, House::Health, "妻临疾厄",
     StarPatternNature::Inauspicious},
    {House::Spouse, House::Travel, "妻居迁移",
     StarPatternNature::Inauspicious},
    {House::Spouse, House::Appearance, "妻居貌位",
     StarPatternNature::Inauspicious},
    {House::Children, House::Servants, "子入奴宫",
     StarPatternNature::Inauspicious},
    {House::Children, House::Health, "嗣守疾厄",
     StarPatternNature::Inauspicious},
    {House::Children, House::Travel, "嗣居迁移",
     StarPatternNature::Inauspicious},
    {House::Children, House::Appearance, "子居貌位",
     StarPatternNature::Inauspicious},
    {House::Children, House::Siblings, "子居闲极",
     StarPatternNature::Inauspicious},
}};

/// 六宫宫主星殿垣类参数化条目的判定类型。
enum class HouseLordDignityKind : std::uint8_t {
    Ascend,       // 升殿
    InWall,       // 居垣
    LoseMansion,  // 失躔
    LoseWall,     // 失垣
};

/// GoodStar 参数化条目“财田官福妻嗣失躔垣、星殿垣”的逐宫展开。
/// 名称取 Java 逐项名；来源原文的“入垣/失次”在 Java 显示为“居垣/失躔”。
struct HouseLordDignityPattern {
    House lord_house;
    HouseLordDignityKind kind;
    std::string_view name;
    StarPatternNature nature;
};

constexpr std::array<HouseLordDignityPattern, 24>
    kHouseLordDignityPatterns = {{
        {House::Wealth, HouseLordDignityKind::Ascend, "财星升殿",
         StarPatternNature::Auspicious},
        {House::Wealth, HouseLordDignityKind::InWall, "财星居垣",
         StarPatternNature::Auspicious},
        {House::Property, HouseLordDignityKind::Ascend, "田星升殿",
         StarPatternNature::Auspicious},
        {House::Property, HouseLordDignityKind::InWall, "田星居垣",
         StarPatternNature::Auspicious},
        {House::Career, HouseLordDignityKind::Ascend, "官星升殿",
         StarPatternNature::Auspicious},
        {House::Career, HouseLordDignityKind::InWall, "官星居垣",
         StarPatternNature::Auspicious},
        {House::Fortune, HouseLordDignityKind::Ascend, "福星升殿",
         StarPatternNature::Auspicious},
        {House::Fortune, HouseLordDignityKind::InWall, "福星居垣",
         StarPatternNature::Auspicious},
        {House::Spouse, HouseLordDignityKind::Ascend, "妻星升殿",
         StarPatternNature::Auspicious},
        {House::Spouse, HouseLordDignityKind::InWall, "妻星居垣",
         StarPatternNature::Auspicious},
        {House::Children, HouseLordDignityKind::Ascend, "嗣星升殿",
         StarPatternNature::Auspicious},
        {House::Children, HouseLordDignityKind::InWall, "嗣星居垣",
         StarPatternNature::Auspicious},
        {House::Wealth, HouseLordDignityKind::LoseMansion, "财星失躔",
         StarPatternNature::Inauspicious},
        {House::Wealth, HouseLordDignityKind::LoseWall, "财星失垣",
         StarPatternNature::Inauspicious},
        {House::Property, HouseLordDignityKind::LoseMansion, "田星失躔",
         StarPatternNature::Inauspicious},
        {House::Property, HouseLordDignityKind::LoseWall, "田星失垣",
         StarPatternNature::Inauspicious},
        {House::Career, HouseLordDignityKind::LoseMansion, "官星失躔",
         StarPatternNature::Inauspicious},
        {House::Career, HouseLordDignityKind::LoseWall, "官星失垣",
         StarPatternNature::Inauspicious},
        {House::Fortune, HouseLordDignityKind::LoseMansion, "福星失躔",
         StarPatternNature::Inauspicious},
        {House::Fortune, HouseLordDignityKind::LoseWall, "福星失垣",
         StarPatternNature::Inauspicious},
        {House::Spouse, HouseLordDignityKind::LoseMansion, "妻星失躔",
         StarPatternNature::Inauspicious},
        {House::Spouse, HouseLordDignityKind::LoseWall, "妻星失垣",
         StarPatternNature::Inauspicious},
        {House::Children, HouseLordDignityKind::LoseMansion, "嗣星失躔",
         StarPatternNature::Inauspicious},
        {House::Children, HouseLordDignityKind::LoseWall, "嗣星失垣",
         StarPatternNature::Inauspicious},
    }};

/// 命宫、身宫临神煞参数化条目的上下文要求。
enum class LifeSelfNeed : std::uint8_t {
    Year,
    Month,
    MonthHour,
    YearDay,
};

/// 命宫、身宫临神煞的判定来源。
enum class LifeSelfSource : std::uint8_t {
    Table,
    Guaqi,
    ChangSheng,
    DiWang,
};

/// GoodStar 参数化条目“命临某神煞、身临某神煞”的逐神煞展开。
/// 名称取 Java 逐项名称；GoodStar 合称到单项的对应见 ADR-0118。
struct LifeSelfPattern {
    LifeSelfSource source;
    std::string_view table_id;
    bool self;
    std::string_view name;
    StarPatternNature nature;
    LifeSelfNeed need;
};

constexpr std::array<LifeSelfPattern, 35> kLifeSelfPatterns = {{
    // 吉：命宫
    {LifeSelfSource::Guaqi, "", false, "命临卦气",
     StarPatternNature::Auspicious, LifeSelfNeed::YearDay},
    {LifeSelfSource::Table, "luxun", false, "命坐禄勋",
     StarPatternNature::Auspicious, LifeSelfNeed::Year},
    {LifeSelfSource::Table, "yima", false, "命安马地",
     StarPatternNature::Auspicious, LifeSelfNeed::Year},
    {LifeSelfSource::Table, "doushao", false, "命坐斗杓",
     StarPatternNature::Auspicious, LifeSelfNeed::MonthHour},
    {LifeSelfSource::ChangSheng, "", false, "命临长生",
     StarPatternNature::Auspicious, LifeSelfNeed::Year},
    {LifeSelfSource::DiWang, "", false, "命临帝旺",
     StarPatternNature::Auspicious, LifeSelfNeed::Year},
    {LifeSelfSource::Table, "suijia", false, "命登岁驾",
     StarPatternNature::Auspicious, LifeSelfNeed::Year},
    // 吉：身宫
    {LifeSelfSource::Guaqi, "", true, "身临卦气",
     StarPatternNature::Auspicious, LifeSelfNeed::YearDay},
    {LifeSelfSource::Table, "luxun", true, "身坐禄勋",
     StarPatternNature::Auspicious, LifeSelfNeed::Year},
    {LifeSelfSource::Table, "doushao", true, "身居斗杓",
     StarPatternNature::Auspicious, LifeSelfNeed::MonthHour},
    {LifeSelfSource::ChangSheng, "", true, "身坐长生",
     StarPatternNature::Auspicious, LifeSelfNeed::Year},
    {LifeSelfSource::DiWang, "", true, "身居帝旺",
     StarPatternNature::Auspicious, LifeSelfNeed::Year},
    {LifeSelfSource::Table, "guoyin", true, "身居国印",
     StarPatternNature::Auspicious, LifeSelfNeed::Year},
    // 忌：命宫
    {LifeSelfSource::Table, "feilian", false, "命临飞廉",
     StarPatternNature::Inauspicious, LifeSelfNeed::Year},
    {LifeSelfSource::Table, "jianfeng", false, "命临剑锋",
     StarPatternNature::Inauspicious, LifeSelfNeed::Year},
    {LifeSelfSource::Table, "dahao", false, "命临大耗",
     StarPatternNature::Inauspicious, LifeSelfNeed::Year},
    {LifeSelfSource::Table, "tianhao", false, "命临天耗",
     StarPatternNature::Inauspicious, LifeSelfNeed::Month},
    {LifeSelfSource::Table, "dihao", false, "命临地耗",
     StarPatternNature::Inauspicious, LifeSelfNeed::Month},
    {LifeSelfSource::Table, "sifu", false, "命临死符",
     StarPatternNature::Inauspicious, LifeSelfNeed::Year},
    {LifeSelfSource::Table, "bingfu", false, "命临病符",
     StarPatternNature::Inauspicious, LifeSelfNeed::Year},
    {LifeSelfSource::Table, "desha", false, "命临的杀",
     StarPatternNature::Inauspicious, LifeSelfNeed::Year},
    {LifeSelfSource::Table, "jiesha", false, "命临劫杀",
     StarPatternNature::Inauspicious, LifeSelfNeed::Year},
    {LifeSelfSource::Table, "tianxiong", false, "命坐天雄",
     StarPatternNature::Inauspicious, LifeSelfNeed::Year},
    {LifeSelfSource::Table, "yangren", false, "命坐刃乡",
     StarPatternNature::Inauspicious, LifeSelfNeed::Year},
    // 忌：身宫
    {LifeSelfSource::Table, "feilian", true, "身临飞廉",
     StarPatternNature::Inauspicious, LifeSelfNeed::Year},
    {LifeSelfSource::Table, "jianfeng", true, "身临剑锋",
     StarPatternNature::Inauspicious, LifeSelfNeed::Year},
    {LifeSelfSource::Table, "dahao", true, "身临大耗",
     StarPatternNature::Inauspicious, LifeSelfNeed::Year},
    {LifeSelfSource::Table, "tianhao", true, "身临天耗",
     StarPatternNature::Inauspicious, LifeSelfNeed::Month},
    {LifeSelfSource::Table, "dihao", true, "身临地耗",
     StarPatternNature::Inauspicious, LifeSelfNeed::Month},
    {LifeSelfSource::Table, "sifu", true, "身临死符",
     StarPatternNature::Inauspicious, LifeSelfNeed::Year},
    {LifeSelfSource::Table, "bingfu", true, "身临病符",
     StarPatternNature::Inauspicious, LifeSelfNeed::Year},
    {LifeSelfSource::Table, "desha", true, "身临的杀",
     StarPatternNature::Inauspicious, LifeSelfNeed::Year},
    {LifeSelfSource::Table, "jiesha", true, "身临劫杀",
     StarPatternNature::Inauspicious, LifeSelfNeed::Year},
    {LifeSelfSource::Table, "yangren", true, "身坐刃乡",
     StarPatternNature::Inauspicious, LifeSelfNeed::Year},
    {LifeSelfSource::Table, "tianxiong", true, "身坐天雄",
     StarPatternNature::Inauspicious, LifeSelfNeed::Year},
}};

}  // namespace

std::string_view
star_pattern_nature_name(StarPatternNature nature) noexcept {
    switch (nature) {
        case StarPatternNature::Auspicious: return "吉";
        case StarPatternNature::Inauspicious: return "忌";
        case StarPatternNature::Unclassified: return "未分";
    }
    return {};
}

std::vector<StarPatternMatch> star_patterns(const Chart& chart) {
    return star_patterns(chart, StarPatternContext{});
}

std::vector<StarPatternMatch>
star_patterns(const Chart& chart, const StarPatternContext& context) {
    std::vector<StarPatternMatch> matches;
    const auto add = [&matches](std::string_view name,
                                std::string_view rule) {
        matches.push_back(
            StarPatternMatch{name, rule, nature_for(name)});
    };
    const std::optional<ShenshaResult> year_shensha_result =
        shensha_for_context(context);

    // GoodStar styles.json #1 七政入垣
    if (in_palace(chart, ChartBody::Sun, {EarthlyBranch::Wu}) &&
        in_palace(chart, ChartBody::Moon, {EarthlyBranch::Wei}) &&
        in_palace(chart, ChartBody::Mercury,
                  {EarthlyBranch::Si, EarthlyBranch::Shen}) &&
        in_palace(chart, ChartBody::Venus,
                  {EarthlyBranch::Chen, EarthlyBranch::You}) &&
        in_palace(chart, ChartBody::Mars,
                  {EarthlyBranch::Mao, EarthlyBranch::Xu}) &&
        in_palace(chart, ChartBody::Jupiter,
                  {EarthlyBranch::Yin, EarthlyBranch::Hai}) &&
        in_palace(chart, ChartBody::Saturn,
                  {EarthlyBranch::Zi, EarthlyBranch::Chou})) {
        add("七政入垣",
            "日居午、月居未、木居寅亥、火居卯戌、土居子丑、金居辰酉、水居巳申");
    }
    // #2 五星随月
    if (day_is(context, false) &&
        bodies_form_leading_block(
            chart, ChartBody::Moon,
            {ChartBody::Mercury, ChartBody::Venus, ChartBody::Mars,
             ChartBody::Jupiter, ChartBody::Saturn})) {
        add("五星随月",
            "五曜连续紧接太阴之后，夜生（五星次序、顺度相生未计）");
    }
    // #3 五曜环阳
    if (bodies_form_contiguous_block(
            chart, {ChartBody::Sun, ChartBody::Mercury,
                    ChartBody::Venus, ChartBody::Mars,
                    ChartBody::Jupiter, ChartBody::Saturn})) {
        add("五曜环阳",
            "日在五曜黄道连续区块内或紧邻（木火土金水顺序、辅日于东南未计）");
    }
    // #4 五曜连珠
    {
        constexpr std::array<ChartBody, 5> order = {
            ChartBody::Jupiter, ChartBody::Mars, ChartBody::Saturn,
            ChartBody::Venus, ChartBody::Mercury};
        std::array<EarthlyBranch, order.size()> palaces{};
        bool complete = true;
        for (std::size_t index = 0; index < order.size();
             ++index) {
            const ChartBodyPosition* position =
                find_body(chart, order[index]);
            if (position == nullptr) {
                complete = false;
                break;
            }
            palaces[index] = position->palace;
        }
        bool continuous = complete;
        const int count =
            static_cast<int>(kEarthlyBranchCount);
        for (std::size_t index = 1;
             index < order.size() && continuous; ++index) {
            const int previous =
                static_cast<int>(palaces[index - 1]);
            const int current =
                static_cast<int>(palaces[index]);
            if (current != (previous + count - 1) % count) {
                continuous = false;
            }
        }
        if (continuous) {
            add("五曜连珠",
                "木、火、土、金、水五星按黄道顺行方向依次位于连续宫位");
        }
    }
    // #5 五曜随阳
    if (day_is(context, true) &&
        bodies_form_leading_block(
            chart, ChartBody::Sun,
            {ChartBody::Mercury, ChartBody::Venus, ChartBody::Mars,
             ChartBody::Jupiter, ChartBody::Saturn})) {
        add("五曜随阳",
            "五曜连续紧接太阳之后，昼生（五星次序、顺度相生未计）");
    }
    // #6 众曜拱南
    if (in_palace(chart, ChartBody::Sun,
                  {EarthlyBranch::Si, EarthlyBranch::Wu,
                   EarthlyBranch::Wei}) &&
        in_palace(chart, ChartBody::Moon,
                  {EarthlyBranch::Si, EarthlyBranch::Wu,
                   EarthlyBranch::Wei}) &&
        in_palace(chart, ChartBody::Mercury,
                  {EarthlyBranch::Si, EarthlyBranch::Wu,
                   EarthlyBranch::Wei}) &&
        in_palace(chart, ChartBody::Venus,
                  {EarthlyBranch::Si, EarthlyBranch::Wu,
                   EarthlyBranch::Wei}) &&
        in_palace(chart, ChartBody::Mars,
                  {EarthlyBranch::Si, EarthlyBranch::Wu,
                   EarthlyBranch::Wei}) &&
        in_palace(chart, ChartBody::Jupiter,
                  {EarthlyBranch::Si, EarthlyBranch::Wu,
                   EarthlyBranch::Wei}) &&
        in_palace(chart, ChartBody::Saturn,
                  {EarthlyBranch::Si, EarthlyBranch::Wu,
                   EarthlyBranch::Wei})) {
        add("众曜拱南",
            "日、月、金、木、水、火、土七曜皆在巳午未宫（坐命于此未计）");
    }
    // #7 八杀朝天
    {
        const auto health =
            branch_of_house(House::Health, chart.life.palace);
        const bool life_at_gate =
            chart.life.palace == EarthlyBranch::Xu ||
            chart.life.palace == EarthlyBranch::Hai ||
            chart.life.palace == EarthlyBranch::Wei ||
            chart.life.palace == EarthlyBranch::Chen;
        if (health && life_at_gate) {
            const auto ruler = branch_ruler(*health);
            if (ruler &&
                in_palace(chart, *ruler, {chart.life.palace})) {
                add("八杀朝天",
                    "命宫在戌、亥、未、辰，疾厄宫主星入命（独守、得时、夜生未计）");
            }
        }
    }
    // #8 出干入坤
    if (chart.life.palace == EarthlyBranch::Hai &&
        in_palace(chart, ChartBody::Moon, {EarthlyBranch::Hai}) &&
        in_palace(chart, ChartBody::Mars, {EarthlyBranch::Xu}) &&
        in_palace(chart, ChartBody::Venus, {EarthlyBranch::You}) &&
        in_palace(chart, ChartBody::Sun, {EarthlyBranch::Shen})) {
        add("出干入坤",
            "命宫与太阴同在亥，火在戌、金在酉、日在申");
    }
    // #9 出干入巽
    if (in_palace(chart, ChartBody::LuoHou, {EarthlyBranch::Hai}) &&
        in_palace(chart, ChartBody::JiDu, {EarthlyBranch::Si})) {
        add("出干入巽", "罗在亥、计在巳");
    }
    // #10 刃临妻位
    if (year_shensha_result) {
        const auto blade =
            shensha_branch_of(*year_shensha_result, "yangren");
        const auto spouse =
            branch_of_house(House::Spouse, chart.life.palace);
        if (blade && spouse && *blade == *spouse) {
            add("刃临妻位", "年干羊刃临夫妻宫");
        }
    }
    // #11 刃雄守命
    if (year_shensha_result) {
        const auto blade =
            shensha_branch_of(*year_shensha_result, "yangren");
        const auto male =
            shensha_branch_of(*year_shensha_result, "tianxiong");
        if (blade && male && *blade == chart.life.palace &&
            *male == chart.life.palace) {
            add("刃雄守命", "年干羊刃与年支天雄并守命宫");
        }
    }
    // #12 勾陈镇殿
    if (month_in(context, {EarthlyBranch::Chen, EarthlyBranch::Xu,
                           EarthlyBranch::Chou, EarthlyBranch::Wei}) &&
        together(chart, ChartBody::Saturn, ChartBody::Sun)) {
        add("勾陈镇殿", "辰戌丑未月，土与日同宫");
    }
    // #13 双鱼戏水
    if (chart.life.palace == EarthlyBranch::Hai &&
        chart.life.position.mansion == Mansion::Bi &&
        in_palace(chart, ChartBody::Mercury, {EarthlyBranch::Hai}) &&
        in_mansion(chart, ChartBody::Mercury, {Mansion::Bi})) {
        add("双鱼戏水", "命宫在亥、命度在壁，水星同在亥宫壁宿");
    }
    // #14 君臣庆会
    if (in_palace(chart, ChartBody::Sun, {EarthlyBranch::Wu}) &&
        in_palace(chart, ChartBody::Moon, {EarthlyBranch::Wei}) &&
        (chart.life.palace == EarthlyBranch::Wu ||
         chart.life.palace == EarthlyBranch::Wei)) {
        add("君臣庆会", "日居午、月居未，命宫在午或未");
    }
    // #15 命坐两歧
    if (life_near_palace_edge(chart.life) ||
        life_near_mansion_edge(chart.life)) {
        add("命坐两歧",
            "命度距十二宫界或二十八宿界不足 1°（官福等两歧未计）");
    }
    // #16 四余捧月
    if (bodies_form_contiguous_block(
            chart, {ChartBody::Moon, ChartBody::JiDu,
                    ChartBody::LuoHou, ChartBody::YueBei,
                    ChartBody::ZiQi})) {
        add("四余捧月",
            "太阴与罗、计、孛、炁在黄道顺序中连续无间（单行、捧月于西北未计）");
    }
    // #17 四余独步
    {
        const std::array<ChartBody, 4> four_remainders = {
            ChartBody::ZiQi, ChartBody::YueBei, ChartBody::LuoHou,
            ChartBody::JiDu};
        std::array<EarthlyBranch, 4> palaces{};
        bool complete = true;
        for (std::size_t index = 0; index < four_remainders.size();
             ++index) {
            const ChartBodyPosition* position =
                find_body(chart, four_remainders[index]);
            if (position == nullptr) {
                complete = false;
                break;
            }
            palaces[index] = position->palace;
        }
        bool distinct = complete;
        if (distinct) {
            for (std::size_t first = 0; first < palaces.size(); ++first) {
                for (std::size_t second = first + 1;
                     second < palaces.size(); ++second) {
                    if (palaces[first] == palaces[second]) {
                        distinct = false;
                    }
                }
            }
        }
        if (distinct) {
            add("四余独步", "炁、孛、罗、计各占不同宫支");
        }
    }
    // #18 土号太常
    if (in_palace(chart, ChartBody::Saturn, {EarthlyBranch::Chou})) {
        add("土号太常", "土在丑宫");
    }
    // #19 土在木宫
    if (in_palace(chart, ChartBody::Saturn,
                  {EarthlyBranch::Yin, EarthlyBranch::Hai})) {
        add("土在木宫", "土在寅亥二宫");
    }
    // #20 土埋双女
    if (chart.life.palace == EarthlyBranch::Si &&
        in_palace(chart, ChartBody::Saturn, {EarthlyBranch::Si})) {
        add("土埋双女", "命宫在巳，土在巳宫");
    }
    // #21 土好宝瓶
    if (in_palace(chart, ChartBody::Saturn, {EarthlyBranch::Zi})) {
        add("土好宝瓶", "土在子宫");
    }
    // #22 土孛混杂
    if (together(chart, ChartBody::Saturn, ChartBody::YueBei)) {
        add("土孛混杂", "土、孛同宫（土为用神则力轻未计）");
    }
    // #23 土居水地
    if (in_palace(chart, ChartBody::Saturn,
                  {EarthlyBranch::Si, EarthlyBranch::Shen})) {
        add("土居水地", "土在巳申二宫");
    }
    // #24 土日合照
    if (in_palace(chart, ChartBody::Saturn, {EarthlyBranch::Xu}) &&
        in_palace(chart, ChartBody::Sun, {EarthlyBranch::Xu})) {
        add("土日合照", "土、日同在戌宫");
    }
    // #25 土水相激
    if (together(chart, ChartBody::Saturn, ChartBody::Mercury)) {
        add("土水相激", "土、水同宫");
    }
    // #26 土罗相会
    if (in_palace(chart, ChartBody::Saturn, {EarthlyBranch::Chen}) &&
        in_palace(chart, ChartBody::LuoHou, {EarthlyBranch::Chen})) {
        add("土罗相会", "土、罗同在辰宫（用神、庙旺与夏生燥烈未计）");
    }
    // #27 土荧相会
    if (in_palace(chart, ChartBody::Saturn, {EarthlyBranch::Chou}) &&
        in_palace(chart, ChartBody::Mars, {EarthlyBranch::Chou})) {
        add("土荧相会", "土、火同在丑宫");
    }
    // #28 土计掩月
    if (day_is(context, false) &&
        (together(chart, ChartBody::Moon, ChartBody::Saturn) ||
         together(chart, ChartBody::Moon, ChartBody::JiDu))) {
        add("土计掩月", "夜生，月与土或计同宫");
    }
    // #29 土金坚实
    if (month_in(context, {EarthlyBranch::Yin, EarthlyBranch::Mao,
                           EarthlyBranch::Chen, EarthlyBranch::Si,
                           EarthlyBranch::Wu, EarthlyBranch::Wei}) &&
        together(chart, ChartBody::Saturn, ChartBody::Venus)) {
        add("土金坚实", "非秋冬月，土、金同宫（秋冬土埋金寒）");
    }
    // #30 地雌战室
    if (year_shensha_result) {
        const auto dici =
            shensha_branch_of(*year_shensha_result, "dici");
        const auto spouse =
            branch_of_house(House::Spouse, chart.life.palace);
        if (dici && spouse && *dici == *spouse) {
            add("地雌战室", "年支地雌临夫妻宫");
        }
    }
    // #31 天地开明
    if (in_palace(chart, ChartBody::Mercury, {EarthlyBranch::Shen}) &&
        in_palace(chart, ChartBody::Jupiter, {EarthlyBranch::Hai}) &&
        (chart.life.palace == EarthlyBranch::Shen ||
         chart.life.palace == EarthlyBranch::Hai) &&
        ((in_palace(chart, ChartBody::LuoHou, {EarthlyBranch::Zi}) &&
          in_palace(chart, ChartBody::JiDu, {EarthlyBranch::Wu})) ||
         (in_palace(chart, ChartBody::LuoHou, {EarthlyBranch::Wu}) &&
          in_palace(chart, ChartBody::JiDu, {EarthlyBranch::Zi})))) {
        add("天地开明", "水在申、木在亥，命在申或亥，罗计分居子午");
    }
    // #32 天狗临儿
    if (year_shensha_result) {
        const auto tiangou =
            shensha_branch_of(*year_shensha_result, "tiangou");
        const auto children =
            branch_of_house(House::Children, chart.life.palace);
        if (tiangou && children && *tiangou == *children) {
            add("天狗临儿", "年支天狗临子女宫");
        }
    }
    // #33 太乙抱蟾
    if (together(chart, ChartBody::Moon, ChartBody::YueBei) &&
        moon_between_quarters(chart) && day_is(context, false) &&
        month_in(context, {EarthlyBranch::Yin, EarthlyBranch::Mao,
                           EarthlyBranch::Chen, EarthlyBranch::Si,
                           EarthlyBranch::Wu, EarthlyBranch::Wei,
                           EarthlyBranch::Shen, EarthlyBranch::You,
                           EarthlyBranch::Xu})) {
        add("太乙抱蟾",
            "月孛与太阴同宫，月相在上弦至下弦之间，夜生且非冬月（未宫、戌亥子丑时未计）");
    }
    // #34 太白居垣
    if (in_palace(chart, ChartBody::Venus,
                  {EarthlyBranch::Chen, EarthlyBranch::You})) {
        add("太白居垣", "金在辰酉二宫");
    }
    // #35 孛犯太阳
    if (together(chart, ChartBody::YueBei, ChartBody::Sun)) {
        add("孛犯太阳", "孛与日同宫");
    }
    // #36 孛罗交战
    if (together(chart, ChartBody::YueBei, ChartBody::LuoHou) &&
        chart.life.palace != EarthlyBranch::Hai) {
        add("孛罗交战", "孛、罗同宫；立命亥者别论");
    }
    // #37 孤月独明
    if (moon_between_quarters(chart) &&
        body_alone_in_palace(chart, ChartBody::Moon) &&
        day_is(context, false) &&
        month_in(context, {EarthlyBranch::Yin, EarthlyBranch::Mao,
                           EarthlyBranch::Chen, EarthlyBranch::Si,
                           EarthlyBranch::Wu, EarthlyBranch::Wei,
                           EarthlyBranch::Shen, EarthlyBranch::You,
                           EarthlyBranch::Xu})) {
        add("孤月独明",
            "月相在上弦至下弦之间，月独居一宫，夜生且非冬月");
    }
    // #38 孤阳无辅
    if (body_alone_in_palace(chart, ChartBody::Sun)) {
        add("孤阳无辅",
            "太阳独居一宫（金水拱夹、三方吉星与煞夹未计）");
    }
    // #39 寒月单行
    if (month_in(context, {EarthlyBranch::Hai, EarthlyBranch::Zi,
                           EarthlyBranch::Chou}) &&
        body_alone_in_palace(chart, ChartBody::Moon) &&
        day_is(context, false)) {
        add("寒月单行", "冬月生，太阴独居一宫，夜生");
    }
    // #40 山泽沉埋
    if (in_palace(chart, ChartBody::Venus, {EarthlyBranch::Yin}) &&
        in_palace(chart, ChartBody::Jupiter, {EarthlyBranch::You})) {
        add("山泽沉埋", "金在寅、木在酉（用神失格未计）");
    }
    // #41 山泽通气
    if (in_palace(chart, ChartBody::Jupiter, {EarthlyBranch::Yin}) &&
        in_palace(chart, ChartBody::Venus, {EarthlyBranch::You}) &&
        (chart.life.palace == EarthlyBranch::You ||
         chart.life.palace == EarthlyBranch::Yin)) {
        add("山泽通气", "木在寅、金在酉，命在酉或寅");
    }
    // #42 岁星居垣
    if (in_palace(chart, ChartBody::Jupiter,
                  {EarthlyBranch::Yin, EarthlyBranch::Hai})) {
        add("岁星居垣", "木在寅亥二宫");
    }
    // #43 戴天履地
    if (chart.life.palace == EarthlyBranch::Hai &&
        in_palace(chart, ChartBody::Moon,
                  {EarthlyBranch::Shen, EarthlyBranch::Si})) {
        add("戴天履地", "命宫在亥，太阴在申或巳");
    }
    // #44 文武两班
    if (bodies_form_contiguous_block(
            chart, {ChartBody::Sun, ChartBody::Moon,
                    ChartBody::Mercury, ChartBody::Venus,
                    ChartBody::Mars, ChartBody::Jupiter,
                    ChartBody::Saturn}) &&
        in_palace(chart, ChartBody::Sun,
                  {EarthlyBranch::Yin, EarthlyBranch::Mao,
                   EarthlyBranch::Chen, EarthlyBranch::Si,
                   EarthlyBranch::Wu, EarthlyBranch::Wei,
                   EarthlyBranch::Shen}) &&
        in_palace(chart, ChartBody::LuoHou,
                  {EarthlyBranch::Yin, EarthlyBranch::Shen})) {
        add("文武两班",
            "七政在黄道顺序中连续，日在东/南/申且罗在寅或申（文东武西其他条件未计）");
    }
    // #45 斗杓指禄
    if (year_shensha_result && context.month_branch &&
        context.hour_branch) {
        const auto doushao =
            shensha_branch_of(*year_shensha_result, "doushao");
        const auto career =
            branch_of_house(House::Career, chart.life.palace);
        if (doushao && career && *doushao == *career) {
            add("斗杓指禄", "斗杓临官禄宫（按生月与生时起斗杓）");
        }
    }
    // #46 日东月西
    if (in_palace(chart, ChartBody::Sun,
                  {EarthlyBranch::Yin, EarthlyBranch::Mao,
                   EarthlyBranch::Chen}) &&
        in_palace(chart, ChartBody::Moon,
                  {EarthlyBranch::Shen, EarthlyBranch::You,
                   EarthlyBranch::Xu})) {
        add("日东月西", "日在寅卯辰，月在申酉戌");
    }
    // #47 日出扶桑
    if (in_palace(chart, ChartBody::Sun, {EarthlyBranch::Mao})) {
        add("日出扶桑", "太阳在卯宫");
    }
    // #48 日到日躔
    if (in_mansion(chart, ChartBody::Sun,
                   {Mansion::Xing, Mansion::Xu, Mansion::Fang,
                    Mansion::Mao})) {
        add("日到日躔", "日躔星、虚、房、昴");
    }
    // #49 日北月南
    if (in_palace(chart, ChartBody::Sun,
                  {EarthlyBranch::Hai, EarthlyBranch::Zi,
                   EarthlyBranch::Chou}) &&
        in_palace(chart, ChartBody::Moon,
                  {EarthlyBranch::Si, EarthlyBranch::Wu,
                   EarthlyBranch::Wei})) {
        add("日北月南", "日在亥子丑，月在巳午未");
    }
    // #50 日南月北
    if (in_palace(chart, ChartBody::Sun,
                  {EarthlyBranch::Si, EarthlyBranch::Wu,
                   EarthlyBranch::Wei}) &&
        in_palace(chart, ChartBody::Moon,
                  {EarthlyBranch::Hai, EarthlyBranch::Zi,
                   EarthlyBranch::Chou})) {
        add("日南月北", "日在巳午未，月在亥子丑");
    }
    // #51 日居日位
    if (in_palace(chart, ChartBody::Sun, {EarthlyBranch::Wu})) {
        add("日居日位", "日居午位");
    }
    // #52 日居月位
    if (in_palace(chart, ChartBody::Sun, {EarthlyBranch::Wei})) {
        add("日居月位", "日在未宫");
    }
    // #53 日帝居阳
    if (in_palace(chart, ChartBody::Sun, {EarthlyBranch::Wu}) &&
        in_mansion(chart, ChartBody::Sun, {Mansion::Xing})) {
        add("日帝居阳", "太阳在午宫星宿");
    }
    // #54 日月升殿
    if (in_mansion(chart, ChartBody::Sun,
                   {Mansion::Xing, Mansion::Xu, Mansion::Fang,
                    Mansion::Mao}) &&
        in_mansion(chart, ChartBody::Moon,
                   {Mansion::Zhang, Mansion::Wei2, Mansion::Bi3,
                    Mansion::Xin})) {
        add("日月升殿", "日躔日度（星虚房昴），月躔月度（张危毕心）");
    }
    // #55 日月失垣
    if (in_palace(chart, ChartBody::Sun, {EarthlyBranch::Wei}) &&
        in_palace(chart, ChartBody::Moon, {EarthlyBranch::Wu})) {
        add("日月失垣", "日在未宫、月在午宫");
    }
    // #56 日月失所
    if (in_palace(chart, ChartBody::Sun,
                  {EarthlyBranch::Shen, EarthlyBranch::You,
                   EarthlyBranch::Xu, EarthlyBranch::Hai,
                   EarthlyBranch::Zi, EarthlyBranch::Chou}) &&
        in_palace(chart, ChartBody::Moon,
                  {EarthlyBranch::Yin, EarthlyBranch::Mao,
                   EarthlyBranch::Chen, EarthlyBranch::Si,
                   EarthlyBranch::Wu, EarthlyBranch::Wei})) {
        add("日月失所", "日居西北，月在东南");
    }
    // #57 日月失殿
    if (in_mansion(chart, ChartBody::Sun,
                   {Mansion::Xin, Mansion::Zhang, Mansion::Wei2,
                    Mansion::Bi3}) &&
        in_mansion(chart, ChartBody::Moon,
                   {Mansion::Xing, Mansion::Xu, Mansion::Fang,
                    Mansion::Mao})) {
        add("日月失殿", "日躔月度、月躔日度");
    }
    // #58 日月居垣
    if (in_palace(chart, ChartBody::Sun, {EarthlyBranch::Wu}) &&
        in_palace(chart, ChartBody::Moon, {EarthlyBranch::Wei})) {
        add("日月居垣", "日居午、月居未");
    }
    // #59 日月并明
    if (together(chart, ChartBody::Sun, ChartBody::Moon) &&
        day_is(context, true)) {
        add("日月并明", "日、月同宫，昼生");
    }
    // #60 日月联辉
    if (together(chart, ChartBody::Sun, ChartBody::Moon) &&
        together(chart, ChartBody::Sun, ChartBody::Mercury) &&
        together(chart, ChartBody::Sun, ChartBody::Venus) &&
        together(chart, ChartBody::Sun, ChartBody::Mars) &&
        together(chart, ChartBody::Sun, ChartBody::Jupiter) &&
        together(chart, ChartBody::Sun, ChartBody::Saturn)) {
        add("日月联辉",
            "日、月、木、火、土、金、水同在宫（相生未计）");
    }
    // #61 日西月东
    if (in_palace(chart, ChartBody::Sun,
                  {EarthlyBranch::Shen, EarthlyBranch::You,
                   EarthlyBranch::Xu}) &&
        in_palace(chart, ChartBody::Moon,
                  {EarthlyBranch::Yin, EarthlyBranch::Mao,
                   EarthlyBranch::Chen})) {
        add("日西月东", "日在申酉戌，月在寅卯辰");
    }
    // #62 日躔月度
    if (in_mansion(chart, ChartBody::Sun,
                   {Mansion::Xin, Mansion::Zhang, Mansion::Wei2,
                    Mansion::Bi3})) {
        add("日躔月度", "日居心、张、危、毕");
    }
    // #63 日陷奴宫
    if (in_house(chart, ChartBody::Sun, House::Servants)) {
        add("日陷奴宫", "太阳入奴仆宫");
    }
    // #64 月入月垣
    if (in_mansion(chart, ChartBody::Moon,
                   {Mansion::Zhang, Mansion::Wei2, Mansion::Bi3,
                    Mansion::Xin})) {
        add("月入月垣", "月躔张、危、毕、心");
    }
    // #65 月到日宫
    if (in_palace(chart, ChartBody::Moon, {EarthlyBranch::Wu})) {
        add("月到日宫", "月在午宫");
    }
    // #66 月升月殿
    if (in_mansion(chart, ChartBody::Moon,
                   {Mansion::Zhang, Mansion::Wei2, Mansion::Bi3,
                    Mansion::Xin})) {
        add("月升月殿", "月躔张、危、毕、心");
    }
    // #67 月在沧海
    if (in_palace(chart, ChartBody::Moon, {EarthlyBranch::You})) {
        add("月在沧海", "太阴在酉宫");
    }
    // #68 月躔日宿
    if (in_mansion(chart, ChartBody::Moon,
                   {Mansion::Xing, Mansion::Xu, Mansion::Fang,
                    Mansion::Mao})) {
        add("月躔日宿", "月居星、虚、房、昴");
    }
    // #69 木入土室
    if (in_palace(chart, ChartBody::Jupiter,
                  {EarthlyBranch::Zi, EarthlyBranch::Chou})) {
        add("木入土室", "木居子丑二宫");
    }
    // #70 木入金乡
    if (in_palace(chart, ChartBody::Jupiter,
                  {EarthlyBranch::Chen, EarthlyBranch::You})) {
        add("木入金乡", "木在辰酉二宫");
    }
    // #71 木土相克
    if (together(chart, ChartBody::Jupiter, ChartBody::Saturn)) {
        add("木土相克", "木、土同宫");
    }
    // #72 木孛符印
    if (in_palace(chart, ChartBody::Jupiter, {EarthlyBranch::Wei}) &&
        in_palace(chart, ChartBody::YueBei, {EarthlyBranch::Wei})) {
        add("木孛符印", "木、孛同在未宫");
    }
    // #73 木打宝瓶
    if (chart.life.palace == EarthlyBranch::Zi &&
        in_palace(chart, ChartBody::Jupiter, {EarthlyBranch::Zi})) {
        add("木打宝瓶", "命宫在子，木在子宫");
    }
    // #74 木月清贵
    if (together(chart, ChartBody::Jupiter, ChartBody::Moon) &&
        moon_between_quarters(chart) &&
        day_is(context, false) &&
        month_in(context, {EarthlyBranch::Yin, EarthlyBranch::Mao,
                           EarthlyBranch::Chen, EarthlyBranch::Si,
                           EarthlyBranch::Wu, EarthlyBranch::Wei,
                           EarthlyBranch::Shen, EarthlyBranch::You,
                           EarthlyBranch::Xu})) {
        add("木月清贵",
            "木、月同宫，月相在上弦至下弦之间，夜生且非冬月");
    }
    // #75 木火文明
    if (month_in(context, {EarthlyBranch::Hai, EarthlyBranch::Zi,
                           EarthlyBranch::Chou, EarthlyBranch::Yin,
                           EarthlyBranch::Mao, EarthlyBranch::Chen}) &&
        together(chart, ChartBody::Jupiter, ChartBody::Mars)) {
        add("木火文明", "冬春月，木、火同宫");
    }
    // #76 木炁连枝
    {
        const auto career =
            branch_of_house(House::Career, chart.life.palace);
        const bool life_or_career_in_wood =
            chart.life.palace == EarthlyBranch::Yin ||
            chart.life.palace == EarthlyBranch::Hai ||
            (career &&
             (*career == EarthlyBranch::Yin ||
              *career == EarthlyBranch::Hai));
        if (life_or_career_in_wood &&
            in_palace(chart, ChartBody::Jupiter,
                      {EarthlyBranch::Yin, EarthlyBranch::Hai}) &&
            in_palace(chart, ChartBody::ZiQi,
                      {EarthlyBranch::Yin, EarthlyBranch::Hai}) &&
            in_palace(chart, ChartBody::YueBei,
                      {EarthlyBranch::Yin, EarthlyBranch::Hai})) {
            add("木炁连枝",
                "命宫或官禄宫在寅亥，且木、炁、孛皆在寅亥");
        }
    }
    // #77 木罗会合
    if (in_palace(chart, ChartBody::Jupiter, {EarthlyBranch::Yin}) &&
        in_palace(chart, ChartBody::LuoHou, {EarthlyBranch::Yin})) {
        add("木罗会合", "木、罗同在寅宫");
    }
    // #78 木蔽阳光
    if (day_is(context, true) &&
        (together(chart, ChartBody::Jupiter, ChartBody::Sun) ||
         together(chart, ChartBody::ZiQi, ChartBody::Sun))) {
        add("木蔽阳光", "昼生，日与木或炁同宫");
    }
    // #79 木计逢鱼
    if (together(chart, ChartBody::Jupiter, ChartBody::JiDu) &&
        in_palace(chart, ChartBody::Jupiter, {EarthlyBranch::Hai})) {
        add("木计逢鱼", "木、计同宫且木在亥宫");
    }
    // #80 朱雀衔符
    if (month_in(context, {EarthlyBranch::Si, EarthlyBranch::Wu}) &&
        together(chart, ChartBody::Mars, ChartBody::Sun)) {
        add("朱雀衔符", "巳午月，火与日同宫");
    }
    // #81 水临双女
    if (in_palace(chart, ChartBody::Mercury, {EarthlyBranch::Si})) {
        add("水临双女", "水星在巳宫");
    }
    // #82 水乘火位
    if (in_palace(chart, ChartBody::Mercury,
                  {EarthlyBranch::Mao, EarthlyBranch::Xu})) {
        add("水乘火位", "水居卯戌二宫");
    }
    // #83 水土朝北
    if (in_palace(chart, ChartBody::Mercury, {EarthlyBranch::Zi}) &&
        in_palace(chart, ChartBody::Saturn, {EarthlyBranch::Zi})) {
        add("水土朝北", "水、土同在子宫");
    }
    // #84 水土相会
    if (in_palace(chart, ChartBody::Mercury, {EarthlyBranch::Shen}) &&
        in_palace(chart, ChartBody::Saturn, {EarthlyBranch::Shen})) {
        add("水土相会", "水、土同在申宫");
    }
    // #85 水居土室
    if (in_palace(chart, ChartBody::Mercury,
                  {EarthlyBranch::Zi, EarthlyBranch::Chou})) {
        add("水居土室", "水在子丑二宫");
    }
    // #86 水泛白羊
    if (chart.life.palace == EarthlyBranch::Xu &&
        in_palace(chart, ChartBody::Mercury, {EarthlyBranch::Xu})) {
        add("水泛白羊", "命宫在戌，水在戌宫（躔娄最紧）");
    }
    // #87 水润金明
    if (in_palace(chart, ChartBody::Mercury, {EarthlyBranch::Chen}) &&
        in_palace(chart, ChartBody::Venus, {EarthlyBranch::Chen})) {
        add("水润金明", "水、金同在辰宫");
    }
    // #88 水涵蟾魄
    if (in_palace(chart, ChartBody::Moon, {EarthlyBranch::Wei}) &&
        together(chart, ChartBody::Mercury, ChartBody::Moon)) {
        add("水涵蟾魄",
            "太阴在未宫且与水星同宫（月寒水冷、望前望后未计）");
    }
    // #89 水清宝瓶
    if (in_palace(chart, ChartBody::Mercury, {EarthlyBranch::Zi})) {
        add("水清宝瓶", "水在子宫");
    }
    // #90 水火相刑
    if (together(chart, ChartBody::Mercury, ChartBody::Mars)) {
        add("水火相刑", "水、火同宫");
    }
    // #91 水火相射
    if ((in_palace(chart, ChartBody::Mercury,
                   {EarthlyBranch::Wu}) &&
         in_palace(chart, ChartBody::Mars,
                   {EarthlyBranch::Zi})) ||
        (in_palace(chart, ChartBody::Mercury,
                   {EarthlyBranch::Mao, EarthlyBranch::Xu}) &&
         in_palace(chart, ChartBody::Mars,
                   {EarthlyBranch::Si, EarthlyBranch::Shen}))) {
        add("水火相射",
            "水在午、火在子，或水在卯戌、火在巳申");
    }
    // #92 水计相刑
    if (together(chart, ChartBody::Mercury, ChartBody::JiDu)) {
        add("水计相刑", "水、计同宫（居辰地或在命宫尤忌）");
    }
    // #93 泉枯牛壑
    if (in_palace(chart, ChartBody::Mercury, {EarthlyBranch::Chou}) &&
        in_palace(chart, ChartBody::Venus, {EarthlyBranch::Chou})) {
        add("泉枯牛壑", "水、金同在丑宫");
    }
    // #94 火到金乡
    if (in_palace(chart, ChartBody::Mars,
                  {EarthlyBranch::Chen, EarthlyBranch::You})) {
        add("火到金乡", "火居辰酉二宫");
    }
    // #95 火土会牛
    if (in_palace(chart, ChartBody::Mars, {EarthlyBranch::Chou}) &&
        in_palace(chart, ChartBody::Saturn, {EarthlyBranch::Chou})) {
        add("火土会牛", "火、土同在丑宫");
    }
    // #96 火土高强
    if (month_in(context, {EarthlyBranch::Yin, EarthlyBranch::Mao,
                           EarthlyBranch::Chen, EarthlyBranch::Shen,
                           EarthlyBranch::You, EarthlyBranch::Xu,
                           EarthlyBranch::Hai, EarthlyBranch::Zi,
                           EarthlyBranch::Chou}) &&
        together(chart, ChartBody::Mars, ChartBody::Saturn)) {
        add("火土高强", "非夏月，火、土同宫（夏生火炎土燥）");
    }
    // #97 火孛共战
    if (together(chart, ChartBody::Mars, ChartBody::YueBei)) {
        add("火孛共战", "火、孛同宫");
    }
    // #98 火孛擎天
    if ((in_mansion(chart, ChartBody::Mars, {Mansion::Shi}) &&
         in_mansion(chart, ChartBody::YueBei, {Mansion::Bi})) ||
        (in_mansion(chart, ChartBody::Mercury, {Mansion::Zhen}) &&
         in_mansion(chart, ChartBody::Mars, {Mansion::Yi}))) {
        add("火孛擎天",
            "火在室且孛在壁，或水在轸且火在翼");
    }
    // #99 火居水地
    if (in_palace(chart, ChartBody::Mars,
                  {EarthlyBranch::Si, EarthlyBranch::Shen})) {
        add("火居水地", "火在巳申二宫");
    }
    // #100 火旺南离
    if (in_palace(chart, ChartBody::Mars, {EarthlyBranch::Wu})) {
        add("火旺南离", "火居午位");
    }
    // #101 火月同宵
    if (day_is(context, false) &&
        (chart.life.palace == EarthlyBranch::Zi ||
         chart.life.palace == EarthlyBranch::Chou) &&
        in_palace(chart, ChartBody::Mars, {chart.life.palace}) &&
        in_palace(chart, ChartBody::Moon, {chart.life.palace})) {
        add("火月同宵",
            "夜生，命宫在子丑，火、月同在命宫");
    }
    // #102 火烧牛角
    if (in_palace(chart, ChartBody::Mars, {EarthlyBranch::You}) &&
        in_mansion(chart, ChartBody::Mars, {Mansion::Wei3})) {
        add("火烧牛角", "火在酉宫胃宿");
    }
    // #103 火照天门
    if (in_palace(chart, ChartBody::Mars, {EarthlyBranch::Hai}) &&
        in_mansion(chart, ChartBody::Mars, {Mansion::Shi})) {
        add("火照天门", "火在亥宫室宿");
    }
    // #104 火罗犯日
    if (day_is(context, true) &&
        (together(chart, ChartBody::Mars, ChartBody::Sun) ||
         together(chart, ChartBody::LuoHou, ChartBody::Sun))) {
        add("火罗犯日", "昼生，日与火或罗同宫");
    }
    // #105 火金交战
    if (together(chart, ChartBody::Mars, ChartBody::Venus)) {
        add("火金交战", "火、金同宫");
    }
    // #106 火金侍月
    if (together(chart, ChartBody::Mars, ChartBody::Venus) &&
        together(chart, ChartBody::Mars, ChartBody::Moon)) {
        add("火金侍月",
            "火、金、月同宫（火金为用神、临垣庙与夜生未计）");
    }
    // #107 炁孛朝斗
    if (in_mansion(chart, ChartBody::ZiQi, {Mansion::Dou}) &&
        in_mansion(chart, ChartBody::YueBei, {Mansion::Dou})) {
        add("炁孛朝斗", "紫气、月孛同躔斗宿");
    }
    // #108 炁日同宫
    if (together(chart, ChartBody::ZiQi, ChartBody::Sun)) {
        add("炁日同宫", "炁与日同宫");
    }
    // #109 玄武持旗
    if (month_in(context, {EarthlyBranch::Hai, EarthlyBranch::Zi}) &&
        together(chart, ChartBody::Mercury, ChartBody::Sun)) {
        add("玄武持旗", "亥子月，水与日同宫");
    }
    // #110 玉女嫦娥
    if (in_mansion(chart, ChartBody::Mercury, {Mansion::Zhen}) &&
        in_mansion(chart, ChartBody::Moon, {Mansion::Zhang}) &&
        chart.life.position.mansion == Mansion::Ji) {
        add("玉女嫦娥", "水躔轸、月躔张，命度在箕");
    }
    // #111 玉猿守昆
    if (in_mansion(chart, ChartBody::Mercury, {Mansion::Shen}) &&
        together(chart, ChartBody::Mercury, ChartBody::Sun) &&
        mansion_ruler(chart.life.position.mansion) == ChartBody::Mercury) {
        add("玉猿守昆", "水躔参宿、与日同宫，命度主为水");
    }
    // #112 白虎从驾
    if (month_in(context, {EarthlyBranch::Shen, EarthlyBranch::You}) &&
        together(chart, ChartBody::Venus, ChartBody::Sun)) {
        add("白虎从驾", "申酉月，金与日同宫");
    }
    // #113 祥云捧月
    if (together(chart, ChartBody::ZiQi, ChartBody::Moon) &&
        moon_between_quarters(chart) &&
        day_is(context, false)) {
        add("祥云捧月",
            "月相在上弦至下弦之间，夜生，炁与月同宫（冬月次之未另分）");
    }
    // #114 福宫坐刃
    if (year_shensha_result) {
        const auto blade =
            shensha_branch_of(*year_shensha_result, "yangren");
        const auto fortune =
            branch_of_house(House::Fortune, chart.life.palace);
        if (blade && fortune && *blade == *fortune) {
            add("福宫坐刃", "年干羊刃临福德宫");
        }
    }
    // #115 罗月交辉
    if (together(chart, ChartBody::Moon, ChartBody::LuoHou) &&
        moon_in_new_moon_window(chart) && day_is(context, false)) {
        add("罗月交辉",
            "月与罗同宫，晦朔（日月黄经差 ≤60° 或 ≥300°），夜生（寒月尤佳未另分）");
    }
    // #116 罗犯太阳
    if (together(chart, ChartBody::LuoHou, ChartBody::Sun)) {
        add("罗犯太阳", "罗与日同宫");
    }
    // #117 罗计中分
    if (in_palace(chart, ChartBody::LuoHou, {EarthlyBranch::Wu}) &&
        in_palace(chart, ChartBody::JiDu, {EarthlyBranch::Zi})) {
        add("罗计中分", "罗在午、计在子");
    }
    // #118 群星朝北
    if (in_palace(chart, ChartBody::Sun,
                  {EarthlyBranch::Hai, EarthlyBranch::Zi,
                   EarthlyBranch::Chou}) &&
        in_palace(chart, ChartBody::Moon,
                  {EarthlyBranch::Hai, EarthlyBranch::Zi,
                   EarthlyBranch::Chou}) &&
        in_palace(chart, ChartBody::Mercury,
                  {EarthlyBranch::Hai, EarthlyBranch::Zi,
                   EarthlyBranch::Chou}) &&
        in_palace(chart, ChartBody::Venus,
                  {EarthlyBranch::Hai, EarthlyBranch::Zi,
                   EarthlyBranch::Chou}) &&
        in_palace(chart, ChartBody::Mars,
                  {EarthlyBranch::Hai, EarthlyBranch::Zi,
                   EarthlyBranch::Chou}) &&
        in_palace(chart, ChartBody::Jupiter,
                  {EarthlyBranch::Hai, EarthlyBranch::Zi,
                   EarthlyBranch::Chou}) &&
        in_palace(chart, ChartBody::Saturn,
                  {EarthlyBranch::Hai, EarthlyBranch::Zi,
                   EarthlyBranch::Chou})) {
        add("群星朝北",
            "日、月、金、木、水、火、土七曜皆在亥子丑宫（安命于此未计）");
    }
    // #119 苍龙入井
    if ((chart.life.position.mansion == Mansion::Kang &&
         in_mansion(chart, ChartBody::Venus, {Mansion::Jing})) ||
        (chart.life.position.mansion == Mansion::Jiao &&
         in_mansion(chart, ChartBody::Jupiter,
                    {Mansion::Jing}))) {
        add("苍龙入井",
            "命度在亢宿金度且金星躔井，或命度在角宿木度且木星躔井");
    }
    // #120 荧惑居垣
    if (in_palace(chart, ChartBody::Mars,
                  {EarthlyBranch::Mao, EarthlyBranch::Xu})) {
        add("荧惑居垣", "火在卯戌二宫");
    }
    // #121 虎啸猿吟
    if (in_mansion(chart, ChartBody::Jupiter, {Mansion::Wei1}) &&
        in_mansion(chart, ChartBody::Mars, {Mansion::Zi}) &&
        (chart.life.palace == EarthlyBranch::Hai ||
         chart.life.palace == EarthlyBranch::Si)) {
        add("虎啸猿吟", "木躔尾、火躔觜，命宫在亥或巳");
    }
    // #122 计孛交战
    if (together(chart, ChartBody::JiDu, ChartBody::YueBei) &&
        chart.life.palace != EarthlyBranch::Hai &&
        chart.life.palace != EarthlyBranch::Mao) {
        add("计孛交战", "计、孛同宫；立命亥卯者别论");
    }
    // #123 计犯太阳
    if (together(chart, ChartBody::JiDu, ChartBody::Sun)) {
        add("计犯太阳", "计与日同宫");
    }
    // #124 身坐两歧
    if (self_near_palace_edge(chart.self) ||
        self_near_mansion_edge(chart.self)) {
        add("身坐两歧",
            "身度距十二宫界或二十八宿界不足 1°（官福等两歧未计）");
    }
    // #125 身居福地
    {
        const auto self_house =
            house_of(chart.self.palace, chart.life.palace);
        if (self_house && *self_house == House::Fortune) {
            add("身居福地", "身宫在福德宫");
        }
    }
    // #126 身居闲极
    {
        const auto self_house =
            house_of(chart.self.palace, chart.life.palace);
        if (self_house && *self_house == House::Siblings) {
            add("身居闲极", "身宫在兄弟宫（闲极宫）");
        }
    }
    // #127 辰星居垣
    if (in_palace(chart, ChartBody::Mercury,
                  {EarthlyBranch::Si, EarthlyBranch::Shen})) {
        add("辰星居垣", "水在巳申二宫");
    }
    // #128 金乘火位
    if (in_palace(chart, ChartBody::Venus,
                  {EarthlyBranch::Mao, EarthlyBranch::Xu})) {
        add("金乘火位", "金在卯戌二宫");
    }
    // #129 金助月华
    if (day_is(context, false) &&
        month_in(context, {EarthlyBranch::Shen, EarthlyBranch::You,
                           EarthlyBranch::Xu}) &&
        together(chart, ChartBody::Venus, ChartBody::Moon) &&
        in_palace(chart, ChartBody::Venus,
                  {EarthlyBranch::Wei, EarthlyBranch::Si,
                   EarthlyBranch::Shen}) &&
        chart.life.palace != EarthlyBranch::Yin &&
        chart.life.palace != EarthlyBranch::Hai) {
        add("金助月华",
            "金、月同宫于未或巳申，夜生秋令；立命寅亥别论");
    }
    // #130 金在木宫
    if (in_palace(chart, ChartBody::Venus,
                  {EarthlyBranch::Yin, EarthlyBranch::Hai})) {
        add("金在木宫", "金在寅亥二宫");
    }
    // #131 金木同宫
    if (together(chart, ChartBody::Venus, ChartBody::Jupiter)) {
        add("金木同宫",
            "金、木同宫（金木共躔/金木相克；主来源篇名未分）");
    }
    // #132 金水从阳
    if (together(chart, ChartBody::Sun, ChartBody::Venus) &&
        together(chart, ChartBody::Sun, ChartBody::Mercury)) {
        add("金水从阳",
            "日、金、水同宫（居垣殿、昼生者奇未计）");
    }
    // #133 金水相涵
    if (together(chart, ChartBody::Venus, ChartBody::Mercury)) {
        add("金水相涵",
            "金、水同宫（冬生金寒水冷，余时昼夜皆吉）");
    }
    // #134 金罗同克
    if (together(chart, ChartBody::Venus, ChartBody::LuoHou)) {
        add("金罗同克", "金、罗同宫（金为用神则坏未计）");
    }
    // #135 金莺宿柳
    if (in_palace(chart, ChartBody::Venus, {chart.life.palace}) &&
        in_mansion(chart, ChartBody::Venus, {Mansion::Liu})) {
        add("金莺宿柳",
            "金星与命宫同宫且躔柳宿（近太阳尤妙未计）");
    }
    // #136 金计同垣
    if (together(chart, ChartBody::Venus, ChartBody::JiDu)) {
        add("金计同垣",
            "金星与计都同宫（金为用神、居垣庙与冬生减力未计）");
    }
    // #137 金骑人马
    if (chart.life.palace == EarthlyBranch::Yin) {
        add("金骑人马", "命宫在寅");
    }
    // #138 镇星居垣
    if (in_palace(chart, ChartBody::Saturn,
                  {EarthlyBranch::Zi, EarthlyBranch::Chou})) {
        add("镇星居垣", "土在子丑二宫");
    }
    // #139 阴阳俱晦
    if (moon_in_new_moon_window(chart) && day_is(context, false)) {
        add("阴阳俱晦", "晦朔（日月黄经差 ≤60° 或 ≥300°），夜生");
    }
    // #140 阴阳得地
    if (in_palace(chart, ChartBody::Sun,
                  {EarthlyBranch::Yin, EarthlyBranch::Mao,
                   EarthlyBranch::Chen, EarthlyBranch::Si,
                   EarthlyBranch::Wu, EarthlyBranch::Wei}) &&
        in_palace(chart, ChartBody::Moon,
                  {EarthlyBranch::Shen, EarthlyBranch::You,
                   EarthlyBranch::Xu, EarthlyBranch::Hai,
                   EarthlyBranch::Zi, EarthlyBranch::Chou})) {
        add("阴阳得地", "日居东南，月在西北");
    }
    // #141 雄破禄宫
    if (year_shensha_result) {
        const auto male =
            shensha_branch_of(*year_shensha_result, "tianxiong");
        const auto career =
            branch_of_house(House::Career, chart.life.palace);
        if (male && career && *male == *career) {
            add("雄破禄宫", "年支天雄临官禄宫");
        }
    }
    // #142 青龙扶砚
    if (month_in(context, {EarthlyBranch::Yin, EarthlyBranch::Mao}) &&
        together(chart, ChartBody::Jupiter, ChartBody::Sun)) {
        add("青龙扶砚", "寅卯月，木与日同宫");
    }
    // #143 风雷相博
    if (in_palace(chart, ChartBody::Mercury, {EarthlyBranch::Mao}) &&
        in_palace(chart, ChartBody::Mars, {EarthlyBranch::Si}) &&
        chart.life.palace == EarthlyBranch::Chen) {
        add("风雷相博", "水在卯、火在巳、命宫在辰");
    }
    // #144 风雷鼓舞
    if (in_palace(chart, ChartBody::Mercury, {EarthlyBranch::Si}) &&
        in_palace(chart, ChartBody::Mars, {EarthlyBranch::Mao}) &&
        chart.life.palace == EarthlyBranch::Chen) {
        add("风雷鼓舞", "水在巳、火在卯、命宫在辰");
    }
    // GoodStar 参数化条目第一组：日月拱某宫、日月夹某宫。
    for (const SunMoonHouseTarget& target : kSunMoonHouseTargets) {
        const auto branch =
            branch_of_house(target.house, chart.life.palace);
        if (!branch) {
            continue;
        }
        if (sun_moon_straddle_palace(chart, *branch, 4)) {
            matches.push_back(StarPatternMatch{
                target.arch_name,
                "日、月分居目标宫两侧四位（顺序不限；宫主星未计）",
                target.nature});
        }
        if (sun_moon_straddle_palace(chart, *branch, 1)) {
            matches.push_back(StarPatternMatch{
                target.flank_name,
                "日、月分居目标宫两侧相邻宫（顺序不限；宫主星未计）",
                target.nature});
        }
    }
    // 第一组的“某星/某主”变体：拱夹该宫宫主星当前所在宫。
    for (const SunMoonStarTarget& target : kSunMoonStarTargets) {
        const auto house_branch =
            branch_of_house(target.house, chart.life.palace);
        if (!house_branch) {
            continue;
        }
        const auto ruler = branch_ruler(*house_branch);
        if (!ruler) {
            continue;
        }
        const ChartBodyPosition* position = find_body(chart, *ruler);
        if (position == nullptr) {
            continue;
        }
        if (sun_moon_straddle_palace(chart, position->palace, 4)) {
            matches.push_back(StarPatternMatch{
                target.arch_name,
                "日、月分居本宫宫主星所在宫两侧四位（顺序不限）",
                target.nature});
        }
        if (sun_moon_straddle_palace(chart, position->palace, 1)) {
            matches.push_back(StarPatternMatch{
                target.flank_name,
                "日、月分居本宫宫主星所在宫两侧相邻宫（顺序不限）",
                target.nature});
        }
    }
    // GoodStar 参数化条目“日月拱某神煞、日月夹某神煞”。
    for (const SunMoonShenshaTarget& target :
         kSunMoonShenshaTargets) {
        const bool year_available = year_shensha_result.has_value();
        const bool month_available =
            year_available && context.month_branch.has_value();
        const bool context_ok =
            target.need == SunMoonShenshaNeed::Month
                ? month_available
                : target.need == SunMoonShenshaNeed::MonthHour
                      ? month_available &&
                            context.hour_branch.has_value()
                      : target.need == SunMoonShenshaNeed::YearDay
                            ? year_available &&
                                  context.day_birth.has_value()
                            : year_available;
        if (!context_ok) {
            continue;
        }
        const bool use_day =
            !context.day_birth.has_value() || *context.day_birth;
        const std::string_view table_id =
            use_day ? target.day_table_id
                    : target.night_table_id;
        const auto branch =
            shensha_branch_of(*year_shensha_result, table_id);
        if (!branch) {
            continue;
        }
        if (sun_moon_straddle_palace(chart, *branch, 4)) {
            matches.push_back(StarPatternMatch{
                target.arch_name,
                "日、月分居神煞落宫两侧四位（顺序不限）",
                target.nature});
        }
        if (sun_moon_straddle_palace(chart, *branch, 1)) {
            matches.push_back(StarPatternMatch{
                target.flank_name,
                "日、月分居神煞落宫两侧相邻宫（顺序不限）",
                target.nature});
        }
    }
    // GoodStar 参数化条目“命入某宫”“身居某宫”：命主星、身主星入宫。
    const std::optional<ChartBody> life_ruler =
        branch_ruler(chart.life.palace);
    if (life_ruler) {
        for (const RulerHouseTarget& target : kRulerHouseTargets) {
            const auto branch =
                branch_of_house(target.house, chart.life.palace);
            if (branch &&
                in_palace(chart, *life_ruler, {*branch})) {
                matches.push_back(StarPatternMatch{
                    target.life_name,
                    "命主星（命宫宫主）入目标人事宫",
                    target.nature});
            }
        }
    }
    const std::optional<ChartBody> self_ruler =
        branch_ruler(chart.self.palace);
    if (self_ruler) {
        for (const RulerHouseTarget& target : kRulerHouseTargets) {
            const auto branch =
                branch_of_house(target.house, chart.life.palace);
            if (branch &&
                in_palace(chart, *self_ruler, {*branch})) {
                matches.push_back(StarPatternMatch{
                    target.self_name,
                    "身主星（身宫宫主）入目标人事宫",
                    target.nature});
            }
        }
    }
    // GoodStar 参数化条目“财田官福妻嗣守某宫、入某宫”。
    for (const HouseLordPattern& pattern : kHouseLordPatterns) {
        const auto lord_branch =
            branch_of_house(pattern.lord_house, chart.life.palace);
        if (!lord_branch) {
            continue;
        }
        const auto ruler = branch_ruler(*lord_branch);
        if (!ruler) {
            continue;
        }
        const auto target_branch =
            branch_of_house(pattern.target_house, chart.life.palace);
        if (!target_branch) {
            continue;
        }
        if (in_palace(chart, *ruler, {*target_branch})) {
            matches.push_back(StarPatternMatch{
                pattern.name,
                "本宫宫主星入目标人事宫（得经、居垣、乘旺等未计）",
                pattern.nature});
        }
    }
    // GoodStar 参数化条目“财田官福妻嗣失躔垣、星殿垣”。
    for (const HouseLordDignityPattern& pattern :
         kHouseLordDignityPatterns) {
        const auto lord_branch =
            branch_of_house(pattern.lord_house, chart.life.palace);
        if (!lord_branch) {
            continue;
        }
        const auto ruler = branch_ruler(*lord_branch);
        if (!ruler) {
            continue;
        }
        const ChartBodyPosition* position = find_body(chart, *ruler);
        if (position == nullptr) {
            continue;
        }
        bool matched = false;
        switch (pattern.kind) {
            case HouseLordDignityKind::Ascend:
                matched = mansion_ruler(
                              position->mansion.mansion) ==
                          *ruler;
                break;
            case HouseLordDignityKind::InWall:
                matched = branch_ruler(position->palace) == *ruler;
                break;
            case HouseLordDignityKind::LoseMansion: {
                const auto killer = overcoming_body(*ruler);
                matched =
                    killer &&
                    mansion_ruler(position->mansion.mansion) ==
                        *killer;
                break;
            }
            case HouseLordDignityKind::LoseWall: {
                const auto killer = overcoming_body(*ruler);
                matched =
                    killer &&
                    branch_ruler(position->palace) == *killer;
                break;
            }
        }
        if (matched) {
            matches.push_back(StarPatternMatch{
                pattern.name,
                "六宫宫主星在本宿/本宫或克星宿/宫（日月按光体互换口径）",
                pattern.nature});
        }
    }
    // GoodStar 参数化条目“命临某神煞、身临某神煞”。
    std::optional<GuaqiResult> guaqi_result;
    if (context.year_stem && context.day_birth.has_value()) {
        const ChartBodyPosition* sun = find_body(chart, ChartBody::Sun);
        const ChartBodyPosition* moon = find_body(chart, ChartBody::Moon);
        if (sun != nullptr && moon != nullptr) {
            auto result = guaqi(GuaqiInput{
                *context.year_stem, *context.day_birth,
                sun->palace, moon->palace});
            if (result) {
                guaqi_result = *result;
            }
        }
    }
    for (const LifeSelfPattern& rule : kLifeSelfPatterns) {
        const EarthlyBranch palace =
            rule.self ? chart.self.palace : chart.life.palace;
        bool matched = false;
        switch (rule.source) {
            case LifeSelfSource::Table: {
                const bool year_available =
                    year_shensha_result.has_value();
                const bool month_available =
                    year_available && context.month_branch.has_value();
                const bool context_ok =
                    rule.need == LifeSelfNeed::Month
                        ? month_available
                        : rule.need == LifeSelfNeed::MonthHour
                              ? month_available &&
                                    context.hour_branch.has_value()
                              : year_available;
                if (context_ok) {
                    const auto branch = shensha_branch_of(
                        *year_shensha_result, rule.table_id);
                    matched = branch && *branch == palace;
                }
                break;
            }
            case LifeSelfSource::Guaqi:
                matched = guaqi_result &&
                          guaqi_result->lu_palace == palace;
                break;
            case LifeSelfSource::ChangSheng:
                matched =
                    year_shensha_result &&
                    (*year_shensha_result)
                            .long_life[static_cast<std::size_t>(palace)] ==
                        LongLifeStage::ChangSheng;
                break;
            case LifeSelfSource::DiWang:
                matched =
                    year_shensha_result &&
                    (*year_shensha_result)
                            .long_life[static_cast<std::size_t>(palace)] ==
                        LongLifeStage::DiWang;
                break;
        }
        if (matched) {
            matches.push_back(StarPatternMatch{
                rule.name,
                "命宫或身宫临指定神煞（合称到单项的对应见文档）",
                rule.nature});
        }
    }
    return matches;
}

}  // namespace qizheng
