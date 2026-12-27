# ADR-0377：应用映点/对映点相位视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternAntiscionAspectViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternAntiscionAspectViewModel> antiscion_aspects`；
  新增 `make_western_antiscion_aspect_view_model(chart, options)`（默认
  `AntiscionAspectOptions{}`：五项主相位默认容许度）；`app/src/
  western_view_model.cpp` 调用 `antiscion_aspects(chart, options)`，经
  `chart_point_name`、`antiscion_kind_name`、`aspect_name` 生成第一/
  第二锚点、`映点`/`对映点`、相位名、反射黄经、精确相位角、实际角距与
  偏差文本；`app/src/main.cpp` 在本命视图初始构建与每次重建后填充该
  字段，并新增只读 LAP 状态 `state.antiscion_aspects` 与
  `state.antiscion_aspects_list`；不改变页面、盘种、菜单、布局、绘制或
  截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0272](0272-western-antiscion-aspects.md) 的映点/对映点相位
  领域 API（`antiscion_aspects(chart, options)`：对每个有序锚点对
  `(first, second)`（`first != second`）与两种 `AntiscionKind`，以
  `AspectOrbs` 求 `second` 与 `first` 映点/对映点的最佳已启用相位
  （最小偏差、同差按 `AspectKind` 顺序；默认五项主相位、次相位显式
  启用）；每 `(first, second, kind)` 至多一条，按 first、second、
  `AntiscionKind` 枚举序；只读锚点黄经，不要求宫头；不判断直接接触，
  不调用星历），以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 映点/
  对映点相位领域 API 未接入应用的现状

## 背景

映点/对映点相位领域 API 已由 ADR-0272 提供：`antiscion_aspects(chart,
options)` 返回 `AntiscionAspectSet`，`aspects` 每条含有序锚点对、
`AntiscionKind`、相位种类、反射黄经、精确相位角、实际角距与偏差。应用
侧已有映点位置、映点直接接触、赤纬位置与赤纬相位视图，但映点/对映点
相位仍无应用视图或 LAP；本轮沿用既有语义接入做法，只做该视图及只读
LAP 状态，不改变界面视觉。

## 决定

- 新增 `WesternAntiscionAspectViewModel`，含 `summary`、`entries`、
  `entries_text`，并作为可选字段 `antiscion_aspects` 追加到
  `WesternViewModel`，不改动既有字段与主盘显示。
- 新增 `make_western_antiscion_aspect_view_model(chart, options)`，默认
  `AntiscionAspectOptions{}`；失败时返回带 `antiscion aspect view`
  上下文的错误。条目文本如 `太阳 与 月亮 映点 六合 反射黄经 301.078°
  精确 60.000° 角距 54.377° 容许 5.623°`，坐标与偏差均三位小数；
  `summary` 如 `映点相位 144 条`；`entries_text` 以 ` · ` 连接。
- 主程序在本命视图初始构建与每次重建后调用并写入该字段，供只读 LAP
  状态与测试使用；新增 `state.antiscion_aspects`（摘要）与
  `state.antiscion_aspects_list`（条目连接文本）。
- 本视图不判断直接接触、不改动锚点、宫头、相位计算或既有视图，不新增
  领域 API、星历或数据文件。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用 `antiscion_aspects(chart)`，
  用 `chart_point_name`、`antiscion_kind_name`、`aspect_name` 与三位
  小数逐条拼期望，核对 `entries`、`entries_text` 与 `summary`；并把
  `AspectOrbs::conjunction_deg` 设为 `-1.0` 核对错误路径。专项
  `ctest -R 'qizheng.app$'` 通过约 8.11 秒。
- 真实 LAP：启动到读取状态约 7.88 秒，`state.antiscion_aspects` 为
  `映点相位 144 条`，`state.antiscion_aspects_list` 为 144 条（首条
  `太阳 与 月亮 映点 六合 反射黄经 301.078° 精确 60.000° 角距
  54.377° 容许 5.623°`）。
- 三套构建零告警，CTest 19/19、20/20、20/20；文档相对链接扫描无
  缺失；`git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命盘的映点/对映点相位语义文本；每次本命视图重建
  计算一次（只用锚点黄经，不调用星历），不进入每帧绘制；真实星历下
  启动到读取完成约 7.88 秒。
- 页面、盘种、视觉与截图不变；本视图不含映点位置、映点直接接触、
  宫头映点相位、赤纬或页面。

## 来源与边界

- 映点/对映点相位的锚点集合、反射公式、相位匹配与排序沿用
  [ADR-0272](0272-western-antiscion-aspects.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0376](0376-app-house-cusp-declination-aspect-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
