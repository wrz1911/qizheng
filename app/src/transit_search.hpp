#pragma once

#include <cstddef>
#include <expected>
#include <string>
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

/// 已提交的流年搜索设置与结果；由主程序持有，面板打开时用于预填并展示。
struct TransitSearchCurrent {
    bool has_result = false;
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

}  // namespace qizheng::app
