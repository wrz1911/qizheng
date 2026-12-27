# ADR-0412：应用月食视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternLunarEclipseViewModel` 与
  `make_western_lunar_eclipse_view_model(provider, jd_tdb)` 声明；
  `app/src/western_view_model.cpp` 调用领域 `lunar_eclipse_state`（当前
  星盘时刻）与 `find_lunar_eclipses`（前后各 180 天），生成摘要、7 行
  几何、事件列表与拼接文本；`WesternViewModel` 追加可选 `lunar_eclipse`；
  `app/src/main.cpp` 在本命视图初始与每次输入重建后以星盘 TDB 时刻填充，
  并新增只读 LAP 状态 `state.lunar_eclipse`、`state.lunar_eclipse_list` 与
  `state.lunar_eclipse_events`；不改变页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域算法、星历、数据文件或依赖
- 承接：[ADR-0411](0411-western-lunar-eclipse.md) 的领域月食几何与
  最大食搜索（球体影锥、无 Danjon 放大）、
  [ADR-0410](0410-app-moon-illumination-view-lap-state.md) 的应用月相照明
  视图与只读 LAP 状态模式

## 背景

领域在 ADR-0411 提供月食状态与窗口搜索，但应用层没有对应语义视图，
LAP 也读不到当前星盘时刻的月食几何或窗口内月食事件。应用月相照明视图
（ADR-0410）已把 `moon_illumination` 接入本命视图与只读 LAP；本轮以相同
方式把月食几何接入，不新增页面或视觉。

## 决定

1. 新增 `WesternLunarEclipseViewModel`：
   - 当前时刻字段来自 `western::lunar_eclipse_state(provider, jd_tdb)`：
     `kind`、`separation_deg`、`umbral_radius_deg`、`penumbral_radius_deg`、
     `moon_radius_deg`、`umbral_magnitude`、`penumbral_magnitude`；
   - `summary` 如 `当前 无月食 · 前后 180 天 2 次月食`；
   - `rows` 固定 7 行（类型、轴距、本影角半径、半影角半径、月球角半径、
     本影食分、半影食分），角度 3 位小数，食分 3 位小数（可为负）；
     `rows_text` 以 ` · ` 连接 `标签 值`；
   - `events`：窗口 `[jd_tdb − 180, jd_tdb + 180]`（总 360 天，未超过领域
     400 天上限）内 `find_lunar_eclipses` 的非 None 事件，按最大食时刻
     升序；每条为
     `<类型> <最大食 UT1 时刻> UT1 · 本影食分 <3位> · 半影食分 <3位>`，例如
     `月全食 2025-09-07 18:11:49 UT1 · 本影食分 1.344 · 半影食分 2.326`；
     `events_text` 以 ` · ` 连接（无事件时为空）。
2. 新增 `make_western_lunar_eclipse_view_model(provider, jd_tdb)`：调用上述
   领域函数；最大食时刻经 `ut1_jd_from_tdb`/`civil_from_ut1_jd` 转为 UT1
   文本（因此需要 `qizheng_ephemeris`）；任一领域调用失败返回带
   `lunar eclipse view` 上下文的错误；不修改领域对象、不改变界面视觉。
3. `WesternViewModel` 追加可选 `lunar_eclipse`。主程序在本命视图初始与
   每次输入重建后以 `chart.request.jd_tdb` 填充；失败仅打印错误，不影响
   其他视图。
4. LAP 新增只读状态：
   - `state.lunar_eclipse`：`summary`；
   - `state.lunar_eclipse_list`：`rows_text`；
   - `state.lunar_eclipse_events`：`events_text`。
   其余 LAP 对象、盘种、页面、布局、绘制与截图不变；未接入共享目标
   时刻、日食、接触时刻、可见性或页面。

## 测试

- `app/tests/app_test.cpp`：
  - 测试桩 provider 增加可选 `sun_distance_km`/`moon_distance_km`（默认
    1.0 km）与 `moon_latitude_deg`（默认 0°），不影响既有测试；
  - 以太阳 149597870.7 km、月球 384400 km、月黄纬 0.2° 构造桩，核对
    当前状态字段、7 行标签/值、`summary`、`events`/`events_text` 与独立
    调用 `lunar_eclipse_state`/`find_lunar_eclipses` 并拼装一致；
  - 以 `moon_shift=172.22104337362154` 使星盘时刻为满月，核对当前状态为
    月全食、本影食分 > 1、摘要前缀 `当前 月全食 · 前后 180 天 `；非有限
    TDB 返回错误。专项 `qizheng.app` 通过 8.40 秒。
- 真实 LAP（默认星盘 UT1 2025-11-21 00:00:00）：
  - 初始 `state.lunar_eclipse`：`当前 无月食 · 前后 180 天 2 次月食`；
    列表：`类型 无月食 · 轴距 170.790° · 本影角半径 0.632° · 半影角半径
    1.171° · 月球角半径 0.245° · 本影食分 -346.876 · 半影食分 -345.774`；
    事件：`月全食 2025-09-07 18:11:49 UT1 · 本影食分 1.344 · 半影食分
    2.326 · 月全食 2026-03-03 11:33:43 UT1 · 本影食分 1.133 · 半影食分
    2.166`；
  - 通过时间面板把星盘时刻改为 UTC 2025-09-07 18:12:58 后：
    `当前 月全食 · 前后 180 天 3 次月食`；列表：`类型 月全食 · 轴距
    0.272° · 本影角半径 0.727° · 半影角半径 1.256° · 月球角半径 0.269° ·
    本影食分 1.344 · 半影食分 2.326`；事件：`月全食 2025-03-14 06:58:47
    UT1 · 本影食分 1.160 · 半影食分 2.242 · 月全食 2025-09-07 18:11:49
    UT1 · 本影食分 1.344 · 半影食分 2.326 · 月全食 2026-03-03 11:33:43
    UT1 · 本影食分 1.133 · 半影食分 2.166`；
  - 启动到读取约 7.98 秒。
- 结果：三套构建零告警，CTest 19/19、20/20、20/20；文档相对链接扫描与
  `git diff --check` 通过；LAP 冒烟通过。

## 来源与边界

- 领域公式、输入前提与边界沿用
  [ADR-0411](0411-western-lunar-eclipse.md)（球体影锥几何、食分可为负、
  无 Danjon 放大、无日食/接触时刻/可见性）；
- 应用视图与 LAP 语义状态做法沿用
  [ADR-0410](0410-app-moon-illumination-view-lap-state.md) 与
  [ADR-0337](0337-app-lunar-phase-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉；
- 不接入共享目标时刻、日食、食相接触时刻/可见性、时区/民用历、页面或
  盘种。
