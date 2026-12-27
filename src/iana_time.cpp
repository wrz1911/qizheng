// qizheng IANA TZif 时区公共 API 适配层。
//
// 解析与换算位于 tyme4cpp 1.5.0 的 tyme::time（tyme/time/tzif.h）。本文件
// 只做 qizheng 公共类型与 tyme::time 的转换，不内置时区数据。

#include "qizheng/iana_time.hpp"

#include <cstdint>
#include <memory>
#include <string>
#include <utility>

#include "tyme/time/tzif.h"

namespace qizheng {

struct IanaTimeZone::Impl {
    tyme::time::TzifZone zone;
};

namespace {

[[nodiscard]] tyme::time::CivilDateTime to_tyme(
    const CivilDateTime& value) noexcept {
    return tyme::time::CivilDateTime{
        value.year, value.month, value.day,
        value.hour,   value.minute, value.second,
    };
}

[[nodiscard]] CivilDateTime from_tyme(
    const tyme::time::CivilDateTime& value) noexcept {
    return CivilDateTime{
        value.year, value.month, value.day,
        value.hour, value.minute, value.second,
    };
}

[[nodiscard]] tyme::time::LocalTimeAmbiguity to_tyme(
    LocalTimeAmbiguity value) noexcept {
    return static_cast<tyme::time::LocalTimeAmbiguity>(
        static_cast<std::uint8_t>(value));
}

[[nodiscard]] tyme::time::LocalTimeGap to_tyme(
    LocalTimeGap value) noexcept {
    return static_cast<tyme::time::LocalTimeGap>(
        static_cast<std::uint8_t>(value));
}

[[nodiscard]] tyme::time::LocalTimeOptions to_tyme(
    const LocalTimeOptions& value) noexcept {
    return tyme::time::LocalTimeOptions{
        to_tyme(value.ambiguity),
        to_tyme(value.gap),
    };
}

[[nodiscard]] IanaTimeConversion from_tyme(
    const tyme::time::TzifConversion& value) noexcept {
    return IanaTimeConversion{
        from_tyme(value.local),
        from_tyme(value.utc),
        value.offset_seconds,
        value.daylight_saving,
    };
}

}  // namespace

IanaTimeZone::IanaTimeZone(
    std::shared_ptr<const Impl> impl) noexcept
    : impl_(std::move(impl)) {}

std::expected<IanaTimeZone, std::string>
IanaTimeZone::load(const std::string& path) {
    auto parsed = tyme::time::load_tzif_file(path);
    if (!parsed) {
        return std::unexpected(parsed.error());
    }
    return IanaTimeZone(std::make_shared<const Impl>(
        Impl{std::move(*parsed)}));
}

std::expected<IanaTimeConversion, std::string>
IanaTimeZone::utc_to_local(
    const CivilDateTime& utc) const {
    if (!impl_) {
        return std::unexpected(
            "iana time zone is not loaded");
    }
    const auto result =
        tyme::time::tzif_utc_to_local(
            to_tyme(utc), impl_->zone);
    if (!result) {
        return std::unexpected(result.error());
    }
    return from_tyme(*result);
}

std::expected<IanaTimeConversion, std::string>
IanaTimeZone::local_to_utc(
    const CivilDateTime& local,
    const LocalTimeOptions& options) const {
    if (!impl_) {
        return std::unexpected(
            "iana time zone is not loaded");
    }
    const auto result =
        tyme::time::tzif_local_to_utc(
            to_tyme(local), impl_->zone, to_tyme(options));
    if (!result) {
        return std::unexpected(result.error());
    }
    return from_tyme(*result);
}

}  // namespace qizheng
