# ADR-0327：应用主限汇总加入扩展中点（第 12 族）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/western_view_model.cpp` 的
  `make_western_primary_directions_view_model` 在“中点”后追加调用
  `primary_directions_to_extended_midpoints(chart, options)` 并压入
  第 12 行“扩展中点”；`app/src/western_view_model.hpp` 的
  `WesternPrimaryDirectionsViewModel` 注释与函数注释更新为十二条方向族 /
  十二个 API；`app/tests/app_test.cpp` 的主限汇总测试改为 12 行、标签
  含“扩展中点”、核对 3420 条并与领域结果一致；`state.primary_directions`
  自动包含第 12 族；不新增页面、盘种、布局、绘制或截图改动
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/tests/app_test.cpp`、
  `docs/APP.md`、`docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增领域 API、星历、数据文件或依赖
- 承接：[ADR-0319](0319-app-primary-direction-summary-lap-state.md) 的
  应用主限方向汇总（11 族）与
  [ADR-0321](0321-western-primary-direction-extended-midpoints.md) 的
  十曜至扩展中点领域 API（19 锚点 171 对，固定 3420 条）
- 决定：把应用主限方向汇总从 11 族扩展为 12 族：在“中点”之后追加
  “扩展中点”，复用既有 `row_value` 汇总条数与直接弧最小值/最大值；
  `state.primary_directions` 文本随之追加该族，`state.primary_angle_directions`
  与既有 11 族顺序/文本不变；不改页面、盘种或视觉

## 背景

应用主限方向汇总（ADR-0319）在 Round 68 接入 11 个方向族（角度、星对、
黄道平行、宫头、联合、世界、赫尔墨斯点、辅助点、月虚点（真交点）、
恒星、中点），当时扩展中点领域 API 尚未实现。Round 70 已由 ADR-0321
提供 `primary_directions_to_extended_midpoints(chart, options)`（含七
赫尔墨斯点的 19 锚点 171 对，固定 3420 条），但应用汇总与 LAP 状态仍为
11 族。本轮把该族接入应用汇总，使只读 LAP 语义覆盖全部已实现的主限
方向族；不改界面视觉。

## 决定

1. `make_western_primary_directions_view_model` 在 `primary_directions_to_midpoints`
   之后调用 `primary_directions_to_extended_midpoints(chart, options)`
   （复用同一默认 `PrimaryDirectionOptions`，即 1°/年、365.2422 天/年、
   `InMundo`），失败时返回带
   `primary directions to extended midpoints: ` 上下文的错误（与其他族
   一致，任一方向族失败则整个汇总视图失败）。
2. 结果追加一行 `WesternPrimaryDirectionRow{"扩展中点", row_value(*extended_midpoints)}`，
   形如 `扩展中点 3420 条 · 直接弧 0.002°–87.062°`；`rows` 固定为 12
   行，顺序为角度、星对、黄道平行、宫头、联合、世界、赫尔墨斯点、辅助点、
   月虚点（真交点）、恒星、中点、扩展中点。
3. `state.primary_directions` 自动追加第 12 族文本；`state.primary_angle_directions`
   （四角方向 40 条）不变。`docs/APP.md` 与 `docs/LAP.md` 的“十一个主限
   方向 API/11 族”描述更新为“十二个/12 族”。
4. 不新增应用页面、盘种、菜单、布局、绘制、截图或选项控件；不改领域
   主限 API、`Chart`、星历或既有 LAP 对象；应用默认仍使用
   `NodeModel::TrueNode` 求月虚点。

## 验证

- `app/tests/app_test.cpp`（桩 provider）：主限汇总 `rows.size() == 12`；
  12 条标签按固定顺序（第 12 项“扩展中点”）；固定条数核对含中点 1320、
  扩展中点 3420（与直接调用
  `primary_directions_to_extended_midpoints` 的条数一致）；四角方向 40 条
  文本与上升非有限错误路径保持。
- 真实 LAP 读取（`qizheng_app`）：`state.primary_directions` 为 12 段，
  末段为 `扩展中点 3420 条 · 直接弧 0.002°–87.062°`
  （全串：`角度 40 条 · 直接弧 3.674°–357.062° · 星对 90 条 · … ·
  中点 1320 条 · 直接弧 0.002°–86.702° · 扩展中点 3420 条 ·
  直接弧 0.002°–87.062°`）；`state.primary_angle_directions` 开头保持
  `日→中天 直接 176.448° 逆向 183.552° · 日→天底 …`。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用主限汇总覆盖 12 族（含扩展中点 3420 条），LAP 可读取该族条数与
  直接弧范围；每次本命视图重建额外计算一次扩展中点主限（19 锚点 171
  对，依赖 `chart_midpoints_extended` 与七赫尔墨斯点前提），只在视图
  重建时发生，不进入每帧绘制。
- 页面、盘种、视觉与截图不变；既有 11 族顺序、条数与文本不变。

## 来源与边界

- 扩展中点方向点的规则、顺序与校验沿用
  [ADR-0321](0321-western-primary-direction-extended-midpoints.md)；
- 应用汇总结构与文本约定沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
