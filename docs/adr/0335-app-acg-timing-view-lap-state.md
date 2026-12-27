# ADR-0335：应用 ACG 本地成角时间窗视图与只读 LAP 语义状态

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/western_view_model.hpp` 新增
  `WesternAcgTimingViewModel`，并在 `WesternViewModel` 末尾追加
  `std::optional<WesternAcgTimingViewModel> acg_timing`；新增
  `make_western_acg_timing_view_model(provider, location, start_jd_tdb,
  end_jd_tdb, options)`；`app/src/western_view_model.cpp` 调用
  `astrocartography_time_windows` 生成时间窗文本；`app/src/main.cpp`
  在本命视图初始构建与每次重建后以本命时刻前后 0.5 天、本命地点填充
  该字段，并新增只读 LAP 状态 `state.acg_timing` 与
  `state.acg_timing_windows`；`app/tests/app_test.cpp` 增加桩 provider
  测试；不改变页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0299](0299-western-astrocartography-time-windows.md) 的
  ACG 本地成角时间窗领域 API（十曜到四角，精确时刻与 `orb_deg` 时间窗，
  默认 `orb_deg=1.0`、`scan_step_days=0.02`，需 `qizheng_ephemeris`）、
  [ADR-0329](0329-app-acg-view-lap-state.md) 至
  [ADR-0334](0334-app-acg-map-projection-view-lap-state.md) 的应用 ACG
  语义视图，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 23 域
  ACG 子项“本地成角时间窗未接入盘面或 LAP”的现状

## 背景

ACG 本地成角时间窗领域 API 已由 ADR-0299 提供：对给定地点与
`[start_jd_tdb, end_jd_tdb]`，由 provider 的视黄经/黄纬、地球定向与
TDB↔UT1/TT 求十曜到中天/天底/上升/下降的精确时刻及 `orb_deg` 时间窗，
步长默认 0.02 天，结果按星体、精确时刻与角点排序。应用侧已接入 ACG
40 条线、地点最近线、地方空间线、Parans/纬度带/出生地筛选与地图投影
（ADR-0329 至 ADR-0334），但时间窗仍无应用视图，LAP 无法读取；第 23 域
ACG 的时间窗子项仍记为未接入。本轮沿用既有语义接入做法，只做时间窗
视图与只读 LAP 状态，不改变界面视觉，也不扩展城市库、极区替代或页面。

## 决定

1. 在应用视图模型新增 `WesternAcgTimingViewModel`，并在
   `WesternViewModel` 末尾追加可选 `acg_timing` 字段；其他盘种或失败时
   为空。
2. 新增 `make_western_acg_timing_view_model(provider, location,
   start_jd_tdb, end_jd_tdb, options = {})`：以 `options`（默认
   `AstrocartographyTimingOptions`：`orb_deg=1.0`、
   `scan_step_days=0.02`）调用
   `astrocartography_time_windows(provider, location, start_jd_tdb,
   end_jd_tdb, options)`；每个窗口的精确/起止 TDB JD 经
   `ut1_jd_from_tdb`（离线 ΔT 年表模型，不是 IERS EOP/DUT1）与
   `civil_from_ut1_jd` 转为 UT1 民用时文本（`format_civil_time`）。
3. `summary` 为
   `地点 纬度 0.000° 经度 0.000° · 窗口 2025-11-20 11:58:51–2025-11-21 11:58:51 UT1 · 容许度 1.000° · 扫描步长 0.020 天 · 39 条`
   的形式（地点、UT1 起止窗口、容许度、步长与条数）。
4. 每条窗口文本为
   `太阳 下降 精确 2025-11-20 17:45:44 UT1 窗口 2025-11-20 17:41:29–2025-11-20 17:49:59 UT1`
   （星体中文名、角点中文名、精确时刻与时间窗起止；按领域顺序保存），
   以 ` · ` 连接为 `windows_text`。
5. 任一计算或时间换算失败时返回带 `acg timing view` 上下文的错误；
   不修改任何领域对象、不改既有视图字段。
6. 主程序在本命视图初始构建与每次输入重建后，以本命地点
   （`chart.request.location`）和本命时刻前后各 0.5 天（1 天窗口，
   `chart.request.jd_tdb ± 0.5`）调用上述函数并写入
   `WesternViewModel::acg_timing`；不新增页面、时间范围选择或选项 UI。
7. LAP 新增两个只读语义状态：`state.acg_timing`（`summary`）与
   `state.acg_timing_windows`（`windows_text`）；视图不可用时为空；
   只读，不改变页面、盘种、布局或绘制。

## 验证

- `app/tests/app_test.cpp` 以桩 provider、本命地点与 1 天窗口独立调用
  `astrocartography_time_windows`，核对 `windows` 逐条文本、
  `windows_text` 与 `summary`（含 UT1 起止、容许度/步长与条数）；核对
  `end == start` 时返回错误。
- 真实 LAP 读取 `state.acg_timing` 得
  `地点 纬度 0.000° 经度 0.000° · 窗口 2025-11-20 11:58:51–2025-11-21 11:58:51 UT1 · 容许度 1.000° · 扫描步长 0.020 天 · 39 条`；
  `state.acg_timing_windows` 得 39 条，开头如
  `太阳 下降 精确 2025-11-20 17:45:44 UT1 窗口 2025-11-20 17:41:29–2025-11-20 17:49:59 UT1`。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命地点 1 天窗口内的 ACG 十曜到四角时间窗（本次
  默认盘 39 条）；每次本命视图重建多调用一次 1 天扫描（`scan_step_days
  = 0.02`，需 provider），只在视图重建时发生，不进入每帧绘制。
- 页面、盘种、视觉与截图不变；地图底图、城市库、极区角点替代或页面
  仍未接入；应用默认只计算本命前后 0.5 天，其他时间窗可由领域 API 或
  后续 UI 显式调用。

## 来源与边界

- 时间窗求法、角点判定、排序、退化与选项校验沿用
  [ADR-0299](0299-western-astrocartography-time-windows.md)；
- 时间换算沿用 qizheng 的离线 ΔT 年表与 `ut1_jd_from_tdb` /
  `civil_from_ut1_jd`，不声称是 IERS EOP/DUT1 实测；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0329](0329-app-acg-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
