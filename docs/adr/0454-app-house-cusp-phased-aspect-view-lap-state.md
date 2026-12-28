# ADR-0454：应用宫头之间入相/出相语义视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp/.cpp` 新增
  `make_western_house_cusp_phased_aspect_view_model(chart, orbs = {})`
  （复用 `WesternPhasedAspectViewModel`）；`WesternViewModel` 追加可选
  `house_cusp_phased_aspects`；`app/src/main.cpp` 在本命视图初始与每次
  重建后构建并写入该字段（失败打印 `宫头之间入相出相视图失败` 并留空），
  新增只读 LAP `state.house_cusp_phased_aspects` 与
  `state.house_cusp_phased_aspects_list`；既有星体/恒星入相出相视图与
  状态、页面、盘种、布局、绘制或截图不变
- 范围：`app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域算法、星历、数据文件或依赖
- 承接：[ADR-0453](0453-western-house-cusp-phased-aspects.md) 的十二宫头
  之间入相/出相领域 API、[ADR-0403](0403-app-phased-aspects-view-lap-state.md)
  的应用入相/出相语义视图模式，以及
  [ADR-0328](0328-app-aspect-pattern-view-lap-state.md) 的只读 LAP 状态
  做法

## 背景

领域在 ADR-0453 提供十二宫头两两之间的入相/出相相位（`HouseCuspPhasedAspect`
/`HouseCuspPhasedAspectSet`），但应用与 LAP 只显示十曜 `phased_aspects`、
恒星与锚点/宫头/恒星之间入相出相；宫头之间相位没有应用语义视图与 LAP
状态。本轮按既有入相出相视图与只读 LAP 模式接入，默认自动构建于本命
视图（无额外开关），不新增视觉。

## 决定

1. 新增 `make_western_house_cusp_phased_aspect_view_model(chart,
   orbs = {})`：以 `orbs`（默认 `AspectOrbs` 五主相位，容许度逐项覆盖）
   调用 `house_cusp_phased_aspects`，按领域顺序（`first < second` 宫头对）
   生成每条 `第N宫头 相位名 第M宫头 入相/出相 分离 X.XXX° 偏差 Y.YYY°`
   文本；`summary` 为 `12 宫头 · 相位容许度 · N 条入相出相相位`；
   `aspects_text` 以 ` · ` 连接；失败返回带
   `house cusp phased aspect view` 上下文的错误。复用
   `WesternPhasedAspectViewModel`（`summary`/`aspects`/`aspects_text`）。
2. `WesternViewModel` 追加可选 `house_cusp_phased_aspects`；主程序在本命
   视图初始与每次重建后构建，失败打印 `宫头之间入相出相视图失败` 并留空；
   不调用星历、不修改 `Chart`。
3. 新增只读 LAP `state.house_cusp_phased_aspects`（摘要）与
   `state.house_cusp_phased_aspects_list`（条目以 ` · ` 连接）；视图不可用
   或计算失败时为空；既有 `state.phased_aspects`、
   `state.phased_aspects_list`、恒星入相出相状态与页面、盘种、布局、绘制
   和截图不变。
4. 不新增领域 API、不改 `house_cusp_phased_aspects` 或既有应用入相出相
   视图；只增加新视图函数、字段与只读状态。

## 验证

- `app_test`：以测试本命盘独立调用 `house_cusp_phased_aspects(chart)` 与
  视图，按领域顺序拼装每条 `第N宫头 相位名 第M宫头 入相/出相 分离 X.XXX°
  偏差 Y.YYY°` 与摘要 `12 宫头 · 相位容许度 · N 条入相出相相位`，核对
  `aspects`/`aspects_text`/`summary`；NaN 宫头返回错误；自定义
  `conjunction_deg=30` 可调用；专项 `qizheng.app` 通过（8.42 秒）。
- 真实 LAP（启动 7.96 秒）：`state.house_cusp_phased_aspects` 为
  `12 宫头 · 相位容许度 · 42 条入相出相相位`（26 字符），
  `state.house_cusp_phased_aspects_list` 为 42 条（1668 字符，首条
  `第1宫头 六合 第3宫头 入相 分离 64.362° 偏差 4.362°`）。
- 验证结果：三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接
  0 缺失；`git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用入相出相语义视图新增十二宫头之间字段，LAP 新增两个只读状态；既有
  十曜/恒星入相出相视图与状态不变。
- 页面、盘种、布局、绘制和截图不变；宫头之间入相出相的图形展示留待人工
  配合。
- 该视图继承 `house_cusp_phased_aspects` 全部前提（UT1/TT、地点、宫头、
  宫制与容许度）；不满足时返回错误，字段留空。

## 来源与边界

- 宫头之间相位的点对、速度、排序与入相/出相判定沿用
  [ADR-0453](0453-western-house-cusp-phased-aspects.md)；
- 应用入相/出相视图与只读 LAP 做法沿用
  [ADR-0403](0403-app-phased-aspects-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
