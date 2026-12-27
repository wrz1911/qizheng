# ADR-0370：应用映点与对映点位置视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternAntiscionPositionViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternAntiscionPositionViewModel> antiscion_positions`；
  新增 `make_western_antiscion_position_view_model(chart)`；
  `app/src/western_view_model.cpp` 调用 `antiscion_positions(chart)`，
  经 `chart_point_name`、`zodiac_sign_name` 生成锚点名、源黄经、映点/
  对映点黄经、星座与落宫文本；`app/src/main.cpp` 在本命视图初始构建
  与每次重建后填充该字段，并新增只读 LAP 状态
  `state.antiscion_positions` 与 `state.antiscion_positions_list`；不改变
  页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0164](0164-western-antiscia-declination.md) 的映点与对映点
  位置领域 API（`antiscion_positions(chart)`：以 0° Cancer 与 0°
  Capricorn 的至点轴为镜像，给出十曜、上升、中天的源黄经/星座与映点/
  对映点黄经/星座/落宫；映点为镜像点、对映点为其 180° 对点；只读取
  十曜与上升/中天黄经、宫头和地球定向，不调用星历），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 映点/对映点领域 API 未
  接入应用的现状

## 背景

映点与对映点位置领域 API 已由 ADR-0164 提供：`antiscion_positions(chart)`
返回 `AntiscionSet`，按 `ChartPoint` 枚举序（十曜、上升、中天）给出
12 个锚点的源黄经与星座、映点/对映点黄经与星座、以及按本命宫头判定的
落宫；不调用星历、不修改 `Chart`。应用侧尚无映点或赤纬语义视图；本轮
沿用既有语义接入做法，只做映点与对映点位置视图及只读 LAP 状态，不改变
界面视觉。

## 决定

1. 在应用视图模型新增 `WesternAntiscionPositionViewModel`：`summary`、
   `entries`（按 `ChartPoint` 枚举序的条目文本）与 `entries_text`
   （以 ` · ` 连接）；`WesternViewModel` 追加可选
   `antiscion_positions`。
2. 新增 `make_western_antiscion_position_view_model(chart)`：调用
   `antiscion_positions(chart)`，生成条目
   `太阳 黄经 238.922° 映点 301.078° 水瓶 6宫 对映点 121.078° 狮子
   12宫`（锚点名、源黄经、映点黄经/星座/落宫、对映点黄经/星座/落宫，
   黄经三位小数）；摘要为 `映点位置 12 点`；失败时返回带
   `antiscion position view` 上下文的错误。不依赖星历 provider、不修改
   `Chart`、不改变既有视图字段。
3. 主程序在本命视图初始构建与每次重建后写入
   `WesternViewModel::antiscion_positions`（失败打印
   `映点位置视图失败: …`）；只供只读 LAP 语义状态与测试使用。
4. LAP 新增只读 `state.antiscion_positions`（摘要）与
   `state.antiscion_positions_list`（条目连接文本）；本命视图缺失或
   失败时为空。
5. 本视图不含映点直接接触、映点相位、宫头映点/对映点及其相位、赤纬
   位置/平行/反平行、宫头赤纬/赤纬相位或页面；不改页面、盘种、布局、
   绘制或截图。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用
  `antiscion_positions(chart)`，核对 `summary`、逐条条目文本与
  `entries_text`；太阳黄经为 NaN 的本命盘副本返回错误。
- 真实 LAP 读取 `state.antiscion_positions` = `映点位置 12 点`（首条
  `太阳 黄经 238.922° 映点 301.078° 水瓶 6宫 对映点 121.078° 狮子
  12宫`）与 `state.antiscion_positions_list` 12 条；启动到读取完成约
  7.87 秒。
- 应用测试专项 8.15 秒通过；三套构建、CTest 与文档校验按里程碑流程
  执行。

## 后果

- 应用可经 LAP 读取本命十曜、上升、中天的映点与对映点黄经、星座与
  落宫；每次本命视图重建计算一次（只用黄经、宫头与地球定向，不调用
  星历），不进入每帧绘制；真实星历下启动到读取完成约 7.87 秒。
- 页面、盘种、视觉与截图不变；本视图不含映点接触/相位、宫头映点、
  赤纬或页面。

## 来源与边界

- 映点/对映点的锚点范围、镜像轴、黄经归一、星座与落宫口径沿用
  [ADR-0164](0164-western-antiscia-declination.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0369](0369-app-unmitigated-besiegement-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
