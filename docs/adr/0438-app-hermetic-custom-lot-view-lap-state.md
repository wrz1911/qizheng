# ADR-0438：应用七赫尔墨斯点与自定义阿拉伯点语义视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp/.cpp` 新增
  `WesternHermeticLotViewModel`、`WesternCustomLotViewModel`、`make_western_hermetic_lot_view_model(chart)` 与
  `make_western_custom_lot_view_model(chart, formula)`；`WesternViewModel`
  追加可选 `hermetic_lots` 与 `custom_lot`；`app/src/main.cpp` 在本命视图
  初始与每次重建后构建并写入两字段（自定义点固定使用福点公式
  `{上升, 月亮, 太阳}`、`sect_flip=true`），新增只读 LAP
  `state.hermetic_lots`、`state.hermetic_lots_list` 与 `state.custom_lot`；
  不改变页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域算法、
  星历、数据文件或依赖
- 承接：[ADR-0159](0159-western-hermetic-lots.md) 的七赫尔墨斯点、
  [ADR-0437](0437-western-custom-lot-formula.md) 的自定义阿拉伯点公式、
  [ADR-0328](0328-app-aspect-pattern-view-lap-state.md) 的应用语义视图与
  只读 LAP 模式，以及 [ADR-0436](0436-app-house-cusp-aspect-pattern-view-lap-state.md)
  的近期接入做法

## 背景

领域在 ADR-0159 提供七赫尔墨斯点 `hermetic_lots`，在 ADR-0437 提供通用
三项公式 `custom_lot`；两者都未进入应用语义视图或只读 LAP 状态。应用侧
已有辅助点、中点表、宫头参与格局等语义视图与 `state.*` 只读状态模式，
本轮沿用该模式把阿拉伯点结果接入应用与 LAP，不新增视觉。

## 决定

1. 新增 `WesternHermeticLotViewModel`（`day_chart`、`summary`、
   `positions`、`positions_text`）：`summary` 为 `昼盘/夜盘 · 7 个赫尔墨斯点`；
   `positions` 按 `LotKind` 顺序（福点、精神点、爱欲点、必然点、勇气点、
   胜利点、复仇点）保存每条 `福点 天秤 10°00′ 10宫`（`lot_name`、星座/
   度数、落宫）；`positions_text` 以 ` · ` 连接；失败返回带
   `hermetic lots view` 上下文的错误。
2. 新增 `WesternCustomLotViewModel`（`day_chart`、`summary`、`text`）：
   `summary` 为 `昼盘 · 自定义阿拉伯点 190.000° 天秤 10°00′ 10宫`
   （昼夜、黄经三位小数、星座/度数与落宫），`text` 为 `天秤 10°00′ 10宫`；
   以调用方公式调用 `custom_lot`，失败返回带 `custom lot view` 上下文的
   错误。
3. 两个函数都是独立语义视图：不依赖星历 provider、不修改 `Chart`、
   不改变界面视觉或既有视图字段；`WesternViewModel` 追加可选
   `hermetic_lots` 与 `custom_lot`。主程序在本命视图初始与每次重建后
   构建，失败分别打印 `赫尔墨斯点视图失败`、`自定义阿拉伯点视图失败`
   并留空。
4. 应用的自定义点固定使用福点公式：`first = ChartPoint::Ascendant`、
   `second = ChartPoint::Moon`、`third = ChartPoint::Sun`、
   `sect_flip = true`（与 `part_of_fortune` 同式）；只作为只读语义状态
   暴露，不提供界面公式编辑。
5. 新增只读 LAP 状态：`state.hermetic_lots`（摘要）、
   `state.hermetic_lots_list`（7 条以 ` · ` 连接）、`state.custom_lot`
   （摘要）；视图不可用时为空；既有状态、页面、盘种、布局、绘制和截图
   不变。

## 验证

- 桩/真实本命视图测试（`app_test`）：以 `western_view->chart` 调
  `hermetic_lots` 与 `make_western_hermetic_lot_view_model`，独立拼装七条
  文本核对 `positions`、`positions_text`、`summary` 与 `day_chart`；福点
  公式调用 `custom_lot` 与 `make_western_custom_lot_view_model` 核对摘要
  与文本；自定义 `{上升, 金星, 土星}` 公式摘要含领域黄经；NaN 宫头时两个
  视图函数报错；专项 `qizheng.app` 通过。真实 LAP（启动 7.91 秒）读取
  `state.hermetic_lots` 为 `夜盘 · 7 个赫尔墨斯点`、
  `state.hermetic_lots_list` 为 7 条（127 字符）与
  `state.custom_lot` 为 `夜盘 · 自定义阿拉伯点 140.300° 狮子 20°18′ 12宫`。
- 验证结果：三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接
  0 缺失；`git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用只读语义视图新增七赫尔墨斯点与固定福点公式自定义点两份文本，LAP
  新增三个只读状态；既有视图片段与状态不变。
- 页面、盘种、布局、绘制和截图不变；自定义公式与阿拉伯点的图形展示
  留待人工配合。
- 自定义公式在应用中固定为福点公式；调用方如需其他公式，使用领域
  `custom_lot`（ADR-0437）自行计算。

## 来源与边界

- 七赫尔墨斯点与自定义公式沿用 [ADR-0159](0159-western-hermetic-lots.md)、
  [ADR-0437](0437-western-custom-lot-formula.md) 的公开公式与本仓库实现；
- 应用语义视图与只读 LAP 做法沿用
  [ADR-0328](0328-app-aspect-pattern-view-lap-state.md) 与
  [ADR-0436](0436-app-house-cusp-aspect-pattern-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
