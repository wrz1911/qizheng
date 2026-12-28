# ADR-0424：应用日食全局接触视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 的
  `WesternSolarEclipseViewModel` 追加 `contact_events` 与
  `contact_events_text`；`app/src/western_view_model.cpp` 的
  `build_western_solar_eclipse_view_model` 对窗口每个事件调用
  `western::solar_eclipse_contacts`（不带地点与带地点重载都填充）；
  `app/src/main.cpp` 新增只读 LAP `state.solar_eclipse_contacts`；不改变
  页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域算法、星历、数据文件或依赖
- 承接：[ADR-0423](0423-western-solar-eclipse-global-contacts.md) 的领域
  日食全局接触时刻、[ADR-0418](0418-app-solar-eclipse-view-lap-state.md)
  的应用日食视图与只读 LAP 模式，以及
  [ADR-0414](0414-app-lunar-eclipse-contacts-view-lap-state.md) 的月食
  接触视图模式

## 背景

领域在 ADR-0423 提供日食全局接触时刻 P1/U1/U4/P4，但应用日食语义视图
（ADR-0418/ADR-0421）只有事件、本地见食，没有全局接触，LAP 也读不到。
本轮按既有语义视图模式把全局接触接入应用与只读 LAP，不改视觉。

## 决定

1. `WesternSolarEclipseViewModel` 追加 `contact_events` 与
   `contact_events_text`。
2. `build_western_solar_eclipse_view_model` 在逐事件构建 `events` 的同时
   调用 `western::solar_eclipse_contacts(provider, event.maximum_jd_tdb)`；
   每条以事件类型/最大食 UT1 时刻开头，后接存在的 `P1/U1/U4/P4` 各项
   完整 UT1 日期时间（如 `日全食 2024-04-08 18:17:20 UT1 · P1 2024-04-08
   15:42:14 UT1 · U1 2024-04-08 16:38:50 UT1 · U4 2024-04-08 19:55:50
   UT1 · P4 2024-04-08 20:52:29 UT1`），以 ` · ` 连接；日偏食只有 P1/P4。
   全局接触与地点无关，因此不带地点与带地点两个重载都填充；既有
   `events`/`events_text`/`local_events`/`local_events_text` 不变。
3. 主程序在西方本命视图初始与每次重建后填充 LAP 新增只读
   `state.solar_eclipse_contacts`（取 `contact_events_text`）；任一事件
   接触失败时返回带 `solar eclipse view` 上下文的错误并使该视图为空；
   不新增页面、盘种、菜单、布局、绘制或截图。
4. 不修改 `Chart`、领域 API、既有字段、盘种或界面。

## 验证

- `app/tests/app_test.cpp`：以桩 provider（月黄经对齐太阳、月球
  384400 km、月黄纬 0.2°）核对窗口逐事件的 `contact_events` 与
  `contact_events_text` 同独立调用 `solar_eclipse_contacts` 拼装一致，
  且二参重载与带地点重载的该字段相同；专项 `qizheng.app` 通过 8.36 秒。
- 真实 LAP（默认地点 0°, 0°；启动 8.17 秒）：初始
  `state.solar_eclipse_contacts` 为
  `日偏食 2025-09-21 19:41:55 UT1 · P1 2025-09-21 17:29:43 UT1 · P4
  2025-09-21 21:54:13 UT1 · 日环食 2026-02-17 12:11:57 UT1 · P1
  2026-02-17 09:56:06 UT1 · U1 2026-02-17 11:41:38 UT1 · U4 2026-02-17
  12:42:12 UT1 · P4 2026-02-17 14:27:41 UT1`；时间面板改为
  2025-09-07T18:12:58 后为
  `日偏食 2025-03-29 10:47:27 UT1 · P1 2025-03-29 08:50:44 UT1 · P4
  2025-03-29 12:44:08 UT1 · 日偏食 2025-09-21 19:41:55 UT1 · … ·
  日环食 2026-02-17 12:11:57 UT1 · …`（三次事件）；既有
  `state.solar_eclipse_events` 文本不变。
- 三套构建零告警，CTest 19/19、20/20、20/20；文档相对链接扫描与
  `git diff --check` 通过；LAP 冒烟通过。

## 来源与边界

- 日食全局接触定义、公式与边界沿用
  [ADR-0423](0423-western-solar-eclipse-global-contacts.md)；
- 应用日食视图与只读 LAP 模式沿用
  [ADR-0418](0418-app-solar-eclipse-view-lap-state.md) 与
  [ADR-0421](0421-app-eclipse-location-views-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉；不含地点
  局部接触、U2/U3、可见性、天气/地形、食相页面或共享目标时刻。
