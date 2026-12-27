# ADR-0376：应用宫头赤纬相位视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternHouseCuspDeclinationAspectViewModel`，并在 `WesternViewModel`
  中追加 `std::optional<WesternHouseCuspDeclinationAspectViewModel>
  house_cusp_declination_aspects`；新增
  `make_western_house_cusp_declination_aspect_view_model(chart,
  options)`（默认 `HouseCuspDeclinationAspectOptions{}`：容许度 1.2°）；
  `app/src/western_view_model.cpp` 调用
  `house_cusp_declination_aspects(chart, options)`，生成宫号、锚点、
  `平行`/`反平行`、两侧赤纬与偏差文本；`app/src/main.cpp` 在本命视图
  初始构建与每次重建后填充该字段，并新增只读 LAP 状态
  `state.house_cusp_declination_aspects` 与
  `state.house_cusp_declination_aspects_list`；不改变页面、盘种、菜单、
  布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0276](0276-western-house-cusp-declination.md) 的宫头赤纬
  相位领域 API（`house_cusp_declination_aspects(chart, options)`：对每个
  宫头（1..12）与每个锚点（十曜、上升、中天），按宫头与锚点赤纬同号（含
  任一为 0）判平行、严格异号判反平行，并计算偏差（平行取
  |宫头−锚点|、反平行取 |宫头+锚点|），只保留不超过 `orb_deg` 的项；
  `orb_deg` 默认 1.2° 可覆盖；每 (house, point) 至多一条，按 house、
  point 枚举序；不要求 GAST 或地点、不调用星历），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 宫头赤纬相位领域 API 未
  接入应用的现状

## 背景

宫头赤纬相位领域 API 已由 ADR-0276 提供：
`house_cusp_declination_aspects(chart, options)` 返回
`HouseCuspDeclinationAspectSet`，`aspects` 按 house、point 枚举序排列，
每条含宫号、锚点、`DeclinationAspectKind`（平行/反平行）、宫头与锚点
赤纬及偏差；只读取宫头黄经、真黄赤交角与十二锚点坐标，不要求 GAST 或
地点，不调用星历、不修改 `Chart`。应用侧已有宫头赤纬位置视图，但宫头
赤纬相位仍无应用视图或 LAP；本轮沿用既有语义接入做法，只做该视图及
只读 LAP 状态，不改变界面视觉。

## 决定

1. 在应用视图模型新增 `WesternHouseCuspDeclinationAspectViewModel`：
   `summary`、`entries`（按领域顺序的条目文本）与 `entries_text`
   （以 ` · ` 连接）；`WesternViewModel` 追加可选
   `house_cusp_declination_aspects`。
2. 新增 `make_western_house_cusp_declination_aspect_view_model(chart,
   options)`：以默认 `HouseCuspDeclinationAspectOptions{}`（容许度
   1.2°）调用 `house_cusp_declination_aspects(chart, options)`，生成条目
   `1宫 与 上升 平行 赤纬 12.141°/12.141° 容许 0.000°`（宫号、`与`、
   锚点、`平行`/`反平行`、宫头与锚点赤纬、圆周偏差，均三位小数）；
   摘要为 `宫头赤纬相位 N 条 · 容许 X.XXX°`；失败时返回带
   `house cusp declination aspect view` 上下文的错误。不依赖星历
   provider、不修改 `Chart`、不改变既有视图字段。
3. 主程序在本命视图初始构建与每次重建后写入
   `WesternViewModel::house_cusp_declination_aspects`（失败打印
   `宫头赤纬相位视图失败: …`）；只供只读 LAP 语义状态与测试使用。
4. LAP 新增只读 `state.house_cusp_declination_aspects`（摘要）与
   `state.house_cusp_declination_aspects_list`（条目连接文本）；本命视图
   缺失或失败时为空。
5. 本视图不含宫头赤纬位置（另见 ADR-0375）、宫头映点、锚点赤纬相位
   （另见 ADR-0373）或页面；不改页面、盘种、布局、绘制或截图。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用
  `house_cusp_declination_aspects(chart)`，核对 `summary`（条数与
  容许度）、逐条条目文本与 `entries_text`；负 `orb_deg` 返回错误。
- 真实 LAP 读取 `state.house_cusp_declination_aspects` =
  `宫头赤纬相位 24 条 · 容许 1.200°`（首条 `1宫 与 上升 平行 赤纬
  12.141°/12.141° 容许 0.000°`）与
  `state.house_cusp_declination_aspects_list` 24 条；启动到读取完成约
  7.89 秒。
- 应用测试专项 8.12 秒通过；三套构建、CTest 与文档校验按里程碑流程
  执行。

## 后果

- 应用可经 LAP 读取本命十二宫头与十曜、上升、中天之间的赤纬平行/反
  平行、两侧赤纬与偏差；每次本命视图重建计算一次（只用宫头黄经、真
  黄赤交角与锚点坐标，不调用星历），不进入每帧绘制；真实星历下启动到
  读取完成约 7.89 秒。
- 页面、盘种、视觉与截图不变；本视图不含宫头赤纬位置、宫头映点、
  锚点赤纬相位或页面。

## 来源与边界

- 宫头赤纬相位的宫头与锚点集合、同号/异号判定、容许度与排序沿用
  [ADR-0276](0276-western-house-cusp-declination.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0375](0375-app-house-cusp-declination-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
