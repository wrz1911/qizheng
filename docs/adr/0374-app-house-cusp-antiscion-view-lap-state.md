# ADR-0374：应用宫头映点与对映点位置视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternHouseCuspAntiscionViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternHouseCuspAntiscionViewModel>
  house_cusp_antiscia`；新增
  `make_western_house_cusp_antiscion_view_model(chart)`；
  `app/src/western_view_model.cpp` 调用
  `house_cusp_antiscia(chart)`，经 `zodiac_sign_name` 生成十二宫头的
  源黄经、映点/对映点黄经、星座与落宫文本；`app/src/main.cpp` 在本命
  视图初始构建与每次重建后填充该字段，并新增只读 LAP 状态
  `state.house_cusp_antiscia` 与 `state.house_cusp_antiscia_list`；不改变
  页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0271](0271-western-house-cusp-antiscia.md) 的宫头映点与
  对映点领域 API（`house_cusp_antiscia(chart)`：按
  `Chart::houses.cusp_longitudes_deg[0..11]` 十二宫头逐一求源黄经/星座、
  映点 `(180°−λ) mod 360°` 与对映点 `(360°−λ) mod 360°` 的黄经/星座，
  并按本命宫头判定落宫；需十二宫头有限且覆盖全部反射点；不调用星历），
  以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 宫头映点领域 API 未
  接入应用的现状

## 背景

宫头映点领域 API 已由 ADR-0271 提供：`house_cusp_antiscia(chart)` 返回
`HouseCuspAntiscionSet`，`positions[i]` 对应第 i+1 宫头，每条含宫号、
源黄经/星座、映点/对映点黄经/星座与落宫；只读取十二宫头黄经与本命
宫头，不调用星历、不修改 `Chart`。应用侧已有十二锚点映点位置视图，
但宫头映点仍无应用视图或 LAP；本轮沿用既有语义接入做法，只做该视图
及只读 LAP 状态，不改变界面视觉。

## 决定

1. 在应用视图模型新增 `WesternHouseCuspAntiscionViewModel`：`summary`、
   `entries`（按 1..12 宫顺序的条目文本）与 `entries_text`（以
   ` · ` 连接）；`WesternViewModel` 追加可选 `house_cusp_antiscia`。
2. 新增 `make_western_house_cusp_antiscion_view_model(chart)`：调用
   `house_cusp_antiscia(chart)`，生成条目
   `1宫 黄经 148.079° 映点 31.921° 金牛 8宫 对映点 211.921° 天蝎
   2宫`（宫号、源黄经、映点/对映点黄经、星座与落宫，黄经三位小数）；
   摘要为 `宫头映点 12 宫`；失败时返回带
   `house cusp antiscion view` 上下文的错误。不依赖星历 provider、
   不修改 `Chart`、不改变既有视图字段。
3. 主程序在本命视图初始构建与每次重建后写入
   `WesternViewModel::house_cusp_antiscia`（失败打印
   `宫头映点视图失败: …`）；只供只读 LAP 语义状态与测试使用。
4. LAP 新增只读 `state.house_cusp_antiscia`（摘要）与
   `state.house_cusp_antiscia_list`（条目连接文本）；本命视图缺失或
   失败时为空。
5. 本视图不含映点位置（另见 ADR-0370）、映点接触（ADR-0371）、宫头
   映点相位（ADR-0275）、宫头赤纬/赤纬相位（ADR-0276）或页面；不改
   页面、盘种、布局、绘制或截图。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用
  `house_cusp_antiscia(chart)`，核对 `summary`、逐条条目文本与
  `entries_text`；第一宫头黄经为 NaN 的本命盘副本返回错误。
- 真实 LAP 读取 `state.house_cusp_antiscia` = `宫头映点 12 宫`（首条
  `1宫 黄经 148.079° 映点 31.921° 金牛 8宫 对映点 211.921° 天蝎
  2宫`）与 `state.house_cusp_antiscia_list` 12 条；启动到读取完成约
  7.87 秒。
- 应用测试专项 8.11 秒通过；三套构建、CTest 与文档校验按里程碑流程
  执行。

## 后果

- 应用可经 LAP 读取本命十二宫头的映点与对映点黄经、星座与落宫；每次
  本命视图重建计算一次（只用宫头黄经，不调用星历），不进入每帧绘制；
  真实星历下启动到读取完成约 7.87 秒。
- 页面、盘种、视觉与截图不变；本视图不含映点位置/接触、宫头映点相位、
  宫头赤纬或页面。

## 来源与边界

- 宫头映点的宫头来源、映射公式、星座/落宫判定与排序沿用
  [ADR-0271](0271-western-house-cusp-antiscia.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0373](0373-app-declination-aspect-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
