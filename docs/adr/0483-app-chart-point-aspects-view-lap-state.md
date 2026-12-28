# ADR-0483：应用角度参与黄经相位语义视图及只读 LAP 状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternChartPointAspectViewModel`（`summary`/`aspects`/`aspects_text`）与
  `make_western_chart_point_aspect_view_model(chart, orbs = {})`；
  `WesternViewModel` 追加可选 `chart_point_aspects`；
  `app/src/western_view_model.cpp` 实现；`app/src/main.cpp` 在本命视图
  初始与每次重建后构建并写入该字段（失败打印 `角度参与相位视图失败` 并
  留空），新增只读 LAP `state.chart_point_aspects` 与
  `state.chart_point_aspects_list`；`app/tests/app_test.cpp` 与真实 LAP
  验证；不改既有相位/格局视图与状态、页面、盘种、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、
  `README.md`、`AGENTS.md`；不新增领域算法、星历、数据文件、依赖或页面
- 承接：[ADR-0482](0482-western-chart-point-aspects.md) 的角度参与黄经
  相位领域 API，以及 [ADR-0403](0403-app-phased-aspects-view-lap-state.md)
  的相位应用视图/只读 LAP 模式

## 背景

ADR-0482 已在 `qizheng` 核心提供 `chart_point_aspects(chart, orbs = {})`
（十曜、上升与中天 12 个 `ChartPoint` 的全部黄经相位），但应用与 LAP 没有
对应语义视图。本轮按既有相位视图模式接入，仅暴露只读 LAP 状态，不改变
页面或视觉。

## 决定

1. 新增 `WesternChartPointAspectViewModel`（`summary`、`aspects`、
   `aspects_text`）与
   `make_western_chart_point_aspect_view_model(chart, orbs = {})`；
   `WesternViewModel` 追加可选 `chart_point_aspects`。
2. 视图以默认 `AspectOrbs`（五主相位，容许度可逐项覆盖，次相位字段显式
   启用）调用 `chart_point_aspects`；每条按
   `太阳 刑相 上升 分离 123.456° 容许 45.678°` 拼接（第一锚点中文名、相位
   中文名、第二锚点中文名、实际角距与容许度三位小数）；`summary` 为
   `十曜、上升与中天 · N 条黄经相位`；`aspects_text` 以 ` · ` 连接；
   计算失败时返回带 `chart point aspect view` 上下文的错误。
3. 主程序在本命视图初始构建与每次重建后写入该字段；失败打印
   `角度参与相位视图失败` 并留空；其他盘种为空。
4. LAP 新增只读 `state.chart_point_aspects`（摘要）与
   `state.chart_point_aspects_list`（列表，以 ` · ` 连接）；既有状态不变。
5. 不改变页面、盘种、布局、绘制或截图；不新增领域算法、星历、依赖或
   页面；不含十二宫头其余宫头、恒星、月球虚点、中点、七赫尔墨斯点、
   入相/出相或页面。

## 验证

- `app/tests/app_test.cpp` 以测试本命盘独立调用 `chart_point_aspects`，
  按锚点中文名、相位中文名与三位小数拼装期望，核对 `aspects`、
  `aspects_text` 与 `summary`；启用半六合后与领域一致；负容许度选项返回
  错误。
- 真实 LAP 默认启动 8.49 秒，`state.chart_point_aspects` 为
  `十曜、上升与中天 · 34 条黄经相位`，列表 1120 字符（首条 `太阳 合相
  月亮 分离 7.779° 容许 7.779°`，含上升与中天条目）。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过。
