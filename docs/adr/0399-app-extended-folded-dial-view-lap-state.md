# ADR-0399：应用扩展 45°/22.5° 折叠盘与中点树语义视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternExtendedFoldedDialViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternExtendedFoldedDialViewModel> extended_folded_dial`；
  新增 `make_western_extended_folded_dial_view_model(chart, dial =
  MidpointDialKind::FortyFive, options = {})`；`app/src/
  western_view_model.cpp` 调用 `midpoint_dial_extended(chart, dial,
  options)`，经 `extended_midpoint_anchor_name` 生成 19 锚点盘位、数值精确
  角接触与中点树图像文本；`app/src/main.cpp` 在本命视图初始构建与每次重建
  后以 45°盘填充该字段，并新增只读 LAP 状态
  `state.extended_folded_dial`、`state.extended_folded_dial_list`、
  `state.extended_folded_dial_contacts` 与
  `state.extended_folded_dial_midpoint_tree`；不改变页面、盘种、菜单、
  布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0248](0248-western-extended-folded-midpoint-dials.md) 的扩展
  折叠盘领域 API（`midpoint_dial_extended(chart, dial, options)`：锚点为
  十曜、上升、中天与 `hermetic_lots` 的七个点；盘位对 45°/22.5° 模数
  取模，距模数不足 1e-9° 时归零；接触取黄道间隔最近的盘面倍数并以数值
  `exact_angle_deg` 表达（不使用 `AspectKind`），同差偏好较小精确角；
  中点树按焦点检查不含该焦点的两两锚点对的较短弧中点，按焦点、锚点对
  顺序排列；复用 `MidpointDialKind` 与 `MidpointDialOptions`（默认
  1.0°）；需要十曜、上升/中天黄经有限并满足 `hermetic_lots` 的全部输入
  要求；`hermetic_lots` 错误原样传播；不要求宫头覆盖全部扩展中点；不调用
  星历、不修改 `Chart`、不改既有 `midpoint_dial`/`dial90_extended`/
  `chart_midpoints_extended`/`midpoint_aspects_extended`/`hermetic_lots`、
  盘种或界面）与 [ADR-0398](0398-app-extended-dial90-midpoint-tree-view-lap-state.md)
  的扩展 90°盘应用视图接入现状

## 背景

扩展 45°/22.5° 折叠盘领域 API 已由 ADR-0248 提供，与扩展 90°盘同属
第三方功能缺口第 21 域“中点”。应用基础折叠盘与扩展 90°盘视图已由
ADR-0397、ADR-0398 接入（19 锚点扩展折叠盘仍无应用语义视图或 LAP）。
本轮沿用只读语义接入做法，只做该视图及只读 LAP 状态，不改变界面视觉；
应用以最常见的 45° 折叠盘作为默认盘种并保留视图函数的盘种参数供测试与
后续接入使用。

## 决定

- 在 `app/src/western_view_model.hpp` 新增
  `WesternExtendedFoldedDialViewModel { summary, entries, entries_text,
  contacts, contacts_text, midpoint_tree, midpoint_tree_text }`，并在
  `WesternViewModel` 追加可选 `extended_folded_dial`；新增
  `make_western_extended_folded_dial_view_model(chart, dial =
  MidpointDialKind::FortyFive, options = {})`。
- 视图以 `dial`（默认 `FortyFive`，可显式传 `TwentyTwoPointFive`）与
  `options`（默认 `MidpointDialOptions{}`：`orb_deg=1.0`）调用
  `midpoint_dial_extended(chart, dial, options)`，错误统一加
  `extended folded dial view: ` 前缀；不调用星历、不修改 `Chart`、不改变
  界面视觉或既有视图字段。
- `entries` 按 `ExtendedMidpointAnchor` 枚举序保存 19 条 `太阳 黄经
  238.922° 盘位 13.922°`（`extended_midpoint_anchor_name`、黄经与对盘面
  模数取模后的盘位，三位小数）；`entries_text` 以 ` · ` 连接。
- `contacts` 按领域顺序保存每条 `太阳 天王星 精确 180.000° 分离
  179.455° 容许 0.545°`（双方扩展锚点、数值精确角、分离与容许，均三位
  小数，不使用相位名）；`contacts_text` 以 ` · ` 连接。
- `midpoint_tree` 按焦点与中点对顺序保存每条 `太阳 月亮/福点 精确
  45.000° 中点 193.501° 盘位 13.501° 分离 45.421° 容许 0.421°`
  （焦点、组成中点的两锚点、数值精确角、中点黄经、中点盘位、分离与容许，
  均三位小数）；`midpoint_tree_text` 以 ` · ` 连接。
- `summary` 为 `扩展 45°折叠盘 19 锚点 · 7 接触 · 135 图像 · 容许
  1.000°`（盘名取自结果盘种，22.5°盘为 `扩展 22.5°折叠盘`；锚点数固定
  19、接触与图像条数取自结果、容许度取自 `allowed_orb_deg`）。
- `app/src/main.cpp` 在本命视图初始构建与每次重建后以 45°盘调用视图填充
  `WesternViewModel::extended_folded_dial`；LAP 新增只读
  `state.extended_folded_dial`（摘要）、`state.extended_folded_dial_list`
  （19 条锚点位置）、`state.extended_folded_dial_contacts`（接触）与
  `state.extended_folded_dial_midpoint_tree`（中点树）；不改变页面、
  盘种、布局、绘制或截图。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用
  `midpoint_dial_extended(chart, FortyFive)` 与视图函数，按
  `extended_midpoint_anchor_name` 与三位小数逐条拼期望，核对 `entries`、
  `entries_text`、`contacts`、`contacts_text`、`midpoint_tree`、
  `midpoint_tree_text` 与 `summary`；另以 `TwentyTwoPointFive` 核对
  `扩展 22.5°折叠盘` 摘要与 19 条锚点；非法盘种
  `MidpointDialKind(99)`、负容许度与上升黄经 NaN 返回错误；`ctest -R
  'qizheng.app$'` 通过约 8.27 秒。
- 真实 LAP（默认测试盘本命 UT1 2025-11-20 23:58:51，地点 0°/0°，应用
  `build-app/app/qizheng_app`）：`state.extended_folded_dial` 为 `扩展
  45°折叠盘 19 锚点 · 7 接触 · 135 图像 · 容许 1.000°`；
  `state.extended_folded_dial_list` 为 19 条（首条 `太阳 黄经 238.922°
  盘位 13.922°`）；`state.extended_folded_dial_contacts` 为 7 条（首条
  `太阳 天王星 精确 180.000° 分离 179.455° 容许 0.545°`）；
  `state.extended_folded_dial_midpoint_tree` 为 135 条（首条 `太阳
  月亮/福点 精确 45.000° 中点 193.501° 盘位 13.501° 分离 45.421° 容许
  0.421°`，末条 `复仇点 冥王星/必然点 精确 90.000° 中点 273.485° 盘位
  3.485° 分离 89.497° 容许 0.503°`）；启动到读取完成约 8.19 秒。
- 页面、盘种、视觉与截图不变；本视图不含 12 锚点折叠盘、90°盘或页面。

## 来源与边界

- 扩展折叠盘的模数、数值精确角、接触与中点树口径、排序与输入前提沿用
  [ADR-0248](0248-western-extended-folded-midpoint-dials.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0397](0397-app-folded-dial-view-lap-state.md) 与
  [ADR-0398](0398-app-extended-dial90-midpoint-tree-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
