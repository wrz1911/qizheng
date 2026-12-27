# ADR-0295：IANA TZif 时区数据适配

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `include/qizheng/iana_time.hpp`、
  `src/iana_time.cpp`（加入 `qizheng_core`）与 `tests/time_test.cpp` 测试块；
  新增 `IanaTimeConversion`、`IanaTimeZone`（`load`/`utc_to_local`/
  `local_to_utc`）；qizheng 构建要求 tyme4cpp ≥ 1.5.0；不修改 `Chart`、
  既有 `local_time` API、应用界面或 LAP
- 范围：`include/qizheng/iana_time.hpp`、`src/iana_time.cpp`、`CMakeLists.txt`、
  `tests/time_test.cpp`、`docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、
  `README.md`、`AGENTS.md`；解析与换算实现位于 tyme4cpp 1.5.0 的
  `tyme/time/tzif.h`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0277](0277-local-time-rule-conversion.md) 的显式时区规则，
  以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“内置时区数据库/
  历史变更”缺口；tyme4cpp 1.5.0 已提供 TZif 解析与本地/UTC 换算
- 决定：以薄适配层接入 IANA TZif：调用方提供 TZif 文件路径，
  `IanaTimeZone` 持有解析后的不可变数据；偏移为秒；不暴露 tyme 类型；
  不内置 tzdata；不缓存文件

## 背景

ADR-0277 提供了调用方显式给出偏移与切换点的规则换算，但无法表达历史
时区变更、秒级 LMT 偏移与 IANA 数据中的不规则切换；缺口清单的“内置
时区数据库/历史变更”仍未解决。tyme4cpp 1.5.0 新增了 TZif v1–v4 解析
与 POSIX TZ 尾部规则，qizheng 需要在不暴露底层类型、不内置数据的前提下
把它接到领域层。

## 决定

1. 新增 `include/qizheng/iana_time.hpp`（`qizheng_core`）：
   - `IanaTimeConversion { CivilDateTime local; CivilDateTime utc;
     int offset_seconds; bool daylight_saving; }`：偏移为秒，保留历史
     LMT 的秒级偏移；
   - `class IanaTimeZone`：不可变句柄，复制共享同一解析数据；
     `static load(path)` 读取并解析 TZif 文件（每次重新读取，不缓存）；
     `utc_to_local(utc)` 与 `local_to_utc(local, options)` 换算；
   - 只暴露 qizheng 自有类型（`CivilDateTime`、`LocalTimeOptions`），
     不暴露 tyme 类型；隐藏实现（`Impl`）保存解析结果。
2. `src/iana_time.cpp` 做 `CivilDateTime`/`LocalTimeOptions` 与 tyme 结构的
   转换并转发调用；错误信息原样透传（带 `tzif` 上下文）。
3. 输入校验、输出年份范围、重复/缺失消歧与闰秒处理等沿用 tyme4cpp 1.5.0
   的 `tyme::time` 口径（不处理闰秒）；qizheng 不新增算法、不内置时区
   数据、不访问网络或系统时区环境变量。
4. `CMakeLists.txt` 的 `find_package(tyme ...)` 提升为 1.5.0；既有
   ADR-0277 API 与行为不变。

## 验证

- `tests/time_test.cpp`（`qizheng.time`）新增块：
  - 自构造 TZif v2 样本（不复制第三方数据）经 `IanaTimeZone::load` 加载：
    UTC→本地、本地→UTC、重复（Reject/Earlier/Later）、缺失
    （Reject/ShiftForward）、复制句柄与非法 `CivilDateTime`；
  - 无转换表的 TZif（LMT −17762 秒）核对秒级偏移与本地 07:03:58；
  - 不存在的文件返回错误；
  - 系统 `/usr/share/zoneinfo/America/New_York` 存在时与显式
    `LocalTimeRule` 入口对照（2024 年春季切换）；文件不存在则跳过；
- tyme4cpp 侧 TZif 解析、POSIX 尾部规则与真实 tzdata 由 tyme4cpp 1.5.0
  的 `tests/tzif_tests.cpp` 覆盖（见 tyme4cpp `CHANGELOG.md`）。

## 后果

- qizheng 可在不内置数据的前提下按调用方提供的 TZif 文件做历史时区换算；
  内置时区数据库、城市库、历史变更自动更新、界面/输入面板与 LAP 接入仍
  未实现（数据由应用层或调用方提供）。
- 构建依赖提升为 tyme4cpp ≥ 1.5.0；既有 API 与行为不变。

## 来源与边界

TZif 格式为公开规范（RFC 8536 / tzfile(5)）；解析与换算实现位于 tyme4cpp
1.5.0（`tyme/time/tzif.h`）；tzdata 数据本身为公共领域，仓库不随附、不
复制，由调用方提供并按自身许可使用；本仓库只做类型转换与转发，不复制
第三方代码。
