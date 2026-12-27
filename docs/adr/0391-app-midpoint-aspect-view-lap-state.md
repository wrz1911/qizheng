# ADR-0391：应用中点相位语义视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternMidpointAspectViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternMidpointAspectViewModel> midpoint_aspects`；新增
  `make_western_midpoint_aspect_view_model(chart, options = {})`；
  `app/src/western_view_model.cpp` 调用 `midpoint_aspects(chart, options)`，
  经 `midpoint_anchor_name`、`aspect_name` 生成组成锚点、相位名、触发
  锚点、极点、中点黄经、分离角与容许度文本；`app/src/main.cpp` 在本命
  视图初始构建与每次重建后填充该字段，并新增只读 LAP 状态
  `state.midpoint_aspects` 与 `state.midpoint_aspects_list`；不改变页面、
  盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0165](0165-western-midpoint-aspects.md) 的中点相位领域 API
  （`midpoint_aspects(chart, options)`：`MidpointAspectOptions` 默认
  `orb_deg=1.5`、`include_opposite=false`；对 66 个独立中点检查除组成
  锚点外的十个触发锚点，以较短弧中点为被相位点，按 1.5° 匹配合/六合/
  刑/拱/冲五项主相位；`include_opposite=true` 时对同一触发锚点另行检查
  对点并依次记录 direct/opposite；结果按中点锚点对、触发锚点、direct
  后 opposite 排序；不要求宫头、不调用星历、不写入 `Chart`；不计算中点
  与中点之间相位、宫头触发或次相位）与
  [ADR-0390](0390-app-midpoint-table-view-lap-state.md) 的中点表应用视图
  接入现状

## 背景

中点相位领域 API 已由 ADR-0165 提供（`include_opposite` 对点独立相位由
ADR-0211 补充），与中点表同属第三方功能缺口第 21 域“中点”。应用中点表
视图与只读 LAP 状态已由 ADR-0390 接入（66 对中点轴），但中点相位仍无
应用语义视图或 LAP。本轮沿用只读语义接入做法，先接入
`midpoint_aspects(chart, options)`（默认 1.5°、direct-only），不改变界面
视觉；中点与中点相位、扩展中点相位、90°盘/折叠盘/中点树留待后续里程碑。

## 决定

- 在 `app/src/western_view_model.hpp` 新增
  `WesternMidpointAspectViewModel { summary, entries, entries_text }`，并在
  `WesternViewModel` 追加可选 `midpoint_aspects`；新增
  `make_western_midpoint_aspect_view_model(chart, options = {})`。
- 视图以 `options`（默认 `MidpointAspectOptions{}`：`orb_deg=1.5`、
  `include_opposite=false`）调用 `midpoint_aspects(chart, options)`，错误
  统一加 `midpoint aspect view: ` 前缀；不调用星历、不修改 `Chart`、不改变
  界面视觉或既有视图字段。
- `entries` 按领域顺序（中点锚点对、触发锚点、direct 后 opposite）保存
  每条 `太阳/月亮 六合 冥王星 直接 中点 242.811° 分离 58.895° 容许
  1.105°`：组成锚点以 `/` 连接（`midpoint_anchor_name`）、相位名
  （`aspect_name`）、触发锚点（`midpoint_anchor_name`）、极点标记
  （`MidpointPole::Direct` → `直接`、`Opposite` → `对点`）、被相位极点
  黄经、分离角与容许度（三位小数）；`entries_text` 以 ` · ` 连接。
- `summary` 为 `中点相位 N 条 · 容许 1.500°`（条数与 `allowed_orb_deg`；
  `include_opposite=true` 时追加 ` · 含对点`）。
- `app/src/main.cpp` 在本命视图初始构建与每次重建后调用视图（默认选项）
  填充 `WesternViewModel::midpoint_aspects`；LAP 新增只读
  `state.midpoint_aspects`（摘要）与 `state.midpoint_aspects_list`
  （相位文本）；不改变页面、盘种、布局、绘制或截图。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用 `midpoint_aspects(chart)` 与
  视图函数，按 `midpoint_anchor_name`、`aspect_name`、极点标记与三位小数
  逐条拼期望，核对 `entries`、`entries_text` 与 `summary`；另以
  `include_opposite=true` 核对对点条目的极点标记与 ` · 含对点` 摘要；
  负容许度与上升黄经 NaN 返回错误；`ctest -R 'qizheng.app$'` 通过约
  8.10 秒。
- 真实 LAP（默认测试盘本命 UT1 2025-11-20 23:58:51，地点 0°/0°，应用
  `build-app/app/qizheng_app`）：`state.midpoint_aspects` 为 `中点相位 69
  条 · 容许 1.500°`，`state.midpoint_aspects_list` 为 69 条（首条
  `太阳/月亮 六合 冥王星 直接 中点 242.811° 分离 58.895° 容许
  1.105°`，末条 `海王星/中天 刑相 冥王星 直接 中点 30.904° 分离
  89.197° 容许 0.803°`）；启动到读取完成约 7.91 秒。
- 页面、盘种、视觉与截图不变；本视图不含中点与中点相位、扩展中点相位、
  90°盘/折叠盘/中点树、宫头触发、次相位或页面。

## 来源与边界

- 中点相位的较短弧中点、五主相位、默认 1.5° 容许度、对点选项、排序与
  输入前提沿用 [ADR-0165](0165-western-midpoint-aspects.md) 与
  [ADR-0211](0211-western-midpoint-opposite-aspects.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0390](0390-app-midpoint-table-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
