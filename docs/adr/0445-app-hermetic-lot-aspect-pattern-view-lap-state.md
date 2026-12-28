# ADR-0445：应用七赫尔墨斯点参与相位格局语义视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp/.cpp` 新增
  `make_western_hermetic_lot_aspect_pattern_view_model(chart, options = {})`；
  `WesternViewModel` 追加可选 `hermetic_lot_aspect_patterns`；
  `app/src/main.cpp` 在本命视图初始与每次重建后构建并写入该字段，新增
  只读 LAP `state.hermetic_lot_aspect_patterns`；既有 `aspect_patterns`、
  宫头参与视图与 `state.house_cusp_aspect_patterns` 不变；不改变页面、
  盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域算法、星历、数据文件或依赖
- 承接：[ADR-0444](0444-western-aspect-patterns-with-hermetic-lots.md) 的
  17 点七赫尔墨斯点参与格局领域 API、[ADR-0436](0436-app-house-cusp-aspect-pattern-view-lap-state.md)
  的应用宫头参与格局视图做法，以及
  [ADR-0328](0328-app-aspect-pattern-view-lap-state.md) 的应用相位格局
  语义视图模式

## 背景

领域在 ADR-0444 提供十曜 + 七赫尔墨斯点（17 点）的
`aspect_patterns_with_hermetic_lots`，但应用相位格局视图只调用十曜
`aspect_patterns` 与 22 点宫头参与；LAP 读不到七赫尔墨斯点参与格局。
本轮按既有语义视图模式把 17 点格局接入应用与只读 LAP，不新增视觉。

## 决定

1. 复用 `WesternAspectPatternViewModel`（`patterns`、`summary`），新增
   `make_western_hermetic_lot_aspect_pattern_view_model(chart,
   options = {})`：以 `options`（默认 `AspectPatternOptions`）调用
   `aspect_patterns_with_hermetic_lots`，按领域顺序生成每条格局文本；十曜
   使用中文星体名，七赫尔墨斯点使用 `lot_name`（福点、精神点、爱欲点、
   必然点、勇气点、胜利点、复仇点）；星群带共同星座，如
   `大三角 太阳、月亮、福点`、`星群（白羊） 太阳、月亮、福点`；
   `summary` 为 `N 条相位格局：…`（以 ` · ` 连接），无格局时为
   `无相位格局`；错误带 `hermetic lot aspect pattern view` 上下文。
2. `WesternViewModel` 追加可选 `hermetic_lot_aspect_patterns`；主程序在
   本命视图初始与每次重建后构建，失败打印
   `赫尔墨斯点参与相位格局视图失败` 并留空；不读取 `Chart::angles`
   （除 `hermetic_lots` 前提）、不调用星历、不修改 `Chart`。
3. 新增只读 LAP `state.hermetic_lot_aspect_patterns`（摘要）；视图不可用
   或计算失败时为空；既有 `state.aspect_patterns`、
   `state.house_cusp_aspect_patterns`、页面、盘种、布局、绘制和截图不变。
4. 不新增领域 API、不改 `aspect_patterns_with_hermetic_lots` 或既有应用
   相位格局视图；仅增加新视图函数、字段与只读状态。

## 验证

- `app_test`：构造 17 点桩盘（十曜 0°/120°/240° 与 10°、`Asc=100`、
  等宫宫头），核对 `patterns` 含 `大三角 太阳、月亮、水星`、
  `星群（白羊） 太阳、金星、火星、木星、土星、天王星、海王星、冥王星`
  与 `星群（狮子） 月亮、爱欲点、胜利点`，`summary` 含条数与格局文本；
  NaN 宫头与 NaN 体黄经返回错误；专项 `qizheng.app` 通过。
- 真实 LAP（启动 7.91 秒）读取 `state.hermetic_lot_aspect_patterns` 为
  `51 条相位格局`（922 字符，含 `大三角 太阳、木星、土星`、
  `星群（射手） 月亮、火星、必然点、勇气点`、`楔形 爱欲点、勇气点、福点`
  等）。
- 验证结果：三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接
  0 缺失；`git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用相位格局语义视图新增 17 点七赫尔墨斯点参与字段，LAP 新增一个只读
  状态；既有十曜与宫头参与视图/状态不变。
- 页面、盘种、布局、绘制和截图不变；七赫尔墨斯点参与格局的图形展示
  留待人工配合。
- 该视图继承 `hermetic_lots` 全部前提；缺星曜、宫头/地点/交角问题时返回
  错误，视图字段留空。

## 来源与边界

- 17 点格局的点集、几何、去重与排序沿用
  [ADR-0444](0444-western-aspect-patterns-with-hermetic-lots.md)；
- 应用相位格局语义视图与只读 LAP 做法沿用
  [ADR-0328](0328-app-aspect-pattern-view-lap-state.md) 与
  [ADR-0436](0436-app-house-cusp-aspect-pattern-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
