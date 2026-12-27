# ADR-0421：应用食相地点视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp/.cpp` 为
  `WesternLunarEclipseViewModel` 追加 `visibility_events`/
  `visibility_events_text`、为 `WesternSolarEclipseViewModel` 追加
  `local_events`/`local_events_text`，并各新增接受
  `const GeoLocation&` 的三参重载；`app/src/main.cpp` 在西方本命视图初始
  与每次重建后调用三参重载（星盘请求地点）并新增只读 LAP
  `state.lunar_eclipse_visibility`、`state.solar_eclipse_local`；不改变
  页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域算法、星历、数据文件或依赖
- 承接：[ADR-0419](0419-lunar-eclipse-location-visibility.md) 的月食地点
  可见性、[ADR-0420](0420-solar-eclipse-local-circumstances.md) 的日食
  本地见食、[ADR-0412](0412-app-lunar-eclipse-view-lap-state.md)、
  [ADR-0414](0414-app-lunar-eclipse-contacts-view-lap-state.md) 与
  [ADR-0418](0418-app-solar-eclipse-view-lap-state.md) 的应用食相语义
  视图与只读 LAP 模式

## 背景

领域已提供月食地点可见性（ADR-0419，位于 `qizheng_ephemeris`）与日食
本地见食（ADR-0420，位于 `qizheng_ephemeris`），但应用月食/日食语义视图
（ADR-0412/ADR-0414/ADR-0418）只含地心口径，只读 LAP 也读不到本地信息。
本轮按既有语义视图模式把地点口径接入应用与只读 LAP，不改视觉。

## 决定

1. `WesternLunarEclipseViewModel` 追加 `visibility_events` 与
   `visibility_events_text`；`WesternSolarEclipseViewModel` 追加
   `local_events` 与 `local_events_text`。
2. 新增带地点的重载：
   - `make_western_lunar_eclipse_view_model(provider, jd_tdb, location)`：
     在二参重载字段之外，对窗口内每个事件调用
     `western::lunar_eclipse_visibility(provider, event.maximum_jd_tdb,
     location)`，每条为 `<类型> <最大食 UT1> UT1 · 最大食高度 <1位>° ·
     本地可见/本地不可见`，以 ` · ` 连接（本地可见指 P1–P4 任一时刻
     月球在地平线上）；
   - `make_western_solar_eclipse_view_model(provider, jd_tdb, location)`：
     在二参重载字段之外，对窗口内每个事件调用
     `western::solar_eclipse_local_circumstances(provider,
     event.maximum_jd_tdb, location)`，本地有食时每条为
     `<类型> <最大食 UT1> UT1 · 本地 <本地类型> <本地最大食 UT1> UT1 ·
     食分 <3位> · 遮掩率 <1位>% · 太阳高度 <1位>° · 本地可见/本地不可见`，
     本地无食时为 `<类型> <最大食 UT1> UT1 · 本地 无日食`，以 ` · ` 连接；
   - 二参重载保持不变，新增字段为空；任一事件失败时返回带
     `lunar eclipse view`/`solar eclipse view` 上下文的错误。
3. 主程序以星盘请求地点调用三参重载（初始与每次重建后），LAP 新增只读
   `state.lunar_eclipse_visibility` 与 `state.solar_eclipse_local`
   （分别取两字段文本）；不新增页面、盘种或视觉变化。
4. 不修改 `Chart`、领域 API、盘种、菜单、布局、绘制或截图。

## 验证

- `app/tests/app_test.cpp`：以桩 provider（月食：满月、月黄纬 0.2°、太阳
  149597870.7 km、月球 384400 km；日食：月黄经对齐太阳、同距离与黄纬）
  对窗口事件逐条独立调用 `lunar_eclipse_visibility` 与
  `solar_eclipse_local_circumstances` 拼装，核对 `visibility_events`/
  `visibility_events_text` 与 `local_events`/`local_events_text`，并确认
  二参重载对应字段为空；专项 `qizheng.app` 通过 8.35 秒。
- 真实 LAP（启动 8.34 秒；星盘默认地点 0°, 0°）：
  - 初始 `state.lunar_eclipse_visibility` 为
    `月全食 2025-09-07 18:11:49 UT1 · 最大食高度 3.3° · 本地可见 ·
    月全食 2026-03-03 11:33:43 UT1 · 最大食高度 -78.7° · 本地不可见`；
  - 初始 `state.solar_eclipse_local` 为
    `日偏食 2025-09-21 19:41:55 UT1 · 本地 无日食 ·
    日环食 2026-02-17 12:11:57 UT1 · 本地 无日食`；
  - 时间面板改为 2025-09-07T18:12:58 后 `state.lunar_eclipse_visibility`
    为 `月全食 2025-03-14 06:58:47 UT1 · 最大食高度 -12.2° · 本地可见 ·
    月全食 2025-09-07 18:11:49 UT1 · 最大食高度 3.3° · 本地可见 ·
    月全食 2026-03-03 11:33:43 UT1 · 最大食高度 -78.7° · 本地不可见`，
    `state.solar_eclipse_local` 为 `日偏食 2025-03-29 10:47:27 UT1 ·
    本地 无日食 · 日偏食 2025-09-21 19:41:55 UT1 · 本地 无日食 ·
    日环食 2026-02-17 12:11:57 UT1 · 本地 无日食`；
  - 既有 `state.lunar_eclipse_events` 与 `state.solar_eclipse_events`
    文本保持不变。
- 三套构建零告警，CTest 19/19、20/20、20/20；文档相对链接扫描与
  `git diff --check` 通过；LAP 冒烟通过。

## 来源与边界

- 月食可见性与日食本地见食的定义、公式与边界沿用
  [ADR-0419](0419-lunar-eclipse-location-visibility.md) 与
  [ADR-0420](0420-solar-eclipse-local-circumstances.md)；
- 应用食相语义视图与只读 LAP 模式沿用
  [ADR-0412](0412-app-lunar-eclipse-view-lap-state.md)、
  [ADR-0414](0414-app-lunar-eclipse-contacts-view-lap-state.md) 与
  [ADR-0418](0418-app-solar-eclipse-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉；不含其他
  地点列表、天气/地形、可见性地图、食相页面或共享目标时刻。
