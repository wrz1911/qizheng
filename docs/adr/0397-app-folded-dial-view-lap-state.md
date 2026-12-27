# ADR-0397：应用 45°/22.5° 折叠盘与中点树语义视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternFoldedDialViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternFoldedDialViewModel> folded_dial`；新增
  `make_western_folded_dial_view_model(chart, dial =
  MidpointDialKind::FortyFive, options = {})`；`app/src/western_view_model.cpp`
  调用 `midpoint_dial(chart, dial, options)`，经 `chart_point_name` 生成
  12 锚点盘位、数值精确角接触与中点树图像文本；`app/src/main.cpp` 在本命
  视图初始构建与每次重建后以 45°盘填充该字段，并新增只读 LAP 状态
  `state.folded_dial`、`state.folded_dial_list`、
  `state.folded_dial_contacts` 与 `state.folded_dial_midpoint_tree`；不改变
  页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0210](0210-western-midpoint-dials-45-225.md) 的 45°/22.5°
  折叠盘领域 API（`midpoint_dial(chart, dial, options)`：
  `MidpointDialKind` 为 `FortyFive`/`TwentyTwoPointFive`，模数分别 45°/
  22.5°；默认 `MidpointDialOptions{orb_deg=1.0}`；十二锚点盘位对模数取模；
  对 `first < second` 锚点对取黄道间隔最近的盘面倍数作为
  `exact_angle_deg`（22.5°盘含 22.5°的倍数，不使用 `AspectKind`），误差
  不超过容许度时记入 `contacts`；中点树按焦点检查不含该焦点的两两锚点
  较短弧中点的盘面接触，按焦点、锚点对顺序排列；只读取十曜、上升、中天
  黄经，不要求宫头；不调用星历、不修改 `Chart`；缺曜、非有限黄经、非法
  盘种或容许度时返回错误；不包含 360°/其他模数、对点独立相位、中点与
  中点相位、更多锚点或解释文本）与
  [ADR-0396](0396-app-dial90-midpoint-tree-view-lap-state.md) 的 90°盘
  应用视图接入现状

## 背景

45°/22.5° 折叠盘领域 API 已由 ADR-0210 提供，与 90°盘同属第三方功能
缺口第 21 域“中点”。应用 90°盘与中点树视图已由 ADR-0396 接入（45°/
22.5°折叠盘仍无应用语义视图或 LAP）。本轮沿用只读语义接入做法，只做
该视图及只读 LAP 状态，不改变界面视觉；应用以最常见的 45° 折叠盘作为
默认盘种并保留视图函数的盘种参数供测试与后续接入使用；扩展折叠盘
（19 锚点）留待后续里程碑。

## 决定

- 在 `app/src/western_view_model.hpp` 新增
  `WesternFoldedDialViewModel { summary, entries, entries_text, contacts,
  contacts_text, midpoint_tree, midpoint_tree_text }`，并在
  `WesternViewModel` 追加可选 `folded_dial`；新增
  `make_western_folded_dial_view_model(chart, dial =
  MidpointDialKind::FortyFive, options = {})`。
- 视图以 `dial`（默认 `FortyFive`，可显式传 `TwentyTwoPointFive`）与
  `options`（默认 `MidpointDialOptions{}`：`orb_deg=1.0`）调用
  `midpoint_dial(chart, dial, options)`，错误统一加
  `folded dial view: ` 前缀；不调用星历、不修改 `Chart`、不改变界面视觉
  或既有视图字段。
- `entries` 按 `ChartPoint` 枚举序保存 12 条 `太阳 黄经 238.922° 盘位
  13.922°`（黄经与对盘面模数取模后的盘位，三位小数）；`entries_text`
  以 ` · ` 连接。
- `contacts` 按领域顺序保存每条 `太阳 天王星 精确 180.000° 分离
  179.455° 容许 0.545°`（双方锚点、数值精确角、分离与容许，均三位小数，
  不使用相位名）；`contacts_text` 以 ` · ` 连接。
- `midpoint_tree` 按焦点与中点对顺序保存每条 `太阳 水星/天王星 精确
  90.000° 中点 148.476° 盘位 13.476° 分离 90.446° 容许 0.446°`
  （焦点、组成中点的两锚点、数值精确角、中点黄经、中点盘位、分离与容许，
  均三位小数）；`midpoint_tree_text` 以 ` · ` 连接。
- `summary` 为 `45°折叠盘 12 锚点 · 3 接触 · 37 图像 · 容许 1.000°`
  （盘名取自结果盘种，22.5°盘为 `22.5°折叠盘`；锚点数固定 12、接触与
  图像条数取自结果、容许度取自 `allowed_orb_deg`）。
- `app/src/main.cpp` 在本命视图初始构建与每次重建后以 45°盘调用视图
  填充 `WesternViewModel::folded_dial`；LAP 新增只读 `state.folded_dial`
  （摘要）、`state.folded_dial_list`（12 条锚点位置）、
  `state.folded_dial_contacts`（接触）与
  `state.folded_dial_midpoint_tree`（中点树）；不改变页面、盘种、布局、
  绘制或截图。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用
  `midpoint_dial(chart, FortyFive)` 与视图函数，按 `chart_point_name` 与
  三位小数逐条拼期望，核对 `entries`、`entries_text`、`contacts`、
  `contacts_text`、`midpoint_tree`、`midpoint_tree_text` 与 `summary`；
  另以 `TwentyTwoPointFive` 核对 `22.5°折叠盘` 摘要与 12 条锚点；非法
  盘种 `MidpointDialKind(99)`、负容许度与上升黄经 NaN 返回错误；`ctest -R
  'qizheng.app$'` 通过约 8.14 秒。
- 真实 LAP（默认测试盘本命 UT1 2025-11-20 23:58:51，地点 0°/0°，应用
  `build-app/app/qizheng_app`）：`state.folded_dial` 为 `45°折叠盘 12 锚点
  · 3 接触 · 37 图像 · 容许 1.000°`；`state.folded_dial_list` 为 12 条
  （首条 `太阳 黄经 238.922° 盘位 13.922°`）；
  `state.folded_dial_contacts` 为 3 条（首条 `太阳 天王星 精确 180.000°
  分离 179.455° 容许 0.545°`）；`state.folded_dial_midpoint_tree` 为 37 条
  （首条 `太阳 水星/天王星 精确 90.000° 中点 148.476° 盘位 13.476° 分离
  90.446° 容许 0.446°`，末条 `中天 月亮/上升 精确 135.000° 中点
  197.390° 盘位 17.390° 分离 135.062° 容许 0.062°`）；启动到读取完成约
  7.93 秒。
- 页面、盘种、视觉与截图不变；本视图不含 90°盘、扩展折叠盘、360°/其他
  模数、对点独立相位、中点与中点相位或页面。

## 来源与边界

- 45°/22.5° 折叠盘的模数、数值精确角、接触与中点树口径、排序与输入前提
  沿用 [ADR-0210](0210-western-midpoint-dials-45-225.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0396](0396-app-dial90-midpoint-tree-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
