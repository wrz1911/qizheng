# ADR-0378：应用宫头映点/对映点相位视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternHouseCuspAntiscionAspectViewModel`，并在 `WesternViewModel`
  中追加 `std::optional<WesternHouseCuspAntiscionAspectViewModel>
  house_cusp_antiscion_aspects`；新增
  `make_western_house_cusp_antiscion_aspect_view_model(chart, options)`
  （默认 `HouseCuspAntiscionAspectOptions{}`：五项主相位默认容许度）；
  `app/src/western_view_model.cpp` 调用
  `house_cusp_antiscion_aspects(chart, options)`，经
  `chart_point_name`、`antiscion_kind_name`、`aspect_name` 生成宫号、
  锚点、`映点`/`对映点`、相位名、反射黄经、精确相位角、实际角距与偏差
  文本；`app/src/main.cpp` 在本命视图初始构建与每次重建后填充该字段，
  并新增只读 LAP 状态 `state.house_cusp_antiscion_aspects` 与
  `state.house_cusp_antiscion_aspects_list`；不改变页面、盘种、菜单、
  布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0275](0275-western-house-cusp-antiscion-aspects.md) 的宫头
  映点/对映点相位领域 API（`house_cusp_antiscion_aspects(chart,
  options)`：对每个宫头（1..12）、每个本命锚点（十曜、上升、中天）与
  两种 `AntiscionKind`，由宫头黄经求映点/对映点，再以 `AspectOrbs` 取
  锚点与反射点之间所有已启用相位中 `|角距 − 精确相位角|` 最小者（同差
  按 `AspectKind` 顺序；仅当偏差不超过对应容许度时加入；默认五项主相位，
  次相位显式赋值后参与）；每 `(house, point, kind)` 至多一条，按 house、
  point、`AntiscionKind` 枚举序；需要十二宫头与十二锚点黄经有限；不调用
  星历），以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 宫头映点/
  对映点相位领域 API 未接入应用的现状

## 背景

宫头映点/对映点相位领域 API 已由 ADR-0275 提供：
`house_cusp_antiscion_aspects(chart, options)` 返回
`HouseCuspAntiscionAspectSet`，`aspects` 每条含宫号、锚点、
`AntiscionKind`、相位种类、反射黄经、精确相位角、实际角距与偏差。应用
侧已有宫头映点位置、映点/对映点相位与宫头赤纬相位视图，但宫头映点/
对映点相位仍无应用视图或 LAP；本轮沿用既有语义接入做法，只做该视图及
只读 LAP 状态，不改变界面视觉。

## 决定

- 新增 `WesternHouseCuspAntiscionAspectViewModel`，含 `summary`、
  `entries`、`entries_text`，并作为可选字段
  `house_cusp_antiscion_aspects` 追加到 `WesternViewModel`，不改动既有
  字段与主盘显示。
- 新增 `make_western_house_cusp_antiscion_aspect_view_model(chart,
  options)`，默认 `HouseCuspAntiscionAspectOptions{}`；失败时返回带
  `house cusp antiscion aspect view` 上下文的错误。条目文本如 `1宫 与
  木星 映点 刑相 反射黄经 31.921° 精确 90.000° 角距 83.087° 容许
  6.913°`，坐标与偏差均三位小数；`summary` 如 `宫头映点相位 146 条`；
  `entries_text` 以 ` · ` 连接。
- 主程序在本命视图初始构建与每次重建后调用并写入该字段，供只读 LAP
  状态与测试使用；新增 `state.house_cusp_antiscion_aspects`（摘要）与
  `state.house_cusp_antiscion_aspects_list`（条目连接文本）。
- 本视图不判断宫头映点之间的相位、宫头与锚点直接相位或入相/出相，
  不改动锚点、宫头、相位计算或既有视图，不新增领域 API、星历或数据
  文件。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用
  `house_cusp_antiscion_aspects(chart)`，用 `chart_point_name`、
  `antiscion_kind_name`、`aspect_name` 与三位小数逐条拼期望，核对
  `entries`、`entries_text` 与 `summary`；并把
  `AspectOrbs::conjunction_deg` 设为 `-1.0` 核对错误路径。专项
  `ctest -R 'qizheng.app$'` 通过约 8.13 秒。
- 真实 LAP：启动到读取状态约 7.89 秒，`state.house_cusp_antiscion_aspects`
  为 `宫头映点相位 146 条`，`state.house_cusp_antiscion_aspects_list`
  为 146 条（首条 `1宫 与 木星 映点 刑相 反射黄经 31.921° 精确
  90.000° 角距 83.087° 容许 6.913°`）。
- 三套构建零告警，CTest 19/19、20/20、20/20；文档相对链接扫描无
  缺失；`git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命盘宫头映点/对映点相位的语义文本；每次本命视图
  重建计算一次（只用宫头与锚点黄经，不调用星历），不进入每帧绘制；
  真实星历下启动到读取完成约 7.89 秒。
- 页面、盘种、视觉与截图不变；本视图不含宫头映点位置、锚点映点相位、
  宫头赤纬或页面。

## 来源与边界

- 宫头映点/对映点相位的宫头与锚点集合、反射公式、相位匹配、容许度与
  排序沿用 [ADR-0275](0275-western-house-cusp-antiscion-aspects.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0377](0377-app-antiscion-aspect-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
