# ADR-0425：应用月食 Danjon 地影口径视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp/.cpp` 的
  `make_western_lunar_eclipse_view_model` 两个重载新增
  `const western::LunarEclipseOptions& options = {}`，并把选项透传到
  `lunar_eclipse_state`、`find_lunar_eclipses`、`lunar_eclipse_contacts` 与
  `lunar_eclipse_visibility`；`WesternViewModel` 新增可选
  `lunar_eclipse_danjon`；`app/src/main.cpp` 在初始与每次重建后用
  `LunarEclipseOptions{LunarEclipseShadowModel::Danjon}` 构建该视图并新增
  5 个只读 LAP 状态；既有几何月食视图与 LAP 状态不变；不改变页面、盘种、
  菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域算法、星历、数据文件或依赖
- 承接：[ADR-0422](0422-lunar-eclipse-shadow-model-options.md) 的月食地影
  模型选项、[ADR-0412](0412-app-lunar-eclipse-view-lap-state.md)、
  [ADR-0414](0414-app-lunar-eclipse-contacts-view-lap-state.md) 与
  [ADR-0421](0421-app-eclipse-location-views-lap-state.md) 的应用月食语义
  视图与只读 LAP 模式

## 背景

领域在 ADR-0422 增加 `LunarEclipseOptions`（`Geometric` 默认、`Danjon`、
`Chauvenet`），并以 Danjon 对齐 NASA 5MCLE 目录；但应用月食视图仍固定使用
默认几何口径，LAP 读不到 Danjon 口径的类型、食分、接触时刻与可见性。
本轮把选项接到应用构建入口，并以只读 LAP 状态提供 Danjon 对照视图，
不改变既有几何状态与界面视觉。

## 决定

1. `make_western_lunar_eclipse_view_model(provider, jd_tdb, options = {})`
   与 `make_western_lunar_eclipse_view_model(provider, jd_tdb, location,
   options = {})` 新增尾参 `const western::LunarEclipseOptions& options = {}`
   （默认 `Geometric`，既有调用不变）；构建时把选项传入状态、窗口搜索、
   接触时刻与地点可见性，`events`/`contact_events`/`visibility_events`/
   `rows`/`summary` 均按该模型计算。
2. `WesternViewModel` 新增可选 `lunar_eclipse_danjon`；主程序在原有
   `lunar_eclipse`（几何）之外，以 `LunarEclipseShadowModel::Danjon` 与
   星盘请求地点构建一份完整月食视图（含可见性）；失败时打印
   `月食 Danjon 视图失败` 并留空，模式同几何视图。
3. LAP 新增只读 `state.lunar_eclipse_danjon`（摘要）、
   `state.lunar_eclipse_danjon_list`（7 行）、
   `state.lunar_eclipse_danjon_events`、
   `state.lunar_eclipse_danjon_contacts` 与
   `state.lunar_eclipse_danjon_visibility`；既有
   `state.lunar_eclipse*`（几何）不变。
4. 不修改 `Chart`、领域 API、盘种、菜单、布局、绘制或截图；应用默认模型
   仍为 `Geometric`，Danjon 仅作只读对照。

## 验证

- `app/tests/app_test.cpp`：以桩 provider（满月、月黄纬 0.2°、太阳
  149597870.7 km、月球 384400 km）分别构建几何与 Danjon 视图，核对
  Danjon 视图的 `kind`、食分、7 行、`summary`、`events`、`contact_events`、
  `visibility_events` 与 `*_text` 同独立调用领域 Danjon 接口拼装一致；
  核对 Danjon 食分大于几何且事件文本不同；专项 `qizheng.app` 通过
  8.34 秒。
- 真实 LAP（默认地点 0°, 0°；启动 8.16 秒）：
  - 初始 `state.lunar_eclipse_danjon` 为 `当前 无月食 · 前后 180 天 2 次
    月食`，`_list` 为 `类型 无月食 · 轴距 170.790° · 本影角半径 0.641° ·
    半影角半径 1.180° · 月球角半径 0.245° · 本影食分 -346.857 · 半影食分
    -345.756`，`_events` 为 `月全食 2025-09-07 18:11:49 UT1 · 本影食分
    1.362 · 半影食分 2.344 · 月全食 2026-03-03 11:33:43 UT1 · 本影食分
    1.151 · 半影食分 2.184`，`_visibility` 为 `月全食 2025-09-07 18:11:49
    UT1 · 最大食高度 3.3° · 本地可见 · 月全食 2026-03-03 11:33:43 UT1 ·
    最大食高度 -78.7° · 本地不可见`；
  - `_contacts` 中 2025-09-07 六接触为 P1 15:28:27、U1 16:27:07、U2
    17:30:45、U3 18:52:54、U4 19:56:33、P4 20:55:07 UT1，对照公开目录
    （P1 15:28:21、U1 16:27:02、U2 17:30:41、U3 18:52:47、U4 19:56:26、
    P4 20:55:00 UT）差 ≤ 7 秒；
  - 时间面板改为 2025-09-07T18:12:58 后 `_events` 含 2025-03-14（1.179/
    2.260）、2025-09-07、2026-03-03 三次；既有几何状态文本不变。
- 三套构建零告警，CTest 19/19、20/20、20/20；文档相对链接扫描与
  `git diff --check` 通过；LAP 冒烟通过。

## 来源与边界

- 地影模型定义与公式沿用
  [ADR-0422](0422-lunar-eclipse-shadow-model-options.md)（NASA 5MCLE 采用
  Danjon 口径）；
- 应用月食语义视图与只读 LAP 模式沿用
  [ADR-0412](0412-app-lunar-eclipse-view-lap-state.md)、
  [ADR-0414](0414-app-lunar-eclipse-contacts-view-lap-state.md) 与
  [ADR-0421](0421-app-eclipse-location-views-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉；不含
  Chauvenet 的独立应用状态、应用模型选择界面、天气/地形或食相页面。
