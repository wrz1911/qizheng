// qizheng time-scale public API.
//
// 具体实现、闰秒表、GoodStar ΔT 年表与 GoodStar 数据表已下沉到
// tyme4cpp 1.3.0 的 tyme::time（见 ../tyme4cpp/tyme/time/time.h 与
// docs/TIME-SCALES.md）。本文件只做 qizheng 公共类型到 tyme::time 的
// 转换，保持 qizheng/time.hpp 的既有 API、错误与数值行为不变。

#include "qizheng/time.hpp"

#include <string>
#include <utility>

#include "tyme/time/time.h"

namespace qizheng {
namespace {

[[nodiscard]] tyme::time::CivilDateTime to_tyme(
    const CivilDateTime& value) noexcept {
    return tyme::time::CivilDateTime{
        value.year,
        value.month,
        value.day,
        value.hour,
        value.minute,
        value.second,
    };
}

[[nodiscard]] CivilDateTime from_tyme(
    const tyme::time::CivilDateTime& value) noexcept {
    return CivilDateTime{
        value.year,
        value.month,
        value.day,
        value.hour,
        value.minute,
        value.second,
    };
}

[[nodiscard]] tyme::time::CivilTimeBasis to_tyme(
    CivilTimeBasis basis) noexcept {
    switch (basis) {
        case CivilTimeBasis::Utc:
            return tyme::time::CivilTimeBasis::Utc;
        case CivilTimeBasis::Ut1:
            return tyme::time::CivilTimeBasis::Ut1;
    }
    // 未定义枚举值不属于公共契约；按 UT1 处理是最保守的历史路径。
    return tyme::time::CivilTimeBasis::Ut1;
}

}  // namespace

std::expected<double, std::string>
tt_jd_from_civil(const CivilDateTime& civil, CivilTimeBasis basis) {
    return tyme::time::tt_jd_from_civil(to_tyme(civil),
                                        to_tyme(basis));
}

std::expected<double, std::string>
tdb_jd_from_civil(const CivilDateTime& civil, CivilTimeBasis basis) {
    return tyme::time::tdb_jd_from_civil(to_tyme(civil),
                                         to_tyme(basis));
}

std::expected<double, std::string>
ut1_jd_from_civil(const CivilDateTime& civil, CivilTimeBasis basis) {
    return tyme::time::ut1_jd_from_civil(to_tyme(civil),
                                         to_tyme(basis));
}

double tdb_minus_tt_seconds(double jd_tt) noexcept {
    return tyme::time::tdb_minus_tt_seconds(jd_tt);
}

std::expected<double, std::string> tt_jd_from_tdb(double jd_tdb) {
    return tyme::time::tt_jd_from_tdb(jd_tdb);
}

std::expected<double, std::string> tt_jd_from_ut1(double jd_ut1) {
    return tyme::time::tt_jd_from_ut1(jd_ut1);
}

std::expected<double, std::string> tdb_jd_from_ut1(double jd_ut1) {
    return tyme::time::tdb_jd_from_ut1(jd_ut1);
}

std::expected<double, std::string> ut1_jd_from_tdb(double jd_tdb) {
    return tyme::time::ut1_jd_from_tdb(jd_tdb);
}

std::expected<CivilDateTime, std::string>
civil_from_ut1_jd(double jd_ut1) {
    const auto result = tyme::time::civil_from_ut1_jd(jd_ut1);
    if (!result) {
        return std::unexpected(result.error());
    }
    return from_tyme(*result);
}

}  // namespace qizheng
