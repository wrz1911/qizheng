# ADR-0434：应用主限方向汇总加入宫头映点与对映点（第 15 族）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp/.cpp` 的
  `WesternPrimaryDirectionsViewModel::rows` 在“映点”行后插入“宫头映点”
  行（共 15 行）；`make_western_primary_directions_view_model` 以默认
  `PrimaryDirectionOptions` 额外调用
  `western::primary_directions_to_house_cusp_antiscia`；只读 LAP
  `state.primary_directions` 随现有行拼接自动包含第 15 族；不改变页面、
  盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域算法、
  星历、LAP 键、数据文件或依赖
- 承接：[ADR-0433](0433-western-primary-direction-house-cusp-antiscia.md)
  的领域宫头映点主限 API、[ADR-0427](0427-app-primary-direction-summary-antiscia.md)
  的第 14 族接入方式，以及
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md)/
  [ADR-0327](0327-app-primary-direction-summary-extended-midpoints.md)/
  [ADR-0416](0416-app-primary-direction-summary-mundane-contra-parallels.md)
  的主限汇总与只读 LAP 模式

## 背景

领域在 ADR-0433 提供十曜至十二宫头映点与对映点的主限弧（固定 240 条），
但应用主限方向汇总（ADR-0319/0327/0416/0427）仍为 14 族，只读 LAP
`state.primary_directions` 读不到该族。本轮沿用既有语义视图模式把它接入
汇总，不新增视觉。

## 决定

1. `WesternPrimaryDirectionsViewModel::rows` 固定 15 行，顺序为角度、星对、
   黄道平行、宫头、联合、世界、世界反平行、赫尔墨斯点、辅助点、映点、
   宫头映点、月虚点（真交点）、恒星、中点、扩展中点；新增“宫头映点”行由
   `primary_directions_to_house_cusp_antiscia(chart, options)` 的
   `directions` 汇总为 `N 条 · 直接弧 min°–max°`（空族仅 `N 条`），与
   其他族同格式。
2. 其余 14 行顺序与内容不变；四角方向 `angle_directions`、
   `WesternViewModel` 字段与主程序填充逻辑不变。
3. 只读 LAP `state.primary_directions` 以既有行拼接自动包含第 15 族，不
   新增 LAP 键；不改变页面、盘种、菜单、布局、绘制或截图。
4. 该族失败时返回带 `primary directions to house cusp antiscia` 上下文
   的错误（沿用其他族包装方式）；不修改 `Chart`、不新增算法或数据。

## 验证

- `app/tests/app_test.cpp`：主限汇总断言 `rows.size() == 15`、15 个标签
  顺序（含“宫头映点”）、固定族条数（宫头映点 240、映点 200、世界反平行
  90、赫尔墨斯点 70、辅助点 40、月虚点 60、恒星 600、中点 1320、扩展
  中点 3420）、宫头映点条数同领域 API 一致、四角文本 40 条与上升非有限
  报错；专项 `qizheng.app` 通过 8.30 秒。
- 真实 LAP（启动 7.79 秒）`state.primary_directions` 为 15 族，含
  `… 辅助点 40 条 · 直接弧 0.063°–87.062° · 映点 200 条 · 直接弧
  0.074°–71.646° · 宫头映点 240 条 · 直接弧 0.313°–86.562° · 月虚点
  （真交点） 60 条 …`。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接扫描与
  `git diff --check` 通过；LAP 冒烟通过。

## 后果

- 应用主限方向汇总从 14 族扩展到 15 族，LAP 文本追加“宫头映点 240 条”
  一段；页面、盘种、布局、绘制与截图不变。
- 宫头映点族领域 API 不写入 `Chart`，也不新增其他应用字段。

## 来源与边界

- 宫头映点/对映点主限的定义、公式、校验与顺序沿用
  [ADR-0433](0433-western-primary-direction-house-cusp-antiscia.md)；
- 应用主限汇总与只读 LAP 语义状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md)、
  [ADR-0327](0327-app-primary-direction-summary-extended-midpoints.md)、
  [ADR-0416](0416-app-primary-direction-summary-mundane-contra-parallels.md)
  与 [ADR-0427](0427-app-primary-direction-summary-antiscia.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉；不接入主限
  页面、盘种或其他方向族。
