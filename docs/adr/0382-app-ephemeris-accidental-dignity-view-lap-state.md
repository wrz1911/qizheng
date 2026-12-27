# ADR-0382：应用星历层偶然尊贵扩展视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternEphemerisAccidentalDignityViewModel`，并在 `WesternViewModel`
  中追加 `std::optional<WesternEphemerisAccidentalDignityViewModel>
  ephemeris_accidental_dignities`；新增
  `make_western_ephemeris_accidental_dignity_view_model(provider, chart,
  options)`（默认 `EphemerisAccidentalDignityOptions{}`：节点合相 1°、
  Regulus 6°、Spica 5°、Algol 5°），以显式 `NodeModel::TrueNode` 调用
  `accidental_dignities_with_ephemeris(provider, chart,
  NodeModel::TrueNode, options)`，生成七古典行星宫位/总分/分项文本与
  节点、三颗固定恒星黄经；`app/src/main.cpp` 在本命视图初始构建与每次
  重建后填充该字段，并新增只读 LAP 状态
  `state.ephemeris_accidental_dignities`、
  `state.ephemeris_accidental_dignities_list` 与
  `state.ephemeris_accidental_points`；不改变页面、盘种、菜单、布局、
  绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0227](0227-western-ephemeris-accidental-dignities.md) 的
  星历偶然扩展领域 API（`accidental_dignities_with_ephemeris(provider,
  chart, node_model, options)`：先以 `accidental_dignities` 求基础结果，
  再按显式 `node_model` 从 `lunar_points` 取交点并以
  `fixed_star_position` 取 Regulus/Spica/Algol 视黄经，把与北/南交点
  合相（+4/-4）及与三颗恒星合相（+6/+5/-5）的命中项按
  `AccidentalDignityKind` 顺序追加到分项并重算总分；四个容许度须有限、
  非负且 <180°；不修改 `Chart`）、
  [ADR-0381](0381-app-ephemeris-dignity-total-view-lap-state.md) 已接入且
  依赖本扩展的星历层尊贵合计视图，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 星历偶然扩展未单独接入
  应用的现状

## 背景

星历层偶然尊贵扩展领域 API 已由 ADR-0227 提供：
`accidental_dignities_with_ephemeris` 在核心偶然评分上追加节点与三颗
固定恒星的合相项。应用侧已有核心偶然尊贵视图与星历层尊贵合计视图，
但星历扩展本身没有独立的应用视图或 LAP；本轮沿用既有语义接入做法，
只做该视图及只读 LAP 状态，不改变界面视觉。应用固定使用
`NodeModel::TrueNode`（与既有月虚点/主限/星历层合计视图一致），不新增
节点模型选择器。

## 决定

- 新增 `WesternEphemerisAccidentalDignityViewModel`，含 `summary`、
  `bodies`、`bodies_text`、`points`、`points_text`，并作为可选字段
  `ephemeris_accidental_dignities` 追加到 `WesternViewModel`，不改动
  既有字段与主盘显示。
- 新增 `make_western_ephemeris_accidental_dignity_view_model(provider,
  chart, options)`；`summary` 以 `星历偶然` 开头并取最高分星（并列取
  枚举序先者），如 `星历偶然 · 最高 火星 4 分`；`bodies` 按日、月、水、
  金、火、木、土顺序，格式与核心偶然视图一致（宫位、总分与已命中分项，
  分项含 `北交点合相`/`南交点合相`/`轩辕十四合相`/`角宿一合相`/
  `大陵五合相` 等）；`points` 按北交点、南交点、Regulus、Spica、Algol
  顺序保存每条 `北交点 黄经 345.270°`（黄经三位小数）；两个 `_text`
  字段以 ` · ` 连接。计算失败时返回带
  `ephemeris accidental dignity view` 上下文的错误。
- 主程序在本命视图初始构建与每次重建后调用并写入该字段，供只读 LAP
  状态与测试使用；新增 `state.ephemeris_accidental_dignities`（摘要）、
  `state.ephemeris_accidental_dignities_list`（条目连接文本）与
  `state.ephemeris_accidental_points`（星历点连接文本）。
- 本视图不加入宫位/日主/时主、宫神星或光线围攻，不改动节点模型、
  宫头、相位计算或既有视图，不新增领域 API、星历或数据文件。

## 验证

- `app/tests/app_test.cpp` 以桩 provider 独立调用
  `accidental_dignities_with_ephemeris(provider, chart,
  NodeModel::TrueNode)`，按核心偶然格式与 `fixed_star_name`/三位小数
  逐条拼期望，核对 `bodies`、`bodies_text`、`summary`、`points` 与
  `points_text`；并把 `node_orb_deg` 设为 `-1.0` 核对错误路径。专项
  `ctest -R 'qizheng.app$'` 通过约 8.13 秒。
- 真实 LAP：启动到读取状态约 7.89 秒，
  `state.ephemeris_accidental_dignities` 为
  `星历偶然 · 最高 火星 4 分`，`state.ephemeris_accidental_dignities_list`
  为 7 条行星条目，`state.ephemeris_accidental_points` 为 5 点（`北交点
  黄经 345.270° · 南交点 黄经 165.270° · Regulus 黄经 150.190° ·
  Spica 黄经 204.199° · Algol 黄经 56.536°`）。
- 三套构建零告警，CTest 19/19、20/20、20/20；文档相对链接扫描无
  缺失；`git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命七古典行星的星历层偶然尊贵扩展语义文本与
  节点/固定恒星黄经；每次本命视图重建计算一次（需要 provider 的交点与
  固定恒星位置），不进入每帧绘制；真实星历下启动到读取完成约 7.89 秒。
- 页面、盘种、视觉与截图不变；本视图不含核心偶然尊贵（见既有
  `accidental_dignities`）、星历层尊贵合计（见既有
  `ephemeris_dignity_totals`）、宫位/日主/时主或页面。

## 来源与边界

- 星历偶然扩展的节点/恒星合相项、权重、容许度与排序沿用
  [ADR-0227](0227-western-ephemeris-accidental-dignities.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0381](0381-app-ephemeris-dignity-total-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
