# ADR-0410：应用月相照明视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternMoonIlluminationViewModel` 与
  `make_western_moon_illumination_view_model(provider, jd_tdb)` 声明；
  `app/src/western_view_model.cpp` 调用领域 `moon_illumination`，复制
  相位角、照亮比例、日月地心距离与 `waxing`，生成摘要与六行标签/值；
  `WesternViewModel` 追加可选 `moon_illumination`；`app/src/main.cpp`
  在本命视图初始与每次重建后以星盘 TDB 时刻填充，并新增只读 LAP 状态
  `state.moon_illumination` 与 `state.moon_illumination_list`；不改变
  页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`docs/WESTERN.md`、`README.md`、`AGENTS.md`；
  不新增领域算法、星历、数据文件或依赖
- 承接：[ADR-0409](0409-western-moon-illumination.md) 的领域
  `MoonIllumination` 与 `moon_illumination`、
  [ADR-0337](0337-app-lunar-phase-view-lap-state.md) 的应用月相时刻
  语义视图与只读 LAP 状态模式

## 背景

领域在 ADR-0409 提供月相照明（视黄经差、相位角、照亮比例、日月地心距离
与盈亏），但应用层没有对应语义视图，LAP 也读不到当前星盘时刻的照明
数值。应用月相时刻视图（ADR-0337）已把 `lunar_phase_times` 接入本命
视图的 `lunar_phases` 字段与只读 LAP 状态；本轮以相同方式把
`moon_illumination` 接入，不新增页面或视觉。

## 决定

1. 新增 `WesternMoonIlluminationViewModel`：保存领域返回的
   `elongation_deg`、`phase_angle_deg`、`illuminated_fraction`、
   `moon_distance_km`、`sun_distance_km`、`waxing`，并生成：
   - `summary`：`照亮 <比例3位> · 相位角 <角度3位>° · 盈月|亏月或朔望`；
   - `rows`：固定 6 行（视黄经差/相位角/照亮比例/月地距离/日地距离/盈亏），
     角度三位小数、照明比例三位、距离一位 + ` km`；
   - `rows_text`：以 ` · ` 连接 `标签 值`。
   `盈亏` 在 `waxing=true` 时为 `盈月`，否则为 `亏月或朔望`（含精确
   0°/180° 时刻，与领域 `waxing` 的 `(0, 180)` 定义一致）。
2. 新增 `make_western_moon_illumination_view_model(provider, jd_tdb)`：
   调用 `western::moon_illumination`；失败返回带
   `moon illumination view` 上下文的错误；不调用其他领域路径、不修改
   领域对象、不需要 UT1/TT 换算、不改变界面视觉。
3. `WesternViewModel` 追加可选 `moon_illumination`。主程序在本命视图
   初始与每次输入重建后以 `chart.request.jd_tdb` 填充；失败仅打印错误，
   不影响其他视图。
4. LAP 新增只读状态：
   - `state.moon_illumination`：`summary`；
   - `state.moon_illumination_list`：`rows_text`。
   其余 LAP 对象、盘种、页面、布局、绘制与截图不变；未接入共享目标
   时刻、食相、月升落或民用历换算。

## 测试

- `app/tests/app_test.cpp`：以桩 provider 在星盘时刻直接调用
  `moon_illumination` 与视图函数，核对六个数值字段/`waxing`、摘要、
  6 行标签/值与 `rows_text` 与独立拼装一致；非有限 TDB 返回错误。专项
  `qizheng.app` 通过 8.30 秒。
- 真实 LAP（默认星盘 UT1 2025-11-21 00:00:00）：
  - 初始 `state.moon_illumination`：`照亮 0.006 · 相位角 170.764° ·
    盈月`；列表：`视黄经差 7.779° · 相位角 170.764° · 照亮比例 0.006 ·
    月地距离 406444.5 km · 日地距离 147803536.1 km · 盈亏 盈月`；
  - 通过时间面板把星盘时刻改为 UTC 2025-11-28 06:58:48（上弦附近）后：
    `照亮 0.501 · 相位角 89.851° · 盈月`，列表 `视黄经差 90.000° ·
    相位角 89.851° · 照亮比例 0.501 · 月地距离 383053.4 km · 日地距离
    147594357.1 km · 盈亏 盈月`；
  - 以 `--utc 2025-12-04T23:14:05` 启动（满月附近）：`照亮 0.998 ·
    相位角 4.984° · 亏月或朔望`，列表 `视黄经差 180.000° · 相位角
    4.984° · 照亮比例 0.998 · 月地距离 357217.9 km · 日地距离
    147431018.0 km · 盈亏 亏月或朔望`；
  - 启动到读取约 7.95 秒（第二个会话 7.93 秒）。
- 结果：三套构建零告警，CTest 19/19、20/20、20/20；文档相对链接扫描与
  `git diff --check` 通过；LAP 冒烟通过。

## 来源与边界

- 领域公式、输入前提与边界沿用
  [ADR-0409](0409-western-moon-illumination.md)；
- 应用视图与 LAP 语义状态做法沿用
  [ADR-0337](0337-app-lunar-phase-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉；
- 不接入共享目标时刻、食相、月升落、时区/民用历换算、页面或盘种。
