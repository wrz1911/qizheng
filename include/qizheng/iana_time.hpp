#pragma once

// IANA TZif（tzfile）时区数据读取与本地/UTC 民用时换算。解析实现位于
// tyme4cpp 1.5.0 的 tyme::time（tyme/time/tzif.h）；本头只暴露 qizheng
// 自有类型，不暴露 tyme 类型。不内置时区数据库：调用方按自身许可提供
// TZif 文件（如系统 /usr/share/zoneinfo 下的文件）。

#include <cstdint>
#include <expected>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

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

/// 默认 IANA TZif 搜索目录（Linux 标准位置；不读取环境变量，不随附数据）。
[[nodiscard]] std::vector<std::string>
default_iana_zone_search_dirs();

/// IANA 时区名解析与列表选项；`max_name_length` 默认 128，须在 [1, 1024]。
struct IanaZonePathOptions {
    std::vector<std::string> search_dirs = default_iana_zone_search_dirs();
    std::size_t max_name_length = 128;
};

/// 校验 IANA 时区名称是否安全合法（非空、总长 <= `max_name_length`、1..8 段、
/// 段长 1..64、每段以 ASCII 字母/数字开头，其余字符限 ASCII 字母数字与 `._+-`，
/// 不含反斜杠/空格/控制字符/非 ASCII，拒绝 `.`、`..` 开头段与绝对路径）。
/// 覆盖 `Etc/GMT+8`、`GMT0`、`EST5EDT` 等向后兼容名；错误带
/// `IANA time zone name` 前缀。
[[nodiscard]] std::expected<void, std::string>
validate_iana_time_zone_name(std::string_view name,
                             std::size_t max_name_length = 128);

/// 按名称在 `options.search_dirs` 中解析真实存在的 TZif 文件路径。
/// 仅接受普通文件、首 4 字节为 `TZif`（RFC 8536/9636 magic），且 canonical
/// 路径必须位于对应 canonical 搜索目录之内（防 `..` 或符号链接逃逸）；
/// 找不到或全部目录无效时报错。错误带 `IANA time zone` 前缀。
[[nodiscard]] std::expected<std::string, std::string>
resolve_iana_time_zone_path(std::string_view name,
                            const IanaZonePathOptions& options = {});

/// 枚举搜索目录下全部合法 IANA 时区名称（排序去重）。
/// 跳过 `posix/`、`right/` 子树、`localtime`、`posixrules`、非 TZif 文件、
/// 不通过名称校验的名称与逃逸出搜索目录的符号链接；指向目录内合法 TZif
/// 的别名符号链接（如 `PRC`）会被收录。至少一个搜索目录存在才返回列表，
/// 否则报错。错误带 `IANA time zone` 前缀。
[[nodiscard]] std::expected<std::vector<std::string>, std::string>
list_iana_time_zone_names(
    const IanaZonePathOptions& options = {});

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

    /// 按 IANA 时区名（如 `Asia/Shanghai`）在搜索目录中安全定位 TZif 文件并加载。
    [[nodiscard]] static std::expected<IanaTimeZone, std::string>
    load_named(std::string_view name,
               const IanaZonePathOptions& options = {});

private:
    struct Impl;
    explicit IanaTimeZone(std::shared_ptr<const Impl> impl) noexcept;
    std::shared_ptr<const Impl> impl_;
};


/// 儒略日所用的 UTC/UT1 换算基准。
enum class IanaJulianBasis : std::uint8_t {
    /// 1972-01-01 起：按已知闰秒表的 UTC 与 TT/UT1/TDB 精确换算。
    UtcLeapSeconds,
    /// 1972-01-01 前：无 UTC 闰秒表，历史民用时减偏移后按 UT1 近似处理。
    Ut1Approximation,
};

[[nodiscard]] std::string_view
iana_julian_basis_name(IanaJulianBasis basis) noexcept;

/// 本地民用时与天文儒略日的换算结果。
struct IanaAstroTime {
    /// 实际对应的本地民用时（`ShiftForward` 缺口处理时为顺延后本地时）。
    CivilDateTime local{};
    /// 对应 UTC 民用时（`UtcLeapSeconds`）或等效偏移基准民用时（`Ut1Approximation`，
    /// 此时不冒充 UTC，按 UT1 解释）。
    CivilDateTime utc{};
    /// 本地相对基准民用时的偏移秒（`UTC + offset = local`；历史 LMT 可为非整分钟秒）。
    int offset_seconds = 0;
    bool daylight_saving = false;
    IanaJulianBasis julian_basis = IanaJulianBasis::UtcLeapSeconds;
    double jd_ut1 = 0.0;
    double jd_tt = 0.0;
    double jd_tdb = 0.0;
};

/// 把 IANA 时区本地民用时（显式消歧选项）换算为 UT1/TT/TDB 儒略日。
/// 对应时刻 >= 1972-01-01 用 `CivilTimeBasis::Utc`（闰秒表）；< 1972-01-01 用
/// `CivilTimeBasis::Ut1` 离线 ΔT 模型并标记 `Ut1Approximation`。错误带
/// `IANA time zone astro` 前缀。不读取系统时钟。见 ADR-0571。
[[nodiscard]] std::expected<IanaAstroTime, std::string>
iana_local_to_astro_time(const IanaTimeZone& zone,
                         const CivilDateTime& local,
                         const LocalTimeOptions& options = {});

/// 把天文 TDB 儒略日换算到指定 IANA 时区的本地民用时（保留小数秒精度）。
/// 由 `ut1_jd_from_tdb`/`tt_jd_from_tdb` 反推；>= 1972-01-01 通过不动点迭代
/// 精确反解闰秒表对应的 UTC 民用时（收敛残差 < 1e-4 秒），再查时区偏移并
/// 按纯日历平移恢复本地小数秒。1972 前显式采用 `Ut1Approximation`。
/// 不调用星历或系统时钟。错误带 `IANA time zone astro` 前缀。见 ADR-0571。
[[nodiscard]] std::expected<IanaAstroTime, std::string>
iana_astro_time_from_tdb(double jd_tdb, const IanaTimeZone& zone);

}  // namespace qizheng
