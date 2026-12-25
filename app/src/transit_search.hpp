#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>
#include <vector>

#include "qizheng/ephemeris.hpp"
#include "qizheng/western.hpp"
#include "chart_input.hpp"

namespace qizheng::app {

/// 流年搜索面板每页显示的事件行数。
inline constexpr std::size_t kTransitSearchPageSize = 12;

/// 日期范围搜索的展示结果：摘要与按时间升序的事件行；事件时间显示为
/// UT1，输入时刻按 `ParsedTransitSearchInput::time_basis` 解释。
struct TransitSearchResult {
    std::string summary;
    std::vector<std::string> rows;
};

/// 共用的日期范围搜索面板当前模式。
enum class TransitSearchMode : std::uint8_t {
    Transit,
    Progression,
    SolarArc,
};

[[nodiscard]] constexpr std::string_view transit_search_mode_id(
    TransitSearchMode mode) noexcept {
    switch (mode) {
        case TransitSearchMode::Transit: return "transit";
        case TransitSearchMode::Progression: return "progression";
        case TransitSearchMode::SolarArc: return "solar_arc";
    }
    return "none";
}

/// 已提交的流年搜索设置与结果；由主程序持有，面板打开时用于预填并展示。
struct TransitSearchCurrent {
    bool has_result = false;
    /// 最近一次成功搜索的模式。
    TransitSearchMode mode = TransitSearchMode::Transit;
    std::string start_text;
    std::string end_text;
    qizheng::CivilTimeBasis time_basis = qizheng::CivilTimeBasis::Utc;
    std::size_t body_index = 0;
    std::string summary;
    std::vector<std::string> rows;
};

/// 调用 `western::find_transit_aspects` 搜索单个流年星体对本命十曜的
/// 精确主要相位，并把事件格式化为面板/结果行；不按容许度筛选。
[[nodiscard]] std::expected<TransitSearchResult, std::string>
make_transit_search_result(const qizheng::EphemerisProvider& provider,
                           const qizheng::western::Chart& natal,
                           const ParsedTransitSearchInput& input);

/// 调用 `western::find_progression_aspects` 搜索单个次限推运星体对本命
/// 十曜的精确主要相位，并把目标日期/年龄格式化为面板结果行。
///
/// 应用层与推运页一致启用逆向次限（`allow_converse=true`），目标范围
/// 可以早于本命；搜索结果以“推运”与“推”前缀区分于流年搜索。
[[nodiscard]] std::expected<TransitSearchResult, std::string>
make_progression_search_result(
    const qizheng::EphemerisProvider& provider,
    const qizheng::western::Chart& natal,
    const ParsedTransitSearchInput& input);

/// 调用 `western::find_solar_arc_aspects` 搜索单个太阳弧方向星体对本命
/// 十曜的精确主要相位，并把目标日期/太阳弧格式化为面板结果行。
///
/// 与太阳弧盘一致，目标日期不得早于本命；搜索结果以“太阳弧”与“弧”
/// 前缀区分于流年、推运搜索。
[[nodiscard]] std::expected<TransitSearchResult, std::string>
make_solar_arc_search_result(
    const qizheng::EphemerisProvider& provider,
    const qizheng::western::Chart& natal,
    const ParsedTransitSearchInput& input);

}  // namespace qizheng::app
