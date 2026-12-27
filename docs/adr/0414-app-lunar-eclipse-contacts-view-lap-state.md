# ADR-0414：应用月食接触视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 的
  `WesternLunarEclipseViewModel` 追加 `contact_events` 与
  `contact_events_text`；`app/src/western_view_model.cpp` 的
  `make_western_lunar_eclipse_view_model` 对窗口内每个事件调用
  `western::lunar_eclipse_contacts` 并把接触时刻转为 UT1 文本；
  `app/src/main.cpp` 新增只读 LAP 状态 `state.lunar_eclipse_contacts`；
  不改变页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域算法、星历、数据文件或依赖
- 承接：[ADR-0413](0413-western-lunar-eclipse-contacts.md) 的领域接触
  时刻 API、[ADR-0412](0412-app-lunar-eclipse-view-lap-state.md) 的应用
  月食视图与只读 LAP 语义状态、[ADR-0410](0410-app-moon-illumination-view-lap-state.md)
  与 [ADR-0337](0337-app-lunar-phase-view-lap-state.md) 的语义视图模式

## 背景

领域在 ADR-0413 提供月食接触时刻，但应用月食视图（ADR-0412）只显示当前
状态、窗口事件类型/最大食/食分，没有 P1/U1/U2/U3/U4/P4 接触时刻；LAP
也读不到接触。本轮把接触接入已有视图与只读 LAP，不新增页面或视觉。

## 决定

1. `WesternLunarEclipseViewModel` 追加：
   - `contact_events`：与 `events` 同顺序、每个窗口事件一条接触文本；
     格式为 `<类型> <最大食 UT1 时刻> UT1`，后接存在的接触
     ` · P1 <完整 UT1 日期时间> UT1 · U1 … · P4 …`（顺序固定
     P1/U1/U2/U3/U4/P4，仅输出存在的接触；半影月食只有 P1/P4，月偏食
     P1/U1/U4/P4，月全食六项）；
   - `contact_events_text`：以 ` · ` 连接；无事件时为空。
   已有 `events`/`events_text`/`summary`/`rows`/`rows_text` 与当前状态
   字段不变。
2. `make_western_lunar_eclipse_view_model` 对每个窗口事件调用
   `western::lunar_eclipse_contacts(provider, event.maximum_jd_tdb)`，接触
   时刻经 `ut1_jd_from_tdb`/`civil_from_ut1_jd` 转为 UT1 文本；任何接触
   求解或时间换算失败返回带 `lunar eclipse view` 上下文的错误。需要
   `qizheng_ephemeris`。
3. LAP 新增只读 `state.lunar_eclipse_contacts`（`contact_events_text`）。
   其余 LAP 对象、页面、盘种、布局、绘制与截图不变；未接入共享目标时刻、
   日食、可见性或页面。

## 测试

- `app/tests/app_test.cpp`：以桩 provider（太阳/月球距离 149597870.7/
  384400 km、月黄纬 0.2°）对窗口每个事件独立调用
  `lunar_eclipse_contacts`，按同样格式拼装并核对 `contact_events` 与
  `contact_events_text`；当前月全食视图的 `contact_events` 条数等于事件
  条数；非有限 TDB 返回错误。专项 `qizheng.app` 通过 8.26 秒。
- 真实 LAP（默认星盘 UT1 2025-11-21 00:00:00）：
  - 初始 `state.lunar_eclipse_contacts` 为两次月全食接触文本：
    `月全食 2025-09-07 18:11:49 UT1 · P1 2025-09-07 15:29:31 UT1 · U1
    2025-09-07 16:28:14 UT1 · U2 2025-09-07 17:32:05 UT1 · U3 2025-09-07
    18:51:35 UT1 · U4 2025-09-07 19:55:26 UT1 · P4 2025-09-07 20:54:02
    UT1 · 月全食 2026-03-03 11:33:43 UT1 · P1 2026-03-03 08:45:35 UT1 ·
    U1 2026-03-03 09:51:18 UT1 · U2 2026-03-03 11:06:30 UT1 · U3 2026-03-03
    12:00:54 UT1 · U4 2026-03-03 13:16:04 UT1 · P4 2026-03-03 14:21:56 UT1`；
  - 时间面板改为 2025-09-07T18:12:58 后为三次月全食接触文本，前缀
    `月全食 2025-03-14 06:58:47 UT1 · P1 2025-03-14 03:58:42 UT1 · U1
    2025-03-14 05:10:54 UT1 · U2 2025-03-14 06:27:57 UT1 · U3 2025-03-14
    07:29:35 UT1 · U4 2025-03-14 08:46:38 UT1 · P4 2025-03-14 09:58:55
    UT1 · …`（后接 2025-09-07 与 2026-03-03）；
  - 同时 `state.lunar_eclipse` 仍为 `当前 月全食 · 前后 180 天 3 次月食`；
    启动到读取 7.99 秒。
- 结果：三套构建零告警，CTest 19/19、20/20、20/20；文档相对链接扫描与
  `git diff --check` 通过；LAP 冒烟通过。

## 来源与边界

- 接触定义、公式、输入前提与边界沿用
  [ADR-0413](0413-western-lunar-eclipse-contacts.md)；
- 应用月食视图与 LAP 语义状态做法沿用
  [ADR-0412](0412-app-lunar-eclipse-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉；
- 不接入共享目标时刻、日食、可见性、页面或盘种。
