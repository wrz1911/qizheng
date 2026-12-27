# ADR-0381：应用星历层尊贵合计视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternEphemerisDignityTotalViewModel`，并在 `WesternViewModel` 中
  追加 `std::optional<WesternEphemerisDignityTotalViewModel>
  ephemeris_dignity_totals`；新增
  `make_western_ephemeris_dignity_total_view_model(provider, chart,
  options)`（默认 `EphemerisDignityTotalOptions{}`：节点合相 1°、
  Regulus 6°、Spica 5°、Algol 5°），以显式 `NodeModel::TrueNode` 调用
  `dignity_totals_with_ephemeris(provider, chart, NodeModel::TrueNode,
  options)`，生成七古典行星必然/互容/偶然/合计文本与最高分行星摘要；
  `app/src/main.cpp` 在本命视图初始构建与每次重建后填充该字段，并新增
  只读 LAP 状态 `state.ephemeris_dignity_totals` 与
  `state.ephemeris_dignity_totals_list`；不改变页面、盘种、菜单、布局、
  绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0229](0229-western-ephemeris-dignity-totals.md) 的星历层
  尊贵合计领域 API（`dignity_totals_with_ephemeris(provider, chart,
  node_model, options)`：必然/互容分取 `dignity_totals`，偶然分取
  `accidental_dignities_with_ephemeris` 的总分并追加节点与 Regulus、
  Spica、Algol 合相项；每颗行星合计为必然、互容与星历偶然之和；
  `options` 与 `node_model` 回显；`node_model` 须由调用方显式选择；
  不调用星历以外的数据、不修改 `Chart`）、
  [ADR-0227](0227-western-ephemeris-accidental-dignities.md) 的星历偶然
  扩展、[ADR-0362](0362-app-dignity-total-view-lap-state.md) 已接入的
  核心尊贵合计视图，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md)
  星历层尊贵合计领域 API 未接入应用的现状

## 背景

星历层尊贵合计领域 API 已由 ADR-0229 提供：
`dignity_totals_with_ephemeris` 在核心合计基础上以节点与固定恒星合相
扩展偶然分。应用侧已有核心尊贵合计、核心偶然尊贵等语义视图，但星历层
合计仍无应用视图或 LAP；本轮沿用既有语义接入做法，只做该视图及只读
LAP 状态，不改变界面视觉。应用固定使用 `NodeModel::TrueNode`（与既有
月虚点/主限视图一致），不新增节点模型选择器。

## 决定

- 新增 `WesternEphemerisDignityTotalViewModel`，含 `summary`、
  `bodies`、`bodies_text`，并作为可选字段 `ephemeris_dignity_totals`
  追加到 `WesternViewModel`，不改动既有字段与主盘显示。
- 新增 `make_western_ephemeris_dignity_total_view_model(provider, chart,
  options)`；`summary` 以 `星历合计` 开头，如 `星历合计 7 古典行星 ·
  最高 木星 15 分`（并列取枚举序先者）；`bodies` 按日、月、水、金、
  火、木、土顺序，格式如 `太阳 必然 -5 · 互容 0 · 偶然 3 · 合计 -2`
  （偶然分含节点与固定恒星项）；`bodies_text` 以 ` · ` 连接。计算失败
  时返回带 `ephemeris dignity total view` 上下文的错误。
- 主程序在本命视图初始构建与每次重建后调用并写入该字段，供只读 LAP
  状态与测试使用；新增 `state.ephemeris_dignity_totals`（摘要）与
  `state.ephemeris_dignity_totals_list`（条目连接文本）。
- 本视图不加入宫位/日主/时主、宫神星加重或光线围攻，不改动节点模型、
  宫头、相位计算或既有视图，不新增领域 API、星历或数据文件。

## 验证

- `app/tests/app_test.cpp` 以桩 provider 独立调用
  `dignity_totals_with_ephemeris(provider, chart, NodeModel::TrueNode)`，
  按 `classical_ruler_name` 与四项分数逐条拼期望，核对 `bodies`、
  `bodies_text` 与 `summary`；并把 `node_orb_deg` 设为 `-1.0` 核对错误
  路径。专项 `ctest -R 'qizheng.app$'` 通过约 8.33 秒。
- 真实 LAP：启动到读取状态约 7.91 秒，
  `state.ephemeris_dignity_totals` 为
  `星历合计 7 古典行星 · 最高 木星 15 分`，`state.ephemeris_dignity_totals_list`
  为 7 条（`太阳 必然 -5 · 互容 0 · 偶然 3 · 合计 -2` … `木星 必然 6
  · 互容 5 · 偶然 4 · 合计 15`）。
- 三套构建零告警，CTest 19/19、20/20、20/20；文档相对链接扫描无
  缺失；`git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命七古典行星的星历层尊贵合计语义文本；每次本命
  视图重建计算一次（需要 provider 的交点与固定恒星位置），不进入每帧
  绘制；真实星历下启动到读取完成约 7.91 秒。
- 页面、盘种、视觉与截图不变；本视图不含核心合计（见既有
  `dignity_totals`）、宫位/日主/时主、宫神星加重或页面。

## 来源与边界

- 星历层尊贵合计的必然/互容/星历偶然分项、节点与固定恒星项、容许度与
  排序沿用
  [ADR-0229](0229-western-ephemeris-dignity-totals.md) 与
  [ADR-0227](0227-western-ephemeris-accidental-dignities.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0362](0362-app-dignity-total-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
