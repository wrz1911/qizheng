# ADR-0343：应用固定恒星合相接触视图及只读 LAP 语义状态

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/western_view_model.hpp` 新增
  `WesternFixedStarContactViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternFixedStarContactViewModel> fixed_star_contacts`；
  新增 `make_western_fixed_star_contact_view_model(provider, chart,
  options)`；`app/src/western_view_model.cpp` 调用
  `fixed_star_contacts(provider, chart, options)` 并经
  `fixed_star_name`/`aspect_name`/`chart_point_name` 生成文本；
  `app/src/main.cpp` 在本命视图初始构建与每次重建后填充该字段，并新增
  只读 LAP 状态 `state.fixed_star_contacts` 与
  `state.fixed_star_contacts_list`；`app/tests/app_test.cpp` 增加桩
  provider 测试；不改变页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0192](0192-western-fixed-stars.md) 的固定恒星表与视位置/
  合相接触领域 API（`fixed_star_contacts(provider, chart, options)`，
  单一 `orb_deg` 默认 1°，十曜、上升、中天共 12 锚点，位于
  `qizheng_ephemeris`），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 20 域“固定恒星合相
  接触尚未接入应用”的现状

## 背景

固定恒星合相接触领域 API 已由 ADR-0192 提供：
`fixed_star_contacts(provider, chart, options)` 对 60 颗 BSC5 子集恒星与
12 个锚点（十曜、上升、中天）按恒星视黄经与锚点黄经的圆周角距离判断
合相接触，单一 `orb_deg`（默认 1°），结果按恒星枚举序、再按锚点枚举
序排列；只判断黄经合相，不判断其他相位、黄纬、落宫或恒星之间相位。
应用侧已有固定恒星黄经相位（ADR-0341）与入相/出相（ADR-0342）视图，
但合相接触仍无应用视图，LAP 无法读取；第 20 域记为尚未接入。本轮沿用
既有语义接入做法，只做固定恒星合相接触视图及只读 LAP 状态，不改变
界面视觉；其他相位、黄纬与恒星之间接触仍由领域 API 提供。

## 决定

1. 在应用视图模型新增 `WesternFixedStarContactViewModel`，并在
   `WesternViewModel` 中追加可选 `fixed_star_contacts` 字段；其他盘种
   或失败时为空。
2. 新增 `make_western_fixed_star_contact_view_model(provider, chart,
   options)`：调用 `fixed_star_contacts(provider, chart, options)`；
   `options` 默认 `FixedStarContactOptions`（`orb_deg=1.0`）；每条文本为
   `Alcyone 合相 天王星 角距 0.893°`（恒星英文名、合相、锚点中文名与
   角距三位小数）。
3. `summary` 为 `60 颗固定恒星 · 12 锚点 · 容许 1.000° · N 条合相接触`；
   `contacts_text` 以 ` · ` 连接；计算失败时返回带
   `fixed star contact view` 上下文的错误，不静默跳过。
4. 主程序在本命视图初始构建与每次输入重建后以本命盘调用上述函数并
   写入 `WesternViewModel::fixed_star_contacts`；不新增页面、容许度
   选择或选项 UI。
5. LAP 新增两个只读语义状态：`state.fixed_star_contacts`（`summary`）与
   `state.fixed_star_contacts_list`（`contacts_text`）；视图不可用时为
   空；只读，不改变页面、盘种、布局或绘制。

## 验证

- `app/tests/app_test.cpp` 以桩 provider、`orb_deg=5.0`（确保有接触）
  独立调用 `fixed_star_contacts`，核对 `summary`、逐条文本（恒星英文名、
   合相、锚点中文名与角距）与 `contacts_text`；核对 `orb_deg=-1.0` 的
   非法选项返回错误。
- 真实 LAP 读取 `state.fixed_star_contacts` 得
  `60 颗固定恒星 · 12 锚点 · 容许 1.000° · 5 条合相接触`；
  `state.fixed_star_contacts_list` 得 5 条：`Alcyone 合相 天王星 角距
  0.893°`、`Alphard 合相 上升 角距 0.439°`、`Altair 合相 冥王星 角距
  0.433°`、`Mirfak 合相 中天 角距 0.121°`、`Scheat 合相 海王星 角距
  0.261°`。真实星历下启动到读取完成约 3.32 秒。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命 60 颗固定恒星与 12 个锚点的黄经合相接触与角距；
  每次本命视图重建多调用一次 `fixed_star_contacts`（60 次恒星位置与
  锚点比较），只在视图重建时发生，不进入每帧绘制；真实星历下启动到
  读取完成约 3.32 秒。
- 页面、盘种、视觉与截图不变；其他相位、黄纬、落宫、恒星之间相位、
  恒星环与页面未接入；应用默认容许度为 1°，其他容许度可由领域 API 或
  后续 UI 显式调用。

## 来源与边界

- 固定恒星合相接触的定义、单一 `orb_deg` 容许度、排序与错误校验沿用
  [ADR-0192](0192-western-fixed-stars.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
