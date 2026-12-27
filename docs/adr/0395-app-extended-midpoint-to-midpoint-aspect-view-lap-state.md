# ADR-0395：应用扩展中点与中点相位语义视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternExtendedMidpointToMidpointAspectViewModel`，并在 `WesternViewModel`
  中追加 `std::optional<WesternExtendedMidpointToMidpointAspectViewModel>
  extended_midpoint_to_midpoint_aspects`；新增
  `make_western_extended_midpoint_to_midpoint_aspect_view_model(chart,
  options = {})`；`app/src/western_view_model.cpp` 调用
  `midpoint_to_midpoint_aspects_extended(chart, options)`，经
  `extended_midpoint_anchor_name`、`aspect_name` 生成两个扩展中点组成
  锚点、相位名、极点、两中点黄经、间隔角与容许度文本；`app/src/main.cpp`
  在本命视图初始构建与每次重建后填充该字段，并新增只读 LAP 状态
  `state.extended_midpoint_to_midpoint_aspects` 与
  `state.extended_midpoint_to_midpoint_aspects_list`；不改变页面、盘种、
  菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0252](0252-western-extended-midpoint-to-midpoint-aspects.md)
  的扩展中点与中点相位领域 API（`midpoint_to_midpoint_aspects_extended(chart,
  options)`：锚点为十曜、上升、中天与 `hermetic_lots` 的七个点；按
  `chart_midpoints_extended` 的 171 个扩展中点顺序两两比较，五主相位共用
  `orb_deg`（默认 1.5°）；`exclude_shared_anchors=true` 时仅保留四个组成
  锚点互不相同的组合；`include_opposite`（
  [ADR-0254](0254-western-midpoint-to-midpoint-opposite-pole.md) 追加）
  选择是否检查第一中点 direct 对第二中点 opposite 的独立相位，同一对
  中点至多 direct 与 opposite 各一条；需要 `hermetic_lots` 的输入且不要求
  宫头覆盖全部 171 个中点；不调用星历、不写入 `Chart`；不包含次相位、
  宫头/虚点锚点）与 [ADR-0394](0394-app-midpoint-to-midpoint-aspect-view-lap-state.md)
  的 12 锚点中点与中点相位应用视图接入现状

## 背景

扩展中点与中点相位领域 API 已由 ADR-0252 提供（对点选项由 ADR-0254
追加），属第三方功能缺口第 21 域“中点”。应用中点与中点相位已由
ADR-0394 接入（19 锚点 171 个扩展中点之间的两两相位仍无应用语义视图或
LAP）。本轮沿用只读语义接入做法，只做该视图及只读 LAP 状态，不改变
界面视觉；90°盘/折叠盘/中点树留待后续里程碑。

## 决定

- 在 `app/src/western_view_model.hpp` 新增
  `WesternExtendedMidpointToMidpointAspectViewModel { summary, entries,
  entries_text }`，并在 `WesternViewModel` 追加可选
  `extended_midpoint_to_midpoint_aspects`；新增
  `make_western_extended_midpoint_to_midpoint_aspect_view_model(chart,
  options = {})`。
- 视图以 `options`（默认 `MidpointToMidpointAspectOptions{}`：
  `orb_deg=1.5`、`exclude_shared_anchors=false`、`include_opposite=false`）
  调用 `midpoint_to_midpoint_aspects_extended(chart, options)`，错误统一
  加 `extended midpoint to midpoint aspect view: ` 前缀；不调用星历、不
  修改 `Chart`、不改变界面视觉或既有视图字段。
- `entries` 按领域顺序（第一个扩展中点对、第二个扩展中点对、direct 后
  opposite）保存每条 `太阳/月亮 合相 太阳/必然点 直接 中点
  242.811°/242.093° 分离 0.719° 容许 0.719°`：两个扩展中点的组成锚点
  各以 `/` 连接（`extended_midpoint_anchor_name`）、相位名（`aspect_name`）、
  极点标记（`MidpointPole::Direct` → `直接`、`Opposite` → `对点`）、
  两中点黄经（三位小数）、间隔角与容许度（三位小数）；`entries_text`
  以 ` · ` 连接。
- `summary` 为 `扩展中点间相位 N 条 · 容许 1.500°`（条数与
  `allowed_orb_deg`；`include_opposite=true` 时追加 ` · 含对点`，
  `exclude_shared_anchors=true` 时追加 ` · 排除共锚`）。
- `app/src/main.cpp` 在本命视图初始构建与每次重建后调用视图（默认选项）
  填充 `WesternViewModel::extended_midpoint_to_midpoint_aspects`；LAP 新增
  只读 `state.extended_midpoint_to_midpoint_aspects`（摘要）与
  `state.extended_midpoint_to_midpoint_aspects_list`（相位文本）；不改变
  页面、盘种、布局、绘制或截图。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用
  `midpoint_to_midpoint_aspects_extended(chart)` 与视图函数，按
  `extended_midpoint_anchor_name`、`aspect_name`、极点标记与三位小数
  逐条拼期望，核对 `entries`、`entries_text` 与 `summary`；另以
  `exclude_shared_anchors=true` 与 `include_opposite=true` 分别核对条目与
  ` · 排除共锚` / ` · 含对点` 摘要；负容许度与上升黄经 NaN 返回错误；
  `ctest -R 'qizheng.app$'` 通过约 8.15 秒。
- 真实 LAP（默认测试盘本命 UT1 2025-11-20 23:58:51，地点 0°/0°，应用
  `build-app/app/qizheng_app`）：
  `state.extended_midpoint_to_midpoint_aspects` 为 `扩展中点间相位 1053
  条 · 容许 1.500°`，
  `state.extended_midpoint_to_midpoint_aspects_list` 为 1053 条（首条
  `太阳/月亮 合相 太阳/必然点 直接 中点 242.811°/242.093° 分离
  0.719° 容许 0.719°`，末条 `必然点/胜利点 六合 胜利点/复仇点 直接
  中点 217.097°/275.956° 分离 58.859° 容许 1.141°`）；启动到读取完成
  约 7.92 秒。
- 页面、盘种、视觉与截图不变；本视图不含 12 锚点中点间相位、次相位、
  宫头/虚点锚点、90°盘/折叠盘/中点树或页面。

## 来源与边界

- 扩展中点与中点相位的较短弧中点、五主相位、默认 1.5° 容许度、共锚
  排除、对点选项、排序与输入前提沿用
  [ADR-0252](0252-western-extended-midpoint-to-midpoint-aspects.md) 与
  [ADR-0254](0254-western-midpoint-to-midpoint-opposite-pole.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0394](0394-app-midpoint-to-midpoint-aspect-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
