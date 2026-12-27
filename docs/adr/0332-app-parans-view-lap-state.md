# ADR-0332：应用 Parans 视图与只读 LAP 语义状态

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/western_view_model.hpp` 新增
  `WesternParanViewModel`，并在 `WesternViewModel` 末尾追加
  `std::optional<WesternParanViewModel> parans`；新增
  `make_western_paran_view_model(chart, options)`；
  `app/src/western_view_model.cpp` 调用 `parans` 生成事件文本；
  `app/src/main.cpp` 在本命视图初始构建与每次重建后填充该字段，并新增
  只读 LAP 状态 `state.parans`；`app/tests/app_test.cpp` 增加桩盘测试；
  不改变页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0214](0214-western-parans.md) 的十曜 Parans 领域 API
  （地平角×子午角、地平角×地平角交点，默认纬度上限 89°）、
  [ADR-0329](0329-app-acg-view-lap-state.md) 与
  [ADR-0331](0331-app-local-space-view-lap-state.md) 的应用 ACG 语义
  视图，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 23 域 ACG
  子项“Parans 未接入盘面或 LAP”的现状

## 背景

Parans（同时成角）领域 API 已由 ADR-0214 提供：由本命十曜的视 RA/δ
与 GAST 求地平角×子午角与地平角×地平角的地图交点，事件按纬度、经度、
星体与角型枚举顺序排列，默认保留 `|latitude| <= 89°`，至少含一个地平角
（上升/下降），并跳过相同/对跖星体、天球极与地平体恰在子午圈的退化
情形。应用侧尚无该视图，LAP 无法读取这些交点；第 23 域 ACG 已由
ADR-0329 接入十曜四线（40 条）与地点最近线、由 ADR-0331 接入地方空间
线（10 条），Parans 仍为未接入子项。本轮沿用既有做法只做语义接入，
不改变界面视觉，也不扩展 Parans 纬度带、出生地筛选、城市库或地图页面。

## 决定

1. 在应用视图模型新增 `WesternParanViewModel`，并在 `WesternViewModel`
   末尾追加可选 `parans` 字段；其他盘种或失败时为空。
2. 新增 `make_western_paran_view_model(chart, options = {})`：以
   `options`（默认 `ParanOptions`：纬度上限 89°）调用
   `parans(chart, options)`，按领域顺序生成每条事件文本；不排序自己的
   结果。
3. 每条文本为
   `太阳 上升 × 月亮 中天 纬度 -12.345° 经度 67.890°`：星体中文名与
   角型中文名（中天/天底/上升/下降）、纬度/经度三位小数；数量由领域
   结果决定（10 曜两两组合，默认最多 270 条：地平×子午每有序对 2 条
   共 180 条、地平×地平每无序对 2 条共 90 条；退化配对或超过纬度上限的
   事件被领域跳过）；`parans_text` 以 ` · ` 连接。
4. 任一计算失败时返回带 `paran view` 上下文的错误；不改 `Chart`、不改
   既有视图字段。
5. 主程序在本命视图初始构建与每次输入重建后调用上述函数并写入
   `WesternViewModel::parans`；不新增页面、输入面板、选项 UI 或地图界面。
6. LAP 新增只读语义状态 `state.parans`（`parans_text`）；视图不可用时
   为空；只读，不改变页面、盘种、布局或绘制。

## 验证

- `app/tests/app_test.cpp` 以桩盘独立调用 `parans` 作为预期，核对
  `WesternParanViewModel::parans` 逐条文本与 `parans_text` 一致；
  以 `ParanOptions::max_abs_latitude_deg = 0.0` 核对错误路径。
- 真实 LAP 读取 `state.parans` 得 270 条，开头如
  `土星 天底 × 海王星 下降 纬度 -88.544° 经度 116.303° · 金星 中天 × 海王星 上升 纬度 -87.930° 经度 165.219° · …`。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命时刻十曜的 Parans 同时成角交点；每次本命视图
  重建多调用一次 `parans`（最多 270 条），只在视图重建时发生，不进入
  每帧绘制。
- 页面、盘种、视觉与截图不变；Parans 纬度带、出生地筛选、城市库、
  地图投影与本地成角时间窗尚未接入本视图，仍由领域 API 单独提供。

## 来源与边界

- Parans 的事件求法、角型组合、排序、退化跳过与范围校验沿用
  [ADR-0214](0214-western-parans.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md)、
  [ADR-0329](0329-app-acg-view-lap-state.md) 与
  [ADR-0331](0331-app-local-space-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
