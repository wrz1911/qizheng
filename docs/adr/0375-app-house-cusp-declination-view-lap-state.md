# ADR-0375：应用宫头赤纬位置视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternHouseCuspDeclinationViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternHouseCuspDeclinationViewModel>
  house_cusp_declinations`；新增
  `make_western_house_cusp_declination_view_model(chart)`；
  `app/src/western_view_model.cpp` 调用
  `house_cusp_declinations(chart)`，生成十二宫头的源黄经与赤道赤纬文本；
  `app/src/main.cpp` 在本命视图初始构建与每次重建后填充该字段，并新增
  只读 LAP 状态 `state.house_cusp_declinations` 与
  `state.house_cusp_declinations_list`；不改变页面、盘种、菜单、布局、
  绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0276](0276-western-house-cusp-declination.md) 的宫头赤纬
  领域 API（`house_cusp_declinations(chart)`：宫头黄纬按 0° 计算、黄经
  归一到 [0, 360)，用 `Chart::orientation` 的真黄赤交角代入
  `declination_deg`；返回十二宫头的 `house`、源黄经与赤道赤纬，按 1..12
  宫顺序；需十二宫头黄经有限且真黄赤交角在 (0, 90) 度；不要求锚点、
  GAST 或地点，不调用星历），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 宫头赤纬领域 API 未接入
  应用的现状

## 背景

宫头赤纬领域 API 已由 ADR-0276 提供：`house_cusp_declinations(chart)`
返回 `HouseCuspDeclinationSet`，`positions[i]` 对应第 i+1 宫头，每条含
宫号、源黄经与赤道赤纬；只读取十二宫头黄经与真黄赤交角，不要求锚点、
GAST 或地点，不调用星历、不修改 `Chart`。应用侧已有宫头赤纬相位之外的
赤纬位置视图，但宫头赤纬仍无应用视图或 LAP；本轮沿用既有语义接入做法，
只做该视图及只读 LAP 状态，不改变界面视觉。

## 决定

1. 在应用视图模型新增 `WesternHouseCuspDeclinationViewModel`：
   `summary`、`entries`（按 1..12 宫顺序的条目文本）与 `entries_text`
   （以 ` · ` 连接）；`WesternViewModel` 追加可选
   `house_cusp_declinations`。
2. 新增 `make_western_house_cusp_declination_view_model(chart)`：调用
   `house_cusp_declinations(chart)`，生成条目 `1宫 黄经 148.079° 赤纬
   12.141°`（宫号、源黄经与赤道赤纬，黄经与赤纬三位小数）；摘要为
   `宫头赤纬 12 宫`；失败时返回带
   `house cusp declination view` 上下文的错误。不依赖星历 provider、
   不修改 `Chart`、不改变既有视图字段。
3. 主程序在本命视图初始构建与每次重建后写入
   `WesternViewModel::house_cusp_declinations`（失败打印
   `宫头赤纬视图失败: …`）；只供只读 LAP 语义状态与测试使用。
4. LAP 新增只读 `state.house_cusp_declinations`（摘要）与
   `state.house_cusp_declinations_list`（条目连接文本）；本命视图缺失
   或失败时为空。
5. 本视图不含宫头赤纬相位（另见 ADR-0276 的相位 API）、宫头映点
   （ADR-0271/ADR-0374）、锚点赤纬或页面；不改页面、盘种、布局、绘制
   或截图。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用
  `house_cusp_declinations(chart)`，核对 `summary`、逐条条目文本与
  `entries_text`；第一宫头黄经为 NaN 的本命盘副本返回错误。
- 真实 LAP 读取 `state.house_cusp_declinations` = `宫头赤纬 12 宫`
  （首条 `1宫 黄经 148.079° 赤纬 12.141°`）与
  `state.house_cusp_declinations_list` 12 条；启动到读取完成约 7.92 秒。
- 应用测试专项 8.25 秒通过；三套构建、CTest 与文档校验按里程碑流程
  执行。

## 后果

- 应用可经 LAP 读取本命十二宫头的源黄经与赤道赤纬；每次本命视图重建
  计算一次（只用宫头黄经与真黄赤交角，不调用星历），不进入每帧绘制；
  真实星历下启动到读取完成约 7.92 秒。
- 页面、盘种、视觉与截图不变；本视图不含宫头赤纬相位、宫头映点、
  锚点赤纬或页面。

## 来源与边界

- 宫头赤纬的宫头来源、黄纬 0°、真黄赤交角与排序沿用
  [ADR-0276](0276-western-house-cusp-declination.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0374](0374-app-house-cusp-antiscion-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
