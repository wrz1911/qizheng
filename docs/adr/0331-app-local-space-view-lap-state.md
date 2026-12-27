# ADR-0331：应用地方空间线视图与只读 LAP 语义状态

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/western_view_model.hpp` 新增
  `WesternLocalSpaceViewModel`，并在 `WesternViewModel` 末尾追加
  `std::optional<WesternLocalSpaceViewModel> local_space`；新增
  `make_western_local_space_view_model(chart, options)`；
  `app/src/western_view_model.cpp` 调用 `local_space_lines` 生成十曜
  方位/高度与采样数文本；`app/src/main.cpp` 在本命视图初始构建与每次
  重建后填充该字段，并新增只读 LAP 状态 `state.local_space_lines`；
  `app/tests/app_test.cpp` 增加桩盘测试；不改变页面、盘种、菜单、布局、
  绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0213](0213-western-local-space-lines.md) 的十曜地方空间线
  领域 API（本命出生地方位/高度与球面大圆，默认整圈 360°、步长 1°）、
  [ADR-0329](0329-app-acg-view-lap-state.md) 的应用 ACG 视图与只读 LAP
  语义状态，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 23 域
  ACG 子项“地方空间线未接入盘面或 LAP”的现状

## 背景

地方空间线（Local Space）领域 API 已由 ADR-0213 提供：由本命十曜的视
黄经/黄纬、真黄赤交角、GAST 与出生地点求各曜在出生地的方位角/高度，
并以方位角为初始方位采样球面大圆（默认 360°、步长 1°，含两端共 361
点）。但应用侧没有该视图，LAP 也无法读取这组方位/高度结果；第 23 域
ACG 已由 ADR-0329 接入十曜四线（40 条）与地点最近线，地方空间线仍是
未接入子项。本轮沿用 ADR-0319 至 ADR-0330 的做法只做语义接入，不改变
界面视觉，也不扩展 Parans、纬度带、地图投影或时间窗。

## 决定

1. 在应用视图模型新增 `WesternLocalSpaceViewModel`，并在
   `WesternViewModel` 末尾追加可选 `local_space` 字段；其他盘种或失败时
   为空。
2. 新增 `make_western_local_space_view_model(chart, options = {})`：以
   `options`（默认 `LocalSpaceOptions`：整圈 360°、步长 1°）调用
   `local_space_lines(chart, options)`，按领域顺序（`kBodyOrder`）对 10 颗
   星曜生成文本。
3. 每行文本为
   `太阳 方位 170.298° 高度 -69.781° 采样 361`：星体中文名、出生地方位角
   （从真北顺时针，归一到 [0,360)）、高度（地平以上为正、以下为负，
   [-90,90]）与采样点数（`points.size()`，默认 361），各三位小数；按
   领域顺序保存 10 条，`lines_text` 以 ` · ` 连接。
4. 任一计算失败时返回带 `local space view` 上下文的错误；不改 `Chart`、
   不改既有视图字段。
5. 主程序在本命视图初始构建与每次输入重建后调用上述函数并写入
   `WesternViewModel::local_space`；不新增页面、输入面板、选项 UI 或
   地图界面。
6. LAP 新增只读语义状态 `state.local_space_lines`（`lines_text`，10 条）；
   视图不可用时为空；只读，不改变页面、盘种、布局或绘制。

## 验证

- `app/tests/app_test.cpp` 以桩盘独立调用 `local_space_lines` 作为预期，
  核对 10 条线文本（星体名、方位、高度、采样数）、`lines_text` 与领域
  结果一致；核对出生纬度 90° 时返回错误。
- 真实 LAP 读取 `state.local_space_lines` 得 10 条，开头如
  `太阳 方位 170.298° 高度 -69.781° 采样 361 · 月亮 方位 187.387° 高度 -63.462° 采样 361 · …`。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命十曜的地方空间线方位/高度与采样数；每次本命
  视图重建多调用一次 `local_space_lines`（10 条 × 361 点），只在视图
  重建时发生，不进入每帧绘制。
- 页面、盘种、视觉与截图不变；Parans、Parans 纬度带/出生地筛选、地图
  投影与本地成角时间窗尚未接入本视图，仍由领域 API 单独提供。

## 来源与边界

- 地方空间线的规则、选项、方位/高度口径与校验沿用
  [ADR-0213](0213-western-local-space-lines.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0329](0329-app-acg-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
