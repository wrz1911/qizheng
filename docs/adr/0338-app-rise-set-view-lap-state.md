# ADR-0338：应用星体升落与中天视图及只读 LAP 语义状态

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/western_view_model.hpp` 新增
  `WesternRiseSetViewModel`，并在 `WesternViewModel` 末尾追加
  `std::optional<WesternRiseSetViewModel> rise_set`；新增
  `make_western_rise_set_view_model(provider, start_jd_tdb, end_jd_tdb,
  location, options)`；`app/src/western_view_model.cpp` 对 `kBodyOrder`
  十曜调用 `rise_set_events` 并经 `ut1_jd_from_tdb`/`civil_from_ut1_jd`
  生成 UT1 文本；`app/src/main.cpp` 在本命视图初始构建与每次重建后以
  本命时刻前后各 0.5 天（1 天窗口）填充该字段，并新增只读 LAP 状态
  `state.rise_set` 与 `state.rise_set_list`；`app/tests/app_test.cpp`
  增加桩 provider 测试；不改变页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0174](0174-western-rise-set-transits.md) 的星体升落与中天
  领域 API（太阳、月球与水星至冥王星，默认阈值按星体区分，0.01 天采样
  与二分，位于 `qizheng_ephemeris`），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 22 域“其他星体升落
  尚未接入应用”的现状

## 背景

星体升落与中天领域 API 已由 ADR-0174 提供：`rise_set_events(provider,
body, start_jd_tdb, end_jd_tdb, location, options)` 在区间内查找升起、
落下、上中天与下中天；默认阈值太阳 -0.8333°、月球含地平视差、其他星体
-0.5667°；窗口须为正且不超过 32 天。应用侧已有太阳出没与 24 行星时
（ADR-0336）、月相时刻（ADR-0337）视图，但水星至冥王星等星体的升落与
中天仍无应用视图，LAP 无法读取；第 22 域记为“尚未接入盘面或 LAP”。
本轮沿用既有语义接入做法，只做星体升落与中天视图与只读 LAP 状态，
不改变界面视觉；固定恒星升落/偕日仍由领域 API（ADR-0206、ADR-0283、
ADR-0284）单独提供。

## 决定

1. 在应用视图模型新增 `WesternRiseSetViewModel`，并在
   `WesternViewModel` 末尾追加可选 `rise_set` 字段；其他盘种或失败时为
   空。
2. 新增 `make_western_rise_set_view_model(provider, start_jd_tdb,
   end_jd_tdb, location, options)`：对 `kBodyOrder` 十曜逐个调用
   `rise_set_events(provider, body, start_jd_tdb, end_jd_tdb, location,
   options)`；`options` 默认 `RiseSetOptions{}`（按星体采用公开阈值）；
   每个事件的 TDB 时刻经 `ut1_jd_from_tdb`（离线 ΔT 年表，不是 IERS
   EOP/DUT1）与 `civil_from_ut1_jd`、`format_civil_time` 转为 UT1 民用时
   文本；事件名映射为升起/落下/上中天/下中天。
3. `summary` 为
   `地点 纬度 {纬度}° 经度 {经度}° · 窗口 {UT1 起}–{UT1 止} UT1 · 10 星体 · N 条升落中天事件`
   的形式；`events` 按 `kBodyOrder` 与各星体领域事件顺序保存每条
   `太阳 落下 2025-11-20 17:49:17 UT1`（星体名、事件名与 UT1 时刻），
   `events_text` 以 ` · ` 连接。
4. 窗口非法（为正但超过 32 天由领域报错；start == end 为空区间）、某
   星体计算或时间换算失败时返回带 `rise set view` 上下文的错误，不静默
   跳过；不修改任何领域对象、不改既有视图字段。
5. 主程序在本命视图初始构建与每次输入重建后，以本命时刻前后各 0.5 天
   （1 天窗口，`chart.request.jd_tdb ± 0.5`）与本命地点调用上述函数并
   写入 `WesternViewModel::rise_set`；不新增页面、时间范围选择或选项 UI。
6. LAP 新增两个只读语义状态：`state.rise_set`（`summary`）与
   `state.rise_set_list`（`events_text`）；视图不可用时为空；只读，不
   改变页面、盘种、布局或绘制。

## 验证

- `app/tests/app_test.cpp` 以桩 provider、本命时刻前后各 0.5 天的 1 天
  窗口与覆盖阈值 `rise_altitude_deg=-0.5667` 独立调用 `rise_set_events`
  （桩 provider 距离不是真实值，覆盖后月球默认阈值不依赖距离），核对
  `summary`、逐条事件文本与 `events_text`；核对 `start == end` 返回错误。
- 真实 LAP 读取 `state.rise_set` 得
  `地点 纬度 0.000° 经度 0.000° · 窗口 2025-11-20 11:58:51–2025-11-21 11:58:51 UT1 · 10 星体 · 39 条升落中天事件`；
  `state.rise_set_list` 得 39 条（首条 `太阳 落下 2025-11-20 17:49:17 UT1`，
  随后太阳下中天/升起/上中天、月亮落下/下中天等）。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命 1 天窗口内太阳、月球与水星至冥王星的升起/落下/
  上中天/下中天 UT1 时刻；每次本命视图重建多调用十次 1 天窗口升落搜索
  （0.01 天采样、二分与中天补查），只在视图重建时发生，不进入每帧绘制。
- 页面、盘种、视觉与截图不变；固定恒星升落/偕日、时区/DST、地形/折射
  与页面仍未接入或会改变视觉；应用默认窗口为本命 ±0.5 天，其他窗口可由
  领域 API 或后续 UI 显式调用。

## 来源与边界

- 星体升落/中天定义、默认阈值、采样/二分、排序、窗口与错误校验沿用
  [ADR-0174](0174-western-rise-set-transits.md)；
- 时间换算沿用 qizheng 的离线 ΔT 年表与 `ut1_jd_from_tdb` /
  `civil_from_ut1_jd`，不声称是 IERS EOP/DUT1 实测；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
