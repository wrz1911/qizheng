# ADR-0418：应用日食视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp/.cpp` 新增
  `WesternSolarEclipseViewModel` 与
  `make_western_solar_eclipse_view_model(provider, jd_tdb)`；
  `WesternViewModel` 追加可选 `solar_eclipse`；`app/src/main.cpp` 在西方
  本命视图初始与每次重建后填充并新增只读 LAP `state.solar_eclipse`、
  `state.solar_eclipse_list`、`state.solar_eclipse_events`；不改变页面、
  盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域算法、星历、数据文件或依赖
- 承接：[ADR-0417](0417-western-solar-eclipse.md) 的领域日食几何、
  [ADR-0412](0412-app-lunar-eclipse-view-lap-state.md) 与
  [ADR-0414](0414-app-lunar-eclipse-contacts-view-lap-state.md) 的应用
  月食语义视图与只读 LAP 模式

## 背景

领域在 ADR-0417 提供日食几何（状态、最大食搜索、类型与 gamma），但应用
尚无日食语义视图，LAP 也读不到日食信息。本轮按月食语义视图模式（不改变
视觉）把日食接入应用与只读 LAP。

## 决定

1. 新增 `WesternSolarEclipseViewModel`：`kind`、`separation_deg`、
   `sun_radius_deg`、`moon_radius_deg`、`gamma`、`axis_distance_km`、
   `umbral_radius_km`、`penumbral_radius_km`；`summary` 如
   `当前 无日食 · 前后 180 天 2 次日食`；固定 8 行 `rows`（类型、日月
   角距、太阳角半径、月球角半径、gamma、影轴距、本影半径、半影半径）
   与 `rows_text`；`events`/`events_text`（按最大食升序，每条
   `日全食 2024-04-08 18:17:20 UT1 · gamma 0.343 · 轴距 2188.6 km`，
   以 ` · ` 连接）。
2. 新增 `make_western_solar_eclipse_view_model(provider, jd_tdb)`：以
   `western::solar_eclipse_state(provider, jd_tdb)` 取星盘时刻状态，以
   `western::find_solar_eclipses(provider, jd_tdb − 180, jd_tdb + 180)`
   搜索窗口事件；最大食时刻经 `ut1_jd_from_tdb`/`civil_from_ut1_jd`
   转为 UT1 文本；失败返回带 `solar eclipse view` 上下文的错误；不修改
   领域对象、不改变界面视觉；不含共享目标时刻、可见性、局部食分或接触
   时刻。
3. 主程序在西方本命视图初始与每次重建后填充
   `WesternViewModel::solar_eclipse`（失败时打印 `日食视图失败` 并留空）；
   LAP 新增只读 `state.solar_eclipse`（摘要）、`state.solar_eclipse_list`
   （8 行文本）与 `state.solar_eclipse_events`（事件文本）；不新增页面、
   盘种或视觉变化。
4. 不修改 `Chart`、领域 API、盘种、菜单、布局、绘制或截图。

## 验证

- `app/tests/app_test.cpp`：以桩 provider（太阳 149597870.7 km、月球
  384400 km、月黄纬 0.2°、月黄经对齐太阳）核对当前日环食、8 行标签/值、
  摘要、窗口事件与独立调用 `solar_eclipse_state`/`find_solar_eclipses`
  拼装一致；以月球 360000 km/0.0° 核对当前日全食与本影半径 > 0；以
  2.0° 核对当前无日食、`当前 无日食 · 前后 180 天 0 次日食` 与空事件；
  非有限 TDB 返回错误；专项 `qizheng.app` 通过 8.19 秒。
- 真实 LAP（启动 8.31 秒）：初始 `state.solar_eclipse` 为
  `当前 无日食 · 前后 180 天 2 次日食`，`state.solar_eclipse_list` 为
  `类型 无日食 · 日月角距 9.210° · 太阳角半径 0.270° · 月球角半径 0.245° ·
  gamma -10.227 · 影轴距 65232.4 km · 本影半径 -151.3 km · 半影半径
  3635.6 km`，`state.solar_eclipse_events` 为
  `日偏食 2025-09-21 19:41:55 UT1 · gamma -1.065 · 轴距 6793.3 km ·
  日环食 2026-02-17 12:11:57 UT1 · gamma -0.974 · 轴距 6214.1 km`；
  时间面板改为 2024-04-08T18:17:20 后摘要为
  `当前 日全食 · 前后 180 天 3 次日食`，状态文本为
  `类型 日全食 · 日月角距 0.348° · 太阳角半径 0.266° · 月球角半径 0.277° ·
  gamma 0.343 · 影轴距 2188.6 km · 本影半径 66.8 km · 半影半径 3416.3 km`，
  事件为 2023-10-14 日环食、2024-04-08 日全食与 2024-10-02 日环食。
- 三套构建零告警，CTest 19/19、20/20、20/20；文档相对链接扫描与
  `git diff --check` 通过；LAP 冒烟通过。

## 来源与边界

- 日食定义、公式、校验与边界沿用
  [ADR-0417](0417-western-solar-eclipse.md)；
- 应用月食语义视图与只读 LAP 状态做法沿用
  [ADR-0412](0412-app-lunar-eclipse-view-lap-state.md) 与
  [ADR-0414](0414-app-lunar-eclipse-contacts-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉；不含
  共享目标时刻、可见性、局部食分/持续期、接触时刻或日食页面。
