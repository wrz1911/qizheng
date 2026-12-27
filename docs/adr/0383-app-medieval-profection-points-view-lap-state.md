# ADR-0383：应用中世纪小限整盘旋转点视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternMedievalProfectionPointsViewModel`（含 `natal_jd_tdb`、
  `target_jd_tdb`、`age_years`、`shift_deg`、`summary`、`points`、
  `points_text`）；新增
  `make_western_medieval_profection_points_view_model(chart,
  target_jd_tdb, options)`（默认 `MedievalProfectionOptions{}`：
  365.2422 天/年、从本命上升起、顺行）；`app/src/western_view_model.cpp`
  以同一目标时刻调用 `medieval_profection_at` 求年龄与累计位移，并调用
  `medieval_profection_points` 求十曜、上升与中天的旋转点；`app/src/
  shell.hpp` 的 `ShellViews` 追加 `medieval_profection_points` 指针，
  `app/src/main.cpp` 与既有中世纪小限视图同处构建（初始视图用星盘
  时刻，重建用共享目标时刻，留空取星盘时刻），并新增只读 LAP 状态
  `state.medieval_profection_points` 与
  `state.medieval_profection_points_list`；不改变页面、盘种、菜单、
  布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/shell.hpp`、
  `app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0239](0239-western-medieval-profection-points.md) 的中世纪
  连续度数小限整盘旋转点领域 API（`medieval_profection_points(chart,
  target_jd_tdb, options)`：复用 `medieval_profection_at` 的
  `shift_deg`，把本命十曜（含天王、海王、冥王）、上升与中天统一旋转并
  归一到 [0, 360)，按 `ChartPoint` 枚举序返回 12 项；只读取本命时刻、
  十曜黄经、上升/中天与选项，不读取宫头、速度、相位、地点或地球定向，
  不调用星历）、[ADR-0326](0326-app-medieval-profection-view-lap-state.md) 已接入
  的中世纪连续度数小限视图，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 小限整盘旋转点列表未接入
  应用的现状

## 背景

中世纪连续度数小限的整盘旋转点领域 API 已由 ADR-0239 提供：
`medieval_profection_points` 返回十曜、上升与中天旋转后的 12 个点；
应用侧已有整宫小限与连续度数小限视图，但整盘旋转点仍无应用视图或
LAP。本轮沿用既有语义接入做法，只做该视图及只读 LAP 状态，不改变
界面视觉；与既有连续度数小限视图共用目标时刻（初始视图为星盘时刻，
重建用共享目标时刻，留空取星盘时刻）。

## 决定

- 新增 `WesternMedievalProfectionPointsViewModel`，含 `natal_jd_tdb`、
  `target_jd_tdb`、`age_years`、`shift_deg`、`summary`、`points`、
  `points_text`；由 `ShellViews` 的 `medieval_profection_points` 指针
  保存（与既有中世纪小限视图同处按共享目标时刻构建），不改动既有字段、
  主盘显示与页面视觉。
- 新增 `make_western_medieval_profection_points_view_model(chart,
  target_jd_tdb, options)`：调用 `medieval_profection_at` 与
  `medieval_profection_points`（同一目标、选项），条目按 `ChartPoint`
  枚举序，格式如 `太阳 本命 238.922° 推进 238.922°`（本命与推进黄经
  均三位小数）；`summary` 如 `小限旋转点 12 点 · 目标 0.000 岁 · 位移
  0.000°`；`points_text` 以 ` · ` 连接。计算失败时返回带
  `medieval profection points view` 上下文的错误。
- 主程序与既有中世纪小限视图同处调用并保存视图指针（初始视图用星盘
  时刻，重建用共享目标时刻，留空取星盘时刻），供只读 LAP 状态与测试
  使用；新增 `state.medieval_profection_points`（摘要）与
  `state.medieval_profection_points_list`（条目连接文本）。
- 本视图不旋转宫头或其他锚点，不加入整宫序号，不改动小限 API、锚点、
  相位计算或既有视图，不新增领域 API、星历或数据文件。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用
  `medieval_profection_at(chart, natal_jd)` 与
  `medieval_profection_points(chart, natal_jd)`，按 `chart_point_name`
  与三位小数逐条拼期望，核对 `points`、`points_text`、`summary` 与
  `natal_jd_tdb`/`target_jd_tdb`/`age_years`/`shift_deg`；目标早于本命
  返回错误。专项 `ctest -R 'qizheng.app$'` 通过约 8.12 秒。
- 真实 LAP：启动到读取状态约 8.02 秒，
  `state.medieval_profection_points` 为 `小限旋转点 12 点 · 目标 0.000
  岁 · 位移 0.000°`，`state.medieval_profection_points_list` 为 12 条
  （首条 `太阳 本命 238.922° 推进 238.922°`，末条 `中天 本命
  62.328° 推进 62.328°`）。
- 三套构建零告警，CTest 19/19、20/20、20/20；文档相对链接扫描无
  缺失；`git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命在中世纪小限下的整盘旋转点语义文本；每次视图
  重建计算一次（只读取本命锚点，不调用星历），不进入每帧绘制；
  真实星历下启动到读取完成约 8.02 秒。
- 页面、盘种、视觉与截图不变；本视图不含宫头旋转、其他锚点、整宫
  小限或页面。

## 来源与边界

- 整盘旋转点的旋转量、锚点集合、排序与输入前提沿用
  [ADR-0239](0239-western-medieval-profection-points.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0326](0326-app-medieval-profection-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
