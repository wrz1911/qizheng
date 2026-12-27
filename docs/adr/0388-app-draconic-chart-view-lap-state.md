# ADR-0388：应用龙首盘语义视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternDraconicChartViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternDraconicChartViewModel> draconic_chart`；新增
  `make_western_draconic_chart_view_model(provider, chart)`，以显式
  `NodeModel::TrueNode` 调用
  `build_draconic_chart(provider, chart, NodeModel::TrueNode)`；`app/src/
  western_view_model.cpp` 读取节点黄经与平移后的十曜、上升/中天黄经，
  经 `chart_point_name` 生成本命/龙首黄经文本；`app/src/main.cpp` 在本命
  视图初始构建与每次重建后填充该字段，并新增只读 LAP 状态
  `state.draconic_chart` 与 `state.draconic_chart_list`；不改变页面、
  盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0194](0194-western-draconic-harmonic-charts.md) 的龙首盘
  领域 API（`build_draconic_chart(provider, natal, node_model)`：取本命
  `request.jd_tdb` 时 `provider.lunar_points` 的北交点，从十曜、上升/
  中天与十二宫头黄经中整体减去该节点黄经；相位表与落宫编号保留；要求
  节点模型为真/平交点、本命时间/十曜/上升/中天/十二宫头有限且十曜
  齐全；不修改 `natal`）与 [ADR-0158](0158-western-lunar-points.md) 的
  节点模型，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 特殊盘型
  中龙首盘实体（app 未接入 LAP）的现状

## 背景

龙首盘领域 API 已由 ADR-0194 提供：以所选北交点黄经整体平移本命盘，
节点落在 0° 白羊；应用侧已有普通本命与多种返照/流年/推运/比较盘视图，
但龙首盘仍无应用语义视图或 LAP。本轮沿用既有语义接入做法，只做该视图
及只读 LAP 状态，不改变界面视觉；应用显式使用真交点（`TrueNode`，与
既有月虚点/主限/星历层视图一致），不新增节点模型选择器。

## 决定

- 新增 `WesternDraconicChartViewModel`，含 `summary`、`entries`、
  `entries_text`，并作为可选字段 `draconic_chart` 追加到
  `WesternViewModel`，不改动既有字段与主盘显示。
- 新增 `make_western_draconic_chart_view_model(provider, chart)`：以
  `NodeModel::TrueNode` 调用 `build_draconic_chart`；`summary` 如 `龙首盘
  · 真交点 · 北交点 345.270° · 12 锚点`；`entries` 按 `ChartPoint` 枚举序
  （十曜、上升、中天）保存每条 `太阳 本命 238.922° 龙首 253.652°`（本命
  与龙首黄经三位小数）；`entries_text` 以 ` · ` 连接。计算失败时返回带
  `draconic chart view` 上下文的错误。
- 主程序在本命视图初始构建与每次重建后调用并写入该字段，供只读 LAP
  状态与测试使用；新增 `state.draconic_chart`（摘要）与
  `state.draconic_chart_list`（条目连接文本）。
- 本视图不暴露宫头、星座、落宫、相位或泛音盘，不改动 `Chart`、节点模型、
  相位计算或既有视图，不新增领域 API、星历或数据文件。

## 验证

- `app/tests/app_test.cpp` 以桩 provider 独立调用
  `build_draconic_chart(provider, chart, NodeModel::TrueNode)`，按
  `chart_point_name` 与三位小数逐条拼期望，核对 `entries`、
  `entries_text` 与 `summary`；把上升黄经设为 NaN 核对错误路径。专项
  `ctest -R 'qizheng.app$'` 通过约 8.13 秒。
- 真实 LAP：启动到读取状态约 7.87 秒，
  `state.draconic_chart` 为 `龙首盘 · 真交点 · 北交点 345.270° · 12
  锚点`，`state.draconic_chart_list` 为 12 条（首条 `太阳 本命 238.922°
  龙首 253.652°`，末条 `中天 本命 62.328° 龙首 77.058°`）。
- 三套构建零告警，CTest 19/19、20/20、20/20；文档相对链接扫描无
  缺失；`git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命龙首盘的节点黄经与十二锚点本命/龙首黄经；每次
  本命视图重建计算一次（需要 provider 的月球交点位置），不进入每帧绘制；
  真实星历下启动到读取完成约 7.87 秒。
- 页面、盘种、视觉与截图不变；本视图不含宫头、星座、落宫、相位、泛音
  盘或页面。

## 来源与边界

- 龙首盘的节点平移、节点模型、保留相位/落宫与输入前提沿用
  [ADR-0194](0194-western-draconic-harmonic-charts.md) 与
  [ADR-0158](0158-western-lunar-points.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0387](0387-app-medieval-profection-hermetic-lot-aspect-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
