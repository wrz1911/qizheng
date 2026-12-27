# ADR-0394：应用中点与中点相位语义视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternMidpointToMidpointAspectViewModel`，并在 `WesternViewModel` 中
  追加 `std::optional<WesternMidpointToMidpointAspectViewModel>
  midpoint_to_midpoint_aspects`；新增
  `make_western_midpoint_to_midpoint_aspect_view_model(chart, options = {})`；
  `app/src/western_view_model.cpp` 调用
  `midpoint_to_midpoint_aspects(chart, options)`，经
  `midpoint_anchor_name`、`aspect_name` 生成两个中点组成锚点、相位名、
  极点、两中点黄经、间隔角与容许度文本；`app/src/main.cpp` 在本命视图
  初始构建与每次重建后填充该字段，并新增只读 LAP 状态
  `state.midpoint_to_midpoint_aspects` 与
  `state.midpoint_to_midpoint_aspects_list`；不改变页面、盘种、菜单、
  布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0250](0250-western-midpoint-to-midpoint-aspects.md) 的中点
  与中点相位领域 API（`midpoint_to_midpoint_aspects(chart, options)`：
  12 锚点所成 66 个较短弧 direct 中点，按 `chart_midpoints` 的中点对顺序
  两两比较，五主相位共用 `orb_deg`（默认 1.5°）；`exclude_shared_anchors`
  默认 false，true 时仅保留四个组成锚点互不相同的组合；
  `include_opposite`（[ADR-0254](0254-western-midpoint-to-midpoint-opposite-pole.md)
  追加）选择是否检查第一中点 direct 对第二中点 opposite 的独立相位，
  同一对中点至多 direct 与 opposite 各一条；只读取十曜、上升与中天黄经，
  不要求宫头、速度、黄纬、地点或地球定向；不调用星历、不写入 `Chart`；
  不包含扩展中点与中点相位、次相位、宫头/虚点锚点）与
  [ADR-0393](0393-app-extended-midpoint-aspect-view-lap-state.md) 的扩展
  中点相位应用视图接入现状

## 背景

中点与中点相位领域 API 已由 ADR-0250 提供（对点选项由 ADR-0254 追加），
属第三方功能缺口第 21 域“中点”。应用中点表、中点相位、扩展中点表与
扩展中点相位已由 ADR-0390 至 ADR-0393 接入（66 个基础中点之间的两两
相位仍无应用语义视图或 LAP）。本轮沿用只读语义接入做法，只做该视图及
只读 LAP 状态，不改变界面视觉；扩展中点与中点相位、90°盘/折叠盘/
中点树留待后续里程碑。

## 决定

- 在 `app/src/western_view_model.hpp` 新增
  `WesternMidpointToMidpointAspectViewModel { summary, entries,
  entries_text }`，并在 `WesternViewModel` 追加可选
  `midpoint_to_midpoint_aspects`；新增
  `make_western_midpoint_to_midpoint_aspect_view_model(chart, options = {})`。
- 视图以 `options`（默认 `MidpointToMidpointAspectOptions{}`：
  `orb_deg=1.5`、`exclude_shared_anchors=false`、`include_opposite=false`）
  调用 `midpoint_to_midpoint_aspects(chart, options)`，错误统一加
  `midpoint to midpoint aspect view: ` 前缀；不调用星历、不修改 `Chart`、
  不改变界面视觉或既有视图字段。
- `entries` 按领域顺序（第一个中点对、第二个中点对、direct 后 opposite）
  保存每条 `太阳/月亮 合相 月亮/水星 直接 中点
  242.811°/242.093° 分离 0.719° 容许 0.719°`：两个中点的组成锚点各以
  `/` 连接（`midpoint_anchor_name`）、相位名（`aspect_name`）、极点标记
  （`MidpointPole::Direct` → `直接`、`Opposite` → `对点`，表示第一中点
  direct 对第二中点的 direct/opposite）、两中点黄经（三位小数）、间隔角
  与容许度（三位小数）；`entries_text` 以 ` · ` 连接。
- `summary` 为 `中点间相位 N 条 · 容许 1.500°`（条数与
  `allowed_orb_deg`；`include_opposite=true` 时追加 ` · 含对点`，
  `exclude_shared_anchors=true` 时追加 ` · 排除共锚`）。
- `app/src/main.cpp` 在本命视图初始构建与每次重建后调用视图（默认选项）
  填充 `WesternViewModel::midpoint_to_midpoint_aspects`；LAP 新增只读
  `state.midpoint_to_midpoint_aspects`（摘要）与
  `state.midpoint_to_midpoint_aspects_list`（相位文本）；不改变页面、
  盘种、布局、绘制或截图。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用
  `midpoint_to_midpoint_aspects(chart)` 与视图函数，按
  `midpoint_anchor_name`、`aspect_name`、极点标记与三位小数逐条拼期望，
  核对 `entries`、`entries_text` 与 `summary`；另以
  `exclude_shared_anchors=true` 与 `include_opposite=true` 分别核对条目与
  ` · 排除共锚` / ` · 含对点` 摘要；负容许度与上升黄经 NaN 返回错误；
  `ctest -R 'qizheng.app$'` 通过约 8.13 秒。
- 真实 LAP（默认测试盘本命 UT1 2025-11-20 23:58:51，地点 0°/0°，应用
  `build-app/app/qizheng_app`）：`state.midpoint_to_midpoint_aspects` 为
  `中点间相位 219 条 · 容许 1.500°`，
  `state.midpoint_to_midpoint_aspects_list` 为 219 条（首条 `太阳/月亮
  合相 月亮/水星 直接 中点 242.811°/242.093° 分离 0.719° 容许
  0.719°`，末条 `冥王星/上升 拱相 上升/中天 直接 中点
  224.893°/105.204° 分离 119.689° 容许 0.311°`）；启动到读取完成约
  7.89 秒。
- 页面、盘种、视觉与截图不变；本视图不含扩展中点与中点相位、次相位、
  宫头/虚点锚点、90°盘/折叠盘/中点树或页面。

## 来源与边界

- 中点与中点相位的较短弧中点、五主相位、默认 1.5° 容许度、共锚排除、
  对点选项、排序与输入前提沿用
  [ADR-0250](0250-western-midpoint-to-midpoint-aspects.md) 与
  [ADR-0254](0254-western-midpoint-to-midpoint-opposite-pole.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0391](0391-app-midpoint-aspect-view-lap-state.md) 与
  [ADR-0393](0393-app-extended-midpoint-aspect-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
