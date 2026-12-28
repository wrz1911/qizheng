# ADR-0447：应用四辅助点参与相位格局语义视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp/.cpp` 新增
  `make_western_auxiliary_point_aspect_pattern_view_model(chart,
  options = {})`；`WesternViewModel` 追加可选
  `auxiliary_point_aspect_patterns`；`app/src/main.cpp` 在本命视图初始与
  每次重建后构建并写入该字段，新增只读 LAP
  `state.auxiliary_point_aspect_patterns`；既有 `aspect_patterns`、宫头参与
  与七赫尔墨斯点参与视图/状态不变；不改变页面、盘种、菜单、布局、绘制或
  截图
- 范围：`app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域算法、星历、数据文件或依赖
- 承接：[ADR-0446](0446-western-aspect-patterns-with-auxiliary-points.md)
  的 14 点四辅助点参与格局领域 API、[ADR-0445](0445-app-hermetic-lot-aspect-pattern-view-lap-state.md)
  的应用额外点集格局视图做法，以及
  [ADR-0328](0328-app-aspect-pattern-view-lap-state.md) 的应用相位格局
  语义视图模式

## 背景

领域在 ADR-0446 提供十曜 + 四辅助点（14 点）的
`aspect_patterns_with_auxiliary_points`，但应用相位格局视图只接入十曜、
22 点宫头参与与 17 点七赫尔墨斯点参与；LAP 读不到辅助点参与格局。
本轮按既有语义视图模式把 14 点格局接入应用与只读 LAP，不新增视觉。

## 决定

1. 复用 `WesternAspectPatternViewModel`（`patterns`、`summary`），新增
   `make_western_auxiliary_point_aspect_pattern_view_model(chart,
   options = {})`：以 `options`（默认 `AspectPatternOptions`）调用
   `aspect_patterns_with_auxiliary_points`，按领域顺序生成每条格局文本；
   十曜使用中文星体名，辅助点使用 `auxiliary_point_name`（宿命点、反宿命点、
   东升点、西降点）；星群带共同星座，如 `大三角 太阳、月亮、宿命点`、
   `星群（白羊） 太阳、月亮、宿命点`；`summary` 为 `N 条相位格局：…`
   （以 ` · ` 连接），无格局时为 `无相位格局`；错误带
   `auxiliary point aspect pattern view` 上下文。
2. `WesternViewModel` 追加可选 `auxiliary_point_aspect_patterns`；主程序
   在本命视图初始与每次重建后构建，失败打印
   `辅助点参与相位格局视图失败` 并留空；不调用星历、不修改 `Chart`。
3. 新增只读 LAP `state.auxiliary_point_aspect_patterns`（摘要）；视图不
   可用或计算失败时为空；既有 `state.aspect_patterns`、
   `state.house_cusp_aspect_patterns`、
   `state.hermetic_lot_aspect_patterns`、页面、盘种、布局、绘制和截图不变。
4. 不新增领域 API、不改 `aspect_patterns_with_auxiliary_points` 或既有
   应用相位格局视图；仅增加新视图函数、字段与只读状态。

## 验证

- `app_test`：构造 14 点桩盘（十曜 0°/30°/…/270°、GAST 100°、真黄赤交角
  23.4392911°、地点 40N/30E、等宫宫头），核对 `patterns` 含
  `大三角 太阳、火星、海王星`，`summary` 含条数与格局文本；NaN 宫头与
  NaN GAST 返回错误；专项 `qizheng.app` 通过。
- 真实 LAP（启动 7.96 秒）读取 `state.auxiliary_point_aspect_patterns` 为
  `109 条相位格局`（2091 字符，含 `大三角 太阳、木星、宿命点`、
  `大十字 太阳、天王星、东升点、西降点`、`T 三角 东升点、西降点、太阳`
  等）。
- 验证结果：三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接
  0 缺失；`git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用相位格局语义视图新增 14 点四辅助点参与字段，LAP 新增一个只读状态；
  既有十曜、宫头参与与七赫尔墨斯点参与视图/状态不变。
- 页面、盘种、布局、绘制和截图不变；辅助点参与格局的图形展示留待人工
  配合。
- 该视图继承 `auxiliary_points` 全部前提（GAST、真黄赤交角、地点与
  十二宫头）；不满足时返回错误，视图字段留空。

## 来源与边界

- 14 点格局的点集、几何、去重与排序沿用
  [ADR-0446](0446-western-aspect-patterns-with-auxiliary-points.md)；
- 应用相位格局语义视图与只读 LAP 做法沿用
  [ADR-0328](0328-app-aspect-pattern-view-lap-state.md) 与
  [ADR-0445](0445-app-hermetic-lot-aspect-pattern-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
