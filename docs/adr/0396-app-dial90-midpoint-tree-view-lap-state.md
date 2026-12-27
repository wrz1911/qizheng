# ADR-0396：应用 90°盘与中点树语义视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternDial90ViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternDial90ViewModel> dial90`；新增
  `make_western_dial90_view_model(chart, options = {})`；`app/src/
  western_view_model.cpp` 调用 `dial90(chart, options)`，经
  `chart_point_name`、`aspect_name` 生成锚点盘位、硬相位接触与中点树
  图像文本；`app/src/main.cpp` 在本命视图初始构建与每次重建后填充该
  字段，并新增只读 LAP 状态 `state.dial90`、`state.dial90_list`、
  `state.dial90_contacts` 与 `state.dial90_midpoint_tree`；不改变页面、
  盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0199](0199-western-dial90-midpoint-tree.md) 的 90°盘与中点
  树领域 API（`dial90(chart, options)`：默认 `Dial90Options{orb_deg=1.0}`；
  十曜、上升、中天共 12 锚点的黄经与 `dial_position_deg = normalize(黄经)
  mod 90`；对 `first < second` 锚点对，黄道间隔落在合/刑/冲之一容许度内
  记入 `contacts` 并取最近硬相位；中点树对每个焦点检查不含该焦点的两两锚
  点对的较短弧中点，焦点与中点间隔落在合/刑/冲容许度内即产生一条图像，
  按焦点、锚点对顺序排列；只读取十曜、上升、中天黄经，不要求宫头；不调用
  星历、不修改 `Chart`；缺曜、非有限黄经或非法容许度返回带 `dial 90`
  上下文的错误；不包含 45°/22.5°盘、对点独立相位、中点与中点相位、月日
  交点/虚点或解释文本）与
  [ADR-0395](0395-app-extended-midpoint-to-midpoint-aspect-view-lap-state.md)
  的扩展中点与中点相位应用视图接入现状

## 背景

90°盘与中点树领域 API 已由 ADR-0199 提供（45°/22.5°折叠盘与数值精确角
中点树由 ADR-0210 另行提供），属第三方功能缺口第 21 域“中点”。应用中点
表、中点相位、扩展中点表、扩展中点相位、中点与中点相位、扩展中点与中点
相位已由 ADR-0390 至 ADR-0395 接入（90°盘与中点树仍无应用语义视图或
LAP）。本轮沿用只读语义接入做法，只做 90°盘与中点树视图及只读 LAP 状态，
不改变界面视觉；45°/22.5°折叠盘、扩展 90°盘与中点树留待后续里程碑。

## 决定

- 在 `app/src/western_view_model.hpp` 新增 `WesternDial90ViewModel
  { summary, entries, entries_text, contacts, contacts_text, midpoint_tree,
  midpoint_tree_text }`，并在 `WesternViewModel` 追加可选 `dial90`；新增
  `make_western_dial90_view_model(chart, options = {})`。
- 视图以 `options`（默认 `Dial90Options{}`：`orb_deg=1.0`）调用
  `dial90(chart, options)`，错误统一加 `dial 90 view: ` 前缀；不调用
  星历、不修改 `Chart`、不改变界面视觉或既有视图字段。
- `entries` 按 `ChartPoint` 枚举序保存 12 条 `太阳 黄经 238.922° 盘位
  58.922°`（`chart_point_name`、黄经与对 90°取模后的盘位，三位小数）；
  `entries_text` 以 ` · ` 连接。
- `contacts` 按领域顺序保存每条 `太阳 冲相 天王星 分离 179.455° 容许
  0.545°`（双方锚点、相位名、分离角与容许度三位小数）；`contacts_text`
  以 ` · ` 连接。
- `midpoint_tree` 按焦点与中点对顺序保存每条 `太阳 水星/天王星 刑相 中点
  148.476° 盘位 58.476° 分离 90.446° 容许 0.446°`（焦点、组成中点的两
  锚点、相位名、中点黄经、中点盘位、分离角与容许度三位小数）；
  `midpoint_tree_text` 以 ` · ` 连接。
- `summary` 为 `90°盘 12 锚点 · 3 接触 · 25 图像 · 容许 1.000°`
  （锚点数固定 12、接触与图像条数取自结果、容许度取自
  `allowed_orb_deg`）。
- `app/src/main.cpp` 在本命视图初始构建与每次重建后调用视图（默认选项）
  填充 `WesternViewModel::dial90`；LAP 新增只读 `state.dial90`（摘要）、
  `state.dial90_list`（12 条锚点位置）、`state.dial90_contacts`（接触）
  与 `state.dial90_midpoint_tree`（中点树）；不改变页面、盘种、布局、
  绘制或截图。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用 `dial90(chart)` 与视图函数，
  按 `chart_point_name`、`aspect_name` 与三位小数逐条拼期望，核对
  `entries`、`entries_text`、`contacts`、`contacts_text`、`midpoint_tree`、
  `midpoint_tree_text` 与 `summary`；另以 `orb_deg=2.0` 核对摘要的容许度
  与条数；负容许度与上升黄经 NaN 返回错误；`ctest -R 'qizheng.app$'`
  通过约 8.17 秒。
- 真实 LAP（默认测试盘本命 UT1 2025-11-20 23:58:51，地点 0°/0°，应用
  `build-app/app/qizheng_app`）：`state.dial90` 为 `90°盘 12 锚点 · 3
  接触 · 25 图像 · 容许 1.000°`；`state.dial90_list` 为 12 条（首条
  `太阳 黄经 238.922° 盘位 58.922°`）；`state.dial90_contacts` 为 3 条
  （首条 `太阳 冲相 天王星 分离 179.455° 容许 0.545°`）；
  `state.dial90_midpoint_tree` 为 25 条（首条 `太阳 水星/天王星 刑相 中点
  148.476° 盘位 58.476° 分离 90.446° 容许 0.446°`，末条 `中天 月亮/天王星
  刑相 中点 333.084° 盘位 63.084° 分离 89.244° 容许 0.756°`）；启动到
  读取完成约 7.92 秒。
- 页面、盘种、视觉与截图不变；本视图不含 45°/22.5°盘、扩展 90°盘与
  中点树、对点独立相位、中点与中点相位或页面。

## 来源与边界

- 90°盘位置、硬相位接触、中点树口径、排序与输入前提沿用
  [ADR-0199](0199-western-dial90-midpoint-tree.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0394](0394-app-midpoint-to-midpoint-aspect-view-lap-state.md) 与
  [ADR-0395](0395-app-extended-midpoint-to-midpoint-aspect-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
