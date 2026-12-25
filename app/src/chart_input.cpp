#include "chart_input.hpp"

#include <charconv>
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <sstream>
#include <string>
#include <string_view>

#include "qizheng/four_pillars.hpp"

namespace qizheng::app {
namespace {

[[nodiscard]] std::string trim(std::string_view text) {
    std::size_t begin = 0;
    std::size_t end = text.size();
    while (begin < end &&
           (text[begin] == ' ' || text[begin] == '\t' ||
            text[begin] == '\n' || text[begin] == '\r')) {
        ++begin;
    }
    while (end > begin &&
           (text[end - 1] == ' ' || text[end - 1] == '\t' ||
            text[end - 1] == '\n' || text[end - 1] == '\r')) {
        --end;
    }
    return std::string{text.substr(begin, end - begin)};
}

[[nodiscard]] bool parse_double_text(std::string_view text,
                                     double& out) {
    const std::string trimmed = trim(text);
    if (trimmed.empty()) {
        return false;
    }
    errno = 0;
    char* end = nullptr;
    const double value = std::strtod(trimmed.c_str(), &end);
    if (errno != 0 || end == trimmed.c_str() || *end != '\0' ||
        !std::isfinite(value)) {
        return false;
    }
    out = value;
    return true;
}

}  // namespace

std::expected<ParsedChartInput, std::string> parse_chart_input(
    const ChartInputDraft& draft) {
    ParsedChartInput result;
    result.time_basis = draft.time_basis;
    result.house_system = draft.house_system;
    result.day_birth = draft.day_birth;

    double latitude = 0.0;
    if (!parse_double_text(draft.latitude_text, latitude)) {
        return std::unexpected("纬度格式无效，请输入十进制度数");
    }
    if (!(latitude > -90.0 && latitude < 90.0)) {
        return std::unexpected("纬度超出范围：必须满足 -90 < 纬度 < 90");
    }
    double longitude = 0.0;
    if (!parse_double_text(draft.longitude_text, longitude)) {
        return std::unexpected("经度格式无效，请输入十进制度数");
    }
    if (!(longitude >= -180.0 && longitude <= 180.0)) {
        return std::unexpected(
            "经度超出范围：必须在 -180 到 180 之间");
    }
    result.location = qizheng::GeoLocation{latitude, longitude};

    const std::string time_text = trim(draft.time_text);
    if (!time_text.empty()) {
        auto civil = parse_civil_time(time_text);
        if (!civil) {
            return std::unexpected("时刻格式无效：" + civil.error());
        }
        auto jd = resolve_civil_time(*civil, draft.time_basis);
        if (!jd) {
            return std::unexpected("时刻换算失败：" + jd.error());
        }
        result.time_given = true;
        result.civil_time = *civil;
        result.time_jd = *jd;
    }

    const std::string local_time_text = trim(draft.local_time_text);
    if (!local_time_text.empty()) {
        auto civil = parse_civil_time(local_time_text);
        if (!civil) {
            return std::unexpected("四柱用时格式无效：" + civil.error());
        }
        auto pillars = qizheng::four_pillars(*civil);
        if (!pillars) {
            return std::unexpected("四柱用时无效：" + pillars.error());
        }
        result.local_time_given = true;
        result.local_time = *civil;
        result.four_pillars = *pillars;
    }
    const std::string flow_age_text = trim(draft.flow_age_text);
    if (!flow_age_text.empty()) {
        int flow_age = 0;
        const char* begin = flow_age_text.data();
        const char* end = begin + flow_age_text.size();
        const auto parsed =
            std::from_chars(begin, end, flow_age);
        if (parsed.ec != std::errc() || parsed.ptr != end ||
            flow_age < 1) {
            return std::unexpected(
                "流年虚岁无效：请输入正整数");
        }
        result.flow_age = flow_age;
    }
    const std::string return_target_text =
        trim(draft.return_target_text);
    if (!return_target_text.empty()) {
        auto civil = parse_civil_time(return_target_text);
        if (!civil) {
            return std::unexpected("返照目标时刻格式无效：" +
                                   civil.error());
        }
        auto jd = resolve_civil_time(*civil, draft.time_basis);
        if (!jd) {
            return std::unexpected("返照目标换算失败：" + jd.error());
        }
        result.return_target_given = true;
        result.return_target = *civil;
        result.return_target_jd = *jd;
    }
    const std::string target_time_text =
        trim(draft.target_time_text);
    if (!target_time_text.empty()) {
        auto civil = parse_civil_time(target_time_text);
        if (!civil) {
            return std::unexpected("目标时刻格式无效：" +
                                   civil.error());
        }
        auto jd = resolve_civil_time(*civil, draft.time_basis);
        if (!jd) {
            return std::unexpected("目标时刻换算失败：" + jd.error());
        }
        result.target_time_given = true;
        result.target_time = *civil;
        result.target_time_jd = *jd;
    }
    return result;
}

std::expected<ParsedPartnerInput, std::string> parse_partner_input(
    const PartnerInputDraft& draft) {
    ParsedPartnerInput result;
    const std::string time_text = trim(draft.time_text);
    if (!time_text.empty()) {
        auto civil = parse_civil_time(time_text);
        if (!civil) {
            return std::unexpected("第二盘时刻格式无效：" +
                                   civil.error());
        }
        auto jd = resolve_civil_time(*civil, draft.time_basis);
        if (!jd) {
            return std::unexpected("第二盘时刻换算失败：" +
                                   jd.error());
        }
        result.time_given = true;
        result.time = *civil;
        result.time_jd = *jd;
    }
    const std::string latitude_text = trim(draft.latitude_text);
    if (!latitude_text.empty()) {
        double latitude = 0.0;
        if (!parse_double_text(latitude_text, latitude)) {
            return std::unexpected(
                "第二盘纬度格式无效，请输入十进制度数");
        }
        if (!(latitude > -90.0 && latitude < 90.0)) {
            return std::unexpected(
                "第二盘纬度超出范围：必须满足 -90 < 纬度 < 90");
        }
        result.latitude_deg = latitude;
    }
    const std::string longitude_text = trim(draft.longitude_text);
    if (!longitude_text.empty()) {
        double longitude = 0.0;
        if (!parse_double_text(longitude_text, longitude)) {
            return std::unexpected(
                "第二盘经度格式无效，请输入十进制度数");
        }
        if (!(longitude >= -180.0 && longitude <= 180.0)) {
            return std::unexpected(
                "第二盘经度超出范围：必须在 -180 到 180 之间");
        }
        result.longitude_deg = longitude;
    }
    return result;
}

std::expected<ParsedCompositeInput, std::string>
parse_composite_input(const CompositeInputDraft& draft) {
    ParsedCompositeInput result;
    result.use_reference_place = draft.use_reference_place;
    const std::string latitude_text = trim(draft.latitude_text);
    const std::string longitude_text = trim(draft.longitude_text);
    if (latitude_text.empty() != longitude_text.empty()) {
        return std::unexpected("参考地点纬度与经度须同时填写");
    }
    if (!latitude_text.empty()) {
        double latitude = 0.0;
        if (!parse_double_text(latitude_text, latitude)) {
            return std::unexpected(
                "参考地点纬度格式无效，请输入十进制度数");
        }
        if (!(latitude > -90.0 && latitude < 90.0)) {
            return std::unexpected(
                "参考地点纬度超出范围：必须满足 -90 < 纬度 < 90");
        }
        double longitude = 0.0;
        if (!parse_double_text(longitude_text, longitude)) {
            return std::unexpected(
                "参考地点经度格式无效，请输入十进制度数");
        }
        if (!(longitude >= -180.0 && longitude <= 180.0)) {
            return std::unexpected(
                "参考地点经度超出范围：必须在 -180 到 180 之间");
        }
        result.reference_location =
            qizheng::GeoLocation{latitude, longitude};
    }
    if (draft.use_reference_place && !result.reference_location) {
        return std::unexpected(
            "参考地点宫头法需要填写参考地点纬度与经度");
    }
    return result;
}

std::expected<ParsedTransitSearchInput, std::string>
parse_transit_search_input(const TransitSearchDraft& draft,
                           qizheng::CivilTimeBasis basis) {
    ParsedTransitSearchInput result;
    result.time_basis = basis;
    if (draft.body_index >= qizheng::western::kBodyCount) {
        return std::unexpected("流年星体编号无效");
    }
    const std::string start_text = trim(draft.start_text);
    if (start_text.empty()) {
        return std::unexpected("起始时刻格式无效：请填写起始时刻");
    }
    auto start = parse_civil_time(start_text);
    if (!start) {
        return std::unexpected("起始时刻格式无效：" + start.error());
    }
    auto start_jd = resolve_civil_time(*start, basis);
    if (!start_jd) {
        return std::unexpected("起始时刻换算失败：" + start_jd.error());
    }
    const std::string end_text = trim(draft.end_text);
    if (end_text.empty()) {
        return std::unexpected("结束时刻格式无效：请填写结束时刻");
    }
    auto end = parse_civil_time(end_text);
    if (!end) {
        return std::unexpected("结束时刻格式无效：" + end.error());
    }
    auto end_jd = resolve_civil_time(*end, basis);
    if (!end_jd) {
        return std::unexpected("结束时刻换算失败：" + end_jd.error());
    }
    if (end_jd->jd_tdb < start_jd->jd_tdb) {
        return std::unexpected("结束时刻须不早于起始时刻");
    }
    result.start = *start;
    result.end = *end;
    result.start_jd = *start_jd;
    result.end_jd = *end_jd;
    result.body_index = draft.body_index;
    result.transit_body =
        qizheng::western::kBodyOrder[draft.body_index];
    return result;
}

std::string format_coordinate(double degrees) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(4) << degrees;
    return out.str();
}

}  // namespace qizheng::app
