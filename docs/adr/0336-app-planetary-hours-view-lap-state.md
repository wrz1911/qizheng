# ADR-0336：应用太阳出没与 24 行星时视图及只读 LAP 语义状态

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/western_view_model.hpp` 新增
  `WesternPlanetaryHoursViewModel`，并在 `WesternViewModel` 末尾追加
  `std::optional<WesternPlanetaryHoursViewModel> planetary_hours`；新增
  `make_western_planetary_hours_view_model(provider, target_jd_tdb,
  location, options)`；`app/src/western_view_model.cpp` 调用
  `solar_day_times`、`planetary_hours` 并经 `ut1_jd_from_tdb`/
  `civil_from_ut1_jd` 生成 UT1 文本；`app/src/main.cpp` 在本命视图初始
  构建与每次重建后以本命 TDB/地点填充该字段，并新增只读 LAP 状态
  `state.planetary_hours` 与 `state.planetary_hours_list`；
  `app/tests/app_test.cpp` 增加桩 provider 测试；不改变页面、盘种、
  菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0172](0172-western-planetary-hours.md)
  的太阳出没与 24 行星时领域 API（位于 `qizheng_ephemeris`，需太阳视
  位置、地球定向与时间尺度换算），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 22 域“尚未接入盘面或
  LAP”的现状

## 背景

太阳出没与 24 行星时的领域 API 已由 ADR-0172 提供：`solar_day_times`
求目标时刻所在太阳日的日出、日落、下一次日出与太阳上中天
（TDB 儒略日）；`planetary_hours` 以显式民用星期求 24 行星时（昼 12 时、
夜 12 时，主星按迦勒底顺序循环，`active_index` 为目标所在时）。领域
层不做时区/DST 换算，星期由调用方提供。应用侧尚无该视图，LAP 无法
读取太阳日与行星时；第 22 域记为“尚未接入盘面或 LAP”。本轮沿用既有
语义接入做法，只做太阳出没与 24 行星时视图，不改变界面视觉；月相、
其他星体升落、固定恒星升落/偕日与页面仍由领域 API 单独提供。

## 决定

1. 在应用视图模型新增 `WesternPlanetaryHoursViewModel`，并在
   `WesternViewModel` 末尾追加可选 `planetary_hours` 字段；其他盘种或
   失败时为空。
2. 新增 `make_western_planetary_hours_view_model(provider,
   target_jd_tdb, location, options = {})`：以默认 `SolarTimesOptions`
   （日出/日落高度 -0.8333°）先调用 `solar_day_times`，再由日出时刻
   （TDB→UT1→UT1 民用日）求太阳日所在日期并映射为星期（星期日=0）；
   以该星期调用 `planetary_hours(provider, target_jd_tdb, location,
   weekday, options)`。应用当前未接入时区/DST 输入，因此星期取日出
   时刻的 **UT1 民用日期**；领域 `planetary_hours` 仍可由调用方显式
   提供本地星期。
3. 时间文本经 `ut1_jd_from_tdb`（离线 ΔT 年表，不是 IERS EOP/DUT1）与
   `civil_from_ut1_jd`、`format_civil_time` 生成；`summary` 含地点、
   日出/日落/下一次日出/上中天（UT1）、星期与日主、当前行星时，如
   `地点 纬度 0.000° 经度 0.000° · 日出 2025-11-20 05:42:04 UT1 · 日落 2025-11-20 17:49:17 UT1 · 下一次日出 2025-11-21 05:42:19 UT1 · 上中天 2025-11-20 11:45:40 UT1 · 星期四 日主 木星 · 当前 第19时 夜 水星`。
4. `hours` 按 0..23 保存 24 条
   `第01时 昼 木星 2025-11-20 05:42:04–2025-11-20 06:42:40 UT1`
   文本（序号为 1..24，昼/夜、主星与 UT1 起止），`hours_text` 以 ` · `
   连接；`active` 时由领域 `active_index` 取。
5. 极昼/极夜、地点/选项非法、provider 或时间换算失败时返回带
   `planetary hours view` 上下文的错误；不修改领域对象、不改既有视图
   字段。
6. 主程序在本命视图初始构建与每次输入重建后，以本命 TDB 与地点调用
   上述函数并写入 `WesternViewModel::planetary_hours`；不新增页面、
   星期选择器或选项 UI。
7. LAP 新增两个只读语义状态：`state.planetary_hours`（`summary`）与
   `state.planetary_hours_list`（`hours_text`）；视图不可用时为空；
   只读，不改变页面、盘种、布局或绘制。

## 验证

- `app/tests/app_test.cpp` 以桩 provider 独立调用 `solar_day_times` 与
  `planetary_hours`（星期由日出时刻 UT1 民用日期的 JDN 独立求出），核对
  `summary`、24 条逐条文本与 `hours_text`；核对地点纬度 90° 时返回错误。
- 真实 LAP 读取 `state.planetary_hours` 得
  `地点 纬度 0.000° 经度 0.000° · 日出 2025-11-20 05:42:04 UT1 · 日落 2025-11-20 17:49:17 UT1 · 下一次日出 2025-11-21 05:42:19 UT1 · 上中天 2025-11-20 11:45:40 UT1 · 星期四 日主 木星 · 当前 第19时 夜 水星`；
  `state.planetary_hours_list` 得 24 条，首条
  `第01时 昼 木星 2025-11-20 05:42:04–2025-11-20 06:42:40 UT1`。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命太阳日的日出/日落/下一次日出/上中天、星期与
  日主、当前行星时和 24 行星时表；每次本命视图重建多调用一次
  `solar_day_times` 与 `planetary_hours`（太阳扫描与 24 时切分），只在
  视图重建时发生，不进入每帧绘制。
- 页面、盘种、视觉与截图不变；月相时刻、其他星体升落、固定恒星升落/
  偕日与页面未接入；应用默认星期按 UT1 民用日期，时区/DST 未接入。

## 来源与边界

- 太阳出没、行星时切分、日主/时主循环、阈值与校验沿用
  [ADR-0172](0172-western-planetary-hours.md)；
- 时间换算沿用 qizheng 的离线 ΔT 年表与 `ut1_jd_from_tdb` /
  `civil_from_ut1_jd`，不声称是 IERS EOP/DUT1 实测；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
