# ADR-0436：应用宫头参与相位格局语义视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp/.cpp` 新增
  `make_western_house_cusp_aspect_pattern_view_model(chart, options = {})`；
  `WesternViewModel` 追加可选 `house_cusp_aspect_patterns`；
  `app/src/main.cpp` 在本命视图初始与每次重建后构建并写入该字段，新增只读
  LAP `state.house_cusp_aspect_patterns`；既有 `aspect_patterns` 与
  `state.aspect_patterns` 不变；不改变页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域算法、星历、数据文件或依赖
- 承接：[ADR-0435](0435-western-aspect-patterns-with-house-cusps.md) 的
  22 点宫头参与格局领域 API、[ADR-0328](0328-app-aspect-pattern-view-lap-state.md)
  的应用相位格局语义视图与只读 LAP 模式，以及
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 的语义视图
  接入方式

## 背景

领域在 ADR-0435 提供十曜 + 十二宫头（22 点）的相位格局
`aspect_patterns_with_house_cusps`，但应用相位格局视图
（`make_western_aspect_pattern_view_model`）只调用十曜
`aspect_patterns`，LAP `state.aspect_patterns` 读不到宫头参与格局。本轮按
既有语义视图模式把 22 点宫头参与格局接入应用与只读 LAP，不新增视觉。

## 决定

1. 复用 `WesternAspectPatternViewModel`（`patterns`、`summary`）作为结果，
   新增 `make_western_house_cusp_aspect_pattern_view_model(chart,
   options = {})`：以 `options`（默认 `AspectPatternOptions`）调用
   `aspect_patterns_with_house_cusps`，按领域顺序生成每条格局文本；十曜
   使用中文星体名，宫头使用 `第N宫头`（N=1..12），星群带共同星座（如
   `大三角 太阳、月亮、第1宫头`、`星群（白羊） 太阳、月亮、第1宫头`）；
   汇总为 `N 条相位格局：…`（` · ` 连接），无格局时为 `无相位格局`；
   失败返回带 `house cusp aspect pattern view` 上下文的错误。
2. `WesternViewModel` 追加可选
   `house_cusp_aspect_patterns`（仅本命视图由主程序填充）；主程序在本命
   视图初始构建与每次输入重建后调用该构建函数（默认
   `AspectPatternOptions`，`min_stellium_bodies` 默认 3、Huber 默认关闭），
   失败打印 `宫头参与相位格局视图失败` 并留空；不改变既有
   `aspect_patterns` 字段与 `state.aspect_patterns`。
3. 新增只读 LAP `state.house_cusp_aspect_patterns`（`宫头参与相位格局`），
   取该视图的 `summary`；不新增其他 LAP 键；不改变页面、盘种、菜单、
   布局、绘制或截图。

## 验证

- `app/tests/app_test.cpp`：桩盘十曜 0°/120°/其余 10°、第一宫头 240°、
  其余宫头 10° 时 `patterns` 含 `大三角 太阳、月亮、第1宫头` 且摘要含
  同文；白羊 0°/5°/第一宫头 10° 的 22 点盘含
  `星群（白羊） 太阳、月亮、第1宫头`；NaN 宫头返回错误；专项
  `qizheng.app` 通过 8.49 秒。
- 真实 LAP（启动 7.99 秒）`state.house_cusp_aspect_patterns` 为
  `557 条相位格局：大三角 太阳、木星、土星 · … · 大三角 第1宫头、第5宫头、
  第9宫头 · … · 回旋镖 Yod 第10宫头、第12宫头、第5宫头、第11宫头`
  （长度 12739 字符；含 `第N宫头` 成员；只读）。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用相位格局语义视图新增宫头参与（22 点）字段，LAP 新增一个只读状态，
  文本较长（本命样例 557 条、约 12.7 KB）；既有十曜格局视图与状态不变。
- 页面、盘种、布局、绘制和截图不变；不新增领域算法或数据；宫头参与格局
  的视觉展示留待人工配合。

## 来源与边界

- 22 点宫头参与格局的几何、容许度、星群与排序沿用
  [ADR-0435](0435-western-aspect-patterns-with-house-cusps.md)；
- 应用相位格局视图与只读 LAP 做法沿用
  [ADR-0328](0328-app-aspect-pattern-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
