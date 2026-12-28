# ADR-0427：应用主限方向汇总加入映点与对映点（第 14 族）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp/.cpp` 的
  `WesternPrimaryDirectionsViewModel::rows` 在“辅助点”行后插入“映点”
  行（共 14 行）；`make_western_primary_directions_view_model` 以默认
  `PrimaryDirectionOptions` 额外调用
  `western::primary_directions_to_antiscia`；只读 LAP
  `state.primary_directions` 随行拼接自动包含第 14 族；不改变页面、盘种、
  菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域算法、
  星历、LAP 键、数据文件或依赖
- 承接：[ADR-0426](0426-western-primary-direction-antiscia.md) 的领域映点
  与对映点主限 API、[ADR-0319](0319-app-primary-direction-summary-lap-state.md)
  与 [ADR-0327](0327-app-primary-direction-summary-extended-midpoints.md)
  的应用主限汇总与只读 LAP 语义状态模式，以及
  [ADR-0416](0416-app-primary-direction-summary-mundane-contra-parallels.md)
  的世界反平行接入方式

## 背景

领域在 ADR-0426 提供十曜至映点与对映点的主限弧（固定 200 条），但应用
主限方向汇总（ADR-0319/ADR-0327/ADR-0416）仍为 13 族，只读 LAP
`state.primary_directions` 读不到该族。本轮按既有语义视图模式把该族接入
汇总，不新增视觉。

## 决定

1. `WesternPrimaryDirectionsViewModel::rows` 固定 14 行，顺序为角度、星对、
   黄道平行、宫头、联合、世界、世界反平行、赫尔墨斯点、辅助点、映点、
   月虚点（真交点）、恒星、中点、扩展中点；新增“映点”行由
   `primary_directions_to_antiscia(chart, options)` 的 `directions` 汇总为
   `N 条 · 直接弧 min°–max°`（空族仅 `N 条`），与其他族同格式。
2. 其余 13 行顺序与内容不变；四角方向 `angle_directions`、
   `WesternViewModel` 字段与主程序填充逻辑不变。
3. 只读 LAP `state.primary_directions` 以既有行拼接自动包含第 14 族，不
   新增 LAP 键；不改变页面、盘种、菜单、布局、绘制或截图。
4. 该族失败时返回带 `primary directions to antiscia` 上下文的错误（沿用
   其他族的包装方式）；不修改 `Chart`、不新增算法或数据。

## 验证

- `app/tests/app_test.cpp`：主限汇总断言 `rows.size() == 14`、14 个标签
  顺序（含“映点”）、各固定族条数（映点 200、世界反平行 90、赫尔墨斯点
  70、辅助点 40、月虚点 60、恒星 600、中点 1320、扩展中点 3420）、映点
  条数同领域 API 一致、四角文本 40 条、上升非有限报错；专项
  `qizheng.app` 通过 8.47 秒。
- 真实 LAP `state.primary_directions`（启动 7.80 秒）为 14 族，含
  `辅助点 40 条 · 直接弧 0.063°–87.062° · 映点 200 条 · 直接弧
  0.074°–71.646° · 月虚点（真交点） 60 条`。
- 三套构建零告警，CTest 19/19、20/20、20/20；文档相对链接扫描与
  `git diff --check` 通过；LAP 冒烟通过。

## 来源与边界

- 映点与对映点定义、公式、校验与边界沿用
  [ADR-0426](0426-western-primary-direction-antiscia.md)；
- 应用主限汇总与只读 LAP 语义状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md)、
  [ADR-0327](0327-app-primary-direction-summary-extended-midpoints.md)
  与 [ADR-0416](0416-app-primary-direction-summary-mundane-contra-parallels.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉；不接入主限
  页面、盘种或其他方向族。
