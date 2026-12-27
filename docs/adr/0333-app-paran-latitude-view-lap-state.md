# ADR-0333：应用 Parans 纬度带与出生地筛选视图及只读 LAP 语义状态

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/western_view_model.hpp` 新增
  `WesternParanLatitudeViewModel`，并在 `WesternViewModel` 末尾追加
  `std::optional<WesternParanLatitudeViewModel> paran_latitude`；新增
  `make_western_paran_latitude_view_model(chart, places, options)`；
  `app/src/western_view_model.cpp` 调用 `paran_latitude_bands` 与
  `paran_latitude_proximities` 生成纬度带与出生地匹配文本；
  `app/src/main.cpp` 在本命视图初始构建与每次重建后以本命地点填充该字段，
  并新增只读 LAP 状态 `state.paran_latitude_bands` 与
  `state.paran_latitude_proximities`；`app/tests/app_test.cpp` 增加桩盘
  测试；不改变页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0261](0261-western-parans-latitude-bands.md) 的与经度无关的
  Parans 纬度带领域 API、[ADR-0263](0263-western-paran-latitude-proximities.md)
  的地点纬度带筛选领域 API、[ADR-0332](0332-app-parans-view-lap-state.md)
  的应用 Parans 视图，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md)
  第 23 域 ACG 子项“Parans 纬度带与出生地筛选未接入盘面或 LAP”的现状

## 背景

Parans 纬度带与出生地筛选的领域 API 已由 ADR-0261 与 ADR-0263 提供：
纬度带只读十曜视 RA/δ 与真黄赤交角，不读 GAST/地点，返回与经度无关的
整条纬线（角型组合与 `parans` 相同，默认满组合 270 条）；出生地筛选以
调用方地点列表与纬度容差（默认 1°）匹配纬度带，返回距离、最近点与带
索引。应用侧已有 `parans` 经度交点视图（ADR-0332），但纬度带与地点匹配
仍无应用视图，LAP 无法读取；第 23 域 ACG 的这两个子项仍记为未接入。
本轮沿用 ADR-0319 至 ADR-0332 的做法只做语义接入，不改变界面视觉，也不
扩展城市库、地图投影、本地成角时间窗或页面。

## 决定

1. 在应用视图模型新增 `WesternParanLatitudeViewModel`，并在
   `WesternViewModel` 末尾追加可选 `paran_latitude` 字段；其他盘种或失败
   时为空。
2. 新增 `make_western_paran_latitude_view_model(chart, places, options =
   {})`：以 `options`（默认 `ParanLatitudeProximityOptions`：纬度带上限
   89°、地点纬度容差 1°）调用 `paran_latitude_bands(chart,
   options.bands)` 与 `paran_latitude_proximities(chart, places,
   options)`；`places` 为空时 proximities 为空、bands 仍全量。
3. 纬度带文本按领域顺序为 `土星 天底 × 海王星 下降 纬度 -88.544°`
   （星体中文名、角型中文名与纬度三位小数），默认满组合 270 条；
   `bands_text` 以 ` · ` 连接。
4. 出生地匹配文本为
   `地点 纬度 0.000° 经度 0.000° · 土星 天底 × 海王星 下降 纬度 -88.544° · 距离 88.544° · 最近点 纬度 -88.544° 经度 0.000°`；
   按领域地点与匹配顺序保存，`proximities_text` 以 ` · ` 连接；无匹配时
   为空。
5. 任一计算失败时返回带 `paran latitude view` 上下文的错误；不改
   `Chart`、不改既有视图字段。
6. 主程序在本命视图初始构建与每次输入重建后以本命地点
   （`chart.request.location`）作为 places 调用上述函数并写入
   `WesternViewModel::paran_latitude`；不新增页面、地点列表或选项 UI。
7. LAP 新增两个只读语义状态：`state.paran_latitude_bands`（`bands_text`）
   与 `state.paran_latitude_proximities`（`proximities_text`）；视图不可用
   时为空；只读，不改变页面、盘种、布局或绘制。

## 验证

- `app/tests/app_test.cpp` 以桩盘独立调用 `paran_latitude_bands` 与
  `paran_latitude_proximities`，核对 270 条纬度带逐条文本与
  `bands_text`；默认容差（1°）下本命地点匹配（本命 0°/0° 时为空）逐条
  核对；以 `orb_deg=90°` 覆盖 270 条匹配文本与 `proximities_text`；
  核对空地点列表时 proximities 为空且 bands 仍全量；以
  `bands.max_abs_latitude_deg = 0.0` 核对错误路径。
- 真实 LAP 读取 `state.paran_latitude_bands` 得 270 条，开头如
  `土星 天底 × 海王星 下降 纬度 -88.544° · 金星 中天 × 海王星 上升 纬度 -87.930° · …`；
  `state.paran_latitude_proximities` 为空（本命默认地点 0°/0°、默认 1°
  容差内无匹配）。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命十曜的 Parans 纬度带（270 条）与本命地点的
  纬度带匹配；每次本命视图重建多调用一次 `paran_latitude_bands` 与
  `paran_latitude_proximities`，只在视图重建时发生，不进入每帧绘制。
- 页面、盘种、视觉与截图不变；Parans 经度交点已由 ADR-0332 接入；城市
  库、地图投影、本地成角时间窗与页面仍未接入。

## 来源与边界

- 纬度带与出生地筛选的规则、角型组合、排序、容差与校验沿用
  [ADR-0261](0261-western-parans-latitude-bands.md) 与
  [ADR-0263](0263-western-paran-latitude-proximities.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0332](0332-app-parans-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
