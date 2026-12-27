# ADR-0398：应用扩展 90°盘与中点树语义视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternExtendedDial90ViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternExtendedDial90ViewModel> extended_dial90`；新增
  `make_western_extended_dial90_view_model(chart, options = {})`；`app/src/
  western_view_model.cpp` 调用 `dial90_extended(chart, options)`，经
  `extended_midpoint_anchor_name`、`aspect_name` 生成 19 锚点盘位、硬相位
  接触与中点树图像文本；`app/src/main.cpp` 在本命视图初始构建与每次重建后
  填充该字段，并新增只读 LAP 状态 `state.extended_dial90`、
  `state.extended_dial90_list`、`state.extended_dial90_contacts` 与
  `state.extended_dial90_midpoint_tree`；不改变页面、盘种、菜单、布局、
  绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0247](0247-western-extended-dial90-midpoint-tree.md) 的扩展
  90°盘领域 API（`dial90_extended(chart, options)`：锚点为十曜、上升、
  中天与 `hermetic_lots` 的七个赫尔墨斯点；盘面位置沿用黄经对 90° 取模
  规则，距 90° 不足 1e-9° 时归零；接触只认合/刑/冲硬相位（复用
  `AspectKind`）；中点树对每个焦点检查不含该焦点的两两锚点对并以较短弧
  中点为被合相点；复用 `Dial90Options`（默认容许度 1.0°）；需要十曜、
  上升/中天黄经有限并满足 `hermetic_lots` 的全部输入要求；
  `hermetic_lots` 错误原样传播；不要求宫头覆盖全部扩展中点；不调用星历、
  不修改 `Chart`、不改既有 `dial90`/`chart_midpoints_extended`/
  `midpoint_aspects_extended`/`hermetic_lots`、盘种或界面）与
  [ADR-0397](0397-app-folded-dial-view-lap-state.md) 的 45°/22.5° 折叠盘
  应用接入现状

## 背景

扩展 90°盘领域 API 已由 ADR-0247 提供，与基础 90°盘、45°/22.5° 折叠盘
同属第三方功能缺口第 21 域“中点”。应用 90°盘与折叠盘视图已由
ADR-0396、ADR-0397 接入（19 锚点扩展 90°盘与中点树仍无应用语义视图或
LAP）。本轮沿用只读语义接入做法，只做该视图及只读 LAP 状态，不改变界面
视觉；扩展 45°/22.5° 折叠盘留待后续里程碑。

## 决定

- 在 `app/src/western_view_model.hpp` 新增
  `WesternExtendedDial90ViewModel { summary, entries, entries_text, contacts,
  contacts_text, midpoint_tree, midpoint_tree_text }`，并在
  `WesternViewModel` 追加可选 `extended_dial90`；新增
  `make_western_extended_dial90_view_model(chart, options = {})`。
- 视图以 `options`（默认 `Dial90Options{}`：`orb_deg=1.0`）调用
  `dial90_extended(chart, options)`，错误统一加 `extended dial 90 view: `
  前缀；不调用星历、不修改 `Chart`、不改变界面视觉或既有视图字段。
- `entries` 按 `ExtendedMidpointAnchor` 枚举序保存 19 条 `太阳 黄经
  238.922° 盘位 58.922°`（`extended_midpoint_anchor_name`、黄经与对 90°
  取模后的盘位，三位小数）；`entries_text` 以 ` · ` 连接。
- `contacts` 按领域顺序保存每条 `太阳 冲相 天王星 分离 179.455° 容许
  0.545°`；`contacts_text` 以 ` · ` 连接。
- `midpoint_tree` 按焦点与中点对顺序保存每条 `太阳 水星/天王星 刑相
  中点 148.476° 盘位 58.476° 分离 90.446° 容许 0.446°`；
  `midpoint_tree_text` 以 ` · ` 连接。
- `summary` 为 `扩展 90°盘 19 锚点 · 5 接触 · 73 图像 · 容许 1.000°`
  （锚点数固定 19、接触与图像条数取自结果、容许度取自
  `allowed_orb_deg`）。
- `app/src/main.cpp` 在本命视图初始构建与每次重建后调用视图（默认选项）
  填充 `WesternViewModel::extended_dial90`；LAP 新增只读
  `state.extended_dial90`（摘要）、`state.extended_dial90_list`（19 条
  锚点位置）、`state.extended_dial90_contacts`（接触）与
  `state.extended_dial90_midpoint_tree`（中点树）；不改变页面、盘种、
  布局、绘制或截图。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用 `dial90_extended(chart)` 与
  视图函数，按 `extended_midpoint_anchor_name`、`aspect_name` 与三位小数
  逐条拼期望，核对 `entries`、`entries_text`、`contacts`、
  `contacts_text`、`midpoint_tree`、`midpoint_tree_text` 与 `summary`；
  另以 `orb_deg=2.0` 核对摘要的容许度与条数；负容许度与上升黄经 NaN
  返回错误；`ctest -R 'qizheng.app$'` 通过约 8.27 秒。
- 真实 LAP（默认测试盘本命 UT1 2025-11-20 23:58:51，地点 0°/0°，应用
  `build-app/app/qizheng_app`）：`state.extended_dial90` 为 `扩展 90°盘 19
  锚点 · 5 接触 · 73 图像 · 容许 1.000°`；`state.extended_dial90_list`
  为 19 条（首条 `太阳 黄经 238.922° 盘位 58.922°`）；
  `state.extended_dial90_contacts` 为 5 条（首条 `太阳 冲相 天王星 分离
  179.455° 容许 0.545°`）；`state.extended_dial90_midpoint_tree` 为 73 条
  （首条 `太阳 水星/天王星 刑相 中点 148.476° 盘位 58.476° 分离
  90.446° 容许 0.446°`，末条 `复仇点 冥王星/必然点 刑相 中点
  273.485° 盘位 3.485° 分离 89.497° 容许 0.503°`）；启动到读取完成约
  8.13 秒。
- 页面、盘种、视觉与截图不变；本视图不含 12 锚点 90°盘、45°/22.5°
  折叠盘、扩展折叠盘或页面。

## 来源与边界

- 扩展 90°盘与中点树的锚点、盘位、硬相位、中点树口径、排序与输入前提
  沿用 [ADR-0247](0247-western-extended-dial90-midpoint-tree.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0396](0396-app-dial90-midpoint-tree-view-lap-state.md) 与
  [ADR-0397](0397-app-folded-dial-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
