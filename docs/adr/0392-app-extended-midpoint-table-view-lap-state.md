# ADR-0392：应用扩展中点表语义视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternExtendedMidpointViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternExtendedMidpointViewModel> extended_midpoints`；
  新增 `make_western_extended_midpoint_view_model(chart)`；
  `app/src/western_view_model.cpp` 调用 `chart_midpoints_extended(chart)`，
  按 `extended_midpoint_anchor_name`、`sign_degree_text` 生成十曜、上升、
  中天与七赫尔墨斯点两两组合的 171 对中点轴文本；`app/src/main.cpp`
  在本命视图初始构建与每次重建后填充该字段，并新增只读 LAP 状态
  `state.extended_midpoints` 与 `state.extended_midpoints_list`；不改变
  页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0245](0245-western-extended-midpoints-with-hermetic-lots.md)
  的扩展中点表领域 API（`chart_midpoints_extended(chart)`：锚点为十曜、
  上升、中天与 `hermetic_lots` 的七个点（福点、精神点、爱欲点、必然点、
  勇气点、胜利点、复仇点），按 `first < second` 的
  `ExtendedMidpointAnchor` 枚举序共 19×18/2 = 171 对；`direct`/`opposite`
  沿用 `chart_midpoints` 的较短弧中点规则，每对给出两极点黄经、星座/度数
  与落宫；前 12 个锚点的两两组合与 `chart_midpoints` 一致；需要十曜、上升、
  中天与宫头有限并满足 `hermetic_lots` 的全部输入前提；`hermetic_lots`
  错误原样传播；不写入 `Chart`、不计算中点相位、不改组合中点盘或既有
  中点表）与 [ADR-0390](0390-app-midpoint-table-view-lap-state.md) 的
  中点表应用视图接入现状

## 背景

扩展中点表领域 API 已由 ADR-0245 提供，与中点表、中点相位同属第三方
功能缺口第 21 域“中点”。应用中点表视图与中点相位视图已由 ADR-0390、
ADR-0391 接入，扩展中点表（19 锚点 171 对）仍无应用语义视图或 LAP。
本轮沿用只读语义接入做法，只做该视图及只读 LAP 状态，不改变界面视觉；
扩展中点相位、中点与中点相位、90°盘/折叠盘/中点树留待后续里程碑。

## 决定

- 在 `app/src/western_view_model.hpp` 新增
  `WesternExtendedMidpointViewModel { summary, entries, entries_text }`，并在
  `WesternViewModel` 追加可选 `extended_midpoints`；新增
  `make_western_extended_midpoint_view_model(chart)`。
- 视图调用 `chart_midpoints_extended(chart)`，错误统一加
  `extended midpoint view: ` 前缀；不调用星历、不修改 `Chart`、不改变界面
  视觉或既有视图字段。
- `entries` 按领域顺序（`first < second` 的 `ExtendedMidpointAnchor` 枚举
  序，十曜、上升、中天与七赫尔墨斯点共 171 对）保存每条 `太阳/月亮 直接
  242.811° 射手 2°48′ 4宫 对点 62.811° 双子 2°48′ 10宫`：锚点名以 `/`
  连接（`extended_midpoint_anchor_name`）、`直接` 与 `对点` 各给黄经
  （三位小数）、星座度分（`sign_degree_text`）与落宫；`entries_text`
  以 ` · ` 连接。
- `summary` 为 `扩展中点表 171 对 · 19 锚点`（对数与锚点数）。
- `app/src/main.cpp` 在本命视图初始构建与每次重建后调用视图填充
  `WesternViewModel::extended_midpoints`；LAP 新增只读
  `state.extended_midpoints`（摘要）与 `state.extended_midpoints_list`
  （171 条中点轴文本）；不改变页面、盘种、布局、绘制或截图。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用
  `chart_midpoints_extended(chart)` 与视图函数，按
  `extended_midpoint_anchor_name`、`zodiac_position`/`zodiac_sign_name`
  独立复算星座度分与三位小数逐条拼期望，核对 `entries`、`entries_text`、
  171 条计数与 `summary`；把宫头 0 设为 NaN 后返回错误；`ctest -R
  'qizheng.app$'` 通过约 8.24 秒。
- 真实 LAP（默认测试盘本命 UT1 2025-11-20 23:58:51，地点 0°/0°，应用
  `build-app/app/qizheng_app`）：`state.extended_midpoints` 为 `扩展中点表
  171 对 · 19 锚点`，`state.extended_midpoints_list` 为 171 条（首条
  `太阳/月亮 直接 242.811° 射手 2°48′ 4宫 对点 62.811° 双子 2°48′
  10宫`，末条 `胜利点/复仇点 直接 275.956° 摩羯 5°57′ 5宫 对点
  95.956° 巨蟹 5°57′ 11宫`）；启动到读取完成约 7.90 秒。
- 页面、盘种、视觉与截图不变；本视图不含扩展中点相位、中点相位、中点与
  中点相位、90°盘/折叠盘/中点树或页面。

## 来源与边界

- 扩展中点表的锚点、较短弧中点、对点、落宫、排序与输入前提沿用
  [ADR-0245](0245-western-extended-midpoints-with-hermetic-lots.md) 与
  [ADR-0159](0159-western-hermetic-lots.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0390](0390-app-midpoint-table-view-lap-state.md) 与
  [ADR-0391](0391-app-midpoint-aspect-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
