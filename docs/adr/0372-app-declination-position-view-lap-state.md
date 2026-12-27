# ADR-0372：应用赤纬位置视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternDeclinationPositionViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternDeclinationPositionViewModel>
  declination_positions`；新增
  `make_western_declination_position_view_model(chart)`；
  `app/src/western_view_model.cpp` 调用
  `declination_positions(chart)`，经 `chart_point_name` 生成锚点名、源
  黄经、黄纬与赤道赤纬文本；`app/src/main.cpp` 在本命视图初始构建与
  每次重建后填充该字段，并新增只读 LAP 状态
  `state.declination_positions` 与 `state.declination_positions_list`；
  不改变页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0164](0164-western-antiscia-declination.md) 的赤纬位置领域
  API（`declination_positions(chart)`：返回十曜、上升、中天的 `point`、
  源黄经、黄纬与赤道赤纬；由黄经、黄纬与真黄赤交角求赤纬；十曜须有
  有限黄经与黄纬，上升/中天按黄纬 0°，真黄赤交角须在 (0, 90) 度；
  不要求宫头、GAST 或地点，不调用星历），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 映点/对映点与赤纬领域
  API 未接入应用的现状

## 背景

赤纬位置领域 API 已由 ADR-0164 提供：`declination_positions(chart)`
返回 `DeclinationSet`，按 `ChartPoint` 枚举序（十曜、上升、中天）给出
12 个锚点的源黄经、黄纬与赤道赤纬；不调用星历、不修改 `Chart`。应用
侧已有映点位置与映点接触视图，但赤纬位置仍无应用视图或 LAP；本轮沿用
既有语义接入做法，只做该视图及只读 LAP 状态，不改变界面视觉。

## 决定

1. 在应用视图模型新增 `WesternDeclinationPositionViewModel`：
   `summary`、`entries`（按 `ChartPoint` 枚举序的条目文本）与
   `entries_text`（以 ` · ` 连接）；`WesternViewModel` 追加可选
   `declination_positions`。
2. 新增 `make_western_declination_position_view_model(chart)`：调用
   `declination_positions(chart)`，生成条目 `太阳 黄经 238.922° 黄纬
   -0.000° 赤纬 -19.918°`（锚点名、源黄经、黄纬与赤道赤纬，均三位
   小数）；摘要为 `赤纬位置 12 点`；失败时返回带
   `declination position view` 上下文的错误。不依赖星历 provider、
   不修改 `Chart`、不改变既有视图字段。
3. 主程序在本命视图初始构建与每次重建后写入
   `WesternViewModel::declination_positions`（失败打印
   `赤纬位置视图失败: …`）；只供只读 LAP 语义状态与测试使用。
4. LAP 新增只读 `state.declination_positions`（摘要）与
   `state.declination_positions_list`（条目连接文本）；本命视图缺失或
   失败时为空。
5. 本视图不含赤纬平行/反平行、宫头赤纬、宫头赤纬相位、映点位置/接触/
   相位或页面；不改页面、盘种、布局、绘制或截图。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用
  `declination_positions(chart)`，核对 `summary`、逐条条目文本与
  `entries_text`；太阳黄经为 NaN 的本命盘副本返回错误。
- 真实 LAP 读取 `state.declination_positions` = `赤纬位置 12 点`（首条
  `太阳 黄经 238.922° 黄纬 -0.000° 赤纬 -19.918°`）与
  `state.declination_positions_list` 12 条；启动到读取完成约 8.02 秒。
- 应用测试专项 8.27 秒通过；三套构建、CTest 与文档校验按里程碑流程
  执行。

## 后果

- 应用可经 LAP 读取本命十曜、上升、中天的源黄经、黄纬与赤道赤纬；
  每次本命视图重建计算一次（只用黄经、黄纬与真黄赤交角，不调用星历），
  不进入每帧绘制；真实星历下启动到读取完成约 8.02 秒。
- 页面、盘种、视觉与截图不变；本视图不含赤纬平行/反平行、宫头赤纬、
  宫头赤纬相位、映点或页面。

## 来源与边界

- 赤纬位置的锚点范围、黄纬取值、真黄赤交角输入与结果顺序沿用
  [ADR-0164](0164-western-antiscia-declination.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0371](0371-app-antiscion-contact-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
