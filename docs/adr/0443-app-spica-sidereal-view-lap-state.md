# ADR-0443：应用 Spica 定义动态 ayanamsa 恒星黄道视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp/.cpp` 新增
  `WesternSpicaSiderealChartViewModel` 与
  `make_western_spica_sidereal_chart_view_model(provider, chart)`；
  `WesternViewModel` 追加可选 `spica_sidereal_chart`；`app/src/main.cpp`
  在本命视图初始与每次重建后构建并写入该字段；新增只读 LAP
  `state.spica_sidereal_chart` 与 `state.spica_sidereal_chart_list`；既有
  恒星黄道（system/kind）视图、状态、页面、盘种、布局、绘制或截图不变
- 范围：`app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域算法、星历、数据文件或依赖
- 承接：[ADR-0442](0442-western-spica-defined-ayanamsa.md) 的
  `spica_ayanamsa_deg`/`spica_sidereal_chart`、[ADR-0406](0406-app-sidereal-chart-view-lap-state.md)
  的应用恒星黄道视图与只读 LAP 模式，以及
  [ADR-0436](0436-app-house-cusp-aspect-pattern-view-lap-state.md) 的近期
  接入做法

## 背景

领域在 ADR-0442 于星历层新增 Spica 定义动态 ayanamsa（`normalize(Spica
视黄经 − 180°)`，Spica 恒星黄经恒为 180°）与 `spica_sidereal_chart`，但
应用恒星黄道视图（`make_western_sidereal_chart_view_model`）只调用
`sidereal_chart(chart, system, kind)`；Fagan/Bradley 与 Lahiri 之外的
Spica 模式无法通过应用与 LAP 看到。本轮沿用应用恒星黄道视图模式接入
Spica 模式，不新增视觉或领域算法。

## 决定

1. 新增 `WesternSpicaSiderealChartViewModel`（`ayanamsa_deg`、
   `ayanamsa_speed_deg_per_day`、`summary`、`entries`、`entries_text`）。
   结果不含 `system`/`kind`（Spica 模式不以 `SiderealOptions` 记录）。
2. 新增 `make_western_spica_sidereal_chart_view_model(provider, chart)`：
   调用 `spica_sidereal_chart(provider, chart)`，按 `ChartPoint` 顺序生成
   12 条 `锚点 本命 X° 恒星 Y°`（三位小数），摘要为
   `恒星黄道 · Spica 定义 · 黄经偏移 N.NNN° · 12 锚点`；失败返回带
   `spica sidereal chart view` 上下文的错误。只读、不修改 `Chart`、不
   改变既有 `make_western_sidereal_chart_view_model` 行为。
3. `WesternViewModel` 追加可选 `spica_sidereal_chart`；主程序在本命视图
   初始与每次重建后构建（失败打印 `Spica 恒星黄道视图失败` 并留空），
   不改变其他盘种/视图字段。
4. 只读 LAP 新增 `state.spica_sidereal_chart`（摘要）与
   `state.spica_sidereal_chart_list`（12 条以 ` · ` 连接）；视图不可用或
   计算失败时为空；既有 `state.sidereal_chart`/`state.sidereal_chart_list`
   与页面、盘种、布局、绘制和截图不变。

## 验证

- `app_test`（桩 provider）：独立调用
  `spica_sidereal_chart(provider, chart)` 与视图核对 `ayanamsa_deg`、
  `ayanamsa_speed_deg_per_day`、12 条 `锚点 本命 X° 恒星 Y°` 文本、
  `entries_text` 与摘要；错误路径覆盖已标记恒星输入与 NaN TDB。
- 真实 LAP（启动 7.91 秒）：`state.spica_sidereal_chart` 为
  `恒星黄道 · Spica 定义 · 黄经偏移 24.199° · 12 锚点`，
  `state.spica_sidereal_chart_list` 为 12 条（343 字符，首条
  `太阳 本命 238.922° 恒星 214.723°`）。
- 验证结果：三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接
  0 缺失；`git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用只读语义视图新增 Spica 定义动态 ayanamsa 恒星黄道盘文本，LAP 新增
  两个只读状态；既有 Fagan/Bradley、Lahiri 与自定义锚点视图不变。
- 页面、盘种、布局、绘制和截图不变；Spica 模式的页面/盘种选择器留待
  人工配合。
- 该视图需要 `qizheng_ephemeris`（provider 与固定恒星表）；纯 `Qizheng::
  Core` 不可用。

## 来源与边界

- Spica 定义动态 ayanamsa 与整盘换算沿用
  [ADR-0442](0442-western-spica-defined-ayanamsa.md)，其口径见该 ADR 的
  来源与边界；
- 应用恒星黄道视图与只读 LAP 做法沿用
  [ADR-0406](0406-app-sidereal-chart-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
