# ADR-0360：应用行星黄经相位（东出/西入）视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternPlanetaryPhaseViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternPlanetaryPhaseViewModel> planetary_phases`；新增
  `make_western_planetary_phase_view_model(chart)`；
  `app/src/western_view_model.cpp` 调用 `planetary_phases(chart)` 并经
  `planetary_phase_kind_name` 生成太阳黄经、三类计数与水星至土星黄经
  相位文本；`app/src/main.cpp` 在本命视图初始构建与每次重建后填充该
  字段，并新增只读 LAP 状态 `state.planetary_phases` 与
  `state.planetary_phases_list`；不改变页面、盘种、菜单、布局、绘制或
  截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0222](0222-western-planetary-phases.md) 的行星黄经相位
  领域 API（`planetary_phases(chart)`：只对水星、金星、火星、木星、土星
  按从行星黄经顺行到太阳黄经的角距分类，(0,180) 为东出、(180,360) 为
  西入，合/冲 0°/180° 在 1e-12° 容差内记未定；返回归一黄经与顺行角距；
  不调用星历），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) “古典尊贵”节行星黄经相位
  已有独立领域 API 而未接入应用的现状

## 背景

行星黄经相位（oriental/occidental）领域 API 已由 ADR-0222 提供：
`planetary_phases(chart)` 返回太阳黄经与水、金、火、木、土五颗行星各自
的相位类别（东出/西入/未定）、归一黄经与从行星黄经顺行到太阳黄经的
角距；只读取太阳与这五颗行星的黄经，不读取速度、黄纬、宫头、地点或
地球定向，不调用星历。应用侧已有宗派半球与 hayz 等古典参数语义视图，
但行星黄经相位仍无应用视图或 LAP；本轮沿用既有语义接入做法，只做该
视图及只读 LAP 状态，不改变界面视觉。

## 决定

1. 在应用视图模型新增 `WesternPlanetaryPhaseViewModel`（`summary`、
   `bodies`、`bodies_text`），并在 `WesternViewModel` 中追加可选
   `planetary_phases`；新增
   `make_western_planetary_phase_view_model(chart)`。
2. 计算口径：
   - 调用 `planetary_phases(chart)`；
   - `bodies` 按水、金、火、木、土顺序保存每条 `星体中文名 东出/西入/
     未定 黄经 …° 顺行角距 …°`（黄经与顺行角距三位小数）；
   - `summary` 为 `太阳 黄经 …° · 5 曜 · 东出 N · 西入 M · 未定 K`
     （太阳黄经三位小数，计数按 `PlanetaryPhaseKind` 枚举顺序）；
   - `bodies_text` 以 ` · ` 连接；太阳或五颗行星黄经缺失/非有限时返回
     带 `planetary phase view` 上下文的错误。
3. `app/src/main.cpp` 在本命视图初始构建与每次重建后调用上述函数并
   填充 `WesternViewModel::planetary_phases`；LAP 新增只读
   `state.planetary_phases`（摘要）与 `state.planetary_phases_list`
   （五颗行星文本）；不改页面、盘种、布局、绘制或截图。
4. 真实 LAP 读取（默认测试盘）：`state.planetary_phases` 为
   `太阳 黄经 238.922° · 5 曜 · 东出 3 · 西入 2 · 未定 0`；
   `state.planetary_phases_list` 为 5 条（`水星 东出 黄经 237.485°
   顺行角距 1.437° · 金星 东出 ... · 火星 西入 ... · 木星 东出 ... ·
   土星 西入 ...`）；启动到读取约 7.99 秒。
5. 验证：`app/tests/app_test.cpp` 在本命盘上独立调用
   `planetary_phases(chart)` 核对 `summary`、5 条星体文本与
   `bodies_text`；太阳黄经 NaN 返回错误；三套构建零告警，CTest 19/19、
   20/20、20/20，文档相对链接扫描 0 缺失，`git diff --check` 与 LAP
   冒烟通过。

## 后果

- 应用可经 LAP 读取本命水、金、火、木、土相对太阳的东出/西入相位、
  归一黄经与顺行角距；每次本命视图重建计算一次（只用黄经，不调用
  星历），不进入每帧绘制；真实星历下启动到读取完成约 7.99 秒。
- 页面、盘种、视觉与截图不变；本视图不含太阳、月亮盈亏、外行星、
  虚点、升落/赤纬、行星吉凶极性/加权或页面。

## 来源与边界

- 行星黄经相位的参与星体、角距口径与边界容差沿用
  [ADR-0222](0222-western-planetary-phases.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0359](0359-app-hayz-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
