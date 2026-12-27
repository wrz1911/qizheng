#pragma once

// IANA TZif（tzfile）时区数据读取与本地/UTC 民用时换算。解析实现位于
// tyme4cpp 1.5.0 的 tyme::time（tyme/time/tzif.h）；本头只暴露 qizheng
// 自有类型，不暴露 tyme 类型。不内置时区数据库：调用方按自身许可提供
// TZif 文件（如系统 /usr/share/zoneinfo 下的文件）。

#include <cstdint>
#include <expected>
#include <memory>
#include <string>

#include "qizheng/local_time.hpp"
#include "qizheng/time.hpp"

namespace qizheng {

/// 一次 IANA 时区本地/UTC 换算结果；偏移为秒（保留历史 LMT 的秒级
/// 偏移，如某些时区 1880 年代的 -17762 秒）。
struct IanaTimeConversion {
    CivilDateTime local{};
    CivilDateTime utc{};
    /// UTC + 偏移 = local（秒）。
    int offset_seconds = 0;
    bool daylight_saving = false;
};

/// 已解析的 IANA TZif 时区句柄；不可变，可复制共享同一份解析数据。
///
/// 只能通过 `load` 得到；不缓存全局数据、不访问网络或系统时区环境变量。
class IanaTimeZone {
public:
    /// 读取并解析 TZif 文件（如 `/usr/share/zoneinfo/Asia/Shanghai`）。
    ///
    /// 文件打开/解析失败或 TZif 语法不支持时返回错误（带 `tzif` 上下文
    /// 的原样错误）。每次调用都重新读取文件，不缓存。
    [[nodiscard]] static std::expected<IanaTimeZone, std::string>
    load(const std::string& path);

    /// 把 UTC 民用时按该时区换算为本地民用时。
    ///
    /// 输入校验、输出年份范围（1..3000）与底层 TZif 换算一致；返回本地
    /// 与 UTC 民用时、实际偏移秒与夏令时状态。错误原样透传。
    [[nodiscard]] std::expected<IanaTimeConversion, std::string>
    utc_to_local(const CivilDateTime& utc) const;

    /// 把本地民用时按该时区换算为 UTC 民用时。
    ///
    /// 重复本地时（夏令时结束）按 `options.ambiguity` 消歧，缺失本地时
    /// （夏令时开始）按 `options.gap` 处理；默认均拒绝。错误原样透传。
    [[nodiscard]] std::expected<IanaTimeConversion, std::string>
    local_to_utc(const CivilDateTime& local,
                 const LocalTimeOptions& options = {}) const;

private:
    struct Impl;
    explicit IanaTimeZone(std::shared_ptr<const Impl> impl) noexcept;
    std::shared_ptr<const Impl> impl_;
};

}  // namespace qizheng
