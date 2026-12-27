# ADR-0373：应用赤纬平行/反平行视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternDeclinationAspectViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternDeclinationAspectViewModel>
  declination_aspects`；新增
  `make_western_declination_aspect_view_model(chart, options)`（默认
  `DeclinationAspectOptions{}`：容许度 1.2°）；
  `app/src/western_view_model.cpp` 调用
  `declination_aspects(chart, options)`，经 `chart_point_name`、
  `declination_aspect_kind_name` 生成第一/第二锚点、`平行`/`反平行`、
  两侧赤纬与偏差文本；`app/src/main.cpp` 在本命视图初始构建与每次
  重建后填充该字段，并新增只读 LAP 状态 `state.declination_aspects` 与
  `state.declination_aspects_list`；不改变页面、盘种、菜单、布局、
  绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0164](0164-western-antiscia-declination.md) 的赤纬平行/
  反平行领域 API（`declination_aspects(chart, options)`：仅检查每对
  锚点 `first < second`，按赤纬同号（含任一为 0）判平行、严格异号判
  反平行；`orb_deg` 为相对精确关系的偏差，默认 1.2°、可覆盖；不返回
  锚点自身；需要十曜黄经与黄纬、上升/中天与真黄赤交角有效；不要求
  宫头、GAST 或地点，不调用星历），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 赤纬领域 API 未接入应用
  的现状

## 背景

赤纬平行/反平行领域 API 已由 ADR-0164 提供：
`declination_aspects(chart, options)` 返回 `DeclinationAspectSet`，
`aspects` 按锚点对顺序排列，每条含第一/第二锚点、`DeclinationAspectKind`
（平行/反平行）、两侧赤纬与偏差；只读取十曜黄经与黄纬、上升/中天与
真黄赤交角，不要求宫头、GAST 或地点，不调用星历。应用侧已有赤纬位置
视图，但赤纬平行/反平行仍无应用视图或 LAP；本轮沿用既有语义接入做法，
只做该视图及只读 LAP 状态，不改变界面视觉。

## 决定

1. 在应用视图模型新增 `WesternDeclinationAspectViewModel`：`summary`、
   `entries`（按领域顺序的条目文本）与 `entries_text`（以 ` · `
   连接）；`WesternViewModel` 追加可选 `declination_aspects`。
2. 新增 `make_western_declination_aspect_view_model(chart, options)`：
   以默认 `DeclinationAspectOptions{}`（容许度 1.2°）调用
   `declination_aspects(chart, options)`，生成条目
   `太阳 与 水星 平行 赤纬 -19.918°/-18.872° 容许 1.046°`
   （第一/第二锚点、`平行`/`反平行`、第一与第二锚点赤纬、圆周偏差，
   均三位小数）；摘要为 `赤纬相位 N 条 · 容许 X.XXX°`；失败时返回带
   `declination aspect view` 上下文的错误。不依赖星历 provider、不修改
   `Chart`、不改变既有视图字段。
3. 主程序在本命视图初始构建与每次重建后写入
   `WesternViewModel::declination_aspects`（失败打印
   `赤纬相位视图失败: …`）；只供只读 LAP 语义状态与测试使用。
4. LAP 新增只读 `state.declination_aspects`（摘要）与
   `state.declination_aspects_list`（条目连接文本）；本命视图缺失或
   失败时为空。
5. 本视图不含赤纬位置（另见 ADR-0372）、宫头赤纬、宫头赤纬相位、
   映点或页面；不改页面、盘种、布局、绘制或截图。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用
  `declination_aspects(chart)`，核对 `summary`（条数与容许度）、逐条
  条目文本与 `entries_text`；负 `orb_deg` 返回错误。
- 真实 LAP 读取 `state.declination_aspects` =
  `赤纬相位 7 条 · 容许 1.200°`（首条 `太阳 与 水星 平行 赤纬
  -19.918°/-18.872° 容许 1.046°`）与 `state.declination_aspects_list`
  7 条；启动到读取完成约 7.97 秒。
- 应用测试专项 8.12 秒通过；三套构建、CTest 与文档校验按里程碑流程
  执行。

## 后果

- 应用可经 LAP 读取本命十曜、上升、中天之间的赤纬平行/反平行、两侧
  赤纬与偏差；每次本命视图重建计算一次（只用黄经、黄纬与真黄赤交角，
  不调用星历），不进入每帧绘制；真实星历下启动到读取完成约 7.97 秒。
- 页面、盘种、视觉与截图不变；本视图不含赤纬位置、宫头赤纬、宫头
  赤纬相位、映点或页面。

## 来源与边界

- 赤纬平行/反平行的锚点范围、同号/异号判定、容许度与排序沿用
  [ADR-0164](0164-western-antiscia-declination.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0372](0372-app-declination-position-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
