# ADR-0407：应用三限 T II/minor 推运视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `make_western_tertiary_ii_progression_view_model(provider, natal_request,
  target, allow_converse = false)` 声明；`app/src/western_view_model.cpp`
  调用 `tertiary_ii_progression_moment`（默认 `month_days = 29.530588`、
  `year_days = 365.2422`，可显式覆盖；`allow_converse` 支持逆向），再以
  推进 TDB 显式换算 UT1/TT 并复用 `make_western_view_model` 的推运双轮
  字段；`app/src/shell.hpp` 的 `ShellViews` 追加 `western_tertiary_ii`；
  `app/src/main.cpp` 新增 `build_tertiary_ii_view` lambda 与
  `western_tertiary_ii_view`，在初始与每次输入重建后填充（与 T I 共用
  目标时刻），并新增只读 LAP 状态 `state.tertiary_ii_progression` 与
  `state.tertiary_ii_progression_aspects`；不改变页面、盘种、菜单、
  布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/shell.hpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域 API、星历、数据文件或依赖
- 承接：[ADR-0203](0203-western-tertiary-ii-minor-progressions.md) 的
  T II/minor 时间键与推运盘领域 API（默认 1 朔望月 = 1 回归年，
  `age_years = (target - natal) / year_days`、
  `progressed = natal + age_years * month_days`；可覆盖月长/年长；
  默认拒绝目标早于本命，`allow_converse=true` 支持逆向）、
  [ADR-0204](0204-western-tertiary-ii-progression-range-search.md) 的
  T II/minor 相位范围搜索、[ADR-0193](0193-western-progression-charts.md)
  的推运盘构建、[ADR-0311](0311-app-tertiary-progression-view-lap-state.md)
  的应用三限 T I 视图做法，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 5 域“三限”的现状

## 背景

三限 T II/minor 时间键与推运盘领域 API 已由 ADR-0203 提供，应用已由
ADR-0311 接入三限 T I 视图与只读 LAP 语义状态，但 T II/minor 视图仍未
接入。本轮沿用 T I 视图做法，新增 T II/minor 三限视图与只读 LAP 状态，
不改变界面视觉、次限推运页面、盘种或 T I 视图。

## 决定

- 新增 `make_western_tertiary_ii_progression_view_model(provider,
  natal_request, target, allow_converse = false)`，返回
  `WesternViewModel`：`target` 为空时目标取星盘时刻（年数 0，推运盘等于
  本命盘）；非空时以 `western::TertiaryIIProgressionOptions`
  （`allow_converse`）调用 `tertiary_ii_progression_moment`，`age_years`
  为 0 时沿用本命 UT1/TT，否则由推进 TDB 换算 UT1/TT，再以本命地点与
  宫制调用 `make_western_view_model` 重建推运盘。
- 视图复用推运双轮字段：`progression_natal_bodies` 保存内圈本命十曜，
  `progression_cross_aspects`/`progression_lines` 按关系盘 10×10 规则
  保存推运→本命跨盘相位（前缀“三”），另存本命福点；
  `progression_rows` 为 `本命`、`目标`、`推运`、`年数`（`N.NNN 年`，逆向
  为 `N.NNN 年（逆向）`），有本命福点时追加 `本命福点`，`target` 为空时
  追加 `说明 目标时刻留空，取星盘时刻`；`title` 为 `三限推运`、
  `subtitle` 为 `三限推运 T II/minor · <宫制>`；`footer` 列出本命/目标/
  推运 TDB 与推运 UT1/TT。错误分别加 `tertiary ii progression` 等上下文；
  不修改 `Chart`、T I 视图、盘种、页面或既有视图字段。
- `ShellViews` 追加 `const WesternViewModel* western_tertiary_ii = nullptr`；
  `main.cpp` 新增 `build_tertiary_ii_view` lambda，在本命视图初始构建与
  每次输入重建后以 `next_target_moment`（与 T I、次限共用）重建视图；
  LAP 新增只读 `state.tertiary_ii_progression` 与
  `state.tertiary_ii_progression_aspects`。不改变页面、盘种、布局、绘制
  或截图；不含推运搜索页面、其他时间键变体或页面。

## 验证

- `app/tests/app_test.cpp` 以桩 provider 核对：空目标视图标题/副标题
  （`三限推运 T II/minor · Placidus`）、6 行（`年数 0.000 年`、`说明
  目标时刻留空，取星盘时刻`）、推进 TDB 等于本命；30 年目标
  （`年数 30.000 年`、`chart.request.jd_tdb` 等于
  `tertiary_ii_progression_moment` 的 `progressed_jd_tdb`、跨盘相位与
  连线同 `build_relationship_chart` 一致、footer 含目标 TDB 与推运
  UT1）；目标早于本命默认拒绝；`allow_converse=true` 时得到
  `-30.000 年（逆向）`；`ctest -R 'qizheng.app$'` 通过约 8.30 秒。
- 真实 LAP（默认测试盘本命 UT1 2025-11-21 00:00:00）：初始
  `state.tertiary_ii_progression` 为 `本命 UT1 2025-11-21 00:00:00 ·
  目标 UT1 2025-11-21 00:00:00 · 推运 UT1 2025-11-21 00:00:00 · 年数
  0.000 年 · 本命福点 狮子 20°18′ · 说明 目标时刻留空，取星盘时刻`；
  通过“时间/地点”面板把共享目标时刻改为 UTC 2027-06-01 12:00:00 后，
  更新为 `本命 UT1 2025-11-21 00:00:00 · 目标 UT1 2027-06-01 12:00:00
  · 推运 UT1 2026-01-05 01:46:59 · 年数 1.526 年 · 本命福点 狮子
  20°18′`，`state.tertiary_ii_progression_aspects` 首条 `三日→日 合相
  0.0°/0.0°`；启动到读取约 7.93 秒。
- 页面、盘种、视觉与截图不变。

## 来源与边界

- T II/minor 时间键公式、默认朔望月/回归年、逆向、推运盘构建与输入
  前提沿用 [ADR-0203](0203-western-tertiary-ii-minor-progressions.md)、
  [ADR-0204](0204-western-tertiary-ii-progression-range-search.md) 与
  [ADR-0193](0193-western-progression-charts.md)；
- 应用推运视图与 LAP 状态做法沿用
  [ADR-0311](0311-app-tertiary-progression-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
