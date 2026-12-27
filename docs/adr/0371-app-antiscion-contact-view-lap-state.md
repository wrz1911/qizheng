# ADR-0371：应用映点直接接触视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternAntiscionContactViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternAntiscionContactViewModel> antiscion_contacts`；
  新增 `make_western_antiscion_contact_view_model(chart, options)`（默认
  `AntiscionContactOptions{}`：容许度 1°）；
  `app/src/western_view_model.cpp` 调用
  `antiscion_contacts(chart, options)`，经 `chart_point_name`、
  `antiscion_kind_name` 生成第一/第二锚点、`映点`/`对映点`、反射黄经
  与圆周偏差文本；`app/src/main.cpp` 在本命视图初始构建与每次重建后
  填充该字段，并新增只读 LAP 状态 `state.antiscion_contacts` 与
  `state.antiscion_contacts_list`；不改变页面、盘种、菜单、布局、绘制
  或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0164](0164-western-antiscia-declination.md) 的映点直接
  接触领域 API（`antiscion_contacts(chart, options)`：对十曜、上升、
  中天的每一对锚点 `first < second`，检查 second 是否在第一锚点的映点
  或对映点的容许度内；由于映点映射对合，反向检查等价；只判断直接合到
  反射点，不判断对反射点的六合/刑/拱/冲相位，也不检查宫头；默认容许度
  1°、可由 `orb_deg` 覆盖；不调用星历），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 映点/对映点领域 API 未
  接入应用的现状

## 背景

映点直接接触领域 API 已由 ADR-0164 提供：`antiscion_contacts(chart,
options)` 返回 `AntiscionContactSet`，`contacts` 按 first/second 顺序与
接触类别排列，每条含第一/第二锚点、`AntiscionKind`（映点/对映点）、
第一锚点的反射黄经与第二锚点到该反射点的圆周偏差；只读取十曜与上升/
中天黄经，不要求宫头，不调用星历、不修改 `Chart`。应用侧已有映点位置
视图，但映点直接接触仍无应用视图或 LAP；本轮沿用既有语义接入做法，
只做该视图及只读 LAP 状态，不改变界面视觉。

## 决定

1. 在应用视图模型新增 `WesternAntiscionContactViewModel`：`summary`、
   `entries`（按领域顺序的条目文本）与 `entries_text`（以 ` · `
   连接）；`WesternViewModel` 追加可选 `antiscion_contacts`。
2. 新增 `make_western_antiscion_contact_view_model(chart, options)`：
   以默认 `AntiscionContactOptions{}`（容许度 1°）调用
   `antiscion_contacts(chart, options)`，生成条目
   `太阳 与 冥王星 映点 接触 反射 301.078° 容许 0.628°`（第一锚点、
   `与`、第二锚点、`映点`/`对映点`、`接触`、第一锚点的反射黄经与圆周
   偏差，均三位小数）；摘要为 `映点接触 N 条 · 容许 X.XXX°`；失败时
   返回带 `antiscion contact view` 上下文的错误。不依赖星历 provider、
   不修改 `Chart`、不改变既有视图字段。
3. 主程序在本命视图初始构建与每次重建后写入
   `WesternViewModel::antiscion_contacts`（失败打印
   `映点接触视图失败: …`）；只供只读 LAP 语义状态与测试使用。
4. LAP 新增只读 `state.antiscion_contacts`（摘要）与
   `state.antiscion_contacts_list`（条目连接文本）；本命视图缺失或
   失败时为空。
5. 本视图不含映点位置（另见 ADR-0370）、映点相位、宫头映点/对映点及
   其相位、赤纬位置/平行/反平行、宫头赤纬/赤纬相位或页面；不改页面、
   盘种、布局、绘制或截图。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用
  `antiscion_contacts(chart)`，核对 `summary`（条数与容许度）、逐条
  条目文本与 `entries_text`；负 `orb_deg` 返回错误。
- 真实 LAP 读取 `state.antiscion_contacts` =
  `映点接触 2 条 · 容许 1.000°`（首条 `太阳 与 冥王星 映点 接触 反射
  301.078° 容许 0.628°`、次条 `水星 与 冥王星 映点 接触 反射 302.515°
  容许 0.809°`）与 `state.antiscion_contacts_list` 2 条；启动到读取
  完成约 8.02 秒。
- 应用测试专项 8.26 秒通过；三套构建、CTest 与文档校验按里程碑流程
  执行。

## 后果

- 应用可经 LAP 读取本命十曜、上升、中天之间的映点/对映点直接接触、
  反射黄经与圆周偏差；每次本命视图重建计算一次（只用黄经，不调用
  星历），不进入每帧绘制；真实星历下启动到读取完成约 8.02 秒。
- 页面、盘种、视觉与截图不变；本视图不含映点位置、映点相位、宫头
  映点、赤纬或页面。

## 来源与边界

- 映点接触的锚点范围、对称性、容许度、类别与排序沿用
  [ADR-0164](0164-western-antiscia-declination.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0370](0370-app-antiscion-position-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
