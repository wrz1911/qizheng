# ADR-0329：应用 ACG 视图与只读 LAP 语义状态

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/western_view_model.hpp` 新增
  `WesternAcgProximityViewModel` 与 `WesternAcgViewModel`，并在
  `WesternViewModel` 末尾追加 `std::optional<WesternAcgViewModel> acg`；
  新增 `make_western_acg_view_model(chart, places, options)`；
  `app/src/western_view_model.cpp` 调用 `astrocartography` 与
  `astrocartography_proximities` 生成 40 条线文本与地点最近线文本；
  `app/src/main.cpp` 在本命视图初始构建与每次重建后以本命地点
  （`chart.request.location`）填充该字段，并新增只读 LAP 状态
  `state.acg_lines` 与 `state.acg_proximities`；
  `app/tests/app_test.cpp` 增加桩盘测试；不改变页面、盘种、菜单、布局、
  绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0201](0201-western-astrocartography-lines.md) 的十曜中天/
  天底/上升/下降地理线领域 API（40 条线）、
  [ADR-0253](0253-western-astrocartography-place-proximities.md) 的地点到
  地理线最近距离领域 API、[ADR-0319](0319-app-primary-direction-summary-lap-state.md)
  的应用语义汇总与 LAP 状态做法，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 23 域“ACG 未接入盘面或
  LAP”的现状

## 背景

ACG（占星地理线）的领域能力已覆盖十曜四线（ADR-0201，默认纬度上限 89°、
步长 1°，共 40 条线）与地点到地理线最近距离（ADR-0253，调用方坐标列表、
对 40 条线求球面最近距离与最近点），另有地方空间线、Parans、地图投影与
本地成角时间窗等独立领域 API。但应用侧没有 ACG 语义视图，LAP 也无法读取
地理线结果；缺口第 23 域记为“未接入盘面或 LAP”。本轮按“界面视觉细节需
人工配合”的约束，沿用 ADR-0319/ADR-0328 的做法只做语义接入，不改变页面
视觉。

## 决定

1. 在应用视图模型新增 `WesternAcgViewModel` 与
   `WesternAcgProximityViewModel`，并在 `WesternViewModel` 末尾追加可选
   `acg` 字段；其他盘种或计算失败时为空。
2. 新增 `make_western_acg_view_model(chart, places, options = {})`：以
   `options`（默认 `AstrocartographyOptions`：纬度上限 89°、步长 1°）调用
   `astrocartography(chart, options)` 与
   `astrocartography_proximities(chart, places, options)`；`places` 为空时
   `proximities` 与 `proximities_text` 为空，`lines` 仍为 40 条。
3. 线文本按领域顺序保存 40 条：中天/天底线为
   `太阳 中天 经度 123.456°`；上升/下降线为
   `太阳 上升 纬度 -50.000° 至 50.000°（经度 12.345°→67.890°）`；
   无采样点为 `太阳 上升 无采样点`；`lines_text` 以 ` · ` 连接。
4. 地点最近线文本为
   `地点 纬度 39.904° 经度 116.407° · 最近 太阳 中天 · 距离 12.345° · 最近点 纬度 12.345° 经度 123.456°`；
   多个地点以 ` · ` 连接。星体名称使用应用已有的中文星体名。
5. 任一计算失败时返回带 `astrocartography view` 上下文的错误；不改
   `Chart`、不改既有视图字段。
6. 主程序在本命视图初始构建与每次输入重建后，以本命地点
   （`chart.request.location`）作为唯一地点调用上述函数并写入
   `WesternViewModel::acg`；不新增页面、输入面板、地点列表或选项 UI。
7. LAP 新增两个只读语义状态：`state.acg_lines`（`lines_text`，40 条线）
   与 `state.acg_proximities`（`proximities_text`，本命地点最近线）；视图
   不可用时为空；只读，不改变页面、盘种、布局或绘制。

## 验证

- `app/tests/app_test.cpp` 以桩盘独立调用 `astrocartography` 与
  `astrocartography_proximities` 作为预期，逐条核对 40 条线文本、
  `lines_text`、中天/天底/上升/下降格式、地点最近线字段与文本；核对
  空地点列表时 `lines.size() == 40`、`proximities` 与 `proximities_text`
  为空；核对非有限黄经返回错误。
- 真实 LAP 读取 `state.acg_lines` 得 40 条（开头如
  `太阳 中天 经度 176.448° · 月亮 中天 经度 -176.326° · …`），
  `state.acg_proximities` 得本命地点（应用默认 0°/0°）最近线
  `地点 纬度 0.000° 经度 0.000° · 最近 天王星 中天 · 距离 2.938° · 最近点 纬度 0.000° 经度 -2.938°`。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命十曜 ACG 40 条线与本命地点的最近线；每次本命视图
  重建额外计算一次 `astrocartography` 与 `astrocartography_proximities`，
  只在视图重建时发生，不进入每帧绘制。
- 页面、盘种、视觉与截图不变；后续 ACG 页面/地图底图/城市库可复用
  `WesternViewModel::acg`；地方空间线、Parans、纬度带、本地成角时间窗与
  地图投影尚未接入本视图。

## 来源与边界

- 地理线生成、顺序、选项与地点最近距离规则沿用
  [ADR-0201](0201-western-astrocartography-lines.md) 与
  [ADR-0253](0253-western-astrocartography-place-proximities.md)；
- 应用汇总结构与文本约定沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0328](0328-app-aspect-pattern-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据、城市库或第三方资源，不改界面视觉。
