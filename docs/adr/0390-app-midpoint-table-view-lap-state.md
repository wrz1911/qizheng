# ADR-0390：应用中点表语义视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternMidpointViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternMidpointViewModel> midpoints`；新增
  `make_western_midpoint_view_model(chart)`；`app/src/western_view_model.cpp`
  调用 `chart_midpoints(chart)`，按 `midpoint_anchor_name`、
  `sign_degree_text` 生成十曜、上升与中天两两组合的 66 对中点轴文本；
  `app/src/main.cpp` 在本命视图初始构建与每次重建后填充该字段，并新增
  只读 LAP 状态 `state.midpoints` 与 `state.midpoints_list`；不改变页面、
  盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0160](0160-western-chart-midpoints.md) 的独立中点表领域
  API（`chart_midpoints(chart)`：十曜、上升与中天两两组合共 66 对，按
  `first < second` 的 `MidpointAnchor` 枚举序排列；`direct` 为较短弧中点
  （两黄经归一化算术平均，差值超过 180° 时减 180°，恰为 180° 时保留该
  根），`opposite` 恒为 `direct + 180°`；每对给出两极点黄经、星座/度数
  与按本命宫头判定的落宫；要求十曜、上升、中天与宫头有限且宫头覆盖全部
  中点；不写入 `Chart`、不计算中点相位、不改写组合中点盘）与
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 21 域“中点”的现状

## 背景

中点（midpoint）领域已由 ADR-0160 起提供独立中点表，随后扩展中点表、
中点相位、对点独立相位、中点与中点相位、90°盘/中点树、45°/22.5°折叠盘
等都由后续 ADR 提供；但应用侧尚无任何中点语义视图或 LAP。本轮沿用
龙首盘/泛音盘（ADR-0388、ADR-0389）的只读语义接入做法，先只接入
`chart_midpoints(chart)` 的 66 对中点表，不改变界面视觉；中点相位、
90°盘/折叠盘与扩展中点留待后续里程碑。

## 决定

- 在 `app/src/western_view_model.hpp` 新增
  `WesternMidpointViewModel { summary, entries, entries_text }`，并在
  `WesternViewModel` 追加可选 `midpoints`；新增
  `make_western_midpoint_view_model(chart)`。
- 视图调用 `chart_midpoints(chart)`，错误统一加 `midpoint chart view: `
  前缀；不调用星历、不修改 `Chart`、不改变界面视觉或既有视图字段。
- `entries` 按领域顺序（`first < second` 的 `MidpointAnchor` 枚举序，
  十曜、上升与中天共 66 对）保存每条 `太阳/月亮 直接 242.811° 射手
  2°48′ 4宫 对点 62.811° 双子 2°48′ 10宫`：锚点名以 `/` 连接，`直接`
  与`对点`各给黄经（三位小数）、星座度分（`sign_degree_text`）与落宫
  （`直接` 取 `direct_house`、`对点` 取 `opposite_house`）；锚点名用
  `midpoint_anchor_name`；`entries_text` 以 ` · ` 连接。
- `summary` 为 `中点表 66 对 · 12 锚点`（对数与锚点数）。
- `app/src/main.cpp` 在本命视图初始构建与每次重建后调用视图填充
  `WesternViewModel::midpoints`；LAP 新增只读 `state.midpoints`（摘要）
  与 `state.midpoints_list`（66 条中点轴文本）；不改变页面、盘种、布局、
  绘制或截图。

## 验证

- `app/tests/app_test.cpp` 以本命盘独立调用 `chart_midpoints(chart)` 与
  视图函数，按 `midpoint_anchor_name`、`zodiac_position`/`zodiac_sign_name`
  独立复算星座度分与三位小数逐条拼期望，核对 `entries`、`entries_text`、
  66 条计数与 `summary`；把宫头 0 设为 NaN 后返回错误；`ctest -R
  'qizheng.app$'` 通过约 8.26 秒。
- 真实 LAP（默认测试盘本命 UT1 2025-11-20 23:58:51，地点 0°/0°，应用
  `build-app/app/qizheng_app`）：`state.midpoints` 为 `中点表 66 对 · 12
  锚点`，`state.midpoints_list` 为 66 条（首条 `太阳/月亮 直接 242.811°
  射手 2°48′ 4宫 对点 62.811° 双子 2°48′ 10宫`，末条 `上升/中天 直接
  105.204° 巨蟹 15°12′ 11宫 对点 285.204° 摩羯 15°12′ 5宫`）；启动到
  读取完成约 7.91 秒。
- 页面、盘种、视觉与截图不变；本视图不含中点相位、对点独立相位、中点
  与中点相位、90°盘/折叠盘/中点树、扩展中点或页面。

## 来源与边界

- 中点表的较短弧中点、对点、落宫、排序与输入前提沿用
  [ADR-0160](0160-western-chart-midpoints.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0388](0388-app-draconic-chart-view-lap-state.md) 与
  [ADR-0389](0389-app-harmonic-chart-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
