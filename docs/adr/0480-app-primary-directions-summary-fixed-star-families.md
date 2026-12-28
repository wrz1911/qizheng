# ADR-0480：应用主限方向汇总加入固定恒星方向族

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.cpp` 的
  `make_western_primary_directions_view_model` 在原有 15 个十曜方向族之后
  追加 9 个固定恒星方向族行（`恒星至角度`、`恒星之间`、`恒星至宫头`、
  `恒星至七点`、`恒星至辅助点`、`恒星至中点`、`恒星至映点`、`恒星至宫头
  映点`、`恒星至虚点`），`WesternPrimaryDirectionsViewModel::rows` 由 15 行
  变为 24 行；`app/src/western_view_model.hpp` 文档与
  `app/tests/app_test.cpp` 更新；`state.primary_directions` 自动包含新行，
  未新增 LAP 键；不改既有 15 族顺序/文本与四角文本、页面、盘种或视觉
- 范围：`app/src/western_view_model.cpp`、`app/src/western_view_model.hpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域算法、
  星历、LAP 键、依赖或页面
- 承接：[ADR-0319](0319-app-primary-direction-summary-lap-state.md) 的
  应用主限方向汇总、[ADR-0317](0317-western-primary-direction-fixed-stars.md)
  的十曜至固定恒星，以及 ADR-0458/0460/0462/0464/0468/0471/0474/0476/0478
  的固定恒星方向族

## 背景

应用主限方向汇总（`make_western_primary_directions_view_model`）与只读 LAP
`state.primary_directions` 原有 15 行，覆盖十曜至各类方向点的方向族；而
2026 年下半年新增的 9 个固定恒星方向族（恒星至角度、恒星之间、恒星至
十二宫头、七赫尔墨斯点、四辅助点、本命中点、十曜映点、宫头映点与六月球
虚点）只出现在各自语义视图与只读 LAP 状态中，尚未进入主限汇总，汇总不
完整。

## 决定

1. 在既有 15 行之后追加 9 行，顺序为 `恒星至角度`、`恒星之间`、`恒星至
   宫头`、`恒星至七点`、`恒星至辅助点`、`恒星至中点`、`恒星至映点`、
   `恒星至宫头映点`、`恒星至虚点`；行值格式沿用
   `N 条 · 直接弧 min°–max°`（空族仅 `N 条`）。
2. 依次调用 `primary_directions_from_fixed_stars`、
   `primary_directions_between_fixed_stars`、
   `primary_directions_from_fixed_stars_to_house_cusps`、
   `primary_directions_from_fixed_stars_to_hermetic_lots`、
   `primary_directions_from_fixed_stars_to_auxiliary_points`、
   `primary_directions_from_fixed_stars_to_midpoints`、
   `primary_directions_from_fixed_stars_to_antiscia`、
   `primary_directions_from_fixed_stars_to_house_cusp_antiscia` 与
   `primary_directions_from_fixed_stars_to_lunar_points`（应用显式选择
   `NodeModel::TrueNode`），与既有视图/状态使用相同默认选项。
3. 任一固定恒星方向族失败时返回带其错误上下文的错误，行为与既有族一致；
   既有 15 族顺序、四角方向文本、选项回显与 `state.primary_directions`
   前缀不变。
4. 更新 hpp 文档注释与 app 测试（24 行标签与条数）；`state.primary_directions`
   自动包含新行，不新增 LAP 键；不改页面、盘种、布局或视觉；不新增领域
   算法。

## 验证

- `app/tests/app_test.cpp` 核对 24 行标签顺序与条数（9 个恒星方向族分别与
  领域 API 的 `directions.size()` 独立比较）、四角方向文本与既有族不变；
  `qizheng.app` 通过。
- 真实 LAP 默认启动 7.95 秒，`state.primary_directions` 为 817 字符、24 族，
  9 个恒星方向族条数为 240/3540/720/420/240/7920/1200/1440/360。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
