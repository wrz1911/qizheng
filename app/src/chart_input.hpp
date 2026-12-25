#pragma once

#include <expected>
#include <cstddef>
#include <optional>
#include <string>

#include "qizheng/four_pillars.hpp"
#include "qizheng/geo.hpp"
#include "qizheng/time.hpp"
#include "qizheng/western.hpp"
#include "time_input.hpp"

namespace qizheng::app {

/// 应用当前采用的星盘/四柱时间、地点、宫制、昼夜与流年虚岁；由主程序
/// 在输入面板打开时读取，并用于视图计算与 LAP 状态投影。
struct ChartInputCurrent {
    bool has_civil_time = false;
    std::string civil_time_text;
    qizheng::CivilTimeBasis time_basis = qizheng::CivilTimeBasis::Utc;
    /// 四柱用时（北京时间口径）；为空表示沿用显式年/月/时柱。
    std::string local_time_text;
    /// 已提交四柱；仅当 local_time_text 非空时存在。
    std::optional<qizheng::FourPillars> four_pillars;
    qizheng::GeoLocation location{};
    qizheng::western::HouseSystem house_system =
        qizheng::western::HouseSystem::Placidus;
    /// 卦气所用的昼生/夜生；默认昼生。
    bool day_birth = true;
    /// 当前流年虚岁；未选择时不标流年。
    std::optional<int> flow_age;
    /// 当前活动的显式年柱、月支、时支文本；供面板步进按钮在字段为空时
    /// 作为起点。四柱用时启用时为四柱推算值，但对应字段仍被忽略。
    std::string current_year_pillar_text;
    std::string current_month_branch_text;
    std::string current_hour_branch_text;
    /// 返照目标时刻文本；空表示取本命后的下一返照。
    std::string return_target_text;
    /// 共享目标时刻文本；流年盘作流年时刻，推运盘作推运目标日期；
    /// 空表示取星盘时刻。
    std::string target_time_text;
};

/// 输入面板的草稿字段；星盘时刻为空表示保持当前 TDB/UT1，四柱用时为空
/// 表示沿用显式年/月/时柱。
struct ChartInputDraft {
    std::string time_text;
    qizheng::CivilTimeBasis time_basis = qizheng::CivilTimeBasis::Utc;
    /// 可选的四柱用时；为空表示沿用显式年/月/时柱。
    std::string local_time_text;
    /// 显式年柱文本（如“甲子”）；为空表示沿用当前年柱；
    /// 四柱用时非空时忽略。
    std::string year_pillar_text;
    /// 显式月支文本（如“寅”）；为空表示沿用当前月支；
    /// 四柱用时非空时忽略。
    std::string month_branch_text;
    /// 显式时支文本（如“戌”）；为空表示沿用当前时支；
    /// 四柱用时非空时忽略。
    std::string hour_branch_text;
    std::string latitude_text;
    std::string longitude_text;
    qizheng::western::HouseSystem house_system =
        qizheng::western::HouseSystem::Placidus;
    /// 卦气所用的昼生/夜生；默认昼生。
    bool day_birth = true;
    /// 当前流年虚岁文本；空表示不标流年。
    std::string flow_age_text;
    /// 返照目标时刻文本；空表示取本命后的下一返照。
    std::string return_target_text;
    /// 共享目标时刻文本；流年盘作流年时刻，推运盘作推运目标日期；
    /// 空表示取星盘时刻。
    std::string target_time_text;
};

/// 经校验和换算后的输入。
struct ParsedChartInput {
    bool time_given = false;
    qizheng::CivilDateTime civil_time{};
    qizheng::CivilTimeBasis time_basis = qizheng::CivilTimeBasis::Utc;
    CivilTimeJd time_jd{};
    bool local_time_given = false;
    qizheng::CivilDateTime local_time{};
    qizheng::FourPillars four_pillars{};
    /// 直接输入的年柱；仅在四柱用时留空时存在。
    std::optional<qizheng::Pillar> year_pillar;
    /// 直接输入的月支；仅在四柱用时留空时存在。
    std::optional<qizheng::EarthlyBranch> month_branch;
    /// 直接输入的时支；仅在四柱用时留空时存在。
    std::optional<qizheng::EarthlyBranch> hour_branch;
    qizheng::GeoLocation location{};
    qizheng::western::HouseSystem house_system =
        qizheng::western::HouseSystem::Placidus;
    bool day_birth = true;
    std::optional<int> flow_age;
    bool return_target_given = false;
    qizheng::CivilDateTime return_target{};
    CivilTimeJd return_target_jd{};
    bool target_time_given = false;
    qizheng::CivilDateTime target_time{};
    CivilTimeJd target_time_jd{};
};

/// 解析输入草稿：经纬度必须是有限数值且在地理范围内；时刻非空时按
/// 所选民用时基准换算为 TDB/UT1，空时刻不要求换算；四柱用时非空时
/// 按北京时间口径推算四柱，空值表示沿用显式年/月/时柱；四柱用时留空时，
/// 可直接输入年柱、月支与时支，未填写的部分沿用当前值；流年虚岁非空时
/// 必须是正整数（具体上界由当前大限区间验证）；返照目标时刻非空时按
/// 同一时间基准换算为 TDB/UT1；目标时刻同理，空值表示取星盘时刻。
[[nodiscard]] std::expected<ParsedChartInput, std::string>
parse_chart_input(const ChartInputDraft& draft);

/// 解析显式年柱文本（中文或拼音），用于面板步进按钮。
[[nodiscard]] std::expected<qizheng::Pillar, std::string>
parse_year_pillar(std::string_view text);

/// 解析月支/时支文本（中文或拼音），无效时返回空。
[[nodiscard]] std::optional<qizheng::EarthlyBranch>
parse_branch(std::string_view text);

/// 第二盘（组合盘/关系盘）面板当前已提交的覆盖值；空文本表示沿用第一盘。
/// `time_jd_override` 表示当前第二盘时刻来自成对的原始 JD（命令行输入），
/// 面板时刻留空时保持该 JD 时刻而不是改为沿用第一盘。
struct PartnerInputCurrent {
    std::string time_text;
    qizheng::CivilTimeBasis time_basis = qizheng::CivilTimeBasis::Utc;
    std::string latitude_text;
    std::string longitude_text;
    bool time_jd_override = false;
};

/// 第二盘面板的草稿字段；空文本表示沿用第一盘（或对 JD 覆盖值保持不变）。
struct PartnerInputDraft {
    std::string time_text;
    qizheng::CivilTimeBasis time_basis = qizheng::CivilTimeBasis::Utc;
    std::string latitude_text;
    std::string longitude_text;
};

/// 经校验的第二盘输入；空坐标表示沿用第一盘对应坐标。
struct ParsedPartnerInput {
    bool time_given = false;
    qizheng::CivilDateTime time{};
    CivilTimeJd time_jd{};
    std::optional<double> latitude_deg;
    std::optional<double> longitude_deg;
};

/// 解析第二盘面板草稿：时刻非空时按给定基准换算为 TDB/UT1；纬度/经度
/// 非空时必须是范围内的有限十进制度数，空值表示沿用第一盘。
[[nodiscard]] std::expected<ParsedPartnerInput, std::string>
parse_partner_input(const PartnerInputDraft& draft);

/// 组合盘宫头法的当前设置：参考地点法需要已保存的参考地点。
struct CompositeInputCurrent {
    bool use_reference_place = false;
    bool has_reference_location = false;
    qizheng::GeoLocation reference_location{};
    /// 当前第一盘/第二盘生效地点，供面板“取第一/第二盘地点”预设使用。
    qizheng::GeoLocation first_location{};
    qizheng::GeoLocation second_location{};
};

/// 组合盘宫头法面板的草稿字段；参考地点在参考地点法下必填。
struct CompositeInputDraft {
    bool use_reference_place = false;
    std::string latitude_text;
    std::string longitude_text;
};

/// 经校验的组合盘宫头法输入；中点法可没有参考地点。
struct ParsedCompositeInput {
    bool use_reference_place = false;
    std::optional<qizheng::GeoLocation> reference_location;
};

/// 解析组合盘宫头法草稿：参考地点经纬度必须同时为空或同时给出；非空时
/// 必须是范围内的有限十进制度数。选择参考地点法时必须填写参考地点；中点
/// 法不使用参考地点，但非空字段仍会校验并保存，便于稍后切换回参考地点法。
[[nodiscard]] std::expected<ParsedCompositeInput, std::string>
parse_composite_input(const CompositeInputDraft& draft);

/// 流年日期范围搜索面板的草稿字段；起止时刻均必填，星体取十曜序号。
struct TransitSearchDraft {
    std::string start_text;
    std::string end_text;
    std::size_t body_index = 0;
};

/// 经校验的流年搜索输入；起止时刻按调用方给出的民用时基准换算为
/// TDB/UT1，星体为 `western::kBodyOrder` 中的十曜。
struct ParsedTransitSearchInput {
    qizheng::CivilTimeBasis time_basis = qizheng::CivilTimeBasis::Utc;
    qizheng::CivilDateTime start{};
    qizheng::CivilDateTime end{};
    CivilTimeJd start_jd{};
    CivilTimeJd end_jd{};
    std::size_t body_index = 0;
    qizheng::Body transit_body = qizheng::Body::Sun;
};

/// 解析流年搜索草稿：起止时刻必填且使用与星盘相同的民用时格式，
/// 结束时刻不得早于起始时刻；星体序号必须为十曜之一。
[[nodiscard]] std::expected<ParsedTransitSearchInput, std::string>
parse_transit_search_input(const TransitSearchDraft& draft,
                           qizheng::CivilTimeBasis basis);

/// 面板预填使用的坐标显示，固定四位小数。
[[nodiscard]] std::string format_coordinate(double degrees);

}  // namespace qizheng::app
