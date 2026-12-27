# ADR-0334：应用 ACG 地图投影视图与只读 LAP 语义状态

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/western_view_model.hpp` 新增
  `WesternAcgMapViewModel`，并在 `WesternViewModel` 末尾追加
  `std::optional<WesternAcgMapViewModel> acg_map`；新增
  `make_western_acg_map_view_model(chart, places, projection, viewport)`；
  `app/src/western_view_model.cpp` 调用 `astrocartography`、
  `project_map_path` 与 `project_map_point` 生成线/地点投影文本；
  `app/src/main.cpp` 在本命视图初始构建与每次重建后以本命地点填充该字段，
  并新增只读 LAP 状态 `state.acg_map`、`state.acg_map_lines` 与
  `state.acg_map_locations`；`app/tests/app_test.cpp` 增加桩盘测试；
  不改变页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0257](0257-map-projection.md) 的通用地图投影领域 API
  （等距圆柱/墨卡托，点与折线，归一化坐标与折线最短弧展开）、
  [ADR-0329](0329-app-acg-view-lap-state.md) 的应用 40 条 ACG 线与地点
  最近线，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 23 域 ACG
  子项“地图投影未接入盘面或 LAP”的现状

## 背景

通用地图投影领域 API 已由 ADR-0257 提供：`Equirectangular`/`Mercator`，
`MapViewport` 归一化到 `[0,1]`（x 向东、y 向南），折线跨 ±180° 时按
最短弧展开，视口外坐标交给调用方裁剪。应用侧已有 ACG 40 条线、地点
最近线、地方空间线、Parans 与纬度带视图，但没有地图投影视图，LAP 无法
读取 ACG 线与地点的归一化坐标；第 23 域 ACG 的“地图投影”子项仍未接入。
本轮沿用既有语义接入做法，只增加投影视图与只读状态，不改变界面视觉，
也不增加地图底图、城市库或页面。

## 决定

1. 在应用视图模型新增 `WesternAcgMapViewModel`，并在 `WesternViewModel`
   末尾追加可选 `acg_map` 字段；其他盘种或失败时为空。
2. 新增 `make_western_acg_map_view_model(chart, places, projection =
   MapProjection::Equirectangular, viewport = MapViewport{})`：调用
   `astrocartography(chart)` 取得 40 条线，对每条非空线以
   `project_map_path(line.points, projection, viewport)` 投影，对每个地点
   以 `project_map_point(location, projection, viewport)` 投影。
3. 默认投影为等距圆柱，默认视口为 `MapViewport{}`（经度
   -180°..180°、纬度 -80°..80°）；坐标按领域约定不裁剪，视口外可给出
   `[0,1]` 之外的归一化值（例如 MC 线纬度 ±89° 的 y 为 1.0562 /
   -0.0563）。
4. 每条线文本为
   `太阳 中天 179 点 起点 (0.9901, 1.0562) 终点 (0.9901, -0.0563)`，
   空线为 `太阳 上升 无采样点`；按 `astrocartography` 顺序保存 40 条，
   `lines_text` 以 ` · ` 连接。
5. 地点文本为
   `地点 纬度 0.000° 经度 0.000° 投影 (0.5000, 0.5000)`；按 places
   顺序保存，`locations_text` 以 ` · ` 连接；`places` 为空时 locations
   为空、lines 仍 40 条。
6. `summary` 为
   `等距圆柱 · 视口 经度 -180.000°–180.000° 纬度 -80.000°–80.000° · 40 条线 · 1 个地点`
   （投影名称随 `projection` 变化；坐标保留四位小数）。
7. 任一计算失败时返回带 `acg map view` 上下文的错误；不改 `Chart`、
   不改既有视图字段。
8. 主程序在本命视图初始构建与每次输入重建后以本命地点
   （`chart.request.location`）作为 places 调用上述函数并写入
   `WesternViewModel::acg_map`；不新增页面、投影选择器或地图底图 UI。
9. LAP 新增三个只读语义状态：`state.acg_map`（`summary`）、
   `state.acg_map_lines`（`lines_text`）与 `state.acg_map_locations`
   （`locations_text`）；视图不可用时为空；只读，不改变页面、盘种、
   布局或绘制。

## 验证

- `app/tests/app_test.cpp` 以桩盘独立调用 `astrocartography`、
  `project_map_path` 与 `project_map_point`，核对默认等距圆柱下 40 条线
  逐条文本与 `lines_text`、`summary`、地点投影与 `locations_text`；
  核对墨卡托首条线与摘要；空地点时 lines 仍 40 条、locations 为空；
  非法视口（west=east）返回错误。
- 真实 LAP 读取 `state.acg_map` 得
  `等距圆柱 · 视口 经度 -180.000°–180.000° 纬度 -80.000°–80.000° · 40 条线 · 1 个地点`；
  `state.acg_map_lines` 得 40 条，开头如
  `太阳 中天 179 点 起点 (0.9901, 1.0562) 终点 (0.9901, -0.0563)`；
  `state.acg_map_locations` 得
  `地点 纬度 0.000° 经度 0.000° 投影 (0.5000, 0.5000)`。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取 ACG 40 条线与本命地点在默认视口下的归一化投影
  坐标，以及投影/视口摘要；每次本命视图重建多调用一次
  `astrocartography` 与 40 次 `project_map_path`，只在视图重建时发生，
  不进入每帧绘制。
- 页面、盘种、视觉与截图不变；仅接入一种默认投影（等距圆柱）与默认
  视口到主程序，但视图函数支持调用方显式传入墨卡托与自定视口；地图
  底图、城市库、瓦片、其他地点列表或页面仍未接入。

## 来源与边界

- 投影方式、视口校验、归一化坐标与折线最短弧展开沿用
  [ADR-0257](0257-map-projection.md)；
- ACG 40 条线与地点规则沿用
  [ADR-0201](0201-western-astrocartography-lines.md) 与
  [ADR-0329](0329-app-acg-view-lap-state.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0329](0329-app-acg-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
